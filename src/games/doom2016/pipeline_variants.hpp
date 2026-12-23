/*
 * Native pipeline replacement adapted from decoded-brain/renodx, commit
 * 5ade43c4e277cd9da8fcc976ed36c388c8a41f4f (pipeline_variants.hpp and pipeline_layout_contract.hpp).
 * Copyright (C) 2026
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <windows.h>

#include <glad/vulkan.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <span>
#include <utility>
#include <vector>

#include <embed/shaders.h>
#include <include/reshade.hpp>

#include "../../utils/data.hpp"
#include "../../utils/hash.hpp"
#include "../../utils/pipeline_layout.hpp"
#include "./shared.h"

namespace renodx::games::doom2016 {
static constexpr std::uint32_t POST = 0xF600527E;
static constexpr std::uint32_t OUTPUT = 0x49CBC37F;
static constexpr std::size_t POST_BYTES = 54792;
static constexpr std::size_t OUTPUT_BYTES = 22644;
static_assert(sizeof(ShaderInjectData) == 44);

static bool MatchesTable(const reshade::api::pipeline_layout_param& param, bool post) {
  using namespace reshade::api;
  if (param.type != pipeline_layout_param_type::descriptor_table) return false;
  const auto& table = param.descriptor_table;
  if (!table.ranges || table.count != (post ? 19u : 4u)) return false;
  // ReShade passes through VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC as 8.
  for (std::uint32_t i = 0; i < table.count; ++i) {
    const auto& range = table.ranges[i];
    const bool uniform = (post ? (i == 0 || i == 2 || i == 3) : i < 2);
    if (range.binding != i || range.dx_register_index != 0 || range.dx_register_space != 0
        || range.count != 1 || range.array_size != 1
        || range.type != (uniform ? static_cast<descriptor_type>(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC) : descriptor_type::sampler_with_resource_view)
        || range.visibility != ((post && i < 2) ? shader_stage::vertex : shader_stage::pixel)) {
      return false;
    }
  }
  return true;
}

static bool OnCreatePipelineLayout(reshade::api::device* device, std::span<reshade::api::pipeline_layout_param> params) {
  return device->get_api() == reshade::api::device_api::vulkan && params.size() == 1
         && (MatchesTable(params.front(), true) || MatchesTable(params.front(), false));
}

struct Variant {
  VkPipeline pipeline = VK_NULL_HANDLE;
  bool post = false;
};

struct DeviceData {
  std::shared_mutex mutex;
  PFN_vkCreateShaderModule create_shader_module = nullptr;
  PFN_vkDestroyShaderModule destroy_shader_module = nullptr;
  PFN_vkCreateGraphicsPipelines create_graphics_pipelines = nullptr;
  PFN_vkDestroyPipeline destroy_pipeline = nullptr;
  utils::data::ParallelFlatHashMap<VkShaderModule, std::uint32_t> shader_hashes;
  utils::data::ParallelFlatHashMap<VkPipeline, Variant> variants;
  std::size_t post_count = 0;
  std::size_t output_count = 0;
};

static utils::data::ParallelFlatHashMap<VkDevice, std::shared_ptr<DeviceData>, std::shared_mutex> devices;
static PFN_vkGetInstanceProcAddr reshade_get_instance_proc_addr = nullptr;
static PFN_vkGetDeviceProcAddr reshade_get_device_proc_addr = nullptr;
static std::atomic_bool scrgb_active = false;
static std::atomic_uint32_t logged_stages = 0;

static std::shared_ptr<DeviceData> FindDevice(VkDevice device) {
  std::shared_ptr<DeviceData> result;
  devices.if_contains(device, [&](const auto& entry) { result = entry.second; });
  return result;
}

static VKAPI_ATTR VkResult VKAPI_CALL HookCreateShaderModule(
    VkDevice device, const VkShaderModuleCreateInfo* info, const VkAllocationCallbacks* allocator, VkShaderModule* module) {
  const auto data = FindDevice(device);
  const auto create = (data ? data->create_shader_module : reinterpret_cast<PFN_vkCreateShaderModule>(reshade_get_device_proc_addr(device, "vkCreateShaderModule")));
  if (!create) return VK_ERROR_INITIALIZATION_FAILED;
  const auto result = create(device, info, allocator, module);
  if (result == VK_SUCCESS && data && (info->codeSize == POST_BYTES || info->codeSize == OUTPUT_BYTES)) {
    const auto hash = utils::hash::ComputeCRC32(reinterpret_cast<const std::uint8_t*>(info->pCode), info->codeSize);
    if ((hash == POST && info->codeSize == POST_BYTES) || (hash == OUTPUT && info->codeSize == OUTPUT_BYTES)) {
      const std::unique_lock lock(data->mutex);
      data->shader_hashes[*module] = hash;
    }
  }
  return result;
}

static VKAPI_ATTR void VKAPI_CALL HookDestroyShaderModule(
    VkDevice device, VkShaderModule module, const VkAllocationCallbacks* allocator) {
  const auto data = FindDevice(device);
  const auto destroy = (data ? data->destroy_shader_module : reinterpret_cast<PFN_vkDestroyShaderModule>(reshade_get_device_proc_addr(device, "vkDestroyShaderModule")));
  if (data) {
    const std::unique_lock lock(data->mutex);
    data->shader_hashes.erase(module);
  }
  if (destroy) {
    destroy(device, module, allocator);
  }
}

static VKAPI_ATTR VkResult VKAPI_CALL HookCreateGraphicsPipelines(
    VkDevice device, VkPipelineCache cache, std::uint32_t count, const VkGraphicsPipelineCreateInfo* infos,
    const VkAllocationCallbacks* allocator, VkPipeline* pipelines) {
  const auto data = FindDevice(device);
  const auto create = (data ? data->create_graphics_pipelines : reinterpret_cast<PFN_vkCreateGraphicsPipelines>(reshade_get_device_proc_addr(device, "vkCreateGraphicsPipelines")));
  if (!create) return VK_ERROR_INITIALIZATION_FAILED;
  const auto result = create(device, cache, count, infos, allocator, pipelines);
  if (!data || result != VK_SUCCESS || allocator) return result;

  for (std::uint32_t i = 0; i < count; ++i) {
    const auto& info = infos[i];
    if (!info.pStages || !pipelines[i]) continue;
    for (std::uint32_t j = 0; j < info.stageCount; ++j) {
      const auto& stage = info.pStages[j];
      if (stage.stage != VK_SHADER_STAGE_FRAGMENT_BIT || !stage.module) continue;
      std::uint32_t hash = 0;
      {
        const std::shared_lock lock(data->mutex);
        const auto found = data->shader_hashes.find(stage.module);
        if (found == data->shader_hashes.end()) continue;
        hash = found->second;
      }
      if (!stage.pName || std::strcmp(stage.pName, "main") != 0
          || (stage.pSpecializationInfo && (stage.pSpecializationInfo->mapEntryCount || stage.pSpecializationInfo->dataSize))
          || ((info.flags & VK_PIPELINE_CREATE_DERIVATIVE_BIT) && info.basePipelineIndex != -1)) {
        reshade::log::message(reshade::log::level::warning, "DOOM: unsupported native pipeline, keeping original.");
        continue;
      }
      const bool post = (hash == POST);
      const reshade::api::pipeline_layout layout{reinterpret_cast<std::uint64_t>(info.layout)};
      bool compatible = false;
      utils::pipeline_layout::GetPipelineLayoutData(layout, [&](const auto* record) {
        if (record->layout.handle != layout.handle || record->replacement_layout.handle != layout.handle
            || record->injection_layout.handle != layout.handle || record->injection_index != 1
            || record->injection_register_index != 0 || record->injection_constant_buffer_offset != 0
            || record->failed_injection || record->params.size() != 2 || !MatchesTable(record->params[0], post)
            || record->params[1].type != reshade::api::pipeline_layout_param_type::push_constants) return;
        const auto& pc = record->params[1].push_constants;
        compatible = pc.binding == 0 && pc.dx_register_index == 0 && pc.dx_register_space == 0
                     && pc.count == sizeof(ShaderInjectData) / sizeof(float) && pc.visibility == reshade::api::shader_stage::pixel;
      });
      if (!compatible) {
        reshade::log::message(reshade::log::level::warning, "DOOM: unexpected injected layout, keeping original.");
        continue;
      }

      // ReShade's abstract pipeline recreation loses native state on this engine.
      // Copy while the application's stage arrays and pNext chains are still alive.
      const auto bytes = (post ? __0xF600527E : __0x49CBC37F);
      if (bytes.size() < 20 || bytes.size() % 4 != 0 || bytes[5] != 3 || bytes[6] != 1) {
        reshade::log::message(reshade::log::level::error, "DOOM: expected SPIR-V 1.3. Regenerate the shader embeds.");
        continue;
      }
      std::vector<std::uint32_t> words(bytes.size() / sizeof(std::uint32_t));
      std::memcpy(words.data(), bytes.data(), bytes.size());
      const VkShaderModuleCreateInfo module_info{
          .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
          .codeSize = bytes.size(),
          .pCode = words.data(),
      };
      std::vector<VkPipelineShaderStageCreateInfo> stages(info.pStages, info.pStages + info.stageCount);
      VkShaderModule module = VK_NULL_HANDLE;
      if (data->create_shader_module(device, &module_info, nullptr, &module) != VK_SUCCESS) {
        reshade::log::message(reshade::log::level::error, "DOOM: native fragment module creation failed.");
        continue;
      }
      stages[j].module = module;
      auto variant = info;
      variant.pStages = stages.data();
      VkPipeline replacement = VK_NULL_HANDLE;
      const auto status = create(device, cache, 1, &variant, nullptr, &replacement);
      data->destroy_shader_module(device, module, nullptr);
      if (status != VK_SUCCESS || !replacement) {
        reshade::log::message(reshade::log::level::error, "DOOM: native pipeline creation failed, keeping original.");
        continue;
      }
      const std::unique_lock lock(data->mutex);
      data->variants.emplace(pipelines[i], Variant{.pipeline = replacement, .post = post});
      if (post) {
        ++data->post_count;
      } else {
        ++data->output_count;
      }
    }
  }
  return result;
}

static PFN_vkVoidFunction Intercept(const char* name, PFN_vkVoidFunction downstream) {
  if (!downstream) return nullptr;
  if (std::strcmp(name, "vkCreateShaderModule") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&HookCreateShaderModule);
  if (std::strcmp(name, "vkDestroyShaderModule") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&HookDestroyShaderModule);
  if (std::strcmp(name, "vkCreateGraphicsPipelines") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&HookCreateGraphicsPipelines);
  return downstream;
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL HookGetDeviceProcAddr(VkDevice device, const char* name) {
  if (!name) return nullptr;
  if (std::strcmp(name, "vkGetDeviceProcAddr") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&HookGetDeviceProcAddr);
  return Intercept(name, reshade_get_device_proc_addr(device, name));
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL HookGetInstanceProcAddr(VkInstance instance, const char* name) {
  if (!name) return nullptr;
  if (std::strcmp(name, "vkGetInstanceProcAddr") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&HookGetInstanceProcAddr);
  if (std::strcmp(name, "vkGetDeviceProcAddr") == 0) return reinterpret_cast<PFN_vkVoidFunction>(&HookGetDeviceProcAddr);
  return Intercept(name, reshade_get_instance_proc_addr(instance, name));
}

static void OnInitDevice(reshade::api::device* device) {
  if (device == nullptr
      || device->get_api() != reshade::api::device_api::vulkan) {
    return;
  }
  const auto native = reinterpret_cast<VkDevice>(device->get_native());
  auto data = std::make_shared<DeviceData>();

  data->create_shader_module =
      reinterpret_cast<PFN_vkCreateShaderModule>(
          reshade_get_device_proc_addr(native, "vkCreateShaderModule"));
  data->destroy_shader_module =
      reinterpret_cast<PFN_vkDestroyShaderModule>(
          reshade_get_device_proc_addr(native, "vkDestroyShaderModule"));
  data->create_graphics_pipelines =
      reinterpret_cast<PFN_vkCreateGraphicsPipelines>(
          reshade_get_device_proc_addr(
              native,
              "vkCreateGraphicsPipelines"));
  data->destroy_pipeline =
      reinterpret_cast<PFN_vkDestroyPipeline>(
          reshade_get_device_proc_addr(native, "vkDestroyPipeline"));
  if (data->create_shader_module == nullptr
      || data->destroy_shader_module == nullptr
      || data->create_graphics_pipelines == nullptr
      || data->destroy_pipeline == nullptr) {
    reshade::log::message(
        reshade::log::level::error,
        "DOOM 2016 HDR: native Vulkan pipeline functions are unavailable.");
    return;
  }
  devices.emplace(native, std::move(data));
}

static void OnDestroyDevice(reshade::api::device* device) {
  const auto native = reinterpret_cast<VkDevice>(device->get_native());
  const auto data = FindDevice(native);
  if (!data) return;
  devices.erase(native);
  // ReShade removes the device from its Vulkan dispatch table before this event.
  // Use the still-live device interface for variants that outlived their parents.
  for (const auto& [original, variant] : data->variants) {
    device->destroy_pipeline({reinterpret_cast<std::uint64_t>(variant.pipeline)});
  }
  reshade::log::message(reshade::log::level::info, "DOOM: Vulkan pipeline cleanup complete.");
}

static void OnDestroyPipeline(reshade::api::device* device, reshade::api::pipeline pipeline) {
  const auto native = reinterpret_cast<VkDevice>(device->get_native());
  const auto data = FindDevice(native);
  if (!data) return;
  VkPipeline replacement = VK_NULL_HANDLE;
  {
    const std::unique_lock lock(data->mutex);
    const auto found = data->variants.find(reinterpret_cast<VkPipeline>(pipeline.handle));
    if (found == data->variants.end()) return;
    replacement = found->second.pipeline;
    if (found->second.post) {
      --data->post_count;
    } else {
      --data->output_count;
    }
    data->variants.erase(found);
  }
  // Destruction re-enters this callback, so release the lock first.
  data->destroy_pipeline(native, replacement, nullptr);
}

static void OnBindPipeline(reshade::api::command_list* cmd, reshade::api::pipeline_stage stages, reshade::api::pipeline pipeline) {
  if (stages != reshade::api::pipeline_stage::all_graphics || !pipeline.handle || !scrgb_active.load()) return;
  const auto data = FindDevice(reinterpret_cast<VkDevice>(cmd->get_device()->get_native()));
  if (!data) return;
  Variant selected;
  {
    const std::shared_lock lock(data->mutex);
    if (!data->post_count || !data->output_count) return;
    const auto found = data->variants.find(reinterpret_cast<VkPipeline>(pipeline.handle));
    if (found == data->variants.end()) return;
    selected = found->second;
  }
  cmd->bind_pipeline(stages, {reinterpret_cast<std::uint64_t>(selected.pipeline)});
  const auto bit = (selected.post ? 1u : 2u);
  if ((logged_stages.fetch_or(bit) & bit) == 0) {
    reshade::log::message(reshade::log::level::info, selected.post ? "DOOM: native post-process bound (0xF600527E)." : "DOOM: native scRGB output bound (0x49CBC37F).");
  }
}

}  // namespace renodx::games::doom2016

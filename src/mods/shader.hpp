/*
 * Copyright (C) 2023 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <d3d11.h>
#include <d3d12.h>
#include <dxgi.h>
#include <dxgi1_6.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <span>
#include <sstream>
#include <unordered_map>
#include <vector>

#include <include/reshade.hpp>

#include "../utils/command_action.hpp"
#include "../utils/constants.hpp"
#include "../utils/data.hpp"
#include "../utils/descriptor.hpp"
#include "../utils/device.hpp"
#include "../utils/format.hpp"
#include "../utils/platform.hpp"
#include "../utils/resource.hpp"
#include "../utils/shader.hpp"
#include "../utils/state.hpp"
#include "../utils/swapchain.hpp"

namespace renodx::mods::shader {

namespace internal {
inline bool OnBypassShaderDraw(reshade::api::command_list* cmd_list) { return false; };
}  // namespace internal

struct ViewBinding {
  // On Vulkan, getter results must identify fixed views/buffer ranges for this
  // device's lifetime. Use separate bindings for alternative resources.
  // Resource contents may change with caller-owned GPU synchronization.
  reshade::api::descriptor_type type = static_cast<reshade::api::descriptor_type>(0u);
  uint32_t slot = 0u;
  // Maps directly to the register space on DirectX and descriptor set on Vulkan.
  uint32_t space = 50u;
  std::function<reshade::api::resource_view(reshade::api::command_list*)> get_view = nullptr;
  std::function<std::span<const float>()> get_constants = nullptr;
  std::function<reshade::api::buffer_range(reshade::api::command_list*)> get_constants_range = nullptr;
};

struct CustomShader {
  std::uint32_t crc32;
  std::span<const uint8_t> code;
  int32_t index = -1;
  // return false to abort
  std::function<bool(reshade::api::command_list*)> on_replace = nullptr;
  // return false to abort
  std::function<bool(reshade::api::command_list*)> on_inject = nullptr;
  // return false to abort
  std::function<bool(reshade::api::command_list*)> on_draw = nullptr;
  std::function<void(reshade::api::command_list*)> on_drawn = nullptr;
  std::unordered_map<reshade::api::device_api, std::span<const uint8_t>> code_by_device;
  std::vector<ViewBinding> views = {};
  // Assigned once when registering; indexes this shader's device-owned binding cache.
  size_t binding_slot = 0u;
  // A zero handle uses the usual shader replacement path.
  std::function<reshade::api::pipeline(reshade::api::command_list*)> get_replacement_pipeline = nullptr;
};

using CustomShaders = std::unordered_map<uint32_t, CustomShader>;

template <std::size_t N>
static CustomShaders DefineCustomShaders(const std::pair<uint32_t, CustomShader> (&items)[N]) {
  CustomShaders cs;
  for (const auto& item : items) {
    if (!cs.contains(item.first)) {
      cs.emplace(item.first, item.second);
    }
  }
  return cs;
}

template <std::size_t N>
static CustomShaders DefineCustomShaders(const std::array<std::pair<uint32_t, CustomShader>, N>& items) {
  CustomShaders cs;
  for (const auto& item : items) {
    if (!cs.contains(item.first)) {
      cs.emplace(item.first, item.second);
    }
  }
  return cs;
}

static std::function<bool(reshade::api::command_list*)> invoked_custom_swapchain_shader = nullptr;

inline CustomShader CreateBypassShader(std::uint32_t crc32) {
  CustomShader shader = {};
  shader.crc32 = crc32;
  shader.on_draw = &renodx::mods::shader::internal::OnBypassShaderDraw;
  return shader;
}

inline CustomShader CreateCustomShader(std::uint32_t crc32, std::span<const std::uint8_t> code) {
  CustomShader shader = {};
  shader.crc32 = crc32;
  shader.code = code;
  return shader;
}

inline CustomShader CreateCountedShader(std::uint32_t crc32, std::span<const std::uint8_t> code, int32_t index) {
  auto shader = CreateCustomShader(crc32, code);
  shader.index = index;
  return shader;
}

inline CustomShader CreateSwapchainShader(std::uint32_t crc32, std::span<const std::uint8_t> code) {
  auto shader = CreateCustomShader(crc32, code);
  shader.on_replace = (renodx::mods::shader::invoked_custom_swapchain_shader =
                           &renodx::utils::swapchain::HasBackBufferRenderTarget);
  return shader;
}

inline CustomShader CreateCallbackShader(
    std::uint32_t crc32,
    std::span<const std::uint8_t> code,
    std::function<bool(reshade::api::command_list*)> callback) {
  auto shader = CreateCustomShader(crc32, code);
  shader.on_replace = callback;
  return shader;
}

inline CustomShader CreateDirectXShader(
    std::uint32_t crc32,
    std::span<const std::uint8_t> dx11_code,
    std::span<const std::uint8_t> dx12_code) {
  CustomShader shader = {};
  shader.crc32 = crc32;
  shader.code_by_device = {
      {reshade::api::device_api::d3d11, dx11_code},
      {reshade::api::device_api::d3d12, dx12_code},
  };
  return shader;
}

inline CustomShader CreateOpenGLVulkanShader(
    std::uint32_t crc32,
    std::span<const std::uint8_t> gl_code,
    std::span<const std::uint8_t> vk_code) {
  CustomShader shader = {};
  shader.crc32 = crc32;
  shader.code_by_device = {
      {reshade::api::device_api::opengl, gl_code},
      {reshade::api::device_api::vulkan, vk_code},
  };
  return shader;
}

// clang-format off
#define BypassShaderEntry(__crc32__)               {__crc32__, renodx::mods::shader::CreateBypassShader(__crc32__)}
#define CustomShaderEntry(crc32)                   {crc32, renodx::mods::shader::CreateCustomShader(crc32, __##crc32)}
#define CustomCountedShader(crc32, index)          {crc32, renodx::mods::shader::CreateCountedShader(crc32, __##crc32, index)}
#define CustomSwapchainShader(crc32)               {crc32, renodx::mods::shader::CreateSwapchainShader(crc32, __##crc32)}
#define CustomShaderEntryCallback(crc32, callback) {crc32, renodx::mods::shader::CreateCallbackShader(crc32, __##crc32, callback)}
// clang-format on
#define RENODX_JOIN_MACRO(x, y) x##y
#define CustomDirectXShaders(__crc32__)                       \
  {                                                           \
      __crc32__, renodx::mods::shader::CreateDirectXShader(   \
                     __crc32__,                               \
                     RENODX_JOIN_MACRO(__##__crc32__, _dx11), \
                     RENODX_JOIN_MACRO(__##__crc32__, _dx12))}
#define CustomOpenGLVulkanShaders(__crc32__)                     \
  {                                                              \
      __crc32__, renodx::mods::shader::CreateOpenGLVulkanShader( \
                     __crc32__,                                  \
                     RENODX_JOIN_MACRO(__##__crc32__, _gl),      \
                     RENODX_JOIN_MACRO(__##__crc32__, _vk))}

static thread_local std::vector<std::vector<reshade::api::pipeline_layout_param>> created_params;
static thread_local std::vector<std::vector<std::vector<reshade::api::descriptor_range>>> created_descriptor_ranges;
static thread_local std::unordered_map<uint64_t, std::vector<reshade::api::pipeline_layout_param>> rebuilt_params;
static thread_local std::unordered_map<uint64_t, std::vector<std::vector<reshade::api::descriptor_range>>> rebuilt_descriptor_ranges;

static float* shader_injection = nullptr;
static size_t shader_injection_size = 0;
[[deprecated]] static bool use_pipeline_layout_cloning = false; // Not working
static bool manual_shader_scheduling = false;
static bool force_pipeline_cloning = false;
[[deprecated]] static bool trace_unmodified_shaders = false;  // Deprecated/dead no-op.
static bool allow_multiple_push_constants = false;
static bool push_injections_on_present = false;
static bool revert_constant_buffer_ranges = false;
static bool allow_undersized_shader_injection = true;
static bool use_root_signature_cbv = false;
static float* resource_tag_float = nullptr;
static int32_t expected_constant_buffer_index = -1;
static uint32_t expected_constant_buffer_space = 0;
static uint32_t constant_buffer_offset = 0;
// Alignment of the custom push constant start (in 32-bit values). 0 disables additional alignment.
static uint32_t push_constant_alignment = 4u;
static auto minimum_constant_buffer_stages = reshade::api::shader_stage::pixel | reshade::api::shader_stage::compute;

static renodx::utils::data::ParallelNodeHashMap<uint32_t, CustomShader> custom_shaders;

static std::unordered_map<uint32_t, uint32_t> counted_shaders;

// Return false to abort
static bool (*on_create_pipeline_layout)(reshade::api::device*, std::span<reshade::api::pipeline_layout_param>) = nullptr;
static bool (*on_init_pipeline_layout)(reshade::api::device*, reshade::api::pipeline_layout, std::span<const reshade::api::pipeline_layout_param>) = nullptr;

static bool using_custom_replace = false;
static bool using_custom_inject = false;
static bool using_counted_shaders = false;

struct __declspec(uuid("94ffc3b1-fec0-40a9-b5f1-e3f2c563cf63")) DeviceData {
  bool use_pipeline_layout_cloning = false;
  // bool force_pipeline_cloning = false;
  int32_t expected_constant_buffer_index = -1;
  uint32_t expected_constant_buffer_space = 0;
  std::vector<std::vector<reshade::api::descriptor_range>> injected_descriptor_range_groups;
  std::vector<reshade::api::pipeline_layout_param> injected_descriptor_params;
  reshade::api::resource shared_buffer_range_resource = {0u};
  reshade::api::buffer_range root_signature_buffer_range = {};
  struct RootSignatureBufferState {
    utils::platform::SharedMutex mutex;
    std::once_flag init;
    std::atomic_bool ready = false;
  } root_signature_buffer_state;
  struct VulkanBindingPlan {
    std::once_flag init;
    bool initialized = false;
    struct Binding {
      uint32_t view_index = 0u;
      uint32_t layout_param = 0u;
      uint32_t binding = 0u;
    };
    renodx::utils::cross_addon::vector<Binding> bindings;
    renodx::utils::cross_addon::vector<reshade::api::descriptor_table> tables;
    std::function<bool(reshade::api::command_list*, reshade::api::pipeline_layout, reshade::api::shader_stage)> bind;
  };
  renodx::utils::cross_addon::vector<std::shared_ptr<VulkanBindingPlan>> vulkan_binding_slots;
};

static void OnInitDevice(reshade::api::device* device) {
  std::stringstream s;
  s << "mods::shader::OnInitDevice(";
  s << reinterpret_cast<uintptr_t>(device);
  s << ")";
  reshade::log::message(reshade::log::level::info, s.str().c_str());

  auto* data = renodx::utils::data::Create<DeviceData>(device);
  data->expected_constant_buffer_index = expected_constant_buffer_index;
  data->injected_descriptor_range_groups.clear();
  data->injected_descriptor_params.clear();

  const auto device_api = device->get_api();
  {
    constexpr uint64_t alignment = D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT;
    struct InitialConstantsRange {
      ViewBinding* view_binding;
      std::span<const float> constants;
      uint64_t offset;
      uint64_t size;
    };
    std::vector<InitialConstantsRange> initial_constants_ranges;
    uint64_t constants_buffer_size = 0u;
    for (auto& [shader_hash, custom_shader] : custom_shaders) {
      (void)shader_hash;
      for (auto& view_binding : custom_shader.views) {
        if (view_binding.type != reshade::api::descriptor_type::constant_buffer
            || view_binding.get_constants == nullptr
            || view_binding.get_constants_range != nullptr) {
          continue;
        }

        const auto initial_constants = view_binding.get_constants();
        if (initial_constants.empty()) continue;
        const uint64_t size = (initial_constants.size_bytes() + alignment - 1u) & ~(alignment - 1u);
        initial_constants_ranges.push_back({
            .view_binding = &view_binding,
            .constants = initial_constants,
            .offset = constants_buffer_size,
            .size = size,
        });
        constants_buffer_size += size;
      }
    }

    if (constants_buffer_size != 0u) {
      const reshade::api::resource_desc desc(
          constants_buffer_size,
          reshade::api::memory_heap::cpu_to_gpu,
          reshade::api::resource_usage::constant_buffer);
      if (device->create_resource(
              desc,
              nullptr,
              reshade::api::resource_usage::constant_buffer,
              &data->shared_buffer_range_resource)) {
        void* mapped_data = nullptr;
        if (device->map_buffer_region(
                data->shared_buffer_range_resource,
                0u,
                constants_buffer_size,
                reshade::api::map_access::write_only,
                &mapped_data)) {
          for (const auto& initial_range : initial_constants_ranges) {
            std::memcpy(
                static_cast<uint8_t*>(mapped_data) + initial_range.offset,
                initial_range.constants.data(),
                initial_range.constants.size_bytes());
            const reshade::api::buffer_range range = {
                .buffer = data->shared_buffer_range_resource,
                .offset = initial_range.offset,
                .size = initial_range.size,
            };
            initial_range.view_binding->get_constants_range =
              [get_constants = initial_range.view_binding->get_constants,
               range,
               buffer_mutex = std::make_shared<utils::platform::Mutex>()](
                reshade::api::command_list* cmd_list) -> reshade::api::buffer_range {
              const std::unique_lock lock(*buffer_mutex);
              const auto constants = get_constants();
              if (constants.empty() || constants.size_bytes() > range.size) {
                reshade::log::message(reshade::log::level::error, "mods::shader(constants upload size invalid)");
                return {};
              }

              void* mapped_data = nullptr;
              auto* device = cmd_list->get_device();
              if (!device->map_buffer_region(
                      range.buffer,
                      range.offset,
                      constants.size_bytes(),
                      reshade::api::map_access::write_only,
                      &mapped_data)) {
                reshade::log::message(reshade::log::level::error, "mods::shader(constants upload mapping failed)");
                return {};
              }
              std::memcpy(mapped_data, constants.data(), constants.size_bytes());
              device->unmap_buffer_region(range.buffer);
              return range;
            };
          }
          device->unmap_buffer_region(data->shared_buffer_range_resource);
        } else {
          reshade::log::message(
              reshade::log::level::error,
              "mods::shader::OnInitDevice(failed to map shared constants buffer)");
          device->destroy_resource(data->shared_buffer_range_resource);
          data->shared_buffer_range_resource = {0u};
        }
      } else {
        reshade::log::message(
            reshade::log::level::error,
            "mods::shader::OnInitDevice(failed to create shared constants buffer)");
      }
    }
  }

  if (device_api == reshade::api::device_api::d3d12) {
    constexpr uint64_t alignment = D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT;
    if (use_root_signature_cbv && shader_injection != nullptr && shader_injection_size != 0u) {
      assert(expected_constant_buffer_index >= 0);
      const uint64_t size = ((shader_injection_size * sizeof(float)) + alignment - 1u) & ~(alignment - 1u);
      for (auto& [shader_hash, custom_shader] : custom_shaders) {
        (void)shader_hash;
        const auto existing_binding = std::ranges::find_if(
            custom_shader.views,
            [](const ViewBinding& view_binding) {
              return view_binding.type == reshade::api::descriptor_type::constant_buffer
                     && view_binding.slot == static_cast<uint32_t>(expected_constant_buffer_index)
                     && view_binding.space == expected_constant_buffer_space;
            });
        if (existing_binding == custom_shader.views.end()) {
          custom_shader.views.push_back({
              .type = reshade::api::descriptor_type::constant_buffer,
              .slot = static_cast<uint32_t>(expected_constant_buffer_index),
              .space = expected_constant_buffer_space,
              .get_constants_range = [size](reshade::api::command_list* cmd_list) {
                auto* data = utils::data::Get<DeviceData>(cmd_list->get_device());
                std::call_once(data->root_signature_buffer_state.init, [data, size, cmd_list]() {
                  // init_device runs inside ReShade's device-creation lock. Allocate only at first use.
                  auto* device = cmd_list->get_device();
                  reshade::api::resource buffer = {0u};
                  if (!device->create_resource(
                          reshade::api::resource_desc(
                              size,
                              reshade::api::memory_heap::cpu_to_gpu,
                              reshade::api::resource_usage::constant_buffer),
                          nullptr,
                          reshade::api::resource_usage::constant_buffer,
                          &buffer)) {
                    reshade::log::message(reshade::log::level::error,
                                          "mods::shader(failed to create root-signature constants buffer)");
                    assert(false && "root-signature constants buffer creation failed");
                    return;
                  }
                  void* mapped_data = nullptr;
                  if (!device->map_buffer_region(
                          buffer, 0u, size, reshade::api::map_access::write_only, &mapped_data)) {
                    reshade::log::message(reshade::log::level::error,
                                          "mods::shader(failed to map root-signature constants buffer)");
                    device->destroy_resource(buffer);
                    assert(false && "root-signature constants buffer mapping failed");
                    return;
                  }
                  std::memcpy(mapped_data, shader_injection, shader_injection_size * sizeof(float));
                  device->unmap_buffer_region(buffer);
                  data->root_signature_buffer_range = {
                      .buffer = buffer,
                      .offset = 0u,
                      .size = size,
                  };
                  // Present observes the immutable range only after the initial upload completes.
                  data->root_signature_buffer_state.ready.store(true, std::memory_order_release);
                });
                return data->root_signature_buffer_range;
              },
          });
        }
      }
    }
  }
  if (device_api == reshade::api::device_api::vulkan) {
    std::map<std::pair<uint32_t, uint32_t>, reshade::api::descriptor_range> descriptor_ranges_by_binding;
    uint32_t max_space = 0u;
    data->vulkan_binding_slots.resize(custom_shaders.size());

    for (const auto& [shader_hash, custom_shader] : custom_shaders) {
      (void)shader_hash;
      if (!custom_shader.views.empty()) {
        auto& slot = data->vulkan_binding_slots[custom_shader.binding_slot];
        slot = std::allocate_shared<DeviceData::VulkanBindingPlan>(
            utils::cross_addon::allocator<DeviceData::VulkanBindingPlan>{});
        auto& plan = *slot;
        for (uint32_t index = 0u; index < custom_shader.views.size(); ++index) {
          plan.bindings.push_back({
              .view_index = index,
              .layout_param = custom_shader.views[index].space,
              .binding = custom_shader.views[index].slot,
          });
        }
        std::ranges::sort(plan.bindings, [&custom_shader](const auto& lhs, const auto& rhs) {
          const auto& first = custom_shader.views[lhs.view_index];
          const auto& second = custom_shader.views[rhs.view_index];
          if (first.space != second.space) return first.space < second.space;
          if (first.type != second.type) return first.type < second.type;
          return first.slot < second.slot;
        });
        plan.tables.resize(plan.bindings.back().layout_param + 1u);
        plan.bind = [prepared = slot.get(), shader = &custom_shader](
                        reshade::api::command_list* cmd_list,
                        reshade::api::pipeline_layout layout,
                        reshade::api::shader_stage stages) {
          static thread_local std::vector<reshade::api::resource_view> views;
          static thread_local std::vector<reshade::api::buffer_range> constants;
          views.resize(prepared->bindings.size());
          constants.resize(prepared->bindings.size());
          for (size_t index = 0u; index < prepared->bindings.size(); ++index) {
            const auto& binding = shader->views[prepared->bindings[index].view_index];
            if (binding.type == reshade::api::descriptor_type::constant_buffer) {
              constants[index] = binding.get_constants_range(cmd_list);
              if (constants[index].buffer.handle != 0u) continue;
            } else {
              views[index] = binding.get_view(cmd_list);
              if (views[index].handle != 0u) continue;
            }
            reshade::log::message(reshade::log::level::error, "mods::shader(custom binding returned null)");
            assert(false && "custom binding returned null");
            return false;
          }
          std::call_once(prepared->init, [&]() {
            auto* device = cmd_list->get_device();
            std::vector<reshade::api::descriptor_table_update> updates(prepared->bindings.size());
            size_t first = 0u;
            while (first < prepared->bindings.size()) {
              const auto layout_param = prepared->bindings[first].layout_param;
              auto& table = prepared->tables[layout_param];
              if (!device->allocate_descriptor_table(layout, layout_param, &table)) {
                reshade::log::message(reshade::log::level::error, "mods::shader(descriptor table allocation failed)");
                assert(false && "custom shader descriptor table allocation failed");
                return;
              }
              size_t end = first;
              while (end < prepared->bindings.size() && prepared->bindings[end].layout_param == layout_param) {
                const auto& packed = prepared->bindings[end];
                const auto type = shader->views[packed.view_index].type;
                updates[end - first] = {
                    .table = table,
                    .binding = packed.binding,
                    .count = 1u,
                    .type = type,
                    .descriptors = (type == reshade::api::descriptor_type::constant_buffer
                                        ? static_cast<const void*>(&constants[end])
                                        : static_cast<const void*>(&views[end])),
                };
                ++end;
              }
              device->update_descriptor_tables(static_cast<uint32_t>(end - first), updates.data());
              first = end;
            }
            prepared->initialized = true;
          });
          if (!prepared->initialized) return false;
          for (uint32_t index = 0u; index < prepared->tables.size(); ++index) {
            if (prepared->tables[index].handle == 0u) continue;
            cmd_list->bind_descriptor_tables(stages, layout, index, 1u, &prepared->tables[index]);
          }
          return true;
        };
      }
      for (const auto& view_binding : custom_shader.views) {
        const bool is_constant_buffer = view_binding.type == reshade::api::descriptor_type::constant_buffer;
        assert(is_constant_buffer == (view_binding.get_constants != nullptr || view_binding.get_constants_range != nullptr));
        assert(is_constant_buffer == (view_binding.get_view == nullptr));

        const auto key = std::make_pair(view_binding.space, view_binding.slot);
        auto range_it = descriptor_ranges_by_binding.find(key);

        if (range_it == descriptor_ranges_by_binding.end()) {
          descriptor_ranges_by_binding[key] = {
              .binding = view_binding.slot,
              .dx_register_index = view_binding.slot,
              .dx_register_space = view_binding.space,
              .count = 1u,
              .visibility = reshade::api::shader_stage::all,
              .array_size = 1u,
              .type = view_binding.type,
          };
        } else if (range_it->second.type != view_binding.type) {
          std::stringstream error;
          error << "mods::shader::OnInitDevice(";
          error << "Conflicting Vulkan descriptor types at set " << view_binding.space;
          error << ", binding " << view_binding.slot;
          error << ")";
          reshade::log::message(reshade::log::level::error, error.str().c_str());
          data->injected_descriptor_range_groups.clear();
          data->injected_descriptor_params.clear();
          return;
        }

        max_space = std::max(max_space, view_binding.space);
      }
    }

    if (!descriptor_ranges_by_binding.empty()) {
      data->injected_descriptor_range_groups.resize(max_space + 1);
      for (auto& [key, range] : descriptor_ranges_by_binding) {
        data->injected_descriptor_range_groups[key.first].push_back(range);
      }

      data->injected_descriptor_params.reserve(max_space + 1);
      for (uint32_t set = 0; set <= max_space; ++set) {
        const auto& ranges = data->injected_descriptor_range_groups[set];
        if (ranges.empty()) {
          data->injected_descriptor_params.emplace_back(
              static_cast<uint32_t>(0u),
              static_cast<const reshade::api::descriptor_range*>(nullptr));
        } else {
          data->injected_descriptor_params.emplace_back(static_cast<uint32_t>(ranges.size()), ranges.data());
        }
      }
    }
    data->use_pipeline_layout_cloning = use_pipeline_layout_cloning;
    data->expected_constant_buffer_space = expected_constant_buffer_space;
    return;
  }

  std::vector<reshade::api::descriptor_range> ranges;
  for (const auto& [shader_hash, custom_shader] : custom_shaders) {
    (void)shader_hash;
    for (const auto& view_binding : custom_shader.views) {
      const bool is_constant_buffer = view_binding.type == reshade::api::descriptor_type::constant_buffer;
      assert(is_constant_buffer == (view_binding.get_constants != nullptr || view_binding.get_constants_range != nullptr));
      assert(is_constant_buffer == (view_binding.get_view == nullptr));

      auto range_it = std::ranges::find_if(
          ranges,
          [&](const reshade::api::descriptor_range& range) {
            return range.type == view_binding.type
                   && range.dx_register_space == view_binding.space;
          });

      if (range_it == ranges.end()) {
        ranges.push_back({
            .binding = 0u,
            .dx_register_index = view_binding.slot,
            .dx_register_space = view_binding.space,
            .count = 1u,
            .visibility = reshade::api::shader_stage::all,
            .array_size = 1u,
            .type = view_binding.type,
        });
        continue;
      }

      const uint32_t min_slot = std::min(range_it->dx_register_index, view_binding.slot);
      const uint32_t max_slot = std::max(
          range_it->dx_register_index + range_it->count - 1u,
          view_binding.slot);
      range_it->dx_register_index = min_slot;
      range_it->count = max_slot - min_slot + 1u;
    }
  }

  std::ranges::sort(
      ranges,
      [](const reshade::api::descriptor_range& lhs, const reshade::api::descriptor_range& rhs) {
        if (lhs.type != rhs.type) return lhs.type < rhs.type;
        if (lhs.dx_register_space != rhs.dx_register_space) return lhs.dx_register_space < rhs.dx_register_space;
        return lhs.dx_register_index < rhs.dx_register_index;
      });

  uint32_t binding = 0u;
  for (auto& range : ranges) {
    range.binding = binding;
    binding += range.count;
  }

  if (!ranges.empty()) {
    if (ranges.size() > 1u) {
      data->injected_descriptor_range_groups.resize(1);
      data->injected_descriptor_range_groups[0] = ranges;
      reshade::api::pipeline_layout_param descriptor_param = {};
      descriptor_param.type = reshade::api::pipeline_layout_param_type::push_descriptors_with_ranges;
      descriptor_param.descriptor_table.count = static_cast<uint32_t>(ranges.size());
      descriptor_param.descriptor_table.ranges = data->injected_descriptor_range_groups[0].data();
      data->injected_descriptor_params.emplace_back(descriptor_param);
    } else {
      data->injected_descriptor_range_groups.resize(1);
      data->injected_descriptor_range_groups[0] = ranges;
      data->injected_descriptor_params.emplace_back(reshade::api::pipeline_layout_param(
          reshade::api::descriptor_range{
              .binding = 0,
              .dx_register_index = ranges.front().dx_register_index,
              .dx_register_space = ranges.front().dx_register_space,
              .count = binding,
              .visibility = reshade::api::shader_stage::all,
              .array_size = 1,
              .type = ranges.front().type,
          }));
    }
  }
  switch (device->get_api()) {
    case reshade::api::device_api::vulkan:
    case reshade::api::device_api::d3d12:
      data->use_pipeline_layout_cloning = use_pipeline_layout_cloning;
      data->expected_constant_buffer_space = expected_constant_buffer_space;
      break;
    default:
      // Guard against unsupported APIs
      break;
  }
}

static void OnDestroyDevice(reshade::api::device* device) {
  std::stringstream s;
  s << "mods::shader::OnDestroyDevice(";
  s << reinterpret_cast<uintptr_t>(device);
  s << ")";
  reshade::log::message(reshade::log::level::info, s.str().c_str());
  if (auto* data = renodx::utils::data::Get<DeviceData>(device); data != nullptr) {
    for (const auto& slot : data->vulkan_binding_slots) {
      if (slot == nullptr) continue;
      for (const auto& table : slot->tables) {
        if (table.handle == 0u) continue;
        device->free_descriptor_tables(1u, &table);
      }
    }
    if (data->shared_buffer_range_resource.handle != 0u) {
      device->destroy_resource(data->shared_buffer_range_resource);
    }
    if (data->root_signature_buffer_range.buffer.handle != 0u) {
      device->destroy_resource(data->root_signature_buffer_range.buffer);
    }
  }
  device->destroy_private_data<DeviceData>();
}

static bool MergeVulkanDescriptorParameters(
    const std::vector<reshade::api::pipeline_layout_param>& injected_params,
    const std::vector<uint32_t>& existing_set_param_indexes,
    std::vector<reshade::api::pipeline_layout_param>& params,
    std::vector<std::vector<reshade::api::descriptor_range>>& descriptor_ranges) {
  assert(params.size() == descriptor_ranges.size());
  const auto existing_sets = static_cast<uint32_t>(existing_set_param_indexes.size());
  for (uint32_t set_index = 0; set_index < injected_params.size() && set_index < existing_sets; ++set_index) {
    const auto& injected_param = injected_params[set_index];
    if (injected_param.descriptor_table.count == 0u) continue;

    const auto original_param_index = existing_set_param_indexes[set_index];
    auto& original_param = params[original_param_index];

    if (original_param.type == reshade::api::pipeline_layout_param_type::descriptor_table
        && injected_param.type == reshade::api::pipeline_layout_param_type::descriptor_table) {
      auto& merged_ranges = descriptor_ranges[original_param_index];
      if (original_param.descriptor_table.count != 0u) {
        merged_ranges.assign(
            original_param.descriptor_table.ranges,
            original_param.descriptor_table.ranges + original_param.descriptor_table.count);
      }

      for (uint32_t injected_range_index = 0u;
           injected_range_index < injected_param.descriptor_table.count;
           ++injected_range_index) {
        const auto& injected_range = injected_param.descriptor_table.ranges[injected_range_index];
        assert(injected_range.count == 1u && injected_range.array_size == 1u);
        if (injected_range.count != 1u || injected_range.array_size != 1u) return false;

        bool binding_exists = false;
        bool binding_conflict = false;
        for (auto& original_range : merged_ranges) {
          if (original_range.count == 0u) continue;
          const auto original_last_binding = original_range.count == UINT32_MAX
                                                 ? UINT32_MAX
                                                 : original_range.binding
                                                       + original_range.count
                                                       - original_range.array_size;
          if (injected_range.binding < original_range.binding
              || injected_range.binding > original_last_binding) {
            continue;
          }
          if (original_range.type != injected_range.type) {
            binding_conflict = true;
            break;
          }
          original_range.visibility |= injected_range.visibility;
          binding_exists = true;
          break;
        }

        if (binding_conflict) {
          // Descriptor requirements are shared by all custom shaders, so an unrelated shader may
          // conflict with the current pipeline layout. Preserve the game's set and continue with
          // later sets instead of making descriptor injection depend on pipeline layout order.
          merged_ranges.clear();
          break;
        }

        if (!binding_exists) {
          merged_ranges.push_back(injected_range);
        }
      }

      if (merged_ranges.empty()) continue;

      std::ranges::sort(
          merged_ranges,
          [](const auto& lhs, const auto& rhs) { return lhs.binding < rhs.binding; });
      original_param.descriptor_table.count = static_cast<uint32_t>(merged_ranges.size());
      original_param.descriptor_table.ranges = merged_ranges.data();
      continue;
    }

    // Preserve the known-working RenoVK behavior for incompatible parameter types too.
  }
  return true;
}

static std::vector<uint32_t> GetVulkanDescriptorSetParamIndexes(
    const reshade::api::pipeline_layout_param* params,
    uint32_t param_count) {
  std::vector<uint32_t> indexes;
  indexes.reserve(param_count);
  for (uint32_t param_index = 0; param_index < param_count; ++param_index) {
    if (params[param_index].type != reshade::api::pipeline_layout_param_type::push_constants) {
      indexes.push_back(param_index);
    }
  }
  return indexes;
}

// Shader Injection
static bool OnCreatePipelineLayout(
    reshade::api::device* device,
    uint32_t& param_count,
    reshade::api::pipeline_layout_param*& params) {
  uint32_t cbv_index = 0;
  uint32_t pc_count = 0;
  uint32_t pdss_index = -1;
  uint32_t dword_count = 0;
  uint32_t vk_pc_offset = 0;
  if (param_count == 0) {
    std::stringstream s;
    s << "mods::shader::OnCreatePipelineLayout(";
    s << "Skipping empty pipeline layout creation";
    s << ")";
    reshade::log::message(reshade::log::level::debug, s.str().c_str());
    return false;
  }
  if (param_count == -1) {
    std::stringstream s;
    s << "mods::shader::OnCreatePipelineLayout(";
    s << "Wrong param count: " << param_count;
    s << ")";
    reshade::log::message(reshade::log::level::debug, s.str().c_str());
    return false;
  }

  if (on_create_pipeline_layout != nullptr) {
    if (!on_create_pipeline_layout(device, {params, param_count})) return false;
  }

  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) {
    std::stringstream s;
    s << "mods::shader::OnCreatePipelineLayout(";
    s << "Device data not found on ";
    s << PRINT_PTR(std::uintptr_t(device));
    s << ")";
    reshade::log::message(reshade::log::level::error, s.str().c_str());
    return false;
  }

  auto device_api = device->get_api();
  bool is_dx = (device_api == reshade::api::device_api::d3d9
                || device_api == reshade::api::device_api::d3d11
                || device_api == reshade::api::device_api::d3d12);
  bool is_vulkan = device_api == reshade::api::device_api::vulkan;

  // Track existing push constant range (for Vulkan) so we can extend it
  int32_t vk_expand_pc_index = -1;
  // all shader stages include properietary stages (e.g. Huawei)
  auto pc_unused_stages = is_vulkan ? minimum_constant_buffer_stages : reshade::api::shader_stage::all;
  auto found_full_stage_pc_match = false;

  auto scan_vulkan_pc = [&](const reshade::api::pipeline_layout_param& param, uint32_t param_index) {
    if (!found_full_stage_pc_match) {
      const auto& current_visibility = param.push_constants.visibility;
      // pc param has all relevant stages
      found_full_stage_pc_match = renodx::utils::bitwise::HasFlag(current_visibility, minimum_constant_buffer_stages);

      pc_unused_stages = renodx::utils::bitwise::UnsetFlag(pc_unused_stages, current_visibility);
      // TODO(Ritsu): Handle multiple PCs with single flags (e.g. PC0 compute only, PC1 pixel only)
      // If a pipeline has at least one of the stages
      if (found_full_stage_pc_match || renodx::utils::bitwise::HasAnyFlag(current_visibility, minimum_constant_buffer_stages)) {
        vk_expand_pc_index = param_index;
      }
    }
  };

  for (uint32_t param_index = 0; param_index < param_count; ++param_index) {
    const auto& param = params[param_index];
    if (is_dx && param.type == reshade::api::pipeline_layout_param_type::descriptor_table) {
      if (device_api == reshade::api::device_api::d3d12
          && param.descriptor_table.count != 0u
          && param.descriptor_table.ranges[0].count != 0u) {
        dword_count += 1u;
      }
      for (uint32_t range_index = 0; range_index < param.descriptor_table.count; ++range_index) {
        const auto& range = param.descriptor_table.ranges[range_index];
        if (range.type == reshade::api::descriptor_type::constant_buffer) {
          if (
              range.dx_register_space == data->expected_constant_buffer_space
              && cbv_index < range.dx_register_index + range.count) {
            cbv_index = range.dx_register_index + range.count;
          }
        }
      }
    } else if (param.type == reshade::api::pipeline_layout_param_type::push_constants) {
      pc_count++;
      if (is_dx
          && param.push_constants.dx_register_space == data->expected_constant_buffer_space
          && cbv_index < param.push_constants.dx_register_index + param.push_constants.count) {
        cbv_index = param.push_constants.dx_register_index + param.push_constants.count;
      } else if (is_vulkan) {
        vk_pc_offset = std::max(
            vk_pc_offset,
            param.push_constants.binding + param.push_constants.count);
        scan_vulkan_pc(param, param_index);
      } else {
        dword_count += param.push_constants.count;
      }
    } else if (is_dx && param.type == reshade::api::pipeline_layout_param_type::push_descriptors) {
      if (device_api == reshade::api::device_api::d3d12) {
        if (param.push_descriptors.count != 0u) {
          if (param.push_descriptors.count == 1u && param.push_descriptors.binding == 0u) {
            switch (param.push_descriptors.type) {
              case reshade::api::descriptor_type::constant_buffer:
              case reshade::api::descriptor_type::buffer_shader_resource_view:
              case reshade::api::descriptor_type::buffer_unordered_access_view:
              case reshade::api::descriptor_type::acceleration_structure:
                dword_count += 2u;
                break;
              default:
                dword_count += 1u;
                break;
            }
          } else {
            dword_count += 1u;
          }
        }
      } else {
        dword_count += 2u;
      }
      if (param.push_descriptors.type == reshade::api::descriptor_type::constant_buffer) {
        if (
            param.push_descriptors.dx_register_space == data->expected_constant_buffer_space
            && cbv_index < param.push_descriptors.dx_register_index + param.push_descriptors.count) {
          cbv_index = param.push_descriptors.dx_register_index + param.push_descriptors.count;
        }
      }
    } else if (is_dx && param.type == reshade::api::pipeline_layout_param_type::descriptor_table_with_static_samplers) {
      if (device_api == reshade::api::device_api::d3d12) {
        if (param.descriptor_table_with_static_samplers.count != 0u
            && param.descriptor_table_with_static_samplers.ranges[0].count != 0u) {
          for (uint32_t range_index = 0; range_index < param.descriptor_table_with_static_samplers.count; ++range_index) {
            const auto& range = param.descriptor_table_with_static_samplers.ranges[range_index];
            if (range.count == 0u) continue;
            if (range.type == reshade::api::descriptor_type::sampler && range.static_samplers != nullptr) continue;
            dword_count += 1u;
            break;
          }
        }
      } else {
        dword_count += 1u;
      }
      for (uint32_t range_index = 0; range_index < param.descriptor_table_with_static_samplers.count; ++range_index) {
        const auto& range = param.descriptor_table_with_static_samplers.ranges[range_index];
        if (range.type == reshade::api::descriptor_type::constant_buffer) {
          if (
              range.dx_register_space == data->expected_constant_buffer_space
              && cbv_index < range.dx_register_index + range.count) {
            cbv_index = range.dx_register_index + range.count;
          }
        }
      }
    } else if (is_dx && param.type == reshade::api::pipeline_layout_param_type::push_descriptors_with_static_samplers) {
      const bool static_sampler_param = param.descriptor_table_with_static_samplers.count != 0u
                                        && param.descriptor_table_with_static_samplers.ranges[0].static_samplers != nullptr;
      if (static_sampler_param && pdss_index == -1) pdss_index = param_index;
      if (static_sampler_param) {
        // Static samplers are not root parameters and do not count against the D3D12 root signature DWORD budget.
      } else if (device_api == reshade::api::device_api::d3d12) {
        if (param.descriptor_table_with_static_samplers.count != 0u
            && param.descriptor_table_with_static_samplers.ranges[0].count != 0u) {
          if (param.descriptor_table_with_static_samplers.count == 1u
              && param.descriptor_table_with_static_samplers.ranges[0].count == 1u
              && param.descriptor_table_with_static_samplers.ranges[0].binding == 0u) {
            switch (param.descriptor_table_with_static_samplers.ranges[0].type) {
              case reshade::api::descriptor_type::constant_buffer:
              case reshade::api::descriptor_type::buffer_shader_resource_view:
              case reshade::api::descriptor_type::buffer_unordered_access_view:
              case reshade::api::descriptor_type::acceleration_structure:
                dword_count += 2u;
                break;
              default:
                dword_count += 1u;
                break;
            }
          } else {
            for (uint32_t range_index = 0; range_index < param.descriptor_table_with_static_samplers.count; ++range_index) {
              const auto& range = param.descriptor_table_with_static_samplers.ranges[range_index];
              if (range.count == 0u) continue;
              if (range.type == reshade::api::descriptor_type::sampler && range.static_samplers != nullptr) continue;
              dword_count += 1u;
              break;
            }
          }
        }
      } else {
        dword_count += 2;
      }
      for (uint32_t range_index = 0; range_index < param.descriptor_table_with_static_samplers.count; ++range_index) {
        auto range = param.descriptor_table_with_static_samplers.ranges[range_index];
        if (range.type == reshade::api::descriptor_type::constant_buffer) {
          if (
              range.dx_register_space == data->expected_constant_buffer_space
              && cbv_index < range.dx_register_index + range.count) {
            cbv_index = range.dx_register_index + range.count;
          }
        }
      }
    }
  }

  if (is_dx) {
    if (data->expected_constant_buffer_index != -1 && cbv_index > data->expected_constant_buffer_index) {
      std::stringstream s;
      s << "mods::shader::OnCreatePipelineLayout(";
      s << "Pipeline layout index mismatch, actual: " << cbv_index;
      s << ", expected: " << data->expected_constant_buffer_index;
      s << ")";
      reshade::log::message(reshade::log::level::debug, s.str().c_str());
      return false;
    }
    if (data->expected_constant_buffer_index != -1) {
      cbv_index = data->expected_constant_buffer_index;
    }
  }

  const bool expand_vulkan_push_constants = is_vulkan && vk_expand_pc_index != -1 && found_full_stage_pc_match;
  const bool has_push_constant_injection = shader_injection_size != 0u
                                           && (!use_root_signature_cbv || device_api != reshade::api::device_api::d3d12);

  if (has_push_constant_injection && pc_count != 0 && !allow_multiple_push_constants && !expand_vulkan_push_constants) {
    std::stringstream s;
    s << "mods::shader::OnCreatePipelineLayout(";
    s << "Pipeline layout already has push constants: " << pc_count;
    if (is_dx) {
      s << " with cbv_index: " << cbv_index;
    }
    s << ")";
    reshade::log::message(reshade::log::level::warning, s.str().c_str());
    return false;
  }

  auto descriptor_type = static_cast<reshade::api::descriptor_type>(0u);
  int32_t descriptor_register_index = 0;
  uint32_t descriptor_register_space = 50u;
  uint32_t descriptor_count = 0u;
  const reshade::api::descriptor_range* descriptor_ranges = nullptr;
  uint32_t descriptor_range_count = 0u;
  const bool has_descriptor_injection = data != nullptr && !data->injected_descriptor_params.empty();

  if (has_descriptor_injection && !is_vulkan) {
    descriptor_ranges = data->injected_descriptor_range_groups[0].data();
    descriptor_range_count = static_cast<uint32_t>(data->injected_descriptor_range_groups[0].size());
    descriptor_type = data->injected_descriptor_range_groups[0].front().type;
    descriptor_register_index = static_cast<int32_t>(data->injected_descriptor_range_groups[0].front().dx_register_index);
    descriptor_register_space = data->injected_descriptor_range_groups[0].front().dx_register_space;
    for (const auto& range : data->injected_descriptor_range_groups[0]) {
      descriptor_count += range.count;
    }
  }
  const auto* injected_descriptor_param = has_descriptor_injection && !is_vulkan ? data->injected_descriptor_params.data() : nullptr;
  assert(!has_descriptor_injection || injected_descriptor_param != nullptr || (is_vulkan && has_descriptor_injection));

  uint32_t existing_set_count = 0u;
  if (is_vulkan && has_descriptor_injection) {
    for (uint32_t param_index = 0; param_index < param_count; ++param_index) {
      if (params[param_index].type != reshade::api::pipeline_layout_param_type::push_constants) {
        existing_set_count++;
      }
    }
  }

  uint32_t added_descriptor_param_count = 0u;
  if (has_descriptor_injection) {
    if (is_vulkan) {
      added_descriptor_param_count = data->injected_descriptor_params.size() > existing_set_count
                                         ? static_cast<uint32_t>(data->injected_descriptor_params.size() - existing_set_count)
                                         : 0u;
    } else {
      added_descriptor_param_count = 1u;
    }
  }
  const uint32_t added_params =
      (has_push_constant_injection && !expand_vulkan_push_constants ? 1u : 0u)
      + added_descriptor_param_count;
  if (!has_descriptor_injection && added_params == 0u && !expand_vulkan_push_constants) {
    return false;
  }

  const uint32_t old_count = param_count;
  const uint32_t new_count = old_count + added_params;
  std::vector<reshade::api::pipeline_layout_param> new_params(new_count);
  std::vector<std::vector<reshade::api::descriptor_range>> new_descriptor_ranges(new_count);

  uint32_t injection_index = old_count;
  uint32_t descriptor_injection_index = old_count;
  uint32_t insert_index = old_count;
  uint32_t descriptor_injection_cost = 0u;
  uint32_t constant_injection_cost = 0u;
  if (has_descriptor_injection && !is_vulkan) {
    const auto descriptor_param = *injected_descriptor_param;
    if (device_api == reshade::api::device_api::d3d12) {
      if (descriptor_param.type == reshade::api::pipeline_layout_param_type::push_descriptors
          && descriptor_param.push_descriptors.count != 0u) {
        if (descriptor_param.push_descriptors.count == 1u && descriptor_param.push_descriptors.binding == 0u) {
          switch (descriptor_param.push_descriptors.type) {
            case reshade::api::descriptor_type::constant_buffer:
            case reshade::api::descriptor_type::buffer_shader_resource_view:
            case reshade::api::descriptor_type::buffer_unordered_access_view:
            case reshade::api::descriptor_type::acceleration_structure:
              descriptor_injection_cost = 2u;
              break;
            default:
              descriptor_injection_cost = 1u;
              break;
          }
        } else {
          descriptor_injection_cost = 1u;
        }
      } else if (descriptor_param.type == reshade::api::pipeline_layout_param_type::push_descriptors_with_ranges
                 && descriptor_param.descriptor_table.count != 0u
                 && descriptor_param.descriptor_table.ranges[0].count != 0u) {
        if (descriptor_param.descriptor_table.count == 1u
            && descriptor_param.descriptor_table.ranges[0].count == 1u
            && descriptor_param.descriptor_table.ranges[0].binding == 0u) {
          switch (descriptor_param.descriptor_table.ranges[0].type) {
            case reshade::api::descriptor_type::constant_buffer:
            case reshade::api::descriptor_type::buffer_shader_resource_view:
            case reshade::api::descriptor_type::buffer_unordered_access_view:
            case reshade::api::descriptor_type::acceleration_structure:
              descriptor_injection_cost = 2u;
              break;
            default:
              descriptor_injection_cost = 1u;
              break;
          }
        } else {
          descriptor_injection_cost = 1u;
        }
      }
    } else {
      descriptor_injection_cost = 2u;
    }
  }

  if (!is_dx || pdss_index == -1) {
    for (uint32_t param_index = 0u; param_index < old_count; ++param_index) {
      new_params[param_index] = params[param_index];
    }
  } else {
    for (uint32_t param_index = 0u; param_index < pdss_index; ++param_index) {
      new_params[param_index] = params[param_index];
    }
    insert_index = pdss_index;
    for (uint32_t param_index = pdss_index; param_index < old_count; ++param_index) {
      new_params[param_index + added_params] = params[param_index];
    }
  }

  if (has_descriptor_injection && is_vulkan) {
    const auto existing_set_param_indexes = GetVulkanDescriptorSetParamIndexes(params, old_count);

    if (!MergeVulkanDescriptorParameters(
            (data->injected_descriptor_params),
            existing_set_param_indexes,
            new_params,
            new_descriptor_ranges)) {
      reshade::log::message(
          reshade::log::level::error,
          "mods::shader::OnCreatePipelineLayout(Vulkan descriptor binding conflict)");
      return false;
    }

    // New Vulkan sets are appended later once the injection index is known.
  }

  if (has_push_constant_injection) {
    if (expand_vulkan_push_constants) {
#ifdef DEBUG_LEVEL_1
      // Vulkan expand PC: injection_index must point to an existing push constant param.
      assert(static_cast<uint32_t>(vk_expand_pc_index) < old_count && "Vulkan expand PC index out of bounds.");
      assert(params[vk_expand_pc_index].type == reshade::api::pipeline_layout_param_type::push_constants && "Vulkan expand PC target is not a push constant param.");
#endif
      injection_index = static_cast<uint32_t>(vk_expand_pc_index);
    } else {
      injection_index = insert_index++;
    }

    const uint32_t slots = shader_injection_size;
    const uint32_t used_dword_count = dword_count + descriptor_injection_cost;
    const uint32_t remaining_dword_count = used_dword_count >= 64u ? 0u : 64u - used_dword_count;
    if (remaining_dword_count == 0u) {
      std::stringstream s;
      s << "mods::shader::OnCreatePipelineLayout(";
      s << "no dword budget left for constant injection";
      s << ", root_dwords: " << dword_count;
      s << ", descriptor_injection_cost: " << descriptor_injection_cost;
      s << ")";
      reshade::log::message(reshade::log::level::warning, s.str().c_str());
      return false;
    }

    if (is_vulkan && push_constant_alignment != 0u) {
      const uint32_t remainder = vk_pc_offset % push_constant_alignment;
      if (remainder != 0u) {
        vk_pc_offset += push_constant_alignment - remainder;
      }
    }

    constant_injection_cost = std::min(slots, remaining_dword_count);
    if (expand_vulkan_push_constants) {
      new_params[injection_index].push_constants.count =
          vk_pc_offset - new_params[injection_index].push_constants.binding + constant_injection_cost;
    } else {
      new_params[injection_index] = reshade::api::pipeline_layout_param(
          reshade::api::constant_range{
              .binding = is_vulkan ? vk_pc_offset : 0,
              .dx_register_index = cbv_index,
              .dx_register_space = data->expected_constant_buffer_space,
              .count = constant_injection_cost,
              .visibility = is_vulkan ? pc_unused_stages : reshade::api::shader_stage::all,
          });
    }

    if (slots > remaining_dword_count) {
      std::stringstream s;
      s << "mods::shader::OnCreatePipelineLayout(";
      s << "shader injection oversized: ";
      s << slots << "/" << remaining_dword_count;
      s << ", root_dwords: " << dword_count;
      s << ", descriptor_injection_cost: " << descriptor_injection_cost;
      s << " )";
      reshade::log::message(reshade::log::level::warning, s.str().c_str());
      if (!allow_undersized_shader_injection) {
        return false;
      }
    }
  }

  if (has_descriptor_injection) {
    descriptor_injection_index = insert_index;
    if (is_vulkan) {
      // For Vulkan: Add empty descriptor params for sets beyond the existing sets
      const uint32_t existing_sets = existing_set_count;
      for (uint32_t set_index = existing_sets; set_index < data->injected_descriptor_params.size(); ++set_index) {
        new_params[insert_index++] = data->injected_descriptor_params[set_index];
      }
    } else {
      // For DX: Add only the first descriptor param
      new_params[descriptor_injection_index] = *injected_descriptor_param;
      insert_index++;
    }
  }

  created_descriptor_ranges.push_back(std::move(new_descriptor_ranges));
  created_params.push_back(std::move(new_params));
  params = created_params.back().data();
  param_count = new_count;

  const uint32_t final_dword_count = dword_count + constant_injection_cost + descriptor_injection_cost;
  std::stringstream s;
  s << "mods::shader::OnCreatePipelineLayout(";
  if (has_push_constant_injection && is_dx) {
    s << "will insert cbuffer " << cbv_index;
  } else if (has_push_constant_injection) {
    s << "will insert push constants ";
  }
  if (has_push_constant_injection) {
    s << " at root_index " << injection_index;
    s << " with slot count " << shader_injection_size;
  }
  if (has_descriptor_injection) {
    if (has_push_constant_injection) s << ", ";
    if (is_vulkan) {
      s << "will insert vulkan descriptor sets from " << descriptor_injection_index;
      s << " count " << data->injected_descriptor_params.size();
    } else {
      s << "will insert descriptor type " << descriptor_type;
      s << " at root_index " << descriptor_injection_index;
      s << " mapped to register " << descriptor_register_index;
      s << " space " << descriptor_register_space;
      s << " count " << descriptor_count;
    }
  }
  s << " creating new size of " << new_count;
  if (device_api == reshade::api::device_api::d3d12) {
    s << ", root_dwords: " << dword_count << " => " << final_dword_count;
    s << ", constant_injection_cost: " << constant_injection_cost;
    s << ", descriptor_injection_cost: " << descriptor_injection_cost;
  } else if (is_vulkan && (has_push_constant_injection || has_descriptor_injection)) {
    s << ", vulkan_binding_offset: " << vk_pc_offset;
    if (has_descriptor_injection) {
      s << ", descriptor_sets: " << data->injected_descriptor_params.size();
    }
  }
  s << ", newParams: " << reinterpret_cast<uintptr_t>(params);
  s << " )";
  reshade::log::message(reshade::log::level::info, s.str().c_str());

  return true;
}

// AfterCreateRootSignature
static void OnInitPipelineLayout(
    reshade::api::device* device,
    const uint32_t param_count,
    const reshade::api::pipeline_layout_param* params,
    reshade::api::pipeline_layout layout) {
  assert(layout.handle != 0u);
  const auto original_layout = layout;
  if (on_init_pipeline_layout != nullptr) {
    if (!on_init_pipeline_layout(device, layout, {params, param_count})) return;
  }
  int32_t injection_index = -1;
  int32_t descriptor_injection_index = -1;
  int32_t injection_constant_buffer_offset = 0;
  auto device_api = device->get_api();
  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return;

  uint32_t cbv_index = 0;
  uint32_t pc_count = 0;
  uint32_t pdss_index = -1;
  uint32_t dword_count = 0;
  uint32_t vk_pc_offset = 0;

  bool is_dx = (device_api == reshade::api::device_api::d3d9
                || device_api == reshade::api::device_api::d3d11
                || device_api == reshade::api::device_api::d3d12);
  bool is_vulkan = device_api == reshade::api::device_api::vulkan;
  int32_t vk_expand_pc_index = -1;
  auto pc_unused_stages = is_vulkan ? minimum_constant_buffer_stages : reshade::api::shader_stage::all;
  auto found_full_stage_pc_match = false;
  auto descriptor_type = static_cast<reshade::api::descriptor_type>(0u);
  int32_t descriptor_register_index = 0;
  uint32_t descriptor_register_space = 50u;
  uint32_t descriptor_count = 0u;
  const reshade::api::descriptor_range* descriptor_ranges = nullptr;
  uint32_t descriptor_range_count = 0u;
  const bool has_descriptor_injection = data != nullptr && !data->injected_descriptor_params.empty();
  if (has_descriptor_injection && !is_vulkan) {
    descriptor_ranges = data->injected_descriptor_range_groups[0].data();
    descriptor_range_count = static_cast<uint32_t>(data->injected_descriptor_range_groups[0].size());
    if (descriptor_range_count > 0u) {
      descriptor_type = data->injected_descriptor_range_groups[0].front().type;
      descriptor_register_index = static_cast<int32_t>(data->injected_descriptor_range_groups[0].front().dx_register_index);
      descriptor_register_space = data->injected_descriptor_range_groups[0].front().dx_register_space;
      for (const auto& range : data->injected_descriptor_range_groups[0]) {
        descriptor_count += range.count;
      }
    }
  }
  const auto* injected_descriptor_param = has_descriptor_injection && !is_vulkan ? data->injected_descriptor_params.data() : nullptr;
  assert(!has_descriptor_injection || injected_descriptor_param != nullptr || (is_vulkan && has_descriptor_injection));

  const bool has_push_constant_injection = shader_injection_size != 0u
                                           && (!use_root_signature_cbv || device_api != reshade::api::device_api::d3d12);

  for (uint32_t param_index = 0; param_index < param_count; ++param_index) {
    auto param = params[param_index];
    if (param.type == reshade::api::pipeline_layout_param_type::descriptor_table) {
      if (device_api == reshade::api::device_api::d3d12
          && param.descriptor_table.count != 0u
          && param.descriptor_table.ranges[0].count != 0u) {
        dword_count += 1u;
      }
      for (uint32_t range_index = 0; range_index < param.descriptor_table.count; ++range_index) {
        auto range = param.descriptor_table.ranges[range_index];
        if (range.type == reshade::api::descriptor_type::constant_buffer) {
          if (
              range.dx_register_space == data->expected_constant_buffer_space
              && cbv_index < range.dx_register_index + range.count) {
            cbv_index = range.dx_register_index + range.count;
          }
        }
      }
    } else if (param.type == reshade::api::pipeline_layout_param_type::push_constants) {
      if (device_api == reshade::api::device_api::d3d12) {
        dword_count += param.push_constants.count;
      }
      pc_count++;
      if (
          param.push_constants.dx_register_space == data->expected_constant_buffer_space
          && cbv_index < param.push_constants.dx_register_index + param.push_constants.count) {
        cbv_index = param.push_constants.dx_register_index + param.push_constants.count;
      }

      if (is_vulkan) {
        vk_pc_offset = std::max(
            vk_pc_offset,
            param.push_constants.binding + param.push_constants.count);
        if (!found_full_stage_pc_match) {
          const auto& current_visibility = param.push_constants.visibility;
          found_full_stage_pc_match = renodx::utils::bitwise::HasFlag(current_visibility, minimum_constant_buffer_stages);

          pc_unused_stages = renodx::utils::bitwise::UnsetFlag(pc_unused_stages, current_visibility);
          if (found_full_stage_pc_match || renodx::utils::bitwise::HasAnyFlag(current_visibility, minimum_constant_buffer_stages)) {
            vk_expand_pc_index = param_index;
          }
        }
      }
    } else if (param.type == reshade::api::pipeline_layout_param_type::push_descriptors) {
      if (device_api == reshade::api::device_api::d3d12 && param.push_descriptors.count != 0u) {
        if (param.push_descriptors.count == 1u && param.push_descriptors.binding == 0u) {
          switch (param.push_descriptors.type) {
            case reshade::api::descriptor_type::constant_buffer:
            case reshade::api::descriptor_type::buffer_shader_resource_view:
            case reshade::api::descriptor_type::buffer_unordered_access_view:
            case reshade::api::descriptor_type::acceleration_structure:
              dword_count += 2u;
              break;
            default:
              dword_count += 1u;
              break;
          }
        } else {
          dword_count += 1u;
        }
      }
      if (param.push_descriptors.type == reshade::api::descriptor_type::constant_buffer) {
        if (
            param.push_descriptors.dx_register_space == data->expected_constant_buffer_space
            && cbv_index < param.push_descriptors.dx_register_index + param.push_descriptors.count) {
          cbv_index = param.push_descriptors.dx_register_index + param.push_descriptors.count;
        }
      }
    } else if (param.type == reshade::api::pipeline_layout_param_type::descriptor_table_with_static_samplers) {
      if (device_api == reshade::api::device_api::d3d12
          && param.descriptor_table_with_static_samplers.count != 0u
          && param.descriptor_table_with_static_samplers.ranges[0].count != 0u) {
        for (uint32_t range_index = 0; range_index < param.descriptor_table_with_static_samplers.count; ++range_index) {
          const auto& range = param.descriptor_table_with_static_samplers.ranges[range_index];
          if (range.count == 0u) continue;
          if (range.type == reshade::api::descriptor_type::sampler && range.static_samplers != nullptr) continue;
          dword_count += 1u;
          break;
        }
      }
      for (uint32_t range_index = 0; range_index < param.descriptor_table_with_static_samplers.count; ++range_index) {
        auto range = param.descriptor_table_with_static_samplers.ranges[range_index];
        if (range.type == reshade::api::descriptor_type::constant_buffer) {
          if (
              range.dx_register_space == data->expected_constant_buffer_space
              && cbv_index < range.dx_register_index + range.count) {
            cbv_index = range.dx_register_index + range.count;
          }
        }
      }
    } else if (param.type == reshade::api::pipeline_layout_param_type::push_descriptors_with_static_samplers) {
      const bool static_sampler_param = param.descriptor_table_with_static_samplers.count != 0u
                                        && param.descriptor_table_with_static_samplers.ranges[0].static_samplers != nullptr;
      if (!static_sampler_param
          && device_api == reshade::api::device_api::d3d12
          && param.descriptor_table_with_static_samplers.count != 0u
          && param.descriptor_table_with_static_samplers.ranges[0].count != 0u) {
        if (param.descriptor_table_with_static_samplers.count == 1u
            && param.descriptor_table_with_static_samplers.ranges[0].count == 1u
            && param.descriptor_table_with_static_samplers.ranges[0].binding == 0u) {
          switch (param.descriptor_table_with_static_samplers.ranges[0].type) {
            case reshade::api::descriptor_type::constant_buffer:
            case reshade::api::descriptor_type::buffer_shader_resource_view:
            case reshade::api::descriptor_type::buffer_unordered_access_view:
            case reshade::api::descriptor_type::acceleration_structure:
              dword_count += 2u;
              break;
            default:
              dword_count += 1u;
              break;
          }
        } else {
          for (uint32_t range_index = 0; range_index < param.descriptor_table_with_static_samplers.count; ++range_index) {
            const auto& range = param.descriptor_table_with_static_samplers.ranges[range_index];
            if (range.count == 0u) continue;
            if (range.type == reshade::api::descriptor_type::sampler && range.static_samplers != nullptr) continue;
            dword_count += 1u;
            break;
          }
        }
      }
      if (static_sampler_param && pdss_index == -1) pdss_index = param_index;
      for (uint32_t range_index = 0; range_index < param.descriptor_table_with_static_samplers.count; ++range_index) {
        auto range = param.descriptor_table_with_static_samplers.ranges[range_index];
        if (range.type == reshade::api::descriptor_type::constant_buffer) {
          if (
              range.dx_register_space == data->expected_constant_buffer_space
              && cbv_index < range.dx_register_index + range.count) {
            cbv_index = range.dx_register_index + range.count;
          }
        }
      }
    }
  }

  reshade::api::pipeline_layout injection_layout = layout;
  const bool expand_vulkan_push_constants = is_vulkan && vk_expand_pc_index != -1 && found_full_stage_pc_match;
  if (device_api == reshade::api::device_api::d3d9) {
    if (has_push_constant_injection) {
      reshade::api::pipeline_layout_param new_params;
      new_params.type = reshade::api::pipeline_layout_param_type::push_constants;
      new_params.push_constants.count = shader_injection_size;
      new_params.push_constants.dx_register_index = 0;
      new_params.push_constants.dx_register_space = 0;
      new_params.push_constants.visibility = reshade::api::shader_stage::all;

      auto result = device->create_pipeline_layout(1, &new_params, &injection_layout);
      std::stringstream s;
      s << "mods::shader::OnInitPipelineLayout(";
      s << "Creating D3D9 Injection Layout ";
      s << PRINT_PTR(injection_layout.handle);
      s << ": " << result;
      s << " )";
      reshade::log::message(reshade::log::level::info, s.str().c_str());

      injection_index = 0;
    }

  } else if (device_api == reshade::api::device_api::d3d12 || device_api == reshade::api::device_api::vulkan) {
    if (data->use_pipeline_layout_cloning) {
      const uint32_t old_count = param_count;
      uint32_t new_count = old_count;
      std::vector<reshade::api::pipeline_layout_param> new_params;
      std::vector<std::vector<reshade::api::descriptor_range>> new_descriptor_ranges;
      const auto existing_set_param_indexes = is_vulkan
                                                  ? GetVulkanDescriptorSetParamIndexes(params, old_count)
                                                  : std::vector<uint32_t>{};
      const auto existing_set_count = static_cast<uint32_t>(existing_set_param_indexes.size());
      uint32_t added_descriptor_param_count = 0u;
      if (has_descriptor_injection) {
        if (is_vulkan) {
          added_descriptor_param_count = data->injected_descriptor_params.size() > existing_set_count
                                             ? static_cast<uint32_t>(data->injected_descriptor_params.size() - existing_set_count)
                                             : 0u;
        } else {
          added_descriptor_param_count = 1u;
        }
      }
      const uint32_t added_params =
          (has_push_constant_injection && !expand_vulkan_push_constants ? 1u : 0u)
          + added_descriptor_param_count;
      if (added_params != 0u || (has_push_constant_injection && expand_vulkan_push_constants)) {
        if (data->expected_constant_buffer_index != -1) {
          cbv_index = data->expected_constant_buffer_index;
        }

        new_count = old_count + added_params;

        new_params.resize(new_count);
        new_descriptor_ranges.resize(new_count);
        uint32_t insert_index = old_count;
        if (!is_dx || pdss_index == -1) {
          for (uint32_t param_index = 0u; param_index < old_count; ++param_index) {
            new_params[param_index] = params[param_index];
          }
        } else {
          for (uint32_t param_index = 0u; param_index < pdss_index; ++param_index) {
            new_params[param_index] = params[param_index];
          }
          insert_index = pdss_index;
          for (uint32_t param_index = pdss_index; param_index < old_count; ++param_index) {
            new_params[param_index + added_params] = params[param_index];
          }
        }

        // Merge descriptor parameters for Vulkan when cloning
        if (is_vulkan && has_descriptor_injection) {
          if (!MergeVulkanDescriptorParameters(
                  data->injected_descriptor_params,
                  existing_set_param_indexes,
                  new_params,
                  new_descriptor_ranges)) {
            reshade::log::message(
                reshade::log::level::error,
                "mods::shader::OnInitPipelineLayout(Vulkan descriptor binding conflict)");
            return;
          }
        }

        if (has_push_constant_injection) {
          if (expand_vulkan_push_constants) {
            injection_index = vk_expand_pc_index;
          } else {
            injection_index = static_cast<int32_t>(insert_index++);
          }

          const uint32_t slots = shader_injection_size;
          uint32_t descriptor_injection_cost = 0u;
          if (has_descriptor_injection && !is_vulkan) {
            const auto descriptor_param = *injected_descriptor_param;
            if (descriptor_param.type == reshade::api::pipeline_layout_param_type::push_descriptors
                && descriptor_param.push_descriptors.count != 0u) {
              if (descriptor_param.push_descriptors.count == 1u && descriptor_param.push_descriptors.binding == 0u) {
                switch (descriptor_param.push_descriptors.type) {
                  case reshade::api::descriptor_type::constant_buffer:
                  case reshade::api::descriptor_type::buffer_shader_resource_view:
                  case reshade::api::descriptor_type::buffer_unordered_access_view:
                  case reshade::api::descriptor_type::acceleration_structure:
                    descriptor_injection_cost = 2u;
                    break;
                  default:
                    descriptor_injection_cost = 1u;
                    break;
                }
              } else {
                descriptor_injection_cost = 1u;
              }
            } else if (descriptor_param.type == reshade::api::pipeline_layout_param_type::push_descriptors_with_ranges
                       && descriptor_param.descriptor_table.count != 0u
                       && descriptor_param.descriptor_table.ranges[0].count != 0u) {
              if (descriptor_param.descriptor_table.count == 1u
                  && descriptor_param.descriptor_table.ranges[0].count == 1u
                  && descriptor_param.descriptor_table.ranges[0].binding == 0u) {
                switch (descriptor_param.descriptor_table.ranges[0].type) {
                  case reshade::api::descriptor_type::constant_buffer:
                  case reshade::api::descriptor_type::buffer_shader_resource_view:
                  case reshade::api::descriptor_type::buffer_unordered_access_view:
                  case reshade::api::descriptor_type::acceleration_structure:
                    descriptor_injection_cost = 2u;
                    break;
                  default:
                    descriptor_injection_cost = 1u;
                    break;
                }
              } else {
                descriptor_injection_cost = 1u;
              }
            }
          }
          uint32_t remaining_dword_count = slots;
          if (device_api == reshade::api::device_api::d3d12) {
            const uint32_t used_dword_count = dword_count + descriptor_injection_cost;
            remaining_dword_count = used_dword_count >= 64u ? 0u : 64u - used_dword_count;
          }

          if (is_vulkan && push_constant_alignment != 0u) {
            const uint32_t remainder = vk_pc_offset % push_constant_alignment;
            if (remainder != 0u) {
              vk_pc_offset += push_constant_alignment - remainder;
            }
          }

          if (expand_vulkan_push_constants) {
            new_params[injection_index].push_constants.count =
                vk_pc_offset - new_params[injection_index].push_constants.binding + std::min(slots, remaining_dword_count);
          } else {
            new_params[injection_index] = reshade::api::pipeline_layout_param(
                reshade::api::constant_range{
                    .binding = is_vulkan ? vk_pc_offset : 0,
                    .dx_register_index = cbv_index,
                    .dx_register_space = data->expected_constant_buffer_space,
                    .count = std::min(slots, remaining_dword_count),
                    .visibility = is_vulkan ? pc_unused_stages : reshade::api::shader_stage::all,
                });
          }
          if (is_vulkan) {
            const auto& injection_param = new_params[injection_index].push_constants;
            injection_constant_buffer_offset = static_cast<int32_t>(
                expand_vulkan_push_constants
                    ? injection_param.binding + injection_param.count - std::min(slots, remaining_dword_count)
                    : injection_param.binding);
          }

          if (slots > remaining_dword_count) {
            std::stringstream s;
            s << "mods::shader::OnInitPipelineLayout(";
            s << PRINT_PTR(layout.handle);
            s << "shader injection oversized: ";
            s << slots << "/" << remaining_dword_count;
            s << ", root_dwords: " << dword_count;
            s << ", descriptor_injection_cost: " << descriptor_injection_cost;
            s << " )";
            reshade::log::message(reshade::log::level::warning, s.str().c_str());
            return;
          }
        }

        if (has_descriptor_injection) {
          descriptor_injection_index = static_cast<int32_t>(insert_index);
          if (is_vulkan) {
            descriptor_injection_index = static_cast<int32_t>(existing_set_count);
            for (uint32_t set_index = existing_set_count; set_index < data->injected_descriptor_params.size(); ++set_index) {
              new_params[insert_index++] = data->injected_descriptor_params[set_index];
            }
          } else {
            // For DX: Add the single descriptor param
            new_params[insert_index++] = *injected_descriptor_param;
          }
        }
      } else {
        new_params.resize(old_count);
        new_descriptor_ranges.resize(old_count);
        for (uint32_t param_index = 0u; param_index < old_count; ++param_index) {
          new_params[param_index] = params[param_index];
        }
      }

      {
        std::stringstream s;
        s << "mods::shader::OnInitPipelineLayout(Cloning D3D12/Vulkan Layout ";
        s << PRINT_PTR(layout.handle);
        s << ")";
        reshade::log::message(reshade::log::level::debug, s.str().c_str());
      }

      auto result = device->create_pipeline_layout(new_count, new_params.data(), &injection_layout);
      std::stringstream s;
      s << "mods::shader::OnInitPipelineLayout(Cloning D3D12/Vulkan Layout ";
      s << PRINT_PTR(layout.handle);
      s << " => ";
      s << PRINT_PTR(injection_layout.handle);
      if (has_push_constant_injection) {
        s << ", b" << cbv_index << ",space" << data->expected_constant_buffer_space;
        s << ", param_index: " << injection_index;
        s << ", slots : " << shader_injection_size;
      }
      if (has_descriptor_injection) {
        s << ", descriptor_index: " << descriptor_injection_index;
        if (is_vulkan) {
          s << ", descriptor_sets: " << data->injected_descriptor_params.size();
        } else {
          s << ", descriptor_register: " << descriptor_register_index;
          s << ", descriptor_space: " << descriptor_register_space;
          s << ", descriptor_count: " << descriptor_count;
        }
      }
      s << ": " << (result ? "OK" : "FAILED");
      s << ")";
      reshade::log::message(result ? reshade::log::level::info : reshade::log::level::error, s.str().c_str());

    } else {
      if (created_params.empty() || created_descriptor_ranges.empty()) {
        // No injected params
        std::stringstream s;
        s << "mods::shader::OnInitPipelineLayout(";
        s << "Params not created for: ";
        s << PRINT_PTR(layout.handle);
        s << ")";
        reshade::log::message(reshade::log::level::warning, s.str().c_str());
        return;
      };

      cbv_index = 0;
      uint32_t vk_injection_end = 0u;
      uint32_t current_set_index = 0u;
      for (uint32_t param_index = 0; param_index < param_count; ++param_index) {
        switch (params[param_index].type) {
          case reshade::api::pipeline_layout_param_type::push_constants:
            if (is_vulkan) {
              vk_injection_end = std::max(
                  vk_injection_end,
                  params[param_index].push_constants.binding + params[param_index].push_constants.count);
            } else if (has_push_constant_injection && params[param_index].push_constants.dx_register_space == data->expected_constant_buffer_space) {
              injection_index = static_cast<int32_t>(param_index);
              cbv_index = params[param_index].push_constants.dx_register_index;
            }
            break;
          case reshade::api::pipeline_layout_param_type::push_descriptors_with_ranges:
            if (has_descriptor_injection && descriptor_range_count > 1u && params[param_index].descriptor_table.count == descriptor_range_count) {
              const auto matches_descriptor_range = [](const auto& lhs, const auto& rhs) {
                return lhs.binding == rhs.binding
                       && lhs.dx_register_index == rhs.dx_register_index
                       && lhs.dx_register_space == rhs.dx_register_space
                       && lhs.count == rhs.count
                       && lhs.type == rhs.type;
              };
              if (std::ranges::equal(
                      std::span(params[param_index].descriptor_table.ranges, descriptor_range_count),
                      std::span(descriptor_ranges, descriptor_range_count),
                      matches_descriptor_range)) {
                descriptor_injection_index = static_cast<int32_t>(is_vulkan ? current_set_index : param_index);
              }
            }
            break;
          case reshade::api::pipeline_layout_param_type::push_descriptors:
            if (has_descriptor_injection
                && params[param_index].push_descriptors.type == descriptor_type
                && params[param_index].push_descriptors.dx_register_index == static_cast<uint32_t>(descriptor_register_index)
                && params[param_index].push_descriptors.dx_register_space == descriptor_register_space
                && params[param_index].push_descriptors.count == descriptor_count) {
              descriptor_injection_index = static_cast<int32_t>(is_vulkan ? current_set_index : param_index);
            }
            break;
          default:
            break;
        }
        if (is_vulkan && params[param_index].type != reshade::api::pipeline_layout_param_type::push_constants) {
          current_set_index++;
        }
      }

      // Releasing params will break other addons that listen for init_pipeline_layout (eg: devkit)
      rebuilt_descriptor_ranges[layout.handle] = std::move(created_descriptor_ranges.back());
      created_descriptor_ranges.pop_back();
      rebuilt_params[layout.handle] = std::move(created_params.back());
      created_params.pop_back();

      if (is_vulkan && has_push_constant_injection) {
        for (uint32_t param_index = 0; param_index < param_count; ++param_index) {
          if (params[param_index].type != reshade::api::pipeline_layout_param_type::push_constants) continue;
          const auto& push_constants = params[param_index].push_constants;
          if (push_constants.binding + push_constants.count == vk_injection_end
              && push_constants.count >= shader_injection_size
              && renodx::utils::bitwise::HasAnyFlag(push_constants.visibility, minimum_constant_buffer_stages)) {
            injection_index = static_cast<int32_t>(param_index);
            break;
          }
        }
      }

      if (has_push_constant_injection && injection_index == -1) {
        std::stringstream s;
        s << "mods::shader::OnInitPipelineLayout(";
        s << "Injection index not found for ";
        s << PRINT_PTR(layout.handle);
        s << " )";
        reshade::log::message(reshade::log::level::warning, s.str().c_str());
        return;
      }
      if (is_vulkan && has_push_constant_injection) {
        const auto& injection_param = params[injection_index];
        const auto binding = static_cast<int32_t>(injection_param.push_constants.binding);
        const auto count = static_cast<int32_t>(injection_param.push_constants.count);
        const auto slots = static_cast<int32_t>(shader_injection_size);
        // Expanded range keeps old binding and increases count; appended range's binding is already the injection offset.
        injection_constant_buffer_offset = count > slots
                                               ? (binding + count - slots)
                                               : binding;
      }
    }

  } else {
    if (has_push_constant_injection) {
      if (data->expected_constant_buffer_index != -1 && cbv_index != data->expected_constant_buffer_index) {
        std::stringstream s;
        s << "mods::shader::OnInitPipelineLayout(";
        s << "Forcing cbuffer index ";
        s << PRINT_PTR(layout.handle);
        s << ": " << data->expected_constant_buffer_index;
        s << " )";
        reshade::log::message(reshade::log::level::warning, s.str().c_str());
        cbv_index = data->expected_constant_buffer_index;
      }
      if (cbv_index == 14) {
        cbv_index = 13;
        std::stringstream s;
        s << "mods::shader::OnInitPipelineLayout(";
        s << "Using last slot for buffer injection ";
        s << PRINT_PTR(layout.handle);
        s << ": " << cbv_index;
        s << " )";
        reshade::log::message(reshade::log::level::warning, s.str().c_str());
      }

      // device->create_pipeline_layout(1)
      reshade::api::pipeline_layout_param new_params;
      new_params.type = reshade::api::pipeline_layout_param_type::push_constants;
      // newParams.push_constants.binding = 0;
      new_params.push_constants.count = 1;
      new_params.push_constants.dx_register_index = cbv_index;
      new_params.push_constants.dx_register_space = 0;
      new_params.push_constants.visibility = reshade::api::shader_stage::all;

      auto result = device->create_pipeline_layout(1, &new_params, &injection_layout);
      std::stringstream s;
      s << "mods::shader::OnInitPipelineLayout(";
      s << "Creating D3D11 Layout ";
      s << PRINT_PTR(injection_layout.handle);
      s << ": " << result;
      s << " )";
      reshade::log::message(reshade::log::level::info, s.str().c_str());

      injection_index = 0;
    }
  }

  {
    // A tracker handoff can move parameter capture after this init callback.
    utils::pipeline_layout::CreatePipelineLayoutData(layout, [&](utils::pipeline_layout::PipelineLayoutData& pipeline_data) {
      pipeline_data.replacement_layout = injection_layout;
      pipeline_data.injection_index = injection_index;
      pipeline_data.injection_layout = injection_layout;
      pipeline_data.injection_register_index = cbv_index;
      pipeline_data.injection_constant_buffer_offset = injection_constant_buffer_offset;
      pipeline_data.descriptor_push_locations.clear();
      if (has_descriptor_injection && is_vulkan) {
        for (uint32_t set_index = 0u; set_index < data->injected_descriptor_range_groups.size(); ++set_index) {
          const auto& ranges = data->injected_descriptor_range_groups[set_index];
          for (const auto& range : ranges) {
            for (uint32_t offset = 0u; offset < range.count; ++offset) {
              pipeline_data.descriptor_push_locations.insert_or_assign(
                  {
                      range.type,
                      range.dx_register_index + offset,
                      range.dx_register_space,
                  },
                  utils::pipeline_layout::DescriptorPushLocation{
                      set_index,
                      range.binding + offset,
                  });
            }
          }
        }
      }
      if (has_descriptor_injection && !is_vulkan && descriptor_injection_index != -1) {
        for (const auto& range : data->injected_descriptor_range_groups[0]) {
          for (uint32_t offset = 0u; offset < range.count; ++offset) {
            pipeline_data.descriptor_push_locations.insert_or_assign(
                {
                    range.type,
                    range.dx_register_index + offset,
                    range.dx_register_space,
                },
                utils::pipeline_layout::DescriptorPushLocation{
                    static_cast<uint32_t>(descriptor_injection_index),
                    range.binding + offset,
                });
          }
        }
      }
      pipeline_data.failed_injection = false;
    });
  }

  std::stringstream s;
  s << "mods::shader::OnInitPipelineLayout(";
  s << PRINT_PTR(original_layout.handle);
  s << ", injection index: " << injection_index;
  s << ", descriptor injection index: " << descriptor_injection_index;
  s << ", descriptor injection count: " << (has_descriptor_injection ? descriptor_count : 0u);
  s << ", injection layout: " << PRINT_PTR(injection_layout.handle);
  if (is_vulkan) {
    s << ", injection offset: " << injection_constant_buffer_offset;
  }
  if (is_dx) {
    s << ", cbvIndex:" << cbv_index;
  }
  s << " )";
  reshade::log::message(reshade::log::level::info, s.str().c_str());
}

static void OnDestroyPipelineLayout(
    reshade::api::device* device,
    reshade::api::pipeline_layout layout) {
  assert(layout.handle != 0u);

  bool changed = false;

  if (auto pair = rebuilt_params.find(layout.handle);
      pair != rebuilt_params.end()) {
    changed = true;
    rebuilt_params.erase(pair);
    rebuilt_descriptor_ranges.erase(layout.handle);
  }

  if (!changed) return;

  std::stringstream s;
  s << "mods::shader::OnDestroyPipelineLayout(";
  s << PRINT_PTR(layout.handle);
  s << ")";
  reshade::log::message(reshade::log::level::info, s.str().c_str());
}

inline void OnPushConstants(
    reshade::api::command_list* cmd_list,
    reshade::api::shader_stage stages,
    reshade::api::pipeline_layout layout,
    uint32_t layout_param,
    uint32_t first,
    uint32_t count,
    const void* values) {
  reshade::api::pipeline_layout cloned_layout;
  {
    const bool found_layout_data = utils::pipeline_layout::GetPipelineLayoutData(layout, [&](const auto* pipeline_layout_data) {
      cloned_layout = pipeline_layout_data->replacement_layout;
    });
    if (!found_layout_data) return;
    if (cloned_layout == 0u) return;
  }

#ifdef DEBUG_LEVEL_2
  std::stringstream s;
  s << "mods::shader::OnPushConstants(clone push ";
  s << PRINT_PTR(layout.handle);
  s << " => " << PRINT_PTR(cloned_layout.handle);
  s << ", param: " << layout_param;
  s << ", first: " << first;
  s << ", count: " << count;
  s << ")";
  reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif

  cmd_list->push_constants(stages, cloned_layout, layout_param, first, count, values);
}

inline void OnPushDescriptors(
    reshade::api::command_list* cmd_list,
    reshade::api::shader_stage stages,
    reshade::api::pipeline_layout layout,
    uint32_t layout_param,
    const reshade::api::descriptor_table_update& update) {
  const bool is_vulkan = cmd_list->get_device()->get_api() == reshade::api::device_api::vulkan;
  reshade::api::pipeline_layout cloned_layout;
  {
    const bool found_layout_data = utils::pipeline_layout::GetPipelineLayoutData(layout, [&](const auto* pipeline_layout_data) {
      cloned_layout = pipeline_layout_data->replacement_layout;
    });
    if (!found_layout_data) return;
    if (cloned_layout == 0u) return;
  }

  cmd_list->push_descriptors(stages, cloned_layout, layout_param, update);
  if (!is_vulkan) {
    // Pushing twice messes up Vulkan's descriptors, unlike DX12
    cmd_list->push_descriptors(stages, layout, layout_param, update);
  }
}

inline void OnBindDescriptorTables(
    reshade::api::command_list* cmd_list,
    reshade::api::shader_stage stages,
    reshade::api::pipeline_layout layout,
    uint32_t first,
    uint32_t count,
    const reshade::api::descriptor_table* tables) {
  const bool is_vulkan = cmd_list->get_device()->get_api() == reshade::api::device_api::vulkan;
  reshade::api::pipeline_layout cloned_layout;
  {
    const bool found_layout_data = utils::pipeline_layout::GetPipelineLayoutData(layout, [&](const auto* pipeline_layout_data) {
      cloned_layout = pipeline_layout_data->replacement_layout;
    });
    if (!found_layout_data) return;
    if (cloned_layout == 0u) return;
  }

  for (uint32_t i = 0; i < count; ++i) {
#ifdef DEBUG_LEVEL_2
    std::stringstream s;
    s << "mods::shader::OnBindDescriptorTables(clone bind " << PRINT_PTR(layout.handle);
    s << " => " << PRINT_PTR(cloned_layout.handle);
    s << ", stages: 0x" << std::hex << static_cast<uint32_t>(stages) << std::dec << " (" << stages << ")";
    s << ", param: " << first + i;
    s << ", table: " << PRINT_PTR(tables[i].handle);
    s << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
    cmd_list->bind_descriptor_table(stages, cloned_layout, (first + i), tables[i]);
    if (!is_vulkan) {
      // Avoid replacing in vulkan
      cmd_list->bind_descriptor_table(stages, layout, (first + i), tables[i]);
    }
  }
}

struct ConstantBufferRestore {
  renodx::utils::state::CommandListSnapshot snapshot;
  uint32_t slot = 0u;
};

struct PostCommandData {
  const std::function<void(reshade::api::command_list*)>* on_drawn = nullptr;
  std::vector<ConstantBufferRestore> constant_buffer_bindings;
};

static thread_local std::deque<PostCommandData> pending_post_command_data;
static thread_local uint64_t pending_post_command_id = 0u;

inline constexpr auto OnCommandAction = []<typename T, typename Context>(
                                            Context& context) -> renodx::utils::command_action::CallbackResult<Context> {
  struct DrawResponse {
    bool bypass_draw = false;
    const std::function<void(reshade::api::command_list*)>* on_drawn = nullptr;
    std::vector<ConstantBufferRestore> constant_buffer_bindings;
  };

  assert(context.matched_shader_stage.has_value() && context.matched_shader_hash != 0u && context.matched_stage_state.has_value());
  if (!context.matched_shader_stage.has_value() || context.matched_shader_hash == 0u || !context.matched_stage_state.has_value()) return {};

  if (pending_post_command_id != context.command_id) {
    pending_post_command_data.clear();
    pending_post_command_id = context.command_id;
  }

  const bool is_dispatch = context.IsDispatch();
  float resource_tag = -1;
  if (!is_dispatch && resource_tag_float != nullptr) {
    auto* swapchain_state = renodx::utils::command_action::GetSwapchainState(&context);
    if (swapchain_state == nullptr) {
      reshade::log::message(reshade::log::level::error, "mods::shader::OnCommandAction(swapchain state is null)");
    } else if (!swapchain_state->current_render_targets.empty()) {
      resource_tag = renodx::utils::resource::GetResourceTag(swapchain_state->current_render_targets.at(0));
    }
  }

  const auto handle_stage = [&](reshade::api::pipeline_stage shader_stage, const CustomShader& custom_shader) -> DrawResponse {
    auto& state = *context.matched_stage_state;
    DrawResponse response = {};

    if (state.pipeline == 0u) return response;

    reshade::api::pipeline_layout pipeline_layout = {};
    if (state.pipeline_details != nullptr) {
      pipeline_layout = state.pipeline_details->layout;
    } else {
      utils::pipeline::GetPipelineInfo(state.pipeline, [&](const auto& info) {
        pipeline_layout = info.layout;
      });
    }
    if (state.pipeline_details == nullptr) {
      renodx::utils::shader::PopulateStageState(&state);
    }
    if (state.pipeline_details == nullptr) return response;

    const uint32_t shader_hash = context.matched_shader_hash;
    const CustomShader* custom_shader_info = &custom_shader;

#ifdef DEBUG_LEVEL_1
    std::stringstream s;
    s << "mods::shader::OnCommandAction(found shader: ";
    s << PRINT_CRC32(shader_hash);
    s << ")";
    reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif

    if (custom_shader_info->on_draw != nullptr) {
      bool should_draw = custom_shader_info->on_draw(context.cmd_list);
      if (!should_draw) {
#ifdef DEBUG_LEVEL_1
        std::stringstream s;
        s << "mods::shader::OnCommandAction(bypass draw: ";
        s << PRINT_CRC32(shader_hash);
        s << ")";
        reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif
        response.bypass_draw = true;
        return response;
      }
    }

    if (custom_shader_info->on_drawn != nullptr) {
      response.on_drawn = &custom_shader_info->on_drawn;
    }

    if (custom_shader_info->on_replace != nullptr) {
      bool should_replace = custom_shader_info->on_replace(context.cmd_list);
      if (!should_replace) {
#ifdef DEBUG_LEVEL_1
        std::stringstream s;
        s << "mods::shader::OnCommandAction(Not replacing: ";
        s << PRINT_CRC32(shader_hash);
        s << ", stage:" << state.stage;
        s << ")";
        reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif
        // state.replacement_pipeline = {0u};
        return response;
      }
    }

    bool should_inject = true;
    if (custom_shader_info->on_inject != nullptr) {
      should_inject = custom_shader_info->on_inject(context.cmd_list);
    }

    const auto custom_pipeline = custom_shader_info->get_replacement_pipeline != nullptr
                                     ? custom_shader_info->get_replacement_pipeline(context.cmd_list)
                                     : reshade::api::pipeline{0u};
    reshade::api::pipeline resolved_replacement = {0u};
    auto resolved_stages = static_cast<reshade::api::pipeline_stage>(0u);
    bool replacement_ready = false;
    if (custom_pipeline.handle == 0u) {
      replacement_ready = utils::shader::WithReplacementPipeline(state.pipeline, [&](auto replacement, auto stages) {
        resolved_replacement = replacement;
        resolved_stages = stages;
      });
    }

    // Perform Push
    const bool use_d3d12_root_cbv_injection = use_root_signature_cbv
                                               && context.cmd_list->get_device()->get_api() == reshade::api::device_api::d3d12;
    if (shader_injection_size != 0 && should_inject && !use_d3d12_root_cbv_injection) {
      if (state.pipeline_details->injection_layout == 0u || state.pipeline_details->injection_index == -1) {
        assert(false && "custom shader injection requested but injection layout/index is missing");
#ifdef DEBUG_LEVEL_1
        utils::pipeline_layout::UpdatePipelineLayoutData(pipeline_layout, [&](utils::pipeline_layout::PipelineLayoutData& mutable_layout_data) {
          if (mutable_layout_data.failed_injection) return;
          mutable_layout_data.failed_injection = true;
          std::stringstream s;
          s << "mods::shader::PushShaderInjections(did not find modded pipeline root index";
          s << ", layout: " << PRINT_PTR(pipeline_layout.handle);
          s << ")";
          reshade::log::message(reshade::log::level::warning, s.str().c_str());
        });
#endif
        return response;
      }

      auto visibility = reshade::api::shader_stage::all;
      if (!use_pipeline_layout_cloning) {
        visibility = state.pipeline_details->injection_visibility;
      }
      const uint32_t injection_offset = constant_buffer_offset != 0
                                            ? constant_buffer_offset
                                            : state.pipeline_details->injection_constant_buffer_offset;
      // D3D10/11 push constants replace native CBV slots; D3D12 uses a new root parameter.
      if (revert_constant_buffer_ranges
          && state.pipeline_details->injection_register_index >= 0
          && expected_constant_buffer_space == 0u
          && (context.cmd_list->get_device()->get_api() == reshade::api::device_api::d3d10
              || context.cmd_list->get_device()->get_api() == reshade::api::device_api::d3d11)) {
        const auto slot = static_cast<uint32_t>(state.pipeline_details->injection_register_index);
        auto binding = renodx::utils::state::GetSnapshot(context.cmd_list);
        if (binding.has_value()) {
          response.constant_buffer_bindings.push_back({.snapshot = std::move(*binding), .slot = slot});
        }
      }
      renodx::utils::constants::PushShaderInjections(
          context.cmd_list,
          state.pipeline_details->injection_layout,
          static_cast<uint32_t>(state.pipeline_details->injection_index),
          shader_stage == reshade::api::pipeline_stage::compute_shader,
          {shader_injection, shader_injection_size},
          injection_offset,
          resource_tag_float,
          resource_tag,
          visibility);
    }

    bool applied_replacement = false;
    if (custom_pipeline.handle != 0u) {
      context.cmd_list->bind_pipeline(state.applied_stage, custom_pipeline);
      applied_replacement = true;
    } else {
      if (replacement_ready) {
        if (resolved_replacement.handle == 0u) {
          applied_replacement = true;
        } else if (utils::bitwise::HasFlag(resolved_stages, state.stage)) {
          context.cmd_list->bind_pipeline(state.applied_stage, resolved_replacement);
          applied_replacement = true;
        }
      }
    }

    if (!custom_shader_info->views.empty()) {
      if (use_pipeline_layout_cloning && !applied_replacement) {
#ifdef DEBUG_LEVEL_0
        std::stringstream s;
        s << "mods::shader::OnCommandAction(";
        s << "descriptor injection unavailable for shader ";
        s << PRINT_CRC32(custom_shader_info->crc32);
        s << ": replacement pipeline was not applied";
        s << ", pipeline: " << PRINT_PTR(state.pipeline.handle);
        s << ", injection layout: " << PRINT_PTR(state.pipeline_details->injection_layout.handle);
        s << ")";
        reshade::log::message(reshade::log::level::warning, s.str().c_str());
#endif
      } else if (state.pipeline_details->injection_layout == 0u) {
        assert(false && "custom shader view binding requires an injection layout");
#ifdef DEBUG_LEVEL_0
        std::stringstream s;
        s << "mods::shader::OnCommandAction(";
        s << "descriptor push unavailable for shader ";
        s << PRINT_CRC32(custom_shader_info->crc32);
        s << ": injection layout missing";
        s << ", pipeline: " << PRINT_PTR(state.pipeline.handle);
        s << ", original layout: " << PRINT_PTR(pipeline_layout.handle);
        s << ")";
        reshade::log::message(reshade::log::level::warning, s.str().c_str());
#endif
      } else if (state.pipeline_details->descriptor_push_locations.empty()) {
        assert(false && "custom shader view binding requires descriptor push locations");
#ifdef DEBUG_LEVEL_0
        std::stringstream s;
        s << "mods::shader::OnCommandAction(";
        s << "descriptor push unavailable for shader ";
        s << PRINT_CRC32(custom_shader_info->crc32);
        s << ": descriptor push locations missing";
        s << ", pipeline: " << PRINT_PTR(state.pipeline.handle);
        s << ", injection layout: " << PRINT_PTR(state.pipeline_details->injection_layout.handle);
        s << ")";
        reshade::log::message(reshade::log::level::warning, s.str().c_str());
#endif
      } else {
        struct PendingDescriptorPush {
          uint32_t layout_param = 0u;
          uint32_t binding = 0u;
          reshade::api::descriptor_type type = static_cast<reshade::api::descriptor_type>(0u);
          reshade::api::resource_view view = {0u};
          reshade::api::buffer_range constants = {};
        };

        auto* device = context.cmd_list->get_device();
        const auto descriptor_stages =
          (shader_stage == reshade::api::pipeline_stage::compute_shader
             ? reshade::api::shader_stage::all_compute
             : reshade::api::shader_stage::all_graphics);
        const bool is_vulkan = device->get_api() == reshade::api::device_api::vulkan;
        if (is_vulkan) {
          auto* device_data = utils::data::Get<DeviceData>(device);
          const auto& slot = device_data->vulkan_binding_slots[custom_shader_info->binding_slot];
          response.bypass_draw = !slot->bind(
            context.cmd_list, state.pipeline_details->injection_layout, descriptor_stages);
          return response;
        }

        static thread_local std::vector<PendingDescriptorPush> pending_descriptor_pushes;
        if (pending_descriptor_pushes.size() < custom_shader_info->views.size()) {
          pending_descriptor_pushes.resize(custom_shader_info->views.size());
        }
        uint32_t pending_descriptor_push_count = 0u;

        bool has_missing_view = false;
        for (const auto& view_binding : custom_shader_info->views) {
          const auto location_it = state.pipeline_details->descriptor_push_locations.find(
              {view_binding.type, view_binding.slot, view_binding.space});
          if (location_it == state.pipeline_details->descriptor_push_locations.end()) {
            assert(false && "custom shader view binding location is missing");
#ifdef DEBUG_LEVEL_0
            std::stringstream s;
            s << "mods::shader::OnCommandAction(";
            s << "view binding location missing for shader ";
            s << PRINT_CRC32(custom_shader_info->crc32);
            s << ": type=" << view_binding.type;
            s << ", slot=" << view_binding.slot;
            s << ", space=" << view_binding.space;
            s << ")";
            reshade::log::message(reshade::log::level::warning, s.str().c_str());
#endif
            has_missing_view = true;
            break;
          }

          reshade::api::resource_view view = {0u};
          reshade::api::buffer_range constants = {};
          if (view_binding.type == reshade::api::descriptor_type::constant_buffer) {
            assert(view_binding.get_view == nullptr);
            assert(view_binding.get_constants_range != nullptr);
            constants = view_binding.get_constants_range(context.cmd_list);
          } else {
            assert(view_binding.get_view != nullptr
                   && view_binding.get_constants == nullptr
                   && view_binding.get_constants_range == nullptr);
            view = view_binding.get_view(context.cmd_list);
          }
          if (view.handle == 0u && constants.buffer.handle == 0u) {
            assert(false && "custom shader view binding returned a null view");
#ifdef DEBUG_LEVEL_0
            std::stringstream s;
            s << "mods::shader::OnCommandAction(";
            s << "view binding returned null for shader ";
            s << PRINT_CRC32(custom_shader_info->crc32);
            s << ", slot=" << view_binding.slot;
            s << ", space=" << view_binding.space;
            s << ")";
            reshade::log::message(reshade::log::level::warning, s.str().c_str());
#endif
            has_missing_view = true;
            break;
          }

          pending_descriptor_pushes[pending_descriptor_push_count++] = {
              .layout_param = location_it->second.first,
              .binding = location_it->second.second,
              .type = view_binding.type,
              .view = view,
              .constants = constants,
          };
        }

        if (has_missing_view) {
          response.bypass_draw = true;
          return response;
        }

        std::sort(
            pending_descriptor_pushes.begin(),
            pending_descriptor_pushes.begin() + pending_descriptor_push_count,
            [](const PendingDescriptorPush& lhs, const PendingDescriptorPush& rhs) {
              if (lhs.layout_param != rhs.layout_param) return lhs.layout_param < rhs.layout_param;
              if (lhs.type != rhs.type) return lhs.type < rhs.type;
              return lhs.binding < rhs.binding;
            });

        static thread_local std::vector<reshade::api::resource_view> descriptor_views;
        static thread_local std::vector<reshade::api::buffer_range> descriptor_constants;
        if (descriptor_views.size() < pending_descriptor_push_count) {
          descriptor_views.resize(pending_descriptor_push_count);
          descriptor_constants.resize(pending_descriptor_push_count);
        }
        size_t span_begin = 0u;
        while (span_begin < pending_descriptor_push_count) {
          const auto& first_view_push = pending_descriptor_pushes[span_begin];
          descriptor_views[0] = first_view_push.view;
          descriptor_constants[0] = first_view_push.constants;
          uint32_t descriptor_view_count = 1u;

          size_t span_end = span_begin + 1u;
          uint32_t previous_binding = first_view_push.binding;
          while (span_end < pending_descriptor_push_count) {
            const auto& next_view_push = pending_descriptor_pushes[span_end];
            if (next_view_push.layout_param != first_view_push.layout_param
                || next_view_push.type != first_view_push.type
                || next_view_push.binding != previous_binding + 1u) {
              break;
            }
            descriptor_views[descriptor_view_count] = next_view_push.view;
            descriptor_constants[descriptor_view_count++] = next_view_push.constants;
            previous_binding = next_view_push.binding;
            ++span_end;
          }

          const reshade::api::descriptor_table_update update{
              .binding = first_view_push.binding,
              .array_offset = 0,
              .count = descriptor_view_count,
              .type = first_view_push.type,
              .descriptors = first_view_push.type == reshade::api::descriptor_type::constant_buffer
                                 ? static_cast<const void*>(descriptor_constants.data())
                                 : static_cast<const void*>(descriptor_views.data()),
          };

          if (descriptor_stages == reshade::api::shader_stage::all_graphics
                     && context.cmd_list->get_device()->get_api() == reshade::api::device_api::d3d12
                     && first_view_push.type == reshade::api::descriptor_type::buffer_unordered_access_view
                     && first_view_push.binding == 0u
                     && descriptor_view_count == 1u) {
            // ReShade binds D3D12 graphics buffer UAV root descriptors as SRVs.
            // Bypass that setter for this root-descriptor case instead of issuing
            // an invalid graphics SRV bind before the native UAV bind.
            auto* native_cmd_list = reinterpret_cast<ID3D12GraphicsCommandList*>(context.cmd_list->get_native());
            native_cmd_list->SetGraphicsRootUnorderedAccessView(
                first_view_push.layout_param,
                context.cmd_list->get_device()->get_resource_view_gpu_address(descriptor_views[0]));
          } else {
            context.cmd_list->push_descriptors(
                descriptor_stages,
                state.pipeline_details->injection_layout,
                first_view_push.layout_param,
                update);
          }

          span_begin = span_end;
        }
      }
    }

    return response;
  };

  DrawResponse response = handle_stage(*context.matched_shader_stage, context.template GetCallbackData<T>());

  renodx::utils::command_action::CallbackResult<Context> result = {
      .bypass = response.bypass_draw,
  };
  if (response.bypass_draw) {
    for (auto it = response.constant_buffer_bindings.rbegin();
         it != response.constant_buffer_bindings.rend(); ++it) {
      it->snapshot.RestoreConstantBufferBindings(it->slot, is_dispatch);
    }
    return result;
  }

  struct PostCommandAction {
    static void AfterCommand(Context& context, const void* data) {
      const auto* post_data = static_cast<const PostCommandData*>(data);
      assert(post_data != nullptr);
      if (post_data == nullptr) return;
      if (post_data->on_drawn != nullptr && static_cast<bool>(*post_data->on_drawn)) {
        (*post_data->on_drawn)(context.cmd_list);
      }
    }

    static void RestoreBindings(Context& context, const void* data) {
      const auto* post_data = static_cast<const PostCommandData*>(data);
      assert(post_data != nullptr);
      if (post_data == nullptr) return;
      assert(!pending_post_command_data.empty() && &pending_post_command_data.back() == post_data);
      for (auto it = post_data->constant_buffer_bindings.rbegin();
           it != post_data->constant_buffer_bindings.rend(); ++it) {
        it->snapshot.RestoreConstantBufferBindings(it->slot, context.IsDispatch());
      }
      pending_post_command_data.pop_back();
    }
  };

  if (response.on_drawn != nullptr || !response.constant_buffer_bindings.empty()) {
    pending_post_command_data.push_back({
        .on_drawn = response.on_drawn,
        .constant_buffer_bindings = std::move(response.constant_buffer_bindings),
    });
    result.replay = true;
    if (response.on_drawn != nullptr) {
      result.post_callback = PostCommandAction::AfterCommand;
    }
    result.post_data = &pending_post_command_data.back();
    result.finalize_callback = PostCommandAction::RestoreBindings;
  }

  return result;
};

inline void OnPresent(
    reshade::api::command_queue* queue,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect* /*source_rect*/,
    const reshade::api::rect* /*dest_rect*/,
    uint32_t /*dirty_rect_count*/,
    const reshade::api::rect* /*dirty_rects*/) {
  auto* data = renodx::utils::data::Get<DeviceData>(swapchain->get_device());
  if (data == nullptr) return;

  if (using_counted_shaders) {
    counted_shaders.clear();
  }

  if (use_root_signature_cbv
      && swapchain->get_device()->get_api() == reshade::api::device_api::d3d12
      && data->root_signature_buffer_state.ready.load(std::memory_order_acquire)) {
    auto* device = swapchain->get_device();
    const std::unique_lock lock(data->root_signature_buffer_state.mutex);
    const auto& range = data->root_signature_buffer_range;
    if (range.buffer.handle != 0u) {
      void* mapped_data = nullptr;
      if (!device->map_buffer_region(
              range.buffer,
              range.offset,
              shader_injection_size * sizeof(float),
              reshade::api::map_access::write_only,
              &mapped_data)) {
              reshade::log::message(reshade::log::level::error,
                    "mods::shader::OnPresent(failed to map root-signature constants buffer)");
              assert(false && "root-signature constants buffer update failed");
        return;
      }
      std::memcpy(mapped_data, shader_injection, shader_injection_size * sizeof(float));
      device->unmap_buffer_region(range.buffer);
    }
  }

  if (push_injections_on_present) {
    auto* cmd_list = queue->get_immediate_command_list();
    auto pipeline = renodx::utils::state::GetBoundShaderPipeline(
        cmd_list, reshade::api::pipeline_stage::pixel_shader);
    if (pipeline.handle == 0u) {
      pipeline = renodx::utils::state::GetBoundShaderPipeline(
          cmd_list, reshade::api::pipeline_stage::vertex_shader);
    }
    reshade::api::pipeline_layout injection_layout = {0u};
    int32_t injection_index = -1;
    int32_t injection_offset = 0;
    reshade::api::shader_stage visibility = reshade::api::shader_stage::all;
    renodx::utils::shader::GetPipelineShaderDetails(pipeline, [&](const auto& details) {
      injection_layout = details.injection_layout;
      injection_index = details.injection_index;
      injection_offset = details.injection_constant_buffer_offset;
      if (!use_pipeline_layout_cloning) {
        visibility = details.injection_visibility;
      }
    });
    if (injection_layout.handle != 0u && injection_index != -1) {
      renodx::utils::constants::PushShaderInjections(
          cmd_list,
          injection_layout,
          static_cast<uint32_t>(injection_index),
          false,
          {shader_injection, shader_injection_size},
          (constant_buffer_offset != 0 ? constant_buffer_offset : injection_offset),
          nullptr,
          0.f,
          visibility);
    }
  }
}

static bool attached = false;

template <typename T = float*, std::ranges::range CustomShaderList>
  requires std::convertible_to<std::ranges::range_value_t<CustomShaderList>, CustomShader>
static void Use(DWORD fdw_reason, const CustomShaderList& new_custom_shaders, T* new_injections = nullptr) {
  if (fdw_reason == DLL_PROCESS_ATTACH) {
    using_custom_replace = false;
    using_custom_inject = false;
    using_counted_shaders = false;
    for (const auto& custom_shader : new_custom_shaders) {
      if (custom_shader.on_replace != nullptr) using_custom_replace = true;
      if (custom_shader.on_inject != nullptr) using_custom_inject = true;
      if (custom_shader.index != -1) using_counted_shaders = true;
    }
    renodx::utils::shader::use_replace_on_bind = !(using_custom_replace || using_custom_inject);
    renodx::utils::state::use_pipeline_tracking = true;
    renodx::utils::state::use_snapshot |= revert_constant_buffer_ranges;
    renodx::utils::state::Use(fdw_reason);
  }

  renodx::utils::shader::Use(fdw_reason);
  if (resource_tag_float != nullptr) {
    renodx::utils::resource::Use(fdw_reason);
  }
  if (invoked_custom_swapchain_shader != nullptr) {
    renodx::utils::swapchain::Use(fdw_reason);
  }
  renodx::utils::pipeline_layout::Use(fdw_reason);
  renodx::utils::descriptor::Use(fdw_reason);

  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (attached) return;
      attached = true;
      reshade::log::message(reshade::log::level::info, "mods::shader attached.");

      reshade::register_event<reshade::addon_event::init_device>(OnInitDevice);
      reshade::register_event<reshade::addon_event::destroy_device>(OnDestroyDevice);

      // Copy from wrapper's native map into runtime mutable map
      custom_shaders.clear();
      custom_shaders.reserve(new_custom_shaders.size());
      for (const auto& custom_shader : new_custom_shaders) {
        const auto slot = custom_shaders.size();
        auto [entry, inserted] = custom_shaders.emplace(custom_shader.crc32, custom_shader);
        if (inserted) {
          entry->second.binding_slot = slot;
        }
      }

      custom_shaders.rehash(custom_shaders.size());

      if (using_counted_shaders || push_injections_on_present || use_root_signature_cbv) {
        reshade::register_event<reshade::addon_event::present>(OnPresent);
      }

      if (!manual_shader_scheduling) {
        if (force_pipeline_cloning || use_pipeline_layout_cloning) {
          for (const auto& [hash, shader] : (custom_shaders)) {
            for (const auto& [device, code] : shader.code_by_device) {
              renodx::utils::shader::UpdateReplacements({{hash, code}}, false, true, {device});
            }
            if (!shader.code.empty()) {
              renodx::utils::shader::QueueRuntimeReplacement(hash, shader.code);
            }
          }
        } else {
          for (const auto& [hash, shader] : (custom_shaders)) {
            bool compile_supported = shader.on_replace == nullptr && shader.index == -1;
            for (const auto& [device, code] : shader.code_by_device) {
              renodx::utils::shader::UpdateReplacements({{hash, code}}, compile_supported, true, {device});
            }

            if (!shader.code.empty()) {
              if (compile_supported) {
                renodx::utils::shader::QueueCompileTimeReplacement(hash, shader.code);
              }
              // Use Runtime as fallback
              renodx::utils::shader::QueueRuntimeReplacement(hash, shader.code);
            }
          }
        }
      }

      {
        for (const auto& [hash, shader] : custom_shaders) {
          assert(hash != 0u && "Custom shader hash zero is reserved for command-wide callbacks.");
          if (hash == 0u) continue;
          renodx::utils::command_action::Register(
              OnCommandAction,
              {
                  .shader_hash = hash,
                  .command_types = renodx::utils::command_action::COMMAND_TYPE_DIRECT_DRAW
                                   | renodx::utils::command_action::COMMAND_TYPE_DISPATCH
                                   | renodx::utils::command_action::COMMAND_TYPE_DISPATCH_MESH
                                   | renodx::utils::command_action::COMMAND_TYPE_INDIRECT,
              },
              &shader);
        }
      }
      renodx::utils::command_action::Use(fdw_reason);

      {
        std::stringstream s;
        s << "mods::shader(Attached Custom Shaders: " << custom_shaders.size();
        s << " from " << reinterpret_cast<uintptr_t>(&new_custom_shaders);
        s << " to " << reinterpret_cast<uintptr_t>(&custom_shaders);
        s << ")";
        reshade::log::message(reshade::log::level::info, s.str().c_str());
      }

      if (mods::shader::use_pipeline_layout_cloning || (new_injections != nullptr)
          || std::any_of(custom_shaders.begin(), custom_shaders.end(), [](const auto& entry) {
               return !entry.second.views.empty();
             })) {
        if (new_injections != nullptr) {
          shader_injection_size = sizeof(T) / sizeof(uint32_t);
          shader_injection = reinterpret_cast<float*>(new_injections);
        }

        if (!mods::shader::use_pipeline_layout_cloning) {
          reshade::register_event<reshade::addon_event::create_pipeline_layout>(OnCreatePipelineLayout);
        }

        reshade::register_event<reshade::addon_event::init_pipeline_layout>(OnInitPipelineLayout);
        reshade::register_event<reshade::addon_event::destroy_pipeline_layout>(OnDestroyPipelineLayout);

        if (mods::shader::use_pipeline_layout_cloning) {
          reshade::register_event<reshade::addon_event::push_constants>(OnPushConstants);
          reshade::register_event<reshade::addon_event::push_descriptors>(OnPushDescriptors);
          reshade::register_event<reshade::addon_event::bind_descriptor_tables>(OnBindDescriptorTables);
        }

        std::stringstream s;
        s << "mods::shader(Attached Injections: " << shader_injection_size;
        s << " at " << reinterpret_cast<uintptr_t>(shader_injection);
        s << ")";
        reshade::log::message(reshade::log::level::info, s.str().c_str());
      }

      break;
    case DLL_PROCESS_DETACH:
      if (!attached) return;
      attached = false;
      reshade::unregister_event<reshade::addon_event::init_device>(OnInitDevice);
      reshade::unregister_event<reshade::addon_event::destroy_device>(OnDestroyDevice);

      reshade::unregister_event<reshade::addon_event::present>(OnPresent);

      renodx::utils::command_action::Unregister(OnCommandAction);
      renodx::utils::command_action::Use(fdw_reason);
      renodx::utils::state::Use(fdw_reason);

      reshade::unregister_event<reshade::addon_event::create_pipeline_layout>(OnCreatePipelineLayout);

      reshade::unregister_event<reshade::addon_event::init_pipeline_layout>(OnInitPipelineLayout);
      reshade::unregister_event<reshade::addon_event::destroy_pipeline_layout>(OnDestroyPipelineLayout);

      reshade::unregister_event<reshade::addon_event::push_constants>(OnPushConstants);
      reshade::unregister_event<reshade::addon_event::push_descriptors>(OnPushDescriptors);
      reshade::unregister_event<reshade::addon_event::bind_descriptor_tables>(OnBindDescriptorTables);

      break;
  }
}

template <typename T = float*, std::ranges::range CustomShaderPairs>
  requires std::convertible_to<std::ranges::range_value_t<CustomShaderPairs>, std::pair<uint32_t, CustomShader>>
static void Use(DWORD fdw_reason, const CustomShaderPairs& new_custom_shaders, T* new_injections = nullptr) {
  std::vector<CustomShader> shaders;
  shaders.reserve(new_custom_shaders.size());
  for (const auto& pair : new_custom_shaders) {
    shaders.push_back(pair.second);
  }
  Use<T>(fdw_reason, shaders, new_injections);
}

}  // namespace renodx::mods::shader

/*
 * Copyright (C) 2025 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <d3d9.h>
#include <include/reshade.hpp>
#include <include/reshade_api_device.hpp>
#include <include/reshade_api_format.hpp>
#include <include/reshade_api_pipeline.hpp>
#include <include/reshade_api_resource.hpp>
#include <initializer_list>
#include <limits>
#include <optional>
#include <span>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

// Local utilities
#include "device.hpp"
#include "pipeline.hpp"
#include "resource.hpp"
#include "state.hpp"

namespace renodx::utils::render {

// Callers using capture or revert_state_after_render must request
// state::use_snapshot before state::Use(DLL_PROCESS_ATTACH), not at render time.

struct ConstantBuffersSlots {
  std::uint8_t slot = 13;
  std::uint8_t space = 0;
};

inline bool operator==(const ConstantBuffersSlots& lhs, const ConstantBuffersSlots& rhs) {
  return lhs.slot == rhs.slot && lhs.space == rhs.space;
}

struct ConstantBuffersSlotsHash {
  std::size_t operator()(const ConstantBuffersSlots& slots) const noexcept {
    return (static_cast<std::size_t>(slots.slot) << 8)
           | static_cast<std::size_t>(slots.space);
  }
};

struct DescriptorTableBinding {
  // RenderPass assigns binding while generating its descriptor tables.
  reshade::api::descriptor_range range;
  // Borrowed descriptor array. It must remain valid through Render(). Non-Vulkan
  // tables are refreshed on every call; Vulkan tables retain their first values.
  const void* descriptors = nullptr;
};

struct ResourceViewSlots {
  std::vector<reshade::api::resource_view> views;
  std::vector<reshade::api::resource_view> generated_views;
  // Helpers (used to auto populate)
  std::vector<reshade::api::resource_view_desc> view_descs;
  std::vector<reshade::api::resource> resources;
  std::vector<reshade::api::resource_desc> resource_descs;
  reshade::api::resource_usage usage = reshade::api::resource_usage::undefined;

  reshade::api::resource_view GenerateResourceView(
      reshade::api::command_list* cmd_list,
      const reshade::api::resource& resource,
      const reshade::api::resource_desc& resource_desc) {
    return GenerateResourceView(
        cmd_list,
        resource,
        resource_desc,
        reshade::api::resource_view_desc(resource_desc.texture.format));
  }

  reshade::api::resource_view GenerateResourceView(
      reshade::api::command_list* cmd_list,
      const reshade::api::resource& resource,
      const reshade::api::resource_desc& resource_desc,
      const reshade::api::resource_view_desc& view_desc) {
    auto* device = cmd_list->get_device();
    if (device == nullptr) return {0};

    reshade::api::resource_view view = {0};
    bool created_resource_view = device->create_resource_view(
        resource,
        usage,
        view_desc,
        &view);

    if (!created_resource_view) {
      assert(created_resource_view != false);
      return {0};
    }

    this->generated_views.push_back(view);

    renodx::utils::resource::ResourceUpgradeInfo* clone_target = nullptr;
    bool is_swap_chain = false;
    renodx::utils::resource::GetResourceInfo(resource, [&](const renodx::utils::resource::ResourceInfo& tracked_resource_info) {
      clone_target = tracked_resource_info.clone_target;
      is_swap_chain = tracked_resource_info.is_swap_chain;
    });

    renodx::utils::resource::UpsertResourceViewInfo(
        view,
        [&](renodx::utils::resource::ResourceViewInfo* resource_view_info, const bool inserted) {
#ifdef DEBUG_LEVEL_2
          if (!inserted) {
            assert(resource_view_info->destroyed && "ResourceViewInfo reused but it was not destroyed.");
            std::stringstream s;
            s << "utils::render::ResourceViewSlots::GenerateResourceView(reused view info, view="
              << PRINT_PTR(view.handle)
              << ")";
            reshade::log::message(reshade::log::level::warning, s.str().c_str());
          }
#endif
          *resource_view_info = {
              .device = device,
              .desc = view_desc,
              .view = view,
              .original_resource = resource,
              .resource_info = nullptr,
              .clone_target = clone_target,
              .usage = usage,
              .is_swap_chain = is_swap_chain,
          };
        });

    return view;
  }

  bool Populate(reshade::api::command_list* cmd_list) {
    if (!this->views.empty()) return true;

    // Try via resources
    if (!this->resources.empty()) {
      for (const auto& resource : this->resources) {
        auto* device = cmd_list->get_device();
        auto desc = renodx::utils::resource::GetResourceDesc(device, resource);
        if (desc.type == reshade::api::resource_type::unknown) {
#ifdef DEBUG_LEVEL_2
          {
            std::stringstream s;
            s << "utils::render::ResourceViewSlots::Populate(resource info missing, resource="
              << PRINT_PTR(resource.handle)
              << ", usage=" << static_cast<uint32_t>(this->usage)
              << ")";
            reshade::log::message(reshade::log::level::debug, s.str().c_str());
          }
#endif
          return false;
        }
        reshade::api::resource_view_desc view_desc(desc.texture.format);
        if (this->view_descs.size() > this->views.size()) {
          view_desc = this->view_descs[this->views.size()];
        }
        auto view = GenerateResourceView(cmd_list, resource, desc, view_desc);
        if (view.handle == 0) {
          assert(view.handle != 0);
          return false;
        }
        this->views.push_back(view);
        this->resource_descs.push_back(desc);
#ifdef DEBUG_LEVEL_2
        {
          std::stringstream s;
          s << "utils::render::ResourceViewSlots::Populate(view_from_resource, view="
            << PRINT_PTR(view.handle)
            << ", resource=" << PRINT_PTR(resource.handle)
            << ", usage=" << static_cast<uint32_t>(this->usage)
            << ", format=" << view_desc.format
            << ")";
          reshade::log::message(reshade::log::level::info, s.str().c_str());
        }
#endif
      }
    }

    return true;
  }
};
struct RenderTargetSlots : ResourceViewSlots {
  std::vector<reshade::api::render_pass_render_target_desc> render_pass_descs;

  RenderTargetSlots() {
    usage = reshade::api::resource_usage::render_target;
  }

  explicit RenderTargetSlots(std::vector<reshade::api::resource_view> views)
      : ResourceViewSlots(std::move(views)) {
    usage = reshade::api::resource_usage::render_target;
  }
};

struct ShaderResourceSlots : ResourceViewSlots {
  ShaderResourceSlots() {
    usage = reshade::api::resource_usage::shader_resource;
  }

  explicit ShaderResourceSlots(std::vector<reshade::api::resource_view> views)
      : ResourceViewSlots(std::move(views)) {
    usage = reshade::api::resource_usage::shader_resource;
  }
};

struct UnorderedAccessSlots : ResourceViewSlots {
  UnorderedAccessSlots() {
    usage = reshade::api::resource_usage::unordered_access;
  }

  explicit UnorderedAccessSlots(std::vector<reshade::api::resource_view> views)
      : ResourceViewSlots(std::move(views)) {
    usage = reshade::api::resource_usage::unordered_access;
  }
};

struct D3D9PrimitiveUpData {
  std::span<const uint8_t> vertices;
  std::span<const uint8_t> indexes;
  uint32_t vertex_stride = 0u;
  uint32_t index_size = 0u;
  uint32_t minimum_vertex_index = 0u;
  uint32_t vertex_count = 0u;
};

struct DrawCommand {
  enum class Type : uint8_t {
    DRAW,
    DRAW_INDEXED,
    DISPATCH,
  };

  Type type = Type::DRAW;
  uint32_t count = 0u;
  uint32_t instance_count = 1u;
  uint32_t first = 0u;
  int32_t vertex_offset = 0;
  uint32_t first_instance = 0u;
  uint32_t group_count_y = 0u;
  uint32_t group_count_z = 0u;

  static DrawCommand Draw(
      uint32_t vertex_count,
      uint32_t instance_count = 1u,
      uint32_t first_vertex = 0u,
      uint32_t first_instance = 0u) {
    return {
        .type = Type::DRAW,
        .count = vertex_count,
        .instance_count = instance_count,
        .first = first_vertex,
        .first_instance = first_instance,
    };
  }

  static DrawCommand DrawIndexed(
      uint32_t index_count,
      uint32_t instance_count = 1u,
      uint32_t first_index = 0u,
      int32_t vertex_offset = 0,
      uint32_t first_instance = 0u) {
    return {
        .type = Type::DRAW_INDEXED,
        .count = index_count,
        .instance_count = instance_count,
        .first = first_index,
        .vertex_offset = vertex_offset,
        .first_instance = first_instance,
    };
  }

  static DrawCommand Dispatch(
      uint32_t group_count_x,
      uint32_t group_count_y,
      uint32_t group_count_z) {
    return {
        .type = Type::DISPATCH,
        .count = group_count_x,
        .group_count_y = group_count_y,
        .group_count_z = group_count_z,
    };
  }

  bool Execute(reshade::api::command_list* cmd_list,
               reshade::api::primitive_topology topology = reshade::api::primitive_topology::undefined,
               const D3D9PrimitiveUpData& primitive_up = {}) const {
    if (cmd_list == nullptr) return false;
    auto* api_device = cmd_list->get_device();
    if (api_device == nullptr) return false;
    if (api_device->get_api() != reshade::api::device_api::d3d9
        || topology == reshade::api::primitive_topology::undefined) {
      switch (type) {
        case Type::DRAW:
          cmd_list->draw(count, instance_count, first, first_instance);
          return true;
        case Type::DRAW_INDEXED:
          cmd_list->draw_indexed(count, instance_count, first, vertex_offset, first_instance);
          return true;
        case Type::DISPATCH:
          cmd_list->dispatch(count, group_count_y, group_count_z);
          return true;
      }
      return false;
    }
    auto* device = reinterpret_cast<IDirect3DDevice9*>(static_cast<uintptr_t>(cmd_list->get_native()));
    if (device == nullptr || type == Type::DISPATCH || instance_count != 1u || first_instance != 0u) return false;
    const auto primitive_type = static_cast<D3DPRIMITIVETYPE>(topology);
    uint32_t primitive_count = 0u;
    switch (primitive_type) {
      case D3DPT_POINTLIST: primitive_count = count; break;
      case D3DPT_LINELIST: primitive_count = count / 2u; break;
      case D3DPT_LINESTRIP: primitive_count = (count > 1u ? count - 1u : 0u); break;
      case D3DPT_TRIANGLELIST: primitive_count = count / 3u; break;
      case D3DPT_TRIANGLESTRIP:
      case D3DPT_TRIANGLEFAN: primitive_count = (count > 2u ? count - 2u : 0u); break;
      default: return false;
    }
    if (primitive_count == 0u) return false;
    if (!primitive_up.vertices.empty()) {
      if (primitive_up.vertex_stride == 0u) return false;
      if (type == Type::DRAW) {
        if (count > primitive_up.vertices.size() / primitive_up.vertex_stride) return false;
        return SUCCEEDED(device->DrawPrimitiveUP(primitive_type, primitive_count,
            primitive_up.vertices.data(), primitive_up.vertex_stride));
      }
      if (primitive_up.index_size != sizeof(uint16_t) && primitive_up.index_size != sizeof(uint32_t)) return false;
      if (count > primitive_up.indexes.size() / primitive_up.index_size
          || static_cast<uint64_t>(primitive_up.minimum_vertex_index) + primitive_up.vertex_count
                 > primitive_up.vertices.size() / primitive_up.vertex_stride) return false;
      return SUCCEEDED(device->DrawIndexedPrimitiveUP(primitive_type,
          primitive_up.minimum_vertex_index, primitive_up.vertex_count, primitive_count,
          primitive_up.indexes.data(), primitive_up.index_size == sizeof(uint16_t) ? D3DFMT_INDEX16 : D3DFMT_INDEX32,
          primitive_up.vertices.data(), primitive_up.vertex_stride));
    }
    if (type == Type::DRAW) {
      return SUCCEEDED(device->DrawPrimitive(primitive_type, first, primitive_count));
    }

    IDirect3DIndexBuffer9* index_buffer = nullptr;
    D3DINDEXBUFFER_DESC index_desc = {};
    if (SUCCEEDED(device->GetIndices(&index_buffer))
        && index_buffer != nullptr
        && SUCCEEDED(index_buffer->GetDesc(&index_desc))) {
      const UINT index_size = index_desc.Format == D3DFMT_INDEX16 ? sizeof(uint16_t) : sizeof(uint32_t);
      void* index_data = nullptr;
      if (SUCCEEDED(index_buffer->Lock(first * index_size, count * index_size, &index_data, D3DLOCK_READONLY))) {
        uint32_t minimum_vertex_index = std::numeric_limits<uint32_t>::max();
        uint32_t maximum_vertex_index = 0u;
        for (uint32_t index = 0u; index < count; ++index) {
          const uint32_t vertex_index = index_size == sizeof(uint16_t)
                                            ? static_cast<const uint16_t*>(index_data)[index]
                                            : static_cast<const uint32_t*>(index_data)[index];
          minimum_vertex_index = std::min(minimum_vertex_index, vertex_index);
          maximum_vertex_index = std::max(maximum_vertex_index, vertex_index);
        }
        index_buffer->Unlock();
        index_buffer->Release();
        const HRESULT result = device->DrawIndexedPrimitive(
            primitive_type,
            vertex_offset,
            minimum_vertex_index,
            maximum_vertex_index - minimum_vertex_index + 1u,
            first,
            primitive_count);
        if (FAILED(result)) {
          static std::atomic<bool> failure_logged{false};
          if (!failure_logged.exchange(true, std::memory_order_relaxed)) {
            std::stringstream message;
            message << "utils::render::DrawCommand::Execute(DrawIndexedPrimitive failed, result="
                    << PRINT_PTR(result)
                    << ", base=" << vertex_offset
                    << ", min=" << minimum_vertex_index
                    << ", count=" << (maximum_vertex_index - minimum_vertex_index + 1u)
                    << ", first=" << first
                    << ", primitives=" << primitive_count << ")";
            reshade::log::message(reshade::log::level::error, message.str().c_str());
          }
        }
        return SUCCEEDED(result);
      }
    }
    if (index_buffer != nullptr) {
      index_buffer->Release();
    }

    IDirect3DVertexBuffer9* vertex_buffer = nullptr;
    UINT stream_offset = 0u;
    UINT stream_stride = 0u;
    if (FAILED(device->GetStreamSource(0u, &vertex_buffer, &stream_offset, &stream_stride))
        || vertex_buffer == nullptr
        || stream_stride == 0u) {
      if (vertex_buffer != nullptr) {
        vertex_buffer->Release();
      }
      return false;
    }
    D3DVERTEXBUFFER_DESC desc = {};
    const bool has_desc = SUCCEEDED(vertex_buffer->GetDesc(&desc));
    vertex_buffer->Release();
    if (!has_desc || desc.Size < stream_offset) return false;
    const UINT available_vertex_count = (desc.Size - stream_offset) / stream_stride;
    const UINT minimum_vertex_index = (vertex_offset < 0)
                                          ? static_cast<UINT>(-static_cast<int64_t>(vertex_offset))
                                          : 0u;
    const UINT absolute_first_vertex = static_cast<UINT>(vertex_offset + static_cast<int32_t>(minimum_vertex_index));
    if (absolute_first_vertex >= available_vertex_count) return false;
    const HRESULT result = device->DrawIndexedPrimitive(
        primitive_type,
        vertex_offset,
        minimum_vertex_index,
        available_vertex_count - absolute_first_vertex,
        first,
        primitive_count);
    if (FAILED(result)) {
      static std::atomic<bool> fallback_failure_logged{false};
      if (!fallback_failure_logged.exchange(true, std::memory_order_relaxed)) {
        std::stringstream message;
        message << "utils::render::DrawCommand::Execute(fallback DrawIndexedPrimitive failed, result="
                << PRINT_PTR(result)
                << ", base=" << vertex_offset
                << ", min=" << minimum_vertex_index
                << ", count=" << (available_vertex_count - absolute_first_vertex)
                << ", first=" << first
                << ", primitives=" << primitive_count << ")";
        reshade::log::message(reshade::log::level::error, message.str().c_str());
      }
    }
    return SUCCEEDED(result);
  }

};

class RenderPass {
 public:
  RenderTargetSlots render_target_slots;
  ShaderResourceSlots shader_resource_slots;
  UnorderedAccessSlots unordered_access_slots;

  std::vector<reshade::api::sampler_desc> sampler_descs;
  std::vector<reshade::api::sampler> samplers;
  std::vector<reshade::api::sampler> generated_samplers;

  std::unordered_map<ConstantBuffersSlots, std::span<const float>, ConstantBuffersSlotsHash> push_constants;

  reshade::api::render_pass_load_op render_target_load_op = reshade::api::render_pass_load_op::load;
  reshade::api::render_pass_store_op render_target_store_op = reshade::api::render_pass_store_op::store;

  bool auto_generate_descriptor_table_updates{true};
  std::vector<reshade::api::descriptor_table_update> descriptor_table_updates;
  std::vector<reshade::api::descriptor_table> descriptor_tables;
  // Configure register metadata and counts before the first Render(). Call
  // DestroyAll() after GPU retirement before changing the generated layout shape.
  std::vector<DescriptorTableBinding> descriptor_bindings;
  bool generated_descriptor_tables = false;

  reshade::api::pipeline_layout layout{0};
  bool generated_layout = false;

  reshade::api::pipeline pipeline{0};
  pipeline::PipelineSubobjects pipeline_subobjects{};
  bool auto_generate_render_target_formats{true};
  bool generated_pipeline = false;

  bool auto_generate_viewport{true};
  std::vector<reshade::api::viewport> viewports;
  bool auto_generate_scissors{true};
  std::vector<reshade::api::rect> scissors;

  bool flush_after_render{false};
  // Restoration is limited to the compute or graphics domain used by the pass.
  bool revert_state_after_render{true};

  std::optional<uint32_t> primary_texture_width;
  std::optional<uint32_t> primary_texture_height;
  std::optional<uint32_t> primary_texture_depth;

  uint32_t dispatch_texture2d_tilesize = 16;
  std::optional<std::tuple<uint32_t, uint32_t, uint32_t>> dispatch_group_counts;

  bool use_render_pass = true;

  RenderPass() = default;

  RenderPass(const utils::state::CommandListSnapshot& state, DrawCommand command)
      : captured_state(state), captured_command(command) {}

  RenderPass(
      [[maybe_unused]] reshade::api::command_list* cmd_list,
      const utils::state::CommandListSnapshot& state,
      DrawCommand command)
      : captured_state(state), captured_command(command) {
  }

  void Capture(const utils::state::CommandListSnapshot& state, DrawCommand command) {
    captured_state = state;
    captured_command = command;
  }

  void Capture(
      [[maybe_unused]] reshade::api::command_list* cmd_list,
      const utils::state::CommandListSnapshot& state,
      DrawCommand command) {
    captured_state = state;
    captured_command = command;
  }

  void ClearCapture(bool retain_d3d9_primitive_up_data = false) {
    captured_state.reset();
    captured_command.reset();
    if (!retain_d3d9_primitive_up_data) {
      captured_d3d9_vertex_data.clear();
      captured_d3d9_index_data.clear();
      captured_d3d9_vertex_stride = 0u;
      captured_d3d9_index_size = 0u;
      captured_d3d9_minimum_vertex_index = 0u;
      captured_d3d9_vertex_count = 0u;
    }
  }

  void SetCapturedD3D9PrimitiveUpData(
      const void* vertex_data,
      size_t vertex_data_size,
      uint32_t vertex_stride,
      const void* index_data = nullptr,
      size_t index_data_size = 0u,
      uint32_t index_size = 0u,
      uint32_t minimum_vertex_index = 0u,
      uint32_t vertex_count = 0u) {
    captured_d3d9_vertex_data.clear();
    captured_d3d9_index_data.clear();
    captured_d3d9_vertex_stride = 0u;
    captured_d3d9_index_size = 0u;
    captured_d3d9_minimum_vertex_index = 0u;
    captured_d3d9_vertex_count = 0u;
    if (vertex_data == nullptr || vertex_data_size == 0u || vertex_stride == 0u) return;
    const auto* vertex_bytes = static_cast<const uint8_t*>(vertex_data);
    captured_d3d9_vertex_data.assign(vertex_bytes, vertex_bytes + vertex_data_size);
    captured_d3d9_vertex_stride = vertex_stride;
    if (index_data == nullptr || index_data_size == 0u) return;
    if (index_size != sizeof(uint16_t) && index_size != sizeof(uint32_t)) {
      captured_d3d9_vertex_data.clear();
      captured_d3d9_vertex_stride = 0u;
      return;
    }
    const auto* index_bytes = static_cast<const uint8_t*>(index_data);
    captured_d3d9_index_data.assign(index_bytes, index_bytes + index_data_size);
    captured_d3d9_index_size = index_size;
    captured_d3d9_minimum_vertex_index = minimum_vertex_index;
    captured_d3d9_vertex_count = vertex_count;
  }

  [[nodiscard]] bool IsCaptured() const {
    return captured_state.has_value() && captured_command.has_value();
  }

  [[nodiscard]] bool IsComputePass() const {
    if (captured_command.has_value()) {
      return captured_command->type == DrawCommand::Type::DISPATCH;
    }
    return !pipeline_subobjects.compute_shader.empty();
  }

  bool Render(
      reshade::api::command_list* cmd_list,
      reshade::api::command_queue* queue = nullptr) {
    if (cmd_list == nullptr) return false;

    auto* device = cmd_list->get_device();
    if (device == nullptr) return false;
    const auto is_vulkan = device->get_api() == reshade::api::device_api::vulkan;

    if (this->IsCaptured()) {
      const bool is_compute_pass = this->IsComputePass();
      std::optional<utils::state::CommandListSnapshot> previous_state;
      if (this->revert_state_after_render) {
        previous_state = utils::state::GetSnapshot(cmd_list);
        if (!previous_state.has_value()) {
          reshade::log::message(
              reshade::log::level::error,
              "utils::render::RenderPass(GetSnapshot failed before captured replay; enable state::use_snapshot before attach)");
          return false;
        }
      }

      bool applied = false;
      if (is_compute_pass) {
        applied = captured_state->ApplyCompute(true, cmd_list);
      } else {
        applied = captured_state->ApplyGraphics(true, cmd_list);
      }
      bool executed = false;
      if (applied) {
        executed = captured_command->Execute(cmd_list, captured_state->GetPrimitiveTopology(),
            {.vertices = captured_d3d9_vertex_data,
             .indexes = captured_d3d9_index_data,
             .vertex_stride = captured_d3d9_vertex_stride,
             .index_size = captured_d3d9_index_size,
             .minimum_vertex_index = captured_d3d9_minimum_vertex_index,
             .vertex_count = captured_d3d9_vertex_count});
      }
      if (previous_state.has_value()) {
        if (is_compute_pass) {
          previous_state->ApplyCompute();
        } else {
          previous_state->ApplyGraphics();
        }
      }
      return executed;
    }

#ifdef DEBUG_LEVEL_2
    reshade::log::message(reshade::log::level::info, "utils::render::RenderPass(DEBUG_LEVEL_2 active)");
#endif

    if (!this->render_target_slots.Populate(cmd_list)) {
#ifdef DEBUG_LEVEL_2
      reshade::log::message(reshade::log::level::warning, "utils::render::RenderPass(RenderTargetSlots::Populate failed)");
#endif
      return false;
    }
    if (!this->shader_resource_slots.Populate(cmd_list)) {
#ifdef DEBUG_LEVEL_2
      reshade::log::message(reshade::log::level::warning, "utils::render::RenderPass(ShaderResourceSlots::Populate failed)");
#endif
      return false;
    }
    if (!this->unordered_access_slots.Populate(cmd_list)) {
#ifdef DEBUG_LEVEL_2
      reshade::log::message(reshade::log::level::warning, "utils::render::RenderPass(UnorderedAccessSlots::Populate failed)");
#endif
      return false;
    }

#ifdef DEBUG_LEVEL_2
    {
      std::stringstream s;
      s << "utils::render::RenderPass(rt_views=" << this->render_target_slots.views.size();
      for (size_t i = 0; i < this->render_target_slots.views.size(); ++i) {
        const auto& view = this->render_target_slots.views[i];
        auto res = renodx::utils::resource::GetResourceFromView(device, view);
        auto desc = renodx::utils::resource::GetResourceViewDesc(device, view);
        s << " [" << i << " view=" << PRINT_PTR(view.handle)
          << " res=" << PRINT_PTR(res.handle)
          << " format=" << desc.format
          << " type=" << desc.type << "]";
      }
      s << ")";
      reshade::log::message(reshade::log::level::info, s.str().c_str());
    }
    {
      std::stringstream s;
      s << "utils::render::RenderPass(srv_views=" << this->shader_resource_slots.views.size();
      for (size_t i = 0; i < this->shader_resource_slots.views.size(); ++i) {
        const auto& view = this->shader_resource_slots.views[i];
        auto res = renodx::utils::resource::GetResourceFromView(device, view);
        auto desc = renodx::utils::resource::GetResourceViewDesc(device, view);
        s << " [" << i << " view=" << PRINT_PTR(view.handle)
          << " res=" << PRINT_PTR(res.handle)
          << " format=" << desc.format
          << " type=" << desc.type << "]";
      }
      s << ")";
      reshade::log::message(reshade::log::level::info, s.str().c_str());
    }
#endif

    // Generate Samplers

    auto sampler_size = samplers.size();
    auto sampler_desc_size = sampler_descs.size();
    if (sampler_size < sampler_desc_size) {
      samplers.resize(sampler_desc_size);
      auto sampler_insert_index = sampler_size;
      while (sampler_insert_index < sampler_desc_size) {
        reshade::api::sampler sampler = {0};
        device->create_sampler(sampler_descs[sampler_insert_index], &sampler);
        samplers[sampler_insert_index] = sampler;
        generated_samplers.push_back(sampler);
        ++sampler_insert_index;
      }
    }

    if (this->auto_generate_descriptor_table_updates) {
      descriptor_table_updates.clear();

      if (is_vulkan) {
        uint32_t current_vk_binding = 0;

        // Match HLSL register declaration order in Vulkan set 0. SRV -> Sampler -> UAV
        // Vulkan binding is based on order
        if (!this->shader_resource_slots.views.empty()) {
          const auto srv_count = static_cast<uint32_t>(this->shader_resource_slots.views.size());
          descriptor_table_updates.push_back({
              .table = {},
              .binding = current_vk_binding,
              .array_offset = 0,
              .count = srv_count,
              .type = reshade::api::descriptor_type::texture_shader_resource_view,
              .descriptors = this->shader_resource_slots.views.data(),
          });
          current_vk_binding += srv_count;
        }

        if (!samplers.empty()) {
          const auto sampler_count = static_cast<uint32_t>(samplers.size());
          descriptor_table_updates.push_back({
              .table = {},
              .binding = current_vk_binding,
              .array_offset = 0,
              .count = sampler_count,
              .type = reshade::api::descriptor_type::sampler,
              .descriptors = samplers.data(),
          });
          current_vk_binding += sampler_count;
        }

        if (!this->unordered_access_slots.views.empty()) {
          const auto uav_count = static_cast<uint32_t>(this->unordered_access_slots.views.size());
          descriptor_table_updates.push_back({
              .table = {},
              .binding = current_vk_binding,
              .array_offset = 0,
              .count = uav_count,
              .type = reshade::api::descriptor_type::texture_unordered_access_view,
              .descriptors = this->unordered_access_slots.views.data(),
          });
          current_vk_binding += uav_count;
        }

        for (const auto& binding : descriptor_bindings) {
          if (binding.range.count == 0u || binding.descriptors == nullptr) {
            reshade::log::message(
                reshade::log::level::error,
                "utils::render::RenderPass(invalid descriptor_binding: zero count or null descriptors)");
            return false;
          }
          descriptor_table_updates.push_back({
              .table = {},
              .binding = current_vk_binding,
              .array_offset = 0u,
              .count = binding.range.count,
              .type = binding.range.type,
              .descriptors = binding.descriptors,
          });
          current_vk_binding += binding.range.count;
        }

#ifdef DEBUG_LEVEL_2
        if (!descriptor_table_updates.empty()) {
          uint32_t expected_binding = 0;
          for (const auto& update : descriptor_table_updates) {
            assert(update.binding == expected_binding && "Vulkan binding index out of order in descriptor_table_updates.");
            expected_binding += update.count;
          }
          assert(expected_binding == current_vk_binding && "Vulkan final binding mismatch with cumulative count.");
        }
#endif
      }

      // Samplers
      if (!is_vulkan && !samplers.empty()) {
        descriptor_table_updates.push_back({
            .table = {},
            .binding = 0,
            .array_offset = 0,
            .count = static_cast<uint32_t>(samplers.size()),
            .type = reshade::api::descriptor_type::sampler,
            .descriptors = samplers.data(),
        });
      }

      // SRVs
      if (!is_vulkan && !this->shader_resource_slots.views.empty()) {
        descriptor_table_updates.push_back({
            .table = {},
            .binding = 0,
            .array_offset = 0,
            .count = static_cast<uint32_t>(this->shader_resource_slots.views.size()),
            .type = reshade::api::descriptor_type::texture_shader_resource_view,
            .descriptors = this->shader_resource_slots.views.data(),
        });
      }

      // UAVs
      if (!is_vulkan && !this->unordered_access_slots.views.empty()) {
        descriptor_table_updates.push_back({
            .table = {},
            .binding = 0,
            .array_offset = 0,
            .count = static_cast<uint32_t>(this->unordered_access_slots.views.size()),
            .type = reshade::api::descriptor_type::texture_unordered_access_view,
            .descriptors = this->unordered_access_slots.views.data(),
        });
      }

      if (!is_vulkan) {
        for (const auto& binding : descriptor_bindings) {
          if (binding.range.count == 0u || binding.descriptors == nullptr) {
            reshade::log::message(
                reshade::log::level::error,
                "utils::render::RenderPass(invalid descriptor_binding: zero count or null descriptors)");
            return false;
          }
          descriptor_table_updates.push_back({
              .table = {},
              .binding = 0u,
              .array_offset = 0u,
              .count = binding.range.count,
              .type = binding.range.type,
              .descriptors = binding.descriptors,
          });
        }
      }
    }

#ifdef DEBUG_LEVEL_2
    if (!push_constants.empty()) {
      std::stringstream s;
      s << "utils::render::RenderPass(push_constants=" << push_constants.size();
      for (const auto& [slot_space, span] : push_constants) {
        s << " [b" << static_cast<uint32_t>(slot_space.slot)
          << " s" << static_cast<uint32_t>(slot_space.space)
          << " count=" << span.size();
        if (!span.empty()) {
          s << " values=";
          const size_t preview_count = std::min<size_t>(span.size(), 6);
          for (size_t i = 0; i < preview_count; ++i) {
            if (i != 0) s << ",";
            s << span[i];
          }
          if (span.size() > preview_count) {
            s << ",...";
          }
        }
        s << "]";
      }
      s << ")";
      reshade::log::message(reshade::log::level::info, s.str().c_str());
    }
#endif

#ifdef DEBUG_LEVEL_2
    {
      std::stringstream s;
      s << "utils::render::RenderPass(descriptor_table_updates=" << descriptor_table_updates.size();
      for (size_t i = 0; i < descriptor_table_updates.size(); ++i) {
        const auto& u = descriptor_table_updates[i];
        s << " [" << i << " type=" << u.type << " count=" << u.count << "]";
      }
      s << ")";
      reshade::log::message(reshade::log::level::info, s.str().c_str());
    }
#endif

    // Build pipeline layout if not supplied
    if (this->layout.handle == 0u) {
      std::vector<reshade::api::descriptor_range> descriptor_ranges = {};
      descriptor_ranges.reserve(
          (samplers.empty() ? 0u : 1u)
          + (this->shader_resource_slots.views.empty() ? 0u : 1u)
          + (this->unordered_access_slots.views.empty() ? 0u : 1u)
          + descriptor_bindings.size());
      std::vector<reshade::api::pipeline_layout_param> layout_params = {};
      // Explicit construction documents the selected overloaded pipeline layout variant.
      const auto append_descriptor_layout_param = [&](const reshade::api::descriptor_range& range) {
        if (device->get_api() == reshade::api::device_api::d3d12) {
          // NOLINTNEXTLINE(modernize-use-emplace)
          layout_params.push_back(reshade::api::pipeline_layout_param{range});
        } else {
          // NOLINTNEXTLINE(modernize-use-emplace)
          layout_params.push_back(reshade::api::pipeline_layout_param{1u, &range});
        }
      };

      if (is_vulkan) {
        uint32_t current_vk_binding = 0;

        if (!this->shader_resource_slots.views.empty()) {
          const auto srv_count = static_cast<uint32_t>(this->shader_resource_slots.views.size());
          descriptor_ranges.push_back({
              .binding = current_vk_binding,
              .dx_register_index = 0,
              .dx_register_space = 0,
              .count = srv_count,
              .visibility = reshade::api::shader_stage::all,
              .array_size = 1,
              .type = reshade::api::descriptor_type::texture_shader_resource_view,
          });
          current_vk_binding += srv_count;
        }

        if (!samplers.empty()) {
          const auto sampler_count = static_cast<uint32_t>(samplers.size());
          descriptor_ranges.push_back({
              .binding = current_vk_binding,
              .dx_register_index = 0,
              .dx_register_space = 0,
              .count = sampler_count,
              .visibility = reshade::api::shader_stage::all,
              .array_size = 1,
              .type = reshade::api::descriptor_type::sampler,
          });
          current_vk_binding += sampler_count;
        }

        if (!this->unordered_access_slots.views.empty()) {
          const auto uav_count = static_cast<uint32_t>(this->unordered_access_slots.views.size());
          descriptor_ranges.push_back({
              .binding = current_vk_binding,
              .dx_register_index = 0,
              .dx_register_space = 0,
              .count = uav_count,
              .visibility = reshade::api::shader_stage::all,
              .array_size = 1,
              .type = reshade::api::descriptor_type::texture_unordered_access_view,
          });
          current_vk_binding += uav_count;
        }

        for (const auto& binding : descriptor_bindings) {
          descriptor_ranges.push_back(binding.range);
          descriptor_ranges.back().binding = current_vk_binding;
          current_vk_binding += binding.range.count;
        }

        if (!descriptor_ranges.empty()) {
          // NOLINTNEXTLINE(modernize-use-emplace)
          layout_params.push_back(reshade::api::pipeline_layout_param{
              static_cast<uint32_t>(descriptor_ranges.size()),
              descriptor_ranges.data(),
          });
#ifdef DEBUG_LEVEL_2
          // Verify binding indexes are monotonically increasing within the Vulkan set.
          uint32_t expected_binding = 0;
          for (uint32_t i = 0; i < static_cast<uint32_t>(descriptor_ranges.size()); ++i) {
            assert(descriptor_ranges[i].binding == expected_binding && "Vulkan descriptor range binding out of order.");
            expected_binding += descriptor_ranges[i].count;
          }
#endif
        }
      }

      // Samplers
      if (!is_vulkan && !samplers.empty()) {
        descriptor_ranges.push_back({
            .binding = 0,
            .dx_register_index = 0,
            .dx_register_space = 0,
            .count = static_cast<uint32_t>(samplers.size()),
            .visibility = reshade::api::shader_stage::all,
            .array_size = 1,
            .type = reshade::api::descriptor_type::sampler,
        });
        append_descriptor_layout_param(descriptor_ranges.back());
      }

      if (!is_vulkan && !this->shader_resource_slots.views.empty()) {
        descriptor_ranges.push_back({
            .binding = 0,
            .dx_register_index = 0,
            .dx_register_space = 0,
            .count = static_cast<uint32_t>(this->shader_resource_slots.views.size()),
            .visibility = reshade::api::shader_stage::all,
            .array_size = 1,
            .type = reshade::api::descriptor_type::texture_shader_resource_view,
        });
        append_descriptor_layout_param(descriptor_ranges.back());
      }

      if (!is_vulkan && !this->unordered_access_slots.views.empty()) {
        descriptor_ranges.push_back({
            .binding = 0,
            .dx_register_index = 0,
            .dx_register_space = 0,
            .count = static_cast<uint32_t>(this->unordered_access_slots.views.size()),
            .visibility = reshade::api::shader_stage::all,
            .array_size = 1,
            .type = reshade::api::descriptor_type::texture_unordered_access_view,
        });
        append_descriptor_layout_param(descriptor_ranges.back());
      }

      if (!is_vulkan) {
        for (const auto& binding : descriptor_bindings) {
          descriptor_ranges.push_back(binding.range);
          descriptor_ranges.back().binding = 0u;
          append_descriptor_layout_param(descriptor_ranges.back());
        }
      }

      if (!push_constants.empty()) {
        for (const auto& [slot_space, span] : push_constants) {
          // NOLINTNEXTLINE(modernize-use-emplace)
          layout_params.push_back(reshade::api::pipeline_layout_param{
            reshade::api::constant_range{
              .binding = 0u,
              .dx_register_index = slot_space.slot,
              .dx_register_space = slot_space.space,
              .count = ((device->get_api() == reshade::api::device_api::d3d12
                         || device->get_api() == reshade::api::device_api::vulkan)
                            ? static_cast<uint32_t>(span.size())
                            : 1u),
              .visibility = reshade::api::shader_stage::all,
            },
          });
        }
      }

#ifdef DEBUG_LEVEL_2
      {
        std::stringstream s;
        s << "utils::render::RenderPass(layout_params=" << layout_params.size();
        for (size_t i = 0; i < layout_params.size(); ++i) {
          const auto& p = layout_params[i];
          s << " [" << i << " type=" << p.type;
          if (p.type == reshade::api::pipeline_layout_param_type::descriptor_table) {
            s << " ranges=" << p.descriptor_table.count;
            if (p.descriptor_table.count != 0u) {
              s << " desc_type=" << p.descriptor_table.ranges[0].type;
              s << " count=" << p.descriptor_table.ranges[0].count;
            }
          } else if (p.type == reshade::api::pipeline_layout_param_type::push_constants) {
            s << " dx_reg=" << p.push_constants.dx_register_index
              << " space=" << p.push_constants.dx_register_space
              << " count=" << p.push_constants.count;
          }
          s << "]";
        }
        s << ")";
        reshade::log::message(reshade::log::level::info, s.str().c_str());
      }
#endif

      bool create_pipeline_layout_result = device->create_pipeline_layout(layout_params.size(), layout_params.data(), &this->layout);
      if (!create_pipeline_layout_result) {
#ifdef DEBUG_LEVEL_2
        reshade::log::message(reshade::log::level::warning, "utils::render::RenderPass(create_pipeline_layout failed)");
#endif
        assert(create_pipeline_layout_result != false);
        return false;
      }
      generated_layout = true;
    }

    if (this->pipeline.handle == 0) {
      const bool is_compute_pipeline = this->IsComputePass();
      if (!is_compute_pipeline && this->auto_generate_render_target_formats) {
        std::vector<reshade::api::format> rt_formats;
        for (const auto& rtv : this->render_target_slots.views) {
          auto res_info_desc = renodx::utils::resource::GetResourceViewDesc(device, rtv);
          if (res_info_desc.type == reshade::api::resource_view_type::unknown) {
#ifdef DEBUG_LEVEL_2
            {
              std::stringstream s;
              s << "utils::render::RenderPass(RTV ResourceViewInfo has unknown type, rtv=" << PRINT_PTR(rtv.handle) << ")";
              reshade::log::message(reshade::log::level::warning, s.str().c_str());
            }
#endif
            assert(false && "RTV ResourceViewInfo has unknown type.");
            return false;
          }
          rt_formats.push_back(res_info_desc.format);
        }
        pipeline_subobjects.render_target_formats = rt_formats;
      }

      if (is_compute_pipeline) {
        reshade::api::shader_desc cs_desc = {
            .code = this->pipeline_subobjects.compute_shader.data(),
            .code_size = this->pipeline_subobjects.compute_shader.size(),
        };
        reshade::api::pipeline_subobject cs = {
            .type = reshade::api::pipeline_subobject_type::compute_shader,
            .count = 1,
            .data = &cs_desc,
        };
        if (!device->create_pipeline(this->layout, 1, &cs, &this->pipeline)) {
          assert(false && "Create compute pipeline failed.");
          return false;
        }
      } else {
#ifdef DEBUG_LEVEL_2
        {
          std::stringstream s;
          s << "utils::render::RenderPass(CreateRenderPipeline begin"
            << ", api=" << static_cast<uint32_t>(device->get_api())
            << ", device=" << PRINT_PTR(reinterpret_cast<uintptr_t>(device))
            << ", native_device=" << PRINT_PTR(device->get_native())
            << ", cmd_list=" << PRINT_PTR(reinterpret_cast<uintptr_t>(cmd_list))
            << ", native_cmd_list=" << PRINT_PTR(cmd_list->get_native())
            << ", queue=" << PRINT_PTR(reinterpret_cast<uintptr_t>(queue))
            << ", layout=" << PRINT_PTR(this->layout.handle)
            << ", vs=" << PRINT_PTR(reinterpret_cast<uintptr_t>(this->pipeline_subobjects.vertex_shader.data()))
            << ", vs_bytes=" << this->pipeline_subobjects.vertex_shader.size()
            << ", ps=" << PRINT_PTR(reinterpret_cast<uintptr_t>(this->pipeline_subobjects.pixel_shader.data()))
            << ", ps_bytes=" << this->pipeline_subobjects.pixel_shader.size()
            << ", rt_formats=" << this->pipeline_subobjects.render_target_formats.size();
          for (const auto format : this->pipeline_subobjects.render_target_formats) {
            s << ' ' << static_cast<uint32_t>(format);
          }
          s << ", rt_resources=" << this->render_target_slots.resources.size();
          for (const auto resource : this->render_target_slots.resources) {
            const auto desc = device->get_resource_desc(resource);
            s << " [resource=" << PRINT_PTR(resource.handle)
              << " usage=0x" << std::hex << static_cast<uint32_t>(desc.usage) << std::dec
              << " format=" << static_cast<uint32_t>(desc.texture.format) << ']';
          }
          s << ", rt_views=" << this->render_target_slots.views.size();
          for (const auto view : this->render_target_slots.views) {
            s << ' ' << PRINT_PTR(view.handle);
          }
          s << ", srv_resources=" << this->shader_resource_slots.resources.size();
          for (const auto resource : this->shader_resource_slots.resources) {
            const auto desc = device->get_resource_desc(resource);
            // unordered_access denotes UAV capability; it is not restricted to
            // compute shaders and does not replace shader_resource capability.
            s << " [resource=" << PRINT_PTR(resource.handle)
              << " usage=0x" << std::hex << static_cast<uint32_t>(desc.usage) << std::dec
              << " format=" << static_cast<uint32_t>(desc.texture.format) << ']';
          }
          s << ')';
          reshade::log::message(reshade::log::level::info, s.str().c_str());
        }
#endif
        this->pipeline = renodx::utils::pipeline::CreateRenderPipeline(
            device,
            this->layout,
            this->pipeline_subobjects);
      }
      if (this->pipeline.handle == 0) {
        std::stringstream s;
        s << "utils::render::RenderPass(CreateRenderPipeline failed"
          << ", api=" << static_cast<uint32_t>(device->get_api())
          << ", device=" << PRINT_PTR(device->get_native())
          << ", layout=" << PRINT_PTR(this->layout.handle)
          << ", vs_bytes=" << this->pipeline_subobjects.vertex_shader.size()
          << ", ps_bytes=" << this->pipeline_subobjects.pixel_shader.size()
          << ", rt_formats=" << this->pipeline_subobjects.render_target_formats.size();
        for (const auto format : this->pipeline_subobjects.render_target_formats) {
          s << ' ' << static_cast<uint32_t>(format);
        }
        s << ", blend_states=" << this->pipeline_subobjects.blend_states.size()
          << ", depth_states=" << this->pipeline_subobjects.depth_stencil_states.size()
          << ", rasterizer_states=" << this->pipeline_subobjects.rasterizer_states.size()
          << ", input_elements=" << this->pipeline_subobjects.input_layout.size()
          << ')';
        reshade::log::message(reshade::log::level::error, s.str().c_str());
        assert(this->pipeline.handle != 0);
        return false;
      }
      this->generated_pipeline = true;
    }

    const bool is_graphics_pass = !this->IsComputePass();

    auto render_target_views_size = this->render_target_slots.views.size();
    auto render_pass_render_target_descs_size = this->render_target_slots.render_pass_descs.size();

    if (is_graphics_pass && this->use_render_pass && render_pass_render_target_descs_size < render_target_views_size) {
      this->render_target_slots.render_pass_descs.resize(render_target_views_size);
      auto insert_index = render_pass_render_target_descs_size;
      while (insert_index < render_target_views_size) {
        reshade::api::render_pass_render_target_desc rt_desc{
            .view = {this->render_target_slots.views[insert_index]},
            .load_op = this->render_target_load_op,
            .store_op = this->render_target_store_op,
        };
        this->render_target_slots.render_pass_descs[insert_index] = rt_desc;
        ++insert_index;
      }
    }

    std::optional<utils::state::CommandListSnapshot> previous_state;
    if (this->revert_state_after_render) {
      previous_state = utils::state::GetSnapshot(cmd_list);
      if (!previous_state.has_value()) {
        reshade::log::message(
            reshade::log::level::error,
            "utils::render::RenderPass(GetSnapshot failed before render; enable state::use_snapshot before attach)");
        return false;
      }
    }

    const auto update_descriptor_tables = [&]() -> bool {
      // A persistent shader-visible D3D12 descriptor table cannot be updated
      // while earlier recorded GPU work may still reference it. Generated
      // D3D12 layouts use push descriptors below, which allocate transient
      // descriptor contents for each recorded draw or dispatch instead.
      // ReShade 6.7.3 backs these with fixed, non-fence-retired rings (2048
      // CBV/SRV/UAV descriptors and 128 samplers), so a high-volume custom
      // pass such as lighting or mesh drawing can still wrap and overwrite
      // descriptors referenced by pending GPU work. The complete fix belongs
      // in the backend transient allocator rather than adding waits here.
      if (generated_layout && device->get_api() == reshade::api::device_api::d3d12) {
        this->DestroyDescriptorTables(device);
        return true;
      }
      if (this->descriptor_table_updates.empty()) {
        this->DestroyDescriptorTables(device);
        return true;
      }

      const uint32_t descriptor_table_count = is_vulkan ? 1u : static_cast<uint32_t>(this->descriptor_table_updates.size());
#ifdef DEBUG_LEVEL_1
      if (is_vulkan) {
        assert(descriptor_table_count == 1u && "Vulkan should always allocate exactly 1 descriptor table.");
      }
#endif
      // Vulkan descriptor sets may still be referenced by pending command
      // buffers. RenderPass bindings remain stable until the table is destroyed,
      // so initialize a Vulkan table only when it is newly allocated.
      bool descriptor_table_update_required = !is_vulkan;
      if (this->descriptor_tables.size() != descriptor_table_count) {
        this->DestroyDescriptorTables(device);
        this->descriptor_tables.assign(descriptor_table_count, reshade::api::descriptor_table{});

        for (uint32_t index = 0; index < static_cast<uint32_t>(this->descriptor_tables.size()); ++index) {
          if (!device->allocate_descriptor_table(this->layout, index, &this->descriptor_tables[index])) {
            this->DestroyDescriptorTables(device);
            return false;
          }
        }
        this->generated_descriptor_tables = true;
        descriptor_table_update_required = true;
      }

      if (descriptor_table_update_required) {
        std::vector<reshade::api::descriptor_table_update> table_updates = this->descriptor_table_updates;
        for (size_t i = 0; i < table_updates.size(); ++i) {
          table_updates[i].table = is_vulkan ? this->descriptor_tables[0] : this->descriptor_tables[i];
        }
        device->update_descriptor_tables(static_cast<uint32_t>(table_updates.size()), table_updates.data());
      }
      return true;
    };

    if (!update_descriptor_tables()) {
      return false;
    }

    const auto push_bindings = [&](reshade::api::shader_stage descriptor_stage) {
      uint32_t current_layout_param_index = 0;
      if (generated_layout && device->get_api() == reshade::api::device_api::d3d12) {
        for (const auto& update : this->descriptor_table_updates) {
          cmd_list->push_descriptors(
              descriptor_stage,
              this->layout,
              current_layout_param_index++,
              update);
        }
      } else if (!this->descriptor_tables.empty()) {
        cmd_list->bind_descriptor_tables(
            descriptor_stage,
            this->layout,
            0,
            static_cast<uint32_t>(this->descriptor_tables.size()),
            this->descriptor_tables.data());
        current_layout_param_index = static_cast<uint32_t>(this->descriptor_tables.size());
      }

      // Push constants
      for (const auto& [slot_space, span] : push_constants) {
        cmd_list->push_constants(
            descriptor_stage,
            this->layout,
            current_layout_param_index,
            0,
            static_cast<uint32_t>(span.size()),
            span.data());
        ++current_layout_param_index;
      }
    };

    if (is_graphics_pass) {
      cmd_list->bind_pipeline(reshade::api::pipeline_stage::all_graphics, this->pipeline);
      if (this->use_render_pass) {
        cmd_list->begin_render_pass(
            static_cast<uint32_t>(this->render_target_slots.render_pass_descs.size()),
            this->render_target_slots.render_pass_descs.data(),
            nullptr);
      } else {
        cmd_list->bind_render_targets_and_depth_stencil(
            static_cast<uint32_t>(this->render_target_slots.views.size()),
            this->render_target_slots.views.data());
      }
      push_bindings(reshade::api::shader_stage::all_graphics);

      // Viewport / scissor configuration
      if (this->auto_generate_viewport && this->viewports.size() != this->render_target_slots.views.size()) {
        this->viewports.clear();
        const auto view_count = this->render_target_slots.views.size();
        for (std::size_t i = 0; i < view_count; ++i) {
          reshade::api::resource_desc desc = {};
          bool has_desc = false;

          if (this->render_target_slots.resource_descs.size() > i) {
            desc = this->render_target_slots.resource_descs[i];
            has_desc = true;
          }

          if (!has_desc && this->render_target_slots.resources.size() > i) {
            const auto& resource = this->render_target_slots.resources[i];
            desc = renodx::utils::resource::GetResourceDesc(device, resource);
            has_desc = desc.type != reshade::api::resource_type::unknown;
          }

          if (!has_desc) {
            const auto& rtv = this->render_target_slots.views[i];

            auto resource = renodx::utils::resource::GetResourceFromView(device, rtv);
            if (resource.handle == 0u) {
#ifdef DEBUG_LEVEL_2
              reshade::log::message(reshade::log::level::warning, "utils::render::RenderPass(get_resource_from_view failed)");
#endif
              assert(false);
              return false;
            }

            desc = renodx::utils::resource::GetResourceDesc(device, resource);
            has_desc = desc.type != reshade::api::resource_type::unknown;
          }

          if (!has_desc || desc.type == reshade::api::resource_type::unknown) {
#ifdef DEBUG_LEVEL_2
            {
              std::stringstream s;
              s << "utils::render::RenderPass(viewport desc unavailable, rtv=";
              if (this->render_target_slots.views.size() > i) {
                s << PRINT_PTR(this->render_target_slots.views[i].handle);
              } else {
                s << "n/a";
              }
              s << ")";
              reshade::log::message(reshade::log::level::warning, s.str().c_str());
            }
#endif
            assert(false);
            return false;
          }

          reshade::api::viewport vp{
              .x = 0.0f,
              .y = 0.0f,
              .width = static_cast<float>(desc.texture.width),
              .height = static_cast<float>(desc.texture.height),
              .min_depth = 0.0f,
              .max_depth = 1.0f};
          this->viewports.push_back(vp);
        }
      }
      if (this->auto_generate_scissors && this->scissors.size() != this->viewports.size()) {
        this->scissors.clear();
        for (const auto& viewport : this->viewports) {
          reshade::api::rect sc{
              .left = static_cast<int32_t>(viewport.x),
              .top = static_cast<int32_t>(viewport.y),
              .right = static_cast<int32_t>(viewport.x + viewport.width),
              .bottom = static_cast<int32_t>(viewport.y + viewport.height)};
          this->scissors.push_back(sc);
        }
      }

      cmd_list->bind_viewports(0, this->viewports.size(), this->viewports.data());
      cmd_list->bind_scissor_rects(0, this->scissors.size(), this->scissors.data());
      cmd_list->draw(3, 1, 0, 0);
      if (this->use_render_pass) {
        cmd_list->end_render_pass();
      }
    } else {
      // Match ReShade's runtime compute order in external/reshade/source/runtime.cpp:
      // bind the compute pipeline, bind compute descriptors, dispatch, and never enter a render pass.
      cmd_list->bind_pipeline(reshade::api::pipeline_stage::all_compute, this->pipeline);
      push_bindings(reshade::api::shader_stage::all_compute);
      if (this->dispatch_group_counts.has_value()) {
        const auto& counts = *dispatch_group_counts;
        cmd_list->dispatch(std::get<0>(counts), std::get<1>(counts), std::get<2>(counts));
      } else {
      }
    }

    if (this->flush_after_render) {
      assert(queue != nullptr);
      queue->flush_immediate_command_list();
    }

    // Restore previous state
    if (previous_state.has_value()) {
      // The caller may use a different pipeline domain than the inserted pass.
      previous_state->Apply();
    }
    return true;
  }

  static void DestroyGeneratedViews(reshade::api::device* device,
                                    std::vector<reshade::api::resource_view>* generated_resource_views) {
    if (device == nullptr) return;
    for (const auto& view : *generated_resource_views) {
      if (view.handle == 0) continue;
      renodx::utils::resource::UpdateResourceViewInfo(view, [device](renodx::utils::resource::ResourceViewInfo* info) {
        assert(!info->destroyed && "Generated resource view already destroyed.");
        if (info->destroyed) return;
        if (info->device == nullptr) {
          info->device = device;
        }
        info->destroyed = true;
      });
      device->destroy_resource_view(view);
    }
    generated_resource_views->clear();
  }

  static void DestroyGeneratedViews(reshade::api::command_list* cmd_list,
                                    std::vector<reshade::api::resource_view>* generated_resource_views) {
    DestroyGeneratedViews(cmd_list->get_device(), generated_resource_views);
  }

  void DestroyDescriptorTables(reshade::api::device* device) {
    if (generated_descriptor_tables && device != nullptr) {
      for (const auto& table : descriptor_tables) {
        if (table.handle == 0u) continue;
        device->free_descriptor_table(table);
      }
    }
    descriptor_tables.clear();
    generated_descriptor_tables = false;
  }

  void InvalidateRenderTargets(reshade::api::command_list* cmd_list) {
    DestroyGeneratedViews(cmd_list, &this->render_target_slots.generated_views);
    this->render_target_slots.views.clear();
    this->render_target_slots.view_descs.clear();
    this->render_target_slots.resources.clear();
    this->render_target_slots.resource_descs.clear();
    this->render_target_slots.render_pass_descs.clear();
    this->viewports.clear();
    this->scissors.clear();
  }

  void InvalidateShaderResources(reshade::api::device* device) {
    DestroyGeneratedViews(device, &shader_resource_slots.generated_views);
    shader_resource_slots.views.clear();
    shader_resource_slots.resource_descs.clear();
  }

  void InvalidateUnorderedAccessResources(reshade::api::device* device) {
    DestroyGeneratedViews(device, &unordered_access_slots.generated_views);
    unordered_access_slots.views.clear();
    unordered_access_slots.resource_descs.clear();
  }

  void DestroyAll(reshade::api::command_list* cmd_list) {
    if (cmd_list == nullptr) return;
    DestroyAll(cmd_list->get_device());
  }

  void DestroyAll(reshade::api::device* device) {
    DestroyGeneratedViews(device, &this->render_target_slots.generated_views);
    DestroyGeneratedViews(device, &this->shader_resource_slots.generated_views);
    DestroyGeneratedViews(device, &this->unordered_access_slots.generated_views);

    if (device == nullptr) return;

    DestroyDescriptorTables(device);
    if (auto_generate_descriptor_table_updates) {
      descriptor_table_updates.clear();
    }

    for (const auto& sampler : generated_samplers) {
      if (sampler.handle == 0) continue;
      device->destroy_sampler(sampler);
    }
    generated_samplers.clear();

    if (generated_pipeline) {
      if (pipeline.handle != 0u) {
        device->destroy_pipeline(pipeline);
      }
      pipeline = {};
      generated_pipeline = false;
    }

    if (generated_layout) {
      if (layout.handle != 0u) {
        device->destroy_pipeline_layout(layout);
      }
      layout = {};
      generated_layout = false;
    }
  }

 private:
  std::optional<utils::state::CommandListSnapshot> captured_state;
  std::optional<DrawCommand> captured_command;
  std::vector<uint8_t> captured_d3d9_vertex_data;
  std::vector<uint8_t> captured_d3d9_index_data;
  uint32_t captured_d3d9_vertex_stride = 0u;
  uint32_t captured_d3d9_index_size = 0u;
  uint32_t captured_d3d9_minimum_vertex_index = 0u;
  uint32_t captured_d3d9_vertex_count = 0u;
};

}  // namespace renodx::utils::render

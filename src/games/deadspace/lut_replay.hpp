/*
 * Copyright (C) 2026 Musa Haji
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <climits>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <optional>
#include <ranges>
#include <shared_mutex>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

#include <include/reshade.hpp>

#include "../../mods/shader.hpp"
#include "../../utils/bitwise.hpp"
#include "../../utils/data.hpp"
#include "../../utils/descriptor.hpp"
#include "../../utils/pipeline.hpp"
#include "../../utils/pipeline_layout.hpp"
#include "../../utils/resource.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/shader.hpp"
#include "../../utils/state.hpp"

namespace deadspace::lut_replay {

struct Config {
  std::vector<uint32_t> inner_shader_hashes;
  uint32_t inner_lut_size = 33u;
  uint32_t outer_lut_size = 0u;              // 0 = single-stage LUT builder (no outer pass)
  uint32_t injected_cbv_slot = UINT32_MAX;   // UINT32_MAX = use renodx::mods::shader::expected_constant_buffer_index
  std::vector<const float*> tracked_values;  // empty = track entire injection struct bytes
};

namespace internal {

constexpr uint32_t MAX_TRACKED_PARAMS = 16u;
constexpr uint32_t MAX_SAMPLER_SLOTS = 16u;
constexpr uint32_t MAX_DECLARED_SLOTS = 8u;
constexpr uint32_t MAX_DECLARED_CBVS = 4u;
constexpr uint32_t TABLE_RING_COUNT = 3u;
constexpr uint64_t CBV_ALIGNMENT = 256u;
constexpr uint64_t MIN_CBV_BACKUP_SIZE = 1024u;
constexpr uint32_t D3D10_RESOURCE_DIM_TEXTURE3D = 5u;

struct CbvDeclaration {
  uint32_t slot = 0u;
  uint32_t vec4_count = 0u;
};

struct ComputeShaderBindings {
  std::array<uint32_t, MAX_DECLARED_SLOTS> srv_slots = {};
  uint8_t srv_count = 0u;
  std::array<uint32_t, MAX_DECLARED_SLOTS> uav_slots = {};
  uint8_t uav_count = 0u;
  std::array<CbvDeclaration, MAX_DECLARED_CBVS> cbv_bindings = {};
  uint8_t cbv_count = 0u;
  std::array<uint32_t, MAX_DECLARED_SLOTS> sampler_slots = {};
  uint8_t sampler_count = 0u;
  uint32_t tg_x = 0u;
  uint32_t tg_y = 0u;
  uint32_t tg_z = 0u;
};

struct __declspec(uuid("c9d3e1a4-7b2f-4e6a-9c5d-8f1a2b3c4d01")) ComputeCommandListState {
  reshade::api::pipeline_layout layout = {0u};
  std::array<reshade::api::buffer_range, MAX_TRACKED_PARAMS> root_cbvs = {};
  std::array<reshade::api::descriptor_table, MAX_TRACKED_PARAMS> tables = {};
};

struct CapturedCbv {
  uint32_t slot = 0u;
  uint32_t param_index = 0u;
  reshade::api::resource buffer = {0u};
  uint64_t copy_size = 0u;
};

struct CapturedResourceBinding {
  uint32_t slot = 0u;
  uint32_t binding = 0u;
  reshade::api::resource original_resource = {0u};
  reshade::api::resource actual_resource = {0u};
  bool is_clone = false;
  reshade::api::resource_usage initial_state = reshade::api::resource_usage::undefined;
  reshade::api::resource_view replay_view = {0u};
};

struct StageCapture {
  bool valid = false;
  uint64_t capture_generation = 0u;
  reshade::api::pipeline original_pipeline = {0u};
  reshade::api::pipeline_layout layout = {0u};
  uint32_t dispatch_x = 0u;
  uint32_t dispatch_y = 0u;
  uint32_t dispatch_z = 0u;
  uint32_t srv_param_index = UINT32_MAX;
  uint32_t uav_param_index = UINT32_MAX;
  uint32_t sampler_param_index = UINT32_MAX;
  uint32_t sampler_count = 0u;
  int32_t injection_index = -1;
  uint32_t injection_offset = 0u;
  std::vector<CapturedCbv> cbvs;
  std::vector<CapturedResourceBinding> srvs;
  CapturedResourceBinding uav = {};
  uint64_t applied_replacement_revision = 0u;
  std::optional<uint64_t> failed_replacement_revision;
};

struct PersistentCbvBuffer {
  reshade::api::resource buffer = {0u};
  uint64_t size = 0u;
};

struct OwnedReplayView {
  reshade::api::resource resource = {0u};
  reshade::api::resource_usage usage = reshade::api::resource_usage::undefined;
  reshade::api::resource_view_desc desc = {};
  reshade::api::resource_view view = {0u};
};

struct CachedDescriptorTableKey {
  uint32_t stage_id = 0u;
  uint64_t layout_handle = 0u;
  uint32_t param_index = 0u;

  bool operator==(const CachedDescriptorTableKey& other) const = default;
};

struct CachedDescriptorTableKeyHash {
  size_t operator()(const CachedDescriptorTableKey& key) const noexcept {
    size_t seed = std::hash<uint64_t>{}(key.layout_handle);
    seed ^= std::hash<uint32_t>{}(key.stage_id) + 0x9e3779b9u + (seed << 6u) + (seed >> 2u);
    seed ^= std::hash<uint32_t>{}(key.param_index) + 0x9e3779b9u + (seed << 6u) + (seed >> 2u);
    return seed;
  }
};

struct CachedDescriptorTableRing {
  std::array<reshade::api::descriptor_table, TABLE_RING_COUNT> tables = {};
  uint32_t active_slot = 0u;
  uint64_t uploaded_generation = 0u;
};

struct AcquiredDescriptorTable {
  CachedDescriptorTableKey key = {};
  reshade::api::descriptor_table table = {0u};
  uint32_t slot = 0u;
  bool needs_upload = false;
};

struct CbvKey {
  uint32_t stage_id = 0u;
  uint32_t slot = 0u;

  bool operator==(const CbvKey& other) const = default;
};

struct CbvKeyHash {
  size_t operator()(const CbvKey& key) const noexcept {
    return std::hash<uint64_t>{}((static_cast<uint64_t>(key.stage_id) << 32u) | key.slot);
  }
};

struct __declspec(uuid("5b2f8c7a-9f1e-4d3b-8a6c-1e4d7f9b2c03")) ReplayDeviceState {
  std::shared_mutex mutex;
  std::atomic_bool has_inner_capture = false;
  std::atomic_bool has_valid_capture = false;
  uint64_t next_capture_generation = 1u;
  StageCapture inner;
  StageCapture outer;
  reshade::api::sampler linear_clamp_sampler = {0u};
  std::unordered_map<CbvKey, PersistentCbvBuffer, CbvKeyHash> cbv_buffers;
  std::vector<reshade::api::resource> retired_buffers;
  std::vector<OwnedReplayView> owned_views;
  std::unordered_map<CachedDescriptorTableKey, CachedDescriptorTableRing, CachedDescriptorTableKeyHash> descriptor_tables;
  std::unordered_map<uint64_t, reshade::api::resource_usage> tracked_clone_states;
};

inline Config active_config = {};
inline uint32_t resolved_injected_cbv_slot = 13u;
inline const uint8_t* injection_bytes = nullptr;
inline size_t injection_size = 0u;
inline std::vector<size_t> tracked_float_offsets;
inline std::mutex applied_mutex;
inline std::vector<float> applied_floats;
inline std::vector<uint8_t> applied_bytes;
inline std::atomic_bool lut_drawn = false;
inline std::atomic_bool can_replay = false;

inline bool HasOuterStage() {
  return active_config.outer_lut_size > 0u;
}

inline bool IsDirty() {
  if (injection_bytes == nullptr || injection_size == 0u) return false;
  const std::unique_lock lock(applied_mutex);
  if (!tracked_float_offsets.empty()) {
    if (applied_floats.size() != tracked_float_offsets.size()) return true;
    for (size_t i = 0u; i < tracked_float_offsets.size(); ++i) {
      float current = 0.f;
      std::memcpy(&current, injection_bytes + tracked_float_offsets[i], sizeof(current));
      if (current != applied_floats[i]) return true;
    }
    return false;
  }
  return applied_bytes.size() != injection_size
         || std::memcmp(injection_bytes, applied_bytes.data(), injection_size) != 0;
}

inline void MarkApplied(const uint8_t* data) {
  if (data == nullptr || injection_size == 0u) return;
  const std::unique_lock lock(applied_mutex);
  if (!tracked_float_offsets.empty()) {
    applied_floats.resize(tracked_float_offsets.size());
    for (size_t i = 0u; i < tracked_float_offsets.size(); ++i) {
      std::memcpy(&applied_floats[i], data + tracked_float_offsets[i], sizeof(float));
    }
    return;
  }
  applied_bytes.assign(data, data + injection_size);
}

static renodx::utils::data::ParallelFlatHashMap<uint64_t, ComputeShaderBindings, std::shared_mutex> compute_shader_bindings;

inline bool ResourceViewDescEquals(
    const reshade::api::resource_view_desc& a,
    const reshade::api::resource_view_desc& b) {
  if (a.type != b.type || a.format != b.format) return false;
  if (a.type == reshade::api::resource_view_type::buffer) {
    return a.buffer.offset == b.buffer.offset && a.buffer.size == b.buffer.size;
  }
  return a.texture.first_level == b.texture.first_level
         && a.texture.level_count == b.texture.level_count
         && a.texture.first_layer == b.texture.first_layer
         && a.texture.layer_count == b.texture.layer_count;
}

inline bool FindRangeMatch(
    const reshade::api::pipeline_layout_param& param,
    reshade::api::descriptor_type desired_type,
    uint32_t slot,
    reshade::api::descriptor_range* out_range) {
  const auto scan_ranges = [&](uint32_t count, const reshade::api::descriptor_range* ranges) -> bool {
    for (uint32_t i = 0u; i < count; ++i) {
      const auto& range = ranges[i];
      if (!renodx::utils::bitwise::HasAnyFlag(range.visibility, reshade::api::shader_stage::compute)) continue;
      if (range.type != desired_type || range.dx_register_space != 0u) continue;
      if (slot < range.dx_register_index) continue;
      if (range.count != UINT32_MAX && (slot - range.dx_register_index) >= range.count) continue;
      if (out_range != nullptr) {
        *out_range = range;
      }
      return true;
    }
    return false;
  };

  switch (param.type) {
    case reshade::api::pipeline_layout_param_type::descriptor_table:
    case reshade::api::pipeline_layout_param_type::push_descriptors_with_ranges:
      return scan_ranges(param.descriptor_table.count, param.descriptor_table.ranges);
#if RESHADE_API_VERSION >= 20
    case reshade::api::pipeline_layout_param_type::descriptor_table_with_flags:
    case reshade::api::pipeline_layout_param_type::push_descriptors_with_ranges_and_flags:
      // descriptor_range_with_flags is not layout-compatible with descriptor_range; scan manually.
      for (uint32_t i = 0u; i < param.descriptor_table_with_flags.count; ++i) {
        const auto& range = param.descriptor_table_with_flags.ranges[i];
        if (!renodx::utils::bitwise::HasAnyFlag(range.visibility, reshade::api::shader_stage::compute)) continue;
        if (range.type != desired_type || range.dx_register_space != 0u) continue;
        if (slot < range.dx_register_index) continue;
        if (range.count != UINT32_MAX && (slot - range.dx_register_index) >= range.count) continue;
        if (out_range != nullptr) {
          *out_range = {
              .binding = range.binding,
              .dx_register_index = range.dx_register_index,
              .dx_register_space = range.dx_register_space,
              .count = range.count,
              .visibility = range.visibility,
              .array_size = range.array_size,
              .type = range.type,
          };
        }
        return true;
      }
      return false;
#else
    case reshade::api::pipeline_layout_param_type::descriptor_table_with_static_samplers:
    case reshade::api::pipeline_layout_param_type::push_descriptors_with_static_samplers:
      return scan_ranges(param.descriptor_table_with_static_samplers.count, param.descriptor_table_with_static_samplers.ranges);
#endif
    default:
      return false;
  }
}

inline bool ResolveTableResourceView(
    reshade::api::device* device,
    const ComputeCommandListState& bind_state,
    uint32_t param_index,
    const reshade::api::descriptor_range& range,
    uint32_t slot,
    reshade::api::resource_view* out_view) {
  if (param_index >= MAX_TRACKED_PARAMS || out_view == nullptr) return false;
  if (slot < range.dx_register_index) return false;
  if (range.count != UINT32_MAX && (slot - range.dx_register_index) >= range.count) return false;
  const reshade::api::descriptor_table table = bind_state.tables[param_index];
  if (table.handle == 0u) return false;

  auto* descriptor_data = renodx::utils::data::Get<renodx::utils::descriptor::DeviceData>(device);
  if (descriptor_data == nullptr) return false;

  reshade::api::descriptor_heap heap = {0u};
  uint32_t base_offset = 0u;
  device->get_descriptor_heap_offset(table, range.binding, 0u, &heap, &base_offset);
  if (heap.handle == 0u) return false;

  const uint32_t index = base_offset + (slot - range.dx_register_index);
  const std::shared_lock lock(descriptor_data->mutex);
  const auto heap_it = descriptor_data->heaps.find(heap.handle);
  if (heap_it == descriptor_data->heaps.end() || index >= heap_it->second.size()) return false;

  const auto& descriptor = heap_it->second[index];
  if (!descriptor.HasResourceView() || descriptor.resource_view.handle == 0u) return false;

  *out_view = descriptor.resource_view;
  return true;
}

inline bool ResolveViewTarget(
    reshade::api::device* device,
    reshade::api::resource_view view,
    reshade::api::resource* out_original_resource,
    reshade::api::resource* out_actual_resource,
    bool* out_is_clone,
    reshade::api::resource_usage* out_initial_state,
    reshade::api::resource_view_desc* out_actual_desc) {
  if (view.handle == 0u) return false;

  bool found = false;
  reshade::api::resource original_resource = {0u};
  reshade::api::resource actual_resource = {0u};
  bool is_clone = false;
  reshade::api::resource_usage initial_state = reshade::api::resource_usage::undefined;
  reshade::api::resource_view_desc actual_desc = {};

  renodx::utils::resource::GetResourceViewInfo(view, [&](const renodx::utils::resource::ResourceViewInfo& view_info) {
    if (view_info.destroyed || view_info.original_resource.handle == 0u) return;
    original_resource = view_info.original_resource;
    if (view_info.clone_enabled && view_info.clone_resource.handle != 0u) {
      actual_resource = view_info.clone_resource;
      actual_desc = view_info.clone_desc;
      is_clone = true;
    } else {
      actual_resource = view_info.original_resource;
      actual_desc = view_info.desc;
    }
    found = true;
  });

  if (found) {
    if (is_clone) {
      renodx::utils::resource::GetResourceInfo(original_resource, [&](const renodx::utils::resource::ResourceInfo& res_info) {
        initial_state = res_info.initial_state;
      });
    }
  } else {
    original_resource = device->get_resource_from_view(view);
    if (original_resource.handle == 0u) return false;
    actual_resource = original_resource;
    actual_desc = device->get_resource_view_desc(view);
  }

  *out_original_resource = original_resource;
  *out_actual_resource = actual_resource;
  *out_is_clone = is_clone;
  *out_initial_state = initial_state;
  *out_actual_desc = actual_desc;
  return true;
}

inline reshade::api::resource_view GetOrCreateReplayView(
    reshade::api::device* device,
    ReplayDeviceState* state,
    reshade::api::resource resource,
    reshade::api::resource_usage usage,
    const reshade::api::resource_view_desc& desc) {
  {
    const std::shared_lock lock(state->mutex);
    for (const auto& entry : state->owned_views) {
      if (entry.resource.handle == resource.handle
          && entry.usage == usage
          && ResourceViewDescEquals(entry.desc, desc)) {
        return entry.view;
      }
    }
  }

  reshade::api::resource_view view = {0u};
  if (!device->create_resource_view(resource, usage, desc, &view) || view.handle == 0u) {
    return {0u};
  }

  const std::unique_lock lock(state->mutex);
  for (const auto& entry : state->owned_views) {
    if (entry.resource.handle == resource.handle
        && entry.usage == usage
        && ResourceViewDescEquals(entry.desc, desc)) {
      device->destroy_resource_view(view);
      return entry.view;
    }
  }
  state->owned_views.push_back({
      .resource = resource,
      .usage = usage,
      .desc = desc,
      .view = view,
  });
  return view;
}

inline bool StageReferencesResource(const StageCapture& stage, reshade::api::resource resource) {
  if (!stage.valid || resource.handle == 0u) return false;
  if (stage.uav.original_resource.handle == resource.handle
      || stage.uav.actual_resource.handle == resource.handle) {
    return true;
  }
  for (const auto& srv : stage.srvs) {
    if (srv.original_resource.handle == resource.handle
        || srv.actual_resource.handle == resource.handle) {
      return true;
    }
  }
  return false;
}

inline void SyncReplayAvailability(ReplayDeviceState* state) {
  const bool ready = state->inner.valid
                     && (!HasOuterStage()
                         || (state->outer.valid
                             && StageReferencesResource(state->outer, state->inner.uav.original_resource)));
  state->has_inner_capture.store(state->inner.valid, std::memory_order_release);
  state->has_valid_capture.store(ready, std::memory_order_release);
  can_replay.store(ready, std::memory_order_release);
}

inline AcquiredDescriptorTable AcquireDescriptorTableForGeneration(
    reshade::api::device* device,
    ReplayDeviceState* state,
    uint32_t stage_id,
    reshade::api::pipeline_layout layout,
    uint32_t param_index,
    uint64_t capture_generation) {
  const CachedDescriptorTableKey key = {
      .stage_id = stage_id,
      .layout_handle = layout.handle,
      .param_index = param_index,
  };

  uint32_t target_slot = 0u;
  reshade::api::descriptor_table existing = {0u};
  {
    const std::unique_lock lock(state->mutex);
    auto& ring = state->descriptor_tables[key];
    if (ring.uploaded_generation == capture_generation && ring.tables[ring.active_slot].handle != 0u) {
      return {
          .key = key,
          .table = ring.tables[ring.active_slot],
          .slot = ring.active_slot,
          .needs_upload = false,
      };
    }
    target_slot = ((ring.uploaded_generation == 0u)
                       ? ring.active_slot
                       : ((ring.active_slot + 1u) % TABLE_RING_COUNT));
    existing = ring.tables[target_slot];
  }

  if (existing.handle != 0u) {
    return {
        .key = key,
        .table = existing,
        .slot = target_slot,
        .needs_upload = true,
    };
  }

  reshade::api::descriptor_table allocated = {0u};
  if (!device->allocate_descriptor_table(layout, param_index, &allocated) || allocated.handle == 0u) {
    return {};
  }

  reshade::api::descriptor_table chosen = allocated;
  {
    const std::unique_lock lock(state->mutex);
    auto& ring = state->descriptor_tables[key];
    if (ring.tables[target_slot].handle != 0u) {
      chosen = ring.tables[target_slot];
    } else {
      ring.tables[target_slot] = allocated;
      allocated = {0u};
    }
  }
  if (allocated.handle != 0u) {
    device->free_descriptor_tables(1u, &allocated);
  }
  return {
      .key = key,
      .table = chosen,
      .slot = target_slot,
      .needs_upload = true,
  };
}

inline bool CaptureStage(
    reshade::api::command_list* cmd_list,
    ReplayDeviceState* state,
    uint32_t stage_id,
    reshade::api::pipeline original_pipeline,
    reshade::api::pipeline_layout layout,
    const ComputeShaderBindings& bindings,
    const ComputeCommandListState& bind_state,
    uint32_t dispatch_x,
    uint32_t dispatch_y,
    uint32_t dispatch_z,
    uint32_t expected_uav_dim,
    uint64_t replacement_revision,
    StageCapture* out_capture) {
  auto* device = cmd_list->get_device();

  StageCapture capture = {
      .valid = false,
      .original_pipeline = original_pipeline,
      .layout = layout,
      .dispatch_x = dispatch_x,
      .dispatch_y = dispatch_y,
      .dispatch_z = dispatch_z,
      .applied_replacement_revision = replacement_revision,
  };

  uint32_t srv_param = UINT32_MAX;
  uint32_t uav_param = UINT32_MAX;
  uint32_t sampler_param = UINT32_MAX;
  reshade::api::descriptor_range srv_range = {};
  reshade::api::descriptor_range uav_range = {};
  reshade::api::descriptor_range sampler_range = {};
  std::array<std::pair<uint32_t, uint32_t>, MAX_TRACKED_PARAMS> cbv_params = {};
  size_t cbv_param_count = 0u;

  const bool found_layout = renodx::utils::pipeline_layout::GetPipelineLayoutData(
      layout,
      [&](const renodx::utils::pipeline_layout::PipelineLayoutData* layout_data) {
        capture.injection_index = layout_data->injection_index;
        capture.injection_offset = ((layout_data->injection_constant_buffer_offset > 0)
                                        ? static_cast<uint32_t>(layout_data->injection_constant_buffer_offset)
                                        : 0u);
        const auto param_count = static_cast<uint32_t>(layout_data->params.size());
        for (uint32_t param_index = 0u; param_index < param_count; ++param_index) {
          const auto& param = layout_data->params[param_index];
          if (param.type == reshade::api::pipeline_layout_param_type::push_descriptors
              && param.push_descriptors.type == reshade::api::descriptor_type::constant_buffer
              && param.push_descriptors.dx_register_space == 0u
              && cbv_param_count < cbv_params.size()) {
            cbv_params[cbv_param_count++] = {param.push_descriptors.dx_register_index, param_index};
          }
          if (srv_param == UINT32_MAX && bindings.srv_count > 0u
              && FindRangeMatch(param, reshade::api::descriptor_type::shader_resource_view, bindings.srv_slots[0], &srv_range)) {
            srv_param = param_index;
          }
          if (uav_param == UINT32_MAX && bindings.uav_count > 0u
              && FindRangeMatch(param, reshade::api::descriptor_type::unordered_access_view, bindings.uav_slots[0], &uav_range)) {
            uav_param = param_index;
          }
          if (sampler_param == UINT32_MAX && bindings.sampler_count > 0u
              && FindRangeMatch(param, reshade::api::descriptor_type::sampler, bindings.sampler_slots[0], &sampler_range)) {
            sampler_param = param_index;
          }
        }
      });

  if (!found_layout || uav_param == UINT32_MAX) return false;
  if (bindings.srv_count > 0u && srv_param == UINT32_MAX) return false;
  if (bindings.sampler_count > 0u && sampler_param == UINT32_MAX) return false;

  capture.srv_param_index = srv_param;
  capture.uav_param_index = uav_param;
  capture.sampler_param_index = sampler_param;
  capture.sampler_count = ((sampler_param != UINT32_MAX) ? std::min(sampler_range.count, MAX_SAMPLER_SLOTS) : 0u);

  reshade::api::resource_view uav_view = {0u};
  if (!ResolveTableResourceView(device, bind_state, uav_param, uav_range, 0u, &uav_view)) return false;

  reshade::api::resource uav_orig = {0u};
  reshade::api::resource uav_actual = {0u};
  bool uav_is_clone = false;
  reshade::api::resource_usage uav_initial_state = reshade::api::resource_usage::undefined;
  reshade::api::resource_view_desc uav_desc = {};
  if (!ResolveViewTarget(device, uav_view, &uav_orig, &uav_actual, &uav_is_clone, &uav_initial_state, &uav_desc)) {
    return false;
  }

  const auto uav_res_desc = device->get_resource_desc(uav_orig);
  if (uav_res_desc.type != reshade::api::resource_type::texture_3d
      || uav_res_desc.texture.width != expected_uav_dim
      || uav_res_desc.texture.height != expected_uav_dim
      || uav_res_desc.texture.depth_or_layers != expected_uav_dim) {
    return false;
  }

  const reshade::api::resource_view replay_uav = GetOrCreateReplayView(
      device, state, uav_actual, reshade::api::resource_usage::unordered_access, uav_desc);
  if (replay_uav.handle == 0u) return false;

  capture.uav = {
      .slot = 0u,
      .binding = uav_range.binding + (0u - uav_range.dx_register_index),
      .original_resource = uav_orig,
      .actual_resource = uav_actual,
      .is_clone = uav_is_clone,
      .initial_state = uav_initial_state,
      .replay_view = replay_uav,
  };

  capture.srvs.reserve(bindings.srv_count);
  for (uint8_t i = 0u; i < bindings.srv_count; ++i) {
    const uint32_t slot = bindings.srv_slots[i];
    if (slot < srv_range.dx_register_index) return false;
    if (srv_range.count != UINT32_MAX && (slot - srv_range.dx_register_index) >= srv_range.count) return false;
    reshade::api::resource_view srv_view = {0u};
    if (!ResolveTableResourceView(device, bind_state, srv_param, srv_range, slot, &srv_view)) return false;

    reshade::api::resource srv_orig = {0u};
    reshade::api::resource srv_actual = {0u};
    bool srv_is_clone = false;
    reshade::api::resource_usage srv_initial_state = reshade::api::resource_usage::undefined;
    reshade::api::resource_view_desc srv_desc = {};
    if (!ResolveViewTarget(device, srv_view, &srv_orig, &srv_actual, &srv_is_clone, &srv_initial_state, &srv_desc)) {
      return false;
    }

    const reshade::api::resource_view replay_srv = GetOrCreateReplayView(
        device, state, srv_actual, reshade::api::resource_usage::shader_resource, srv_desc);
    if (replay_srv.handle == 0u) return false;

    capture.srvs.push_back({
        .slot = slot,
        .binding = srv_range.binding + (slot - srv_range.dx_register_index),
        .original_resource = srv_orig,
        .actual_resource = srv_actual,
        .is_clone = srv_is_clone,
        .initial_state = srv_initial_state,
        .replay_view = replay_srv,
    });
  }

  capture.cbvs.reserve(bindings.cbv_count);
  for (uint8_t i = 0u; i < bindings.cbv_count; ++i) {
    const auto& cbv_decl = bindings.cbv_bindings[i];
    if (cbv_decl.slot == resolved_injected_cbv_slot) continue;

    uint32_t param_index = UINT32_MAX;
    for (size_t j = 0u; j < cbv_param_count; ++j) {
      const auto& [reg_slot, p_idx] = cbv_params[j];
      if (reg_slot == cbv_decl.slot) {
        param_index = p_idx;
        break;
      }
    }
    if (param_index == UINT32_MAX || param_index >= MAX_TRACKED_PARAMS) return false;

    const auto& src_range = bind_state.root_cbvs[param_index];
    if (src_range.buffer.handle == 0u) return false;

    const auto src_desc = device->get_resource_desc(src_range.buffer);
    if (src_desc.type != reshade::api::resource_type::buffer || src_range.offset >= src_desc.buffer.size) {
      return false;
    }

    const uint64_t avail = src_desc.buffer.size - src_range.offset;
    const uint64_t decl_bytes = std::max<uint64_t>(static_cast<uint64_t>(cbv_decl.vec4_count) * 16u, CBV_ALIGNMENT);
    const uint64_t required_size = (decl_bytes + CBV_ALIGNMENT - 1u) & ~(CBV_ALIGNMENT - 1u);
    const uint64_t copy_size = std::min<uint64_t>(avail, required_size);
    const uint64_t alloc_size = std::max<uint64_t>(required_size, MIN_CBV_BACKUP_SIZE);

    const CbvKey cbv_key = {.stage_id = stage_id, .slot = cbv_decl.slot};
    reshade::api::resource dst_buffer = {0u};
    {
      const std::shared_lock lock(state->mutex);
      const auto it = state->cbv_buffers.find(cbv_key);
      if (it != state->cbv_buffers.end() && it->second.size >= alloc_size) {
        dst_buffer = it->second.buffer;
      }
    }

    if (dst_buffer.handle == 0u) {
      const reshade::api::resource_desc dst_desc(
          alloc_size,
          reshade::api::memory_heap::gpu_only,
          reshade::api::resource_usage::constant_buffer | reshade::api::resource_usage::copy_dest);
      if (!device->create_resource(
              dst_desc,
              nullptr,
              reshade::api::resource_usage::constant_buffer,
              &dst_buffer)
          || dst_buffer.handle == 0u) {
        return false;
      }

      const std::unique_lock lock(state->mutex);
      auto& slot_buf = state->cbv_buffers[cbv_key];
      if (slot_buf.buffer.handle != 0u) {
        // Defer destruction until device teardown so in-flight replays cannot reference a freed buffer.
        state->retired_buffers.push_back(slot_buf.buffer);
      }
      slot_buf = {.buffer = dst_buffer, .size = alloc_size};
    }

    const bool barrier_src = (src_desc.heap == reshade::api::memory_heap::gpu_only);
    if (barrier_src) {
      const std::array pre_resources = {src_range.buffer, dst_buffer};
      const std::array pre_old = {reshade::api::resource_usage::constant_buffer, reshade::api::resource_usage::constant_buffer};
      const std::array pre_new = {reshade::api::resource_usage::copy_source, reshade::api::resource_usage::copy_dest};
      cmd_list->barrier(2u, pre_resources.data(), pre_old.data(), pre_new.data());
    } else {
      const auto old_state = reshade::api::resource_usage::constant_buffer;
      const auto new_state = reshade::api::resource_usage::copy_dest;
      cmd_list->barrier(1u, &dst_buffer, &old_state, &new_state);
    }

    cmd_list->copy_buffer_region(src_range.buffer, src_range.offset, dst_buffer, 0u, copy_size);

    if (barrier_src) {
      const std::array post_resources = {src_range.buffer, dst_buffer};
      const std::array post_old = {reshade::api::resource_usage::copy_source, reshade::api::resource_usage::copy_dest};
      const std::array post_new = {reshade::api::resource_usage::constant_buffer, reshade::api::resource_usage::constant_buffer};
      cmd_list->barrier(2u, post_resources.data(), post_old.data(), post_new.data());
    } else {
      const auto old_state = reshade::api::resource_usage::copy_dest;
      const auto new_state = reshade::api::resource_usage::constant_buffer;
      cmd_list->barrier(1u, &dst_buffer, &old_state, &new_state);
    }

    capture.cbvs.push_back({
        .slot = cbv_decl.slot,
        .param_index = param_index,
        .buffer = dst_buffer,
        .copy_size = required_size,
    });
  }

  capture.valid = true;
  *out_capture = std::move(capture);
  return true;
}

inline void OnInitDevice(reshade::api::device* device) {
  if (device->get_api() != reshade::api::device_api::d3d12) return;
  renodx::utils::data::Create<ReplayDeviceState>(device);
}

inline void OnDestroyDevice(reshade::api::device* device) {
  auto* state = renodx::utils::data::Get<ReplayDeviceState>(device);
  if (state == nullptr) return;

  std::vector<reshade::api::descriptor_table> tables_to_free;
  std::vector<reshade::api::resource_view> views_to_destroy;
  std::vector<reshade::api::resource> buffers_to_destroy;
  reshade::api::sampler sampler_to_destroy = {0u};
  {
    const std::unique_lock lock(state->mutex);
    tables_to_free.reserve(state->descriptor_tables.size() * TABLE_RING_COUNT);
    for (const auto& [key, ring] : state->descriptor_tables) {
      (void)key;
      for (const auto table : ring.tables) {
        if (table.handle != 0u) {
          tables_to_free.push_back(table);
        }
      }
    }
    state->descriptor_tables.clear();

    views_to_destroy.reserve(state->owned_views.size());
    for (const auto& entry : state->owned_views) {
      if (entry.view.handle != 0u) {
        views_to_destroy.push_back(entry.view);
      }
    }
    state->owned_views.clear();

    buffers_to_destroy.reserve(state->cbv_buffers.size() + state->retired_buffers.size());
    for (const auto& [key, entry] : state->cbv_buffers) {
      (void)key;
      if (entry.buffer.handle != 0u) {
        buffers_to_destroy.push_back(entry.buffer);
      }
    }
    state->cbv_buffers.clear();
    for (const auto buffer : state->retired_buffers) {
      if (buffer.handle != 0u) {
        buffers_to_destroy.push_back(buffer);
      }
    }
    state->retired_buffers.clear();

    sampler_to_destroy = state->linear_clamp_sampler;
    state->linear_clamp_sampler = {0u};
    state->inner.valid = false;
    state->outer.valid = false;
    SyncReplayAvailability(state);
    state->tracked_clone_states.clear();
  }

  if (!tables_to_free.empty()) {
    device->free_descriptor_tables(static_cast<uint32_t>(tables_to_free.size()), tables_to_free.data());
  }
  for (const auto view : views_to_destroy) {
    device->destroy_resource_view(view);
  }
  for (const auto buffer : buffers_to_destroy) {
    device->destroy_resource(buffer);
  }
  if (sampler_to_destroy.handle != 0u) {
    device->destroy_sampler(sampler_to_destroy);
  }

  renodx::utils::data::Delete<ReplayDeviceState>(device);
}

inline void OnInitPipeline(
    reshade::api::device* device,
    reshade::api::pipeline_layout /*layout*/,
    uint32_t subobject_count,
    const reshade::api::pipeline_subobject* subobjects,
    reshade::api::pipeline pipeline) {
  if (device->get_api() != reshade::api::device_api::d3d12 || pipeline.handle == 0u) return;

  for (uint32_t i = 0u; i < subobject_count; ++i) {
    if (subobjects[i].type != reshade::api::pipeline_subobject_type::compute_shader) continue;
    const auto* shader_desc = static_cast<const reshade::api::shader_desc*>(subobjects[i].data);
    if (shader_desc == nullptr || shader_desc->code == nullptr || shader_desc->code_size < 32u) return;

    const auto* bytes = static_cast<const uint8_t*>(shader_desc->code);
    if (std::memcmp(bytes, "DXBC", 4u) != 0) return;

    uint32_t chunk_count = 0u;
    std::memcpy(&chunk_count, bytes + 28u, sizeof(chunk_count));
    if (32u + static_cast<size_t>(chunk_count) * 4u > shader_desc->code_size) return;

    ComputeShaderBindings parsed = {};
    bool found_shex = false;
    bool has_3d_uav0 = false;
    bool has_3d_srv = false;
    for (uint32_t chunk_index = 0u; chunk_index < chunk_count; ++chunk_index) {
      uint32_t chunk_offset = 0u;
      std::memcpy(&chunk_offset, bytes + 32u + chunk_index * 4u, sizeof(chunk_offset));
      if (static_cast<size_t>(chunk_offset) + 8u > shader_desc->code_size) continue;
      if (std::memcmp(bytes + chunk_offset, "SHEX", 4u) != 0) continue;

      uint32_t chunk_size = 0u;
      std::memcpy(&chunk_size, bytes + chunk_offset + 4u, sizeof(chunk_size));
      if (static_cast<size_t>(chunk_offset) + 8u + chunk_size > shader_desc->code_size) break;

      const size_t word_count = chunk_size / sizeof(uint32_t);
      const auto* shex_bytes = bytes + chunk_offset + 8u;
      const auto read_word = [shex_bytes](size_t word_index) -> uint32_t {
        uint32_t value = 0u;
        std::memcpy(&value, shex_bytes + word_index * sizeof(uint32_t), sizeof(value));
        return value;
      };

      size_t idx = 2u;
      while (idx < word_count) {
        const uint32_t tok0 = read_word(idx);
        const uint32_t opcode = tok0 & 0x7FFu;
        const uint32_t len = ((opcode == 0x35u)
                                  ? ((idx + 1u < word_count) ? read_word(idx + 1u) : 0u)
                                  : ((tok0 >> 24u) & 0x7Fu));
        if (len == 0u || idx + len > word_count) break;

        if (opcode == 0x9Bu && len >= 4u) {
          parsed.tg_x = read_word(idx + 1u);
          parsed.tg_y = read_word(idx + 2u);
          parsed.tg_z = read_word(idx + 3u);
          idx += len;
          continue;
        }

        size_t p = idx + 1u;
        while (p < idx + len && (read_word(p - 1u) & 0x80000000u) != 0u) {
          ++p;
        }

        const uint32_t resource_dim = (tok0 >> 11u) & 0x1Fu;
        switch (opcode) {
          case 0x58u:
          case 0xA1u:
          case 0xA2u:
            if (p + 1u < idx + len) {
              const uint32_t slot = read_word(p + 1u);
              if (opcode == 0x58u && resource_dim == D3D10_RESOURCE_DIM_TEXTURE3D) {
                has_3d_srv = true;
              }
              const std::span srv_span(parsed.srv_slots.data(), parsed.srv_count);
              if (parsed.srv_count < MAX_DECLARED_SLOTS && std::ranges::find(srv_span, slot) == srv_span.end()) {
                parsed.srv_slots[parsed.srv_count++] = slot;
              }
            }
            break;
          case 0x9Cu:
          case 0x9Du:
          case 0x9Eu:
            if (p + 1u < idx + len) {
              const uint32_t slot = read_word(p + 1u);
              if (opcode == 0x9Cu && slot == 0u && resource_dim == D3D10_RESOURCE_DIM_TEXTURE3D) {
                has_3d_uav0 = true;
              }
              const std::span uav_span(parsed.uav_slots.data(), parsed.uav_count);
              if (parsed.uav_count < MAX_DECLARED_SLOTS && std::ranges::find(uav_span, slot) == uav_span.end()) {
                parsed.uav_slots[parsed.uav_count++] = slot;
              }
            }
            break;
          case 0x59u:
            if (p + 2u < idx + len) {
              const uint32_t slot = read_word(p + 1u);
              const uint32_t vec4_count = read_word(p + 2u);
              const std::span cbv_span(parsed.cbv_bindings.data(), parsed.cbv_count);
              const bool exists = std::ranges::any_of(cbv_span, [slot](const CbvDeclaration& entry) {
                return entry.slot == slot;
              });
              if (!exists && parsed.cbv_count < MAX_DECLARED_CBVS) {
                parsed.cbv_bindings[parsed.cbv_count++] = {.slot = slot, .vec4_count = vec4_count};
              }
            }
            break;
          case 0x5Au:
            if (p + 1u < idx + len) {
              const uint32_t slot = read_word(p + 1u);
              const std::span sampler_span(parsed.sampler_slots.data(), parsed.sampler_count);
              if (parsed.sampler_count < MAX_DECLARED_SLOTS && std::ranges::find(sampler_span, slot) == sampler_span.end()) {
                parsed.sampler_slots[parsed.sampler_count++] = slot;
              }
            }
            break;
          default:
            break;
        }

        idx += len;
      }

      found_shex = true;
      break;
    }

    if (found_shex && has_3d_uav0 && has_3d_srv) {
      compute_shader_bindings.insert_or_assign(pipeline.handle, parsed);
    }
    return;
  }
}

inline void OnDestroyPipeline(reshade::api::device* device, reshade::api::pipeline pipeline) {
  if (pipeline.handle == 0u) return;
  compute_shader_bindings.erase(pipeline.handle);

  auto* state = renodx::utils::data::Get<ReplayDeviceState>(device);
  if (state == nullptr) return;
  const std::unique_lock lock(state->mutex);
  if (state->inner.valid && state->inner.original_pipeline.handle == pipeline.handle) {
    state->inner.valid = false;
    state->outer.valid = false;
  }
  if (state->outer.valid && state->outer.original_pipeline.handle == pipeline.handle) {
    state->outer.valid = false;
  }
  SyncReplayAvailability(state);
}

inline void OnDestroyPipelineLayout(reshade::api::device* device, reshade::api::pipeline_layout layout) {
  if (layout.handle == 0u) return;
  auto* state = renodx::utils::data::Get<ReplayDeviceState>(device);
  if (state == nullptr) return;

  std::vector<reshade::api::descriptor_table> tables_to_free;
  {
    const std::unique_lock lock(state->mutex);
    for (auto it = state->descriptor_tables.begin(); it != state->descriptor_tables.end();) {
      const auto& [key, ring] = *it;
      if (key.layout_handle == layout.handle) {
        for (const auto table : ring.tables) {
          if (table.handle != 0u) {
            tables_to_free.push_back(table);
          }
        }
        it = state->descriptor_tables.erase(it);
      } else {
        ++it;
      }
    }
    if (state->inner.valid && state->inner.layout.handle == layout.handle) {
      state->inner.valid = false;
      state->outer.valid = false;
    }
    if (state->outer.valid && state->outer.layout.handle == layout.handle) {
      state->outer.valid = false;
    }
    SyncReplayAvailability(state);
  }

  if (!tables_to_free.empty()) {
    device->free_descriptor_tables(static_cast<uint32_t>(tables_to_free.size()), tables_to_free.data());
  }
}

inline void OnDestroyResource(reshade::api::device* device, reshade::api::resource resource) {
  if (resource.handle == 0u) return;
  auto* state = renodx::utils::data::Get<ReplayDeviceState>(device);
  if (state == nullptr) return;

  std::vector<reshade::api::resource_view> views_to_destroy;
  {
    const std::unique_lock lock(state->mutex);
    for (auto it = state->owned_views.begin(); it != state->owned_views.end();) {
      if (it->resource.handle == resource.handle) {
        if (it->view.handle != 0u) {
          views_to_destroy.push_back(it->view);
        }
        it = state->owned_views.erase(it);
      } else {
        ++it;
      }
    }
    state->tracked_clone_states.erase(resource.handle);
    if (StageReferencesResource(state->inner, resource)) {
      state->inner.valid = false;
      state->outer.valid = false;
    } else if (StageReferencesResource(state->outer, resource)) {
      state->outer.valid = false;
    }
    SyncReplayAvailability(state);
  }

  for (const auto view : views_to_destroy) {
    device->destroy_resource_view(view);
  }
}

inline void OnInitCommandList(reshade::api::command_list* cmd_list) {
  if (cmd_list->get_device()->get_api() != reshade::api::device_api::d3d12) return;
  renodx::utils::data::Create<ComputeCommandListState>(cmd_list);
}

inline void OnDestroyCommandList(reshade::api::command_list* cmd_list) {
  renodx::utils::data::Delete<ComputeCommandListState>(cmd_list);
}

inline void OnResetCommandList(reshade::api::command_list* cmd_list) {
  auto* bind_state = renodx::utils::data::Get<ComputeCommandListState>(cmd_list);
  if (bind_state == nullptr) return;
  *bind_state = {};
}

inline void OnPushDescriptors(
    reshade::api::command_list* cmd_list,
    reshade::api::shader_stage stages,
    reshade::api::pipeline_layout layout,
    uint32_t layout_param,
    const reshade::api::descriptor_table_update& update) {
  if (!renodx::utils::bitwise::HasAnyFlag(stages, reshade::api::shader_stage::compute)) return;
  auto* bind_state = renodx::utils::data::Get<ComputeCommandListState>(cmd_list);
  if (bind_state == nullptr) return;

  if (bind_state->layout.handle != layout.handle) {
    *bind_state = {.layout = layout};
  }
  if (layout_param < MAX_TRACKED_PARAMS
      && update.type == reshade::api::descriptor_type::constant_buffer
      && update.count >= 1u
      && update.descriptors != nullptr) {
    bind_state->root_cbvs[layout_param] = *static_cast<const reshade::api::buffer_range*>(update.descriptors);
  }
}

inline void OnBindDescriptorTables(
    reshade::api::command_list* cmd_list,
    reshade::api::shader_stage stages,
    reshade::api::pipeline_layout layout,
    uint32_t first,
    uint32_t count,
    const reshade::api::descriptor_table* tables) {
  if (!renodx::utils::bitwise::HasAnyFlag(stages, reshade::api::shader_stage::compute)) return;
  auto* bind_state = renodx::utils::data::Get<ComputeCommandListState>(cmd_list);
  if (bind_state == nullptr) return;

  if (bind_state->layout.handle != layout.handle) {
    *bind_state = {.layout = layout};
  }
  for (uint32_t i = 0u; i < count; ++i) {
    if (first + i < MAX_TRACKED_PARAMS) {
      bind_state->tables[first + i] = tables[i];
    }
  }
}

inline bool OnDispatch(
    reshade::api::command_list* cmd_list,
    uint32_t group_count_x,
    uint32_t group_count_y,
    uint32_t group_count_z) {
  auto* device = cmd_list->get_device();
  if (device->get_api() != reshade::api::device_api::d3d12) return false;

  auto* state = renodx::utils::data::Get<ReplayDeviceState>(device);
  auto* bind_state = renodx::utils::data::Get<ComputeCommandListState>(cmd_list);
  if (state == nullptr || bind_state == nullptr) return false;

  const auto* pipeline_info = renodx::utils::state::GetBoundPipelineInfo(
      cmd_list, reshade::api::pipeline_stage::compute_shader);
  if (pipeline_info == nullptr
      || pipeline_info->pipeline.handle == 0u
      || pipeline_info->details.is_replacement) {
    return false;
  }

  uint32_t shader_hash = 0u;
  for (const auto& detail : pipeline_info->shader_details) {
    if (detail.stage == reshade::api::pipeline_stage::compute_shader) {
      shader_hash = detail.shader_hash;
      break;
    }
  }
  if (shader_hash == 0u) return false;

  const bool is_inner = std::ranges::find(active_config.inner_shader_hashes, shader_hash)
                        != active_config.inner_shader_hashes.end();
  if (is_inner) {
    lut_drawn.store(true, std::memory_order_relaxed);
    MarkApplied(injection_bytes);
  } else if (!HasOuterStage() || !state->has_inner_capture.load(std::memory_order_acquire)) {
    return false;
  }

  std::optional<ComputeShaderBindings> bindings;
  compute_shader_bindings.if_contains(pipeline_info->pipeline.handle, [&](const auto& pair) {
    const auto& [pipeline_handle, value] = pair;
    (void)pipeline_handle;
    bindings = value;
  });
  if (!bindings.has_value()) return false;

  const reshade::api::pipeline_layout layout =
      ((pipeline_info->details.replacement_layout.handle != 0u)
           ? pipeline_info->details.replacement_layout
           : pipeline_info->layout);
  if (layout.handle == 0u) return false;

  if (is_inner) {
    if (bind_state->layout.handle == 0u
        || (bind_state->layout.handle != layout.handle && bind_state->layout.handle != pipeline_info->layout.handle)) {
      return false;
    }

    StageCapture captured = {};
    if (!CaptureStage(
            cmd_list,
            state,
            0u,
            pipeline_info->pipeline,
            layout,
            *bindings,
            *bind_state,
            group_count_x,
            group_count_y,
            group_count_z,
            active_config.inner_lut_size,
            pipeline_info->details.replacement_revision,
            &captured)) {
      return false;
    }

    const std::unique_lock lock(state->mutex);
    captured.capture_generation = state->next_capture_generation++;
    const bool keep_outer = HasOuterStage()
                            && state->outer.valid
                            && StageReferencesResource(state->outer, captured.uav.original_resource);
    state->inner = std::move(captured);
    if (!keep_outer) {
      state->outer.valid = false;
    }
    SyncReplayAvailability(state);
    return false;
  }

  if (bindings->tg_x != 0u && bindings->tg_y != 0u && bindings->tg_z != 0u) {
    const uint64_t min_dim = active_config.outer_lut_size;
    const uint64_t max_dim = static_cast<uint64_t>(active_config.outer_lut_size) + 8u;
    const uint64_t total_x = static_cast<uint64_t>(group_count_x) * bindings->tg_x;
    const uint64_t total_y = static_cast<uint64_t>(group_count_y) * bindings->tg_y;
    const uint64_t total_z = static_cast<uint64_t>(group_count_z) * bindings->tg_z;
    if (total_x < min_dim || total_x > max_dim
        || total_y < min_dim || total_y > max_dim
        || total_z < min_dim || total_z > max_dim) {
      return false;
    }
  }

  if (bind_state->layout.handle == 0u
      || (bind_state->layout.handle != layout.handle && bind_state->layout.handle != pipeline_info->layout.handle)) {
    return false;
  }

  reshade::api::resource inner_uav_orig = {0u};
  reshade::api::resource inner_uav_actual = {0u};
  {
    const std::shared_lock lock(state->mutex);
    if (!state->inner.valid) return false;
    inner_uav_orig = state->inner.uav.original_resource;
    inner_uav_actual = state->inner.uav.actual_resource;
  }

  const std::span uav_span(bindings->uav_slots.data(), bindings->uav_count);
  if (std::ranges::find(uav_span, 0u) == uav_span.end()) return false;

  uint32_t uav_param = UINT32_MAX;
  uint32_t srv_param = UINT32_MAX;
  reshade::api::descriptor_range uav_range = {};
  reshade::api::descriptor_range srv_range = {};
  renodx::utils::pipeline_layout::GetPipelineLayoutData(
      layout,
      [&](const renodx::utils::pipeline_layout::PipelineLayoutData* layout_data) {
        const auto param_count = static_cast<uint32_t>(layout_data->params.size());
        for (uint32_t param_index = 0u; param_index < param_count; ++param_index) {
          const auto& param = layout_data->params[param_index];
          if (uav_param == UINT32_MAX
              && FindRangeMatch(param, reshade::api::descriptor_type::unordered_access_view, 0u, &uav_range)) {
            uav_param = param_index;
          }
          if (srv_param == UINT32_MAX && bindings->srv_count > 0u
              && FindRangeMatch(param, reshade::api::descriptor_type::shader_resource_view, bindings->srv_slots[0], &srv_range)) {
            srv_param = param_index;
          }
        }
      });
  if (uav_param == UINT32_MAX) return false;

  reshade::api::resource_view uav_view = {0u};
  if (!ResolveTableResourceView(device, *bind_state, uav_param, uav_range, 0u, &uav_view)) return false;

  reshade::api::resource uav_orig = {0u};
  reshade::api::resource uav_actual = {0u};
  bool uav_is_clone = false;
  reshade::api::resource_usage uav_initial_state = reshade::api::resource_usage::undefined;
  reshade::api::resource_view_desc uav_view_desc = {};
  if (!ResolveViewTarget(device, uav_view, &uav_orig, &uav_actual, &uav_is_clone, &uav_initial_state, &uav_view_desc)) {
    return false;
  }

  // Invalidate cached HDR LUTs if an unknown writer (such as SDR 0xB40230AF) overwrites Stage 1's output.
  if (uav_orig.handle == inner_uav_orig.handle || uav_actual.handle == inner_uav_actual.handle) {
    const std::unique_lock lock(state->mutex);
    state->inner.valid = false;
    state->outer.valid = false;
    SyncReplayAvailability(state);
    return false;
  }

  const auto uav_desc = device->get_resource_desc(uav_orig);
  if (uav_desc.type != reshade::api::resource_type::texture_3d
      || uav_desc.texture.width != active_config.outer_lut_size
      || uav_desc.texture.height != active_config.outer_lut_size
      || uav_desc.texture.depth_or_layers != active_config.outer_lut_size) {
    return false;
  }

  if (srv_param == UINT32_MAX) return false;
  bool reads_inner_uav = false;
  for (uint8_t i = 0u; i < bindings->srv_count; ++i) {
    reshade::api::resource_view srv_view = {0u};
    if (!ResolveTableResourceView(device, *bind_state, srv_param, srv_range, bindings->srv_slots[i], &srv_view)) continue;

    reshade::api::resource srv_orig = {0u};
    reshade::api::resource srv_actual = {0u};
    bool srv_is_clone = false;
    reshade::api::resource_usage srv_initial_state = reshade::api::resource_usage::undefined;
    reshade::api::resource_view_desc srv_desc = {};
    if (!ResolveViewTarget(device, srv_view, &srv_orig, &srv_actual, &srv_is_clone, &srv_initial_state, &srv_desc)) {
      continue;
    }
    if (srv_orig.handle == inner_uav_orig.handle || srv_actual.handle == inner_uav_actual.handle) {
      reads_inner_uav = true;
      break;
    }
  }
  if (!reads_inner_uav) return false;

  StageCapture captured = {};
  if (!CaptureStage(
          cmd_list,
          state,
          1u,
          pipeline_info->pipeline,
          layout,
          *bindings,
          *bind_state,
          group_count_x,
          group_count_y,
          group_count_z,
          active_config.outer_lut_size,
          pipeline_info->details.replacement_revision,
          &captured)) {
    return false;
  }

  const std::unique_lock lock(state->mutex);
  if (!state->inner.valid || state->inner.uav.original_resource.handle != inner_uav_orig.handle) {
    return false;
  }
  captured.capture_generation = state->next_capture_generation++;
  state->outer = std::move(captured);
  SyncReplayAvailability(state);
  return false;
}

inline void OnPresent(
    reshade::api::command_queue* queue,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect* /*source_rect*/,
    const reshade::api::rect* /*dest_rect*/,
    uint32_t /*dirty_rect_count*/,
    const reshade::api::rect* /*dirty_rects*/) {
  if (queue == nullptr || swapchain == nullptr) return;

  auto* device = swapchain->get_device();
  if (device == nullptr || device->get_api() != reshade::api::device_api::d3d12) return;
  if (queue->get_device() != device) return;

  auto* state = renodx::utils::data::Get<ReplayDeviceState>(device);
  if (state == nullptr || !state->has_valid_capture.load(std::memory_order_acquire)) return;

  const bool has_outer = HasOuterStage();
  const uint32_t stage_count = (has_outer ? 2u : 1u);
  const bool settings_dirty = IsDirty();

  reshade::api::pipeline inner_pipeline = {0u};
  reshade::api::pipeline outer_pipeline = {0u};
  uint64_t inner_applied_rev = 0u;
  uint64_t outer_applied_rev = 0u;
  std::optional<uint64_t> inner_failed_rev;
  std::optional<uint64_t> outer_failed_rev;
  {
    const std::shared_lock lock(state->mutex);
    if (!state->inner.valid) return;
    if (has_outer && (!state->outer.valid || !StageReferencesResource(state->outer, state->inner.uav.original_resource))) {
      return;
    }
    inner_pipeline = state->inner.original_pipeline;
    inner_applied_rev = state->inner.applied_replacement_revision;
    inner_failed_rev = state->inner.failed_replacement_revision;
    if (has_outer) {
      outer_pipeline = state->outer.original_pipeline;
      outer_applied_rev = state->outer.applied_replacement_revision;
      outer_failed_rev = state->outer.failed_replacement_revision;
    }
  }

  uint64_t live_inner_rev = 0u;
  uint64_t live_outer_rev = 0u;
  const bool inner_live = renodx::utils::pipeline::GetPipelineInfo(
      inner_pipeline,
      [&](const renodx::utils::pipeline::PipelineInfo& info) {
        live_inner_rev = info.details.replacement_revision;
      });
  if (!inner_live) return;
  if (inner_failed_rev.has_value() && *inner_failed_rev == live_inner_rev) return;

  bool revision_changed = (live_inner_rev != inner_applied_rev);
  if (has_outer) {
    const bool outer_live = renodx::utils::pipeline::GetPipelineInfo(
        outer_pipeline,
        [&](const renodx::utils::pipeline::PipelineInfo& info) {
          live_outer_rev = info.details.replacement_revision;
        });
    if (!outer_live) return;
    if (outer_failed_rev.has_value() && *outer_failed_rev == live_outer_rev) return;
    revision_changed = revision_changed || (live_outer_rev != outer_applied_rev);
  }
  if (!settings_dirty && !revision_changed) return;

  StageCapture inner = {};
  StageCapture outer = {};
  reshade::api::sampler sampler = {0u};
  reshade::api::resource_usage inner_prev_state = reshade::api::resource_usage::shader_resource;
  reshade::api::resource_usage outer_prev_state = reshade::api::resource_usage::shader_resource;
  {
    const std::shared_lock lock(state->mutex);
    if (!state->inner.valid) return;
    if (has_outer && (!state->outer.valid || !StageReferencesResource(state->outer, state->inner.uav.original_resource))) {
      return;
    }
    inner = state->inner;
    sampler = state->linear_clamp_sampler;

    if (inner.uav.is_clone) {
      const auto it = state->tracked_clone_states.find(inner.uav.actual_resource.handle);
      if (it != state->tracked_clone_states.end()) {
        inner_prev_state = it->second;
      } else {
        inner_prev_state = ((inner.uav.initial_state != reshade::api::resource_usage::undefined)
                                ? inner.uav.initial_state
                                : reshade::api::resource_usage::general);
      }
    }
    if (has_outer) {
      outer = state->outer;
      if (outer.uav.is_clone) {
        const auto it = state->tracked_clone_states.find(outer.uav.actual_resource.handle);
        if (it != state->tracked_clone_states.end()) {
          outer_prev_state = it->second;
        } else {
          outer_prev_state = ((outer.uav.initial_state != reshade::api::resource_usage::undefined)
                                  ? outer.uav.initial_state
                                  : reshade::api::resource_usage::general);
        }
      }
    }
  }

  bool replay_completed = false;
  struct ReplayFailureGuard {
    bool* completed;
    ~ReplayFailureGuard() {
      if (!*completed) {
        can_replay.store(false, std::memory_order_release);
      }
    }
  } failure_guard = {.completed = &replay_completed};

  auto* cmd_list = queue->get_immediate_command_list();
  if (cmd_list == nullptr) return;

  const std::array<const StageCapture*, 2> stages = {&inner, &outer};
  std::array<reshade::api::pipeline, 2> replay_pipelines = {};
  std::array<uint64_t, 2> resolved_revisions = {};
  std::array<reshade::api::descriptor_table, 2> srv_tables = {};
  std::array<reshade::api::descriptor_table, 2> uav_tables = {};
  std::array<reshade::api::descriptor_table, 2> sampler_tables = {};

  for (uint32_t stage_id = 0u; stage_id < stage_count; ++stage_id) {
    const StageCapture& stage = *stages[stage_id];
    uint64_t stage_live_rev = 0u;
    const bool stage_live = renodx::utils::pipeline::GetPipelineInfo(
        stage.original_pipeline,
        [&](const renodx::utils::pipeline::PipelineInfo& info) {
          stage_live_rev = info.details.replacement_revision;
        });
    if (!stage_live) return;

    reshade::api::pipeline replay_pipeline = stage.original_pipeline;
    const bool resolved = renodx::utils::shader::WithReplacementPipeline(
        stage.original_pipeline,
        [&](reshade::api::pipeline replacement, reshade::api::pipeline_stage replacement_stages) {
          if (replacement.handle != 0u
              && renodx::utils::bitwise::HasFlag(replacement_stages, reshade::api::pipeline_stage::compute_shader)) {
            replay_pipeline = replacement;
          }
        });
    if (!resolved || replay_pipeline.handle == 0u) {
      const std::unique_lock lock(state->mutex);
      StageCapture& live_stage = ((stage_id == 0u) ? state->inner : state->outer);
      if (live_stage.valid && live_stage.capture_generation == stage.capture_generation) {
        live_stage.failed_replacement_revision = stage_live_rev;
      }
      return;
    }
    replay_pipelines[stage_id] = replay_pipeline;
    resolved_revisions[stage_id] = stage_live_rev;

    std::array<reshade::api::descriptor_table_update, MAX_DECLARED_SLOTS + 2u> updates = {};
    uint32_t update_count = 0u;
    std::array<AcquiredDescriptorTable, 3u> pending_commits = {};
    uint32_t pending_commit_count = 0u;
    std::array<reshade::api::sampler, MAX_SAMPLER_SLOTS> samplers = {};

    if (stage.sampler_param_index != UINT32_MAX && stage.sampler_count > 0u) {
      const AcquiredDescriptorTable acquired = AcquireDescriptorTableForGeneration(
          device, state, stage_id, stage.layout, stage.sampler_param_index, stage.capture_generation);
      if (acquired.table.handle == 0u) return;
      sampler_tables[stage_id] = acquired.table;

      if (acquired.needs_upload) {
        if (sampler.handle == 0u) {
          const reshade::api::sampler_desc sampler_desc = {};
          if (!device->create_sampler(sampler_desc, &sampler) || sampler.handle == 0u) return;
          const std::unique_lock lock(state->mutex);
          if (state->linear_clamp_sampler.handle == 0u) {
            state->linear_clamp_sampler = sampler;
          } else {
            device->destroy_sampler(sampler);
            sampler = state->linear_clamp_sampler;
          }
        }
        const uint32_t count = std::min(stage.sampler_count, MAX_SAMPLER_SLOTS);
        for (uint32_t i = 0u; i < count; ++i) {
          samplers[i] = sampler;
        }
        if (update_count >= updates.size()) return;
        updates[update_count++] = {
            .table = acquired.table,
            .binding = 0u,
            .array_offset = 0u,
            .count = count,
            .type = reshade::api::descriptor_type::sampler,
            .descriptors = samplers.data(),
        };
        pending_commits[pending_commit_count++] = acquired;
      }
    }

    if (stage.srv_param_index != UINT32_MAX && !stage.srvs.empty()) {
      const AcquiredDescriptorTable acquired = AcquireDescriptorTableForGeneration(
          device, state, stage_id, stage.layout, stage.srv_param_index, stage.capture_generation);
      if (acquired.table.handle == 0u) return;
      srv_tables[stage_id] = acquired.table;

      if (acquired.needs_upload) {
        for (const auto& srv : stage.srvs) {
          if (update_count >= updates.size()) return;
          updates[update_count++] = {
              .table = acquired.table,
              .binding = srv.binding,
              .array_offset = 0u,
              .count = 1u,
              .type = reshade::api::descriptor_type::shader_resource_view,
              .descriptors = &srv.replay_view,
          };
        }
        pending_commits[pending_commit_count++] = acquired;
      }
    }

    {
      const AcquiredDescriptorTable acquired = AcquireDescriptorTableForGeneration(
          device, state, stage_id, stage.layout, stage.uav_param_index, stage.capture_generation);
      if (acquired.table.handle == 0u) return;
      uav_tables[stage_id] = acquired.table;

      if (acquired.needs_upload) {
        if (update_count >= updates.size()) return;
        updates[update_count++] = {
            .table = acquired.table,
            .binding = stage.uav.binding,
            .array_offset = 0u,
            .count = 1u,
            .type = reshade::api::descriptor_type::unordered_access_view,
            .descriptors = &stage.uav.replay_view,
        };
        pending_commits[pending_commit_count++] = acquired;
      }
    }

    if (update_count > 0u) {
      device->update_descriptor_tables(update_count, updates.data());
    }
    if (pending_commit_count > 0u) {
      const std::unique_lock lock(state->mutex);
      for (uint32_t i = 0u; i < pending_commit_count; ++i) {
        const auto& committed = pending_commits[i];
        const auto it = state->descriptor_tables.find(committed.key);
        if (it != state->descriptor_tables.end() && it->second.tables[committed.slot].handle == committed.table.handle) {
          it->second.active_slot = committed.slot;
          it->second.uploaded_generation = stage.capture_generation;
        }
      }
    }
  }

  // Snapshot once so the constants pushed to the GPU exactly match what MarkApplied records.
  std::vector<uint8_t> injection_snapshot;
  if (injection_bytes != nullptr && injection_size > 0u) {
    injection_snapshot.assign(injection_bytes, injection_bytes + injection_size);
  }
  const uint32_t injection_dword_count = static_cast<uint32_t>(injection_snapshot.size() / sizeof(uint32_t));

  const auto inner_new_state = reshade::api::resource_usage::unordered_access;
  cmd_list->barrier(1u, &inner.uav.actual_resource, &inner_prev_state, &inner_new_state);

  for (uint32_t stage_id = 0u; stage_id < stage_count; ++stage_id) {
    const StageCapture& stage = *stages[stage_id];
    cmd_list->bind_pipeline(reshade::api::pipeline_stage::compute_shader, replay_pipelines[stage_id]);

    for (const auto& cbv : stage.cbvs) {
      const reshade::api::buffer_range cbv_range = {
          .buffer = cbv.buffer,
          .offset = 0u,
          .size = cbv.copy_size,
      };
      const reshade::api::descriptor_table_update cbv_update = {
          .table = {0u},
          .binding = 0u,
          .array_offset = 0u,
          .count = 1u,
          .type = reshade::api::descriptor_type::constant_buffer,
          .descriptors = &cbv_range,
      };
      cmd_list->push_descriptors(reshade::api::shader_stage::compute, stage.layout, cbv.param_index, cbv_update);
    }

    if (srv_tables[stage_id].handle != 0u) {
      cmd_list->bind_descriptor_tables(reshade::api::shader_stage::compute, stage.layout, stage.srv_param_index, 1u, &srv_tables[stage_id]);
    }
    cmd_list->bind_descriptor_tables(reshade::api::shader_stage::compute, stage.layout, stage.uav_param_index, 1u, &uav_tables[stage_id]);
    if (sampler_tables[stage_id].handle != 0u) {
      cmd_list->bind_descriptor_tables(reshade::api::shader_stage::compute, stage.layout, stage.sampler_param_index, 1u, &sampler_tables[stage_id]);
    }

    if (stage.injection_index >= 0 && injection_dword_count > 0u) {
      cmd_list->push_constants(
          reshade::api::shader_stage::compute,
          stage.layout,
          static_cast<uint32_t>(stage.injection_index),
          stage.injection_offset,
          injection_dword_count,
          injection_snapshot.data());
    }

    cmd_list->dispatch(stage.dispatch_x, stage.dispatch_y, stage.dispatch_z);

    if (!has_outer) {
      const auto old_state = reshade::api::resource_usage::unordered_access;
      const auto new_state = reshade::api::resource_usage::shader_resource;
      cmd_list->barrier(1u, &inner.uav.actual_resource, &old_state, &new_state);
    } else if (stage_id == 0u) {
      const std::array mid_resources = {inner.uav.actual_resource, outer.uav.actual_resource};
      const std::array mid_old = {reshade::api::resource_usage::unordered_access, outer_prev_state};
      const std::array mid_new = {reshade::api::resource_usage::shader_resource, reshade::api::resource_usage::unordered_access};
      cmd_list->barrier(2u, mid_resources.data(), mid_old.data(), mid_new.data());
    } else {
      const auto old_state = reshade::api::resource_usage::unordered_access;
      const auto new_state = reshade::api::resource_usage::shader_resource;
      cmd_list->barrier(1u, &outer.uav.actual_resource, &old_state, &new_state);
    }
  }

  queue->flush_immediate_command_list();

  {
    const std::unique_lock lock(state->mutex);
    if (inner.uav.is_clone) {
      state->tracked_clone_states[inner.uav.actual_resource.handle] = reshade::api::resource_usage::shader_resource;
    }
    if (has_outer && outer.uav.is_clone) {
      state->tracked_clone_states[outer.uav.actual_resource.handle] = reshade::api::resource_usage::shader_resource;
    }
    if (state->inner.valid && state->inner.capture_generation == inner.capture_generation) {
      state->inner.applied_replacement_revision = resolved_revisions[0];
      state->inner.failed_replacement_revision.reset();
    }
    if (has_outer && state->outer.valid && state->outer.capture_generation == outer.capture_generation) {
      state->outer.applied_replacement_revision = resolved_revisions[1];
      state->outer.failed_replacement_revision.reset();
    }
    SyncReplayAvailability(state);
  }

  replay_completed = true;
  MarkApplied(injection_snapshot.data());
}

inline void UseImpl(
    DWORD fdw_reason,
    const uint8_t* injection_data,
    size_t injection_byte_size,
    const Config& config) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      active_config = config;
      injection_bytes = injection_data;
      injection_size = injection_byte_size;
      resolved_injected_cbv_slot = (config.injected_cbv_slot != UINT32_MAX
                                        ? config.injected_cbv_slot
                                        : static_cast<uint32_t>(renodx::mods::shader::expected_constant_buffer_index));
      tracked_float_offsets.clear();
      if (injection_bytes != nullptr && injection_size >= sizeof(float)) {
        const auto base = reinterpret_cast<uintptr_t>(injection_bytes);
        for (const float* ptr : config.tracked_values) {
          const auto addr = reinterpret_cast<uintptr_t>(ptr);
          if (ptr != nullptr && addr >= base && (addr - base) <= (injection_size - sizeof(float))) {
            tracked_float_offsets.push_back(addr - base);
          }
        }
      }
      MarkApplied(injection_bytes);
      lut_drawn.store(false, std::memory_order_relaxed);
      renodx::utils::descriptor::trace_descriptor_tables = true;
      renodx::utils::descriptor::Use(DLL_PROCESS_ATTACH);

      reshade::register_event<reshade::addon_event::init_device>(OnInitDevice);
      reshade::register_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
      reshade::register_event<reshade::addon_event::init_pipeline>(OnInitPipeline);
      reshade::register_event<reshade::addon_event::destroy_pipeline>(OnDestroyPipeline);
      reshade::register_event<reshade::addon_event::destroy_pipeline_layout>(OnDestroyPipelineLayout);
      reshade::register_event<reshade::addon_event::destroy_resource>(OnDestroyResource);
      reshade::register_event<reshade::addon_event::init_command_list>(OnInitCommandList);
      reshade::register_event<reshade::addon_event::destroy_command_list>(OnDestroyCommandList);
      reshade::register_event<reshade::addon_event::reset_command_list>(OnResetCommandList);
      reshade::register_event<reshade::addon_event::push_descriptors>(OnPushDescriptors);
      reshade::register_event<reshade::addon_event::bind_descriptor_tables>(OnBindDescriptorTables);
      reshade::register_event<reshade::addon_event::dispatch>(OnDispatch);
      reshade::register_event<reshade::addon_event::present>(OnPresent);
      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::init_device>(OnInitDevice);
      reshade::unregister_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
      reshade::unregister_event<reshade::addon_event::init_pipeline>(OnInitPipeline);
      reshade::unregister_event<reshade::addon_event::destroy_pipeline>(OnDestroyPipeline);
      reshade::unregister_event<reshade::addon_event::destroy_pipeline_layout>(OnDestroyPipelineLayout);
      reshade::unregister_event<reshade::addon_event::destroy_resource>(OnDestroyResource);
      reshade::unregister_event<reshade::addon_event::init_command_list>(OnInitCommandList);
      reshade::unregister_event<reshade::addon_event::destroy_command_list>(OnDestroyCommandList);
      reshade::unregister_event<reshade::addon_event::reset_command_list>(OnResetCommandList);
      reshade::unregister_event<reshade::addon_event::push_descriptors>(OnPushDescriptors);
      reshade::unregister_event<reshade::addon_event::bind_descriptor_tables>(OnBindDescriptorTables);
      reshade::unregister_event<reshade::addon_event::dispatch>(OnDispatch);
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
      renodx::utils::descriptor::Use(DLL_PROCESS_DETACH);

      active_config = {};
      tracked_float_offsets.clear();
      {
        const std::unique_lock lock(applied_mutex);
        applied_floats.clear();
        applied_bytes.clear();
      }
      injection_bytes = nullptr;
      injection_size = 0u;
      lut_drawn.store(false, std::memory_order_relaxed);
      can_replay.store(false, std::memory_order_release);
      break;
  }
}

}  // namespace internal

inline bool CanReplay() {
  return internal::can_replay.load(std::memory_order_acquire);
}

inline renodx::utils::settings::Setting* CreateFallbackWarningSetting(
    const char* label,
    const char* section = "Tone Mapping") {
  return new renodx::utils::settings::Setting{
      .value_type = renodx::utils::settings::SettingValueType::TEXT,
      .label = label,
      .section = section,
      .tint = 0xFF0000,
      .is_visible = []() {
        return internal::lut_drawn.load(std::memory_order_relaxed)
               && !CanReplay()
               && internal::IsDirty();
      },
      .is_sticky = true,
  };
}

template <typename T>
inline void Use(DWORD fdw_reason, const T* injection_data, const Config& config) {
  internal::UseImpl(
      fdw_reason,
      reinterpret_cast<const uint8_t*>(injection_data),
      sizeof(T),
      config);
}

}  // namespace deadspace::lut_replay

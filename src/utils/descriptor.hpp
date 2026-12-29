/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d11.h>
#include <d3d12.h>
#include <dxgi.h>
#include <dxgi1_6.h>
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstring>
#include <cstdio>
#include <type_traits>

#include <shared_mutex>
#include <span>
#include <unordered_map>
#include <utility>
#include <vector>

#include <include/reshade.hpp>

#include "./cross_addon.hpp"
#include "./data.hpp"
#include "./flagged_bits.hpp"
#include "./hash.hpp"
#include "./platform.hpp"
#if defined(DEBUG_LEVEL_1) || defined(DEBUG_LEVEL_2)
#include "./format.hpp"
#endif

namespace renodx::utils::descriptor {

static std::atomic_bool trace_descriptor_tables = false;
// Set before Use(DLL_PROCESS_ATTACH); enabled consumers share event ownership.
static bool trace_heap_views = false;

struct AllocatedLayoutDescriptorTables {
  reshade::api::device* device = nullptr;
  cross_addon::vector<reshade::api::descriptor_table> tables;
};

struct __declspec(uuid("d87c0053-516e-478a-8bb5-d1369a4c6c9f")) SharedData {
  bool trace_descriptor_tables = false;
  bool trace_heap_views = false;
  cross_addon::parallel_node_hash_map<uint64_t, AllocatedLayoutDescriptorTables, platform::SharedMutex>
      allocated_descriptor_tables_by_layout;
};

static cross_addon::Shared<SharedData> shared;

struct DescriptorHeapSlot {
  reshade::api::descriptor_type type = reshade::api::descriptor_type::sampler;
  union {
    reshade::api::resource_view resource_view;
    reshade::api::buffer_range buffer_range;
  };

  constexpr DescriptorHeapSlot() : resource_view({0}) {}

  [[nodiscard]] static constexpr bool HasResourceViewType(
      reshade::api::descriptor_type type) noexcept {
    switch (type) {
      case reshade::api::descriptor_type::sampler_with_resource_view:
      case reshade::api::descriptor_type::texture_shader_resource_view:
      case reshade::api::descriptor_type::texture_unordered_access_view:
      case reshade::api::descriptor_type::buffer_shader_resource_view:
      case reshade::api::descriptor_type::buffer_unordered_access_view:
      case reshade::api::descriptor_type::acceleration_structure:
        return true;
      default:
        return false;
    }
  }

  [[nodiscard]] constexpr bool HasResourceView() const noexcept {
    return HasResourceViewType(type);
  }
};

struct __declspec(uuid("2e3d6192-cbbb-464f-b70f-644767a2514c")) DeviceData {
  // <descriptor_table.handle[index], <resourceView.handle>>
  std::unordered_map<std::pair<uint64_t, uint32_t>, reshade::api::descriptor_table_update, hash::HashPair> table_descriptor_resource_views;
  // Key: descriptor_heap.handle. Vector index: absolute descriptor slot in that heap.
  cross_addon::unordered_map<uint64_t, cross_addon::vector<DescriptorHeapSlot>> heaps;
  // Key: descriptor_heap.handle. Slot i uses block i / 64, bit i % 64.
  // Set bits identify view descriptors, including null views. The mutex keeps
  // membership coherent with heaps, which owns the only descriptor payload.
  cross_addon::unordered_map<uint64_t, cross_addon::vector<FlaggedBits<64u>>> heap_view_slots;
  cross_addon::unordered_map<uint64_t, uint64_t> heap_view_versions;

  platform::SharedMutex mutex;
};

static bool TryGetDescriptorHeapOffset(
    reshade::api::device* device,
    reshade::api::descriptor_table table,
    uint32_t binding,
    uint32_t array_offset,
    reshade::api::descriptor_heap* heap,
    uint32_t* offset) {
  if (device == nullptr || heap == nullptr || offset == nullptr) return false;

  *heap = {0};
  *offset = 0u;
  device->get_descriptor_heap_offset(table, binding, array_offset, heap, offset);
  return heap->handle != 0u;
}

static reshade::api::resource_view GetResourceViewFromDescriptorUpdate(
    const reshade::api::descriptor_table_update update,
    uint32_t index = 0) {
  switch (update.type) {
    case reshade::api::descriptor_type::sampler_with_resource_view: {
      auto item = static_cast<const reshade::api::sampler_with_resource_view*>(update.descriptors)[index];
      return item.view;
    }
    case reshade::api::descriptor_type::texture_shader_resource_view:
    case reshade::api::descriptor_type::texture_unordered_access_view:
    case reshade::api::descriptor_type::buffer_shader_resource_view:
    case reshade::api::descriptor_type::buffer_unordered_access_view:
    case reshade::api::descriptor_type::acceleration_structure:        {
      auto resource_view = static_cast<const reshade::api::resource_view*>(update.descriptors)[index];
      return resource_view;
    }
    default:
      break;
  }
  return reshade::api::resource_view{0};
}

static reshade::api::descriptor_table_update CloneDescriptorUpdateWithResourceView(
    const reshade::api::descriptor_table_update& update,
    const reshade::api::resource_view& view,
    const uint32_t& index = 0) {
  switch (update.type) {
    case reshade::api::descriptor_type::sampler_with_resource_view: {
      auto item = static_cast<const reshade::api::sampler_with_resource_view*>(update.descriptors)[index];
      return reshade::api::descriptor_table_update{
          .table = update.table,
          .binding = update.binding + index,
          .count = 1,
          .type = update.type,
          .descriptors = new reshade::api::sampler_with_resource_view{
              .sampler = item.sampler,
              .view = view,
          },
      };
    }
    case reshade::api::descriptor_type::texture_shader_resource_view:
    case reshade::api::descriptor_type::texture_unordered_access_view:
    case reshade::api::descriptor_type::buffer_shader_resource_view:
    case reshade::api::descriptor_type::buffer_unordered_access_view:
    case reshade::api::descriptor_type::acceleration_structure:        {
      return reshade::api::descriptor_table_update{
          .table = update.table,
          .binding = update.binding + index,
          .count = 1,
          .type = update.type,
          .descriptors = new reshade::api::resource_view{view.handle},
      };
    }
    default:
      break;
  }
  return {};
}

static bool FlushResourceViewInDescriptorTable(
    reshade::api::device* device,
    const reshade::api::resource& resource) {
  return true;
}

static void OnInitDevice(reshade::api::device* device) {
  renodx::utils::data::Create<DeviceData>(device);
}

// Create DescriptorTables with RSVs
static bool OnUpdateDescriptorTables(
    reshade::api::device* device,
    uint32_t count,
    const reshade::api::descriptor_table_update* updates) {
  if (count == 0u) return false;
  if (!shared.data->trace_descriptor_tables && !shared.data->trace_heap_views) return false;
  assert(device != nullptr);

  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return false;
  const std::unique_lock lock(data->mutex);
  const bool track_views = shared.data->trace_heap_views;
  uint64_t cached_heap_handle = 0u;
  cross_addon::vector<DescriptorHeapSlot>* cached_heap_data = nullptr;
  cross_addon::vector<FlaggedBits<64u>>* cached_view_slots = nullptr;

  for (uint32_t i = 0; i < count; ++i) {
    const auto& update = updates[i];
    if (update.count == 0u) continue;

#ifdef DEBUG_LEVEL_2
    {
      std::stringstream s;
      s << "utils::descriptor::OnUpdateDescriptorTables(Getting heap: "
        << PRINT_PTR(update.table.handle)
        << "[" << update.binding << "] + " << update.array_offset
        << ")";
      reshade::log::message(reshade::log::level::debug, s.str().c_str());
    }
#endif

    uint32_t offset = 0u;
    reshade::api::descriptor_heap heap = {0};
    device->get_descriptor_heap_offset(update.table, update.binding, update.array_offset, &heap, &offset);
    assert(heap.handle != 0u);

#ifdef DEBUG_LEVEL_2
    {
      std::stringstream s;
      s << "utils::descriptor::OnUpdateDescriptorTables(Got heap: "
        << PRINT_PTR(update.table.handle)
        << "[" << update.binding << "] + " << update.array_offset
        << " = " << PRINT_PTR(heap.handle)
        << ")";
      reshade::log::message(reshade::log::level::debug, s.str().c_str());
    }
#endif

    if (heap.handle != cached_heap_handle || cached_heap_data == nullptr) {
      cached_heap_handle = heap.handle;
      cached_heap_data = &data->heaps[heap.handle];
      if (track_views) {
        ++data->heap_view_versions[heap.handle];
        cached_view_slots = &data->heap_view_slots[heap.handle];
      } else {
        cached_view_slots = nullptr;
      }
    }
    auto& heap_data = *cached_heap_data;

    auto total_size = offset + update.count;
    if (total_size > heap_data.size()) {
#ifdef DEBUG_LEVEL_2
      std::stringstream s;
      s << "utils::descriptor::OnUpdateDescriptorTables(Heap ";
      s << PRINT_PTR(heap.handle);
      s << " resized ";
      s << heap_data.size() << " => " << total_size;
      reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif
      heap_data.resize(total_size);
    }

    if (track_views) {
      auto& view_slots = *cached_view_slots;
      const std::size_t required_blocks = (heap_data.size() / 64u) + (heap_data.size() % 64u != 0u ? 1u : 0u);
      if (view_slots.size() < required_blocks) {
        view_slots.resize(required_blocks);
      }
      const bool has_view = DescriptorHeapSlot::HasResourceViewType(update.type);
      if (update.count == 1u) {
        if (has_view) {
          view_slots[offset / 64u].set(offset % 64u);
        } else {
          view_slots[offset / 64u].reset(offset % 64u);
        }
      } else {
        std::size_t first = offset;
        std::size_t remaining = update.count;
        while (remaining != 0u) {
          const auto take = std::min(remaining, 64u - (first % 64u));
          view_slots[first / 64u].bits(first % 64u, take).fill(has_view);
          first += take;
          remaining -= take;
        }
      }
    }
    auto* dst_slots = heap_data.data() + offset;
    switch (update.type) {
      case reshade::api::descriptor_type::sampler: {
#ifdef DEBUG_LEVEL_2
        const auto* descriptors = static_cast<const reshade::api::sampler*>(update.descriptors);
#endif
        for (uint32_t k = 0; k < update.count; ++k) {
          dst_slots[k].type = update.type;
          dst_slots[k].resource_view = {0};
#ifdef DEBUG_LEVEL_2
          std::stringstream s;
          s << "utils::descriptor::OnUpdateDescriptorTables(Log heap: "
            << PRINT_PTR(heap.handle)
            << "[" << offset + k << "]: "
            << PRINT_PTR(descriptors[k].handle)
            << " (" << update.type << ")";
          reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif
        }
        break;
      }
      case reshade::api::descriptor_type::sampler_with_resource_view: {
        const auto* descriptors = static_cast<const reshade::api::sampler_with_resource_view*>(update.descriptors);
        for (uint32_t k = 0; k < update.count; ++k) {
          dst_slots[k].type = update.type;
          dst_slots[k].resource_view = descriptors[k].view;
#ifdef DEBUG_LEVEL_2
          std::stringstream s;
          s << "utils::descriptor::OnUpdateDescriptorTables(Log heap: "
            << PRINT_PTR(heap.handle)
            << "[" << offset + k << "]: "
            << PRINT_PTR(descriptors[k].view.handle)
            << " (" << update.type << ")";
          reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif
        }
        break;
      }
      case reshade::api::descriptor_type::texture_shader_resource_view:
      case reshade::api::descriptor_type::texture_unordered_access_view:
      case reshade::api::descriptor_type::buffer_shader_resource_view:
      case reshade::api::descriptor_type::buffer_unordered_access_view:
      case reshade::api::descriptor_type::acceleration_structure: {
        const auto* descriptors = static_cast<const reshade::api::resource_view*>(update.descriptors);
        for (uint32_t k = 0; k < update.count; ++k) {
          dst_slots[k].type = update.type;
          dst_slots[k].resource_view = descriptors[k];
#ifdef DEBUG_LEVEL_2
          std::stringstream s;
          s << "utils::descriptor::OnUpdateDescriptorTables(Log heap: "
            << PRINT_PTR(heap.handle)
            << "[" << offset + k << "]: "
            << PRINT_PTR(descriptors[k].handle)
            << " (" << update.type << ")";
          reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif
        }
        break;
      }
      case reshade::api::descriptor_type::constant_buffer:
      case reshade::api::descriptor_type::shader_storage_buffer: {
        const auto* descriptors = static_cast<const reshade::api::buffer_range*>(update.descriptors);
        for (uint32_t k = 0; k < update.count; ++k) {
          dst_slots[k].type = update.type;
          dst_slots[k].buffer_range = descriptors[k];
#ifdef DEBUG_LEVEL_2
          std::stringstream s;
          s << "utils::descriptor::OnUpdateDescriptorTables(Log heap: "
            << PRINT_PTR(heap.handle)
            << "[" << offset + k << "]: "
            << PRINT_PTR(descriptors[k].buffer.handle)
            << " (" << update.type << ")";
          reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif
        }
        break;
      }
      default:
        for (uint32_t k = 0; k < update.count; ++k) {
          dst_slots[k].type = update.type;
          dst_slots[k].resource_view = {0};
#ifdef DEBUG_LEVEL_2
          std::stringstream s;
          s << "utils::descriptor::OnUpdateDescriptorTables(Log heap: "
            << PRINT_PTR(heap.handle)
            << "[" << offset + k << "]:  (" << update.type << ")";
          reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif
        }
        break;
    }
  }
  return false;
}

static bool OnCopyDescriptorTables(
    reshade::api::device* device,
    uint32_t count,
    const reshade::api::descriptor_table_copy* copies) {
  if (count == 0u) return false;
  if (!shared.data->trace_descriptor_tables && !shared.data->trace_heap_views) return false;
  assert(device != nullptr);
  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return false;
  const std::unique_lock lock(data->mutex);
  const bool track_views = shared.data->trace_heap_views;
  uint64_t cached_src_handle = 0u;
  cross_addon::vector<DescriptorHeapSlot>* cached_src_pool = nullptr;
  cross_addon::vector<FlaggedBits<64u>>* cached_src_view_slots = nullptr;
  bool cached_src_view_slots_looked_up = false;
  uint64_t cached_dst_handle = 0u;
  cross_addon::vector<DescriptorHeapSlot>* cached_dst_pool = nullptr;
  cross_addon::vector<FlaggedBits<64u>>* cached_dst_view_slots = nullptr;

  for (uint32_t i = 0; i < count; ++i) {
    const reshade::api::descriptor_table_copy& copy = copies[i];
    if (copy.count == 0u) continue;

#ifdef DEBUG_LEVEL_2
    {
      std::stringstream s;
      s << "utils::descriptor::OnCopyDescriptorTables(Getting heap: "
        << static_cast<uintptr_t>(copy.source_table.handle)
        << "[" << copy.source_binding << "] + " << copy.source_array_offset
        << " => "
        << static_cast<uintptr_t>(copy.dest_table.handle)
        << "[" << copy.dest_binding << "] + " << copy.dest_array_offset
        << ")";
      reshade::log::message(reshade::log::level::debug, s.str().c_str());
    }
#endif

    uint32_t src_offset = 0u;
    reshade::api::descriptor_heap src_heap = {0};
    device->get_descriptor_heap_offset(
        copy.source_table,
        copy.source_binding,
        copy.source_array_offset,
        &src_heap, &src_offset);

    uint32_t dst_offset = 0u;
    reshade::api::descriptor_heap dst_heap = {0};
    device->get_descriptor_heap_offset(
        copy.dest_table,
        copy.dest_binding,
        copy.dest_array_offset,
        &dst_heap, &dst_offset);
    assert(src_heap.handle != 0u && dst_heap.handle != 0u);
#ifdef DEBUG_LEVEL_2
    std::stringstream s;
    s << "utils::descriptor::OnCopyDescriptorTables(copy descriptor table entry: "
      << static_cast<uintptr_t>(copy.source_table.handle)
      << "[" << copy.source_binding << "] + " << copy.source_array_offset
      << " => "
      << static_cast<uintptr_t>(copy.dest_table.handle)
      << "[" << copy.dest_binding << "] + " << copy.dest_array_offset
      << ", src_heap: " << static_cast<uintptr_t>(src_heap.handle) << "[" << src_offset << "]"
      << ", dest_heap: " << static_cast<uintptr_t>(dst_heap.handle) << "[" << dst_offset << "]"
      << ")";
    reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif

    if (src_heap.handle != cached_src_handle || cached_src_pool == nullptr) {
      cached_src_handle = src_heap.handle;
      cached_src_view_slots = nullptr;
      cached_src_view_slots_looked_up = false;
      if (src_heap.handle == cached_dst_handle && cached_dst_pool != nullptr) {
        cached_src_pool = cached_dst_pool;
      } else {
        const auto src_it = data->heaps.find(src_heap.handle);
        if (src_it == data->heaps.end()) {
          cached_src_pool = nullptr;
#ifdef DEBUG_LEVEL_1
          std::stringstream s;
          s << "utils::descriptor::OnCopyDescriptorTables(Source Heap ";
          s << static_cast<uintptr_t>(src_heap.handle);
          s << " not tracked)";
          reshade::log::message(reshade::log::level::warning, s.str().c_str());
#endif
          continue;
        }
        cached_src_pool = &src_it->second;
      }
    }
    auto& src_pool_data = *cached_src_pool;

    auto min_source_size = src_offset + copy.count;
    if (min_source_size > src_pool_data.size()) {
#ifdef DEBUG_LEVEL_1
      std::stringstream s;
      s << "utils::descriptor::OnCopyDescriptorTables(Source Heap ";
      s << static_cast<uintptr_t>(src_heap.handle);
      s << " undersized ";
      s << src_pool_data.size() << " => " << min_source_size;
      reshade::log::message(reshade::log::level::warning, s.str().c_str());
#endif
      continue;
    }

    if (dst_heap.handle != cached_dst_handle || cached_dst_pool == nullptr) {
      cached_dst_handle = dst_heap.handle;
      cached_dst_pool = (dst_heap.handle == cached_src_handle)
                            ? cached_src_pool
                            : &data->heaps[dst_heap.handle];
      if (track_views) {
        ++data->heap_view_versions[dst_heap.handle];
        const auto [dst_view_it, dst_view_inserted] = data->heap_view_slots.try_emplace(dst_heap.handle);
        cached_dst_view_slots = &dst_view_it->second;
        if (cached_src_handle == dst_heap.handle) {
          cached_src_view_slots = dst_view_inserted ? nullptr : cached_dst_view_slots;
          cached_src_view_slots_looked_up = true;
        }
      } else {
        cached_dst_view_slots = nullptr;
      }
    }
    auto& dst_pool_data = *cached_dst_pool;

    auto total_size = dst_offset + copy.count;
    if (total_size > dst_pool_data.size()) {
#ifdef DEBUG_LEVEL_2
      std::stringstream s;
      s << "utils::descriptor::OnCopyDescriptorTables(Destination Heap ";
      s << static_cast<uintptr_t>(dst_heap.handle);
      s << " resized ";
      s << dst_pool_data.size() << " => " << total_size;
      reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif
      dst_pool_data.resize(total_size);
    }

    if (track_views) {
      const std::size_t required_blocks = (dst_pool_data.size() / 64u) + (dst_pool_data.size() % 64u != 0u ? 1u : 0u);
      if (cached_dst_view_slots->size() < required_blocks) {
        cached_dst_view_slots->resize(required_blocks);
      }
    }

    static_assert(std::is_trivially_copyable_v<DescriptorHeapSlot>);
    if (copy.count == 1u) {
      dst_pool_data[dst_offset] = src_pool_data[src_offset];
      if (track_views) {
        if (DescriptorHeapSlot::HasResourceViewType(dst_pool_data[dst_offset].type)) {
          (*cached_dst_view_slots)[dst_offset / 64u].set(dst_offset % 64u);
        } else {
          (*cached_dst_view_slots)[dst_offset / 64u].reset(dst_offset % 64u);
        }
      }
      continue;
    }

    std::memmove(dst_pool_data.data() + dst_offset, src_pool_data.data() + src_offset,
                 sizeof(DescriptorHeapSlot) * copy.count);
    if (track_views) {
      auto& view_slots = *cached_dst_view_slots;
      if (!cached_src_view_slots_looked_up) {
        const auto source_it = data->heap_view_slots.find(src_heap.handle);
        cached_src_view_slots = source_it != data->heap_view_slots.end() ? &source_it->second : nullptr;
        cached_src_view_slots_looked_up = true;
      }
      const std::size_t required_source_blocks =
          (min_source_size / 64u) + (min_source_size % 64u != 0u ? 1u : 0u);
      if (cached_src_view_slots == nullptr
          || cached_src_view_slots->size() < required_source_blocks) {
        for (uint32_t k = 0; k < copy.count; ++k) {
          const std::size_t slot_index = dst_offset + k;
          if (DescriptorHeapSlot::HasResourceViewType(dst_pool_data[slot_index].type)) {
            view_slots[slot_index / 64u].set(slot_index % 64u);
          } else {
            view_slots[slot_index / 64u].reset(slot_index % 64u);
          }
        }
      } else {
        const auto& source_slots = *cached_src_view_slots;
        const bool backwards = src_heap.handle == dst_heap.handle && dst_offset > src_offset;
        std::size_t remaining = copy.count;
        while (remaining != 0u) {
          const std::size_t position = (backwards ? remaining : copy.count - remaining);
          const std::size_t source_position = src_offset + position;
          const std::size_t destination_position = dst_offset + position;
          const auto source_available = (backwards ? ((source_position - 1u) % 64u) + 1u : 64u - (source_position % 64u));
          const auto destination_available = (backwards ? ((destination_position - 1u) % 64u) + 1u : 64u - (destination_position % 64u));
          const auto take = std::min(remaining, std::min(source_available, destination_available));
          const auto source_first = (backwards ? source_position - take : source_position);
          const auto destination_first = (backwards ? destination_position - take : destination_position);
          // A local word snapshot also handles copies within the same bit block.
          const auto source_block = source_slots[source_first / 64u];
          if (take == 64u) {
            view_slots[destination_first / 64u] = source_block;
          } else {
            view_slots[destination_first / 64u].bits(destination_first % 64u, take)
                .copy_from(source_block.bits(source_first % 64u, take));
          }
          remaining -= take;
        }
      }
    }
  }
  return false;
}

static reshade::api::descriptor_table_update* CloneDescriptorTableUpdates(
    const reshade::api::descriptor_table_update* updates,
    uint32_t count) {
  const size_t size = sizeof(reshade::api::descriptor_table_update) * count;
  auto* clone = static_cast<reshade::api::descriptor_table_update*>(malloc(size));
  memcpy(clone, updates, size);
  for (size_t i = 0; i < count; ++i) {
    const auto& update = updates[i];
    size_t descriptor_size = 0;
    switch (update.type) {
      case reshade::api::descriptor_type::sampler:
        descriptor_size = sizeof(reshade::api::sampler) * update.count;
        break;
      case reshade::api::descriptor_type::sampler_with_resource_view:
        descriptor_size = sizeof(reshade::api::sampler_with_resource_view) * update.count;
        break;
      case reshade::api::descriptor_type::texture_shader_resource_view:
      case reshade::api::descriptor_type::texture_unordered_access_view:
      case reshade::api::descriptor_type::buffer_shader_resource_view:
      case reshade::api::descriptor_type::buffer_unordered_access_view:
      case reshade::api::descriptor_type::acceleration_structure:
        descriptor_size = sizeof(reshade::api::resource_view) * update.count;
        break;
      case reshade::api::descriptor_type::constant_buffer:
      case reshade::api::descriptor_type::shader_storage_buffer:
#if RESHADE_API_VERSION >= 20
      case reshade::api::descriptor_type::constant_buffer_with_dynamic_offset:
      case reshade::api::descriptor_type::shader_storage_buffer_with_dynamic_offset:
#else
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wswitch"
      case static_cast<reshade::api::descriptor_type>(8u):  // VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC
      case static_cast<reshade::api::descriptor_type>(9u):  // VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC
#pragma clang diagnostic pop
#endif
        descriptor_size = sizeof(reshade::api::buffer_range) * update.count;
        break;
      default:
        break;
    }
    // Use nullptr for unknown descriptor types so DestroyDescriptorTableUpdates
    // does not attempt to free caller-owned memory.
    if (descriptor_size == 0) {
      clone[i].descriptors = nullptr;
    } else {
      clone[i].descriptors = malloc(descriptor_size);
      memcpy(const_cast<void*>(clone[i].descriptors), update.descriptors, descriptor_size);
    }
  }
  return clone;
}

static void DestroyDescriptorTableUpdates(std::span<reshade::api::descriptor_table_update> updates) {
  for (auto& update : updates) {
    free(const_cast<void*>(update.descriptors));
    update.descriptors = nullptr;
  }
}

static void DestroyDescriptorTableUpdates(reshade::api::descriptor_table_update* updates, uint32_t count) {
  if (updates == nullptr) return;
  DestroyDescriptorTableUpdates({updates, updates + count});
  free(updates);
}

static void FreeDescriptorTables(
    reshade::api::device* device,
    std::span<const reshade::api::descriptor_table> descriptor_tables) {
  std::vector<reshade::api::descriptor_table> valid_tables;
  valid_tables.reserve(descriptor_tables.size());
  for (const auto table : descriptor_tables) {
    if (table.handle != 0u) valid_tables.push_back(table);
  }
  if (!valid_tables.empty()) {
    device->free_descriptor_tables(static_cast<uint32_t>(valid_tables.size()), valid_tables.data());
  }
}

static void FreeAllocatedDescriptorTables(
    reshade::api::device* device,
    const reshade::api::pipeline_layout& layout) {
  if (layout.handle == 0u) return;
  shared.data->allocated_descriptor_tables_by_layout.erase_if(layout.handle, [&](auto& pair) {
    FreeDescriptorTables(device, pair.second.tables);
    return true;
  });
}

[[nodiscard]] static bool GetAllocatedDescriptorTable(
    const reshade::api::pipeline_layout& layout,
    uint32_t layout_param,
    reshade::api::descriptor_table* out_table) {
  if (layout.handle == 0u || out_table == nullptr) return false;
  bool found = false;
  shared.data->allocated_descriptor_tables_by_layout.if_contains(layout.handle, [&](const auto& pair) {
    if (layout_param >= pair.second.tables.size()) return;
    if (pair.second.tables[layout_param].handle == 0u) return;
    *out_table = pair.second.tables[layout_param];
    found = true;
  });
  return found;
}

[[nodiscard]] static bool GetOrAllocateDescriptorTable(
    reshade::api::device* device,
    const reshade::api::pipeline_layout& cache_layout,
    const reshade::api::pipeline_layout& allocation_layout,
    uint32_t layout_param,
    reshade::api::descriptor_table* out_table) {
  if (device == nullptr || cache_layout.handle == 0u || allocation_layout.handle == 0u || out_table == nullptr) {
    return false;
  }
  if (GetAllocatedDescriptorTable(cache_layout, layout_param, out_table)) return true;

  reshade::api::descriptor_table table = {};
  if (!device->allocate_descriptor_table(allocation_layout, layout_param, &table) || table.handle == 0u) {
    return false;
  }

  reshade::api::descriptor_table cached_table = table;
  bool published_table = false;
  shared.data->allocated_descriptor_tables_by_layout.lazy_emplace_l(
      cache_layout.handle,
      [&](auto& pair) {
        pair.second.device = device;
        if (pair.second.tables.size() <= layout_param) {
          pair.second.tables.resize(layout_param + 1u);
        }
        if (pair.second.tables[layout_param].handle != 0u) {
          cached_table = pair.second.tables[layout_param];
        } else {
          pair.second.tables[layout_param] = table;
          published_table = true;
        }
      },
      [&](const auto& ctor) {
        AllocatedLayoutDescriptorTables data = {.device = device};
        data.tables.resize(layout_param + 1u);
        data.tables[layout_param] = table;
        ctor(cache_layout.handle, std::move(data));
        published_table = true;
      });

  if (!published_table) {
    device->free_descriptor_tables(1u, &table);
  }
  *out_table = cached_table;
  return true;
}

static void OnDestroyDevice(reshade::api::device* device) {
  cross_addon::vector<uint64_t> layout_handles;
  shared.data->allocated_descriptor_tables_by_layout.for_each([&](const auto& pair) {
    if (pair.second.device != device) return;
    FreeDescriptorTables(device, pair.second.tables);
    layout_handles.push_back(pair.first);
  });
  for (const auto layout_handle : layout_handles) {
    shared.data->allocated_descriptor_tables_by_layout.erase(layout_handle);
  }
  renodx::utils::data::Delete<DeviceData>(device);
}

static void OnDestroyPipelineLayout(
    reshade::api::device* device,
    reshade::api::pipeline_layout layout) {
  FreeAllocatedDescriptorTables(device, layout);
}

static void Use(DWORD fdw_reason) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (shared.RegisterModule([](SharedData& data) {
            data.trace_descriptor_tables = data.trace_descriptor_tables || trace_descriptor_tables;
            data.trace_heap_views = data.trace_heap_views || trace_heap_views;
          })) {
        reshade::log::message(reshade::log::level::info, "DescriptorTableUtil attached.");
      }
      shared.RegisterEvent<reshade::addon_event::init_device>(OnInitDevice);
      shared.RegisterEvent<reshade::addon_event::destroy_device>(OnDestroyDevice);
      shared.RegisterEvent<reshade::addon_event::destroy_pipeline_layout>(OnDestroyPipelineLayout);
      shared.RegisterEvent<reshade::addon_event::update_descriptor_tables>(OnUpdateDescriptorTables, trace_descriptor_tables || trace_heap_views);
      shared.RegisterEvent<reshade::addon_event::copy_descriptor_tables>(OnCopyDescriptorTables, trace_descriptor_tables || trace_heap_views);

      break;
    case DLL_PROCESS_DETACH:
      shared.UnregisterEvent<reshade::addon_event::init_device>(OnInitDevice);
      shared.UnregisterEvent<reshade::addon_event::destroy_device>(OnDestroyDevice);
      shared.UnregisterEvent<reshade::addon_event::destroy_pipeline_layout>(OnDestroyPipelineLayout);
      shared.UnregisterEvent<reshade::addon_event::update_descriptor_tables>(OnUpdateDescriptorTables);
      shared.UnregisterEvent<reshade::addon_event::copy_descriptor_tables>(OnCopyDescriptorTables);
      shared.UnregisterModule();

      break;
  }
}
}  // namespace renodx::utils::descriptor

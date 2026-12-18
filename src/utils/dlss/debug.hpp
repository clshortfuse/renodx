/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <functional>
#include <optional>
#include <shared_mutex>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <include/reshade.hpp>

#include "../cross_addon.hpp"

namespace renodx::utils::dlss::debug {

enum class Tag : uint8_t { INPUT_COLOR = 2, MOTION = 8, DEPTH = 64, UI_COVERAGE = 128 };

struct ReconstructionStatus {
  uint64_t frame_index = 0;
  bool dlaa_requested = false;
  bool dlaa_copy_recorded = false;
  bool fg_requested = false;
  uint64_t fg_frame_index = 0;
  cross_addon::string fg_state;
  cross_addon::string fg_reason;
};

// Resource handles identify a publication; reading one does not retain the GPU resource.
struct TaggedResource {
  Tag tag;
  reshade::api::resource resource;
  uint64_t frame_index;
  char name[64];
};

struct TaggedResourceProviderHandle {
  std::pair<uintptr_t, uint64_t> device_provider_id;
  uint64_t generation;
};

struct TaggedResourceProviderSnapshot {
  std::string key;
  uint64_t publication_sequence;
  std::vector<TaggedResource> resources;
  std::optional<ReconstructionStatus> status;
};

namespace internal {

struct StoredProvider {
  cross_addon::string key;
  uint64_t generation;
  uint64_t publication_sequence = 0;
  cross_addon::vector<TaggedResource> resources;
  std::optional<ReconstructionStatus> status;
};

struct __declspec(uuid("6d68b8c5-67b3-4297-a642-d23dbe477b41")) TaggedRegistry {
  cross_addon::parallel_flat_hash_map<std::pair<uintptr_t, uint64_t>, StoredProvider, std::shared_mutex> providers;
  std::atomic_uint64_t next_generation = 1;
};

static cross_addon::Shared<TaggedRegistry> tagged_resource_shared;

}  // namespace internal

inline void UseTaggedResources(DWORD reason) {
  if (reason == DLL_PROCESS_ATTACH) {
    internal::tagged_resource_shared.RegisterModule();
    if (internal::tagged_resource_shared.data == nullptr) {
      reshade::log::message(reshade::log::level::error, "DLSS: could not initialize the tagged resource registry.");
    }
  } else if (reason == DLL_PROCESS_DETACH) {
    internal::tagged_resource_shared.UnregisterModule();
  }
}

[[nodiscard]] inline std::optional<TaggedResourceProviderHandle> RegisterTaggedResourceProvider(
    reshade::api::device* device, std::string_view key) {
  auto* registry = internal::tagged_resource_shared.data;
  if (registry == nullptr || device == nullptr || key.empty()) return std::nullopt;
  const TaggedResourceProviderHandle handle = {
      .device_provider_id = {reinterpret_cast<uintptr_t>(device), std::hash<std::string_view>{}(key)},
      .generation = registry->next_generation.fetch_add(1, std::memory_order_relaxed),
  };
  if (!registry->providers.try_emplace(handle.device_provider_id, internal::StoredProvider{
          .key = cross_addon::string(key), .generation = handle.generation}).second) return std::nullopt;
  return handle;
}

inline void UnregisterTaggedResourceProvider(const TaggedResourceProviderHandle& handle) {
  internal::tagged_resource_shared.data->providers.erase_if(handle.device_provider_id, [&](const auto& entry) {
    return entry.second.generation == handle.generation;
  });
}

[[nodiscard]] inline bool PublishTaggedResources(const TaggedResourceProviderHandle& handle, std::span<const TaggedResource> resources,
                                                  const std::optional<ReconstructionStatus>& status) {
  bool published = false;
  internal::tagged_resource_shared.data->providers.modify_if(handle.device_provider_id, [&](auto& entry) {
    auto& provider = entry.second;
    if (provider.generation != handle.generation) return;
    provider.resources.assign(resources.begin(), resources.end());
    provider.status = status;
    ++provider.publication_sequence;
    published = true;
  });
  return published;
}

[[nodiscard]] inline bool PublishTaggedResources(const TaggedResourceProviderHandle& handle, std::span<const TaggedResource> resources) {
  return PublishTaggedResources(handle, resources, std::nullopt);
}

[[nodiscard]] inline std::vector<TaggedResourceProviderSnapshot> GetTaggedResourceProviders(reshade::api::device* device) {
  std::vector<TaggedResourceProviderSnapshot> snapshots;
  auto* registry = internal::tagged_resource_shared.data;
  if (registry == nullptr) throw std::runtime_error("Tagged resource registry is unavailable.");
  registry->providers.for_each([&](const auto& entry) {
    const auto& [device_provider_id, provider] = entry;
    if (device_provider_id.first != reinterpret_cast<uintptr_t>(device)) return;
    snapshots.push_back({.key = std::string(provider.key),
                         .publication_sequence = provider.publication_sequence,
                         .resources = {provider.resources.begin(), provider.resources.end()},
                         .status = provider.status});
  });
  std::ranges::sort(snapshots, {}, &TaggedResourceProviderSnapshot::key);
  return snapshots;
}

}  // namespace renodx::utils::dlss::debug

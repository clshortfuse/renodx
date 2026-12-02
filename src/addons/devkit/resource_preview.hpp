/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cassert>
#include <cstdint>
#include <exception>
#include <map>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <utility>

#include <d3d12.h>
#include <wrl/client.h>
#include <include/reshade.hpp>

#include "../../utils/device_proxy.hpp"
#include "../../utils/log.hpp"
#include "../../utils/resource.hpp"

namespace devkit_resource_preview {

inline bool IsSupportedFormat(reshade::api::device_api api, reshade::api::format format) {
  if (api == reshade::api::device_api::d3d9) return format == reshade::api::format::b8g8r8a8_unorm;
  if (api == reshade::api::device_api::opengl) return format == reshade::api::format::r8g8b8a8_unorm;
  switch (reshade::api::format_to_default_typed(format)) {
    case reshade::api::format::r8_unorm:
    case reshade::api::format::r8g8_unorm:
    case reshade::api::format::r8g8b8a8_unorm:
    case reshade::api::format::r8g8b8a8_unorm_srgb:
    case reshade::api::format::b8g8r8a8_unorm:
    case reshade::api::format::b8g8r8a8_unorm_srgb:
    case reshade::api::format::r10g10b10a2_unorm:
    case reshade::api::format::r11g11b10_float:
    case reshade::api::format::r16_unorm:
    case reshade::api::format::r16_float:
    case reshade::api::format::r16g16_unorm:
    case reshade::api::format::r16g16_float:
    case reshade::api::format::r16g16b16a16_unorm:
    case reshade::api::format::r16g16b16a16_float:
    case reshade::api::format::r32_float:
    case reshade::api::format::r32g32_float:
    case reshade::api::format::r32g32b32a32_float:
      return true;
    default:
      return false;
  }
}

struct Preview {
  renodx::utils::device_proxy::ProxySharedResourcePair transport;
  std::unique_ptr<renodx::utils::device_proxy::ProxyGPUFencePair> fences;
  reshade::api::command_queue* destination_queue = nullptr;
  reshade::api::resource texture = {};
  reshade::api::resource_view view = {};
  Microsoft::WRL::ComPtr<ID3D12CommandAllocator> allocator;
  Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commands;
  Microsoft::WRL::ComPtr<ID3D12Fence> retirement_fence;
  uint64_t retirement_value = 0;
  bool requested = false;
  bool pending_copy = false;
  bool ready = false;
  bool source_destroyed = false;

  bool WaitForDestination() {
    if (retirement_fence == nullptr) return true;
    auto* queue = reinterpret_cast<ID3D12CommandQueue*>(static_cast<std::uintptr_t>(destination_queue->get_native()));
    auto result = queue->Signal(retirement_fence.Get(), ++retirement_value);
    if (SUCCEEDED(result)) {
      // A null event blocks until completion without touching ReShade recording state.
      result = retirement_fence->SetEventOnCompletion(retirement_value, nullptr);
    }
    if (FAILED(result)) {
      renodx::utils::log::e("DevKit: preview retirement failed: ", result);
      assert(false && "Preview destination retirement failed");
      return false;
    }
    return true;
  }

  void ReleaseSource() {
    if (!WaitForDestination()) return;
    if (transport.host_shared_resource.handle != 0u) {
      renodx::utils::resource::OnDestroyResource(transport.host_device, transport.host_shared_resource);
      transport.host_device->destroy_resource(transport.host_shared_resource);
    }
    transport.host_shared_resource = {};
    transport.host_device = nullptr;
    fences.reset();
    pending_copy = false;
    requested = false;
    source_destroyed = true;
  }

  bool TryReleaseDestination() {
    if (!WaitForDestination()) return false;
    if (view.handle != 0u) transport.proxy_device->destroy_resource_view(view);
    if (texture.handle != 0u) transport.proxy_device->destroy_resource(texture);
    if (transport.proxy_shared_resource.handle != 0u) {
      renodx::utils::resource::OnDestroyResource(transport.proxy_device, transport.proxy_shared_resource);
      transport.proxy_device->destroy_resource(transport.proxy_shared_resource);
    }
    transport.proxy_shared_resource = {};
    transport.proxy_device = nullptr;
    view = {};
    texture = {};
    commands.Reset();
    allocator.Reset();
    retirement_fence.Reset();
    retirement_value = 0;
    destination_queue = nullptr;
    pending_copy = false;
    requested = false;
    ready = false;
    return true;
  }
};

// The lock covers request publication and both sides of each transport handoff.
static std::shared_mutex mutex;
static std::map<std::pair<reshade::api::device*, uint64_t>, Preview> previews;

static void OnSourcePresent(
    reshade::api::command_queue* queue, reshade::api::swapchain* swapchain,
    const reshade::api::rect* source_rect, const reshade::api::rect* dest_rect,
    uint32_t dirty_rect_count, const reshade::api::rect* dirty_rects) {
  auto* device = swapchain->get_device();
  if (device->get_api() != reshade::api::device_api::d3d11 && device->get_api() != reshade::api::device_api::d3d9
      && device->get_api() != reshade::api::device_api::opengl) return;
  const std::unique_lock lock(mutex);
  for (auto& [key, preview] : previews) {
    if (key.first != device || preview.source_destroyed) continue;
    // Retire the remaining source endpoint before recreating the pair.
    if (preview.transport.host_shared_resource.handle != 0u
        && preview.transport.proxy_device == nullptr) {
      preview.fences.reset();
      renodx::utils::resource::OnDestroyResource(device, preview.transport.host_shared_resource);
      device->destroy_resource(preview.transport.host_shared_resource);
      preview.transport = {};
    }
    if (!preview.requested || preview.pending_copy) continue;
    if (preview.fences != nullptr
        && !preview.fences->proxy->IsComplete(preview.fences->proxy_value)) continue;
    preview.requested = false;
    reshade::api::resource_desc desc = {};
    const bool found = renodx::utils::resource::GetResourceInfo({key.second}, [&](const auto& info) {
      if (!info.destroyed && info.device == device) desc = info.desc;
    });
    if (!found
        || desc.type != reshade::api::resource_type::texture_2d
        || desc.texture.samples != 1u || desc.texture.depth_or_layers != 1u) continue;
    if (!IsSupportedFormat(device->get_api(), desc.texture.format)) continue;
    desc.texture.format = reshade::api::format_to_default_typed(desc.texture.format);
    desc.type = reshade::api::resource_type::texture_2d;
    desc.texture.levels = 1u;
    desc.heap = reshade::api::memory_heap::gpu_only;
    desc.flags = reshade::api::resource_flags::none;
    desc.usage = reshade::api::resource_usage::copy_source | reshade::api::resource_usage::copy_dest
                 | reshade::api::resource_usage::shader_resource;
    if (device->get_api() == reshade::api::device_api::d3d9) {
      desc.usage |= reshade::api::resource_usage::render_target;
    }
    (void)renodx::utils::device_proxy::AccessD3D12Context([&](reshade::api::command_queue* proxy_queue, ID3D12Device*, ID3D12CommandQueue*) {
      if (!renodx::utils::device_proxy::AccessProxySharedResourcePair(
              device, desc, reshade::api::resource_usage::general, &preview.transport,
              [&](const auto&) {})) return;
      if (preview.texture.handle == 0u) {
        if (!proxy_queue->get_device()->create_resource(
                desc, nullptr, reshade::api::resource_usage::shader_resource, &preview.texture)
            || !proxy_queue->get_device()->create_resource_view(
                preview.texture, reshade::api::resource_usage::shader_resource,
                reshade::api::resource_view_desc(desc.texture.format), &preview.view)) {
          renodx::utils::log::e("DevKit: cross-device preview allocation failed");
          (void)preview.TryReleaseDestination();
          return;
        }
        try {
          auto* native_device = reinterpret_cast<ID3D12Device*>(static_cast<std::uintptr_t>(proxy_queue->get_device()->get_native()));
          auto result = native_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&preview.allocator));
          if (SUCCEEDED(result)) {
            result = native_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, preview.allocator.Get(), nullptr, IID_PPV_ARGS(&preview.commands));
          }
          if (SUCCEEDED(result)) {
            result = preview.commands->Close();
          }
          if (SUCCEEDED(result)) {
            result = native_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&preview.retirement_fence));
          }
          if (FAILED(result)) {
            renodx::utils::log::e("DevKit: preview command setup failed: ", result);
            assert(false && "Preview command setup failed");
            (void)preview.TryReleaseDestination();
            return;
          }
          preview.fences = std::make_unique<renodx::utils::device_proxy::ProxyGPUFencePair>(device, proxy_queue->get_device());
        } catch (const std::exception& error) {
          renodx::utils::log::e("DevKit: preview fence creation failed: ", error.what());
          (void)preview.TryReleaseDestination();
          return;
        }
      }
      queue->get_immediate_command_list()->copy_texture_region(
          {key.second}, 0u, nullptr, preview.transport.host_shared_resource, 0u, nullptr);
      queue->flush_immediate_command_list();
      if (!preview.fences->PublishHost(
          queue, reinterpret_cast<ID3D12CommandQueue*>(static_cast<std::uintptr_t>(preview.destination_queue->get_native())))) {
        preview.ready = false;
        return;
      }
      preview.pending_copy = true;
    });
  }
}

static void OnRuntimePresent(reshade::api::effect_runtime* runtime) {
  auto* queue = runtime->get_command_queue();
  const std::unique_lock lock(mutex);
  for (auto entry = previews.begin(); entry != previews.end();) {
    auto& preview = entry->second;
    if (preview.destination_queue != queue) {
      ++entry;
      continue;
    }
    if (preview.source_destroyed) {
      // GUI recording may still reference the SRV on this runtime's immediate list.
      queue->flush_immediate_command_list();
      if (!preview.TryReleaseDestination()) return;
      entry = previews.erase(entry);
      continue;
    }
    ++entry;
    if (!preview.pending_copy) continue;
    auto result = preview.allocator->Reset();
    if (SUCCEEDED(result)) {
      result = preview.commands->Reset(preview.allocator.Get(), nullptr);
    }
    if (FAILED(result)) {
      renodx::utils::log::e("DevKit: preview command reset failed: ", result);
      assert(false && "Preview command reset failed");
      preview.pending_copy = false;
      preview.ready = false;
      return;
    }
    auto* source = reinterpret_cast<ID3D12Resource*>(static_cast<std::uintptr_t>(preview.transport.proxy_shared_resource.handle));
    auto* destination = reinterpret_cast<ID3D12Resource*>(static_cast<std::uintptr_t>(preview.texture.handle));
    D3D12_RESOURCE_BARRIER barriers[] = {
        {.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
         .Transition = {.pResource = source, .Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                        .StateBefore = D3D12_RESOURCE_STATE_COMMON, .StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE}},
        {.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
         .Transition = {.pResource = destination, .Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                        .StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                        .StateAfter = D3D12_RESOURCE_STATE_COPY_DEST}},
    };
    preview.commands->ResourceBarrier(2, barriers);
    preview.commands->CopyResource(destination, source);
    for (auto& barrier : barriers) {
      std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);
    }
    preview.commands->ResourceBarrier(2, barriers);
    result = preview.commands->Close();
    if (FAILED(result)) {
      renodx::utils::log::e("DevKit: preview command close failed: ", result);
      assert(false && "Preview command close failed");
      preview.pending_copy = false;
      preview.ready = false;
      return;
    }
    auto* destination_queue = reinterpret_cast<ID3D12CommandQueue*>(static_cast<std::uintptr_t>(preview.destination_queue->get_native()));
    ID3D12CommandList* lists[] = {preview.commands.Get()};
    destination_queue->ExecuteCommandLists(1, lists);
    // Signal on the same downstream queue that consumed our private command list.
    preview.pending_copy = false;
    preview.ready = preview.fences->PublishProxy(destination_queue);
  }
}

static void OnBeforeProxyDestroy() {
  const std::unique_lock lock(mutex);
  for (auto entry = previews.begin(); entry != previews.end();) {
    auto& preview = entry->second;
    if (!preview.TryReleaseDestination()) return;
    if (preview.source_destroyed) {
      entry = previews.erase(entry);
    } else {
      ++entry;
    }
  }
}

static void OnDestroyRuntime(reshade::api::effect_runtime* runtime) {
  const std::unique_lock lock(mutex);
  for (auto entry = previews.begin(); entry != previews.end();) {
    auto& preview = entry->second;
    if (preview.destination_queue != runtime->get_command_queue()) {
      ++entry;
      continue;
    }
    // Runtime reset still owns the queue. Later source destruction must not use it.
    if (!preview.TryReleaseDestination()) return;
    if (preview.source_destroyed) {
      entry = previews.erase(entry);
    } else {
      ++entry;
    }
  }
}

static void OnDestroySourceResource(reshade::api::device* device, reshade::api::resource resource) {
  const std::unique_lock lock(mutex);
  const auto entry = previews.find({device, resource.handle});
  if (entry == previews.end()) return;
  entry->second.ReleaseSource();
  if (entry->second.source_destroyed && entry->second.destination_queue == nullptr) {
    previews.erase(entry);
  }
}

static void OnDestroySourceDevice(reshade::api::device* device) {
  const std::unique_lock lock(mutex);
  std::erase_if(previews, [device](auto& entry) {
    auto& [key, preview] = entry;
    if (key.first != device) return false;
    preview.ReleaseSource();
    return preview.source_destroyed && preview.destination_queue == nullptr;
  });
}

}  // namespace devkit_resource_preview
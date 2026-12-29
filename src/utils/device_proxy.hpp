/*
 * Copyright (C) 2023 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d11.h>
#include <d3d12.h>
#include <d3d12compatibility.h>
#include <d3d9.h>
#include <dxgi.h>
#include <dxgi1_6.h>
#include <windef.h>
#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <format>
#include <include/reshade_api_device.hpp>
#include <include/reshade_api_format.hpp>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <include/reshade.hpp>

#include "./bitwise.hpp"
#include "./cross_addon.hpp"
#include "./custom_command_list.hpp"
#include "./data.hpp"
#include "./device_upgrade.hpp"
#include "./directx.hpp"
#include "./gpu_fence.hpp"
#include "./log.hpp"
#include "./opengl.hpp"
#include "./resource.hpp"
#include "./swapchain.hpp"
#include "./swapchain_handler_callbacks.hpp"

namespace renodx::utils::device_proxy {

// Null functions select generic construction. Outputs transfer owned references,
// including partial outputs on failure; failure never selects a generic fallback.
// Device/queue construction must retain ReShade tracking. A successful factory
// provider must return a factory. Swapchain creation uses the selected queue.
// All outputs start null.
struct D3D12BackendProvider {
  HRESULT (*create_device)(IDXGIAdapter* adapter, D3D_FEATURE_LEVEL minimum_feature_level,
                           ID3D12Device** device) = nullptr;
  HRESULT (*create_queue)(reshade::api::device* reshade_device, ID3D12Device* device,
                          const D3D12_COMMAND_QUEUE_DESC& desc,
                          ID3D12CommandQueue** queue) = nullptr;
  HRESULT (*create_factory)(IDXGIFactory2** factory) = nullptr;
  // Final output chain lifetime; in-place buffer resizing does not replace it.
  void (*set_chain_ready)(bool ready) = nullptr;
};

struct ProxySharedResourcePair {
  reshade::api::device* host_device = nullptr;
  reshade::api::device* proxy_device = nullptr;
  reshade::api::resource host_shared_resource = {0u};
  reshade::api::resource proxy_shared_resource = {0u};
};
using ProxySharedResourceSource = swapchain::HandlerSource;

// Callbacks borrow resources; consumers own their passes and caches. Selection
// and unregistration must be serialized with presentation. Output receives source
// in shader_resource and target in present, and must restore those states.
using ProxyOutputCallback = bool (*)(reshade::api::command_list*, reshade::api::command_queue*,
                                     reshade::api::swapchain*, reshade::api::resource source,
                                     reshade::api::resource target, const swapchain::HandlerRecordingCompletion&);
using ProxySourceCallback = bool (*)(reshade::api::command_queue*, reshade::api::swapchain*,
                                     reshade::api::resource back_buffer, ProxySharedResourceSource*,
                                     reshade::api::resource* source);

// Callback-only registration view of a consumer's SwapchainHandler. Never copy
// the consumer's renderer/settings ownership into cross-addon state.
using SwapchainHandlerCallbacks = swapchain::HandlerCallbacks;

using ProxyVoidCallback = void (*)();
using ProxyD3D12DeviceCallback = void (*)(reshade::api::device* reshade_device, ID3D12Device* device);
using ProxyD3D12SwapChainCallback = void (*)(IDXGISwapChain1* swapchain, HRESULT creation_result);
using ProxyPresentCallback = void (*)(reshade::api::command_queue* queue,
                                     reshade::api::swapchain* swapchain,
                                     reshade::api::resource back_buffer);
using ProxySharedResourceCallback = bool (*)(const ProxySharedResourceSource&, reshade::api::resource,
                                             void*, void (*)(void*, ProxySharedResourcePair*));
// A zero source releases all cached leases owned by the elected module.
using ProxyReleaseSharedResourceCallback = void (*)(reshade::api::resource source);

enum DeviceProxyFeature : std::uint8_t {
  DEVICE_PROXY_FEATURE_DEVICE = 0b0001,
  DEVICE_PROXY_FEATURE_OUTPUT = 0b0010,
};

struct D3D12BackendContext {
  reshade::api::command_queue* queue;
  ID3D12Device* outer_device;
  ID3D12CommandQueue* execution_queue;
};

struct OutputConfiguration {
  reshade::api::format target_format = reshade::api::format::r16g16b16a16_float;
  reshade::api::color_space target_color_space = reshade::api::color_space::extended_srgb_linear;
  reshade::api::format target_intermediate_format = reshade::api::format::r16g16b16a16_float;
  reshade::api::device_api proxy_device_target = reshade::api::device_api::d3d11;
  bool proxy_same_hwnd_non_flip_bootstrap = false;
};

struct ProxyControlState {
  bool use_device_proxy = false;
  bool remove_device_proxy = false;
};

struct __declspec(uuid("bbaf1681-be48-43d2-83bc-87b682caf897")) SharedData {
  // Protects backend identity/publication and requested configuration, not borrowed lifetimes.
  std::shared_mutex backend_mutex;
  std::atomic<uintptr_t> proxy_native_device = 0u;
  std::atomic<reshade::api::device*> proxy_reshade_device = nullptr;
  std::atomic<DWORD> proxy_device_creation_thread_id = 0u;
  // Borrowed immutable association; publication does not establish a lifetime lease.
  const D3D12BackendContext* d3d12_context = nullptr;
  const D3D12BackendProvider* backend_provider_owner = nullptr;
  D3D12BackendProvider backend_provider;
  ProxyControlState control_state;
  OutputConfiguration output_configuration;
  // Host identity only; reading it does not lease the swapchain.
  std::atomic<reshade::api::swapchain*> selected_host_swapchain = nullptr;
  std::atomic<bool> settings_dirty = false;
  std::atomic<bool> is_creating_proxy_swapchain = false;
  const SwapchainHandlerCallbacks* output_owner = nullptr;
  SwapchainHandlerCallbacks swapchain_handler_callbacks;
  const SwapchainHandlerCallbacks* output_override_owner = nullptr;
  SwapchainHandlerCallbacks swapchain_override_callbacks;
  cross_addon::vector<ProxyVoidCallback> before_create_callbacks;
  cross_addon::vector<ProxyD3D12DeviceCallback> d3d12_device_created_callbacks;
  cross_addon::vector<ProxyPresentCallback> before_present_callbacks;
  cross_addon::vector<ProxyVoidCallback> after_present_callbacks;
  cross_addon::vector<ProxyVoidCallback> before_reset_callbacks;
  cross_addon::vector<ProxyVoidCallback> before_destroy_callbacks;
  cross_addon::vector<ProxyVoidCallback> after_destroy_callbacks;
  cross_addon::vector<ProxyD3D12SwapChainCallback> d3d12_swapchain_create_finished_callbacks;
  std::atomic<std::uint32_t> device_proxy_features = 0u;
  std::atomic<bool> proxy_creation_operation_in_progress = false;
  cross_addon::vector<ProxySharedResourceCallback> shared_resource_callbacks;
  cross_addon::vector<ProxyReleaseSharedResourceCallback> release_shared_resource_callbacks;
};

static cross_addon::Shared<SharedData> shared;
static bool use_device_proxy = false;
static std::uint32_t device_proxy_features =
    DEVICE_PROXY_FEATURE_DEVICE | DEVICE_PROXY_FEATURE_OUTPUT;
static reshade::api::device_api proxy_device_target = reshade::api::device_api::d3d11;
static reshade::api::format target_format = reshade::api::format::unknown;
static reshade::api::color_space target_color_space = reshade::api::color_space::unknown;
static reshade::api::format target_intermediate_format = reshade::api::format::unknown;
[[deprecated("No-op: host/proxy dependencies use GPU fence waits")]]
static bool device_proxy_wait_idle_source = false;
[[deprecated("No-op: host/proxy dependencies use GPU fence waits")]]
static bool device_proxy_wait_idle_destination = false;
static reshade::api::resource last_device_proxy_shared_resource = {0u};

static thread_local bool is_creating_proxy_device = false;
static thread_local bool is_creating_proxy_swapchain = false;
static thread_local bool is_testing_proxy_present = false;

static IDXGISwapChain1* proxy_swap_chain = nullptr;
static SIZE proxy_source_size = {};
static reshade::api::color_space applied_proxy_color_space = reshade::api::color_space::unknown;
static ID3D11Device* proxy_device = nullptr;
static ID3D11DeviceContext* proxy_device_context = nullptr;
static ID3D12Device* proxy_device_12 = nullptr;
static ID3D12CommandQueue* proxy_command_queue_12 = nullptr;
static std::optional<const D3D12BackendContext> d3d12_context;
static reshade::api::device* proxy_device_reshade = nullptr;
static std::atomic<reshade::api::device*> proxied_device_reshade = nullptr;
static std::atomic_bool host_runtime_warning_logged = false;
static std::atomic<uint64_t> host_runtime_warning_back_buffer = 0u;
static std::atomic<reshade::api::swapchain*> proxy_swapchain_reshade = nullptr;
static reshade::api::resource proxy_device_resource = {0u};

static bool IsProxyNativeDevice(const reshade::api::device* device) {
  auto* const data = shared.data;
  if (data == nullptr || device == nullptr) return false;
  const auto native_device = data->proxy_native_device.load(std::memory_order_acquire);
  return native_device != 0u && device->get_native() == native_device;
}

inline bool IsCreatingProxyDevice() {
  if (is_creating_proxy_device) return true;
  auto* const data = shared.data;
  if (data == nullptr) return false;
  return data->proxy_device_creation_thread_id.load(std::memory_order_relaxed) == GetCurrentThreadId();
}

inline bool IsCreatingProxySwapchain() {
  if (is_creating_proxy_swapchain) return true;
  auto* const data = shared.data;
  return data != nullptr
         && data->is_creating_proxy_swapchain.load(std::memory_order_acquire);
}

inline bool IsProxyDevice(const reshade::api::device* device) {
  if (device == nullptr) return false;
  auto* const data = shared.data;
  if (data == nullptr) return false;
  return device == data->proxy_reshade_device.load(std::memory_order_acquire)
         || IsProxyNativeDevice(device);
}

struct ProxyResizeState {
  std::shared_mutex mutex;
  bool pending = false;
  bool check_buffer_count = false;
  uint32_t width = 0u;
  uint32_t height = 0u;
  uint32_t last_width = 0u;
  uint32_t last_height = 0u;
};
static ProxyResizeState proxy_resize;
static std::atomic<UINT> proxy_present_flags = DXGI_PRESENT_ALLOW_TEARING;
static constexpr GUID TRACKED_D3D12_QUEUE_GUID = {0xc47f07b5, 0x9299, 0x49b9, {0xb3, 0xb1, 0x2c, 0x8a, 0x11, 0x54, 0x67, 0x32}};
static std::atomic<reshade::api::command_queue*> proxy_composition_queue = nullptr;
static std::atomic_bool proxy_render_in_progress = false;
static std::atomic<bool> proxy_present_test_pending = true;
static std::atomic<uint32_t> proxy_invalid_call_streak = 0;

static bool device_proxy_creation_failed = false;
static const SwapchainHandlerCallbacks* local_swapchain_handler = nullptr;
static bool local_output_override = false;
static bool local_proxy_same_hwnd_non_flip_bootstrap = false;

using renodx::utils::opengl::GetOpenGLSharedTextureFormat;

// Caller submits work before signaling and serializes access to both timelines.
// Each device owns its signal stream; imports only enqueue GPU waits.
struct ProxyGPUFencePair {
  std::unique_ptr<gpu_fence::Fence> host;
  std::unique_ptr<gpu_fence::Fence> proxy;
  // Accepted completion of host writes into the shared transport resources.
  std::uint64_t host_value = gpu_fence::NO_SIGNAL;
  // Accepted completion of proxy reads before host overwrite or release.
  std::uint64_t proxy_value = gpu_fence::NO_SIGNAL;
  ProxyGPUFencePair(reshade::api::device* host_device, reshade::api::device* proxy_device)
      : host(std::make_unique<gpu_fence::Fence>(host_device)),
        proxy(std::make_unique<gpu_fence::Fence>(proxy_device)) {}

  bool WaitForProxy(reshade::api::command_queue* host_queue) const {
    assert(host != nullptr && proxy != nullptr);
    if (proxy_value == gpu_fence::NO_SIGNAL) return true;
    if (gpu_fence::QueueWait(host_queue, proxy.get(), proxy_value)) return true;
    reshade::log::message(reshade::log::level::error, "utils::device_proxy::ProxyGPUFencePair host GPU wait failed");
    assert(false && "Proxy host GPU wait failed");
    return false;
  }

  template <typename ProxyQueue>
  bool PublishHost(reshade::api::command_queue* host_queue, ProxyQueue* proxy_queue) {
    assert(host != nullptr && proxy != nullptr);
    const auto completion = gpu_fence::QueueSignal(host_queue, host.get());
    if (completion == gpu_fence::NO_SIGNAL) {
      reshade::log::message(reshade::log::level::error, "utils::device_proxy::ProxyGPUFencePair host GPU signal failed");
      assert(false && "Proxy host GPU signal failed");
      return false;
    }
    host_value = completion;
    if (gpu_fence::QueueWait(proxy_queue, host.get(), host_value)) return true;
    reshade::log::message(reshade::log::level::error, "utils::device_proxy::ProxyGPUFencePair proxy GPU wait failed");
    assert(false && "Proxy GPU wait failed");
    return false;
  }

  bool PublishHost(reshade::api::command_queue* host_queue, ID3D12CommandQueue* proxy_queue) {
    return PublishHost<ID3D12CommandQueue>(host_queue, proxy_queue);
  }

  template <typename ProxyQueue>
  bool PublishProxy(ProxyQueue* proxy_queue) {
    assert(proxy != nullptr);
    const auto completion = gpu_fence::QueueSignal(proxy_queue, proxy.get());
    if (completion == gpu_fence::NO_SIGNAL) {
      reshade::log::message(reshade::log::level::error, "utils::device_proxy::ProxyGPUFencePair proxy GPU signal failed");
      assert(false && "Proxy GPU signal failed");
      return false;
    }
    proxy_value = completion;
    return true;
  }

  bool PublishProxy(ID3D12CommandQueue* proxy_queue) {
    return PublishProxy<ID3D12CommandQueue>(proxy_queue);
  }
};
static std::unique_ptr<ProxyGPUFencePair> proxy_output_fences;
enum class ProxySharedResourceRecordState : uint8_t {
  CREATING,
  LIVE,
  RETIRING,
};
// Bits in ProxySharedResourceRecord::destroyed_endpoints for endpoints already
// destroyed by their owner and therefore not destroyed again by the record.
static constexpr uint8_t PROXY_SHARED_ENDPOINT_HOST = 0b01u;
static constexpr uint8_t PROXY_SHARED_ENDPOINT_PROXY = 0b10u;
// Records clear tracker associations against this map from their destructor.
struct ProxySharedResourceRecord;
static renodx::utils::data::ParallelFlatHashMap<
    uint64_t,
    std::shared_ptr<ProxySharedResourceRecord>,
    std::shared_mutex>
    proxy_shared_resources_by_clone;
static thread_local std::vector<std::shared_ptr<ProxySharedResourceRecord>>
    pending_proxy_shared_resource_retirements;
static thread_local bool draining_proxy_shared_resource_retirements = false;

template <typename Callback, cross_addon::vector<Callback> SharedData::* member, typename... Args>
static void DispatchCallbacks(Args... args) {
  if (shared.data == nullptr) return;
  // Shared::RegisterCallback rejects null callbacks.
  for (const auto callback : shared.data->*member) {
    callback(args...);
  }
}

inline void RegisterBeforeCreateCallback(ProxyVoidCallback callback) {
  shared.RegisterCallback(&SharedData::before_create_callbacks, callback);
}
inline void UnregisterBeforeCreateCallback(ProxyVoidCallback callback) {
  shared.UnregisterCallback(&SharedData::before_create_callbacks, callback);
}
inline void RegisterD3D12DeviceCreatedCallback(ProxyD3D12DeviceCallback callback) {
  shared.RegisterCallback(&SharedData::d3d12_device_created_callbacks, callback);
}
inline void UnregisterD3D12DeviceCreatedCallback(ProxyD3D12DeviceCallback callback) {
  shared.UnregisterCallback(&SharedData::d3d12_device_created_callbacks, callback);
}
// Register at module attachment, before backend creation. The provider's storage
// and code must remain loaded until the backend is destroyed and unregistered.
[[nodiscard]] inline bool RegisterD3D12BackendProvider(const D3D12BackendProvider* provider) {
  assert(provider != nullptr);
  const std::unique_lock lock(shared.data->backend_mutex);
  if (shared.data->backend_provider_owner != nullptr) {
    log::e("utils::device_proxy: a D3D12 backend provider is already registered");
    return false;
  }
  shared.data->backend_provider_owner = provider;
  shared.data->backend_provider = *provider;
  return true;
}

inline void UnregisterD3D12BackendProvider(const D3D12BackendProvider* provider) {
  const std::unique_lock lock(shared.data->backend_mutex);
  if (shared.data->backend_provider_owner == provider) {
    shared.data->backend_provider = {};
    shared.data->backend_provider_owner = nullptr;
  }
}
inline void RegisterD3D12SwapChainCreateFinishedCallback(ProxyD3D12SwapChainCallback callback) {
  shared.RegisterCallback(&SharedData::d3d12_swapchain_create_finished_callbacks, callback);
}
inline void UnregisterD3D12SwapChainCreateFinishedCallback(ProxyD3D12SwapChainCallback callback) {
  shared.UnregisterCallback(&SharedData::d3d12_swapchain_create_finished_callbacks, callback);
}
inline void RegisterBeforePresentCallback(ProxyPresentCallback callback) {
  shared.RegisterCallback(&SharedData::before_present_callbacks, callback);
}
inline void UnregisterBeforePresentCallback(ProxyPresentCallback callback) {
  shared.UnregisterCallback(&SharedData::before_present_callbacks, callback);
}
// Runs after a native proxy Present attempt, whether it succeeds or fails.
inline void RegisterAfterPresentCallback(ProxyVoidCallback callback) {
  shared.RegisterCallback(&SharedData::after_present_callbacks, callback);
}
inline void UnregisterAfterPresentCallback(ProxyVoidCallback callback) {
  shared.UnregisterCallback(&SharedData::after_present_callbacks, callback);
}
inline void RegisterBeforeResetCallback(ProxyVoidCallback callback) {
  shared.RegisterCallback(&SharedData::before_reset_callbacks, callback);
}
inline void UnregisterBeforeResetCallback(ProxyVoidCallback callback) {
  shared.UnregisterCallback(&SharedData::before_reset_callbacks, callback);
}
inline void RegisterBeforeDestroyCallback(ProxyVoidCallback callback) {
  shared.RegisterCallback(&SharedData::before_destroy_callbacks, callback);
}
inline void UnregisterBeforeDestroyCallback(ProxyVoidCallback callback) {
  shared.UnregisterCallback(&SharedData::before_destroy_callbacks, callback);
}
inline void RegisterAfterDestroyCallback(ProxyVoidCallback callback) {
  shared.RegisterCallback(&SharedData::after_destroy_callbacks, callback);
}
inline void UnregisterAfterDestroyCallback(ProxyVoidCallback callback) {
  shared.UnregisterCallback(&SharedData::after_destroy_callbacks, callback);
}
inline ProxyControlState CopyProxyControlState() {
  auto* const data = shared.data;
  if (data == nullptr) return {};
  const std::shared_lock lock(data->backend_mutex);
  return data->control_state;
}

inline bool IsProxyRuntimeAccessible() {
  const auto control = CopyProxyControlState();
  return control.use_device_proxy && !control.remove_device_proxy;
}

// Borrows the ReShade queue and selected native device/queue. The caller must
// serialize backend destruction; callback scope does not establish a lease.
template <typename Callback>
inline bool AccessD3D12Context(Callback&& callback) {
  auto* const data = shared.data;
  if (data == nullptr) return false;
  const D3D12BackendContext* context;
  {
    const std::shared_lock lock(data->backend_mutex);
    if (!data->control_state.use_device_proxy || data->control_state.remove_device_proxy) return false;
    context = data->d3d12_context;
  }
  if (context == nullptr) return false;
  callback(context->queue, context->outer_device, context->execution_queue);
  return true;
}

inline void RequestReset() {
  if (shared.data != nullptr) {
    shared.data->settings_dirty.store(true, std::memory_order_release);
  }
}

inline const SwapchainHandlerCallbacks& GetSelectedSwapchainHandler() {
  assert(shared.data != nullptr);
  if (shared.data->output_override_owner != nullptr) return shared.data->swapchain_override_callbacks;
  return shared.data->swapchain_handler_callbacks;
}

inline bool IsSelectedHostSwapchain(const reshade::api::swapchain* swapchain) {
  return swapchain != nullptr && shared.data != nullptr
         && shared.data->selected_host_swapchain.load(std::memory_order_acquire) == swapchain;
}

inline bool IsSwapchainHandlerSelected(const SwapchainHandlerCallbacks* handler) {
  if (shared.data == nullptr || handler == nullptr) return false;
  if (shared.data->output_override_owner != nullptr) return shared.data->output_override_owner == handler;
  return shared.data->output_owner == handler;
}

static void NotifySelectedBeforeReset() {
  const auto& handler = GetSelectedSwapchainHandler();
  if (handler.notify_before_reset != nullptr) {
    handler.notify_before_reset(handler.context);
  }
}

static void ReleaseOutputSources(reshade::api::swapchain* swapchain,
                                 reshade::api::command_queue* queue = nullptr) {
  if (const auto release = GetSelectedSwapchainHandler().release; release != nullptr) {
    release(queue, swapchain);
  }
}

static void DestroyProxySharedResourcePair(
    ProxySharedResourcePair* pair,
    uint8_t destroyed_endpoints = 0u) {
  auto released = std::exchange(*pair, ProxySharedResourcePair{});
#ifndef NDEBUG
  {
    std::stringstream s;
    s << "utils::device_proxy resource lifecycle: release-pair host=" << PRINT_PTR(released.host_shared_resource.handle);
    s << ", proxy=" << PRINT_PTR(released.proxy_shared_resource.handle);
    s << ", host_device=" << PRINT_PTR(reinterpret_cast<uintptr_t>(released.host_device));
    s << ", proxy_device=" << PRINT_PTR(reinterpret_cast<uintptr_t>(released.proxy_device));
    reshade::log::message(reshade::log::level::debug, s.str().c_str());
  }
#endif
  if (last_device_proxy_shared_resource.handle
      == released.proxy_shared_resource.handle) {
    last_device_proxy_shared_resource = {0u};
  }
  if (!renodx::utils::bitwise::HasFlag(destroyed_endpoints, PROXY_SHARED_ENDPOINT_HOST)
      && released.host_shared_resource.handle != 0u
      && released.host_device != nullptr) {
    renodx::utils::resource::OnDestroyResource(released.host_device, released.host_shared_resource);
    released.host_device->destroy_resource(released.host_shared_resource);
  }
  if (!renodx::utils::bitwise::HasFlag(destroyed_endpoints, PROXY_SHARED_ENDPOINT_PROXY)
      && released.proxy_shared_resource.handle != 0u
      && released.proxy_device != nullptr) {
    renodx::utils::resource::OnDestroyResource(released.proxy_device, released.proxy_shared_resource);
    released.proxy_device->destroy_resource(released.proxy_shared_resource);
  }
}

static void ClearProxySharedResourceAssociation(
    reshade::api::resource resource,
    uint64_t source_handle,
    std::weak_ptr<ProxySharedResourceRecord>* association) {
  if (resource.handle == 0u) return;
  renodx::utils::resource::UpdateResourceInfo(resource, [&](auto* info) {
    if (info->proxy_shared_resource_owner != &proxy_shared_resources_by_clone
        || info->proxy_shared_resource_source != source_handle
        || info->proxy_shared_resource_record != association) return;
    info->proxy_shared_resource_owner = nullptr;
    info->proxy_shared_resource_source = 0u;
    info->proxy_shared_resource_record = nullptr;
  });
}

struct ProxySharedResourceRecord {
  std::shared_mutex mutex;
  ProxySharedResourcePair pair;
  uint64_t source_handle = 0u;
  ProxySharedResourceRecordState state = ProxySharedResourceRecordState::CREATING;
  uint8_t destroyed_endpoints = 0u;
  std::weak_ptr<ProxySharedResourceRecord> self;

  ~ProxySharedResourceRecord() {
    ClearProxySharedResourceAssociation({source_handle}, source_handle, &self);
    ClearProxySharedResourceAssociation(pair.host_shared_resource, source_handle, &self);
    ClearProxySharedResourceAssociation(pair.proxy_shared_resource, source_handle, &self);
    DestroyProxySharedResourcePair(&pair, destroyed_endpoints);
  }
};
static void DestroyProxySharedResourceForSource(
    uint64_t source_handle,
    const std::shared_ptr<ProxySharedResourceRecord>& expected_record = nullptr) {
  if (source_handle == 0u) return;

  std::shared_ptr<ProxySharedResourceRecord> released_record;
  if (!proxy_shared_resources_by_clone.erase_if(source_handle, [&](const auto& entry) {
        const auto& [source, record] = entry;
        if (expected_record != nullptr && record != expected_record) {
          return false;
        }
        released_record = record;
        return true;
      })) {
    return;
  }
  {
    const std::unique_lock lock(released_record->mutex);
    released_record->state = ProxySharedResourceRecordState::RETIRING;
  }
  ClearProxySharedResourceAssociation(
      {source_handle}, source_handle, &released_record->self);
}


static void OnReleaseProxySharedResource(reshade::api::resource source) {
  if (!shared.IsEventHandler()) return;
  if (source.handle != 0u) {
    DestroyProxySharedResourceForSource(source.handle);
    return;
  }
  std::vector<uint64_t> source_handles;
  proxy_shared_resources_by_clone.for_each([&](const auto& entry) {
    const auto& [source_handle, record] = entry;
    source_handles.push_back(source_handle);
  });
  for (const auto source_handle : source_handles) {
    DestroyProxySharedResourceForSource(source_handle);
  }
}

inline void ReleaseProxySharedResources() {
  DispatchCallbacks<ProxyReleaseSharedResourceCallback, &SharedData::release_shared_resource_callbacks>(reshade::api::resource{0u});
}

static void OnDestroyTrackedResourceInfo(renodx::utils::resource::ResourceInfo* info) {
  if (info == nullptr) return;
  if (info->proxy_shared_resource_owner != &proxy_shared_resources_by_clone
      || info->proxy_shared_resource_source == 0u
      || info->proxy_shared_resource_record == nullptr) return;
  auto record = static_cast<std::weak_ptr<ProxySharedResourceRecord>*>(
                    info->proxy_shared_resource_record)
                    ->lock();
  if (record == nullptr) return;
  const std::unique_lock lock(record->mutex);
  uint8_t destroyed_endpoint = 0u;
  if (info->resource.handle != record->source_handle) {
    if (info->resource.handle == record->pair.host_shared_resource.handle) {
      renodx::utils::bitwise::SetFlag(&destroyed_endpoint, PROXY_SHARED_ENDPOINT_HOST);
    }
    if (info->resource.handle == record->pair.proxy_shared_resource.handle) {
      renodx::utils::bitwise::SetFlag(&destroyed_endpoint, PROXY_SHARED_ENDPOINT_PROXY);
    }
  }
  renodx::utils::bitwise::SetFlag(&record->destroyed_endpoints, destroyed_endpoint);
  record->state = ProxySharedResourceRecordState::RETIRING;
  pending_proxy_shared_resource_retirements.push_back(std::move(record));
}

static void OnAfterDestroyTrackedResourceInfo() {
  if (draining_proxy_shared_resource_retirements) return;
  draining_proxy_shared_resource_retirements = true;
  for (size_t index = 0u; index < pending_proxy_shared_resource_retirements.size(); ++index) {
    auto retirement = std::move(pending_proxy_shared_resource_retirements[index]);
    DestroyProxySharedResourceForSource(retirement->source_handle, retirement);
  }
  pending_proxy_shared_resource_retirements.clear();
  draining_proxy_shared_resource_retirements = false;
}

static void DestroyProxyDeviceResources(reshade::api::device* device) {
  if (device == nullptr || device == proxied_device_reshade
      || device == proxy_device_reshade) {
    proxy_output_fences.reset();
  }
  ReleaseProxySharedResources();
  last_device_proxy_shared_resource = {0u};
  if (device == nullptr) return;
  if (proxy_device_resource.handle != 0u) {
    renodx::utils::resource::OnDestroyResource(device, proxy_device_resource);
    device->destroy_resource(proxy_device_resource);
    proxy_device_resource = {0u};
  }
}

static void SetProxyEnabled(bool enabled) {
  use_device_proxy = enabled;
  if (enabled) {
    device_proxy_creation_failed = false;
    if (shared.data != nullptr) {
      shared.data->device_proxy_features.fetch_or(
          device_proxy_features,
          std::memory_order_release);
    }
  }
  if (shared.data == nullptr) return;
  const std::unique_lock lock(shared.data->backend_mutex);
  if (shared.data->control_state.use_device_proxy == enabled) return;
  shared.data->control_state.use_device_proxy = enabled;
  shared.data->settings_dirty = true;
}

static void SetProxyDeviceTarget(reshade::api::device_api target) {
  proxy_device_target = target;
  if (shared.data == nullptr) return;
  const std::unique_lock lock(shared.data->backend_mutex);
  if (shared.data->output_configuration.proxy_device_target == target) return;
  shared.data->output_configuration.proxy_device_target = target;
  shared.data->settings_dirty = true;
}

static bool UseProxyRequested() {
  return use_device_proxy || CopyProxyControlState().use_device_proxy;
}

// Present-driven removal applies only to output proxies. The host device's
// destruction or module detach owns teardown of a device-only backend.
static void SetProxyRemovePending(bool pending) {
  if (shared.data == nullptr) return;
  if (pending && !renodx::utils::bitwise::HasFlag(
                     shared.data->device_proxy_features.load(std::memory_order_acquire),
                     static_cast<uint32_t>(DEVICE_PROXY_FEATURE_OUTPUT))) {
    log::e("utils::device_proxy: runtime removal requires an output proxy");
    return;
  }
  const std::unique_lock lock(shared.data->backend_mutex);
  if (shared.data->control_state.remove_device_proxy == pending) return;
  shared.data->control_state.remove_device_proxy = pending;
  shared.data->settings_dirty = true;
}

// Stop creation after a required operation fails. Only an output proxy has
// present-driven teardown; device-only cleanup stays with the backend owner.
static void DisableProxyCreation() {
  device_proxy_creation_failed = true;
  SetProxyEnabled(false);
  if (shared.data != nullptr && renodx::utils::bitwise::HasFlag(
                                    shared.data->device_proxy_features.load(std::memory_order_acquire),
                                    static_cast<uint32_t>(DEVICE_PROXY_FEATURE_OUTPUT))) {
    SetProxyRemovePending(true);
  }
}

static void SetTargetFormat(reshade::api::format format) {
  target_format = format;
  if (shared.data == nullptr) return;
  const std::unique_lock lock(shared.data->backend_mutex);
  if (shared.data->output_configuration.target_format == format) return;
  shared.data->output_configuration.target_format = format;
  shared.data->settings_dirty = true;
}

static void SetTargetColorSpace(reshade::api::color_space color_space) {
  target_color_space = color_space;
  if (shared.data == nullptr) return;
  const std::unique_lock lock(shared.data->backend_mutex);
  if (shared.data->output_configuration.target_color_space == color_space) return;
  shared.data->output_configuration.target_color_space = color_space;
}

static bool ApplyProxyColorSpace(reshade::api::color_space color_space) {
  DXGI_COLOR_SPACE_TYPE dxgi_color_space = DXGI_COLOR_SPACE_CUSTOM;
  switch (color_space) {
    case reshade::api::color_space::extended_srgb_linear:
      dxgi_color_space = DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709;
      break;
    case reshade::api::color_space::hdr10_st2084:
      dxgi_color_space = DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020;
      break;
    case reshade::api::color_space::srgb_nonlinear:
      dxgi_color_space = DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709;
      break;
    default:
      log::e("utils::device_proxy::ApplyProxyColorSpace(unsupported color space=", color_space, ")");
      assert(false && "Unsupported proxy output color space");
      return false;
  }
  IDXGISwapChain3* swapchain3 = nullptr;
  HRESULT hr = proxy_swap_chain->QueryInterface(IID_PPV_ARGS(&swapchain3));
  if (SUCCEEDED(hr)) {
    hr = swapchain3->SetColorSpace1(dxgi_color_space);
    swapchain3->Release();
  }
  if (FAILED(hr)) {
    log::e("utils::device_proxy::ApplyProxyColorSpace(failed: hr=",
           log::AsHex(static_cast<uint32_t>(hr)), ", color_space=", color_space, ")");
    assert(false && "Required proxy output color-space application failed");
    return false;
  }
  applied_proxy_color_space = color_space;
  return true;
}

static void SetIntermediateFormat(reshade::api::format format) {
  target_intermediate_format = format;
  if (shared.data == nullptr) return;
  const std::unique_lock lock(shared.data->backend_mutex);
  if (shared.data->output_configuration.target_intermediate_format == format) return;
  shared.data->output_configuration.target_intermediate_format = format;
  shared.data->settings_dirty = true;
}

// Handler identity/storage and callback code must survive until withdrawal.
// Serialize registration/withdrawal with presentation, including callback work.
[[nodiscard]] inline bool RegisterSwapchainHandler(const SwapchainHandlerCallbacks* handler, bool override_output = false) {
  assert(handler != nullptr);
  if (shared.data != nullptr) {
    auto* data = shared.data;
    auto*& owner = (override_output ? data->output_override_owner : data->output_owner);
    if (owner != nullptr && owner != handler) {
      log::e("utils::device_proxy: swapchain handler already registered (override=", override_output, ")");
      return false;
    }
    if (override_output || data->output_override_owner == nullptr) {
      NotifySelectedBeforeReset();
      ReleaseOutputSources(nullptr);
      RequestReset();
    }
    if (override_output) {
      data->swapchain_override_callbacks = *handler;
    } else {
      data->swapchain_handler_callbacks = *handler;
    }
    owner = handler;
  }
  local_swapchain_handler = handler;
  local_output_override = override_output;
  return true;
}

inline void UnregisterSwapchainHandler(const SwapchainHandlerCallbacks* handler) {
  if (shared.data != nullptr && handler != nullptr) {
    auto* data = shared.data;
    if (IsSwapchainHandlerSelected(handler)) {
      NotifySelectedBeforeReset();
      ReleaseOutputSources(nullptr);
      RequestReset();
    }
    if (data->output_override_owner == handler) {
      data->swapchain_override_callbacks = {};
      data->output_override_owner = nullptr;
    }
    if (data->output_owner == handler) {
      data->swapchain_handler_callbacks = {};
      data->output_owner = nullptr;
    }
  }
  if (local_swapchain_handler == handler) {
    local_swapchain_handler = nullptr;
    local_output_override = false;
  }
}

static void SetSameHwndNonFlipBootstrap(bool enabled) {
  const bool changed = local_proxy_same_hwnd_non_flip_bootstrap != enabled;
  local_proxy_same_hwnd_non_flip_bootstrap = enabled;
  if (shared.data != nullptr) {
    const std::unique_lock lock(shared.data->backend_mutex);
    shared.data->output_configuration.proxy_same_hwnd_non_flip_bootstrap = enabled;
    if (changed) {
      shared.data->settings_dirty = true;
    }
  }
}

struct PresentRecording {
  custom_command_list::CustomCommandList<reshade::api::device_api::d3d11> commands11;
  custom_command_list::CustomCommandList<reshade::api::device_api::d3d12> commands12;
  std::unique_ptr<gpu_fence::Fence> fence;
  uint64_t retirement_value = 0;
  reshade::api::command_queue* queue = nullptr;
  reshade::api::resource composition_back_buffer = {0u};
  std::vector<IUnknown*> resources;
  std::array<IUnknown*, 2> pass_resources = {};
  bool copy_compatible = false;

  [[nodiscard]] bool WaitForCompletion() const {
    if (fence == nullptr || retirement_value == gpu_fence::NO_SIGNAL) return true;
    queue->flush_immediate_command_list();
    return fence->WaitForCompletion(retirement_value);
  }

  // Retire GPU use before releasing the recorded lists and resources.
  ~PresentRecording() {
    if (!WaitForCompletion()) {
      log::e("utils::device_proxy: present recording completion wait failed; GPU retirement was not established");
      std::terminate();
    }
    for (auto* resource : pass_resources) {
      if (resource != nullptr) {
        resource->Release();
      }
    }
    for (auto* resource : resources) {
      resource->Release();
    }
  }
};
static data::ParallelNodeHashMap<reshade::api::device*, std::vector<std::unique_ptr<PresentRecording>>, std::shared_mutex> present_recordings;

static void DestroyPresentRecordings(reshade::api::device* device) {
  std::vector<std::unique_ptr<PresentRecording>> recordings;
  present_recordings.erase_if(device, [&](auto& entry) {
    auto& [recording_device, owned_recordings] = entry;
    recordings = std::move(owned_recordings);
    return true;
  });
}

static void DestroyProxyBackend() {
  host_runtime_warning_back_buffer.store(0u, std::memory_order_release);
  NotifySelectedBeforeReset();
  DispatchCallbacks<ProxyVoidCallback, &SharedData::before_destroy_callbacks>();
  if (auto* host_device = proxied_device_reshade.load(std::memory_order_acquire)) {
    DestroyPresentRecordings(host_device);
  }
  if (proxy_device_reshade != nullptr) {
    DestroyPresentRecordings(proxy_device_reshade);
  }
  DestroyProxyDeviceResources(proxy_device_reshade);

  // Native Release can reenter destruction callbacks. Unpublish first, without
  // holding a state lock across either callbacks or COM calls.
  proxy_composition_queue.store(nullptr, std::memory_order_release);
  proxy_device_reshade = nullptr;
  proxy_swapchain_reshade.store(nullptr, std::memory_order_release);
  if (shared.data != nullptr) {
    const std::unique_lock lock(shared.data->backend_mutex);
    shared.data->d3d12_context = nullptr;
    shared.data->proxy_reshade_device = nullptr;
    shared.data->proxy_native_device = 0u;
  }
  d3d12_context.reset();
  if (auto* swapchain = std::exchange(proxy_swap_chain, nullptr)) {
    swapchain->Release();
  }
  if (auto* context = std::exchange(proxy_device_context, nullptr)) {
    context->Release();
  }
  if (auto* queue = std::exchange(proxy_command_queue_12, nullptr)) {
    queue->Release();
  }
  if (auto* device = std::exchange(proxy_device, nullptr)) {
    device->Release();
  }
  if (auto* device = std::exchange(proxy_device_12, nullptr)) {
    device->Release();
  }
  proxy_render_in_progress.store(false, std::memory_order_release);
  DispatchCallbacks<ProxyVoidCallback, &SharedData::after_destroy_callbacks>();
}

// Flip-model swapchains require at least two buffers; otherwise match the host.
// A host count of zero means the count is unknown.
static uint32_t GetProxyBufferCount(uint32_t host_back_buffer_count) {
  return (std::max)(2u, host_back_buffer_count);
}

static IUnknown* GetDeviceProxy(const reshade::api::resource_desc& host_resource_desc, HWND hwnd,
                               uint32_t host_back_buffer_count, const OutputConfiguration* frame_configuration) {
  struct ProxyCreationOperationGuard {
    std::atomic<bool>* state;
    bool acquired;

    explicit ProxyCreationOperationGuard(std::atomic<bool>* value)
        : state(value), acquired(!state->exchange(true, std::memory_order_acq_rel)) {}

    ~ProxyCreationOperationGuard() {
      if (acquired) {
        state->store(false, std::memory_order_release);
      }
    }

    explicit operator bool() const { return acquired; }
  };
  if (device_proxy_creation_failed) return nullptr;
  auto* const data = shared.data;
  if (data == nullptr) return nullptr;
  if (!shared.IsEventHandler()) {
    reshade::log::message(
        reshade::log::level::error,
        "utils::device_proxy::GetDeviceProxy(creation requested outside the shared event handler)");
    return nullptr;
  }
  const std::uint32_t features = data->device_proxy_features.load(
      std::memory_order_acquire);
  if (!renodx::utils::bitwise::HasFlag(
          features,
          static_cast<std::uint32_t>(DEVICE_PROXY_FEATURE_DEVICE))) {
    return nullptr;
  }
  const bool has_output = renodx::utils::bitwise::HasFlag(
      features,
      static_cast<std::uint32_t>(DEVICE_PROXY_FEATURE_OUTPUT));
  OutputConfiguration output_configuration;
  if (frame_configuration != nullptr) {
    output_configuration = *frame_configuration;
  } else {
    const std::shared_lock lock(data->backend_mutex);
    output_configuration = data->output_configuration;
  }
  const reshade::api::device_api current_target = output_configuration.proxy_device_target;
  if (proxy_device_reshade != nullptr && proxy_device_reshade->get_api() != current_target) {
    DestroyProxyBackend();
  }
  std::optional<ProxyCreationOperationGuard> creation_operation;
  HWND output_window = nullptr;
  if (has_output) {
    output_window = (hwnd != nullptr ? hwnd : GetDesktopWindow());
    if (proxy_swap_chain != nullptr) {
      return current_target == reshade::api::device_api::d3d12
                 ? static_cast<IUnknown*>(proxy_device_12)
                 : static_cast<IUnknown*>(proxy_device);
    }
  }
  if (current_target == reshade::api::device_api::d3d12
      && proxy_device_12 == nullptr) {
    creation_operation.emplace(&data->proxy_creation_operation_in_progress);
    if (!creation_operation.value()) return nullptr;
    DispatchCallbacks<ProxyVoidCallback, &SharedData::before_create_callbacks>();
  }
  if (!renodx::utils::directx::Initialize()) {
    reshade::log::message(
        reshade::log::level::error,
        "utils::device_proxy::GetDeviceProxy(failed to initialize DirectX entry points)");
    DisableProxyCreation();
    return nullptr;
  }

  if (current_target == reshade::api::device_api::d3d11 && proxy_device == nullptr) {
    assert(is_creating_proxy_device == false);
    assert(proxy_device_reshade == nullptr);
    is_creating_proxy_device = true;
    data->proxy_device_creation_thread_id.store(GetCurrentThreadId(), std::memory_order_relaxed);
    const HRESULT create_device_hr = renodx::utils::directx::pD3D11CreateDevice(
        // Proxy composition records deferred contexts, which prohibit SINGLETHREADED.
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &proxy_device, nullptr, &proxy_device_context);
    is_creating_proxy_device = false;
    data->proxy_device_creation_thread_id.store(0u, std::memory_order_relaxed);
    if (FAILED(create_device_hr)) {
      renodx::utils::log::e("utils::device_proxy::GetDeviceProxy(D3D11CreateDevice failed: hr=",
                            log::AsHex(static_cast<uint32_t>(create_device_hr)), ")");
      assert(false && "Required D3D11 proxy device creation failed");
      proxy_device = nullptr;
      proxy_device_context = nullptr;
      DisableProxyCreation();
      return nullptr;
    }
    if (proxy_device_reshade == nullptr) {
      reshade::log::message(reshade::log::level::error, "utils::device_proxy::GetDeviceProxy(D3D11CreateDevice succeeded but Reshade device is null)");
      // Reshade is not hooked to DX11
      assert(proxy_device_reshade != nullptr);
      if (proxy_device_context != nullptr) {
        proxy_device_context->Release();
        proxy_device_context = nullptr;
      }
      if (proxy_device != nullptr) {
        proxy_device->Release();
        proxy_device = nullptr;
      }
      DisableProxyCreation();
      return nullptr;
    }
  } else if (current_target == reshade::api::device_api::d3d11 && proxy_device_context == nullptr) {
    proxy_device->GetImmediateContext(&proxy_device_context);
  }

  if (current_target == reshade::api::device_api::d3d12 && proxy_device_12 == nullptr) {
    IDXGIAdapter* preferred_adapter = nullptr;
    auto* const host_device = proxied_device_reshade.load(std::memory_order_acquire);
    if (host_device != nullptr
        && host_device->get_api()
               == reshade::api::device_api::d3d11) {
      IDXGIDevice* host_dxgi_device = nullptr;
      auto* host_d3d11_device = reinterpret_cast<ID3D11Device*>(
          static_cast<uintptr_t>(host_device->get_native()));
      HRESULT adapter_hr = E_POINTER;
      if (host_d3d11_device != nullptr) {
        adapter_hr = host_d3d11_device->QueryInterface(IID_PPV_ARGS(&host_dxgi_device));
      }
      if (SUCCEEDED(adapter_hr)) {
        adapter_hr = host_dxgi_device->GetAdapter(&preferred_adapter);
        host_dxgi_device->Release();
        if (FAILED(adapter_hr) && preferred_adapter != nullptr) {
          preferred_adapter->Release();
          preferred_adapter = nullptr;
        }
      }
    } else if (host_device != nullptr
               && host_device->get_api()
                      == reshade::api::device_api::d3d9) {
      // D3D9 does not expose an IDXGI adapter. Map its creation adapter to
      // DXGI so the independent D3D12 proxy is created on the same GPU for
      // legacy shared-resource transport. This does not create D3D9On12 or
      // replace the native D3D9 device.
      auto* host_d3d9_device = reinterpret_cast<IDirect3DDevice9*>(
          static_cast<uintptr_t>(
              host_device->get_native()));
      D3DDEVICE_CREATION_PARAMETERS creation_parameters = {};
      IDirect3D9* host_d3d9 = nullptr;
      if (host_d3d9_device != nullptr
          && SUCCEEDED(host_d3d9_device->GetCreationParameters(
              &creation_parameters))
          && SUCCEEDED(host_d3d9_device->GetDirect3D(&host_d3d9))) {
        HMONITOR host_monitor = host_d3d9->GetAdapterMonitor(
            creation_parameters.AdapterOrdinal);
        D3DADAPTER_IDENTIFIER9 host_identifier = {};
        const bool host_identifier_available = SUCCEEDED(
            host_d3d9->GetAdapterIdentifier(
                creation_parameters.AdapterOrdinal,
                0u,
                &host_identifier));
        IDXGIFactory1* adapter_factory = nullptr;
        IDXGIAdapter1* identity_match = nullptr;
        if (SUCCEEDED(renodx::utils::directx::pCreateDXGIFactory1(
                IID_PPV_ARGS(&adapter_factory)))) {
          for (UINT adapter_index = 0u;; ++adapter_index) {
            IDXGIAdapter1* candidate = nullptr;
            const HRESULT enum_adapter_result = adapter_factory->EnumAdapters1(
                adapter_index,
                &candidate);
            if (enum_adapter_result == DXGI_ERROR_NOT_FOUND) {
              break;
            }
            if (FAILED(enum_adapter_result) || candidate == nullptr) {
              if (candidate != nullptr) {
                candidate->Release();
              }
              break;
            }
            DXGI_ADAPTER_DESC1 candidate_desc = {};
            candidate->GetDesc1(&candidate_desc);
            bool monitor_match = false;
            for (UINT output_index = 0u;; ++output_index) {
              IDXGIOutput* output = nullptr;
              const HRESULT enum_output_result = candidate->EnumOutputs(
                  output_index,
                  &output);
              if (enum_output_result == DXGI_ERROR_NOT_FOUND) {
                break;
              }
              if (FAILED(enum_output_result) || output == nullptr) {
                if (output != nullptr) {
                  output->Release();
                }
                break;
              }
              DXGI_OUTPUT_DESC output_desc = {};
              monitor_match = SUCCEEDED(output->GetDesc(&output_desc))
                              && output_desc.Monitor == host_monitor
                              && (!host_identifier_available
                                  || (candidate_desc.VendorId
                                          == host_identifier.VendorId
                                      && candidate_desc.DeviceId
                                             == host_identifier.DeviceId));
              output->Release();
              if (monitor_match) break;
            }
            if (monitor_match) {
              preferred_adapter = candidate;
              break;
            }
            if (identity_match == nullptr
                && host_identifier_available
                && candidate_desc.VendorId == host_identifier.VendorId
                && candidate_desc.DeviceId == host_identifier.DeviceId) {
              identity_match = candidate;
              identity_match->AddRef();
            }
            candidate->Release();
          }
          adapter_factory->Release();
        }
        // An output/monitor match is preferred. Hardware identity is the
        // fallback when DXGI does not expose a matching output.
        if (preferred_adapter == nullptr && identity_match != nullptr) {
          preferred_adapter = identity_match;
          identity_match = nullptr;
        }
        if (identity_match != nullptr) {
          identity_match->Release();
        }
        host_d3d9->Release();
      }
    }
    const bool requires_host_adapter =
        host_device != nullptr
        && (host_device->get_api() == reshade::api::device_api::d3d9
            || host_device->get_api() == reshade::api::device_api::d3d11);
    // Do not fall back to D3D12CreateDevice(nullptr) for D3D9/D3D11 hosts: the
    // default adapter may be a different GPU, and this bridge's shared resources
    // and fences are not created for cross-adapter use.
    if (requires_host_adapter && preferred_adapter == nullptr) {
      reshade::log::message(
          reshade::log::level::error,
          "utils::device_proxy::GetDeviceProxy(could not resolve the host DXGI adapter)");
      DisableProxyCreation();
      return nullptr;
    }
    assert(is_creating_proxy_device == false);
    assert(proxy_device_reshade == nullptr);
    is_creating_proxy_device = true;
    data->proxy_device_creation_thread_id.store(GetCurrentThreadId(), std::memory_order_relaxed);
    HRESULT create_device_hr;
    if (data->backend_provider.create_device != nullptr) {
      create_device_hr = data->backend_provider.create_device(
          preferred_adapter, D3D_FEATURE_LEVEL_11_0, &proxy_device_12);
    } else {
      create_device_hr = renodx::utils::directx::pD3D12CreateDevice(
          preferred_adapter, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&proxy_device_12));
    }
    if (preferred_adapter != nullptr) {
      preferred_adapter->Release();
    }
    is_creating_proxy_device = false;
    data->proxy_device_creation_thread_id.store(0u, std::memory_order_relaxed);
    if (FAILED(create_device_hr) || proxy_device_12 == nullptr) {
      std::stringstream s;
      s << "utils::device_proxy::GetDeviceProxy(D3D12CreateDevice failed: hr=0x";
      s << std::hex << static_cast<std::uint32_t>(create_device_hr);
      s << std::dec << ")";
      reshade::log::message(reshade::log::level::error, s.str().c_str());
      if (proxy_device_12 != nullptr) {
        proxy_device_12->Release();
        proxy_device_12 = nullptr;
      }
      DisableProxyCreation();
      return nullptr;
    }
    if (proxy_device_reshade == nullptr) {
      reshade::log::message(reshade::log::level::error, "utils::device_proxy::GetDeviceProxy(D3D12CreateDevice succeeded but ReShade device is null)");
      proxy_device_12->Release();
      proxy_device_12 = nullptr;
      DisableProxyCreation();
      return nullptr;
    }

    DispatchCallbacks<ProxyD3D12DeviceCallback, &SharedData::d3d12_device_created_callbacks>(
        proxy_device_reshade, proxy_device_12);
    const D3D12_COMMAND_QUEUE_DESC queue_desc = {
        .Type = D3D12_COMMAND_LIST_TYPE_DIRECT,
        .Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL,
        .Flags = D3D12_COMMAND_QUEUE_FLAG_NONE,
        .NodeMask = 0u,
    };
    HRESULT queue_hr;
    if (data->backend_provider.create_queue != nullptr) {
      queue_hr = data->backend_provider.create_queue(
          proxy_device_reshade, proxy_device_12, queue_desc, &proxy_command_queue_12);
    } else {
      queue_hr = proxy_device_12->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&proxy_command_queue_12));
    }
    // ReShade and Streamline forward COM private data to the wrapped queue.
    // This resolves a tracked queue association, not the wrapper order.
    reshade::api::command_queue* queue = nullptr;
    if (SUCCEEDED(queue_hr) && proxy_command_queue_12 != nullptr) {
      UINT size = sizeof(queue);
      const auto association_hr = proxy_command_queue_12->GetPrivateData(TRACKED_D3D12_QUEUE_GUID, &size, &queue);
      if (FAILED(association_hr) || size != sizeof(queue) || queue == nullptr
          || queue->get_device() != proxy_device_reshade) {
        log::e("utils::device_proxy: returned D3D12 queue has no matching ReShade association (hr=",
               log::AsHex(static_cast<uint32_t>(association_hr)), ")");
        queue = nullptr;
      }
    }
    if (FAILED(queue_hr) || proxy_command_queue_12 == nullptr || queue == nullptr) {
      log::e("utils::device_proxy::GetDeviceProxy(CreateCommandQueue failed: hr=",
             log::AsHex(static_cast<uint32_t>(queue_hr)), ")");
      assert(false && "Required D3D12 proxy queue creation must publish its tracked application queue");
      if (proxy_command_queue_12 != nullptr) {
        proxy_command_queue_12->Release();
        proxy_command_queue_12 = nullptr;
      }
      proxy_device_12->Release();
      proxy_device_12 = nullptr;
      DisableProxyCreation();
      return nullptr;
    }
    auto* const inner_device = reinterpret_cast<ID3D12Device*>(
        static_cast<uintptr_t>(proxy_device_reshade->get_native()));
    assert(inner_device != nullptr && "ReShade proxy device must expose its native device");
    d3d12_context.emplace(D3D12BackendContext{
        .queue = queue,
        .outer_device = proxy_device_12,
        .execution_queue = proxy_command_queue_12,
    });
    {
      const std::unique_lock lock(data->backend_mutex);
      data->proxy_native_device = reinterpret_cast<uintptr_t>(inner_device);
      data->d3d12_context = &d3d12_context.value();
    }
    proxy_composition_queue.store(queue, std::memory_order_release);
  }

  if (!has_output) {
    static bool logged_device_only_proxy = false;
    if (!logged_device_only_proxy) {
      logged_device_only_proxy = true;
      reshade::log::message(
          reshade::log::level::info,
          "utils::device_proxy created device-only proxy without output presentation");
    }
    return current_target == reshade::api::device_api::d3d12
               ? static_cast<IUnknown*>(proxy_device_12)
               : static_cast<IUnknown*>(proxy_device);
  }

  DXGI_FORMAT swapchain_format = DXGI_FORMAT_UNKNOWN;
  const reshade::api::format current_target_format = output_configuration.target_format;
  switch (current_target_format) {
    case reshade::api::format::r16g16b16a16_float:
      swapchain_format = DXGI_FORMAT_R16G16B16A16_FLOAT;
      break;
    case reshade::api::format::r10g10b10a2_unorm:
      swapchain_format = DXGI_FORMAT_R10G10B10A2_UNORM;
      break;
    case reshade::api::format::r8g8b8a8_unorm:
      swapchain_format = DXGI_FORMAT_R8G8B8A8_UNORM;
      break;
    default:
      break;
  }
  if (swapchain_format == DXGI_FORMAT_UNKNOWN) {
    std::stringstream s;
    s << "utils::device_proxy::GetDeviceProxy(unsupported proxy output format: format=";
    s << current_target_format << ")";
    reshade::log::message(reshade::log::level::error, s.str().c_str());
    assert(false && "Unsupported proxy output format");
    DisableProxyCreation();
    return nullptr;
  }
  const DXGI_SWAP_CHAIN_FULLSCREEN_DESC fullscreen_desc = {.Windowed = TRUE};
  DXGI_SWAP_CHAIN_DESC1 sc_desc = {
      .Width = host_resource_desc.texture.width,
      .Height = host_resource_desc.texture.height,
      .Format = swapchain_format,
      .SampleDesc = {.Count = 1u},
      .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT,
      .BufferCount = GetProxyBufferCount(host_back_buffer_count),
      .Scaling = DXGI_SCALING_STRETCH,
      .SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD,
      .AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED,
  };

  IDXGIFactory2* dxgi_factory = nullptr;

  {
    RECT client_rect = {};
    if (output_window == nullptr || IsWindow(output_window) == FALSE || GetClientRect(output_window, &client_rect) == 0) {
      std::stringstream s;
      s << "utils::device_proxy::GetDeviceProxy(abort: invalid hwnd, hwnd=";
      s << PRINT_PTR(reinterpret_cast<uintptr_t>(output_window));
      s << ")";
      reshade::log::message(reshade::log::level::warning, s.str().c_str());
      return nullptr;
    }
    const auto client_width = client_rect.right - client_rect.left;
    const auto client_height = client_rect.bottom - client_rect.top;
    if (client_width <= 0 || client_height <= 0) {
      std::stringstream s;
      s << "utils::device_proxy::GetDeviceProxy(abort: zero client size, hwnd=";
      s << PRINT_PTR(reinterpret_cast<uintptr_t>(output_window));
      s << ", rect=" << client_rect.left << "," << client_rect.top;
      s << " " << client_width << "x" << client_height;
      s << ")";
      reshade::log::message(reshade::log::level::warning, s.str().c_str());
      return nullptr;
    }
  }

  HRESULT factory_hr;
  if (current_target == reshade::api::device_api::d3d12
      && data->backend_provider.create_factory != nullptr) {
    factory_hr = data->backend_provider.create_factory(&dxgi_factory);
  } else {
    factory_hr = renodx::utils::directx::pCreateDXGIFactory1(IID_PPV_ARGS(&dxgi_factory));
  }
  const std::unique_ptr<IDXGIFactory2, void (*)(IDXGIFactory2*)> dxgi_factory_owner(
      dxgi_factory, [](IDXGIFactory2* value) { if (value != nullptr) value->Release(); });
  if (FAILED(factory_hr)) {
    log::e("utils::device_proxy::GetDeviceProxy(factory creation failed: hr=", log::AsHex(factory_hr), ")");
    DisableProxyCreation();
    return nullptr;
  }
  IUnknown* swapchain_creator =
      (current_target == reshade::api::device_api::d3d12
           ? static_cast<IUnknown*>(proxy_command_queue_12)
           : static_cast<IUnknown*>(proxy_device));

  bool tearing_supported = false;
  {
    IDXGIFactory5* dxgi_factory5 = nullptr;
    if (SUCCEEDED(dxgi_factory->QueryInterface(IID_PPV_ARGS(&dxgi_factory5)))) {
      BOOL allow_tearing = FALSE;
      if (SUCCEEDED(dxgi_factory5->CheckFeatureSupport(
              DXGI_FEATURE_PRESENT_ALLOW_TEARING,
              &allow_tearing,
              sizeof(allow_tearing)))) {
        tearing_supported = (allow_tearing != FALSE);
      }
      dxgi_factory5->Release();
    }
  }
  // Some same-HWND flip only stabilize if the session performs a
  // throwaway non-flip create first, then creates the real flip swapchain.
  if (current_target == reshade::api::device_api::d3d11
      && hwnd != nullptr && output_window == hwnd
      && output_configuration.proxy_same_hwnd_non_flip_bootstrap) {
    DXGI_SWAP_CHAIN_DESC1 bootstrap_desc = sc_desc;
    bootstrap_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    bootstrap_desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    bootstrap_desc.Flags = 0;

    IDXGISwapChain1* bootstrap_swap_chain = nullptr;
    is_creating_proxy_swapchain = true;
    if (shared.data != nullptr) {
      shared.data->is_creating_proxy_swapchain = true;
    }
    const auto bootstrap_hr = dxgi_factory->CreateSwapChainForHwnd(
        swapchain_creator,
        output_window,
        &bootstrap_desc,
        nullptr,
        nullptr,
        &bootstrap_swap_chain);
    is_creating_proxy_swapchain = false;
    if (shared.data != nullptr) {
      shared.data->is_creating_proxy_swapchain = false;
    }
    if (FAILED(bootstrap_hr)) {
      std::stringstream s;
      s << "utils::device_proxy::GetDeviceProxy(non-flip bootstrap CreateSwapChainForHwnd failed: hr=0x";
      s << std::hex << static_cast<uint32_t>(bootstrap_hr) << std::dec << ")";
      reshade::log::message(reshade::log::level::error, s.str().c_str());
    } else {
      bootstrap_swap_chain->Release();
      bootstrap_swap_chain = nullptr;
    }
  }

  sc_desc.Flags = (tearing_supported ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0u);
  proxy_present_flags = (tearing_supported ? DXGI_PRESENT_ALLOW_TEARING : 0u);

  is_creating_proxy_swapchain = true;
  shared.data->is_creating_proxy_swapchain = true;
  const HRESULT hr = dxgi_factory->CreateSwapChainForHwnd(
      swapchain_creator, output_window, &sc_desc, &fullscreen_desc, nullptr, &proxy_swap_chain);
  is_creating_proxy_swapchain = false;
  shared.data->is_creating_proxy_swapchain = false;
  if (current_target == reshade::api::device_api::d3d12) {
    DispatchCallbacks<ProxyD3D12SwapChainCallback, &SharedData::d3d12_swapchain_create_finished_callbacks>(
        proxy_swap_chain, hr);
  }
  if (FAILED(hr)) {
    {
      RECT rect = {};
      const bool has_rect = (output_window != nullptr && GetWindowRect(output_window, &rect) != 0);
      std::stringstream s;
      s << "utils::device_proxy::GetDeviceProxy(CreateSwapChainForHwnd failed: ";
      s << "hr=0x" << std::hex << static_cast<uint32_t>(hr) << std::dec;
      s << ", hwnd=" << PRINT_PTR(reinterpret_cast<uintptr_t>(output_window));
      s << ", size=" << sc_desc.Width << "x" << sc_desc.Height;
      s << ", format=" << sc_desc.Format;
      s << ", swap_effect=" << sc_desc.SwapEffect;
      s << ", flags=0x" << std::hex << sc_desc.Flags << std::dec;
      if (has_rect) {
        s << ", rect=" << rect.left << "," << rect.top;
        s << " " << (rect.right - rect.left) << "x" << (rect.bottom - rect.top);
      } else {
        s << ", rect=unknown";
      }
      s << ")";
      reshade::log::message(reshade::log::level::error, s.str().c_str());
    }

    if (hr == E_ACCESSDENIED || hr == DXGI_ERROR_ACCESS_DENIED) {
      DisableProxyCreation();
      reshade::log::message(
          reshade::log::level::error,
          "utils::device_proxy::GetDeviceProxy(fatal direct-HWND swapchain ownership failure; disabling proxy retries)");
    }

    proxy_swap_chain = nullptr;
    return nullptr;
  }

  proxy_source_size = {static_cast<LONG>(sc_desc.Width), static_cast<LONG>(sc_desc.Height)};
  // Keep application composition and callbacks on the construction queue.
  // A middleware output runtime may use a separate worker/presentation queue;
  // its immediate list is not application-owned.

  {
    const std::unique_lock lock(proxy_resize.mutex);
    proxy_resize.last_width = sc_desc.Width;
    proxy_resize.last_height = sc_desc.Height;
    proxy_resize.check_buffer_count = true;
  }
  proxy_render_in_progress.store(false, std::memory_order_release);
  proxy_present_test_pending = current_target == reshade::api::device_api::d3d11;
  proxy_invalid_call_streak = 0;

  // Mark direct HWND swapchains to prevent full-screen changes.
  if (FAILED(dxgi_factory->MakeWindowAssociation(
          output_window, DXGI_MWA_NO_WINDOW_CHANGES | DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_PRINT_SCREEN))) {
    reshade::log::message(reshade::log::level::error, "utils::device_proxy::GetDeviceProxy(MakeWindowAssociation failed)");
  }

  if (!ApplyProxyColorSpace(output_configuration.target_color_space)) {
    DisableProxyCreation();
    return nullptr;
  }
  if (current_target == reshade::api::device_api::d3d12 && data->backend_provider.set_chain_ready != nullptr) {
    data->backend_provider.set_chain_ready(true);
  }

  return current_target == reshade::api::device_api::d3d12
             ? static_cast<IUnknown*>(proxy_device_12)
             : static_cast<IUnknown*>(proxy_device);
}

static IUnknown* GetDeviceProxy(const reshade::api::resource_desc& host_resource_desc, HWND hwnd = nullptr,
                               uint32_t host_back_buffer_count = 0u) {
  return GetDeviceProxy(host_resource_desc, hwnd, host_back_buffer_count, nullptr);
}

[[deprecated("Use GetDeviceProxy(resource_desc) instead")]]
static IUnknown* GetDeviceProxy(renodx::utils::resource::ResourceInfo* host_resource_info, HWND hwnd = nullptr) {
  if (host_resource_info == nullptr) return nullptr;
  return GetDeviceProxy(host_resource_info->desc, hwnd);
}

static ProxySharedResourcePair CreateProxySharedResourcePair(
    const ProxySharedResourceSource& source_resource_info,
    const reshade::api::resource& source_clone,
    HWND hwnd) {
  if (shared.data == nullptr) return {};
  if (source_resource_info.device == nullptr) return {};

  auto* proxy_device = shared.data->proxy_reshade_device.load(std::memory_order_acquire);
  if (proxy_device == nullptr && shared.IsEventHandler()) {
    GetDeviceProxy(source_resource_info.transport_desc, hwnd);
    proxy_device = shared.data->proxy_reshade_device.load(std::memory_order_acquire);
  }
  if (proxy_device == nullptr) return {};

  auto new_desc = source_resource_info.transport_desc;
  const auto source_api = source_resource_info.device->get_api();
  const bool d3d11_to_d3d12 =
      source_api == reshade::api::device_api::d3d11
      && proxy_device->get_api() == reshade::api::device_api::d3d12;
  const bool create_with_compatibility_device =
      (source_api == reshade::api::device_api::d3d9
       || d3d11_to_d3d12)
      && proxy_device->get_api() == reshade::api::device_api::d3d12;
  const bool use_nt_shared_handle =
      source_api == reshade::api::device_api::opengl
      || source_api == reshade::api::device_api::vulkan
      || d3d11_to_d3d12;
  renodx::utils::bitwise::SetFlag(&new_desc.flags, reshade::api::resource_flags::shared);
  if (use_nt_shared_handle) {
    renodx::utils::bitwise::SetFlag(&new_desc.flags, reshade::api::resource_flags::shared_nt_handle);
  } else {
    renodx::utils::bitwise::UnsetFlag(&new_desc.flags, reshade::api::resource_flags::shared_nt_handle);
  }

  reshade::api::resource new_proxy_resource = {0u};
  reshade::api::resource new_host_shared_resource = {0u};
  void* new_shared_handle = nullptr;
  if (create_with_compatibility_device) {
    DXGI_FORMAT compatibility_format = DXGI_FORMAT_UNKNOWN;
    if (source_api == reshade::api::device_api::d3d11) {
      compatibility_format =
          static_cast<DXGI_FORMAT>(new_desc.texture.format);
    } else {
      switch (new_desc.texture.format) {
        case reshade::api::format::b8g8r8a8_unorm:
          compatibility_format = DXGI_FORMAT_B8G8R8A8_UNORM;
          break;
        case reshade::api::format::r10g10b10a2_unorm:
          compatibility_format = DXGI_FORMAT_R10G10B10A2_UNORM;
          break;
        case reshade::api::format::r16g16b16a16_float:
          compatibility_format = DXGI_FORMAT_R16G16B16A16_FLOAT;
          break;
        default:
          break;
      }
    }
    if (compatibility_format == DXGI_FORMAT_UNKNOWN
        || new_desc.type != reshade::api::resource_type::texture_2d
        || new_desc.texture.width == 0u
        || new_desc.texture.height == 0u
        || new_desc.texture.depth_or_layers != 1u
        || new_desc.texture.levels != 1u
        || new_desc.texture.samples != 1u
        || (d3d11_to_d3d12
            && (new_desc.heap != reshade::api::memory_heap::gpu_only
                || renodx::utils::bitwise::HasAnyFlag(
                  new_desc.flags,
                  reshade::api::resource_flags::dynamic | reshade::api::resource_flags::immutable)))) {
      std::stringstream s;
      s << "utils::device_proxy::CreateProxySharedResourcePair(unsupported compatibility shared resource: ";
      s << "host_api=" << source_api;
      s << ", type=" << new_desc.type;
      s << ", format=" << new_desc.texture.format;
      s << ", depth_or_layers=" << new_desc.texture.depth_or_layers;
      s << ", levels=" << new_desc.texture.levels;
      s << ", samples=" << new_desc.texture.samples;
      s << ")";
      reshade::log::message(reshade::log::level::error, s.str().c_str());
      return {};
    }

    ID3D12CompatibilityDevice* compatibility_device = nullptr;
    auto* native_proxy_device = reinterpret_cast<ID3D12Device*>(
        static_cast<uintptr_t>(proxy_device->get_native()));
    const char* compatibility_stage = "QueryInterface(ID3D12CompatibilityDevice)";
    HRESULT result = E_NOINTERFACE;
    if (native_proxy_device != nullptr) {
      result = native_proxy_device->QueryInterface(IID_PPV_ARGS(&compatibility_device));
    }
    ID3D12Resource* compatibility_resource = nullptr;
    HANDLE compatibility_shared_handle = nullptr;
    D3D12_RESOURCE_FLAGS resource_flags = D3D12_RESOURCE_FLAG_NONE;
    if (renodx::utils::bitwise::HasFlag(new_desc.usage, reshade::api::resource_usage::render_target)) {
      renodx::utils::bitwise::SetFlag(&resource_flags, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
    }
    if (renodx::utils::bitwise::HasAnyFlag(new_desc.usage, reshade::api::resource_usage::depth_stencil)) {
      renodx::utils::bitwise::SetFlag(&resource_flags, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);
    }
    if (renodx::utils::bitwise::HasFlag(new_desc.usage, reshade::api::resource_usage::unordered_access)) {
      renodx::utils::bitwise::SetFlag(&resource_flags, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
    }
    D3D11_RESOURCE_FLAGS compatibility_flags = {
        .BindFlags =
          (renodx::utils::bitwise::HasFlag(new_desc.usage, reshade::api::resource_usage::render_target) ? D3D11_BIND_RENDER_TARGET : 0u)
          | (renodx::utils::bitwise::HasAnyFlag(new_desc.usage, reshade::api::resource_usage::depth_stencil) ? D3D11_BIND_DEPTH_STENCIL : 0u)
          | (renodx::utils::bitwise::HasAnyFlag(new_desc.usage, reshade::api::resource_usage::shader_resource) ? D3D11_BIND_SHADER_RESOURCE : 0u)
          | (renodx::utils::bitwise::HasFlag(new_desc.usage, reshade::api::resource_usage::unordered_access) ? D3D11_BIND_UNORDERED_ACCESS : 0u),
        .MiscFlags = D3D11_RESOURCE_MISC_SHARED
                     | (d3d11_to_d3d12
                            ? D3D11_RESOURCE_MISC_SHARED_NTHANDLE
                            : 0u),
    };
    if (SUCCEEDED(result)) {
      const D3D12_HEAP_PROPERTIES heap_properties = {
          .Type = D3D12_HEAP_TYPE_DEFAULT,
          .CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN,
          .MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN,
          .CreationNodeMask = 1u,
          .VisibleNodeMask = 1u,
      };
      const D3D12_RESOURCE_DESC compatibility_desc = {
          .Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D,
          .Alignment = 0u,
          .Width = new_desc.texture.width,
          .Height = new_desc.texture.height,
          .DepthOrArraySize = 1u,
          .MipLevels = 1u,
          .Format = compatibility_format,
          .SampleDesc = {.Count = 1u, .Quality = 0u},
          .Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN,
          .Flags = resource_flags,
      };
      compatibility_stage =
          "ID3D12CompatibilityDevice::CreateSharedResource";
      result = compatibility_device->CreateSharedResource(
          &heap_properties,
          D3D12_HEAP_FLAG_SHARED,
          &compatibility_desc,
          D3D12_RESOURCE_STATE_COMMON,
          nullptr,
          &compatibility_flags,
          d3d11_to_d3d12
              ? D3D12_COMPATIBILITY_SHARED_FLAG_9_ON_12
              : D3D12_COMPATIBILITY_SHARED_FLAG_NON_NT_HANDLE,
          nullptr,
          nullptr,
          IID_PPV_ARGS(&compatibility_resource));
      if (SUCCEEDED(result)) {
        if (d3d11_to_d3d12) {
          compatibility_stage = "ID3D12Device::CreateSharedHandle(resource)";
          result = native_proxy_device->CreateSharedHandle(
              compatibility_resource,
              nullptr,
              GENERIC_ALL,
              nullptr,
              &compatibility_shared_handle);
        } else {
          compatibility_stage =
              "ID3D12CompatibilityDevice::ReflectSharedProperties";
          result = compatibility_device->ReflectSharedProperties(
              compatibility_resource,
              D3D12_REFLECT_SHARED_PROPERTY_NON_NT_SHARED_HANDLE,
              &compatibility_shared_handle,
              sizeof(compatibility_shared_handle));
        }
      }
      compatibility_device->Release();
    }
    if (FAILED(result)
        || compatibility_resource == nullptr
        || compatibility_shared_handle == nullptr) {
      if (d3d11_to_d3d12 && compatibility_shared_handle != nullptr) {
        CloseHandle(compatibility_shared_handle);
      }
      if (compatibility_resource != nullptr) {
        compatibility_resource->Release();
      }
      std::stringstream s;
      s << "utils::device_proxy::CreateProxySharedResourcePair(create compatible D3D12 resource failed: host_api=";
      s << source_api << ", stage=" << compatibility_stage;
      s << ", format=" << static_cast<uint32_t>(compatibility_format);
      s << ", dimensions=" << new_desc.texture.width << 'x' << new_desc.texture.height;
      s << ", usage=0x" << std::hex << static_cast<uint32_t>(new_desc.usage);
      s << ", d3d12_flags=0x" << static_cast<uint32_t>(resource_flags);
      s << ", d3d11_bind=0x" << compatibility_flags.BindFlags;
      s << ", d3d11_misc=0x" << compatibility_flags.MiscFlags;
      s << ", hr=0x";
      s << std::hex << static_cast<uint32_t>(result) << std::dec << ")";
      reshade::log::message(reshade::log::level::error, s.str().c_str());
      return {};
    }

    bool imported = false;
    HRESULT host_import_result = E_FAIL;
    if (source_api == reshade::api::device_api::d3d9) {
      D3DFORMAT d3d9_format = D3DFMT_UNKNOWN;
      switch (compatibility_format) {
        case DXGI_FORMAT_B8G8R8A8_UNORM:
          d3d9_format = D3DFMT_A8R8G8B8;
          break;
        case DXGI_FORMAT_R10G10B10A2_UNORM:
          d3d9_format = D3DFMT_A2B10G10R10;
          break;
        case DXGI_FORMAT_R16G16B16A16_FLOAT:
          d3d9_format = D3DFMT_A16B16G16R16F;
          break;
        default:
          break;
      }
      auto* native_d3d9 = reinterpret_cast<IDirect3DDevice9*>(
          static_cast<uintptr_t>(
              source_resource_info.device->get_native()));
      IDirect3DTexture9* d3d9_texture = nullptr;
      HANDLE host_shared_handle = compatibility_shared_handle;
      if (native_d3d9 != nullptr && d3d9_format != D3DFMT_UNKNOWN) {
        host_import_result = native_d3d9->CreateTexture(
            new_desc.texture.width, new_desc.texture.height, 1u,
            (renodx::utils::bitwise::HasFlag(new_desc.usage, reshade::api::resource_usage::render_target) ? D3DUSAGE_RENDERTARGET : 0u),
            d3d9_format, D3DPOOL_DEFAULT, &d3d9_texture, &host_shared_handle);
      } else {
        host_import_result = D3DERR_INVALIDCALL;
      }
#ifndef NDEBUG
      {
        std::stringstream s;
        s << "utils::device_proxy resource lifecycle: import-d3d9 host=" << PRINT_PTR(reinterpret_cast<uintptr_t>(d3d9_texture));
        s << ", proxy=" << PRINT_PTR(reinterpret_cast<uintptr_t>(compatibility_resource));
        s << ", clone=" << PRINT_PTR(source_clone.handle);
        s << ", shared_handle=" << PRINT_PTR(reinterpret_cast<uintptr_t>(host_shared_handle));
        s << ", dimensions=" << new_desc.texture.width << 'x' << new_desc.texture.height;
        s << ", format=" << static_cast<uint32_t>(d3d9_format);
        s << ", hr=0x" << std::hex << static_cast<uint32_t>(host_import_result);
        reshade::log::message(reshade::log::level::debug, s.str().c_str());
      }
#endif
      if (SUCCEEDED(host_import_result) && d3d9_texture != nullptr) {
        new_host_shared_resource = {
            reinterpret_cast<uint64_t>(d3d9_texture)};
        imported = true;
      }
    } else {
      void* host_shared_handle = compatibility_shared_handle;
      imported = source_resource_info.device->create_resource(
          new_desc,
          nullptr,
          source_resource_info.initial_state,
          &new_host_shared_resource,
          &host_shared_handle);
      host_import_result = (imported ? S_OK : E_FAIL);
    }
    if (d3d11_to_d3d12) {
      CloseHandle(compatibility_shared_handle);
      compatibility_shared_handle = nullptr;
    }
    if (!imported || new_host_shared_resource.handle == 0u) {
      compatibility_resource->Release();
      std::stringstream s;
      s << "utils::device_proxy::CreateProxySharedResourcePair(import D3D12 compatibility resource on host failed: host_api=";
      s << source_api << ", format=" << static_cast<uint32_t>(compatibility_format);
      s << ", hr=0x" << std::hex << static_cast<uint32_t>(host_import_result);
      s << std::dec << ")";
      reshade::log::message(reshade::log::level::error, s.str().c_str());
      return {};
    }
    new_proxy_resource = {reinterpret_cast<uint64_t>(compatibility_resource)};
  } else if (!proxy_device->create_resource(
                 new_desc,
                 nullptr,
                 source_resource_info.initial_state,
                 &new_proxy_resource,
                 &new_shared_handle)) {
    std::stringstream s;
    s << "utils::device_proxy::CreateProxySharedResourcePair(create proxy shared resource failed: ";
    s << "resource=" << PRINT_PTR(source_clone.handle);
    s << ", host_api=" << source_resource_info.device->get_api();
    s << ", proxy_api=" << proxy_device->get_api();
    s << ", format=" << new_desc.texture.format;
    s << ", usage=0x" << std::hex << static_cast<uint32_t>(new_desc.usage);
    s << ", initial_state=0x" << static_cast<uint32_t>(source_resource_info.initial_state) << std::dec;
    s << ")";
    reshade::log::message(reshade::log::level::error, s.str().c_str());
    return {};
  }
  if (new_proxy_resource.handle == 0u
      || (!create_with_compatibility_device
          && new_shared_handle == nullptr)) {
    if (new_proxy_resource.handle != 0u) {
      proxy_device->destroy_resource(new_proxy_resource);
    }
    reshade::log::message(
        reshade::log::level::error,
        "utils::device_proxy::CreateProxySharedResourcePair(create proxy shared resource returned invalid resource/handle)");
    return {};
  }

  if (!create_with_compatibility_device) {
    void* host_shared_handle = new_shared_handle;
    bool imported = false;
    if (source_api == reshade::api::device_api::opengl
        && proxy_device->get_api() == reshade::api::device_api::d3d12) {
      // This is a committed D3D12 resource, not an opaque external allocation.
      // Import with the matching sized GL format; sharing does not convert pixels.
      const auto internal_format = GetOpenGLSharedTextureFormat(new_desc.texture.format);
      opengl::Initialize();
      if (opengl::pGlCreateMemoryObjectsEXT != nullptr && opengl::pGlMemoryObjectParameterivEXT != nullptr && opengl::pGlImportMemoryWin32HandleEXT != nullptr
          && opengl::pGlTexStorageMem2DEXT != nullptr && opengl::pGlDeleteMemoryObjectsEXT != nullptr
          && new_desc.type == reshade::api::resource_type::texture_2d
          && internal_format != 0u
          && new_desc.texture.samples == 1 && new_desc.texture.levels == 1
          && new_desc.texture.depth_or_layers == 1) {
        unsigned int memory = 0;
        unsigned int texture = 0;
        int previous_texture = 0;
        opengl::pGlGetIntegerv(0x8069, &previous_texture);  // GL_TEXTURE_BINDING_2D
        opengl::pGlCreateMemoryObjectsEXT(1, &memory);
        const int dedicated = 1;
        opengl::pGlMemoryObjectParameterivEXT(memory, 0x9581, &dedicated);             // GL_DEDICATED_MEMORY_OBJECT_EXT
        opengl::pGlImportMemoryWin32HandleEXT(memory, 0, 0x958A, host_shared_handle);  // GL_HANDLE_TYPE_D3D12_RESOURCE_EXT
        opengl::pGlGenTextures(1, &texture);
        opengl::pGlBindTexture(0x0DE1, texture);
        opengl::pGlTexStorageMem2DEXT(0x0DE1, 1, internal_format, new_desc.texture.width, new_desc.texture.height, memory, 0);
        int width = 0;
        opengl::pGlGetTexLevelParameteriv(0x0DE1, 0, 0x1000, &width);  // GL_TEXTURE_WIDTH
        opengl::pGlBindTexture(0x0DE1, static_cast<unsigned int>(previous_texture));
        opengl::pGlDeleteMemoryObjectsEXT(1, &memory);
        imported = width == static_cast<int>(new_desc.texture.width);
        if (imported) {
          new_host_shared_resource = {(uint64_t{0x0DE1} << 40) | texture};
        } else {
          opengl::pGlDeleteTextures(1, &texture);
        }
      }
    } else {
      imported = source_resource_info.device->create_resource(
          new_desc,
          nullptr,
          source_resource_info.initial_state,
          &new_host_shared_resource,
          &host_shared_handle);
    }
    if (!imported) {
      proxy_device->destroy_resource(new_proxy_resource);
      if (use_nt_shared_handle) {
        CloseHandle(static_cast<HANDLE>(new_shared_handle));
      }
      std::stringstream s;
      s << "utils::device_proxy::CreateProxySharedResourcePair(create host shared resource failed: ";
      s << "resource=" << PRINT_PTR(source_clone.handle);
      s << ", host_api=" << source_resource_info.device->get_api();
      s << ", proxy_api=" << proxy_device->get_api();
      s << ", initial_state=0x" << std::hex << static_cast<uint32_t>(source_resource_info.initial_state) << std::dec;
      s << ", shared_handle_in=" << PRINT_PTR(reinterpret_cast<uintptr_t>(new_shared_handle));
      s << ", shared_handle_out=" << PRINT_PTR(reinterpret_cast<uintptr_t>(host_shared_handle));
      s << ")";
      reshade::log::message(reshade::log::level::error, s.str().c_str());
      assert(false && "Required shared texture import failed");
      return {};
    }
    if (use_nt_shared_handle) {
      CloseHandle(static_cast<HANDLE>(new_shared_handle));
      new_shared_handle = nullptr;
    }
  }
  if (new_host_shared_resource.handle == 0u) {
    proxy_device->destroy_resource(new_proxy_resource);
    reshade::log::message(
        reshade::log::level::error,
        "utils::device_proxy::CreateProxySharedResourcePair(create host shared resource returned invalid resource)");
    return {};
  }

  renodx::utils::resource::UpsertResourceInfo(new_proxy_resource, [&](renodx::utils::resource::ResourceInfo* info, const bool) {
    *info = {
        .device = proxy_device,
        .desc = new_desc,
        .resource = new_proxy_resource,
        .destroyed = false,
        .initial_state = create_with_compatibility_device
                             ? reshade::api::resource_usage::general
                             : source_resource_info.initial_state,
    };
  });

  renodx::utils::resource::UpsertResourceInfo(new_host_shared_resource, [&](renodx::utils::resource::ResourceInfo* info, const bool) {
    *info = {
        .device = source_resource_info.device,
        .desc = new_desc,
        .resource = new_host_shared_resource,
        .destroyed = false,
        .initial_state = source_resource_info.initial_state,
    };
  });

  return {
      .host_device = source_resource_info.device,
      .proxy_device = proxy_device,
      .host_shared_resource = new_host_shared_resource,
      .proxy_shared_resource = new_proxy_resource,
  };
}

static std::shared_ptr<ProxySharedResourceRecord> GetProxySharedResource(
    const ProxySharedResourceSource& source_resource_info,
    reshade::api::resource source,
    HWND hwnd,
    bool* creation_failed = nullptr) {
  if (source.handle == 0u || !shared.IsEventHandler()) return nullptr;
  if (creation_failed != nullptr) {
    *creation_failed = false;
  }

  std::shared_ptr<ProxySharedResourceRecord> record;
  proxy_shared_resources_by_clone.if_contains(
      source.handle,
      [&](const auto& entry) {
        const auto& [source_handle, cached_record] = entry;
        assert(cached_record != nullptr);
        record = cached_record;
      });
  if (record == nullptr) {
    auto candidate = std::make_shared<ProxySharedResourceRecord>();
    candidate->source_handle = source.handle;
    candidate->self = candidate;
    bool inserted = false;
    proxy_shared_resources_by_clone.lazy_emplace_l(
        source.handle,
        [&](const auto& entry) {
          const auto& [source_handle, cached_record] = entry;
          assert(cached_record != nullptr);
          record = cached_record;
        },
        [&](const decltype(proxy_shared_resources_by_clone)::constructor& constructor) {
          constructor(source.handle, candidate);
          record = candidate;
          inserted = true;
        });
    if (inserted) {
      const auto rollback = [&]() {
        {
          const std::unique_lock lock(candidate->mutex);
          candidate->state = ProxySharedResourceRecordState::RETIRING;
        }
        proxy_shared_resources_by_clone.erase_if(
            source.handle,
            [&](const auto& entry) {
              const auto& [source_handle, cached_record] = entry;
              return cached_record == candidate;
            });
      };
      const auto associate = [&](reshade::api::resource resource) {
        bool associated = false;
        const bool tracked = renodx::utils::resource::UpdateResourceInfo(resource, [&](auto* info) {
          const std::shared_lock lock(candidate->mutex);
          if (candidate->state != ProxySharedResourceRecordState::CREATING
              || info->destroyed
              || (info->proxy_shared_resource_owner != nullptr
                  && (info->proxy_shared_resource_owner
                          != &proxy_shared_resources_by_clone
                      || info->proxy_shared_resource_record
                             != &candidate->self))) {
            return;
          }
          info->proxy_shared_resource_owner = &proxy_shared_resources_by_clone;
          info->proxy_shared_resource_source = source.handle;
          info->proxy_shared_resource_record = &candidate->self;
          associated = true;
        });
        if (!tracked) {
          renodx::utils::log::e(
              "utils::device_proxy::GetProxySharedResource(untracked resource: source=",
              source.handle, ", resource=", resource.handle, ")");
          assert(tracked && "Proxy shared resource association requires a tracked resource");
          return false;
        }
        return associated;
      };
      if (!associate(source)) {
        rollback();
        return nullptr;
      }
      auto pair = CreateProxySharedResourcePair(source_resource_info, source, hwnd);
      {
        const std::unique_lock lock(candidate->mutex);
        candidate->pair = pair;
      }
      if (candidate->pair.host_shared_resource.handle == 0u
          || candidate->pair.proxy_shared_resource.handle == 0u) {
        if (creation_failed != nullptr) {
          *creation_failed = true;
        }
        rollback();
        return nullptr;
      }
      bool committed = associate(candidate->pair.host_shared_resource)
                       && associate(candidate->pair.proxy_shared_resource);
      if (committed) {
        const std::unique_lock lock(candidate->mutex);
        committed = candidate->state == ProxySharedResourceRecordState::CREATING;
        if (committed) {
          candidate->state = ProxySharedResourceRecordState::LIVE;
        }
      }
      if (!committed) {
        rollback();
        return nullptr;
      }
    }
  }
  {
    const std::shared_lock lock(record->mutex);
    if (record->state != ProxySharedResourceRecordState::LIVE) return nullptr;
  }
  return record;
}

static bool OnAccessProxySharedResource(
    const ProxySharedResourceSource& source_info,
    reshade::api::resource source,
    void* context,
    void (*callback)(void*, ProxySharedResourcePair*)) {
  if (!shared.IsEventHandler()) return false;
  auto record = GetProxySharedResource(source_info, source, nullptr);
  if (record == nullptr) return false;
  // The lease and its allocator stay in this module, including if callback throws.
  callback(context, &record->pair);
  return true;
}

template <typename F>
inline bool AccessProxySharedResource(
    reshade::api::device* source_device,
    reshade::api::resource source,
    const reshade::api::resource_desc& transport_desc,
    reshade::api::resource_usage initial_state,
    F&& f) {
  if (source_device == nullptr || source.handle == 0u
      || !IsProxyRuntimeAccessible()) {
    return false;
  }
  const auto desc = source_device->get_resource_desc(source);
  if (desc.type == reshade::api::resource_type::unknown
      || transport_desc.type == reshade::api::resource_type::unknown) {
    return false;
  }
  const ProxySharedResourceSource source_info = {
      .device = source_device,
      .transport_desc = transport_desc,
      .initial_state = initial_state,
  };
  auto invoke = [&](ProxySharedResourcePair* pair) { std::forward<F>(f)(*pair); };
  for (const auto access : shared.data->shared_resource_callbacks) {
    if (access(source_info, source, &invoke, [](void* context, ProxySharedResourcePair* pair) {
          (*static_cast<decltype(invoke)*>(context))(pair);
        })) {
      return true;
    }
  }
  return false;
}

// Caller owns retirement and invalidation: release the pair before changing its
// transport description or proxy backend. Reuse checks only the host device and
// endpoint presence; callback scope does not lease the resources or retire GPU use.
template <typename F>
inline bool AccessProxySharedResourcePair(
    reshade::api::device* source_device,
    const reshade::api::resource_desc& transport_desc,
    reshade::api::resource_usage initial_state,
    ProxySharedResourcePair* pair,
    F&& f) {
  if (source_device == nullptr || pair == nullptr
      || transport_desc.type == reshade::api::resource_type::unknown
      || !IsProxyRuntimeAccessible()) {
    return false;
  }
  if (pair->host_device != source_device
      || pair->host_shared_resource.handle == 0u
      || pair->proxy_shared_resource.handle == 0u) {
    DestroyProxySharedResourcePair(pair);
    *pair = CreateProxySharedResourcePair(
        {
            .device = source_device,
            .transport_desc = transport_desc,
            .initial_state = initial_state,
        },
        {},
        nullptr);
  }
  if (pair->host_shared_resource.handle == 0u
      || pair->proxy_shared_resource.handle == 0u) return false;
  std::forward<F>(f)(*pair);
  return true;
}

inline void ReleaseProxySharedResource(reshade::api::resource source) {
  if (source.handle == 0u) return;
  DispatchCallbacks<ProxyReleaseSharedResourceCallback, &SharedData::release_shared_resource_callbacks>(source);
}

// All GPU uses and dependent consumer resources must be retired before release.
inline void ReleaseProxySharedResourcePair(ProxySharedResourcePair* pair) {
  if (pair != nullptr) {
    DestroyProxySharedResourcePair(pair);
  }
}

static void OnInitDevice(reshade::api::device* device) {
  if (device == nullptr) return;
  const reshade::api::device_api device_api = device->get_api();
  if (device_api != reshade::api::device_api::d3d11
      && device_api != reshade::api::device_api::d3d12) {
    return;
  }
  if (IsCreatingProxyDevice() || IsProxyNativeDevice(device)) {
    reshade::api::device_api current_target = proxy_device_target;
    if (shared.data != nullptr) {
      const std::shared_lock lock(shared.data->backend_mutex);
      current_target = shared.data->output_configuration.proxy_device_target;
    }
    if (current_target == reshade::api::device_api::d3d11
        && device_api != reshade::api::device_api::d3d11) {
      return;
    }
    if (current_target == reshade::api::device_api::d3d12
        && device_api != reshade::api::device_api::d3d12) {
      return;
    }

    proxy_device_reshade = device;
    if (shared.data != nullptr) {
      const auto native_device = device->get_native();
      const std::unique_lock lock(shared.data->backend_mutex);
      shared.data->proxy_reshade_device = device;
      shared.data->proxy_native_device = native_device;
    }
  }
}

static void OnInitCommandQueue(reshade::api::command_queue* queue) {
  if (queue == nullptr) return;
  auto* const device = queue->get_device();
  auto* const data = shared.data;
  if (data == nullptr
      || device == nullptr
      || device != data->proxy_reshade_device.load(std::memory_order_acquire)
      || (device->get_api() != reshade::api::device_api::d3d11
          && device->get_api() != reshade::api::device_api::d3d12)
      || !renodx::utils::bitwise::HasFlag(
          queue->get_type(),
          reshade::api::command_queue_type::graphics)) {
    return;
  }
  if (!CopyProxyControlState().use_device_proxy) {
    return;
  }

  if (device->get_api() == reshade::api::device_api::d3d12) {
    auto* native = reinterpret_cast<ID3D12CommandQueue*>(static_cast<uintptr_t>(queue->get_native()));
    const auto result = native->SetPrivateData(TRACKED_D3D12_QUEUE_GUID, sizeof(queue), &queue);
    if (FAILED(result)) {
      log::e("utils::device_proxy: could not associate the tracked D3D12 queue (hr=",
             log::AsHex(static_cast<uint32_t>(result)), ")");
      assert(SUCCEEDED(result));
    }
    return;
  }

  reshade::api::command_queue* expected = nullptr;
  if (proxy_composition_queue.compare_exchange_strong(
          expected,
          queue,
          std::memory_order_acq_rel)) {
    std::stringstream s;
    s << "utils::device_proxy captured composition queue=";
    s << PRINT_PTR(reinterpret_cast<uintptr_t>(queue));
    s << ", native=" << PRINT_PTR(queue->get_native());
    reshade::log::message(reshade::log::level::info, s.str().c_str());
  }
}

static void OnDestroyCommandQueue(reshade::api::command_queue* queue) {
  if (queue != nullptr && queue->get_device()->get_api() == reshade::api::device_api::d3d12) {
    auto* native = reinterpret_cast<ID3D12CommandQueue*>(static_cast<uintptr_t>(queue->get_native()));
    reshade::api::command_queue* associated_queue = nullptr;
    UINT size = sizeof(associated_queue);
    if (SUCCEEDED(native->GetPrivateData(TRACKED_D3D12_QUEUE_GUID, &size, &associated_queue))
        && size == sizeof(associated_queue) && associated_queue == queue) {
      native->SetPrivateData(TRACKED_D3D12_QUEUE_GUID, 0, nullptr);
    }
  }
  if (queue != nullptr && queue == proxy_composition_queue.load(std::memory_order_acquire)) {
    NotifySelectedBeforeReset();
    DispatchCallbacks<ProxyVoidCallback, &SharedData::before_reset_callbacks>();
  }
  if (queue != nullptr) {
    std::vector<std::unique_ptr<PresentRecording>> recordings;
    present_recordings.erase_if(queue->get_device(), [&](auto& entry) {
      auto& [device, owned_recordings] = entry;
      std::erase_if(owned_recordings, [&](auto& recording) {
        if (recording->queue != queue) return false;
        recordings.push_back(std::move(recording));
        return true;
      });
      return owned_recordings.empty();
    });
  }
  if (queue == nullptr
      || proxy_composition_queue.load(std::memory_order_acquire) != queue) {
    return;
  }
  auto* expected = queue;
  proxy_composition_queue.compare_exchange_strong(
      expected,
      nullptr,
      std::memory_order_acq_rel);
  auto* const data = shared.data;
  if (data != nullptr) {
    const std::unique_lock lock(data->backend_mutex);
    data->d3d12_context = nullptr;
  }
  d3d12_context.reset();
}

static void OnDestroyDevice(reshade::api::device* device) {
  auto* const data = shared.data;
  if (device == proxied_device_reshade) {
    DestroyProxyBackend();
    const std::unique_lock lock(data->backend_mutex);
    data->selected_host_swapchain.store(nullptr, std::memory_order_release);
    proxied_device_reshade.store(nullptr, std::memory_order_release);
    return;
  }
  if (data != nullptr && device == data->proxy_reshade_device.load(std::memory_order_acquire)) {
    NotifySelectedBeforeReset();
    DispatchCallbacks<ProxyVoidCallback, &SharedData::before_reset_callbacks>();
  }
  DestroyPresentRecordings(device);
  if (data != nullptr && device == data->proxy_reshade_device.load(std::memory_order_acquire)) {
    DestroyProxyDeviceResources(device);
    proxy_composition_queue.store(nullptr, std::memory_order_release);
    proxy_render_in_progress.store(false, std::memory_order_release);
    proxy_device_reshade = nullptr;
    {
      const std::unique_lock lock(data->backend_mutex);
      if (device == data->proxy_reshade_device) {
        data->d3d12_context = nullptr;
        data->proxy_reshade_device = nullptr;
        data->proxy_native_device = 0u;
      }
    }
    d3d12_context.reset();
    reshade::log::message(reshade::log::level::info, "utils::device_proxy::OnDestroyDevice(Proxy device destroyed.)");
  }
}

static void OnReShadePresent(reshade::api::effect_runtime* runtime) {
  if (host_runtime_warning_logged.load(std::memory_order_relaxed)) return;
  auto* const data = shared.data;
  if (data == nullptr) return;
  if (!renodx::utils::bitwise::HasFlag(
    data->device_proxy_features.load(std::memory_order_acquire),
    static_cast<std::uint32_t>(DEVICE_PROXY_FEATURE_OUTPUT))) return;
  if (runtime->get_device() != proxied_device_reshade.load(std::memory_order_acquire)) return;
  const auto back_buffer = host_runtime_warning_back_buffer.load(std::memory_order_acquire);
  if (back_buffer == 0u || runtime->get_current_back_buffer().handle != back_buffer) return;
  if (!CopyProxyControlState().use_device_proxy) return;
  if (host_runtime_warning_logged.exchange(true, std::memory_order_relaxed)) return;

  reshade::log::message(
      reshade::log::level::warning,
      "utils::device_proxy: ReShade runtime is active on the hidden host swapchain. "
      "Multiple runtimes can conflict over overlay and input ownership. "
      "Set [GENERAL] Disable=1 in the host runtime's INI (normally ReShade.ini), "
      "leave the visible output runtime enabled (normally ReShade2.ini), and restart the game. "
      "Changing Disable after runtime creation does not disable the existing runtime.");
}

static void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (swapchain == nullptr) return;
  auto* const device = swapchain->get_device();
  if (device == nullptr) return;
  auto* const data = shared.data;
  if (data == nullptr
      || !CopyProxyControlState().use_device_proxy) {
    return;
  }
  const std::uint32_t features = data->device_proxy_features.load(
      std::memory_order_acquire);
  if (!renodx::utils::bitwise::HasFlag(
          features,
          static_cast<std::uint32_t>(DEVICE_PROXY_FEATURE_OUTPUT))) {
    return;
  }

  if (device == data->proxy_reshade_device.load(std::memory_order_acquire)) {
    proxy_swapchain_reshade.store(swapchain, std::memory_order_release);
    return;
  }

  if (!resize) return;
  if (!IsSelectedHostSwapchain(swapchain)) return;
  if (proxy_device_reshade == nullptr) return;
  if (proxy_swap_chain == nullptr) return;

  auto primary_swapchain_desc = device->get_resource_desc(swapchain->get_current_back_buffer());

  const std::unique_lock lock(proxy_resize.mutex);
  proxy_resize.width = primary_swapchain_desc.texture.width;
  proxy_resize.height = primary_swapchain_desc.texture.height;
  proxy_resize.check_buffer_count = true;
  proxy_resize.pending = proxy_resize.pending || proxy_resize.width != proxy_resize.last_width || proxy_resize.height != proxy_resize.last_height;
}

static void ReleaseProxySwapChain() {
  host_runtime_warning_back_buffer.store(0u, std::memory_order_release);
  if (proxy_swap_chain == nullptr) return;
  if (proxy_device_12 != nullptr && shared.data->backend_provider.set_chain_ready != nullptr) {
    shared.data->backend_provider.set_chain_ready(false);
  }

  BOOL fullscreen = FALSE;
  const HRESULT fullscreen_hr = proxy_swap_chain->GetFullscreenState(&fullscreen, nullptr);
  if (SUCCEEDED(fullscreen_hr) && fullscreen != FALSE) {
    const HRESULT windowed_hr = proxy_swap_chain->SetFullscreenState(FALSE, nullptr);
    if (FAILED(windowed_hr)) {
      std::stringstream s;
      s << "utils::device_proxy::ReleaseProxySwapChain(SetFullscreenState(false) failed: hr=0x";
      s << std::hex << static_cast<uint32_t>(windowed_hr) << std::dec << ")";
      reshade::log::message(reshade::log::level::warning, s.str().c_str());
    }
  }

  proxy_swap_chain->Release();
  proxy_swap_chain = nullptr;
  applied_proxy_color_space = reshade::api::color_space::unknown;
  proxy_swapchain_reshade.store(nullptr, std::memory_order_release);
}

static void ResetProxyRuntimeStateAfterTeardown() {
  last_device_proxy_shared_resource = {0u};
  proxy_render_in_progress.store(false, std::memory_order_release);
  proxy_present_test_pending = true;
  proxy_invalid_call_streak = 0;
  {
    const std::unique_lock lock(proxy_resize.mutex);
    proxy_resize.pending = false;
    proxy_resize.check_buffer_count = false;
    proxy_resize.width = 0u;
    proxy_resize.height = 0u;
  }
}

static void OnDestroySwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (swapchain == nullptr) return;
  auto* const device = swapchain->get_device();
  if (swapchain == proxy_swapchain_reshade.load(std::memory_order_acquire)) {
    NotifySelectedBeforeReset();
    DispatchCallbacks<ProxyVoidCallback, &SharedData::before_reset_callbacks>();
    DestroyPresentRecordings(device);
    return;
  }
  if (!IsSelectedHostSwapchain(swapchain)) return;
  DestroyPresentRecordings(device);
  auto* const data = shared.data;
  const auto control = CopyProxyControlState();
  const bool complete_removal = !resize && control.remove_device_proxy;
  const std::uint32_t features = data->device_proxy_features.load(
      std::memory_order_acquire);
  if ((!control.use_device_proxy && !complete_removal)
      || !renodx::utils::bitwise::HasFlag(
          features,
          static_cast<std::uint32_t>(DEVICE_PROXY_FEATURE_OUTPUT))) {
    if (!resize) {
      host_runtime_warning_logged.store(false, std::memory_order_relaxed);
      data->selected_host_swapchain.store(nullptr, std::memory_order_release);
    }
    return;
  }

#ifndef NDEBUG
  reshade::log::message(reshade::log::level::info, "ProxyTrace teardown: before-reset begin");
#endif
  NotifySelectedBeforeReset();
  DispatchCallbacks<ProxyVoidCallback, &SharedData::before_reset_callbacks>();
  if (complete_removal) {
    DispatchCallbacks<ProxyVoidCallback, &SharedData::before_destroy_callbacks>();
  }
#ifndef NDEBUG
  reshade::log::message(reshade::log::level::info, "ProxyTrace teardown: before-reset complete; clones begin");
#endif
  ReleaseOutputSources(swapchain);
  // The host buffers are gone, but the separate output chain can still be presenting.
  // OnInitSwapchain schedules any required output resize on the presenting thread.
  if (resize && device->get_api() == reshade::api::device_api::d3d11 && proxy_device_12 != nullptr && proxy_swap_chain != nullptr) {
    last_device_proxy_shared_resource = {0u};
    return;
  }
#ifndef NDEBUG
  reshade::log::message(reshade::log::level::info, "ProxyTrace teardown: clones complete; resources begin");
#endif
  if (proxy_device_reshade != nullptr) {
    DestroyPresentRecordings(proxy_device_reshade);
    DestroyProxyDeviceResources(proxy_device_reshade);
  }
#ifndef NDEBUG
  reshade::log::message(reshade::log::level::info, "ProxyTrace teardown: resources complete; swapchain release begin");
#endif
  ReleaseProxySwapChain();
  proxy_present_flags = DXGI_PRESENT_ALLOW_TEARING;
  ResetProxyRuntimeStateAfterTeardown();
  if (complete_removal) {
    SetProxyEnabled(false);
    SetProxyRemovePending(false);
  }
  if (!resize) {
    host_runtime_warning_logged.store(false, std::memory_order_relaxed);
    data->selected_host_swapchain.store(nullptr, std::memory_order_release);
  }
#ifndef NDEBUG
  reshade::log::message(reshade::log::level::info, "ProxyTrace teardown: complete");
#endif
}

static bool OnSetFullscreenState(
    reshade::api::swapchain* swapchain,
    bool fullscreen,
  [[maybe_unused]] void* hmonitor) {
  auto* const data = shared.data;
  if (!fullscreen || swapchain == nullptr || data == nullptr) return false;
  if (!renodx::utils::bitwise::HasFlag(
          data->device_proxy_features.load(std::memory_order_acquire),
          static_cast<std::uint32_t>(DEVICE_PROXY_FEATURE_OUTPUT))) {
    return false;
  }
  if (swapchain->get_device() != data->proxy_reshade_device.load(std::memory_order_acquire)) return false;
  return CopyProxyControlState().use_device_proxy;
}

static void OnPresent(
    reshade::api::command_queue* queue,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect* source_rect,
    const reshade::api::rect* dest_rect,
    uint32_t dirty_rect_count,
    const reshade::api::rect* dirty_rects) {
  const auto acquire_present_recording = [](reshade::api::command_queue* queue,
                                           reshade::api::resource composition_back_buffer = {0u}) -> PresentRecording* {
    auto* device = queue->get_device();
    // Recording/submission and teardown on a given queue must be serialized.
    // Different device queues do not share a recording's mutable state.
    PresentRecording* available = nullptr;
    present_recordings.if_contains(device, [&](const auto& entry) {
      const auto& [recording_device, recordings] = entry;
      for (const auto& recording : recordings) {
        if (recording->queue != queue
            || recording->composition_back_buffer.handle != composition_back_buffer.handle
            || !recording->fence->IsComplete(recording->retirement_value)) continue;
        available = recording.get();
        break;
      }
    });
    if (available != nullptr) {
      if (device->get_api() == reshade::api::device_api::d3d12) {
        if (!custom_command_list::Reset(available->commands12)) return nullptr;
      } else {
        if (!custom_command_list::Reset(available->commands11)) return nullptr;
      }
      for (auto* resource : available->resources) {
        resource->Release();
      }
      available->resources.clear();
      return available;
    }
    auto recording = std::make_unique<PresentRecording>();
    recording->queue = queue;
    recording->composition_back_buffer = composition_back_buffer;
    if (device->get_api() == reshade::api::device_api::d3d12) {
      recording->commands12 = custom_command_list::Create<reshade::api::device_api::d3d12>(device);
      if (recording->commands12 == nullptr) return nullptr;
    } else {
      recording->commands11 = custom_command_list::Create<reshade::api::device_api::d3d11>(device);
      if (recording->commands11 == nullptr) return nullptr;
    }
    try {
      recording->fence = std::make_unique<gpu_fence::Fence>(device);
    } catch (const std::exception& error) {
      reshade::log::message(reshade::log::level::error, error.what());
      assert(false && "Required present recording fence creation failed");
      SetProxyRemovePending(true);
      return nullptr;
    }
    available = recording.get();
    present_recordings.lazy_emplace_l(
        device,
        [&](auto& entry) {
          auto& [recording_device, recordings] = entry;
          recordings.push_back(std::move(recording));
        },
        [&](const auto& ctor) {
          std::vector<std::unique_ptr<PresentRecording>> recordings;
          recordings.push_back(std::move(recording));
          ctor(device, std::move(recordings));
        });
    return available;
  };
  const auto submit_present_recording = [](PresentRecording* recording) {
    if (recording->commands12 != nullptr) {
      if (!custom_command_list::Submit(recording->queue, recording->commands12)) return false;
    } else {
      if (!custom_command_list::Submit(recording->queue, recording->commands11)) return false;
    }
    const auto retirement_value = gpu_fence::QueueSignal(recording->queue, recording->fence.get());
    if (retirement_value == gpu_fence::NO_SIGNAL) {
      // The previous point does not cover this submission. Establish a new one before teardown.
      recording->retirement_value = gpu_fence::QueueSignal(recording->queue, recording->fence.get());
      if (recording->retirement_value == gpu_fence::NO_SIGNAL) {
        log::e("utils::device_proxy: submitted present recording has no GPU retirement point after retry");
        std::terminate();
      }
      DisableProxyCreation();
      return false;
    }
    recording->retirement_value = retirement_value;
    return true;
  };
  const auto present_proxy_device = [&](reshade::api::device* device, reshade::api::command_queue* queue, reshade::api::swapchain* swapchain) {
    if (last_device_proxy_shared_resource.handle == 0u) return false;
    {
      reshade::api::resource proxy_temp_resource = last_device_proxy_shared_resource;
      bool proxy_temp_resource_valid = false;
      reshade::api::resource_desc proxy_temp_desc = {};
      renodx::utils::resource::GetResourceInfo(proxy_temp_resource, [&](const renodx::utils::resource::ResourceInfo& shared_info) {
        proxy_temp_resource_valid = !shared_info.destroyed && shared_info.device == device;
        if (proxy_temp_resource_valid) {
          proxy_temp_desc = shared_info.desc;
        }
      });
      if (!proxy_temp_resource_valid) {
        last_device_proxy_shared_resource = {0u};
        return false;
      }
      if (proxy_temp_desc.texture.format == reshade::api::format::unknown) {
        reshade::log::message(reshade::log::level::error,
                              "utils::device_proxy::OnPresent(strict failure: proxy shared resource has unknown format)");
        SetProxyRemovePending(true);
                          return false;
      }
      if (proxy_device_resource.handle != 0u) {
        bool destroy_proxy_device_resource = false;
        renodx::utils::resource::UpdateResourceInfo(proxy_device_resource, [&](renodx::utils::resource::ResourceInfo* info) {
          if (proxy_device_resource.handle != 0u
              && (info->destroyed
                  || info->desc.texture.width != proxy_temp_desc.texture.width
                  || info->desc.texture.height != proxy_temp_desc.texture.height
                  || info->desc.texture.format != proxy_temp_desc.texture.format)) {
            destroy_proxy_device_resource = true;
          }
        });
        if (destroy_proxy_device_resource) {
          renodx::utils::resource::OnDestroyResource(device, proxy_device_resource);
          device->destroy_resource(proxy_device_resource);
          proxy_device_resource = {0u};
        }
      }
      bool proxy_device_resource_created = false;
      if (proxy_device_resource.handle == 0u) {
        const reshade::api::resource_desc new_desc(
            proxy_temp_desc.texture.width, proxy_temp_desc.texture.height,
            1, 1, proxy_temp_desc.texture.format, 1,
            reshade::api::memory_heap::gpu_only,
            reshade::api::resource_usage::copy_dest | reshade::api::resource_usage::shader_resource);
        if (!device->create_resource(new_desc, nullptr, reshade::api::resource_usage::general, &proxy_device_resource)) {
          std::stringstream s;
          s << "utils::device_proxy::OnPresent(strict failure: create proxy staging resource failed";
          s << ", format=" << new_desc.texture.format;
          s << ", size=" << new_desc.texture.width << "x" << new_desc.texture.height;
          s << ")";
          reshade::log::message(reshade::log::level::error, s.str().c_str());
          SetProxyRemovePending(true);
          return false;
        }
        if (proxy_device_resource.handle == 0u) {
          reshade::log::message(reshade::log::level::error,
                                "utils::device_proxy::OnPresent(strict failure: proxy staging resource handle is null)");
          SetProxyRemovePending(true);
          return false;
        }
        renodx::utils::resource::UpsertResourceInfo(proxy_device_resource, [&](renodx::utils::resource::ResourceInfo* info, const bool) {
          *info = {
              .device = device,
              .desc = new_desc,
              .resource = proxy_device_resource,
              .destroyed = false,
              .initial_state = reshade::api::resource_usage::general,
          };
        });
        proxy_device_resource_created = true;
      }
      queue->flush_immediate_command_list();
      auto* copy_recording = acquire_present_recording(queue);
      if (copy_recording == nullptr) return false;
      auto* cmd_list = (copy_recording->commands12 != nullptr
                            ? copy_recording->commands12.get()
                            : copy_recording->commands11.get());
      for (const auto resource : {proxy_temp_resource, proxy_device_resource}) {
        auto* native = reinterpret_cast<IUnknown*>(static_cast<uintptr_t>(resource.handle));
        native->AddRef();
        copy_recording->resources.push_back(native);
      }
      if (device->get_api() == reshade::api::device_api::d3d12) {
        const std::array resources = {proxy_temp_resource, proxy_device_resource};
        const std::array before_states = {
            reshade::api::resource_usage::general,
            proxy_device_resource_created
                ? reshade::api::resource_usage::general
                : reshade::api::resource_usage::shader_resource,
        };
        const std::array copy_states = {
            reshade::api::resource_usage::copy_source,
            reshade::api::resource_usage::copy_dest,
        };
        cmd_list->barrier(static_cast<uint32_t>(resources.size()), resources.data(), before_states.data(), copy_states.data());
        cmd_list->copy_resource(proxy_temp_resource, proxy_device_resource);
        const std::array after_states = {
            reshade::api::resource_usage::general,
            reshade::api::resource_usage::shader_resource,
        };
        cmd_list->barrier(static_cast<uint32_t>(resources.size()), resources.data(), copy_states.data(), after_states.data());
      } else {
        cmd_list->copy_resource(proxy_temp_resource, proxy_device_resource);
      }
      if (!submit_present_recording(copy_recording)) return false;
    }
    const auto runtime_back_buffer = swapchain->get_current_back_buffer();
    auto back_buffer = runtime_back_buffer;
    ID3D12Resource* outer_back_buffer = nullptr;
    if (device->get_api() == reshade::api::device_api::d3d12) {
      IDXGISwapChain3* outer_swapchain = nullptr;
      HRESULT outer_result = E_NOINTERFACE;
      if (proxy_swap_chain != nullptr) {
        outer_result = proxy_swap_chain->QueryInterface(IID_PPV_ARGS(&outer_swapchain));
        if (SUCCEEDED(outer_result)) {
          outer_result = outer_swapchain->GetBuffer(
              outer_swapchain->GetCurrentBackBufferIndex(), IID_PPV_ARGS(&outer_back_buffer));
        }
      }
      if (outer_swapchain != nullptr) {
        outer_swapchain->Release();
      }
      if (FAILED(outer_result) || outer_back_buffer == nullptr) {
        std::stringstream s;
        s << "utils::device_proxy::OnPresent(failed to acquire outer D3D12 backbuffer: hr=0x";
        s << std::hex << static_cast<uint32_t>(outer_result) << std::dec << ")";
        reshade::log::message(reshade::log::level::error, s.str().c_str());
        return false;
      }
      back_buffer = {reinterpret_cast<uint64_t>(outer_back_buffer)};
      static bool logged_outer_back_buffer = false;
      if (!logged_outer_back_buffer) {
        logged_outer_back_buffer = true;
        std::stringstream s;
        s << "utils::device_proxy D3D12 presentation targets: application-visible outer=";
        s << PRINT_PTR(back_buffer.handle);
        s << ", ReShade output=" << PRINT_PTR(runtime_back_buffer.handle);
        s << ", composition queue=" << PRINT_PTR(reinterpret_cast<uintptr_t>(queue));
        s << ", native=" << PRINT_PTR(queue->get_native());
        reshade::log::message(reshade::log::level::info, s.str().c_str());
      }
    }
    const std::unique_ptr<ID3D12Resource, decltype([](ID3D12Resource* resource) { resource->Release(); })>
        outer_back_buffer_owner(outer_back_buffer);
    const auto& handler = GetSelectedSwapchainHandler();
    if (handler.notify_before_render != nullptr) {
      handler.notify_before_render(handler.context, queue, swapchain, back_buffer);
    }
    if (outer_back_buffer == nullptr && handler.notify_before_present != nullptr) {
      handler.notify_before_present(handler.context, queue, swapchain, back_buffer);
    }
    DispatchCallbacks<ProxyPresentCallback, &SharedData::before_present_callbacks>(queue, swapchain, back_buffer);
    const auto presentation_source = proxy_device_resource;
    // Submit producer callbacks before the independent composition, without touching game bindings.
    queue->flush_immediate_command_list();
    // Retire callback reads of the presentation source before host overwrite.
    if (proxy_output_fences != nullptr && !proxy_output_fences->PublishProxy(queue)) {
      SetProxyRemovePending(true);
      return false;
    }
    auto* recording = acquire_present_recording(queue, back_buffer);
    if (recording == nullptr) return false;
    const std::array<IUnknown*, 2> pass_resources = {
        reinterpret_cast<IUnknown*>(static_cast<uintptr_t>(presentation_source.handle)),
        reinterpret_cast<IUnknown*>(static_cast<uintptr_t>(back_buffer.handle)),
    };
    if (recording->pass_resources != pass_resources) {
      for (auto* resource : recording->pass_resources) {
        if (resource != nullptr) {
          resource->Release();
        }
      }
      recording->pass_resources = pass_resources;
      for (auto* resource : recording->pass_resources) {
        resource->AddRef();
      }
      const auto source_desc = device->get_resource_desc(presentation_source);
      const auto target_desc = device->get_resource_desc(back_buffer);
      recording->copy_compatible = source_desc.texture.width == target_desc.texture.width
                                   && source_desc.texture.height == target_desc.texture.height
                                   && source_desc.texture.samples == target_desc.texture.samples
                                   && source_desc.texture.format == target_desc.texture.format;
    }
    auto* commands = (recording->commands12 != nullptr ? recording->commands12.get() : recording->commands11.get());
    if (const auto output = GetSelectedSwapchainHandler().output; output != nullptr) {
      if (!output(commands, queue, swapchain, presentation_source, back_buffer,
                  {.context = recording,
                   .wait = [](void* context) { return static_cast<PresentRecording*>(context)->WaitForCompletion(); }})) return false;
    } else {
      if (!recording->copy_compatible) {
        log::e("utils::device_proxy: copy output requires matching dimensions, samples and format; select a consumer renderer for conversion");
        assert(false && "Incompatible copy-only output");
        SetProxyRemovePending(true);
        return false;
      }
      commands->barrier(presentation_source, reshade::api::resource_usage::shader_resource,
                        reshade::api::resource_usage::copy_source);
      commands->barrier(back_buffer, reshade::api::resource_usage::present,
                        reshade::api::resource_usage::copy_dest);
      commands->copy_resource(presentation_source, back_buffer);
      commands->barrier(presentation_source, reshade::api::resource_usage::copy_source,
                        reshade::api::resource_usage::shader_resource);
      commands->barrier(back_buffer, reshade::api::resource_usage::copy_dest,
                        reshade::api::resource_usage::present);
    }
    // Outer middleware may invoke this path outside ReShade's present callback.
    // Submit the backbuffer and PRESENT transition before the outer layer consumes it.
    if (!submit_present_recording(recording)) return false;
    if (outer_back_buffer != nullptr && handler.notify_before_present != nullptr) {
      handler.notify_before_present(handler.context, queue, swapchain, back_buffer);
      queue->flush_immediate_command_list();
    }
    return true;
  };
  if (swapchain == nullptr) return;
  auto* const device = swapchain->get_device();
  if (device == nullptr) return;
  auto* const data = shared.data;
  if (data == nullptr) return;
  ProxyControlState control;
  std::uint32_t features;
  bool has_output;
  bool is_proxy_device = false;
  bool targets_d3d12 = false;
  {
    const std::shared_lock lock(data->backend_mutex);
    control = data->control_state;
    features = data->device_proxy_features.load(std::memory_order_acquire);
    has_output = renodx::utils::bitwise::HasFlag(
        features, static_cast<std::uint32_t>(DEVICE_PROXY_FEATURE_OUTPUT));
    if (has_output) {
      is_proxy_device = device == data->proxy_reshade_device.load(std::memory_order_acquire);
    } else {
      targets_d3d12 = data->output_configuration.proxy_device_target == reshade::api::device_api::d3d12;
    }
  }
  if (!has_output) {
    if (!control.use_device_proxy
        || !renodx::utils::bitwise::HasFlag(
            features,
            static_cast<std::uint32_t>(DEVICE_PROXY_FEATURE_DEVICE))
        || !targets_d3d12
        || (device->get_api() != reshade::api::device_api::d3d9
            && device->get_api() != reshade::api::device_api::d3d11)) {
      return;
    }
    auto* host_device = proxied_device_reshade.load(std::memory_order_acquire);
    if (host_device == nullptr
        && proxied_device_reshade.compare_exchange_strong(host_device, device, std::memory_order_acq_rel)) {
      host_device = device;
    }
    if (host_device != device || proxy_device_12 != nullptr) {
      return;
    }
    reshade::log::message(
        reshade::log::level::info,
        device->get_api() == reshade::api::device_api::d3d9
            ? "utils::device_proxy creating device-only D3D12 proxy after first D3D9 present"
            : "utils::device_proxy creating device-only D3D12 proxy after first D3D11 present");
    auto* created_device = GetDeviceProxy(reshade::api::resource_desc{}, nullptr);
    reshade::log::message(
        reshade::log::level::info,
        std::format("utils::device_proxy device-only D3D12 proxy creation returned: result={:p} proxy_device={:p} proxy_queue={:p}",
                    static_cast<void*>(created_device), static_cast<void*>(proxy_device_reshade),
                    static_cast<void*>(proxy_command_queue_12))
            .c_str());
    return;
  }
  if (control.remove_device_proxy) {
    // Only the tracked host may retire its output from Present.
    if (device != proxied_device_reshade || !IsSelectedHostSwapchain(swapchain)) return;
    if (proxy_output_fences != nullptr) {
      // Shared transport cannot be released until its accepted host writes and
      // proxy reads finish. These points do not cover a failed later signal.
      if (!proxy_output_fences->host->IsComplete(proxy_output_fences->host_value)) return;
      if (!proxy_output_fences->proxy->IsComplete(proxy_output_fences->proxy_value)) return;
    }
    NotifySelectedBeforeReset();
    DispatchCallbacks<ProxyVoidCallback, &SharedData::before_destroy_callbacks>();
    if (queue != nullptr) {
      queue->flush_immediate_command_list();
    }
    if (proxy_device_context != nullptr) {
      proxy_device_context->Flush();
    }
    ReleaseOutputSources(swapchain, queue);
    if (proxy_device_reshade != nullptr) {
      DestroyPresentRecordings(proxy_device_reshade);
      DestroyProxyDeviceResources(proxy_device_reshade);
    }
    if (proxy_swap_chain != nullptr) {
      ReleaseProxySwapChain();
    }
    ResetProxyRuntimeStateAfterTeardown();
    SetProxyEnabled(false);
    SetProxyRemovePending(false);
    return;
  }
  if (!control.use_device_proxy) return;

  if (is_proxy_device) {
    // D3D12 composition is submitted by the host flow before native Present.
    if (device->get_api() == reshade::api::device_api::d3d12) return;
    if (is_testing_proxy_present) return;
    reshade::api::command_queue* expected_queue = nullptr;
    if (queue != nullptr) {
      proxy_composition_queue.compare_exchange_strong(
          expected_queue,
          queue,
          std::memory_order_acq_rel);
    }
    auto* const composition_queue =
        proxy_composition_queue.load(std::memory_order_acquire);
    if (proxy_render_in_progress.exchange(true, std::memory_order_acq_rel)) return;
    present_proxy_device(
        device,
        composition_queue != nullptr ? composition_queue : queue,
        swapchain);
    proxy_render_in_progress.store(false, std::memory_order_release);
    return;
  }
  // D3D12 hosts require flip presentation and already occupy the HWND's flip slot.
  if (device->get_api() == reshade::api::device_api::d3d12) return;
  auto* const host_swapchain = data->selected_host_swapchain.load(std::memory_order_acquire);
  if (host_swapchain == nullptr) {
    const std::unique_lock lock(data->backend_mutex);
    const auto* selected = data->selected_host_swapchain.load(std::memory_order_acquire);
    if (selected != nullptr) return;
    auto* host_device = proxied_device_reshade.load(std::memory_order_acquire);
    if (host_device == nullptr
        && proxied_device_reshade.compare_exchange_strong(host_device, device, std::memory_order_acq_rel)) {
      host_device = device;
    }
    if (host_device != device) return;
    data->selected_host_swapchain.store(swapchain, std::memory_order_release);
  } else if (swapchain != host_swapchain) {
    return;
  }

  const bool shared_settings_dirty = data->settings_dirty.exchange(false, std::memory_order_acquire);
  OutputConfiguration output_configuration;
  {
    const std::shared_lock lock(data->backend_mutex);
    output_configuration = data->output_configuration;
  }
  if (shared_settings_dirty) {
    const reshade::api::format current_target_format = output_configuration.target_format;
    const reshade::api::color_space target_color_space = output_configuration.target_color_space;
    const reshade::api::format current_target_intermediate_format = output_configuration.target_intermediate_format;
    std::stringstream s;
    s << "utils::device_proxy::OnPresent(reconfiguring proxy runtime after settings change: ";
    s << "target_format=" << current_target_format;
    s << ", target_color_space=" << target_color_space;
    s << ", target_intermediate_format=" << current_target_intermediate_format;
    s << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
    if (proxy_device_reshade != nullptr) {
      NotifySelectedBeforeReset();
      DispatchCallbacks<ProxyVoidCallback, &SharedData::before_reset_callbacks>();
      DestroyPresentRecordings(proxy_device_reshade);
      DestroyProxyDeviceResources(proxy_device_reshade);
    }
    if (proxy_swap_chain != nullptr) {
      ReleaseProxySwapChain();
    }
    last_device_proxy_shared_resource = {0u};
  }

  auto current_back_buffer = swapchain->get_current_back_buffer();
  auto host_resource_desc = renodx::utils::resource::GetResourceDesc(device, current_back_buffer);
  if (host_resource_desc.type == reshade::api::resource_type::unknown) {
    assert(host_resource_desc.type != reshade::api::resource_type::unknown);
    return;
  }

  HWND hwnd = static_cast<HWND>(swapchain->get_hwnd());
  const auto host_back_buffer_count = swapchain::GetDownstreamBackBufferCount(swapchain);
  auto* new_device = GetDeviceProxy(host_resource_desc, hwnd, host_back_buffer_count.value_or(0u), &output_configuration);
  if (new_device == nullptr) {
    reshade::log::message(reshade::log::level::warning, "utils::device_proxy::OnPresent(GetDeviceProxy returned null)");
    return;
  }
  if (proxy_swap_chain != nullptr) {
    const auto requested_color_space = output_configuration.target_color_space;
    if (requested_color_space != applied_proxy_color_space
        && !ApplyProxyColorSpace(requested_color_space)) {
      DisableProxyCreation();
      return;
    }
  }
  bool check_buffer_count = false;
  bool resize_pending = false;
  {
    const std::shared_lock lock(proxy_resize.mutex);
    check_buffer_count = proxy_resize.check_buffer_count;
    resize_pending = proxy_resize.pending;
  }
  if (check_buffer_count && host_back_buffer_count.has_value() && proxy_swap_chain != nullptr) {
    DXGI_SWAP_CHAIN_DESC1 desc = {};
    const HRESULT hr = proxy_swap_chain->GetDesc1(&desc);
    if (FAILED(hr)) {
      renodx::utils::log::e("utils::device_proxy::OnPresent(GetDesc1 for buffer count failed: hr=",
                            log::AsHex(static_cast<uint32_t>(hr)), ")");
      return;
    }
    const std::unique_lock lock(proxy_resize.mutex);
    proxy_resize.check_buffer_count = false;
    if (desc.BufferCount < GetProxyBufferCount(*host_back_buffer_count)) {
      proxy_resize.pending = true;
    }
    resize_pending = proxy_resize.pending;
  }
  uint32_t width = 0u;
  uint32_t height = 0u;
  uint32_t last_width = 0u;
  uint32_t last_height = 0u;
  if (resize_pending) {
    const std::unique_lock lock(proxy_resize.mutex);
    resize_pending = std::exchange(proxy_resize.pending, false);
    if (resize_pending) {
      width = proxy_resize.width;
      height = proxy_resize.height;
      last_width = proxy_resize.last_width;
      last_height = proxy_resize.last_height;
    }
  }
  if (resize_pending) {
    if (proxy_swap_chain == nullptr) {
      const std::unique_lock lock(proxy_resize.mutex);
      proxy_resize.pending = true;
      proxy_present_test_pending.store(true);
      return;
    }

    DXGI_SWAP_CHAIN_DESC1 sc_desc = {};
    const HRESULT desc_hr = proxy_swap_chain->GetDesc1(&sc_desc);
    if (FAILED(desc_hr)) {
      std::stringstream s;
      s << "utils::device_proxy::OnPresent(GetDesc1 before resize failed: hr=0x";
      s << std::hex << static_cast<uint32_t>(desc_hr) << std::dec << ")";
      reshade::log::message(reshade::log::level::warning, s.str().c_str());
      const std::unique_lock lock(proxy_resize.mutex);
      proxy_resize.pending = true;
      proxy_present_test_pending.store(true);
      return;
    }

    if (width == 0u) {
      width = (sc_desc.Width != 0u ? sc_desc.Width : last_width);
    }
    if (height == 0u) {
      height = (sc_desc.Height != 0u ? sc_desc.Height : last_height);
    }
    if (width == 0u || height == 0u) {
      reshade::log::message(reshade::log::level::warning,
                            "utils::device_proxy::OnPresent(skip resize: invalid target size)");
      const std::unique_lock lock(proxy_resize.mutex);
      proxy_resize.pending = true;
      proxy_present_test_pending.store(true);
      return;
    }
    NotifySelectedBeforeReset();
    DispatchCallbacks<ProxyVoidCallback, &SharedData::before_reset_callbacks>();

    if (proxy_device_reshade != nullptr) {
      DestroyPresentRecordings(proxy_device_reshade);
      DestroyProxyDeviceResources(proxy_device_reshade);
    }
    last_device_proxy_shared_resource = {0u};

    const HRESULT resize_hr =
        proxy_swap_chain->ResizeBuffers(GetProxyBufferCount(host_back_buffer_count.value_or(0u)), width, height, sc_desc.Format, sc_desc.Flags);
    if (FAILED(resize_hr)) {
      std::stringstream s;
      s << "utils::device_proxy::OnPresent(ResizeBuffers failed: hr=0x";
      s << std::hex << static_cast<uint32_t>(resize_hr) << std::dec;
      s << ", size=" << width << "x" << height;
      s << ", format=" << sc_desc.Format;
      s << ", flags=0x" << std::hex << sc_desc.Flags << std::dec << ")";
      reshade::log::message(reshade::log::level::warning, s.str().c_str());
      const std::unique_lock lock(proxy_resize.mutex);
      proxy_resize.pending = true;
      proxy_present_test_pending.store(true);
      return;
    }

    BOOL fullscreen = FALSE;
    if (SUCCEEDED(proxy_swap_chain->GetFullscreenState(&fullscreen, nullptr)) && (fullscreen != FALSE)) {
      proxy_swap_chain->Present(0, DXGI_PRESENT_RESTART);
    }

    proxy_source_size = {static_cast<LONG>(width), static_cast<LONG>(height)};

    {
      const std::unique_lock lock(proxy_resize.mutex);
      proxy_resize.last_width = width;
      proxy_resize.last_height = height;
    }
    proxy_invalid_call_streak.store(0);
    proxy_present_test_pending.store(true);
  }

  reshade::api::resource swapchain_clone = current_back_buffer;
  std::shared_ptr<ProxySharedResourceRecord> shared_pair_lease;
  ProxySharedResourceSource shared_resource_source = {
      .device = device,
      .transport_desc = host_resource_desc,
      .initial_state = reshade::api::resource_usage::general,
  };
  if (const auto source = GetSelectedSwapchainHandler().source; source != nullptr
      && !source(queue, swapchain, current_back_buffer, &shared_resource_source, &swapchain_clone)) {
    return;
  }
  if (shared_resource_source.transport_desc.type == reshade::api::resource_type::surface) {
    shared_resource_source.transport_desc.type = reshade::api::resource_type::texture_2d;
  }
  shared_resource_source.transport_desc.heap = reshade::api::memory_heap::gpu_only;
  shared_resource_source.transport_desc.usage = reshade::api::resource_usage::copy_source
                                            | reshade::api::resource_usage::copy_dest;
  if (device->get_api() == reshade::api::device_api::d3d9) {
    renodx::utils::bitwise::SetFlag(&shared_resource_source.transport_desc.usage, reshade::api::resource_usage::render_target);
  }
  shared_resource_source.transport_desc.flags = reshade::api::resource_flags::none;
  if (device->get_api() == reshade::api::device_api::d3d9
      && shared_resource_source.transport_desc.texture.format == reshade::api::format::r8g8b8a8_unorm) {
    shared_resource_source.transport_desc.texture.format = reshade::api::format::b8g8r8a8_unorm;
  }
  bool shared_pair_creation_failed = false;
  shared_pair_lease = GetProxySharedResource(
      shared_resource_source, swapchain_clone, hwnd, &shared_pair_creation_failed);
  if (shared_pair_lease == nullptr) {
    if (shared_pair_creation_failed) {
      DisableProxyCreation();
      reshade::log::message(
          reshade::log::level::error,
          "utils::device_proxy::OnPresent(shared intermediate creation failed; disabling proxy creation retries)");
    }
    return;
  }

#ifndef NDEBUG
  static std::atomic_uint64_t diagnostic_transfer_count = 0;
  const auto diagnostic_transfer = diagnostic_transfer_count.fetch_add(1, std::memory_order_relaxed);
  const bool diagnostic_transfer_sample = diagnostic_transfer < 8 || diagnostic_transfer % 600 == 0;
  if (diagnostic_transfer_sample) {
    reshade::log::message(reshade::log::level::info,
                          std::format("ProxyTrace transfer begin: frame={} api=0x{:x} backbuffer=0x{:x} clone=0x{:x} host_shared=0x{:x} proxy_shared=0x{:x} clone_setup={} rtv_rewrite={}",
                                      diagnostic_transfer, static_cast<uint32_t>(device->get_api()), current_back_buffer.handle,
                                      swapchain_clone.handle, shared_pair_lease->pair.host_shared_resource.handle,
                                      shared_pair_lease->pair.proxy_shared_resource.handle, false, false)
                              .c_str());
  }
#endif
  {
    if (proxy_output_fences == nullptr) {
      auto* composition_queue = proxy_composition_queue.load(std::memory_order_acquire);
      assert(composition_queue != nullptr);
      try {
        auto candidate = std::make_unique<ProxyGPUFencePair>(device, shared_pair_lease->pair.proxy_device);
        // Open both imports before publishing a pair used by dependent work.
        if (!gpu_fence::QueueWait(composition_queue, candidate->host.get(), 0)
            || !gpu_fence::QueueWait(queue, candidate->proxy.get(), 0)) {
          reshade::log::message(reshade::log::level::error,
                                "utils::device_proxy::OnPresent(required cross-device GPU fence import failed)");
          assert(false && "Required cross-device GPU fence import failed");
          SetProxyRemovePending(true);
          return;
        }
        proxy_output_fences = std::move(candidate);
      } catch (const std::exception& error) {
        reshade::log::message(reshade::log::level::error, error.what());
        assert(false && "Required proxy GPU fence initialization failed");
        SetProxyRemovePending(true);
        return;
      }
    }
    if (!proxy_output_fences->WaitForProxy(queue)) {
      SetProxyRemovePending(true);
      return;
    }
  }
  bool copied_presentation_source = false;
  if (custom_command_list::Supports(device->get_api())) {
    queue->flush_immediate_command_list();
    if (auto* recording = acquire_present_recording(queue); recording != nullptr) {
      auto* commands = (recording->commands12 != nullptr ? recording->commands12.get() : recording->commands11.get());
      for (const auto resource : {swapchain_clone, shared_pair_lease->pair.host_shared_resource}) {
        auto* native = reinterpret_cast<IUnknown*>(static_cast<uintptr_t>(resource.handle));
        native->AddRef();
        recording->resources.push_back(native);
      }
      if (device->get_api() == reshade::api::device_api::d3d12) {
        commands->barrier(swapchain_clone, reshade::api::resource_usage::present,
                          reshade::api::resource_usage::copy_source);
        commands->barrier(shared_pair_lease->pair.host_shared_resource,
                          reshade::api::resource_usage::general, reshade::api::resource_usage::copy_dest);
      }
      commands->copy_resource(swapchain_clone, shared_pair_lease->pair.host_shared_resource);
      if (device->get_api() == reshade::api::device_api::d3d12) {
        commands->barrier(swapchain_clone, reshade::api::resource_usage::copy_source,
                          reshade::api::resource_usage::present);
        commands->barrier(shared_pair_lease->pair.host_shared_resource,
                          reshade::api::resource_usage::copy_dest, reshade::api::resource_usage::general);
      }
      copied_presentation_source = submit_present_recording(recording);
    }
  } else if (device->get_api() == reshade::api::device_api::d3d9) {
    const auto acquire_surface = [](reshade::api::resource resource) -> IDirect3DSurface9* {
      auto* object = reinterpret_cast<IDirect3DResource9*>(static_cast<uintptr_t>(resource.handle));
      IDirect3DSurface9* surface = nullptr;
      switch (object->GetType()) {
        case D3DRTYPE_SURFACE:
          surface = static_cast<IDirect3DSurface9*>(object);
          surface->AddRef();
          break;
        case D3DRTYPE_TEXTURE:
          if (FAILED(static_cast<IDirect3DTexture9*>(object)->GetSurfaceLevel(0u, &surface))) return nullptr;
          break;
        default:
          break;
      }
      return surface;
    };
    const auto release_surface = [](IDirect3DSurface9* surface) { surface->Release(); };
    const std::unique_ptr<IDirect3DSurface9, decltype(release_surface)> source_surface(acquire_surface(swapchain_clone));
    const std::unique_ptr<IDirect3DSurface9, decltype(release_surface)> destination_surface(
        acquire_surface(shared_pair_lease->pair.host_shared_resource));
    if (source_surface != nullptr && destination_surface != nullptr) {
      // ReShade's copy_resource discards the native result required by presentation.
      copied_presentation_source = SUCCEEDED(
          reinterpret_cast<IDirect3DDevice9*>(static_cast<uintptr_t>(device->get_native()))->StretchRect(source_surface.get(), nullptr, destination_surface.get(), nullptr, D3DTEXF_NONE));
    }
  } else {
    queue->get_immediate_command_list()->copy_resource(swapchain_clone, shared_pair_lease->pair.host_shared_resource);
    copied_presentation_source = true;
  }
  assert(copied_presentation_source);
  if (!copied_presentation_source) {
    SetProxyRemovePending(true);
    return;
  }

  queue->flush_immediate_command_list();
  {
    auto* composition_queue = proxy_composition_queue.load(std::memory_order_acquire);
    assert(composition_queue != nullptr);
    if (!proxy_output_fences->PublishHost(queue, composition_queue)) {
      SetProxyRemovePending(true);
      return;
    }
  }

  // Publish the shared resource handoff for proxy consumption.
  last_device_proxy_shared_resource =
      shared_pair_lease->pair.proxy_shared_resource;
#ifndef NDEBUG
  if (diagnostic_transfer_sample) {
    reshade::log::message(reshade::log::level::info,
                          std::format("ProxyTrace transfer published: frame={}", diagnostic_transfer).c_str());
  }
#endif
  UINT present_flags =
      (proxy_swap_chain == nullptr ? 0u : proxy_present_flags.load());
  if (proxy_swap_chain != nullptr
      && output_configuration.proxy_device_target == reshade::api::device_api::d3d11
      && proxy_present_test_pending.load()
      && present_flags != 0u) {
    is_testing_proxy_present = true;
    const HRESULT test_hr = proxy_swap_chain->Present(0, DXGI_PRESENT_TEST);
    is_testing_proxy_present = false;
    if (FAILED(test_hr)) {
      const uint32_t streak = proxy_invalid_call_streak.fetch_add(1) + 1;
      if (streak == 1u || streak == 4u) {
        std::stringstream s;
        s << "utils::device_proxy::OnPresent(Proxy Present TEST failed: hr=0x";
        s << std::hex << static_cast<uint32_t>(test_hr) << std::dec;
        s << ", flags=0x" << std::hex << present_flags << std::dec;
        s << ", streak=" << streak << ")";
        reshade::log::message(reshade::log::level::warning, s.str().c_str());
      }

      // Avoid an endless TEST-fail loop after reset/transition; force normal
      // recovery path once the transient state does not clear quickly.
      if (streak >= 4u) {
        {
          const std::unique_lock lock(proxy_resize.mutex);
          proxy_resize.pending = true;
        }
        proxy_present_test_pending.store(false);
        reshade::log::message(reshade::log::level::warning,
                              "utils::device_proxy::OnPresent(promoting TEST failure to resize recovery)");
      }
      return;
    }

    proxy_invalid_call_streak.store(0);
    proxy_present_test_pending.store(false);
  }

  if (output_configuration.proxy_device_target == reshade::api::device_api::d3d12) {
    auto* const proxy_queue = proxy_composition_queue.load(std::memory_order_acquire);
    auto* const proxy_swapchain = proxy_swapchain_reshade.load(std::memory_order_acquire);
    if (proxy_queue != nullptr
        && proxy_device_reshade != nullptr
        && proxy_swapchain != nullptr
        && !proxy_render_in_progress.exchange(true, std::memory_order_acq_rel)) {
      const bool composed = present_proxy_device(proxy_device_reshade, proxy_queue, proxy_swapchain);
      proxy_render_in_progress.store(false, std::memory_order_release);
      if (!composed) return;
    }
  }
  if (proxy_swap_chain == nullptr) return;
  if (device->get_api() == reshade::api::device_api::d3d9) {
    SIZE desired = {static_cast<LONG>(host_resource_desc.texture.width), static_cast<LONG>(host_resource_desc.texture.height)};
    if (source_rect != nullptr && dest_rect == nullptr && source_rect->left == 0 && source_rect->top == 0) {
      desired = {source_rect->right, source_rect->bottom};
    }
    if (desired.cx != proxy_source_size.cx || desired.cy != proxy_source_size.cy) {
      IDXGISwapChain2* chain = nullptr;
      HRESULT hr = proxy_swap_chain->QueryInterface(IID_PPV_ARGS(&chain));
      if (SUCCEEDED(hr)) {
        hr = chain->SetSourceSize(desired.cx, desired.cy);
        chain->Release();
      }
      if (FAILED(hr)) {
        log::e("utils::device_proxy::OnPresent(failed to apply source size ", desired.cx, "x", desired.cy, ", hr=", log::AsHex(hr), ")");
        assert(SUCCEEDED(hr));
        return;
      }
      proxy_source_size = desired;
    }
  }
#ifndef NDEBUG
  static std::atomic_uint64_t diagnostic_present_count = 0;
  const auto diagnostic_frame = diagnostic_present_count.fetch_add(1, std::memory_order_relaxed);
  const bool diagnostic_sample = diagnostic_frame < 8 || diagnostic_frame % 600 == 0;
  const auto diagnostic_start = GetTickCount64();
  if (diagnostic_sample) {
    reshade::log::message(reshade::log::level::info,
                          std::format("ProxyTrace Present begin: frame={} flags=0x{:x}", diagnostic_frame, present_flags).c_str());
  }
#endif
  const HRESULT present_hr = proxy_swap_chain->Present(0, present_flags);
  if (SUCCEEDED(present_hr)) {
    host_runtime_warning_back_buffer.store(current_back_buffer.handle, std::memory_order_release);
  }
#ifndef NDEBUG
  if (diagnostic_sample) {
    reshade::log::message(reshade::log::level::info,
                          std::format("ProxyTrace Present return: frame={} hr=0x{:x} elapsed_ms={}",
                                      diagnostic_frame, static_cast<uint32_t>(present_hr), GetTickCount64() - diagnostic_start)
                              .c_str());
  }
#endif
  const auto& presented_handler = GetSelectedSwapchainHandler();
  if (presented_handler.notify_after_present != nullptr) {
    presented_handler.notify_after_present(presented_handler.context);
  }
  DispatchCallbacks<ProxyVoidCallback, &SharedData::after_present_callbacks>();
  if (FAILED(present_hr)) {
    if (present_hr == DXGI_ERROR_INVALID_CALL) {
      const uint32_t streak = proxy_invalid_call_streak.fetch_add(1) + 1;
      if (streak >= 2u) {
        {
          const std::unique_lock lock(proxy_resize.mutex);
          proxy_resize.pending = true;
        }
        proxy_present_test_pending.store(true);
        reshade::log::message(reshade::log::level::warning,
                              "utils::device_proxy::OnPresent(schedule resize recovery after invalid-call)");
      }
    } else if (present_hr == E_ABORT) {
      DisableProxyCreation();
      reshade::log::message(
          reshade::log::level::error,
          "utils::device_proxy::OnPresent(fatal proxy wrapper abort; scheduling teardown and disabling recreation)");
    } else if (present_hr == DXGI_ERROR_DEVICE_REMOVED || present_hr == DXGI_ERROR_DEVICE_RESET) {
      // Device loss is fatal to proxy rendering; recovery would require a new device.
      DisableProxyCreation();
      reshade::log::message(
          reshade::log::level::error,
          "utils::device_proxy::OnPresent(proxy device lost; scheduling teardown and disabling recreation)");
    }
    std::stringstream s;
    s << "utils::device_proxy::OnPresent(Proxy Present failed: hr=0x";
    s << std::hex << static_cast<uint32_t>(present_hr) << std::dec;
    s << ", flags=0x" << std::hex << present_flags << std::dec << ")";
    reshade::log::message(reshade::log::level::error, s.str().c_str());
  } else {
    proxy_invalid_call_streak.store(0);
  }
}

static void Use(DWORD fdw_reason) {
  if (fdw_reason == DLL_PROCESS_ATTACH) {
    if (!gpu_fence::Use(fdw_reason)) {
      reshade::log::message(reshade::log::level::error, "utils::device_proxy failed to register GPU fence discovery");
      assert(false && "GPU fence lifecycle registration failed");
      return;
    }
    custom_command_list::Use(fdw_reason);
    renodx::utils::resource::Use(fdw_reason);

        if (shared.RegisterModule([](SharedData& data) {
          const std::unique_lock lock(data.backend_mutex);
          if (use_device_proxy) {
            data.control_state.use_device_proxy = true;
            // Feature requirements are coalesced for the process lifetime.
            // All enabled consumers must select the same proxy device target;
            // mixed D3D11 and D3D12 targets are unsupported.
            data.device_proxy_features.fetch_or(
                device_proxy_features,
                std::memory_order_release);
          }
          if (target_format != reshade::api::format::unknown) {
            data.output_configuration.target_format = target_format;
          }
          if (target_color_space != reshade::api::color_space::unknown) {
            data.output_configuration.target_color_space = target_color_space;
          }
          if (target_intermediate_format != reshade::api::format::unknown) {
            data.output_configuration.target_intermediate_format = target_intermediate_format;
          }
          if (proxy_device_target != reshade::api::device_api::d3d11) {
            data.output_configuration.proxy_device_target = proxy_device_target;
          }
          if (local_proxy_same_hwnd_non_flip_bootstrap) {
            data.output_configuration.proxy_same_hwnd_non_flip_bootstrap = true;
          }
          if (use_device_proxy
              || target_format != reshade::api::format::unknown
              || target_color_space != reshade::api::color_space::unknown
              || target_intermediate_format != reshade::api::format::unknown
              || proxy_device_target != reshade::api::device_api::d3d11
              || local_proxy_same_hwnd_non_flip_bootstrap) {
            data.settings_dirty = true;
          }
        })) {
      reshade::log::message(reshade::log::level::info, "utils::device_proxy attached.");
    }
    if (local_swapchain_handler != nullptr && !RegisterSwapchainHandler(local_swapchain_handler, local_output_override)) {
      log::e("utils::device_proxy: module swapchain handler registration rejected");
    }
    renodx::utils::device_upgrade::Use(fdw_reason);
    shared.RegisterCallback(&SharedData::shared_resource_callbacks, &OnAccessProxySharedResource);
    shared.RegisterCallback(&SharedData::release_shared_resource_callbacks, &OnReleaseProxySharedResource);
    shared.RegisterEvent<reshade::addon_event::init_device>(OnInitDevice);
    shared.RegisterEvent<reshade::addon_event::destroy_device>(OnDestroyDevice);
    shared.RegisterEvent<reshade::addon_event::init_command_queue>(OnInitCommandQueue);
    shared.RegisterEvent<reshade::addon_event::destroy_command_queue>(OnDestroyCommandQueue);
    shared.RegisterEvent<reshade::addon_event::init_swapchain>(OnInitSwapchain);
    shared.RegisterEvent<reshade::addon_event::destroy_swapchain>(OnDestroySwapchain);
    shared.RegisterEvent<reshade::addon_event::set_fullscreen_state>(OnSetFullscreenState);
    shared.RegisterEvent<reshade::addon_event::present>(OnPresent);
    shared.RegisterEvent<reshade::addon_event::reshade_present>(OnReShadePresent);

    renodx::utils::resource::RegisterOnDestroyResourceInfoCallback(&OnDestroyTrackedResourceInfo);
    renodx::utils::resource::RegisterOnAfterDestroyCallback(&OnAfterDestroyTrackedResourceInfo);
    return;
  }

  if (fdw_reason != DLL_PROCESS_DETACH) return;

  // Backend ownership is module-local; election cannot transfer its native state.
  if (shared.IsEventHandler()) {
    shared.data->selected_host_swapchain.store(nullptr, std::memory_order_release);
    DestroyProxyBackend();
  }

  // Consumers retire their passes before Use(DLL_PROCESS_DETACH). Withdraw callbacks owned
  // by this module before detaching their utility dependencies.
  UnregisterSwapchainHandler(local_swapchain_handler);
  shared.UnregisterCallback(&SharedData::shared_resource_callbacks, &OnAccessProxySharedResource);
  shared.UnregisterCallback(&SharedData::release_shared_resource_callbacks, &OnReleaseProxySharedResource);
  shared.UnregisterEvent<reshade::addon_event::init_device>(OnInitDevice);
  shared.UnregisterEvent<reshade::addon_event::destroy_device>(OnDestroyDevice);
  shared.UnregisterEvent<reshade::addon_event::init_command_queue>(OnInitCommandQueue);
  shared.UnregisterEvent<reshade::addon_event::destroy_command_queue>(OnDestroyCommandQueue);
  shared.UnregisterEvent<reshade::addon_event::init_swapchain>(OnInitSwapchain);
  shared.UnregisterEvent<reshade::addon_event::destroy_swapchain>(OnDestroySwapchain);
  shared.UnregisterEvent<reshade::addon_event::set_fullscreen_state>(OnSetFullscreenState);
  shared.UnregisterEvent<reshade::addon_event::present>(OnPresent);
  shared.UnregisterEvent<reshade::addon_event::reshade_present>(OnReShadePresent);
  renodx::utils::resource::UnregisterOnDestroyResourceInfoCallback(&OnDestroyTrackedResourceInfo);
  renodx::utils::resource::UnregisterOnAfterDestroyCallback(&OnAfterDestroyTrackedResourceInfo);
  shared.UnregisterModule();

  // Recordings own custom command lists and GPU fences; retire them before
  // custom_command_list and gpu_fence detach.
  std::vector<reshade::api::device*> recording_devices;
  present_recordings.for_each([&](const auto& entry) {
    const auto& [device, recordings] = entry;
    recording_devices.push_back(device);
  });
  for (auto* device : recording_devices) {
    DestroyPresentRecordings(device);
  }
  proxy_output_fences.reset();

  renodx::utils::device_upgrade::Use(fdw_reason);
  renodx::utils::resource::Use(fdw_reason);
  custom_command_list::Use(fdw_reason);
  gpu_fence::Use(fdw_reason);
}

}  // namespace renodx::utils::device_proxy

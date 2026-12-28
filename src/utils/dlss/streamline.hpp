/*
 * Copyright (C) 2025 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d10_1.h>
#include <d3d11.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <Windows.h>
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <exception>
#include <filesystem>
#include <memory>
#include <mutex>
#include <ranges>
#include <shared_mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <sl.h>

#include <include/reshade.hpp>

#include "../cross_addon.hpp"
#include "../detour.hpp"
#include "../log.hpp"
#include "../platform.hpp"
#include "../resource.hpp"
#include "./streamline_constants.hpp"
#include "./streamline_evaluation.hpp"
#include "./streamline_outer_swapchain.hpp"
#include "./streamline_resource_tag_replacement.hpp"

namespace renodx::utils::dlss::streamline {

struct __declspec(uuid("97dd2a31-6b57-49be-9413-63e84be5ad20")) SwapchainData final : IUnknown {
  mutable std::shared_mutex mutex;
  std::atomic_ulong references = 1;
  IUnknown* swapchain_owner = nullptr;
  DXGI_COLOR_SPACE_TYPE color_space = DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709;
  reshade::api::device_api swapchain_owner_api = static_cast<reshade::api::device_api>(0);

  explicit SwapchainData(IUnknown* owner) {
    // DXGI can retain this private-data interface after the creating add-on detaches.
    static const bool MODULE_PINNED = utils::platform::PinModule(*reinterpret_cast<void**>(this));
    if (!MODULE_PINNED) std::terminate();
    SetOwner(owner);
  }

  void SetOwner(IUnknown* owner) {
    if (owner != nullptr) {
      owner->AddRef();
    }
    auto api = static_cast<reshade::api::device_api>(0);
    ID3D12CommandQueue* d3d12_queue = nullptr;
    ID3D11Device* d3d11_device = nullptr;
    ID3D10Device* d3d10_device = nullptr;
    if (owner != nullptr && SUCCEEDED(owner->QueryInterface(IID_PPV_ARGS(&d3d12_queue)))) {
      api = reshade::api::device_api::d3d12;
      d3d12_queue->Release();
    } else if (owner != nullptr
               && SUCCEEDED(owner->QueryInterface(IID_PPV_ARGS(&d3d11_device)))) {
      api = reshade::api::device_api::d3d11;
      d3d11_device->Release();
    } else if (owner != nullptr
               && SUCCEEDED(owner->QueryInterface(IID_PPV_ARGS(&d3d10_device)))) {
      api = reshade::api::device_api::d3d10;
      d3d10_device->Release();
    }
    IUnknown* previous = nullptr;
    {
      const std::unique_lock lock(mutex);
      previous = swapchain_owner;
      swapchain_owner = owner;
      swapchain_owner_api = api;
    }
    if (previous != nullptr) previous->Release();
  }

  IUnknown* GetOwner(reshade::api::device_api expected_api) const {
    const std::shared_lock lock(mutex);
    if (swapchain_owner_api != expected_api || swapchain_owner == nullptr) return nullptr;
    swapchain_owner->AddRef();
    return swapchain_owner;
  }

  bool HasOwner() const {
    const std::shared_lock lock(mutex);
    return swapchain_owner != nullptr;
  }

  DXGI_COLOR_SPACE_TYPE GetColorSpace() const {
    const std::shared_lock lock(mutex);
    return color_space;
  }

  void SetColorSpace(DXGI_COLOR_SPACE_TYPE value) {
    const std::unique_lock lock(mutex);
    color_space = value;
  }

  ~SwapchainData() {
    if (swapchain_owner != nullptr) {
      swapchain_owner->Release();
    }
  }

  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** object) override {
    if (object == nullptr) return E_POINTER;
    if (iid != IID_IUnknown && iid != __uuidof(SwapchainData)) {
      *object = nullptr;
      return E_NOINTERFACE;
    }
    *object = this;
    AddRef();
    return S_OK;
  }

  ULONG STDMETHODCALLTYPE AddRef() override { return ++references; }
  ULONG STDMETHODCALLTYPE Release() override {
    const ULONG remaining = --references;
    if (remaining == 0) {
      delete this;
    }
    return remaining;
  }
};

}  // namespace renodx::utils::dlss::streamline

namespace renodx::utils::dlss::streamline::internal::swapchain {

// Per-module interception and game-facing swapchain wrapping.
// Called after Streamline's GetBuffer succeeds. 'returned' initially contains
// the owned original result. A callback may replace it with another owned
// requested interface. Returning false stops callback dispatch.
using BufferCallback = bool (*)(IDXGISwapChain*, UINT, REFIID, IUnknown*, IUnknown** returned);
using BeforeResizeCallback = HRESULT (*)(IDXGISwapChain*);
using CreateFormatCallback = DXGI_FORMAT (*)(DXGI_FORMAT);

// Only interposer-owned factory/swapchain methods enter this scope. Downstream
// ReShade initialization runs inside it, before the outer object is returned.
static thread_local uint32_t swapchain_creation_depth = 0;
using SwapchainPairs = cross_addon::parallel_flat_hash_map<IDXGISwapChain*, reshade::api::swapchain*, std::shared_mutex>;
using VulkanSwapchainPairs = cross_addon::parallel_flat_hash_map<uint64_t, reshade::api::swapchain*, std::shared_mutex>;
static SwapchainPairs local_swapchain_pairs;
static VulkanSwapchainPairs local_vulkan_swapchain_pairs;
static SwapchainPairs* swapchain_pairs = &local_swapchain_pairs;
static VulkanSwapchainPairs* vulkan_swapchain_pairs = &local_vulkan_swapchain_pairs;
static OuterSwapchainDispatch local_outer_swapchain_dispatch;
static OuterSwapchainDispatch* outer_swapchain_dispatch = &local_outer_swapchain_dispatch;
struct NativePresentAssociation {
  OuterSwapchain* wrapper = nullptr;
  std::array<void*, 2> targets;
  bool reported = false;
};
static cross_addon::parallel_flat_hash_map<IDXGISwapChain*, NativePresentAssociation, std::shared_mutex>
  local_native_present_associations;
// Like the pinned wrapper dispatch, cleanup must keep using process-shared
// storage after the creating add-on detaches. Do not reset this to the fallback.
static decltype(local_native_present_associations)* native_present_associations = &local_native_present_associations;
static thread_local IDXGISwapChain* active_present_wrapper = nullptr;
struct ActivePresentScope {
  IDXGISwapChain* previous = active_present_wrapper;
  OuterSwapchain* wrapper;
  bool nested;
  explicit ActivePresentScope(OuterSwapchain* wrapper)
      : wrapper(wrapper), nested(wrapper->active_presents.fetch_add(1u, std::memory_order_acq_rel) != 0u) {
    active_present_wrapper = wrapper;
  }
  ~ActivePresentScope() {
    active_present_wrapper = previous;
    wrapper->active_presents.fetch_sub(1u, std::memory_order_acq_rel);
  }
  ActivePresentScope(const ActivePresentScope&) = delete;
  ActivePresentScope& operator=(const ActivePresentScope&) = delete;
};
static thread_local reshade::api::swapchain** creating_reshade_swapchain = nullptr;
struct SwapchainCreationScope {
  reshade::api::swapchain* reshade_swapchain = nullptr;
  reshade::api::swapchain** previous = creating_reshade_swapchain;
  SwapchainCreationScope() {
    ++swapchain_creation_depth;
    creating_reshade_swapchain = &reshade_swapchain;
  }
  ~SwapchainCreationScope() {
    creating_reshade_swapchain = previous;
    if (previous != nullptr && reshade_swapchain != nullptr) {
      assert(*previous == nullptr || *previous == reshade_swapchain);
      *previous = reshade_swapchain;
    }
    --swapchain_creation_depth;
  }
  SwapchainCreationScope(const SwapchainCreationScope&) = delete;
  SwapchainCreationScope& operator=(const SwapchainCreationScope&) = delete;
};

// Borrowed parameters are valid only during the callback. Entry has no result yet.
using PresentCallback = bool (*)(IDXGISwapChain*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*, bool, bool, HRESULT);
// One output compositor may claim this invocation. Keep its counter alive even
// if a callback resizes the chain before Present returns.
struct GameFacingPresentScope {
  std::shared_ptr<std::atomic_uint32_t> conversions;
  ~GameFacingPresentScope() {
    if (conversions) conversions->fetch_sub(1u, std::memory_order_release);
  }
  GameFacingPresentScope() = default;
  GameFacingPresentScope(const GameFacingPresentScope&) = delete;
  GameFacingPresentScope& operator=(const GameFacingPresentScope&) = delete;
};
using GameFacingPresentCallback = bool (*)(IDXGISwapChain*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*, bool, bool, HRESULT, GameFacingPresentScope*);

struct HookStatus {
  bool diagnostics_enabled = false;
  bool interposer_loaded = false;
  bool factory_hooked = false;
  bool swapchain_present_hooked = false;
  bool swapchain_present1_hooked = false;
  uint64_t observed_reshade_swapchains = 0u;
  uint64_t interposer_reshade_swapchains = 0u;
  uint64_t present_calls = 0u;
  uint64_t present1_calls = 0u;
};

struct StartupTopologyStatus {
  bool initialized = false;
  bool interposer_loaded_at_startup = false;
  bool interposer_loaded = false;
  bool reshade_hook_streamline_configured = false;
  bool reshade_hook_streamline_effective = false;
  bool streamline_absent_at_addon_start = false;
  bool reshade_hooks_streamline = false;
  uintptr_t reshade_module = 0u;
  uintptr_t interposer_module = 0u;
  bool reshade_module_supports_hook_streamline = false;
  bool reshade_streamline_hook_installed = false;
  bool reshade_is_dxgi_proxy = false;
  bool initial_factory_creation_observable = false;
};

struct InfrastructureState {
  mutable std::shared_mutex mutex;
  bool factory_hooked = false;
  uint64_t observed_devices = 0u;
  uint64_t interposer_devices = 0u;
  uint64_t observed_queues = 0u;
  uint64_t observed_reshade_swapchains = 0u;
  uint64_t interposer_reshade_swapchains = 0u;
  uint64_t streamline_present_calls = 0u;
  uint64_t streamline_present1_calls = 0u;
  uint64_t reshade_present_events = 0u;
  uint64_t observation_sequence = 0u;
  uint64_t latest_streamline_present_before_sequence = 0u;
  uint64_t latest_streamline_present_after_sequence = 0u;
  uint64_t latest_reshade_present_sequence = 0u;
  uintptr_t latest_device = 0u;
  uintptr_t latest_queue = 0u;
  uintptr_t latest_streamline_present_swapchain = 0u;
  uintptr_t latest_reshade_present_swapchain = 0u;
  uintptr_t latest_reshade_present_queue = 0u;
  StartupTopologyStatus topology;
  std::atomic_bool diagnostics_enabled = false;
};
static InfrastructureState local_infrastructure_state;
static InfrastructureState* infrastructure_state = &local_infrastructure_state;

static SwapchainData* GetSwapchainData(IDXGISwapChain* swapchain) {
  SwapchainData* data = nullptr;
  UINT size = sizeof(data);
  if (swapchain != nullptr
      && SUCCEEDED(swapchain->GetPrivateData(__uuidof(SwapchainData), &size, &data))) {
    return data;
  }
  return nullptr;
}

static HRESULT SetSwapchainOwner(IDXGISwapChain* swapchain, IUnknown* owner) {
  if (swapchain == nullptr) return E_INVALIDARG;
  auto* data = GetSwapchainData(swapchain);
  if (data == nullptr) {
    data = new SwapchainData(owner);
    const HRESULT result = swapchain->SetPrivateDataInterface(__uuidof(SwapchainData), data);
    data->Release();
    return result;
  }
  data->SetOwner(owner);
  data->Release();
  return S_OK;
}

namespace internal {

// The final argument identifies our concrete outer entry, not wrapper topology
// inferred from an extracted interface or the calling thread.
using PresentDispatchCallback = bool (*)(IDXGISwapChain*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*, bool, bool, HRESULT, GameFacingPresentScope*);
static std::atomic<PresentDispatchCallback> present_callback = nullptr;
static std::shared_mutex hook_mutex;

static bool IsReShadeHookingInterposer(HMODULE reshade_module, HMODULE interposer_module) {
  if (reshade_module == nullptr || interposer_module == nullptr) return false;
  constexpr std::array export_names = {
      "CreateDXGIFactory", "CreateDXGIFactory1", "CreateDXGIFactory2", "D3D12CreateDevice"};
  HANDLE process = GetCurrentProcess();
  for (const char* export_name : export_names) {
    const auto* address = reinterpret_cast<const uint8_t*>(GetProcAddress(interposer_module, export_name));
    for (uint32_t depth = 0u; address != nullptr && depth != 4u; ++depth) {
      std::array<uint8_t, 6u> instruction = {};
      SIZE_T bytes_read = 0u;
      if (ReadProcessMemory(process, address, instruction.data(), instruction.size(), &bytes_read) == FALSE
          || bytes_read != instruction.size()) {
        address = nullptr;
        break;
      }
      if (instruction[0u] == 0xE9u) {
        int32_t displacement = 0;
        std::memcpy(&displacement, instruction.data() + 1u, sizeof(displacement));
        address += 5 + displacement;
        continue;
      }
      if (instruction[0u] == 0xFFu && instruction[1u] == 0x25u) {
        int32_t displacement = 0;
        std::memcpy(&displacement, instruction.data() + 2u, sizeof(displacement));
        const void* target_slot = address + 6 + displacement;
        bytes_read = 0u;
        if (ReadProcessMemory(process, target_slot, &address, sizeof(address), &bytes_read) == FALSE
            || bytes_read != sizeof(address)) {
          address = nullptr;
          break;
        }
        continue;
      }
      break;
    }
    HMODULE owner = nullptr;
    if (address != nullptr
        && GetModuleHandleExW(
               GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
               reinterpret_cast<LPCWSTR>(address), &owner)
               != FALSE
        && owner == reshade_module) {
      return true;
    }
  }
  return false;
}

using CreateSwapChain = HRESULT(STDMETHODCALLTYPE*)(IDXGIFactory*, IUnknown*, DXGI_SWAP_CHAIN_DESC*, IDXGISwapChain**);
using CreateSwapChainForHwnd = HRESULT(STDMETHODCALLTYPE*)(IDXGIFactory2*, IUnknown*, HWND,
                                                           const DXGI_SWAP_CHAIN_DESC1*, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC*, IDXGIOutput*, IDXGISwapChain1**);
using CreateSwapChainForComposition = HRESULT(STDMETHODCALLTYPE*)(IDXGIFactory2*, IUnknown*,
                                                                  const DXGI_SWAP_CHAIN_DESC1*, IDXGIOutput*, IDXGISwapChain1**);

static BufferCallback buffer_callback = nullptr;
static BeforeResizeCallback before_resize_callback = nullptr;
static std::atomic<CreateFormatCallback> create_format_callback = nullptr;
static std::atomic_bool track_back_buffers = false;
static HMODULE interposer = nullptr;
static std::string selected_interposer_path;

static HMODULE GetSelectedInterposer() {
  return selected_interposer_path.empty() ? nullptr : GetModuleHandleA(selected_interposer_path.c_str());
}
static sl::Result (*real_upgrade_interface)(void**) = nullptr;
static bool (*real_upgrade_interface_v1)(void**, void*) = nullptr;
static bool v1_interposer = false;
static std::atomic_bool wrap_outer_swapchains = true;
static CreateSwapChain real_create_swapchain = nullptr;
static CreateSwapChainForHwnd real_create_swapchain_for_hwnd = nullptr;
// A retained factory and its upgraded proxy may have distinct method implementations.
// The first slot is whichever implementation is discovered first, not necessarily the retained factory.
static CreateSwapChainForHwnd real_create_swapchain_for_hwnd_distinct_implementation = nullptr;
static void* hwnd_hook_target = nullptr;
static void* hwnd_distinct_implementation_hook_target = nullptr;
static CreateSwapChainForComposition real_create_swapchain_for_composition = nullptr;

static bool IsInterposerObject(IUnknown* object) {
  HMODULE module = nullptr;
  return object != nullptr && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(*reinterpret_cast<void***>(object)), &module) != FALSE
         && module == interposer;
}

static void ObserveDevice(IUnknown* object) {
  if (object == nullptr) return;
  ID3D12Device* device = nullptr;
  if (FAILED(object->QueryInterface(IID_PPV_ARGS(&device)))) return;
  const bool interposer_owned = IsInterposerObject(device);
  {
    const std::unique_lock lock(infrastructure_state->mutex);
    ++infrastructure_state->observed_devices;
    if (interposer_owned) {
      ++infrastructure_state->interposer_devices;
    }
    infrastructure_state->latest_device = reinterpret_cast<uintptr_t>(device);
  }
  {
    std::stringstream message;
    message << "StreamlineList: observed device=" << device
            << " interposer_owned=" << interposer_owned;
    reshade::log::message(reshade::log::level::info, message.str().c_str());
  }
  device->Release();
}

static void ObserveQueueDevice(IUnknown* object) {
  if (object == nullptr) return;
  ID3D12CommandQueue* queue = nullptr;
  if (FAILED(object->QueryInterface(IID_PPV_ARGS(&queue)))) return;
  {
    const std::unique_lock lock(infrastructure_state->mutex);
    ++infrastructure_state->observed_queues;
    infrastructure_state->latest_queue = reinterpret_cast<uintptr_t>(queue);
  }
  ID3D12Device* device = nullptr;
  const HRESULT result = queue->GetDevice(IID_PPV_ARGS(&device));
  std::stringstream message;
  message << "StreamlineList: game creation queue=" << queue << " device=" << device
          << " GetDevice=0x" << std::hex << static_cast<UINT>(result);
  reshade::log::message(reshade::log::level::info, message.str().c_str());
  if (SUCCEEDED(result) && device != nullptr) {
    ObserveDevice(device);
    device->Release();
  }
  queue->Release();
}

static const OuterSwapchainCallbacks* GetOuterSwapchainCallbacks() {
  static const OuterSwapchainCallbacks CALLBACKS = {
      .is_creating_swapchain = []() { return swapchain_creation_depth != 0u; },
      .get_buffer = [](IDXGISwapChain* wrapper, IDXGISwapChain4* outer, UINT index, REFIID iid, void** surface) {
        const HRESULT hr = outer->GetBuffer(index, iid, surface);
        if (SUCCEEDED(hr) && surface != nullptr && *surface != nullptr && buffer_callback != nullptr) {
          auto* original = static_cast<IUnknown*>(*surface);
          auto* returned = original;
          (void)buffer_callback(wrapper, index, iid, original, &returned);
          if (returned != nullptr && returned != original) {
            original->Release();
            *surface = returned;
          }
        }
        return hr; },
      .present = [](IDXGISwapChain* wrapper, IDXGISwapChain4* outer, UINT interval, UINT flags,
                    const DXGI_PRESENT_PARAMETERS* parameters, bool present1) {
        const ActivePresentScope scope(static_cast<OuterSwapchain*>(wrapper));
        const bool diagnostics = infrastructure_state->diagnostics_enabled.load(std::memory_order_relaxed);
#if !defined(NDEBUG)
        constexpr bool ordering = true;
#else
        const bool ordering = diagnostics;
#endif
        if (diagnostics || ordering) {
          const std::unique_lock lock(infrastructure_state->mutex);
          if (diagnostics) {
            if (present1) {
              ++infrastructure_state->streamline_present1_calls;
            } else {
              ++infrastructure_state->streamline_present_calls;
            }
            infrastructure_state->latest_streamline_present_swapchain = reinterpret_cast<uintptr_t>(wrapper);
          }
          if (ordering) {
            infrastructure_state->latest_streamline_present_before_sequence = ++infrastructure_state->observation_sequence;
          }
        }
        const auto callback = present_callback.load(std::memory_order_acquire);
        GameFacingPresentScope game_facing;
        if (callback != nullptr && !callback(wrapper, interval, flags, parameters, present1, false, S_OK, &game_facing)) return S_OK;
        HRESULT hr;
        if (present1) {
          hr = outer->Present1(interval, flags, parameters);
        } else {
          hr = outer->Present(interval, flags);
        }
        if (ordering) {
          const std::unique_lock lock(infrastructure_state->mutex);
          infrastructure_state->latest_streamline_present_after_sequence = ++infrastructure_state->observation_sequence;
        }
        if (callback != nullptr) {
          (void)callback(wrapper, interval, flags, parameters, present1, true, hr, &game_facing);
        }
        return hr; },
      .resize = [](IDXGISwapChain* wrapper, IDXGISwapChain4* outer, UINT count, UINT width,
                   UINT height, DXGI_FORMAT format, UINT flags, const UINT* masks,
                   IUnknown* const* queues, bool resize1) {
        if (before_resize_callback != nullptr) {
          const HRESULT retired = before_resize_callback(wrapper);
          if (FAILED(retired)) return retired;
        }
        const SwapchainCreationScope scope;
        if (const auto callback = create_format_callback.load(std::memory_order_acquire); callback != nullptr) {
          format = callback(format);
        }
        HRESULT hr;
        if (resize1) {
          hr = outer->ResizeBuffers1(count, width, height, format, flags, masks, queues);
        } else {
          hr = outer->ResizeBuffers(count, width, height, format, flags);
        }
        if (SUCCEEDED(hr) && resize1 && queues != nullptr) {
          if (count == 0u) {
            DXGI_SWAP_CHAIN_DESC desc = {};
            if (SUCCEEDED(outer->GetDesc(&desc))) {
              count = desc.BufferCount;
            }
          }
          IUnknown* identity = nullptr;
          ID3D12CommandQueue* queue = nullptr;
          bool single_queue = count != 0u;
          for (UINT i = 0u; i < count && single_queue; ++i) {
            IUnknown* candidate = nullptr;
            if (queues[i] == nullptr || FAILED(queues[i]->QueryInterface(IID_PPV_ARGS(&candidate)))) {
              single_queue = false;
              break;
            }
            if (i == 0u) {
              identity = candidate;
              single_queue = SUCCEEDED(queues[i]->QueryInterface(IID_PPV_ARGS(&queue)));
            } else {
              single_queue = candidate == identity;
              candidate->Release();
            }
          }
          (void)SetSwapchainOwner(outer, single_queue ? queue : nullptr);
          if (queue != nullptr) {
            queue->Release();
          }
          if (identity != nullptr) {
            identity->Release();
          }
        }
        return hr; },
      .set_color_space = [](IDXGISwapChain*, IDXGISwapChain4* outer, DXGI_COLOR_SPACE_TYPE color_space) {
        const HRESULT hr = outer->SetColorSpace1(color_space);
        if (SUCCEEDED(hr)) {
          if (auto* data = GetSwapchainData(outer); data != nullptr) {
            data->SetColorSpace(color_space);
            data->Release();
          } else {
            data = new SwapchainData(nullptr);
            data->SetColorSpace(color_space);
            const HRESULT stored = outer->SetPrivateDataInterface(__uuidof(SwapchainData), data);
            data->Release();
            assert(SUCCEEDED(stored) && "Failed to store Streamline swapchain color space");
          }
        }
        return hr; },
      .destroy = [](IDXGISwapChain* wrapper, void* context) {
        std::vector<IDXGISwapChain*> extracted;
        native_present_associations->for_each([&](const auto& entry) {
          const auto& [native, association] = entry;
          if (association.wrapper == wrapper) {
            extracted.push_back(native);
          }
        });
        for (auto* native : extracted) {
          native_present_associations->erase_if(native, [&](const auto& entry) {
            const auto& [native_swapchain, association] = entry;
            return association.wrapper == wrapper;
          });
        }
        static_cast<SwapchainPairs*>(context)->erase(wrapper);
      },
  };
  return &CALLBACKS;
}

// Factory returns transfer the outer reference to the wrapper. The original
// object remains the target of all Streamline and downstream ReShade calls.
static bool UseReShadePresentForStreamlineSwapchain() {
  const std::shared_lock lock(infrastructure_state->mutex);
  const auto& topology = infrastructure_state->topology;
  return topology.reshade_hook_streamline_effective
         && topology.reshade_streamline_hook_installed;
}

template <typename T>
static bool WrapOuterSwapchain(T** result) {
  const char* rejection = nullptr;
  if (!wrap_outer_swapchains.load(std::memory_order_acquire)) {
    rejection = "wrapping disabled";
  } else if (UseReShadePresentForStreamlineSwapchain()) {
    rejection = "ReShade owns Streamline Present";
  } else if (result == nullptr || *result == nullptr) {
    rejection = "null result";
  } else if (!IsInterposerObject(*result)) {
    rejection = "not interposer object";
  } else if (!swapchain_pairs->contains(*result)) {
    rejection = "missing downstream association";
  }
  if (rejection != nullptr) {
    utils::log::i("StreamlineSwapchain: wrap rejected swapchain=",
                  result == nullptr ? nullptr : static_cast<void*>(*result), " reason=", rejection);
    return false;
  }
  // Interposer ownership alone also matches proxies below ReShade. Require
  // the downstream initialization association, including slUpgradeInterface.
  IDXGISwapChain4* outer4 = nullptr;
  const auto query_result = (*result)->QueryInterface(IID_PPV_ARGS(&outer4));
  if (FAILED(query_result)) {
    utils::log::i("StreamlineSwapchain: wrap rejected swapchain=", static_cast<void*>(*result),
                  " reason=IDXGISwapChain4 unavailable hr=", query_result);
    return false;
  }
  // Final COM Release must return through this module. A process-lifetime pin
  // prevents FreeLibrary from invalidating the wrapper's vtable mid-call.
  if (!utils::platform::PinModule(reinterpret_cast<const void*>(&WrapOuterSwapchain<T>))) {
    utils::log::e("StreamlineSwapchain: wrap rejected reason=module pin failed swapchain=", static_cast<void*>(*result));
    outer4->Release();
    return false;
  }
  outer_swapchain_dispatch->callbacks.store(GetOuterSwapchainCallbacks(), std::memory_order_release);
  auto* wrapper = new OuterSwapchain(outer4, outer_swapchain_dispatch, swapchain_pairs,
                                     GetOuterSwapchainCallbacks()->destroy);
  if (reshade::api::swapchain* reshade_swapchain = nullptr;
      swapchain_pairs->if_contains(*result, [&](const auto& entry) { reshade_swapchain = entry.second; })) {
    swapchain_pairs->erase(*result);
    swapchain_pairs->insert_or_assign(wrapper, reshade_swapchain);
  }
  outer_swapchain_dispatch->count.fetch_add(1u, std::memory_order_relaxed);
  utils::log::i("StreamlineSwapchain: wrap accepted outer=", static_cast<void*>(*result),
                " wrapper=", static_cast<void*>(wrapper));
  (*result)->Release();
  *result = static_cast<T*>(static_cast<IDXGISwapChain4*>(wrapper));
  return true;
}

// Swapchain methods must never be detoured by implementation address: the
// interposer reuses its forwarding thunk for unrelated interface methods.
template <typename T>
static void RecordCreatedSwapchain(T** result, IUnknown* device, reshade::api::swapchain* reshade_swapchain) {
  utils::log::i("StreamlineSwapchain: creation association swapchain=", static_cast<void*>(*result),
                " device=", static_cast<void*>(device), " reshade_swapchain=", static_cast<void*>(reshade_swapchain));
  // Inner Streamline creation returns before ReShade initializes its swapchain.
  // Only a creation that initialized ReShade downstream is an outer route.
  if (reshade_swapchain == nullptr) {
    utils::log::i("StreamlineSwapchain: creation not wrapped reason=no downstream initialization");
    return;
  }
  swapchain_pairs->insert_or_assign(*result, reshade_swapchain);
  if (device != nullptr) {
    auto** table = *reinterpret_cast<void***>(*result);
    HMODULE owner = nullptr;
    // Private data is forwarded through proxies, so only an outer creation
    // result may publish the incoming game queue under this key.
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(table[9]), &owner)
            != FALSE
        && owner == interposer) {
      ID3D12CommandQueue* queue = nullptr;
      if (SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&queue)))) {
        // COM private data owns the queue reference without an addon-owned map or stale object keys.
        const HRESULT stored = SetSwapchainOwner(*result, queue);
        std::ostringstream message;
        message << "StreamlineSwapchain: creation queue captured swapchain=" << *result
                << " queue=" << queue << " type=" << static_cast<UINT>(queue->GetDesc().Type)
                << " result=0x" << std::hex << static_cast<UINT>(stored);
        reshade::log::message(SUCCEEDED(stored) ? reshade::log::level::info : reshade::log::level::warning,
                              message.str().c_str());
        queue->Release();
      }
    }
  }
  WrapOuterSwapchain(result);
}

static HRESULT STDMETHODCALLTYPE HookCreateSwapchain(IDXGIFactory* factory, IUnknown* device,
                                                     DXGI_SWAP_CHAIN_DESC* desc, IDXGISwapChain** swapchain) {
  utils::log::i("StreamlineSwapchain: legacy factory enter factory=", static_cast<void*>(factory),
                " device=", static_cast<void*>(device), " reshade_present=", UseReShadePresentForStreamlineSwapchain());
  if (UseReShadePresentForStreamlineSwapchain()) {
    return real_create_swapchain(factory, device, desc, swapchain);
  }
  ObserveQueueDevice(device);
  const SwapchainCreationScope creation_scope;
  DXGI_SWAP_CHAIN_DESC effective_desc = *desc;
  if (const auto callback = create_format_callback.load(std::memory_order_acquire); callback != nullptr) {
    effective_desc.BufferDesc.Format = callback(effective_desc.BufferDesc.Format);
  }
  const HRESULT result = real_create_swapchain(factory, device, &effective_desc, swapchain);
  utils::log::i("StreamlineSwapchain: legacy factory returned hr=", result,
                " swapchain=", SUCCEEDED(result) && swapchain != nullptr ? static_cast<void*>(*swapchain) : nullptr);
  if (SUCCEEDED(result) && swapchain != nullptr && *swapchain != nullptr) {
    RecordCreatedSwapchain(swapchain, device, creation_scope.reshade_swapchain);
  }
  return result;
}

template <CreateSwapChainForHwnd* Original>
static HRESULT STDMETHODCALLTYPE HookCreateSwapchainForHwnd(IDXGIFactory2* factory, IUnknown* device,
                                                            HWND hwnd, const DXGI_SWAP_CHAIN_DESC1* desc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* fullscreen,
                                                            IDXGIOutput* output, IDXGISwapChain1** swapchain) {
  if (UseReShadePresentForStreamlineSwapchain()) {
    return (*Original)(factory, device, hwnd, desc, fullscreen, output, swapchain);
  }
  {
    std::ostringstream message;
    message << "StreamlineSwapchain: outer HWND factory call factory=" << factory
            << " device=" << device << " hwnd=" << hwnd;
    reshade::log::message(reshade::log::level::info, message.str().c_str());
  }
  ObserveQueueDevice(device);
  const SwapchainCreationScope creation_scope;
  DXGI_SWAP_CHAIN_DESC1 effective_desc = *desc;
  if (const auto callback = create_format_callback.load(std::memory_order_acquire); callback != nullptr) {
    effective_desc.Format = callback(effective_desc.Format);
  }
  const HRESULT result = (*Original)(factory, device, hwnd, &effective_desc, fullscreen, output, swapchain);
  {
    std::ostringstream message;
    message << "StreamlineSwapchain: outer HWND factory returned result=0x" << std::hex << static_cast<UINT>(result)
            << " swapchain=" << (SUCCEEDED(result) && swapchain != nullptr ? *swapchain : nullptr)
            << " reshade_swapchain=" << creation_scope.reshade_swapchain;
    reshade::log::message(reshade::log::level::info, message.str().c_str());
  }
  if (SUCCEEDED(result) && swapchain != nullptr && *swapchain != nullptr) {
    RecordCreatedSwapchain(swapchain, device, creation_scope.reshade_swapchain);
  }
  return result;
}

static HRESULT STDMETHODCALLTYPE HookCreateSwapchainForComposition(IDXGIFactory2* factory, IUnknown* device,
                                                                   const DXGI_SWAP_CHAIN_DESC1* desc, IDXGIOutput* output, IDXGISwapChain1** swapchain) {
  utils::log::i("StreamlineSwapchain: composition factory enter factory=", static_cast<void*>(factory),
                " device=", static_cast<void*>(device), " reshade_present=", UseReShadePresentForStreamlineSwapchain());
  if (UseReShadePresentForStreamlineSwapchain()) {
    return real_create_swapchain_for_composition(factory, device, desc, output, swapchain);
  }
  ObserveQueueDevice(device);
  const SwapchainCreationScope creation_scope;
  DXGI_SWAP_CHAIN_DESC1 effective_desc = *desc;
  if (const auto callback = create_format_callback.load(std::memory_order_acquire); callback != nullptr) {
    effective_desc.Format = callback(effective_desc.Format);
  }
  const HRESULT result = real_create_swapchain_for_composition(factory, device, &effective_desc, output, swapchain);
  utils::log::i("StreamlineSwapchain: composition factory returned hr=", result,
                " swapchain=", SUCCEEDED(result) && swapchain != nullptr ? static_cast<void*>(*swapchain) : nullptr);
  if (SUCCEEDED(result) && swapchain != nullptr && *swapchain != nullptr) {
    RecordCreatedSwapchain(swapchain, device, creation_scope.reshade_swapchain);
  }
  return result;
}

static bool create_hook_installed = false;
static bool hwnd_hook_installed = false;
static bool hwnd_distinct_implementation_hook_installed = false;
static bool composition_hook_installed = false;
static void InstallFactoryHooks(IUnknown* object) {
  if (object == nullptr) return;
  IDXGIFactory* factory = nullptr;
  if (FAILED(object->QueryInterface(IID_PPV_ARGS(&factory)))) return;
  const std::unique_lock lock(hook_mutex);
  auto** table = *reinterpret_cast<void***>(factory);
  void* create_implementation = table[10u];
  IDXGIFactory2* factory2 = nullptr;
  void* hwnd_implementation = nullptr;
  void* composition_implementation = nullptr;
  if (SUCCEEDED(factory->QueryInterface(IID_PPV_ARGS(&factory2)))) {
    auto** table2 = *reinterpret_cast<void***>(factory2);
    hwnd_implementation = table2[15u];
    composition_implementation = table2[24u];
  }
  const auto module_of = [](void* address) {
    HMODULE module = nullptr;
    if (address != nullptr) {
      (void)GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCWSTR>(address), &module);
    }
    return module;
  };
  const auto create_module = module_of(create_implementation);
  const auto hwnd_module = module_of(hwnd_implementation);
  const auto composition_module = module_of(composition_implementation);
  std::ostringstream topology;
  topology << "StreamlineSwapchain: discovered factory topology factory=" << factory
           << " factory2=" << factory2 << " vtable=" << static_cast<void*>(table)
           << " CreateSwapChain=" << create_implementation << " module=" << create_module
           << " CreateSwapChainForHwnd=" << hwnd_implementation << " module=" << hwnd_module
           << " CreateSwapChainForComposition=" << composition_implementation
           << " module=" << composition_module
           << " interposer=" << interposer
           << " hooks=" << create_hook_installed << ',' << hwnd_hook_installed << ',' << composition_hook_installed;
  reshade::log::message(reshade::log::level::info, topology.str().c_str());
  // A native factory can be returned in manual-hooking mode. Hooking it
  // captures the plugin's inner/pacer queue rather than the game's input.
  if (create_module == nullptr || create_module != interposer) {
    reshade::log::message(reshade::log::level::info,
                          "StreamlineSwapchain: skipping native factory; no outer factory detours installed");
    if (factory2 != nullptr) {
      factory2->Release();
    }
    factory->Release();
    return;
  }
  try {
    std::vector<detour::Function> hooks;
    if (!create_hook_installed) {
      real_create_swapchain = reinterpret_cast<CreateSwapChain>(create_implementation);
      hooks.emplace_back(&real_create_swapchain, &HookCreateSwapchain);
    }
    if (factory2 != nullptr) {
      if (hwnd_module == interposer
          && hwnd_implementation != hwnd_hook_target
          && hwnd_implementation != hwnd_distinct_implementation_hook_target) {
        if (!hwnd_hook_installed) {
          hwnd_hook_target = hwnd_implementation;
          real_create_swapchain_for_hwnd = reinterpret_cast<CreateSwapChainForHwnd>(hwnd_implementation);
          hooks.emplace_back(&real_create_swapchain_for_hwnd,
                             &HookCreateSwapchainForHwnd<&real_create_swapchain_for_hwnd>);
        } else if (!hwnd_distinct_implementation_hook_installed) {
          hwnd_distinct_implementation_hook_target = hwnd_implementation;
          real_create_swapchain_for_hwnd_distinct_implementation = reinterpret_cast<CreateSwapChainForHwnd>(hwnd_implementation);
          hooks.emplace_back(&real_create_swapchain_for_hwnd_distinct_implementation,
                             &HookCreateSwapchainForHwnd<&real_create_swapchain_for_hwnd_distinct_implementation>);
        }
      }
      if (!composition_hook_installed) {
        if (composition_module == interposer) {
          real_create_swapchain_for_composition = reinterpret_cast<CreateSwapChainForComposition>(composition_implementation);
          hooks.emplace_back(&real_create_swapchain_for_composition, &HookCreateSwapchainForComposition);
        }
      }
    }
    if (!hooks.empty()) {
      detour::Install(hooks);
    }
    create_hook_installed = real_create_swapchain != nullptr;
    {
      const std::unique_lock status_lock(infrastructure_state->mutex);
      infrastructure_state->factory_hooked = create_hook_installed;
    }
    hwnd_hook_installed = real_create_swapchain_for_hwnd != nullptr;
    hwnd_distinct_implementation_hook_installed = real_create_swapchain_for_hwnd_distinct_implementation != nullptr;
    composition_hook_installed = real_create_swapchain_for_composition != nullptr;
    std::ostringstream message;
    message << "StreamlineSwapchain: outer factory detours installed factory=" << factory
            << " create=" << create_hook_installed << " hwnd=" << hwnd_hook_installed
            << " composition=" << composition_hook_installed
            << " hwnd_implementation=" << hwnd_implementation
            << " hwnd_module=" << hwnd_module;
    reshade::log::message(reshade::log::level::info, message.str().c_str());
  } catch (const std::exception& error) {
    if (!create_hook_installed) real_create_swapchain = nullptr;
    if (!hwnd_hook_installed) {
      hwnd_hook_target = nullptr;
      real_create_swapchain_for_hwnd = nullptr;
    }
    if (!hwnd_distinct_implementation_hook_installed) {
      hwnd_distinct_implementation_hook_target = nullptr;
      real_create_swapchain_for_hwnd_distinct_implementation = nullptr;
    }
    if (!composition_hook_installed) real_create_swapchain_for_composition = nullptr;
    reshade::log::message(reshade::log::level::error, error.what());
  }
  if (factory2 != nullptr) {
    factory2->Release();
  }
  factory->Release();
}

static void ObserveUpgradedInterface(void** object) {
  if (object != nullptr && *object != nullptr) {
    ObserveDevice(static_cast<IUnknown*>(*object));
    InstallFactoryHooks(static_cast<IUnknown*>(*object));
    IDXGISwapChain* swapchain = nullptr;
    if (SUCCEEDED(static_cast<IUnknown*>(*object)->QueryInterface(IID_PPV_ARGS(&swapchain)))) {
      swapchain->Release();
      // slUpgradeInterface replaces the caller's owned reference with its
      // proxy, which owns the previous reference. Only replace an outer proxy.
      WrapOuterSwapchain(reinterpret_cast<IDXGISwapChain**>(object));
    }
  }
}

static sl::Result HookUpgradeInterface(void** object) {
  void* const before = object != nullptr ? *object : nullptr;
  utils::log::i("StreamlineSwapchain: slUpgradeInterface v2 enter input=", before);
  if (before != nullptr) {
    InstallFactoryHooks(static_cast<IUnknown*>(before));
  }
  const auto result = real_upgrade_interface(object);
  {
    std::ostringstream message;
    message << "StreamlineSwapchain: slUpgradeInterface v2 input=" << before
            << " output=" << (object != nullptr ? *object : nullptr)
            << " result=0x" << std::hex << static_cast<uint32_t>(result);
    reshade::log::message(reshade::log::level::info, message.str().c_str());
  }
  if (result == sl::Result::eOk) {
    ObserveUpgradedInterface(object);
  }
  return result;
}

static bool HookUpgradeInterfaceV1(void** object, void* initialization_data) {
  void* const before = object != nullptr ? *object : nullptr;
  utils::log::i("StreamlineSwapchain: slUpgradeInterface v1 enter input=", before);
  if (before != nullptr) {
    InstallFactoryHooks(static_cast<IUnknown*>(before));
  }
  const bool result = real_upgrade_interface_v1(object, initialization_data);
  {
    std::ostringstream message;
    message << "StreamlineSwapchain: slUpgradeInterface v1 input=" << before
            << " output=" << (object != nullptr ? *object : nullptr)
            << " result=" << result;
    reshade::log::message(reshade::log::level::info, message.str().c_str());
  }
  if (result) {
    ObserveUpgradedInterface(object);
  }
  return result;
}

static decltype(&CreateDXGIFactory) real_acquire_factory = nullptr;
static decltype(&CreateDXGIFactory1) real_acquire_factory1 = nullptr;
static decltype(&CreateDXGIFactory2) real_acquire_factory2 = nullptr;

template <auto* Original>
static HRESULT WINAPI HookAcquireFactory(REFIID iid, void** factory) {
  const auto result = (*Original)(iid, factory);
  utils::log::i("StreamlineSwapchain: factory export returned hr=", result,
                " factory=", SUCCEEDED(result) && factory != nullptr ? *factory : nullptr);
  if (SUCCEEDED(result) && factory != nullptr && *factory != nullptr) {
    InstallFactoryHooks(static_cast<IUnknown*>(*factory));
  }
  return result;
}

static HRESULT WINAPI HookAcquireFactory2(UINT flags, REFIID iid, void** factory) {
  const auto result = real_acquire_factory2(flags, iid, factory);
  utils::log::i("StreamlineSwapchain: factory2 export returned hr=", result,
                " factory=", SUCCEEDED(result) && factory != nullptr ? *factory : nullptr);
  if (SUCCEEDED(result) && factory != nullptr && *factory != nullptr) {
    InstallFactoryHooks(static_cast<IUnknown*>(*factory));
  }
  return result;
}

static const auto FACTORY_EXPORTS = std::array{
    detour::Export("CreateDXGIFactory", &real_acquire_factory, &HookAcquireFactory<&real_acquire_factory>),
    detour::Export("CreateDXGIFactory1", &real_acquire_factory1, &HookAcquireFactory<&real_acquire_factory1>),
    detour::Export("CreateDXGIFactory2", &real_acquire_factory2, &HookAcquireFactory2),
};

static sl::Result (*real_get_native_interface)(void*, void**) = nullptr;
static HRESULT (STDMETHODCALLTYPE* real_native_present)(IDXGISwapChain*, UINT, UINT) = nullptr;
static HRESULT (STDMETHODCALLTYPE* real_native_present1)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*) = nullptr;
static void* native_present_target = nullptr;
static void* native_present1_target = nullptr;

template <typename F>
static HRESULT DispatchNativePresent(IDXGISwapChain* native, UINT interval, UINT flags,
                                    const DXGI_PRESENT_PARAMETERS* parameters, bool present1,
                                    F&& forward) {
  Microsoft::WRL::ComPtr<IDXGISwapChain> identity;
  if (FAILED(native->QueryInterface(IID_PPV_ARGS(&identity)))) return forward();
  OuterSwapchain* wrapper = nullptr;
  native_present_associations->modify_if(identity.Get(), [&](auto& entry) {
    auto& [native_swapchain, association] = entry;
    if (association.wrapper != active_present_wrapper && association.wrapper->TryAddRef()) {
      wrapper = association.wrapper;
    }
  });
  if (wrapper == nullptr) return forward();
  const std::unique_ptr<OuterSwapchain, void (*)(OuterSwapchain*)> retained_wrapper(
      wrapper, [](OuterSwapchain* value) { value->Release(); });
  const ActivePresentScope scope(wrapper);
  // The game-facing scope owns NR processing through forwarding and return.
  // Worker/native Presents inside it must forward, not consume another capture.
  if (scope.nested) return forward();
  bool report = false;
  native_present_associations->modify_if(identity.Get(), [&](auto& entry) {
    auto& [native_swapchain, association] = entry;
    if (association.wrapper == wrapper && !association.reported) {
      association.reported = true;
      report = true;
    }
  });
  if (report) {
    utils::log::i("StreamlineSwapchain: extracted interface Present observed native=", native,
                  " game_facing=", wrapper, " present1=", present1);
  }
  const auto callback = present_callback.load(std::memory_order_acquire);
  HRESULT result = S_OK;
  if (callback == nullptr || callback(wrapper, interval, flags, parameters, present1, false, S_OK, nullptr)) {
    result = forward();
    if (callback != nullptr) {
      (void)callback(wrapper, interval, flags, parameters, present1, true, result, nullptr);
    }
  }
  return result;
}

static HRESULT STDMETHODCALLTYPE HookNativePresent(IDXGISwapChain* native, UINT interval, UINT flags) {
  return DispatchNativePresent(native, interval, flags, nullptr, false,
                               [&]() { return real_native_present(native, interval, flags); });
}

static HRESULT STDMETHODCALLTYPE HookNativePresent1(IDXGISwapChain1* native, UINT interval, UINT flags,
                                                   const DXGI_PRESENT_PARAMETERS* parameters) {
  return DispatchNativePresent(native, interval, flags, parameters, true,
                               [&]() { return real_native_present1(native, interval, flags, parameters); });
}

static bool InstallNativePresentHooks(const std::array<void*, 2>& targets) {
  const std::unique_lock lock(hook_mutex);
  if (native_present_target != nullptr) {
    if (native_present_target == targets[0] && native_present1_target == targets[1]) return true;
    utils::log::e("StreamlineSwapchain: distinct native Present implementation is not hooked");
    return false;
  }
  real_native_present = reinterpret_cast<decltype(real_native_present)>(targets[0]);
  real_native_present1 = reinterpret_cast<decltype(real_native_present1)>(targets[1]);
  try {
    detour::Install(std::array{detour::Function(&real_native_present, &HookNativePresent),
                               detour::Function(&real_native_present1, &HookNativePresent1)});
  } catch (const std::exception& error) {
    real_native_present = nullptr;
    real_native_present1 = nullptr;
    utils::log::e("StreamlineSwapchain: native Present hook installation failed: ", error.what());
    return false;
  }
  native_present_target = targets[0];
  native_present1_target = targets[1];
  return true;
}

static sl::Result HookGetNativeInterface(void* object, void** native_object) {
  const auto result = real_get_native_interface(object, native_object);
  // Failed calls do not promise an initialized output. Observing extraction
  // does not establish that the application subsequently uses this interface.
  utils::log::i("StreamlineSwapchain: slGetNativeInterface input=", object,
                " output=", (result == sl::Result::eOk && native_object != nullptr ? *native_object : nullptr),
                " result=", static_cast<uint32_t>(result), " usage=not_observed");
  if (result != sl::Result::eOk || object == nullptr || native_object == nullptr || *native_object == nullptr) return result;
  OuterSwapchain* wrapper = nullptr;
  if (FAILED(static_cast<IUnknown*>(object)->QueryInterface(IID_PPV_ARGS(&wrapper)))) return result;
  IDXGISwapChain1* native = nullptr;
  if (SUCCEEDED(static_cast<IUnknown*>(*native_object)->QueryInterface(IID_PPV_ARGS(&native)))) {
    auto** table = *reinterpret_cast<void***>(native);
    const std::array targets{table[8u], table[22u]};
    if (InstallNativePresentHooks(targets)) {
        IDXGISwapChain* identity = nullptr;
        if (SUCCEEDED(native->QueryInterface(IID_PPV_ARGS(&identity)))) {
          bool ambiguous = false;
          native_present_associations->lazy_emplace_l(identity,
              [&](auto& entry) {
                auto& [native_swapchain, association] = entry;
                if (association.wrapper != wrapper) {
                  ambiguous = true;
                }
              },
              [&](const auto& constructor) {
                constructor(identity, NativePresentAssociation{.wrapper = wrapper, .targets = targets});
              });
          if (ambiguous) {
            native_present_associations->erase(identity);
            utils::log::e("StreamlineSwapchain: ambiguous extracted interface association removed native=", identity);
          }
          identity->Release();
        }
    }
    native->Release();
  }
  wrapper->Release();
  return result;
}

static const auto UPGRADE_V2_EXPORTS = std::array{
    detour::Export("slUpgradeInterface", &real_upgrade_interface, &HookUpgradeInterface),
    detour::Export("slGetNativeInterface", &real_get_native_interface, &HookGetNativeInterface),
};
static const auto UPGRADE_V1_EXPORTS = std::array{
    detour::Export("slUpgradeInterface", &real_upgrade_interface_v1, &HookUpgradeInterfaceV1),
};

static bool load_hooks_installed = false;
// Set by LoadLibrary callbacks; cleared once the base factory method is hooked.
// Missing optional factory methods are discovered from observed parent factories.
static std::atomic_bool late_load_factory_probe_pending = false;
static decltype(&LoadLibraryA) real_load_a = &LoadLibraryA;
static decltype(&LoadLibraryW) real_load_w = &LoadLibraryW;
static decltype(&LoadLibraryExA) real_load_ex_a = &LoadLibraryExA;
static decltype(&LoadLibraryExW) real_load_ex_w = &LoadLibraryExW;

static bool InstallLoadedInterposer() {
  interposer = GetSelectedInterposer();
  if (interposer == nullptr) return false;
  HMODULE reshade_module = nullptr;
  bool reshade_hook_installed = false;
  {
    const std::shared_lock lock(infrastructure_state->mutex);
    reshade_module = reinterpret_cast<HMODULE>(infrastructure_state->topology.reshade_module);
    reshade_hook_installed = infrastructure_state->topology.reshade_streamline_hook_installed;
  }
  if (!reshade_hook_installed) {
    reshade_hook_installed = IsReShadeHookingInterposer(reshade_module, interposer);
  }
  {
    const std::unique_lock lock(infrastructure_state->mutex);
    auto& topology = infrastructure_state->topology;
    topology.interposer_loaded = true;
    topology.interposer_module = reinterpret_cast<uintptr_t>(interposer);
    topology.reshade_hooks_streamline = reshade_hook_installed;
    topology.reshade_streamline_hook_installed = reshade_hook_installed;
  }
  v1_interposer = GetProcAddress(interposer, "slGetFeatureVersion") == nullptr;
  const auto result = (v1_interposer
                           ? detour::Install(interposer, UPGRADE_V1_EXPORTS)
                           : detour::Install(interposer, UPGRADE_V2_EXPORTS));
  std::stringstream message;
  message << "StreamlineSwapchain: interface export installation api=" << (v1_interposer ? "v1" : "v2")
          << " installed=" << result.installed
          << " existing=" << result.already_installed << " missing=" << result.missing
          << " failed=" << result.failed;
  reshade::log::message(reshade::log::level::info, message.str().c_str());
  const auto factory_result = detour::Install(interposer, FACTORY_EXPORTS);
  utils::log::i("StreamlineSwapchain: factory export installation installed=", factory_result.installed,
                " existing=", factory_result.already_installed, " missing=", factory_result.missing,
                " failed=", factory_result.failed);
  return result.Active() != 0;
}

static void HookFactoryMethodsFromBase(IUnknown* factory) {
  if (factory == nullptr) return;
  {
    std::ostringstream message;
    message << "StreamlineSwapchain: discovering parent factory=" << factory
            << " creation_depth=" << swapchain_creation_depth;
    reshade::log::message(reshade::log::level::info, message.str().c_str());
  }
  InstallFactoryHooks(factory);
  {
    const std::shared_lock lock(hook_mutex);
    if (create_hook_installed && hwnd_hook_installed && composition_hook_installed) return;
  }
  if (v1_interposer ? real_upgrade_interface_v1 == nullptr : real_upgrade_interface == nullptr) return;

  factory->AddRef();
  void* upgraded = factory;
  bool upgrade_succeeded = false;
  if (v1_interposer) {
    upgrade_succeeded = real_upgrade_interface_v1(&upgraded, nullptr);
  } else {
    upgrade_succeeded = real_upgrade_interface(&upgraded) == sl::Result::eOk;
  }
  {
    std::ostringstream message;
    message << "StreamlineSwapchain: parent factory upgrade base=" << factory
            << " upgraded=" << upgraded << " success=" << upgrade_succeeded;
    reshade::log::message(reshade::log::level::info, message.str().c_str());
  }
  if (upgrade_succeeded && upgraded != nullptr) {
    InstallFactoryHooks(static_cast<IUnknown*>(upgraded));
    if (upgraded != factory) {
      static_cast<IUnknown*>(upgraded)->Release();
    }
  }
  factory->Release();
  bool create_hooked = false;
  {
    const std::shared_lock lock(hook_mutex);
    create_hooked = create_hook_installed;
  }
  std::stringstream message;
  message << "StreamlineSwapchain: outer factory discovery upgrade-succeeded=" << upgrade_succeeded
          << " api=" << (v1_interposer ? "v1" : "v2")
          << " installed=" << create_hooked;
  reshade::log::message(reshade::log::level::info, message.str().c_str());
}

}  // namespace internal

static void HookStreamlineSwapchainFactoryMethods() {
  if (!internal::track_back_buffers.load(std::memory_order_acquire)
      && internal::buffer_callback == nullptr && internal::present_callback.load() == nullptr) return;
  {
    const std::shared_lock lock(internal::hook_mutex);
    if (internal::create_hook_installed) {
      internal::late_load_factory_probe_pending.store(false, std::memory_order_release);
    }
    if (internal::create_hook_installed && internal::hwnd_hook_installed
        && internal::composition_hook_installed) return;
  }
  if (!internal::InstallLoadedInterposer()) return;
  const auto create_factory = reinterpret_cast<decltype(&CreateDXGIFactory1)>(
      GetProcAddress(internal::interposer, "CreateDXGIFactory1"));
  if (create_factory == nullptr) return;
  IDXGIFactory1* factory = nullptr;
  const HRESULT result = create_factory(IID_PPV_ARGS(&factory));
  if (FAILED(result) || factory == nullptr) {
    std::stringstream message;
    message << "StreamlineSwapchain: factory discovery failed HRESULT=0x" << std::hex << result;
    reshade::log::message(reshade::log::level::warning, message.str().c_str());
    return;
  }
  internal::HookFactoryMethodsFromBase(factory);
  factory->Release();
  bool create_hooked = false;
  {
    const std::shared_lock lock(internal::hook_mutex);
    create_hooked = internal::create_hook_installed;
    if (create_hooked) {
      internal::late_load_factory_probe_pending.store(false, std::memory_order_release);
    }
  }
  if (!create_hooked) {
    reshade::log::message(
        reshade::log::level::warning,
        "StreamlineSwapchain: factory hook discovery remains pending.");
  }
}

namespace internal {

static void AfterLoad(HMODULE module) {
  if (module == nullptr
      || (!track_back_buffers.load(std::memory_order_acquire)
          && buffer_callback == nullptr && present_callback.load() == nullptr)) return;
  if (module != GetSelectedInterposer()) return;
  // Arm exports before returning the loaded module to its caller. Do not invoke
  // factory creation here: a nested load can still be inside a DLL initializer.
  // Detours updates only the current thread; no worker or thread wait is used.
  const bool exports_ready = InstallLoadedInterposer();
  const bool already_pending = late_load_factory_probe_pending.exchange(true, std::memory_order_acq_rel);
  std::stringstream message;
  message << "StreamlineSwapchain: LoadLibrary detected interposer=" << module
          << " exports_ready=" << exports_ready
          << " factory_probe_deferred=1 already_pending=" << already_pending;
  reshade::log::message(reshade::log::level::info, message.str().c_str());
}

static HMODULE WINAPI LoadA(LPCSTR name) {
  HMODULE module = real_load_a(name);
  AfterLoad(module);
  return module;
}
static HMODULE WINAPI LoadW(LPCWSTR name) {
  HMODULE module = real_load_w(name);
  AfterLoad(module);
  return module;
}
static HMODULE WINAPI LoadExA(LPCSTR name, HANDLE file, DWORD flags) {
  HMODULE module = real_load_ex_a(name, file, flags);
  AfterLoad(module);
  return module;
}
static HMODULE WINAPI LoadExW(LPCWSTR name, HANDLE file, DWORD flags) {
  HMODULE module = real_load_ex_w(name, file, flags);
  AfterLoad(module);
  return module;
}
static const auto LOAD_HOOKS = std::array{
    detour::Function(&real_load_a, &LoadA), detour::Function(&real_load_w, &LoadW),
    detour::Function(&real_load_ex_a, &LoadExA), detour::Function(&real_load_ex_w, &LoadExW)};

/// @brief Matches LoadLibrary retry hooks to current back-buffer/callback demand.
/// @retval true Hooks match the requested state, including an already-satisfied
/// request or successful removal; this does not mean retry hooks are enabled.
/// @retval false Installation/removal failed and was logged; the installed-state
/// flag is unchanged. Disabling demand also clears the pending factory probe.
static bool ConfigureLoadRetry() {
  const bool wanted = track_back_buffers.load(std::memory_order_acquire)
                      || buffer_callback != nullptr || present_callback.load() != nullptr;
  if (!wanted) {
    late_load_factory_probe_pending.store(false, std::memory_order_release);
  }
  if (wanted == load_hooks_installed) return true;
  try {
    if (wanted) {
      detour::Install(LOAD_HOOKS);
    } else {
      detour::Uninstall(LOAD_HOOKS);
    }
  } catch (const std::exception& error) {
    utils::log::e("StreamlineSwapchain: failed to ", (wanted ? "install" : "remove"),
                  " LoadLibrary retry hooks (A,W,ExA,ExW): ", error.what());
    return false;
  }
  load_hooks_installed = wanted;
  reshade::log::message(
      reshade::log::level::info,
      wanted ? "StreamlineSwapchain: LoadLibrary retry hooks installation requested (A,W,ExA,ExW)"
             : "StreamlineSwapchain: LoadLibrary retry hooks removal requested (A,W,ExA,ExW)");
  return true;
}

}  // namespace internal

static bool TrackBackBuffers(bool enabled) {
  internal::track_back_buffers.store(enabled, std::memory_order_release);
  if (!enabled) return true;
  if (!internal::InstallLoadedInterposer()) return false;
  const std::shared_lock lock(internal::hook_mutex);
  const bool wrapped = outer_swapchain_dispatch->count.load(std::memory_order_relaxed) != 0u;
  const bool ready = (!internal::track_back_buffers.load(std::memory_order_acquire) || wrapped)
                     && (internal::buffer_callback == nullptr || wrapped)
                     && (internal::present_callback.load() == nullptr || wrapped);
  if (!ready) {
    reshade::log::message(reshade::log::level::warning,
                          "StreamlineSwapchain: awaiting replaceable outer swapchain; wrapper not ready");
  }
  return ready;
}

static void ObserveReShadePresent(reshade::api::command_queue* queue, reshade::api::swapchain* swapchain) {
  assert(queue != nullptr);
  assert(swapchain != nullptr);
  if (queue == nullptr || swapchain == nullptr
      || queue->get_device()->get_api() != reshade::api::device_api::d3d12) return;
  auto* native_swapchain = reinterpret_cast<IDXGISwapChain*>(static_cast<uintptr_t>(swapchain->get_native()));
  auto* native_queue = reinterpret_cast<ID3D12CommandQueue*>(static_cast<uintptr_t>(queue->get_native()));
  assert(native_swapchain != nullptr);
  assert(native_queue != nullptr);
  if (native_swapchain == nullptr || native_queue == nullptr) return;
  const bool collect_diagnostics = infrastructure_state->diagnostics_enabled.load(std::memory_order_relaxed);
#if !defined(NDEBUG)
  constexpr bool collect_ordering = true;
#else
  const bool collect_ordering = collect_diagnostics;
#endif
  if (collect_diagnostics || collect_ordering) {
    const std::unique_lock lock(infrastructure_state->mutex);
    if (collect_diagnostics) {
      ++infrastructure_state->reshade_present_events;
      infrastructure_state->latest_reshade_present_queue = reinterpret_cast<uintptr_t>(native_queue);
    }
    if (collect_ordering) {
      infrastructure_state->latest_reshade_present_swapchain = reinterpret_cast<uintptr_t>(native_swapchain);
      infrastructure_state->latest_reshade_present_sequence = ++infrastructure_state->observation_sequence;
    }
  }
  auto* data = GetSwapchainData(native_swapchain);
  if (data != nullptr && data->HasOwner()) {
    data->Release();
    return;
  }
  if (data != nullptr) {
    data->Release();
  }
  const HRESULT result = SetSwapchainOwner(native_swapchain, native_queue);
  assert(SUCCEEDED(result) && "Failed to associate the ReShade presentation queue with the swapchain");
}

static void ObserveReShadeSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (resize) return;
  assert(swapchain != nullptr);
  if (swapchain == nullptr) return;
  auto* device = swapchain->get_device();
  assert(device != nullptr);
  if (device == nullptr) return;
  switch (device->get_api()) {
    case reshade::api::device_api::vulkan:
      vulkan_swapchain_pairs->insert_or_assign(swapchain->get_native(), swapchain);
      return;
    case reshade::api::device_api::d3d11:
    case reshade::api::device_api::d3d12:
      break;
    default:
      return;
  }
  if (creating_reshade_swapchain != nullptr) {
    assert(*creating_reshade_swapchain == nullptr || *creating_reshade_swapchain == swapchain);
    *creating_reshade_swapchain = swapchain;
  }
  auto* native_swapchain = reinterpret_cast<IDXGISwapChain*>(static_cast<uintptr_t>(swapchain->get_native()));
  assert(native_swapchain != nullptr);
  if (native_swapchain == nullptr) return;
  const bool diagnostics_enabled = infrastructure_state->diagnostics_enabled.load(std::memory_order_relaxed);
#ifndef NDEBUG
  if (device->get_api() == reshade::api::device_api::d3d12
      && internal::interposer != nullptr
      && internal::present_callback.load(std::memory_order_acquire) != nullptr) {
    constexpr GUID streamline_base_interface = {
        0xadec44e2, 0x61f0, 0x45c3, {0xad, 0x9f, 0x1b, 0x37, 0x37, 0x92, 0x84, 0xff}};
    IUnknown* streamline_base = nullptr;
    const bool streamline_proxy = SUCCEEDED(native_swapchain->QueryInterface(
        streamline_base_interface, reinterpret_cast<void**>(&streamline_base)));
    if (streamline_base != nullptr) {
      streamline_base->Release();
    }
    if (streamline_proxy && outer_swapchain_dispatch->count.load(std::memory_order_relaxed) == 0u
        && internal::wrap_outer_swapchains.load(std::memory_order_acquire)) {
      std::ostringstream message;
      message << "StreamlineSwapchain: Streamline-marked ReShade swapchain reached init_swapchain before game-facing wrapper"
              << " swapchain=" << native_swapchain
              << " creation_depth=" << swapchain_creation_depth;
      reshade::log::message(reshade::log::level::error, message.str().c_str());
    }
  }
#endif
  auto** table = *reinterpret_cast<void***>(native_swapchain);
  IDXGIFactory* parent = nullptr;
  const HRESULT parent_result = native_swapchain->GetParent(IID_PPV_ARGS(&parent));
  if (diagnostics_enabled && device->get_api() == reshade::api::device_api::d3d12) {
    // ReShade stores a borrowed pointer to its game-facing factory on the underlying
    // DXGI factory. GetParent alone reports only the underlying object.
    constexpr GUID reshade_factory_private_data = {
        0x019778d4, 0xa03a, 0x7af4, {0xb8, 0x89, 0xe9, 0x23, 0x62, 0xd2, 0x02, 0x38}};
    constexpr GUID reshade_unwrapped_object = {
        0x7f2c9a11, 0x3b4e, 0x4d6a, {0x81, 0x2f, 0x5e, 0x9c, 0xd3, 0x7a, 0x1b, 0x42}};
    IDXGIFactory* reshade_factory = nullptr;
    UINT proxy_size = sizeof(reshade_factory);
    const HRESULT proxy_result = parent != nullptr
                                     ? parent->GetPrivateData(reshade_factory_private_data, &proxy_size, &reshade_factory)
                                     : E_NOINTERFACE;
    void* const private_data_hwnd = SUCCEEDED(proxy_result) && proxy_size == sizeof(reshade_factory)
                                            && reshade_factory != nullptr
                                        ? (*reinterpret_cast<void***>(reshade_factory))[15u]
                                        : nullptr;
    HMODULE private_data_module = nullptr;
    if (private_data_hwnd != nullptr) {
      (void)GetModuleHandleExW(
          GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
          reinterpret_cast<LPCWSTR>(private_data_hwnd), &private_data_module);
    }
    HMODULE reshade_module = nullptr;
    {
      const std::shared_lock lock(infrastructure_state->mutex);
      reshade_module = reinterpret_cast<HMODULE>(infrastructure_state->topology.reshade_module);
    }
    const bool private_data_is_reshade = private_data_module != nullptr && private_data_module == reshade_module;
    IUnknown* reshade_underlying = nullptr;
    const HRESULT unwrap_result = private_data_is_reshade
                                      ? reshade_factory->QueryInterface(reshade_unwrapped_object,
                                                                        reinterpret_cast<void**>(&reshade_underlying))
                                      : E_NOINTERFACE;
    IDXGIFactory2* reshade_underlying2 = nullptr;
    if (reshade_underlying != nullptr) {
      (void)reshade_underlying->QueryInterface(IID_PPV_ARGS(&reshade_underlying2));
    }
    IDXGIFactory2* parent2 = nullptr;
    if (parent != nullptr) {
      (void)parent->QueryInterface(IID_PPV_ARGS(&parent2));
    }
    const auto method_module = [](void* address) {
      HMODULE module = nullptr;
      if (address != nullptr) {
        (void)GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(address), &module);
      }
      return module;
    };
    const auto module_path = [](HMODULE module) {
      std::array<char, MAX_PATH> path = {};
      if (module != nullptr) {
        (void)GetModuleFileNameA(module, path.data(), static_cast<DWORD>(path.size()));
      }
      return path;
    };
    void* underlying_hwnd = reshade_underlying2 != nullptr
                                ? (*reinterpret_cast<void***>(reshade_underlying2))[15u]
                                : nullptr;
    void* parent_hwnd = parent2 != nullptr ? (*reinterpret_cast<void***>(parent2))[15u] : nullptr;
    auto* const parent_module = method_module(parent_hwnd);
    auto* const underlying_module = method_module(underlying_hwnd);
    auto* const buffer_module = method_module(table[9u]);
    IDXGISwapChain1* swapchain1 = nullptr;
    HWND hwnd = nullptr;
    const HRESULT swapchain1_result = native_swapchain->QueryInterface(IID_PPV_ARGS(&swapchain1));
    const HRESULT hwnd_result = swapchain1 != nullptr ? swapchain1->GetHwnd(&hwnd) : E_NOINTERFACE;
    std::ostringstream route;
    route << "StreamlineSwapchain: ReShade creation route reshade_swapchain=" << swapchain
          << " native_swapchain=" << native_swapchain << " hwnd=" << hwnd
          << " hwnd_result=0x" << std::hex << static_cast<UINT>(hwnd_result)
          << " swapchain1_result=0x" << static_cast<UINT>(swapchain1_result)
          << " parent=" << parent << " parent_result=0x" << static_cast<UINT>(parent_result)
          << " parent_hwnd_method=" << parent_hwnd << " parent_module=" << parent_module
          << " parent_path=" << module_path(parent_module).data()
          << " factory_private_data=" << reshade_factory << " private_data_result=0x" << static_cast<UINT>(proxy_result)
          << " private_data_is_reshade=" << private_data_is_reshade
          << " unwrap_result=0x" << static_cast<UINT>(unwrap_result)
          << " reshade_underlying=" << reshade_underlying
          << " private_data_hwnd_method=" << private_data_hwnd << " private_data_module=" << private_data_module
          << " private_data_path=" << module_path(private_data_module).data()
          << " underlying_hwnd_method=" << underlying_hwnd << " underlying_module=" << underlying_module
          << " underlying_path=" << module_path(underlying_module).data()
          << " get_buffer_method=" << table[9u] << " get_buffer_module=" << buffer_module
          << " get_buffer_path=" << module_path(buffer_module).data()
          << " interposer=" << internal::interposer << " creation_depth=" << swapchain_creation_depth;
    reshade::log::message(reshade::log::level::info, route.str().c_str());
    if (swapchain1 != nullptr) swapchain1->Release();
    if (parent2 != nullptr) parent2->Release();
    if (reshade_underlying2 != nullptr) reshade_underlying2->Release();
    if (reshade_underlying != nullptr) reshade_underlying->Release();
  }
  if (SUCCEEDED(parent_result) && parent != nullptr) {
    if (diagnostics_enabled) {
      std::ostringstream discovery;
      discovery << "StreamlineSwapchain: ReShade swapchain parent discovery swapchain=" << native_swapchain
                << " parent=" << parent << " creation_depth=" << swapchain_creation_depth;
      {
        const std::shared_lock lock(internal::hook_mutex);
        discovery << " factory_create_hook=" << internal::create_hook_installed
                  << " factory_hwnd_hook=" << internal::hwnd_hook_installed;
      }
      reshade::log::message(reshade::log::level::info, discovery.str().c_str());
    }
    internal::HookFactoryMethodsFromBase(parent);
  }
  HMODULE get_buffer_module = nullptr;
  (void)GetModuleHandleExW(
      GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
      reinterpret_cast<LPCWSTR>(table[9u]), &get_buffer_module);
  const bool interposer_owned = get_buffer_module != nullptr && get_buffer_module == internal::interposer;
  {
    const std::unique_lock lock(infrastructure_state->mutex);
    ++infrastructure_state->observed_reshade_swapchains;
    if (interposer_owned) {
      ++infrastructure_state->interposer_reshade_swapchains;
    }
  }
  if (diagnostics_enabled) {
    const auto find_module = [](void* address) {
      HMODULE module = nullptr;
      (void)GetModuleHandleExW(
          GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
          reinterpret_cast<LPCWSTR>(address), &module);
      return module;
    };
    IUnknown* identity = nullptr;
    IUnknown* parent_identity = nullptr;
    IDXGISwapChain1* native_swapchain1 = nullptr;
    const HRESULT identity_result = native_swapchain->QueryInterface(IID_PPV_ARGS(&identity));
    const HRESULT parent_identity_result = parent != nullptr
                                               ? parent->QueryInterface(IID_PPV_ARGS(&parent_identity))
                                               : E_NOINTERFACE;
    const HRESULT swapchain1_result = native_swapchain->QueryInterface(IID_PPV_ARGS(&native_swapchain1));
    auto** table1 = (native_swapchain1 != nullptr ? *reinterpret_cast<void***>(native_swapchain1) : nullptr);
    const HMODULE query_interface_module = find_module(table[0u]);
    const HMODULE present_module = find_module(table[8u]);
    const HMODULE present1_module = (table1 != nullptr ? find_module(table1[22u]) : nullptr);
    std::ostringstream message;
    message << "StreamlineSwapchain: ReShade swapchain topology swapchain=" << native_swapchain
            << " identity=" << identity << " identity_result=0x" << std::hex << static_cast<UINT>(identity_result)
            << " parent=" << parent << " parent_identity=" << parent_identity
            << " parent_result=0x" << static_cast<UINT>(parent_result)
            << " parent_identity_result=0x" << static_cast<UINT>(parent_identity_result)
            << " vtable=" << static_cast<void*>(table)
            << " QueryInterface=" << table[0u] << " QueryInterface_module=" << query_interface_module
            << " Present=" << table[8u] << " Present_module=" << present_module
            << " GetBuffer=" << table[9u] << " GetBuffer_module=" << get_buffer_module
            << " swapchain1_result=0x" << static_cast<UINT>(swapchain1_result)
            << " Present1=" << (table1 != nullptr ? table1[22u] : nullptr)
            << " Present1_module=" << present1_module
            << " interposer_owned=" << std::boolalpha << interposer_owned;
    reshade::log::message(reshade::log::level::info, message.str().c_str());
    if (native_swapchain1 != nullptr) {
      native_swapchain1->Release();
    }
    if (parent_identity != nullptr) {
      parent_identity->Release();
    }
    if (identity != nullptr) {
      identity->Release();
    }
  }
  if (parent != nullptr) {
    parent->Release();
  }
  // The ReShade swapchain is an inner observation, never a replaceable game return.
}

static void DestroyReShadeSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (resize) return;
  if (swapchain->get_device()->get_api() == reshade::api::device_api::vulkan) {
    vulkan_swapchain_pairs->erase_if(swapchain->get_native(), [swapchain](const auto& entry) {
      return entry.second == swapchain;
    });
    return;
  }
  for (size_t index = 0; index < swapchain_pairs->subcnt(); ++index) {
    swapchain_pairs->with_submap_m(index, [swapchain](auto& map) {
      for (auto it = map.begin(); it != map.end();) {
        if (it->second == swapchain) {
          map.erase(it++);
        } else {
          ++it;
        }
      }
    });
  }
}

}  // namespace renodx::utils::dlss::streamline::internal::swapchain

// The v1/v2 hook implementations use the swapchain contracts above. The
// cross-addon owner below selects and dispatches those implementations.
#include "./streamline_v1.hpp"
#include "./streamline_v2.hpp"

namespace renodx::utils::dlss::streamline {

using SwapchainGetBufferCallback = void (*)(IDXGISwapChain*, UINT, REFIID, IUnknown*);
using SwapchainGetBufferOverrideCallback = bool (*)(IDXGISwapChain*, UINT, REFIID, IUnknown*, IUnknown**);
using SwapchainCreateFormatCallback = internal::swapchain::CreateFormatCallback;

enum class InterposerApi : std::uint8_t {
  UNKNOWN,
  V1,
  V2,
};

struct Config {
  std::string interposer_file_path;
  bool load_missing_modules = true;
  bool track_streamline_back_buffers = false;
  bool wrap_outer_swapchains = true;
  bool use_resource_tag_hooks = true;
  bool use_dlssg_feature_hooks = true;
  bool retry_after_reshade_device_init = true;
  bool query_resource_tag_info = true;
  bool rewrite_resource_tags_to_clones = false;
};

inline std::string interposer_file_path = "sl.interposer.dll";
inline bool load_missing_modules = true;
inline bool track_streamline_back_buffers = false;
inline bool rewrite_resource_tags_to_clones = false;

using ResourceTagReplacementCallback = resource_tag_replacement::Callback;
using ResourceTagSubmission = resource_tag_replacement::Submission;
using ResourceTagObservationCallback = resource_tag_replacement::ObservationCallback;
using ResourceTagMutationCallback = resource_tag_replacement::MutationCallback;
using FeatureEvaluationEvent = evaluation::Event;
using FeatureEvaluationStartedCallback = evaluation::BeforeCallback;
using FeatureEvaluationCompletedCallback = evaluation::AfterCallback;
using ConstantsObservation = constants::Observation;
using ConstantsObservationCallback = constants::Callback;

namespace internal {

struct __declspec(uuid("5ab6612c-46b2-4be9-b96b-f8ccc9aabb17")) SharedData {
  std::atomic<InterposerApi> interposer_api = InterposerApi::UNKNOWN;
  cross_addon::CallbackRegistry<swapchain::PresentCallback> swapchain_present_callbacks;
  cross_addon::CallbackRegistry<SwapchainGetBufferCallback> swapchain_get_buffer_callbacks;
  cross_addon::CallbackRegistry<SwapchainGetBufferOverrideCallback> swapchain_get_buffer_override_callbacks;
  cross_addon::CallbackRegistry<swapchain::BeforeResizeCallback> swapchain_before_resize_callbacks;
  cross_addon::vector<const Config*> requested_configs;
  swapchain::InfrastructureState infrastructure_state;
  cross_addon::CallbackRegistry<SwapchainCreateFormatCallback> swapchain_create_format_callbacks;
  swapchain::SwapchainPairs swapchain_pairs;
  swapchain::VulkanSwapchainPairs vulkan_swapchain_pairs;
  cross_addon::vector<bool (*)(bool)> swapchain_owner_refresh_callbacks;
  cross_addon::CallbackRegistry<ResourceTagReplacementCallback> resource_tag_replacement_callbacks;
  cross_addon::CallbackRegistry<ResourceTagObservationCallback> resource_tag_observation_callbacks;
  cross_addon::CallbackRegistry<ResourceTagMutationCallback> resource_tag_mutation_callbacks;
  cross_addon::CallbackRegistry<FeatureEvaluationStartedCallback> feature_evaluation_started_callbacks;
  cross_addon::CallbackRegistry<FeatureEvaluationCompletedCallback> feature_evaluation_completed_callbacks;
  cross_addon::CallbackRegistry<ConstantsObservationCallback> constants_observation_callbacks;
  swapchain::OuterSwapchainDispatch outer_swapchain_dispatch;
  cross_addon::parallel_flat_hash_map<IDXGISwapChain*, swapchain::NativePresentAssociation, std::shared_mutex>
      native_present_associations;
  cross_addon::CallbackRegistry<swapchain::GameFacingPresentCallback> game_facing_present_callbacks;
};

static cross_addon::Shared<SharedData> shared;
static std::vector<swapchain::PresentCallback> swapchain_present_callbacks;
static std::vector<swapchain::GameFacingPresentCallback> game_facing_present_callbacks;
static std::vector<SwapchainGetBufferCallback> swapchain_get_buffer_callbacks;
static std::vector<SwapchainGetBufferOverrideCallback> swapchain_get_buffer_override_callbacks;
static std::vector<swapchain::BeforeResizeCallback> swapchain_before_resize_callbacks;
static SwapchainCreateFormatCallback swapchain_create_format_callback = nullptr;
static Config config = {};
static Config requested_config = {};
static bool attached = false;
static std::string logged_missing_interposer_path;
static HMODULE hooked_interposer = nullptr;
static std::string hooked_interposer_path;
static HMODULE logged_v1_interposer = nullptr;
static std::atomic<InterposerApi> interposer_api = InterposerApi::UNKNOWN;

// Latest registered format policy wins; withdrawal reveals the previous policy.
inline void SetSwapchainCreateFormatCallback(SwapchainCreateFormatCallback callback) {
  if (swapchain_create_format_callback == callback) return;
  if (attached) {
    auto& callbacks = shared.data->swapchain_create_format_callbacks;
    callbacks.Register(callback);
    callbacks.Unregister(swapchain_create_format_callback);
    if (callback != nullptr) v2::NotifyCallbackDemandChanged();
  }
  swapchain_create_format_callback = callback;
}

static DXGI_FORMAT DispatchSwapchainCreateFormat(DXGI_FORMAT format) {
  const auto& callbacks = shared.data->swapchain_create_format_callbacks;
  return callbacks.empty() ? format : callbacks.Callbacks().back()(format);
}

static void DispatchTagReplacements(const resource_tag_replacement::Submission& submission,
                                    cross_addon::vector<resource_tag_replacement::Replacement>* replacements) {
  for (const auto callback : shared.data->resource_tag_observation_callbacks.Callbacks()) {
    callback(submission);
  }
  for (const auto callback : shared.data->resource_tag_mutation_callbacks.Callbacks()) {
    callback(submission, replacements);
  }
  for (const auto callback : shared.data->resource_tag_replacement_callbacks.Callbacks()) {
    callback(submission.viewport, submission.frame_index, replacements);
  }
}

static void DispatchEvaluationBefore(const evaluation::Event& event) {
  for (const auto callback : shared.data->feature_evaluation_started_callbacks.Callbacks()) callback(event);
}

static void DispatchEvaluationAfter(const evaluation::Event& event, uint32_t result) {
  for (const auto callback : shared.data->feature_evaluation_completed_callbacks.Callbacks()) callback(event, result);
}

static void DispatchConstants(const constants::Observation& observation) {
  for (const auto callback : shared.data->constants_observation_callbacks.Callbacks()) callback(observation);
}

static bool LookupTaggedResource(void* native, resource_tag_replacement::ResourceLookup* result) {
  if (!config.query_resource_tag_info && !config.rewrite_resource_tags_to_clones) {
    return false;
  }
  return utils::resource::GetResourceInfo(
      reshade::api::resource{reinterpret_cast<uintptr_t>(native)},
      [result](const utils::resource::ResourceInfo& info) {
        if (config.rewrite_resource_tags_to_clones && info.clone_enabled && info.clone.handle != 0u) {
          result->native = reinterpret_cast<void*>(static_cast<uintptr_t>(info.clone.handle));
          result->desc = info.clone_desc;
          result->cloned = true;
        } else {
          result->desc = info.desc;
        }
      });
}

static bool DispatchSwapchainGetBuffer(IDXGISwapChain* swapchain, UINT index, REFIID iid,
                                       IUnknown* original, IUnknown** returned) {
  for (const auto callback : shared.data->swapchain_get_buffer_callbacks.Callbacks()) {
    callback(swapchain, index, iid, original);
  }
  for (const auto callback : shared.data->swapchain_get_buffer_override_callbacks.Callbacks()) {
    if (!callback(swapchain, index, iid, original, returned)) return false;
  }
  return true;
}

static HRESULT DispatchBeforeSwapchainResize(IDXGISwapChain* swapchain) {
  for (const auto callback : shared.data->swapchain_before_resize_callbacks.Callbacks()) {
    const HRESULT result = callback(swapchain);
    if (FAILED(result)) return result;
  }
  return S_OK;
}

static bool DispatchSwapchainPresent(IDXGISwapChain* swapchain, UINT interval, UINT flags,
                                     const DXGI_PRESENT_PARAMETERS* parameters, bool present1,
                                     bool after, HRESULT result, swapchain::GameFacingPresentScope* game_facing) {
  bool continue_present = true;
  // Pre-Present runs game-facing callbacks (e.g. NR) before swapchain conversion;
  // post-Present reverses that order.
  for (int phase = 0; phase < 2; ++phase) {
    const bool dispatch_game_facing = (!after && phase == 0) || (after && phase == 1);
    if (dispatch_game_facing) {
      if (game_facing == nullptr) continue;
      for (const auto callback : shared.data->game_facing_present_callbacks.Callbacks()) {
        continue_present = callback(swapchain, interval, flags, parameters, present1, after, result, game_facing)
                           && continue_present;
      }
    } else {
      for (const auto callback : shared.data->swapchain_present_callbacks.Callbacks()) {
        continue_present = callback(swapchain, interval, flags, parameters, present1, after, result)
                           && continue_present;
      }
    }
  }
  return continue_present;
}

static std::string GetInterposerPath() {
  return config.interposer_file_path.empty()
             ? interposer_file_path
             : config.interposer_file_path;
}

static void LogHookResult(const char* group, const utils::detour::ExportInstallResult& result) {
  utils::log::i(
      "utils::dlss::streamline ", group,
      " hooks active ", result.Active(), "/", result.requested,
      " (new ", result.installed,
      ", existing ", result.already_installed,
      ", missing ", result.missing,
      ", failed ", result.failed, ").");
  if (result.error) {
    utils::log::e("utils::dlss::streamline ", group, " hooks failed: ", result.error.message());
  }
}

static bool UnhookGroup(const char* group, const auto& hooks) {
  try {
    utils::detour::Uninstall(hooks);
  } catch (const std::exception& error) {
    utils::log::e("utils::dlss::streamline failed to remove ", group, " hooks: ", error.what());
    return false;
  }
  return true;
}

static bool UnhookInterposer() {
  bool success = true;
  if (shared.data != nullptr && shared.IsEventHandler()) {
    success = v2::UpdateFeatureFunctionHooks(false) && success;
    if (success && v2::feature_function_shared.data != nullptr) {
      v2::feature_function_shared.data->invoke_options = nullptr;
      v2::feature_function_shared.data->evaluation_active = nullptr;
    }
  }
  success = UnhookGroup("v1 constants", v1::CONSTANTS_INTERPOSER_HOOKS) && success;
  success = UnhookGroup("v1 feature enabled", v1::FEATURE_ENABLED_INTERPOSER_HOOKS) && success;
  success = UnhookGroup("constants", v2::CONSTANTS_INTERPOSER_HOOKS) && success;
  success = UnhookGroup(
                "v1 feature evaluation",
                v1::FEATURE_EVALUATION_INTERPOSER_HOOKS)
            && success;
  success = UnhookGroup("v1 resource tag", v1::RESOURCE_TAG_INTERPOSER_HOOKS) && success;
  success = UnhookGroup(
                "feature evaluation",
                v2::FEATURE_EVALUATION_INTERPOSER_HOOKS)
            && success;
  success = UnhookGroup("DLSSG", v2::DLSSG_INTERPOSER_HOOKS) && success;
  success = UnhookGroup("resource tag", v2::RESOURCE_TAG_INTERPOSER_HOOKS) && success;
  success = UnhookGroup("init", v2::INIT_INTERPOSER_HOOKS) && success;
  if (success) {
    v2::Real_slDLSSGSetOptions = nullptr;
    hooked_interposer = nullptr;
    hooked_interposer_path.clear();
    interposer_api.store(InterposerApi::UNKNOWN, std::memory_order_release);
  }
  return success;
}

static bool RefreshSharedHooks(bool update_config) {
  if (shared.data == nullptr || !shared.IsEventHandler()) return true;
  if (update_config) {
    const auto& requests = shared.data->requested_configs;
    assert(!requests.empty());
    config = *requests.front();
    if (swapchain::internal::selected_interposer_path.empty()) {
      swapchain::internal::selected_interposer_path = config.interposer_file_path;
    }
    for (const auto* request : std::span(requests).subspan(1)) {
      config.load_missing_modules |= request->load_missing_modules;
      config.track_streamline_back_buffers |= request->track_streamline_back_buffers;
      config.wrap_outer_swapchains |= request->wrap_outer_swapchains;
      config.use_resource_tag_hooks |= request->use_resource_tag_hooks;
      config.use_dlssg_feature_hooks |= request->use_dlssg_feature_hooks;
      config.retry_after_reshade_device_init |= request->retry_after_reshade_device_init;
      config.query_resource_tag_info |= request->query_resource_tag_info;
      config.rewrite_resource_tags_to_clones |= request->rewrite_resource_tags_to_clones;
    }
    swapchain::internal::wrap_outer_swapchains.store(config.wrap_outer_swapchains, std::memory_order_release);
  }
  const bool wants_swapchain_hooks = config.wrap_outer_swapchains || config.track_streamline_back_buffers
                                    || !shared.data->swapchain_create_format_callbacks.empty()
                                    || !shared.data->swapchain_present_callbacks.empty()
                                    || !shared.data->game_facing_present_callbacks.empty()
                                    || !shared.data->swapchain_get_buffer_callbacks.empty()
                                    || !shared.data->swapchain_get_buffer_override_callbacks.empty()
                                    || !shared.data->swapchain_before_resize_callbacks.empty();
  if (wants_swapchain_hooks && swapchain::internal::present_callback.load(std::memory_order_acquire) == nullptr) {
    swapchain::internal::create_format_callback.store(
        &DispatchSwapchainCreateFormat, std::memory_order_release);
    auto expected = static_cast<swapchain::internal::PresentDispatchCallback>(nullptr);
    if (swapchain::internal::present_callback.compare_exchange_strong(expected, &DispatchSwapchainPresent)
        || expected == &DispatchSwapchainPresent) {
      swapchain::internal::buffer_callback = &DispatchSwapchainGetBuffer;
      swapchain::internal::before_resize_callback = &DispatchBeforeSwapchainResize;
    }
  }
  if (!swapchain::internal::ConfigureLoadRetry()) return false;
  if (update_config && wants_swapchain_hooks) {
    std::array<void*, 2> retained_targets = {};
    shared.data->native_present_associations.for_each([&](const auto& entry) {
      retained_targets = entry.second.targets;
    });
    if (retained_targets[0] != nullptr && !swapchain::internal::InstallNativePresentHooks(retained_targets)) return false;
  }
  shared.data->outer_swapchain_dispatch.callbacks.store(
      swapchain::internal::GetOuterSwapchainCallbacks(), std::memory_order_release);
  const auto module_path = GetInterposerPath();
  if (hooked_interposer != nullptr && hooked_interposer_path != module_path) {
    if (!UnhookInterposer()) return false;
  }

  const bool back_buffers_tracked = swapchain::TrackBackBuffers(config.track_streamline_back_buffers);
  const auto tag_dispatch = shared.data->resource_tag_observation_callbacks.empty()
                                    && shared.data->resource_tag_mutation_callbacks.empty()
                                    && shared.data->resource_tag_replacement_callbacks.empty()
                                ? nullptr
                                : &DispatchTagReplacements;
  v1::dispatch_tag_replacements.store(tag_dispatch, std::memory_order_release);
  v2::dispatch_tag_replacements.store(tag_dispatch, std::memory_order_release);
  v2::feature_function_shared.data->invoke_options = &v2::InvokeDLSSGSetOptions;
  v2::feature_function_shared.data->evaluation_active = &v2::IsFeatureEvaluationActiveOnCurrentThread;
  v1::dispatch_evaluation_before = (shared.data->feature_evaluation_started_callbacks.empty()
                                        ? nullptr
                                        : &DispatchEvaluationBefore);
  v2::dispatch_evaluation_before = v1::dispatch_evaluation_before;
  v1::dispatch_evaluation_after = (shared.data->feature_evaluation_completed_callbacks.empty()
                                       ? nullptr
                                       : &DispatchEvaluationAfter);
  v2::dispatch_evaluation_after = v1::dispatch_evaluation_after;
  const bool observe_shared_evaluation = v1::dispatch_evaluation_before != nullptr || v1::dispatch_evaluation_after != nullptr;
  HMODULE sl_interposer = nullptr;
  if (!module_path.empty()) {
    sl_interposer = swapchain::internal::GetSelectedInterposer();
    if (sl_interposer == nullptr && config.load_missing_modules) {
      sl_interposer = LoadLibraryA(module_path.c_str());
    }
  }
  if (sl_interposer == nullptr) {
    if (!module_path.empty() && logged_missing_interposer_path != module_path) {
      logged_missing_interposer_path = module_path;
      utils::log::w("Streamline interposer not found: ", module_path.c_str());
    }
    shared.data->interposer_api.store(interposer_api.load(std::memory_order_acquire), std::memory_order_release);
    return false;
  }

  if (hooked_interposer != nullptr && hooked_interposer != sl_interposer) {
    if (!UnhookInterposer()) {
      shared.data->interposer_api.store(interposer_api.load(std::memory_order_acquire), std::memory_order_release);
      return false;
    }
  }

  hooked_interposer = sl_interposer;
  hooked_interposer_path = module_path;
  logged_missing_interposer_path.clear();
  {
    auto& features = *v2::feature_function_shared.data;
    const std::scoped_lock lock(features.mutex);
    if (features.interposer != sl_interposer) {
      v2::command_list_shared.data->render_api.store(sl::RenderAPI::eCount, std::memory_order_release);
      features.interposer = sl_interposer;
      features.addresses = {};
    }
  }

  // Streamline 1.x exports use incompatible signatures for functions such as
  // slSetTag and slEvaluateFeature. slGetFeatureVersion was added with the
  // Streamline 2.x API that introduced the signatures implemented below.
  if (GetProcAddress(sl_interposer, "slGetFeatureVersion") == nullptr) {
    interposer_api.store(InterposerApi::V1, std::memory_order_release);
    shared.data->interposer_api.store(InterposerApi::V1, std::memory_order_release);
    if (logged_v1_interposer != sl_interposer) {
      logged_v1_interposer = sl_interposer;
      utils::log::w(
          "utils::dlss::streamline detected a v1 Streamline interposer; using v1 hooks.");
    }
    bool required_hooks_active = true;
    if (!shared.data->constants_observation_callbacks.empty()
        || (v1::callback_shared.data != nullptr && !v1::callback_shared.data->set_constants_callbacks.empty())) {
      const auto result = utils::detour::Install(sl_interposer, v1::CONSTANTS_INTERPOSER_HOOKS);
      LogHookResult("v1 constants", result);
      required_hooks_active = result.Complete() && required_hooks_active;
    } else {
      required_hooks_active = UnhookGroup("v1 constants", v1::CONSTANTS_INTERPOSER_HOOKS) && required_hooks_active;
    }
    if (v1::callback_shared.data != nullptr && !v1::callback_shared.data->set_feature_enabled_callbacks.empty()) {
      const auto result = utils::detour::Install(sl_interposer, v1::FEATURE_ENABLED_INTERPOSER_HOOKS);
      LogHookResult("v1 feature enabled", result);
      required_hooks_active = result.Complete() && required_hooks_active;
    } else {
      required_hooks_active = UnhookGroup("v1 feature enabled", v1::FEATURE_ENABLED_INTERPOSER_HOOKS) && required_hooks_active;
    }
    if (observe_shared_evaluation || (v1::callback_shared.data != nullptr
                                     && (!v1::callback_shared.data->feature_evaluate_callbacks.empty()
                                         || !v1::callback_shared.data->feature_evaluated_callbacks.empty()))) {
      const auto result = utils::detour::Install(
          sl_interposer,
          v1::FEATURE_EVALUATION_INTERPOSER_HOOKS);
      LogHookResult("v1 feature evaluation", result);
      required_hooks_active = result.Complete() && required_hooks_active;
    } else {
      required_hooks_active = UnhookGroup("v1 feature evaluation", v1::FEATURE_EVALUATION_INTERPOSER_HOOKS) && required_hooks_active;
    }
    if (config.use_resource_tag_hooks) {
      const auto result = utils::detour::Install(sl_interposer, v1::RESOURCE_TAG_INTERPOSER_HOOKS);
      LogHookResult("v1 resource tag", result);
      required_hooks_active = result.Complete() && required_hooks_active;
    } else {
      required_hooks_active = UnhookGroup("v1 resource tag", v1::RESOURCE_TAG_INTERPOSER_HOOKS)
                              && required_hooks_active;
    }
    return required_hooks_active && back_buffers_tracked;
  }
  interposer_api.store(InterposerApi::V2, std::memory_order_release);
  shared.data->interposer_api.store(InterposerApi::V2, std::memory_order_release);
  logged_v1_interposer = nullptr;
  if (!UnhookGroup(
          "v1 feature evaluation",
          v1::FEATURE_EVALUATION_INTERPOSER_HOOKS)) {
    return false;
  }

  v2::rewrite_resource_tags_to_clones = config.rewrite_resource_tags_to_clones;

  bool required_hooks_active = true;
  if (!shared.data->constants_observation_callbacks.empty()
      || !v2::GetSlotCallbacks(&v2::CallbackSlots::constants).empty()
      || (v2::evaluation_callback_shared.data != nullptr && !v2::evaluation_callback_shared.data->constants_callbacks.empty())) {
    const auto result = utils::detour::Install(sl_interposer, v2::CONSTANTS_INTERPOSER_HOOKS);
    LogHookResult("constants", result);
    required_hooks_active = result.Complete() && required_hooks_active;
  } else {
    required_hooks_active = UnhookGroup("constants", v2::CONSTANTS_INTERPOSER_HOOKS) && required_hooks_active;
  }
  if (config.use_resource_tag_hooks) {
    const auto init_result = utils::detour::Install(sl_interposer, v2::INIT_INTERPOSER_HOOKS);
    const auto tag_result = utils::detour::Install(sl_interposer, v2::RESOURCE_TAG_INTERPOSER_HOOKS);
    LogHookResult("init", init_result);
    LogHookResult("resource tag", tag_result);
    required_hooks_active = tag_result.Active() != 0u && required_hooks_active;
  } else {
    required_hooks_active = UnhookGroup("resource tag", v2::RESOURCE_TAG_INTERPOSER_HOOKS) && required_hooks_active;
    required_hooks_active = UnhookGroup("init", v2::INIT_INTERPOSER_HOOKS) && required_hooks_active;
  }

  if (config.use_dlssg_feature_hooks) {
    const auto result = utils::detour::Install(sl_interposer, v2::DLSSG_INTERPOSER_HOOKS);
    LogHookResult("DLSSG", result);
    required_hooks_active = result.Complete() && required_hooks_active;
  } else {
    required_hooks_active = UnhookGroup("DLSSG", v2::DLSSG_INTERPOSER_HOOKS) && required_hooks_active;
  }

  if (observe_shared_evaluation || !v2::GetSlotCallbacks(&v2::CallbackSlots::prepare).empty()
      || (v2::evaluation_callback_shared.data != nullptr
          && (!v2::evaluation_callback_shared.data->prepare_callbacks.empty()
              || !v2::evaluation_callback_shared.data->observer_callbacks.empty()
              || !v2::evaluation_callback_shared.data->evaluated_callbacks.empty()))) {
    const auto result = utils::detour::Install(
        sl_interposer,
        v2::FEATURE_EVALUATION_INTERPOSER_HOOKS);
    LogHookResult("feature evaluation", result);
    required_hooks_active = result.Complete() && required_hooks_active;
  } else {
    required_hooks_active = UnhookGroup(
                                "feature evaluation",
                                v2::FEATURE_EVALUATION_INTERPOSER_HOOKS)
                            && required_hooks_active;
  }

  return v2::UpdateFeatureFunctionHooks(config.use_dlssg_feature_hooks) && required_hooks_active && back_buffers_tracked;
}

static bool NotifyHookDemandChanged(bool update_config = false) {
  if (shared.data == nullptr) return true;
  bool success = true;
  for (const auto refresh : shared.data->swapchain_owner_refresh_callbacks) {
    success = refresh(update_config) && success;
  }
  return success;
}

static void OnInitDevice(reshade::api::device* device) {
  if (device == nullptr || device->get_api() != reshade::api::device_api::d3d12) return;
  utils::log::i(
      "utils::dlss::streamline OnInitDevice begin: device=", static_cast<void*>(device),
      ", interposer=", static_cast<void*>(hooked_interposer),
      ", loaded_interposer=", static_cast<void*>(swapchain::internal::GetSelectedInterposer()),
      ", retry_enabled=", config.retry_after_reshade_device_init,
      ", factory_probe_pending=", swapchain::internal::late_load_factory_probe_pending.load(std::memory_order_acquire),
      ", v1=", interposer_api.load(std::memory_order_acquire) == InterposerApi::V1);
  if (config.retry_after_reshade_device_init) {
    (void)RefreshSharedHooks(false);
  }
  bool create_hooked = false;
  {
    const std::shared_lock lock(swapchain::internal::hook_mutex);
    create_hooked = swapchain::internal::create_hook_installed;
  }
  if (!create_hooked || swapchain::internal::late_load_factory_probe_pending.load(std::memory_order_acquire)) {
    utils::log::i("StreamlineSwapchain: factory probe from OnInitDevice: create_hooked=", create_hooked);
    swapchain::HookStreamlineSwapchainFactoryMethods();
  }
  if (hooked_interposer == nullptr) {
    utils::log::i("utils::dlss::streamline OnInitDevice skipped: interposer unavailable");
    return;
  }
  utils::log::i("utils::dlss::streamline OnInitDevice complete: device=", static_cast<void*>(device),
                ", factory_probe_pending=", swapchain::internal::late_load_factory_probe_pending.load(std::memory_order_acquire));
}

static void OnPresentationQueue(
    reshade::api::command_queue* queue,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect* source_rect,
    const reshade::api::rect* dest_rect,
    uint32_t dirty_rect_count,
    const reshade::api::rect* dirty_rects) {
  if (!config.track_streamline_back_buffers) return;
  swapchain::ObserveReShadePresent(queue, swapchain);
}

static void OnCallbackDemandChanged() {
  RefreshSharedHooks(false);
}

}  // namespace internal

static void RegisterOnResourceTagReplacementCallback(ResourceTagReplacementCallback callback) {
  if (internal::attached && internal::shared.data->resource_tag_replacement_callbacks.Register(callback)) {
    v2::NotifyCallbackDemandChanged();
  }
}

static void UnregisterOnResourceTagReplacementCallback(ResourceTagReplacementCallback callback) {
  if (internal::attached && internal::shared.data->resource_tag_replacement_callbacks.Unregister(callback)) {
    v2::NotifyCallbackDemandChanged();
  }
}

static void RegisterOnResourceTagObservationCallback(ResourceTagObservationCallback callback) {
  if (internal::attached && internal::shared.data->resource_tag_observation_callbacks.Register(callback)) {
    v2::NotifyCallbackDemandChanged();
  }
}

static void UnregisterOnResourceTagObservationCallback(ResourceTagObservationCallback callback) {
  if (internal::attached && internal::shared.data->resource_tag_observation_callbacks.Unregister(callback)) {
    v2::NotifyCallbackDemandChanged();
  }
}

static void RegisterOnResourceTagMutationCallback(ResourceTagMutationCallback callback) {
  if (internal::attached && internal::shared.data->resource_tag_mutation_callbacks.Register(callback)) {
    v2::NotifyCallbackDemandChanged();
  }
}

static void UnregisterOnResourceTagMutationCallback(ResourceTagMutationCallback callback) {
  if (internal::attached && internal::shared.data->resource_tag_mutation_callbacks.Unregister(callback)) {
    v2::NotifyCallbackDemandChanged();
  }
}

static void RegisterOnFeatureEvaluationStartedCallback(FeatureEvaluationStartedCallback callback) {
  if (internal::attached && internal::shared.data->feature_evaluation_started_callbacks.Register(callback)) {
    v2::NotifyCallbackDemandChanged();
  }
}

static void UnregisterOnFeatureEvaluationStartedCallback(FeatureEvaluationStartedCallback callback) {
  if (internal::attached && internal::shared.data->feature_evaluation_started_callbacks.Unregister(callback)) {
    v2::NotifyCallbackDemandChanged();
  }
}

static void RegisterOnFeatureEvaluationCompletedCallback(FeatureEvaluationCompletedCallback callback) {
  if (internal::attached && internal::shared.data->feature_evaluation_completed_callbacks.Register(callback)) {
    v2::NotifyCallbackDemandChanged();
  }
}

static void UnregisterOnFeatureEvaluationCompletedCallback(FeatureEvaluationCompletedCallback callback) {
  if (internal::attached && internal::shared.data->feature_evaluation_completed_callbacks.Unregister(callback)) {
    v2::NotifyCallbackDemandChanged();
  }
}

static void RegisterOnConstantsObservationCallback(ConstantsObservationCallback callback) {
  if (internal::attached && internal::shared.data->constants_observation_callbacks.Register(callback)) {
    v2::NotifyCallbackDemandChanged();
  }
}

static void UnregisterOnConstantsObservationCallback(ConstantsObservationCallback callback) {
  if (internal::attached && internal::shared.data->constants_observation_callbacks.Unregister(callback)) {
    v2::NotifyCallbackDemandChanged();
  }
}

static InterposerApi GetInterposerApi() {
  return internal::shared.data == nullptr ? InterposerApi::UNKNOWN
                                          : internal::shared.data->interposer_api.load(std::memory_order_acquire);
}

static bool EnsureInterposerLoaded(const std::string& module_path = {}) {
  const std::string path = module_path.empty()
                               ? internal::GetInterposerPath()
                               : module_path;
  if (path.empty()) return false;
  HMODULE module = GetModuleHandleA(path.c_str());
  if (module == nullptr) {
    module = LoadLibraryA(path.c_str());
  }
  if (module == nullptr) return false;
  return !internal::attached || internal::NotifyHookDemandChanged();
}

template <typename Callback>
static bool RegisterCallback(std::vector<Callback>* local_callbacks, Callback callback) {
  if (callback == nullptr || std::ranges::find(*local_callbacks, callback) != local_callbacks->end()) return false;
  local_callbacks->push_back(callback);
  return true;
}

template <typename Callback>
static bool UnregisterCallback(std::vector<Callback>* local_callbacks, Callback callback) {
  return std::erase(*local_callbacks, callback) != 0u;
}

static void RegisterOnSwapchainPresentCallback(internal::swapchain::PresentCallback callback) {
  if (!RegisterCallback(&internal::swapchain_present_callbacks, callback)) return;
  if (internal::attached) {
    v2::RegisterCallback(&internal::shared.data->swapchain_present_callbacks, callback);
  }
}

static void UnregisterOnSwapchainPresentCallback(internal::swapchain::PresentCallback callback) {
  if (!UnregisterCallback(&internal::swapchain_present_callbacks, callback)) return;
  if (internal::attached) {
    internal::shared.data->swapchain_present_callbacks.Unregister(callback);
  }
}

// Only the host-facing outer Present boundary delivers this subscription.
// Extracted/native calls retain the legacy subscription and forwarding path.
static void RegisterOnGameFacingSwapchainPresentCallback(internal::swapchain::GameFacingPresentCallback callback) {
  if (!RegisterCallback(&internal::game_facing_present_callbacks, callback)) return;
  if (internal::attached) {
    v2::RegisterCallback(&internal::shared.data->game_facing_present_callbacks, callback);
  }
}

static void UnregisterOnGameFacingSwapchainPresentCallback(internal::swapchain::GameFacingPresentCallback callback) {
  if (!UnregisterCallback(&internal::game_facing_present_callbacks, callback)) return;
  if (internal::attached) {
    internal::shared.data->game_facing_present_callbacks.Unregister(callback);
  }
}

static HRESULT CallOriginalSwapchainPresent(IDXGISwapChain* swapchain, UINT interval, UINT flags,
                                            const DXGI_PRESENT_PARAMETERS* parameters, bool present1) {
  internal::swapchain::OuterSwapchain* wrapper = nullptr;
  if (swapchain != nullptr && SUCCEEDED(swapchain->QueryInterface(__uuidof(internal::swapchain::OuterSwapchain), reinterpret_cast<void**>(&wrapper)))) {
    const HRESULT result = wrapper->PresentUnderlying(interval, flags, parameters, present1);
    wrapper->Release();
    return result;
  }
  return E_NOINTERFACE;
}

static void RegisterOnSwapchainGetBufferCallback(SwapchainGetBufferCallback callback) {
  if (!RegisterCallback(&internal::swapchain_get_buffer_callbacks, callback)) return;
  if (internal::attached) {
    v2::RegisterCallback(&internal::shared.data->swapchain_get_buffer_callbacks, callback);
  }
}

static void UnregisterOnSwapchainGetBufferCallback(SwapchainGetBufferCallback callback) {
  if (!UnregisterCallback(&internal::swapchain_get_buffer_callbacks, callback)) return;
  if (internal::attached) {
    internal::shared.data->swapchain_get_buffer_callbacks.Unregister(callback);
  }
}

static void RegisterOnSwapchainGetBufferOverrideCallback(SwapchainGetBufferOverrideCallback callback) {
  if (!RegisterCallback(&internal::swapchain_get_buffer_override_callbacks, callback)) return;
  if (internal::attached) {
    v2::RegisterCallback(&internal::shared.data->swapchain_get_buffer_override_callbacks, callback);
  }
}

static void UnregisterOnSwapchainGetBufferOverrideCallback(SwapchainGetBufferOverrideCallback callback) {
  if (!UnregisterCallback(&internal::swapchain_get_buffer_override_callbacks, callback)) return;
  if (internal::attached) {
    internal::shared.data->swapchain_get_buffer_override_callbacks.Unregister(callback);
  }
}

static void RegisterOnSwapchainBeforeResizeCallback(internal::swapchain::BeforeResizeCallback callback) {
  if (!RegisterCallback(&internal::swapchain_before_resize_callbacks, callback)) return;
  if (internal::attached) {
    v2::RegisterCallback(&internal::shared.data->swapchain_before_resize_callbacks, callback);
  }
}

static void UnregisterOnSwapchainBeforeResizeCallback(internal::swapchain::BeforeResizeCallback callback) {
  if (!UnregisterCallback(&internal::swapchain_before_resize_callbacks, callback)) return;
  if (internal::attached) {
    internal::shared.data->swapchain_before_resize_callbacks.Unregister(callback);
  }
}

// Bypass only our substitution; Streamline still resolves its own virtual buffer.
static HRESULT GetOriginalSwapchainBuffer(
    IDXGISwapChain* swapchain, UINT index, REFIID iid, void** surface) {
  internal::swapchain::OuterSwapchain* wrapper = nullptr;
  if (swapchain != nullptr && SUCCEEDED(swapchain->QueryInterface(__uuidof(internal::swapchain::OuterSwapchain), reinterpret_cast<void**>(&wrapper)))) {
    const HRESULT result = wrapper->GetUnderlyingBuffer(index, iid, surface);
    wrapper->Release();
    return result;
  }
  return E_NOINTERFACE;
}

static IDXGISwapChain* FindStreamlineSwapchain(reshade::api::swapchain* swapchain) {
  IDXGISwapChain* found = nullptr;
  internal::swapchain::swapchain_pairs->for_each([&](const auto& entry) {
    const auto& [streamline_swapchain, reshade_swapchain] = entry;
    if (reshade_swapchain == swapchain) {
      found = streamline_swapchain;
    }
  });
  return found;
}

static bool IsStreamlineSwapchain(reshade::api::swapchain* swapchain) {
  if (swapchain == nullptr) return false;
  if (FindStreamlineSwapchain(swapchain) != nullptr) return true;
  auto* device = swapchain->get_device();
  return device != nullptr && device->get_api() == reshade::api::device_api::vulkan
         && GetInterposerApi() != InterposerApi::UNKNOWN
         && internal::swapchain::vulkan_swapchain_pairs->contains(swapchain->get_native());
}

static reshade::api::swapchain* FindReShadeSwapchain(IDXGISwapChain* swapchain) {
  reshade::api::swapchain* found = nullptr;
  internal::swapchain::swapchain_pairs->if_contains(
      swapchain, [&](const auto& entry) {
        const auto& [streamline_swapchain, reshade_swapchain] = entry;
        (void)streamline_swapchain;
        found = reshade_swapchain;
      });
  return found;
}

static bool IsCreatingSwapchain() {
  const auto* callbacks = internal::swapchain::outer_swapchain_dispatch->callbacks.load(std::memory_order_acquire);
  return callbacks != nullptr && callbacks->is_creating_swapchain();
}

[[nodiscard]] static internal::swapchain::HookStatus GetSwapchainHookStatus() {
  const auto* observations = internal::swapchain::infrastructure_state;
  const std::shared_lock observations_lock(observations->mutex);
  const bool has_outer_swapchain = internal::swapchain::outer_swapchain_dispatch->count.load(std::memory_order_relaxed) != 0u;
  return {
      .diagnostics_enabled = observations->diagnostics_enabled.load(std::memory_order_relaxed),
      .interposer_loaded = observations->topology.interposer_loaded,
      .factory_hooked = observations->factory_hooked,
      .swapchain_present_hooked = has_outer_swapchain,
      .swapchain_present1_hooked = has_outer_swapchain,
      .observed_reshade_swapchains = observations->observed_reshade_swapchains,
      .interposer_reshade_swapchains = observations->interposer_reshade_swapchains,
      .present_calls = observations->streamline_present_calls,
      .present1_calls = observations->streamline_present1_calls,
  };
}

[[nodiscard]] static internal::swapchain::StartupTopologyStatus GetSwapchainStartupTopologyStatus() {
  const auto* observations = internal::swapchain::infrastructure_state;
  const std::shared_lock lock(observations->mutex);
  return observations->topology;
}

[[nodiscard]] static bool UseReShadePresentForStreamlineSwapchain() {
  return internal::swapchain::internal::UseReShadePresentForStreamlineSwapchain();
}

static void SetSwapchainDiagnosticsEnabled(bool enabled) {
  internal::swapchain::infrastructure_state->diagnostics_enabled.store(enabled, std::memory_order_relaxed);
}

struct InfrastructureDiagnostics {
  uint64_t observed_devices = 0u;
  uint64_t interposer_devices = 0u;
  uint64_t observed_queues = 0u;
  uintptr_t latest_device = 0u;
  uintptr_t latest_queue = 0u;
  uint64_t tracked_dxgi_swapchains = 0u;
  uint64_t tracked_vulkan_swapchains = 0u;
  uint64_t streamline_present_calls = 0u;
  uint64_t streamline_present1_calls = 0u;
  uint64_t reshade_present_events = 0u;
  uint64_t latest_streamline_present_before_sequence = 0u;
  uint64_t latest_streamline_present_after_sequence = 0u;
  uint64_t latest_reshade_present_sequence = 0u;
  uintptr_t latest_streamline_present_swapchain = 0u;
  uintptr_t latest_reshade_present_swapchain = 0u;
  uintptr_t latest_reshade_present_queue = 0u;
};

[[nodiscard]] static InfrastructureDiagnostics GetInfrastructureDiagnostics() {
  const auto* observations = internal::swapchain::infrastructure_state;
  InfrastructureDiagnostics diagnostics;
  {
    const std::shared_lock lock(observations->mutex);
    diagnostics = {
        .observed_devices = observations->observed_devices,
        .interposer_devices = observations->interposer_devices,
        .observed_queues = observations->observed_queues,
        .latest_device = observations->latest_device,
        .latest_queue = observations->latest_queue,
        .streamline_present_calls = observations->streamline_present_calls,
        .streamline_present1_calls = observations->streamline_present1_calls,
        .reshade_present_events = observations->reshade_present_events,
        .latest_streamline_present_before_sequence = observations->latest_streamline_present_before_sequence,
        .latest_streamline_present_after_sequence = observations->latest_streamline_present_after_sequence,
        .latest_reshade_present_sequence = observations->latest_reshade_present_sequence,
        .latest_streamline_present_swapchain = observations->latest_streamline_present_swapchain,
        .latest_reshade_present_swapchain = observations->latest_reshade_present_swapchain,
        .latest_reshade_present_queue = observations->latest_reshade_present_queue,
    };
  }
  internal::swapchain::swapchain_pairs->for_each([&](const auto&) {
    ++diagnostics.tracked_dxgi_swapchains;
  });
  internal::swapchain::vulkan_swapchain_pairs->for_each(
      [&](const auto&) { ++diagnostics.tracked_vulkan_swapchains; });
  return diagnostics;
}

// Register before rendering starts. Detach and handoff require the caller to stop
// and drain rendering and vendor callbacks across all participating add-ons.
// DLL pinning keeps code mapped; it does not synchronize registry mutation.
static bool Use(DWORD fdw_reason, const Config& new_config = internal::requested_config) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!internal::attached && !utils::platform::PinModule(reinterpret_cast<const void*>(&Use))) {
        utils::log::e("Streamline: could not pin the add-on for process lifetime.");
        return false;
      }
      if (internal::attached && internal::requested_config.interposer_file_path
                                    != (new_config.interposer_file_path.empty() ? interposer_file_path : new_config.interposer_file_path)) {
        utils::log::e("Streamline: detach before changing the configured interposer path.");
        return false;
      }
      internal::requested_config = new_config;
      if (internal::requested_config.interposer_file_path.empty()) {
        internal::requested_config.interposer_file_path = interposer_file_path;
      }
      internal::requested_config.load_missing_modules &= load_missing_modules;
      internal::requested_config.track_streamline_back_buffers |= track_streamline_back_buffers;
      internal::requested_config.rewrite_resource_tags_to_clones |= rewrite_resource_tags_to_clones;
      internal::shared.RegisterModule();
      if (internal::shared.data == nullptr) return false;
      {
        auto& requests = internal::shared.data->requested_configs;
        if (!requests.empty()
            && requests.front()->interposer_file_path != internal::requested_config.interposer_file_path) {
          utils::log::e("utils::dlss::streamline conflicting cross-addon interposer paths.");
        }
        if (!internal::attached) requests.push_back(&internal::requested_config);
      }
      if (internal::attached) return internal::NotifyHookDemandChanged(true);
      v1::dispatch_constants = &internal::DispatchConstants;
      v2::dispatch_constants = &internal::DispatchConstants;
      v1::lookup_tagged_resource = &internal::LookupTaggedResource;
      v2::lookup_tagged_resource = &internal::LookupTaggedResource;
      internal::swapchain::infrastructure_state = &internal::shared.data->infrastructure_state;
      internal::swapchain::swapchain_pairs = &internal::shared.data->swapchain_pairs;
      internal::swapchain::vulkan_swapchain_pairs = &internal::shared.data->vulkan_swapchain_pairs;
      internal::swapchain::outer_swapchain_dispatch = &internal::shared.data->outer_swapchain_dispatch;
      internal::swapchain::native_present_associations = &internal::shared.data->native_present_associations;
      internal::shared.RegisterCallback(
          &internal::SharedData::swapchain_owner_refresh_callbacks, &internal::RefreshSharedHooks);
      internal::shared.RegisterEvent<reshade::addon_event::init_swapchain>(internal::swapchain::ObserveReShadeSwapchain);
      internal::shared.RegisterEvent<reshade::addon_event::destroy_swapchain>(internal::swapchain::DestroyReShadeSwapchain);
      {
        auto* observations = internal::swapchain::infrastructure_state;
        bool already_initialized = false;
        {
          const std::shared_lock lock(observations->mutex);
          already_initialized = observations->topology.initialized;
        }
        if (!already_initialized) {
          const HMODULE reshade_module = reshade::internal::get_reshade_module_handle();
          const auto& path = internal::shared.data->requested_configs.front()->interposer_file_path;
          const HMODULE interposer_module = path.empty() ? nullptr : GetModuleHandleA(path.c_str());

          bool hook_streamline = false;
          const bool hook_streamline_configured =
              reshade::get_config_value(nullptr, "INSTALL", "HookStreamline", hook_streamline)
              && hook_streamline;
          wchar_t reshade_path[MAX_PATH] = {};
          const DWORD reshade_path_size = GetModuleFileNameW(reshade_module, reshade_path, ARRAYSIZE(reshade_path));
          std::wstring_view reshade_name = (reshade_path_size != 0u
                                                ? std::wstring_view(reshade_path, reshade_path_size)
                                                : std::wstring_view());
          const size_t filename_offset = reshade_name.find_last_of(L"\\/");
          if (filename_offset != std::wstring_view::npos) {
            reshade_name.remove_prefix(filename_offset + 1u);
          }
          const bool is_d3d = reshade_name.size() >= 3u && _wcsnicmp(reshade_name.data(), L"d3d", 3u) == 0;
          const bool is_dxgi = reshade_name.size() >= 4u && _wcsnicmp(reshade_name.data(), L"dxgi", 4u) == 0
                               && (reshade_name.size() == 4u || reshade_name[4u] == L'.');
          const bool module_supports_hook_streamline = !is_d3d && !is_dxgi;

          // A dependency may precede its importer in the PEB loader list, so that list
          // cannot prove which component initiated loading. Absence here is the only
          // immediate proof that ReShade initialized before a future Streamline load.
          const bool streamline_absent_at_addon_start = interposer_module == nullptr;
          const bool hook_streamline_effective =
              hook_streamline_configured && module_supports_hook_streamline;
          const bool hook_installed = internal::swapchain::internal::IsReShadeHookingInterposer(
              reshade_module, interposer_module);
          bool published = false;
          {
            const std::unique_lock lock(observations->mutex);
            if (!observations->topology.initialized) {
              const bool loaded = observations->topology.interposer_loaded || interposer_module != nullptr;
              const bool hooked = observations->topology.reshade_streamline_hook_installed || hook_installed;
              observations->topology = {
                  .initialized = true,
                  .interposer_loaded_at_startup = interposer_module != nullptr,
                  .interposer_loaded = loaded,
                  .reshade_hook_streamline_configured = hook_streamline_configured,
                  .reshade_hook_streamline_effective = hook_streamline_effective,
                  .streamline_absent_at_addon_start = streamline_absent_at_addon_start,
                  .reshade_hooks_streamline = hooked,
                  .reshade_module = reinterpret_cast<uintptr_t>(reshade_module),
                  .interposer_module = (loaded && observations->topology.interposer_module != 0u
                                            ? observations->topology.interposer_module
                                            : reinterpret_cast<uintptr_t>(interposer_module)),
                  .reshade_module_supports_hook_streamline = module_supports_hook_streamline,
                  .reshade_streamline_hook_installed = hooked,
                  .reshade_is_dxgi_proxy = is_dxgi,
                  .initial_factory_creation_observable = interposer_module == nullptr || hook_installed,
              };
              published = true;
            }
          }
          if (published) {
            std::stringstream message;
            message << "StreamlineStartup: loaded=" << std::boolalpha << (interposer_module != nullptr)
                    << " loaded-at-addon-start=" << (interposer_module != nullptr)
                    << " reshade-hook-streamline-configured=" << hook_streamline_configured
                    << " reshade-module-supports-hook-streamline=" << module_supports_hook_streamline
                    << " reshade-hook-streamline-effective=" << hook_streamline_effective
                    << " streamline-absent-at-addon-start=" << streamline_absent_at_addon_start
                    << " reshade-streamline-hook-installed=" << hook_installed
                    << " reshade-is-dxgi-proxy=" << is_dxgi
                    << " initial-factory-creation-observable=" << (interposer_module == nullptr || hook_installed);
            reshade::log::message(reshade::log::level::info, message.str().c_str());
          }
        }
      }
      for (const auto callback : internal::swapchain_present_callbacks) {
        internal::shared.data->swapchain_present_callbacks.Register(callback);
      }
      for (const auto callback : internal::game_facing_present_callbacks) {
        internal::shared.data->game_facing_present_callbacks.Register(callback);
      }
      for (const auto callback : internal::swapchain_get_buffer_callbacks) {
        internal::shared.data->swapchain_get_buffer_callbacks.Register(callback);
      }
      for (const auto callback : internal::swapchain_get_buffer_override_callbacks) {
        internal::shared.data->swapchain_get_buffer_override_callbacks.Register(callback);
      }
      for (const auto callback : internal::swapchain_before_resize_callbacks) {
        internal::shared.data->swapchain_before_resize_callbacks.Register(callback);
      }
      if (internal::swapchain_create_format_callback != nullptr) {
        internal::shared.data->swapchain_create_format_callbacks.Register(internal::swapchain_create_format_callback);
      }
      v1::AttachCallbackRegistryModule();
      v1::notify_callback_demand_changed = &v2::NotifyCallbackDemandChanged;
      v2::AttachCallbackRegistryModules();
      v2::callback_demand_shared.RegisterModule();
      v2::callback_demand_shared.data->callbacks.push_back(&internal::OnCallbackDemandChanged);
      internal::attached = true;
      internal::shared.RegisterEvent<reshade::addon_event::init_device>(internal::OnInitDevice);
      internal::shared.RegisterEvent<reshade::addon_event::init_command_list>(v2::OnInitCommandList);
      internal::shared.RegisterEvent<reshade::addon_event::destroy_command_list>(v2::OnDestroyCommandList);
      internal::shared.RegisterEvent<reshade::addon_event::present>(internal::OnPresentationQueue);
      utils::log::i("utils::dlss::streamline attached.");
#ifdef DEBUG_LEVEL_0
      {
        const auto log_module = [](const char* name, HMODULE module) {
          wchar_t path[MAX_PATH] = {};
          const DWORD length = module == nullptr ? 0u : GetModuleFileNameW(module, path, ARRAYSIZE(path));
          utils::log::i(
              "utils::dlss::streamline module ", name,
              ": loaded ", module != nullptr,
              ", handle ", static_cast<void*>(module),
              ", path ", length == 0u ? std::string{} : std::filesystem::path(path).string());
        };
        log_module("ReShade", reshade::internal::get_reshade_module_handle());
        log_module("dxgi.dll", GetModuleHandleW(L"dxgi.dll"));
        const auto& path = internal::shared.data->requested_configs.front()->interposer_file_path;
        log_module(path.c_str(), path.empty() ? nullptr : GetModuleHandleA(path.c_str()));
        log_module("sl.dlss.dll", GetModuleHandleW(L"sl.dlss.dll"));
        log_module("sl.dlss_g.dll", GetModuleHandleW(L"sl.dlss_g.dll"));
      }
#endif
      return internal::NotifyHookDemandChanged(true);

    case DLL_PROCESS_DETACH: {
      if (!internal::attached) return true;
      const bool was_swapchain_owner = internal::shared.IsEventHandler();
      if (was_swapchain_owner) {
        auto& swapchain_hooks = internal::swapchain::internal::buffer_callback;
        assert(swapchain_hooks == nullptr || swapchain_hooks == &internal::DispatchSwapchainGetBuffer);
        if (!internal::UnhookInterposer()) return false;
        const bool previous_tracking = internal::swapchain::internal::track_back_buffers.exchange(
            false, std::memory_order_acq_rel);
        internal::shared.data->outer_swapchain_dispatch.callbacks.store(nullptr, std::memory_order_release);
        const auto previous_present_callback = internal::swapchain::internal::present_callback.exchange(
            nullptr, std::memory_order_acq_rel);
        const auto previous_buffer_callback = swapchain_hooks;
        const auto previous_before_resize_callback = internal::swapchain::internal::before_resize_callback;
        swapchain_hooks = nullptr;
        internal::swapchain::internal::before_resize_callback = nullptr;
        try {
          const std::unique_lock lock(internal::swapchain::internal::hook_mutex);
          std::vector<detour::Function> factory_hooks;
          if (internal::swapchain::internal::native_present_target != nullptr) {
            factory_hooks.emplace_back(&internal::swapchain::internal::real_native_present,
                                       &internal::swapchain::internal::HookNativePresent);
          }
          if (internal::swapchain::internal::native_present1_target != nullptr) {
            factory_hooks.emplace_back(&internal::swapchain::internal::real_native_present1,
                                       &internal::swapchain::internal::HookNativePresent1);
          }
          if (internal::swapchain::internal::create_hook_installed) {
            factory_hooks.emplace_back(&internal::swapchain::internal::real_create_swapchain,
                                       &internal::swapchain::internal::HookCreateSwapchain);
          }
          if (internal::swapchain::internal::hwnd_hook_installed) {
            factory_hooks.emplace_back(&internal::swapchain::internal::real_create_swapchain_for_hwnd,
                                       &internal::swapchain::internal::HookCreateSwapchainForHwnd<
                                           &internal::swapchain::internal::real_create_swapchain_for_hwnd>);
          }
          if (internal::swapchain::internal::hwnd_distinct_implementation_hook_installed) {
            factory_hooks.emplace_back(&internal::swapchain::internal::real_create_swapchain_for_hwnd_distinct_implementation,
                                       &internal::swapchain::internal::HookCreateSwapchainForHwnd<
                                           &internal::swapchain::internal::real_create_swapchain_for_hwnd_distinct_implementation>);
          }
          if (internal::swapchain::internal::composition_hook_installed) {
            factory_hooks.emplace_back(&internal::swapchain::internal::real_create_swapchain_for_composition,
                                       &internal::swapchain::internal::HookCreateSwapchainForComposition);
          }
          if (!factory_hooks.empty()) {
            detour::Uninstall(factory_hooks);
          }
          internal::swapchain::internal::create_hook_installed = false;
          {
            const std::unique_lock status_lock(internal::swapchain::infrastructure_state->mutex);
            internal::swapchain::infrastructure_state->factory_hooked = false;
          }
          internal::swapchain::internal::hwnd_hook_installed = false;
          internal::swapchain::internal::hwnd_distinct_implementation_hook_installed = false;
          internal::swapchain::internal::composition_hook_installed = false;
          internal::swapchain::internal::real_create_swapchain = nullptr;
          internal::swapchain::internal::native_present_target = nullptr;
          internal::swapchain::internal::native_present1_target = nullptr;
          internal::swapchain::internal::real_native_present = nullptr;
          internal::swapchain::internal::real_native_present1 = nullptr;
          internal::swapchain::internal::real_create_swapchain_for_hwnd = nullptr;
          internal::swapchain::internal::real_create_swapchain_for_hwnd_distinct_implementation = nullptr;
          internal::swapchain::internal::hwnd_hook_target = nullptr;
          internal::swapchain::internal::hwnd_distinct_implementation_hook_target = nullptr;
          internal::swapchain::internal::real_create_swapchain_for_composition = nullptr;
          if (!internal::swapchain::internal::ConfigureLoadRetry()) {
            throw std::runtime_error("StreamlineSwapchain: LoadLibrary retry hook teardown failed");
          }
          if (internal::swapchain::internal::interposer != nullptr) {
            detour::Uninstall(internal::swapchain::internal::UPGRADE_V1_EXPORTS);
            detour::Uninstall(internal::swapchain::internal::UPGRADE_V2_EXPORTS);
            detour::Uninstall(internal::swapchain::internal::FACTORY_EXPORTS);
            internal::swapchain::internal::interposer = nullptr;
          }
          internal::swapchain::internal::selected_interposer_path.clear();
          const std::unique_lock topology_lock(internal::swapchain::infrastructure_state->mutex);
          auto& topology = internal::swapchain::infrastructure_state->topology;
          topology.interposer_loaded = false;
          topology.interposer_module = 0;
          topology.reshade_hooks_streamline = false;
          topology.reshade_streamline_hook_installed = false;
        } catch (const std::exception& error) {
          swapchain_hooks = previous_buffer_callback;
          internal::swapchain::internal::before_resize_callback = previous_before_resize_callback;
          internal::swapchain::internal::present_callback.store(previous_present_callback, std::memory_order_release);
          internal::swapchain::internal::track_back_buffers.store(previous_tracking, std::memory_order_release);
          internal::shared.data->outer_swapchain_dispatch.callbacks.store(
              internal::swapchain::internal::GetOuterSwapchainCallbacks(), std::memory_order_release);
          reshade::log::message(reshade::log::level::error, error.what());
          return false;
        }
        internal::swapchain::internal::create_format_callback.store(nullptr, std::memory_order_release);
      }
      internal::shared.UnregisterEvent<reshade::addon_event::present>(internal::OnPresentationQueue);
      internal::shared.UnregisterEvent<reshade::addon_event::destroy_command_list>(v2::OnDestroyCommandList);
      internal::shared.UnregisterEvent<reshade::addon_event::init_command_list>(v2::OnInitCommandList);
      internal::shared.UnregisterEvent<reshade::addon_event::init_device>(internal::OnInitDevice);
      v1::dispatch_tag_replacements.store(nullptr, std::memory_order_release);
      v2::dispatch_tag_replacements.store(nullptr, std::memory_order_release);
      v1::dispatch_evaluation_before = nullptr;
      v2::dispatch_evaluation_before = nullptr;
      v1::dispatch_evaluation_after = nullptr;
      v2::dispatch_evaluation_after = nullptr;
      v1::dispatch_constants = nullptr;
      v2::dispatch_constants = nullptr;
      v1::lookup_tagged_resource = nullptr;
      v2::lookup_tagged_resource = nullptr;
      internal::attached = false;
      internal::shared.data->resource_tag_replacement_callbacks.WithdrawModule();
      internal::shared.data->resource_tag_observation_callbacks.WithdrawModule();
      internal::shared.data->resource_tag_mutation_callbacks.WithdrawModule();
      internal::shared.data->feature_evaluation_started_callbacks.WithdrawModule();
      internal::shared.data->feature_evaluation_completed_callbacks.WithdrawModule();
      internal::shared.data->constants_observation_callbacks.WithdrawModule();
      internal::shared.data->swapchain_present_callbacks.WithdrawModule();
      internal::shared.data->game_facing_present_callbacks.WithdrawModule();
      internal::shared.data->swapchain_get_buffer_callbacks.WithdrawModule();
      internal::shared.data->swapchain_get_buffer_override_callbacks.WithdrawModule();
      internal::shared.data->swapchain_before_resize_callbacks.WithdrawModule();
      internal::shared.UnregisterEvent<reshade::addon_event::destroy_swapchain>(internal::swapchain::DestroyReShadeSwapchain);
      internal::shared.UnregisterEvent<reshade::addon_event::init_swapchain>(internal::swapchain::ObserveReShadeSwapchain);
      internal::shared.UnregisterCallback(
          &internal::SharedData::swapchain_owner_refresh_callbacks, &internal::RefreshSharedHooks);
      internal::shared.data->swapchain_create_format_callbacks.WithdrawModule();
      std::erase(internal::shared.data->requested_configs, &internal::requested_config);
      internal::shared.UnregisterModule();
      if (internal::shared.data->requested_configs.empty()) {
        internal::shared.data->interposer_api.store(InterposerApi::UNKNOWN, std::memory_order_release);
        auto& features = *v2::feature_function_shared.data;
        const std::scoped_lock lock(features.mutex);
        features.interposer = nullptr;
        features.addresses = {};
      }
      std::erase(v2::callback_demand_shared.data->callbacks, &internal::OnCallbackDemandChanged);
      v2::callback_demand_shared.UnregisterModule();
      v2::DetachCallbackRegistryModules();
      v1::notify_callback_demand_changed = nullptr;
      v1::DetachCallbackRegistryModule();
      const bool hooks_refreshed = internal::NotifyHookDemandChanged(true);
      if (internal::shared.data->swapchain_owner_refresh_callbacks.empty()) {
        internal::shared.data->swapchain_pairs.clear();
        internal::shared.data->vulkan_swapchain_pairs.clear();
        v2::command_list_shared.data->native_lists.clear();
        v2::command_list_shared.data->render_api.store(sl::RenderAPI::eCount, std::memory_order_release);
      }
      internal::swapchain::infrastructure_state = &internal::swapchain::local_infrastructure_state;
      internal::swapchain::swapchain_pairs = &internal::swapchain::local_swapchain_pairs;
      internal::swapchain::vulkan_swapchain_pairs = &internal::swapchain::local_vulkan_swapchain_pairs;
      internal::swapchain::outer_swapchain_dispatch = &internal::swapchain::local_outer_swapchain_dispatch;
      internal::logged_missing_interposer_path.clear();
      internal::config = {};
      v2::rewrite_resource_tags_to_clones = false;
      return hooks_refreshed;
    }

    default:
      return true;
  }
}

}  // namespace renodx::utils::dlss::streamline

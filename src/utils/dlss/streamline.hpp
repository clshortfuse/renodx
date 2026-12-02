/*
 * Copyright (C) 2025 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d10_1.h>
#include <d3d11.h>
#include <d3d12.h>
#include <dxgi1_6.h>

#include <atomic>
#include <exception>
#include <mutex>
#include <shared_mutex>

#include <include/reshade.hpp>

#include "../platform.hpp"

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

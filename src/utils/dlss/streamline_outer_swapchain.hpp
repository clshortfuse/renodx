/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>
#include <dxgi1_6.h>

#include <atomic>
#include <cassert>

#include "./DXGISwapChainWrapper.hpp"

namespace renodx::utils::dlss::streamline::internal::swapchain {

// Callback addresses belong to the currently pinned owner. A live wrapper
// retains the process-shared dispatch, not a ReShade object.
struct OuterSwapchainCallbacks {
  bool (*is_creating_swapchain)();
  HRESULT (*get_buffer)(IDXGISwapChain*, IDXGISwapChain4*, UINT, REFIID, void**);
  HRESULT (*present)(IDXGISwapChain*, IDXGISwapChain4*, UINT, UINT,
                     const DXGI_PRESENT_PARAMETERS*, bool);
  HRESULT (*resize)(IDXGISwapChain*, IDXGISwapChain4*, UINT, UINT, UINT, DXGI_FORMAT, UINT,
                    const UINT*, IUnknown* const*, bool);
  HRESULT (*set_color_space)(IDXGISwapChain*, IDXGISwapChain4*, DXGI_COLOR_SPACE_TYPE);
  void (*destroy)(IDXGISwapChain*, void*);
};

struct OuterSwapchainDispatch {
  std::atomic<const OuterSwapchainCallbacks*> callbacks = nullptr;
  std::atomic_uint32_t count = 0u;
};

class __declspec(uuid("ac77cc87-c61a-4abf-abc0-ff2bef248439")) OuterSwapchain final
    : public DXGISwapChainWrapper {
 public:
  // Takes the caller's reference on the Streamline object.
  OuterSwapchain(IDXGISwapChain4* swapchain, OuterSwapchainDispatch* dispatch,
                 void* destroy_context, void (*destroy)(IDXGISwapChain*, void*))
      : DXGISwapChainWrapper(swapchain), dispatch(dispatch),
        destroy_context(destroy_context), destroy(destroy) {}

  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** object) override {
    if (object == nullptr) return E_POINTER;
    *object = nullptr;
    if (iid == IID_IUnknown || iid == __uuidof(IDXGIObject)
        || iid == __uuidof(IDXGIDeviceSubObject) || iid == __uuidof(IDXGISwapChain)
        || iid == __uuidof(IDXGISwapChain1) || iid == __uuidof(IDXGISwapChain2)
        || iid == __uuidof(IDXGISwapChain3) || iid == __uuidof(IDXGISwapChain4)
        || iid == __uuidof(OuterSwapchain)) {
      *object = static_cast<IDXGISwapChain4*>(this);
      AddRef();
      return S_OK;
    }
    // Unknown vendor interfaces must retain their vendor semantics. They may
    // return a different identity; ordinary DXGI interfaces never escape.
    return _swap_chain->QueryInterface(iid, object);
  }

  ULONG STDMETHODCALLTYPE AddRef() override {
    const ULONG retained = TryAddRef();
    assert(retained != 0u && "Cannot retain a destroyed swapchain wrapper");
    return retained;
  }
  // The caller holds the association-map lock, so final Release cannot finish
  // removing the lookup entry and destroy this object during the attempt.
  ULONG TryAddRef() {
    ULONG current = references.load(std::memory_order_acquire);
    while (current != 0u) {
      if (references.compare_exchange_weak(current, current + 1u,
                                          std::memory_order_acq_rel)) return current + 1u;
    }
    return 0u;
  }
  ULONG STDMETHODCALLTYPE Release() override {
    const ULONG remaining = --references;
    if (remaining == 0) {
      destroy(this, destroy_context);
      dispatch->count.fetch_sub(1u, std::memory_order_relaxed);
      _swap_chain->Release();
      delete this;
    }
    return remaining;
  }

  HRESULT STDMETHODCALLTYPE Present(UINT interval, UINT flags) override {
    if (const auto* callbacks = dispatch->callbacks.load(std::memory_order_acquire); callbacks != nullptr) {
      return callbacks->present(this, _swap_chain, interval, flags, nullptr, false);
    }
    return _swap_chain->Present(interval, flags);
  }
  HRESULT STDMETHODCALLTYPE Present1(UINT interval, UINT flags,
                                     const DXGI_PRESENT_PARAMETERS* parameters) override {
    if (const auto* callbacks = dispatch->callbacks.load(std::memory_order_acquire); callbacks != nullptr) {
      return callbacks->present(this, _swap_chain, interval, flags, parameters, true);
    }
    return _swap_chain->Present1(interval, flags, parameters);
  }
  HRESULT STDMETHODCALLTYPE GetBuffer(UINT index, REFIID iid, void** surface) override {
    if (const auto* callbacks = dispatch->callbacks.load(std::memory_order_acquire); callbacks != nullptr) {
      return callbacks->get_buffer(this, _swap_chain, index, iid, surface);
    }
    return _swap_chain->GetBuffer(index, iid, surface);
  }
  HRESULT STDMETHODCALLTYPE ResizeBuffers(UINT count, UINT width, UINT height, DXGI_FORMAT format,
                                          UINT flags) override {
    if (const auto* callbacks = dispatch->callbacks.load(std::memory_order_acquire); callbacks != nullptr) {
      return callbacks->resize(this, _swap_chain, count, width, height, format, flags, nullptr, nullptr, false);
    }
    return _swap_chain->ResizeBuffers(count, width, height, format, flags);
  }
  HRESULT STDMETHODCALLTYPE ResizeBuffers1(UINT count, UINT width, UINT height, DXGI_FORMAT format,
                                           UINT flags, const UINT* masks, IUnknown* const* queues) override {
    if (const auto* callbacks = dispatch->callbacks.load(std::memory_order_acquire); callbacks != nullptr) {
      return callbacks->resize(this, _swap_chain, count, width, height, format, flags, masks, queues, true);
    }
    return _swap_chain->ResizeBuffers1(count, width, height, format, flags, masks, queues);
  }
  HRESULT STDMETHODCALLTYPE SetColorSpace1(DXGI_COLOR_SPACE_TYPE color_space) override {
    if (const auto* callbacks = dispatch->callbacks.load(std::memory_order_acquire); callbacks != nullptr) {
      return callbacks->set_color_space(this, _swap_chain, color_space);
    }
    return _swap_chain->SetColorSpace1(color_space);
  }

  HRESULT GetUnderlyingBuffer(UINT index, REFIID iid, void** surface) const {
    return _swap_chain->GetBuffer(index, iid, surface);
  }
  HRESULT PresentUnderlying(UINT interval, UINT flags, const DXGI_PRESENT_PARAMETERS* parameters,
                            bool present1) const {
    if (present1) return _swap_chain->Present1(interval, flags, parameters);
    return _swap_chain->Present(interval, flags);
  }

 private:
  std::atomic_ulong references = 1;
  OuterSwapchainDispatch* dispatch;
  void* destroy_context;
  void (*destroy)(IDXGISwapChain*, void*);

 public:
  // Append-only wrapper layout: shared scopes may run on different threads.
  std::atomic_uint32_t active_presents = 0u;
};

}  // namespace renodx::utils::dlss::streamline::internal::swapchain
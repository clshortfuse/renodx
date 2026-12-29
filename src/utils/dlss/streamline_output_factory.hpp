/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <format>

#include <dxgi1_6.h>
#include <wrl/client.h>
#include <include/reshade.hpp>

#include "./streamline_presentation.hpp"

namespace renodx::utils::dlss::streamline_presentation {

// Streamline supplies a native queue to its base factory. ReShade must receive
// a wrapper of that exact queue, not the native interface or a different queue.
class OutputFactory final : public IDXGIFactory7 {
 public:
  OutputFactory(IDXGIFactory2* base, ID3D12Device* device, CreateCommandQueue create_queue)
      : factory(base), reshade_device(device), create_command_queue(create_queue) {
    factory.As(&factory3);
    factory.As(&factory4);
    factory.As(&factory5);
    factory.As(&factory6);
    factory.As(&factory7);
  }

  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** object) override {
    if (object == nullptr) return E_POINTER;
    *object = nullptr;
    if (riid == __uuidof(IUnknown) || riid == __uuidof(IDXGIObject)
        || riid == __uuidof(IDXGIFactory) || riid == __uuidof(IDXGIFactory1)
        || riid == __uuidof(IDXGIFactory2)
        || (riid == __uuidof(IDXGIFactory3) && factory3 != nullptr)
        || (riid == __uuidof(IDXGIFactory4) && factory4 != nullptr)
        || (riid == __uuidof(IDXGIFactory5) && factory5 != nullptr)
        || (riid == __uuidof(IDXGIFactory6) && factory6 != nullptr)
        || (riid == __uuidof(IDXGIFactory7) && factory7 != nullptr)) {
      *object = static_cast<IDXGIFactory7*>(this);
      AddRef();
      return S_OK;
    }
    return E_NOINTERFACE;
  }
  ULONG STDMETHODCALLTYPE AddRef() override { return ++references; }
  ULONG STDMETHODCALLTYPE Release() override {
    const ULONG remaining = --references;
    if (remaining == 0u) {
      delete this;
    }
    return remaining;
  }
  HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID name, UINT size, const void* data) override {
    return factory->SetPrivateData(name, size, data);
  }
  HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID name, const IUnknown* object) override {
    return factory->SetPrivateDataInterface(name, object);
  }
  HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID name, UINT* size, void* data) override {
    return factory->GetPrivateData(name, size, data);
  }
  HRESULT STDMETHODCALLTYPE GetParent(REFIID riid, void** parent) override {
    return factory->GetParent(riid, parent);
  }
  HRESULT STDMETHODCALLTYPE EnumAdapters(UINT index, IDXGIAdapter** adapter) override {
    return factory->EnumAdapters(index, adapter);
  }
  HRESULT STDMETHODCALLTYPE MakeWindowAssociation(HWND window, UINT flags) override {
    return factory->MakeWindowAssociation(window, flags);
  }
  HRESULT STDMETHODCALLTYPE GetWindowAssociation(HWND* window) override {
    return factory->GetWindowAssociation(window);
  }
  HRESULT STDMETHODCALLTYPE CreateSwapChain(IUnknown* device, DXGI_SWAP_CHAIN_DESC* desc,
                                            IDXGISwapChain** swapchain) override {
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue;
    const HRESULT result = WrapQueue(device, &queue);
    if (FAILED(result)) {
      if (swapchain != nullptr) {
        *swapchain = nullptr;
      }
      return result;
    }
    return factory->CreateSwapChain(queue.Get(), desc, swapchain);
  }
  HRESULT STDMETHODCALLTYPE CreateSoftwareAdapter(HMODULE module, IDXGIAdapter** adapter) override {
    return factory->CreateSoftwareAdapter(module, adapter);
  }
  HRESULT STDMETHODCALLTYPE EnumAdapters1(UINT index, IDXGIAdapter1** adapter) override {
    return factory->EnumAdapters1(index, adapter);
  }
  BOOL STDMETHODCALLTYPE IsCurrent() override { return factory->IsCurrent(); }
  BOOL STDMETHODCALLTYPE IsWindowedStereoEnabled() override { return factory->IsWindowedStereoEnabled(); }
  HRESULT STDMETHODCALLTYPE CreateSwapChainForHwnd(
      IUnknown* device, HWND window, const DXGI_SWAP_CHAIN_DESC1* desc,
      const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* fullscreen_desc, IDXGIOutput* output,
      IDXGISwapChain1** swapchain) override {
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue;
    const HRESULT result = WrapQueue(device, &queue);
    if (FAILED(result)) {
      if (swapchain != nullptr) {
        *swapchain = nullptr;
      }
      return result;
    }
    return factory->CreateSwapChainForHwnd(queue.Get(), window, desc, fullscreen_desc, output, swapchain);
  }
  HRESULT STDMETHODCALLTYPE CreateSwapChainForCoreWindow(
      IUnknown* device, IUnknown* window, const DXGI_SWAP_CHAIN_DESC1* desc,
      IDXGIOutput* output, IDXGISwapChain1** swapchain) override {
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue;
    const HRESULT result = WrapQueue(device, &queue);
    if (FAILED(result)) {
      if (swapchain != nullptr) {
        *swapchain = nullptr;
      }
      return result;
    }
    return factory->CreateSwapChainForCoreWindow(queue.Get(), window, desc, output, swapchain);
  }
  HRESULT STDMETHODCALLTYPE GetSharedResourceAdapterLuid(HANDLE resource, LUID* luid) override {
    return factory->GetSharedResourceAdapterLuid(resource, luid);
  }
  HRESULT STDMETHODCALLTYPE RegisterStereoStatusWindow(HWND window, UINT message, DWORD* cookie) override {
    return factory->RegisterStereoStatusWindow(window, message, cookie);
  }
  HRESULT STDMETHODCALLTYPE RegisterStereoStatusEvent(HANDLE event, DWORD* cookie) override {
    return factory->RegisterStereoStatusEvent(event, cookie);
  }
  void STDMETHODCALLTYPE UnregisterStereoStatus(DWORD cookie) override { factory->UnregisterStereoStatus(cookie); }
  HRESULT STDMETHODCALLTYPE RegisterOcclusionStatusWindow(HWND window, UINT message, DWORD* cookie) override {
    return factory->RegisterOcclusionStatusWindow(window, message, cookie);
  }
  HRESULT STDMETHODCALLTYPE RegisterOcclusionStatusEvent(HANDLE event, DWORD* cookie) override {
    return factory->RegisterOcclusionStatusEvent(event, cookie);
  }
  void STDMETHODCALLTYPE UnregisterOcclusionStatus(DWORD cookie) override { factory->UnregisterOcclusionStatus(cookie); }
  HRESULT STDMETHODCALLTYPE CreateSwapChainForComposition(
      IUnknown* device, const DXGI_SWAP_CHAIN_DESC1* desc,
      IDXGIOutput* output, IDXGISwapChain1** swapchain) override {
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue;
    const HRESULT result = WrapQueue(device, &queue);
    if (FAILED(result)) {
      if (swapchain != nullptr) {
        *swapchain = nullptr;
      }
      return result;
    }
    return factory->CreateSwapChainForComposition(queue.Get(), desc, output, swapchain);
  }
  UINT STDMETHODCALLTYPE GetCreationFlags() override { return factory3->GetCreationFlags(); }
  HRESULT STDMETHODCALLTYPE EnumAdapterByLuid(LUID luid, REFIID riid, void** adapter) override {
    return factory4->EnumAdapterByLuid(luid, riid, adapter);
  }
  HRESULT STDMETHODCALLTYPE EnumWarpAdapter(REFIID riid, void** adapter) override {
    return factory4->EnumWarpAdapter(riid, adapter);
  }
  HRESULT STDMETHODCALLTYPE CheckFeatureSupport(DXGI_FEATURE feature, void* data, UINT size) override {
    return factory5->CheckFeatureSupport(feature, data, size);
  }
  HRESULT STDMETHODCALLTYPE EnumAdapterByGpuPreference(
      UINT index, DXGI_GPU_PREFERENCE preference, REFIID riid, void** adapter) override {
    return factory6->EnumAdapterByGpuPreference(index, preference, riid, adapter);
  }
  HRESULT STDMETHODCALLTYPE RegisterAdaptersChangedEvent(HANDLE event, DWORD* cookie) override {
    return factory7->RegisterAdaptersChangedEvent(event, cookie);
  }
  HRESULT STDMETHODCALLTYPE UnregisterAdaptersChangedEvent(DWORD cookie) override {
    return factory7->UnregisterAdaptersChangedEvent(cookie);
  }

 private:
  HRESULT WrapQueue(IUnknown* supplied_queue, ID3D12CommandQueue** wrapped_queue) {
    if (supplied_queue == nullptr) return E_INVALIDARG;
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue;
    HRESULT result = supplied_queue->QueryInterface(IID_PPV_ARGS(&queue));
    if (SUCCEEDED(result)) {
      result = existing_queue::Wrap(
          create_command_queue, reshade_device.Get(), queue.Get(), wrapped_queue);
    }
    if (FAILED(result)) {
      reshade::log::message(reshade::log::level::error,
                           std::format("DLSS Frame Generation: output factory queue wrapping failed ({:#x}).",
                                       static_cast<uint32_t>(result)).c_str());
    }
    return result;
  }

  std::atomic<ULONG> references = 1u;
  Microsoft::WRL::ComPtr<IDXGIFactory2> factory;
  Microsoft::WRL::ComPtr<IDXGIFactory3> factory3;
  Microsoft::WRL::ComPtr<IDXGIFactory4> factory4;
  Microsoft::WRL::ComPtr<IDXGIFactory5> factory5;
  Microsoft::WRL::ComPtr<IDXGIFactory6> factory6;
  Microsoft::WRL::ComPtr<IDXGIFactory7> factory7;
  Microsoft::WRL::ComPtr<ID3D12Device> reshade_device;
  CreateCommandQueue create_command_queue;
};

}  // namespace renodx::utils::dlss::streamline_presentation

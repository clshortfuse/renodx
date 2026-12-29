/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <mutex>
#include <new>
#include <utility>

#include <wrl/client.h>

#include "../device_proxy.hpp"
#include "../log.hpp"
#include "./frame_generation.hpp"
#include "./streamline_output_factory.hpp"

namespace renodx::utils::dlss::compatible_presentation::internal {

inline Microsoft::WRL::ComPtr<ID3D12Device> reshade_output_device;
inline Microsoft::WRL::ComPtr<ID3D12Device> streamline_output_device;
inline streamline_presentation::CreateCommandQueue real_reshade_create_command_queue = nullptr;

inline HRESULT CreateDeviceProxyQueue(reshade::api::device* reshade_device, ID3D12Device* device,
                                      const D3D12_COMMAND_QUEUE_DESC& desc, ID3D12CommandQueue** queue) {
  if (reshade_output_device) return E_UNEXPECTED;
  if (!frame_generation::internal::Initialize() || !frame_generation::internal::BindDevice(reshade_device)) return E_FAIL;
  auto* const native = reinterpret_cast<ID3D12Device*>(static_cast<std::uintptr_t>(reshade_device->get_native()));
  void* upgraded = native;
  {
    auto& runtime = frame_generation::internal::runtime;
    std::scoped_lock lock(runtime.mutex);
    if (!runtime.features_ready || runtime.bound_reshade_device != reshade_device) return E_UNEXPECTED;
    const auto result = runtime.api.upgrade_interface(&upgraded);
    if (result != sl::Result::eOk || upgraded == native || upgraded == nullptr) {
      log::e("Streamline: presentation device upgrade did not produce a proxy (result=", static_cast<int32_t>(result), ")");
      return E_FAIL;
    }
  }
  Microsoft::WRL::ComPtr<ID3D12Device> streamline_device;
  streamline_device.Attach(static_cast<ID3D12Device*>(upgraded));
  Microsoft::WRL::ComPtr<ID3D12CommandQueue> supplied;
  HRESULT result = streamline_device->CreateCommandQueue(&desc, IID_PPV_ARGS(&supplied));
  if (FAILED(result)) return result;
  if (!streamline_presentation::existing_queue::Attach(native)) return E_FAIL;
  const auto create = reinterpret_cast<streamline_presentation::CreateCommandQueue>((*reinterpret_cast<void***>(device))[8]);
  result = streamline_presentation::existing_queue::Wrap(create, device, supplied.Get(), queue);
  if (FAILED(result)) {
    streamline_presentation::existing_queue::Detach();
    return result;
  }
  reshade_output_device = device;
  // The upgraded device must outlive queue creation: Streamline uses it again during swapchain creation.
  streamline_output_device = std::move(streamline_device);
  real_reshade_create_command_queue = create;
  return S_OK;
}

inline HRESULT CreateDeviceProxyFactory(IDXGIFactory2** factory) {
  if (!reshade_output_device) return E_UNEXPECTED;
  Microsoft::WRL::ComPtr<IDXGIFactory2> base;
  if (!directx::Initialize()) {
    log::e("Streamline: could not initialize DirectX in the output factory provider.");
    return E_FAIL;
  }
  const HRESULT result = directx::pCreateDXGIFactory1(IID_PPV_ARGS(&base));
  if (FAILED(result)) return result;
  Microsoft::WRL::ComPtr<IDXGIFactory2> adapter;
  adapter.Attach(new (std::nothrow) streamline_presentation::OutputFactory(
      base.Get(), reshade_output_device.Get(), real_reshade_create_command_queue));
  if (!adapter) return E_OUTOFMEMORY;
  void* upgraded = adapter.Get();
  auto& runtime = frame_generation::internal::runtime;
  std::scoped_lock lock(runtime.mutex);
  if (!runtime.features_ready) return E_UNEXPECTED;
  const auto upgrade_result = runtime.api.upgrade_interface(&upgraded);
  if (upgrade_result != sl::Result::eOk || upgraded == adapter.Get() || upgraded == nullptr) {
    log::e("Streamline: output factory upgrade did not produce a proxy (result=", static_cast<int32_t>(upgrade_result), ")");
    return E_FAIL;
  }
  *factory = static_cast<IDXGIFactory2*>(upgraded);
  return S_OK;
}

inline void OnDeviceProxyDestroyed() {
  frame_generation::SetPresentationChainReady(false);
  if (streamline_presentation::existing_queue::Detach()) {
    real_reshade_create_command_queue = nullptr;
  }
  reshade_output_device.Reset();
  streamline_output_device.Reset();
}

inline constexpr device_proxy::D3D12BackendProvider DEVICE_PROXY_PROVIDER = {
    .create_queue = CreateDeviceProxyQueue,
    .create_factory = CreateDeviceProxyFactory,
    .set_chain_ready = frame_generation::SetPresentationChainReady,
};

inline bool attached = false;

}  // namespace renodx::utils::dlss::compatible_presentation::internal

namespace renodx::utils::dlss::compatible_presentation {

inline bool TryAttach() {
  if (internal::attached) return true;
  if (device_proxy::shared.data == nullptr) {
    log::e("Streamline: initialize the device proxy before attaching the presentation provider.");
    return false;
  }
  if (!device_proxy::RegisterD3D12BackendProvider(&internal::DEVICE_PROXY_PROVIDER)) return false;
  device_proxy::RegisterAfterDestroyCallback(internal::OnDeviceProxyDestroyed);
  internal::attached = true;
  return true;
}

inline void Use(DWORD reason) {
  if (reason == DLL_PROCESS_ATTACH) {
    TryAttach();
  } else if (reason == DLL_PROCESS_DETACH && internal::attached) {
    device_proxy::UnregisterAfterDestroyCallback(internal::OnDeviceProxyDestroyed);
    device_proxy::UnregisterD3D12BackendProvider(&internal::DEVICE_PROXY_PROVIDER);
    internal::OnDeviceProxyDestroyed();
    internal::attached = false;
  }
}

}  // namespace renodx::utils::dlss::compatible_presentation

/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>

#include <array>
#include <d3d12.h>
#include <exception>
#include <utility>

#include "../detour.hpp"

namespace renodx::utils::dlss::streamline_presentation {

using CreateCommandQueue = HRESULT(STDMETHODCALLTYPE*)(
    ID3D12Device*,
    const D3D12_COMMAND_QUEUE_DESC*,
    REFIID,
    void**);

namespace existing_queue {

inline CreateCommandQueue real_native_create_command_queue = nullptr;
inline thread_local ID3D12CommandQueue* existing_command_queue = nullptr;

inline HRESULT STDMETHODCALLTYPE HookedNativeCreateCommandQueue(
    ID3D12Device* device,
    const D3D12_COMMAND_QUEUE_DESC* desc,
    REFIID riid,
    void** command_queue) {
  if (existing_command_queue != nullptr) {
    if (command_queue == nullptr) return E_POINTER;
    *command_queue = nullptr;
    // ReShade may notify addons that create another queue before Wrap returns.
    auto* supplied_queue = std::exchange(existing_command_queue, nullptr);
    return supplied_queue->QueryInterface(riid, command_queue);
  }
  return real_native_create_command_queue(device, desc, riid, command_queue);
}

inline bool Attach(ID3D12Device* native_device) {
  if (native_device == nullptr) return false;
  if (real_native_create_command_queue != nullptr) return true;

  real_native_create_command_queue = reinterpret_cast<CreateCommandQueue>(
      (*reinterpret_cast<void***>(native_device))[8u]);
  if (real_native_create_command_queue == nullptr) {
    return false;
  }
  try {
    renodx::utils::detour::Install(std::array{
        renodx::utils::detour::Function(&real_native_create_command_queue, &HookedNativeCreateCommandQueue),
    });
  } catch (const std::exception& error) {
    reshade::log::message(reshade::log::level::error, error.what());
    real_native_create_command_queue = nullptr;
    return false;
  }
  return true;
}

inline HRESULT Wrap(
    CreateCommandQueue reshade_create_command_queue,
    ID3D12Device* reshade_device,
    ID3D12CommandQueue* queue,
    ID3D12CommandQueue** reshade_queue) {
  if (reshade_create_command_queue == nullptr
      || reshade_device == nullptr
      || queue == nullptr
      || reshade_queue == nullptr
      || real_native_create_command_queue == nullptr) {
    return E_INVALIDARG;
  }

  *reshade_queue = nullptr;
  const D3D12_COMMAND_QUEUE_DESC desc = queue->GetDesc();
  existing_command_queue = queue;
  const HRESULT result = reshade_create_command_queue(
      reshade_device,
      &desc,
      IID_PPV_ARGS(reshade_queue));
  existing_command_queue = nullptr;
  return result;
}

inline bool Detach() {
  existing_command_queue = nullptr;
  if (real_native_create_command_queue == nullptr) return true;
  try {
    renodx::utils::detour::Uninstall(std::array{
        renodx::utils::detour::Function(&real_native_create_command_queue, &HookedNativeCreateCommandQueue),
    });
  } catch (const std::exception& error) {
    reshade::log::message(reshade::log::level::error, error.what());
    return false;
  }
  real_native_create_command_queue = nullptr;
  return true;
}

}  // namespace existing_queue

}  // namespace renodx::utils::dlss::streamline_presentation
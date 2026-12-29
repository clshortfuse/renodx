/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cassert>
#include <cstdint>
#include <mutex>

#include <windows.h>

namespace renodx::utils::vulkan {

inline constexpr std::int32_t SUCCESS = 0;
inline constexpr std::int32_t TIMEOUT = 2;

// Minimal Vulkan ABI for loader-only timeline waits, without an SDK dependency.
// Device handles are dispatchable pointers; semaphore handles are always 64-bit.
struct SemaphoreWaitInfo {
  std::int32_t structure_type = 1000207004;  // VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO
  const void* next = nullptr;
  std::uint32_t flags = 0;
  std::uint32_t semaphore_count = 0;
  const std::uint64_t* semaphores = nullptr;
  const std::uint64_t* values = nullptr;
};

// vkGetDeviceProcAddr returns PFN_vkVoidFunction, not a data pointer.
using VoidFunction = void(WINAPI*)();
inline VoidFunction(WINAPI* pVkGetDeviceProcAddr)(void*, const char*) = nullptr;
inline std::once_flag vk_initialized;

// Device commands must only be used with the device passed to Initialize.
struct DeviceDispatch {
  std::int32_t(WINAPI* pVkWaitSemaphores)(void*, const SemaphoreWaitInfo*, std::uint64_t) = nullptr;
};

// Borrowed handle; the caller must keep the Vulkan runtime loaded.
inline HMODULE GetModule() {
  return GetModuleHandleW(L"vulkan-1.dll");
}

/**
 * @pre device and dispatch are nonnull; the device outlives dispatch use.
 * @return Loader initialization succeeded. Optional device commands may be null;
 * callers check the capability they use, as with opengl::Initialize.
 */
inline bool Initialize(void* device, DeviceDispatch* dispatch) {
  assert(device != nullptr && dispatch != nullptr);
  if (device == nullptr || dispatch == nullptr) return false;
  *dispatch = {};
  auto* const module = GetModule();
  if (module == nullptr) return false;
  std::call_once(vk_initialized, [module]() {
    pVkGetDeviceProcAddr = reinterpret_cast<decltype(pVkGetDeviceProcAddr)>(GetProcAddress(module, "vkGetDeviceProcAddr"));
  });
  if (pVkGetDeviceProcAddr == nullptr) return false;
  dispatch->pVkWaitSemaphores = reinterpret_cast<decltype(dispatch->pVkWaitSemaphores)>(pVkGetDeviceProcAddr(device, "vkWaitSemaphores"));
  if (dispatch->pVkWaitSemaphores == nullptr) {
    dispatch->pVkWaitSemaphores = reinterpret_cast<decltype(dispatch->pVkWaitSemaphores)>(pVkGetDeviceProcAddr(device, "vkWaitSemaphoresKHR"));
  }
  return true;
}

}  // namespace renodx::utils::vulkan

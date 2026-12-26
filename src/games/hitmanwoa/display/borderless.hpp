/*
 * Copyright (C) 2026 Musa Haji
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <dxgi.h>
#include <dxgi1_2.h>
#include <Windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <utility>

#include <include/reshade.hpp>

#include "../../../utils/detour.hpp"
#include "../../../utils/log.hpp"
#include "../../../utils/windowing.hpp"
#include "./game_swapchain.hpp"

// Exclusive fullscreen requests are refused and shown as a borderless window at the back buffer size. ReShade reports
// a refused request back through GetFullscreenState, so the game still sees fullscreen. The swapchain is already
// FLIP_DISCARD with tearing, so its flags stay.
namespace hitmanwoa::display::borderless {
namespace internal {

constexpr std::size_t PRESENT_INDEX = 8;    // IDXGISwapChain::Present
constexpr std::size_t PRESENT1_INDEX = 22;  // IDXGISwapChain1::Present1

// Read every present, so kept apart from the window state, which only the game's swapchain calls touch.
static std::atomic<bool> is_fake_fullscreen = false;

// The game's swapchain, if created with ALLOW_TEARING, which presenting with DXGI_PRESENT_ALLOW_TEARING requires.
static std::atomic<IDXGISwapChain*> tearing_swapchain = nullptr;

struct WindowPlacement {
  LONG_PTR style = 0;
  LONG_PTR exstyle = 0;
  RECT rect = {};
};

// The window as it was before the first refused request, put back when the game leaves fullscreen, as DXGI does.
struct SavedWindow {
  std::shared_mutex mutex;
  std::optional<WindowPlacement> placement;
};

static SavedWindow saved_window;

// ReShade reports GetFullscreenState back after every init_swapchain, on the same thread (DXGISwapChain::on_init);
// that isn't the game leaving fullscreen.
static thread_local bool is_reporting_after_init = false;

using Present = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain* swapchain, UINT sync_interval, UINT flags);
using Present1 = HRESULT(STDMETHODCALLTYPE*)(
    IDXGISwapChain1* swapchain, UINT sync_interval, UINT flags, const DXGI_PRESENT_PARAMETERS* parameters);

static Present original_present = nullptr;
static Present1 original_present1 = nullptr;
static std::once_flag install_once;

// DXGI rejects ALLOW_TEARING in exclusive fullscreen, so the game omits it there; a borderless window needs it to
// present immediately with VSync off.
static UINT AddTearing(IDXGISwapChain* swapchain, UINT sync_interval, UINT flags) {
  if (sync_interval != 0 || !is_fake_fullscreen || swapchain != tearing_swapchain) return flags;
  return flags | DXGI_PRESENT_ALLOW_TEARING;
}

static HRESULT STDMETHODCALLTYPE OnNativePresent(IDXGISwapChain* swapchain, UINT sync_interval, UINT flags) {
  return original_present(swapchain, sync_interval, AddTearing(swapchain, sync_interval, flags));
}

static HRESULT STDMETHODCALLTYPE OnNativePresent1(
    IDXGISwapChain1* swapchain, UINT sync_interval, UINT flags, const DXGI_PRESENT_PARAMETERS* parameters) {
  return original_present1(swapchain, sync_interval, AddTearing(swapchain, sync_interval, flags), parameters);
}

static const std::array HOOKS = {
    renodx::utils::detour::Function(&original_present, &OnNativePresent),
    renodx::utils::detour::Function(&original_present1, &OnNativePresent1),
};

// Centers the window at the back buffer size, covering the monitor if larger (DSR, which DXGI scales). Pass
// SWP_FRAMECHANGED after a style change and SWP_ASYNCWINDOWPOS under a ReShade lock, so it never waits on the window.
static void FitWindow(HWND hwnd, uint32_t width, uint32_t height, UINT flags) {
  RECT monitor = {};
  if (!renodx::utils::windowing::GetMonitorRect(hwnd, &monitor)) return;
  const auto window_width = std::min(width, static_cast<uint32_t>(monitor.right - monitor.left));
  const auto window_height = std::min(height, static_cast<uint32_t>(monitor.bottom - monitor.top));

  RECT window = {};
  if (!renodx::utils::windowing::ComputeCenteredRect(monitor, window_width, window_height, &window)) return;

  // The game resizes at the same size repeatedly; only a style change needs the frame recomputed.
  RECT current = {};
  if ((flags & SWP_FRAMECHANGED) == 0 && GetWindowRect(hwnd, &current) != FALSE && EqualRect(&current, &window) != FALSE) {
    return;
  }

  SetWindowPos(
      hwnd, nullptr, window.left, window.top, window.right - window.left, window.bottom - window.top,
      flags | SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOOWNERZORDER);
}

// Only called from the game's CreateSwapChain and SetFullscreenState, where DXGI would message the window too and
// no ReShade lock is held.
static void EnterFakeFullscreen(HWND hwnd, uint32_t width, uint32_t height) {
  {
    const std::unique_lock lock(saved_window.mutex);
    if (RECT rect = {}; !saved_window.placement.has_value() && GetWindowRect(hwnd, &rect) != FALSE) {
      saved_window.placement = WindowPlacement{
          .style = GetWindowLongPtr(hwnd, GWL_STYLE),
          .exstyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE),
          .rect = rect,
      };
    }
  }

  renodx::utils::windowing::RemoveWindowBorder(hwnd);
  FitWindow(hwnd, width, height, SWP_FRAMECHANGED);
  is_fake_fullscreen = true;
}

// GetFullscreenState still reports windowed after this path, since only a refused SetFullscreenState changes it.
static bool OnCreateSwapchain(reshade::api::device_api api, reshade::api::swapchain_desc& desc, void* hwnd) {
  if (api != reshade::api::device_api::d3d12 || hwnd == nullptr || !desc.fullscreen_state) return false;

  desc.fullscreen_state = false;
  desc.fullscreen_refresh_rate = 0.f;
  EnterFakeFullscreen(static_cast<HWND>(hwnd), desc.back_buffer.texture.width, desc.back_buffer.texture.height);
  return true;
}

static void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (!IsGameSwapchain(swapchain)) return;

  is_reporting_after_init = true;
  auto* hwnd = static_cast<HWND>(swapchain->get_hwnd());

  if (resize) {
    if (is_fake_fullscreen) {
      const auto back_buffer = swapchain->get_device()->get_resource_desc(swapchain->get_current_back_buffer()).texture;
      FitWindow(hwnd, back_buffer.width, back_buffer.height, SWP_ASYNCWINDOWPOS);
    }
    return;
  }

  auto* native_swapchain = std::bit_cast<IDXGISwapChain*>(swapchain->get_native());

  // DXGI's built-in Alt+Enter handler enters exclusive fullscreen without going through ReShade's SetFullscreenState.
  IDXGIFactory1* factory = nullptr;
  if (SUCCEEDED(native_swapchain->GetParent(IID_PPV_ARGS(&factory)))) {
    factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
    factory->Release();
  }

  DXGI_SWAP_CHAIN_DESC desc = {};
  if (FAILED(native_swapchain->GetDesc(&desc)) || (desc.Flags & DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING) == 0) return;
  tearing_swapchain = native_swapchain;

  std::call_once(install_once, [native_swapchain]() {
    void* const* methods = *reinterpret_cast<void* const**>(native_swapchain);
    original_present = reinterpret_cast<Present>(methods[PRESENT_INDEX]);
    original_present1 = reinterpret_cast<Present1>(methods[PRESENT1_INDEX]);

    try {
      renodx::utils::detour::Install(HOOKS);
    } catch (const std::exception& error) {
      original_present = nullptr;
      original_present1 = nullptr;
      renodx::utils::log::e("hitmanwoa: could not hook Present: ", error.what());
    }
  });
}

static void OnDestroySwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (resize || !IsGameSwapchain(swapchain)) return;

  auto* native_swapchain = std::bit_cast<IDXGISwapChain*>(swapchain->get_native());
  tearing_swapchain.compare_exchange_strong(native_swapchain, nullptr);
  is_fake_fullscreen = false;
}

static bool OnSetFullscreenState(reshade::api::swapchain* swapchain, bool fullscreen, void* /*hmonitor*/) {
  if (!IsGameSwapchain(swapchain)) return false;
  if (std::exchange(is_reporting_after_init, false)) return false;

  auto* hwnd = static_cast<HWND>(swapchain->get_hwnd());
  if (fullscreen) {
    const auto back_buffer = swapchain->get_device()->get_resource_desc(swapchain->get_current_back_buffer()).texture;
    EnterFakeFullscreen(hwnd, back_buffer.width, back_buffer.height);
    return true;
  }

  is_fake_fullscreen = false;

  std::optional<WindowPlacement> placement;
  {
    const std::unique_lock lock(saved_window.mutex);
    placement = std::exchange(saved_window.placement, std::nullopt);
  }
  if (!placement.has_value()) return false;

  // Outside the lock: style changes wait for the window's thread, which may be calling SetFullscreenState itself.
  // Synchronous, as DXGI's restore is, so a fullscreen request right after this saves the restored window.
  const auto& [style, exstyle, rect] = *placement;
  SetWindowLongPtr(hwnd, GWL_STYLE, style);
  SetWindowLongPtr(hwnd, GWL_EXSTYLE, exstyle);
  SetWindowPos(
      hwnd, nullptr, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
      SWP_FRAMECHANGED | SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOOWNERZORDER);
  return false;
}

}  // namespace internal

// True while a refused exclusive fullscreen request is shown as a borderless window.
static bool IsFakeFullscreen() {
  return internal::is_fake_fullscreen;
}

static void Use(DWORD reason) {
  if (reason == DLL_PROCESS_ATTACH) {
    reshade::register_event<reshade::addon_event::create_swapchain>(internal::OnCreateSwapchain);
    reshade::register_event<reshade::addon_event::init_swapchain>(internal::OnInitSwapchain);
    reshade::register_event<reshade::addon_event::destroy_swapchain>(internal::OnDestroySwapchain);
    reshade::register_event<reshade::addon_event::set_fullscreen_state>(internal::OnSetFullscreenState);
  } else if (reason == DLL_PROCESS_DETACH) {
    reshade::unregister_event<reshade::addon_event::create_swapchain>(internal::OnCreateSwapchain);
    reshade::unregister_event<reshade::addon_event::init_swapchain>(internal::OnInitSwapchain);
    reshade::unregister_event<reshade::addon_event::destroy_swapchain>(internal::OnDestroySwapchain);
    reshade::unregister_event<reshade::addon_event::set_fullscreen_state>(internal::OnSetFullscreenState);
    if (internal::original_present != nullptr) {
      try {
        renodx::utils::detour::Uninstall(internal::HOOKS);
      } catch (const std::exception& error) {
        renodx::utils::log::e("hitmanwoa: could not unhook Present: ", error.what());
      }
    }
  }
}

}  // namespace hitmanwoa::display::borderless

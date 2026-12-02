/*
 * Copyright (C) 2026 Musa Haji
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <exception>
#include <mutex>

#include <include/reshade.hpp>

#include "../../../utils/detour.hpp"
#include "../../../utils/log.hpp"
#include "../../../utils/swapchain.hpp"
#include "./game_swapchain.hpp"

// The game turns HDR on with NVAPI's legacy NvAPI_Disp_HdrColorControl, which switches the display, needs exclusive
// fullscreen and often leaves the wrong color space. SET calls are swallowed and the mode becomes the swapchain's DXGI
// color space, with the display's HDR left to Windows.
namespace hitmanwoa::display::nvapi_hdr {

// Called once, from the swapchain event that first gives the game's swapchain an HDR color space; ReShade runs those
// events one at a time. Set before Use.
static void (*on_first_hdr_output)(reshade::api::swapchain* swapchain) = nullptr;

namespace internal {

constexpr uint32_t HDR_COLOR_CONTROL_ID = 0x351DA224;  // nvapi_interface.h
constexpr uint32_t HDR_CMD_SET = 1;                    // NV_HDR_CMD_SET
constexpr int32_t HDR_MODE_OFF = 0;                    // NV_HDR_MODE_OFF
constexpr int32_t HDR_MODE_SDR = 4;                    // NV_HDR_MODE_SDR
constexpr int32_t NVAPI_OK = 0;
constexpr int32_t NO_REQUEST = -1;

// Leading fields of NV_HDR_COLOR_DATA, shared by V1 and V2 (nvapi.h).
struct HdrColorData {
  uint32_t version;
  uint32_t cmd;
  uint32_t hdr_mode;
};

using HdrColorControl = int32_t(__cdecl*)(uint32_t display_id, HdrColorData* hdr_color_data);

static HdrColorControl original_hdr_color_control = nullptr;
static std::once_flag install_once;

// NVAPI may be called from any thread, so the hook only records the mode; the swapchain events apply it on the
// presenting threads.
static std::atomic<int32_t> requested_mode = NO_REQUEST;
static std::atomic<int32_t> applied_mode = NO_REQUEST;
static std::atomic<bool> is_hdr_output = false;
static std::atomic<bool> had_hdr_output = false;
static std::atomic<reshade::api::effect_runtime*> effect_runtime = nullptr;

static int32_t __cdecl OnHdrColorControl(uint32_t display_id, HdrColorData* hdr_color_data) {
  if (hdr_color_data == nullptr) return original_hdr_color_control(display_id, hdr_color_data);

  if (hdr_color_data->cmd == HDR_CMD_SET) {
    const auto mode = static_cast<int32_t>(hdr_color_data->hdr_mode);
    if (requested_mode.exchange(mode) != mode) {
      renodx::utils::log::i("hitmanwoa: NvAPI_Disp_HdrColorControl SET swallowed, mode ", mode);
    }
    return NVAPI_OK;
  }

  const int32_t status = original_hdr_color_control(display_id, hdr_color_data);
  // The driver was never switched, so it would report HDR as off. Reports the mode the game set instead.
  if (const int32_t mode = requested_mode; status == NVAPI_OK && mode != NO_REQUEST) {
    hdr_color_data->hdr_mode = static_cast<uint32_t>(mode);
  }
  return status;
}

static const std::array HOOKS = {renodx::utils::detour::Function(&original_hdr_color_control, &OnHdrColorControl)};

// The mode only says whether HDR is on; Windows pairs scRGB with FP16 back buffers and HDR10 (PQ) with 10-bit ones.
static void ApplyColorSpace(reshade::api::swapchain* swapchain, int32_t mode) {
  // Recorded even if the change fails, so a color space the back buffer can't take is not retried every frame.
  applied_mode = mode;
  if (mode == NO_REQUEST) return;

  auto color_space = reshade::api::color_space::srgb_nonlinear;
  if (mode != HDR_MODE_OFF && mode != HDR_MODE_SDR) {
    const auto format = swapchain->get_device()->get_resource_desc(swapchain->get_current_back_buffer()).texture.format;
    color_space = (format == reshade::api::format::r16g16b16a16_float ? reshade::api::color_space::extended_srgb_linear
                                                                      : reshade::api::color_space::hdr10_st2084);
  }
  if (!renodx::utils::swapchain::ChangeColorSpace(swapchain, color_space)) return;
  const bool is_hdr = (color_space != reshade::api::color_space::srgb_nonlinear);
  is_hdr_output = is_hdr;
  if (is_hdr && on_first_hdr_output != nullptr && !had_hdr_output.exchange(true)) {
    on_first_hdr_output(swapchain);
  }

  // ReShade reads the color space only when its runtime starts, so its overlay is told about later changes.
  // utils::swapchain would do this, but it hooks every render target bind.
  if (auto* runtime = effect_runtime.load(); runtime != nullptr) {
    runtime->set_color_space(color_space);
  }
}

static void OnInitDevice(reshade::api::device* device) {
  if (device->get_api() != reshade::api::device_api::d3d12) return;

  // Not in DllMain, which runs under the loader lock. nvapi64.dll exists only with an NVIDIA driver; it stays loaded.
  std::call_once(install_once, []() {
    const HMODULE nvapi = LoadLibraryW(L"nvapi64.dll");
    if (nvapi == nullptr) return;
    const auto query_interface = reinterpret_cast<void*(__cdecl*)(uint32_t)>(GetProcAddress(nvapi, "nvapi_QueryInterface"));
    if (query_interface == nullptr) return;
    original_hdr_color_control = reinterpret_cast<HdrColorControl>(query_interface(HDR_COLOR_CONTROL_ID));
    if (original_hdr_color_control == nullptr) return;

    try {
      renodx::utils::detour::Install(HOOKS);
      renodx::utils::log::i("hitmanwoa: hooked NvAPI_Disp_HdrColorControl");
    } catch (const std::exception& error) {
      original_hdr_color_control = nullptr;
      renodx::utils::log::e("hitmanwoa: could not hook NvAPI_Disp_HdrColorControl: ", error.what());
    }
  });
}

// New back buffers always get the color space again, whether or not the mode changed.
static void OnInitSwapchain(reshade::api::swapchain* swapchain, bool /*resize*/) {
  if (!IsGameSwapchain(swapchain)) return;

  ApplyColorSpace(swapchain, requested_mode);
}

static void OnPresent(
    reshade::api::command_queue* /*queue*/,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect* /*source_rect*/,
    const reshade::api::rect* /*dest_rect*/,
    uint32_t /*dirty_rect_count*/,
    const reshade::api::rect* /*dirty_rects*/) {
  const int32_t mode = requested_mode;
  if (mode == applied_mode || !IsGameSwapchain(swapchain)) return;

  ApplyColorSpace(swapchain, mode);
}

static void OnInitEffectRuntime(reshade::api::effect_runtime* runtime) {
  if (!IsGameSwapchain(runtime)) return;

  effect_runtime = runtime;
}

static void OnDestroyEffectRuntime(reshade::api::effect_runtime* runtime) {
  effect_runtime.compare_exchange_strong(runtime, nullptr);
}

}  // namespace internal

// True while the game's swapchain has an HDR color space.
static bool IsHdrOutput() {
  return internal::is_hdr_output;
}

static void Use(DWORD reason) {
  if (reason == DLL_PROCESS_ATTACH) {
    reshade::register_event<reshade::addon_event::init_device>(internal::OnInitDevice);
    reshade::register_event<reshade::addon_event::init_swapchain>(internal::OnInitSwapchain);
    reshade::register_event<reshade::addon_event::present>(internal::OnPresent);
    reshade::register_event<reshade::addon_event::init_effect_runtime>(internal::OnInitEffectRuntime);
    reshade::register_event<reshade::addon_event::destroy_effect_runtime>(internal::OnDestroyEffectRuntime);
  } else if (reason == DLL_PROCESS_DETACH) {
    reshade::unregister_event<reshade::addon_event::init_device>(internal::OnInitDevice);
    reshade::unregister_event<reshade::addon_event::init_swapchain>(internal::OnInitSwapchain);
    reshade::unregister_event<reshade::addon_event::present>(internal::OnPresent);
    reshade::unregister_event<reshade::addon_event::init_effect_runtime>(internal::OnInitEffectRuntime);
    reshade::unregister_event<reshade::addon_event::destroy_effect_runtime>(internal::OnDestroyEffectRuntime);
    if (internal::original_hdr_color_control != nullptr) {
      try {
        renodx::utils::detour::Uninstall(internal::HOOKS);
      } catch (const std::exception& error) {
        renodx::utils::log::e("hitmanwoa: could not unhook NvAPI_Disp_HdrColorControl: ", error.what());
      }
    }
  }
}

}  // namespace hitmanwoa::display::nvapi_hdr

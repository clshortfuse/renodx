#pragma once

#include <memory>
#include <shared_mutex>

#include <include/reshade.hpp>

#include "../mods/swapchain.hpp"
#include "../utils/mutex.hpp"
#include "../utils/settings.hpp"
#include "../utils/swapchain.hpp"
#include "./settings.hpp"

namespace renodx::templates::hdr10_output {

static constexpr float PRESET_NONE = -1.f;
static constexpr float PRESET_SDR = 0.f;
static constexpr float PRESET_HDR10 = 1.f;
static float hdr_preset = PRESET_HDR10;
static bool detect_peak = false;

struct OutputSettings {
  float mode;
  float peak_white_nits;
  float diffuse_white_nits;
  float graphics_white_nits;
};

static OutputSettings requested = {};
static utils::settings::Setting mode{
    .key = "OutputMode",
    .binding = &requested.mode,
    .value_type = utils::settings::SettingValueType::INTEGER,
    .default_value = 1.f,
    .label = "Output Mode",
    .section = "Output",
    .labels = {"SDR", "HDR10"},
    .is_global = true,
};

static bool IsHdrEnabled() {
  return mode.GetValue() == 1.f;
}

static const settings::SettingConfig BRIGHTNESS_CONFIG{
    .section = "Output",
    .is_enabled = IsHdrEnabled,
};
static const std::unique_ptr<utils::settings::Setting> peak{
    settings::CreateSetting({settings::PEAK_NITS_CONFIG, BRIGHTNESS_CONFIG, {.binding = &requested.peak_white_nits}})};
static const std::unique_ptr<utils::settings::Setting> game{
    settings::CreateSetting({settings::GAME_NITS_CONFIG, BRIGHTNESS_CONFIG, {.binding = &requested.diffuse_white_nits}})};
static const std::unique_ptr<utils::settings::Setting> ui{
    settings::CreateSetting({settings::UI_NITS_CONFIG, BRIGHTNESS_CONFIG, {.binding = &requested.graphics_white_nits}})};

static void UseBrightnessKeys() {
  peak->key = "PeakBrightness";
  peak->can_reset = true;
  game->key = "GameBrightness";
  ui->key = "UiBrightness";
}

static void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  static bool initialized = false;
  if (initialized || resize || swapchain->get_device()->get_api() != reshade::api::device_api::d3d11) return;
  initialized = true;
  if (const auto nits = utils::swapchain::GetPeakNits(swapchain)) {
    peak->default_value = *nits;
    peak->can_reset = true;
  }
}

/// Call after settings load and before swapchain::Use. Synchronize on the host, not the output proxy.
template <auto& injection, reshade::api::device_api host_api = reshade::api::device_api::d3d11>
static void Use(DWORD reason) {
  // Apply between frames so the scene, HUD-less capture and final proxy use one preset.
  static constexpr auto sync = [] {
    OutputSettings snapshot;
    {
      const std::shared_lock lock(utils::mutex::global_mutex);
      snapshot = requested;
    }
    const bool hdr = snapshot.mode == 1.f;
    const auto space = (hdr ? reshade::api::color_space::hdr10_st2084 : reshade::api::color_space::srgb_nonlinear);
    if (mods::swapchain::target_color_space != space) {
      mods::swapchain::SetColorSpace(space);
    }
    injection.swap_chain_output_preset = (hdr ? hdr_preset : PRESET_SDR);
    injection.peak_white_nits = (hdr ? snapshot.peak_white_nits : 1.f);
    injection.diffuse_white_nits = (hdr ? snapshot.diffuse_white_nits : 1.f);
    injection.graphics_white_nits = (hdr ? snapshot.graphics_white_nits : 1.f);
  };
  constexpr auto on_finish_present = +[](reshade::api::command_queue* queue, reshade::api::swapchain*) {
    if (queue->get_device()->get_api() == host_api) {
      sync();
    }
  };
  if (reason == DLL_PROCESS_ATTACH) {
    sync();
    if (detect_peak) {
      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
    }
    reshade::register_event<reshade::addon_event::finish_present>(on_finish_present);
  } else if (reason == DLL_PROCESS_DETACH) {
    if (detect_peak) {
      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
    }
    reshade::unregister_event<reshade::addon_event::finish_present>(on_finish_present);
  }
}

}  // namespace renodx::templates::hdr10_output

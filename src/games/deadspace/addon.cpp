/*
 * Copyright (C) 2026 Musa Haji
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <algorithm>
#include <cmath>
#include <mutex>
#include <string>

#include <deps/imgui/imgui.h>  // IWYU pragma: keep
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../utils/date.hpp"
#include "../../utils/mutex.hpp"
#include "../../utils/platform.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/swapchain.hpp"
#include "lut_replay.hpp"
#include "pipeline_layouts.hpp"
#include "resource_upgrades.hpp"
#include "shared.h"

namespace {

ShaderInjectData shader_injection;

constexpr float DEFAULT_GAME_NITS = 152.18202f;
constexpr float FALLBACK_PEAK_NITS = 1000.f;

renodx::utils::settings::Setting* tone_map_peak_nits_setting = nullptr;

const deadspace::lut_replay::Config LUT_REPLAY_CONFIG = {
    .inner_shader_hashes = {0xEC2192B4u, 0x6F0456CDu, 0xD97D273Fu, 0xADB4C074u},
    .inner_lut_size = 33u,
    .outer_lut_size = 32u,
    .tracked_values = {
        &shader_injection.tone_map_type,
        &shader_injection.peak_white_nits,
        &shader_injection.diffuse_white_nits,
        &shader_injection.tone_map_exposure,
        &shader_injection.tone_map_highlights,
        &shader_injection.tone_map_shadows,
        &shader_injection.tone_map_contrast,
        &shader_injection.tone_map_saturation,
        &shader_injection.tone_map_blowout,
        &shader_injection.tone_map_flare,
        &shader_injection.color_grade_strength,
    },
};

bool IsCustomToneMap() {
  return shader_injection.tone_map_type != 0.f;
}

renodx::mods::shader::CustomShaders custom_shaders = {__ALL_CUSTOM_SHADERS};

renodx::utils::settings::Settings settings = {
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = DEADSPACE_TONE_MAP_TYPE_VANILLA_PLUS,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .labels = {"Vanilla", "RenoDX (Vanilla+)", "RenoDX (PhotopicDRT)"},
    },
    tone_map_peak_nits_setting = new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = FALLBACK_PEAK_NITS,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the peak white brightness in nits.\nDetected from your display, or 1000 if it can't be detected.",
        .min = 100.f,
        .max = 10000.f,
        .is_enabled = &IsCustomToneMap,
        .is_logarithmic = true,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGameNits",
        .binding = &shader_injection.diffuse_white_nits,
        .default_value = DEFAULT_GAME_NITS,
        .label = "Game Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets diffuse white brightness in nits.",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = &IsCustomToneMap,
    },
    deadspace::lut_replay::CreateFallbackWarningSetting(
        "Move the in-game brightness slider back and forth to apply settings.",
        "Tone Mapping"),
    new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &shader_injection.graphics_white_nits,
        .default_value = 200.f,
        .label = "UI Brightness",
        .section = "UI",
        .tooltip = "Sets the brightness of UI and HUD elements in nits.",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = &IsCustomToneMap,
    },
    new renodx::utils::settings::Setting{
        .key = "UIEOTFEmulation",
        .binding = &shader_injection.sdr_eotf_emulation_ui,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 1.f,
        .label = "UI SDR EOTF Emulation",
        .section = "UI",
        .tooltip = "Emulates a 2.2 EOTF for the UI.",
        .labels = {"Off", "2.2"},
    },
    new renodx::utils::settings::Setting{
        .key = "UIVisibility",
        .binding = &shader_injection.custom_ui_visibility,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 1.f,
        .label = "UI Visibility",
        .section = "UI",
        .labels = {"Hide", "Show"},
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &shader_injection.tone_map_exposure,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Color Grading",
        .max = 2.f,
        .format = "%.2f",
        .is_enabled = &IsCustomToneMap,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsCustomToneMap,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsCustomToneMap,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsCustomToneMap,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsCustomToneMap,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowout",
        .binding = &shader_injection.tone_map_blowout,
        .default_value = 0.f,
        .label = "Blowout",
        .section = "Color Grading",
        .tooltip = "Controls highlight desaturation.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == DEADSPACE_TONE_MAP_TYPE_PHOTOPIC_DRT; },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Color Grading",
        .tooltip = "Flare/glare compensation.",
        .max = 100.f,
        .is_enabled = &IsCustomToneMap,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeStrength",
        .binding = &shader_injection.color_grade_strength,
        .default_value = 100.f,
        .label = "Color Grade Strength",
        .section = "Color Grading",
        .tooltip = "Controls the strength of the game's color grading LUTs.",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxGrainStrength",
        .binding = &shader_injection.custom_grain_strength,
        .default_value = 100.f,
        .label = "Film Grain Strength",
        .section = "Effects",
        .tooltip = "Controls the strength of the game's film grain.",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxDitherStrength",
        .binding = &shader_injection.custom_dither_strength,
        .default_value = 100.f,
        .label = "Dither Strength",
        .section = "Effects",
        .tooltip = "Controls the strength of the composite screen-space dithering.",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
#if DEADSPACE_ENABLE_RESOURCE_UPGRADES
    deadspace::resource_upgrades::CreateRestartWarningSetting(),
    deadspace::resource_upgrades::CreateSetting(),
#endif
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Discord",
        .section = "Links",
        .group = "button-line-1",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://discord.gg/", "t9v7wx9NTD");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "More Mods",
        .section = "Links",
        .group = "button-line-1",
        .tint = 0x2B3137,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://github.com/", "clshortfuse/renodx/wiki/Mods");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "GitHub",
        .section = "Links",
        .group = "button-line-1",
        .tint = 0x2B3137,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://github.com/", "clshortfuse/renodx");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Musa's Ko-Fi",
        .section = "Links",
        .group = "button-line-2",
        .tint = 0xFF5A16,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://ko-fi.com/", "musaqh");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "ShortFuse's Ko-Fi",
        .section = "Links",
        .group = "button-line-2",
        .tint = 0xFF5A16,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://ko-fi.com/", "shortfuse");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = std::string("Build: ") + renodx::utils::date::ISO_DATE_TIME,
        .section = "About",
    },
};

void OnPresetOff() {
  renodx::utils::settings::ResetSettings();
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", DEADSPACE_TONE_MAP_TYPE_VANILLA},
      {"ToneMapPeakNits", 10000.f},
      {"UIEOTFEmulation", 0.f},
  });
}

#if DEADSPACE_FORCE_HDR10
bool OnCreateSwapchain(reshade::api::device_api device_api, reshade::api::swapchain_desc& desc, void* /*hwnd*/) {
  if (device_api != reshade::api::device_api::d3d12 || desc.back_buffer.texture.format != reshade::api::format::r16g16b16a16_float) {
    return false;
  }

  desc.back_buffer.texture.format = reshade::api::format::r10g10b10a2_unorm;
  return true;
}
#endif

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (swapchain->get_device()->get_api() != reshade::api::device_api::d3d12) return;

#if DEADSPACE_FORCE_HDR10
  const auto back_buffer_desc = swapchain->get_device()->get_resource_desc(swapchain->get_current_back_buffer());
  if (back_buffer_desc.texture.format == reshade::api::format::r10g10b10a2_unorm) {
    renodx::utils::swapchain::ChangeColorSpace(swapchain, reshade::api::color_space::hdr10_st2084);
  }
#endif

  if (resize) return;

  const auto peak = renodx::utils::swapchain::GetPeakNits(swapchain);
  if (!peak.has_value() || *peak <= 0.f) return;

  const float detected_peak = std::clamp(
      std::round(*peak),
      tone_map_peak_nits_setting->min,
      tone_map_peak_nits_setting->max);

  const std::unique_lock lock(renodx::utils::mutex::global_mutex);
  const bool was_using_default = tone_map_peak_nits_setting->IsUsingDefault();
  tone_map_peak_nits_setting->can_reset = true;
  tone_map_peak_nits_setting->default_value = detected_peak;
  if (was_using_default) {
    tone_map_peak_nits_setting->Set(detected_peak)->Write();
  }
}

bool initialized = false;

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for Dead Space (2023)";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      if (!initialized) {
        renodx::mods::shader::on_create_pipeline_layout = &deadspace::pipeline_layouts::OnCreatePipelineLayout;
        renodx::mods::shader::on_init_pipeline_layout = &deadspace::pipeline_layouts::OnInitPipelineLayout;
        renodx::mods::shader::allow_multiple_push_constants = true;
        renodx::mods::shader::expected_constant_buffer_index = 13;
        renodx::mods::shader::expected_constant_buffer_space = 0;
        renodx::mods::shader::force_pipeline_cloning = true;

        initialized = true;
      }

#if DEADSPACE_FORCE_HDR10
      reshade::register_event<reshade::addon_event::create_swapchain>(OnCreateSwapchain);
#endif
      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      deadspace::resource_upgrades::Use(fdw_reason);

      break;
    case DLL_PROCESS_DETACH:
#if DEADSPACE_FORCE_HDR10
      reshade::unregister_event<reshade::addon_event::create_swapchain>(OnCreateSwapchain);
#endif
      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      deadspace::resource_upgrades::Use(fdw_reason);

      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);
  deadspace::lut_replay::Use(fdw_reason, &shader_injection, LUT_REPLAY_CONFIG);

  return TRUE;
}

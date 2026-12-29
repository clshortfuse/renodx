/*
 * Copyright (C) 2026 Musa Haji
 * Modifications Copyright (C) 2026 TheCloud
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <algorithm>

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../utils/date.hpp"
#include "../../utils/random.hpp"
#include "../../utils/settings.hpp"
#include "shared.h"

namespace {

ShaderInjectData shader_injection;

bool last_is_hdr = false;

// Shadow Bias has one setting for HDR and one for SDR. The active one is copied into shader_injection.
float hdr_shadow_color_offset_brightness_bias = 5.f;
float sdr_shadow_color_offset_brightness_bias = 4.f;

// The tonemap is replaced in Vanilla and Vanilla+ too, so this reaches shader_injection only for PsychoV in HDR. 0 = game.
float local_exposure_halo_reduction = 0.5f;

bool IsHDR() {
  return last_is_hdr;
}

bool IsSDR() {
  return !last_is_hdr;
}

bool IsToneMapEnabled() {
  return shader_injection.tone_map_type != 0.f;
}

// In SDR the fix works on the vanilla path, whatever the tone mapper setting.
bool IsBlackFloorFixAvailable() {
  return IsSDR() || IsToneMapEnabled();
}

bool IsBlackFloorFixEnabled() {
  return IsBlackFloorFixAvailable() && shader_injection.shadow_color_offset_fix_type != 0.f;
}

bool IsPsychoVEnabled() {
  return shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_PSYCHOV;
}

// The PsychoV path ignores Highlight Saturation, Blowout and Flare.
bool AreHighlightControlsEnabled() {
  return IsToneMapEnabled() && !IsPsychoVEnabled();
}

renodx::mods::shader::CustomShaders custom_shaders = {__ALL_CUSTOM_SHADERS};

renodx::utils::settings::Settings settings = {
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = std::string("v2.0 - HDR: RenoDX tone mapping, black floor fix, softer dark halos, RCAS and film grain\n"
                             "Tone mapping and color changes apply when the game rebuilds its LUT:\n"
                             "change the in-game HDR peak brightness and set it back"),
        .section = "About",
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = std::string("v2.0 - SDR: black floor fix only\n"
                             "Changes apply when the game rebuilds its LUT:\n"
                             "change the in-game gamma and set it back"),
        .section = "About",
        .is_visible = &IsSDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = RENODX_TONE_MAP_TYPE_PSYCHOV,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Sets the tone mapper type",
        .labels = {"Vanilla", "Vanilla+", "PsychoV35 Custom"},
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = 1000.f,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of peak white in nits",
        .min = 48.f,
        .max = 10000.f,
        .is_enabled = &IsToneMapEnabled,
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGameNits",
        .binding = &shader_injection.diffuse_white_nits,
        .default_value = 203.f,
        .label = "Game Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of 100% white in nits",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = &IsToneMapEnabled,
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGammaCorrection",
        .binding = &shader_injection.gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "SDR EOTF Emulation",
        .section = "Tone Mapping",
        .tooltip = "Emulates a 2.2 EOTF",
        .labels = {"Off", "2.2"},
        .is_enabled = &IsToneMapEnabled,
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &shader_injection.graphics_white_nits,
        .default_value = 203.f,
        .label = "UI Brightness",
        .section = "UI",
        .tooltip = "Sets the brightness of UI and HUD elements in nits",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = &IsToneMapEnabled,
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "UIGammaCorrection",
        .binding = &shader_injection.gamma_correction_ui,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 1.f,
        .label = "UI SDR EOTF Emulation",
        .section = "UI",
        .tooltip = "Emulates a 2.2 EOTF for the UI",
        .labels = {"Off", "2.2"},
        .is_enabled = &IsToneMapEnabled,
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapOverrideBlackClip",
        .binding = &shader_injection.tone_map_override_black_clip,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 1.f,
        .label = "Override Black Clip",
        .section = "Tone Mapping & Color Grading",
        .tooltip = "Disables black clip in the tonemapper. Prevents crushing or black raise when the black clip parameter is used",
        .is_enabled = &IsToneMapEnabled,
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &shader_injection.tone_map_exposure,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Color Grading",
        .max = 2.f,
        .format = "%.2f",
        .is_enabled = &IsToneMapEnabled,
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsToneMapEnabled,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsToneMapEnabled,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsToneMapEnabled,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsToneMapEnabled,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &shader_injection.tone_map_highlight_saturation,
        .default_value = 50.f,
        .label = "Highlight Saturation",
        .section = "Color Grading",
        .tooltip = "Adds or removes highlight color.",
        .max = 100.f,
        .is_enabled = &AreHighlightControlsEnabled,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowout",
        .binding = &shader_injection.tone_map_blowout,
        .default_value = 0.f,
        .label = "Blowout",
        .section = "Color Grading",
        .tooltip = "Controls highlight desaturation due to overexposure.",
        .max = 100.f,
        .is_enabled = &AreHighlightControlsEnabled,
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Color Grading",
        .tooltip = "Flare/Glare Compensation",
        .max = 100.f,
        .is_enabled = &AreHighlightControlsEnabled,
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightContrast",
        .binding = &shader_injection.tone_map_highlight_contrast,
        .default_value = 45.f,
        .label = "Highlight Contrast",
        .section = "Color Grading",
        .tooltip = "Highlight contrast for PsychoV. 45 = default. Lower it on very bright displays.",
        .min = 40.f,
        .max = 50.f,
        .is_enabled = &IsPsychoVEnabled,
        // 40 * 0.02f is just below 0.8f, the lowest value the shader expects.
        .parse = [](float value) { return std::clamp(value * 0.02f, 0.8f, 1.f); },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeDarkerMidtones",
        .binding = &shader_injection.tone_map_midtones_drop,
        .default_value = 50.f,
        .label = "Darker Midtones",
        .section = "Color Grading",
        .tooltip = "Lowers the midtones for PsychoV, for a darker mood; lights and deep shadows stay. 0 = off, 50 = default, 100 = 0.7 stops.",
        .max = 100.f,
        .is_enabled = &IsPsychoVEnabled,
        .parse = [](float value) { return value * 0.007f; },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeStrength",
        .binding = &shader_injection.custom_color_grade_strength,
        .default_value = 100.f,
        .label = "Color Grade Strength",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsToneMapEnabled,
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ShadowColorOffsetFixType",
        .binding = &shader_injection.shadow_color_offset_fix_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Black Floor Fix",
        .section = "Black Floor Fix",
        .tooltip = "Removes the raised black floor of the game's color offset, in Oklab (Pumbo / Ersh).",
        .labels = {"Off", "On"},
        .is_enabled = &IsBlackFloorFixAvailable,
    },
    new renodx::utils::settings::Setting{
        .key = "ApplyBlackFloorFixOnMidtonesHighlights",
        .binding = &shader_injection.color_offset_midtones_highlights,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Apply to Midtones & Highlights",
        .section = "Black Floor Fix",
        .labels = {"Off", "On"},
        .is_enabled = &IsBlackFloorFixEnabled,
    },
    new renodx::utils::settings::Setting{
        .key = "ShadowColorOffsetBrightnessBias",
        .binding = &hdr_shadow_color_offset_brightness_bias,
        .default_value = 5.f,
        .label = "Shadow Bias",
        .section = "Black Floor Fix",
        .tooltip = "Increase to limit the fix to darker parts (HDR)",
        .min = 1.f,
        .max = 15.f,
        .format = "%.2f",
        .is_enabled = &IsBlackFloorFixEnabled,
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "SDRShadowColorOffsetBrightnessBias",
        .binding = &sdr_shadow_color_offset_brightness_bias,
        .default_value = 4.f,
        .label = "Shadow Bias",
        .section = "Black Floor Fix",
        .tooltip = "Increase to limit the fix to darker parts (SDR)",
        .min = 1.f,
        .max = 15.f,
        .format = "%.2f",
        .is_enabled = &IsBlackFloorFixEnabled,
        .is_visible = &IsSDR,
    },
    new renodx::utils::settings::Setting{
        .key = "ShadowColorOffsetChrominanceRestoration",
        .binding = &shader_injection.shadow_color_offset_chrominance_restoration,
        .default_value = 30.f,
        .label = "Chroma Preservation",
        .section = "Black Floor Fix",
        .tooltip = "Limits the chrominance loss of the fix in shadows",
        .max = 100.f,
        .is_enabled = &IsBlackFloorFixEnabled,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxLocalExposureHalo",
        .binding = &local_exposure_halo_reduction,
        .default_value = 50.f,
        .label = "Dark Halos",
        .section = "Effects",
        .tooltip = "Softens the dark halos around objects, for PsychoV. 100 = off, 50 = default, 0 = almost no halo.",
        .max = 100.f,
        .is_enabled = &IsPsychoVEnabled,
        .parse = [](float value) { return 1.f - (value * 0.01f); },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "FxGrainType",
        .binding = &shader_injection.custom_grain_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Grain Type",
        .section = "Effects",
        .tooltip = "Adds RenoDX perceptual film grain",
        .labels = {"Off", "Perceptual"},
        .is_enabled = &IsToneMapEnabled,
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "FxGrainStrength",
        .binding = &shader_injection.custom_grain_strength,
        .default_value = 50.f,
        .label = "Film Grain Strength",
        .section = "Effects",
        .max = 100.f,
        .is_enabled = []() { return IsToneMapEnabled() && shader_injection.custom_grain_type != 0.f; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .key = "FxRCAS",
        .binding = &shader_injection.custom_sharpness,
        .default_value = 50.f,
        .label = "RCAS Sharpening",
        .section = "Effects",
        .tooltip = "Adds RCAS, as implemented by Lilium for HDR.",
        .is_enabled = &IsToneMapEnabled,
        .parse = [](float value) { return value == 0.f ? 0.f : exp2(-(1.f - (value * 0.01f))); },
        .is_visible = &IsHDR,
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Reset All",
        .section = "Options",
        .group = "button-line-1",
        .on_change = []() {
          for (auto* setting : settings) {
            if (setting->key.empty()) continue;
            if (!setting->can_reset) continue;
            // Peak follows the user's display, so only the button next to its slider resets it.
            if (setting->key == "ToneMapPeakNits") continue;
            renodx::utils::settings::UpdateSetting(setting->key, setting->default_value);
          }
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "RenoDX Discord",
        .section = "Links",
        .group = "button-line-2",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://discord.gg/", "Ce9bQHQrSV");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "HDR Den Discord",
        .section = "Links",
        .group = "button-line-2",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://discord.gg/", "5WZXDpmbpP");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "U+ Discord",
        .section = "Links",
        .group = "button-line-2",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://discord.gg/", "TGh2U2yWf");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "More Mods",
        .section = "Links",
        .group = "button-line-2",
        .tint = 0x2B3137,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://github.com/clshortfuse/renodx/wiki/Mods");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Github",
        .section = "Links",
        .group = "button-line-2",
        .tint = 0x2B3137,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://github.com/clshortfuse/renodx");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Musa's Ko-Fi",
        .section = "Links",
        .group = "button-line-3",
        .tint = 0xFF5A16,
        .on_change = []() { renodx::utils::platform::LaunchURL("https://ko-fi.com/musaqh"); },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "ShortFuse's Ko-Fi",
        .section = "Links",
        .group = "button-line-3",
        .tint = 0xFF5A16,
        .on_change = []() { renodx::utils::platform::LaunchURL("https://ko-fi.com/shortfuse"); },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Lazorr's Ko-Fi",
        .section = "Links",
        .group = "button-line-3",
        .tint = 0xFF5A16,
        .on_change = []() { renodx::utils::platform::LaunchURL("https://ko-fi.com/lazorr"); },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Ersh's Ko-Fi",
        .section = "Links",
        .group = "button-line-3",
        .tint = 0xFF5A16,
        .on_change = []() { renodx::utils::platform::LaunchURL("https://ko-fi.com/ershin"); },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Pumbo's Ko-Fi",
        .section = "Links",
        .group = "button-line-3",
        .tint = 0xFF5A16,
        .on_change = []() { renodx::utils::platform::LaunchURL("https://buymeacoffee.com/realfiloppi"); },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = "Credits: ShortFuse, Musa, TheCloud, Pumbo, Ersh, Lilium",
        .section = "About",
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = std::string("Build: ") + renodx::utils::date::ISO_DATE_TIME,
        .section = "About",
    },
};

void OnPresetOff() {
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", 0.f},
      {"ShadowColorOffsetFixType", 0.f},
      {"ToneMapPeakNits", 203.f},
      {"ToneMapGameNits", 203.f},
      {"ToneMapUINits", 203.f},
      {"ToneMapGammaCorrection", 0.f},
      {"UIGammaCorrection", 0.f},
      {"ToneMapOverrideBlackClip", 0.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"ColorGradeHighlightSaturation", 50.f},
      {"ColorGradeBlowout", 0.f},
      {"ColorGradeFlare", 0.f},
      {"ColorGradeHighlightContrast", 45.f},
      {"ColorGradeDarkerMidtones", 0.f},
      {"ColorGradeStrength", 100.f},
      {"FxLocalExposureHalo", 100.f},
      {"FxGrainType", 0.f},
      {"FxGrainStrength", 50.f},
      {"FxRCAS", 0.f},
  });
}

void UpdateOutputMode(reshade::api::swapchain* swapchain) {
  last_is_hdr = renodx::utils::swapchain::IsHDRColorSpace(swapchain);
  shader_injection.shadow_color_offset_brightness_bias = (last_is_hdr ? hdr_shadow_color_offset_brightness_bias
                                                                      : sdr_shadow_color_offset_brightness_bias);
  shader_injection.custom_local_exposure_halo_reduction = (last_is_hdr && IsPsychoVEnabled() ? local_exposure_halo_reduction : 0.f);
}

void OnPresent(
    reshade::api::command_queue* queue,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect* source_rect,
    const reshade::api::rect* dest_rect,
    uint32_t dirty_rect_count,
    const reshade::api::rect* dirty_rects) {
  // The game may switch between HDR and SDR without recreating the swapchain.
  UpdateOutputMode(swapchain);
}

bool fired_on_init_swapchain = false;

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  UpdateOutputMode(swapchain);

  if (fired_on_init_swapchain) return;
  fired_on_init_swapchain = true;
  auto peak = renodx::utils::swapchain::GetPeakNits(swapchain);
  if (peak.has_value()) {
    for (auto* setting : settings) {
      if (setting->key != "ToneMapPeakNits") continue;
      setting->default_value = peak.value();
      setting->can_reset = true;
    }
  }
}

bool initialized = false;

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for Cronos: The New Dawn";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      renodx::mods::shader::on_create_pipeline_layout = [](auto, auto params) {
        return static_cast<bool>(params.size() < 20);
      };

      if (!initialized) {
        renodx::mods::shader::expected_constant_buffer_space = 50;
        renodx::mods::shader::expected_constant_buffer_index = 13;
        renodx::mods::shader::force_pipeline_cloning = true;

        reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);  // detect peak nits
        reshade::register_event<reshade::addon_event::present>(OnPresent);               // detect HDR or SDR

        initialized = true;
      }
      renodx::utils::random::binds.push_back(&shader_injection.custom_random);  // film grain

      break;
    case DLL_PROCESS_DETACH:

      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);  // detect peak nits
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);               // detect HDR or SDR
      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);
  renodx::utils::random::Use(fdw_reason);  // film grain

  return TRUE;
}

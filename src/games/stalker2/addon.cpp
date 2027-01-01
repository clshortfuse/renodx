/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#include <cmath>
#include <optional>
#include <string>

#include <deps/imgui/imgui.h>
#include <embed/shaders.h>
#include <include/reshade.hpp>

#include "../../mods/shader.hpp"
#include "../../utils/random.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/shader.hpp"
#include "../../utils/swapchain.hpp"
#include "./shared.h"

namespace {

renodx::mods::shader::CustomShaders custom_shaders = {__ALL_CUSTOM_SHADERS};

ShaderInjectData shader_injection = {
    .tone_map_type = RENODX_TONE_MAP_TYPE_RENODRT,
    .peak_white_nits = 1000.f,
    .diffuse_white_nits = 203.f,
    .graphics_white_nits = 203.f,
    .gamma_correction = 1.f,
    .tone_map_exposure = 1.f,
    .tone_map_highlights = 1.f,
    .tone_map_shadows = 1.f,
    .tone_map_contrast = 1.f,
    .tone_map_highlight_contrast = 1.f,
    .tone_map_shadow_contrast = 1.f,
    .tone_map_saturation = 1.f,
    .tone_map_highlight_saturation = 1.f,
    .tone_map_blowout = 0.f,
    .tone_map_flare = 0.f,
    .tone_map_attenuation = 0.5f,
    .custom_lut_strength = 1.f,
    .custom_random = 0.f,
    .custom_grain_type = 0.f,
    .custom_grain_strength = 0.5f,
    .custom_sharpness = 1.f,
    .custom_color_temperature = 6500.f,
    .custom_color_tint = 0.f,
    .custom_exposure_cap = 0.f,
    .custom_local_exposure_highlights = 1.f,
    .custom_local_exposure_shadows = 1.f,
    .custom_bloom = 1.f,
    .custom_vignette = 1.f,
    .custom_hide_ui = 1.f,
    .tone_map_scaling = 0.f,
    .blend_factor = 1.f,
    .gamma_correction_working_space = 0.f,
    .safe_limit_white_clip = 0.f,
    .tone_map_hue_correction = 0.5f,
    .tone_map_hue_correction_peak = 1.f,
    .gamma_correction_ui = 0.f,
    .override_black_clip = 1.f,
};

float current_settings_mode = 0.f;
std::optional<float> detected_peak_nits;
bool fired_on_init_swapchain = false;

renodx::utils::settings::Settings settings = {
    new renodx::utils::settings::Setting{
        .key = "SettingsMode",
        .binding = &current_settings_mode,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .can_reset = false,
        .label = "Settings Mode",
        .labels = {"Simple", "Advanced"},
        .is_global = true,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = RENODX_TONE_MAP_TYPE_RENODRT,
        .label = "Tone Mapper",
        .section = "Output",
        .tooltip = "Vanilla: Untouched original game HDR10 shaders.\n"
                   "UE Filmic Extended: Extended Unreal Engine filmic curve (AP1/LMS).\n"
                   "Prism v1.1: Flight-First Oklab primaries with C-infinity rolloff and Attenuation.\n"
                   "RenoDRT: Neutral HDR highlight rolloff with minimal hue skew.",
        .labels = {"Vanilla", "UE Filmic Extended", "Prism v1.1", "RenoDRT"},
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = 47.f,
        .label = "Peak Brightness",
        .section = "Output",
        .tooltip = "Sets the peak white in nits. Auto uses the detected display peak.",
        .min = 47.f,
        .max = 10000.f,
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) {
          if (auto* peak_setting = renodx::utils::settings::FindSetting("ToneMapPeakNits")) {
            if (value == 47.f && detected_peak_nits.has_value()) {
              peak_setting->format = "Auto (" + std::to_string(static_cast<int>(*detected_peak_nits + 0.5f)) + " nits)";
            } else {
              peak_setting->format = (value == 47.f ? "Auto" : "%.0f");
            }
          }
          if (value == 47.f) {
            return detected_peak_nits.value_or(1000.f);
          }
          return value;
        },
        .on_change = []() {
          auto* peak_setting = renodx::utils::settings::FindSetting("ToneMapPeakNits");
          if (peak_setting != nullptr && peak_setting->value > 47.f && peak_setting->value < 48.f) {
            peak_setting->value = (peak_setting->value < 47.5f ? 47.f : 48.f);
          }
        },
        .is_logarithmic = true,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGameNits",
        .binding = &shader_injection.diffuse_white_nits,
        .default_value = 203.f,
        .label = "Game Brightness",
        .section = "Output",
        .tooltip = "Sets the value of 100% white in nits.",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &shader_injection.graphics_white_nits,
        .default_value = 203.f,
        .label = "UI Brightness",
        .section = "Output",
        .tooltip = "Sets the brightness of UI and HUD elements in nits.",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
    },
    new renodx::utils::settings::Setting{
        .key = "UIVisibility",
        .binding = &shader_injection.custom_hide_ui,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 1.f,
        .label = "UI Visibility",
        .section = "Output",
        .tooltip = "Shows or hides UI and HUD elements.",
        .labels = {"Hide", "Show"},
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGammaCorrection",
        .binding = &shader_injection.gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "SDR EOTF Emulation",
        .section = "Output",
        .tooltip = "Emulates a 2.2 EOTF.",
        .labels = {"Off", "2.2"},
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
    },
    new renodx::utils::settings::Setting{
        .key = "UIGammaCorrection",
        .binding = &shader_injection.gamma_correction_ui,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "UI SDR EOTF Emulation",
        .section = "Output",
        .tooltip = "Controls whether UI uses the scene EOTF emulation or always forces 2.2.",
        .labels = {"Match Scene", "Force 2.2"},
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapAttenuation",
        .binding = &shader_injection.tone_map_attenuation,
        .default_value = 50.f,
        .label = "Attenuation",
        .section = "Output",
        .tooltip = "Controls highlight desaturation and path-to-white inset for Prism v1.1.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_PRISM; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_PRISM; },
    },
    new renodx::utils::settings::Setting{
        .key = "BlendFactor",
        .binding = &shader_injection.blend_factor,
        .default_value = 100.f,
        .label = "Blend Factor",
        .section = "Output",
        .tooltip = "Controls safe peak limiter blend factor for UE Filmic Extended.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_UE_FILMIC; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1.f && shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_UE_FILMIC; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapScaling",
        .binding = &shader_injection.tone_map_scaling,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Tonemap Scaling",
        .section = "Output",
        .tooltip = "AP1: Applies grading and display mapping per channel in AP1.\n"
                   "LMS: Applies grading, filmic extension, and display mapping per channel in normalized LMS.",
        .labels = {"AP1", "LMS"},
        .is_enabled = []() { return shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_UE_FILMIC; },
        .is_visible = []() { return current_settings_mode >= 1.f && shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_UE_FILMIC; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueCorrection",
        .binding = &shader_injection.tone_map_hue_correction,
        .default_value = 50.f,
        .label = "Hue Correction",
        .section = "Output",
        .tooltip = "Emulates BT.709 gamut hue clipping for UE Filmic Extended and RenoDRT.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() {
          return shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_UE_FILMIC
                 || shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_RENODRT;
        },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() {
          return current_settings_mode >= 1.f
                 && (shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_UE_FILMIC
                     || shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_RENODRT);
        },
    },
    new renodx::utils::settings::Setting{
        .key = "SafeLimitWhiteClip",
        .binding = &shader_injection.safe_limit_white_clip,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 0.f,
        .label = "Safe Peak Limiter",
        .section = "Output",
        .tooltip = "Limits the HDR peak extension using the vanilla filmic curve slope.",
        .labels = {"Off", "On"},
        .is_enabled = []() { return shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_UE_FILMIC; },
        .is_visible = []() { return current_settings_mode >= 1.f && shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_UE_FILMIC; },
    },
    new renodx::utils::settings::Setting{
        .key = "OverrideBlackClip",
        .binding = &shader_injection.override_black_clip,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Override Black Clip",
        .section = "Output",
        .tooltip = "Off uses the game's black clip. On forces zero. Allow Negative keeps negative values.",
        .labels = {"Off", "On", "Allow Negative"},
        .is_enabled = []() { return shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_UE_FILMIC; },
        .is_visible = []() { return current_settings_mode >= 1.f && shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_UE_FILMIC; },
    },

    // Scene Grading (Game LUTs)
    new renodx::utils::settings::Setting{
        .key = "ColorGradeLUTStrength",
        .binding = &shader_injection.custom_lut_strength,
        .default_value = 100.f,
        .label = "LUT Strength",
        .section = "Scene Grading",
        .tooltip = "Controls the strength of the game's weather/zone color grading LUTs.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },

    // Color Grading
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &shader_injection.tone_map_exposure,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Color Grading",
        .max = 2.f,
        .format = "%.2f",
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Color Grading",
        .tooltip = "Maps to Highlight Intensity in Prism v1.1.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightContrast",
        .binding = &shader_injection.tone_map_highlight_contrast,
        .default_value = 50.f,
        .label = "Highlight Contrast",
        .section = "Color Grading",
        .tooltip = "Controls broad contrast above mid-gray (Highlight Definition in Prism v1.1).",
        .max = 100.f,
        .is_enabled = []() {
          return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA
                 && shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_RENODRT;
        },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() {
          return current_settings_mode >= 1.f
                 && shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_RENODRT;
        },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Color Grading",
        .tooltip = "Maps to Shadow Brightness in Prism v1.1.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadowContrast",
        .binding = &shader_injection.tone_map_shadow_contrast,
        .default_value = 50.f,
        .label = "Shadow Contrast",
        .section = "Color Grading",
        .tooltip = "Controls broad contrast below mid-gray (Shadow Softness in Prism v1.1).",
        .max = 100.f,
        .is_enabled = []() {
          return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA
                 && shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_RENODRT;
        },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() {
          return current_settings_mode >= 1.f
                 && shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_RENODRT;
        },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &shader_injection.tone_map_highlight_saturation,
        .default_value = 50.f,
        .label = "Highlight Saturation",
        .section = "Color Grading",
        .tooltip = "Adds or removes highlight color.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowout",
        .binding = &shader_injection.tone_map_blowout,
        .default_value = 0.f,
        .label = "Dechroma",
        .section = "Color Grading",
        .tooltip = "Controls highlight desaturation due to overexposure (use Attenuation in Prism v1.1).",
        .max = 100.f,
        .is_enabled = []() {
          return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA
                 && shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_PRISM;
        },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() {
          return current_settings_mode >= 1.f
                 && shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_PRISM;
        },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare / Deep Shadow",
        .section = "Color Grading",
        .tooltip = "Flare/glare compensation (maps to Deep Shadow in Prism v1.1).",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) { return std::pow(value * 0.01f, 5.f); },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeTemperature",
        .binding = &shader_injection.custom_color_temperature,
        .default_value = 6500.f,
        .label = "Color Temperature",
        .section = "Color Grading",
        .tooltip = "Adjusts white balance color temperature in Kelvin (6500 K = neutral).",
        .min = 3500.f,
        .max = 10000.f,
        .format = "%.0f K",
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeTint",
        .binding = &shader_injection.custom_color_tint,
        .default_value = 0.f,
        .label = "Color Tint",
        .section = "Color Grading",
        .tooltip = "Adjusts green/magenta white balance tint (0 = neutral).",
        .min = -50.f,
        .max = 50.f,
        .format = "%.0f",
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },

    // Exposure & Post-Processing
    new renodx::utils::settings::Setting{
        .key = "ExposureCap",
        .binding = &shader_injection.custom_exposure_cap,
        .default_value = 0.f,
        .label = "Max Auto-Exposure Cap",
        .section = "Exposure & Post-Processing",
        .tooltip = "Caps UE5's eye-adaptation exposure multiplier (0 = Off). Lower values like 1.5–3.0 help tame blown-out doorways and skies.",
        .min = 0.f,
        .max = 8.f,
        .format = "%.2f",
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
    },
    new renodx::utils::settings::Setting{
        .key = "LocalExposureHighlights",
        .binding = &shader_injection.custom_local_exposure_highlights,
        .default_value = 100.f,
        .label = "Local Exposure Highlights",
        .section = "Exposure & Post-Processing",
        .tooltip = "Multiplies UE5 local exposure highlight contrast scale. Lower values compress blown-out skies and doorways more strongly.",
        .min = 20.f,
        .max = 150.f,
        .format = "%.0f%%",
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "LocalExposureShadows",
        .binding = &shader_injection.custom_local_exposure_shadows,
        .default_value = 100.f,
        .label = "Local Exposure Shadows",
        .section = "Exposure & Post-Processing",
        .tooltip = "Multiplies UE5 local exposure shadow contrast scale. Lower values lift crushed shadows more strongly.",
        .min = 20.f,
        .max = 150.f,
        .format = "%.0f%%",
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxBloom",
        .binding = &shader_injection.custom_bloom,
        .default_value = 100.f,
        .label = "Bloom",
        .section = "Exposure & Post-Processing",
        .tooltip = "Scales UE5 bloom and lens dirt intensity.",
        .min = 0.f,
        .max = 200.f,
        .format = "%.0f%%",
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxVignette",
        .binding = &shader_injection.custom_vignette,
        .default_value = 100.f,
        .label = "Vignette",
        .section = "Exposure & Post-Processing",
        .tooltip = "Scales UE5 vignette intensity.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.0f%%",
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxSharpness",
        .binding = &shader_injection.custom_sharpness,
        .default_value = 100.f,
        .label = "Sharpness",
        .section = "Exposure & Post-Processing",
        .tooltip = "Scales UE5's native tonemap sharpening pass.",
        .min = 0.f,
        .max = 200.f,
        .format = "%.0f%%",
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxGrainType",
        .binding = &shader_injection.custom_grain_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Grain Type",
        .section = "Exposure & Post-Processing",
        .tooltip = "Replaces vanilla film grain with perceptual grain.",
        .labels = {"Vanilla", "Perceptual"},
        .is_enabled = []() { return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxGrainStrength",
        .binding = &shader_injection.custom_grain_strength,
        .default_value = 50.f,
        .label = "Film Grain",
        .section = "Exposure & Post-Processing",
        .max = 100.f,
        .is_enabled = []() {
          return shader_injection.tone_map_type != RENODX_TONE_MAP_TYPE_VANILLA
                 && shader_injection.custom_grain_type != 0.f;
        },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },

    // Buttons
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Reset Grading",
        .section = "Options",
        .group = "button-line-1",
        .tooltip = "Resets color grading sliders to defaults.",
        .on_change = []() {
          for (auto* setting : settings) {
            if (setting->key.empty() || !setting->can_reset) continue;
            if (setting->section == "Color Grading" || setting->section == "Scene Grading") {
              renodx::utils::settings::UpdateSetting(setting->key, setting->default_value);
            }
          }
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Reset All",
        .section = "Options",
        .group = "button-line-1",
        .tooltip = "Resets all settings to defaults.",
        .on_change = []() { renodx::utils::settings::ResetSettings(); },
    },
};

void OnPresetOff() {
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", 0.f},
      {"ToneMapPeakNits", 203.f},
      {"ToneMapGameNits", 203.f},
      {"ToneMapUINits", 203.f},
      {"ToneMapGammaCorrection", 0.f},
      {"UIGammaCorrection", 0.f},
      {"ToneMapAttenuation", 50.f},
      {"SafeLimitWhiteClip", 0.f},
      {"ToneMapHueCorrection", 0.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeHighlightContrast", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeShadowContrast", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"ColorGradeHighlightSaturation", 50.f},
      {"ColorGradeBlowout", 0.f},
      {"ColorGradeFlare", 0.f},
      {"ColorGradeTemperature", 6500.f},
      {"ColorGradeTint", 0.f},
      {"ColorGradeLUTStrength", 100.f},
      {"ExposureCap", 0.f},
      {"LocalExposureHighlights", 100.f},
      {"LocalExposureShadows", 100.f},
      {"FxBloom", 100.f},
      {"FxVignette", 100.f},
      {"FxSharpness", 100.f},
      {"FxGrainType", 0.f},
      {"FxGrainStrength", 0.f},
  });
}

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (fired_on_init_swapchain) return;
  auto peak = renodx::utils::swapchain::GetPeakNits(swapchain);
  if (!peak.has_value()) return;
  detected_peak_nits = *peak;
  auto* peak_setting = renodx::utils::settings::FindSetting("ToneMapPeakNits");
  if (peak_setting == nullptr) return;
  peak_setting->Write();
  fired_on_init_swapchain = true;
}

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for S.T.A.L.K.E.R. 2: Heart of Chornobyl";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);

      renodx::mods::shader::on_create_pipeline_layout = [](auto, auto params) {
        return (params.size() < 20);
      };
      renodx::mods::shader::expected_constant_buffer_index = 13;
      renodx::mods::shader::expected_constant_buffer_space = 50;
      renodx::mods::shader::allow_multiple_push_constants = true;
      renodx::mods::shader::force_pipeline_cloning = true;
      renodx::mods::shader::use_root_signature_cbv = true;

      if (auto it = custom_shaders.find(0x4C55FFECu); it != custom_shaders.end()) {
        auto on_replace = it->second.on_replace;
        it->second.on_replace = [on_replace](reshade::api::command_list* cmd_list) {
          if (shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_VANILLA) {
            return false;
          }
          return on_replace == nullptr || on_replace(cmd_list);
        };
      }

      renodx::utils::random::binds.push_back(&shader_injection.custom_random);
      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::utils::random::Use(fdw_reason);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  return TRUE;
}

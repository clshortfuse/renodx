/*
 * Copyright (C) 2023 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <embed/shaders.h>

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <unordered_map>

#include "../../mods/shader.hpp"
#include "../../templates/settings.hpp"
#include "../../utils/platform.hpp"
#include "../../utils/random.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/swapchain.hpp"
#include "./shared.h"

namespace {

ShaderInjectData shader_injection;

renodx::mods::shader::CustomShaders custom_shaders = {__ALL_CUSTOM_SHADERS};

const std::string build_date = __DATE__;
const std::string build_time = __TIME__;

float current_settings_mode = 0;

int crimson = 0xD7263D;
int gold = 0xF2C14E;

int tone_mapping_tint = gold;
int advanced_tone_mapping_tint = crimson;
int color_grading_tint = gold;
int ui_tint = crimson;
int effects_tint = gold;

const std::unordered_map<std::string, float> PSYCHOV_PRESET_VALUES = {
    {"ToneMapType", 2.f},
    {"PsychoConeResponse", 65.f},
    {"PsychoHueRestore", 100.f},
    {"PsychoBleach", 0.f},
    {"PsychoExposure", 1.f},
    {"PsychoHighlights", 50.f},
    {"PsychoShadows", 50.f},
    {"PsychoContrast", 50.f},
    {"PsychoPurity", 50.f},
    {"PsychoAdaptationContrast", 50.f},
    {"ColorGradeTemp", 6500.f},
    {"ColorGradeTint", 0.f},
};

const std::unordered_map<std::string, float> NEUTRAL_GRADING_VALUES = {
    {"SceneGradeSaturationCorrection", 0.f},
    {"SceneGradeBlowoutRestoration", 0.f},
    {"PsychoHueRestore", 0.f},
    {"PsychoBleach", 0.f},
    {"PsychoConeResponse", 50.f},
    {"ColorGradeExposure", 1.f},
    {"ColorGradeHighlights", 50.f},
    {"ColorGradeShadows", 50.f},
    {"ColorGradeContrast", 50.f},
    {"ColorGradeHighlightSaturation", 50.f},
    {"ColorGradeSaturation", 50.f},
    {"ColorGradeBlowout", 0.f},
    {"ColorGradeFlare", 0.f},
    {"PsychoExposure", 1.f},
    {"PsychoHighlights", 50.f},
    {"PsychoShadows", 50.f},
    {"PsychoContrast", 50.f},
    {"PsychoPurity", 50.f},
    {"PsychoAdaptationContrast", 50.f},
    {"ColorGradeTemp", 6500.f},
    {"ColorGradeTint", 0.f},
};

renodx::utils::settings::Setting* tone_map_peak_nits_setting = nullptr;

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
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = "Preset Off resets runtime overrides. Toggle HDR or restart to rebuild the stock LUT.",
        .tint = 0xFF0000,
        .is_visible = []() { return shader_injection.is_preset_off != 0.f; },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Default (Vanilla+)",
        .section = "Presets",
        .group = "button-line-1",
        .on_change = []() {
          for (auto* setting : settings) {
            if (setting->key.empty()) continue;
            if (!setting->can_reset) continue;
            if (setting->is_global) continue;
            renodx::utils::settings::UpdateSetting(setting->key, setting->default_value);
          }
          renodx::utils::settings::UpdateSetting("IsPresetOff", 0.f);
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "PsychoV-17",
        .section = "Presets",
        .group = "button-line-1",
        .on_change = []() {
          for (const auto& [key, value] : PSYCHOV_PRESET_VALUES) {
            renodx::utils::settings::UpdateSetting(key, value);
          }
          renodx::utils::settings::UpdateSetting("IsPresetOff", 0.f);
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Neutral",
        .section = "Presets",
        .group = "button-line-1",
        .on_change = []() {
          for (const auto& [key, value] : NEUTRAL_GRADING_VALUES) {
            renodx::utils::settings::UpdateSetting(key, value);
          }
          renodx::utils::settings::UpdateSetting("IsPresetOff", 0.f);
        },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .can_reset = true,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Sets the tone mapper type.\n"
                   "Vanilla+ uses the game grade with improved brightness scaling and display mapping.\n"
                   "RenoDX ACES replaces the game tone mapper with ACES.\n"
                   "PsychoV-17 uses a psychovisual tone mapper.",
        .labels = {"Vanilla+", "RenoDX ACES", "PsychoV-17"},
        .tint = tone_mapping_tint,
        .parse = [](float value) { return value; },
    },
    tone_map_peak_nits_setting = new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = 1000.f,
        .can_reset = true,
        .label = "Peak Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of peak white in nits.",
        .tint = tone_mapping_tint,
        .min = 80.f,
        .max = 4000.f,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGameNits",
        .binding = &shader_injection.diffuse_white_nits,
        .default_value = 100.f,
        .can_reset = true,
        .label = "Game Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of 100% white in nits.",
        .tint = tone_mapping_tint,
        .min = 80.f,
        .max = 500.f,
    },
    new renodx::utils::settings::Setting{
        .key = "GammaCorrection",
        .binding = &RENODX_GAMMA_CORRECTION,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 2.f,
        .can_reset = true,
        .label = "SDR EOTF Emulation",
        .section = "Tone Mapping",
        .tooltip = "Emulates the look of the game when viewed with SDR gamma.",
        .labels = {"Off", "2.2", "2.2 Hue Preserving"},
        .tint = tone_mapping_tint,
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "SceneGradeSaturationCorrection",
        .binding = &shader_injection.scene_grade_saturation_correction,
        .default_value = 0.f,
        .can_reset = true,
        .label = "Saturation Correction",
        .section = "Advanced Tone Mapping Properties",
        .tooltip = "Corrects saturation shifts caused by per-channel tone mapping.",
        .tint = advanced_tone_mapping_tint,
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE < 1.f; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "SceneGradeBlowoutRestoration",
        .binding = &shader_injection.scene_grade_blowout_restoration,
        .default_value = 70.f,
        .can_reset = true,
        .label = "Blowout Restoration",
        .section = "Advanced Tone Mapping Properties",
        .tooltip = "Restores details in blown-out highlights.",
        .tint = advanced_tone_mapping_tint,
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE < 1.f; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoConeResponse",
        .binding = &shader_injection.psycho_cone_response,
        .default_value = 50.f,
        .can_reset = true,
        .label = "Cone Response",
        .section = "Advanced Tone Mapping Properties",
        .tooltip = "Controls the PsychoV-17 cone response shaping.",
        .tint = advanced_tone_mapping_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE == 0.f || RENODX_TONE_MAP_TYPE == 2.f; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoHueRestore",
        .binding = &shader_injection.psycho_hue_restore,
        .default_value = 10.f,
        .can_reset = true,
        .label = "Hue Restore",
        .section = "Advanced Tone Mapping Properties",
        .tooltip = "Hue retention strength.",
        .tint = advanced_tone_mapping_tint,
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE == 0.f || RENODX_TONE_MAP_TYPE == 2.f; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoBleach",
        .binding = &shader_injection.psycho_bleach,
        .default_value = 0.f,
        .can_reset = true,
        .label = "Blowout",
        .section = "Advanced Tone Mapping Properties",
        .tooltip = "Desaturates the brightest highlights relative to peak brightness.",
        .tint = advanced_tone_mapping_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE == 0.f || RENODX_TONE_MAP_TYPE == 2.f; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &shader_injection.tone_map_exposure,
        .default_value = 1.f,
        .can_reset = true,
        .label = "Exposure",
        .section = "Color Grading",
        .tint = color_grading_tint,
        .max = 2.f,
        .format = "%.2f",
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE < 2.f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE < 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .can_reset = true,
        .label = "Highlights",
        .section = "Color Grading",
        .tint = color_grading_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE < 2.f; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE < 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .can_reset = true,
        .label = "Shadows",
        .section = "Color Grading",
        .tint = color_grading_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE < 2.f; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE < 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .can_reset = true,
        .label = "Contrast",
        .section = "Color Grading",
        .tint = color_grading_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE < 2.f; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE < 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &shader_injection.tone_map_highlight_saturation,
        .default_value = 50.f,
        .can_reset = true,
        .label = "Highlight Saturation",
        .section = "Color Grading",
        .tint = color_grading_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE < 2.f; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE < 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .can_reset = true,
        .label = "Saturation",
        .section = "Color Grading",
        .tint = color_grading_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE < 2.f; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE < 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowout",
        .binding = &shader_injection.tone_map_blowout,
        .default_value = 0.f,
        .can_reset = true,
        .label = "Blowout",
        .section = "Color Grading",
        .tooltip = "Adds highlight desaturation due to overexposure.",
        .tint = color_grading_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE < 2.f; },
        .parse = [](float value) { return fmax(0.0001f, value * 0.01f); },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE < 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .can_reset = true,
        .label = "Flare",
        .section = "Color Grading",
        .tooltip = "Flare/Glare Compensation",
        .tint = color_grading_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE < 2.f; },
        .parse = [](float value) { return value * 0.001f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE < 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoExposure",
        .binding = &shader_injection.psycho_exposure,
        .default_value = 1.f,
        .can_reset = true,
        .label = "Exposure",
        .section = "Color Grading",
        .tint = color_grading_tint,
        .max = 2.f,
        .format = "%.2f",
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE == 2.f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE == 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoHighlights",
        .binding = &shader_injection.psycho_highlights,
        .default_value = 50.f,
        .can_reset = true,
        .label = "Highlights",
        .section = "Color Grading",
        .tint = color_grading_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE == 2.f; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE == 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoShadows",
        .binding = &shader_injection.psycho_shadows,
        .default_value = 50.f,
        .can_reset = true,
        .label = "Shadows",
        .section = "Color Grading",
        .tint = color_grading_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE == 2.f; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE == 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoContrast",
        .binding = &shader_injection.psycho_contrast,
        .default_value = 50.f,
        .can_reset = true,
        .label = "Contrast",
        .section = "Color Grading",
        .tint = color_grading_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE == 2.f; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE == 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoPurity",
        .binding = &shader_injection.psycho_purity,
        .default_value = 50.f,
        .can_reset = true,
        .label = "Saturation",
        .section = "Color Grading",
        .tint = color_grading_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE == 2.f; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE == 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoAdaptationContrast",
        .binding = &shader_injection.psycho_adaptation_contrast,
        .default_value = 50.f,
        .can_reset = true,
        .label = "Adaptation Contrast",
        .section = "Color Grading",
        .tint = color_grading_tint,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE == 2.f; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1.f && RENODX_TONE_MAP_TYPE == 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeTemp",
        .binding = &shader_injection.custom_color_temp,
        .default_value = 6500.f,
        .can_reset = true,
        .label = "Color Temperature (K)",
        .section = "Color Grading",
        .tooltip = "Adjusts display white point in Kelvin.\nLower is warmer (amber), higher is cooler (blue).\n6500K = Neutral.",
        .tint = color_grading_tint,
        .min = 3500.f,
        .max = 10000.f,
        .format = "%.0f K",
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeTint",
        .binding = &shader_injection.custom_color_tint,
        .default_value = 0.f,
        .can_reset = true,
        .label = "Color Tint",
        .section = "Color Grading",
        .tooltip = "Adjusts green (-) to magenta (+) tint balance.",
        .tint = color_grading_tint,
        .min = -50.f,
        .max = 50.f,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &shader_injection.graphics_white_nits,
        .default_value = 100.f,
        .can_reset = true,
        .label = "UI Brightness",
        .section = "UI",
        .tooltip = "Sets the brightness of UI and HUD elements in nits.",
        .tint = ui_tint,
        .min = 80.f,
        .max = 500.f,
    },
    new renodx::utils::settings::Setting{
        .key = "UIEOTFEmulation",
        .binding = &shader_injection.custom_gamma_correction_ui,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .can_reset = true,
        .label = "UI SDR EOTF Emulation",
        .section = "UI",
        .tooltip = "Emulates a 2.2 EOTF for the UI.",
        .labels = {"Off", "2.2"},
        .tint = ui_tint,
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "UIVisibility",
        .binding = &shader_injection.custom_ui_visibility,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .can_reset = true,
        .label = "UI Visibility",
        .section = "UI",
        .tooltip = "Toggles HUD and menu visibility.",
        .labels = {"Off", "On"},
        .tint = ui_tint,
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxFilmGrainType",
        .binding = &shader_injection.custom_film_grain_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .can_reset = true,
        .label = "Film Grain Type",
        .section = "Effects",
        .tooltip = "Selects between original or perceptual film grain.",
        .labels = {"Vanilla", "Perceptual"},
        .tint = effects_tint,
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxFilmGrain",
        .binding = &shader_injection.custom_film_grain,
        .default_value = 50.f,
        .can_reset = true,
        .label = "Film Grain",
        .section = "Effects",
        .tooltip = "Controls perceptual film grain strength.",
        .tint = effects_tint,
        .max = 100.f,
        .is_enabled = []() { return CUSTOM_FILM_GRAIN_TYPE != 0.f; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxChromaticAberration",
        .binding = &shader_injection.custom_chromatic_aberration,
        .default_value = 100.f,
        .can_reset = true,
        .label = "Chromatic Aberration",
        .section = "Effects",
        .tooltip = "Adjusts chromatic aberration strength. 100 = Vanilla, 0 = Off.",
        .tint = effects_tint,
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxSharpening",
        .binding = &shader_injection.custom_sharpening,
        .default_value = 0.f,
        .can_reset = true,
        .label = "RCAS Sharpening",
        .section = "Effects",
        .tooltip = "Adjusts perceptual RCAS sharpening. 0 = Off.\nDisable in-game Film Grain or set Film Grain Type to Perceptual to avoid sharpening grain.",
        .tint = effects_tint,
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxBloom",
        .binding = &shader_injection.custom_bloom,
        .default_value = 100.f,
        .can_reset = true,
        .label = "Bloom",
        .section = "Effects",
        .tooltip = "Adjusts bloom strength. 100 = Vanilla, 0 = Off.",
        .tint = effects_tint,
        .max = 200.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxLensGhost",
        .binding = &shader_injection.custom_lens_ghost,
        .default_value = 100.f,
        .can_reset = true,
        .label = "Lens Ghost",
        .section = "Effects",
        .tooltip = "Adjusts lens ghost flare strength. 100 = Vanilla, 0 = Off.",
        .tint = effects_tint,
        .max = 200.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxLensDistortion",
        .binding = &shader_injection.custom_lens_distortion,
        .default_value = 100.f,
        .can_reset = true,
        .label = "Lens Distortion",
        .section = "Effects",
        .tooltip = "Adjusts barrel lens distortion. 100 = Vanilla, 0 = Off.",
        .tint = effects_tint,
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxVignette",
        .binding = &shader_injection.custom_vignette,
        .default_value = 100.f,
        .can_reset = true,
        .label = "Vignette",
        .section = "Effects",
        .tooltip = "Adjusts vignette strength. 100 = Vanilla, 0 = Off.",
        .tint = effects_tint,
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxFogDensity",
        .binding = &shader_injection.custom_fog_density,
        .default_value = 100.f,
        .can_reset = true,
        .label = "Volumetric Fog Density",
        .section = "Atmosphere",
        .tooltip = "Controls near/low volumetric fog thickness. 100 = Vanilla, 0 = Clear.",
        .tint = effects_tint,
        .max = 200.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxFogBrightness",
        .binding = &shader_injection.custom_fog_brightness,
        .default_value = 100.f,
        .can_reset = true,
        .label = "Volumetric Fog Brightness",
        .section = "Atmosphere",
        .tooltip = "Controls near/low volumetric fog brightness while preserving depth. 100 = Vanilla.",
        .tint = effects_tint,
        .max = 200.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxDistantHazeDensity",
        .binding = &shader_injection.custom_distant_haze_density,
        .default_value = 100.f,
        .can_reset = true,
        .label = "Distant Mist Density",
        .section = "Atmosphere",
        .tooltip = "Controls distant mountain mist and height-fog thickness. 100 = Vanilla, 0 = Clear.",
        .tint = effects_tint,
        .max = 200.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxDistantHazeBrightness",
        .binding = &shader_injection.custom_distant_haze_brightness,
        .default_value = 100.f,
        .can_reset = true,
        .label = "Distant Mist Brightness",
        .section = "Atmosphere",
        .tooltip = "Controls distant mountain mist brightness to reduce milky-white haze. 100 = Vanilla.",
        .tint = effects_tint,
        .max = 200.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Reset All",
        .section = "Options",
        .group = "button-line-2",
        .on_change = []() {
          for (auto* setting : settings) {
            if (setting->key.empty()) continue;
            if (!setting->can_reset) continue;
            renodx::utils::settings::UpdateSetting(setting->key, setting->default_value);
          }
          renodx::utils::settings::UpdateSetting("IsPresetOff", 0.f);
        },
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "RenoDX Discord",
        .section = "Links",
        .group = "button-line-1",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::Launch("https://discord.gg/QgXDCfccRy");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Github",
        .section = "Links",
        .group = "button-line-1",
        .on_change = []() {
          renodx::utils::platform::Launch("https://github.com/clshortfuse/renodx");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "More RenoDX Mods",
        .section = "Links",
        .group = "button-line-1",
        .on_change = []() {
          renodx::utils::platform::Launch("https://github.com/clshortfuse/renodx/wiki/Mods/");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Jon's Ko-Fi",
        .section = "Links",
        .group = "button-line-1",
        .tint = 0xFF5F5F,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://ko-fi.com/kickfister");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = "Game mod by Jon (OopyDoopy/Kickfister), RenoDX Framework by Shortfuse",
        .section = "About",
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = "Credit to Lilium for the RCAS implementation!",
        .section = "About",
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = "This build was compiled on " + build_date + " at " + build_time + ".",
        .section = "About",
    },
    new renodx::utils::settings::Setting{
        .key = "IsPresetOff",
        .binding = &shader_injection.is_preset_off,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .can_reset = false,
        .is_visible = []() { return false; },
    },
};

void OnPresetOff() {
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", 0.f},
      {"GammaCorrection", 0.f},
      {"UIEOTFEmulation", 0.f},
      {"UIVisibility", 1.f},
      {"SceneGradeSaturationCorrection", 0.f},
      {"SceneGradeBlowoutRestoration", 0.f},
      {"PsychoHueRestore", 0.f},
      {"PsychoBleach", 0.f},
      {"PsychoConeResponse", 50.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeHighlightSaturation", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"ColorGradeBlowout", 0.f},
      {"ColorGradeFlare", 0.f},
      {"PsychoExposure", 1.f},
      {"PsychoHighlights", 50.f},
      {"PsychoShadows", 50.f},
      {"PsychoContrast", 50.f},
      {"PsychoPurity", 50.f},
      {"PsychoAdaptationContrast", 50.f},
      {"ColorGradeTemp", 6500.f},
      {"ColorGradeTint", 0.f},
      {"FxFilmGrainType", 0.f},
      {"FxChromaticAberration", 100.f},
      {"FxSharpening", 0.f},
      {"FxBloom", 100.f},
      {"FxLensGhost", 100.f},
      {"FxLensDistortion", 100.f},
      {"FxVignette", 100.f},
      {"FxFogDensity", 100.f},
      {"FxFogBrightness", 100.f},
      {"FxDistantHazeDensity", 100.f},
      {"FxDistantHazeBrightness", 100.f},
      {"IsPresetOff", 1.f},
  });
}

bool fired_on_init_swapchain = false;

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (fired_on_init_swapchain) return;
  fired_on_init_swapchain = true;

  auto peak = renodx::utils::swapchain::GetPeakNits(swapchain);
  if (peak.has_value()) {
    tone_map_peak_nits_setting->default_value = roundf(peak.value());
  } else {
    tone_map_peak_nits_setting->default_value = 1000.f;
  }
}

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for Dragon's Dogma 2";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;
      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);

      renodx::mods::shader::expected_constant_buffer_space = 50;
      renodx::mods::shader::expected_constant_buffer_index = 13;
      renodx::mods::shader::use_root_signature_cbv = true;

      renodx::utils::random::binds.push_back(&shader_injection.custom_random);  // film grain

      renodx::mods::shader::allow_multiple_push_constants = true;
      renodx::mods::shader::force_pipeline_cloning = true;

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

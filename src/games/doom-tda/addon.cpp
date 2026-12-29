/*
 * Copyright (C) 2024 Musa Haji
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <cmath>

#include <embed/shaders.h>

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include "../../mods/shader.hpp"
#include "../../templates/settings.hpp"
#include "../../utils/date.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/swapchain.hpp"
#include "./shared.h"

namespace {

ShaderInjectData shader_injection = {
    .psycho_compression = 0.f,
    .psycho_cone_response = 1.f,
    .psycho_purity = 1.f,
    .psycho_gamut_compression = 1.f,
    .psycho_gamut_mode = 1.f,
    .psycho_vanilla_midgray = 1.f,
    .psycho_vanilla_slope = 1.f,
    .prism_attenuation = 0.5f,
    .prism_output_gamut = 2.f,
};

bool IsPsychoEnabled() {
  return shader_injection.tone_map_type == DOOM_TDA_TM_PSYCHOV35;
}

bool IsPrismEnabled() {
  return shader_injection.tone_map_type == DOOM_TDA_TM_PRISM;
}

renodx::mods::shader::CustomShaders custom_shaders = {
    CustomShaderEntry(0xBB506303),  // Color Grading LUTs + Live Tonemap
    CustomShaderEntry(0x38FAEACF),  // Scene + UI Composite
};

renodx::utils::settings::Settings settings = renodx::templates::settings::JoinSettings({
    renodx::templates::settings::CreateDefaultSettings({
        {
            "ToneMapType",
            {
                .binding = &shader_injection.tone_map_type,
                .default_value = DOOM_TDA_TM_VANILLA_PLUS,
                .labels = {"Vanilla", "Vanilla+", "PsychoV 35", "PrismTM"},
                .parse = [](float value) { return value; },
                .tooltip = "Sets the tone mapper.\n"
                           "Vanilla: Untouched in-game ACES LUT and in-game HDR sliders.\n"
                           "Vanilla+: RenoDX ACES (midgray fixed at 10, post-tonemap paper white, PsychoV17 hue/purity).\n"
                           "PsychoV 35: Perceptual observer tonemapper anchored at 0.18.\n"
                           "PrismTM: Prism tonemapper anchored at 0.18.",
            },
        },
        {"ToneMapPeakNits", {.binding = &shader_injection.peak_white_nits}},
        {"ToneMapGameNits", {.binding = &shader_injection.diffuse_white_nits}},
        {"ToneMapUINits", {.binding = &shader_injection.graphics_white_nits}},
        {"ColorGradeExposure", {.binding = &shader_injection.tone_map_exposure}},
        {"ColorGradeHighlights", {.binding = &shader_injection.tone_map_highlights}},
        {"ColorGradeShadows", {.binding = &shader_injection.tone_map_shadows}},
        {"ColorGradeContrast", {.binding = &shader_injection.tone_map_contrast}},
        {"ColorGradeSaturation", {.binding = &shader_injection.tone_map_saturation}},
        {"ColorGradeHighlightSaturation", {.binding = &shader_injection.tone_map_highlight_saturation}},
        {"ColorGradeBlowout", {.binding = &shader_injection.tone_map_blowout}},
        {"ColorGradeFlare", {.binding = &shader_injection.tone_map_flare}},
    }),
    {
        new renodx::utils::settings::Setting{
            .key = "PrismAttenuation",
            .binding = &shader_injection.prism_attenuation,
            .default_value = 50.f,
            .label = "Prism Attenuation",
            .section = "Tone Mapping",
            .tooltip = "Controls Prism v1.1.1 highlight blowout / primary inset attenuation (50% = Prism Default).",
            .min = 0.f,
            .max = 100.f,
            .format = "%.0f%%",
            .is_enabled = []() { return IsPrismEnabled(); },
            .parse = [](float value) { return value * 0.01f; },
            .is_visible = []() { return IsPrismEnabled(); },
        },
        new renodx::utils::settings::Setting{
            .key = "PrismOutputGamut",
            .binding = &shader_injection.prism_output_gamut,
            .value_type = renodx::utils::settings::SettingValueType::INTEGER,
            .default_value = 2.f,
            .label = "Prism Output Gamut",
            .section = "Tone Mapping",
            .labels = {"Off", "BT.709", "Display P3", "BT.2020"},
            .is_enabled = []() { return IsPrismEnabled(); },
            .is_visible = []() { return IsPrismEnabled(); },
        },
        new renodx::utils::settings::Setting{
            .key = "PsychoVanillaMidgray",
            .binding = &shader_injection.psycho_vanilla_midgray,
            .value_type = renodx::utils::settings::SettingValueType::INTEGER,
            .default_value = 1.f,
            .label = "Vanilla Midgray Reference",
            .section = "Tone Mapping",
            .tooltip = "Matches PsychoV35 exposure anchor to DOOM: The Dark Ages' ACES midgray output.",
            .labels = {"Off", "On"},
            .is_enabled = []() { return IsPsychoEnabled(); },
            .is_visible = []() { return IsPsychoEnabled(); },
        },
        new renodx::utils::settings::Setting{
            .key = "PsychoVanillaSlope",
            .binding = &shader_injection.psycho_vanilla_slope,
            .value_type = renodx::utils::settings::SettingValueType::INTEGER,
            .default_value = 1.f,
            .label = "Vanilla Tonemapper Slope",
            .section = "Tone Mapping",
            .tooltip = "Matches PsychoV35 baseline cone response to ACES midgray slope (x * V'(x) / V(x)).",
            .labels = {"Off", "On"},
            .is_enabled = []() { return IsPsychoEnabled(); },
            .is_visible = []() { return IsPsychoEnabled(); },
        },
        new renodx::utils::settings::Setting{
            .key = "PsychoCompression",
            .binding = &shader_injection.psycho_compression,
            .default_value = 0.f,
            .label = "PsychoV35 Compression",
            .section = "Tone Mapping",
            .tooltip = "PsychoV35 response compression. 0 = automatic; positive values select a manual response power.",
            .min = 0.f,
            .max = 400.f,
            .format = "%.2f",
            .is_enabled = []() { return IsPsychoEnabled(); },
            .parse = [](float value) { return value * 0.02f; },
            .is_visible = []() { return IsPsychoEnabled(); },
        },
        new renodx::utils::settings::Setting{
            .key = "PsychoConeResponse",
            .binding = &shader_injection.psycho_cone_response,
            .default_value = 50.f,
            .label = "PsychoV35 Cone Response",
            .section = "Tone Mapping",
            .tooltip = "Scales Psycho cone response relative to vanilla midgray slope. 50 = 1.00 neutral.",
            .min = 0.f,
            .max = 100.f,
            .format = "%.2f",
            .is_enabled = []() { return IsPsychoEnabled(); },
            .parse = [](float value) { return value * 0.02f; },
            .is_visible = []() { return IsPsychoEnabled(); },
        },
        new renodx::utils::settings::Setting{
            .key = "PsychoPurity",
            .binding = &shader_injection.psycho_purity,
            .default_value = 100.f,
            .label = "PsychoV35 Purity",
            .section = "Tone Mapping",
            .tooltip = "Controls Psycho adaptation-relative LMS purity. 100% = neutral.",
            .min = 0.f,
            .max = 200.f,
            .format = "%.0f%%",
            .is_enabled = []() { return IsPsychoEnabled(); },
            .parse = [](float value) { return value * 0.01f; },
            .is_visible = []() { return IsPsychoEnabled(); },
        },
        new renodx::utils::settings::Setting{
            .key = "PsychoGamutCompression",
            .binding = &shader_injection.psycho_gamut_compression,
            .default_value = 100.f,
            .label = "PsychoV35 Gamut Compression",
            .section = "Tone Mapping",
            .tooltip = "Controls Psycho target-gamut projection strength.",
            .min = 0.f,
            .max = 100.f,
            .format = "%.0f%%",
            .is_enabled = []() { return IsPsychoEnabled(); },
            .parse = [](float value) { return value * 0.01f; },
            .is_visible = []() { return IsPsychoEnabled(); },
        },
        new renodx::utils::settings::Setting{
            .key = "PsychoGamutMode",
            .binding = &shader_injection.psycho_gamut_mode,
            .value_type = renodx::utils::settings::SettingValueType::INTEGER,
            .default_value = 1.f,
            .label = "PsychoV35 Gamut Mode",
            .section = "Tone Mapping",
            .labels = {"BT709", "BT2020"},
            .is_enabled = []() { return IsPsychoEnabled(); },
            .is_visible = []() { return IsPsychoEnabled(); },
        },
        new renodx::utils::settings::Setting{
            .key = "CustomFilmGrainType",
            .binding = &shader_injection.film_grain_type,
            .value_type = renodx::utils::settings::SettingValueType::INTEGER,
            .default_value = 1.f,
            .label = "Film Grain Type",
            .section = "Effects",
            .tooltip = "Switches between vanilla and perceptual film grain.",
            .labels = {"Vanilla", "Perceptual"},
            .is_enabled = []() { return shader_injection.tone_map_type > DOOM_TDA_TM_VANILLA; },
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
            .value_type = renodx::utils::settings::SettingValueType::TEXT,
            .label = std::string("Build: ") + renodx::utils::date::ISO_DATE_TIME,
            .section = "About",
        },
        new renodx::utils::settings::Setting{
            .value_type = renodx::utils::settings::SettingValueType::TEXT,
            .label = std::string("- Requires HDR on in game\n"
                                 "- In-game HDR sliders (Brightness, Mid Point, Peak, Contrast, Saturation, UI Brightness) are bypassed when a RenoDX tonemapper is active\n"
                                 "- All sliders update live without toggling HDR"),
            .section = "About",
        },
    },
});

void OnPresetOff() {
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", DOOM_TDA_TM_VANILLA},
      {"ToneMapPeakNits", 203.f},
      {"ToneMapGameNits", 203.f},
      {"ToneMapUINits", 203.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"ColorGradeHighlightSaturation", 50.f},
      {"ColorGradeBlowout", 0.f},
      {"ColorGradeFlare", 0.f},
      {"PrismAttenuation", 50.f},
      {"PrismOutputGamut", 2.f},
      {"PsychoVanillaMidgray", 1.f},
      {"PsychoVanillaSlope", 1.f},
      {"PsychoCompression", 0.f},
      {"PsychoConeResponse", 50.f},
      {"PsychoPurity", 100.f},
      {"PsychoGamutCompression", 100.f},
      {"PsychoGamutMode", 1.f},
      {"CustomFilmGrainType", 0.f},
  });
}

bool fired_on_init_swapchain = false;

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool /*resize*/) {
  if (fired_on_init_swapchain) return;

  auto peak = renodx::utils::swapchain::GetPeakNits(swapchain);
  float peak_nits = 1000.f;
  if (peak.has_value()) {
    peak_nits = std::roundf(peak.value());
  }

  if (auto* peak_setting = renodx::utils::settings::FindSetting("ToneMapPeakNits"); peak_setting != nullptr) {
    peak_setting->can_reset = true;
    peak_setting->default_value = peak_nits;
  }
  if (auto* game_nits_setting = renodx::utils::settings::FindSetting("ToneMapGameNits"); game_nits_setting != nullptr) {
    game_nits_setting->default_value = std::fmin(renodx::utils::swapchain::ComputeReferenceWhite(peak_nits), 203.f);
  }
  fired_on_init_swapchain = true;
}

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for DOOM: The Dark Ages";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID /*lpv_reserved*/) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;
      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      renodx::mods::shader::allow_multiple_push_constants = true;
      renodx::mods::shader::minimum_constant_buffer_stages = reshade::api::shader_stage::compute;
      renodx::mods::shader::push_constant_alignment = 8u;
      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  return TRUE;
}

/*
 * Copyright (C) 2026 Musa Haji
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

// reshade.hpp only defines its ImGui function table when imgui.h comes first.
#include <deps/imgui/imgui.h>  // IWYU pragma: keep
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include <string>

#include "../../mods/shader.hpp"
#include "../../utils/date.hpp"
#include "../../utils/platform.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/swapchain.hpp"
#include "./display/display.hpp"
#include "./display/nvapi_hdr.hpp"
#include "./pipeline_layouts.hpp"
#include "./shared.h"

namespace {

ShaderInjectData shader_injection;

constexpr float FALLBACK_PEAK_NITS = 1000.f;
renodx::utils::settings::Setting* tone_map_peak_nits_setting = nullptr;

renodx::mods::shader::CustomShaders custom_shaders = {__ALL_CUSTOM_SHADERS};

// Every tone mapper but Vanilla uses the mod's output; SDR (3) shows the game's SDR look in HDR as a reference.
bool IsRenoDXOutput() {
  return shader_injection.tone_map_type != 0.f;
}

// The RenoDX tone mappers only exist in the game's HDR shaders; in SDR output every type but Vanilla acts alike.
bool IsRenoDXToneMapper() {
  return hitmanwoa::display::nvapi_hdr::IsHdrOutput()
         && (shader_injection.tone_map_type == 1.f || shader_injection.tone_map_type == 2.f);
}

renodx::utils::settings::Settings settings = {
    tone_map_peak_nits_setting = new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = FALLBACK_PEAK_NITS,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Output",
        .tooltip = "Sets the value of peak white in nits.\nDefault: detected display peak nits (1000 nits fallback).",
        .min = 48.f,
        .max = 10000.f,
        .is_enabled = &IsRenoDXToneMapper,
        .is_visible = &hitmanwoa::display::nvapi_hdr::IsHdrOutput,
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
        .is_enabled = &IsRenoDXOutput,
        .is_visible = &hitmanwoa::display::nvapi_hdr::IsHdrOutput,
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
        .is_enabled = &IsRenoDXOutput,
        .is_visible = &hitmanwoa::display::nvapi_hdr::IsHdrOutput,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 2.f,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Sets the tone mapper type.",
        .labels = {"Vanilla", "RenoDX (Vanilla+)", "RenoDX (Enhanced)", "SDR"},
    },
    new renodx::utils::settings::Setting{
        .key = "SDREOTFEmulation",
        .binding = &shader_injection.sdr_eotf_emulation,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "SDR EOTF Emulation",
        .section = "Tone Mapping",
        .tooltip = "Emulates a display EOTF.",
        .labels = {"Off", "2.2"},
        .is_enabled = &IsRenoDXOutput,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightContrast",
        .binding = &shader_injection.tone_map_contrast_highlights,
        .default_value = 50.f,
        .label = "Highlight Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadowContrast",
        .binding = &shader_injection.tone_map_contrast_shadows,
        .default_value = 50.f,
        .label = "Shadow Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &shader_injection.tone_map_highlight_saturation,
        .default_value = 50.f,
        .label = "Highlight Saturation",
        .section = "Color Grading",
        .tooltip = "Adds or removes highlight color.",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeDechroma",
        .binding = &shader_injection.tone_map_dechroma,
        .default_value = 0.f,
        .label = "Dechroma",
        .section = "Color Grading",
        .tooltip = "Controls highlight desaturation due to overexposure.",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Color Grading",
        .tooltip = "Compensates for flare and glare.",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeLUTStrength",
        .binding = &shader_injection.color_grade_lut_strength,
        .default_value = 100.f,
        .label = "LUT Strength",
        .section = "Color Grading",
        .tooltip = "Controls the strength of the game's color grading LUTs.",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeLUTScaling",
        .binding = &shader_injection.color_grade_lut_scaling,
        .default_value = 100.f,
        .label = "LUT Scaling",
        .section = "Color Grading",
        .tooltip = "Removes the lift the game's color grading LUTs add to black.",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeLUTScalingFalloff",
        .binding = &shader_injection.color_grade_lut_scaling_falloff,
        .default_value = 2.f,
        .label = "LUT Scaling Falloff",
        .section = "Color Grading",
        .tooltip = "Sets how quickly LUT Scaling fades out above black, in stops."
                   "\nHigher values keep it to the deepest shadows.",
        .min = -2.f,
        .max = 2.f,
        .format = "%.1f",
        .is_enabled = []() { return IsRenoDXToneMapper() && shader_injection.color_grade_lut_scaling > 0.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ProcessingLUTSampling",
        .binding = &shader_injection.processing_lut_sampling,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "LUT Sampling",
        .section = "Processing",
        .tooltip = "Selects how the game's color grading LUT is sampled.",
        .labels = {"Vanilla", "Enhanced"},
    },
    new renodx::utils::settings::Setting{
        .key = "FxBloomType",
        .binding = &shader_injection.fx_bloom_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Bloom Type",
        .section = "Effects",
        .tooltip = "Selects how the game's bloom is applied."
                   "\nEnhanced scatters a share of every pixel's light the way a lens does and takes it from where it came from,"
                   " so bloom spreads light instead of adding it.",
        .labels = {"Vanilla", "Enhanced"},
    },
    new renodx::utils::settings::Setting{
        .key = "FxBloomStrength",
        .binding = &shader_injection.fx_bloom_strength,
        .default_value = 100.f,
        .label = "Bloom Strength",
        .section = "Effects",
        .tooltip = "Adjusts the strength of the game's bloom.",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxSharpeningType",
        .binding = &shader_injection.fx_sharpening_type,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 1.f,
        .label = "Sharpening Type",
        .section = "Effects",
        .tooltip = "Replaces the game's sharpening with Lilium RCAS. The game's sharpening must be enabled in its settings.",
        .labels = {"Vanilla", "Lilium RCAS"},
    },
    new renodx::utils::settings::Setting{
        .key = "FxSharpeningStrength",
        .binding = &shader_injection.fx_sharpening_strength,
        .default_value = 100.f,
        .label = "Sharpening Strength",
        .section = "Effects",
        .tooltip = "Adjusts the sharpening strength, of the game's sharpening or of Lilium RCAS.",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxDitherStrength",
        .binding = &shader_injection.fx_dither_strength,
        .default_value = 0.f,
        .label = "Dither Strength",
        .section = "Effects",
        .tooltip = "Adjusts the strength of the game's dithering.",
        .max = 100.f,
        // The RenoDX tone mappers don't dither.
        .is_enabled = []() { return !IsRenoDXToneMapper(); },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Reset All",
        .section = "Options",
        .group = "button-line-0",
        .on_change = []() { renodx::utils::settings::ResetSettings(); },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "RenoDX Discord",
        .section = "Links",
        .group = "button-line-1",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://discord.gg/", "Ce9bQHQrSV");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "HDR Den Discord",
        .section = "Links",
        .group = "button-line-1",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://discord.gg/", "5WZXDpmbpP");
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
        .label = "Github",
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
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = std::string("- Requires HDR on in Windows and in game\n"
                             "- Exclusive fullscreen runs as a borderless window\n"
                             "- The game's GAMMA CORRECTION and MAX. INTENSITY sliders only apply with the Vanilla tone mapper"),
        .section = "About",
    },
};

// The display's HDR peak becomes the default on the first HDR output. It is only reported while Windows HDR is on;
// without that the fallback stays for the session.
void OnFirstHdrOutput(reshade::api::swapchain* swapchain) {
  const auto detected_peak_nits = renodx::utils::swapchain::GetPeakNits(swapchain);
  tone_map_peak_nits_setting->can_reset = detected_peak_nits.has_value() && *detected_peak_nits > 0.f;

  const bool was_using_default = tone_map_peak_nits_setting->GetValue() == tone_map_peak_nits_setting->default_value;
  tone_map_peak_nits_setting->default_value = (tone_map_peak_nits_setting->can_reset ? *detected_peak_nits : FALLBACK_PEAK_NITS);
  if (was_using_default) {
    tone_map_peak_nits_setting->Set(tone_map_peak_nits_setting->default_value)->Write();
  }
}

// Off: the defaults, with the ones that change the game's look set to vanilla.
void OnPresetOff() {
  renodx::utils::settings::ResetSettings();
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", 0.f},
      {"SDREOTFEmulation", 0.f},
      {"ColorGradeLUTScaling", 0.f},
      {"ProcessingLUTSampling", 0.f},
      {"FxBloomType", 0.f},
      {"FxSharpeningType", 0.f},
      {"FxDitherStrength", 100.f},
  });
}

bool initialized = false;

}  // namespace

// NOLINTBEGIN(readability-identifier-naming)

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for HITMAN World of Assassination";

// NOLINTEND(readability-identifier-naming)

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      if (!initialized) {
        hitmanwoa::display::nvapi_hdr::on_first_hdr_output = &OnFirstHdrOutput;

        renodx::mods::shader::on_create_pipeline_layout = &hitmanwoa::pipeline_layouts::OnCreatePipelineLayout;
        renodx::mods::shader::on_init_pipeline_layout = &hitmanwoa::pipeline_layouts::OnInitPipelineLayout;

        renodx::mods::shader::expected_constant_buffer_space = 50;
        renodx::mods::shader::expected_constant_buffer_index = 13;
        renodx::mods::shader::use_root_signature_cbv = true;

        initialized = true;
      }

      hitmanwoa::display::Use(fdw_reason);
      break;
    case DLL_PROCESS_DETACH:
      hitmanwoa::display::Use(fdw_reason);
      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  return TRUE;
}

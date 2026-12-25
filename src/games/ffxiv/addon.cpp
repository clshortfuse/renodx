/*
 * Copyright (C) 2024 Ersh
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../utils/settings.hpp"
#include "./shared.h"

ShaderInjectData shader_injection;

static bool track_next_copy = false;

bool saturate_on_replace(reshade::api::command_list* cmd_list) {
  track_next_copy = true;
  return true;
}

bool copy_on_replace(reshade::api::command_list* cmd_list) {
  if (track_next_copy) {
    ++shader_injection.copyTracker;
  }
  return true;
}

namespace {

renodx::mods::shader::CustomShaders custom_shaders = {
    CustomShaderEntry(0x27EBC404),
    CustomShaderEntry(0x1F264D17),  // new LUT permutation, added with 7.2
    CustomShaderEntryCallback(0xF8F57F0A, &saturate_on_replace),
    CustomShaderEntry(0x85E777EF),
    CustomShaderEntry(0xFE5B6B3E),  // BloomPass1 vs
    // CustomShaderEntry(0xBF06786C), // BloomPass1 ps
    CustomShaderEntry(0x9B242D09),  // BloomPass2 vs
    // CustomShaderEntry(0x5E42F039), // BloomPass2 ps
    CustomShaderEntry(0xCDC56365),                            // Vignette
    CustomShaderEntryCallback(0x6CFFD968, &copy_on_replace),  // Copy
    CustomShaderEntryCallback(0xB0CE42B9, &copy_on_replace),  // Copy
    CustomShaderEntry(0xF6E81A1B)};                           // FullscreenGammaCorrection

float output_mode = 1.f;

renodx::utils::settings::Setting* output_mode_setting = nullptr;
renodx::utils::settings::Setting* tone_map_peak_nits_setting = nullptr;
renodx::utils::settings::Setting* tone_map_game_nits_setting = nullptr;
renodx::utils::settings::Setting* tone_map_ui_nits_setting = nullptr;

reshade::api::swapchain* tracked_swapchain = nullptr;
std::optional<reshade::api::color_space> next_color_space = std::nullopt;

void HandleOutputModeChange() {
  float output_mode = output_mode_setting->GetValue();
  bool is_10bit = renodx::mods::swapchain::target_format == reshade::api::format::r10g10b10a2_unorm;
  if (output_mode == 0.f) {
    if (is_10bit) {
      next_color_space = reshade::api::color_space::srgb_nonlinear;
      shader_injection.swapChainOutputPreset = 0.f;
      shader_injection.toneMapPeakNits = 1.f;
      shader_injection.toneMapGameNits = 1.f;
      shader_injection.toneMapUINits = 1.f;
    } else {
      shader_injection.swapChainOutputPreset = 2.f;
      shader_injection.toneMapPeakNits = 80.f;
      shader_injection.toneMapGameNits = 80.f;
      shader_injection.toneMapUINits = 80.f;
    }
  } else {
    if (is_10bit) {
      next_color_space = reshade::api::color_space::hdr10_st2084;
    }
    shader_injection.swapChainOutputPreset = 1.f;
    shader_injection.toneMapPeakNits = tone_map_peak_nits_setting->GetValue();
    shader_injection.toneMapGameNits = tone_map_game_nits_setting->GetValue();
    shader_injection.toneMapUINits = tone_map_ui_nits_setting->GetValue();
  }
}

bool IsHDREnabled() { return shader_injection.swapChainOutputPreset == 1.f; }

renodx::utils::settings::Settings settings = {
    output_mode_setting = new renodx::utils::settings::Setting{
        .key = "outputMode",
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .can_reset = false,
        .label = "Output Mode",
        .labels = {"SDR", "HDR"},
        .on_change_value = [](float previous, float current) { HandleOutputModeChange(); },
    },
    new renodx::utils::settings::Setting{
        .key = "toneMapType",
        .binding = &shader_injection.toneMapType,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 2.f,
        .can_reset = true,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Sets the tone mapper type",
        .labels = {"Vanilla", "None", "DICE"},
        .parse = [](float value) { return std::fmin(std::fmax(value, 0.f), 2.f); },
    },
    tone_map_peak_nits_setting = new renodx::utils::settings::Setting{
        .key = "toneMapPeakNits",
        .binding = &shader_injection.toneMapPeakNits,
        .default_value = 1000.f,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of peak white in nits",
        .min = 48.f,
        .max = 4000.f,
        .is_enabled = &IsHDREnabled,
        .parse = [](float value) {
          return (output_mode_setting->GetValue() == 0.f)
                     ? 203.f
                     : value;
        },
    },
    tone_map_game_nits_setting = new renodx::utils::settings::Setting{
        .key = "toneMapGameNits",
        .binding = &shader_injection.toneMapGameNits,
        .default_value = 203.f,
        .label = "Game Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of 100% white in nits",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = &IsHDREnabled,
        .parse = [](float value) {
          return (output_mode_setting->GetValue() == 0.f)
                     ? 203.f
                     : value;
        },
    },
    tone_map_ui_nits_setting = new renodx::utils::settings::Setting{
        .key = "toneMapUINits",
        .binding = &shader_injection.toneMapUINits,
        .default_value = 203.f,
        .label = "UI Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the brightness of UI and HUD elements in nits",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = &IsHDREnabled,
    },
    new renodx::utils::settings::Setting{
        .key = "diceShoulderStart",
        .binding = &shader_injection.diceShoulderStart,
        .default_value = 0.33f,
        .label = "DICE Shoulder Start",
        .section = "Tone Mapping",
        .tooltip = "Determines where the highlights curve (shoulder) starts in the DICE tonemapper.",
        .max = 1.f,
        .format = "%.2f",
        .is_enabled = []() { return shader_injection.toneMapType == 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "colorGradeExposure",
        .binding = &shader_injection.colorGradeExposure,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Color Grading",
        .max = 10.f,
        .format = "%.2f",
        .is_enabled = []() { return shader_injection.toneMapType > 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "colorGradeHighlights",
        .binding = &shader_injection.colorGradeHighlights,
        .default_value = 55.f,
        .label = "Highlights",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.toneMapType > 1; },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "colorGradeShadows",
        .binding = &shader_injection.colorGradeShadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.toneMapType > 1; },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "colorGradeContrast",
        .binding = &shader_injection.colorGradeContrast,
        .default_value = 55.f,
        .label = "Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.toneMapType > 1; },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "colorGradeSaturation",
        .binding = &shader_injection.colorGradeSaturation,
        .default_value = 55.f,
        .label = "Saturation",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.toneMapType > 1; },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "colorGradeBlowout",
        .binding = &shader_injection.colorGradeBlowout,
        .default_value = 55.f,
        .label = "Blowout",
        .section = "Color Grading",
        .tooltip = "Controls highlight desaturation due to overexposure.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.toneMapType > 1; },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "hueCorrectionStrength",
        .binding = &shader_injection.hueCorrectionStrength,
        .default_value = 50.f,
        .label = "Hue Correction",
        .section = "Color Grading",
        .tooltip = "Controls the strength of the hue correction.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.toneMapType > 1; },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "gamutExpansion",
        .binding = &shader_injection.gamutExpansion,
        .default_value = 20.f,
        .label = "Gamut Expansion",
        .section = "Color Grading",
        .tooltip = "Generates HDR colors (BT.2020) from bright saturated SDR (BT.709) ones.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.toneMapType > 1; },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "blackFloorOffset",
        .binding = &shader_injection.blackFloorOffset,
        .default_value = -0.02f,
        .label = "Black Floor Offset",
        .section = "Miscellaneous",
        .tooltip = "An offset to apply to the black floor value in the LUT shader. \nThe final value will not go negative so you can set this to the minimum value to ensure the black floor is never raised.\nUnfortunately, the parameter is often used to raise the overall brightness in darker scenes, so you might end up darkening the game too much at times.\nThe game often uses around 0.02 to slightly raise the brightness, so something like -0.02 is a rather safe conservative value to use.",
        .min = -0.1f,
        .max = 0.f,
        .format = "%.3f",
    },
    new renodx::utils::settings::Setting{
        .key = "bloomRadiusMult",
        .binding = &shader_injection.bloomRadiusMult,
        .default_value = 1.f,
        .label = "Bloom Radius Multiplier",
        .section = "Miscellaneous",
        .tooltip = "Controls the radius of the game's bloom.",
        .max = 1.f,
        .format = "%.2f",
    },
    new renodx::utils::settings::Setting{
        .key = "vignetteStrength",
        .binding = &shader_injection.vignetteStrength,
        .default_value = 100.f,
        .label = "Vignette Strength",
        .section = "Miscellaneous",
        .tooltip = "Controls the vignette strength, if enabled in the game options.",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = "RenoDX by ShortFuse. FFXIV mod by Ersh with a lot of help from Pumbo.",
        .section = "About",
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = "For XIVLauncher users: For the Dalamud UI to render correctly, set ReShade handling mode in the Experimental tab in Dalamud settings to Do not Handle.",
        .section = "About",
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "HDR Den Discord",
        .section = "About",
        .group = "button-line-1",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://discord.gg/Z7kXxw5VDR");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Ersh's Ko-Fi",
        .section = "About",
        .group = "button-line-1",
        .tint = 0xFF5F5F,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://ko-fi.com/ershin");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Pumbo's Ko-Fi",
        .section = "About",
        .group = "button-line-1",
        .tint = 0xFF5F5F,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://buymeacoffee.com/realfiloppi");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "ShortFuse's Ko-Fi",
        .section = "About",
        .group = "button-line-1",
        .tint = 0xFF5F5F,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://ko-fi.com/shortfuse");
        },
    },
};

void OnPresetOff() {
  renodx::utils::settings::UpdateSetting("toneMapType", 0.f);
  renodx::utils::settings::UpdateSetting("toneMapPeakNits", 203.f);
  renodx::utils::settings::UpdateSetting("toneMapGameNits", 203.f);
  renodx::utils::settings::UpdateSetting("toneMapUINits", 203.f);
  renodx::utils::settings::UpdateSetting("colorGradeExposure", 1.f);
  renodx::utils::settings::UpdateSetting("colorGradeHighlights", 50.f);
  renodx::utils::settings::UpdateSetting("colorGradeShadows", 50.f);
  renodx::utils::settings::UpdateSetting("colorGradeContrast", 50.f);
  renodx::utils::settings::UpdateSetting("colorGradeSaturation", 50.f);
  renodx::utils::settings::UpdateSetting("colorGradeBlowout", 0.f);
  renodx::utils::settings::UpdateSetting("hueCorrectionStrength", 0.f);
  renodx::utils::settings::UpdateSetting("gamutExpansion", 0.f);
  renodx::utils::settings::UpdateSetting("blackFloorOffset", 0.f);
  renodx::utils::settings::UpdateSetting("vignetteStrength", 100.f);
  renodx::utils::settings::UpdateSetting("bloomRadiusMult", 1.f);
}

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for Final Fantasy XIV Online";

void UpdateDisplaySettings(reshade::api::swapchain* swapchain = tracked_swapchain) {
  if (swapchain == nullptr) return;
  auto display_info = renodx::utils::swapchain::GetDisplayInfo(swapchain);

  bool use_sdr = !display_info.hdr_supported || !display_info.hdr_enabled;

  output_mode_setting->Set(use_sdr ? 0.f : 1.f);
  tone_map_peak_nits_setting->default_value = display_info.peak_nits;
  tone_map_ui_nits_setting->default_value = display_info.sdr_white_nits;
}

void OnPresent(reshade::api::command_queue* queue, reshade::api::swapchain* swapchain, const reshade::api::rect* source_rect, const reshade::api::rect* dest_rect, uint32_t dirty_rect_count, const reshade::api::rect* dirty_rects) {
  auto* device = queue->get_device();

  auto* data = renodx::utils::data::Get<renodx::mods::swapchain::DeviceData>(device);
  if (data == nullptr) return;
  if (!data->upgraded_swapchains.contains(swapchain)) return;
  if (tracked_swapchain != swapchain) {
    tracked_swapchain = swapchain;
    UpdateDisplaySettings(swapchain);
    HandleOutputModeChange();
  } else if (next_color_space.has_value()) {
    renodx::utils::swapchain::ChangeColorSpace(tracked_swapchain, next_color_space.value());
    next_color_space = std::nullopt;
  }

  // reset the copy tracker, entirely unrelated to the final shader above
  track_next_copy = false;
  shader_injection.copyTracker = 0;
}

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH: {
      if (!reshade::register_addon(h_module)) {
        return FALSE;
      }

      renodx::mods::swapchain::SetUseHDR10(true);

      renodx::mods::swapchain::use_resource_cloning = true;
      renodx::mods::swapchain::expected_constant_buffer_index = 13;
      renodx::mods::swapchain::swap_chain_proxy_vertex_shader = __final_vertex_shader;
      renodx::mods::swapchain::swap_chain_proxy_pixel_shader = __final_pixel_shader;

      renodx::mods::swapchain::resource_upgrade_infos.push_back({
          .old_format = reshade::api::format::r8g8b8a8_unorm,
          .new_format = reshade::api::format::r16g16b16a16_float,
      });

      // Only needed if Gamma Correction is active?????? (GammaCorrection != 50)
      renodx::mods::swapchain::resource_upgrade_infos.push_back({
          .old_format = reshade::api::format::b8g8r8a8_unorm,
          .new_format = reshade::api::format::r16g16b16a16_float,
      });

      renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
      renodx::utils::swapchain::Use(DLL_PROCESS_ATTACH);
      renodx::mods::swapchain::Use(DLL_PROCESS_ATTACH, &shader_injection);
      renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

      reshade::register_event<reshade::addon_event::present>(OnPresent);
      break;
    }
    case DLL_PROCESS_DETACH:
      renodx::mods::swapchain::Use(DLL_PROCESS_ATTACH, &shader_injection);
      renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
      reshade::unregister_addon(h_module);
      break;
    default:
      break;
  }

  return TRUE;
}

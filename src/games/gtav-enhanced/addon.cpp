/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <windows.h>
#include <optional>
#include <string>
#include <vector>

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../mods/streamline.hpp"
#include "../../mods/swapchain.hpp"  // IWYU pragma: keep
#include "../../utils/platform.hpp"
#include "../../utils/random.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/swapchain.hpp"
#include "./shared.h"

namespace {

renodx::mods::shader::CustomShaders custom_shaders = {__ALL_CUSTOM_SHADERS};

constexpr uint32_t DLSS_FG_HUDLESS_MODE_PQ_REPLACE = 0u;
constexpr uint32_t DLSS_FG_HUDLESS_MODE_BLOCK_TAG = 1u;

ShaderInjectData shader_injection;

float current_settings_mode = 0;
bool dlss_hooks_attached = false;
float dlss_fg_hudless_mode = static_cast<float>(DLSS_FG_HUDLESS_MODE_PQ_REPLACE);
renodx::utils::settings::Setting* output_mode_setting = nullptr;
renodx::utils::settings::Setting* tone_map_peak_nits_setting = nullptr;
renodx::utils::settings::Setting* tone_map_game_nits_setting = nullptr;
renodx::utils::settings::Setting* tone_map_ui_nits_setting = nullptr;
std::optional<reshade::api::color_space> next_color_space = std::nullopt;
std::optional<reshade::api::color_space> current_color_space = std::nullopt;
reshade::api::swapchain* last_swapchain = nullptr;

bool IsDlssFrameGenSelected() {
  return renodx::utils::settings::FindSetting("FrameGenSupport")->GetValue() == 1.f;
}

inline bool IsSdrOutputSelected() {
  return output_mode_setting != nullptr && output_mode_setting->GetValue() == 0.f;
}

bool IsHDREnabled() { return !IsSdrOutputSelected(); }

reshade::api::color_space GetSelectedSwapChainColorSpace() {
  const bool is_hdr10 = renodx::mods::swapchain::target_format == reshade::api::format::r10g10b10a2_unorm;

  if (IsSdrOutputSelected()) {
    return is_hdr10
        ? reshade::api::color_space::srgb_nonlinear
        : reshade::api::color_space::extended_srgb_linear;
  }

  return is_hdr10
      ? reshade::api::color_space::hdr10_st2084
      : reshade::api::color_space::extended_srgb_linear;
}

renodx::mods::streamline::HudlessMode GetStreamlineHudlessMode() {
  return static_cast<uint32_t>(dlss_fg_hudless_mode) == DLSS_FG_HUDLESS_MODE_BLOCK_TAG
             ? renodx::mods::streamline::HudlessMode::BLOCK_TAG
             : renodx::mods::streamline::HudlessMode::PQ_REPLACEMENT;
}

bool IsStreamlineHudlessActive() {
  return IsDlssFrameGenSelected() && !IsSdrOutputSelected()
      && renodx::mods::swapchain::target_format == reshade::api::format::r10g10b10a2_unorm;
}

renodx::mods::streamline::Constants GetStreamlineConstants() {
  return renodx::mods::streamline::MakeHudlessConstants(
      shader_injection,
      {
          .gamma_correction = shader_injection.gamma_correction,
          .swap_chain_clamp_color_space = renodx::mods::streamline::COLOR_SPACE_BT2020,
      });
}

void SyncSwapChainOutputPreset() {
  auto queue_color_space = [](reshade::api::color_space color_space) {
    if (current_color_space.has_value() && current_color_space.value() == color_space) {
      next_color_space = std::nullopt;
      return;
    }
    next_color_space = color_space;
  };

  const bool is_hdr10 = renodx::mods::swapchain::target_format == reshade::api::format::r10g10b10a2_unorm;
  if (!IsSdrOutputSelected()) {
    shader_injection.peak_white_nits = tone_map_peak_nits_setting->GetValue();
    shader_injection.diffuse_white_nits = tone_map_game_nits_setting->GetValue();
    shader_injection.graphics_white_nits = tone_map_ui_nits_setting->GetValue();
    shader_injection.swap_chain_output_preset = is_hdr10 ? 1.f : 2.f;
    queue_color_space(GetSelectedSwapChainColorSpace());
    return;
  }

  shader_injection.peak_white_nits = 1.f;
  shader_injection.diffuse_white_nits = 1.f;
  shader_injection.graphics_white_nits = 1.f;
  shader_injection.swap_chain_output_preset = is_hdr10 ? 0.f : 2.f;
  queue_color_space(GetSelectedSwapChainColorSpace());
}

bool ApplySwapChainColorSpace(reshade::api::swapchain* swapchain, reshade::api::color_space color_space) {
  bool changed = false;
  bool synced_streamline_swapchain = false;
  if (swapchain != nullptr) {
    changed = renodx::utils::swapchain::ChangeColorSpace(swapchain, color_space);
    synced_streamline_swapchain = renodx::utils::dlss::streamline::v2::SyncSwapChainColorSpace(swapchain, color_space);
  }

  if (changed || synced_streamline_swapchain) {
    current_color_space = color_space;
  }

  return changed || synced_streamline_swapchain;
}

void QueueDlssgOptionsRestart() {
  if (!dlss_hooks_attached) return;
  renodx::mods::streamline::QueueDLSSGOptionsRestart();
}

renodx::utils::settings::Setting* CreateDefault50PercentSetting(const renodx::utils::settings::Setting& setting) {
  auto* new_setting = new renodx::utils::settings::Setting(setting);
  new_setting->default_value = 50.f;
  new_setting->parse = [](float value) { return value * 0.02f; };
  return new_setting;
}

renodx::utils::settings::Setting* CreateDefault100PercentSetting(const renodx::utils::settings::Setting& setting) {
  auto* new_setting = new renodx::utils::settings::Setting(setting);
  new_setting->default_value = 100.f;
  new_setting->parse = [](float value) { return value * 0.01f; };
  return new_setting;
}

renodx::utils::settings::Setting* CreateMultiLabelSetting(const renodx::utils::settings::Setting& setting) {
  auto* new_setting = new renodx::utils::settings::Setting(setting);
  new_setting->value_type = renodx::utils::settings::SettingValueType::INTEGER;
  return new_setting;
}

renodx::utils::settings::Settings settings = {
    new renodx::utils::settings::Setting{
        .key = "SettingsMode",
        .binding = &current_settings_mode,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .can_reset = false,
        .label = "Settings Mode",
        .labels = {"Simple", "Intermediate", "Advanced"},
        .is_global = true,
    },
    output_mode_setting = new renodx::utils::settings::Setting{
        .key = "OutputMode",
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .can_reset = false,
        .label = "Output Mode",
        .section = "Output",
        .tooltip = "Controls the swapchain output path."
                   "\nSDR uses 10-bit sRGB and BT.709."
                   "\nHDR uses 10-bit PQ and BT.2020.",
        .labels = {"SDR", "HDR"},
        .on_change_value = [](float, float) {
          SyncSwapChainOutputPreset();
          QueueDlssgOptionsRestart();
        },
    },
    tone_map_peak_nits_setting = new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = 1000.f,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Output",
        .tooltip = "Sets the value of peak white in nits",
        .min = 48.f,
        .max = 10000.f,
        .is_enabled = &IsHDREnabled,
        .is_logarithmic = true,
    },
    tone_map_game_nits_setting = new renodx::utils::settings::Setting{
        .key = "ToneMapGameNits",
        .binding = &shader_injection.diffuse_white_nits,
        .default_value = 203.f,
        .label = "Game Brightness",
        .section = "Output",
        .tooltip = "Sets the value of 100% white in nits",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = &IsHDREnabled,
    },
    tone_map_ui_nits_setting = new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &shader_injection.graphics_white_nits,
        .default_value = 203.f,
        .label = "UI Brightness",
        .section = "Output",
        .tooltip = "Sets the brightness of UI and HUD elements in nits",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = &IsHDREnabled,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .can_reset = true,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Sets the tone mapper type",
        .labels = {"Vanilla", "RenoDRT", "PsychoV-22"},
        .parse = [](float value) { return value * 3.f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "GammaCorrection",
        .binding = &shader_injection.gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Gamma Correction",
        .section = "Tone Mapping",
        .tooltip = "Emulates a display EOTF.",
        .labels = {"Off", "2.2", "BT.1886"},
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueProcessor",
        .binding = &shader_injection.tone_map_hue_processor,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Hue Processor",
        .section = "Tone Mapping",
        .tooltip = "Selects hue processor",
        .labels = {"OKLab", "ICtCp", "darkTable UCS"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapWhiteClip",
        .binding = &shader_injection.tone_map_white_clip,
        .default_value = 100.f,
        .label = "White Clip",
        .section = "Tone Mapping",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeStrength",
        .binding = &shader_injection.color_grade_strength,
        .default_value = 100.f,
        .label = "Strength",
        .section = "Scene Grading",
        .tooltip = "Scene grading as applied by the game",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHueCorrection",
        .binding = &shader_injection.color_grade_hue_correction,
        .default_value = 20.f,
        .label = "Hue Correction",
        .section = "Scene Grading",
        .tooltip = "Corrects per-channel hue shifts from per-channel grading.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturationCorrection",
        .binding = &shader_injection.color_grade_saturation_correction,
        .default_value = 100.f,
        .label = "Saturation Correction",
        .section = "Scene Grading",
        .tooltip = "Corrects unbalanced saturation from per-channel grading.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowoutCorrection",
        .binding = &shader_injection.color_grade_blowout_restoration,
        .default_value = 20.f,
        .label = "Blowout Restoration",
        .section = "Scene Grading",
        .tooltip = "Restores color from blowout from per-channel grading.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &shader_injection.tone_map_exposure,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Custom Color Grading",
        .max = 2.f,
        .format = "%.2f",
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Custom Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Custom Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Custom Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Custom Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &shader_injection.tone_map_highlight_saturation,
        .default_value = 50.f,
        .label = "Highlight Saturation",
        .section = "Custom Color Grading",
        .tooltip = "Adds or removes highlight color.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowout",
        .binding = &shader_injection.tone_map_blowout,
        .default_value = 0.f,
        .label = "Blowout",
        .section = "Custom Color Grading",
        .tooltip = "Controls highlight desaturation due to overexposure.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Custom Color Grading",
        .tooltip = "Flare/Glare Compensation",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxLensDistortion",
        .binding = &shader_injection.custom_lens_distortion,
        .default_value = 50.f,
        .label = "Lens Distortion",
        .section = "Effects",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxChromaticAberration",
        .binding = &shader_injection.custom_chromatic_aberration,
        .default_value = 50.f,
        .label = "Chromatic Aberration",
        .section = "Effects",
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxBloom",
        .binding = &shader_injection.custom_bloom,
        .default_value = 50.f,
        .label = "Bloom",
        .section = "Effects",
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxSunBloom",
        .binding = &shader_injection.custom_sun_bloom,
        .default_value = 50.f,
        .label = "Sun Bloom",
        .section = "Effects",
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxCorona",
        .binding = &shader_injection.custom_corona,
        .default_value = 50.f,
        .label = "Corona",
        .section = "Effects",
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxLensFlare",
        .binding = &shader_injection.custom_lens_flare,
        .default_value = 50.f,
        .label = "Lens Flare",
        .section = "Effects",
        .parse = [](float value) { return value * 0.02f; },
    },
    // new renodx::utils::settings::Setting{
    //     .key = "FxLightStreaks",
    //     .binding = &shader_injection.custom_light_streaks,
    //     .default_value = 50.f,
    //     .label = "Light Streaks",
    //     .section = "Effects",
    //     .parse = [](float value) { return value * 0.02f; },
    // },
    new renodx::utils::settings::Setting{
        .key = "FxVignette",
        .binding = &shader_injection.custom_vignette,
        .default_value = 50.f,
        .label = "Vignette",
        .section = "Effects",
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxFilmGrain",
        .binding = &shader_injection.custom_film_grain,
        .default_value = 50.f,
        .label = "Film Grain",
        .section = "Effects",
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxDithering",
        .binding = &shader_injection.custom_dithering,
        .default_value = 0.f,
        .label = "Dithering",
        .section = "Effects",
        .is_enabled = []() { return false; },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FrameGenSupport",
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "DLSS Frame Generation",
        .section = "Options",
        .tooltip = "Enables HDR HUD-less resource handling for DLSS Frame Generation.",
        .labels = {"Off", "DLSS FG"},
        .on_change_value = [](float, float) { QueueDlssgOptionsRestart(); },
        .is_global = true,
    },
    new renodx::utils::settings::Setting{
        .key = "DLSSFGHUDLessMode",
        .binding = &dlss_fg_hudless_mode,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = static_cast<float>(DLSS_FG_HUDLESS_MODE_PQ_REPLACE),
        .label = "DLSS FG HUDLess Handling",
        .section = "Options",
        .tooltip = "Controls Streamline HUDLessColor handling for DLSS Frame Generation."
                   "\nPQ Replacement sends an HDR10/PQ RGB10A2 side-copy to DLSS Frame Generation."
                   "\nBlock HUDLess drops the HUDLessColor tag before forwarding to Streamline.",
        .labels = {"PQ Replacement", "Block HUDLess"},
        .on_change_value = [](float, float) { QueueDlssgOptionsRestart(); },
        .is_global = true,
        .is_visible = []() { return IsDlssFrameGenSelected() && current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Reset All",
        .section = "Options",
        .group = "button-line-1",
        .on_change = []() { renodx::utils::settings::ResetSettings(); },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Discord",
        .section = "Options",
        .group = "button-line-2",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://discord.gg/", "F6AUTeWJHM");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Github",
        .section = "Options",
        .group = "button-line-2",
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://github.com/clshortfuse/renodx");
        },
    },
};

void OnPresetOff() {
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", 0.f},
      {"ToneMapPeakNits", 203.f},
      {"ToneMapGameNits", 203.f},
      {"ToneMapUINits", 203.f},
      {"GammaCorrection", 0.f},
      {"ToneMapHueProcessor", 0.f},
      {"ToneMapWhiteClip", 1.f},
      {"ColorGradeStrength", 100.f},
      {"ColorGradeHueCorrection", 0.f},
      {"ColorGradeSaturationCorrection", 0.f},
      {"ColorGradeBlowoutCorrection", 0.f},

      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"ColorGradeHighlightSaturation", 50.f},
      {"ColorGradeBlowout", 0.f},
      {"ColorGradeFlare", 0.f},

      {"FxLensDistortion", 50.f},
      {"FxChromaticAberration", 50.f},
      {"FxBloom", 50.f},
      {"FxSunBloom", 50.f},
      {"FxCorona", 50.f},
      {"FxLensFlare", 50.f},
      {"FxVignette", 50.f},
      {"FxFilmGrain", 50.f},
      {"FxDithering", 0.f},

  });
  SyncSwapChainOutputPreset();
}

bool fired_on_init_swapchain = false;

void OnDestroySwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (last_swapchain == swapchain) {
    last_swapchain = nullptr;
    current_color_space = std::nullopt;
  }
}

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  last_swapchain = swapchain;
  current_color_space = std::nullopt;

  SyncSwapChainOutputPreset();

  if (fired_on_init_swapchain) return;
  fired_on_init_swapchain = true;
  auto peak = renodx::utils::swapchain::GetPeakNits(swapchain);
  if (peak.has_value()) {
    tone_map_peak_nits_setting->default_value = peak.value();
    tone_map_peak_nits_setting->can_reset = true;
  }
}

void OnPresent(
    reshade::api::command_queue* queue,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect* source_rect,
    const reshade::api::rect* dest_rect,
    uint32_t dirty_rect_count,
    const reshade::api::rect* dirty_rects) {
  if (swapchain == nullptr) return;
  last_swapchain = swapchain;

  SyncSwapChainOutputPreset();
  if (next_color_space.has_value()) {
    const auto pending_color_space = next_color_space.value();
    ApplySwapChainColorSpace(swapchain, pending_color_space);
    next_color_space = std::nullopt;
  }

}

bool initialized = false;

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for GTA:V Enhanced";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  bool attach_dlss_hooks = false;
  bool detach_dlss_hooks = false;
  bool sync_swap_chain_output = false;

  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      if (!initialized) {
        renodx::mods::shader::force_pipeline_cloning = true;
        renodx::mods::shader::expected_constant_buffer_space = 50;
        renodx::mods::shader::expected_constant_buffer_index = 13;
        renodx::mods::shader::allow_multiple_push_constants = true;

        renodx::mods::swapchain::SetUseHDR10(true);
        // GTA V Enhanced manages swapchain color space locally via Output Mode and OnPresent.
        renodx::mods::swapchain::set_color_space = false;
        renodx::mods::swapchain::expected_constant_buffer_index = 13;
        renodx::mods::swapchain::expected_constant_buffer_space = 50;
        renodx::mods::swapchain::use_resource_cloning = true;
        renodx::mods::swapchain::use_resource_cloning_dx12_only = true;
        renodx::mods::swapchain::use_streamline = true;
        renodx::mods::swapchain::swapchain_proxy_compatibility_mode = false;
        renodx::mods::swapchain::swap_chain_proxy_vertex_shader = __swap_chain_proxy_vertex_shader;
        renodx::mods::swapchain::swap_chain_proxy_pixel_shader = __swap_chain_proxy_pixel_shader;
        renodx::mods::swapchain::ignored_window_class_names = {"RGSCD3D12_TEMPWINDOW"};

        renodx::mods::swapchain::force_borderless = true;
        renodx::mods::swapchain::prevent_full_screen = true;
        renodx::mods::swapchain::block_focus_loss = true;

        renodx::mods::swapchain::resource_upgrade_infos.push_back({
            .old_format = reshade::api::format::b8g8r8a8_unorm,
            .new_format = reshade::api::format::r16g16b16a16_float,
            .use_resource_view_cloning = true,
            .aspect_ratio = renodx::mods::swapchain::SwapChainUpgradeTarget::BACK_BUFFER,
            .usage_include = reshade::api::resource_usage::render_target,
        });
      }

      sync_swap_chain_output = true;
      attach_dlss_hooks = true;

      initialized = true;

      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      reshade::register_event<reshade::addon_event::destroy_swapchain>(OnDestroySwapchain);
      reshade::register_event<reshade::addon_event::present>(OnPresent);

      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      reshade::unregister_event<reshade::addon_event::destroy_swapchain>(OnDestroySwapchain);
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
      if (dlss_hooks_attached) {
        detach_dlss_hooks = true;
      }
      next_color_space = std::nullopt;
      current_color_space = std::nullopt;
      last_swapchain = nullptr;
      renodx::mods::swapchain::set_color_space = true;
      break;
  }

  renodx::utils::random::Use(fdw_reason, {&shader_injection.custom_random});
  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  if (sync_swap_chain_output) SyncSwapChainOutputPreset();
  renodx::mods::swapchain::Use(fdw_reason, &shader_injection);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  if (attach_dlss_hooks) {
    renodx::mods::streamline::RegisterHudlessPolicy({
        .get_mode = &GetStreamlineHudlessMode,
        .is_active = &IsStreamlineHudlessActive,
        .get_constants = &GetStreamlineConstants,
    });
    renodx::mods::streamline::Use(DLL_PROCESS_ATTACH);
    dlss_hooks_attached = true;
  } else if (detach_dlss_hooks) {
    renodx::mods::streamline::Use(DLL_PROCESS_DETACH);
    renodx::mods::streamline::UnregisterHudlessPolicy({
        .get_mode = &GetStreamlineHudlessMode,
        .is_active = &IsStreamlineHudlessActive,
        .get_constants = &GetStreamlineConstants,
    });
    dlss_hooks_attached = false;
  }

  if (fdw_reason == DLL_PROCESS_DETACH) {
    reshade::unregister_addon(h_module);
  }

  return TRUE;
}

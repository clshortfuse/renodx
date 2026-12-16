/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <shared_mutex>
#include <span>
#include <sstream>
#include <string>

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../utils/data.hpp"
#include "../../utils/format.hpp"
#include "../../utils/random.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/state.hpp"
#include "./shared.h"

namespace {

renodx::mods::shader::CustomShaders custom_shaders = {__ALL_CUSTOM_SHADERS};

ShaderInjectData shader_injection = {
    .graphics_white_nits = 203.f,
    .tone_map_white_clip = 100.f,
    .fx_chromatic_aberration = 1.f,
    .fx_vignette = 1.f,
    .fx_vignette_blur = 1.f,
    .fx_film_grain = 1.f,
};
static_assert(sizeof(ShaderInjectData) % 16 == 0);

renodx::utils::settings::Setting* intermediate_encoding_setting = nullptr;
renodx::utils::settings::Setting* swap_chain_decoding_setting = nullptr;
renodx::utils::settings::Setting* swap_chain_encoding_setting = nullptr;
float active_swap_chain_encoding = 4.f;

float current_settings_mode = 0;

// Only Neutwo runs RenoDRT through ToneMapPass. None skips RenoDRT and PsychoV35 replaces
// ToneMapPass, so the RenoDRT controls do not apply to them.
bool UsesRenoDRT() {
  return shader_injection.tone_map_type == 3.f;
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
        .tint = 0xDB9D47,
        .is_global = true,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = TONE_MAP_TYPE_PSYCHOV35,
        .can_reset = true,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Sets the tone mapper type"
                   "\nPsychoV35 maps each cone response toward peak and fits color to BT.2020."
                   "\nNeutwo is RenoDRT's Neutwo curve.",
        // Saved values from the earlier Vanilla/None/ACES/Reinhard/Neutwo/PsychoV35 list stay sensible:
        // ACES (2) becomes PsychoV35, Reinhard (3) becomes Neutwo, and higher values clamp to Neutwo.
        .labels = {"Vanilla", "None", "PsychoV35", "Neutwo"},
        .tint = 0x38F6FC,
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = 1000.f,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of peak white in nits",
        .tint = 0x38F6FC,
        .min = 48.f,
        .max = 10000.f,
        .is_enabled = []() { return shader_injection.tone_map_type >= 2.f; },
        .is_logarithmic = true,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGameNits",
        .binding = &shader_injection.diffuse_white_nits,
        .default_value = 203.f,
        .label = "Game Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets reference white for the composited game, including UI and video.",
        .tint = 0x38F6FC,
        .min = 48.f,
        .max = 500.f,
    },
    new renodx::utils::settings::Setting{
        .key = "GammaCorrection",
        .binding = &shader_injection.gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "SDR EOTF Emulation",
        .section = "Tone Mapping",
        .tooltip = "Emulates a display EOTF.",
        .labels = {"SRGB", "2.2", "BT.1886"},
        .tint = 0x38F6FC,
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapScaling",
        .binding = &shader_injection.tone_map_per_channel,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Scaling",
        .section = "Tone Mapping",
        .tooltip = "Luminance scales colors consistently while per-channel saturates and blows out sooner",
        .labels = {"Luminance", "Per Channel", "Max Channel"},
        .tint = 0x38F6FC,
        .is_enabled = UsesRenoDRT,
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapWorkingColorSpace",
        .binding = &shader_injection.tone_map_working_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Working Color Space",
        .section = "Tone Mapping",
        .labels = {"BT709", "BT2020", "AP1"},
        .tint = 0x38F6FC,
        .is_enabled = UsesRenoDRT,
        .is_visible = []() { return current_settings_mode >= 2; },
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
        .tint = 0x38F6FC,
        .is_enabled = UsesRenoDRT,
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueCorrection",
        .binding = &shader_injection.tone_map_hue_correction,
        .default_value = 100.f,
        .label = "Hue Correction",
        .section = "Tone Mapping",
        .tooltip = "Hue retention strength.",
        .tint = 0x38F6FC,
        .min = 0.f,
        .max = 100.f,
        .is_enabled = UsesRenoDRT,
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueShift",
        .binding = &shader_injection.tone_map_hue_shift,
        .default_value = 0.f,
        .label = "Hue Shift",
        .section = "Tone Mapping",
        .tooltip = "Hue-shift emulation strength.",
        .tint = 0x38F6FC,
        .min = 0.f,
        .max = 100.f,
        .is_enabled = UsesRenoDRT,
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapClampColorSpace",
        .binding = &shader_injection.tone_map_clamp_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Clamp Color Space",
        .section = "Tone Mapping",
        .tooltip = "Clamps color space during tone mapping.",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .tint = 0x38F6FC,
        .is_enabled = UsesRenoDRT,
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapClampPeak",
        .binding = &shader_injection.tone_map_clamp_peak,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Clamp Peak",
        .section = "Tone Mapping",
        .tooltip = "Clamps peak brightness to the selected color space.",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .tint = 0x38F6FC,
        .is_enabled = UsesRenoDRT,
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &shader_injection.tone_map_exposure,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Color Grading",
        .tint = 0x452F7A,
        .max = 2.f,
        .format = "%.2f",
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Color Grading",
        .tint = 0x452F7A,
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Color Grading",
        .tint = 0x452F7A,
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Color Grading",
        .tint = 0x452F7A,
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeConeResponse",
        .binding = &shader_injection.tone_map_cone_response,
        .default_value = 50.f,
        .label = "Cone Response",
        .section = "Color Grading",
        .tooltip = "Scales the slope of the PsychoV35 cone response at mid gray."
                   "\n50 matches vanilla, which is linear up to its clip."
                   "\nAbove 50 also raises color purity; Contrast adds punch without it.",
        .tint = 0x452F7A,
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == TONE_MAP_TYPE_PSYCHOV35; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Color Grading",
        .tint = 0x452F7A,
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &shader_injection.tone_map_highlight_saturation,
        .default_value = 50.f,
        .label = "Highlights Saturation",
        .section = "Color Grading",
        .tooltip = "Adds or removes highlight color.",
        .tint = 0x452F7A,
        .max = 100.f,
        .is_enabled = UsesRenoDRT,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowout",
        .binding = &shader_injection.tone_map_blowout,
        .default_value = 0.f,
        .label = "Blowout",
        .section = "Color Grading",
        .tooltip = "Controls highlight desaturation due to overexposure.",
        .tint = 0x452F7A,
        .max = 100.f,
        .is_enabled = UsesRenoDRT,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Color Grading",
        .tooltip = "Flare/Glare Compensation",
        .tint = 0x452F7A,
        .max = 100.f,
        .is_enabled = UsesRenoDRT,
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeClip",
        .binding = &shader_injection.tone_map_white_clip,
        .default_value = 100.f,
        .label = "Clipping",
        .section = "Color Grading",
        .tooltip = "Controls the Neutwo shoulder.",
        .tint = 0x452F7A,
        .max = 100.f,
        .is_enabled = UsesRenoDRT,
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainCustomColorSpace",
        .binding = &shader_injection.swap_chain_custom_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Output Color Space",
        .section = "Color Grading",
        .tooltip = "Selects output color space"
                   "\nUS Modern for BT.709 D65."
                   "\nJPN Modern for BT.709 D93."
                   "\nUS CRT for BT.601 (NTSC-U)."
                   "\nJPN CRT for BT.601 ARIB-TR-B9 D93 (NTSC-J)."
                   "\nDefault: BT.709 D65.",
        .labels = {
            "Off",
            "JPN Modern",
            "US CRT",
            "JPN CRT",
        },
        .tint = 0x452F7A,
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "fxCA",
        .binding = &shader_injection.fx_chromatic_aberration,
        .default_value = 50.f,
        .label = "Chromatic Aberration",
        .section = "Effects",
        .tint = 0x4D7180,
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "fxVignette",
        .binding = &shader_injection.fx_vignette,
        .default_value = 50.f,
        .label = "Vignette",
        .section = "Effects",
        .tint = 0x4D7180,
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "fxVignetteBlur",
        .binding = &shader_injection.fx_vignette_blur,
        .default_value = 100.f,
        .label = "Vignette Blur",
        .section = "Effects",
        .tooltip = "Controls the game's peripheral blur independently from vignette darkening.",
        .tint = 0x4D7180,
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "fxFilmGrain",
        .binding = &shader_injection.fx_film_grain,
        .default_value = 50.f,
        .label = "Film Grain",
        .section = "Effects",
        .tint = 0x4D7180,
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "fxFilmGrainType",
        .binding = &shader_injection.fx_film_grain_type,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 0.f,
        .label = "Film Grain Type",
        .section = "Effects",
        .labels = {"Vanilla", "Perceptual"},
        .tint = 0x4D7180,
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Neutral",
        .section = "Color Grading Templates",
        .tint = 0xDB9D47,
        .on_change = []() {
          for (auto* setting : settings) {
            if (!setting->key.empty() && setting->section == "Color Grading") {
              renodx::utils::settings::UpdateSetting(setting->key, setting->default_value);
            }
          }
        },
    },
    intermediate_encoding_setting = new renodx::utils::settings::Setting{
        .key = "IntermediateDecoding",
        .binding = &shader_injection.intermediate_encoding,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Intermediate Encoding",
        .section = "Display Output",
        .labels = {"Auto", "None", "SRGB", "2.2", "2.4"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) {
            if (value == 0) return shader_injection.gamma_correction + 1.f;
            return value - 1.f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    swap_chain_decoding_setting = new renodx::utils::settings::Setting{
        .key = "SwapChainDecoding",
        .binding = &shader_injection.swap_chain_decoding,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Swapchain Decoding",
        .section = "Display Output",
        .labels = {"Auto", "None", "SRGB", "2.2", "2.4"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) {
            if (value == 0) return shader_injection.intermediate_encoding;
            return value - 1.f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainGammaCorrection",
        .binding = &shader_injection.swap_chain_gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Gamma Correction",
        .section = "Display Output",
        .labels = {"None", "2.2", "2.4"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainClampColorSpace",
        .binding = &shader_injection.swap_chain_clamp_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 2.f,
        .label = "Clamp Color Space",
        .section = "Display Output",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
};

void OnPresetOff() {
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", 0.f},
      {"ToneMapPeakNits", 203.f},
      {"ToneMapGameNits", 203.f},
      {"GammaCorrection", 0.f},
      {"ToneMapScaling", 0.f},
      {"ToneMapWorkingColorSpace", 0.f},
      {"ToneMapHueProcessor", 0.f},
      {"ToneMapHueCorrection", 100.f},
      {"ToneMapHueShift", 0.f},
      {"ToneMapClampColorSpace", 0.f},
      {"ToneMapClampPeak", 0.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeConeResponse", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"ColorGradeHighlightSaturation", 50.f},
      {"ColorGradeBlowout", 0.f},
      {"ColorGradeFlare", 0.f},
      {"ColorGradeClip", 100.f},
      {"SwapChainCustomColorSpace", 0.f},
      {"fxCA", 50.f},
      {"fxVignette", 50.f},
      {"fxVignetteBlur", 100.f},
      {"fxFilmGrain", 50.f},
      {"fxFilmGrainType", 0.f},
      {"IntermediateDecoding", 0.f},
      {"SwapChainDecoding", 0.f},
      {"SwapChainGammaCorrection", 0.f},
      {"SwapChainClampColorSpace", 2.f},
  });
}

void OnPresent(reshade::api::command_queue* queue,
               reshade::api::swapchain* swapchain,
               const reshade::api::rect* source_rect,
               const reshade::api::rect* dest_rect,
               uint32_t dirty_rect_count,
               const reshade::api::rect* dirty_rects) {
  shader_injection.intermediate_encoding = intermediate_encoding_setting->parse(intermediate_encoding_setting->GetValue());
  shader_injection.swap_chain_decoding = swap_chain_decoding_setting->parse(swap_chain_decoding_setting->GetValue());
  auto* device = queue->get_device();
  if (device->get_api() == reshade::api::device_api::opengl) {
    shader_injection.custom_flip_uv_y = 1.f;
  }
}

// Custom/Mirror Transparent Test (mirrors, glass, water) blends One/DstAlpha so the opaque scene shows
// through its reflection. UNORM targets held destination alpha at 1, but float targets let every opaque
// ForwardAdd light add 1, which multiplies the scene behind the surface. All forward variants of that shader
// output alpha 1, so drawing the same geometry first with an alpha-only MIN blend restores the UNORM bound.
// Maps the game's One/DstAlpha blend state to that MIN blend state, created on the same device.
renodx::utils::data::ParallelFlatHashMap<uint64_t, reshade::api::pipeline, std::shared_mutex>
    alpha_clamp_by_dest_alpha_blend;

void OnInitPipeline(
    reshade::api::device* device,
    reshade::api::pipeline_layout layout,
    uint32_t subobject_count,
    const reshade::api::pipeline_subobject* subobjects,
    reshade::api::pipeline pipeline) {
  const auto pipeline_subobjects = std::span(subobjects, subobject_count);
  const auto blend_subobject = std::ranges::find_if(pipeline_subobjects, [](const auto& subobject) {
    return subobject.type == reshade::api::pipeline_subobject_type::blend_state;
  });
  if (blend_subobject == pipeline_subobjects.end()) return;
  const auto& blend = *static_cast<const reshade::api::blend_desc*>(blend_subobject->data);
  if (!blend.blend_enable[0]
      || blend.source_color_blend_factor[0] != reshade::api::blend_factor::one
      || blend.dest_color_blend_factor[0] != reshade::api::blend_factor::dest_alpha
      || blend.color_blend_op[0] != reshade::api::blend_op::add
      || (blend.render_target_write_mask[0] & 0x8) == 0) {
    return;
  }
  // D3D11 returns cached state objects, which re-run init_pipeline for the same handle.
  if (alpha_clamp_by_dest_alpha_blend.contains(pipeline.handle)) return;

  reshade::api::blend_desc alpha_clamp_desc = {
      .blend_enable = {true},
      .alpha_blend_op = {reshade::api::blend_op::min},
      .render_target_write_mask = {0x8},
  };
  reshade::api::pipeline_subobject alpha_clamp_subobject = {
      .type = reshade::api::pipeline_subobject_type::blend_state,
      .count = 1,
      .data = &alpha_clamp_desc,
  };
  reshade::api::pipeline alpha_clamp = {0u};
  if (!device->create_pipeline(layout, 1, &alpha_clamp_subobject, &alpha_clamp)) return;
  if (!alpha_clamp_by_dest_alpha_blend.emplace(pipeline.handle, alpha_clamp).second) {
    device->destroy_pipeline(alpha_clamp);
    return;
  }
  std::stringstream s;
  s << "Clamping destination alpha before One/DstAlpha blend " << PRINT_PTR(pipeline.handle);
  reshade::log::message(reshade::log::level::info, s.str().c_str());
}

void OnDestroyPipeline(reshade::api::device* device, reshade::api::pipeline pipeline) {
  reshade::api::pipeline alpha_clamp = {0u};
  alpha_clamp_by_dest_alpha_blend.erase_if(pipeline.handle, [&](const auto& entry) {
    const auto& [dest_alpha_blend, mapped_alpha_clamp] = entry;
    alpha_clamp = mapped_alpha_clamp;
    return true;
  });
  if (alpha_clamp.handle != 0u) {
    device->destroy_pipeline(alpha_clamp);
  }
}

bool OnDrawIndexed(
    reshade::api::command_list* cmd_list,
    uint32_t index_count,
    uint32_t instance_count,
    uint32_t first_index,
    int32_t vertex_offset,
    uint32_t first_instance) {
  const auto bound_blend = renodx::utils::state::GetBoundShaderPipeline(
      cmd_list,
      reshade::api::pipeline_stage::output_merger);
  reshade::api::pipeline alpha_clamp = {0u};
  alpha_clamp_by_dest_alpha_blend.if_contains(bound_blend.handle, [&](const auto& entry) {
    const auto& [dest_alpha_blend, mapped_alpha_clamp] = entry;
    alpha_clamp = mapped_alpha_clamp;
  });
  if (alpha_clamp.handle == 0u) return false;

  cmd_list->bind_pipeline(reshade::api::pipeline_stage::output_merger, alpha_clamp);
  cmd_list->draw_indexed(index_count, instance_count, first_index, vertex_offset, first_instance);
  cmd_list->bind_pipeline(reshade::api::pipeline_stage::output_merger, bound_blend);
  return false;
}

bool initialized = false;

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX SIGNALIS";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for SIGNALIS";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      if (!initialized) {
        renodx::mods::shader::force_pipeline_cloning = true;
        renodx::mods::shader::expected_constant_buffer_space = 50;
        renodx::mods::shader::expected_constant_buffer_index = 13;
        renodx::mods::shader::allow_multiple_push_constants = true;

        renodx::mods::swapchain::expected_constant_buffer_index = 13;
        renodx::mods::swapchain::expected_constant_buffer_space = 50;
        renodx::mods::swapchain::use_resource_cloning = true;
        renodx::mods::swapchain::swap_chain_proxy_shaders = {
            {
                reshade::api::device_api::d3d11,
                {
                    .vertex_shader = __swap_chain_proxy_vertex_shader_dx11,
                    .pixel_shader = __swap_chain_proxy_pixel_shader_dx11,
                },
            },
            {
                reshade::api::device_api::d3d12,
                {
                    .vertex_shader = __swap_chain_proxy_vertex_shader_dx12,
                    .pixel_shader = __swap_chain_proxy_pixel_shader_dx12,
                },
            },
        };

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainForceBorderless",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Force Borderless",
              .section = "Display Output",
              .tooltip = "Forces fullscreen to be borderless for proper HDR",
              .labels = {
                  "Disabled",
                  "Enabled",
              },
              .on_change_value = [](float previous, float current) { renodx::mods::swapchain::force_borderless = (current == 1.f); },
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          renodx::mods::swapchain::force_borderless = (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainPreventFullscreen",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Prevent Fullscreen",
              .section = "Display Output",
              .tooltip = "Prevent exclusive fullscreen for proper HDR",
              .labels = {
                  "Disabled",
                  "Enabled",
              },
              .on_change_value = [](float previous, float current) { renodx::mods::swapchain::prevent_full_screen = (current == 1.f); },
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          renodx::mods::swapchain::prevent_full_screen = (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }

        {
          swap_chain_encoding_setting = new renodx::utils::settings::Setting{
              .key = "PresentationOutput",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Presentation Output",
              .section = "Display Output",
              .tooltip = "Restart the game to apply this presentation encoding. HDR10 is the default; scRGB uses a float swapchain.",
              .labels = {"HDR10", "scRGB"},
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          swap_chain_encoding_setting->ReadFromConfig(renodx::utils::settings::global_name);
          active_swap_chain_encoding = swap_chain_encoding_setting->GetValue() + 4.f;
          shader_injection.swap_chain_encoding = active_swap_chain_encoding;
          const bool is_hdr10 = active_swap_chain_encoding == 4.f;
          renodx::mods::swapchain::SetUseHDR10(is_hdr10);
          renodx::mods::swapchain::use_resize_buffer = false;
          shader_injection.swap_chain_encoding_color_space = (is_hdr10 ? 1.f : 0.f);
          settings.push_back(swap_chain_encoding_setting);
          settings.push_back(new renodx::utils::settings::Setting{
              .value_type = renodx::utils::settings::SettingValueType::TEXT,
              .label = "Restart the game to apply the encoding change.",
              .section = "Display Output",
              .is_visible = []() { return swap_chain_encoding_setting->GetValue() + 4.f != active_swap_chain_encoding; },
          });
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainDeviceProxy",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Use Display Proxy",
              .section = "Display Proxy",
              .labels = {"Off", "On"},
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          bool use_device_proxy = setting->GetValue() == 1.f;
          renodx::mods::swapchain::use_device_proxy = use_device_proxy;
          renodx::mods::swapchain::set_color_space = !use_device_proxy;
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainDeviceProxyBaseWaitIdle",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Base Wait Idle",
              .section = "Display Proxy",
              .labels = {"Off", "On"},
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          renodx::mods::swapchain::device_proxy_wait_idle_source = (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainDeviceProxyProxyWaitIdle",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Proxy Wait Idle",
              .section = "Display Proxy",
              .labels = {"Off", "On"},
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          renodx::mods::swapchain::device_proxy_wait_idle_destination = (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }

        // Captures show 8-bit CRT targets and 16-bit UNORM MainScreen/bloom
        // targets. Both clip before the final blit regardless of bit depth.
        // Upgrade the whole render-target chain; the default view map changes
        // UNORM views to float. The swapchain uses its own output proxy.
        for (const auto format : {reshade::api::format::r8g8b8a8_typeless,
                                  reshade::api::format::r16g16b16a16_typeless}) {
          renodx::mods::swapchain::resource_upgrade_infos.push_back({
              .old_format = format,
              .new_format = reshade::api::format::r16g16b16a16_float,
              .ignore_size = true,
              .usage_include = reshade::api::resource_usage::render_target,
          });
        }

        initialized = true;
        reshade::register_event<reshade::addon_event::present>(OnPresent);
        reshade::register_event<reshade::addon_event::init_pipeline>(OnInitPipeline);
        reshade::register_event<reshade::addon_event::destroy_pipeline>(OnDestroyPipeline);
        reshade::register_event<reshade::addon_event::draw_indexed>(OnDrawIndexed);
      }

      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
      reshade::unregister_event<reshade::addon_event::init_pipeline>(OnInitPipeline);
      reshade::unregister_event<reshade::addon_event::destroy_pipeline>(OnDestroyPipeline);
      reshade::unregister_event<reshade::addon_event::draw_indexed>(OnDrawIndexed);
      alpha_clamp_by_dest_alpha_blend.clear();
      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::mods::swapchain::Use(fdw_reason, &shader_injection);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);
  renodx::utils::random::Use(fdw_reason, {&shader_injection.random});

  return TRUE;
}

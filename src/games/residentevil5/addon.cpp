/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */
#include <d3d9.h>
#include <Windows.h>
#include <include/reshade_api_resource.hpp>

#include <algorithm>
#include <cstdint>
#define ImTextureID ImU64

#define DEBUG_LEVEL_0
#define RENODX_MODS_SWAPCHAIN_VERSION 2
#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../utils/bitwise.hpp"
#include "../../utils/command_action.hpp"
#include "../../utils/resource.hpp"
#include "../../utils/settings.hpp"
#include "./hdr_copy.hpp"
#include "./scene_hud.hpp"
#include "./shared.h"

#ifndef RENODX_PSYCHOV30_SLIDER_LAYOUT_VERSION
#error "RESIDENTEVIL5: shared.h is outdated."
#endif

static_assert(
    sizeof(ShaderInjectData) == 40 * sizeof(float),
    "RE5 ShaderInjectData must remain exactly 40 floats / 160 bytes (c200-c209).");

namespace {

constexpr float TONE_MAP_TYPE_VANILLA = 0.f;
constexpr float TONE_MAP_TYPE_RENODRT = 3.f;
constexpr float TONE_MAP_TYPE_PSYCHOV30 = 24.f;
constexpr float SWAP_CHAIN_ENCODING_SCRGB = 5.f;

renodx::mods::shader::CustomShaders custom_shaders = {
    __ALL_CUSTOM_SHADERS,
};
ShaderInjectData shader_injection = {};
re5_scene_hud::FinalOutputBinding final_output_binding = {
    .scene_hud_split = &shader_injection.scene_hud_split,
    .final_output_mode = &shader_injection.final_output_mode,
};

float current_settings_mode = 0.f;
float force_windowed_borderless = 0.f;
bool initialized = false;

bool IsAdvancedMode() {
  return current_settings_mode >= 2.f;
}

bool IsIntermediateMode() {
  return current_settings_mode >= 1.f;
}

bool IsRenoDRTEnabled() {
  return shader_injection.tone_map_type == TONE_MAP_TYPE_RENODRT;
}

bool IsPsychoV30Enabled() {
  return shader_injection.tone_map_type == TONE_MAP_TYPE_PSYCHOV30;
}

bool IsCustomToneMapperEnabled() {
  return shader_injection.tone_map_type != TONE_MAP_TYPE_VANILLA;
}

bool SelectHdrCopyTarget(
    reshade::api::device* device,
    reshade::api::resource source,
    reshade::api::resource dest) {
  if (device->get_api() != reshade::api::device_api::d3d9
      || source.handle == 0u || dest.handle == 0u || source.handle == dest.handle) {
    return false;
  }
  bool direct_hdr_target = false;
  renodx::utils::resource::GetResourceInfo(dest, [&](const auto& info) {
    const bool supported_type = (info.desc.type == reshade::api::resource_type::texture_2d
                                 || info.desc.type == reshade::api::resource_type::surface);
    direct_hdr_target = !info.destroyed && !info.is_clone && !info.is_swap_chain
                        && supported_type
                        && info.desc.texture.format == reshade::api::format::r16g16b16a16_float
                        && info.desc.texture.levels == 1u && info.desc.texture.samples == 1u
                        && renodx::utils::bitwise::HasFlag(
                            info.desc.usage, reshade::api::resource_usage::render_target);
  });
  return direct_hdr_target;
}

bool OnCopyPostProcessResource(
    reshade::api::command_list* cmd,
    reshade::api::resource source,
    reshade::api::resource dest) {
  if (!SelectHdrCopyTarget(cmd->get_device(), source, dest)) return false;
  return re5_hdr_copy::CopyColorRegion(
      reinterpret_cast<IDirect3DDevice9*>(cmd->get_device()->get_native()),
      source, 0u, nullptr, dest, 0u, nullptr, reshade::api::filter_mode::min_mag_mip_point);
}

bool OnCopyPostProcessTexture(
    reshade::api::command_list* cmd,
    reshade::api::resource source,
    uint32_t source_subresource,
    const reshade::api::subresource_box* source_box,
    reshade::api::resource dest,
    uint32_t dest_subresource,
    const reshade::api::subresource_box* dest_box,
    reshade::api::filter_mode filter) {
  if (!SelectHdrCopyTarget(cmd->get_device(), source, dest)) return false;
  return re5_hdr_copy::CopyColorRegion(
      reinterpret_cast<IDirect3DDevice9*>(cmd->get_device()->get_native()),
      source, source_subresource, source_box, dest, dest_subresource, dest_box, filter);
}

bool OnCreatePostProcessResource(
    reshade::api::device* device,
    reshade::api::resource_desc& desc,
    reshade::api::subresource_data* initial_data,
    reshade::api::resource_usage) {
  if (device->get_api() != reshade::api::device_api::d3d9
      || desc.heap != reshade::api::memory_heap::gpu_only
      || desc.texture.depth_or_layers != 1u
      || desc.texture.levels != 1u
      || desc.texture.samples != 1u
      || initial_data != nullptr
      || renodx::utils::bitwise::HasFlag(desc.flags, reshade::api::resource_flags::shared)) {
    return false;
  }

  // Keep the 256x1 Hermite LUT and <=64x64 fixed-point auto-exposure reduction
  // targets in native 8-bit UNORM so LUT quantization and metering stay exact.
  if (desc.texture.height <= 1u || (desc.texture.width <= 64u && desc.texture.height <= 64u)) {
    return false;
  }

  reshade::api::resource_usage required_usage = reshade::api::resource_usage::render_target;
  if (desc.type == reshade::api::resource_type::texture_2d) {
    required_usage = reshade::api::resource_usage::render_target | reshade::api::resource_usage::shader_resource;
  } else if (desc.type == reshade::api::resource_type::surface) {
    if (renodx::utils::bitwise::HasFlag(desc.usage, reshade::api::resource_usage::depth_stencil)) {
      return false;
    }
  } else {
    return false;
  }

  if (!renodx::utils::bitwise::HasFlag(desc.usage, required_usage)) return false;

  switch (desc.texture.format) {
    case reshade::api::format::b8g8r8a8_unorm:
    case reshade::api::format::r8g8b8a8_unorm:
    case reshade::api::format::r10g10b10a2_unorm:
    case reshade::api::format::b10g10r10a2_unorm:
      break;
    default:
      return false;
  }

  constexpr auto hdr_format = reshade::api::format::r16g16b16a16_float;
  if (!device->check_format_support(hdr_format, required_usage)) return false;
  desc.texture.format = hdr_format;
  return true;
}

void ApplySwapChainEncoding(float encoding) {
  renodx::mods::swapchain::SetUseHDR10(false);
  renodx::mods::swapchain::use_resize_buffer = encoding < 4.f;
  shader_injection.swap_chain_encoding_color_space = 0.f;
}

renodx::utils::settings::Settings settings = {
    new renodx::utils::settings::Setting{
        .key = "SettingsMode",
        .binding = &current_settings_mode,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .can_reset = false,
        .label = "Settings Mode",
        .section = "Options",
        .labels = {"Simple", "Intermediate", "Advanced"},
        .is_global = true,
    },

    // ------------------------------------------------------------
    // Output
    // ------------------------------------------------------------

    new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = 1000.f,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Output",
        .tooltip = "Sets peak white in nits and limits Game Brightness when it is higher.",
        .min = 48.f,
        .max = 4000.f,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGameNits",
        .binding = &shader_injection.diffuse_white_nits,
        .default_value = 203.f,
        .label = "Game Brightness",
        .section = "Output",
        .tooltip = "Sets the value of 100% scene white in nits.",
        .min = 48.f,
        .max = 500.f,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &shader_injection.graphics_white_nits,
        .default_value = RE5_MAX_UI_NITS,
        .label = "UI Brightness",
        .section = "Output",
        .tooltip = "Sets the HDR UI and HUD brightness ceiling in nits.",
        .min = 48.f,
        .max = RE5_MAX_UI_NITS,
        .parse = [](float value) { return std::min(value, RE5_MAX_UI_NITS); },
    },
    new renodx::utils::settings::Setting{
        .key = "GammaCorrection",
        .binding = &shader_injection.gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "SDR EOTF Emulation",
        .section = "Output",
        .tooltip = "Emulates a display EOTF before RenoDX output encoding.",
        .labels = {"Off", "2.2", "BT.1886"},
        .on_change_value = [](float, float current) {
          shader_injection.intermediate_encoding = current + 1.f;
          shader_injection.swap_chain_decoding = current + 1.f;
        },
        .is_visible = []() { return IsIntermediateMode(); },
    },

    // ------------------------------------------------------------
    // Grading
    // ------------------------------------------------------------

    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .can_reset = true,
        .label = "Tone Mapper",
        .section = "Grading",
        .tooltip = "Vanilla uses the game's SDR curve. RenoDRT and PsychoV30 are the HDR tone mappers.",
        .labels = {"Vanilla", "RenoDRT", "PsychoV30"},
        .parse = [](float value) {
          if (value == 1.f) return TONE_MAP_TYPE_RENODRT;
          if (value == 2.f) return TONE_MAP_TYPE_PSYCHOV30;
          return TONE_MAP_TYPE_VANILLA;
        },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &shader_injection.tone_map_exposure,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Grading",
        .max = 2.f,
        .format = "%.2f",
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return IsIntermediateMode(); },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Grading",
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return IsIntermediateMode(); },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Grading",
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return IsIntermediateMode(); },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Grading",
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Grading",
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &shader_injection.tone_map_highlight_saturation,
        .default_value = 50.f,
        .label = "Highlight Saturation",
        .section = "Grading",
        .tooltip = "Adds or removes highlight color in RenoDRT.",
        .max = 100.f,
        .is_enabled = []() { return IsRenoDRTEnabled(); },
        .is_visible = []() { return IsIntermediateMode(); },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowout",
        .binding = &shader_injection.tone_map_blowout,
        .default_value = 0.f,
        .label = "Blowout",
        .section = "Grading",
        .tooltip = "Controls highlight desaturation due to overexposure.",
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Grading",
        .tooltip = "RenoDRT flare/glare compensation.",
        .max = 100.f,
        .is_enabled = []() { return IsRenoDRTEnabled(); },
        .is_visible = []() { return IsIntermediateMode(); },
        .parse = [](float value) { return value * 0.02f; },
    },

    // ------------------------------------------------------------
    // PsychoV30 / V35 controls (matching RE6 saved setting keys)
    // ------------------------------------------------------------

    new renodx::utils::settings::Setting{
        .key = "PsychoV24Compression",
        .binding = &shader_injection.psychov30_compression,
        .default_value = 0.f,
        .label = "PsychoV30 Compression",
        .section = "Grading",
        .tooltip = "PsychoV30 shoulder/curve shape. 0 = auto. 50 = 1.00. 100 = 2.00. 200 = 4.00.",
        .min = 0.f,
        .max = 200.f,
        .format = "%.2f",
        .is_enabled = []() { return IsPsychoV30Enabled(); },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV24ConeResponse",
        .binding = &shader_injection.psychov30_cone_response,
        .default_value = 50.f,
        .label = "PsychoV30 Cone Response",
        .section = "Grading",
        .tooltip = "Scales PsychoV30 cone response. 50 = 1.00 neutral. Higher values increase contrast/purity.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.2f",
        .is_enabled = []() { return IsPsychoV30Enabled(); },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV24GamutCompression",
        .binding = &shader_injection.psychov30_gamut_compression,
        .default_value = 100.f,
        .label = "PsychoV30 Gamut Compression",
        .section = "Grading",
        .tooltip = "PsychoV30 gamut compression strength.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.2f",
        .is_enabled = []() { return IsPsychoV30Enabled(); },
        .is_visible = []() { return IsAdvancedMode(); },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV24GamutMode",
        .binding = &shader_injection.psychov30_gamut_mode,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "PsychoV30 Gamut Mode",
        .section = "Grading",
        .labels = {"BT.709", "BT.2020"},
        .is_enabled = []() { return IsPsychoV30Enabled(); },
        .is_visible = []() { return IsAdvancedMode(); },
    },

    new renodx::utils::settings::Setting{
        .key = "ColorGradeScene",
        .binding = &shader_injection.color_grade_strength,
        .default_value = 100.f,
        .label = "Scene Grading",
        .section = "Grading",
        .tooltip = "Strength of the game's original scene color matrix and LUT in HDR.",
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "MidtoneSeparation",
        .binding = &shader_injection.midtone_separation,
        .default_value = 50.f,
        .label = "Midtone Separation",
        .section = "Grading",
        .tooltip = "Adjusts contrast around 18% gray. 50 preserves the game's authored contrast. Requires scene grading.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled() && shader_injection.color_grade_strength > 0.f; },
        .parse = [](float value) { return 1.f + value * 0.005f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapScaling",
        .binding = &shader_injection.tone_map_per_channel,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Scaling",
        .section = "Grading",
        .tooltip = "Luminance scales colors consistently while per-channel saturates and blows out sooner.",
        .labels = {"Luminance", "Per Channel"},
        .is_enabled = []() { return IsRenoDRTEnabled(); },
        .is_visible = []() { return IsAdvancedMode(); },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapWorkingColorSpace",
        .binding = &shader_injection.tone_map_working_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Working Color Space",
        .section = "Grading",
        .labels = {"BT709", "BT2020", "AP1"},
        .is_enabled = []() { return IsRenoDRTEnabled(); },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueProcessor",
        .binding = &shader_injection.tone_map_hue_processor,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Hue Processor",
        .section = "Grading",
        .tooltip = "Selects RenoDRT hue processor.",
        .labels = {"OKLab", "ICtCp", "darkTable UCS"},
        .is_enabled = []() { return IsRenoDRTEnabled(); },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueCorrection",
        .binding = &shader_injection.tone_map_hue_correction,
        .default_value = 100.f,
        .label = "Hue Correction",
        .section = "Grading",
        .tooltip = "Hue retention strength.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueShift",
        .binding = &shader_injection.tone_map_hue_shift,
        .default_value = 0.f,
        .label = "Hue Shift",
        .section = "Grading",
        .tooltip = "Hue-shift emulation strength.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return IsRenoDRTEnabled(); },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapClampColorSpace",
        .binding = &shader_injection.tone_map_clamp_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Clamp Color Space",
        .section = "Grading",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return IsRenoDRTEnabled(); },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapClampPeak",
        .binding = &shader_injection.tone_map_clamp_peak,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Clamp Peak",
        .section = "Grading",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return IsRenoDRTEnabled(); },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return false; },
    },

    // ------------------------------------------------------------
    // Display Output
    // ------------------------------------------------------------

    new renodx::utils::settings::Setting{
        .key = "SwapChainCustomColorSpace",
        .binding = &shader_injection.swap_chain_custom_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Custom Color Space",
        .section = "Display Output",
        .tooltip = "Selects output color space."
                   "\nUS Modern for BT.709 D65."
                   "\nJPN Modern for BT.709 D93."
                   "\nUS CRT for BT.601 NTSC-U."
                   "\nJPN CRT for BT.601 ARIB-TR-B9 D93 NTSC-J.",
        .labels = {
            "US Modern",
            "JPN Modern",
            "US CRT",
            "JPN CRT",
        },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "IntermediateDecoding",
        .binding = &shader_injection.intermediate_encoding,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Intermediate Encoding",
        .section = "Display Output",
        .labels = {"Auto", "None", "SRGB", "2.2", "2.4"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) {
          if (value == 0.f) return shader_injection.gamma_correction + 1.f;
          return value - 1.f;
        },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainDecoding",
        .binding = &shader_injection.swap_chain_decoding,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Swapchain Decoding",
        .section = "Display Output",
        .labels = {"Auto", "None", "SRGB", "2.2", "2.4"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) {
          if (value == 0.f) return shader_injection.intermediate_encoding;
          return value - 1.f;
        },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainGammaCorrection",
        .binding = &shader_injection.swap_chain_gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Gamma Correction",
        .section = "Display Output",
        .labels = {"None", "2.2", "2.4"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainClampColorSpace",
        .binding = &shader_injection.swap_chain_clamp_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 2.f,
        .label = "Clamp Color Space",
        .section = "Display Output",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return false; },
    },

    // ------------------------------------------------------------
    // Options
    // ------------------------------------------------------------

    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Reset All",
        .section = "Options",
        .group = "button-line-1",
        .on_change = []() {
          for (auto* setting : settings) {
            if (setting->key.empty()) continue;
            if (!setting->can_reset) continue;
            if (setting->is_global) continue;
            renodx::utils::settings::UpdateSetting(setting->key, setting->default_value);
          }
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "HDR Look",
        .section = "Options",
        .group = "button-line-1",
        .on_change = []() {
          renodx::utils::settings::ResetSettings();
          renodx::utils::settings::UpdateSettings({
              {"ToneMapType", 1.f},
              {"ToneMapGameNits", 203.f},
              {"ColorGradeHighlights", 55.f},
              {"ColorGradeShadows", 50.f},
              {"ColorGradeContrast", 55.f},
              {"ColorGradeSaturation", 50.f},
              {"ColorGradeBlowout", 0.f},
          });
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "PsychoV30",
        .section = "Options",
        .group = "button-line-1",
        .on_change = []() {
          renodx::utils::settings::ResetSettings();
          renodx::utils::settings::UpdateSettings({
              {"ToneMapType", 2.f},
              {"PsychoV24Compression", 200.f},
              {"PsychoV24ConeResponse", 60.f},
              {"PsychoV24GamutCompression", 100.f},
              {"PsychoV24GamutMode", 1.f},
              {"ColorGradeHighlights", 50.f},
              {"ColorGradeShadows", 50.f},
              {"ColorGradeContrast", 50.f},
              {"ColorGradeSaturation", 50.f},
              {"ColorGradeBlowout", 0.f},
          });
        },
    },
};

void OnPresetOff() {
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", 0.f},
      {"ToneMapPeakNits", 203.f},
      {"ToneMapGameNits", 203.f},
      {"ToneMapUINits", RE5_MAX_UI_NITS},
      {"GammaCorrection", 0.f},
      {"IntermediateDecoding", 0.f},
      {"SwapChainDecoding", 0.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"ColorGradeHighlightSaturation", 50.f},
      {"ColorGradeBlowout", 0.f},
      {"ColorGradeFlare", 0.f},
      {"PsychoV24Compression", 200.f},
      {"PsychoV24ConeResponse", 50.f},
      {"PsychoV24GamutCompression", 100.f},
      {"PsychoV24GamutMode", 1.f},
      {"ColorGradeScene", 100.f},
      {"MidtoneSeparation", 50.f},
  });
}

void OnPresent(
    reshade::api::command_queue* queue,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect*,
    const reshade::api::rect*,
    uint32_t,
    const reshade::api::rect*) {
  auto* device = queue->get_device();
  if (device->get_api() == reshade::api::device_api::opengl) {
    shader_injection.custom_flip_uv_y = 1.f;
  }

  if (force_windowed_borderless < 0.5f || swapchain == nullptr) return;
  auto* hwnd = reinterpret_cast<HWND>(swapchain->get_hwnd());
  if (hwnd == nullptr || !IsWindow(hwnd)) return;

  HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
  MONITORINFO monitor_info = {};
  monitor_info.cbSize = sizeof(monitor_info);
  if (!GetMonitorInfoW(monitor, &monitor_info)) return;

  const RECT& monitor_rect = monitor_info.rcMonitor;
  const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
  const LONG_PTR ex_style = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);

  LONG_PTR borderless_style = style;
  borderless_style &= ~(WS_CAPTION | WS_THICKFRAME | WS_BORDER | WS_DLGFRAME | WS_SYSMENU
                        | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
  borderless_style |= WS_POPUP | WS_VISIBLE;

  LONG_PTR borderless_ex_style = ex_style;
  borderless_ex_style &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE | WS_EX_WINDOWEDGE);

  if (borderless_style != style) {
    SetWindowLongPtrW(hwnd, GWL_STYLE, borderless_style);
  }
  if (borderless_ex_style != ex_style) {
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, borderless_ex_style);
  }

  RECT window_rect = {};
  GetWindowRect(hwnd, &window_rect);
  const int target_x = monitor_rect.left;
  const int target_y = monitor_rect.top;
  const int target_width = monitor_rect.right - monitor_rect.left;
  const int target_height = monitor_rect.bottom - monitor_rect.top;

  const bool needs_resize = window_rect.left != target_x
                            || window_rect.top != target_y
                            || (window_rect.right - window_rect.left) != target_width
                            || (window_rect.bottom - window_rect.top) != target_height;
  if (needs_resize || borderless_style != style || borderless_ex_style != ex_style) {
    SetWindowPos(
        hwnd,
        HWND_TOP,
        target_x,
        target_y,
        target_width,
        target_height,
        SWP_NOOWNERZORDER | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
  }
}

void OnSceneGradeDrawn(reshade::api::command_list* cmd) {
  if (IsCustomToneMapperEnabled()
      && shader_injection.peak_white_nits > 0.f
      && shader_injection.diffuse_white_nits > 0.f) {
    re5_scene_hud::CaptureScene(cmd);
  }
}

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for Resident Evil 5";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      if (!initialized) {
        renodx::mods::shader::force_pipeline_cloning = true;
        renodx::mods::shader::expected_constant_buffer_space = 50;
        renodx::mods::shader::expected_constant_buffer_index = 13;
        renodx::mods::shader::allow_multiple_push_constants = true;
        renodx::mods::shader::constant_buffer_offset = 200 * 4;

        renodx::mods::swapchain::expected_constant_buffer_index = 13;
        renodx::mods::swapchain::expected_constant_buffer_space = 50;
        renodx::mods::swapchain::set_color_space = false;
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

        reshade::register_event<reshade::addon_event::present>(OnPresent);
        reshade::register_event<reshade::addon_event::create_resource>(OnCreatePostProcessResource);

        // Register scene/HUD copy observers before OnCopyPostProcess* because
        // OnCopyPostProcess* returns true when executing FP16 copies.
        reshade::register_event<reshade::addon_event::init_device>(re5_scene_hud::OnInitDevice);
        reshade::register_event<reshade::addon_event::destroy_device>(re5_scene_hud::OnDestroyDevice);
        reshade::register_event<reshade::addon_event::destroy_command_list>(re5_scene_hud::OnResetCommandList);
        reshade::register_event<reshade::addon_event::present>(re5_scene_hud::OnPresent);
        reshade::register_event<reshade::addon_event::copy_resource>(re5_scene_hud::OnCopyResource);
        reshade::register_event<reshade::addon_event::copy_texture_region>(re5_scene_hud::OnCopyTexture);
        reshade::register_event<reshade::addon_event::clear_render_target_view>(re5_scene_hud::OnClearTarget);

        reshade::register_event<reshade::addon_event::copy_resource>(OnCopyPostProcessResource);
        reshade::register_event<reshade::addon_event::copy_texture_region>(OnCopyPostProcessTexture);

        renodx::utils::command_action::Register(
            re5_scene_hud::COVERAGE_ACTION,
            {.command_types = renodx::utils::command_action::COMMAND_TYPE_DIRECT_DRAW});

        custom_shaders.at(0x02F0C447u).on_drawn = OnSceneGradeDrawn;
        custom_shaders.at(0x6D8A3AB1u).on_drawn = OnSceneGradeDrawn;

        constexpr uint32_t FINAL_OUTPUT_SHADERS[] = {
            0xE586F2ADu,
            0xF93D7FE8u,
            0xD4FF1A7Bu,
            0x8A483FCDu,
        };
        for (const auto shader_hash : FINAL_OUTPUT_SHADERS) {
          renodx::utils::command_action::Register(
              re5_scene_hud::FINAL_OUTPUT_ACTION,
              {.shader_hash = shader_hash, .command_types = renodx::utils::command_action::COMMAND_TYPE_DIRECT_DRAW},
              &final_output_binding);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainForceBorderless",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 1.f,
              .label = "Force Borderless",
              .section = "Display Output",
              .tooltip = "Forces fullscreen to be borderless for proper HDR",
              .labels = {"Disabled", "Enabled"},
              .on_change_value = [](float, float current) {
                renodx::mods::swapchain::force_borderless = (current == 1.f);
              },
              .is_global = true,
              .is_visible = []() { return false; },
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
              .labels = {"Disabled", "Enabled"},
              .on_change_value = [](float, float current) {
                renodx::mods::swapchain::prevent_full_screen = (current == 1.f);
              },
              .is_global = true,
              .is_visible = []() { return false; },
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          renodx::mods::swapchain::prevent_full_screen = (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainWindowedBorderless",
              .binding = &force_windowed_borderless,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Windowed Borderless",
              .section = "Display Output",
              .tooltip = "Removes the border from a normal windowed game window and stretches it to the monitor.",
              .labels = {"Disabled", "Enabled"},
              .is_global = true,
              .is_visible = []() { return true; },
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          force_windowed_borderless = setting->GetValue();
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainEncoding",
              .binding = &shader_injection.swap_chain_encoding,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = SWAP_CHAIN_ENCODING_SCRGB,
              .label = "Encoding",
              .section = "Display Output",
              .labels = {"None", "SRGB", "2.2", "2.4", "scRGB (Legacy)", "scRGB"},
              .is_enabled = []() { return shader_injection.tone_map_type >= 1.f; },
              // Migrate saved HDR10 output settings to linear scRGB.
              .parse = [](float value) { return (value >= 4.f ? SWAP_CHAIN_ENCODING_SCRGB : value); },
              .on_change_value = [](float, float current) { ApplySwapChainEncoding(current); },
              .is_global = true,
              .is_visible = []() { return false; },
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          ApplySwapChainEncoding(setting->GetValue());
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainDeviceProxy",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 1.f,
              .label = "Use Display Proxy",
              .section = "Display Proxy",
              .labels = {"Off", "On"},
              .is_global = true,
              .is_visible = []() { return false; },
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          const bool use_device_proxy = setting->GetValue() == 1.f;
          if (use_device_proxy) {
            renodx::mods::swapchain::set_color_space = false;
            renodx::mods::swapchain::RequireOutputDevice(
                reshade::api::device_api::d3d9, reshade::api::device_api::d3d12, true);
          } else {
            renodx::mods::swapchain::use_device_proxy = false;
            renodx::mods::swapchain::set_color_space = true;
            shader_injection.custom_flip_uv_y = 0.f;
          }
          settings.push_back(setting);
        }

        initialized = true;
      }
      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
      reshade::unregister_event<reshade::addon_event::create_resource>(OnCreatePostProcessResource);
      reshade::unregister_event<reshade::addon_event::copy_texture_region>(OnCopyPostProcessTexture);
      reshade::unregister_event<reshade::addon_event::copy_resource>(OnCopyPostProcessResource);

      renodx::utils::command_action::Unregister(re5_scene_hud::FINAL_OUTPUT_ACTION);
      renodx::utils::command_action::Unregister(re5_scene_hud::COVERAGE_ACTION);
      reshade::unregister_event<reshade::addon_event::clear_render_target_view>(re5_scene_hud::OnClearTarget);
      reshade::unregister_event<reshade::addon_event::copy_texture_region>(re5_scene_hud::OnCopyTexture);
      reshade::unregister_event<reshade::addon_event::copy_resource>(re5_scene_hud::OnCopyResource);
      reshade::unregister_event<reshade::addon_event::present>(re5_scene_hud::OnPresent);
      reshade::unregister_event<reshade::addon_event::destroy_command_list>(re5_scene_hud::OnResetCommandList);
      reshade::unregister_event<reshade::addon_event::destroy_device>(re5_scene_hud::OnDestroyDevice);
      reshade::unregister_event<reshade::addon_event::init_device>(re5_scene_hud::OnInitDevice);
      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::mods::swapchain::Use(fdw_reason, &shader_injection);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  return TRUE;
}

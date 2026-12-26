/*
 * Copyright (C) 2026 Musa Haji
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <atomic>

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../utils/date.hpp"
#include "../../utils/descriptor.hpp"
#include "../../utils/resource.hpp"
#include "../../utils/settings.hpp"
#include "lut_replay.hpp"
#include "shared.h"
#if DEADSPACE_FORCE_HDR10
#include "../../utils/swapchain.hpp"
#endif
#include "pipeline_layouts.hpp"
#include "resource_upgrades.hpp"

namespace {

ShaderInjectData shader_injection;

constexpr float DEFAULT_GAME_NITS = 152.18202f;

struct AppliedLutSettings {
  float tone_map_type = DEADSPACE_TONE_MAP_TYPE_VANILLA_PLUS;
  float peak_white_nits = 1000.f;
  float override_game_brightness = 0.f;
  float diffuse_white_nits = DEFAULT_GAME_NITS;
  float tone_map_exposure = 1.f;
  float tone_map_highlights = 1.f;
  float tone_map_shadows = 1.f;
  float tone_map_contrast = 1.f;
  float tone_map_saturation = 1.f;
  float tone_map_blowout = 0.f;
  float tone_map_flare = 0.f;
  float color_grade_strength = 1.f;

  bool operator==(const AppliedLutSettings& other) const = default;
};

std::atomic_bool tone_map_lut_invalidated = false;
AppliedLutSettings applied_lut_settings = {};

AppliedLutSettings CaptureLutSettings(const ShaderInjectData& data) {
  return {
      .tone_map_type = data.tone_map_type,
      .peak_white_nits = data.peak_white_nits,
      .override_game_brightness = data.override_game_brightness,
      .diffuse_white_nits = data.diffuse_white_nits,
      .tone_map_exposure = data.tone_map_exposure,
      .tone_map_highlights = data.tone_map_highlights,
      .tone_map_shadows = data.tone_map_shadows,
      .tone_map_contrast = data.tone_map_contrast,
      .tone_map_saturation = data.tone_map_saturation,
      .tone_map_blowout = data.tone_map_blowout,
      .tone_map_flare = data.tone_map_flare,
      .color_grade_strength = data.color_grade_strength,
  };
}

bool ToneMapLutValuesDirty() {
  return CaptureLutSettings(shader_injection) != applied_lut_settings;
}

void RefreshToneMapLutDirtyState() {
  tone_map_lut_invalidated.store(ToneMapLutValuesDirty(), std::memory_order_relaxed);
}

void MarkToneMapLutApplied(const ShaderInjectData& applied_data) {
  applied_lut_settings = CaptureLutSettings(applied_data);
  RefreshToneMapLutDirtyState();
}

void InitializeAppliedValues() {
  applied_lut_settings = CaptureLutSettings(shader_injection);
}

void OnToneMapLutBuilderDrawn(reshade::api::command_list* /*cmd_list*/) {
  MarkToneMapLutApplied(shader_injection);
}

void OnToneMapLutControlledSettingChanged(float /*previous*/, float /*current*/) {
  RefreshToneMapLutDirtyState();
}

void OnPresetChangedInvalidateIfChanged() {
  RefreshToneMapLutDirtyState();
}

renodx::mods::shader::CustomShaders custom_shaders = {
    {0xEC2192B4, {
                     .crc32 = 0xEC2192B4,
                     .code = __0xEC2192B4,
                     .on_drawn = &OnToneMapLutBuilderDrawn,
                 }},
    {0x6F0456CD, {
                     .crc32 = 0x6F0456CD,
                     .code = __0x6F0456CD,
                     .on_drawn = &OnToneMapLutBuilderDrawn,
                 }},
    {0xD97D273F, {
                     .crc32 = 0xD97D273F,
                     .code = __0xD97D273F,
                     .on_drawn = &OnToneMapLutBuilderDrawn,
                 }},
    {0xADB4C074, {
                     .crc32 = 0xADB4C074,
                     .code = __0xADB4C074,
                     .on_drawn = &OnToneMapLutBuilderDrawn,
                 }},
    __ALL_CUSTOM_SHADERS};

bool ShouldInjectShaderCBuffer(
    reshade::api::device* device,
    std::span<const reshade::api::pipeline_layout_param> params) {
  if (device->get_api() != reshade::api::device_api::d3d12) return false;

  const bool allow_injection = deadspace::pipeline_layouts::ShouldInjectPipelineLayout(params, false);

  return allow_injection;
}

#if DEADSPACE_FORCE_HDR10
bool OnCreateSwapchain(reshade::api::device_api device_api, reshade::api::swapchain_desc& desc, void* /*hwnd*/) {
  if (device_api != reshade::api::device_api::d3d12 || desc.back_buffer.texture.format != reshade::api::format::r16g16b16a16_float) {
    return false;
  }

  desc.back_buffer.texture.format = reshade::api::format::r10g10b10a2_unorm;
  return true;
}

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool /*resize*/) {
  if (swapchain->get_device()->get_api() != reshade::api::device_api::d3d12) return;

  const auto back_buffer_desc = swapchain->get_device()->get_resource_desc(swapchain->get_current_back_buffer());
  if (back_buffer_desc.texture.format != reshade::api::format::r10g10b10a2_unorm) return;

  renodx::utils::swapchain::ChangeColorSpace(swapchain, reshade::api::color_space::hdr10_st2084);
}
#endif

renodx::utils::settings::Settings settings = {
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = DEADSPACE_TONE_MAP_TYPE_VANILLA_PLUS,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .labels = {"Vanilla", "RenoDX (Vanilla+)", "RenoDX (PhotopicDRT)"},
        .on_change_value = &OnToneMapLutControlledSettingChanged,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = 1000.f,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the peak white brightness in nits.",
        .min = 100.f,
        .max = 4000.f,
        .is_enabled = []() { return shader_injection.tone_map_type != 0.f; },
        .on_change_value = &OnToneMapLutControlledSettingChanged,
    },
    new renodx::utils::settings::Setting{
        .key = "OverrideGameBrightness",
        .binding = &shader_injection.override_game_brightness,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 0.f,
        .label = "Override Game Brightness",
        .section = "Tone Mapping",
        .labels = {"Off", "On"},
        .is_enabled = []() { return shader_injection.tone_map_type != 0.f; },
        .on_change_value = &OnToneMapLutControlledSettingChanged,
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
        .is_enabled = []() { return shader_injection.override_game_brightness != 0.f && shader_injection.tone_map_type != 0.f; },
        .on_change_value = &OnToneMapLutControlledSettingChanged,
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = "Move the in-game brightness slider back and forth to apply settings.",
        .section = "Tone Mapping",
        .tint = 0xFF0000,
        .is_visible = []() { return tone_map_lut_invalidated.load(std::memory_order_relaxed); },
        .is_sticky = true,
    },
    new renodx::utils::settings::Setting{
        .key = "OverrideUIBrightness",
        .binding = &shader_injection.override_ui_brightness,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 0.f,
        .label = "Override UI Brightness",
        .section = "UI",
        .labels = {"Off", "On"},
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &shader_injection.graphics_white_nits,
        .default_value = 200.f,
        .label = "UI Brightness",
        .section = "UI",
        .tooltip = "Sets the brightness of UI and HUD elements in nits",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = []() { return shader_injection.override_ui_brightness != 0.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "UIEOTFEmulation",
        .binding = &shader_injection.sdr_eotf_emulation_ui,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 1.f,
        .label = "UI SDR EOTF Emulation",
        .section = "UI",
        .tooltip = "Emulates a 2.2 EOTF for the UI",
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
        .is_enabled = []() { return shader_injection.tone_map_type != 0.f; },
        .on_change_value = &OnToneMapLutControlledSettingChanged,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type != 0.f; },
        .parse = [](float value) { return value * 0.02f; },
        .on_change_value = &OnToneMapLutControlledSettingChanged,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type != 0.f; },
        .parse = [](float value) { return value * 0.02f; },
        .on_change_value = &OnToneMapLutControlledSettingChanged,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type != 0.f; },
        .parse = [](float value) { return value * 0.02f; },
        .on_change_value = &OnToneMapLutControlledSettingChanged,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type != 0.f; },
        .parse = [](float value) { return value * 0.02f; },
        .on_change_value = &OnToneMapLutControlledSettingChanged,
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
        .on_change_value = &OnToneMapLutControlledSettingChanged,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Color Grading",
        .tooltip = "Flare/glare compensation.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type != 0.f; },
        .parse = [](float value) { return value * 0.01f; },
        .on_change_value = &OnToneMapLutControlledSettingChanged,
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
        .on_change_value = &OnToneMapLutControlledSettingChanged,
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
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", DEADSPACE_TONE_MAP_TYPE_VANILLA},
      {"ToneMapPeakNits", 10000.f},
      {"OverrideGameBrightness", 0.f},
      {"ToneMapGameNits", DEFAULT_GAME_NITS},
      {"OverrideUIBrightness", 0.f},
      {"ToneMapUINits", 200.f},
      {"UIEOTFEmulation", 0.f},
      {"UIVisibility", 1.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"ColorGradeBlowout", 0.f},
      {"ColorGradeFlare", 0.f},
      {"ColorGradeStrength", 100.f},
      {"FxGrainStrength", 100.f},
      {"FxDitherStrength", 100.f},
  });

  RefreshToneMapLutDirtyState();
}

bool initialized = false;

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for Dead Space (2023)";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      renodx::mods::shader::on_init_pipeline_layout = [](reshade::api::device* device, auto, auto params) {
        if (device->get_api() != reshade::api::device_api::d3d12) return false;  // So overlays don't kill the game
        return ShouldInjectShaderCBuffer(device, params);
      };
      renodx::mods::shader::on_create_pipeline_layout = [](reshade::api::device* device, auto params) {
        if (device->get_api() != reshade::api::device_api::d3d12) return false;  // So overlays don't kill the game
        return ShouldInjectShaderCBuffer(device, params);
      };

      if (!initialized) {
        renodx::mods::shader::allow_multiple_push_constants = true;
        renodx::mods::shader::expected_constant_buffer_index = 13;
        renodx::mods::shader::expected_constant_buffer_space = 0;
        renodx::mods::shader::force_pipeline_cloning = true;
        renodx::utils::settings::on_preset_changed_callbacks.emplace_back(&OnPresetChangedInvalidateIfChanged);

        initialized = true;
      }

#if DEADSPACE_FORCE_HDR10
      reshade::register_event<reshade::addon_event::create_swapchain>(OnCreateSwapchain);
      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
#endif
#if DEADSPACE_ENABLE_RESOURCE_UPGRADES
      deadspace::resource_upgrades::Register();
#else
      renodx::utils::resource::Use(fdw_reason);
#endif
      renodx::utils::descriptor::trace_descriptor_tables = true;

      break;
    case DLL_PROCESS_DETACH:
      deadspace::lut_replay::Unregister();
#if DEADSPACE_FORCE_HDR10
      reshade::unregister_event<reshade::addon_event::create_swapchain>(OnCreateSwapchain);
      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
#endif
#if DEADSPACE_ENABLE_RESOURCE_UPGRADES
      deadspace::resource_upgrades::Unregister();
#else
      renodx::utils::resource::Use(fdw_reason);
#endif

      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  if (fdw_reason == DLL_PROCESS_ATTACH) {
    InitializeAppliedValues();
    RefreshToneMapLutDirtyState();
  }
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);
  if (fdw_reason == DLL_PROCESS_ATTACH) {
    deadspace::lut_replay::Register(
        &ToneMapLutValuesDirty,
        &MarkToneMapLutApplied,
        &shader_injection);
  }

  return TRUE;
}

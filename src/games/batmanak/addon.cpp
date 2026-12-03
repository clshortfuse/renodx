/*
 * Copyright (C) 2023 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

// #define DEBUG_LEVEL_0

#include <deps/imgui/imgui.h>
#include <embed/shaders.h>
#include <include/reshade.hpp>

#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../utils/date.hpp"
#include "../../utils/settings.hpp"
#include "../../mods/dlss_settings.hpp"
#include "./dlss/runtime.hpp"
#include "./shared.h"

namespace {

ShaderInjectData shader_injection;

thread_local uint64_t g_current_uav0 = 0;
thread_local reshade::api::resource tonemap_clone = {};

bool OnToneMapDraw(reshade::api::command_list* cmd_list) {
  reshade::api::resource_view current_uav0 = {g_current_uav0};
  if (renodx::mods::swapchain::ActivateCloneHotSwap(cmd_list->get_device(), current_uav0)) {
    renodx::mods::swapchain::FlushDescriptors(cmd_list);
  }
  tonemap_clone = {};
  if (batmanak::dlss::frame_generation::IsActive() && batmanak::dlss::frame_generation::IsRequested()) {
    renodx::utils::resource::GetLiveResourceViewInfo(current_uav0, [](const auto& info) {
      if (info.clone_enabled) tonemap_clone = info.clone_resource;
    });
  }
  return true;
}

renodx::mods::shader::CustomShader CreateTonemapShader(uint32_t hash, std::span<const uint8_t> code) {
  auto shader = renodx::mods::shader::CreateCallbackShader(hash, code, &OnToneMapDraw);
  shader.on_drawn = [](reshade::api::command_list* list) {
    const auto source = std::exchange(tonemap_clone, {});
    if (source.handle != 0) batmanak::dlss::frame_generation::CaptureHudlessColor(list, source, batmanak::dlss::g_present_count,
        {reinterpret_cast<const float*>(&shader_injection), sizeof(shader_injection) / sizeof(float)});
  };
  return shader;
}

#define UpgradeRTVReplaceShader(value)                                                                         \
  {                                                                                                            \
      value,                                                                                                   \
      {                                                                                                        \
          .crc32 = value,                                                                                      \
          .code = __##value,                                                                                   \
          .on_draw = [](auto* cmd_list) {                                                                      \
            auto rtvs = renodx::utils::swapchain::GetRenderTargets(cmd_list);                                  \
            bool changed = false;                                                                              \
            for (auto rtv : rtvs) {                                                                            \
              changed = renodx::mods::swapchain::ActivateCloneHotSwap(cmd_list->get_device(), rtv) || changed; \
            }                                                                                                  \
            if (changed) {                                                                                     \
              renodx::mods::swapchain::FlushDescriptors(cmd_list);                                             \
              renodx::mods::swapchain::RewriteRenderTargets(cmd_list, rtvs.size(), rtvs.data(), {0});          \
            }                                                                                                  \
            return true;                                                                                       \
          },                                                                                                   \
      },                                                                                                       \
  }

renodx::mods::shader::CustomShaders custom_shaders = {
    {0x44283FF8, renodx::mods::shader::CreateCallbackShader(0x44283FF8, {}, &batmanak::dlss::CaptureExposure)},
    {0xB2A276FD, renodx::mods::shader::CreateCallbackShader(0xB2A276FD, {}, &batmanak::dlss::EvaluateBoundary)},
    {batmanak::dlss::MOTION_CAPTURE_SHADER, renodx::mods::shader::CreateCallbackShader(
        batmanak::dlss::MOTION_CAPTURE_SHADER, {}, &batmanak::dlss::CaptureMotion)},
    CustomShaderEntryCallback(0x2C2D0899, [](reshade::api::command_list* cmd_list) {
      shader_injection.custom_has_drawn_menu = 1.f;
      if (batmanak::dlss::g_native_swapchain == nullptr && cmd_list->get_device() == batmanak::dlss::g_device) {
        const auto targets = renodx::utils::swapchain::GetRenderTargets(cmd_list);
        if (!targets.empty() && targets.front().handle != 0u) {
          batmanak::dlss::g_native_ui_target = cmd_list->get_device()->get_resource_from_view(targets.front());
        }
      }
      return true;
    }),
    CustomSwapchainShader(0x5DAD9473),                      // ui
                                                            // CustomSwapchainShader(0x311E0BDA),  // ui
                                                            // CustomSwapchainShader(0x2AC7F89E),  // ui
                                                            // CustomSwapchainShader(0x7527C8AD),  // ui
                                                            // CustomSwapchainShader(0xF3B4727D),  // ui
                                                            // CustomSwapchainShader(0x8D4B625A),  // ui
                                                            // CustomSwapchainShader(0xBD36EC09),  // ui
                                                            // CustomSwapchainShader(0x420BA351),  // ui
                                                            // CustomSwapchainShader(0xFE8B44FC),  // ui
                                                            // CustomSwapchainShader(0xB4B3061C),  // ui
                                                            // CustomSwapchainShader(0xDB56A8CA),  // ui
                                                            // CustomSwapchainShader(0x45741188),  // ui
    CustomSwapchainShader(0x8CBD2352),                      // ui
    CustomSwapchainShader(0xD6A846C8),                      // unknown
    CustomSwapchainShader(0x0C142BB2),                      // unknown
                                                            // CustomSwapchainShader(0x8F20CC31),  // unknown
    CustomSwapchainShader(0x931FF3DD),                      // unknown
    CustomSwapchainShader(0x93793FBB),                      // unknown
                                                            // CustomSwapchainShader(0xC6D12ACD),  // unknown
    CustomSwapchainShader(0xCD1E0E4C),                      // unknown video
                                                            // CustomSwapchainShader(0xDB45CCFE),  // unknown
    CustomSwapchainShader(0x12200F17),                      // video
    {0xB6B56605, CreateTonemapShader(0xB6B56605, __0xB6B56605)},  // tonemap
    {0x978BFB09, CreateTonemapShader(0x978BFB09, __0x978BFB09)},  // tonemap + motionblur
    {0xF01CCC7E, CreateTonemapShader(0xF01CCC7E, __0xF01CCC7E)},  // tonemap + fx
    {0x3A4E0B90, CreateTonemapShader(0x3A4E0B90, __0x3A4E0B90)},  // tonemap + fx + motionblur
    CustomShaderEntry(0xB42A7F40),                          // lens flare

    // LUTbuilders
    UpgradeRTVReplaceShader(0x232847C5),  // 0 LUTs
    UpgradeRTVReplaceShader(0xDBD2D46F),  // 1 LUT
    UpgradeRTVReplaceShader(0x530CF312),  // 2 LUTs
    UpgradeRTVReplaceShader(0xF841E639),  // 3 LUTs
    UpgradeRTVReplaceShader(0xF02EB01C),  // 4 LUTs

};

renodx::utils::settings::Settings settings = {
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 3.f,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Sets the tone mapper type",
        .labels = {"Vanilla", "None", "ACES", "RenoDRT"},
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = 1000.f,
        .label = "Peak Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of peak white in nits",
        .min = 48.f,
        .max = 4000.f,
        .is_enabled = []() { return shader_injection.tone_map_type != 0.f; },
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
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &shader_injection.graphics_white_nits,
        .default_value = 203.f,
        .label = "UI Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the brightness of UI and HUD elements in nits",
        .min = 48.f,
        .max = 500.f,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGammaCorrection",
        .binding = &shader_injection.gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 1.f,
        .label = "Gamma Correction",
        .section = "Tone Mapping",
        .tooltip = "Emulates a 2.2 EOTF (use with HDR or sRGB)",
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapStrategy",
        .binding = &shader_injection.custom_tone_map_strategy,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Tone Map Strategy",
        .section = "Tone Mapping",
        .tooltip = "Choose strategy how to process untonemapped render with the original output.",
        .labels = {"Upgrade", "Extrapolate"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 3.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapScaling",
        .binding = &shader_injection.tone_map_per_channel,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Scaling",
        .section = "Tone Mapping",
        .tooltip = "Luminance scales colors consistently while per-channel saturates and blows out sooner",
        .labels = {"Luminance", "Per Channel"},
        .is_enabled = []() { return shader_injection.tone_map_type == 3.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueCorrection",
        .binding = &shader_injection.tone_map_hue_correction,
        .default_value = 100.f,
        .label = "Hue Correction",
        .section = "Tone Mapping",
        .tooltip = "Emulates hue shifting from the vanilla tonemapper",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3.f; },
        .parse = [](float value) { return value * 0.01f; },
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
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &shader_injection.tone_map_highlight_saturation,
        .default_value = 50.f,
        .label = "Highlight Saturation",
        .section = "Color Grading",
        .tooltip = "Adds or removes highlight color.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowout",
        .binding = &shader_injection.tone_map_blowout,
        .default_value = 0.f,
        .label = "Blowout",
        .section = "Color Grading",
        .tooltip = "Controls highlight desaturation due to overexposure.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .parse = [](float value) { return fmax(0.00001f, value * 0.01f); },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Color Grading",
        .tooltip = "Flare/Glare",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3.f; },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeLUTStrength",
        .binding = &shader_injection.custom_lut_strength,
        .default_value = 100.f,
        .label = "LUT Strength",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeLUTSampling",
        .binding = &shader_injection.custom_lut_tetrahedral,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "LUT Sampling",
        .section = "Color Grading",
        .labels = {"Trilinear", "Tetrahedral"},
        .is_enabled = []() { return shader_injection.tone_map_type != 0.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxBloom",
        .binding = &shader_injection.custom_bloom,
        .default_value = 50.f,
        .label = "Bloom",
        .section = "Effects",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxLensFlare",
        .binding = &shader_injection.custom_lens_flare,
        .default_value = 50.f,
        .label = "Lens Flare",
        .section = "Effects",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxVignette",
        .binding = &shader_injection.custom_vignette,
        .default_value = 50.f,
        .label = "Vignette",
        .section = "Effects",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxFilmGrainType",
        .binding = &shader_injection.custom_film_grain_type,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 1.f,
        .label = "Film Grain Type",
        .section = "Effects",
        .tooltip = "Use the vanilla film grain or perceptual film grain.",
        .labels = {"Vanilla", "Perceptual"},
        .is_enabled = []() { return shader_injection.tone_map_type != 0.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxFilmGrain",
        .binding = &shader_injection.custom_film_grain_strength,
        .default_value = 50.f,
        .label = "FilmGrain",
        .section = "Effects",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Reset All",
        .section = "Color Grading Templates",
        .group = "Templates",
        .tooltip = "Reset All",
        .on_change = []() {
          for (auto* setting : settings) {
            if (setting->key.empty()) continue;
            if (!setting->can_reset) continue;
            renodx::utils::settings::UpdateSetting(setting->key, setting->default_value);
          }
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Match SDR",
        .section = "Color Grading Templates",
        .group = "Templates",
        .on_change = []() {
          renodx::utils::settings::ResetSettings();
          renodx::utils::settings::UpdateSettings({
              {"ToneMapScaling", 1.f},
              {"ToneMapHueCorrection", 0.f},
              {"ColorGradeLUTSampling", 0.f},
              {"FxFilmGrainType", 0.f},
          });
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "HDR Look",
        .section = "Color Grading Templates",
        .group = "Templates",
        .on_change = []() {
          renodx::utils::settings::ResetSettings();
          renodx::utils::settings::UpdateSettings({
              {"ColorGradeExposure", 1.35f},
              {"ColorGradeContrast", 55.f},
              {"ColorGradeSaturation", 60.f},
              {"ColorGradeBlowout", 50.f},
          });
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Discord",
        .section = "Links",
        .group = "button-line-1",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://discord.gg/", "F6AUTeWJHM");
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
        .label = "ShortFuse's Ko-Fi",
        .section = "Links",
        .group = "button-line-1",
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
      {"DlaaEnabled", 0.f},
      {"DlssFrameGeneration", 0.f},
      {"ToneMapType", 0.f},
      {"ToneMapPeakNits", 203.f},
      {"ToneMapGameNits", 203.f},
      {"ToneMapUINits", 203.f},
      {"ToneMapScaling", 1.f},
      {"ToneMapGammaCorrection", 0},
      {"ToneMapHueCorrection", 0.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"ColorGradeHighlightSaturation", 50.f},
      {"ColorGradeBlowout", 0.f},
      {"ColorGradeFlare", 0.f},
      {"ColorGradeLUTStrength", 100.f},
      {"ColorGradeLUTSampling", 0.f},
      {"FxBloom", 50.f},
      {"FxLensFlare", 50.f},
      {"FxVignette", 50.f},
      {"FxFilmGrainType", 0.f},
      {"FxFilmGrain", 50.f},
  });
}

bool fired_on_init_swapchain = false;

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (swapchain->get_device()->get_api() == reshade::api::device_api::d3d11) {
    batmanak::projection_jitter::TryAttach();
  }
  if (fired_on_init_swapchain) return;
  fired_on_init_swapchain = true;
  auto peak = renodx::utils::swapchain::GetPeakNits(swapchain);
  if (peak.has_value()) {
    settings[1]->default_value = peak.value();
    settings[1]->can_reset = true;
  }
}

inline void OnPushDescriptors(
    reshade::api::command_list* cmd_list,
    reshade::api::shader_stage stages,
    reshade::api::pipeline_layout layout,
    uint32_t layout_param,
    const reshade::api::descriptor_table_update& update) {
  if ((stages & reshade::api::shader_stage::compute) == 0 || layout_param != 3u
      || update.type != reshade::api::descriptor_type::texture_unordered_access_view
      || update.count == 0u || update.binding != 0u) return;
  g_current_uav0 = static_cast<const reshade::api::resource_view*>(update.descriptors)[0].handle;
}

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for Batman: Arkham Knight";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      for (auto* setting : renodx::mods::dlss::reconstruction::CreateDlaaSettings(
               &batmanak::dlss::dlaa_setting, &batmanak::dlss::model_setting)) {
        settings.push_back(setting);
      }

      shader_injection.custom_has_drawn_menu = 0;
      {
        namespace fg = batmanak::dlss::frame_generation;
        auto controls = renodx::mods::dlss::CreateFrameGenerationSettings(&fg::custom_mode, &fg::custom_scheduling_mode,
            &fg::custom_multiplier, &fg::custom_target_frame_rate, &fg::custom_reflex_mode, &fg::custom_ui_recomposition);
        controls.front()->on_change = &fg::OnSettingChanged;
        settings.insert(settings.end(), controls.begin(), controls.end());
      }
      renodx::mods::shader::trace_unmodified_shaders = true;
      renodx::mods::swapchain::force_borderless = false;
      renodx::mods::swapchain::prevent_full_screen = true;
      renodx::mods::swapchain::resource_upgrade_infos.push_back({
          .old_format = reshade::api::format::r8g8b8a8_unorm,
          .new_format = reshade::api::format::r16g16b16a16_float,
          .ignore_size = true,
          .use_resource_view_cloning = true,
          .use_resource_view_hot_swap = true,
          .usage_include = reshade::api::resource_usage::unordered_access,
      });

      // upgrade LUTbuilders
      renodx::mods::swapchain::resource_upgrade_infos.push_back({
          .old_format = reshade::api::format::r8g8b8a8_unorm,
          .new_format = reshade::api::format::r16g16b16a16_float,
          .use_resource_view_cloning = true,
          .use_resource_view_hot_swap = true,
          .dimensions = {.width = 256, .height = 16},
          .usage_include = reshade::api::resource_usage::render_target,
      });

      renodx::mods::swapchain::use_resource_cloning = true;
      renodx::mods::swapchain::swapchain_proxy_compatibility_mode = false;
      renodx::mods::swapchain::SetUseHDR10();
      renodx::mods::swapchain::expected_constant_buffer_index = 13;
      renodx::mods::swapchain::swap_chain_proxy_shaders = {
          {reshade::api::device_api::d3d11,
           {.vertex_shader = __swap_chain_proxy_vertex_shader_dx11,
            .pixel_shader = __swap_chain_proxy_pixel_shader_dx11}},
          {reshade::api::device_api::d3d12,
           {.vertex_shader = __swap_chain_proxy_vertex_shader_dx12,
            .pixel_shader = __swap_chain_proxy_pixel_shader_dx12}},
      };

      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      reshade::register_event<reshade::addon_event::present>(batmanak::dlss::OnPresent);
      reshade::register_event<reshade::addon_event::destroy_swapchain>(batmanak::dlss::OnDestroySwapchain);
      reshade::register_event<reshade::addon_event::destroy_device>(batmanak::dlss::OnDestroyDevice);
      reshade::register_event<reshade::addon_event::push_descriptors>(OnPushDescriptors);
      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      reshade::unregister_event<reshade::addon_event::present>(batmanak::dlss::OnPresent);
      reshade::unregister_event<reshade::addon_event::destroy_swapchain>(batmanak::dlss::OnDestroySwapchain);
      reshade::unregister_event<reshade::addon_event::destroy_device>(batmanak::dlss::OnDestroyDevice);
      batmanak::dlss::OnDestroyDevice(batmanak::dlss::g_device);
      reshade::unregister_event<reshade::addon_event::push_descriptors>(OnPushDescriptors);
      break;
  }

  batmanak::projection_jitter::Use(fdw_reason, lpv_reserved, {
      .is_temporal_processing_enabled = &batmanak::dlss::NeedsTemporalInputs,
      .is_jitter_enabled = []() {
        return batmanak::dlss::IsDlaaEnabled()
               && batmanak::dlss::reconstructed_last_present.load(std::memory_order_relaxed);
      },
  });
  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);

  if (fdw_reason == DLL_PROCESS_ATTACH) batmanak::dlss::frame_generation::ConfigureStartup();
  if (fdw_reason == DLL_PROCESS_DETACH) batmanak::dlss::frame_generation::Use(fdw_reason);

  renodx::mods::swapchain::Use(fdw_reason, &shader_injection);
  if (fdw_reason == DLL_PROCESS_ATTACH) batmanak::dlss::frame_generation::Use(fdw_reason);

  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  if (fdw_reason == DLL_PROCESS_DETACH) {
    reshade::unregister_addon(h_module);
  }
  return TRUE;
}
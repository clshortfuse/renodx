/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64
#define DEBUG_LEVEL_0
#define RENODX_MODS_SWAPCHAIN_VERSION 2

#include <algorithm>
#include <cctype>
#include <string>

#include <Windows.h>

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../utils/settings.hpp"
#include "./aw_console.hpp"
#include "./mwr_console.hpp"
#include "./shared.h"

namespace {

enum class GameId {
  UNKNOWN,
  H1,
  H2,
  S1,
  IW7,
};

struct GameProfile {
  GameId id = GameId::UNKNOWN;
  const char* name = "Unknown (H1 Defaults)";
  float exposure_pre = 1.0385f;
  float exposure_post = 1.65f;
  float expected_max = 0.85f;
  float pcc_peak = 1.725f;
  float pcc_tonemap = 0.f;
  bool upgrade_unorm_and_mv = true;
};

renodx::mods::shader::CustomShaders custom_shaders = {
    __ALL_CUSTOM_SHADERS
};

ShaderInjectData shader_injection;

float current_settings_mode = 0.f;
GameProfile active_profile = {};

auto* setting_exposure_pre = new renodx::utils::settings::Setting{
    .key = "LumaExposurePre",
    .binding = &shader_injection.custom_exposure_pre,
    .default_value = 1.0385f,
    .label = "Pre-Rolloff Exposure",
    .section = "Luma HDR Pipeline",
    .tooltip = "Linear exposure multiplier applied before the game's Mobius rolloff.",
    .min = 0.25f,
    .max = 3.f,
    .format = "%.4f",
    .is_enabled = []() { return shader_injection.tone_map_type >= 1.f; },
    .is_visible = []() { return current_settings_mode >= 1.f; },
};

auto* setting_exposure_post = new renodx::utils::settings::Setting{
    .key = "LumaExposurePost",
    .binding = &shader_injection.custom_exposure_post,
    .default_value = 1.65f,
    .label = "Post-Grade Exposure",
    .section = "Luma HDR Pipeline",
    .tooltip = "Linear exposure multiplier applied before final HDR display rolloff.",
    .min = 0.25f,
    .max = 4.f,
    .format = "%.3f",
    .is_enabled = []() { return shader_injection.tone_map_type >= 1.f; },
    .is_visible = []() { return current_settings_mode >= 1.f; },
};

auto* setting_expected_max = new renodx::utils::settings::Setting{
    .key = "LumaExpectedMax",
    .binding = &shader_injection.custom_expected_max,
    .default_value = 0.85f,
    .label = "Expected Max (x100)",
    .section = "Luma HDR Pipeline",
    .tooltip = "Hermite spline max-white shoulder scale.",
    .min = 0.1f,
    .max = 4.f,
    .format = "%.2f",
    .is_enabled = []() { return shader_injection.tone_map_type >= 1.f; },
    .is_visible = []() { return current_settings_mode >= 1.f; },
};

auto* setting_pcc_peak = new renodx::utils::settings::Setting{
    .key = "LumaPCCPeak",
    .binding = &shader_injection.custom_pcc_peak,
    .default_value = 1.725f,
    .label = "Per-Channel Blowout Peak",
    .section = "Luma HDR Pipeline",
    .tooltip = "Highlight desaturation shoulder peak in Rolloff.",
    .min = 1.f,
    .max = 10.f,
    .format = "%.3f",
    .is_enabled = []() { return shader_injection.tone_map_type >= 1.f; },
    .is_visible = []() { return current_settings_mode >= 2.f; },
};

auto* setting_pcc_tonemap = new renodx::utils::settings::Setting{
    .key = "LumaPCCTonemap",
    .binding = &shader_injection.custom_pcc_tonemap,
    .value_type = renodx::utils::settings::SettingValueType::INTEGER,
    .default_value = 0.f,
    .label = "Per-Channel Shoulder Type",
    .section = "Luma HDR Pipeline",
    .labels = {"Reinhard Piecewise", "Exponential RollOff"},
    .is_enabled = []() { return shader_injection.tone_map_type >= 1.f; },
    .is_visible = []() { return current_settings_mode >= 2.f; },
};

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
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::CUSTOM,
        .on_draw = []() {
          ImGui::Text("Detected Title: %s", active_profile.name);
          if (active_profile.id == GameId::H1) {
            mwr_console::Draw();
          } else if (active_profile.id == GameId::S1) {
            aw_console::Draw();
          }
          return false;
        },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .can_reset = true,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Selects Vanilla SDR or Luma Hermite HDR.",
        .labels = {"Vanilla", "Luma Hermite"},
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = 1000.f,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of peak white in nits",
        .min = 48.f,
        .max = 4000.f,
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
        .key = "FMVPaperWhite",
        .binding = &shader_injection.custom_fmv_paper_white,
        .default_value = 203.f,
        .label = "FMV Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the paper white brightness of pre-rendered videos in nits",
        .min = 48.f,
        .max = 500.f,
        .is_visible = []() { return current_settings_mode >= 1.f; },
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
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    setting_exposure_pre,
    setting_exposure_post,
    setting_expected_max,
    setting_pcc_peak,
    setting_pcc_tonemap,
    new renodx::utils::settings::Setting{
        .key = "BloomStrength",
        .binding = &shader_injection.custom_bloom,
        .default_value = 100.f,
        .label = "Bloom Strength",
        .section = "Luma HDR Pipeline",
        .max = 200.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "AllowVanillaColorGrade",
        .binding = &shader_injection.custom_allow_vanilla_color_grade,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Vanilla Color Grade",
        .section = "Luma HDR Pipeline",
        .labels = {"Off", "On"},
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "AllowFullscreenBlur",
        .binding = &shader_injection.custom_allow_fullscreen_blur,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Pause / Fullscreen Blur",
        .section = "Luma HDR Pipeline",
        .labels = {"Off", "On"},
        .is_visible = []() { return current_settings_mode >= 1.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainCustomColorSpace",
        .binding = &shader_injection.swap_chain_custom_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Custom Color Space",
        .section = "Display Output",
        .labels = {"US Modern", "JPN Modern", "US CRT", "JPN CRT"},
        .is_visible = []() { return current_settings_mode >= 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "IntermediateDecoding",
        .binding = &shader_injection.intermediate_encoding,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Intermediate Encoding",
        .section = "Display Output",
        .labels = {"Auto", "None", "SRGB", "2.2", "2.4"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1.f; },
        .parse = [](float value) {
          if (value == 0.f) return shader_injection.gamma_correction + 1.f;
          return value - 1.f;
        },
        .is_visible = []() { return current_settings_mode >= 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainDecoding",
        .binding = &shader_injection.swap_chain_decoding,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Swapchain Decoding",
        .section = "Display Output",
        .labels = {"Auto", "None", "SRGB", "2.2", "2.4"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1.f; },
        .parse = [](float value) {
          if (value == 0.f) return shader_injection.intermediate_encoding;
          return value - 1.f;
        },
        .is_visible = []() { return current_settings_mode >= 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainGammaCorrection",
        .binding = &shader_injection.swap_chain_gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Gamma Correction",
        .section = "Display Output",
        .labels = {"None", "2.2", "2.4"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1.f; },
        .is_visible = []() { return current_settings_mode >= 2.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainClampColorSpace",
        .binding = &shader_injection.swap_chain_clamp_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 2.f,
        .label = "Clamp Color Space",
        .section = "Display Output",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1.f; },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return current_settings_mode >= 2.f; },
    },
};

void OnPresetOff() {
  renodx::utils::settings::UpdateSetting("ToneMapType", 0.f);
  renodx::utils::settings::UpdateSetting("ToneMapPeakNits", 203.f);
  renodx::utils::settings::UpdateSetting("ToneMapGameNits", 203.f);
  renodx::utils::settings::UpdateSetting("ToneMapUINits", 203.f);
  renodx::utils::settings::UpdateSetting("FMVPaperWhite", 203.f);
  renodx::utils::settings::UpdateSetting("GammaCorrection", 0.f);
  renodx::utils::settings::UpdateSetting("BloomStrength", 100.f);
  renodx::utils::settings::UpdateSetting("AllowVanillaColorGrade", 1.f);
  renodx::utils::settings::UpdateSetting("AllowFullscreenBlur", 1.f);
}

bool initialized = false;
bool console_present_registered = false;

void OnPresent(reshade::api::command_queue* queue,
               reshade::api::swapchain* swapchain,
               const reshade::api::rect* source_rect,
               const reshade::api::rect* dest_rect,
               uint32_t dirty_rect_count,
               const reshade::api::rect* dirty_rects) {
  if (active_profile.id == GameId::H1) {
    mwr_console::OnPresent();
  } else if (active_profile.id == GameId::S1) {
    aw_console::OnPresent();
  }
}

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION =
    "RenoDX for Call of Duty DX11 (AW / MWR / IW / MW2CR)";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      if (!initialized) {
        // Identify the running Call of Duty DX11 title from the process filename.
        char module_path[MAX_PATH] = {};
        if (GetModuleFileNameA(nullptr, module_path, MAX_PATH) != 0) {
          std::string exe_name = module_path;
          if (const auto slash = exe_name.find_last_of("\\/"); slash != std::string::npos) {
            exe_name = exe_name.substr(slash + 1);
          }
          std::ranges::transform(exe_name, exe_name.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
          });

          if (exe_name.find("h1") != std::string::npos
              || exe_name.find("modernwarfareremastered") != std::string::npos) {
            active_profile = {
                .id = GameId::H1,
                .name = "Modern Warfare Remastered (H1)",
                .exposure_pre = 1.0385f,
                .exposure_post = 1.65f,
                .expected_max = 0.85f,
                .pcc_peak = 1.725f,
                .pcc_tonemap = 0.f,
                .upgrade_unorm_and_mv = true,
            };
          } else if (exe_name.find("h2") != std::string::npos
                     || exe_name.find("mw2") != std::string::npos) {
            active_profile = {
                .id = GameId::H2,
                .name = "Modern Warfare 2 Campaign Remastered (H2)",
                .exposure_pre = 1.f,
                .exposure_post = 1.f,
                .expected_max = 1.115f,
                .pcc_peak = 3.875f,
                .pcc_tonemap = 1.f,
                .upgrade_unorm_and_mv = true,
            };
          } else if (exe_name.find("s1") != std::string::npos
                     || exe_name.find("advancedwarfare") != std::string::npos) {
            active_profile = {
                .id = GameId::S1,
                .name = "Advanced Warfare (S1)",
                .exposure_pre = 1.f,
                .exposure_post = 1.3f,
                .expected_max = 0.85f,
                .pcc_peak = 2.26f,
                .pcc_tonemap = 0.f,
                .upgrade_unorm_and_mv = true,
            };
          } else if (exe_name.find("iw7") != std::string::npos
                     || exe_name.find("infinite") != std::string::npos) {
            active_profile = {
                .id = GameId::IW7,
                .name = "Infinite Warfare (IW7)",
                .exposure_pre = 1.f,
                .exposure_post = 1.f,
                .expected_max = 1.f,
                .pcc_peak = 2.2f,
                .pcc_tonemap = 0.f,
                .upgrade_unorm_and_mv = false,
            };
          }
        }

        setting_exposure_pre->default_value = active_profile.exposure_pre;
        setting_exposure_post->default_value = active_profile.exposure_post;
        setting_expected_max->default_value = active_profile.expected_max;
        setting_pcc_peak->default_value = active_profile.pcc_peak;
        setting_pcc_tonemap->default_value = active_profile.pcc_tonemap;

        // Use b10 across all four titles because IW7's tonemap shaders own b13.
        renodx::mods::shader::force_pipeline_cloning = true;
        renodx::mods::shader::expected_constant_buffer_space = 50;
        renodx::mods::shader::expected_constant_buffer_index = 10;
        renodx::mods::shader::allow_multiple_push_constants = true;

        renodx::mods::swapchain::expected_constant_buffer_index = 10;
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
        };

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainForceBorderless",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Force Borderless",
              .section = "Display Output",
              .tooltip = "Forces fullscreen to be borderless for proper HDR",
              .labels = {"Disabled", "Enabled"},
              .on_change_value = [](float previous, float current) {
                renodx::mods::swapchain::force_borderless = (current == 1.f);
              },
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2.f; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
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
              .on_change_value = [](float previous, float current) {
                renodx::mods::swapchain::prevent_full_screen = (current == 1.f);
              },
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2.f; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          renodx::mods::swapchain::prevent_full_screen = (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainEncoding",
              .binding = &shader_injection.swap_chain_encoding,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 4.f,
              .label = "Encoding",
              .section = "Display Output",
              .labels = {"None", "SRGB", "2.2", "2.4", "HDR10", "scRGB"},
              .is_enabled = []() { return shader_injection.tone_map_type >= 1.f; },
              .on_change_value = [](float previous, float current) {
                const bool is_hdr10 = (current == 4.f);
                shader_injection.swap_chain_encoding_color_space = (is_hdr10 ? 1.f : 0.f);
              },
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 1.f; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          const bool is_hdr10 = (setting->GetValue() == 4.f);
          renodx::mods::swapchain::SetUseHDR10(is_hdr10);
          renodx::mods::swapchain::use_resize_buffer = (setting->GetValue() < 4.f);
          shader_injection.swap_chain_encoding_color_space = (is_hdr10 ? 1.f : 0.f);
          settings.push_back(setting);
        }

        // Color buffers upgraded on all four titles.
        const reshade::api::format base_color_formats[] = {
            reshade::api::format::r8g8b8a8_typeless,
            reshade::api::format::r11g11b10_float,
        };
        for (const auto old_format : base_color_formats) {
          renodx::mods::swapchain::resource_upgrade_infos.push_back({
              .old_format = old_format,
              .new_format = reshade::api::format::r16g16b16a16_float,
              .use_resource_view_cloning = true,
              .aspect_ratio = renodx::mods::swapchain::SwapChainUpgradeTarget::BACK_BUFFER,
              .usage_include = reshade::api::resource_usage::render_target,
          });
        }

        // H1, H2, and S1 also upgrade UNORM color targets and SNORM motion vectors;
        // IW7 deliberately skips them (matching Luma IW7::OnDllMain).
        if (active_profile.upgrade_unorm_and_mv) {
          const reshade::api::format extra_color_formats[] = {
              reshade::api::format::r8g8b8a8_unorm,
              reshade::api::format::r8g8b8a8_unorm_srgb,
          };
          for (const auto old_format : extra_color_formats) {
            renodx::mods::swapchain::resource_upgrade_infos.push_back({
                .old_format = old_format,
                .new_format = reshade::api::format::r16g16b16a16_float,
                .use_resource_view_cloning = true,
                .aspect_ratio = renodx::mods::swapchain::SwapChainUpgradeTarget::BACK_BUFFER,
                .usage_include = reshade::api::resource_usage::render_target,
            });
          }

          renodx::mods::swapchain::resource_upgrade_infos.push_back({
              .old_format = reshade::api::format::r8g8_snorm,
              .new_format = reshade::api::format::r16g16_float,
              .use_resource_view_cloning = true,
              .aspect_ratio = renodx::mods::swapchain::SwapChainUpgradeTarget::BACK_BUFFER,
              .usage_include = reshade::api::resource_usage::render_target,
          });
        }

        if (active_profile.id == GameId::H1) {
          mwr_console::LoadConfigs();
          reshade::register_event<reshade::addon_event::present>(OnPresent);
          console_present_registered = true;
        } else if (active_profile.id == GameId::S1) {
          aw_console::LoadConfigs();
          reshade::register_event<reshade::addon_event::present>(OnPresent);
          console_present_registered = true;
        }

        shader_injection.custom_flip_uv_y = 0.f;
        initialized = true;
      }

      break;
    case DLL_PROCESS_DETACH:
      if (console_present_registered) {
        reshade::unregister_event<reshade::addon_event::present>(OnPresent);
        console_present_registered = false;
      }
      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::mods::swapchain::Use(fdw_reason, &shader_injection);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  return TRUE;
}

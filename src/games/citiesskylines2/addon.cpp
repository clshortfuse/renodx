/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <deps/imgui/imgui.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>
#include <sstream>
#include <unordered_map>
#include <vector>

#include <d3d11_4.h>
#include <dxgi1_6.h>

#pragma comment(lib, "dxgi.lib")
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../utils/resource.hpp"
#include "../../utils/resource_upgrade.hpp"
#include "../../utils/settings.hpp"
#include "./shared.h"

namespace {

renodx::mods::shader::CustomShaders custom_shaders = {__ALL_CUSTOM_SHADERS};

ShaderInjectData shader_injection;

float current_settings_mode = 0;

// Set by the replacement shaders themselves: the only reliable "did it run" signal.
std::atomic<bool> g_scene_shader_drawn = false;

enum HealthState : int {
  HEALTH_PENDING = 0,
  HEALTH_OK = 1,
  HEALTH_NO_SCENE_SHADER = 2,
  HEALTH_NOT_HDR = 3,
  HEALTH_SIZE_MISMATCH = 4,
  HEALTH_SDR_FALLBACK = 5,
};

std::atomic<int> g_health_state = HEALTH_PENDING;
std::atomic<uint32_t> g_health_width = 0;
std::atomic<uint32_t> g_health_height = 0;
std::atomic<bool> g_peak_auto_done = false;
std::atomic<bool> g_sdr_auto_done = false;
std::atomic<bool> g_sdr_fallback = false;
static bool g_startup_sdr = false;
static bool g_tone_map_key_existed = false;
static bool g_tone_map_first_run = false;
static bool g_r11b10_format_first_run = false;

// Reads the peak luminance of the monitor the game window is on.
// Returns 0 when the information is unavailable (HDR off, remote session, ...).
static float DetectDisplayPeakNits(void* hwnd) {
  const HMONITOR monitor = ::MonitorFromWindow(static_cast<HWND>(hwnd), MONITOR_DEFAULTTOPRIMARY);
  MONITORINFO monitor_info = {.cbSize = sizeof(MONITORINFO)};
  if (!::GetMonitorInfo(monitor, &monitor_info)) return 0.f;

  IDXGIFactory1* factory = nullptr;
  if (FAILED(::CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return 0.f;

  float peak = 0.f;
  for (UINT adapter_index = 0;; ++adapter_index) {
    IDXGIAdapter1* adapter = nullptr;
    if (factory->EnumAdapters1(adapter_index, &adapter) == DXGI_ERROR_NOT_FOUND) break;

    for (UINT output_index = 0;; ++output_index) {
      IDXGIOutput* output = nullptr;
      if (adapter->EnumOutputs(output_index, &output) == DXGI_ERROR_NOT_FOUND) break;

      DXGI_OUTPUT_DESC output_desc = {};
      if (SUCCEEDED(output->GetDesc(&output_desc))
          && output_desc.DesktopCoordinates.left == monitor_info.rcMonitor.left
          && output_desc.DesktopCoordinates.top == monitor_info.rcMonitor.top) {
        IDXGIOutput6* output6 = nullptr;
        if (SUCCEEDED(output->QueryInterface(IID_PPV_ARGS(&output6)))) {
          DXGI_OUTPUT_DESC1 desc1 = {};
          if (SUCCEEDED(output6->GetDesc1(&desc1))) {
            peak = std::max(peak, desc1.MaxLuminance);
          }
          output6->Release();
        }
      }
      output->Release();
    }
    adapter->Release();
  }
  factory->Release();
  return peak;
}

// True when the monitor the game window is on is currently in HDR mode
// (DXGI output ColorSpace == ST.2084). MaxLuminance is hardware capability and stays
// >0 with the system HDR toggle off, so it cannot be used for the current state.
static bool DetectDisplayHdrActive(void* hwnd) {
  const HMONITOR monitor =
      (hwnd == nullptr)
          ? ::MonitorFromPoint({ 0, 0 }, MONITOR_DEFAULTTOPRIMARY)
          : ::MonitorFromWindow(static_cast<HWND>(hwnd), MONITOR_DEFAULTTOPRIMARY);
  if (monitor == nullptr) return false;
  IDXGIFactory1* factory = nullptr;
  if (FAILED(::CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return false;

  bool active = false;
  for (UINT adapter_index = 0;; ++adapter_index) {
    IDXGIAdapter1* adapter = nullptr;
    if (FAILED(factory->EnumAdapters1(adapter_index, &adapter)) || adapter == nullptr) break;

    for (UINT output_index = 0;; ++output_index) {
      IDXGIOutput* output = nullptr;
      if (FAILED(adapter->EnumOutputs(output_index, &output)) || output == nullptr) break;

      DXGI_OUTPUT_DESC output_desc = {};
      if (SUCCEEDED(output->GetDesc(&output_desc)) && output_desc.Monitor == monitor) {
        IDXGIOutput6* output6 = nullptr;
        if (SUCCEEDED(output->QueryInterface(IID_PPV_ARGS(&output6)))) {
          DXGI_OUTPUT_DESC1 desc1 = {};
          if (SUCCEEDED(output6->GetDesc1(&desc1))) {
            active = desc1.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020;
          }
          output6->Release();
        }
      }
      output->Release();
    }
    adapter->Release();
  }
  factory->Release();
  return active;
}

// Runs before the swap chain is created (registered before mods::swapchain::Use, so it is
// called before the swapchain mod's own handler). CreateDXGIFactory1 fails inside DllMain,
// so this is the first point where the system HDR state can be detected reliably.
// R11G11B10 scene-chain upgrade target: 0 = keep the original R11G11B10, 1 = R9G9B9E5
// (32-bit, shared 5-bit exponent + 9-bit mantissa per channel), 2 = RGBA16F (64-bit,
// 10-bit mantissa). R9G9B9E5 writes are an optional hardware capability exposed on D3D11
// feature level 11.1 (the game's device), so it is checked at the first resource creation
// and falls back to RGBA16F when unavailable.
static float g_r11b10_format = 2.f;
static bool g_r9g9b9e5_checked = false;
static bool g_r11b10_format_key_existed = false;

static const renodx::utils::resource::ResourceViewUpgradeMap VIEW_UPGRADES_R9G9B9E5 = {
    {{reshade::api::resource_usage::shader_resource, reshade::api::format::r11g11b10_float}, reshade::api::format::r9g9b9e5},
    {{reshade::api::resource_usage::unordered_access, reshade::api::format::r11g11b10_float}, reshade::api::format::r9g9b9e5},
    {{reshade::api::resource_usage::render_target, reshade::api::format::r11g11b10_float}, reshade::api::format::r9g9b9e5},
};

// GBuffer3 holds data, not colour: the game writes (2048, 1, 1024) into it. R9G9B9E5
// shares one exponent between the channels, so the small G channel (1) is quantized to 0
// (2048 -> step 4) and the lighting, which reads GBuffer3, produces a warm tint over the
// whole scene. Keep it at the original R11G11B10 format (per-channel exponents, exact
// for that data) instead of upgrading it. The ordinals are the creation order among R11
// upgrade targets: the game creates a first camera scene chain at startup (0 =
// CameraColorBufferMipChain1, 1 = GBuffer3, 2 = CameraColor, 3 = CameraSSSDiffuseLighting,
// 4 = SSSCameraFiltering, 5 = CameraColorBufferMipChain0) and then the live one (6..,
// 7 = GBuffer3).
static constexpr int32_t kR11KeepOriginalOrdinals[] = {1, 7};

static const renodx::utils::resource::ResourceViewUpgradeMap VIEW_UPGRADES_R11G11B10 = {
    {{reshade::api::resource_usage::shader_resource, reshade::api::format::r11g11b10_float}, reshade::api::format::r11g11b10_float},
    {{reshade::api::resource_usage::unordered_access, reshade::api::format::r11g11b10_float}, reshade::api::format::r11g11b10_float},
    {{reshade::api::resource_usage::render_target, reshade::api::format::r11g11b10_float}, reshade::api::format::r11g11b10_float},
};

static void EnsureR11KeepOriginalTarget() {
  for (const int32_t ordinal : kR11KeepOriginalOrdinals) {
    bool exists = false;
    for (const auto& target : renodx::mods::swapchain::resource_upgrade_infos) {
      if (target.old_format == reshade::api::format::r11g11b10_float
          && target.index == ordinal) {
        exists = true;
        break;
      }
    }
    if (exists) continue;
    for (const auto& target : renodx::mods::swapchain::resource_upgrade_infos) {
      if (target.old_format != reshade::api::format::r11g11b10_float || target.index != -1) continue;
      auto keep = target;
      keep.index = ordinal;
      keep.new_format = reshade::api::format::r11g11b10_float;
      keep.view_upgrades = VIEW_UPGRADES_R11G11B10;
      renodx::mods::swapchain::resource_upgrade_infos.push_back(keep);
      char buffer[128];
      snprintf(buffer, sizeof(buffer),
               "[CS2] GBuffer3 #%d stays R11G11B10 (data buffer; the shared exponent would quantize its G channel).",
               ordinal);
      reshade::log::message(reshade::log::level::info, buffer);
      break;
    }
  }
}

static bool OnCreateSwapchainDetect(reshade::api::device_api, reshade::api::swapchain_desc&, void* hwnd) {
  const bool system_hdr_on = DetectDisplayHdrActive(hwnd);
  g_startup_sdr = !system_hdr_on;
  if (g_startup_sdr) {
    // SDR display: keep the game's SDR swap chain (r8g8b8a8) and encode sRGB; scale/clamp
    // to 1.0 instead of nits. HDR10 PQ on an SDR display gets tonemapped again by Windows.
    renodx::mods::swapchain::SetUseHDR10(false);
    renodx::mods::swapchain::target_format = reshade::api::format::r8g8b8a8_unorm;
    renodx::mods::swapchain::target_color_space = reshade::api::color_space::srgb;
    shader_injection.swap_chain_encoding = 1.f;              // ENCODING_SRGB
    shader_injection.swap_chain_encoding_color_space = 0.f;  // BT709
    shader_injection.swap_chain_clamp_color_space = 0.f;     // BT709
    shader_injection.swap_chain_decoding = 0.f;              // linear (scene output is linear)
    shader_injection.sdr_output = 1.f;                       // swap-chain scaling/clamp = 1.0
  }
  if (g_tone_map_first_run) {
    g_tone_map_first_run = false;
    if (g_startup_sdr && !g_tone_map_key_existed) {
      renodx::utils::settings::UpdateSetting("ToneMapType", 3.f);
      reshade::log::message(reshade::log::level::info,
                            "[CS2] first launch on SDR: Tone Mapper set to RenoDRT (shadow detail); HDR defaults to Vanilla.");
    }
    renodx::utils::settings::WriteGlobalString("SdrToneMapWired", "1");
  }
  if (g_r11b10_format_first_run) {
    g_r11b10_format_first_run = false;
    if (!g_r11b10_format_key_existed) {
      // HDR displays get RGBA16F (10-bit mantissa), SDR fallback gets the 32-bit R9G9B9E5
      // (9-bit mantissa) which removes the banding without increasing VRAM.
      const float chosen = system_hdr_on ? 2.f : 1.f;
      g_r11b10_format = chosen;
      renodx::utils::settings::UpdateSetting("R11G11B10Format", chosen);
      for (auto& target : renodx::mods::swapchain::swap_chain_upgrade_targets) {
        if (target.old_format != reshade::api::format::r11g11b10_float || target.index != -1) continue;
        if (chosen == 1.f) {
          target.new_format = reshade::api::format::r9g9b9e5;
          target.view_upgrades = VIEW_UPGRADES_R9G9B9E5;
        } else {
          target.new_format = reshade::api::format::r16g16b16a16_float;
          target.view_upgrades = renodx::utils::resource::VIEW_UPGRADES_RGBA16F;
        }
      }
      EnsureR11KeepOriginalTarget();
      reshade::log::message(reshade::log::level::info,
                            chosen == 1.f
                                ? "[CS2] first launch: R11G11B10 scene chain -> R9G9B9E5 (SDR display)."
                                : "[CS2] first launch: R11G11B10 scene chain -> RGBA16F (HDR display).");
    }
    renodx::utils::settings::WriteGlobalString("R11G11B10FormatWired", "1");
  }
  reshade::log::message(reshade::log::level::info,
                        g_startup_sdr
                            ? "[CS2] swap chain: SDR display detected (Windows HDR off) -> SDR output"
                            : "[CS2] swap chain: HDR display detected (Windows HDR on) -> HDR10 output");
  return false;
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
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .can_reset = true,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Sets the tone mapper type applied to the scene before UI compositing."
                   "\nVanilla/None keep the current look; ACES/RenoDRT remap the highlights.",
        .labels = {"Vanilla", "None", "ACES", "RenoDRT"},
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::CUSTOM,
        .label = "Status",
        .section = "Tone Mapping",
        .tooltip = "Health check result: tells whether HDR output is actually active",
        .on_draw = []() {
          static char text[192];
          ImVec4 color(1.f, 0.78f, 0.25f, 1.f);
          switch (g_health_state.load()) {
            case HEALTH_OK:
              color = ImVec4(0.45f, 1.f, 0.45f, 1.f);
              snprintf(text, sizeof(text), "HDR active - %ux%u, scene shader replaced",
                       g_health_width.load(), g_health_height.load());
              break;
            case HEALTH_SDR_FALLBACK:
              color = ImVec4(1.f, 0.85f, 0.2f, 1.f);
              snprintf(text, sizeof(text), "SDR mode - Windows HDR off, shadow-preserving tonemap active");
              break;
            case HEALTH_NO_SCENE_SHADER:
              color = ImVec4(1.f, 0.35f, 0.35f, 1.f);
              snprintf(text, sizeof(text), "HDR inactive - scene shader was not replaced (game update?)");
              break;
            case HEALTH_NOT_HDR:
              color = ImVec4(1.f, 0.35f, 0.35f, 1.f);
              snprintf(text, sizeof(text), "HDR inactive - Windows HDR is on but the swap chain is not HDR");
              break;
            case HEALTH_SIZE_MISMATCH:
              color = ImVec4(1.f, 0.55f, 0.2f, 1.f);
              snprintf(text, sizeof(text), "Upgrade may have missed - back buffer size differs from the window");
              break;
            default:
              snprintf(text, sizeof(text), "Checking...");
              break;
          }
          ImGui::PushStyleColor(ImGuiCol_Text, color);
          ImGui::TextWrapped("%s", text);
          ImGui::PopStyleColor();
          return false;
        },
    },    new renodx::utils::settings::Setting{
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
        .key = "ToneMapScaling",
        .binding = &shader_injection.reno_drt_scaling_method,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Scaling",
        .section = "Tone Mapping",
        .tooltip = "Luminance scales colors consistently; Max Channel uses the brightest channel;"
                   " Per Channel maps each channel separately, saturating and blowing out sooner.",
        .labels = {"Luminance", "Per Channel", "Max Channel"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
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
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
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
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueCorrection",
        .binding = &shader_injection.tone_map_hue_correction,
        .default_value = 100.f,
        .label = "Hue Correction",
        .section = "Tone Mapping",
        .tooltip = "Hue retention strength.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueShift",
        .binding = &shader_injection.tone_map_hue_shift,
        .default_value = 50.f,
        .label = "Hue Shift",
        .section = "Tone Mapping",
        .tooltip = "Hue-shift emulation strength.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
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
        .tooltip = "Hue-shift emulation strength.",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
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
        .tooltip = "Hue-shift emulation strength.",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapMethod",
        .binding = &shader_injection.reno_drt_tone_map_method,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 2.f,
        .label = "Tone Map Method",
        .section = "Tone Mapping",
        .tooltip = "Highlight rolloff curve used by RenoDRT. Reinhard is the RenoDX default;"
                   " Daniele / Hermite Spline / Neutwo are alternative curve shapes.",
        .labels = {"None", "Daniele", "Reinhard", "Hermite Spline", "Neutwo"},
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapWhiteClip",
        .binding = &shader_injection.reno_drt_white_clip,
        .default_value = 100.f,
        .label = "White Clip",
        .section = "Tone Mapping",
        .tooltip = "Brightness where RenoDRT starts rolling off / clipping highlights"
                   " (100 = reference white). Lower = softer, earlier highlight compression.",
        .min = 10.f,
        .max = 500.f,
        .format = "%.0f",
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueShiftMethod",
        .binding = &shader_injection.tone_map_hue_shift_method,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Hue Shift Method",
        .section = "Tone Mapping",
        .tooltip = "How the hue-shift reference color is produced (used when Hue Shift > 0).",
        .labels = {"Clip", "SDR Modified", "AP1 Roll-Off", "ACES Fitted BT709", "ACES Fitted AP1"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueShiftModifier",
        .binding = &shader_injection.tone_map_hue_shift_modifier,
        .default_value = 1.f,
        .label = "Hue Shift Modifier",
        .section = "Tone Mapping",
        .tooltip = "Saturation of the SDR Modified reference color.",
        .min = 0.f,
        .max = 2.f,
        .format = "%.2f",
        .is_enabled = []() { return shader_injection.tone_map_hue_shift_method == 1.f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &shader_injection.tone_map_exposure,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Color Grading",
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
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Color Grading",
        .max = 100.f,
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
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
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
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Color Grading",
        .tooltip = "Flare/Glare Compensation",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeScene",
        .binding = &shader_injection.color_grade_strength,
        .default_value = 100.f,
        .label = "Scene Grading",
        .section = "Color Grading",
        .tooltip = "Scene grading as applied by the game",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type > 0; },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainCustomColorSpace",
        .binding = &shader_injection.swap_chain_custom_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Custom Color Space",
        .section = "Display Output",
        .tooltip = "Selects output color space"
                   "\nUS Modern for BT.709 D65."
                   "\nJPN Modern for BT.709 D93."
                   "\nUS CRT for BT.601 (NTSC-U)."
                   "\nJPN CRT for BT.601 ARIB-TR-B9 D93 (NTSC-J)."
                   "\nDefault: US CRT",
        .labels = {
            "US Modern",
            "JPN Modern",
            "US CRT",
            "JPN CRT",
        },
        .is_visible = []() { return settings[0]->GetValue() >= 1; },
    },
    new renodx::utils::settings::Setting{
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
    new renodx::utils::settings::Setting{
        .key = "SwapChainDecoding",
        .binding = &shader_injection.swap_chain_decoding,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,  // None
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
    new renodx::utils::settings::Setting{
        .key = "SwapChainOutputDither",
        .binding = &shader_injection.swap_chain_output_dither_bits,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Output Dither",
        .section = "Display Output",
        .tooltip = "Adds fine noise before quantization to hide banding in smooth gradients"
                   " (sky, fog). Amplitude is derived from the bit depth.",
        .labels = {"Off", "8-bit", "10-bit", "12-bit"},
        .parse = [](float value) {
            const int index = static_cast<int>(value);
            return index <= 0 ? 0.f : (index == 1 ? 8.f : (index == 2 ? 10.f : 12.f));
        },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
};

const std::unordered_map<std::string, reshade::api::format> UPGRADE_TARGETS = {
    {"R8G8B8A8_TYPELESS", reshade::api::format::r8g8b8a8_typeless},
    {"B8G8R8A8_TYPELESS", reshade::api::format::b8g8r8a8_typeless},
    {"R8G8B8A8_UNORM", reshade::api::format::r8g8b8a8_unorm},
    {"B8G8R8A8_UNORM", reshade::api::format::b8g8r8a8_unorm},
    {"R8G8B8A8_SNORM", reshade::api::format::r8g8b8a8_snorm},
    {"R8G8B8A8_UNORM_SRGB", reshade::api::format::r8g8b8a8_unorm_srgb},
    {"B8G8R8A8_UNORM_SRGB", reshade::api::format::b8g8r8a8_unorm_srgb},
    {"R10G10B10A2_TYPELESS", reshade::api::format::r10g10b10a2_typeless},
    {"R10G10B10A2_UNORM", reshade::api::format::r10g10b10a2_unorm},
    {"B10G10R10A2_UNORM", reshade::api::format::b10g10r10a2_unorm},
    {"R11G11B10_FLOAT", reshade::api::format::r11g11b10_float},
    {"R16G16B16A16_TYPELESS", reshade::api::format::r16g16b16a16_typeless},
};

static bool OnCheckR9G9B9E5Support(reshade::api::device* device,
                                   reshade::api::resource_desc&,
                                   reshade::api::subresource_data*,
                                   reshade::api::resource_usage) {
  if (g_r9g9b9e5_checked || device == nullptr) return false;
  g_r9g9b9e5_checked = true;
  if (device->get_api() != reshade::api::device_api::d3d11) return false;
  auto* native = reinterpret_cast<ID3D11Device*>(device->get_native());
  if (native == nullptr) return false;
  UINT support = 0;
  const bool ok = SUCCEEDED(native->CheckFormatSupport(DXGI_FORMAT_R9G9B9E5_SHAREDEXP, &support));
  const UINT need = D3D11_FORMAT_SUPPORT_RENDER_TARGET | D3D11_FORMAT_SUPPORT_BLENDABLE
                    | D3D11_FORMAT_SUPPORT_TYPED_UNORDERED_ACCESS_VIEW;
  const bool supported = ok && (support & need) == need;
  char buffer[256];
  snprintf(buffer, sizeof(buffer),
           "[CS2] R9G9B9E5 support=0x%X (RT=%d BLEND=%d UAV=%d MSAA=%d) supported=%d",
           support,
           (support & D3D11_FORMAT_SUPPORT_RENDER_TARGET) != 0,
           (support & D3D11_FORMAT_SUPPORT_BLENDABLE) != 0,
           (support & D3D11_FORMAT_SUPPORT_TYPED_UNORDERED_ACCESS_VIEW) != 0,
           (support & D3D11_FORMAT_SUPPORT_MULTISAMPLE_RENDERTARGET) != 0,
           supported ? 1 : 0);
  reshade::log::message(reshade::log::level::info, buffer);
  if (g_r11b10_format == 1.f) {
    // The per-device upgrade list is copied at device init (before the first swap chain),
    // so the final format is applied here, at the first resource creation, and pushed to
    // the device again.
    for (auto& target : renodx::mods::swapchain::resource_upgrade_infos) {
      if (target.old_format != reshade::api::format::r11g11b10_float || target.index != -1) continue;
      if (supported) {
        target.new_format = reshade::api::format::r9g9b9e5;
        target.view_upgrades = VIEW_UPGRADES_R9G9B9E5;
      } else {
        target.new_format = reshade::api::format::r16g16b16a16_float;
        target.view_upgrades = renodx::utils::resource::VIEW_UPGRADES_RGBA16F;
        reshade::log::message(reshade::log::level::warning,
                              "[CS2] R9G9B9E5 is not a render target on this device - falling back to RGBA16F.");
      }
    }
    EnsureR11KeepOriginalTarget();
    renodx::utils::resource::upgrade::SetUpgradeInfos(device, renodx::mods::swapchain::resource_upgrade_infos);
  }
  return false;
}

void OnPresetOff() {
  //   renodx::utils::settings::UpdateSetting("toneMapType", 0.f);
  //   renodx::utils::settings::UpdateSetting("toneMapPeakNits", 203.f);
  //   renodx::utils::settings::UpdateSetting("toneMapGameNits", 203.f);
  //   renodx::utils::settings::UpdateSetting("toneMapUINits", 203.f);
  //   renodx::utils::settings::UpdateSetting("toneMapGammaCorrection", 0);
  //   renodx::utils::settings::UpdateSetting("colorGradeExposure", 1.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeHighlights", 50.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeShadows", 50.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeContrast", 50.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeSaturation", 50.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeLUTStrength", 100.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeLUTScaling", 0.f);
}

const auto UPGRADE_TYPE_NONE = 0.f;
const auto UPGRADE_TYPE_OUTPUT_SIZE = 1.f;
const auto UPGRADE_TYPE_OUTPUT_RATIO = 2.f;
const auto UPGRADE_TYPE_ANY = 3.f;

static uint32_t g_health_frames = 0;
static bool g_health_checked = false;

void OnHealthCheckPresent(reshade::api::command_queue* queue,
                          reshade::api::swapchain* swapchain,
                          const reshade::api::rect*,
                          const reshade::api::rect*,
                          uint32_t,
                          const reshade::api::rect*) {
  if (g_health_checked) return;
  if (++g_health_frames < 300) return;
  g_health_checked = true;
  const bool replaced = g_scene_shader_drawn.load();
  auto* device = queue->get_device();
  const auto back_buffer_desc = device->get_resource_desc(swapchain->get_current_back_buffer());
  const auto swapchain_format = static_cast<uint32_t>(back_buffer_desc.texture.format);
  // hdr_output must reflect the swap chain's present color space, not the (MOD-upgraded)
  // back buffer format: the upgrade forces the back buffer to 16F even on SDR swap chains,
  // which previously read as "HDR active" and showed a green status on SDR displays.
  const auto present_cs = swapchain->get_color_space();
  const bool hdr_output = present_cs == reshade::api::color_space::hdr10_pq
                          || present_cs == reshade::api::color_space::hdr10_hlg
                          || present_cs == reshade::api::color_space::scrgb;

  bool size_matches = true;
  if (auto hwnd = swapchain->get_hwnd(); hwnd != nullptr) {
    RECT rect = {};
    if (::GetClientRect(static_cast<HWND>(hwnd), &rect)) {
      size_matches = (back_buffer_desc.texture.width == static_cast<uint32_t>(rect.right - rect.left))
                     && (back_buffer_desc.texture.height == static_cast<uint32_t>(rect.bottom - rect.top));
    }
  }

  g_health_width = back_buffer_desc.texture.width;
  g_health_height = back_buffer_desc.texture.height;

  // Windows HDR state: MaxLuminance is hardware capability (stays >0 with the HDR toggle
  // off) and the swap chain color space reflects the MOD's own upgrade, so neither can be
  // used here. Read the game display's current DXGI output color space instead.
  const bool system_hdr_on = DetectDisplayHdrActive(swapchain->get_hwnd());
  g_sdr_fallback = !system_hdr_on;
  if (!system_hdr_on && !g_sdr_auto_done.exchange(true)) {
    reshade::log::message(reshade::log::level::info,
                          "[CS2] SDR display detected (Windows HDR off): RenoDRT tone mapper, 16F scene chain.");
  }

  if (!replaced) {
    g_health_state = HEALTH_NO_SCENE_SHADER;
    reshade::log::message(reshade::log::level::warning,
                          "[CS2] WARNING: scene shader was never replaced - the game may have been updated. HDR is inactive.");
  } else if (!system_hdr_on) {
    g_health_state = HEALTH_SDR_FALLBACK;
    reshade::log::message(reshade::log::level::info,
                          "[CS2] SDR mode: Windows HDR is off on the game's display - HDR output inactive, shadow-preserving path active.");
  } else if (!hdr_output) {
    g_health_state = HEALTH_NOT_HDR;
    const std::string format_warning = "[CS2] WARNING: swap chain is not HDR (format "
                                       + std::to_string(swapchain_format)
                                       + ") - HDR output is inactive, frame generation will drop HDR too.";
    reshade::log::message(reshade::log::level::warning, format_warning.c_str());
  } else if (!size_matches) {
    g_health_state = HEALTH_SIZE_MISMATCH;
    reshade::log::message(reshade::log::level::warning,
                          "[CS2] WARNING: back buffer size does not match the window size - the upgraded resource may "
                          "not be the scene target.");
  } else {
    g_health_state = HEALTH_OK;
    if (!g_peak_auto_done.exchange(true)) {
      const float detected = DetectDisplayPeakNits(swapchain->get_hwnd());
      if (detected >= 1000.f && shader_injection.peak_white_nits == 1000.f) {
        const float rounded = std::round(detected / 100.f) * 100.f;
        const float clamped = std::min(rounded, 4000.f);
        renodx::utils::settings::UpdateSetting("ToneMapPeakNits", clamped);
        const std::string peak_log = "[CS2] display peak luminance " + std::to_string(static_cast<int>(detected))
                                     + " nits, peak brightness set to " + std::to_string(static_cast<int>(clamped)) + ".";
        reshade::log::message(reshade::log::level::info, peak_log.c_str());
      }
    }
    const std::string ok = "[CS2] health check passed: scene shader replaced, HDR swap chain "
                           + std::to_string(back_buffer_desc.texture.width) + "x"
                           + std::to_string(back_buffer_desc.texture.height) + ".";
    reshade::log::message(reshade::log::level::info, ok.c_str());
  }
}

void OnPresent(reshade::api::command_queue* queue,
               reshade::api::swapchain* swapchain,
               const reshade::api::rect* source_rect,
               const reshade::api::rect* dest_rect,
               uint32_t dirty_rect_count,
               const reshade::api::rect* dirty_rects) {
  auto* device = queue->get_device();
  if (device->get_api() == reshade::api::device_api::opengl) {
    shader_injection.custom_flip_uv_y = 1.f;
  }
}

bool initialized = false;

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX (Cities Skylines II)";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      // Flag the shaders when they actually draw, so the health check can tell
      // "replacement never ran" apart from "replacement ran but the upgrade missed".
      custom_shaders[0x73F01A45u].on_drawn = [](reshade::api::command_list*) { g_scene_shader_drawn = true; };
      custom_shaders[0xDD2F76F2u].on_drawn = [](reshade::api::command_list*) { g_scene_shader_drawn = true; };
      reshade::register_event<reshade::addon_event::present>(OnHealthCheckPresent);
      reshade::register_event<reshade::addon_event::create_resource>(OnCheckR9G9B9E5Support);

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
              .labels = {
                  "Disabled",
                  "Enabled",
              },
              .on_change_value = [](float previous, float current) { renodx::mods::swapchain::prevent_full_screen = (current == 1.f); },
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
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
              .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
              .on_change_value = [](float previous, float current) {
                bool is_hdr10 = current == 4;
                shader_injection.swap_chain_encoding_color_space = (is_hdr10 ? 1.f : 0.f);
                // return void
              },
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          bool is_hdr10 = setting->GetValue() == 4;
          renodx::mods::swapchain::SetUseHDR10(is_hdr10);
          renodx::mods::swapchain::use_resize_buffer = setting->GetValue() < 4;
          shader_injection.swap_chain_encoding_color_space = is_hdr10 ? 1.f : 0.f;
          settings.push_back(setting);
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
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          bool use_device_proxy = setting->GetValue() == 1.f;
          renodx::mods::swapchain::use_device_proxy = use_device_proxy;
          renodx::mods::swapchain::set_color_space = !use_device_proxy;
          if (use_device_proxy) {
            reshade::register_event<reshade::addon_event::present>(OnPresent);
          } else {
            shader_injection.custom_flip_uv_y = 0.f;
          }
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
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          bool use_device_proxy =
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
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          bool use_device_proxy =
              renodx::mods::swapchain::device_proxy_wait_idle_destination = (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "R11G11B10Format",
              .binding = &g_r11b10_format,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 2.f,
              .label = "R11G11B10 Upgrade",
              .section = "Resource Upgrades",
              .tooltip = "Scene-chain format in place of R11G11B10. Original keeps the 32-bit game format (banding). "
                         "R9G9B9E5 is a 32-bit shared-exponent HDR format (9-bit mantissa, needs D3D11 feature level 11.1); "
                         "GBuffer3 always stays R11G11B10 (data buffer; the shared exponent would quantize it). "
                         "RGBA16F is 64-bit. Applied on the next launch.",
              .labels = {"Original (R11G11B10)", "R9G9B9E5", "RGBA16F"},
              .is_global = true,
              .is_visible = []() { return settings[0]->GetValue() >= 1; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          settings.push_back(setting);
        }

        for (const auto& [key, format] : UPGRADE_TARGETS) {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "Upgrade_" + key,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = (key == "R8G8B8A8_TYPELESS" || key == "R11G11B10_FLOAT") ? 1.f : 0.f,
              .label = key,
              .section = "Resource Upgrades",
              .labels = {
                  "Off",
                  "Output size",
                  "Output ratio",
                  "Any size",
              },
              .is_global = true,
              .is_visible = []() { return settings[0]->GetValue() >= 2; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          // One-time migration (2026-12-18): upgrading the R11G11B10 scene chain to
          // RGBA16F (create-time) is what removes the sky banding; installs that
          // predate the fix have this stored as 0. Force it once, then respect the ini.
          if (key == "R11G11B10_FLOAT"
              && renodx::utils::settings::ReadGlobalString("R11B10Upgraded").empty()) {
            setting->Set(1.f);
            setting->WriteToConfig(renodx::utils::settings::global_name);
            renodx::utils::settings::WriteGlobalString("R11B10Upgraded", "1");
          }
          settings.push_back(setting);

          auto value = setting->GetValue();
          if (key == "R11G11B10_FLOAT") {
            // The scene-chain format is chosen by the "R11G11B10Format" setting above.
            value = (g_r11b10_format < 0.5f) ? 0.f : UPGRADE_TYPE_OUTPUT_SIZE;
          }
          if (value > 0) {
            auto base_target = renodx::mods::swapchain::SwapChainUpgradeTarget{
                .old_format = format,
                .new_format = reshade::api::format::r16g16b16a16_float,
                .ignore_size = (value == UPGRADE_TYPE_ANY),
                .use_resource_view_cloning = true,
                .aspect_ratio = static_cast<float>((value == UPGRADE_TYPE_OUTPUT_RATIO)
                                                       ? renodx::mods::swapchain::SwapChainUpgradeTarget::BACK_BUFFER
                                                       : renodx::mods::swapchain::SwapChainUpgradeTarget::ANY),
                .usage_include = reshade::api::resource_usage::render_target,
            };
            base_target.dimensions.depth = 1;
            if (key == "R11G11B10_FLOAT") {
              // The R11G11B10 scene chain (CameraColor / CameraColorBufferMipChain,
              // SSSCameraFiltering, CameraSSSDiffuseLighting) is written by compute
              // UAVs. The D3D11 view-cloning path cannot redirect UAV binds, so
              // cloning every R11G11B10 target turned the screen black. Use the
              // create-time upgrade instead: the resource itself is created as
              // R9G9B9E5 or RGBA16F and every view (RTV / SRV / UAV) is remapped. This also
              // removes the undithered 5-bit-mantissa blue quantization that shows
              // up as the sky banding (CameraColor is B10G11R11 in the game).
              base_target.use_resource_view_cloning = false;
              if (g_r11b10_format == 1.f) {
                base_target.new_format = reshade::api::format::r9g9b9e5;
                base_target.view_upgrades = VIEW_UPGRADES_R9G9B9E5;
              }
            }
            if (key == "R8G8B8A8_TYPELESS") {
              // Cities: Skylines II: only the scene LDR target (#0 RenderTexture-2D-3840x2160)
              // and the UI background (#18 UIUserBackground) may be upgraded. Every other
              // match is a GBuffer component and must keep its original format, otherwise
              // water and terrain textures break.
              // FSR creates a second RenderTexture-2D; upgrade both plus the UI background.
              base_target.ignore_size = false;
              base_target.aspect_ratio = renodx::mods::swapchain::SwapChainUpgradeTarget::ANY;
              // Match resources that are exactly the size of the back buffer: works for
              // any resolution and aspect ratio without ever touching smaller intermediates.
              base_target.dimensions.width = renodx::mods::swapchain::SwapChainUpgradeTarget::BACK_BUFFER;
              base_target.dimensions.height = renodx::mods::swapchain::SwapChainUpgradeTarget::BACK_BUFFER;
              for (const int index : {0}) {
                auto target = base_target;
                target.index = index;
                renodx::mods::swapchain::swap_chain_upgrade_targets.push_back(target);
              }
            } else {
              renodx::mods::swapchain::swap_chain_upgrade_targets.push_back(base_target);
            }
            std::stringstream s;
            s << "Applying user resource upgrade for ";
            s << format << ": " << value;
            reshade::log::message(reshade::log::level::info, s.str().c_str());
          }
        }
        EnsureR11KeepOriginalTarget();

        // Hide (but keep registered) the settings that can break the HDR path: erasing
        // them would stop their values from being applied to shader_injection.
        // ColorGradeScene is hidden because it is dead in this addon: the game's scene
        // grading is baked into the replaced compute shader (0xE363E5C8) and no separate
        // ungraded input exists for the strength blend, so renodx::draw never reads it.
        for (auto* setting : settings) {
          const bool hide = setting->key == "SwapChainEncoding"
                            || setting->key == "SwapChainDeviceProxy"
                            || setting->key == "SwapChainDeviceProxyBaseWaitIdle"
                            || setting->key == "SwapChainDeviceProxyProxyWaitIdle"
                            || setting->key == "ColorGradeScene"
                            || (setting->key.starts_with("Upgrade_")
                                && setting->key != "Upgrade_R8G8B8A8_TYPELESS");
          if (hide) {
            setting->is_visible = []() { return false; };
          }
        }

        initialized = true;
      }

      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
      reshade::unregister_event<reshade::addon_event::create_resource>(OnCheckR9G9B9E5Support);
      reshade::unregister_event<reshade::addon_event::create_swapchain>(OnCreateSwapchainDetect);
      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);

  if (fdw_reason == DLL_PROCESS_ATTACH) {
    // First-run defaults are tracked with sentinel keys (like ToneMapperWired) rather than
    // by probing the numeric setting keys: config reads at addon load were unreliable for
    // those, which made the default re-apply on every launch.
    g_tone_map_first_run = renodx::utils::settings::ReadGlobalString("SdrToneMapWired").empty();
    g_tone_map_key_existed = !renodx::utils::settings::ReadGlobalString("ToneMapType").empty();
    g_r11b10_format_first_run = renodx::utils::settings::ReadGlobalString("R11G11B10FormatWired").empty();
    g_r11b10_format_key_existed = !renodx::utils::settings::ReadGlobalString("R11G11B10Format").empty();
    // One-time migration: "Tone Mapper" used to be a dead setting - no shader read
    // tone_map_type - and installs carry the old default RenoDRT (3) in ReShade.ini.
    // Now that the tone mapper is actually applied in the scene encode shaders,
    // reset legacy installs to Vanilla (0) so the look does not change under them.
    // Runs once, tracked by a global ini key; afterwards user choices are kept.
    if (renodx::utils::settings::ReadGlobalString("ToneMapperWired").empty()) {
      renodx::utils::settings::UpdateSetting("ToneMapType", 0.f);
      renodx::utils::settings::WriteGlobalString("ToneMapperWired", "1");
      reshade::log::message(reshade::log::level::info,
                            "[CS2] tone mapper migration: legacy ToneMapType reset to Vanilla.");
    }
    reshade::register_event<reshade::addon_event::create_swapchain>(OnCreateSwapchainDetect);
  }

  renodx::mods::swapchain::Use(fdw_reason, &shader_injection);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  return TRUE;
}

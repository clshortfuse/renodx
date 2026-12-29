/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0
#define RENODX_MODS_SWAPCHAIN_VERSION 2

#ifndef RENODX_WAIT_FOR_DEBUGGER
#define RENODX_WAIT_FOR_DEBUGGER 0
#endif

#include <Windows.h>
#include <detours.h>
#include <intrin.h>

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>

#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../utils/settings.hpp"
#include "./shared.h"

#ifndef RENODX_GHOSTS_TONEMAPPER_LAYOUT_VERSION
#error "CODGHOSTS: shared.h is outdated. Replace shared.h with the matching Ghosts tonemapper version from the same package."
#elif RENODX_GHOSTS_TONEMAPPER_LAYOUT_VERSION < 3
#error "CODGHOSTS: shared.h is missing the compatible addon-control layout. Replace shared.h from the same package."
#endif

namespace {

renodx::mods::shader::CustomShaders custom_shaders = {
    // CustomShaderEntry(0x00000000),
    // CustomSwapchainShader(0x00000000),
    // BypassShaderEntry(0x00000000),
    __ALL_CUSTOM_SHADERS
};

ShaderInjectData shader_injection;

float current_settings_mode = 0;
float ghosts_raw_mouse_fix = 1.f;

std::atomic<HWND> game_window{nullptr};
std::atomic_bool raw_mouse_capture_active{false};
std::atomic<LONG> raw_delta_x{0};
std::atomic<LONG> raw_delta_y{0};
std::atomic<int> last_center_x{0};
std::atomic<int> last_center_y{0};
std::atomic<ULONGLONG> last_set_cursor_tick{0};
std::atomic<DWORD> raw_input_thread_id{0};
std::atomic_bool logged_raw_mouse_active{false};

std::uintptr_t game_image_start = 0;
std::uintptr_t game_image_end = 0;
std::once_flag raw_input_thread_once;
bool mouse_hooks_installed = false;

decltype(&GetCursorPos) original_get_cursor_pos = nullptr;
decltype(&SetCursorPos) original_set_cursor_pos = nullptr;
decltype(&SetPriorityClass) original_set_priority_class = nullptr;

LRESULT CALLBACK RawMouseWndProc(HWND hwnd, UINT msg, WPARAM w_param, LPARAM l_param) {
  if (msg == WM_INPUT) {
    RAWINPUT raw = {};
    UINT size = sizeof(raw);
    if (GetRawInputData(
            reinterpret_cast<HRAWINPUT>(l_param),
            RID_INPUT,
            &raw,
            &size,
            sizeof(RAWINPUTHEADER)) != static_cast<UINT>(-1)) {
      if (raw.header.dwType == RIM_TYPEMOUSE
          && (raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0u
          && raw_mouse_capture_active.load(std::memory_order_relaxed)) {
        raw_delta_x.fetch_add(raw.data.mouse.lLastX, std::memory_order_relaxed);
        raw_delta_y.fetch_add(raw.data.mouse.lLastY, std::memory_order_relaxed);
      }
    }
    return 0;
  }
  return DefWindowProcW(hwnd, msg, w_param, l_param);
}

BOOL WINAPI HookSetCursorPos(int x, int y) {
  const auto ret_addr = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
  const bool from_game_exe = (ret_addr >= game_image_start && ret_addr < game_image_end);
  if (from_game_exe && ghosts_raw_mouse_fix >= 0.5f) {
    const HWND target_hwnd = game_window.load(std::memory_order_relaxed);
    if (target_hwnd != nullptr && GetForegroundWindow() == target_hwnd) {
      last_center_x.store(x, std::memory_order_relaxed);
      last_center_y.store(y, std::memory_order_relaxed);
      last_set_cursor_tick.store(GetTickCount64(), std::memory_order_relaxed);
      raw_mouse_capture_active.store(true, std::memory_order_relaxed);
    }
  }
  return original_set_cursor_pos(x, y);
}

BOOL WINAPI HookGetCursorPos(LPPOINT pt) {
  const BOOL ok = original_get_cursor_pos(pt);
  if (ok == FALSE || pt == nullptr || ghosts_raw_mouse_fix < 0.5f) return ok;

  const auto ret_addr = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
  const bool from_game_exe = (ret_addr >= game_image_start && ret_addr < game_image_end);
  if (!from_game_exe) return ok;

  const HWND target_hwnd = game_window.load(std::memory_order_relaxed);
  const bool foreground = (target_hwnd != nullptr && GetForegroundWindow() == target_hwnd);
  const bool recently_centered =
      ((GetTickCount64() - last_set_cursor_tick.load(std::memory_order_relaxed)) <= 200u);

  CURSORINFO cursor_info = {.cbSize = sizeof(CURSORINFO)};
  const bool cursor_hidden =
      (GetCursorInfo(&cursor_info) != FALSE) && ((cursor_info.flags & CURSOR_SHOWING) == 0u);

  if (foreground && recently_centered && cursor_hidden) {
    raw_mouse_capture_active.store(true, std::memory_order_relaxed);
    const LONG dx = raw_delta_x.exchange(0, std::memory_order_relaxed);
    const LONG dy = raw_delta_y.exchange(0, std::memory_order_relaxed);
    pt->x = last_center_x.load(std::memory_order_relaxed) + dx;
    pt->y = last_center_y.load(std::memory_order_relaxed) + dy;
    if (!logged_raw_mouse_active.exchange(true, std::memory_order_relaxed)) {
      reshade::log::message(reshade::log::level::info, "CODGHOSTS: Raw mouse input active.");
    }
  } else {
    raw_mouse_capture_active.store(false, std::memory_order_relaxed);
    raw_delta_x.store(0, std::memory_order_relaxed);
    raw_delta_y.store(0, std::memory_order_relaxed);
  }
  return ok;
}

BOOL WINAPI HookSetPriorityClass(HANDLE h_process, DWORD dw_priority_class) {
  if (ghosts_raw_mouse_fix >= 0.5f
      && h_process == GetCurrentProcess()
      && (dw_priority_class == HIGH_PRIORITY_CLASS
          || dw_priority_class == ABOVE_NORMAL_PRIORITY_CLASS
          || dw_priority_class == REALTIME_PRIORITY_CLASS)) {
    dw_priority_class = NORMAL_PRIORITY_CLASS;
  }
  return original_set_priority_class(h_process, dw_priority_class);
}

constexpr float TONE_MAP_TYPE_VANILLA = 0.f;
constexpr float TONE_MAP_TYPE_RENODRT = 3.f;
constexpr float TONE_MAP_TYPE_PRISM = 4.f;
constexpr float TONE_MAP_TYPE_PSYCHOV35 = 35.f;

inline bool IsCustomToneMapperEnabled() {
  return shader_injection.tone_map_type != TONE_MAP_TYPE_VANILLA;
}

inline bool IsRenoDRTEnabled() {
  return shader_injection.tone_map_type == TONE_MAP_TYPE_RENODRT;
}

inline bool IsPsychoV35Enabled() {
  return shader_injection.tone_map_type == TONE_MAP_TYPE_PSYCHOV35;
}

inline bool IsEnergyConservingBloomEnabled() {
  return shader_injection.bloom_mode < 0.5f;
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
        .default_value = 1.f,
        .can_reset = true,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Sets the tone mapper type",
        .labels = {"Vanilla", "RenoDRT", "PsychoV35", "PrismTM"},
        .parse = [](float value) {
          if (value < 0.5f) return TONE_MAP_TYPE_VANILLA;
          if (value < 1.5f) return TONE_MAP_TYPE_RENODRT;
          if (value < 2.5f) return TONE_MAP_TYPE_PSYCHOV35;
          return TONE_MAP_TYPE_PRISM;
        },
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
        .binding = &shader_injection.tone_map_per_channel,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Scaling",
        .section = "Tone Mapping",
        .tooltip = "Luminance scales colors consistently while per-channel saturates and blows out sooner",
        .labels = {"Luminance", "Per Channel"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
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
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return false; },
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
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueCorrection",
        .binding = &shader_injection.tone_map_hue_correction,
        .default_value = 0.f,
        .label = "Hue Correction",
        .section = "Tone Mapping",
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
        .default_value = 50.f,
        .label = "Hue Shift",
        .section = "Tone Mapping",
        .tooltip = "Hue-shift emulation strength.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return false; },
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
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return false; },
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
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return false; },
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
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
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
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV35Compression",
        .binding = &shader_injection.psychov24_compression,
        .default_value = 0.f,
        .label = "PsychoV35 Compression",
        .section = "Color Grading",
        .tooltip = "PsychoV35 shoulder curve. 0 = auto compression, 50 = 1.00, 100 = 2.00.",
        .min = 0.f,
        .max = 400.f,
        .format = "%.2f",
        .is_enabled = []() { return IsPsychoV35Enabled(); },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV35ConeResponse",
        .binding = &shader_injection.psychov24_cone_response,
        .default_value = 50.f,
        .label = "PsychoV35 Cone Response",
        .section = "Color Grading",
        .tooltip = "Scales PsychoV35 cone response. 50 = 1.00 neutral.",
        .min = 0.5f,
        .max = 100.f,
        .format = "%.2f",
        .is_enabled = []() { return IsPsychoV35Enabled(); },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV35Purity",
        .binding = &shader_injection.psychov24_highlight_saturation,
        .default_value = 100.f,
        .label = "PsychoV35 Purity",
        .section = "Color Grading",
        .tooltip = "Controls PsychoV35 adaptation-relative LMS purity. 100% = neutral.",
        .min = 0.f,
        .max = 200.f,
        .format = "%.0f%%",
        .is_enabled = []() { return IsPsychoV35Enabled(); },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV35GamutCompression",
        .binding = &shader_injection.psychov24_gamut_compression,
        .default_value = 100.f,
        .label = "PsychoV35 Gamut Compression",
        .section = "Color Grading",
        .tooltip = "PsychoV35 gamut compression strength.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.0f%%",
        .is_enabled = []() { return IsPsychoV35Enabled(); },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV35GamutMode",
        .binding = &shader_injection.psychov24_gamut_mode,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "PsychoV35 Gamut Mode",
        .section = "Color Grading",
        .labels = {"BT709", "BT2020"},
        .is_enabled = []() { return IsPsychoV35Enabled(); },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    // Prism uses the supplied fixed curve/matrices; general color controls apply.
    new renodx::utils::settings::Setting{
        .key = "ColorGradeScene",
        .binding = &shader_injection.color_grade_strength,
        .default_value = 100.f,
        .label = "Scene Grading",
        .section = "Color Grading",
        .tooltip = "Controls the original game 3D LUT strength in HDR. 0% = no authored LUT, 100% = full authored LUT.",
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.01f; },
    },

    new renodx::utils::settings::Setting{
        .key = "AutoExposureStrength",
        .binding = &shader_injection.fxAutoExposure,
        .default_value = 100.f,
        .label = "Auto Exposure Strength",
        .section = "Effects",
        .tooltip = "Reduces the magnitude of the game's incoming exposure changes in HDR. 100% = original game exposure, 60% = calmer HDR adaptation, 0% = neutral exposure scale of 1.0. This damps pumping/flicker but does not add temporal history.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.0f%%",
        .parse = [](float value) { return value * 0.01f; },
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "AutoExposureMode",
        .binding = &shader_injection.auto_exposure_smoothing,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Auto Exposure Mode",
        .section = "Effects",
        .tooltip = "HDR Smooth filters small exposure fluctuations in stops using existing history. Original retains the game movement limiter. Vanilla always uses original adaptation at full speed.",
        .labels = {"Original", "HDR Smooth"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "AutoExposureAdaptationSpeed",
        .binding = &shader_injection.auto_exposure_adaptation_speed,
        .default_value = 100.f,
        .label = "Auto Exposure Adapt Speed",
        .section = "Effects",
        .tooltip = "Controls the adaptation rate. HDR Smooth also filters small changes; Original at 100% restores the game adaptation. 20% is the default; 0% holds exposure within the current game limits.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.0f%%",
        .parse = [](float value) { return value * 0.01f; },
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "BlurStrength",
        .binding = &shader_injection.blur_strength,
        .default_value = 100.f,
        .label = "Blur Strength",
        .section = "Effects",
        .tooltip = "Controls the custom HDR-safe blur pass. 0% = unblurred source, 100% = original game blur.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.0f%%",
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "BloomStrength",
        .binding = &shader_injection.fxBloom,
        .default_value = 30.f,
        .label = "Bloom Blend",
        .section = "Effects",
        .tooltip = "Blends the scene toward the bloom blur in Energy-Conserving mode. 0% keeps the source scene; 100% uses the blurred scene. Vanilla uses the game's original bloom settings.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.0f%%",
        .parse = [](float value) { return value * 0.01f; },
        .is_enabled = []() { return IsEnergyConservingBloomEnabled(); },
    },
    new renodx::utils::settings::Setting{
        .key = "BloomInternalBlend",
        .binding = &shader_injection.bloom_internal_blend,
        .default_value = 85.f,
        .label = "Bloom Internal Blend",
        .section = "Effects",
        .tooltip = "Blends each bloom blur pass between its input and blurred output. 85% approximates the article's internal upsample blend; lower values retain more sharp HDR detail.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.0f%%",
        .parse = [](float value) { return value * 0.01f; },
        .is_enabled = []() { return IsEnergyConservingBloomEnabled(); },
    },
    new renodx::utils::settings::Setting{
        // Keep saved energy-conserving index 0; replace the retired mode 1 with vanilla.
        .key = "BloomCompositeMode",
        .binding = &shader_injection.bloom_mode,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Bloom Mode",
        .section = "Effects",
        .tooltip = "Vanilla restores the game's original threshold, Gaussian blur and bloom composite. Energy-Conserving removes the threshold and blends the scene toward the blur using Bloom Blend and Bloom Internal Blend.",
        .labels = {"Energy-Conserving", "Vanilla"},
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
        .is_visible = []() { return current_settings_mode >= 1; },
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
            if (value == 0) return shader_injection.gamma_correction + 1.f;
            return value - 1.f; },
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
            if (value == 0) return shader_injection.intermediate_encoding;
            return value - 1.f; },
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
        .default_value = 1.f,
        .label = "Clamp Color Space",
        .section = "Display Output",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "GhostsRawMouseFix",
        .binding = &ghosts_raw_mouse_fix,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 1.f,
        .label = "Raw Mouse & Priority Fix",
        .section = "Advanced",
        .tooltip = "Replaces legacy GetCursorPos/SetCursorPos polling with true WM_INPUT raw mouse deltas and prevents HIGH_PRIORITY_CLASS input starvation.",
        .is_global = true,
    },
};

const std::unordered_map<std::string, reshade::api::format> UPGRADE_TARGETS = {
    /* {"R8G8B8A8_TYPELESS", reshade::api::format::r8g8b8a8_typeless},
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
    {"R16G16B16A16_TYPELESS", reshade::api::format::r16g16b16a16_typeless}, */
};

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

void OnPresent(reshade::api::command_queue* queue,
               reshade::api::swapchain* swapchain,
               const reshade::api::rect* source_rect,
               const reshade::api::rect* dest_rect,
               uint32_t dirty_rect_count,
               const reshade::api::rect* dirty_rects) {
  if (swapchain != nullptr) {
    game_window.store(static_cast<HWND>(swapchain->get_hwnd()), std::memory_order_relaxed);
  }

  std::call_once(raw_input_thread_once, []() {
    if (ghosts_raw_mouse_fix >= 0.5f && original_set_priority_class != nullptr) {
      const DWORD priority = GetPriorityClass(GetCurrentProcess());
      if (priority == HIGH_PRIORITY_CLASS
          || priority == ABOVE_NORMAL_PRIORITY_CLASS
          || priority == REALTIME_PRIORITY_CLASS) {
        original_set_priority_class(GetCurrentProcess(), NORMAL_PRIORITY_CLASS);
      }
    }

    // Dedicated message-only window thread sleeps in GetMessageW at 0% CPU and
    // never touches IW6's PeekMessage loop.
    std::thread([]() {
      raw_input_thread_id.store(GetCurrentThreadId(), std::memory_order_relaxed);
      const HINSTANCE instance = GetModuleHandleW(nullptr);
      const WNDCLASSEXW wc = {
          .cbSize = sizeof(WNDCLASSEXW),
          .lpfnWndProc = RawMouseWndProc,
          .hInstance = instance,
          .lpszClassName = L"RenoDXGhostsRawMouse",
      };
      RegisterClassExW(&wc);

      if (HWND raw_hwnd = CreateWindowExW(
              0,
              wc.lpszClassName,
              L"",
              0,
              0,
              0,
              0,
              0,
              HWND_MESSAGE,
              nullptr,
              instance,
              nullptr);
          raw_hwnd != nullptr) {
        const RAWINPUTDEVICE rid = {
            .usUsagePage = 0x01,
            .usUsage = 0x02,
            .dwFlags = RIDEV_INPUTSINK,
            .hwndTarget = raw_hwnd,
        };
        if (RegisterRawInputDevices(&rid, 1, sizeof(rid)) != FALSE) {
          MSG msg = {};
          while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
          }
        }
        DestroyWindow(raw_hwnd);
      }
      UnregisterClassW(wc.lpszClassName, instance);
      raw_input_thread_id.store(0, std::memory_order_relaxed);
    }).detach();
  });

  if (renodx::mods::swapchain::use_device_proxy) {
    auto* device = queue->get_device();
    if (device->get_api() == reshade::api::device_api::opengl) {
      shader_injection.custom_flip_uv_y = 1.f;
    }
  }
}

bool initialized = false;

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX (Generic)";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;
#if RENODX_WAIT_FOR_DEBUGGER
      OutputDebugStringA("[RenoDX Addon] Waiting for debugger before initialization...\n");
      while (IsDebuggerPresent() == FALSE) {
        Sleep(100);
      }
      DebugBreak();
#endif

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
              .default_value = 5.f,
              .label = "Encoding",
              .section = "Display Output",
              .labels = {"None", "SRGB", "2.2", "2.4", "HDR10", "scRGB"},
              .is_enabled = []() { return IsCustomToneMapperEnabled(); },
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
              // BO2 currently requires the proxy shader for correct scRGB/nits scaling.
              // The proxy-off direct test bypassed that scaling and peaked near 80 nits.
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
          if (!use_device_proxy) {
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

        for (const auto& [key, format] : UPGRADE_TARGETS) {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "Upgrade_" + key,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = key,
              .section = "Resource Upgrades",
              .labels = {
                  "Off",
                  "Output size",
                  "Output ratio",
                  "Any size",
              },
              .is_global = true,
              .is_visible = []() { return false; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          settings.push_back(setting);

          auto value = setting->GetValue();
          if (value > 0) {
            renodx::mods::swapchain::resource_upgrade_infos.push_back({
                .old_format = format,
                .new_format = reshade::api::format::r16g16b16a16_float,
                .ignore_size = (value == UPGRADE_TYPE_ANY),
                .use_resource_view_cloning = true,
                .aspect_ratio = static_cast<float>((value == UPGRADE_TYPE_OUTPUT_RATIO)
                                                       ? renodx::mods::swapchain::SwapChainUpgradeTarget::BACK_BUFFER
                                                       : renodx::mods::swapchain::SwapChainUpgradeTarget::ANY),
                .usage_include = reshade::api::resource_usage::render_target,
            });
            std::stringstream s;
            s << "Applying user resource upgrade for ";
            s << format << ": " << value;
            reshade::log::message(reshade::log::level::info, s.str().c_str());
          }
        }
       // Upgrade BO2 scene render targets at supported aspect ratios.
const reshade::api::format scene_intermediate_formats[] = {
    reshade::api::format::r8g8b8a8_unorm,
    reshade::api::format::r8g8b8a8_typeless,
    reshade::api::format::r8g8b8a8_unorm_srgb,
    reshade::api::format::b8g8r8a8_unorm,
    reshade::api::format::r10g10b10a2_unorm,
    reshade::api::format::b10g10r10a2_unorm,
};

const float scene_intermediate_aspect_ratios[] = {
    16.f / 9.f,    // Standard widescreen
    24.f / 10.f,   // 3840x1600
    43.f / 18.f,   // 3440x1440
    64.f / 27.f,   // 5120x2160
};

for (const auto old_format : scene_intermediate_formats) {
  for (const float aspect_ratio : scene_intermediate_aspect_ratios) {
    renodx::mods::swapchain::resource_upgrade_infos.push_back({
        .old_format = old_format,
        .new_format = reshade::api::format::r16g16b16a16_float,
        .ignore_size = false,
        .aspect_ratio = aspect_ratio,
        .aspect_ratio_tolerance = 0.001f,
        .usage_include = reshade::api::resource_usage::render_target,
        .name = "Scene Intermediate",
    });
  }
}

        if (HMODULE exe_module = GetModuleHandleW(nullptr); exe_module != nullptr) {
          const auto base = reinterpret_cast<std::uintptr_t>(exe_module);
          const auto* dos_header = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
          if (dos_header->e_magic == IMAGE_DOS_SIGNATURE) {
            const auto* nt_headers = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos_header->e_lfanew);
            if (nt_headers->Signature == IMAGE_NT_SIGNATURE) {
              game_image_start = base;
              game_image_end = base + nt_headers->OptionalHeader.SizeOfImage;
            }
          }
        }

        reshade::register_event<reshade::addon_event::present>(OnPresent);

        if (!mouse_hooks_installed && game_image_end > game_image_start) {
          HMODULE user32 = GetModuleHandleW(L"user32.dll");
          HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
          if (user32 != nullptr && kernel32 != nullptr) {
            original_get_cursor_pos = reinterpret_cast<decltype(&GetCursorPos)>(GetProcAddress(user32, "GetCursorPos"));
            original_set_cursor_pos = reinterpret_cast<decltype(&SetCursorPos)>(GetProcAddress(user32, "SetCursorPos"));
            original_set_priority_class = reinterpret_cast<decltype(&SetPriorityClass)>(GetProcAddress(kernel32, "SetPriorityClass"));

            if (original_get_cursor_pos != nullptr
                && original_set_cursor_pos != nullptr
                && original_set_priority_class != nullptr) {
              DetourTransactionBegin();
              DetourUpdateThread(GetCurrentThread());
              LONG err = DetourAttach(&reinterpret_cast<PVOID&>(original_get_cursor_pos), HookGetCursorPos);
              if (err == NO_ERROR) {
                err = DetourAttach(&reinterpret_cast<PVOID&>(original_set_cursor_pos), HookSetCursorPos);
              }
              if (err == NO_ERROR) {
                err = DetourAttach(&reinterpret_cast<PVOID&>(original_set_priority_class), HookSetPriorityClass);
              }
              if (err == NO_ERROR && DetourTransactionCommit() == NO_ERROR) {
                mouse_hooks_installed = true;
              } else {
                DetourTransactionAbort();
              }
            }
          }
        }

        initialized = true;
      }

      break;
    case DLL_PROCESS_DETACH:
      if (const DWORD thread_id = raw_input_thread_id.exchange(0, std::memory_order_relaxed); thread_id != 0u) {
        PostThreadMessageW(thread_id, WM_QUIT, 0, 0);
      }
      if (mouse_hooks_installed) {
        DetourTransactionBegin();
        DetourUpdateThread(GetCurrentThread());
        DetourDetach(&reinterpret_cast<PVOID&>(original_get_cursor_pos), HookGetCursorPos);
        DetourDetach(&reinterpret_cast<PVOID&>(original_set_cursor_pos), HookSetCursorPos);
        DetourDetach(&reinterpret_cast<PVOID&>(original_set_priority_class), HookSetPriorityClass);
        DetourTransactionCommit();
        mouse_hooks_installed = false;
      }
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::mods::swapchain::Use(fdw_reason, &shader_injection);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  return TRUE;
}

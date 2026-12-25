/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#define DIRECTINPUT_VERSION 0x0800

#include <deps/imgui/imgui.h>
#include <dinput.h>
#include <include/reshade.hpp>

#include <detours.h>
#include <embed/shaders.h>

#include <atomic>
#include <cstdint>
#include <mutex>

#include "../../mods/swapchain.hpp"
#include "../../templates/settings.hpp"
#include "../../utils/settings.hpp"
#include "./pipeline_variants.hpp"
#include "./shared.h"

namespace {
namespace doom = renodx::games::doom2016;

using PeekMessageAFn = BOOL(WINAPI*)(LPMSG, HWND, UINT, UINT, UINT);
using PeekMessageWFn = BOOL(WINAPI*)(LPMSG, HWND, UINT, UINT, UINT);
using DirectInput8CreateFn = HRESULT(WINAPI*)(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
using CreateDeviceAFn = HRESULT(STDMETHODCALLTYPE*)(IDirectInput8A*, REFGUID, LPDIRECTINPUTDEVICE8A*, LPUNKNOWN);
using GetDeviceDataAFn = HRESULT(STDMETHODCALLTYPE*)(IDirectInputDevice8A*, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD);

constexpr GUID kIidDirectInput8A = {
    0xBF798030, 0x483A, 0x4DA2, {0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00}};
constexpr GUID kGuidSysMouse = {
    0x6F1D2B60, 0xD5A0, 0x11CF, {0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};

std::atomic<HWND> doom_window = nullptr;
std::atomic_uint64_t present_generation = 0;
float doom_batch_mouse_moves = 1.f;
PeekMessageAFn original_peek_message_a = nullptr;
PeekMessageWFn original_peek_message_w = nullptr;
DirectInput8CreateFn original_direct_input_8_create = nullptr;
CreateDeviceAFn original_create_device_a = nullptr;
GetDeviceDataAFn original_get_device_data_a = nullptr;
std::atomic<IDirectInputDevice8A*> dinput_mouse_device = nullptr;
std::once_flag hook_create_device_once;
std::once_flag hook_get_device_data_once;
std::atomic_bool logged_wm_batch = false;
std::atomic_bool logged_dinput_batch = false;

HRESULT STDMETHODCALLTYPE HookGetDeviceDataA(
    IDirectInputDevice8A* self,
    DWORD cb_object_data,
    LPDIDEVICEOBJECTDATA rgdod,
    LPDWORD in_out,
    DWORD flags) {
  const HRESULT hr = original_get_device_data_a(self, cb_object_data, rgdod, in_out, flags);
  if (FAILED(hr)
      || doom_batch_mouse_moves < 0.5f
      || self != dinput_mouse_device.load(std::memory_order_acquire)
      || rgdod == nullptr
      || in_out == nullptr
      || *in_out <= 1u
      || cb_object_data != sizeof(DIDEVICEOBJECTDATA)
      || (flags & DIGDD_PEEK) != 0u) {
    return hr;
  }

  const DWORD count = *in_out;
  DWORD write_idx = 0;
  bool has_x = false;
  bool has_y = false;
  DWORD x_idx = 0;
  DWORD y_idx = 0;

  for (DWORD i = 0; i < count; ++i) {
    const DIDEVICEOBJECTDATA& ev = rgdod[i];
    if (ev.dwOfs == DIMOFS_X) {
      if (has_x) {
        rgdod[x_idx].dwData = static_cast<DWORD>(
            static_cast<LONG>(rgdod[x_idx].dwData) + static_cast<LONG>(ev.dwData));
        rgdod[x_idx].dwTimeStamp = ev.dwTimeStamp;
        rgdod[x_idx].dwSequence = ev.dwSequence;
      } else {
        x_idx = write_idx;
        rgdod[write_idx++] = ev;
        has_x = true;
      }
      continue;
    }
    if (ev.dwOfs == DIMOFS_Y) {
      if (has_y) {
        rgdod[y_idx].dwData = static_cast<DWORD>(
            static_cast<LONG>(rgdod[y_idx].dwData) + static_cast<LONG>(ev.dwData));
        rgdod[y_idx].dwTimeStamp = ev.dwTimeStamp;
        rgdod[y_idx].dwSequence = ev.dwSequence;
      } else {
        y_idx = write_idx;
        rgdod[write_idx++] = ev;
        has_y = true;
      }
      continue;
    }
    has_x = false;
    has_y = false;
    rgdod[write_idx++] = ev;
  }

  if (write_idx < count && !logged_dinput_batch.exchange(true, std::memory_order_relaxed)) {
    reshade::log::message(reshade::log::level::info, "DOOM: DirectInput8 mouse delta coalescing active.");
  }
  *in_out = write_idx;
  return hr;
}

HRESULT STDMETHODCALLTYPE HookCreateDeviceA(
    IDirectInput8A* self,
    REFGUID rguid,
    LPDIRECTINPUTDEVICE8A* device_out,
    LPUNKNOWN outer) {
  const HRESULT hr = original_create_device_a(self, rguid, device_out, outer);
  if (SUCCEEDED(hr) && device_out != nullptr && *device_out != nullptr && IsEqualGUID(rguid, kGuidSysMouse)) {
    dinput_mouse_device.store(*device_out, std::memory_order_release);
    auto** vtable = *reinterpret_cast<void***>(*device_out);
    std::call_once(hook_get_device_data_once, [vtable]() {
      original_get_device_data_a = reinterpret_cast<GetDeviceDataAFn>(vtable[10]);
      if (original_get_device_data_a != nullptr && DetourTransactionBegin() == NO_ERROR) {
        if (DetourUpdateThread(GetCurrentThread()) == NO_ERROR
            && DetourAttach(&original_get_device_data_a, HookGetDeviceDataA) == NO_ERROR) {
          DetourTransactionCommit();
        } else {
          DetourTransactionAbort();
        }
      }
    });
  }
  return hr;
}

HRESULT WINAPI HookDirectInput8Create(
    HINSTANCE hinst,
    DWORD version,
    REFIID riidltf,
    LPVOID* out,
    LPUNKNOWN outer) {
  const HRESULT hr = original_direct_input_8_create(hinst, version, riidltf, out, outer);
  if (SUCCEEDED(hr) && out != nullptr && *out != nullptr && IsEqualGUID(riidltf, kIidDirectInput8A)) {
    auto** vtable = *reinterpret_cast<void***>(*out);
    std::call_once(hook_create_device_once, [vtable]() {
      original_create_device_a = reinterpret_cast<CreateDeviceAFn>(vtable[3]);
      if (original_create_device_a != nullptr && DetourTransactionBegin() == NO_ERROR) {
        if (DetourUpdateThread(GetCurrentThread()) == NO_ERROR
            && DetourAttach(&original_create_device_a, HookCreateDeviceA) == NO_ERROR) {
          DetourTransactionCommit();
        } else {
          DetourTransactionAbort();
        }
      }
    });
  }
  return hr;
}

template <typename PeekFn>
BOOL HandlePeekMessage(
    PeekFn original_peek,
    LPMSG msg,
    HWND hwnd,
    UINT filter_min,
    UINT filter_max,
    UINT remove_msg) {
  thread_local MSG pending_mouse_move = {};
  thread_local bool has_pending_mouse_move = false;
  thread_local std::uint64_t last_mouse_move_generation = 0;
  thread_local DWORD last_mouse_move_tick = 0;
  thread_local WPARAM last_mouse_move_wparam = 0;

  const HWND game_hwnd = doom_window.load(std::memory_order_relaxed);
  const bool batching = (doom_batch_mouse_moves >= 0.5f) && (game_hwnd != nullptr);
  const bool removing = ((remove_msg & PM_REMOVE) != 0u);
  const bool filter_allows_mouse_move =
      (filter_min == 0u && filter_max == 0u)
      || (WM_MOUSEMOVE >= filter_min && WM_MOUSEMOVE <= filter_max);
  const bool hwnd_matches = (hwnd == nullptr || hwnd == game_hwnd);

  const auto drain_consecutive_mouse_moves = [&](MSG* target) {
    constexpr int MAX_COALESCED = 64;
    for (int i = 0; i < MAX_COALESCED; ++i) {
      MSG next_msg = {};
      if (original_peek(&next_msg, hwnd, filter_min, filter_max, PM_NOREMOVE) == FALSE) {
        break;
      }
      if (next_msg.message != WM_MOUSEMOVE
          || next_msg.hwnd != target->hwnd
          || next_msg.wParam != target->wParam) {
        break;
      }
      if (original_peek(&next_msg, hwnd, filter_min, filter_max, remove_msg) == FALSE) {
        break;
      }
      *target = next_msg;
    }
  };

  const auto requires_cursor_flush = [](UINT message) {
    if (message == WM_MOUSEMOVE) return false;
    return (message >= WM_MOUSEFIRST && message <= WM_MOUSELAST)
           || (message >= WM_KEYFIRST && message <= WM_KEYLAST)
           || message == WM_CLOSE
           || message == WM_QUIT
           || message == WM_ACTIVATE
           || message == WM_SETFOCUS
           || message == WM_KILLFOCUS;
  };

  if (has_pending_mouse_move && msg != nullptr && filter_allows_mouse_move && hwnd_matches) {
    const std::uint64_t current_generation = present_generation.load(std::memory_order_relaxed);
    const DWORD now = GetTickCount();
    const bool frame_advanced =
        !batching
        || (current_generation != last_mouse_move_generation)
        || ((now - last_mouse_move_tick) >= 100u);
    if (removing) {
      drain_consecutive_mouse_moves(&pending_mouse_move);
    }
    if (frame_advanced) {
      *msg = pending_mouse_move;
      if (removing) {
        has_pending_mouse_move = false;
        last_mouse_move_generation = current_generation;
        last_mouse_move_tick = now;
        last_mouse_move_wparam = msg->wParam;
      }
      return TRUE;
    }

    MSG peek_next = {};
    if (original_peek(&peek_next, hwnd, filter_min, filter_max, PM_NOREMOVE) == FALSE) {
      return FALSE;
    }
    if (requires_cursor_flush(peek_next.message)) {
      // Flush the latest cursor position before clicks, keys, or focus/close events.
      *msg = pending_mouse_move;
      if (removing) {
        has_pending_mouse_move = false;
        last_mouse_move_generation = current_generation;
        last_mouse_move_tick = now;
        last_mouse_move_wparam = msg->wParam;
      }
      return TRUE;
    }
    // Let non-click messages (WM_TIMER, WM_SETCURSOR, etc.) pass through without
    // breaking per-frame WM_MOUSEMOVE batching.
    return original_peek(msg, hwnd, filter_min, filter_max, remove_msg);
  }

  for (int skipped = 0; skipped < 64; ++skipped) {
    const BOOL has_msg = original_peek(msg, hwnd, filter_min, filter_max, remove_msg);
    if (has_msg == FALSE
        || !batching
        || msg == nullptr
        || !removing
        || msg->message != WM_MOUSEMOVE
        || msg->hwnd != game_hwnd) {
      return has_msg;
    }

    drain_consecutive_mouse_moves(msg);

    const std::uint64_t current_generation = present_generation.load(std::memory_order_relaxed);
    const DWORD now = GetTickCount();
    const bool same_frame_duplicate =
        (current_generation != 0u)
        && (current_generation == last_mouse_move_generation)
        && ((now - last_mouse_move_tick) < 100u)
        && (msg->wParam == last_mouse_move_wparam);
    if (!same_frame_duplicate) {
      last_mouse_move_generation = current_generation;
      last_mouse_move_tick = now;
      last_mouse_move_wparam = msg->wParam;
      return TRUE;
    }

    if (!logged_wm_batch.exchange(true, std::memory_order_relaxed)) {
      reshade::log::message(reshade::log::level::info, "DOOM: WM_MOUSEMOVE batching active.");
    }

    pending_mouse_move = *msg;
    has_pending_mouse_move = true;
    MSG peek_next = {};
    if (original_peek(&peek_next, hwnd, filter_min, filter_max, PM_NOREMOVE) == FALSE) {
      return FALSE;
    }
    if (requires_cursor_flush(peek_next.message)) {
      has_pending_mouse_move = false;
      last_mouse_move_generation = current_generation;
      last_mouse_move_tick = now;
      last_mouse_move_wparam = msg->wParam;
      return TRUE;
    }
  }
  return FALSE;
}

BOOL WINAPI HookPeekMessageA(LPMSG msg, HWND hwnd, UINT filter_min, UINT filter_max, UINT remove_msg) {
  return HandlePeekMessage(original_peek_message_a, msg, hwnd, filter_min, filter_max, remove_msg);
}

BOOL WINAPI HookPeekMessageW(LPMSG msg, HWND hwnd, UINT filter_min, UINT filter_max, UINT remove_msg) {
  return HandlePeekMessage(original_peek_message_w, msg, hwnd, filter_min, filter_max, remove_msg);
}

ShaderInjectData shader_injection = {
    .peak_nits = 1000.f,
    .paper_white = 203.f,
    .ui_white = 203.f,
    .psycho_compression = 0.f,
    .psycho_cone_response = 1.f,
    .psycho_purity = 1.f,
    .psycho_gamut_compression = 1.f,
    .psycho_gamut_mode = 0.f,
    .hue_correction_mode = 0.f,
    .psycho_vanilla_midgray = 1.f,
    .psycho_vanilla_slope = 1.f,
};

bool IsPsychoEnabled() {
  return shader_injection.tone_mapper == 2.f;
}

renodx::utils::settings::Settings settings = []() {
  auto created = renodx::templates::settings::CreateDefaultSettings({
      {"ToneMapType", {.binding = &shader_injection.tone_mapper, .tooltip = "Vanilla+ extends the game's filmic curve into HDR; PsychoV35 and PrismTM replace the filmic shoulder.", .labels = {"Vanilla", "Vanilla+", "PsychoV35", "PrismTM"}, .parse = [](float value) { return value; }}},
      {"ToneMapPeakNits", {.binding = &shader_injection.peak_nits, .can_reset = true}},
      {"ToneMapGameNits", {.binding = &shader_injection.paper_white}},
      {"ToneMapUINits", {.binding = &shader_injection.ui_white}},
      {"SceneGradeHueShift", {.binding = &shader_injection.hue_preservation, .default_value = 100.f, .label = "SDR Hue Preservation", .tooltip = "Blend from scene color to the original SDR highlight hue.", .is_enabled = []() { return shader_injection.tone_mapper == 1.f && shader_injection.hue_correction_mode >= 0.5f; }, .is_visible = []() { return shader_injection.tone_mapper == 1.f && shader_injection.hue_correction_mode >= 0.5f; }}},
      {"ColorGradeExposure", {.binding = &shader_injection.exposure}},
      {"ColorGradeHighlights", {.binding = &shader_injection.highlights}},
      {"ColorGradeShadows", {.binding = &shader_injection.shadows}},
      {"ColorGradeContrast", {.binding = &shader_injection.contrast}},
      {"ColorGradeSaturation", {.binding = &shader_injection.saturation}},
  });
  created.insert(created.end(), {
      new renodx::utils::settings::Setting{
          .key = "HighlightHueMode",
          .binding = &shader_injection.hue_correction_mode,
          .value_type = renodx::utils::settings::SettingValueType::INTEGER,
          .default_value = 0.f,
          .label = "Vanilla+ Highlight Mode",
          .section = "Tone Mapping",
          .tooltip = "Tonemap Extension extends the original BT.709 Hable curve directly into HDR without hue correction.\n"
                     "SDR Hue Correction aligns HDR highlights toward SDR Hable hues.",
          .labels = {"Tonemap Extension", "SDR Hue Correction"},
          .is_enabled = []() { return shader_injection.tone_mapper == 1.f; },
          .is_visible = []() { return shader_injection.tone_mapper == 1.f; },
      },
      new renodx::utils::settings::Setting{
          .key = "PsychoVanillaMidgray",
          .binding = &shader_injection.psycho_vanilla_midgray,
          .value_type = renodx::utils::settings::SettingValueType::INTEGER,
          .default_value = 1.f,
          .label = "Vanilla Midgray Reference",
          .section = "Tone Mapping",
          .tooltip = "Matches PsychoV35 exposure anchor to DOOM's vanilla Hable midgray (V(x) = 0.18).",
          .labels = {"Off", "On"},
          .is_enabled = []() { return IsPsychoEnabled(); },
          .is_visible = []() { return IsPsychoEnabled(); },
      },
      new renodx::utils::settings::Setting{
          .key = "PsychoVanillaSlope",
          .binding = &shader_injection.psycho_vanilla_slope,
          .value_type = renodx::utils::settings::SettingValueType::INTEGER,
          .default_value = 1.f,
          .label = "Vanilla Tonemapper Slope",
          .section = "Tone Mapping",
          .tooltip = "Matches PsychoV35 baseline cone response to DOOM's vanilla Hable midgray slope (x * V'(x) / V(x)).",
          .labels = {"Off", "On"},
          .is_enabled = []() { return IsPsychoEnabled(); },
          .is_visible = []() { return IsPsychoEnabled(); },
      },
      new renodx::utils::settings::Setting{
          .key = "PsychoCompression",
          .binding = &shader_injection.psycho_compression,
          .default_value = 0.f,
          .label = "PsychoV35 Compression",
          .section = "Tone Mapping",
          .tooltip = "PsychoV35 response compression. 0 = automatic; positive values select a manual response power.",
          .min = 0.f,
          .max = 400.f,
          .format = "%.2f",
          .is_enabled = []() { return IsPsychoEnabled(); },
          .parse = [](float value) { return value * 0.02f; },
          .is_visible = []() { return IsPsychoEnabled() && renodx::templates::settings::current_settings_mode >= 1; },
      },
      new renodx::utils::settings::Setting{
          .key = "PsychoConeResponse",
          .binding = &shader_injection.psycho_cone_response,
          .default_value = 50.f,
          .label = "PsychoV35 Cone Response",
          .section = "Tone Mapping",
          .tooltip = "Scales Psycho cone response relative to vanilla midgray slope. 50 = 1.00 neutral.",
          .min = 0.f,
          .max = 100.f,
          .format = "%.2f",
          .is_enabled = []() { return IsPsychoEnabled(); },
          .parse = [](float value) { return value * 0.02f; },
          .is_visible = []() { return IsPsychoEnabled() && renodx::templates::settings::current_settings_mode >= 1; },
      },
      new renodx::utils::settings::Setting{
          .key = "PsychoPurity",
          .binding = &shader_injection.psycho_purity,
          .default_value = 100.f,
          .label = "PsychoV35 Purity",
          .section = "Tone Mapping",
          .tooltip = "Controls Psycho adaptation-relative LMS purity. 100% = neutral.",
          .min = 0.f,
          .max = 200.f,
          .format = "%.0f%%",
          .is_enabled = []() { return IsPsychoEnabled(); },
          .parse = [](float value) { return value * 0.01f; },
          .is_visible = []() { return IsPsychoEnabled() && renodx::templates::settings::current_settings_mode >= 1; },
      },
      new renodx::utils::settings::Setting{
          .key = "PsychoGamutCompression",
          .binding = &shader_injection.psycho_gamut_compression,
          .default_value = 100.f,
          .label = "PsychoV35 Gamut Compression",
          .section = "Tone Mapping",
          .tooltip = "Controls Psycho target-gamut projection strength.",
          .min = 0.f,
          .max = 100.f,
          .format = "%.0f%%",
          .is_enabled = []() { return IsPsychoEnabled(); },
          .parse = [](float value) { return value * 0.01f; },
          .is_visible = []() { return IsPsychoEnabled() && renodx::templates::settings::current_settings_mode >= 2; },
      },
      new renodx::utils::settings::Setting{
          .key = "PsychoGamutMode",
          .binding = &shader_injection.psycho_gamut_mode,
          .value_type = renodx::utils::settings::SettingValueType::INTEGER,
          .default_value = 0.f,
          .label = "PsychoV35 Gamut Mode",
          .section = "Tone Mapping",
          .labels = {"BT709", "BT2020"},
          .is_enabled = []() { return IsPsychoEnabled(); },
          .is_visible = []() { return IsPsychoEnabled() && renodx::templates::settings::current_settings_mode >= 2; },
      },
      new renodx::utils::settings::Setting{
          .key = "DoomBatchMouseMoves",
          .binding = &doom_batch_mouse_moves,
          .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
          .default_value = 1.f,
          .label = "Batch Pause Menu Mouse Moves",
          .section = "Advanced",
          .tooltip = "Coalesce high-polling-rate WM_MOUSEMOVE events to one per frame to prevent pause-menu FPS drops.",
          .is_global = true,
      },
  });
  return created;
}();

void OnPresetOff() {
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", 0.f},
      {"ToneMapPeakNits", 203.f},
      {"ToneMapGameNits", 203.f},
      {"ToneMapUINits", 203.f},
      {"HighlightHueMode", 0.f},
      {"SceneGradeHueShift", 100.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"PsychoVanillaMidgray", 1.f},
      {"PsychoVanillaSlope", 1.f},
      {"PsychoCompression", 0.f},
      {"PsychoConeResponse", 50.f},
      {"PsychoPurity", 100.f},
      {"PsychoGamutCompression", 100.f},
      {"PsychoGamutMode", 0.f},
  });
}

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool) {
  doom_window.store(static_cast<HWND>(swapchain->get_hwnd()), std::memory_order_relaxed);
  const auto format = swapchain->get_device()->get_resource_desc(swapchain->get_back_buffer(0)).texture.format;
  shader_injection.scrgb = (reshade::api::format_to_default_typed(format) == reshade::api::format::r16g16b16a16_float
                            && swapchain->get_color_space() == reshade::api::color_space::extended_srgb_linear)
                               ? 1.f
                               : 0.f;
  doom::scrgb_active.store(shader_injection.scrgb == 1.f);
  if (shader_injection.scrgb == 0.f) {
    reshade::log::message(reshade::log::level::warning, "DOOM 2016: scRGB unavailable, retaining SDR shaders.");
  }
}

void OnPresent(
    reshade::api::command_queue*,
    reshade::api::swapchain*,
    const reshade::api::rect*,
    const reshade::api::rect*,
    std::uint32_t,
    const reshade::api::rect*) {
  present_generation.fetch_add(1, std::memory_order_relaxed);
}

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "DOOM Vulkan scRGB";

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
  if (reason != DLL_PROCESS_ATTACH) return TRUE;
  const auto layer = GetModuleHandleW(L"ReShade64.dll");
  if (!layer) return FALSE;
  doom::reshade_get_instance_proc_addr = reinterpret_cast<PFN_vkGetInstanceProcAddr>(GetProcAddress(layer, "vkGetInstanceProcAddr"));
  doom::reshade_get_device_proc_addr = reinterpret_cast<PFN_vkGetDeviceProcAddr>(GetProcAddress(layer, "vkGetDeviceProcAddr"));
  if (!doom::reshade_get_instance_proc_addr || !doom::reshade_get_device_proc_addr) return FALSE;
  if (!reshade::register_addon(module)) return FALSE;

  const HMODULE user32 = GetModuleHandleW(L"user32.dll");
  if (user32 != nullptr) {
    original_peek_message_a = reinterpret_cast<PeekMessageAFn>(GetProcAddress(user32, "PeekMessageA"));
    original_peek_message_w = reinterpret_cast<PeekMessageWFn>(GetProcAddress(user32, "PeekMessageW"));
  }
  const HMODULE dinput8 = GetModuleHandleW(L"dinput8.dll");
  if (dinput8 != nullptr) {
    original_direct_input_8_create = reinterpret_cast<DirectInput8CreateFn>(GetProcAddress(dinput8, "DirectInput8Create"));
  }

  // Vulkan clients cache these function pointers for the lifetime of the process.
  HMODULE pinned = nullptr;
  if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                          reinterpret_cast<LPCWSTR>(module), &pinned)
      || DetourTransactionBegin() != NO_ERROR) {
    reshade::unregister_addon(module);
    return FALSE;
  }
  if (DetourUpdateThread(GetCurrentThread()) != NO_ERROR
      || DetourAttach(&doom::reshade_get_instance_proc_addr, doom::HookGetInstanceProcAddr) != NO_ERROR
      || DetourAttach(&doom::reshade_get_device_proc_addr, doom::HookGetDeviceProcAddr) != NO_ERROR
      || (original_peek_message_a != nullptr && DetourAttach(&original_peek_message_a, HookPeekMessageA) != NO_ERROR)
      || (original_peek_message_w != nullptr && DetourAttach(&original_peek_message_w, HookPeekMessageW) != NO_ERROR)
      || (original_direct_input_8_create != nullptr && DetourAttach(&original_direct_input_8_create, HookDirectInput8Create) != NO_ERROR)) {
    DetourTransactionAbort();
    reshade::unregister_addon(module);
    return FALSE;
  }
  if (DetourTransactionCommit() != NO_ERROR) {
    reshade::unregister_addon(module);
    return FALSE;
  }
  reshade::log::message(reshade::log::level::info, "DOOM: native Vulkan pipeline hooks attached.");

  doom::injection_data = &shader_injection;
  reshade::register_event<reshade::addon_event::init_device>(doom::OnInitDevice);
  reshade::register_event<reshade::addon_event::destroy_device>(doom::OnDestroyDevice);
  reshade::register_event<reshade::addon_event::create_pipeline_layout>(doom::OnCreatePipelineLayout);
  reshade::register_event<reshade::addon_event::init_pipeline_layout>(doom::OnInitPipelineLayout);
  reshade::register_event<reshade::addon_event::destroy_pipeline_layout>(doom::OnDestroyPipelineLayout);
  reshade::register_event<reshade::addon_event::destroy_pipeline>(doom::OnDestroyPipeline);
  reshade::register_event<reshade::addon_event::bind_pipeline>(doom::OnBindPipeline);

  renodx::utils::settings::Use(reason, &settings, &OnPresetOff);
  renodx::mods::swapchain::prevent_full_screen = false;
  renodx::mods::swapchain::force_borderless = false;
  renodx::mods::swapchain::force_screen_tearing = false;
  renodx::mods::swapchain::SetUseHDR10(false);
  renodx::mods::swapchain::Use(reason);
  reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
  reshade::register_event<reshade::addon_event::present>(OnPresent);
  return TRUE;
}

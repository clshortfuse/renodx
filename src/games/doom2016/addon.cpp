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
#include <cstring>
#include <mutex>
#include <string_view>

#include "../../mods/swapchain.hpp"
#include "../../templates/settings.hpp"
#include "../../utils/settings.hpp"
#include "./pipeline_variants.hpp"
#include "./shared.h"

namespace {
namespace doom = renodx::games::doom2016;

using DirectInput8CreateFn = HRESULT(WINAPI*)(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
using CreateDeviceAFn = HRESULT(STDMETHODCALLTYPE*)(IDirectInput8A*, REFGUID, LPDIRECTINPUTDEVICE8A*, LPUNKNOWN);
using GetDeviceDataAFn = HRESULT(STDMETHODCALLTYPE*)(IDirectInputDevice8A*, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD);
using CursorUpdateTraceResultsFn = void(__fastcall*)(void*, void*);
using LocalTraceFn = void*(__fastcall*)(const void*, void*, const void*, const void*, const void*);
using MenuShellIsActiveFn = bool(__fastcall*)(void*);

constexpr GUID kIidDirectInput8A = {
    0xBF798030, 0x483A, 0x4DA2, {0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00}};
constexpr GUID kGuidSysMouse = {
    0x6F1D2B60, 0xD5A0, 0x11CF, {0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};

float doom_batch_mouse_moves = 1.f;
DirectInput8CreateFn original_direct_input_8_create = nullptr;
CreateDeviceAFn original_create_device_a = nullptr;
GetDeviceDataAFn original_get_device_data_a = nullptr;
CursorUpdateTraceResultsFn original_cursor_update_trace_results = nullptr;
LocalTraceFn original_local_trace = nullptr;
void* const* menu_shell_global = nullptr;
std::atomic<IDirectInputDevice8A*> dinput_mouse_device = nullptr;
std::once_flag hook_create_device_once;
std::once_flag hook_get_device_data_once;
std::atomic_bool logged_dinput_batch = false;
std::atomic_bool logged_cursor_trace_skip = false;
std::atomic_bool logged_compressed_mesh_skip = false;
thread_local bool in_cursor_trace = false;

void __fastcall HookCursorUpdateTraceResults(void* cursor, void* render_world) {
  if (doom_batch_mouse_moves >= 0.5f && cursor != nullptr) {
    // 2D fullscreen shell menus (pause, main, settings) never read idCursor's
    // 3D world trace results; skip the trace completely while a shell menu is active.
    if (menu_shell_global != nullptr) {
      void* const menu_shell = *menu_shell_global;
      if (menu_shell != nullptr) {
        auto* const* vtable = *reinterpret_cast<void* const* const*>(menu_shell);
        const auto is_active = reinterpret_cast<MenuShellIsActiveFn>(vtable[0x68 / sizeof(void*)]);
        if (is_active != nullptr && is_active(menu_shell)) {
          static_cast<std::uint8_t*>(cursor)[1] = 0u;
          if (!logged_cursor_trace_skip.exchange(true, std::memory_order_relaxed)) {
            reshade::log::message(reshade::log::level::info, "DOOM: skipped 3D cursor world raytrace while shell menu is active.");
          }
          return;
        }
      }
    }

    struct CursorTraceScope {
      bool previous;
      CursorTraceScope() : previous(in_cursor_trace) { in_cursor_trace = true; }
      ~CursorTraceScope() { in_cursor_trace = previous; }
    } scope;
    original_cursor_update_trace_results(cursor, render_world);
    return;
  }

  original_cursor_update_trace_results(cursor, render_world);
}

void* __fastcall HookLocalTrace(
    const void* tri,
    void* out,
    const void* start,
    const void* end,
    const void* parms) {
  if (in_cursor_trace && doom_batch_mouse_moves >= 0.5f && tri != nullptr && out != nullptr) {
    // During cursor raycasts (e.g. non-shell menus), avoid CPU-decompressing
    // compressed GPU static world meshes via idTriangles::CreateStandardTriangles.
    // idRenderModelGui surfaces already carry standard uncompressed CPU vertices (0x1801f).
    const auto* tri_bytes = static_cast<const std::uint8_t*>(tri);
    std::uint32_t num_indexes = 0u;
    std::uint32_t vertex_mask = 0u;
    const void* verts = nullptr;
    const void* indexes = nullptr;
    std::memcpy(&num_indexes, tri_bytes + 0x20, sizeof(num_indexes));
    std::memcpy(&verts, tri_bytes + 0x70, sizeof(verts));
    std::memcpy(&indexes, tri_bytes + 0x78, sizeof(indexes));
    std::memcpy(&vertex_mask, tri_bytes + 0x80, sizeof(vertex_mask));
    if (num_indexes != 0u && (vertex_mask != 0x1801fu || verts == nullptr || indexes == nullptr)) {
      std::memset(out, 0, 0x2c);
      constexpr float kMissFraction = 1.f;
      std::memcpy(out, &kMissFraction, sizeof(kMissFraction));
      if (!logged_compressed_mesh_skip.exchange(true, std::memory_order_relaxed)) {
        reshade::log::message(reshade::log::level::info, "DOOM: skipped compressed static mesh decompression during cursor raytrace.");
      }
      return out;
    }
  }
  return original_local_trace(tri, out, start, end, parms);
}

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

ShaderInjectData shader_injection = {
    .peak_nits = 1000.f,
    .paper_white = 203.f,
    .ui_white = 203.f,
    .psycho_compression = 0.f,
    .psycho_cone_response = 1.f,
    .psycho_purity = 1.f,
    .psycho_gamut_compression = 1.f,
    .psycho_gamut_mode = 0.f,
    .prism_attenuation = 0.5f,
    .psycho_vanilla_midgray = 1.f,
    .psycho_vanilla_slope = 1.f,
    .prism_output_gamut = 2.f,
    .gamma_correction = 1.f,
};

bool IsPsychoEnabled() {
  return shader_injection.tone_mapper == 2.f;
}

bool IsPrismEnabled() {
  return shader_injection.tone_mapper == 3.f;
}

renodx::utils::settings::Settings settings = []() {
  auto created = renodx::templates::settings::CreateDefaultSettings({
      {"ToneMapType", {.binding = &shader_injection.tone_mapper, .tooltip = "Vanilla+ extends the game's filmic curve into HDR; PsychoV35 and PrismTM replace the filmic shoulder.", .labels = {"Vanilla", "Vanilla+", "PsychoV35", "PrismTM"}, .parse = [](float value) { return value; }}},
      {"ToneMapPeakNits", {.binding = &shader_injection.peak_nits, .can_reset = true}},
      {"ToneMapGameNits", {.binding = &shader_injection.paper_white}},
      {"ToneMapUINits", {.binding = &shader_injection.ui_white}},
      {"ToneMapGammaCorrection", {.binding = &shader_injection.gamma_correction, .default_value = 1.f, .labels = {"Off (sRGB)", "2.2", "2.4"}}},
      {"ColorGradeExposure", {.binding = &shader_injection.exposure}},
      {"ColorGradeHighlights", {.binding = &shader_injection.highlights}},
      {"ColorGradeShadows", {.binding = &shader_injection.shadows}},
      {"ColorGradeContrast", {.binding = &shader_injection.contrast}},
      {"ColorGradeSaturation", {.binding = &shader_injection.saturation}},
  });
  created.insert(created.end(), {
      new renodx::utils::settings::Setting{
          .key = "ColorGradeBlowout",
          .binding = &shader_injection.hue_preservation,
          .default_value = 0.f,
          .label = "HDR Blowout",
          .section = "Tone Mapping",
          .tooltip = "Blends highlight saturation and hues toward the SDR Hable curve while preserving HDR luminance. 0% = pure extended Hable.",
          .min = 0.f,
          .max = 100.f,
          .format = "%.0f%%",
          .is_enabled = []() { return shader_injection.tone_mapper == 1.f; },
          .parse = [](float value) { return value * 0.01f; },
          .is_visible = []() { return shader_injection.tone_mapper == 1.f; },
      },
      new renodx::utils::settings::Setting{
          .key = "PrismAttenuation",
          .binding = &shader_injection.prism_attenuation,
          .default_value = 50.f,
          .label = "Prism Attenuation",
          .section = "Tone Mapping",
          .tooltip = "Controls Prism v1.1.1 highlight blowout / primary inset attenuation (50% = Prism Default).",
          .min = 0.f,
          .max = 100.f,
          .format = "%.0f%%",
          .is_enabled = []() { return IsPrismEnabled(); },
          .parse = [](float value) { return value * 0.01f; },
          .is_visible = []() { return IsPrismEnabled(); },
      },
      new renodx::utils::settings::Setting{
          .key = "PrismOutputGamut",
          .binding = &shader_injection.prism_output_gamut,
          .value_type = renodx::utils::settings::SettingValueType::INTEGER,
          .default_value = 2.f,
          .label = "Prism Output Gamut",
          .section = "Tone Mapping",
          .labels = {"Off", "BT.709", "Display P3", "BT.2020"},
          .is_enabled = []() { return IsPrismEnabled(); },
          .is_visible = []() { return IsPrismEnabled(); },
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
          .label = "Fix Pause Menu Mouse Lag",
          .section = "Advanced",
          .tooltip = "Fixes pause-menu FPS drops during mouse movement.",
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
      {"ToneMapGammaCorrection", 1.f},
      {"ColorGradeBlowout", 0.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"PrismAttenuation", 50.f},
      {"PrismOutputGamut", 2.f},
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

  const HMODULE dinput8 = GetModuleHandleW(L"dinput8.dll");
  if (dinput8 != nullptr) {
    original_direct_input_8_create = reinterpret_cast<DirectInput8CreateFn>(GetProcAddress(dinput8, "DirectInput8Create"));
  }

  // Locate idCursor::UpdateTraceResults, idMenuShellLocal*, and R_LocalTrace in the game exe.
  if (const HMODULE exe_module = GetModuleHandleW(nullptr); exe_module != nullptr) {
    const auto* base = reinterpret_cast<const std::uint8_t*>(exe_module);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic == IMAGE_DOS_SIGNATURE && dos->e_lfanew > 0) {
      const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
      if (nt->Signature == IMAGE_NT_SIGNATURE
          && nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
        const auto* sec = IMAGE_FIRST_SECTION(nt);
        const std::uint8_t* text_begin = nullptr;
        std::size_t text_size = 0;
        const std::uint8_t* rdata_begin = nullptr;
        std::size_t rdata_size = 0;
        for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
          if (std::memcmp(sec[i].Name, ".text\0\0\0", 8) == 0) {
            text_begin = base + sec[i].VirtualAddress;
            text_size = sec[i].Misc.VirtualSize;
          } else if (std::memcmp(sec[i].Name, ".rdata\0\0", 8) == 0) {
            rdata_begin = base + sec[i].VirtualAddress;
            rdata_size = sec[i].Misc.VirtualSize;
          }
        }

        const auto& exc_dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
        const auto* pdata_begin = (exc_dir.VirtualAddress != 0u && exc_dir.Size >= sizeof(IMAGE_RUNTIME_FUNCTION_ENTRY))
                                      ? reinterpret_cast<const IMAGE_RUNTIME_FUNCTION_ENTRY*>(base + exc_dir.VirtualAddress)
                                      : nullptr;
        const std::size_t pdata_count = (pdata_begin != nullptr) ? (exc_dir.Size / sizeof(IMAGE_RUNTIME_FUNCTION_ENTRY)) : 0u;

        const auto find_function_start = [&](const std::uint8_t* code_addr) -> const std::uint8_t* {
          if (pdata_begin == nullptr || code_addr < base) return nullptr;
          const auto rva = static_cast<DWORD>(code_addr - base);
          std::size_t lo = 0;
          std::size_t hi = pdata_count;
          while (lo < hi) {
            const std::size_t mid = lo + (hi - lo) / 2u;
            if (pdata_begin[mid].BeginAddress <= rva) {
              lo = mid + 1u;
            } else {
              hi = mid;
            }
          }
          if (lo == 0u) return nullptr;
          const auto& entry = pdata_begin[lo - 1u];
          if (rva < entry.BeginAddress || rva >= entry.EndAddress) return nullptr;
          return base + entry.BeginAddress;
        };

        const auto find_unique_bytes = [](const std::uint8_t* haystack, std::size_t haystack_size,
                                          const void* needle, std::size_t needle_size) -> const std::uint8_t* {
          if (haystack == nullptr || haystack_size < needle_size || needle_size == 0u) return nullptr;
          const auto* needle_bytes = static_cast<const std::uint8_t*>(needle);
          const std::uint8_t* found = nullptr;
          const std::uint8_t* cursor = haystack;
          const std::uint8_t* const search_end = haystack + (haystack_size - needle_size) + 1u;
          while (cursor < search_end) {
            const auto* hit = static_cast<const std::uint8_t*>(
                std::memchr(cursor, needle_bytes[0], static_cast<std::size_t>(search_end - cursor)));
            if (hit == nullptr) break;
            if (std::memcmp(hit, needle_bytes, needle_size) == 0) {
              if (found != nullptr) return nullptr;
              found = hit;
            }
            cursor = hit + 1u;
          }
          return found;
        };

        if (text_begin != nullptr && rdata_begin != nullptr && pdata_begin != nullptr) {
          constexpr std::string_view kCursorTraceWarn =
              "Tried to update cursor trace results when no appropriate render world is present.";
          const std::uint8_t* warn_str = find_unique_bytes(
              rdata_begin, rdata_size, kCursorTraceWarn.data(), kCursorTraceWarn.size() + 1u);
          if (warn_str != nullptr && text_size >= 7u) {
            const std::uint8_t* lea_match = nullptr;
            const std::uint8_t* cursor = text_begin;
            const std::uint8_t* const search_end = text_begin + text_size - 6u;
            while (cursor < search_end) {
              const auto* hit = static_cast<const std::uint8_t*>(
                  std::memchr(cursor, 0x48, static_cast<std::size_t>(search_end - cursor)));
              if (hit == nullptr) break;
              if (hit[1] == 0x8Du && hit[2] == 0x0Du) {
                std::int32_t disp = 0;
                std::memcpy(&disp, hit + 3u, sizeof(disp));
                if (hit + 7u + disp == warn_str) {
                  if (lea_match != nullptr) {
                    lea_match = nullptr;
                    break;
                  }
                  lea_match = hit;
                }
              }
              cursor = hit + 1u;
            }
            if (lea_match != nullptr) {
              const std::uint8_t* fn_start = find_function_start(lea_match);
              constexpr std::uint8_t kClearDirtyBytes[] = {0xC6u, 0x41u, 0x01u, 0x00u};
              if (fn_start != nullptr && lea_match > fn_start
                  && static_cast<std::size_t>(lea_match - fn_start) <= 0x80u
                  && find_unique_bytes(fn_start, static_cast<std::size_t>(lea_match - fn_start),
                                       kClearDirtyBytes, sizeof(kClearDirtyBytes)) != nullptr) {
                original_cursor_update_trace_results =
                    reinterpret_cast<CursorUpdateTraceResultsFn>(const_cast<std::uint8_t*>(fn_start));

                // Find idMenuShellLocal* inside idCursor::ShouldDraw directly preceding UpdateTraceResults.
                constexpr std::uint8_t kMenuShellSuffix[] = {
                    0x48u, 0x8Bu, 0x01u, 0xFFu, 0x50u, 0x68u, 0x84u, 0xC0u,
                    0x74u, 0x07u, 0xB0u, 0x01u, 0x48u, 0x83u, 0xC4u, 0x28u, 0xC3u};
                const std::uint8_t* search_start =
                    (fn_start >= text_begin + 0x400u) ? (fn_start - 0x400u) : text_begin;
                const std::size_t search_size = static_cast<std::size_t>(fn_start - search_start);
                for (std::size_t i = 0; i + 7u + sizeof(kMenuShellSuffix) <= search_size; ++i) {
                  if (search_start[i] == 0x48u && search_start[i + 1u] == 0x8Bu && search_start[i + 2u] == 0x0Du
                      && std::memcmp(search_start + i + 7u, kMenuShellSuffix, sizeof(kMenuShellSuffix)) == 0) {
                    std::int32_t disp = 0;
                    std::memcpy(&disp, search_start + i + 3u, sizeof(disp));
                    menu_shell_global = reinterpret_cast<void* const*>(search_start + i + 7u + disp);
                    break;
                  }
                }
              }
            }
          }

          if (original_cursor_update_trace_results != nullptr) {
            constexpr std::uint8_t kStandardTriCheck[] = {
                0x83u, 0x7Eu, 0x20u, 0x00u, 0x74u, 0x2Bu, 0x81u, 0xBEu,
                0x80u, 0x00u, 0x00u, 0x00u, 0x1Fu, 0x80u, 0x01u, 0x00u,
                0x75u, 0x0Eu, 0x48u, 0x83u, 0x7Eu, 0x70u, 0x00u, 0x74u,
                0x07u, 0x48u, 0x83u, 0x7Eu, 0x78u, 0x00u, 0x75u, 0x11u};
            if (const std::uint8_t* check_match = find_unique_bytes(
                    text_begin, text_size, kStandardTriCheck, sizeof(kStandardTriCheck));
                check_match != nullptr) {
              const std::uint8_t* fn_start = find_function_start(check_match);
              if (fn_start != nullptr && check_match > fn_start
                  && static_cast<std::size_t>(check_match - fn_start) <= 0x600u) {
                original_local_trace = reinterpret_cast<LocalTraceFn>(const_cast<std::uint8_t*>(fn_start));
              }
            }
          }
        }
      }
    }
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
      || (original_direct_input_8_create != nullptr && DetourAttach(&original_direct_input_8_create, HookDirectInput8Create) != NO_ERROR)
      || (original_cursor_update_trace_results != nullptr && DetourAttach(&original_cursor_update_trace_results, HookCursorUpdateTraceResults) != NO_ERROR)
      || (original_local_trace != nullptr && DetourAttach(&original_local_trace, HookLocalTrace) != NO_ERROR)) {
    DetourTransactionAbort();
    reshade::unregister_addon(module);
    return FALSE;
  }
  if (DetourTransactionCommit() != NO_ERROR) {
    reshade::unregister_addon(module);
    return FALSE;
  }
  reshade::log::message(reshade::log::level::info, "DOOM: native Vulkan pipeline hooks attached.");
  if (original_cursor_update_trace_results != nullptr) {
    reshade::log::message(reshade::log::level::info,
                          menu_shell_global != nullptr
                              ? "DOOM: pause-menu 3D cursor raytrace hooks attached."
                              : "DOOM: 3D cursor raytrace hook attached (shell menu predicate unavailable).");
  } else {
    reshade::log::message(reshade::log::level::warning, "DOOM: idCursor::UpdateTraceResults signature not found.");
  }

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
  return TRUE;
}

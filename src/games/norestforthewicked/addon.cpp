/*
 * Based on RenoDX's Ori and the Will of the Wisps integration.
 * Copyright (C) 2024 Musa Haji
 * SPDX-License-Identifier: MIT
 */
#define ImTextureID ImU64
#include <atomic>
#include <cmath>
#include <cwchar>
#include <string>

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>
#include <embed/shaders.h>
#include "../../mods/shader.hpp"
#include "../../templates/settings.hpp"
#include "../../utils/swapchain.hpp"
#include "./shared.h"

namespace {
namespace shader = renodx::mods::shader;
namespace ui = renodx::utils::settings;
namespace controls = renodx::templates::settings;
using namespace reshade::api;

ShaderInjectData injection = {
    1000.f, 203.f, 203.f, 3.f,
    1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 0.f, 0.f,
    0.f,
};
static_assert(sizeof(ShaderInjectData) == 13 * sizeof(float));
ui::Settings settings;
std::atomic<device*> hdr_device = nullptr;
std::atomic_bool bypass = false;
std::atomic_bool preset_off = false;
std::atomic_bool drt = true;
std::atomic_bool pending_scene = false;
std::atomic_uint grades = 0, restores = 0, displays = 0, overlaps = 0;

bool Active() {
  return drt.load() && !preset_off.load() && !bypass.load();
}

template <unsigned Hash>
bool UsePass(command_list* cmd) {
  if (hdr_device.load() != cmd->get_device()) return false;
  if constexpr (Hash == 0x3684855D) {
    if (!Active()) return false;
    if (pending_scene.exchange(true)) ++overlaps;
    if (++grades == 1) reshade::log::message(reshade::log::level::info, "Wicked RenoDRT 3684855D");
  } else if constexpr (Hash == 0x2A1532F4) {
    // The menu also runs this shader without the gameplay scene producer.
    if (!pending_scene.exchange(false)) return false;
    auto count = ++restores;
    if (count == 1 || count % 600 == 0) {
      auto line = "Wicked 2A1532F4 pairs=" + std::to_string(count)
                + " grade=" + std::to_string(grades.load()) + " overlaps=" + std::to_string(overlaps.load());
      reshade::log::message(reshade::log::level::info, line.c_str());
    }
  } else {
    if (!Active()) return false;
    if (++displays == 1) reshade::log::message(reshade::log::level::info, "Wicked UI white 2F7A16AA");
  }
  return true;
}

shader::CustomShaders shaders = {
    CustomShaderEntryCallback(0x3684855D, UsePass<0x3684855D>),
    CustomShaderEntryCallback(0x2A1532F4, UsePass<0x2A1532F4>),
    CustomShaderEntryCallback(0x2F7A16AA, UsePass<0x2F7A16AA>),
};

void InitSettings() {
  ui::global_name = "renodx-wicked-color";
  const controls::SettingConfig grade = {
      .format = "%.0f", .is_enabled = Active,
      .is_visible = [] { return controls::current_settings_mode >= 1.f; },
  };
  settings = controls::CreateSettings({
      {controls::SETTINGS_MODE_CONFIG, {.default_value = 1.f}},
      {controls::TONE_MAP_TYPE_CONFIG, {
          .binding = &injection.tone_map_type,
          .parse = [](float value) {
            drt.store(value == 1.f);
            return value * 3.f;
          },
      }},
      {controls::PEAK_NITS_CONFIG, {
          .binding = &injection.peak_white_nits, .can_reset = true,
          .min = 300.f, .format = "%.0f", .is_enabled = Active,
      }},
      {controls::GAME_NITS_CONFIG, {
          .binding = &injection.game_nits, .max = 300.f, .format = "%.0f", .is_enabled = Active,
      }},
      {controls::UI_NITS_CONFIG, {
          .binding = &injection.ui_nits, .max = 300.f, .format = "%.0f", .is_enabled = Active,
      }},
      {controls::COLOR_GRADE_EXPOSURE_CONFIG, grade, {.binding = &injection.exposure, .format = "%.2f"}},
      {controls::COLOR_GRADE_HIGHLIGHTS_CONFIG, grade, {.binding = &injection.highlights}},
      {controls::COLOR_GRADE_SHADOWS_CONFIG, grade, {.binding = &injection.shadows}},
      {controls::COLOR_GRADE_CONTRAST_CONFIG, grade, {.binding = &injection.contrast}},
      {controls::COLOR_GRADE_SATURATION_CONFIG, grade, {.binding = &injection.saturation}},
      {controls::COLOR_GRADE_HIGHLIGHT_SATURATION_CONFIG, grade, {.binding = &injection.highlight_saturation}},
      {controls::COLOR_GRADE_BLOWOUT_CONFIG, grade, {.binding = &injection.blowout}},
      {controls::COLOR_GRADE_FLARE_CONFIG, grade, {.binding = &injection.flare}},
      {{
          .key = "SceneHighlightProtection", .binding = &injection.highlight_protection, .default_value = 0.f,
          .label = "Highlight Protection", .section = "Color Grading",
          .tooltip = "Compress bright scene colors before the log LUT. Zero preserves the original input.",
          .min = 0.f, .max = 100.f, .format = "%.0f%%", .is_enabled = Active,
          .parse = [](float value) { return value * 0.01f; },
          .is_visible = [] { return controls::current_settings_mode >= 2.f; },
      }},
  });

  // Seed only absent values. Never overwrite a saved user preset.
  auto seed = [](const char* section, const char* key, int value) {
    float current;
    if (!reshade::get_config_value(nullptr, section, key, current)) {
      reshade::set_config_value(nullptr, section, key, value);
    }
  };
  seed("renodx-wicked-color-preset2", "ToneMapGameNits", 155);
  seed("renodx-wicked-color-preset2", "ToneMapUINits", 100);
  seed("renodx-wicked-color-preset3", "ToneMapType", 0);
}

void InitSwapchain(swapchain* chain, bool resize) {
  if (resize || chain->get_device()->get_api() != device_api::d3d12) return;
  const auto desc = renodx::utils::swapchain::GetDirectXOutputDesc1(chain);
  if (!desc || !(desc->MaxLuminance >= 300.f && desc->MaxLuminance <= 4000.f)) return;
  auto* peak = settings.at(2);
  peak->default_value = std::round(desc->MaxLuminance);
  if (!ui::IsPresetOff()) peak->ReadFromConfig(ui::GetCurrentPresetName())->Write();
}

void Present(command_queue* queue, swapchain* chain, const rect*, const rect*, uint32_t, const rect*) {
  if (!chain || !queue) return;
  auto* d = queue->get_device();
  bool hdr = d->get_api() == device_api::d3d12 && chain->get_color_space() == color_space::hdr10_pq;
  if (hdr_device.exchange(hdr ? d : nullptr) != (hdr ? d : nullptr)) pending_scene.store(false);
}

void LogPreset() {
  auto line = "Wicked preset " + std::to_string(ui::preset_index)
            + (Active() ? " RenoDRT " : " Native ") + std::to_string(injection.peak_white_nits)
            + " game=" + std::to_string(injection.game_nits) + " ui=" + std::to_string(injection.ui_nits);
  reshade::log::message(reshade::log::level::info, line.c_str());
}

void Changed() {
  bypass.store(false);
  preset_off.store(ui::IsPresetOff());
  LogPreset();
}

void Hotkeys(effect_runtime* runtime) {
  if (!runtime->is_key_down(VK_CONTROL) || runtime->get_hwnd() != GetForegroundWindow()) return;
  for (int i = 1; i <= 3; ++i) {
    if (!runtime->is_key_pressed(VK_F6 + i)) continue;
    ui::preset_index = i;
    ui::LoadSettings(ui::GetCurrentPresetName());
    Changed();
    return;
  }
  if (!preset_off.load() && runtime->is_key_pressed(VK_F10)) {
    bypass.store(!bypass.load());
    LogPreset();
  }
}
}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "No Rest for the Wicked - Scene RenoDRT and UI white";

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
  switch (reason) {
    case DLL_PROCESS_ATTACH: {
      // DLL_THREAD_ATTACH can run on Unity workers with small stacks.
      static wchar_t path[32768];
      auto count = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
      if (count == 0 || count >= ARRAYSIZE(path)) return FALSE;
      const auto* slash = std::wcsrchr(path, L'\\');
      if (!slash || _wcsicmp(slash + 1, L"NoRestForTheWicked.exe") != 0) return FALSE;
      if (!reshade::register_addon(module)) return FALSE;
      InitSettings();
      shader::on_init_pipeline_layout = [](device* d, auto, auto) { return d->get_api() == device_api::d3d12; };
      shader::expected_constant_buffer_index = 13;
      shader::expected_constant_buffer_space = 50;
      shader::allow_multiple_push_constants = true;
      shader::force_pipeline_cloning = true;
      reshade::register_event<reshade::addon_event::init_swapchain>(InitSwapchain);
      reshade::register_event<reshade::addon_event::present>(Present);
      reshade::register_event<reshade::addon_event::reshade_present>(Hotkeys);
      break;
    }
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::init_swapchain>(InitSwapchain);
      reshade::unregister_event<reshade::addon_event::present>(Present);
      reshade::unregister_event<reshade::addon_event::reshade_present>(Hotkeys);
      break;
    default: return TRUE;
  }
  ui::Use(reason, &settings, nullptr, Changed);
  shader::Use(reason, shaders, &injection);
  if (reason == DLL_PROCESS_DETACH) {
    reshade::unregister_addon(module);
    for (auto* setting : settings) delete setting;
    settings.clear();
  }
  return TRUE;
}

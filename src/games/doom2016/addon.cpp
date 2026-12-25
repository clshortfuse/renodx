/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <detours.h>
#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../templates/settings.hpp"
#include "../../utils/settings.hpp"
#include "./pipeline_variants.hpp"
#include "./shared.h"

namespace {
namespace doom = renodx::games::doom2016;

ShaderInjectData shader_injection = {
    .peak_nits = 1000.f,
    .paper_white = 203.f,
    .ui_white = 203.f,
    .psycho_compression = 0.f,
    .psycho_cone_response = 1.f,
    .psycho_purity = 1.f,
    .psycho_gamut_compression = 1.f,
    .psycho_gamut_mode = 0.f,
};

bool IsPsychoEnabled() {
  return shader_injection.tone_mapper == 2.f;
}
// Register draw-time constants only. The native hooks own both replacement modules.
renodx::mods::shader::CustomShaders custom_shaders = {
    {doom::POST, {.crc32 = doom::POST}},
    {doom::OUTPUT, {.crc32 = doom::OUTPUT}},
};

renodx::utils::settings::Settings settings = []() {
  auto created = renodx::templates::settings::CreateDefaultSettings({
      {"ToneMapType", {.binding = &shader_injection.tone_mapper, .tooltip = "Vanilla+ extends the game's filmic curve into HDR; PsychoV35 and PrismTM replace the filmic shoulder.", .labels = {"Vanilla", "Vanilla+", "PsychoV35", "PrismTM"}, .parse = [](float value) { return value; }}},
      {"ToneMapPeakNits", {.binding = &shader_injection.peak_nits, .can_reset = true}},
      {"ToneMapGameNits", {.binding = &shader_injection.paper_white}},
      {"ToneMapUINits", {.binding = &shader_injection.ui_white}},
      {"SceneGradeHueShift", {.binding = &shader_injection.hue_preservation, .default_value = 100.f, .label = "SDR Hue Preservation", .tooltip = "Blend from scene color to the original SDR highlight hue.", .is_enabled = []() { return shader_injection.tone_mapper == 1.f; }, .is_visible = []() { return shader_injection.tone_mapper == 1.f; }}},
      {"ColorGradeExposure", {.binding = &shader_injection.exposure}},
      {"ColorGradeHighlights", {.binding = &shader_injection.highlights}},
      {"ColorGradeShadows", {.binding = &shader_injection.shadows}},
      {"ColorGradeContrast", {.binding = &shader_injection.contrast}},
      {"ColorGradeSaturation", {.binding = &shader_injection.saturation}},
  });
  created.insert(created.end(), {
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
  });
  return created;
}();

void OnPresetOff() {
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", 0.f},
      {"ToneMapPeakNits", 203.f},
      {"ToneMapGameNits", 203.f},
      {"ToneMapUINits", 203.f},
      {"SceneGradeHueShift", 100.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeSaturation", 50.f},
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
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "DOOM Vulkan scRGB with SDR highlight hues";

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
  if (reason != DLL_PROCESS_ATTACH) return TRUE;
  const auto layer = GetModuleHandleW(L"ReShade64.dll");
  if (!layer) return FALSE;
  doom::reshade_get_instance_proc_addr = reinterpret_cast<PFN_vkGetInstanceProcAddr>(GetProcAddress(layer, "vkGetInstanceProcAddr"));
  doom::reshade_get_device_proc_addr = reinterpret_cast<PFN_vkGetDeviceProcAddr>(GetProcAddress(layer, "vkGetDeviceProcAddr"));
  if (!doom::reshade_get_instance_proc_addr || !doom::reshade_get_device_proc_addr) return FALSE;
  if (!reshade::register_addon(module)) return FALSE;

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
      || DetourAttach(&doom::reshade_get_device_proc_addr, doom::HookGetDeviceProcAddr) != NO_ERROR) {
    DetourTransactionAbort();
    reshade::unregister_addon(module);
    return FALSE;
  }
  if (DetourTransactionCommit() != NO_ERROR) {
    reshade::unregister_addon(module);
    return FALSE;
  }
  reshade::log::message(reshade::log::level::info, "DOOM: native Vulkan pipeline hooks attached.");

  reshade::register_event<reshade::addon_event::init_device>(doom::OnInitDevice);
  reshade::register_event<reshade::addon_event::destroy_device>(doom::OnDestroyDevice);

  renodx::utils::settings::Use(reason, &settings, &OnPresetOff);
  renodx::mods::shader::manual_shader_scheduling = true;
  renodx::mods::shader::allow_multiple_push_constants = true;
  renodx::mods::shader::minimum_constant_buffer_stages = reshade::api::shader_stage::pixel;
  renodx::mods::shader::on_create_pipeline_layout = doom::OnCreatePipelineLayout;
  renodx::mods::shader::Use(reason, custom_shaders, &shader_injection);
  // Record the original pipeline for injection before substituting the native variant.
  reshade::register_event<reshade::addon_event::destroy_pipeline>(doom::OnDestroyPipeline);
  reshade::register_event<reshade::addon_event::bind_pipeline>(doom::OnBindPipeline);
  renodx::mods::swapchain::prevent_full_screen = false;
  renodx::mods::swapchain::force_borderless = false;
  renodx::mods::swapchain::force_screen_tearing = false;
  renodx::mods::swapchain::SetUseHDR10(false);
  renodx::mods::swapchain::Use(reason);
  reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
  return TRUE;
}

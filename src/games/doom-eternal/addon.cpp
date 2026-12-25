#define ImTextureID ImU64

#include <deps/imgui/imgui.h>
#include <embed/shaders.h>
#include <include/reshade.hpp>

#include "../../mods/shader.hpp"
#include "../../templates/settings.hpp"
#include "../../utils/date.hpp"
#include "../../utils/settings.hpp"
#include "./shared.h"

namespace {
ShaderInjectData shader_injection = {
    .hue_correction_mode = 0.f,
    .psycho_compression = 0.f,
    .psycho_cone_response = 1.f,
    .psycho_purity = 1.f,
    .psycho_gamut_compression = 1.f,
    .psycho_gamut_mode = 1.f,
    .psycho_vanilla_midgray = 1.f,
    .psycho_vanilla_slope = 1.f,
};

bool IsPsychoEnabled() {
  return shader_injection.tone_map_type == DOOM_TM_PSYCHOV35;
}

#define OutputShaderEntry(value)                     \
  {                                                  \
      value,                                         \
      {                                              \
          .crc32 = value,                            \
          .code = __##value,                         \
          .on_replace = [](auto cmd_list) {          \
            shader_injection.output_has_drawn = 1.f; \
            return true;                             \
          },                                         \
      },                                             \
  }

renodx::mods::shader::CustomShaders custom_shaders = {
    OutputShaderEntry(0x36EAB036),
    OutputShaderEntry(0xD5678188),
    __ALL_CUSTOM_SHADERS};

renodx::utils::settings::Settings settings = renodx::templates::settings::JoinSettings({
    renodx::templates::settings::CreateDefaultSettings({
        {
            "ToneMapType",
            {
                .binding = &shader_injection.tone_map_type,
                .default_value = 1.f,
                .labels = {"Vanilla", "Vanilla+", "PrismTM", "PsychoV 35"},
                .parse = [](float value) { return value; },
                .tooltip = "Sets the tone mapper.\n"
                           "Vanilla: Exact SDR Hable tonemapper.\n"
                           "Vanilla+: Extends DOOM Eternal's SDR Hable tonemapper into HDR.\n"
                           "PrismTM: Prism tonemapper anchored to vanilla midgray and toe.\n"
                           "PsychoV 35: Perceptual observer tonemapper anchored to vanilla Hable slope.",
            },
        },
        {"ToneMapPeakNits", {.binding = &shader_injection.peak_white_nits}},
        {"ToneMapGameNits", {.binding = &shader_injection.diffuse_white_nits}},
        {"ToneMapUINits", {.binding = &shader_injection.graphics_white_nits}},
        {
            "ToneMapGammaCorrection",
            {
                .binding = &shader_injection.gamma_correction,
                .default_value = 1.f,
                .labels = {"Off (sRGB)", "2.2", "2.4"},
            },
        },
        {
            "SceneGradeHueShift",
            {
                .binding = &shader_injection.color_grade_hue_shift,
                .default_value = 100.f,
                .label = "SDR Hue Preservation",
                .tooltip = "Preserves DOOM Eternal's vanilla SDR Hable hues in bright highlights (fire, lava, explosions).",
                .is_enabled = []() { return shader_injection.tone_map_type != DOOM_TM_VANILLA && shader_injection.hue_correction_mode >= 0.5f; },
                .is_visible = []() { return shader_injection.tone_map_type != DOOM_TM_VANILLA && shader_injection.hue_correction_mode >= 0.5f; },
            },
        },
        {"ColorGradeExposure", {.binding = &shader_injection.tone_map_exposure}},
        {"ColorGradeHighlights", {.binding = &shader_injection.tone_map_highlights}},
        {"ColorGradeShadows", {.binding = &shader_injection.tone_map_shadows}},
        {"ColorGradeContrast", {.binding = &shader_injection.tone_map_contrast, .default_value = 50.f}},
        {"ColorGradeSaturation", {.binding = &shader_injection.tone_map_saturation}},
        {"ColorGradeHighlightSaturation", {.binding = &shader_injection.tone_map_highlight_saturation}},
        {"ColorGradeBlowout", {.binding = &shader_injection.tone_map_blowout}},
        {"ColorGradeFlare", {.binding = &shader_injection.tone_map_flare}},
    }),
    {
        new renodx::utils::settings::Setting{
            .key = "HighlightHueMode",
            .binding = &shader_injection.hue_correction_mode,
            .value_type = renodx::utils::settings::SettingValueType::INTEGER,
            .default_value = 0.f,
            .label = "Highlight Hue Mode",
            .section = "Tone Mapping",
            .tooltip = "Tonemap Extension extends the original tonemapper directly into HDR without forcing SDR hues.\n"
                       "SDR Hue Correction aligns HDR highlights toward vanilla SDR Hable hues.",
            .labels = {"Tonemap Extension", "SDR Hue Correction"},
            .is_enabled = []() { return shader_injection.tone_map_type != DOOM_TM_VANILLA; },
            .is_visible = []() { return shader_injection.tone_map_type != DOOM_TM_VANILLA; },
        },
        new renodx::utils::settings::Setting{
            .key = "PsychoVanillaMidgray",
            .binding = &shader_injection.psycho_vanilla_midgray,
            .value_type = renodx::utils::settings::SettingValueType::INTEGER,
            .default_value = 1.f,
            .label = "Vanilla Midgray Reference",
            .section = "Tone Mapping",
            .tooltip = "Matches PsychoV35 exposure anchor to DOOM Eternal's vanilla Hable midgray (V(x) = 0.18).",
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
            .tooltip = "Matches PsychoV35 baseline cone response to DOOM Eternal's vanilla Hable midgray slope (x * V'(x) / V(x)).",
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
            .is_visible = []() { return IsPsychoEnabled(); },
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
            .is_visible = []() { return IsPsychoEnabled(); },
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
            .is_visible = []() { return IsPsychoEnabled(); },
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
            .is_visible = []() { return IsPsychoEnabled(); },
        },
        new renodx::utils::settings::Setting{
            .key = "PsychoGamutMode",
            .binding = &shader_injection.psycho_gamut_mode,
            .value_type = renodx::utils::settings::SettingValueType::INTEGER,
            .default_value = 1.f,
            .label = "PsychoV35 Gamut Mode",
            .section = "Tone Mapping",
            .labels = {"BT709", "BT2020"},
            .is_enabled = []() { return IsPsychoEnabled(); },
            .is_visible = []() { return IsPsychoEnabled(); },
        },
        new renodx::utils::settings::Setting{
            .value_type = renodx::utils::settings::SettingValueType::TEXT,
            .label = "Set in-game HDR to ON (native HDR10 swapchain). RenoDX forces DOOM Eternal's SDR tonemapper/LUT path for accurate SDR hues in HDR.",
            .section = "About",
        },
        new renodx::utils::settings::Setting{
            .value_type = renodx::utils::settings::SettingValueType::BUTTON,
            .label = "HDR Den Discord",
            .section = "Links",
            .group = "button-line-1",
            .tint = 0x5865F2,
            .on_change = []() {
              renodx::utils::platform::LaunchURL("https://discord.gg/XUhv", "tR54yc");
            },
        },
        new renodx::utils::settings::Setting{
            .value_type = renodx::utils::settings::SettingValueType::BUTTON,
            .label = "Github",
            .section = "Links",
            .group = "button-line-1",
            .on_change = []() {
              renodx::utils::platform::LaunchURL("https://github.com/clshortfuse/renodx");
            },
        },
        new renodx::utils::settings::Setting{
            .value_type = renodx::utils::settings::SettingValueType::TEXT,
            .label = std::string("Build: ") + renodx::utils::date::ISO_DATE_TIME,
            .section = "About",
        },
    },
});

void OnPresetOff() {
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", 0.f},
      {"ToneMapPeakNits", 203.f},
      {"ToneMapGameNits", 203.f},
      {"ToneMapUINits", 203.f},
      {"ToneMapGammaCorrection", 1.f},
      {"HighlightHueMode", 0.f},
      {"SceneGradeHueShift", 100.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"ColorGradeHighlightSaturation", 50.f},
      {"ColorGradeBlowout", 0.f},
      {"ColorGradeFlare", 0.f},
      {"PsychoVanillaMidgray", 1.f},
      {"PsychoVanillaSlope", 1.f},
      {"PsychoCompression", 0.f},
      {"PsychoConeResponse", 50.f},
      {"PsychoPurity", 100.f},
      {"PsychoGamutCompression", 100.f},
      {"PsychoGamutMode", 1.f},
  });
}

bool fired_on_init_swapchain = false;

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  (void)resize;
  if (fired_on_init_swapchain) return;

  auto peak = renodx::utils::swapchain::GetPeakNits(swapchain);
  float peak_nits = 1000.f;
  if (peak.has_value()) {
    peak_nits = roundf(peak.value());
  }

  if (auto* peak_setting = renodx::utils::settings::FindSetting("ToneMapPeakNits"); peak_setting != nullptr) {
    peak_setting->can_reset = true;
    peak_setting->default_value = peak_nits;
  }
  if (auto* game_nits_setting = renodx::utils::settings::FindSetting("ToneMapGameNits"); game_nits_setting != nullptr) {
    game_nits_setting->default_value = fmin(renodx::utils::swapchain::ComputeReferenceWhite(peak_nits), 203.f);
  }
  fired_on_init_swapchain = true;
}

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for DOOM Eternal";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  (void)lpv_reserved;
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;
      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);

      renodx::mods::shader::allow_multiple_push_constants = true;
      renodx::mods::shader::minimum_constant_buffer_stages = reshade::api::shader_stage::compute;

      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  return TRUE;
}

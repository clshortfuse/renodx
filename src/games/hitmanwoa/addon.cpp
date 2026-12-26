/*
 * Copyright (C) 2026 Musa Haji
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

// reshade.hpp only defines its ImGui function table when imgui.h comes first.
#include <deps/imgui/imgui.h>  // IWYU pragma: keep
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include <atomic>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "../../mods/shader.hpp"
#include "../../utils/date.hpp"
#include "../../utils/mutex.hpp"
#include "../../utils/platform.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/swapchain.hpp"
#include "./display/display.hpp"
#include "./display/nvapi_hdr.hpp"
#include "./pipeline_layouts.hpp"
#include "./shared.h"

namespace {

ShaderInjectData shader_injection;

constexpr float FALLBACK_PEAK_NITS = 1000.f;
constexpr float SDR_WHITE_NITS = 203.f;
renodx::utils::settings::Setting* tone_map_peak_nits_setting = nullptr;
renodx::utils::settings::Setting* tone_map_game_nits_setting = nullptr;
renodx::utils::settings::Setting* tone_map_ui_nits_setting = nullptr;

renodx::mods::shader::CustomShaders custom_shaders = {__ALL_CUSTOM_SHADERS};

// Whether the game runs its HDR or SDR shaders, from the HDR_Resolve build that ran last: its HDR setting picks one
// chain, and HDR_Resolve, its last pass, comes in both.
std::atomic<bool> is_hdr_output = false;

bool IsHdrOutput() {
  return is_hdr_output;
}

// In SDR output, Peak, Game and UI Brightness are hidden and overridden to the same value so every ratio is 1
// (including for HDR_ResolveGamma22_CS, which reads the HDR post chain), while leaving saved HDR settings intact.
float ParseBrightnessNits(float value) {
  return (IsHdrOutput() ? value : SDR_WHITE_NITS);
}

// Every tone mapper but Vanilla uses the mod's output; SDR (3) shows the game's SDR look in HDR as a reference.
bool IsRenoDXOutput() {
  return shader_injection.tone_map_type != 0.f;
}

bool IsRenoDXToneMapper() {
  return shader_injection.tone_map_type == 1.f || shader_injection.tone_map_type == 2.f;
}

const std::vector<std::string> TONE_MAP_TYPE_LABELS = {"Vanilla", "RenoDX (Vanilla+)", "RenoDX (Enhanced)", "SDR"};
const std::string TONE_MAP_TYPE_HDR_TOOLTIP =
    "How the image is fit to your display."
    "\nVanilla: the game's tone mapper."
    "\nRenoDX (Vanilla+): based on the game's tone mapper, with HDR support and adjustable."
    "\nRenoDX (Enhanced): Vanilla+, with custom-tuned hues and saturation.";
const std::string TONE_MAP_TYPE_SDR_BASE_TOOLTIP =
    "How the image is fit to your display."
    "\nVanilla: the game's tone mapper."
    "\nRenoDX (Vanilla+): based on the game's tone mapper, adjustable."
    "\nRenoDX (Enhanced): Vanilla+, with custom-tuned hues and saturation.";
const std::string TONE_MAP_TYPE_SDR_OPTION_TOOLTIP = "\nSDR: the game's SDR look, for comparison.";

const std::string SDR_EOTF_EMULATION_HDR_TOOLTIP =
    "Matches the deeper shadows the game has on a typical SDR display (gamma 2.2)."
    "\nOff: uses the sRGB curve instead, with brighter shadows.";
const std::string SDR_EOTF_EMULATION_SDR_TOOLTIP =
    "2.2: keeps the game's normal gamma 2.2 shadows on a typical SDR display."
    "\nOff: outputs the sRGB curve instead, with brighter shadows.";

renodx::utils::settings::Setting* tone_map_type_setting = nullptr;
renodx::utils::settings::Setting* sdr_eotf_emulation_setting = nullptr;
bool applied_hdr_output = true;
bool tone_map_type_lists_sdr = true;

// SDR (3) is a reference for HDR output. In SDR output its option and tooltip line are listed only while it is
// selected, since the slider needs a label for its value; choosing another drops them. Runs on the thread that draws
// the overlay.
void UpdateToneMapTypeOptions() {
  const bool is_hdr = IsHdrOutput();
  const bool lists_sdr = is_hdr || tone_map_type_setting->GetValue() == 3.f;
  tone_map_type_lists_sdr = lists_sdr;
  tone_map_type_setting->labels.assign(
      TONE_MAP_TYPE_LABELS.begin(), TONE_MAP_TYPE_LABELS.end() - (lists_sdr ? 0 : 1));
  const std::string& base_tooltip = (is_hdr ? TONE_MAP_TYPE_HDR_TOOLTIP : TONE_MAP_TYPE_SDR_BASE_TOOLTIP);
  tone_map_type_setting->tooltip = (lists_sdr ? base_tooltip + TONE_MAP_TYPE_SDR_OPTION_TOOLTIP : base_tooltip);
}

renodx::utils::settings::Settings settings = {
    tone_map_peak_nits_setting = new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = FALLBACK_PEAK_NITS,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Output",
        .tooltip = "The brightest your display can show, in nits.\nDetected from your display, or 1000 if it can't be detected.",
        .min = 48.f,
        .max = 10000.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = &ParseBrightnessNits,
        .is_visible = &IsHdrOutput,
        .is_logarithmic = true,
    },
    tone_map_game_nits_setting = new renodx::utils::settings::Setting{
        .key = "ToneMapGameNits",
        .binding = &shader_injection.diffuse_white_nits,
        .default_value = 203.f,
        .label = "Game Brightness",
        .section = "Output",
        .tooltip = "The brightness of diffuse white, in nits.",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = &IsRenoDXOutput,
        .parse = &ParseBrightnessNits,
        .is_visible = &IsHdrOutput,
    },
    tone_map_ui_nits_setting = new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &shader_injection.graphics_white_nits,
        .default_value = 203.f,
        .label = "UI Brightness",
        .section = "Output",
        .tooltip = "The brightness of the HUD and menus, in nits.",
        .min = 48.f,
        .max = 500.f,
        .is_enabled = &IsRenoDXOutput,
        .parse = &ParseBrightnessNits,
        .is_visible = &IsHdrOutput,
    },
    tone_map_type_setting = new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 2.f,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = TONE_MAP_TYPE_HDR_TOOLTIP + TONE_MAP_TYPE_SDR_OPTION_TOOLTIP,
        .labels = TONE_MAP_TYPE_LABELS,
        .on_change_value = [](float /*previous*/, float /*current*/) { UpdateToneMapTypeOptions(); },
    },
    sdr_eotf_emulation_setting = new renodx::utils::settings::Setting{
        .key = "SDREOTFEmulation",
        .binding = &shader_injection.sdr_eotf_emulation,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "SDR EOTF Emulation",
        .section = "Tone Mapping",
        .tooltip = SDR_EOTF_EMULATION_HDR_TOOLTIP,
        .labels = {"Off", "2.2"},
        .is_enabled = &IsRenoDXOutput,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightContrast",
        .binding = &shader_injection.tone_map_contrast_highlights,
        .default_value = 50.f,
        .label = "Highlight Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadowContrast",
        .binding = &shader_injection.tone_map_contrast_shadows,
        .default_value = 50.f,
        .label = "Shadow Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &shader_injection.tone_map_highlight_saturation,
        .default_value = 50.f,
        .label = "Highlight Saturation",
        .section = "Color Grading",
        .tooltip = "Adjusts how colorful the highlights are.",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeDechroma",
        .binding = &shader_injection.tone_map_dechroma,
        .default_value = 0.f,
        .label = "Dechroma",
        .section = "Color Grading",
        .tooltip = "Fades very bright highlights toward white, as overexposed film or camera images do.",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Color Grading",
        .tooltip = "Darkens the deepest shadows to offset the haze that lens flare and glare add.",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeLUTStrength",
        .binding = &shader_injection.color_grade_lut_strength,
        .default_value = 100.f,
        .label = "LUT Strength",
        .section = "Color Grading",
        .tooltip = "How much of the game's color grading to apply.",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeLUTScaling",
        .binding = &shader_injection.color_grade_lut_scaling,
        .default_value = 100.f,
        .label = "LUT Scaling",
        .section = "Color Grading",
        .tooltip = "Removes the gray haze the game's color grading adds to blacks.",
        .max = 100.f,
        .is_enabled = &IsRenoDXToneMapper,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeLUTScalingFalloff",
        .binding = &shader_injection.color_grade_lut_scaling_falloff,
        .default_value = 0.f,
        .label = "LUT Scaling Falloff",
        .section = "Color Grading",
        .tooltip = "How far above black LUT Scaling reaches.\nHigher keeps it to the darkest shadows; lower reaches brighter tones.",
        .min = -2.f,
        .max = 2.f,
        .format = "%.1f",
        .is_enabled = []() { return IsRenoDXToneMapper() && shader_injection.color_grade_lut_scaling > 0.f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ProcessingLUTSampling",
        .binding = &shader_injection.processing_lut_sampling,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "LUT Sampling",
        .section = "Processing",
        .tooltip = "How the game's color grading is read.\nEnhanced is more precise, with less banding and more shadow detail.",
        .labels = {"Vanilla", "Enhanced"},
    },
    new renodx::utils::settings::Setting{
        .key = "FxBloomType",
        .binding = &shader_injection.fx_bloom_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Bloom Type",
        .section = "Effects",
        .tooltip = "Enhanced keeps the game's look while behaving more like a real lens.\n"
                   "Bright lights give part of their light to their glow, and the glow stays closer around them,"
                   " so bloom washes the image out less.",
        .labels = {"Vanilla", "Enhanced"},
    },
    new renodx::utils::settings::Setting{
        .key = "FxBloomStrength",
        .binding = &shader_injection.fx_bloom_strength,
        .default_value = 100.f,
        .label = "Bloom Strength",
        .section = "Effects",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxSharpeningType",
        .binding = &shader_injection.fx_sharpening_type,
        .value_type = renodx::utils::settings::SettingValueType::BOOLEAN,
        .default_value = 1.f,
        .label = "Sharpening Type",
        .section = "Effects",
        .tooltip = "Lilium RCAS replaces the game's sharpening and doesn't dim or clip highlights."
                   "\nTurn sharpening on in the game's settings for either to work.",
        .labels = {"Vanilla", "Lilium RCAS"},
    },
    new renodx::utils::settings::Setting{
        .key = "FxSharpeningStrength",
        .binding = &shader_injection.fx_sharpening_strength,
        .default_value = 100.f,
        .label = "Sharpening Strength",
        .section = "Effects",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxDitherStrength",
        .binding = &shader_injection.fx_dither_strength,
        .default_value = 0.f,
        .label = "Dither Strength",
        .section = "Effects",
        .tooltip = "How strong the game's dithering is: fine noise that hides banding.",
        .max = 100.f,
        // Every tone mapper but Vanilla leaves HDR output undithered.
        .is_enabled = []() { return !(IsHdrOutput() && IsRenoDXOutput()); },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Reset All",
        .section = "Options",
        .group = "button-line-0",
        .on_change = []() { renodx::utils::settings::ResetSettings(); },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "RenoDX Discord",
        .section = "Links",
        .group = "button-line-1",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://discord.gg/", "Ce9bQHQrSV");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "HDR Den Discord",
        .section = "Links",
        .group = "button-line-1",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://discord.gg/", "5WZXDpmbpP");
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
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = std::string("- For HDR, turn HDR on in Windows and in game\n"
                             "- Exclusive fullscreen runs as a borderless window\n"
                             "- The game's GAMMA CORRECTION and MAX. INTENSITY sliders only apply with the Vanilla tone mapper"),
        .section = "About",
    },
};

// The display's HDR peak becomes the default once detected. It is only reported while Windows HDR is on, so HDR
// transitions retry until a positive peak is read; until then the fallback stays.
bool OnHdrOutput(reshade::api::swapchain* swapchain) {
  const auto detected_peak_nits = renodx::utils::swapchain::GetPeakNits(swapchain);
  if (!detected_peak_nits.has_value() || *detected_peak_nits <= 0.f) return false;

  const std::unique_lock lock(renodx::utils::mutex::global_mutex);
  const bool was_using_default = tone_map_peak_nits_setting->GetValue() == tone_map_peak_nits_setting->default_value;
  tone_map_peak_nits_setting->can_reset = true;
  tone_map_peak_nits_setting->default_value = *detected_peak_nits;
  if (was_using_default) {
    tone_map_peak_nits_setting->Set(tone_map_peak_nits_setting->default_value)->Write();
  }
  return true;
}

// Off: the defaults, with the ones that change the game's look set to vanilla.
void OnPresetOff() {
  renodx::utils::settings::ResetSettings();
  renodx::utils::settings::UpdateSettings({
      {"ToneMapType", 0.f},
      {"SDREOTFEmulation", 0.f},
      {"ColorGradeLUTScaling", 0.f},
      {"ProcessingLUTSampling", 0.f},
      {"FxBloomType", 0.f},
      {"FxSharpeningType", 0.f},
      {"FxDitherStrength", 100.f},
  });
}

// The overlay is drawn during present, and mods::shader uploads shader_injection later in present, so output-mode
// option, tooltip and brightness updates happen here on the same thread.
void OnPresent(
    reshade::api::command_queue* /*queue*/,
    reshade::api::swapchain* /*swapchain*/,
    const reshade::api::rect* /*source_rect*/,
    const reshade::api::rect* /*dest_rect*/,
    uint32_t /*dirty_rect_count*/,
    const reshade::api::rect* /*dirty_rects*/) {
  const bool is_hdr = IsHdrOutput();
  const bool hdr_changed = (is_hdr != applied_hdr_output);
  if (hdr_changed) {
    applied_hdr_output = is_hdr;
    {
      const std::unique_lock lock(renodx::utils::mutex::global_mutex);
      tone_map_peak_nits_setting->Write();
      tone_map_game_nits_setting->Write();
      tone_map_ui_nits_setting->Write();
    }
    sdr_eotf_emulation_setting->tooltip = (is_hdr ? SDR_EOTF_EMULATION_HDR_TOOLTIP : SDR_EOTF_EMULATION_SDR_TOOLTIP);
  }

  const bool lists_sdr = is_hdr || tone_map_type_setting->GetValue() == 3.f;
  if (hdr_changed || lists_sdr != tone_map_type_lists_sdr) {
    UpdateToneMapTypeOptions();
  }
}

bool initialized = false;

}  // namespace

// NOLINTBEGIN(readability-identifier-naming)

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for HITMAN World of Assassination";

// NOLINTEND(readability-identifier-naming)

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      if (!initialized) {
        hitmanwoa::display::nvapi_hdr::on_hdr_output = &OnHdrOutput;

        renodx::mods::shader::on_create_pipeline_layout = &hitmanwoa::pipeline_layouts::OnCreatePipelineLayout;
        renodx::mods::shader::on_init_pipeline_layout = &hitmanwoa::pipeline_layouts::OnInitPipelineLayout;

        // HDR_Resolve: the PC pixel shaders, then the compute shaders VR uses, normal and VR.
        for (const auto& [hash, is_hdr] : {
                 std::pair{0xB8C4A20Fu, true},   // HDR_ResolvePC_PQ_PS
                 std::pair{0xE4C40E47u, false},  // HDR_ResolvePC_GammaAdjust_PS
                 std::pair{0x15529BF2u, true},   // HDR_ResolvePQ_CS
                 std::pair{0xB410FA1Du, true},   // HDR_ResolvePQ_CS
                 std::pair{0x3AF74C6Bu, false},  // HDR_ResolveGamma22_CS
                 std::pair{0x8D95052Cu, false},  // HDR_ResolveGamma22_CS
             }) {
          custom_shaders.at(hash).on_draw = [is_hdr](reshade::api::command_list* /*cmd_list*/) {
            is_hdr_output = is_hdr;
            return true;
          };
        }

        renodx::mods::shader::expected_constant_buffer_space = 50;
        renodx::mods::shader::expected_constant_buffer_index = 13;
        renodx::mods::shader::use_root_signature_cbv = true;

        initialized = true;
      }

      hitmanwoa::display::Use(fdw_reason);
      reshade::register_event<reshade::addon_event::present>(OnPresent);
      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
      hitmanwoa::display::Use(fdw_reason);
      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  return TRUE;
}

/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <algorithm>
#include <atomic>

#include "../utils/settings.hpp"
#include "../utils/dlss/frame_generation.hpp"
#include "../utils/dlss/nvngx_host.hpp"
#include "./dlss/frame_generation_settings.hpp"
#include "./streamline.hpp"

namespace renodx::mods::dlss {

namespace reconstruction {

using utils::dlss::nvngx_host::RenderPreset;

inline utils::settings::Settings CreateDlaaSettings(float* enabled, float* render_preset) {
  return {
      new utils::settings::Setting{
          .key = "DlaaEnabled", .binding = enabled, .value_type = utils::settings::SettingValueType::BOOLEAN,
          .default_value = 0.f, .label = "NVIDIA DLAA", .section = "NVIDIA DLSS", .labels = {"Off", "On"},
      },
      new utils::settings::Setting{
          .key = "DlaaRenderPreset", .binding = render_preset, .value_type = utils::settings::SettingValueType::INTEGER,
          .default_value = static_cast<float>(RenderPreset::K), .label = "DLAA Model", .section = "NVIDIA DLSS",
          .labels = {"Auto", "J", "K (Recommended)", "L", "M"}, .is_enabled = [enabled]() { return *enabled == 1.f; },
      },
  };
}

inline utils::settings::Settings CreateDlaaSettings(
    float* enabled, float* render_preset, std::atomic<RenderPreset>* requested_preset) {
  auto settings = CreateDlaaSettings(enabled, render_preset);
  settings[1]->parse = [requested_preset, count = settings[1]->labels.size()](float value) {
    if (!(value >= 0.f && value < static_cast<float>(count))) {
      reshade::log::message(reshade::log::level::warning, "DLAA: invalid model selection; using Auto.");
      value = static_cast<float>(RenderPreset::DEFAULT);
    }
    requested_preset->store(static_cast<RenderPreset>(value), std::memory_order_relaxed);
    return value;
  };
  return settings;
}

}  // namespace reconstruction

// Mode binding: Fixed=0, Automatic=1. Multiplier includes the rendered frame;
// target FPS=0 selects display refresh. Reflex uses the public ReflexMode enum.
inline utils::settings::Settings CreateFrameGenerationSettings(
    float* enabled, float* mode, float* multiplier, float* target_frame_rate, float* reflex_mode,
    float* ui_recomposition = nullptr) {
  auto* multiplier_setting = new utils::settings::Setting{
      .key = "DlssFrameGenerationMultiplier",
      .binding = multiplier,
      .value_type = utils::settings::SettingValueType::INTEGER,
      .default_value = 2.f,
      .label = "Frame Multiplier",
      .section = "NVIDIA DLSS",
      .min = 2.f,
      .max = 6.f,
      .format = "%dx",
  };
  // Visibility is evaluated on the settings UI thread before drawing the slider.
  multiplier_setting->is_visible = [enabled, mode, multiplier_setting]() {
    if (*enabled != 1.f || *mode != 0.f) return false;
    const auto status = utils::dlss::frame_generation::CopyStatus();
    multiplier_setting->max = static_cast<float>(std::max(1u, status.frames_to_generate_max) + 1u);
    return true;
  };
  utils::settings::Settings settings = {
      new utils::settings::Setting{
          .key = "DlssFrameGeneration",
          .binding = enabled,
          .value_type = utils::settings::SettingValueType::BOOLEAN,
          .default_value = 0.f,
          .label = "Frame Generation",
          .section = "NVIDIA DLSS",
          .labels = {"Off", "On"},
      },
      new utils::settings::Setting{
          .key = "DlssFrameGenerationMode",
          .binding = mode,
          .value_type = utils::settings::SettingValueType::INTEGER,
          .default_value = 1.f,
          .label = "Frame Generation Mode",
          .section = "NVIDIA DLSS",
          .labels = {"Fixed", "Automatic"},
          .is_enabled = [enabled]() { return *enabled == 1.f; },
      },
      multiplier_setting,
      new utils::settings::Setting{
          .key = "DlssFrameGenerationTargetFps",
          .binding = target_frame_rate,
          .value_type = utils::settings::SettingValueType::INTEGER,
          .default_value = 0.f,
          .label = "Target Frame Rate",
          .section = "NVIDIA DLSS",
          .tooltip = "0: Display refresh rate",
          .min = 0.f,
          .max = 1000.f,
          .format = "%d FPS",
          .is_visible = [enabled, mode]() {
            return *enabled == 1.f && *mode == 1.f
                   && utils::dlss::frame_generation::CopyStatus().dynamic_mfg_supported;
          },
      },
      new utils::settings::Setting{
          .key = "NvidiaReflexMode",
          .binding = reflex_mode,
          .value_type = utils::settings::SettingValueType::INTEGER,
          .default_value = static_cast<float>(utils::dlss::frame_generation::ReflexMode::ON),
          .label = "NVIDIA Reflex",
          .section = "NVIDIA DLSS",
          .labels = {"Off", "On", "On + Boost"},
      },
  };
  if (ui_recomposition != nullptr) {
    settings.push_back(new utils::settings::Setting{
        .key = "DlssFrameGenerationUiRecomposition",
        .binding = ui_recomposition,
        .value_type = utils::settings::SettingValueType::BOOLEAN,
        .default_value = 1.f,
        .label = "UI Reconstruction",
        .section = "NVIDIA DLSS",
        .labels = {"Off", "On"},
        .is_enabled = [enabled]() { return *enabled == 1.f; },
    });
  }
  settings.push_back(new utils::settings::Setting{
      .key = "DlssFrameGenerationStatus",
      .value_type = utils::settings::SettingValueType::CUSTOM,
      .can_reset = false,
      .label = "Frame Generation Status",
      .section = "NVIDIA DLSS",
      .on_draw = []() {
        const auto status = streamline::CopyFrameGenerationStatus();
        switch (status.state) {
          case streamline::FrameGenerationState::OFF:
            ImGui::TextUnformatted("Frame Generation: Off");
            break;
          case streamline::FrameGenerationState::PAUSED:
            ImGui::TextWrapped("Frame Generation: Paused - %s", status.reason.c_str());
            break;
          case streamline::FrameGenerationState::FAILED:
            ImGui::TextWrapped("Frame Generation: Failed - %s", status.reason.c_str());
            break;
          case streamline::FrameGenerationState::ACTIVE:
            ImGui::TextUnformatted("Frame Generation: Active");
            break;
          case streamline::FrameGenerationState::READY:
            ImGui::TextUnformatted("Frame Generation: Ready");
            break;
        }
        return false;
      },
  });
  return settings;
}

inline utils::settings::Settings CreateFrameGenerationSettings(
    frame_generation::Settings* integration, bool supports_ui_recomposition = false) {
  auto settings = CreateFrameGenerationSettings(
      &integration->enabled_setting, &integration->mode_setting, &integration->multiplier_setting,
      &integration->target_frame_rate_setting, &integration->reflex_setting,
      supports_ui_recomposition ? &integration->ui_recomposition_setting : nullptr);
  for (auto* setting : settings) {
    if (setting->binding == nullptr) continue;
    setting->parse = [integration, binding = setting->binding](float value) {
      integration->SetOption(binding, value);
      return value;
    };
  }
  return settings;
}

}  // namespace renodx::mods::dlss

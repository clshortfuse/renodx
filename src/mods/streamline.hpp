/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

#include "./swapchain_v2.hpp"
#include "../utils/dlss/frame_generation.hpp"
#include "../utils/dlss/temporal.hpp"
#include "../utils/log.hpp"

namespace renodx::mods::streamline {

struct Features {
  reshade::api::device_api source_api = reshade::api::device_api::d3d12;
  bool frame_generation = false;
  bool neural_rendering = false;
};

// Declare supported features before module attachment; per-frame options select
// which features run. The game's independent output configuration is untouched.
inline void ConfigureFeatures(const Features& features) {
  if (!features.frame_generation && !features.neural_rendering) return;
  if (features.source_api != reshade::api::device_api::d3d9
      && features.source_api != reshade::api::device_api::d3d11
      && features.source_api != reshade::api::device_api::d3d12) {
    utils::log::e("Streamline: unsupported source API for D3D12 feature configuration: ", features.source_api);
    return;
  }
  swapchain::v2::RequireOutputDevice(features.source_api, reshade::api::device_api::d3d12, features.frame_generation);
}

// The producer owns the tagged resources until the matching SDK input retirement.
struct FrameInput {
  reshade::api::device* device = nullptr;
  utils::dlss::temporal::FrameState temporal;
  utils::dlss::frame_generation::Options options;
  reshade::api::resource depth = {};
  reshade::api::resource motion_vectors = {};
  reshade::api::resource ui_alpha = {};
  reshade::api::resource_usage state = reshade::api::resource_usage::general;
  bool ready = false;
  std::string_view waiting_reason = "Waiting for scene inputs";
  bool failed = false;
  // Required for a ready frame; zero is a valid handoff identity.
  std::optional<uint64_t> capture_frame_index;
};

}  // namespace renodx::mods::streamline

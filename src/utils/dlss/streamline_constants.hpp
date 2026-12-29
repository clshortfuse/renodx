/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>

namespace renodx::utils::dlss::streamline::constants {

// Only fields shared by both SDKs are normalized here. SDK-specific values
// remain available through the version-specific callbacks.
struct Observation {
  uint32_t frame_index = 0u;
  uint32_t viewport = 0u;
  float jitter_x = 0.f;
  float jitter_y = 0.f;
  float motion_vector_scale_x = 0.f;
  float motion_vector_scale_y = 0.f;
  float camera_near = 0.f;
  float camera_far = 0.f;
  bool succeeded = false;
};

using Callback = void (*)(const Observation&);

}  // namespace renodx::utils::dlss::streamline::constants
/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace renodx::utils::dlss::temporal {

struct CameraState {
  std::array<float, 3u> right = {};
  std::array<float, 3u> up = {};
  std::array<float, 3u> forward = {};
  std::array<float, 3u> position = {};
  bool valid = false;
  bool position_valid = false;
};

[[nodiscard]] inline float Dot(
    const std::array<float, 3u>& lhs,
    const std::array<float, 3u>& rhs) noexcept {
  return (lhs[0u] * rhs[0u])
       + (lhs[1u] * rhs[1u])
       + (lhs[2u] * rhs[2u]);
}

// Match Streamline's ASCD camera preparation: normalize right/forward, derive
// up from forward x right, then rebuild right to remove accumulated skew.
inline bool OrthonormalizeCamera(CameraState* camera) noexcept {
  if (camera == nullptr) return false;
  const auto cross = [](const std::array<float, 3u>& lhs, const std::array<float, 3u>& rhs) {
    return std::array{
        (lhs[1u] * rhs[2u]) - (lhs[2u] * rhs[1u]),
        (lhs[2u] * rhs[0u]) - (lhs[0u] * rhs[2u]),
        (lhs[0u] * rhs[1u]) - (lhs[1u] * rhs[0u]),
    };
  };
  const auto normalize = [](std::array<float, 3u>* value) {
    const float length_squared = Dot(*value, *value);
    if (!std::isfinite(length_squared) || length_squared <= 0.000001f) return false;
    const float inverse_length = 1.f / std::sqrt(length_squared);
    for (float& component : *value) component *= inverse_length;
    return true;
  };
  const auto source_up = camera->up;
  if (!normalize(&camera->right) || !normalize(&camera->forward)) {
    camera->valid = false;
    return false;
  }
  camera->up = cross(camera->forward, camera->right);
  const float orientation = Dot(camera->up, source_up);
  if (!std::isfinite(orientation) || orientation <= 0.f || !normalize(&camera->up)) {
    camera->valid = false;
    return false;
  }
  camera->right = cross(camera->up, camera->forward);
  if (!normalize(&camera->right)) {
    camera->valid = false;
    return false;
  }
  if (camera->position_valid
      && !std::ranges::all_of(camera->position, [](float component) { return std::isfinite(component); })) {
    camera->position_valid = false;
  }
  camera->valid = true;
  return true;
}

}  // namespace renodx::utils::dlss::temporal

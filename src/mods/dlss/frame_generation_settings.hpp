/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cassert>
#include <cstdint>
#include <mutex>
#include <shared_mutex>

#include "../../utils/dlss/frame_generation.hpp"
#include "../../utils/platform.hpp"

namespace renodx::mods::dlss::frame_generation {

class Settings {
 protected:
  mutable utils::platform::SharedMutex mutex;
  utils::dlss::frame_generation::Options options;
  bool requested = false;

 private:
  utils::dlss::frame_generation::Mode requested_mode = utils::dlss::frame_generation::Mode::AUTOMATIC;

 public:
  // Setting::Write calls parse before assigning the UI binding. Publish only
  // the incoming value, never a render-thread read of the UI floats.
  float enabled_setting = 0.f;
  float mode_setting = 1.f;
  float multiplier_setting = 2.f;
  float target_frame_rate_setting = 0.f;
  float reflex_setting = static_cast<float>(utils::dlss::frame_generation::ReflexMode::ON);
  float ui_recomposition_setting = 0.f;

  void SetOption(const float* binding, float value) {
    std::unique_lock lock(mutex);
    if (binding == &enabled_setting) {
      requested = value == 1.f;
    } else if (binding == &mode_setting) {
      requested_mode = (value == 1.f
                            ? utils::dlss::frame_generation::Mode::AUTOMATIC
                            : utils::dlss::frame_generation::Mode::FIXED);
    } else if (binding == &multiplier_setting) {
      options.frames_to_generate = static_cast<uint32_t>(value) - 1u;
    } else if (binding == &target_frame_rate_setting) {
      options.dynamic_target_frame_rate = value;
    } else if (binding == &reflex_setting) {
      options.reflex_mode = static_cast<utils::dlss::frame_generation::ReflexMode>(value);
    } else if (binding == &ui_recomposition_setting) {
      options.ui_recomposition = value == 1.f;
    } else {
      assert(false && "Unknown shared FG setting binding");
    }
    options.mode = (requested ? requested_mode : utils::dlss::frame_generation::Mode::OFF);
  }

  [[nodiscard]] bool IsRequested() const {
    std::shared_lock lock(mutex);
    return requested;
  }

  [[nodiscard]] utils::dlss::frame_generation::Options CopyOptions() const {
    std::shared_lock lock(mutex);
    return options;
  }
};

}  // namespace renodx::mods::dlss::frame_generation

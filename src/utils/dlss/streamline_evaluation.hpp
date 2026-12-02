/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>

namespace renodx::utils::dlss::streamline::evaluation {

// Command buffers are borrowed only for the duration of each callback.
struct Event {
  uint32_t feature = 0u;
  uint32_t frame_index = 0u;
  uint32_t viewport = 0u;
  uint32_t input_count = 0u;
  void* application_command_buffer = nullptr;
  void* evaluation_command_buffer = nullptr;
  bool has_viewport = false;
  bool v1 = false;
};

using BeforeCallback = void (*)(const Event&);
// When event.v1 is true, 1 means success; otherwise result is sl::Result (0 means success).
using AfterCallback = void (*)(const Event&, uint32_t result);

}  // namespace renodx::utils::dlss::streamline::evaluation
/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <include/reshade.hpp>

namespace renodx::utils::swapchain {

struct HandlerSource {
  reshade::api::device* device = nullptr;
  reshade::api::resource_desc transport_desc;
  reshade::api::resource_usage initial_state = reshade::api::resource_usage::undefined;
};

// Producer-owned dependency, borrowed until the consumer resets its renderer.
// Reset must precede producer recording destruction; invocation is serialized
// with recording/submission. False does not establish GPU retirement.
struct HandlerRecordingCompletion {
  void* context = nullptr;
  bool (*wait)(void*) = nullptr;
};

// Borrowed registration only. Context and callback code survive until withdrawal;
// callers serialize invocation/withdrawal. Never store renderer ownership here.
struct HandlerCallbacks {
  void (*release)(reshade::api::command_queue*, reshade::api::swapchain*) = nullptr;
  bool (*source)(reshade::api::command_queue*, reshade::api::swapchain*,
                 reshade::api::resource back_buffer, HandlerSource*, reshade::api::resource*) = nullptr;
  bool (*output)(reshade::api::command_list*, reshade::api::command_queue*, reshade::api::swapchain*,
                 reshade::api::resource source, reshade::api::resource target,
                 const HandlerRecordingCompletion&) = nullptr;
  void* context = nullptr;
  void (*notify_before_render)(void*, reshade::api::command_queue*, reshade::api::swapchain*, reshade::api::resource) = nullptr;
  void (*notify_before_present)(void*, reshade::api::command_queue*, reshade::api::swapchain*, reshade::api::resource) = nullptr;
  void (*notify_after_present)(void*) = nullptr;
  void (*notify_before_reset)(void*) = nullptr;
};

}  // namespace renodx::utils::swapchain
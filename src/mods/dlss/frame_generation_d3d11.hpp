/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <shared_mutex>
#include <string_view>

#include <d3d11.h>
#include <wrl/client.h>

#include "../../utils/device_proxy.hpp"
#include "../../utils/dlss/d3d11.hpp"
#include "../../utils/dlss/frame_generation.hpp"
#include "../../utils/dlss/temporal.hpp"
#include "../../utils/log.hpp"
#include "../streamline.hpp"
#include "./d3d11_frame_inputs.hpp"
#include "./frame_generation_settings.hpp"

namespace renodx::mods::dlss::frame_generation {

// Views are borrowed for the synchronous D3D11 present callback only.
struct D3D11Capture {
  reshade::api::command_list* commands = nullptr;
  reshade::api::resource_view depth = {};
  reshade::api::resource_view motion = {};
  reshade::api::resource_view coverage = {};
  reshade::api::resource_view hudless = {};
  utils::dlss::temporal::FrameState temporal;
  streamline::Constants conversion = {};
  std::array<float, 2> motion_scale = {1.f, 1.f};
  bool reflect_y = false;
  bool reflect_color_y = false;
  bool failed = false;
  // The submitted status borrows this text until the next frame.
  std::string_view waiting_reason = "Waiting for scene inputs";
};

class D3D11Integration : public Settings {
 public:
  // Attach after swapchain setup, detach before it. One provider per addon.
  void Use(DWORD reason, const utils::dlss::frame_generation::HostConfig& host = {},
           D3D11Capture (*get_capture)() = nullptr) {
    if (reason == DLL_PROCESS_ATTACH) {
      assert(active == nullptr && get_capture != nullptr);
      active = this;
      this->get_capture = get_capture;
      utils::device_proxy::RegisterBeforeResetCallback(OnReset);
      utils::device_proxy::RegisterBeforeDestroyCallback(OnReset);
      streamline::RegisterHudlessSourceCallback(OnGetHudless);
      streamline::Use(reason, {.frame_generation = {.enabled = true, .host = host, .get_frame = OnGetFrame}});
    } else if (reason == DLL_PROCESS_DETACH) {
      assert(active == this);
      OnReset();
      streamline::UnregisterHudlessSourceCallback(OnGetHudless);
      utils::device_proxy::UnregisterBeforeDestroyCallback(OnReset);
      utils::device_proxy::UnregisterBeforeResetCallback(OnReset);
      streamline::Use(reason);
      active = nullptr;
    }
  }

 private:
  inline static D3D11Integration* active = nullptr;
  D3D11Capture (*get_capture)() = nullptr;
  D3D11FrameInputs inputs;
  std::array<float, 8> constants = {};
  streamline::FrameInput frame;

  static streamline::HudlessInput OnGetHudless() {
    auto& owner = *active;
    const auto capture = owner.get_capture();
    std::unique_lock lock(owner.mutex);
    auto& frame = owner.frame;
    frame.ready = false;
    if (!owner.requested || frame.failed) return {};
    if (capture.failed || !capture.commands) {
      frame.failed = capture.failed;
      frame.waiting_reason = capture.waiting_reason;
      return {};
    }
    const auto& temporal = capture.temporal;
    if (frame.capture_frame_index && temporal.frame_index <= *frame.capture_frame_index) {
      frame.waiting_reason = "Waiting for a fresh scene frame";
      return {};
    }
    if (!temporal.projection_valid || !temporal.camera_matrices_valid || !temporal.camera.valid
        || !temporal.camera.position_valid) {
      frame.waiting_reason = "Waiting for matching camera data";
      return {};
    }
    auto* device = capture.commands->get_device();
    auto* context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(capture.commands->get_native()));
    assert(device->get_api() == reshade::api::device_api::d3d11 && context->GetType() == D3D11_DEVICE_CONTEXT_IMMEDIATE);
    auto& inputs = owner.inputs;
    auto& pass = inputs.pass;
    const bool coverage = capture.coverage.handle != 0u;
    if (!inputs.Matches(device, temporal.render_width, temporal.render_height, coverage)) {
      if (!inputs.TryRelease() || !inputs.TryAllocate(device, temporal.render_width, temporal.render_height, coverage)) {
        frame.failed = true;
        frame.waiting_reason = "Temporal input allocation failed";
        return {};
      }
      pass.revert_state_after_render = false;
      pass.push_constants[{0u, 0u}] = owner.constants;
      // The generated descriptor updates borrow the backing array across frames.
      pass.shader_resource_slots.views.resize(4u);
    }
    if (!streamline::TryWaitForD3D11FrameInputWrite()) {
      frame.failed = true;
      frame.waiting_reason = "Temporal input synchronization failed";
      return {};
    }
    auto& views = pass.shader_resource_slots.views;
    views[0] = capture.depth;
    views[1] = capture.motion;
    views[2] = capture.coverage;
    views[3] = capture.hudless;
    const std::array<uint32_t, 3> flags = {capture.reflect_y, coverage, capture.reflect_color_y};
    owner.constants[0] = capture.motion_scale[0];
    owner.constants[1] = capture.motion_scale[1];
    std::memcpy(owner.constants.data() + 2, flags.data(), sizeof(flags));
    {
      utils::dlss::d3d11::ComputeState previous(context);
      Microsoft::WRL::ComPtr<ID3D11Predicate> predicate;
      BOOL predicate_value = FALSE;
      context->GetPredication(&predicate, &predicate_value);
      context->SetPredication(nullptr, FALSE);
      const bool rendered = pass.Render(capture.commands);
      context->SetPredication(predicate.Get(), predicate_value);
      if (!rendered) {
        frame.failed = true;
        frame.waiting_reason = "Temporal input conversion failed";
        utils::log::e("DLSS-G: D3D11 temporal conversion failed");
        assert(false && "Required temporal input conversion failed");
        return {};
      }
    }
    frame = {.temporal = temporal, .ready = true, .capture_frame_index = temporal.frame_index};
    inputs.Bind(&frame);
    frame.temporal.motion_vector_scale = {1.f, 1.f};
    // Reflect only the FG copy: P*F, F*inverse(P), F*T*F for row vectors.
    if (capture.reflect_y) {
      for (std::size_t i = 0; i < 16; ++i) {
        const bool row_y = i / 4 == 1;
        const bool column_y = i % 4 == 1;
        if (column_y) {
          frame.temporal.camera_view_to_clip[i] *= -1.f;
        }
        if (row_y) {
          frame.temporal.clip_to_camera_view[i] *= -1.f;
        }
        if (row_y != column_y) {
          frame.temporal.clip_to_prev_clip[i] *= -1.f;
          frame.temporal.prev_clip_to_clip[i] *= -1.f;
        }
      }
      frame.temporal.jitter_offset[1] *= -1.f;
      frame.temporal.camera_pinhole_offset[1] *= -1.f;
    }
    return {.device = device, .resource = device->get_resource_from_view(inputs.oriented_color),
            .output_conversion = capture.conversion, .producer_commands = capture.commands};
  }

  static streamline::FrameInput OnGetFrame() {
    std::shared_lock lock(active->mutex);
    auto frame = active->frame;
    frame.options = active->options;
    frame.ready = frame.ready && active->requested;
    return frame;
  }

  static void OnReset() {
    std::unique_lock lock(active->mutex);
    active->frame = {.waiting_reason = "Presentation reset"};
    if (!active->inputs.TryRelease()) {
      active->frame.failed = true;
      active->frame.waiting_reason = "Temporal input retirement failed";
    }
  }
};

}  // namespace renodx::mods::dlss::frame_generation

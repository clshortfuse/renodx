/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>

#include <d3d11.h>

#include "../../utils/dlss/capture.hpp"
#include "../../utils/dlss/debug.hpp"
#include "../../utils/dlss/nvngx_host.hpp"
#include "../../utils/dlss/temporal.hpp"
#include "../../utils/log.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/state.hpp"
#include "../dlss_settings.hpp"

namespace renodx::mods::dlss::reconstruction {

// The immediate-context owner serializes evaluation, frame completion and device reset.
class UnityDlaa {
 public:
  /// Create before shader/swapchain registration. The settings borrow this owner.
  [[nodiscard]] utils::settings::Settings CreateSettings(void (*set_jitter)(bool)) {
    utils::state::use_snapshot = true;
    auto controls = CreateDlaaSettings(&enabled, &model, &requested_preset);
    controls[0]->parse = [this, set_jitter](float value) {
      if (IsRequested() != (value == 1.f)) {
        request.store(value == 1.f ? Request::RESET : Request::OFF);
        set_jitter(false);
      }
      return value;
    };
    return controls;
  }

  [[nodiscard]] bool IsRequested() const { return request.load() != Request::OFF; }

  [[nodiscard]] bool HasOutput(uint64_t frame_index) const {
    return request.load() == Request::ON && evaluated_frame == frame_index;
  }

  /// Publish at present, independently of the optional HUD-less scene capture.
  void PublishDiagnostics(reshade::api::device* device, uint64_t frame, const utils::dlss::capture::D3D11Texture& depth,
                          const utils::dlss::capture::D3D11Texture& motion, const frame_generation::Settings& fg,
                          const utils::dlss::capture::D3D11Texture* color = nullptr) {
    namespace debug = utils::dlss::debug;
    if (!provider) {
      provider = debug::RegisterTaggedResourceProvider(device, "unity-temporal-inputs");
      if (!provider) {
        utils::log::e("Unity: could not register temporal diagnostics.");
        return;
      }
    }
    std::array<debug::TaggedResource, 3> inputs;
    size_t count = 0;
    const auto current = [device, frame](const utils::dlss::capture::D3D11Texture& texture) {
      return texture.OwnsDevice(device) && texture.FrameIndex() == frame;
    };
    if (current(depth)) inputs[count++] = {debug::Tag::DEPTH, depth.Resource(), frame, "Scene depth"};
    if (current(motion)) inputs[count++] = {debug::Tag::MOTION, motion.Resource(), frame, "Motion vectors"};
    if (color != nullptr && current(*color)) inputs[count++] = {debug::Tag::INPUT_COLOR, color->Resource(), frame, "Scene color"};

    const auto status = streamline::CopyFrameGenerationStatus();
    debug::ReconstructionStatus snapshot{
        .frame_index = frame,
        .dlaa_requested = IsRequested(),
        .dlaa_copy_recorded = evaluated_frame == frame,
        .fg_requested = fg.IsRequested(),
        .fg_frame_index = status.frame_index,
        .fg_reason = utils::cross_addon::string(status.reason),
    };
    switch (status.state) {
      case streamline::FrameGenerationState::OFF: snapshot.fg_state = "Off"; break;
      case streamline::FrameGenerationState::PAUSED: snapshot.fg_state = "Paused"; break;
      case streamline::FrameGenerationState::READY: snapshot.fg_state = "Ready"; break;
      case streamline::FrameGenerationState::ACTIVE: snapshot.fg_state = "Active"; break;
      case streamline::FrameGenerationState::FAILED: snapshot.fg_state = "Failed"; break;
    }
    if (!debug::PublishTaggedResources(*provider, std::span(inputs).first(count), std::move(snapshot))) {
      utils::log::e("Unity: temporal diagnostic provider expired.");
      provider.reset();
    }
  }

  /// Release before Streamline proxy destruction as well as device teardown.
  void ResetDevice() {
    if (provider) {
      utils::dlss::debug::UnregisterTaggedResourceProvider(*provider);
      provider.reset();
    }
    evaluated_frame.reset();
    reconstruction.Reset();
  }

  /// The scene is a single-sample HDR texture. Depth is reversed, motion is scaled to pixels by the adapter.
  bool TryEvaluate(reshade::api::command_list* commands, ID3D11Texture2D* scene,
                   const D3D11_TEXTURE2D_DESC& desc, reshade::api::resource depth,
                   reshade::api::resource motion, const utils::dlss::temporal::FrameState& temporal,
                   const char* project_id, const char* engine_version) {
    auto expected = request.load();
    if (expected == Request::OFF || evaluated_frame == temporal.frame_index) return false;
    const bool restarted = expected == Request::RESET;
    if (restarted && !request.compare_exchange_strong(expected, Request::ON)) return false;
    auto snapshot = utils::state::GetSnapshot(commands);
    if (!snapshot) {
      utils::log::e("Unity DLAA: caller state unavailable before evaluation.");
      assert(snapshot.has_value());
      evaluated_frame.reset();
      return false;
    }
    const auto result = reconstruction.TryEvaluate(commands, {
        .project_id = project_id,
        .engine_version = engine_version,
        .scene = {reinterpret_cast<uintptr_t>(scene)},
        .desc = desc,
        .depth = depth,
        .motion = motion,
        .jitter_x = temporal.jitter_offset[0],
        .jitter_y = temporal.jitter_offset[1],
        .reset = restarted || temporal.reset || !evaluated_frame || *evaluated_frame + 1 != temporal.frame_index,
        .preset = requested_preset.load(),
        .create_flags = NVSDK_NGX_DLSS_Feature_Flags_IsHDR | NVSDK_NGX_DLSS_Feature_Flags_DepthInverted
                        | NVSDK_NGX_DLSS_Feature_Flags_AutoExposure,
        .motion_scale_x = temporal.motion_vector_scale[0],
        .motion_scale_y = temporal.motion_vector_scale[1],
    });
    snapshot->Apply();
    if (NVSDK_NGX_FAILED(result)) {
      evaluated_frame.reset();
      utils::log::e("Unity DLAA: NGX reconstruction failed: ", static_cast<unsigned int>(result));
      return false;
    }
    evaluated_frame = temporal.frame_index;
    return true;
  }

 private:
  float enabled = 0.f;
  float model = static_cast<float>(RenderPreset::K);
  std::atomic<RenderPreset> requested_preset{RenderPreset::K};
  enum class Request : uint8_t { OFF, RESET, ON };
  std::atomic<Request> request{Request::OFF};
  std::optional<uint64_t> evaluated_frame;
  std::optional<utils::dlss::debug::TaggedResourceProviderHandle> provider;
  utils::dlss::nvngx_host::D3D11Reconstruction reconstruction{/*invert_indicator_y=*/true};
};

}  // namespace renodx::mods::dlss::reconstruction

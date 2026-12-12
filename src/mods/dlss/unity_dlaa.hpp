/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <atomic>
#include <cassert>
#include <cstdint>
#include <optional>

#include <d3d11.h>
#include <wrl/client.h>

#include "../../utils/dlss/nvngx_host.hpp"
#include "../../utils/dlss/temporal.hpp"
#include "../../utils/log.hpp"
#include "../../utils/path.hpp"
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

  /// Release before Streamline proxy destruction as well as device teardown.
  void ResetDevice() {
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
    auto* context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(commands->get_native()));
    Microsoft::WRL::ComPtr<ID3D11Device> device;
    context->GetDevice(&device);
    static const auto application_path = utils::path::GetExecutableBasePath();
    auto result = reconstruction.TryInitialize(device.Get(), project_id, engine_version, application_path.c_str());
    if (NVSDK_NGX_SUCCEED(result)) {
      const bool reset = restarted || temporal.reset || !evaluated_frame
                         || *evaluated_frame + 1 != temporal.frame_index;
      result = reconstruction.TryEvaluate(
          context, scene, desc,
          reinterpret_cast<ID3D11Resource*>(static_cast<uintptr_t>(depth.handle)),
          reinterpret_cast<ID3D11Resource*>(static_cast<uintptr_t>(motion.handle)), nullptr,
          temporal.jitter_offset[0], temporal.jitter_offset[1], reset,
          utils::dlss::nvngx_host::ToNativeRenderPreset(requested_preset.load()),
          NVSDK_NGX_DLSS_Feature_Flags_IsHDR | NVSDK_NGX_DLSS_Feature_Flags_DepthInverted
              | NVSDK_NGX_DLSS_Feature_Flags_AutoExposure,
          temporal.motion_vector_scale[0], temporal.motion_vector_scale[1]);
    }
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
  utils::dlss::nvngx_host::D3D11Reconstruction reconstruction{/*invert_indicator_y=*/true};
};

}  // namespace renodx::mods::dlss::reconstruction

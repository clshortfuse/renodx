/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d12.h>

#include <cassert>
#include <cstdint>

#include <nvsdk_ngx.h>
#include <nvsdk_ngx_helpers.h>

#include "./nvngx_host.hpp"

namespace renodx::utils::dlss::nvngx_host {

// The caller owns the device, command list and textures. Retire recordings before
// changing feature configuration or shutting down the device.
class D3D12Reconstruction {
 public:
  D3D12Reconstruction() = default;
  D3D12Reconstruction(const D3D12Reconstruction&) = delete;
  D3D12Reconstruction& operator=(const D3D12Reconstruction&) = delete;

  [[nodiscard]] NVSDK_NGX_Result TryInitialize(ID3D12Device* source, const char* project_id,
                                              const char* engine_version, const wchar_t* data_path) {
    assert(device == nullptr);
    auto result = NVSDK_NGX_D3D12_Init_with_ProjectID(project_id, NVSDK_NGX_ENGINE_TYPE_CUSTOM,
                                                      engine_version, data_path, source);
    if (NVSDK_NGX_FAILED(result)) return result;
    device = source;
    result = NVSDK_NGX_D3D12_GetCapabilityParameters(&parameters);
    if (NVSDK_NGX_FAILED(result)) return result;
    int supported = 0;
    result = parameters->Get(NVSDK_NGX_Parameter_SuperSampling_Available, &supported);
    if (NVSDK_NGX_SUCCEED(result) && !supported) return NVSDK_NGX_Result_FAIL_FeatureNotSupported;
    return result;
  }

  [[nodiscard]] NVSDK_NGX_Result Shutdown() {
    auto result = ReleaseFeature();
    if (NVSDK_NGX_FAILED(result)) return result;
    if (parameters != nullptr) {
      result = NVSDK_NGX_D3D12_DestroyParameters(parameters);
      if (NVSDK_NGX_FAILED(result)) return result;
      parameters = nullptr;
    }
    if (device != nullptr) {
      result = NVSDK_NGX_D3D12_Shutdown1(device);
      if (NVSDK_NGX_SUCCEED(result)) {
        device = nullptr;
      }
    }
    return result;
  }

  [[nodiscard]] NVSDK_NGX_Result TryPrepare(ID3D12GraphicsCommandList* commands, uint32_t width, uint32_t height,
                                           DXGI_FORMAT format, RenderPreset preset) {
    if (feature != nullptr && width == feature_width && height == feature_height
        && format == feature_format && preset == feature_preset) return NVSDK_NGX_Result_Success;

    auto result = ReleaseFeature();
    if (NVSDK_NGX_FAILED(result)) return result;
    NVSDK_NGX_DLSS_Create_Params config = {
        .Feature = {
            .InWidth = width,
            .InHeight = height,
            .InTargetWidth = width,
            .InTargetHeight = height,
            .InPerfQualityValue = NVSDK_NGX_PerfQuality_Value_DLAA,
        },
        .InFeatureCreateFlags = NVSDK_NGX_DLSS_Feature_Flags_IsHDR
                                | NVSDK_NGX_DLSS_Feature_Flags_AutoExposure
                                | NVSDK_NGX_DLSS_Feature_Flags_DepthInverted,
    };
    parameters->Set(NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_DLAA,
                    static_cast<unsigned int>(ToNativeRenderPreset(preset)));
    result = NGX_D3D12_CREATE_DLSS_EXT(commands, 1, 1, &feature, parameters, &config);
    if (NVSDK_NGX_FAILED(result)) return result;
    feature_width = width;
    feature_height = height;
    feature_format = format;
    feature_preset = preset;
    first_frame = true;
    return result;
  }

  [[nodiscard]] NVSDK_NGX_Result TryEvaluate(ID3D12GraphicsCommandList* commands, ID3D12Resource* color,
                                            ID3D12Resource* depth, ID3D12Resource* pixel_motion, ID3D12Resource* output,
                                            float jitter_x, float jitter_y, float pre_exposure, bool reset) {
    assert(feature != nullptr);
    NVSDK_NGX_D3D12_DLSS_Eval_Params eval = {
        .Feature = {.pInColor = color, .pInOutput = output},
        .pInDepth = depth,
        .pInMotionVectors = pixel_motion,
        .InJitterOffsetX = jitter_x,
        .InJitterOffsetY = jitter_y,
        .InRenderSubrectDimensions = {feature_width, feature_height},
        .InReset = first_frame || reset,
        .InMVScaleX = 1.f,
        .InMVScaleY = 1.f,
        .InPreExposure = pre_exposure,
        .InExposureScale = 1.f,
    };
    const auto result = NGX_D3D12_EVALUATE_DLSS_EXT(commands, feature, parameters, &eval);
    first_frame = NVSDK_NGX_FAILED(result);
    return result;
  }

 private:
  [[nodiscard]] NVSDK_NGX_Result ReleaseFeature() {
    if (feature == nullptr) return NVSDK_NGX_Result_Success;
    const auto result = NVSDK_NGX_D3D12_ReleaseFeature(feature);
    if (NVSDK_NGX_SUCCEED(result)) {
      feature = nullptr;
    }
    return result;
  }

  ID3D12Device* device = nullptr;
  NVSDK_NGX_Parameter* parameters = nullptr;
  NVSDK_NGX_Handle* feature = nullptr;
  uint32_t feature_width = 0;
  uint32_t feature_height = 0;
  DXGI_FORMAT feature_format = DXGI_FORMAT_UNKNOWN;
  RenderPreset feature_preset = RenderPreset::DEFAULT;
  bool first_frame = true;
};

}  // namespace renodx::utils::dlss::nvngx_host

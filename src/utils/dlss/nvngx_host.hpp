#pragma once

#include <d3d11.h>
#include <wrl/client.h>

#include <cassert>
#include <cstdint>

#include <nvsdk_ngx.h>
#include <nvsdk_ngx_helpers.h>
#include <include/reshade.hpp>

#include "../path.hpp"

namespace renodx::utils::dlss::nvngx_host {

enum class RenderPreset : uint8_t {
  DEFAULT,
  J,
  K,
  L,
  M,
};

inline constexpr NVSDK_NGX_DLSS_Hint_Render_Preset ToNativeRenderPreset(RenderPreset preset) {
  switch (preset) {
    case RenderPreset::J: return NVSDK_NGX_DLSS_Hint_Render_Preset_J;
    case RenderPreset::K: return NVSDK_NGX_DLSS_Hint_Render_Preset_K;
    case RenderPreset::L: return NVSDK_NGX_DLSS_Hint_Render_Preset_L;
    case RenderPreset::M: return NVSDK_NGX_DLSS_Hint_Render_Preset_M;
    case RenderPreset::DEFAULT:
    default: return NVSDK_NGX_DLSS_Hint_Render_Preset_Default;
  }
}

class D3D11Reconstruction {
 public:
  D3D11Reconstruction() = default;
  explicit D3D11Reconstruction(bool invert_indicator_y) : indicator_invert_y_axis(invert_indicator_y) {}
  D3D11Reconstruction(const D3D11Reconstruction&) = delete;
  D3D11Reconstruction& operator=(const D3D11Reconstruction&) = delete;

  // Release explicitly at the owning addon's device-destruction or detach callback.
  void Reset() {
    if (feature != nullptr) {
      if (NVSDK_NGX_FAILED(NVSDK_NGX_D3D11_ReleaseFeature(feature))) {
        reshade::log::message(reshade::log::level::error, "NGX: D3D11 feature release failed.");
      }
      feature = nullptr;
    }
    output.Reset();
    if (parameters != nullptr) {
      if (NVSDK_NGX_FAILED(NVSDK_NGX_D3D11_DestroyParameters(parameters))) {
        reshade::log::message(reshade::log::level::error, "NGX: D3D11 parameter release failed.");
      }
      parameters = nullptr;
    }
    if (initialized) {
      if (NVSDK_NGX_FAILED(NVSDK_NGX_D3D11_Shutdown1(device))) {
        reshade::log::message(reshade::log::level::error, "NGX: D3D11 shutdown failed.");
      }
      initialized = false;
    }
    device = nullptr;
  }

  [[nodiscard]] NVSDK_NGX_Result TryInitialize(ID3D11Device* source_device, const char* project_id,
                                               const char* engine_version, const wchar_t* application_data_path) {
    if (source_device == device) return initialization_result;
    Reset();
    device = source_device;
    initialization_result = NVSDK_NGX_D3D11_Init_with_ProjectID(project_id, NVSDK_NGX_ENGINE_TYPE_CUSTOM,
                                                                engine_version, application_data_path, device);
    if (NVSDK_NGX_FAILED(initialization_result)) return initialization_result;
    initialized = true;
    initialization_result = NVSDK_NGX_D3D11_GetCapabilityParameters(&parameters);
    if (NVSDK_NGX_FAILED(initialization_result)) return initialization_result;
    int available = 0;
    initialization_result = parameters->Get(NVSDK_NGX_Parameter_SuperSampling_Available, &available);
    if (NVSDK_NGX_SUCCEED(initialization_result) && available == 0) {
      initialization_result = NVSDK_NGX_Result_FAIL_FeatureNotSupported;
    }
    return initialization_result;
  }

  struct Evaluation {
    const char* project_id = nullptr;
    const char* engine_version = nullptr;
    reshade::api::resource scene = {};
    D3D11_TEXTURE2D_DESC desc = {};
    reshade::api::resource depth = {};
    reshade::api::resource motion = {};
    reshade::api::resource exposure = {};
    float jitter_x = 0.f;
    float jitter_y = 0.f;
    bool reset = false;
    RenderPreset preset = RenderPreset::DEFAULT;
    int create_flags = NVSDK_NGX_DLSS_Feature_Flags_IsHDR;
    float motion_scale_x = 1.f;
    float motion_scale_y = 1.f;
  };

  // The caller owns the immediate-context state scope, including any preprocessing.
  [[nodiscard]] NVSDK_NGX_Result TryEvaluate(reshade::api::command_list* commands, const Evaluation& frame) {
    assert(commands->get_device()->get_api() == reshade::api::device_api::d3d11);
    auto* context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(commands->get_native()));
    Microsoft::WRL::ComPtr<ID3D11Device> source_device;
    context->GetDevice(&source_device);
    static const auto application_path = renodx::utils::path::GetExecutableBasePath();
    const auto initialized_result = TryInitialize(source_device.Get(), frame.project_id, frame.engine_version, application_path.c_str());
    if (NVSDK_NGX_FAILED(initialized_result)) return initialized_result;
    const auto native = [](reshade::api::resource resource) {
      return reinterpret_cast<ID3D11Resource*>(static_cast<uintptr_t>(resource.handle));
    };
    const auto result = TryRecord(context, native(frame.scene), frame.desc, native(frame.depth), native(frame.motion),
                                  native(frame.exposure), frame.jitter_x, frame.jitter_y, frame.reset, ToNativeRenderPreset(frame.preset),
                                  frame.create_flags, frame.motion_scale_x, frame.motion_scale_y);
    if (NVSDK_NGX_SUCCEED(result)) {
      commands->copy_resource({reinterpret_cast<uintptr_t>(output.Get())}, frame.scene);
    }
    return result;
  }

  [[nodiscard]] NVSDK_NGX_Result TryEvaluate(ID3D11DeviceContext* context, ID3D11Texture2D* scene,
                                             const D3D11_TEXTURE2D_DESC& desc, ID3D11Resource* depth,
                                             ID3D11Resource* pixel_motion, ID3D11Resource* exposure,
                                             float jitter_x, float jitter_y, bool reset,
                                             NVSDK_NGX_DLSS_Hint_Render_Preset preset) {
    return TryEvaluate(context, scene, desc, depth, pixel_motion, exposure, jitter_x, jitter_y,
                       reset, preset, NVSDK_NGX_DLSS_Feature_Flags_IsHDR, 1.f, 1.f);
  }

  [[nodiscard]] NVSDK_NGX_Result TryEvaluate(ID3D11DeviceContext* context, ID3D11Texture2D* scene,
                                             const D3D11_TEXTURE2D_DESC& desc, ID3D11Resource* depth,
                                             ID3D11Resource* motion, ID3D11Resource* exposure,
                                             float jitter_x, float jitter_y, bool reset,
                                             NVSDK_NGX_DLSS_Hint_Render_Preset preset, int create_flags,
                                             float motion_scale_x, float motion_scale_y) {
    const auto result = TryRecord(context, scene, desc, depth, motion, exposure, jitter_x, jitter_y, reset,
                                  preset, create_flags, motion_scale_x, motion_scale_y);
    if (NVSDK_NGX_SUCCEED(result)) context->CopyResource(scene, output.Get());
    return result;
  }

 private:
  [[nodiscard]] NVSDK_NGX_Result TryRecord(ID3D11DeviceContext* context, ID3D11Resource* scene,
                                           const D3D11_TEXTURE2D_DESC& desc, ID3D11Resource* depth,
                                           ID3D11Resource* motion, ID3D11Resource* exposure,
                                           float jitter_x, float jitter_y, bool reset,
                                           NVSDK_NGX_DLSS_Hint_Render_Preset preset, int create_flags,
                                           float motion_scale_x, float motion_scale_y) {
    if (feature == nullptr || width != desc.Width || height != desc.Height || format != desc.Format
        || model != preset || feature_flags != create_flags) {
      if (feature != nullptr) {
        const auto result = NVSDK_NGX_D3D11_ReleaseFeature(feature);
        if (NVSDK_NGX_FAILED(result)) return result;
        feature = nullptr;
      }
      const D3D11_TEXTURE2D_DESC output_desc = {
          .Width = desc.Width,
          .Height = desc.Height,
          .MipLevels = 1,
          .ArraySize = 1,
          .Format = desc.Format,
          .SampleDesc = {1, 0},
          .Usage = D3D11_USAGE_DEFAULT,
          .BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS,
      };
      if (FAILED(device->CreateTexture2D(&output_desc, nullptr, output.ReleaseAndGetAddressOf()))) {
        return NVSDK_NGX_Result_FAIL_PlatformError;
      }
      NVSDK_NGX_DLSS_Create_Params create = {
          .Feature = {
              .InWidth = desc.Width,
              .InHeight = desc.Height,
              .InTargetWidth = desc.Width,
              .InTargetHeight = desc.Height,
              .InPerfQualityValue = NVSDK_NGX_PerfQuality_Value_DLAA,
          },
          .InFeatureCreateFlags = create_flags,
      };
      parameters->Set(NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_DLAA, static_cast<unsigned int>(preset));
      const auto result = NGX_D3D11_CREATE_DLSS_EXT(context, &feature, parameters, &create);
      if (NVSDK_NGX_FAILED(result)) return result;
      width = desc.Width;
      height = desc.Height;
      format = desc.Format;
      model = preset;
      feature_flags = create_flags;
      reset = true;
    }
    NVSDK_NGX_D3D11_DLSS_Eval_Params eval = {
        .Feature = {.pInColor = scene, .pInOutput = output.Get()},
        .pInDepth = depth,
        .pInMotionVectors = motion,
        .InJitterOffsetX = jitter_x,
        .InJitterOffsetY = jitter_y,
        .InRenderSubrectDimensions = {width, height},
        .InReset = reset,
        .InMVScaleX = motion_scale_x,
        .InMVScaleY = motion_scale_y,
        .pInExposureTexture = exposure,
        .InPreExposure = 1.f,
        .InExposureScale = 1.f,
        .InIndicatorInvertYAxis = indicator_invert_y_axis,
    };
    return NGX_D3D11_EVALUATE_DLSS_EXT(context, feature, parameters, &eval);
  }

  const bool indicator_invert_y_axis = false;
  ID3D11Device* device = nullptr;
  bool initialized = false;
  NVSDK_NGX_Result initialization_result = NVSDK_NGX_Result_FAIL_NotInitialized;
  NVSDK_NGX_Parameter* parameters = nullptr;
  NVSDK_NGX_Handle* feature = nullptr;
  Microsoft::WRL::ComPtr<ID3D11Texture2D> output;
  UINT width = 0, height = 0;
  int feature_flags = 0;
  DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
  NVSDK_NGX_DLSS_Hint_Render_Preset model = NVSDK_NGX_DLSS_Hint_Render_Preset_Default;
};

}  // namespace renodx::utils::dlss::nvngx_host

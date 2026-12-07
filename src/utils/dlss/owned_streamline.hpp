/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <span>

#include <sl.h>
#include <sl_dlss_g.h>
#include <sl_pcl.h>
#include <sl_reflex.h>

#include "./temporal.hpp"

namespace renodx::utils::dlss::owned_streamline {

static_assert(SL_VERSION_MAJOR == 2 && SL_VERSION_MINOR == 14 && SL_VERSION_PATCH == 16);

enum class PresentationPath : uint8_t {
  COMPATIBLE = 0u,
  RESHADE_ON_STREAMLINE_OUTPUT = 1u,
};

struct Api {
  HMODULE module = nullptr;
  PFun_slInit* init = nullptr;
  PFun_slShutdown* shutdown = nullptr;
  PFun_slSetD3DDevice* set_d3d_device = nullptr;
  PFun_slUpgradeInterface* upgrade_interface = nullptr;
  PFun_slGetNativeInterface* get_native_interface = nullptr;
  PFun_slIsFeatureSupported* is_feature_supported = nullptr;
  PFun_slGetFeatureFunction* get_feature_function = nullptr;
  PFun_slFreeResources* free_resources = nullptr;
  PFun_slGetNewFrameToken* get_new_frame_token = nullptr;
  PFun_slSetConstants* set_constants = nullptr;
  PFun_slSetTagForFrame* set_tag_for_frame = nullptr;
  PFun_slDLSSGSetOptions* set_dlssg_options = nullptr;
  PFun_slDLSSGGetState* get_dlssg_state = nullptr;
  PFun_slReflexSetOptions* set_reflex_options = nullptr;
  PFun_slReflexSleep* reflex_sleep = nullptr;
  PFun_slPCLSetMarker* set_pcl_marker = nullptr;

  template <typename T>
  T* Resolve(const char* name) const {
    return module != nullptr
               ? reinterpret_cast<T*>(GetProcAddress(module, name))
               : nullptr;
  }

  bool ResolveCore(HMODULE new_module) {
    module = new_module;
    init = Resolve<PFun_slInit>("slInit");
    shutdown = Resolve<PFun_slShutdown>("slShutdown");
    set_d3d_device = Resolve<PFun_slSetD3DDevice>("slSetD3DDevice");
    upgrade_interface = Resolve<PFun_slUpgradeInterface>("slUpgradeInterface");
    get_native_interface = Resolve<PFun_slGetNativeInterface>("slGetNativeInterface");
    is_feature_supported = Resolve<PFun_slIsFeatureSupported>("slIsFeatureSupported");
    get_feature_function = Resolve<PFun_slGetFeatureFunction>("slGetFeatureFunction");
    free_resources = Resolve<PFun_slFreeResources>("slFreeResources");
    get_new_frame_token = Resolve<PFun_slGetNewFrameToken>("slGetNewFrameToken");
    set_constants = Resolve<PFun_slSetConstants>("slSetConstants");
    set_tag_for_frame = Resolve<PFun_slSetTagForFrame>("slSetTagForFrame");
    return HasCore() && HasFrameSubmission();
  }

  bool HasCore() const {
    return init != nullptr
        && shutdown != nullptr
        && set_d3d_device != nullptr
        && upgrade_interface != nullptr
        && get_native_interface != nullptr
        && is_feature_supported != nullptr
        && get_feature_function != nullptr
        && free_resources != nullptr;
  }

  bool HasFrameSubmission() const {
    return get_new_frame_token != nullptr
        && set_constants != nullptr
        && set_tag_for_frame != nullptr;
  }

  bool ResolveDLSSG() {
    if (get_feature_function == nullptr) return false;

    void* set_options = nullptr;
    void* get_state = nullptr;
    if (get_feature_function(sl::kFeatureDLSS_G, "slDLSSGSetOptions", set_options)
            != sl::Result::eOk
        || get_feature_function(sl::kFeatureDLSS_G, "slDLSSGGetState", get_state)
            != sl::Result::eOk) {
      set_dlssg_options = nullptr;
      get_dlssg_state = nullptr;
      return false;
    }
    set_dlssg_options = reinterpret_cast<PFun_slDLSSGSetOptions*>(set_options);
    get_dlssg_state = reinterpret_cast<PFun_slDLSSGGetState*>(get_state);
    return true;
  }

  bool ResolveLatency(bool require_reflex_sleep) {
    if (get_feature_function == nullptr) return false;

    void* set_reflex_options_function = nullptr;
    void* reflex_sleep_function = nullptr;
    void* set_pcl_marker_function = nullptr;
    if (get_feature_function(
            sl::kFeatureReflex,
            "slReflexSetOptions",
            set_reflex_options_function)
            != sl::Result::eOk
        || (require_reflex_sleep
            && get_feature_function(
                   sl::kFeatureReflex,
                   "slReflexSleep",
                   reflex_sleep_function)
                != sl::Result::eOk)
        || get_feature_function(
               sl::kFeaturePCL,
               "slPCLSetMarker",
               set_pcl_marker_function)
            != sl::Result::eOk) {
      set_reflex_options = nullptr;
      reflex_sleep = nullptr;
      set_pcl_marker = nullptr;
      return false;
    }
    set_reflex_options = reinterpret_cast<PFun_slReflexSetOptions*>(
        set_reflex_options_function);
    reflex_sleep = require_reflex_sleep
                       ? reinterpret_cast<PFun_slReflexSleep*>(reflex_sleep_function)
                       : nullptr;
    set_pcl_marker = reinterpret_cast<PFun_slPCLSetMarker*>(set_pcl_marker_function);
    return true;
  }

  sl::Result GetNativeInterface(void* proxy_interface, void** native_interface) const {
    if (native_interface == nullptr) return sl::Result::eErrorInvalidParameter;
    *native_interface = nullptr;
    if (proxy_interface == nullptr) return sl::Result::eErrorInvalidParameter;
    if (get_native_interface == nullptr) return sl::Result::eErrorInitNotCalled;

    return get_native_interface(proxy_interface, native_interface);
  }

  void ResetFeatureFunctions() {
    set_dlssg_options = nullptr;
    get_dlssg_state = nullptr;
    set_reflex_options = nullptr;
    reflex_sleep = nullptr;
    set_pcl_marker = nullptr;
  }
};

inline sl::Result SetFrameConstants(const Api& api, const sl::FrameToken& token,
                                    const sl::ViewportHandle& viewport, const temporal::FrameState& frame) {
  if (api.set_constants == nullptr) return sl::Result::eErrorInitNotCalled;
  if (!frame.camera_matrices_valid || !frame.projection_valid || !frame.camera.valid || !frame.camera.position_valid) {
    return sl::Result::eErrorInvalidParameter;
  }

  sl::Constants constants = {};
  const auto copy_matrix = [](const std::array<float, 16>& source, sl::float4x4* destination) {
    static_assert(sizeof(sl::float4x4) == 16 * sizeof(float));
    std::memcpy(destination, source.data(), sizeof(*destination));
  };
  copy_matrix(frame.camera_view_to_clip, &constants.cameraViewToClip);
  copy_matrix(frame.clip_to_camera_view, &constants.clipToCameraView);
  copy_matrix(frame.clip_to_prev_clip, &constants.clipToPrevClip);
  copy_matrix(frame.prev_clip_to_clip, &constants.prevClipToClip);
  const auto vector = [](const std::array<float, 3>& source) { return sl::float3(source[0], source[1], source[2]); };
  constants.cameraFwd = vector(frame.camera.forward);
  constants.cameraUp = vector(frame.camera.up);
  constants.cameraRight = vector(frame.camera.right);
  constants.cameraPos = vector(frame.camera.position);
  constants.jitterOffset = {frame.jitter_offset[0], frame.jitter_offset[1]};
  constants.mvecScale = {frame.motion_vector_scale[0], frame.motion_vector_scale[1]};
  constants.cameraPinholeOffset = {frame.camera_pinhole_offset[0], frame.camera_pinhole_offset[1]};
  constants.cameraNear = frame.camera_near;
  constants.cameraFar = frame.camera_far;
  constants.cameraFOV = frame.camera_fov;
  constants.cameraAspectRatio = frame.camera_aspect_ratio;
  const auto boolean = [](bool value) { return value ? sl::Boolean::eTrue : sl::Boolean::eFalse; };
  constants.depthInverted = boolean(frame.depth_inverted);
  constants.cameraMotionIncluded = boolean(frame.camera_motion_included);
  constants.motionVectors3D = boolean(frame.motion_vectors_3d);
  constants.orthographicProjection = boolean(frame.orthographic_projection);
  constants.motionVectorsDilated = boolean(frame.motion_vectors_dilated);
  constants.motionVectorsJittered = boolean(frame.motion_vectors_jittered);
  constants.reset = boolean(frame.reset);
  return api.set_constants(constants, token, viewport);
}

struct FrameResource {
  void* native = nullptr;
  uint32_t state = UINT32_MAX;
  sl::BufferType type = {};
  sl::ResourceLifecycle lifecycle = sl::ResourceLifecycle::eValidUntilPresent;
  uint32_t width = 0u;
  uint32_t height = 0u;
};

inline sl::Result SetFrameTags(
    const Api& api,
    const sl::FrameToken& frame,
    const sl::ViewportHandle& viewport,
    std::span<const FrameResource> frame_resources,
    sl::CommandBuffer* command_buffer,
    const sl::FrameToken** dispatched_frame) {
  if (api.set_tag_for_frame == nullptr) return sl::Result::eErrorInitNotCalled;
  if (frame_resources.empty() || frame_resources.size() > 8u) {
    return sl::Result::eErrorInvalidParameter;
  }

  std::array<sl::Resource, 8u> resources = {};
  std::array<sl::ResourceTag, 8u> tags = {};
  std::array<sl::Extent, 8u> extents = {};
  for (size_t i = 0u; i < frame_resources.size(); ++i) {
    const bool extent_only_back_buffer =
        frame_resources[i].native == nullptr
        && frame_resources[i].type == sl::kBufferTypeBackbuffer;
    if ((!extent_only_back_buffer && frame_resources[i].native == nullptr)
        || frame_resources[i].width == 0u
        || frame_resources[i].height == 0u) {
      return sl::Result::eErrorInvalidParameter;
    }
    if (!extent_only_back_buffer) {
      resources[i] = sl::Resource(
          sl::ResourceType::eTex2d,
          frame_resources[i].native,
          frame_resources[i].state);
    }
    extents[i] = {
        .top = 0u,
        .left = 0u,
        .width = frame_resources[i].width,
        .height = frame_resources[i].height,
    };
    tags[i] = sl::ResourceTag(
        extent_only_back_buffer ? nullptr : &resources[i],
        frame_resources[i].type,
        frame_resources[i].lifecycle,
        &extents[i]);
  }
  // Streamline installs each tag separately. Even a failed dispatch may need withdrawal.
  if (dispatched_frame != nullptr) {
    *dispatched_frame = &frame;
  }
  return api.set_tag_for_frame(
      frame,
      viewport,
      tags.data(),
      static_cast<uint32_t>(frame_resources.size()),
      command_buffer);
}

inline sl::Result SetFrameTags(
    const Api& api,
    const sl::FrameToken& frame,
    const sl::ViewportHandle& viewport,
    std::span<const FrameResource> frame_resources,
    sl::CommandBuffer* command_buffer = nullptr) {
  return SetFrameTags(api, frame, viewport, frame_resources, command_buffer, nullptr);
}

inline sl::Result ClearFrameTags(
    const Api& api,
    const sl::FrameToken& frame,
    const sl::ViewportHandle& viewport,
    std::span<const sl::BufferType> buffer_types,
    sl::CommandBuffer* command_buffer = nullptr) {
  if (api.set_tag_for_frame == nullptr) return sl::Result::eErrorInitNotCalled;
  if (buffer_types.empty() || buffer_types.size() > 8u) {
    return sl::Result::eErrorInvalidParameter;
  }

  std::array<sl::ResourceTag, 8u> tags = {};
  for (size_t i = 0u; i < buffer_types.size(); ++i) {
    tags[i] = sl::ResourceTag(
        nullptr,
        buffer_types[i],
        sl::ResourceLifecycle::eValidUntilPresent);
  }
  return api.set_tag_for_frame(
      frame,
      viewport,
      tags.data(),
      static_cast<uint32_t>(buffer_types.size()),
      command_buffer);
}

/// Submit only depth, motion vectors, HUD-less color, UI alpha, or backbuffer tags on viewport zero.
/// Withdraw before allocating another SDK token: Streamline owns and reuses the token slots.
class FrameGenerationTags {
 public:
  sl::Result Submit(const Api& api, const sl::FrameToken& frame, std::span<const FrameResource> resources) {
    return SetFrameTags(api, frame, sl::ViewportHandle(0u), resources, nullptr, &tagged_frame_token);
  }

  sl::Result Withdraw(const Api& api) {
    if (tagged_frame_token == nullptr) return sl::Result::eOk;
    constexpr std::array types = {
        sl::kBufferTypeDepth, sl::kBufferTypeMotionVectors, sl::kBufferTypeHUDLessColor,
        sl::kBufferTypeUIAlpha, sl::kBufferTypeBackbuffer,
    };
    const auto result = ClearFrameTags(api, *tagged_frame_token, sl::ViewportHandle(0u), types);
    if (result == sl::Result::eOk) {
      tagged_frame_token = nullptr;
    }
    return result;
  }

 private:
  const sl::FrameToken* tagged_frame_token = nullptr;
};

}  // namespace renodx::utils::dlss::owned_streamline

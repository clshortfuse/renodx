/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <mutex>
#include <shared_mutex>

#include <sl_core_types.h>

#include "../cross_addon.hpp"

namespace renodx::utils::dlss::streamline {

struct StreamlineVersionInfo {
  bool known = false;
  uint32_t major = 0u;
  uint32_t minor = 0u;
  uint32_t patch = 0u;
  uint32_t source = 0u;
};

enum class StreamlineVersionSource : uint32_t {
  Unknown,
  HostSDK,
  FeatureVersion,
};

struct __declspec(uuid("4c8fe3e6-f079-4224-a70a-b7bfb829129d")) StreamlineVersionSharedData {
  std::shared_mutex mutex;
  uint64_t version = 0u;
  StreamlineVersionSource source = StreamlineVersionSource::Unknown;
};
static cross_addon::Shared<StreamlineVersionSharedData> observed_streamline_version_shared;

inline void SetStreamlineSDKVersion(uint64_t sdk_version) {
  auto* shared_data = observed_streamline_version_shared.data;
  if (shared_data == nullptr) return;
  const std::unique_lock lock(shared_data->mutex);
  if (shared_data->source == StreamlineVersionSource::FeatureVersion) return;

  shared_data->version = sdk_version;
  shared_data->source = StreamlineVersionSource::HostSDK;
}

inline void SetStreamlineFeatureVersion(const sl::Version& version) {
  if (!version) return;
  auto* shared_data = observed_streamline_version_shared.data;
  if (shared_data == nullptr) return;
  const std::unique_lock lock(shared_data->mutex);

  shared_data->version = (static_cast<uint64_t>(version.major) << 48u)
                         | (static_cast<uint64_t>(version.minor) << 32u)
                         | (static_cast<uint64_t>(version.build) << 16u)
                         | sl::kSDKVersionMagic;
  shared_data->source = StreamlineVersionSource::FeatureVersion;
}

inline StreamlineVersionInfo GetStreamlineVersionInfo() {
  auto* shared_data = observed_streamline_version_shared.data;
  if (shared_data == nullptr) return {};
  uint64_t raw_version = 0u;
  StreamlineVersionSource source = StreamlineVersionSource::Unknown;
  {
    const std::shared_lock lock(shared_data->mutex);
    raw_version = shared_data->version;
    source = shared_data->source;
  }
  StreamlineVersionInfo version = {};
  if ((raw_version & 0xffffu) == sl::kSDKVersionMagic) {
    version = {
        .known = true,
        .major = static_cast<uint32_t>((raw_version >> 48u) & 0xffffu),
        .minor = static_cast<uint32_t>((raw_version >> 32u) & 0xffffu),
        .patch = static_cast<uint32_t>((raw_version >> 16u) & 0xffffu),
    };
  }
  version.source = static_cast<uint32_t>(source);
  return version;
}

inline const char* GetStreamlineVersionSourceName(const StreamlineVersionInfo& version) {
  switch (static_cast<StreamlineVersionSource>(version.source)) {
    case StreamlineVersionSource::HostSDK:
      return "host SDK";
    case StreamlineVersionSource::FeatureVersion:
      return "runtime feature";
    case StreamlineVersionSource::Unknown:
    default:
      return "unknown";
  }
}

inline const char* GetStreamlineBufferTypeName(sl::BufferType type) {
  switch (type) {
    case sl::kBufferTypeDepth:
      return "Depth";
    case sl::kBufferTypeMotionVectors:
      return "Motion Vectors";
    case sl::kBufferTypeHUDLessColor:
      return "HUDLess Color";
    case sl::kBufferTypeScalingInputColor:
      return "Scaling Input Color";
    case sl::kBufferTypeScalingOutputColor:
      return "Scaling Output Color";
    case sl::kBufferTypeNormals:
      return "Normals";
    case sl::kBufferTypeRoughness:
      return "Roughness";
    case sl::kBufferTypeAlbedo:
      return "Albedo";
    case sl::kBufferTypeSpecularAlbedo:
      return "Specular Albedo";
    case sl::kBufferTypeIndirectAlbedo:
      return "Indirect Albedo";
    case sl::kBufferTypeSpecularMotionVectors:
      return "Specular Motion Vectors";
    case sl::kBufferTypeDisocclusionMask:
      return "Disocclusion Mask";
    case sl::kBufferTypeEmissive:
      return "Emissive";
    case sl::kBufferTypeExposure:
      return "Exposure";
    case sl::kBufferTypeNormalRoughness:
      return "Normal Roughness";
    case sl::kBufferTypeDiffuseHitNoisy:
      return "Diffuse Hit Noisy";
    case sl::kBufferTypeDiffuseHitDenoised:
      return "Diffuse Hit Denoised";
    case sl::kBufferTypeSpecularHitNoisy:
      return "Specular Hit Noisy";
    case sl::kBufferTypeSpecularHitDenoised:
      return "Specular Hit Denoised";
    case sl::kBufferTypeShadowNoisy:
      return "Shadow Noisy";
    case sl::kBufferTypeShadowDenoised:
      return "Shadow Denoised";
    case sl::kBufferTypeAmbientOcclusionNoisy:
      return "Ambient Occlusion Noisy";
    case sl::kBufferTypeAmbientOcclusionDenoised:
      return "Ambient Occlusion Denoised";
    case sl::kBufferTypeUIColorAndAlpha:
      return "UI Color And Alpha";
    case sl::kBufferTypeShadowHint:
      return "Shadow Hint";
    case sl::kBufferTypeReflectionHint:
      return "Reflection Hint";
    case sl::kBufferTypeParticleHint:
      return "Particle Hint";
    case sl::kBufferTypeTransparencyHint:
      return "Transparency Hint";
    case sl::kBufferTypeAnimatedTextureHint:
      return "Animated Texture Hint";
    case sl::kBufferTypeBiasCurrentColorHint:
      return "Bias Current Color Hint";
    case sl::kBufferTypeRaytracingDistance:
      return "Raytracing Distance";
    case sl::kBufferTypeReflectionMotionVectors:
      return "Reflection Motion Vectors";
    case sl::kBufferTypePosition:
      return "Position";
    case sl::kBufferTypeInvalidDepthMotionHint:
      return "Invalid Depth Motion Hint";
    case sl::kBufferTypeAlpha:
      return "Alpha";
    case sl::kBufferTypeOpaqueColor:
      return "Opaque Color";
    case sl::kBufferTypeReactiveMaskHint:
      return "Reactive Mask Hint";
    case sl::kBufferTypeTransparencyAndCompositionMaskHint:
      return "Transparency And Composition Mask Hint";
    case sl::kBufferTypeReflectedAlbedo:
      return "Reflected Albedo";
    case sl::kBufferTypeColorBeforeParticles:
      return "Color Before Particles";
    case sl::kBufferTypeColorBeforeTransparency:
      return "Color Before Transparency";
    case sl::kBufferTypeColorBeforeFog:
      return "Color Before Fog";
    case sl::kBufferTypeSpecularHitDistance:
      return "Specular Hit Distance";
    case sl::kBufferTypeSpecularRayDirectionHitDistance:
      return "Specular Ray Direction Hit Distance";
    case sl::kBufferTypeSpecularRayDirection:
      return "Specular Ray Direction";
    case sl::kBufferTypeDiffuseHitDistance:
      return "Diffuse Hit Distance";
    case sl::kBufferTypeDiffuseRayDirectionHitDistance:
      return "Diffuse Ray Direction Hit Distance";
    case sl::kBufferTypeDiffuseRayDirection:
      return "Diffuse Ray Direction";
    case sl::kBufferTypeHiResDepth:
      return "HiRes Depth";
    case sl::kBufferTypeLinearDepth:
      return "Linear Depth";
    case sl::kBufferTypeBidirectionalDistortionField:
      return "Bidirectional Distortion Field";
    case sl::kBufferTypeTransparencyLayer:
      return "Transparency Layer";
    case sl::kBufferTypeTransparencyLayerOpacity:
      return "Transparency Layer Opacity";
    case sl::kBufferTypeBackbuffer:
      return "Backbuffer";
    case sl::kBufferTypeNoWarpMask:
      return "No Warp Mask";
    case sl::kBufferTypeColorAfterParticles:
      return "Color After Particles";
    case sl::kBufferTypeColorAfterTransparency:
      return "Color After Transparency";
    case sl::kBufferTypeColorAfterFog:
      return "Color After Fog";
    case sl::kBufferTypeScreenSpaceSubsurfaceScatteringGuide:
      return "Screen Space Subsurface Scattering Guide";
    case sl::kBufferTypeColorBeforeScreenSpaceSubsurfaceScattering:
      return "Color Before Screen Space Subsurface Scattering";
    case sl::kBufferTypeColorAfterScreenSpaceSubsurfaceScattering:
      return "Color After Screen Space Subsurface Scattering";
    case sl::kBufferTypeScreenSpaceRefractionGuide:
      return "Screen Space Refraction Guide";
    case sl::kBufferTypeColorBeforeScreenSpaceRefraction:
      return "Color Before Screen Space Refraction";
    case sl::kBufferTypeColorAfterScreenSpaceRefraction:
      return "Color After Screen Space Refraction";
    case sl::kBufferTypeDepthOfFieldGuide:
      return "Depth Of Field Guide";
    case sl::kBufferTypeColorBeforeDepthOfField:
      return "Color Before Depth Of Field";
    case sl::kBufferTypeColorAfterDepthOfField:
      return "Color After Depth Of Field";
    case sl::kBufferTypeScalingOutputAlpha:
      return "Scaling Output Alpha";
    case sl::kBufferTypeResponsivityMask:
      return "Responsivity Mask";
    case sl::kBufferTypeUIAlpha:
      return "UI Alpha";
    default:
      return "Unknown";
  }
}

}  // namespace renodx::utils::dlss::streamline

#ifndef HITMANWOA_ATLASTOVOLUME_HLSLI
#define HITMANWOA_ATLASTOVOLUME_HLSLI

#include "../common.hlsli"

// Single source for the game's AtlasToVolume compute shaders, which turn the 64x64 LUT atlas (one 16x16 tile per blue
// slice, four to a row, laid out by sRGB input) into the 16x16x16 volume PostChainMerge reads. Variant files set:
// both 0 (AtlasToVolumeCS): copies each atlas cell and sRGB-encodes it.
// ATLASTOVOLUME_HDR (AtlasToVolumeHDRCS): resamples for linear input (cell / 15), keeping the output as is.
// ATLASTOVOLUME_INPUT_GAMMA2 (AtlasToVolumeInputGamma2CS): resamples for squared input, read with sqrt(color), and
//   sRGB-encodes the output.
// ATLASTOVOLUME_VR: those two's VR builds, blended toward a neutral LUT by fNeutralLUT.
// With Enhanced LUT sampling those two copy the atlas too, matching PostChainMerge's sRGB input.

#if !defined(ATLASTOVOLUME_HDR) || !defined(ATLASTOVOLUME_INPUT_GAMMA2) || !defined(ATLASTOVOLUME_VR)
#error "Set every ATLASTOVOLUME_ define before including AtlasToVolume.hlsli."
#endif

#if ATLASTOVOLUME_HDR && ATLASTOVOLUME_INPUT_GAMMA2
#error "ATLASTOVOLUME_HDR and ATLASTOVOLUME_INPUT_GAMMA2 are separate builds."
#endif

struct S_cbColorCorrectionResolve {
  float fNeutralLUT;
};

Texture2D<float4> srvAtlasTexture : register(t0);

RWTexture3D<float4> uavVolumeTexture : register(u0);

#if ATLASTOVOLUME_VR
cbuffer _cbColorCorrectionResolve : register(b5) {
  S_cbColorCorrectionResolve cbColorCorrectionResolve : packoffset(c0);
};
#endif

#if ATLASTOVOLUME_HDR || ATLASTOVOLUME_INPUT_GAMMA2
SamplerState samplerLinearClampNode : register(s4);
#endif

// The game's lerp form of the sRGB curve, so the vanilla builds compile the same; Enhanced uses the library's.
float3 EncodeSRGB(float3 color) {
  return lerp(color * 12.92f, (pow(abs(color), 1.f / 2.4f) * 1.055f) - 0.055f, float3(color > 0.0031308f));
}

// Where a blue slice's tile starts in the atlas.
int2 GetAtlasTileOrigin(uint slice) {
  return int2((slice << 4) & 48, (slice >> 2) << 4);
}

[numthreads(4, 4, 4)]
void main(
    uint3 SV_DispatchThreadID: SV_DispatchThreadID,
    uint3 SV_GroupID: SV_GroupID,
    uint3 SV_GroupThreadID: SV_GroupThreadID,
    uint SV_GroupIndex: SV_GroupIndex) {
  uint3 cell = SV_DispatchThreadID;

#if ATLASTOVOLUME_HDR || ATLASTOVOLUME_INPUT_GAMMA2
  float3 atlas_coord;
  float4 volume;
  [branch]
  if (PROCESSING_LUT_SAMPLING != 0.f) {
    // Enhanced: cells stand for sRGB values, which land on atlas cells, so each is a copy.
    atlas_coord = float3(cell) / 15.f;
    volume = srvAtlasTexture.Load(int3(GetAtlasTileOrigin(cell.z) + int2(cell.xy), 0));
#if ATLASTOVOLUME_INPUT_GAMMA2
    // Not saturated, so a grade above 1 survives. Negatives are cut here, not left to the volume's format.
    volume.rgb = max(renodx::color::srgb::Encode(volume.rgb), 0.f);
#endif
  } else {
#if ATLASTOVOLUME_INPUT_GAMMA2
    // This build converts the cell index as a signed integer and the HDR build as an unsigned one.
    float3 color = float3(int3(cell)) / 15.f;
    color *= color;
#else
    float3 color = float3(cell) / 15.f;
#endif
    atlas_coord = saturate(EncodeSRGB(color));

    // A trilinear read: bilinear within the two nearest blue slices, then a blend between them.
    float3 texel_coord = atlas_coord * 15.f;
    uint slice = uint(texel_coord.z);
    float slice_blend = texel_coord.z - float(slice);
    float2 in_tile = texel_coord.xy + 0.5f;
    float4 lower = srvAtlasTexture.SampleLevel(samplerLinearClampNode, (float2(GetAtlasTileOrigin(slice)) + in_tile) * (1.f / 64.f), 0.f);
    float4 upper = srvAtlasTexture.SampleLevel(samplerLinearClampNode, (float2(GetAtlasTileOrigin(slice + 1)) + in_tile) * (1.f / 64.f), 0.f);
    volume = lerp(lower, upper, slice_blend);
#if ATLASTOVOLUME_INPUT_GAMMA2
    volume.rgb = saturate(EncodeSRGB(volume.rgb));
#endif
  }

#if ATLASTOVOLUME_VR
  volume = lerp(volume, float4(atlas_coord, 1.f), cbColorCorrectionResolve.fNeutralLUT);
#endif
#else
  float4 texel = srvAtlasTexture.Load(int3(GetAtlasTileOrigin(cell.z) + int2(cell.xy), 0));
  float4 volume = float4(saturate(EncodeSRGB(texel.rgb)), texel.a);
#endif

  uavVolumeTexture[int3(cell)] = volume;
}

#endif  // HITMANWOA_ATLASTOVOLUME_HLSLI

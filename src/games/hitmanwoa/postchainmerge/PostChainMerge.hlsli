#ifndef HITMANWOA_POSTCHAINMERGE_HLSLI
#define HITMANWOA_POSTCHAINMERGE_HLSLI

#include "../common.hlsli"
#include "../glare/bloom.hlsli"

// Single source for the game's PostChainMerge[H][C][SD]<0|1|2> compute shaders, normal and VR. Variant files set:
// POSTCHAINMERGE_HDR ("H"): HDR output.
// POSTCHAINMERGE_LUT_INPUT_GAMMA2 (0 for "C"): reads the LUT with sqrt(color), as AtlasToVolumeInputGamma2CS builds it.
//   In HDR it also subtracts the LUT's black level.
// POSTCHAINMERGE_OVERLAY ("SD"): blends in mapTLB0, displaced and masked by mapTLC1, and tints it.
// POSTCHAINMERGE_TONEMAP (the digit): m_eHDRToneMapType, the SDR curve: 0 linear, 1 Reinhard, 2 Hable. The game's HDR
//   shaders ignore it; the mod's HDR path uses it.
// POSTCHAINMERGE_VR: groups come from srvValidGroupIdsVR, vignette and fade are per eye, and the output is a texture
//   array. Otherwise the grid texture supplies distortion, vignette and fade.
// POSTCHAINMERGE_PIP: the MergePIP_<HDR|LDR><0|1|2>_PS pixel shaders, which run the picture-in-picture image through
//   the same chain without bloom, vignette, grain or fade. Their dither follows the pixel position, and their alpha is
//   a luminance.
// Names are the game's, from older versions of its shader library.

#if !defined(POSTCHAINMERGE_HDR) || !defined(POSTCHAINMERGE_LUT_INPUT_GAMMA2) || !defined(POSTCHAINMERGE_OVERLAY) \
    || !defined(POSTCHAINMERGE_TONEMAP) || !defined(POSTCHAINMERGE_VR) || !defined(POSTCHAINMERGE_PIP)
#error "Set every POSTCHAINMERGE_ define before including PostChainMerge.hlsli."
#endif

#if POSTCHAINMERGE_PIP && (POSTCHAINMERGE_OVERLAY || POSTCHAINMERGE_VR)
#error "MergePIP has no overlay or VR build."
#endif

struct SHDRAdaptationState {
  float m_fLuminanceGeometricMean;
  float m_fAdaptedMiddleGray;
  float m_fAdaptedBloomPoint;
  float m_fAdaptedBloomPointThreshold;
  float m_fAdaptedLuminance;
  float m_fAdaptedExposure;
  float m_fAdaptedBrightPassThreshold;
};

#if POSTCHAINMERGE_PIP
struct S_cbPIP {
  float4 ScreenPos;
  float4 BaseSize;
  float4 vHDRParams;
  float3 vColorTint;
  float fRcpMappedWhitePoint;
};

Texture2D<float4> mapTPC0 : register(t0);
Texture3D<float4> srvColorCorrectionVolume : register(t2);
StructuredBuffer<SHDRAdaptationState> srvHDRAdaptationState : register(t6);

cbuffer _cbPIP : register(b5) {
  S_cbPIP cbPIP : packoffset(c0);
};

SamplerState samplerPointClampNode : register(s0);
SamplerState samplerLinearClampNode : register(s4);

// The cbuffer holding vColorTint, vHDRParams and fRcpMappedWhitePoint; cbPIP and cbPostChainMerge name them alike.
#define TONEMAP_CONSTANTS cbPIP
#else
struct S_cbPostChainMerge {
  float2 vPixelSize;
  float4 vUVToGridUV;
  float4 vParams0;
  float4 vParams1;
  float4 vParams2;
  float4 vVignetteParams;
  float4 vVignetteParams2;
  float3 vColorTint;
  float4 vHDRParams;
  float fGlareStrength;
  float fNoiseIntensity;
  float fNoiseScale;
  float fTonemapScale;
  float fWhitePoint;
  float fRcpMappedWhitePoint;
  float fRandOffset;
  float fMaxUVDistortion;
  float fFadeValue;
  // Added after the library versions that have names, so these have none. These shaders don't use them.
  int unknown_c11y;
  float2 unknown_c11zw;
  int unknown_c12x;
};

#if POSTCHAINMERGE_VR
// Declared before _cbPostChainMerge because the game's shaders do the same, and DXIL numbers resources in the order
// they are declared. The names come from an older version of this cbuffer. The current one has two more matrices
// near the start, and its member types after them match the old layout one for one, which puts this field at c103.
cbuffer _cbSharedPerViewData : register(b2) {
  float4 vWideNearConversionVR : packoffset(c103);
};
#endif

cbuffer _cbPostChainMerge : register(b5) {
  S_cbPostChainMerge cbPostChainMerge : packoffset(c0);
};

#if POSTCHAINMERGE_VR
Texture2DArray<float4> mapLinearLightTexture : register(t0);
#else
Texture2D<float4> mapLinearLightTexture : register(t0);
#endif
Texture2D<float4> mapGlareTexture : register(t1);
Texture3D<float4> srvColorCorrectionVolume : register(t2);
#if !POSTCHAINMERGE_VR
Texture2D<float4> mapGridTexture : register(t3);
#endif
#if POSTCHAINMERGE_OVERLAY
Texture2D<float4> mapTLC1 : register(t4);
Texture2D<float4> mapTLB0 : register(t5);
#endif
StructuredBuffer<SHDRAdaptationState> srvHDRAdaptationState : register(t6);
#if POSTCHAINMERGE_VR
StructuredBuffer<uint> srvValidGroupIdsVR : register(t7);

RWTexture2DArray<unorm float4> uavOutput1 : register(u0);
#else
RWTexture2D<unorm float4> uavOutput1 : register(u0);
#endif

SamplerState samplerLinearClampNode : register(s4);
#if POSTCHAINMERGE_OVERLAY
SamplerState samplerLinearBorderBlackNode : register(s6);
#endif

#define TONEMAP_CONSTANTS cbPostChainMerge
#endif

// Which pixel a thread works on, where it reads the scene, and how much vignette and vertical fade it gets.
struct PixelSetup {
  float2 uv;
  // The dither's noise source: the uv, or the pixel position in MergePIP.
  float2 dither_seed;
#if !POSTCHAINMERGE_PIP
  float2 pixel;
  float2 scene_uv;
  float vignette;
  float vertical_fade;
#if POSTCHAINMERGE_VR
  uint layer;
  int3 output_coord;
#else
  int2 output_coord;
#endif
#endif
};

#if POSTCHAINMERGE_VR
PixelSetup SetupVRPixel(uint3 group_id, uint3 group_thread_id) {
  uint group = srvValidGroupIdsVR[group_id.x];
  uint group_flags = group >> 20;
  uint layer = group_flags & 1023;
  uint pixel_x = ((group << 3) & 8184) + group_thread_id.x;
  uint pixel_y = ((group >> 7) & 8184) + group_thread_id.y;

  PixelSetup setup;
  setup.pixel = float2(int(pixel_x), int(pixel_y));
  setup.uv = (setup.pixel + 0.5f) * cbPostChainMerge.vPixelSize;
  setup.dither_seed = setup.uv;
  setup.scene_uv = setup.uv;

  bool skip_wide_near_conversion = ((group_flags & 2) == 0);
  float view_v = select(skip_wide_near_conversion, setup.uv.y, ((setup.uv.y - 0.5f) * vWideNearConversionVR.y) + 0.5f);
  float view_ndc_x = mad(select(skip_wide_near_conversion, setup.uv.x, ((setup.uv.x - 0.5f) * vWideNearConversionVR.x) + 0.5f), 2.f, -1.f);
  float view_ndc_y = mad(view_v, 2.f, -1.f);

  float vignette_start = cbPostChainMerge.vVignetteParams2.x;
  float vignette_end = cbPostChainMerge.vVignetteParams2.y;
  float radius = saturate((sqrt((view_ndc_y * view_ndc_y) + (view_ndc_x * view_ndc_x)) - vignette_start)
                          / (vignette_end - vignette_start));
  setup.vignette = ((radius * radius) * cbPostChainMerge.vVignetteParams2.z) * (3.f - (radius * 2.f));
  float vertical_fade = 1.f - saturate(view_v * cbPostChainMerge.vParams2.w);
  setup.vertical_fade = vertical_fade * vertical_fade;
  setup.layer = layer;
  setup.output_coord = int3(pixel_x, pixel_y, layer);
  return setup;
}
#elif !POSTCHAINMERGE_PIP
// The grid texture comes from PostChainMergeCalculateGrid_CS. Its xy is the lens distortion (a barrel curve plus a
// sine wave), divided by fMaxUVDistortion to fit the texture. Its z is the same vignette and its w the same vertical
// fade that the VR version computes here.
PixelSetup SetupPixel(uint3 dispatch_thread_id) {
  PixelSetup setup;
  setup.pixel = float2(int2(dispatch_thread_id.xy));
  setup.uv = (setup.pixel + 0.5f) * cbPostChainMerge.vPixelSize;
  setup.dither_seed = setup.uv;

  float2 grid_uv = (setup.uv * cbPostChainMerge.vUVToGridUV.xy) + cbPostChainMerge.vUVToGridUV.zw;
  float4 grid = mapGridTexture.SampleLevel(samplerLinearClampNode, grid_uv, 0.f);
  setup.scene_uv = (cbPostChainMerge.fMaxUVDistortion * grid.xy) + setup.uv;
  setup.vignette = grid.z;
  setup.vertical_fade = grid.w;
  setup.output_coord = int2(dispatch_thread_id.xy);
  return setup;
}
#endif

// The scene's linear light, before bloom, tint and exposure.
float3 SampleScene(PixelSetup setup) {
#if POSTCHAINMERGE_PIP
  return mapTPC0.SampleLevel(samplerPointClampNode, setup.uv, 0.f).rgb;
#elif POSTCHAINMERGE_VR
  return mapLinearLightTexture.SampleLevel(samplerLinearClampNode, float3(setup.scene_uv, float(setup.layer)), 0.f).rgb;
#else
  return mapLinearLightTexture.SampleLevel(samplerLinearClampNode, setup.scene_uv, 0.f).rgb;
#endif
}

#if !POSTCHAINMERGE_PIP
// The game's bloom: the glare texture, scaled by fGlareStrength and Bloom Strength, added to the scene.
float3 ApplyBloom(PixelSetup setup, float3 scene) {
  float strength = cbPostChainMerge.fGlareStrength * FX_BLOOM_STRENGTH;
  [branch]
  if (FX_BLOOM_TYPE != 0.f) {
    // Each pixel gives up its BLOOM_SCATTER share, and the glare returns it BLOOM_GLOW_GAIN times over with the level's
    // lens-flare ghosts and tinted streaks, read as a B-spline so the glow has no creases.
    float threshold = srvHDRAdaptationState[0].m_fAdaptedBrightPassThreshold;
    scene *= 1.f - (strength * BLOOM_SCATTER * ComputeBloomEdgeFade(setup.scene_uv) * ComputeEnhancedBrightPassShare(scene, threshold));
    return (strength * SampleBSpline(mapGlareTexture, samplerLinearClampNode, setup.scene_uv)) + scene;
  }
  return (strength * mapGlareTexture.SampleLevel(samplerLinearClampNode, setup.scene_uv, 0.f).rgb) + scene;
}
#endif

// The game's color tint and adapted exposure.
float3 ApplyExposure(float3 color) {
  return (color * TONEMAP_CONSTANTS.vColorTint) * srvHDRAdaptationState[0].m_fAdaptedExposure;
}

#if POSTCHAINMERGE_HDR
// The HDR shaders' fixed SDR curve, x(Ax + B) / (x(Cx + D) + E) with x = 0.72 * input^(1/1.3). After the LUT,
// InverseTonemapByLuminance restores what the LUT cut off.
float3 ApplyHDRPathSDRTonemap(float3 exposed) {
  // 0.72 is folded into A and C, as in the game's shader.
  const float A = 15.8f, B = 2.12f, C = 1.2f, D = 5.92f, E = 1.9f, SCALE = 0.72f;

  float3 powered = pow(abs(exposed), 1.f / 1.3f);
  float3 x = powered * SCALE;
  return max(((((SCALE * A) * powered) + B) * x) / (((((SCALE * C) * powered) + D) * x) + E), 0.f);
}
#endif

#if POSTCHAINMERGE_TONEMAP == 2
// Hable's curve, with its 2x exposure boost folded into A and B.
static const float HABLE_A = 0.6f;
static const float HABLE_B = 1.f;
static const float HABLE_C = 0.1f;
static const float HABLE_D = 0.2f;
static const float HABLE_E = 0.02f;
static const float HABLE_F = 0.3f;
#endif

// The POSTCHAINMERGE_TONEMAP curve, before fRcpMappedWhitePoint.
float3 ApplySDRCurve(float3 exposed) {
#if POSTCHAINMERGE_TONEMAP == 0
  return exposed;
#elif POSTCHAINMERGE_TONEMAP == 1
  return exposed / (exposed + 1.f);
#else
  return (((((HABLE_A * exposed) + (HABLE_C * HABLE_B)) * exposed) + (HABLE_D * HABLE_E))
          / ((((HABLE_A * exposed) + HABLE_B) * exposed) + (HABLE_D * HABLE_F)))
         - (HABLE_E / HABLE_F);
#endif
}

float3 ApplySDRTonemap(float3 exposed) {
  // fRcpMappedWhitePoint maps fWhitePoint to 1.
  return saturate(ApplySDRCurve(exposed) * TONEMAP_CONSTANTS.fRcpMappedWhitePoint);
}

// ApplySDRTonemap past SDR white: the SDR curve up to 0.18, then the weighted harmonic mean of the curve and its
// tangent at 0.18, which keeps the curve's shoulder and maps white_clip (exposed) to peak (SDR white = 1). Inputs past
// white_clip keep rising a little above peak. The linear curve has no shoulder, so it rolls off toward peak instead.
float3 ApplySDRTonemapExtended(float3 exposed, float peak, float white_clip = 100.f) {
  const float PIVOT = 0.18f;
  float rcp_white = TONEMAP_CONSTANTS.fRcpMappedWhitePoint;
#if POSTCHAINMERGE_TONEMAP == 0
  return renodx::tonemap::CInfinityRollOff(exposed * rcp_white, peak, PIVOT);
#else
  // In the curve's units: fRcpMappedWhitePoint scales everything alike, so it is applied once at the end.
  float pivot_value = ApplySDRCurve(PIVOT).x;
#if POSTCHAINMERGE_TONEMAP == 1
  float pivot_slope = 1.f / ((PIVOT + 1.f) * (PIVOT + 1.f));
#else
  // The quotient rule; the subtracted constant has no slope.
  float numerator = (((HABLE_A * PIVOT) + (HABLE_C * HABLE_B)) * PIVOT) + (HABLE_D * HABLE_E);
  float denominator = (((HABLE_A * PIVOT) + HABLE_B) * PIVOT) + (HABLE_D * HABLE_F);
  float numerator_slope = (2.f * HABLE_A * PIVOT) + (HABLE_C * HABLE_B);
  float denominator_slope = (2.f * HABLE_A * PIVOT) + HABLE_B;
  float pivot_slope = ((numerator_slope * denominator) - (numerator * denominator_slope)) / (denominator * denominator);
#endif

  // Weights that sum to 1 and put white_clip at peak. Clamping peak between the two curves keeps them at 0 or above,
  // so there is no pole.
  float clip_sdr = ApplySDRCurve(white_clip).x;
  float clip_line = pivot_value + (pivot_slope * (white_clip - PIVOT));
  float clip_peak = clamp(peak / rcp_white, clip_sdr, clip_line);
  float weight_scale = 1.f / (clip_peak * (clip_line - clip_sdr));
  float sdr_weight = clip_sdr * (clip_line - clip_peak) * weight_scale;
  float line_weight = clip_line * (clip_peak - clip_sdr) * weight_scale;

  float3 sdr = ApplySDRCurve(exposed);
  float3 tangent_line = pivot_value + (pivot_slope * (exposed - PIVOT));
  // The harmonic mean, with one division.
  float3 blended = (sdr * tangent_line) / ((sdr_weight * tangent_line) + (line_weight * sdr));
  return select(exposed > PIVOT, blended, sdr) * rcp_white;
#endif
}

// The vertical fade adds vParams2.rgb from the top of the screen, gone by 1 / vParams2.w. MergePIP has none of these.
float3 ComposeVignetteNoiseAndVerticalFade(PixelSetup setup, float3 tonemapped) {
#if POSTCHAINMERGE_PIP
  return tonemapped;
#else
  // Film grain: darkens by up to fNoiseIntensity, in cells 1 / fNoiseScale pixels wide, reseeded by fRandOffset.
  float2 noise_cell = cbPostChainMerge.fRandOffset + floor(cbPostChainMerge.fNoiseScale * setup.pixel);
  float noise = saturate(1.f - (cbPostChainMerge.fNoiseIntensity * frac(sin(noise_cell.x + (noise_cell.y * 0.0129898f)) * 43758.5453f)));

  float3 vignette_scale = (((cbPostChainMerge.vVignetteParams.rgb - 0.5f) * setup.vignette) + 0.5f) * 2.f;
  float3 vertical_fade_color = cbPostChainMerge.vParams2.rgb;
#if POSTCHAINMERGE_OVERLAY
  float3 overlay_tint = cbPostChainMerge.vParams0.rgb;
  float displacement_scale = cbPostChainMerge.vParams0.w;
  float tint_mask_scale = cbPostChainMerge.vParams1.x;
  float displacement_bias = cbPostChainMerge.vParams1.y;
  float blend_scale = cbPostChainMerge.vParams1.z;

  float4 displacement = mapTLC1.SampleLevel(samplerLinearClampNode, setup.scene_uv, 0.f);
  float2 overlay_uv = ((mad(displacement_bias + displacement.xy, 2.f, -1.f) * displacement.w) * displacement_scale) + setup.scene_uv;
  float4 overlay = mapTLB0.SampleLevel(samplerLinearBorderBlackNode, overlay_uv, 0.f);
  float overlay_blend = saturate(blend_scale * displacement.w);
  float tint_mask = saturate(tint_mask_scale * displacement.w);

  return (((vignette_scale * noise) * lerp(tonemapped, overlay.rgb, overlay_blend)) * (((overlay_tint - 1.f) * tint_mask) + 1.f))
         + (vertical_fade_color * setup.vertical_fade);
#else
  return (vertical_fade_color * setup.vertical_fade) + ((vignette_scale * tonemapped) * noise);
#endif
#endif
}

float3 SampleColorGradingLUT(float3 color) {
  // Enhanced: sRGB input, which the builders match, spaces the texels evenly in sRGB; tetrahedral sampling keeps grays
  // on the LUT's grays. SampleTetrahedral clamps to 0 to 1.
  [branch]
  if (PROCESSING_LUT_SAMPLING != 0.f) {
    return renodx::lut::SampleTetrahedral(srvColorCorrectionVolume, renodx::color::srgb::Encode(color), 16u);
  }

#if POSTCHAINMERGE_LUT_INPUT_GAMMA2
  float3 lut_coord = sqrt(saturate(color));
#else
  float3 lut_coord = saturate(color);
#endif
  // The offsets center 0 and 1 on the edge texels.
  return srvColorCorrectionVolume.SampleLevel(samplerLinearClampNode, (lut_coord * 0.9375f) + 0.03125f, 0.f).rgb;
}

// The game's SDR output: sRGB-encoded, with up to half an 8-bit step of dither either way at full strength. Alpha,
// which only MergePIP writes, is the luminance before dithering.
float4 DitherSDROutput(PixelSetup setup, float3 encoded) {
  float luminance = dot(encoded, GAME_BT709_LUMINANCE);
  [branch]
  if (FX_DITHER_STRENGTH != 0.f) {
    float dither = (renodx::random::Generate(setup.dither_seed) * (1.f / 255.f)) - (0.5f / 255.f);
    encoded += dither * FX_DITHER_STRENGTH;
  }
  return float4(encoded, luminance);
}

// The game's SDR path from the tonemap curve on.
float4 ApplySDRPostChain(PixelSetup setup, float3 exposed) {
  float3 composed = ComposeVignetteNoiseAndVerticalFade(setup, ApplySDRTonemap(exposed));
  return DitherSDROutput(setup, SampleColorGradingLUT(composed));
}

#if POSTCHAINMERGE_HDR
// Restores what the LUT cut off by scaling by the input's luminance, fading out below 1. The 3 undoes the 1/3.
float3 InverseTonemapByLuminance(float3 graded, float3 lut_input) {
  float luminance = dot(lut_input, GAME_BT709_LUMINANCE);
  float blend = saturate(luminance);
  return ((((graded * luminance) - graded) * blend) + graded) * 3.f;
}

// Rolls values above (peak - shoulder) off toward the peak. Does nothing when the peak is 0.
float3 CompressHighlights(float3 color) {
  float peak = TONEMAP_CONSTANTS.vHDRParams.y;
  float shoulder = TONEMAP_CONSTANTS.vHDRParams.z;
  if (peak > 0.f) {
    float knee = peak - shoulder;
    float inverse_shoulder = 1.f / shoulder;
    float3 over = max(color - knee, 0.f);
    return ((min(peak, (over / ((over * inverse_shoulder) + 1.f)) + knee) - color) * float3(color >= knee)) + color;
  }
  return color;
}

// Up to one 8-bit step of noise either way on the PQ signal; green and blue share a random value.
float3 DitherPQ(float3 pq, float2 seed, float strength) {
  [branch]
  if (strength == 0.f) return pq;

  // The game's value, just above 0.21; any other gives different noise.
  float shared_noise = renodx::random::Generate(seed + 0.21000001f);
  float3 noise = float3(
      renodx::random::Generate(seed + 0.11f) + renodx::random::Generate(seed + 0.07f),
      shared_noise + renodx::random::Generate(seed + 0.17f),
      renodx::random::Generate(seed + 0.25f) + shared_noise);
  return max((saturate(1.f - pq) * ((noise * (1.f / 255.f)) - (1.f / 255.f)) * strength) + pq, 0.f);
}

// The game's HDR path from the tonemap curve on. Its output is linear, with 1.0 at 80 nits; alpha, which only MergePIP
// writes, is the luminance before highlight compression.
float4 ApplyHDRPostChain(PixelSetup setup, float3 exposed) {
  float3 composed = ComposeVignetteNoiseAndVerticalFade(setup, ApplyHDRPathSDRTonemap(exposed));

  // Divided by 3 so that values up to 3 fit in the LUT.
  float3 lut_input = composed * (1.f / 3.f);
  float3 graded = SampleColorGradingLUT(lut_input);
#if POSTCHAINMERGE_LUT_INPUT_GAMMA2
  // The LUT's black level is the largest channel of its first entry.
  float4 lut_black = srvColorCorrectionVolume.SampleLevel(samplerLinearClampNode, 0.f, 0.f);
  graded = max(graded - max(lut_black.x, max(lut_black.y, lut_black.z)), 0.f);
#endif
  // A polynomial fit of the sRGB curve, which turns the LUT's output back into linear light.
  float3 graded_linear = ((((graded * 0.305306011f) + 0.682171111f) * graded) + 0.012522878f) * graded;
  float3 hdr_color = InverseTonemapByLuminance(graded_linear, lut_input);
  float3 compressed = CompressHighlights(hdr_color);

  // PQ covers 0 to 10000 nits, and 1.0 here is 80 nits, so 0.008 = 80 / 10000.
  float3 pq = renodx::color::pq::Encode(abs(compressed * 0.008f));
  float3 dithered = DitherPQ(pq, setup.dither_seed, FX_DITHER_STRENGTH);
  return float4(renodx::color::pq::Decode(dithered) / 0.008f, dot(hdr_color, GAME_BT709_LUMINANCE));
}
#endif

// Carries the SDR grade to HDR per channel, in the primaries the tone map ran in: each channel moves off the graded
// value by HDR's difference from SDR times the grade's gain from its black, (graded - black) / SDR. Fades, dimmed or
// brightened highlights and the lift all carry over. A channel's gain stops at the pixel's (its largest graded
// channel over its largest SDR channel), so what the grade moved into a channel from the others isn't multiplied by
// that channel's own HDR / SDR ratio. A 0 / 0 gain counts as 0.
float3 UpgradeToneMapPerChannel(float3 hdr, float3 sdr, float3 graded, float3 black) {
  float pixel_gain = renodx::math::Max(graded - black) / renodx::math::Max(sdr);
  float3 gain = min(max((graded - black) / sdr, 0.f), pixel_gain);
  return graded + ((hdr - sdr) * gain);
}

// Takes a grade's lift off per channel in log2(x + toe), toe being the lift's shared part, so saturation rises as it
// clears and no channel goes below its source; below toe it acts as a subtraction. The lift's tint goes back on as its
// log2 chroma, a multiply that can't leave the gamut. The weight halves half_weight_stops below the lift's level.
float3 CompensateGradingZeroInputOffset(
    float3 graded, float3 source, float3 grading_zero_output, float half_weight_stops) {
  float release = sqrt(dot(source, source) / dot(grading_zero_output, grading_zero_output)) * exp2(half_weight_stops);
  // Approximates exp2(-release), exact at 0, 1 and 2.
  float weight = 1.f / (1.f + (0.5f * release * (1.f + release)));
  float toe = renodx::math::Min(grading_zero_output);
  float3 removed = ((graded + toe) * pow(saturate((source + toe) / (graded + toe)), weight)) - toe;
  // pow(tint, weight), with the tint's log2 chroma taken from the lift's log2 directly.
  float3 lift_log2 = log2(grading_zero_output);
  return removed * exp2(weight * (lift_log2 - dot(lift_log2, 1.f / 3.f)));
}

// LUT(0) is the lift. LUT Scaling blends the grade toward CompensateGradingZeroInputOffset in log2, per channel, so
// each step moves the shadows by the same share of a stop. Black ends 12 stops under the lift rather than at 0, which
// would make the last step the largest. Returns LUT(0) moved alike, which the upgrade measures gains from.
float3 ApplyLUTScaling(inout float3 sdr_graded, float3 sdr_composed) {
  float3 lut_black = renodx::color::srgb::DecodeSafe(SampleColorGradingLUT(0.f));
  // CompensateGradingZeroInputOffset needs every channel lifted.
  [branch]
  if (COLOR_GRADE_LUT_SCALING > 0.f && renodx::math::Min(lut_black) > 0.f) {
    float3 compensated =
        CompensateGradingZeroInputOffset(sdr_graded, sdr_composed, lut_black, COLOR_GRADE_LUT_SCALING_FALLOFF)
        + (lut_black * exp2(-12.f));
    sdr_graded = exp2(lerp(log2(max(sdr_graded, 1e-30f)), log2(compensated), COLOR_GRADE_LUT_SCALING));
    lut_black *= exp2(-12.f * COLOR_GRADE_LUT_SCALING);
  }
  return lut_black;
}

// Every tone mapper but Vanilla, built from the game's SDR chain; HDR and SDR output run the same chain, SDR with its
// peak at SDR white. SDR (3) is the game's chain as is. Enhanced tone maps, carries the grade over and emulates the SDR
// EOTF in the custom primaries. HDR_Resolve shows GAME_HDR_BRIGHTNESS_SCALE at UI brightness, so HDR output is scaled
// for its white to show at game brightness.
float4 ApplyRenoDXPostChain(PixelSetup setup, float3 exposed) {
  float3 sdr_composed = ComposeVignetteNoiseAndVerticalFade(setup, ApplySDRTonemap(exposed));
  float3 sdr_graded = renodx::color::srgb::DecodeSafe(SampleColorGradingLUT(sdr_composed));

  float3x3 to_working = renodx::color::IDENTITY_MAT;
  float3x3 from_working = renodx::color::IDENTITY_MAT;
  if (RENODX_TONE_MAP_TYPE == 2.f) {
    to_working = BT709_TO_CUSTOM_PRIMARIES_MAT;
    from_working = CUSTOM_PRIMARIES_TO_BT709_MAT;
  }

  float3 linear_color = sdr_graded;
  [branch]
  if (RENODX_TONE_MAP_TYPE != 3.f) {
    // The tone sliders, anchored at mid gray.
    float3 tone_graded = ApplyAnchoredTonalGrading(
        mul(to_working, exposed), 0.18f, 0.18f,
        RENODX_TONE_MAP_CONTRAST, 0.1f * pow(RENODX_TONE_MAP_FLARE, 10.f),
        RENODX_TONE_MAP_CONTRAST_HIGHLIGHTS, RENODX_TONE_MAP_CONTRAST_SHADOWS,
        RENODX_TONE_MAP_HIGHLIGHTS, RENODX_TONE_MAP_SHADOWS);
#if POSTCHAINMERGE_HDR
    // The peak with SDR white at 1, inverted for HDR_Resolve's SDR EOTF emulation.
    float peak = RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS;
    if (RENODX_SDR_EOTF_EMULATION != 0.f) {
      peak = renodx::color::correct::Gamma(peak, true);
    }
#else
    // SDR white, which the emulation leaves in place.
    float peak = 1.f;
#endif
    float3 composed = ComposeVignetteNoiseAndVerticalFade(
        setup, mul(from_working, ApplySDRTonemapExtended(tone_graded, peak)));

    // The LUT is sampled at the game's SDR input, and the grade carried over.
    float3 lut_black = ApplyLUTScaling(sdr_graded, sdr_composed);
    float3 upgraded = UpgradeToneMapPerChannel(
        mul(to_working, composed), mul(to_working, sdr_composed), mul(to_working, sdr_graded),
        mul(to_working, lut_black));

    // LUT Strength blends the finished grade toward the ungraded color.
    linear_color = lerp(composed, mul(from_working, upgraded), COLOR_GRADE_LUT_STRENGTH);

    // Highlights are found in the scene before tone mapping, where mid gray is 0.18.
    linear_color = renodx::color::bt709::from::BT2020(ApplyAnchoredSaturationGrading(
        renodx::color::bt2020::from::BT709(linear_color), renodx::color::bt2020::from::BT709(exposed),
        0.18f, RENODX_TONE_MAP_SATURATION, RENODX_TONE_MAP_HIGHLIGHT_SATURATION, RENODX_TONE_MAP_DECHROMA));
  }

#if POSTCHAINMERGE_HDR
  // HDR_Resolve applies SDR EOTF emulation, so the game brightness scale goes between emulating and undoing it. The
  // inverse below stays in BT.709 to cancel HDR_Resolve's emulation.
  if (RENODX_SDR_EOTF_EMULATION != 0.f) {
    linear_color = mul(from_working, renodx::color::correct::GammaSafe(mul(to_working, linear_color)));
  }
  linear_color *= RENODX_DIFFUSE_WHITE_NITS / RENODX_GRAPHICS_WHITE_NITS;
  if (RENODX_SDR_EOTF_EMULATION != 0.f) {
    linear_color = renodx::color::correct::GammaSafe(linear_color, true);
  }

  // Per channel, as HDR_Resolve emulates the SDR EOTF; the extended curve and the LUT can both pass the peak.
  float3 color = min(linear_color * GAME_HDR_BRIGHTNESS_SCALE, ComputeRenoDXOutputPeak());
  return float4(color, dot(color, GAME_BT709_LUMINANCE));
#else
  // On a 2.2 display, sRGB encoding already produces BT.709 SDR EOTF emulation; Enhanced emulates it in the custom
  // primaries and encodes with 2.2 so HDR_ResolvePC_GammaAdjust_PS passes it straight through. With emulation off,
  // sRGB encoding lets HDR_ResolvePC_GammaAdjust_PS re-encode for 2.2 to show the sRGB curve.
  float3 encoded;
  if (RENODX_SDR_EOTF_EMULATION != 0.f && RENODX_TONE_MAP_TYPE == 2.f) {
    linear_color = mul(from_working, renodx::color::correct::GammaSafe(mul(to_working, linear_color)));
    encoded = renodx::color::gamma::Encode(saturate(linear_color), 2.2f);
  } else {
    encoded = renodx::color::srgb::Encode(saturate(linear_color));
  }
  return DitherSDROutput(setup, encoded);
#endif
}

#if POSTCHAINMERGE_PIP
float4 main(
    noperspective float4 SV_Position: SV_Position,
    linear float4 COLOR: COLOR,
    linear float2 TEXCOORD: TEXCOORD) : SV_Target {
  PixelSetup setup;
  setup.uv = TEXCOORD;
  setup.dither_seed = SV_Position.xy;
#else
[numthreads(8, 8, 1)]
void main(
    uint3 SV_DispatchThreadID: SV_DispatchThreadID,
    uint3 SV_GroupID: SV_GroupID,
    uint3 SV_GroupThreadID: SV_GroupThreadID,
    uint SV_GroupIndex: SV_GroupIndex) {
#if POSTCHAINMERGE_VR
  PixelSetup setup = SetupVRPixel(SV_GroupID, SV_GroupThreadID);
#else
  PixelSetup setup = SetupPixel(SV_DispatchThreadID);
#endif
#endif

  float3 scene = SampleScene(setup);
#if POSTCHAINMERGE_PIP
  // MergePIP has no bloom.
  float3 bloomed_scene = scene;
#else
  float3 bloomed_scene = ApplyBloom(setup, scene);
#endif
  float3 exposed = ApplyExposure(bloomed_scene);

  float4 output;
  [branch]
  if (RENODX_TONE_MAP_TYPE != 0.f) {
    output = ApplyRenoDXPostChain(setup, exposed);
  } else {
#if POSTCHAINMERGE_HDR
    output = ApplyHDRPostChain(setup, exposed);
#else
    output = ApplySDRPostChain(setup, exposed);
#endif
  }

#if POSTCHAINMERGE_PIP
  return output;
#else
  // fFadeValue fades the whole image to black.
  uavOutput1[setup.output_coord] = float4(output.rgb * cbPostChainMerge.fFadeValue, 0.f);
#endif
}

#endif  // HITMANWOA_POSTCHAINMERGE_HLSLI

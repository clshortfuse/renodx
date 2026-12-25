#ifndef SRC_GAMES_GEARSOFWARREDUX_COMMON_HLSL_
#define SRC_GAMES_GEARSOFWARREDUX_COMMON_HLSL_

#include "./shared.h"

float GearsPsychoFXCSafeAbs(float v) { uint b = asuint(v); b ^= (b >> 31u) << 31u; return asfloat(b); }
float2 GearsPsychoFXCSafeAbs(float2 v) { uint2 b = asuint(v); b ^= (b >> 31u) << 31u; return asfloat(b); }
float3 GearsPsychoFXCSafeAbs(float3 v) { uint3 b = asuint(v); b ^= (b >> 31u) << 31u; return asfloat(b); }
float4 GearsPsychoFXCSafeAbs(float4 v) { uint4 b = asuint(v); b ^= (b >> 31u) << 31u; return asfloat(b); }
int GearsPsychoFXCSafeAbs(int v) { int s = v >> 31; return (v ^ s) - s; }
int2 GearsPsychoFXCSafeAbs(int2 v) { int2 s = v >> 31; return (v ^ s) - s; }
int3 GearsPsychoFXCSafeAbs(int3 v) { int3 s = v >> 31; return (v ^ s) - s; }
int4 GearsPsychoFXCSafeAbs(int4 v) { int4 s = v >> 31; return (v ^ s) - s; }
uint GearsPsychoFXCSafeAbs(uint v) { return v; }
uint2 GearsPsychoFXCSafeAbs(uint2 v) { return v; }
uint3 GearsPsychoFXCSafeAbs(uint3 v) { return v; }
uint4 GearsPsychoFXCSafeAbs(uint4 v) { return v; }

#define abs GearsPsychoFXCSafeAbs
#include "../../shaders/tonemap/psychov/test35.hlsl"
#undef abs
#include "./prismTM.hlsl"

// UE3 hard-clip pipeline (no analytic tonemapper): V(x) = x at midgray,
// so anchor_in = 0.18, anchor_out = 0.18, baseline_cone = 1.0.
static const float GEARS_VANILLA_ANCHOR_IN = 0.18f;
static const float GEARS_VANILLA_ANCHOR_OUT = 0.18f;
static const float GEARS_VANILLA_BASELINE_CONE = 1.0f;

// The game applies its grade and gamma before this call. Both SDR clamps are
// bypassed for HDR, so decoding here retains the real scene's highlight range.
float3 GearsToneMap(float3 linear_color) {
  // One shared grade, as in CODWW2. The mappers receive the same signal;
  // Psycho's cone response remains independent of the grading sliders.
  float3 mapped = renodx::color::grade::UserColorGrading(
      max(linear_color, 0.f), RENODX_TONE_MAP_EXPOSURE, RENODX_TONE_MAP_HIGHLIGHTS,
      RENODX_TONE_MAP_SHADOWS, RENODX_TONE_MAP_CONTRAST,
      RENODX_TONE_MAP_SATURATION, 0.f, 0.f);
  [branch]
  if (RENODX_TONE_MAP_TYPE == GEARS_TONE_MAP_VANILLA) return mapped;
  float peak = max(RENODX_PEAK_WHITE_NITS / max(RENODX_DIFFUSE_WHITE_NITS, 1.f), 1.f);
  [branch]
  if (RENODX_TONE_MAP_TYPE == GEARS_TONE_MAP_PSYCHOV35) {
    float3 psycho_input = max(mapped, 0.f);
    float purity = (shader_injection.psychov_purity > 0.f) ? shader_injection.psychov_purity : 1.f;
    mapped = renodx::tonemap::psychov::psychotm_test35(
        psycho_input, peak, 1.f, 1.f, 1.f, 1.f, purity,
        1.f, 100.f, 1.f, 1.f, 0,
        GEARS_VANILLA_BASELINE_CONE * max(shader_injection.psychov_cone_response, 0.01f),
        GEARS_VANILLA_ANCHOR_IN.xxx, GEARS_VANILLA_ANCHOR_OUT.xxx,
        shader_injection.psychov_gamut_compression, 1, 1.f,
        shader_injection.psychov_compression,
        renodx::tonemap::psychov::PSYCHO35_SOURCE_BOUNDARY_BT709,
        false, false, 3, 2.f);
    if (!all(isfinite(mapped))) {
      mapped = psycho_input / (1.f + max(psycho_input.r, max(psycho_input.g, psycho_input.b)) / peak);
    }
  } else if (RENODX_TONE_MAP_TYPE == GEARS_TONE_MAP_PRISM) {
    mapped = max(prism(max(mapped, 0.f), peak), 0.f);
  } else {
    renodx::draw::Config config = renodx::draw::BuildConfig();
    config.tone_map_type = GEARS_TONE_MAP_RENODRT;
    config.tone_map_exposure = 1.f;
    config.tone_map_highlights = 1.f;
    config.tone_map_shadows = 1.f;
    config.tone_map_contrast = 1.f;
    config.tone_map_saturation = 1.f;
    config.tone_map_highlight_saturation = 1.f;
    config.tone_map_blowout = 0.f;
    // Compress AP1 channels independently so bright colored lights approach
    // white like Prism/Psycho, rather than retaining constant RGB saturation.
    // Bound in that working space before converting back to BT.709; the common
    // RGB bound below then contains any gamut-conversion overshoot.
    config.tone_map_per_channel = 1.f;
    config.tone_map_working_color_space = renodx::color::convert::COLOR_SPACE_AP1;
    config.tone_map_hue_correction = 0.f;
    config.tone_map_clamp_peak = renodx::color::convert::COLOR_SPACE_AP1;
    mapped = renodx::draw::ToneMapPass(max(mapped, 0.f), config);
  }
  [branch]
  if (RENODX_TONE_MAP_BLOWOUT != 0.f || RENODX_TONE_MAP_HIGHLIGHT_SATURATION != 1.f) {
    // All HDR mappers use the same chroma controls after mapping.
    mapped = renodx::color::grade::config::ApplyUserColorGrading(
        mapped, renodx::color::grade::config::Create(
            1.f, 1.f, 1.f, 1.f, 0.f, 1.f, RENODX_TONE_MAP_BLOWOUT,
            0.f, 0.f, renodx::color::grade::config::hue_correction_type::INPUT,
            1.f - RENODX_TONE_MAP_HIGHLIGHT_SATURATION));
  }
  // Prism's outset and chroma adjustments can overshoot. Use one RGB scale
  // for every mapper, instead of RenoDRT's former independent channel clips.
  mapped *= min(1.f, peak / max(max(mapped.r, max(mapped.g, mapped.b)), 1e-6f));
  return mapped;
}

#endif  // SRC_GAMES_GEARSOFWARREDUX_COMMON_HLSL_

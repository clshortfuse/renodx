#ifndef RENODX_CODMW2_DISPLAY_MAPPING_HLSLI_
#define RENODX_CODMW2_DISPLAY_MAPPING_HLSLI_

#include "./shared.h"
#include "../../shaders/tonemap/psychov/test35.hlsl"

float reinhardPiecewiseSmooth(float x, float peak, float anchor) {
  x = max(x, 0.f);
  if (x <= anchor) return x;
  float range = max(peak - anchor, 1e-6f);
  float t = (x - anchor) / range;
  float s = exp(-0.01f / max(t * t, 1e-12f));
  return min(anchor + range * (t / (1.f + t * s)), peak);
}

float3 reinhardPiecewiseSmooth(float3 color, float peak, float anchor) {
  return float3(reinhardPiecewiseSmooth(color.r, peak, anchor),
                reinhardPiecewiseSmooth(color.g, peak, anchor),
                reinhardPiecewiseSmooth(color.b, peak, anchor));
}

#include "./prismTM.hlsl"

// Shared by the five inherited output templates; no MW2 CRC is activated here.
float3 ApplyMW2CustomTonemap(float3 color) {
  renodx::draw::Config config = renodx::draw::BuildConfig();
  config.tone_map_type = renodx::draw::TONE_MAP_TYPE_VANILLA;
  config.gamma_correction = renodx::draw::GAMMA_CORRECTION_NONE;
  color = renodx::draw::ToneMapPass(max(color, 0.f), config);
  float peak = max(RENODX_PEAK_WHITE_NITS / max(RENODX_DIFFUSE_WHITE_NITS, 1.f), 1.f);
  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PSYCHOV35) {
    color = renodx::tonemap::psychov::psychotm_test35(
        max(color, 0.f), peak, 1.f, 1.f, 1.f, 1.f, RENODX_PSYCHOV35_PURITY,
        1.f, 100.f, 1.f, 1.f, 0, max(RENODX_PSYCHOV24_CONE_RESPONSE, 1e-4f),
        0.18f.xxx, 0.18f.xxx, RENODX_PSYCHOV24_GAMUT_COMPRESSION,
        (int)RENODX_PSYCHOV24_GAMUT_MODE, 1.f, RENODX_PSYCHOV24_COMPRESSION,
        renodx::tonemap::psychov::PSYCHO35_SOURCE_BOUNDARY_BT709,
        false, false, 3, 2.f);
  } else {
    color = max(prism(max(color, 0.f), peak), 0.f);
    // The outset can exceed peak. Keep its RGB ratios while containing it.
    color *= min(1.f, peak / max(max(color.r, max(color.g, color.b)), 1e-6f));
  }
  // RenderIntermediatePass owns post-tonemap display gamma and transport encoding.
  return color;
}

#endif

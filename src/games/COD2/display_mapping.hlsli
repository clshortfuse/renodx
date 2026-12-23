#ifndef RENODX_COD4_DISPLAY_MAPPING_HLSLI_
#define RENODX_COD4_DISPLAY_MAPPING_HLSLI_

#include "../../shaders/tonemap/psychov/test35.hlsl"
#include "./shared.h"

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

// Shared by the plain color remap and the DOF + color-remap variant.
float3 ApplyDisplayMapping(float3 sampledColor, float3 originalColor) {
  if (RENODX_PEAK_WHITE_NITS <= 0.f || RENODX_DIFFUSE_WHITE_NITS <= 0.f) return originalColor;
  // The thermal camera is authored in SDR, including its feedback history.
  if (RENODX_COD4_SDR_CAMERA > 0.5f) return saturate(originalColor);
  bool vanilla = RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA;
  renodx::draw::Config config = renodx::draw::BuildConfig();
  float3 color = vanilla ? saturate(originalColor)
                         : lerp(sampledColor, originalColor, saturate(RENODX_COLOR_GRADE_STRENGTH));
  // Retain the WaW-compatible encoded scene/UI blend domain. Decode before
  // every mapper and encode afterward; the display proxy decodes it once.
  color = renodx::draw::DecodeColor(max(color, 0.f), RENODX_COD4_SCENE_ENCODING);

  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PSYCHO
      || RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PRISM) {
    // Shared user grading only; the selected custom mapper owns the shoulder.
    config.tone_map_type = renodx::draw::TONE_MAP_TYPE_VANILLA;
    // PsychoV must receive linear grading output, never gamma-shaped input.
    config.gamma_correction = renodx::draw::GAMMA_CORRECTION_NONE;
    color = renodx::draw::ToneMapPass(color, config);
    float peak = max(RENODX_PEAK_WHITE_NITS / max(RENODX_DIFFUSE_WHITE_NITS, 1.f), 1.f);
    if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PSYCHO) {
      color = renodx::tonemap::psychov::psychotm_test35(
          max(color, 0.f), peak, 1.f, 1.f, 1.f, 1.f, RENODX_PSYCHO_PURITY,
          1.f, 100.f, 1.f, 1.f, 0, max(RENODX_PSYCHO_CONE_RESPONSE, 1e-4f),
          0.18f.xxx, 0.18f.xxx, RENODX_PSYCHO_GAMUT_COMPRESSION,
          (int)RENODX_PSYCHO_GAMUT_MODE, 1.f, RENODX_PSYCHO_COMPRESSION,
          renodx::tonemap::psychov::PSYCHO35_SOURCE_BOUNDARY_BT709,
          false, false, 3, 2.f);
    } else {
      color = max(prism(max(color, 0.f), peak), 0.f);
      // The outset can exceed peak. Keep its RGB ratios while containing it.
      color *= min(1.f, peak / max(max(color.r, max(color.g, color.b)), 1e-6f));
    }
  } else {
    color = renodx::draw::ToneMapPass(color, config);
  }

  // Apply display gamma only after the selected tonemapper. Gamma 2.2 is
  // WaW's identity baseline; engine transport encoding is also applied below.
  if (RENODX_GAMMA_CORRECTION != renodx::draw::GAMMA_CORRECTION_GAMMA_2_2) {
    color = renodx::color::correct::GammaSafe(color, true, 2.2f);
    if (RENODX_GAMMA_CORRECTION == renodx::draw::GAMMA_CORRECTION_GAMMA_2_4) {
      color = renodx::color::correct::GammaSafe(color, false, 2.4f);
    }
  }
  float game_white_nits = max(RENODX_DIFFUSE_WHITE_NITS, 1.f);
  float ui_white_nits = max(RENODX_GRAPHICS_WHITE_NITS, 1.f);
  if (vanilla) {
    // User grading remains available, but Vanilla never expands SDR range.
    color = saturate(color);
    game_white_nits = min(game_white_nits, 203.f);
    ui_white_nits = min(ui_white_nits, 203.f);
  }
  color *= game_white_nits / ui_white_nits;
  color = renodx::draw::EncodeColor(color, RENODX_COD4_SCENE_ENCODING);
  return clamp(color, -65504.f, 65504.f);
}

#endif

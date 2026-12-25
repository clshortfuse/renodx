#ifndef RENODX_COD4_DISPLAY_MAPPING_HLSLI_
#define RENODX_COD4_DISPLAY_MAPPING_HLSLI_

#include "../../shaders/tonemap/psychov/test35.hlsl"
#include "./pragmap.hlsl"
#include "./shared.h"

// Strong negative film bias can accompany enough gain to wash out the
// helicopter windows. Roll off only the added gain above the source peak.
float3 PreserveFilmHighlights(float3 source, float3 graded, float3 bias) {
  float strength = smoothstep(0.08f, 0.25f, -dot(bias, float3(0.299f, 0.587f, 0.114f)));
  float peak = max(graded.r, max(graded.g, graded.b));
  float knee = max(0.65f, max(source.r, max(source.g, source.b)));
  float excess = max(peak - knee, 0.f);
  float reduction = excess * excess / (0.25f + excess);
  return graded * (1.f - strength * reduction / max(peak, 0.65f));
}

// Shared by the plain color remap and the DOF + color-remap variant.
float3 ApplyDisplayMapping(float3 sampledColor, float3 originalColor) {
  if (RENODX_PEAK_WHITE_NITS <= 0.f || RENODX_DIFFUSE_WHITE_NITS <= 0.f) return originalColor;
  bool vanilla = RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA;
  renodx::draw::Config config = renodx::draw::BuildConfig();
  float3 color = vanilla ? saturate(originalColor)
                         : lerp(sampledColor, originalColor, saturate(RENODX_COLOR_GRADE_STRENGTH));
  // Retain the WaW-compatible encoded scene/UI blend domain. Decode before
  // every mapper and encode afterward; the display proxy decodes it once.
  color = renodx::draw::DecodeColor(max(color, 0.f), RENODX_COD4_SCENE_ENCODING);

  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PSYCHO
      || RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PRAGMAP) {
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
      color = pragmap(max(color, 0.f), peak, RENODX_PRAGMAP_HUE_STRENGTH, RENODX_PRAGMAP_BLOWOUT_STRENGTH);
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

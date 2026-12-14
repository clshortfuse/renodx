#ifndef RENODX_RE6_UI_BRIGHTNESS_HLSLI_
#define RENODX_RE6_UI_BRIGHTNESS_HLSLI_

#include "./color_grade.hlsli"

float GameUIWhiteRelative() {
  float ui_nits = min(RENODX_GRAPHICS_WHITE_NITS, RE6_MAX_UI_NITS);
  float relative_white = min(ui_nits, RENODX_PEAK_WHITE_NITS) / RENODX_DIFFUSE_WHITE_NITS;
  // Invert the EOTF emulation applied by RenderIntermediatePass.
  if (RENODX_GAMMA_CORRECTION == renodx::draw::GAMMA_CORRECTION_GAMMA_2_2) {
    return renodx::color::correct::GammaSafe(relative_white, true, 2.2f);
  }
  if (RENODX_GAMMA_CORRECTION == renodx::draw::GAMMA_CORRECTION_GAMMA_2_4) {
    return renodx::color::correct::GammaSafe(relative_white, true, 2.4f);
  }
  return relative_white;
}

float3 LimitGameUIColor(float3 color, float limit) {
  float maximum = max(color.r, max(color.g, color.b));
  return maximum > limit ? color * (limit / maximum) : color;
}

#endif

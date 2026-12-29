#ifndef CODWAW_TONEMAP_COMMON_HLSL
#define CODWAW_TONEMAP_COMMON_HLSL

#include "./shared.h"

#ifndef RENODX_TONE_MAP_TYPE_VANILLA
#define RENODX_TONE_MAP_TYPE_VANILLA 0.0f
#endif

#ifndef RENODX_TONE_MAP_TYPE_RENODRT
#define RENODX_TONE_MAP_TYPE_RENODRT 3.0f
#endif

#ifndef RENODX_TONE_MAP_TYPE_PSYCHO
#define RENODX_TONE_MAP_TYPE_PSYCHO 24.0f
#endif

#ifndef RENODX_TONE_MAP_TYPE_PRISM
#define RENODX_TONE_MAP_TYPE_PRISM 31.0f
#endif

#include "../../shaders/tonemap/psychov/test35.hlsl"

float reinhardPiecewiseSmooth(float x, float peak, float anchor) {
  x = max(x, 0.0f);
  if (x <= anchor) return x;
  float range = max(peak - anchor, 1e-6f);
  float t = (x - anchor) / range;
  float s = exp(-0.01f / max(t * t, 1e-12f));
  return min(anchor + range * (t / (1.0f + t * s)), peak);
}

float3 reinhardPiecewiseSmooth(float3 color, float peak, float anchor) {
  return float3(
      reinhardPiecewiseSmooth(color.r, peak, anchor),
      reinhardPiecewiseSmooth(color.g, peak, anchor),
      reinhardPiecewiseSmooth(color.b, peak, anchor));
}

#include "./prismTM.hlsl"

static const float3 WAW_LUMINANCE = float3(0.298999995f, 0.587000012f, 0.114000000f);

float SafePositive1(float value) {
  value = (value == value) ? value : 0.0f;
  return min(max(value, 0.0f), 65504.0f);
}

float3 SafePositive(float3 color) {
  return float3(SafePositive1(color.r), SafePositive1(color.g), SafePositive1(color.b));
}

float SafeAlpha(float value) {
  return (value == value) ? saturate(value) : 0.0f;
}

bool IsVanillaMode() {
  return abs(RENODX_TONE_MAP_TYPE - RENODX_TONE_MAP_TYPE_VANILLA) < 0.5f;
}

bool IsPsychoMode() {
  return abs(RENODX_TONE_MAP_TYPE - RENODX_TONE_MAP_TYPE_PSYCHO) < 0.5f;
}

bool IsPrismMode() {
  return abs(RENODX_TONE_MAP_TYPE - RENODX_TONE_MAP_TYPE_PRISM) < 0.5f;
}

float3 ApplyOriginalWaWShader(float3 color, float4 colorTintBase, float4 colorTintDelta, float4 colorBias, bool clampTintLum) {
  float luminance = dot(color, WAW_LUMINANCE);
  float3 adjustedColor = color * colorBias.w + luminance.xxx;
  float tintLum = clampTintLum ? saturate(luminance) : luminance;
  float3 tint = colorTintDelta.rgb * tintLum + colorTintBase.rgb;
  return adjustedColor * tint + colorBias.rgb;
}

// WaW renders into a 2.2-encoded scene target. Values <= 1.0 use exact 2.2 decode;
// values > 1.0 come from additive HDR stacking in that 2.2-encoded target, so
// extend linearly with matching C1 slope (2.2) instead of exploding by x^2.2.
float DecodeWaWScene1(float x) {
  x = SafePositive1(x);
  return (x <= 1.0f) ? pow(x, 2.2f) : (1.0f + 2.2f * (x - 1.0f));
}

float3 DecodeWaWScene(float3 color) {
  return float3(DecodeWaWScene1(color.r), DecodeWaWScene1(color.g), DecodeWaWScene1(color.b));
}

float3 ApplyRenoDRT(float3 color, renodx::draw::Config config) {
  color = SafePositive(color);
  config.gamma_correction = renodx::draw::GAMMA_CORRECTION_NONE;
  return SafePositive(renodx::draw::ToneMapPass(color, config));
}

float3 ApplyStandardRenoDXControlsForCustom(float3 color, renodx::draw::Config config) {
  color = SafePositive(color);
  config.tone_map_type = renodx::draw::TONE_MAP_TYPE_VANILLA;
  config.gamma_correction = renodx::draw::GAMMA_CORRECTION_NONE;
  return SafePositive(renodx::draw::ToneMapPass(color, config));
}

float3 ApplyPsycho(float3 color, renodx::draw::Config config) {
  color = ApplyStandardRenoDXControlsForCustom(SafePositive(color), config);
  float peakValue = max(RENODX_PEAK_WHITE_NITS / max(RENODX_DIFFUSE_WHITE_NITS, 1.0f), 1.0f);
  int gamutMode = (RENODX_PSYCHO_GAMUT_MODE > 0.5f) ? 1 : 0;
  color = renodx::tonemap::psychov::psychotm_test35(
      SafePositive(color),
      peakValue,
      1.0f,
      1.0f,
      1.0f,
      1.0f,
      RENODX_PSYCHO_PURITY,
      1.0f,
      100.0f,
      1.0f,
      1.0f,
      0,
      max(RENODX_PSYCHO_CONE_RESPONSE, 1e-4f),
      0.18f.xxx,
      0.18f.xxx,
      RENODX_PSYCHO_GAMUT_COMPRESSION,
      gamutMode,
      1.0f,
      RENODX_PSYCHO_COMPRESSION,
      renodx::tonemap::psychov::PSYCHO35_SOURCE_BOUNDARY_BT709,
      false,
      false,
      3,
      2.0f);
  return SafePositive(color);
}

float3 ApplyPrism(float3 color, renodx::draw::Config config) {
  color = ApplyStandardRenoDXControlsForCustom(SafePositive(color), config);
  float peakValue = max(RENODX_PEAK_WHITE_NITS / max(RENODX_DIFFUSE_WHITE_NITS, 1.0f), 1.0f);
  color = SafePositive(prism(SafePositive(color), peakValue));
  color *= min(1.0f, peakValue / max(max(color.r, max(color.g, color.b)), 1e-6f));
  return SafePositive(color);
}

float3 ApplyHDRBoost(float3 color, float power, float normalizationPoint) {
  if (power == 0.0f) return color;
  color = SafePositive(color);
  float smoothing = max(power * 2.0f, 1e-6f);
  float3 normalized = max(color / max(normalizationPoint, 1e-6f), 0.0f.xxx);
  float3 boosted = normalizationPoint * pow(normalized, 1.0f + power);
  float3 weight = color / (color / smoothing + 1.0f);
  return SafePositive(max(color, lerp(color, boosted, weight)));
}

float3 RunWaWToneMap(float3 sampledRgb, float4 colorTintBase, float4 colorTintDelta, float4 colorBias) {
  if (IsVanillaMode()) {
    return saturate(ApplyOriginalWaWShader(sampledRgb, colorTintBase, colorTintDelta, colorBias, false));
  }

  float3 originalColor = ApplyOriginalWaWShader(sampledRgb, colorTintBase, colorTintDelta, colorBias, true);
  float3 hdrColor = SafePositive(lerp(sampledRgb, originalColor, saturate(RENODX_COLOR_GRADE_STRENGTH)));
  hdrColor = DecodeWaWScene(hdrColor);

  renodx::draw::Config config = renodx::draw::BuildConfig();
  hdrColor = ApplyHDRBoost(hdrColor, RENODX_HDR_BOOST, 0.02f);

  if (IsPsychoMode()) {
    hdrColor = ApplyPsycho(hdrColor, config);
  } else if (IsPrismMode()) {
    hdrColor = ApplyPrism(hdrColor, config);
  } else {
    hdrColor = ApplyRenoDRT(hdrColor, config);
  }

  hdrColor = SafePositive(hdrColor);

  float gameWhiteNits = max(RENODX_DIFFUSE_WHITE_NITS, 1.0f);
  float uiWhiteNits = max(RENODX_GRAPHICS_WHITE_NITS, 1.0f);
  hdrColor *= gameWhiteNits / uiWhiteNits;

  return SafePositive(renodx::color::gamma::EncodeSafe(SafePositive(hdrColor), 2.2f));
}

#endif  // CODWAW_TONEMAP_COMMON_HLSL

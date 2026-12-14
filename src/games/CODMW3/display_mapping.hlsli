#ifndef RENODX_CODMW3_DISPLAY_MAPPING_HLSLI_
#define RENODX_CODMW3_DISPLAY_MAPPING_HLSLI_

#include "./shared.h"
#include "../../shaders/tonemap/psychov/test35.hlsl"

#ifndef RENODX_TONE_MAP_TYPE_PRISM
#define RENODX_TONE_MAP_TYPE_PRISM 31.0f
#endif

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

float3 ApplyMW3Tonemap(float3 linearColor) {
  linearColor = clamp(max(linearColor, 0.f), 0.f, 65504.f);

  bool isPsycho = abs(RENODX_TONE_MAP_TYPE - RENODX_TONE_MAP_TYPE_PSYCHOV24) < 0.5f;
  bool isPrism = abs(RENODX_TONE_MAP_TYPE - RENODX_TONE_MAP_TYPE_PRISM) < 0.5f;

  if (isPsycho || isPrism) {
    renodx::draw::Config config = renodx::draw::BuildConfig();
    config.tone_map_type = renodx::draw::TONE_MAP_TYPE_VANILLA;
    config.gamma_correction = renodx::draw::GAMMA_CORRECTION_NONE;
    linearColor = max(renodx::draw::ToneMapPass(linearColor, config), 0.f);

    float peak = max(RENODX_PEAK_WHITE_NITS / max(RENODX_DIFFUSE_WHITE_NITS, 1.f), 1.f);
    if (isPsycho) {
      int gamutMode = (RENODX_PSYCHOV24_GAMUT_MODE > 0.5f) ? 1 : 0;
      linearColor = renodx::tonemap::psychov::psychotm_test35(
          max(linearColor, 0.f),
          peak,
          1.f,
          1.f,
          1.f,
          1.f,
          RENODX_PSYCHOV24_HIGHLIGHT_SATURATION,
          1.f,
          100.f,
          1.f,
          1.f,
          0,
          max(RENODX_PSYCHOV24_CONE_RESPONSE, 1e-4f),
          0.18f.xxx,
          0.18f.xxx,
          RENODX_PSYCHOV24_GAMUT_COMPRESSION,
          gamutMode,
          1.f,
          RENODX_PSYCHOV24_COMPRESSION,
          renodx::tonemap::psychov::PSYCHO35_SOURCE_BOUNDARY_BT709,
          false,
          false,
          3,
          2.f);
    } else {
      linearColor = max(prism(max(linearColor, 0.f), peak), 0.f);
      linearColor *= min(1.f, peak / max(max(linearColor.r, max(linearColor.g, linearColor.b)), 1e-6f));
    }
    return clamp(max(linearColor, 0.f), 0.f, 65504.f);
  }

  renodx::draw::Config config = renodx::draw::BuildConfig();
  config.reno_drt_tone_map_method =
      renodx::tonemap::renodrt::config::tone_map_method::HERMITE_SPLINE;
  linearColor = renodx::draw::ToneMapPass(linearColor, config);
  return clamp(max(linearColor, 0.f), 0.f, 65504.f);
}

#endif  // RENODX_CODMW3_DISPLAY_MAPPING_HLSLI_

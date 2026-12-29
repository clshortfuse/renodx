#ifndef RENODX_RE6_DISPLAY_MAPPING_HLSLI_
#define RENODX_RE6_DISPLAY_MAPPING_HLSLI_

#include "./color_grade.hlsli"
#include "../../shaders/tonemap/psychov/test35.hlsl"
#include "./prismTM.hlsl"

float3 MapGameTone(float3 scene, float mode, float peak) {
  float peak_nits = peak * RENODX_DIFFUSE_WHITE_NITS;
  float linear_peak = max(peak, 1.f);

  float3 mapped;
  [branch]
  if (mode == RENODX_TONE_MAP_TYPE_PSYCHOV35 || mode == RENODX_TONE_MAP_TYPE_PRISM) {
    renodx::color::grade::Config cg_config = renodx::color::grade::config::Create(
        RENODX_TONE_MAP_EXPOSURE,
        RENODX_TONE_MAP_HIGHLIGHTS,
        RENODX_TONE_MAP_SHADOWS,
        max(RENODX_TONE_MAP_CONTRAST, 0.01f),
        0.10f * pow(RENODX_TONE_MAP_FLARE, 10.f),
        RENODX_TONE_MAP_SATURATION,
        RENODX_TONE_MAP_BLOWOUT,
        0.f,
        0.f,
        renodx::color::grade::config::hue_correction_type::INPUT,
        -1.f * (RENODX_TONE_MAP_HIGHLIGHT_SATURATION - 1.f));
    float3 graded = max(renodx::color::grade::config::ApplyUserColorGrading(max(scene, 0.f), cg_config), 0.f);

    [branch]
    if (mode == RENODX_TONE_MAP_TYPE_PSYCHOV35) {
      float purity = (RENODX_PSYCHOV35_PURITY >= 0.f) ? RENODX_PSYCHOV35_PURITY : 1.f;
      mapped = renodx::tonemap::psychov::psychotm_test35(
          graded, linear_peak, 1.f, 1.f, 1.f, 1.f, purity,
          1.f, 100.f, 1.f, 1.f, 0, max(RENODX_PSYCHOV35_CONE_RESPONSE, 0.01f),
          0.18f.xxx, 0.18f.xxx, saturate(RENODX_PSYCHOV35_GAMUT_COMPRESSION),
          RENODX_PSYCHOV35_GAMUT_MODE >= 0.5f ? 1 : 0, 1.f, max(RENODX_PSYCHOV35_COMPRESSION, 0.f),
          renodx::tonemap::psychov::PSYCHO35_SOURCE_BOUNDARY_BT709,
          false, false, 3, 2.f);
    } else {
      mapped = prism(graded, linear_peak);
      mapped *= min(1.f, linear_peak / max(max(mapped.r, max(mapped.g, mapped.b)), 1.e-6f));
    }

    // Keep PsychoV35 and PrismTM responses in linear units. Calibrate headroom
    // afterward for the EOTF applied later by RenderIntermediatePass.
    float intermediate_peak = peak;
    if (RENODX_GAMMA_CORRECTION == renodx::draw::GAMMA_CORRECTION_GAMMA_2_2) {
      intermediate_peak = renodx::color::correct::GammaSafe(peak, true, 2.2f);
    } else if (RENODX_GAMMA_CORRECTION == renodx::draw::GAMMA_CORRECTION_GAMMA_2_4) {
      intermediate_peak = renodx::color::correct::GammaSafe(peak, true, 2.4f);
    }
    mapped *= intermediate_peak / max(linear_peak, 1.e-6f);
  } else {
    renodx::draw::Config config = renodx::draw::BuildConfig();
    config.tone_map_type = RENODX_TONE_MAP_TYPE_RENODRT;
    config.peak_white_nits = peak_nits;
    config.reno_drt_tone_map_method = renodx::tonemap::renodrt::config::tone_map_method::NEUTWO;
    mapped = renodx::draw::ToneMapPass(scene, config);
  }
  return max(mapped, 0.f);
}

#endif

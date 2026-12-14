#ifndef RENODX_RE6_DISPLAY_MAPPING_HLSLI_
#define RENODX_RE6_DISPLAY_MAPPING_HLSLI_

#include "./color_grade.hlsli"
#include "../../shaders/tonemap/psychov/test35.hlsl"

float3 MapGameTone(float3 scene, float mode, float peak) {
  float peak_nits = peak * RENODX_DIFFUSE_WHITE_NITS;

  float3 mapped;
  [branch]
  if (mode == RENODX_TONE_MAP_TYPE_PSYCHOV30) {
    // Upgraded from PsychoV30 to PsychoV35 with smooth Neutwo target fit while
    // preserving the existing addon's cbuffer layout for live reload compatibility.
    mapped = renodx::tonemap::psychov::psychotm_test35(
        max(scene, 0.f), peak, RENODX_TONE_MAP_EXPOSURE, RENODX_TONE_MAP_HIGHLIGHTS,
        RENODX_TONE_MAP_SHADOWS, max(RENODX_TONE_MAP_CONTRAST, 0.01f), RENODX_TONE_MAP_SATURATION,
        1.f, 100.f, 1.f, 1.f, 0, max(RENODX_PSYCHOV30_CONE_RESPONSE, 0.01f),
        0.18f.xxx, 0.18f.xxx, RENODX_PSYCHOV30_GAMUT_COMPRESSION,
        RENODX_PSYCHOV30_GAMUT_MODE >= 0.5f ? 1 : 0, 1.f, RENODX_PSYCHOV30_COMPRESSION,
        renodx::tonemap::psychov::PSYCHO35_SOURCE_BOUNDARY_BT709,
        false, false, 3, 2.f);
    // Keep PsychoV's response and peak in linear units. Calibrate headroom
    // afterward for the EOTF applied later by RenderIntermediatePass.
    float intermediate_peak = peak;
    if (RENODX_GAMMA_CORRECTION == renodx::draw::GAMMA_CORRECTION_GAMMA_2_2) {
      intermediate_peak = renodx::color::correct::GammaSafe(peak, true, 2.2f);
    } else if (RENODX_GAMMA_CORRECTION == renodx::draw::GAMMA_CORRECTION_GAMMA_2_4) {
      intermediate_peak = renodx::color::correct::GammaSafe(peak, true, 2.4f);
    }
    mapped *= intermediate_peak / max(peak, 1.e-6f);
  } else {
    renodx::draw::Config config = renodx::draw::BuildConfig();
    config.tone_map_type = RENODX_TONE_MAP_TYPE_RENODRT;
    config.peak_white_nits = peak_nits;
    config.reno_drt_tone_map_method = renodx::tonemap::renodrt::config::tone_map_method::NEUTWO;
    mapped = renodx::draw::ToneMapPass(scene, config);
  }
  return mapped;
}

#endif

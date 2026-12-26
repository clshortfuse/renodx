#ifndef HITMANWOA_SHARED_H
#define HITMANWOA_SHARED_H

// Must be 32bit aligned
// Should be 4x32
struct ShaderInjectData {
  float peak_white_nits;
  float diffuse_white_nits;
  float graphics_white_nits;

  float tone_map_type;
  float sdr_eotf_emulation;

  float tone_map_highlights;
  float tone_map_contrast_highlights;
  float tone_map_shadows;
  float tone_map_contrast_shadows;
  float tone_map_contrast;
  float tone_map_saturation;
  float tone_map_highlight_saturation;
  float tone_map_dechroma;
  float tone_map_flare;

  float color_grade_lut_strength;
  float color_grade_lut_scaling;
  float color_grade_lut_scaling_falloff;

  float processing_lut_sampling;

  float fx_bloom_strength;
  float fx_bloom_type;
  float fx_sharpening_type;
  float fx_sharpening_strength;
  float fx_dither_strength;
};

#ifndef __cplusplus
cbuffer shader_injection : register(b13, space50) {
  ShaderInjectData shader_injection : packoffset(c0);
}

#define RENODX_PEAK_WHITE_NITS     shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS  shader_injection.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS shader_injection.graphics_white_nits

#define RENODX_TONE_MAP_TYPE      shader_injection.tone_map_type
#define RENODX_SDR_EOTF_EMULATION shader_injection.sdr_eotf_emulation

#define RENODX_TONE_MAP_HIGHLIGHTS           shader_injection.tone_map_highlights
#define RENODX_TONE_MAP_CONTRAST_HIGHLIGHTS  shader_injection.tone_map_contrast_highlights
#define RENODX_TONE_MAP_SHADOWS              shader_injection.tone_map_shadows
#define RENODX_TONE_MAP_CONTRAST_SHADOWS     shader_injection.tone_map_contrast_shadows
#define RENODX_TONE_MAP_CONTRAST             shader_injection.tone_map_contrast
#define RENODX_TONE_MAP_SATURATION           shader_injection.tone_map_saturation
#define RENODX_TONE_MAP_HIGHLIGHT_SATURATION shader_injection.tone_map_highlight_saturation
#define RENODX_TONE_MAP_DECHROMA             shader_injection.tone_map_dechroma
#define RENODX_TONE_MAP_FLARE                shader_injection.tone_map_flare

#define COLOR_GRADE_LUT_STRENGTH        shader_injection.color_grade_lut_strength
#define COLOR_GRADE_LUT_SCALING         shader_injection.color_grade_lut_scaling
#define COLOR_GRADE_LUT_SCALING_FALLOFF shader_injection.color_grade_lut_scaling_falloff

#define PROCESSING_LUT_SAMPLING shader_injection.processing_lut_sampling

#define FX_BLOOM_STRENGTH      shader_injection.fx_bloom_strength
#define FX_BLOOM_TYPE          shader_injection.fx_bloom_type
#define FX_SHARPENING_TYPE     shader_injection.fx_sharpening_type
#define FX_SHARPENING_STRENGTH shader_injection.fx_sharpening_strength
#define FX_DITHER_STRENGTH     shader_injection.fx_dither_strength

#include "../../shaders/renodx.hlsl"

#endif

#endif  // HITMANWOA_SHARED_H

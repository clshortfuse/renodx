#ifndef SRC_WORLDOFTANKS_SHARED_H_
#define SRC_WORLDOFTANKS_SHARED_H_

// Must be 32bit aligned
// Should be 4x32
struct ShaderInjectData {
  float tone_map_type;
  float peak_white_nits;
  float diffuse_white_nits;
  float graphics_white_nits;
  float tone_map_exposure;
  float tone_map_highlights;
  float tone_map_shadows;
  float tone_map_contrast;
  float tone_map_saturation;
  float tone_map_highlight_saturation;
  float tone_map_blowout;
  float tone_map_flare;
  float color_grade_strength;
  
  float custom_bloom;
  // float custom_saturation_correction;
  float custom_tone_map_color_space;
  float custom_color_grade_lut_sampling;
};

#ifndef __cplusplus
#if ((__SHADER_TARGET_MAJOR == 5 && __SHADER_TARGET_MINOR >= 1) || __SHADER_TARGET_MAJOR >= 6)
cbuffer shader_injection : register(b13, space50) {
#elif (__SHADER_TARGET_MAJOR < 5) || ((__SHADER_TARGET_MAJOR == 5) && (__SHADER_TARGET_MINOR < 1))
cbuffer shader_injection : register(b13) {
#endif
  ShaderInjectData shader_injection : packoffset(c0);
}

#define RENODX_TONE_MAP_TYPE                 shader_injection.tone_map_type
#define RENODX_PEAK_WHITE_NITS               shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS            shader_injection.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS           shader_injection.graphics_white_nits

#define PEAK_RATIO                           renodx::color::correct::Gamma(RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS, true, 2.2f)

#define RENODX_TONE_MAP_EXPOSURE             shader_injection.tone_map_exposure
#define RENODX_TONE_MAP_HIGHLIGHTS           shader_injection.tone_map_highlights
#define RENODX_TONE_MAP_SHADOWS              shader_injection.tone_map_shadows
#define RENODX_TONE_MAP_CONTRAST             shader_injection.tone_map_contrast
#define RENODX_TONE_MAP_SATURATION           shader_injection.tone_map_saturation
#define RENODX_TONE_MAP_HIGHLIGHT_SATURATION shader_injection.tone_map_highlight_saturation
#define RENODX_TONE_MAP_BLOWOUT              shader_injection.tone_map_blowout
#define RENODX_TONE_MAP_FLARE                shader_injection.tone_map_flare
#define RENODX_COLOR_GRADE_STRENGTH          shader_injection.color_grade_strength

#define RENODX_GAMMA_CORRECTION                GAMMA_CORRECTION_GAMMA_2_2
#define RENODX_SWAP_CHAIN_GAMMA_CORRECTION     GAMMA_CORRECTION_GAMMA_2_2
#define RENODX_SWAP_CHAIN_CLAMP_COLOR_SPACE    renodx::color::convert::COLOR_SPACE_AP1
#define RENODX_SWAP_CHAIN_COMPRESS_COLOR_SPACE renodx::color::convert::COLOR_SPACE_BT2020
#define RENODX_SWAP_CHAIN_ENCODING_COLOR_SPACE renodx::color::convert::COLOR_SPACE_BT2020
#define RENODX_SWAP_CHAIN_ENCODING             ENCODING_PQ

#define CUSTOM_BLOOM                         shader_injection.custom_bloom
// #define CUSTOM_SATURATION_CORRECTION         shader_injection.custom_saturation_correction
#define CUSTOM_TONE_MAP_COLOR_SPACE          shader_injection.custom_tone_map_color_space
#define CUSTOM_COLOR_GRADE_LUT_SAMPLING      shader_injection.custom_color_grade_lut_sampling

#include "../../shaders/renodx.hlsl"

#endif

#endif  // SRC_WORLDOFTANKS_SHARED_H_

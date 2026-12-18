#ifndef SRC_GAMES_TOTALLYRELIABLEDELIVERYSERVICE_SHARED_H_
#define SRC_GAMES_TOTALLYRELIABLEDELIVERYSERVICE_SHARED_H_

struct ShaderInjectData {
  float swap_chain_output_preset;
  float peak_white_nits;
  float diffuse_white_nits;
  float graphics_white_nits;
  float tone_map_type;
  float motion_jitter_x;
  float motion_jitter_y;
  float motion_padding;
#ifdef __cplusplus
  float current_clip_to_world[16];
#else
  row_major float4x4 current_clip_to_world;
#endif
  float tone_map_exposure;
  float tone_map_highlights;
  float tone_map_shadows;
  float tone_map_contrast;
  float tone_map_saturation;
  float psychov_cone_response;
  float psychov_gamut_compression;
  float psychov_compression;
  float lut_strength;
  float lut_scaling;
  float lut_sampling;
  float hue_clip;
  float preset_off;
};

#ifndef __cplusplus
cbuffer cb13 : register(b13) {
  ShaderInjectData shader_injection : packoffset(c0);
}

#define RENODX_PEAK_WHITE_NITS shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS shader_injection.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS shader_injection.graphics_white_nits
#define RENODX_TONE_MAP_TYPE shader_injection.tone_map_type
#define RENODX_TONE_MAP_EXPOSURE shader_injection.tone_map_exposure
#define RENODX_TONE_MAP_HIGHLIGHTS shader_injection.tone_map_highlights
#define RENODX_TONE_MAP_SHADOWS shader_injection.tone_map_shadows
#define RENODX_TONE_MAP_CONTRAST shader_injection.tone_map_contrast
#define RENODX_TONE_MAP_SATURATION shader_injection.tone_map_saturation
#define RENODX_RENO_DRT_TONE_MAP_METHOD renodx::tonemap::renodrt::config::tone_map_method::NEUTWO
#define RENODX_GAMMA_CORRECTION GAMMA_CORRECTION_NONE
#define RENODX_SWAP_CHAIN_OUTPUT_PRESET shader_injection.swap_chain_output_preset
#define RENODX_SWAP_CHAIN_DECODING ENCODING_NONE
#include "../../shaders/renodx.hlsl"
#endif

#endif  // SRC_GAMES_TOTALLYRELIABLEDELIVERYSERVICE_SHARED_H_

#ifndef SRC_GAMES_OVERCOOKEDALLYOUCANEAT_SHARED_H_
#define SRC_GAMES_OVERCOOKEDALLYOUCANEAT_SHARED_H_

struct ShaderInjectData {
  float swap_chain_output_preset;
  float diffuse_white_nits;
  float peak_white_nits;
  float graphics_white_nits;
#ifdef __cplusplus
  float current_clip_to_world[16];
  float motion_jitter_ndc[2];
  float motion_padding[2];
#else
  row_major float4x4 current_clip_to_world;
  float2 motion_jitter_ndc;
  float2 motion_padding;
#endif
  float tone_map_type;
  float tone_map_exposure;
  float tone_map_highlights;
  float tone_map_shadows;
  float tone_map_contrast;
  float tone_map_saturation;
  float preset_off;
  float gamma_correction;
  float lut_strength;
  float lut_sampling;
  float psychov_cone_response;
  float psychov_gamut_compression;
  float psychov_compression;
  float lut_scaling;
  float hue_clip;
  float lut_padding;
};

#define OVERCOOKED_OUTPUT_GAMMA(data) (((data).swap_chain_output_preset == 1.f && (data).preset_off == 0.f) ? (data).gamma_correction : 0.f)

#ifndef __cplusplus
cbuffer cb13 : register(b13) {
  ShaderInjectData shader_injection : packoffset(c0);
}

#define RENODX_PEAK_WHITE_NITS shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS shader_injection.diffuse_white_nits
#define RENODX_TONE_MAP_TYPE shader_injection.tone_map_type
#define RENODX_RENO_DRT_TONE_MAP_METHOD renodx::tonemap::renodrt::config::tone_map_method::NEUTWO
#define RENODX_TONE_MAP_EXPOSURE shader_injection.tone_map_exposure
#define RENODX_TONE_MAP_HIGHLIGHTS shader_injection.tone_map_highlights
#define RENODX_TONE_MAP_SHADOWS shader_injection.tone_map_shadows
#define RENODX_TONE_MAP_CONTRAST shader_injection.tone_map_contrast
#define RENODX_TONE_MAP_SATURATION shader_injection.tone_map_saturation
#define RENODX_GAMMA_CORRECTION OVERCOOKED_OUTPUT_GAMMA(shader_injection)
#define RENODX_SWAP_CHAIN_GAMMA_CORRECTION RENODX_GAMMA_CORRECTION
#define RENODX_SWAP_CHAIN_OUTPUT_PRESET shader_injection.swap_chain_output_preset
#define RENODX_SWAP_CHAIN_DECODING ENCODING_SRGB
#define RENODX_SWAP_CHAIN_SCALING_NITS shader_injection.graphics_white_nits
#define RENODX_SWAP_CHAIN_CLAMP_NITS shader_injection.peak_white_nits
#include "../../shaders/renodx.hlsl"
#endif

#endif  // SRC_GAMES_OVERCOOKEDALLYOUCANEAT_SHARED_H_

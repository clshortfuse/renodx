#ifndef SRC_DOOM_ETERNAL_SHARED_H_
#define SRC_DOOM_ETERNAL_SHARED_H_

// Must be 32bit aligned
// Should be 4x32
struct ShaderInjectData {
  float peak_white_nits;
  float diffuse_white_nits;
  float graphics_white_nits;
  float tone_map_type;

  float tone_map_exposure;
  float tone_map_highlights;
  float tone_map_shadows;
  float tone_map_contrast;

  float tone_map_saturation;
  float tone_map_highlight_saturation;
  float tone_map_blowout;
  float tone_map_flare;

  float output_has_drawn;
  float prism_attenuation;
  float gamma_correction;
  float prism_output_gamut;

  float psycho_compression;
  float psycho_cone_response;
  float psycho_purity;
  float psycho_gamut_compression;

  float psycho_gamut_mode;
  float psycho_vanilla_midgray;
  float psycho_vanilla_slope;
  float prism_input_gamut;
};

#define RENODX_PEAK_WHITE_NITS               shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS            shader_injection.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS           shader_injection.graphics_white_nits
#define RENODX_TONE_MAP_TYPE                 shader_injection.tone_map_type
#define RENODX_TONE_MAP_EXPOSURE             shader_injection.tone_map_exposure
#define RENODX_TONE_MAP_HIGHLIGHTS           shader_injection.tone_map_highlights
#define RENODX_TONE_MAP_SHADOWS              shader_injection.tone_map_shadows
#define RENODX_TONE_MAP_CONTRAST             shader_injection.tone_map_contrast
#define RENODX_TONE_MAP_SATURATION           shader_injection.tone_map_saturation
#define RENODX_TONE_MAP_HIGHLIGHT_SATURATION shader_injection.tone_map_highlight_saturation
#define RENODX_TONE_MAP_BLOWOUT              shader_injection.tone_map_blowout
#define RENODX_TONE_MAP_FLARE                shader_injection.tone_map_flare
#define RENODX_GAMMA_CORRECTION              shader_injection.gamma_correction
#define RENODX_RENO_DRT_TONE_MAP_METHOD      renodx::tonemap::renodrt::config::tone_map_method::REINHARD
#define CUSTOM_OUTPUT_SHADER_DRAWN           shader_injection.output_has_drawn
#define CUSTOM_PRISM_ATTENUATION             shader_injection.prism_attenuation
#define CUSTOM_PRISM_OUTPUT_GAMUT            shader_injection.prism_output_gamut
#define CUSTOM_PRISM_INPUT_GAMUT             shader_injection.prism_input_gamut
#define CUSTOM_PSYCHO_COMPRESSION            shader_injection.psycho_compression
#define CUSTOM_PSYCHO_CONE_RESPONSE          shader_injection.psycho_cone_response
#define CUSTOM_PSYCHO_PURITY                 shader_injection.psycho_purity
#define CUSTOM_PSYCHO_GAMUT_COMPRESSION      shader_injection.psycho_gamut_compression
#define CUSTOM_PSYCHO_GAMUT_MODE             shader_injection.psycho_gamut_mode
#define CUSTOM_PSYCHO_VANILLA_MIDGRAY        shader_injection.psycho_vanilla_midgray
#define CUSTOM_PSYCHO_VANILLA_SLOPE          shader_injection.psycho_vanilla_slope

// ToneMapType values (Vanilla is 0 / Preset Off, Vanilla+ is 1 / default)
#define DOOM_TM_VANILLA      0.f
#define DOOM_TM_VANILLA_PLUS 1.f
#define DOOM_TM_PRISM        2.f
#define DOOM_TM_PSYCHOV35    3.f

#ifndef __cplusplus
#ifdef __SLANG__
layout(push_constant) uniform PushData {
  float4 _game_push_constants;  // DOOM Eternal's 4-dword compute push constants at offset 0
  ShaderInjectData shader_injection;  // Injected by RenoDX at dword offset 4 (byte offset 16)
}
#else
#if ((__SHADER_TARGET_MAJOR == 5 && __SHADER_TARGET_MINOR >= 1) || __SHADER_TARGET_MAJOR >= 6)
cbuffer injected_buffer : register(b13, space50) {
#elif (__SHADER_TARGET_MAJOR < 5) || ((__SHADER_TARGET_MAJOR == 5) && (__SHADER_TARGET_MINOR < 1))
cbuffer injected_buffer : register(b13) {
#endif
  ShaderInjectData shader_injection : packoffset(c0);
}
#endif

#include "../../shaders/renodx.hlsl"

#endif

#endif  // SRC_DOOM_ETERNAL_SHARED_H_

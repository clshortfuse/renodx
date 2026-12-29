#ifndef SRC_DOOMTDA_SHARED_H_
#define SRC_DOOMTDA_SHARED_H_

// Must be 32-bit aligned (5x4x32 = 80 bytes; 32 + 80 = 112 bytes <= 128-byte Vulkan min limit)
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

  float film_grain_type;
  float psycho_compression;
  float psycho_cone_response;
  float psycho_purity;

  float psycho_gamut_compression;
  float psycho_gamut_mode;
  float psycho_vanilla_midgray;
  float psycho_vanilla_slope;

  float prism_attenuation;
  float prism_output_gamut;
  float padding0;
  float padding1;
};

#define DOOM_TDA_TM_VANILLA      0.0
#define DOOM_TDA_TM_VANILLA_PLUS 1.0
#define DOOM_TDA_TM_PSYCHOV35    2.0
#define DOOM_TDA_TM_PRISM        3.0

#ifndef __cplusplus
layout(push_constant) uniform PushData {
  vec4 _game_push_constants[2];       // 8 dwords (32 bytes) reserved for idTech 8 pipeline layout push constants
  ShaderInjectData shader_injection;  // Injected by RenoDX at dword offset 8 (byte offset 32)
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

#define CUSTOM_FILM_GRAIN_TYPE               shader_injection.film_grain_type
#define CUSTOM_PSYCHO_COMPRESSION            shader_injection.psycho_compression
#define CUSTOM_PSYCHO_CONE_RESPONSE          shader_injection.psycho_cone_response
#define CUSTOM_PSYCHO_PURITY                 shader_injection.psycho_purity
#define CUSTOM_PSYCHO_GAMUT_COMPRESSION      shader_injection.psycho_gamut_compression
#define CUSTOM_PSYCHO_GAMUT_MODE             shader_injection.psycho_gamut_mode
#define CUSTOM_PSYCHO_VANILLA_MIDGRAY        shader_injection.psycho_vanilla_midgray
#define CUSTOM_PSYCHO_VANILLA_SLOPE          shader_injection.psycho_vanilla_slope
#define CUSTOM_PRISM_ATTENUATION             shader_injection.prism_attenuation
#define CUSTOM_PRISM_OUTPUT_GAMUT            shader_injection.prism_output_gamut

// Legacy compatibility aliases used by aces_lutbuilder / filmgrain
#define RENODX_SDR_EOTF_EMULATION    2.0
#define RENODX_SDR_EOTF_EMULATION_UI 0.0
#define RENODX_TONE_MAP_PER_CHANNEL  0.0
#define RENODX_TONE_MAP_HUE_SHIFT    0.0
#define RENODX_TONE_MAP_DECHROMA     RENODX_TONE_MAP_BLOWOUT
#define CUSTOM_LUT_STRENGTH          1.0
#define CUSTOM_LUT_SCALING           1.0
#endif

#endif  // SRC_DOOMTDA_SHARED_H_

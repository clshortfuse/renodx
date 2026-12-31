#ifndef SRC_GAMES_NEVERNESSTOEVERNESS_SHARED_H_
#define SRC_GAMES_NEVERNESSTOEVERNESS_SHARED_H_

// Must be 32bit aligned
// Should be 4x32
struct ShaderInjectData {
  float tone_map_type;
  float peak_white_nits;
  float diffuse_white_nits;
  float graphics_white_nits;
  float gamma_correction;
  float highlight_color;
  float tone_map_hue_shift;
  float tone_map_blowout;
  float tone_map_exposure;
  float tone_map_highlights;
  float tone_map_shadows;
  float tone_map_contrast;
  float tone_map_saturation;
  float tone_map_highlight_saturation;
  float tone_map_dechroma;
  float tone_map_flare;
  float color_grade_strength;
  float indirect_diffuse;
  float indirect_specular;
  float is_hdr10_output;
};

#ifndef __cplusplus

cbuffer shader_injection : register(b13, space50) {
  ShaderInjectData shader_injection : packoffset(c0);
}

#define RENODX_TONE_MAP_TYPE                 shader_injection.tone_map_type  // 0 - Game HDR, 1 - RenoDX, 2 - PsychoV-39
#define RENODX_PEAK_WHITE_NITS               shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS            shader_injection.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS           shader_injection.graphics_white_nits
#define RENODX_GAMMA_CORRECTION              shader_injection.gamma_correction  // 0 - Off, 1 - 2.2, 2 - BT.1886
#define RENODX_TONE_MAP_HUE_SHIFT            shader_injection.tone_map_hue_shift
#define RENODX_TONE_MAP_BLOWOUT              shader_injection.tone_map_blowout
#define RENODX_TONE_MAP_EXPOSURE             shader_injection.tone_map_exposure
#define RENODX_TONE_MAP_HIGHLIGHTS           shader_injection.tone_map_highlights
#define RENODX_TONE_MAP_SHADOWS              shader_injection.tone_map_shadows
#define RENODX_TONE_MAP_CONTRAST             shader_injection.tone_map_contrast
#define RENODX_TONE_MAP_SATURATION           shader_injection.tone_map_saturation
#define RENODX_TONE_MAP_HIGHLIGHT_SATURATION shader_injection.tone_map_highlight_saturation
#define RENODX_TONE_MAP_DECHROMA             shader_injection.tone_map_dechroma
#define RENODX_TONE_MAP_FLARE                shader_injection.tone_map_flare
#define RENODX_COLOR_GRADE_STRENGTH          shader_injection.color_grade_strength
#define CUSTOM_HIGHLIGHT_COLOR               shader_injection.highlight_color
#define CUSTOM_INDIRECT_DIFFUSE              shader_injection.indirect_diffuse
#define CUSTOM_INDIRECT_SPECULAR             shader_injection.indirect_specular
#define CUSTOM_IS_HDR10_OUTPUT               (shader_injection.is_hdr10_output != 0.f)
#define CUSTOM_DISPLAY_GAMMA                 (RENODX_GAMMA_CORRECTION == 2.f ? 2.4f : 2.2f)

#include "../../shaders/renodx.hlsl"

#endif

#endif  // SRC_GAMES_NEVERNESSTOEVERNESS_SHARED_H_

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
};

#ifndef __cplusplus

cbuffer shader_injection : register(b13, space50) {
  ShaderInjectData shader_injection : packoffset(c0);
}

#define RENODX_TONE_MAP_TYPE       shader_injection.tone_map_type  // 0 - Game HDR, 1 - SDR, 2 - RenoDX
#define RENODX_PEAK_WHITE_NITS     shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS  shader_injection.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS shader_injection.graphics_white_nits
#define RENODX_GAMMA_CORRECTION    shader_injection.gamma_correction  // 0 - Off, 1 - 2.2
#define CUSTOM_HIGHLIGHT_COLOR     shader_injection.highlight_color

#include "../../shaders/renodx.hlsl"

#endif

#endif  // SRC_GAMES_NEVERNESSTOEVERNESS_SHARED_H_

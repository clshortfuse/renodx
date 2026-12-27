// SPDX-License-Identifier: MIT
#ifndef SRC_GAMES_NORESTFORTHEWICKED_SHARED_H_
#define SRC_GAMES_NORESTFORTHEWICKED_SHARED_H_

struct ShaderInjectData {
  float peak_white_nits;
  float game_nits;
  float ui_nits;
  float tone_map_type;
  float exposure;
  float highlights;
  float shadows;
  float contrast;
  float saturation;
  float highlight_saturation;
  float blowout;
  float flare;
  float highlight_protection;
};

#ifndef __cplusplus
cbuffer injected_buffer : register(b13, space50) {
  ShaderInjectData shader_injection : packoffset(c0);
}

#define RENODX_PEAK_WHITE_NITS shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS shader_injection.game_nits
#define RENODX_GRAPHICS_WHITE_NITS shader_injection.ui_nits
#define RENODX_TONE_MAP_TYPE shader_injection.tone_map_type
#define RENODX_TONE_MAP_EXPOSURE shader_injection.exposure
#define RENODX_TONE_MAP_HIGHLIGHTS shader_injection.highlights
#define RENODX_TONE_MAP_SHADOWS shader_injection.shadows
#define RENODX_TONE_MAP_CONTRAST shader_injection.contrast
#define RENODX_TONE_MAP_SATURATION shader_injection.saturation
#define RENODX_TONE_MAP_HIGHLIGHT_SATURATION shader_injection.highlight_saturation
#define RENODX_TONE_MAP_BLOWOUT shader_injection.blowout
#define RENODX_TONE_MAP_FLARE shader_injection.flare
#define RENODX_RENO_DRT_TONE_MAP_METHOD renodx::tonemap::renodrt::config::tone_map_method::NEUTWO
#define RENODX_RENO_DRT_SCALING_METHOD renodx::tonemap::renodrt::config::scaling_method::MAX_CHANNEL
#define RENODX_GAMMA_CORRECTION renodx::draw::GAMMA_CORRECTION_NONE

bool WickedDRTEnabled() {
  return RENODX_TONE_MAP_TYPE == 3.f && RENODX_PEAK_WHITE_NITS >= 300.f
         && RENODX_DIFFUSE_WHITE_NITS >= 48.f && RENODX_GRAPHICS_WHITE_NITS >= 48.f;
}
#endif
#endif

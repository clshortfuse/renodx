#ifndef SRC_GAMES_CRONOSTHENEWDAWN_SHARED_H_
#define SRC_GAMES_CRONOSTHENEWDAWN_SHARED_H_

/*
 * Copyright (C) 2026 Musa Haji
 * Modifications Copyright (C) 2026 TheCloud
 * SPDX-License-Identifier: MIT
 */

// Must be 32bit aligned
struct ShaderInjectData {
  float tone_map_type;
  float peak_white_nits;
  float diffuse_white_nits;
  float graphics_white_nits;

  float gamma_correction;
  float gamma_correction_ui;
  float custom_color_grade_strength;
  float tone_map_highlight_contrast;

  float tone_map_override_black_clip;
  float tone_map_exposure;
  float tone_map_highlights;
  float tone_map_shadows;

  float tone_map_contrast;
  float tone_map_saturation;
  float tone_map_highlight_saturation;
  float tone_map_blowout;

  float tone_map_flare;
  float shadow_color_offset_fix_type;
  float shadow_color_offset_brightness_bias;
  float shadow_color_offset_chrominance_restoration;

  float color_offset_midtones_highlights;
  float custom_random;
  float custom_grain_type;
  float custom_grain_strength;

  float custom_sharpness;
  float tone_map_midtones_drop;
  float custom_local_exposure_halo_reduction;
};

#define RENODX_TONE_MAP_TYPE_PSYCHOV 2.f

#ifndef __cplusplus

cbuffer cb13 : register(b13, space50) {
  ShaderInjectData shader_injection : packoffset(c0);
}

#define RENODX_TONE_MAP_TYPE                 shader_injection.tone_map_type  // 0 - Vanilla, 1 - Vanilla+, 2 - PsychoV35 Custom
#define RENODX_PEAK_WHITE_NITS               shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS            shader_injection.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS           shader_injection.graphics_white_nits
#define RENODX_GAMMA_CORRECTION              shader_injection.gamma_correction
#define RENODX_GAMMA_CORRECTION_UI           shader_injection.gamma_correction_ui
#define RENODX_TONE_MAP_OVERRIDE_BLACK_CLIP  shader_injection.tone_map_override_black_clip
#define RENODX_TONE_MAP_EXPOSURE             shader_injection.tone_map_exposure
#define RENODX_TONE_MAP_HIGHLIGHTS           shader_injection.tone_map_highlights
#define RENODX_TONE_MAP_SHADOWS              shader_injection.tone_map_shadows
#define RENODX_TONE_MAP_CONTRAST             shader_injection.tone_map_contrast
#define RENODX_TONE_MAP_SATURATION           shader_injection.tone_map_saturation
#define RENODX_TONE_MAP_HIGHLIGHT_SATURATION shader_injection.tone_map_highlight_saturation
#define RENODX_TONE_MAP_BLOWOUT              shader_injection.tone_map_blowout
#define RENODX_TONE_MAP_FLARE                shader_injection.tone_map_flare
#define RENODX_TONE_MAP_HIGHLIGHT_CONTRAST   shader_injection.tone_map_highlight_contrast  // PsychoV35 Custom only, 0.8 to 1.0
#define RENODX_TONE_MAP_MIDTONES_DROP        shader_injection.tone_map_midtones_drop       // PsychoV35 Custom only, in stops, 0 to 0.7
#define RENODX_COLOR_GRADE_STRENGTH          shader_injection.custom_color_grade_strength

#define CUSTOM_RANDOM         shader_injection.custom_random
#define CUSTOM_GRAIN_TYPE     shader_injection.custom_grain_type
#define CUSTOM_GRAIN_STRENGTH shader_injection.custom_grain_strength
#define CUSTOM_SHARPNESS      shader_injection.custom_sharpness

#define CUSTOM_LOCAL_EXPOSURE_HALO_REDUCTION shader_injection.custom_local_exposure_halo_reduction  // PsychoV35 Custom in HDR only, 0 - game, 1 - almost no halo

#define SHADOW_COLOR_OFFSET_FIX_TYPE                shader_injection.shadow_color_offset_fix_type  // 0 - Off, 1 - On
#define SHADOW_COLOR_OFFSET_BRIGHTNESS_BIAS         shader_injection.shadow_color_offset_brightness_bias
#define SHADOW_COLOR_OFFSET_CHROMINANCE_RESTORATION shader_injection.shadow_color_offset_chrominance_restoration
#define COLOR_OFFSET_MIDTONES_HIGHLIGHTS            shader_injection.color_offset_midtones_highlights

#include "../../shaders/renodx.hlsl"

#endif

#endif  // SRC_GAMES_CRONOSTHENEWDAWN_SHARED_H_

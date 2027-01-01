#ifndef SRC_DRAGONSDOGMA2_SHARED_H_
#define SRC_DRAGONSDOGMA2_SHARED_H_

#define RENODX_TONE_MAP_TYPE                   shader_injection.tone_map_type
#define RENODX_PEAK_WHITE_NITS                 shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS              shader_injection.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS             shader_injection.graphics_white_nits
#define RENODX_TONE_MAP_HUE_CORRECTION        shader_injection.tone_map_hue_correction
#define RENODX_GAMMA_CORRECTION                shader_injection.gamma_correction

#define SCENE_GRADE_SATURATION_CORRECTION      shader_injection.scene_grade_saturation_correction
#define SCENE_GRADE_BLOWOUT_RESTORATION        shader_injection.scene_grade_blowout_restoration

#define RENODX_TONE_MAP_EXPOSURE               shader_injection.tone_map_exposure
#define RENODX_TONE_MAP_HIGHLIGHTS             shader_injection.tone_map_highlights
#define RENODX_TONE_MAP_SHADOWS                shader_injection.tone_map_shadows
#define RENODX_TONE_MAP_CONTRAST               shader_injection.tone_map_contrast
#define RENODX_TONE_MAP_SATURATION             shader_injection.tone_map_saturation
#define RENODX_TONE_MAP_HIGHLIGHT_SATURATION   shader_injection.tone_map_highlight_saturation
#define RENODX_TONE_MAP_BLOWOUT                shader_injection.tone_map_blowout
#define RENODX_TONE_MAP_FLARE                  shader_injection.tone_map_flare

#define PSYCHO_EXPOSURE                        shader_injection.psycho_exposure
#define PSYCHO_HIGHLIGHTS                      shader_injection.psycho_highlights
#define PSYCHO_SHADOWS                         shader_injection.psycho_shadows
#define PSYCHO_CONTRAST                        shader_injection.psycho_contrast
#define PSYCHO_PURITY                          shader_injection.psycho_purity
#define PSYCHO_BLEACH                          shader_injection.psycho_bleach
#define PSYCHO_HUE_RESTORE                     shader_injection.psycho_hue_restore
#define PSYCHO_ADAPTATION_CONTRAST             shader_injection.psycho_adaptation_contrast
#define PSYCHO_CONE_RESPONSE                   shader_injection.psycho_cone_response

#define CUSTOM_FILM_GRAIN_TYPE                 shader_injection.custom_film_grain_type
#define CUSTOM_FILM_GRAIN_STRENGTH             shader_injection.custom_film_grain
#define CUSTOM_RANDOM                          shader_injection.custom_random
#define CUSTOM_VIGNETTE                        shader_injection.custom_vignette
#define CUSTOM_CHROMATIC_ABERRATION            shader_injection.custom_chromatic_aberration
#define CUSTOM_SHARPENING                      shader_injection.custom_sharpening
#define CUSTOM_GAMMA_CORRECTION_UI             shader_injection.custom_gamma_correction_ui
#define CUSTOM_UI_VISIBILITY                   shader_injection.custom_ui_visibility
#define IS_PRESET_OFF                          shader_injection.is_preset_off
#define CUSTOM_COLOR_TEMP                      shader_injection.custom_color_temp
#define CUSTOM_COLOR_TINT                      shader_injection.custom_color_tint
#define CUSTOM_BLOOM                           shader_injection.custom_bloom
#define CUSTOM_LENS_GHOST                      shader_injection.custom_lens_ghost
#define CUSTOM_LENS_DISTORTION                 shader_injection.custom_lens_distortion
#define CUSTOM_FOG_DENSITY                     shader_injection.custom_fog_density
#define CUSTOM_FOG_BRIGHTNESS                  shader_injection.custom_fog_brightness
#define CUSTOM_DISTANT_HAZE_DENSITY            shader_injection.custom_distant_haze_density
#define CUSTOM_DISTANT_HAZE_BRIGHTNESS         shader_injection.custom_distant_haze_brightness

//#define TONEMAP_UNDER_UI                      shader_injection.tonemap_under_ui

// Must be 32bit aligned
// Should be 4x32
struct ShaderInjectData {
  float peak_white_nits;
  float diffuse_white_nits;
  float graphics_white_nits;
  float tone_map_type;
  float tone_map_hue_correction;
  float gamma_correction;

  float scene_grade_saturation_correction;
  float scene_grade_blowout_restoration;

  float tone_map_exposure;
  float tone_map_highlights;
  float tone_map_shadows;
  float tone_map_contrast;
  float tone_map_saturation;
  float tone_map_highlight_saturation;
  float tone_map_adaptive_contrast;
  float tone_map_blowout;
  float tone_map_flare;

  float psycho_exposure;
  float psycho_highlights;
  float psycho_shadows;
  float psycho_contrast;
  float psycho_purity;
  float psycho_bleach;
  float psycho_hue_restore;
  float psycho_adaptation_contrast;
  float psycho_cone_response;

  float custom_film_grain_type;
  float custom_film_grain;
  float custom_random;
  float custom_vignette;
  float custom_chromatic_aberration;
  float custom_sharpening;
  float custom_gamma_correction_ui;
  float custom_ui_visibility;
  float is_preset_off;
  float custom_color_temp;
  float custom_color_tint;
  float custom_bloom;
  float custom_lens_ghost;
  float custom_lens_distortion;
  float custom_fog_density;
  float custom_fog_brightness;
  float custom_distant_haze_density;
  float custom_distant_haze_brightness;
};

#ifndef __cplusplus
#if ((__SHADER_TARGET_MAJOR == 5 && __SHADER_TARGET_MINOR >= 1) || __SHADER_TARGET_MAJOR >= 6)
cbuffer injectedBuffer : register(b13, space50) {
#elif (__SHADER_TARGET_MAJOR < 5) || ((__SHADER_TARGET_MAJOR == 5) && (__SHADER_TARGET_MINOR < 1))
cbuffer injectedBuffer : register(b13) {
#endif
  ShaderInjectData shader_injection : packoffset(c0);
}

#if (__SHADER_TARGET_MAJOR >= 6)
#pragma dxc diagnostic ignored "-Wparentheses-equality"
#endif

#include "../../shaders/renodx.hlsl"
#endif

#endif  // SRC_DRAGONSDOGMA2_SHARED_H_

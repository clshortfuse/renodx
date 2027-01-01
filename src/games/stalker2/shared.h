#ifndef SRC_GAMES_STALKER2_SHARED_H_
#define SRC_GAMES_STALKER2_SHARED_H_

#define ENABLE_SLIDERS   1
#define FIX_POST_PROCESS 2

// Tone map type values
#define RENODX_TONE_MAP_TYPE_VANILLA   0.f
#define RENODX_TONE_MAP_TYPE_UE_FILMIC 1.f
#define RENODX_TONE_MAP_TYPE_PRISM     2.f
#define RENODX_TONE_MAP_TYPE_RENODRT   3.f

#define RENODX_TONE_MAP_TYPE                  shader_injection.tone_map_type
#define RENODX_PEAK_WHITE_NITS                shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS             shader_injection.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS            shader_injection.graphics_white_nits
#define RENODX_GAMMA_CORRECTION               shader_injection.gamma_correction
#define RENODX_GAMMA_CORRECTION_UI            (shader_injection.gamma_correction_ui != 0.f ? 1.f : shader_injection.gamma_correction)
#define RENODX_GAMMA_CORRECTION_WORKING_SPACE shader_injection.gamma_correction_working_space
#define RENODX_TONE_MAP_EXPOSURE              shader_injection.tone_map_exposure
#define RENODX_TONE_MAP_HIGHLIGHTS            shader_injection.tone_map_highlights
#define RENODX_TONE_MAP_SHADOWS               shader_injection.tone_map_shadows
#define RENODX_TONE_MAP_CONTRAST              shader_injection.tone_map_contrast
#define RENODX_TONE_MAP_SATURATION            shader_injection.tone_map_saturation
#define RENODX_TONE_MAP_HIGHLIGHT_SATURATION  shader_injection.tone_map_highlight_saturation
#define RENODX_TONE_MAP_BLOWOUT               shader_injection.tone_map_blowout
#define RENODX_TONE_MAP_HIGHLIGHT_CONTRAST    shader_injection.tone_map_highlight_contrast
#define RENODX_TONE_MAP_SHADOW_CONTRAST       shader_injection.tone_map_shadow_contrast
#define RENODX_TONE_MAP_FLARE                 shader_injection.tone_map_flare
#define RENODX_TONE_MAP_ATTENUATION           shader_injection.tone_map_attenuation
#define CUSTOM_LUT_STRENGTH                   shader_injection.custom_lut_strength
#define CUSTOM_LUT_SCALING                    1.f
#define CUSTOM_LUT_SCALING_METHOD             0.f
#define CUSTOM_LUT_GAMUT_RESTORATION          1.f
#define CUSTOM_LUT_GAMUT_COMPRESSION_METHOD   1.f  // Adaptive D65

#define CUSTOM_RANDOM                   shader_injection.custom_random
#define CUSTOM_GRAIN_TYPE               shader_injection.custom_grain_type
#define CUSTOM_GRAIN_STRENGTH           shader_injection.custom_grain_strength
#define CUSTOM_SHARPNESS                shader_injection.custom_sharpness
#define CUSTOM_COLOR_TEMPERATURE        shader_injection.custom_color_temperature
#define CUSTOM_COLOR_TINT               shader_injection.custom_color_tint
#define CUSTOM_EXPOSURE_CAP             shader_injection.custom_exposure_cap
#define CUSTOM_LOCAL_EXPOSURE_HIGHLIGHTS shader_injection.custom_local_exposure_highlights
#define CUSTOM_LOCAL_EXPOSURE_SHADOWS   shader_injection.custom_local_exposure_shadows
#define CUSTOM_BLOOM                    shader_injection.custom_bloom
#define CUSTOM_VIGNETTE                 shader_injection.custom_vignette
#define TONEMAP_UNDER_UI                1.f
#define CUSTOM_HIDE_UI                  shader_injection.custom_hide_ui

#define RENODX_TONE_MAP_SCALING              shader_injection.tone_map_scaling
#define RENODX_TONE_MAP_HUE_RESTORE          0.5f
#define RENODX_TONE_MAP_HUE_CORRECTION       shader_injection.tone_map_hue_correction
#define RENODX_TONE_MAP_HUE_CORRECTION_PEAK  shader_injection.tone_map_hue_correction_peak
#define FORCE_BLUE_CORRECT                   1.f
#define BLEND_FACTOR                         shader_injection.blend_factor
#define RENODX_SAFE_LIMIT_WHITE_CLIP_ENABLED (shader_injection.safe_limit_white_clip != 0.f)
#define RENODX_NEUTRAL_COLOR_MAPPING         1

// Scaling mode values
#define RENODX_TONE_MAP_SCALING_AP1               0.f
#define RENODX_TONE_MAP_SCALING_LMS               1.f
#define CUSTOM_LUT_SCALING_METHOD_HUE_PRESERVING  0.f
#define CUSTOM_LUT_SCALING_METHOD_COLOR_RESTORING 1.f

#define OVERRIDE_BLACK_CLIP shader_injection.override_black_clip
#define PROCESSING_PATH     0.f  // Native HDR10

// Must be 32bit aligned
struct ShaderInjectData {
  float tone_map_type;
  float peak_white_nits;
  float diffuse_white_nits;
  float graphics_white_nits;
  float gamma_correction;
  float tone_map_exposure;
  float tone_map_highlights;
  float tone_map_shadows;
  float tone_map_contrast;
  float tone_map_highlight_contrast;
  float tone_map_shadow_contrast;
  float tone_map_saturation;
  float tone_map_highlight_saturation;
  float tone_map_blowout;
  float tone_map_flare;
  float tone_map_attenuation;
  float custom_lut_strength;
  float custom_random;
  float custom_grain_type;
  float custom_grain_strength;
  float custom_sharpness;
  float custom_color_temperature;
  float custom_color_tint;
  float custom_exposure_cap;
  float custom_local_exposure_highlights;
  float custom_local_exposure_shadows;
  float custom_bloom;
  float custom_vignette;
  float custom_hide_ui;
  float tone_map_scaling;
  float blend_factor;
  float gamma_correction_working_space;
  float safe_limit_white_clip;
  float tone_map_hue_correction;
  float tone_map_hue_correction_peak;
  float gamma_correction_ui;
  float override_black_clip;
};

#ifndef __cplusplus

#if ((__SHADER_TARGET_MAJOR == 5 && __SHADER_TARGET_MINOR >= 1) || __SHADER_TARGET_MAJOR >= 6)
cbuffer injected_buffer : register(b13, space50) {
#elif (__SHADER_TARGET_MAJOR < 5) || ((__SHADER_TARGET_MAJOR == 5) && (__SHADER_TARGET_MINOR < 1))
cbuffer injected_buffer : register(b13) {
#endif
  ShaderInjectData shader_injection : packoffset(c0);
}

#if (__SHADER_TARGET_MAJOR >= 6)
#pragma dxc diagnostic ignored "-Wparentheses-equality"
#endif

#include "../../shaders/renodx.hlsl"

#endif

#endif  // SRC_GAMES_STALKER2_SHARED_H_

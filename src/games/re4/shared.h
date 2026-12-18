#ifndef SRC_GAMES_RE4_SHARED_H_
#define SRC_GAMES_RE4_SHARED_H_

// Must be 32bit aligned
// Should be 4x32
struct ShaderInjectData {
  float peak_white_nits;
  float diffuse_white_nits;
  float graphics_white_nits;
  float color_grade_strength;

  float tone_map_type;
  float tone_map_exposure;
  float tone_map_highlights;
  float tone_map_shadows;

  float tone_map_contrast;
  float tone_map_saturation;
  float tone_map_highlight_saturation;
  float tone_map_blowout;

  float tone_map_flare;
  float tone_map_hue_correction;
  float gamma_correction;
  float tone_map_per_channel;
};

#ifndef __cplusplus
#if (__SHADER_TARGET_MAJOR == 3)

// RE4's pixel shaders use c0-c115 at most: c50-c53 are free in the shaders this mod replaces.
float4 shader_injection[4] : register(c50);

#define RENODX_PEAK_WHITE_NITS               shader_injection[0][0]
#define RENODX_DIFFUSE_WHITE_NITS            shader_injection[0][1]
#define RENODX_GRAPHICS_WHITE_NITS           shader_injection[0][2]
#define RENODX_COLOR_GRADE_STRENGTH          shader_injection[0][3]
#define RENODX_TONE_MAP_TYPE                 shader_injection[1][0]
#define RENODX_TONE_MAP_EXPOSURE             shader_injection[1][1]
#define RENODX_TONE_MAP_HIGHLIGHTS           shader_injection[1][2]
#define RENODX_TONE_MAP_SHADOWS              shader_injection[1][3]
#define RENODX_TONE_MAP_CONTRAST             shader_injection[2][0]
#define RENODX_TONE_MAP_SATURATION           shader_injection[2][1]
#define RENODX_TONE_MAP_HIGHLIGHT_SATURATION shader_injection[2][2]
#define RENODX_TONE_MAP_BLOWOUT              shader_injection[2][3]
#define RENODX_TONE_MAP_FLARE                shader_injection[3][0]
#define RENODX_TONE_MAP_HUE_CORRECTION       shader_injection[3][1]
#define RENODX_GAMMA_CORRECTION              shader_injection[3][2]
#define RENODX_TONE_MAP_PER_CHANNEL          shader_injection[3][3]

#else

cbuffer shader_injection : register(b13) {
  ShaderInjectData shader_injection : packoffset(c0);
}

#define RENODX_PEAK_WHITE_NITS               shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS            shader_injection.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS           shader_injection.graphics_white_nits
#define RENODX_COLOR_GRADE_STRENGTH          shader_injection.color_grade_strength
#define RENODX_TONE_MAP_TYPE                 shader_injection.tone_map_type
#define RENODX_TONE_MAP_EXPOSURE             shader_injection.tone_map_exposure
#define RENODX_TONE_MAP_HIGHLIGHTS           shader_injection.tone_map_highlights
#define RENODX_TONE_MAP_SHADOWS              shader_injection.tone_map_shadows
#define RENODX_TONE_MAP_CONTRAST             shader_injection.tone_map_contrast
#define RENODX_TONE_MAP_SATURATION           shader_injection.tone_map_saturation
#define RENODX_TONE_MAP_HIGHLIGHT_SATURATION shader_injection.tone_map_highlight_saturation
#define RENODX_TONE_MAP_BLOWOUT              shader_injection.tone_map_blowout
#define RENODX_TONE_MAP_FLARE                shader_injection.tone_map_flare
#define RENODX_TONE_MAP_HUE_CORRECTION       shader_injection.tone_map_hue_correction
#define RENODX_GAMMA_CORRECTION              shader_injection.gamma_correction
#define RENODX_TONE_MAP_PER_CHANNEL          shader_injection.tone_map_per_channel

#endif

#define RENODX_SWAP_CHAIN_ENCODING_COLOR_SPACE color::convert::COLOR_SPACE_BT709
#define RENODX_SWAP_CHAIN_ENCODING             renodx::draw::ENCODING_SCRGB

#include "../../shaders/renodx.hlsl"

// Color Expansion, applied in the swap chain pass on linear BT.709 output: reads the colour as BT.2020
// coordinates, which pushes saturated colours outward (greys stay grey), at the same luminance, weighted by
// saturation (full from 50%) so near-grey tones barely move. Earlier in the frame the game's own passes would drop
// the negative BT.709 values this creates.
float3 ExpandColor(float3 color, float amount) {
  float peak = max(color.r, max(color.g, color.b));
  if (amount <= 0.f || peak <= 1e-6f) return color;
  float saturation = saturate((peak - min(color.r, min(color.g, color.b))) / peak);
  float3 wide = renodx::color::bt709::from::BT2020(color);
  const float3 kWeights = float3(0.2126f, 0.7152f, 0.0722f);
  float y = dot(color, kWeights);
  float y_wide = dot(wide, kWeights);
  if (y_wide > 1e-6f) wide *= y / y_wide;
  // amount above 1 pushes past the BT.2020-coordinates colour; clamp to what an HDR display can show
  float3 expanded = lerp(color, wide, amount * saturate(saturation * 2.f));
  return renodx::color::bt709::clamp::BT2020(expanded);
}

#endif

#endif  // SRC_GAMES_RE4_SHARED_H_

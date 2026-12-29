#ifndef SRC_GAMES_CRONOSTHENEWDAWN_COMPOSITE_HLSLI_
#define SRC_GAMES_CRONOSTHENEWDAWN_COMPOSITE_HLSLI_

/*
 * Copyright (C) 2025 Ersh
 * Modifications Copyright (C) 2026 TheCloud
 * SPDX-License-Identifier: MIT
 */

#include "../shared.h"
#include "./lilium_rcas.hlsl"

float3 DecodeUI(float3 ui_color_gamma) {
  if (RENODX_GAMMA_CORRECTION_UI != 0.f) return renodx::color::gamma::DecodeSafe(ui_color_gamma);
  return renodx::color::srgb::DecodeSafe(ui_color_gamma);
}

float3 ApplyRCAS(float3 center_color, float2 texcoord, Texture2D<float4> scene_color_texture, SamplerState scene_color_sampler) {
  if (CUSTOM_SHARPNESS == 0.f) return center_color;  // Skip sharpening if amount is zero

  // scale input so diffuse white is at 1.0
  center_color *= RENODX_GRAPHICS_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS;
  return ApplyLiliumRCAS(center_color, texcoord, scene_color_texture, scene_color_sampler) * RENODX_DIFFUSE_WHITE_NITS / RENODX_GRAPHICS_WHITE_NITS;
}

bool HandleUICompositing(float4 ui_color_gamma, float4 scene_color_pq, out float4 output_color, Texture2D<float4> scene_color_texture, SamplerState scene_color_sampler, float2 texcoord) {
  output_color = 0.f;
  if (RENODX_TONE_MAP_TYPE == 0.f) return false;
  float ui_alpha = ui_color_gamma.a;

  float3 ui_color_linear = DecodeUI(ui_color_gamma.rgb);

  // linearize scene, normalize game brightness as a ratio of ui brightness
  float3 scene_color_linear = renodx::color::pq::DecodeSafe(scene_color_pq.rgb, RENODX_GRAPHICS_WHITE_NITS);

  scene_color_linear = ApplyRCAS(scene_color_linear, texcoord, scene_color_texture, scene_color_sampler);

  if (CUSTOM_GRAIN_TYPE != 0.f) {
    scene_color_linear = renodx::effects::ApplyFilmGrain(
        scene_color_linear,
        texcoord,
        CUSTOM_RANDOM,
        CUSTOM_GRAIN_STRENGTH * 0.03f,
        RENODX_DIFFUSE_WHITE_NITS / RENODX_GRAPHICS_WHITE_NITS,
        false,
        renodx::color::BT2020_TO_XYZ_MAT);
  }

  // Sharpening, grain and the photo mode filters can push the scene above peak. Scaling all channels by the highest one
  // brings it back without changing its hue.
  float scene_peak = RENODX_PEAK_WHITE_NITS / RENODX_GRAPHICS_WHITE_NITS;
  float scene_max_channel = max(scene_color_linear.r, max(scene_color_linear.g, scene_color_linear.b));
  if (scene_max_channel > scene_peak) scene_color_linear *= scene_peak / scene_max_channel;

  scene_color_linear = renodx::color::bt709::from::BT2020(scene_color_linear);

  ui_color_gamma.rgb = renodx::color::gamma::EncodeSafe(ui_color_linear.rgb);

  // blend in gamma
  float3 scene_color_gamma = renodx::color::gamma::EncodeSafe(scene_color_linear);

  float3 composited_color_gamma = ui_color_gamma.rgb + scene_color_gamma * (1.0 - ui_alpha);
  float3 composited_color_linear = renodx::color::gamma::DecodeSafe(composited_color_gamma);

  // return ui alpha for better FG support
  output_color.rgb = renodx::color::pq::EncodeSafe(renodx::color::bt2020::from::BT709(composited_color_linear), RENODX_GRAPHICS_WHITE_NITS);
  output_color.a = ui_alpha;

  return true;
}

bool HandleIntermediateCompositing(float4 ui_color_gamma, float4 scene_color_pq, out float4 output_color) {
  output_color = 0.f;
  if (RENODX_TONE_MAP_TYPE == 0.f) return false;
  float ui_alpha = ui_color_gamma.a;

  float3 ui_color_linear = DecodeUI(ui_color_gamma.rgb);

  // linearize scene, normalize brightness
  float3 scene_color_linear = renodx::color::pq::DecodeSafe(scene_color_pq.rgb, RENODX_GRAPHICS_WHITE_NITS);
  scene_color_linear = renodx::color::bt709::from::BT2020(scene_color_linear);

  // blend in gamma
  ui_color_gamma.rgb = renodx::color::gamma::EncodeSafe(ui_color_linear);
  float3 scene_color_gamma = renodx::color::gamma::EncodeSafe(scene_color_linear);
  float3 composited_color_gamma = ui_color_gamma.rgb + scene_color_gamma * (1.0 - ui_alpha);

  // back to linear BT.2020
  float3 composited_color_linear = renodx::color::gamma::DecodeSafe(composited_color_gamma);
  composited_color_linear = renodx::color::bt2020::from::BT709(composited_color_linear);
  composited_color_linear *= RENODX_GRAPHICS_WHITE_NITS / 80.f;  // shader originally divided by 80.f

  // The game blurs this image into an integer target, which clips each channel at 80 nits and turns warm lights yellow.
  // Scaling all channels by the highest one keeps their hue.
  float max_channel = max(composited_color_linear.r, max(composited_color_linear.g, composited_color_linear.b));
  if (max_channel > 1.f) composited_color_linear /= max_channel;

  output_color = float4(composited_color_linear, ui_alpha);

  return true;
}

#endif  // SRC_GAMES_CRONOSTHENEWDAWN_COMPOSITE_HLSLI_

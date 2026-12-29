#ifndef SRC_GAMES_CRONOSTHENEWDAWN_BLACK_FLOOR_FIX_HLSLI_
#define SRC_GAMES_CRONOSTHENEWDAWN_BLACK_FLOOR_FIX_HLSLI_

/*
 * Copyright (C) 2025 Ersh
 * Modifications Copyright (C) 2026 TheCloud
 * SPDX-License-Identifier: MIT
 */

#include "../shared.h"

namespace cronos {
namespace blackfloor {

// Black floor fix by Pumbo and Ersh: FixColorFade from Ersh's mod for this game, with its fixed amounts folded in. A plain sum
// of color and offset lifts black. Here, in Oklab, the offset keeps its tint and its lift fades out toward black. Linear
// BT.709 in and out.
float3 FixColorFade(float3 scene, float3 fade, float clamp_chrominance_loss = 0.f) {
  if (renodx::color::y::from::BT709(scene) <= renodx::math::FLT32_MIN) return scene;

  const float3 scene_oklab = renodx::color::oklab::from::BT709(scene);
  const float3 faded_oklab = renodx::color::oklab::from::BT709(scene + fade);

  // SHADOW_COLOR_OFFSET_BRIGHTNESS_BIAS: the higher, the closer to black the full lift reaches.
  const float lightness = lerp(scene_oklab.x, faded_oklab.x, saturate(SHADOW_COLOR_OFFSET_BRIGHTNESS_BIAS * scene_oklab.x));

  // The hue moves toward that of the sum, by how colorful the offset is.
  const float fade_max = max(abs(fade.x), max(abs(fade.y), abs(fade.z)));
  const float3 fade_oklab = renodx::color::oklab::from::BT709((fade_max != 0.f) ? (fade / fade_max) : fade);
  const float hue_strength = saturate(length(fade_oklab.yz) / sqrt(2.f));
  const float scene_chrominance = length(scene_oklab.yz);
  float2 ab = scene_oklab.yz;
  if (hue_strength != 0.f) {
    ab = lerp(ab, faded_oklab.yz, hue_strength);
    ab *= renodx::math::DivideSafe(scene_chrominance, length(ab), 1.f);
  }

  // The chrominance takes that of the sum; clamp_chrominance_loss gives back part of what is lost.
  float chrominance_scale = renodx::math::DivideSafe(length(faded_oklab.yz), scene_chrominance, 1.f);
  if (chrominance_scale < 1.f) chrominance_scale = lerp(chrominance_scale, 1.f, clamp_chrominance_loss);

  return renodx::color::bt709::from::OkLab(float3(lightness, ab * chrominance_scale));
}

}  // namespace blackfloor
}  // namespace cronos

#endif  // SRC_GAMES_CRONOSTHENEWDAWN_BLACK_FLOOR_FIX_HLSLI_

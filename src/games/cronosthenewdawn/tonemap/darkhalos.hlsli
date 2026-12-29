#ifndef SRC_GAMES_CRONOSTHENEWDAWN_DARKHALOS_HLSLI_
#define SRC_GAMES_CRONOSTHENEWDAWN_DARKHALOS_HLSLI_

/*
 * Copyright (C) 2026 TheCloud
 * SPDX-License-Identifier: MIT
 */

#include "../shared.h"

// Dark Halos, for the ten PostProcessTonemap versions the game can pick when its output is HDR. The versions seen in SDR and
// in the main menu are others, which are not replaced.
//
// Local exposure lifts dark areas and pushes bright ones up, by the brightness around the pixel. The game takes that
// brightness only from a blurred copy of the image (t5), so next to a dark shape the push fades and leaves a dark halo. The
// grid that follows the edges (t4) is filled but has no weight: the game sets cb0_033w, Unreal's Blurred Luminance Blend,
// to 1, where 0.4 to 0.6 is typical. Here the push can move to the grid. The lift stays on the blurred copy: on the grid it
// would make dark rooms brighter.
//
// All distances are in stops. distance: brightness around the pixel, over middle gray. blur_offset: how much of it comes from
// the blurred copy instead of the grid. detail: the pixel's own difference from it, after the game's detail strength.
float ApplyDarkHalos(
    float distance, float blur_offset, float detail,
    float highlight_contrast, float shadow_contrast, float highlight_threshold, float shadow_threshold) {
  const float lift = (distance > 0.f) ? 0.f : min(0.f, shadow_threshold + distance);
  const float push_distance = distance - blur_offset * CUSTOM_LOCAL_EXPOSURE_HALO_REDUCTION;
  // A small light in a dark area gets the lift too: the push adds only what goes beyond it.
  const float push = max(0.f, (push_distance - highlight_threshold) + lift);
  return exp2((detail - (lift + push)) + ((lift * shadow_contrast) + (push * highlight_contrast)));
}

#endif  // SRC_GAMES_CRONOSTHENEWDAWN_DARKHALOS_HLSLI_

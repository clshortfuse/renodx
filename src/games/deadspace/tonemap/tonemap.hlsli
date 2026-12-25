#ifndef SRC_GAMES_DEADSPACE_TONEMAP_TONEMAP_HLSLI_
#define SRC_GAMES_DEADSPACE_TONEMAP_TONEMAP_HLSLI_

#include "../common.hlsli"
#include "./aces.hlsli"

float3 ApplyToneMap(float3 untonemapped_ap1) {
  const float ACES_MIN = deadspace::aces::VANILLA_MIN_Y;
  const float ACES_MID = deadspace::aces::VANILLA_MID_Y;
  const float ACES_DIFFUSE = ACES_MID * 10.f;

  float diffuse_white = (OVERRIDE_GAME_BRIGHTNESS != 0.f) ? RENODX_DIFFUSE_WHITE_NITS : ACES_DIFFUSE;
  float odt_scale = ACES_DIFFUSE / diffuse_white;

  deadspace::aces::ODTConfig odt_config =
      deadspace::aces::CreateODTConfig(ACES_MIN * odt_scale, RENODX_PEAK_WHITE_NITS * odt_scale);

  float3 tonemapped_ap1 = deadspace::aces::ODTToneMap(untonemapped_ap1, odt_config);
  return max(0.f, tonemapped_ap1) * (diffuse_white / (ACES_DIFFUSE * deadspace::aces::VANILLA_MAX_Y));
}

#endif  // SRC_GAMES_DEADSPACE_TONEMAP_TONEMAP_HLSLI_

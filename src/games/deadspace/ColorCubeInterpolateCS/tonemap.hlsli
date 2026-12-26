#ifndef SRC_GAMES_DEADSPACE_COLORCUBEINTERPOLATECS_TONEMAP_HLSLI_
#define SRC_GAMES_DEADSPACE_COLORCUBEINTERPOLATECS_TONEMAP_HLSLI_

#include "../common.hlsli"
#include "./aces.hlsli"
#include "./photopic_drt.hlsli"

// Matched to Dead Space's vanilla midgray slope, shadow toe, and midtone chroma
// (slightly lower saturation than 1.0 because PhotopicDRT skips ACES RRT).
static const float PHOTOPIC_DRT_CONTRAST = deadspace::aces::VANILLA_MID_SLOPE;
static const float PHOTOPIC_DRT_SHADOWS = 0.85f;
static const float PHOTOPIC_DRT_SATURATION = 0.94f;
static const float PHOTOPIC_DRT_HIGHLIGHT_ROLLOFF = 1.5f;

// Applies Frostbite's GlobalPostProcessSettings user brightness transform in
// PQ space (cb0[6] = {x, 1/x, UserBrightnessAddScale, UserBrightnessMulScale}).
// At slider = 50 (UIBrightnessNorm = 0.5), CPU sets x = 1.0 and 1/x = 1.0,
// reducing the block to `color_pq * min(1.f, UserBrightnessMulScale)`.
float3 ApplyUserBrightness(float3 color_pq, float4 user_brightness) {
  if (TONE_MAP_TYPE == DEADSPACE_TONE_MAP_TYPE_VANILLA) {
    float3 adjusted = max(0.f, color_pq + (user_brightness.x - 1.f) * user_brightness.z);
    adjusted = exp2(user_brightness.y * log2(adjusted));
    return adjusted * min(1.f, user_brightness.x * user_brightness.w);
  }
  return color_pq * min(1.f, user_brightness.w);
}

float3 ApplyToneMap(float3 untonemapped_ap1) {
  const float ACES_MIN = deadspace::aces::VANILLA_MIN_Y;
  const float ACES_DIFFUSE = deadspace::aces::VANILLA_MID_Y * 10.f;

  float3 graded_ap1 = max(untonemapped_ap1, 0.f) * RENODX_TONE_MAP_EXPOSURE;

  // Per-channel AP1 log-normal grading matching PhotopicDRT, anchored at 0.18 midgray.
  float contrast = RENODX_TONE_MAP_CONTRAST;
  float highlight_delta = RENODX_TONE_MAP_HIGHLIGHTS - contrast;
  float shadow_delta = contrast * (RENODX_TONE_MAP_SHADOWS - 1.f);
  float flare = RENODX_TONE_MAP_FLARE;
  if (contrast != 1.f || highlight_delta != 0.f || shadow_delta != 0.f || flare > 0.f) {
    const bool3 pos = graded_ap1 > 0.f;
    float3 safe_ap1 = photopic_drt::internal::Select(
        pos, graded_ap1 * (1.f / deadspace::aces::ACES_MID_GRAY_IN), 1.f.xxx);
    float3 stops = log2(safe_ap1);

    float3 graded_stops = contrast * stops;
    [branch]
    if ((highlight_delta != 0.f && any(stops > 0.f)) || (shadow_delta != 0.f && any(stops < 0.f))) {
      float3 grade_ramp = photopic_drt::internal::LogNormalRampFromMean(
          abs(stops),
          photopic_drt::internal::GRADE_INV_MEAN_STOPS,
          photopic_drt::internal::GRADE_MEAN_STOPS,
          photopic_drt::internal::GRADE_LOG2_SCALE,
          photopic_drt::internal::GRADE_HALF_SIGMA);
      graded_stops += photopic_drt::internal::Select(stops >= 0.f, highlight_delta, shadow_delta) * grade_ramp;
    }
    [branch]
    if (flare > 0.f && any(stops < 0.f)) {
      float flare_mean = (3.f - 2.f * log2(flare)) * photopic_drt::internal::GRADE_MEAN_SCALE;
      graded_stops -= photopic_drt::internal::LogNormalRampFromMean(
          -stops,
          1.f / flare_mean,
          flare_mean,
          photopic_drt::internal::GRADE_LOG2_SCALE,
          photopic_drt::internal::GRADE_HALF_SIGMA);
    }
    graded_ap1 = photopic_drt::internal::Select(
        pos, exp2(graded_stops) * deadspace::aces::ACES_MID_GRAY_IN, 0.f.xxx);
  }

  float odt_scale = ACES_DIFFUSE / RENODX_DIFFUSE_WHITE_NITS;

  deadspace::aces::ODTConfig odt_config =
      deadspace::aces::CreateODTConfig(ACES_MIN * odt_scale, RENODX_PEAK_WHITE_NITS * odt_scale);

  float3 tonemapped_ap1 = max(0.f, deadspace::aces::ODTToneMap(graded_ap1, odt_config));

  // Cube-root opponent saturation in AP1 matching PhotopicDRT's chroma scaling.
  if (RENODX_TONE_MAP_SATURATION != 1.f) {
    float y = renodx::color::y::from::AP1(tonemapped_ap1);
    if (y > 0.f) {
      float3 cbrt_ap1 = photopic_drt::internal::Select(
          tonemapped_ap1 > 0.f, pow(max(tonemapped_ap1 / y, 0.f), 1.f / 3.f), 0.f.xxx);
      float3 v = max(1.f + RENODX_TONE_MAP_SATURATION * (cbrt_ap1 - 1.f), 0.f);
      float3 ps = v * v * v;
      float ps_y = renodx::color::y::from::AP1(ps);
      tonemapped_ap1 = (ps_y > 0.f) ? ((y / ps_y) * ps) : y.xxx;
    }
  }

  return tonemapped_ap1 * (RENODX_DIFFUSE_WHITE_NITS / (ACES_DIFFUSE * deadspace::aces::VANILLA_MAX_Y));
}

float3 ApplyPhotopicDRT(float3 untonemapped_ap0) {
  const float ACES_DIFFUSE = deadspace::aces::VANILLA_MID_Y * 10.f;

  photopic_drt::Config drt = photopic_drt::CreateConfig();
  drt.anchor_in = deadspace::aces::ACES_MID_GRAY_IN;
  drt.anchor_out = deadspace::aces::VANILLA_MID_Y / ACES_DIFFUSE;
  drt.peak = RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS;
  drt.exposure = RENODX_TONE_MAP_EXPOSURE;
  drt.contrast = PHOTOPIC_DRT_CONTRAST * RENODX_TONE_MAP_CONTRAST;
  drt.highlights = RENODX_TONE_MAP_HIGHLIGHTS;
  drt.shadows = PHOTOPIC_DRT_SHADOWS * RENODX_TONE_MAP_SHADOWS;
  drt.flare = RENODX_TONE_MAP_FLARE;
  drt.highlight_rolloff = PHOTOPIC_DRT_HIGHLIGHT_ROLLOFF;
  drt.white_clip = exp2(deadspace::aces::VANILLA_LOG2_CLIP_X);
  drt.saturation = PHOTOPIC_DRT_SATURATION * RENODX_TONE_MAP_SATURATION;
  drt.blowout = RENODX_TONE_MAP_BLOWOUT;
  drt.gamut_to_xyz = photopic_drt::gamut::BT2020;

  float3 untonemapped_ap1 = mul(renodx::color::AP0_TO_AP1_MAT, untonemapped_ap0);
  float3 tonemapped_ap1 = photopic_drt::ApplyAP1(untonemapped_ap1, drt);
  return tonemapped_ap1 * (RENODX_DIFFUSE_WHITE_NITS / deadspace::aces::VANILLA_MAX_Y);
}

#endif  // SRC_GAMES_DEADSPACE_COLORCUBEINTERPOLATECS_TONEMAP_HLSLI_

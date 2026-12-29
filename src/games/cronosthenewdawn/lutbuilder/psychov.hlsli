#ifndef SRC_GAMES_CRONOSTHENEWDAWN_PSYCHOV_HLSLI_
#define SRC_GAMES_CRONOSTHENEWDAWN_PSYCHOV_HLSLI_

/*
 * Copyright (C) 2026 TheCloud
 * SPDX-License-Identifier: MIT
 */

// "PsychoV35 Custom" tone mapper for the HDR10 LUT builders. Order:
//   1. ColorCorrectAll with the black floor fix, then the user grading. Very strong saturated lights, from red through magenta
//      and blue to cyan, are lowered in between.
//   2. PsychoV 35 (custom35.hlsli). The slope of the game's film curve sets its contrast, and the game's own look guides it:
//      hue from the vanilla SDR film tone map, with the yellow center it gives strong orange lights, saturation and
//      green-cyan hue from Vanilla+, shadows held down by the film toe. Strong colored lights are the exception: from red to
//      cyan they keep more saturation, and bright reds take the Vanilla+ hue.
//   3. The game's grade after the tone map and the SDR EOTF emulation, in the range they were made for: BT.709, 0 to 1. The
//      color is compressed into that range and expanded back afterwards. InverseGamma.y is skipped, as in Vanilla+.
//   4. Darker Midtones: lowers what lies between the deep shadows and diffuse white.
//   5. Fade overlay, clamp to peak, PQ.
// "Vanilla+" below is filmtonemap::ApplyExtended, the tone map of the other RenoDX option.

#include "../shared.h"
#include "./colorcorrectall.hlsli"
#include "./config.hlsli"
#include "./custom35.hlsli"
#include "./filmtonemap.hlsli"
#include "./usergrading.hlsli"

namespace unrealengine {
namespace lutbuilder {
namespace psychov {

static const float MID_GRAY = 0.18f;
static const float CLIP_POINT = 10000.f;   // cone signal, after the contrast, that reaches peak
static const float COMPRESSION = 1.5f;     // strength of the shoulder of the rolloff
static const float SHADOW_CONTRAST = 2.f;  // over 1 deepens the shadows; the film toe can take them lower
static const float FIT_POWER = 12.f;       // gamut fit: the higher, the closer to a hard clip at the gamut boundary

// Share of the saturation limit lifted on saturated reds, in dim and in bright light.
static const float RED_PURITY_DIM = 0.1f;
static const float RED_PURITY_BRIGHT = 0.75f;

// HDR10 output, BT.709 working space, BT.709 or BT.2020 output gamut. Anything else falls back to Vanilla+.
bool IsSupported(const OutputConfig output) {
  if (output.output_device != outputdevice::ACES_1000_NIT_ST2084 && output.output_device != outputdevice::ACES_2000_NIT_ST2084) return false;
  if (output.output_gamut != outputgamut::SRGB_D65 && output.output_gamut != outputgamut::BT2020_D65) return false;
  if (output.working_is_srgb == 0) return false;
  return true;
}

// Unreal's ExpandGamut, as in the vanilla LUT builder, plus a guard for luminance <= 0.
float3 ExpandGamut(float3 ap1, float expand_gamut) {
  float y = dot(ap1, float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  if (expand_gamut == 0.f || !(y > 0.f)) return ap1;
  float3 residual = ap1 / y - 1.f;
  float amount = (1.f - exp2(-4.f * dot(residual, residual))) * (1.f - exp2(-4.f * expand_gamut * y * y));
  float3 wide = float3(
      dot(float3(1.3704125881195068f, -0.3292922377586365f, -0.06368321925401688f), ap1),
      dot(float3(-0.08343357592821121f, 1.0970927476882935f, -0.010861365124583244f), ap1),
      dot(float3(-0.02579331398010254f, -0.09862580895423889f, 1.2036951780319214f), ap1));
  return ap1 + (wide - ap1) * amount;
}

// Log-log slope of the film curve at mid gray, blended by ToneCurveAmount.
float ComputeContrast(const FilmToneMapConfig film) {
  const float half_step = 0.005f;  // stops
  float low = filmtonemap::ApplyToneCurve(MID_GRAY * exp2(-half_step), film);
  float high = filmtonemap::ApplyToneCurve(MID_GRAY * exp2(half_step), film);
  if (!(low > 0.f) || !(high > 0.f)) return 1.f;
  float slope = (log2(high) - log2(low)) / (2.f * half_step);
  return 1.f + (slope - 1.f) * film.tone_curve_amount;
}

// PsychoV needs positive cones. A color with a cone at or below 0 moves toward the neutral of equal luminance until every
// cone is at least 1e-4 of that neutral.
float3 KeepConesPositive(float3 bt709) {
  float3 lms = mul(renodx::tonemap::psychov::CUSTOM_PSYCHO35_BT709_TO_LMS_MAT, bt709);
  if (lms.x > 0.f && lms.y > 0.f && lms.z > 0.f) return bt709;
  float yf = dot(renodx::tonemap::psychov::CUSTOM_PSYCHO35_YF_WEIGHTS, lms);
  if (!(yf > 0.f)) return 0.f.xxx;
  float3 neutral = renodx::tonemap::psychov::CUSTOM_PSYCHO35_D65_WHITE_LMS * (yf / renodx::tonemap::psychov::CUSTOM_PSYCHO35_D65_WHITE_YF);
  float3 direction = lms - neutral;
  float t = 1.f;
  [unroll]
  for (int cone = 0; cone < 3; ++cone) {
    if (direction[cone] < 0.f) t = min(t, (1.f - 1e-4f) * neutral[cone] / -direction[cone]);
  }
  return mul(renodx::tonemap::psychov::CUSTOM_PSYCHO35_LMS_TO_BT709_MAT, max(neutral + t * direction, 0.f));
}

// Cone response of the film curve, 1 at mid gray. custom35 reads it below mid gray only.
float3 FilmToe(float3 bt709, FilmToneMapConfig film) {
  if (RENODX_TONE_MAP_OVERRIDE_BLACK_CLIP != 0.f) film.black_clip = 0.f;  // as filmtonemap::ApplyExtended
  const float3 anchor = mul(renodx::tonemap::psychov::CUSTOM_PSYCHO35_BT709_TO_LMS_MAT, MID_GRAY.xxx);
  const float3 cone_ratio = mul(renodx::tonemap::psychov::CUSTOM_PSYCHO35_BT709_TO_LMS_MAT, bt709) / anchor;
  const float3 x = MID_GRAY * max(cone_ratio, 1e-30f);
  const float3 y = lerp(x, max(filmtonemap::ApplyToneCurve(x, film), 0.f), film.tone_curve_amount);
  const float3 y_anchor = lerp(MID_GRAY.xxx, max(filmtonemap::ApplyToneCurve(MID_GRAY.xxx, film), 0.f), film.tone_curve_amount);
  return select(cone_ratio > 0.f, y / y_anchor, 0.f);
}

bool IsFiniteAndLit(float3 bt709) {
  return all(isfinite(bt709)) && renodx::color::y::from::BT709(bt709) > 0.f;
}

// Luminance in stops over mid gray, 0 for anything darker.
float StopsOverMidGray(float3 bt709) {
  const float y = renodx::color::y::from::BT709(bt709);
  return (y > MID_GRAY) ? log2(y / MID_GRAY) : 0.f;
}

float WrapDegrees(float angle) {
  return angle - 360.f * floor(angle / 360.f);
}

// ICtCp hue, 0 to 360 degrees; 0 for a neutral, which has none.
float HueDegreesFromICtCp(float3 ictcp) {
  if (!(dot(ictcp.yz, ictcp.yz) > 1e-12f)) return 0.f;
  return WrapDegrees(degrees(atan2(ictcp.z, ictcp.y)));
}

float HueDegrees(float3 bt709) {
  return HueDegreesFromICtCp(renodx::tonemap::psychov::custom_psycho35_ICtCpFromBT709(bt709));
}

// Turns the ICtCp hue of a color up toward another hue, from pink to red to yellow, by limit degrees at most. Never down.
float3 RaiseHue(float3 bt709, float hue, float limit, float weight) {
  if (!(weight > 0.f)) return bt709;
  const float3 ictcp = renodx::tonemap::psychov::custom_psycho35_ICtCpFromBT709(bt709);
  if (!(dot(ictcp.yz, ictcp.yz) > 1e-12f)) return bt709;
  const float hue_delta = WrapDegrees(hue - HueDegreesFromICtCp(ictcp) + 180.f) - 180.f;
  const float turn = radians(weight * clamp(hue_delta, 0.f, limit));
  return renodx::tonemap::psychov::custom_psycho35_BT709FromICtCp(
      float3(ictcp.x, ictcp.y * cos(turn) - ictcp.z * sin(turn), ictcp.y * sin(turn) + ictcp.z * cos(turn)));
}

// Weight of saturated greens: full from 200 to 240 degrees, 0 below 165 and above 280. The saturation term keeps near
// neutrals, whose hue means nothing, at 0.
float SaturatedGreenWeight(float3 vanilla_plus_bt709) {
  if (!IsFiniteAndLit(vanilla_plus_bt709)) return 0.f;
  const float from_start = WrapDegrees(HueDegrees(vanilla_plus_bt709) - 165.f);
  const float hue_weight = smoothstep(0.f, 35.f, from_start) * (1.f - smoothstep(75.f, 115.f, from_start));
  return hue_weight * smoothstep(0.1f, 0.8f, renodx::tonemap::psychov::custom_psycho35_Saturation(vanilla_plus_bt709));
}

// The red sector is a hue term times a saturation term. The saturation term leaves neutrals and most skin out, and is checked
// before any hue is read.
float RedSaturationWeight(float3 bt709) {
  if (!IsFiniteAndLit(bt709)) return 0.f;
  return smoothstep(0.8f, 1.6f, renodx::tonemap::psychov::custom_psycho35_Saturation(bt709));
}

float RedHueWeight(float hue) {
  return smoothstep(80.f, 95.f, hue) * (1.f - smoothstep(114.f, 126.f, hue));
}

// The share follows the graded light, from mid gray to +2 stops: dim reds and halos stay close to Vanilla+, strong red
// lights stay red.
float RedPurityShare(float3 graded_bt709) {
  return lerp(RED_PURITY_DIM, RED_PURITY_BRIGHT, smoothstep(0.f, 2.f, StopsOverMidGray(graded_bt709)));
}

// Where the saturation limit is lifted: on a pure red light the limit puts green back, and the light turns coral.
// What the vanilla SDR tone map shows as orange or yellow, past 124 to 136 degrees, stays limited.
float RedPurityWeight(float3 vanilla_plus_bt709, float3 vanilla_sdr_bt709) {
  const float saturation_weight = RedSaturationWeight(vanilla_plus_bt709);
  if (!(saturation_weight > 0.f)) return 0.f;
  const float hue = HueDegrees(vanilla_plus_bt709);
  float weight = RedHueWeight(hue);
  if (weight > 0.f && IsFiniteAndLit(vanilla_sdr_bt709)) {
    float sdr_hue = HueDegrees(vanilla_sdr_bt709);
    if (sdr_hue > hue + 180.f) sdr_hue -= 360.f;  // pink and magenta: below the sector, not above it
    weight *= 1.f - smoothstep(124.f, 136.f, sdr_hue);
  }
  return weight * saturation_weight;
}

// The SDR look turns very bright red lights pink while it washes them out; with the saturation kept, that pink shows as
// fuchsia. The hue target of saturated reds moves to the Vanilla+ hue instead, only toward red and by 40 degrees at most.
// The saturation is read from the scene too, because Vanilla+ is already washed out at the center of the brightest lights.
float3 KeepRedHue(float3 hue_target_bt709, float3 vanilla_plus_bt709, float3 scene_bt709) {
  const float saturation_weight = max(RedSaturationWeight(vanilla_plus_bt709), RedSaturationWeight(scene_bt709));
  if (!(saturation_weight > 0.f) || !all(isfinite(hue_target_bt709))) return hue_target_bt709;
  if (!IsFiniteAndLit(vanilla_plus_bt709)) return hue_target_bt709;
  const float hue = HueDegrees(vanilla_plus_bt709);
  return RaiseHue(hue_target_bt709, hue, 40.f, RedHueWeight(hue) * saturation_weight);
}

// In SDR a strong orange light has a yellow center, because its red channel goes over 1 and the SDR output clips it. The hue
// target is not clipped, so in HDR the light would stay orange up to its center. From orange to yellow the target takes the
// hue it has once clipped, by 8 degrees at most. Where the clipped color is close to white its hue means nothing.
float3 KeepYellowCore(float3 hue_target_bt709) {
  if (!all(isfinite(hue_target_bt709)) || !any(hue_target_bt709 > 1.f)) return hue_target_bt709;
  const float3 clipped_ictcp = renodx::tonemap::psychov::custom_psycho35_ICtCpFromBT709(saturate(hue_target_bt709));
  const float hue = HueDegrees(hue_target_bt709);
  const float weight = smoothstep(128.f, 144.f, hue) * (1.f - smoothstep(165.f, 185.f, hue))
                       * smoothstep(0.f, 0.04f, length(clipped_ictcp.yz));
  return RaiseHue(hue_target_bt709, HueDegreesFromICtCp(clipped_ictcp), 8.f, weight);
}

// The hue of a light, read at one luminance, 0.72, so that it does not drift as the light gets stronger.
float LightHueDegrees(float3 bt709) {
  return HueDegrees(bt709 * (0.72f / renodx::color::y::from::BT709(bt709)));
}

// How far a color is from neutral: 0 while the lowest channel is over 40% of the highest, 1 when it is 0.
float StrongColorWeight(float3 bt709) {
  const float largest = max(bt709.r, max(bt709.g, bt709.b));
  const float smallest = max(min(bt709.r, min(bt709.g, bt709.b)), 0.f);
  return smoothstep(0.6f, 1.f, 1.f - smallest / largest);
}

// PsychoV takes a light near the peak of the display toward white in its curve, before the gamut fit. A saturated light that
// would end there is lowered first, by 4 stops at most, and keeps more color. The start follows peak over game brightness, as
// the curve does: +2 stops over mid gray at 800 and 203 nits, one more for each doubling, never below mid gray. Orange,
// yellow and green lights keep their color in custom35.hlsli instead. A pure BT.709 red is close to orange in hue and moves
// little; skin hardly moves, neutrals and pale skies not at all.
float StrongLightScale(float3 scene_bt709, float peak) {
  if (!all(isfinite(scene_bt709))) return 1.f;
  const float stops = StopsOverMidGray(scene_bt709) - max(2.f + log2(peak / (800.f / 203.f)), 0.f);
  if (!(stops > 0.f)) return 1.f;
  const float hue = LightHueDegrees(scene_bt709);
  const float orange_to_green = smoothstep(92.f, 120.f, hue) * (1.f - smoothstep(190.f, 270.f, hue));
  const float weight = StrongColorWeight(scene_bt709) * (1.f - orange_to_green);
  // The light keeps rising: its slope falls to about 0.24 over the first stop, then climbs back as the drop nears 4 stops.
  const float drop = 0.85f * ((stops < 1.f) ? 0.5f * stops * stops : stops - 0.5f);
  return exp2(-weight * 4.f * (1.f - exp(-drop / 4.f)));
}

// Strong cyan lights, which custom35.hlsli keeps more saturated. The hue is that of the scene: full from 240 to 268 degrees, 0
// below 215 and above 290. Azure and blue stay out: the SDR look turns them toward cyan, and more color would show it.
float CyanLightWeight(float3 scene_bt709) {
  if (!IsFiniteAndLit(scene_bt709)) return 0.f;
  const float hue = LightHueDegrees(scene_bt709);
  return StrongColorWeight(scene_bt709) * smoothstep(215.f, 240.f, hue) * (1.f - smoothstep(268.f, 290.f, hue));
}

// Darker midtones under the same lights. What lies between the deep shadows and diffuse white goes down, by
// RENODX_TONE_MAP_MIDTONES_DROP at most; from diffuse white up nothing changes, on any display. It is one factor for the
// whole color, after the tone map and the grade, so hue and saturation stay.
float3 DarkenMidtones(float3 color) {
  if (!(RENODX_TONE_MAP_MIDTONES_DROP > 0.f) || !all(isfinite(color))) return color;
  const float3 light = max(color, 0.f);
  const float strongest = max(light.r, max(light.g, light.b));
  if (!(strongest > 0.f)) return color;
  // Lights are told apart by a norm that leans on the strongest channel, as a red or blue light has little luminance; on
  // neutrals it is the luminance. Dividing by the strongest channel first keeps the fourth powers from underflowing.
  const float3 squared = (light / strongest) * (light / strongest);
  const float norm = strongest * sqrt(sqrt(renodx::color::y::from::BT709(squared * squared)));
  const float below_lights = 1.f - smoothstep(-2.5f, 0.f, log2(norm));
  const float above_shadows = smoothstep(-8.5f, -2.5f, log2(max(renodx::color::y::from::BT709(light), 1e-6f)));
  return color * exp2(-RENODX_TONE_MAP_MIDTONES_DROP * (below_lights * above_shadows));
}

float4 Apply(float3 ungraded_ap1, const Config config) {
  const float peak = RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS;
  const float rolloff_peak = max(peak, 0.2f);  // the rolloff needs a peak above mid gray

  float3 ap1 = ColorCorrectAll(ungraded_ap1, config.color_correction);
  const float strong_light_scale = StrongLightScale(renodx::color::bt709::from::AP1(ap1), rolloff_peak);
  ap1 *= strong_light_scale;

  // The hue guides are taken before the user grading and fade in from 4 to 2 stops below mid gray.
  const float3 scene_bt709 = renodx::color::bt709::from::AP1(ap1);
  const float scene_y = renodx::color::y::from::BT709(scene_bt709);
  float hue_weight = 0.f;
  if (scene_y > 0.f) hue_weight = smoothstep(-4.f, -2.f, log2(scene_y / MID_GRAY));

  float3 hue_target_bt709 = 0.f;
  float3 vanilla_plus_hue_bt709 = 0.f;
  if (hue_weight > 0.f) {
    float3 expanded_ap1 = ColorCorrectAll(ExpandGamut(ungraded_ap1, config.psychov.expand_gamut), config.color_correction);
    hue_target_bt709 = renodx::color::bt709::from::AP1(filmtonemap::ApplyVanilla(expanded_ap1 * strong_light_scale, config.film));
    hue_target_bt709 = KeepYellowCore(hue_target_bt709);
    vanilla_plus_hue_bt709 = renodx::color::bt709::from::AP1(filmtonemap::ApplyExtended(ap1, config.film));
  }

  // The slider goes from 1.0 to 0.8. Saturated greens always get 0.8.
  const float highlight_contrast = min(RENODX_TONE_MAP_HIGHLIGHT_CONTRAST, lerp(1.f, 0.8f, SaturatedGreenWeight(vanilla_plus_hue_bt709)));

  ap1 = ApplyUserGradingAP1(ap1, true);

  // The saturation limit brings PsychoV down to about the saturation of Vanilla+ on the same graded color, less so on
  // saturated reds and on lamps (lamp_weight below). Strong cyan lights are raised instead (cyan_weight).
  const float3 saturation_limit_bt709 = renodx::color::bt709::from::AP1(filmtonemap::ApplyExtended(ap1, config.film));
  const float3 graded_bt709 = renodx::color::bt709::from::AP1(ap1);
  const float saturation_limit_strength = 1.f - RedPurityShare(graded_bt709) * RedPurityWeight(saturation_limit_bt709, hue_target_bt709);
  if (hue_weight > 0.f) hue_target_bt709 = KeepRedHue(hue_target_bt709, vanilla_plus_hue_bt709, scene_bt709);

  const float3 input_bt709 = KeepConesPositive(graded_bt709);
  const float3 film_toe = FilmToe(input_bt709, config.film);
  const bool bt2020_output = config.output.output_gamut == outputgamut::BT2020_D65;
  const float graded_stops = StopsOverMidGray(graded_bt709);
  const float light_weight = smoothstep(1.f, 3.f, graded_stops);  // lit surfaces stay below it
  const float3 tonemapped = renodx::tonemap::psychov::custom_psychotm_test35(
      input_bt709,
      rolloff_peak,
      ComputeContrast(config.film),
      highlight_contrast,
      SHADOW_CONTRAST,
      MID_GRAY.xxx,
      bt2020_output,
      COMPRESSION,
      CLIP_POINT,
      FIT_POWER,
      hue_weight,
      hue_target_bt709,
      vanilla_plus_hue_bt709,
      saturation_limit_strength,
      saturation_limit_bt709,
      film_toe,
      light_weight,                                  // lamp_weight
      smoothstep(2.5f, 4.f, graded_stops),           // lamp_core
      light_weight * CyanLightWeight(scene_bt709));  // cyan_weight

  // The game's grade and the SDR EOTF emulation, on BT.709 colors from 0 to 1. The max channel scale always brings the color
  // below 1; the gamut needs compressing only for BT.2020 output, as PsychoV already fits the color to the output gamut.
  float gamut_scale = 1.f;
  float3 graded = tonemapped;
  if (bt2020_output) {
    gamut_scale = renodx::color::gamut::ComputeGamutCompressionScaleBT709AdaptiveD65(graded, 1.f.xxx);
    graded = renodx::color::gamut::GamutCompressBT709AdaptiveD65(graded, 1.f.xxx, gamut_scale);
  }
  const float max_channel_scale = renodx::tonemap::neutwo::ComputeMaxChannelScale(graded);
  graded *= max_channel_scale;
  graded = mad(mad(config.post_grade.mapping_polynomial.x, graded, config.post_grade.mapping_polynomial.y), graded, config.post_grade.mapping_polynomial.z);
  graded *= config.post_grade.color_scale;
  if (RENODX_GAMMA_CORRECTION != 0.f) graded = renodx::color::correct::GammaSafe(graded);
  graded /= max_channel_scale;
  if (bt2020_output) graded = renodx::color::gamut::GamutDecompressBT709AdaptiveD65(graded, 1.f.xxx, gamut_scale);
  graded = DarkenMidtones(graded);

  // The overlay fades the screen to a fixed color, so it stays outside the range compression: a full fade has to hide
  // every light. As in the game it blends linear colors, so before the SDR EOTF emulation.
  const float4 overlay = config.post_grade.overlay_color;
  if (overlay.a != 0.f) {
    if (RENODX_GAMMA_CORRECTION != 0.f) {
      graded = renodx::color::correct::GammaSafe(lerp(renodx::color::correct::GammaSafe(graded, true), overlay.rgb, overlay.a));
    } else {
      graded = lerp(graded, overlay.rgb, overlay.a);
    }
  }

  float3 output_color = bt2020_output ? renodx::color::bt2020::from::BT709(graded) : graded;
  output_color = renodx::color::pq::EncodeSafe(clamp(output_color, 0.f, peak), RENODX_DIFFUSE_WHITE_NITS);
  return float4(output_color * (1.f / 1.05f), 0.f);  // the game's tone map pass multiplies the LUT output by 1.05
}

}  // namespace psychov
}  // namespace lutbuilder
}  // namespace unrealengine

#endif  // SRC_GAMES_CRONOSTHENEWDAWN_PSYCHOV_HLSLI_

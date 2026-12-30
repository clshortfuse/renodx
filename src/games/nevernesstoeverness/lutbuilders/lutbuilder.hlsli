#ifndef SRC_GAMES_NEVERNESSTOEVERNESS_LUTBUILDERS_LUTBUILDER_HLSLI_
#define SRC_GAMES_NEVERNESSTOEVERNESS_LUTBUILDERS_LUTBUILDER_HLSLI_

#include "../shared.h"

namespace nte {

// OutputDevice 3 and 4 are the PQ outputs. Every other device keeps the original path.
bool UseCustomLut(int output_device) {
  return RENODX_TONE_MAP_TYPE != 0.f && (output_device == 3 || output_device == 4);
}

// Raises the vanilla SDR result to the relative luminance of the extended curve.
// The vanilla chromaticity is kept unless CUSTOM_HIGHLIGHT_COLOR asks for the extended one.
float3 ExtendHighlights(float3 vanilla_ap1, float3 extended_ap1) {
  if (RENODX_TONE_MAP_TYPE == 1.f) return vanilla_ap1;
  float scale = renodx::math::DivideSafe(
      renodx::color::y::from::AP1(extended_ap1),
      renodx::color::y::from::AP1(vanilla_ap1),
      1.f);
  return lerp(vanilla_ap1 * scale, extended_ap1, CUSTOM_HIGHLIGHT_COLOR);
}

// Unreal film curve (toe, log-linear section, shoulder), same form as the decompiled shaders.
float FilmCurve(float x, float slope, float toe, float shoulder, float black_clip, float white_clip) {
  float toe_width = (black_clip + 1.f) - toe;
  float shoulder_width = (white_clip + 1.f) - shoulder;
  float toe_match;
  if (toe > 0.8f) {
    toe_match = ((0.82f - toe) / slope) - 0.7447274923324585f;
  } else {
    float t = (black_clip + 0.18f) / toe_width;
    toe_match = -0.7447274923324585f - ((log2(t / (2.f - t)) * 0.3465735912322998f) * (toe_width / slope));
  }
  float straight_match = ((1.f - toe) / slope) - toe_match;
  float shoulder_match = (shoulder / slope) - straight_match;

  float log_x = log2(x) * 0.3010300099849701f;
  float straight = slope * (log_x + straight_match);
  float toe_curve = (log_x < toe_match)
                        ? ((toe_width * 2.f) / (exp2(((log_x - toe_match) * 1.4426950216293335f) * ((slope * -2.f) / toe_width)) + 1.f)) - black_clip
                        : straight;
  float shoulder_curve = (log_x > shoulder_match)
                             ? (white_clip + 1.f) - ((shoulder_width * 2.f) / (exp2(((log_x - shoulder_match) * 1.4426950216293335f) * ((slope * 2.f) / shoulder_width)) + 1.f))
                             : straight;
  float t = saturate((log_x - toe_match) / (shoulder_match - toe_match));
  if (shoulder_match < toe_match) t = 1.f - t;
  return lerp(toe_curve, shoulder_curve, t * t * (3.f - 2.f * t));
}

// Base LUT. The film curve has no segment that is straight in linear light, so it continues along its
// tangent from a fixed input. 0.5 sits close to the end of the Gran Turismo linear section at its common
// parameters, which keeps the two blended LUTs similar in highlights.
float3 ExtendFilmCurve(
    float3 curve_input_ap1, float3 curve_output_ap1, float3 vanilla_ap1,
    float slope, float toe, float shoulder, float black_clip, float white_clip) {
  static const float PIVOT = 0.5f;
  static const float DELTA = 0.005f;
  float pivot_output = FilmCurve(PIVOT, slope, toe, shoulder, black_clip, white_clip);
  float pivot_slope = (FilmCurve(PIVOT + DELTA, slope, toe, shoulder, black_clip, white_clip)
                       - FilmCurve(PIVOT - DELTA, slope, toe, shoulder, black_clip, white_clip))
                      / (2.f * DELTA);
  float3 extended = select(
      curve_input_ap1 > PIVOT,
      pivot_output + pivot_slope * (curve_input_ap1 - PIVOT),
      curve_output_ap1);
  // Same post-curve desaturation as the original shader.
  extended = max(0.f, lerp(renodx::color::y::from::AP1(extended), extended, 0.93f));
  return ExtendHighlights(vanilla_ap1, extended);
}

// Masked (character) LUT. The Gran Turismo curve is linear up to shoulder_start, so the extension
// continues that section instead of entering the shoulder.
float3 ExtendGranTurismoCurve(
    float3 curve_input_ap1, float3 vanilla_ap1,
    float contrast, float linear_start, float shoulder_start) {
  float3 extended = select(
      curve_input_ap1 > shoulder_start,
      linear_start + contrast * (curve_input_ap1 - linear_start),
      vanilla_ap1);
  return ExtendHighlights(vanilla_ap1, extended);
}

// Strip LUT variant: the SDR result has to pass through the strip LUT first, so the extension is applied
// afterwards as a working-space ratio. With CUSTOM_HIGHLIGHT_COLOR at 0 all channels get the same ratio.
float3 ComputeWorkingScale(float3 extended_ap1, float3 vanilla_ap1, float3x3 ap1_to_working) {
  float3 extended = max(0.f, mul(ap1_to_working, extended_ap1));
  float3 vanilla = mul(ap1_to_working, vanilla_ap1);
  float luminance_scale = renodx::math::DivideSafe(
      renodx::color::y::from::AP1(extended_ap1),
      renodx::color::y::from::AP1(vanilla_ap1),
      1.f);
  // Channels the vanilla result leaves near zero carry no usable ratio.
  return select(vanilla > 0.001f, extended / max(vanilla, 0.001f), luminance_scale);
}

// Graded linear working-space color to the PQ BT.2020 value the game stores in its HDR LUT.
float4 GenerateLutOutput(float3 color_working, float3x3 working_to_ap1, bool working_is_srgb) {
  float3 color_bt709 = working_is_srgb
                           ? color_working
                           : renodx::color::bt709::from::AP1(mul(working_to_ap1, color_working));

  if (RENODX_TONE_MAP_TYPE == 1.f) {
    color_bt709 = saturate(color_bt709);
  } else {
    float peak = max(1.f, RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS);
    if (RENODX_GAMMA_CORRECTION != 0.f) peak = renodx::color::correct::GammaSafe(peak, true);
    // 100 is the largest input the HDR LUT can address.
    color_bt709 = renodx::tonemap::neutwo::MaxChannel(color_bt709, peak, 100.f);
  }

  if (RENODX_GAMMA_CORRECTION != 0.f) color_bt709 = renodx::color::correct::GammaSafe(color_bt709);

  float3 color_pq = renodx::color::pq::EncodeSafe(
      renodx::color::bt2020::from::BT709(color_bt709), RENODX_DIFFUSE_WHITE_NITS);
  return float4(color_pq / 1.05f, 0.f);  // The tonemap pass multiplies by 1.05
}

}  // namespace nte

#endif  // SRC_GAMES_NEVERNESSTOEVERNESS_LUTBUILDERS_LUTBUILDER_HLSLI_

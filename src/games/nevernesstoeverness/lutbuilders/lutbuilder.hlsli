#ifndef SRC_GAMES_NEVERNESSTOEVERNESS_LUTBUILDERS_LUTBUILDER_HLSLI_
#define SRC_GAMES_NEVERNESSTOEVERNESS_LUTBUILDERS_LUTBUILDER_HLSLI_

#include "../shared.h"
#include "../../../shaders/tonemap/psychov/psychov39.hlsl"

namespace nte {

// OutputDevice 3 and 4 are the PQ outputs. Every other device keeps the original path.
bool UseCustomLut(int output_device) {
  return RENODX_TONE_MAP_TYPE != 0.f && (output_device == 3 || output_device == 4);
}

// True when Scene Grading weakens the game's own grade.
bool UseCustomSceneGrading(int output_device) {
  return UseCustomLut(output_device) && RENODX_COLOR_GRADE_STRENGTH != 1.f;
}

// Raises the vanilla SDR result to the relative luminance of the extended curve.
// The vanilla chromaticity is kept unless CUSTOM_HIGHLIGHT_COLOR asks for the extended one.
float3 ExtendHighlights(float3 vanilla_ap1, float3 extended_ap1) {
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
// User grading and peak mapping happen here so that every LUT blended in the frame gets the same transform.
float4 GenerateLutOutput(float3 color_working, float3x3 working_to_ap1, bool working_is_srgb) {
  static const float MID_GRAY = 0.18f;

  float3 color_bt709 = working_is_srgb
                           ? color_working
                           : renodx::color::bt709::from::AP1(mul(working_to_ap1, color_working));
  float display_peak = max(1.f, RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS);

  const bool use_psychov = RENODX_TONE_MAP_TYPE == 2.f;
  float peak = display_peak;
  if (RENODX_GAMMA_CORRECTION != 0.f) peak = renodx::color::correct::GammaSafe(peak, true, CUSTOM_DISPLAY_GAMMA);

  color_bt709 *= RENODX_TONE_MAP_EXPOSURE;
  const float y = max(0.f, renodx::color::y::from::BT709(color_bt709));
  // Per-channel rolloff: the hue shift and desaturation reference.
  const float3 per_channel_bt709 = renodx::color::bt709::from::AP1(
      renodx::tonemap::ReinhardPiecewise(renodx::color::ap1::from::BT709(color_bt709), 2.f, MID_GRAY));

  // Contrast, flare, highlights and shadows on relative luminance. PsychoV has its own version of these.
  if (!use_psychov && y > 0.f
      && (RENODX_TONE_MAP_CONTRAST != 1.f || RENODX_TONE_MAP_FLARE != 0.f
          || RENODX_TONE_MAP_HIGHLIGHTS != 1.f || RENODX_TONE_MAP_SHADOWS != 1.f)) {
    float ratio = y / MID_GRAY;
    const float flare = 0.10f * pow(RENODX_TONE_MAP_FLARE, 10.f);
    ratio = pow(ratio, RENODX_TONE_MAP_CONTRAST * ((ratio + flare) / ratio));

    if (RENODX_TONE_MAP_HIGHLIGHTS > 1.f) {
      ratio = max(ratio, lerp(ratio, pow(ratio, RENODX_TONE_MAP_HIGHLIGHTS), min(ratio * MID_GRAY, 10.f)));
    } else if (ratio > 1.f) {
      ratio = pow(ratio, RENODX_TONE_MAP_HIGHLIGHTS);
    }

    if (RENODX_TONE_MAP_SHADOWS != 1.f && ratio > 0.f) {
      const float change = max(
          0.f, MID_GRAY * MID_GRAY * (pow(ratio, -abs(RENODX_TONE_MAP_SHADOWS - 1.f)) - 1.f));
      ratio *= RENODX_TONE_MAP_SHADOWS > 1.f ? (1.f + change) : max(0.f, 1.f - change);
    }

    color_bt709 *= ratio * MID_GRAY / y;
  }

  const float hue_shift = use_psychov ? 0.f : RENODX_TONE_MAP_HUE_SHIFT;
  const float blowout = use_psychov ? 0.f : RENODX_TONE_MAP_BLOWOUT;
  if (hue_shift != 0.f || blowout != 0.f || RENODX_TONE_MAP_DECHROMA != 0.f
      || RENODX_TONE_MAP_HIGHLIGHT_SATURATION != 1.f || RENODX_TONE_MAP_SATURATION != 1.f) {
    float3 lab = renodx::color::oklab::from::BT709(color_bt709);
    const float2 reference_ab = renodx::color::oklab::from::BT709(per_channel_bt709).yz;

    // Hue moves toward the reference at constant OKLab chroma, then chroma moves separately.
    const float chroma = length(lab.yz);
    const float2 shifted_ab = lerp(lab.yz, reference_ab, hue_shift);
    lab.yz = shifted_ab * renodx::math::DivideSafe(
                 lerp(chroma, length(reference_ab), blowout), length(shifted_ab), 1.f);

    // 100 is the largest input the HDR LUT can address.
    const float highlight = saturate(y / 100.f);
    if (RENODX_TONE_MAP_DECHROMA != 0.f) {
      lab.yz *= 1.f - saturate(pow(max(highlight, 1e-6f), 1.f - RENODX_TONE_MAP_DECHROMA));
    }
    if (RENODX_TONE_MAP_HIGHLIGHT_SATURATION != 1.f) {
      const float falloff = pow(1.f - highlight, 100.f * abs(RENODX_TONE_MAP_HIGHLIGHT_SATURATION - 1.f));
      lab.yz *= RENODX_TONE_MAP_HIGHLIGHT_SATURATION > 1.f ? (2.f - falloff) : falloff;
    }
    lab.yz *= RENODX_TONE_MAP_SATURATION;

    color_bt709 = renodx::color::bt709::clamp::AP1(renodx::color::bt709::from::OkLab(lab));
  }

  if (use_psychov) {
    // PsychoV strengths are zero-based and act as (1 + strength), so the 0..2 sliders become 0.5x..2x.
    // A positive shadow strength darkens.
    color_bt709 = renodx::tonemap::psychov::PsychoV39(
        color_bt709,
        peak,
        1,                                                // gamut_compression_mode: BT.2020
        1.f,                                              // gamut_compression
        1.f,                                              // cone_response_exponent
        1.f,                                              // compression
        1.f,                                              // exposure, already applied
        0.5f * RENODX_TONE_MAP_FLARE * 0.031f,            // flare, up to the BT.709 OETF level
        exp2(RENODX_TONE_MAP_HIGHLIGHTS - 1.f) - 1.f,     // highlights
        exp2(1.f - RENODX_TONE_MAP_SHADOWS) - 1.f,        // shadows
        exp2(RENODX_TONE_MAP_CONTRAST - 1.f) - 1.f,       // midtones
        RENODX_TONE_MAP_BLOWOUT,                          // cone_bleach
        RENODX_TONE_MAP_HUE_SHIFT);                       // hue_clip_strength
  } else {
    // Grading can push values past the LUT's input range. A larger clip keeps those at the peak.
    color_bt709 = renodx::tonemap::neutwo::MaxChannel(
        color_bt709, peak, max(100.f, renodx::math::Max(color_bt709)));
  }

  if (RENODX_GAMMA_CORRECTION != 0.f) {
    color_bt709 = renodx::color::correct::GammaSafe(color_bt709, false, CUSTOM_DISPLAY_GAMMA);
  }

  // Gamma correction runs on BT.709 channels, so wide-gamut colors can land slightly above the peak.
  float3 color_pq = renodx::color::pq::EncodeSafe(
      min(renodx::color::bt2020::from::BT709(color_bt709), display_peak), RENODX_DIFFUSE_WHITE_NITS);
  return float4(color_pq / 1.05f, 0.f);  // The tonemap pass multiplies by 1.05
}

}  // namespace nte

#endif  // SRC_GAMES_NEVERNESSTOEVERNESS_LUTBUILDERS_LUTBUILDER_HLSLI_

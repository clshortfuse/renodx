// Copyright (c) 2026 OopyDoopy
// SPDX-License-Identifier: MIT
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#ifndef RENODX_MOD_PRISM_HLSL_
#define RENODX_MOD_PRISM_HLSL_
#define PRISM_VERSION_MAJOR 1
#define PRISM_VERSION_MINOR 1
#define PRISM_VERSION_PATCH 1

#include "./neutwo.hlsl"
#include "../math.hlsl"
#include "../color/rgb.hlsl"

// Prism tone mapping v1.1.1. This file is intended to live directly in a RenoDX mod folder.
// Public entry points accept and return linear BT.709.
//
// Primary authoring resolves the gamut hull, white point, primary controls,
// matrices, and XYZ Y basis before shader execution. The primary authoring tool
// resolves an inward inset and its inverse outset; the shader consumes the data.
//
// Recommended UI control layout:
//
// Color Grading section (in order):
//   - Exposure
//   - Highlight Intensity
//   - Highlight Definition
//   - Contrast
//   - Shadow Softness
//   - Shadow Brightness
//   - Deep Shadow (map percentage input as:
//       std::pow(std::clamp(value * 0.01f, 0.f, 1.f), 5.f);
//     to preserve low-end precision)
//   - Saturation
//   - Highlight Saturation
//
// Tone Mapper section:
//   - Input Gamut Conditioning (BT.709, Display P3, BT.2020; default: BT.709)
//   - Output Gamut Target (BT.709, Display P3, BT.2020; default: BT.709 for SDR, Display P3 for HDR)
//   - Attenuation

namespace renodx {
namespace tonemap {
namespace prism {

static const int CONTRAST_FUNCTION_ANCHORED = 0;
static const int CONTRAST_FUNCTION_POW = 1;
static const int SHOUDER_CINFINITY_ROLLOFF = 0;
static const int SHOULDER_CINFINITY_REINHARD = 1;
static const int GAMUT_TARGET_OFF = 0;
static const int GAMUT_TARGET_BT709 = 1;
static const int GAMUT_TARGET_P3 = 2;
static const int GAMUT_TARGET_BT2020 = 3;
static const int INPUT_GAMUT_OFF = 0;
static const int INPUT_GAMUT_CIE_LOCUS = 1;
static const int INPUT_GAMUT_BT709 = 2;
static const int INPUT_GAMUT_P3 = 3;
static const int INPUT_GAMUT_BT2020 = 4;

float3 BT709ToGamutTarget(float3 color, int mode);

// Override the complete formation data together when using custom primaries.
// PRISM_MATRICES_BEGIN
// Prism Default primaries: Filmic hue (+6/-2/0 deg), midpoint attenuation (75/85/78%).
#define PRISM_DEFAULT_INSET_LOW float3x3( \
  0.973350552f, 0.022717800f, 0.003931648f, \
  0.012119424f, 0.975147125f, 0.012733451f, \
  0.006223085f, 0.015837236f, 0.977939679f)
#define PRISM_DEFAULT_INSET_MID float3x3( \
  0.722870501f, 0.215897356f, 0.061232142f, \
  0.085309256f, 0.816556990f, 0.098133754f, \
  0.063217175f, 0.172480004f, 0.764302821f)
#define PRISM_DEFAULT_INSET_HIGH float3x3( \
  0.415864958f, 0.408929830f, 0.175205211f, \
  0.248168346f, 0.534817959f, 0.217013696f, \
  0.187437208f, 0.305461026f, 0.507101766f)
// PRISM_MATRICES_END

float3x3 Inverse3x3(float3x3 m) {
  const float3 a = cross(m[1], m[2]);
  const float3 b = cross(m[2], m[0]);
  const float3 c = cross(m[0], m[1]);
  const float det = dot(m[0], a);
  const float safe_det = det == 0.f ? 1e-9f : det;
  return transpose(float3x3(a, b, c)) * (1.f / safe_det);
}

float3x3 ResolveAttenuationInset(float3x3 inset_low, float3x3 inset_mid, float3x3 inset_high, float attenuation) {
  const float b = saturate(attenuation);
  if (b <= 0.5f) {
    const float t = b * 2.f;
    return lerp(inset_low, inset_mid, t * t);
  }
  return lerp(inset_mid, inset_high, (b - 0.5f) * 2.f);
}

struct Config {
  // Display and tonal reference values.
  float tone_map_peak;
  float3 anchor_in;
  float3 anchor_out;

  // Resolved formation data: outset is the inverse of inset.
  float3x3 inset_matrix;
  float3x3 outset_matrix;

  // Precomputed by the primary authoring tool or supplied by the integration.
  float3 y_weights;

  // Tone-map shoulder configuration.
  float cinfinite_rolloff_compression_strength;
  int contrast_function;

  // Grading controls.
  float highlight_intensity;
  float shadow_brightness;
  float contrast;
  float saturation;
  float highlight_saturation;
  float attenuation;
  float deep_shadow;
  float highlight_definition;
  float shadow_softness;

  int output_gamut_mode;
  float tone_map_white_clip;
  int shoulder_mode;
  bool gamut_expansion_guard;
  int input_gamut_mode;
};

namespace config {

// Supply all formation arguments together to override Prism Default primaries.
Config CreateResolved(
    float tone_map_peak,
    float3 anchor_in = 0.18f,
    float3 anchor_out = 0.18f,
    float3x3 inset_low = PRISM_DEFAULT_INSET_LOW,
    float3x3 inset_mid = PRISM_DEFAULT_INSET_MID,
    float3x3 inset_high = PRISM_DEFAULT_INSET_HIGH,
    float cinfinite_rolloff_compression_strength = 1.5f,
    int contrast_function = CONTRAST_FUNCTION_POW,
    float highlight_intensity = 1.f,
    float shadow_brightness = 1.f,
    float contrast = 1.f,
    float saturation = 1.f,
    float highlight_saturation = 1.f,
    float attenuation = 0.5f,
    float deep_shadow = 0.f,
    float highlight_definition = 1.f,
    float shadow_softness = 1.f,
    float tone_map_white_clip = 100.f,
    int shoulder_mode = SHOULDER_CINFINITY_REINHARD,
    // Clip to BT.709 (default) for SDR or Display P3 for HDR.
    int output_gamut_mode = GAMUT_TARGET_BT709,
    bool gamut_expansion_guard = true,
    int input_gamut_mode = INPUT_GAMUT_BT709) {
  const float3x3 resolved_inset = ResolveAttenuationInset(inset_low, inset_mid, inset_high, attenuation);
  const float3x3 resolved_outset = Inverse3x3(resolved_inset);
  const float3 resolved_y_weights = mul(float3(0.2126390059f, 0.7151686788f, 0.0721923154f), resolved_outset);
  const Config config = {
      tone_map_peak,
      anchor_in,
      anchor_out,
      resolved_inset,
      resolved_outset,
      resolved_y_weights,
      cinfinite_rolloff_compression_strength,
      contrast_function,
      highlight_intensity,
      shadow_brightness,
      contrast,
      saturation,
      highlight_saturation,
      attenuation,
      deep_shadow,
      highlight_definition,
      shadow_softness,
      output_gamut_mode,
      tone_map_white_clip,
      shoulder_mode,
      gamut_expansion_guard,
      input_gamut_mode
  };
  return config;
}

}  // namespace config

float ComputeCInfinityTransition(float position) {
  position = saturate(position);
  return 1.f / (1.f + exp2((1.f - 2.f * position) / (position * (1.f - position))));
}

float3 ComputeCInfinityTransition(float3 position) {
  position = saturate(position);
  return 1.f / (1.f + exp2((1.f - 2.f * position) / (position * (1.f - position))));
}

// XYZ Y of a color already expressed in the configured inset Prism basis.
float XYZY(float3 color, Config config) {
  return dot(color, config.y_weights);
}

// The authored white maps to equal formation RGB. Scale it to the requested Y.
float3 YNeutral(float y, Config config) {
  const float neutral = y / dot(config.y_weights, 1.f.xxx);
  return neutral.xxx;
}

// Scales the residual orthogonal to the XYZ Y functional.
// dot(result, y_weights) == dot(color, y_weights), apart from FP error.
float3 ApplyYChromaScale(float3 color, float chroma_scale, Config config) {
  const float y = XYZY(color, config);
  const float3 neutral = YNeutral(y, config);
  const float3 direction = color - neutral;
  // Outside the hull retain original chroma rather than abruptly applying
  // the full increase at the boundary.
  if (chroma_scale > 1.f && all(neutral >= 0.f.xxx)) {
    float boundary = 1e30f;
    [unroll] for (int i = 0; i < 3; ++i) {
      if (direction[i] < 0.f) boundary = min(boundary, neutral[i] / -direction[i]);
    }
    if (boundary < 1e29f) {
      const float headroom = max(boundary - 1.f, 0.f);
      chroma_scale = 1.f + (headroom > 0.f ? renodx::tonemap::Neutwo(chroma_scale - 1.f, headroom) : 0.f);
    }
  }
  if (chroma_scale > 1.f && config.output_gamut_mode != GAMUT_TARGET_OFF) {
    const float peak = max(config.tone_map_peak, 1e-6f);
    const float3 origin = BT709ToGamutTarget(mul(config.outset_matrix, neutral), config.output_gamut_mode);
    const float3 delta = BT709ToGamutTarget(mul(config.outset_matrix, direction), config.output_gamut_mode);
    if (all(origin >= 0.f)) {
      float boundary = 1e30f;
      [unroll] for (int i = 0; i < 3; ++i) {
        if (delta[i] < 0.f) boundary = min(boundary, origin[i] / -delta[i]);
        else if (delta[i] > 0.f) boundary = min(boundary, max(peak - origin[i], 0.f) / delta[i]);
      }
      chroma_scale = min(chroma_scale, max(1.f, boundary));
    }
  }
  return mad(direction, chroma_scale, neutral);
}

// Monotonic and C-infinity continuous anchored tonal grading.
//
// IMPORTANT:
// This function operates in the inset Prism basis.
float3 ApplyAnchoredTonalGrading(
    float3 color,
    float3 anchor_in = 0.18f,
    float3 anchor_out = 0.18f,
    float contrast = 1.f,
    float deep_shadow = 0.f,
    float highlight_definition = 1.f,
    float shadow_softness = 1.f,
    float highlight_intensity = 1.f,
    float shadow_brightness = 1.f,
    int contrast_function = CONTRAST_FUNCTION_POW) {
  [branch]
  if (contrast == 1.f
      && deep_shadow == 0.f
      && highlight_definition == 1.f
      && shadow_softness == 1.f
      && highlight_intensity == 1.f
      && shadow_brightness == 1.f
      && all(anchor_in == anchor_out)) {
    return color;
  }

  float3 ax = abs(color);
  float3 normalized = ax / anchor_in;
  float3 contrasted_normalized = normalized;

  if (contrast_function == CONTRAST_FUNCTION_POW) {
    float3 exponent = max(contrast, 0.f);
    [branch]
    if (deep_shadow > 0.f) {
      float3 shadow_distance = saturate(1.f - normalized);
      float3 flat_shadow_weight = exp2(-normalized / shadow_distance);
      exponent *= mad(flat_shadow_weight, deep_shadow / (normalized + deep_shadow), 1.f);
    }
    contrasted_normalized = pow(max(normalized, 1e-30f), exponent);
  } else {
    // Anchored contrast uses a bounded highlight response.
    [branch]
    if (contrast != 1.f || deep_shadow > 0.f) {
      float3 exponent = contrast;
      [branch]
      if (deep_shadow > 0.f) {
        float3 shadow_distance = saturate(1.f - normalized);
        float3 flat_shadow_weight = exp2(-normalized / shadow_distance);
        exponent *= mad(flat_shadow_weight, deep_shadow / (normalized + deep_shadow), 1.f);
      }
      float3 input_stops = log2(normalized);
      float3 highlight_stops = max(input_stops, 0.f);
      float3 output_highlight_stops = highlight_stops;
      [branch]
      if (contrast != 1.f) {
        float3 contrast_displacement = (contrast - 1.f) * highlight_stops;
        float3 displacement_magnitude = abs(contrast_displacement);
        output_highlight_stops += contrast_displacement
            / mad(displacement_magnitude, exp2(-1.f / displacement_magnitude), 1.f);
      }
      contrasted_normalized = exp2(mad(exponent, min(input_stops, 0.f), output_highlight_stops));
    }
  }

  // Broad highlight contrast.
  [branch]
  if (highlight_definition != 1.f) {
    float3 highlight_distance = max(contrasted_normalized - 1.f, 0.f);
    float3 highlight_distance_squared = highlight_distance * highlight_distance;
    float3 flat_highlight_distance =
        (1.f + highlight_distance_squared)
        * exp2(-1.f / highlight_distance_squared);

    contrasted_normalized +=
        highlight_distance
        * (pow(1.f + flat_highlight_distance, 0.5f * (highlight_definition - 1.f)) - 1.f);
  }

  // Broad shadow contrast.
  [branch]
  if (shadow_softness != 1.f) {
    float3 shadow_distance = saturate(1.f - contrasted_normalized);
    float3 shadow_distance_squared = shadow_distance * shadow_distance;
    float3 flat_shadow_distance =
        shadow_distance_squared
        * shadow_distance
        * exp2(1.f - 1.f / shadow_distance_squared);

    contrasted_normalized *=
        pow(1.f + flat_shadow_distance, shadow_softness - 1.f);
  }

  // Mirror offsets about the anchor:
  // start at one stop and reach full strength at eight stops.
  [branch]
  if (highlight_intensity != 1.f || shadow_brightness != 1.f) {
    float3 tonal_stops = log2(contrasted_normalized);
    float3 tonal_displacement = 0.f;

    [branch]
    if (highlight_intensity != 1.f) {
      float highlight_adjustment = highlight_intensity - 1.f;
      float highlight_displacement =
          highlight_adjustment * mad(1.5f, abs(highlight_adjustment), 0.5f);
      float3 highlight_weight =
          ComputeCInfinityTransition((tonal_stops - 1.f) / 7.f);
      tonal_displacement =
          mad(highlight_displacement, highlight_weight, tonal_displacement);
    }

    [branch]
    if (shadow_brightness != 1.f) {
      float shadow_adjustment = shadow_brightness - 1.f;
      float shadow_displacement =
          shadow_adjustment * mad(1.5f, abs(shadow_adjustment), 0.5f);
      float3 shadow_weight =
          ComputeCInfinityTransition((-1.f - tonal_stops) / 7.f);
      tonal_displacement =
          mad(shadow_displacement, shadow_weight, tonal_displacement);
    }

    contrasted_normalized *= exp2(tonal_displacement);
  }

  return renodx::math::CopySign(contrasted_normalized * anchor_out, color);
}

float3 ApplyAnchoredPowContrast(
    float3 color,
    float3 anchor_in,
    float3 anchor_out,
    float contrast,
    float deep_shadow = 0.f) {
  float3 normalized = color / max(anchor_in, renodx::math::FLT_MIN);
  float3 magnitude = abs(normalized);
  float3 exponent = max(contrast, 0.f);
  if (deep_shadow > 0.f) {
    float3 shadow_distance = saturate(1.f - magnitude);
    float3 weight = exp2(-magnitude / max(shadow_distance, 1e-9f));
    exponent *= 1.f + weight * deep_shadow / (magnitude + deep_shadow);
  }
  return sign(normalized) * pow(max(magnitude, 1e-30f), exponent) * anchor_out;
}

// White-clip C-infinity rolloff. At the endpoints use
// explicit branches to avoid zero/infinity indeterminacies.
float ApplyAnchoredCInfinityShoulder(float color, float peak, float anchor, float compression_strength, float white_clip) {
  const float magnitude = abs(color);
  peak = max(peak, anchor + 1e-6f);
  const float clip = max(white_clip, peak + max(peak * 1e-6f, 1e-6f));
  if (magnitude <= anchor) return color;
  if (magnitude >= clip) return sign(color) * peak;
  const float shoulder_range = peak - anchor;
  const float clip_range = clip - anchor;
  const float distance = magnitude - anchor;
  const float inverse_position = shoulder_range * (clip_range - distance) / ((clip - peak) * distance);
  const float weight = exp2(-inverse_position / max(compression_strength, 1.f));
  const float denominator = weight + inverse_position;
  const float transition = denominator > 0.f ? (distance / clip_range) * (weight / denominator) : 1.f;
  return sign(color) * mad(peak - clip, transition, magnitude);
}
float3 ApplyAnchoredCInfinityShoulder(float3 color, float peak, float3 anchor, float compression_strength, float white_clip) {
  return float3(ApplyAnchoredCInfinityShoulder(color.x, peak, anchor.x, compression_strength, white_clip),
                ApplyAnchoredCInfinityShoulder(color.y, peak, anchor.y, compression_strength, white_clip),
                ApplyAnchoredCInfinityShoulder(color.z, peak, anchor.z, compression_strength, white_clip));
}

// Reinhard core, smoothly joined to identity and a finite white-clip plateau.
float ApplyReinhardCInfinityShoulder(float color, float peak, float anchor, float white_clip) {
  const float magnitude = abs(color);
  peak = max(peak, anchor + 1e-6f);
  const float clip = max(white_clip, peak + max(peak * 1e-6f, 1e-6f));
  if (magnitude <= anchor) return color;
  if (magnitude >= clip) return sign(color) * peak;
  const float range = peak - anchor, length = clip - anchor, distance = magnitude - anchor;
  const float t = distance / length;
  const float q = log(2.f) * (2.f * t - 1.f) / (t * (1.f - t));
  const float log_warp = log(distance / range) + max(q, 0.f) + log(1.f + exp(-abs(q)));
  const float log_base = max(log_warp, 0.f) + log(1.f + exp(-abs(log_warp)));
  const float reinhard = range * (1.f - exp(-log_base));
  const float start_position = distance / min(range / 16.f, length * .25f);
  const float start = start_position >= 1.f ? 1.f : ComputeCInfinityTransition(start_position);
  return sign(color) * (anchor + lerp(distance, reinhard, start));
}
float3 ApplyReinhardCInfinityShoulder(float3 color, float peak, float3 anchor, float white_clip) {
  return float3(ApplyReinhardCInfinityShoulder(color.x, peak, anchor.x, white_clip),
                ApplyReinhardCInfinityShoulder(color.y, peak, anchor.y, white_clip),
                ApplyReinhardCInfinityShoulder(color.z, peak, anchor.z, white_clip));
}

// Post-shoulder chroma grading, driven by the original scene luminance.

float3 ApplyChromaScale(
    float3 color,
    float chroma_scale,
    Config config) {
  if (abs(chroma_scale - 1.f) <= 1e-5f) return color;

  return ApplyYChromaScale(color, chroma_scale, config);
}

// Compute highlight weight with smootherstep on anchor-relative XYZ luminance (Y).
// Start three quarters of a stop below the anchor; keep the full-strength point fixed.
float ComputePrismYHighlightRolloff(float3 color, Config config) {
  const float onset_offset = 0.75f;
  const float luminance = max(0.f, XYZY(color, config));
  const float anchor_luminance = max(XYZY(config.anchor_in, config), 0.000001f);
  const float relative_luminance = max(luminance / anchor_luminance, exp2(-onset_offset));
  const float position = saturate((log2(relative_luminance) + onset_offset) / (2.75f * log2(10.f) + onset_offset));
  return position * position * position
         * mad(position, mad(6.f, position, -15.f), 10.f);
}

float ComputeHighlightSaturationScale(float highlight_rolloff, Config config) {
  const float highlight_weight = highlight_rolloff * highlight_rolloff
                                 * mad(0.5f, highlight_rolloff, 0.5f);
  return mad(config.highlight_saturation - 1.f,
             highlight_weight * (2.f / 3.f),
             1.f);
}

float3 ApplyChromaGrading(float3 color, float highlight_rolloff, Config config) {
  const float amount = config.saturation * ComputeHighlightSaturationScale(highlight_rolloff, config);
  return ApplyChromaScale(color, amount, config);
}

// Smoothly limit gamut demand to one, avoiding cancellation near zero.
float GamutSmoothUnitLimit(float demand) {
  const float sharpness = 16.f;
  const float zero_offset = 1.f - log2(1.f + exp2(sharpness)) / sharpness;
  float near_zero = 0.f;
  if (!(demand >= 1e-3f)) {
    const float origin_slope = rcp(1.f + exp2(-sharpness));
    near_zero = demand * origin_slope
        * (1.f - 0.5f * sharpness * log(2.f) * (1.f - origin_slope) * demand)
        / (1.f - zero_offset);
    if (demand <= 1e-4f) return near_zero;
  }
  const float limited = 1.f
      - log2(1.f + exp2(sharpness * (1.f - demand))) / sharpness;
  const float mapped_demand = (limited - zero_offset) / (1.f - zero_offset);
  if (demand >= 1e-3f) return mapped_demand;
  const float transition_position = (demand - 1e-4f) / 9e-4f;
  const float transition = rcp(
      1.f + exp2((1.f - 2.f * transition_position)
                 / (transition_position * (1.f - transition_position))));
  return lerp(near_zero, mapped_demand, transition);
}

float3 BT709ToGamutTarget(float3 color, int mode) {
  if (mode == GAMUT_TARGET_P3) return mul(renodx::color::BT709_TO_DISPLAYP3_MAT, color);
  if (mode == GAMUT_TARGET_BT2020) return mul(renodx::color::BT709_TO_BT2020_MAT, color);
  return color;
}

float3 GamutTargetToBT709(float3 color, int mode) {
  if (mode == GAMUT_TARGET_P3) return mul(renodx::color::DISPLAYP3_TO_BT709_MAT, color);
  if (mode == GAMUT_TARGET_BT2020) return mul(renodx::color::BT2020_TO_BT709_MAT, color);
  return color;
}

float3 ApplyTonalGradingRaw(float3 color, Config config) {
  return ApplyAnchoredTonalGrading(
      color,
      config.anchor_in,
      config.anchor_out,
      config.contrast,
      config.deep_shadow,
      config.highlight_definition,
      config.shadow_softness,
      config.highlight_intensity,
      config.shadow_brightness,
      config.contrast_function);
}

float3 ApplyShoulder(float3 color, Config config) {
  if (config.shoulder_mode == SHOULDER_CINFINITY_REINHARD) {
    return ApplyReinhardCInfinityShoulder(color, config.tone_map_peak, config.anchor_out,
        config.tone_map_white_clip);
  }
  return ApplyAnchoredCInfinityShoulder(color, config.tone_map_peak, config.anchor_out,
      config.cinfinite_rolloff_compression_strength, config.tone_map_white_clip);
}

float3 ApplyGamutExpansionGuard(float3 target_rgb, float3 reference_lum, Config config) {
  if (!config.gamut_expansion_guard) return target_rgb;
  const float3 origin = BT709ToGamutTarget(mul(config.outset_matrix, reference_lum), config.output_gamut_mode);
  const float3 delta = BT709ToGamutTarget(mul(config.outset_matrix, target_rgb - reference_lum), config.output_gamut_mode);
  const float floor_eps = max(max(origin.x, max(origin.y, origin.z)), 1e-6f) * 1e-5f;
  float demand = 0.f;
  [unroll] for (int i = 0; i < 3; ++i) {
    if (delta[i] < 0.f) {
      demand = max(demand, -delta[i] / (max(origin[i], 0.f) + floor_eps));
    }
  }
  if (demand <= 0.f) return target_rgb;
  return lerp(reference_lum, target_rgb, GamutSmoothUnitLimit(demand) / demand);
}

// Apply only tonal grading, with the guard before the shoulder for split pipelines.
float3 ApplyGradingOnly(float3 color, Config config) {
  const float3 graded_rgb = ApplyTonalGradingRaw(color, config);
  if (!config.gamut_expansion_guard) return graded_rgb;
  const float y = XYZY(color, config);
  if (y <= 1e-9f) return graded_rgb;
  const float3 graded_lum = color * (ApplyTonalGradingRaw(y.xxx, config).x / y);
  return ApplyGamutExpansionGuard(graded_rgb, graded_lum, config);
}

// Tonal grading, shoulder, then chroma, all in the formation basis.
float3 ApplyWithShoulder(float3 color, Config config) {
  const float highlight_rolloff = ComputePrismYHighlightRolloff(color, config);
  const float3 shouldered_rgb = ApplyShoulder(ApplyTonalGradingRaw(color, config), config);
  float3 guarded = shouldered_rgb;
  if (config.gamut_expansion_guard) {
    const float y = XYZY(color, config);
    if (y > 1e-9f) {
      const float3 graded_lum = color * (ApplyTonalGradingRaw(y.xxx, config).x / y);
      guarded = ApplyGamutExpansionGuard(shouldered_rgb, ApplyShoulder(graded_lum, config), config);
    }
  }
  return ApplyChromaGrading(guarded, highlight_rolloff, config);
}

float3 Apply(float3 color, Config config) {
  return ApplyWithShoulder(color, config);
}

float3 ConditionInputGamut(float3 bt709, Config config) {
  if (config.input_gamut_mode == INPUT_GAMUT_OFF) return bt709;
  static const float3 kBT709Y = float3(0.2126390059f, 0.7151686788f, 0.0721923154f);
  const float y = dot(bt709, kBT709Y);
  if (y <= 0.f) return 0.f;
  if (config.input_gamut_mode == INPUT_GAMUT_CIE_LOCUS) {
    static const float3x3 kBT709ToXYZ = float3x3(
        0.4123907993f, 0.3575843394f, 0.1804807884f,
        0.2126390059f, 0.7151686788f, 0.0721923154f,
        0.0193308187f, 0.1191947798f, 0.9505321522f);
    static const float3 kCieLocusNormals[25] = {
    float3(1.07748291, .00981379, -.03114051),
    float3(1.09810637, .07527688, -.10924910),
    float3(1.03502796, .18294270, -.15305999),
    float3(.91046561, .30881498, -.15992946),
    float3(.79799822, .40449214, -.14962868),
    float3(.67213360, .50864204, -.13541560),
    float3(.56187122, .59593166, -.11933756),
    float3(.56148962, .59622233, -.11927142),
    float3(.40781343, .70961735, -.08927537),
    float3(.06267833, .96111680, -.01899789),
    float3(-.33196076, 1.24711291, .06280766),
    float3(-.49225580, 1.36321273, .09609657),
    float3(0.0, 0.0, .91822495),
    float3(.00121746, -.00295193, .91987297),
    float3(.00124048, -.00298315, .91988155),
    float3(.00759785, -.00807105, .91900510),
    float3(.02801644, -.02024436, .91236298),
    float3(.08454220, -.04463241, .88542483),
    float3(.18201353, -.07304266, .82644545),
    float3(.26849517, -.08896964, .76559467),
    float3(.31617891, -.09642303, .73082342),
    float3(.47086232, -.10889139, .60727496),
    float3(.70881399, -.10701674, .39788549),
    float3(.90426687, -.08060544, .20305594),
    float3(1.02142474, -.03845388, .06210386)
    };
    const float3 xyz = mul(kBT709ToXYZ, bt709);
    float t = 1.f;
    for (int i = 0; i < 25; i++) {
      const float d = dot(kCieLocusNormals[i], xyz);
      if (d < 0.f) t = min(t, y / (y - d));
    }
    return lerp(y.xxx, bt709, t);
  }
  const int target_mode = config.input_gamut_mode - INPUT_GAMUT_BT709 + GAMUT_TARGET_BT709;
  const float3 clamped = GamutTargetToBT709(max(BT709ToGamutTarget(bt709, target_mode), 0.f), target_mode);
  const float y_clamped = dot(clamped, kBT709Y);
  return y_clamped > 0.f ? clamped * (y / y_clamped) : 0.f;
}

// Public BT.709 -> formation -> grade -> tone map -> output BT.709 path.
//
// Matrices follow RenoDX's convention:
//   formation = mul(inset_matrix, bt709);
//   bt709     = mul(outset_matrix, formation);
//
// outset_matrix is the inverse of inset_matrix.
//
// The output gamut target defaults to BT.709; the return value is linear BT.709.
float3 BT709(float3 bt709, Config config) {
  bt709 = ConditionInputGamut(bt709, config);
  float3 color = mul(config.inset_matrix, bt709);
  color = ApplyWithShoulder(color, config);
  const float3 bt709_output = mul(config.outset_matrix, color);
  if (config.output_gamut_mode == GAMUT_TARGET_OFF) return renodx::math::ZeroNaN(bt709_output);
  const float3 target = BT709ToGamutTarget(bt709_output, config.output_gamut_mode);
  const float3 output709 = GamutTargetToBT709(clamp(target, 0.f, max(config.tone_map_peak, 1e-6f)), config.output_gamut_mode);
  return output709;
}


}  // namespace prism
}  // namespace tonemap
}  // namespace renodx

#endif  // RENODX_MOD_PRISM_HLSL_

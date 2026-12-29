#ifndef PSYCHOV_CUSTOMTEST35_HLSLI_
#define PSYCHOV_CUSTOMTEST35_HLSLI_

/*
 * Copyright (C) 2026 Carlos Lopez
 * Modifications Copyright (C) 2026 Musa Haji
 * Modifications Copyright (C) 2026 TheCloud
 * SPDX-License-Identifier: MIT
 */

// PsychoV 35 by ShortFuse, in Musa's custom version, with only the options this mod uses: the others (exposure, flare,
// highlights, shadows, purity, SDR EOTF emulation, human gamut conditioning, the other gamut fits) are left out.
// Added for Cronos, as the last nine parameters of custom_psychotm_test35: hue target, saturation limit, film toe, lamps and
// cyan lights. Lamps and cyan lights are exceptions to the saturation limit, so they do nothing without it.
// Input and output: linear BT.709, D65, 1.0 = diffuse white. Values outside 0 to 1 are kept.

#include "../shared.h"

namespace renodx {
namespace tonemap {
namespace psychov {

// BT.709/BT.2020 D65 transport and the Stockman-CVRL two-degree XYZ fit.
static const float3x3 CUSTOM_PSYCHO35_BT709_TO_XYZ = float3x3(
    .4123907993f, .3575843394f, .1804807884f,
    .2126390059f, .7151686788f, .0721923154f,
    .0193308187f, .1191947798f, .9505321522f);
static const float3x3 CUSTOM_PSYCHO35_XYZ_TO_BT709 = float3x3(
    3.2409699419f, -1.5373831776f, -.4986107603f,
    -.9692436363f, 1.8759675015f, .0415550574f,
    .0556300797f, -.2039769589f, 1.0569715142f);
static const float3x3 CUSTOM_PSYCHO35_BT2020_TO_XYZ = float3x3(
    .6369580483f, .1446169036f, .1688809752f,
    .2627002120f, .6779980715f, .0593017165f,
    .0000000000f, .0280726930f, 1.0609850577f);
static const float3x3 CUSTOM_PSYCHO35_XYZ_TO_BT2020 = float3x3(
    1.7166511880f, -.3556707838f, -.2533662814f,
    -.6666843518f, 1.6164812366f, .0157685458f,
    .0176398574f, -.0427706133f, .9421031212f);
static const float3x3 CUSTOM_PSYCHO35_XYZ_TO_LMS = float3x3(
    .2670502842655792f, .8471990148492798f, -.03470416612462053f,
    -.38706882411220156f, 1.165429935890458f, .10302286696614202f,
    .026727793989083093f, -.02729131667566509f, .5333267257603284f);
static const float3x3 CUSTOM_PSYCHO35_LMS_TO_XYZ = transpose(float3x3(
                                                       cross(CUSTOM_PSYCHO35_XYZ_TO_LMS[1], CUSTOM_PSYCHO35_XYZ_TO_LMS[2]),
                                                       cross(CUSTOM_PSYCHO35_XYZ_TO_LMS[2], CUSTOM_PSYCHO35_XYZ_TO_LMS[0]),
                                                       cross(CUSTOM_PSYCHO35_XYZ_TO_LMS[0], CUSTOM_PSYCHO35_XYZ_TO_LMS[1])))
                                                   / dot(CUSTOM_PSYCHO35_XYZ_TO_LMS[0], cross(CUSTOM_PSYCHO35_XYZ_TO_LMS[1], CUSTOM_PSYCHO35_XYZ_TO_LMS[2]));
static const float3x3 CUSTOM_PSYCHO35_BT709_TO_LMS_MAT = mul(CUSTOM_PSYCHO35_XYZ_TO_LMS, CUSTOM_PSYCHO35_BT709_TO_XYZ);
static const float3x3 CUSTOM_PSYCHO35_LMS_TO_BT709_MAT = mul(CUSTOM_PSYCHO35_XYZ_TO_BT709, CUSTOM_PSYCHO35_LMS_TO_XYZ);
static const float3x3 CUSTOM_PSYCHO35_LMS_TO_BT2020_MAT = mul(CUSTOM_PSYCHO35_XYZ_TO_BT2020, CUSTOM_PSYCHO35_LMS_TO_XYZ);
static const float3x3 CUSTOM_PSYCHO35_BT2020_TO_BT709_MAT = mul(CUSTOM_PSYCHO35_XYZ_TO_BT709, CUSTOM_PSYCHO35_BT2020_TO_XYZ);
static const float3 CUSTOM_PSYCHO35_YF_WEIGHTS = float3(.68990272f, .34832189f, 0.f);
static const float3 CUSTOM_PSYCHO35_D65_WHITE_LMS = mul(CUSTOM_PSYCHO35_BT709_TO_LMS_MAT, 1.f.xxx);
static const float CUSTOM_PSYCHO35_D65_WHITE_YF = dot(CUSTOM_PSYCHO35_YF_WEIGHTS, CUSTOM_PSYCHO35_D65_WHITE_LMS);

// Preserve an exact mean for equal-component vectors.
float custom_psycho35_Mean(float3 value) {
  return value.x + ((value.y - value.x) + (value.z - value.x)) / 3.f;
}

// A residual from the mean, in cones relative to white, as a displacement in linear BT.709 or BT.2020.
float3 custom_psycho35_TargetResidual(float3 normalized_lms, bool bt2020_target) {
  float3 physical_lms = normalized_lms * CUSTOM_PSYCHO35_D65_WHITE_LMS;
  return bt2020_target ? mul(CUSTOM_PSYCHO35_LMS_TO_BT2020_MAT, physical_lms)
                       : mul(CUSTOM_PSYCHO35_LMS_TO_BT709_MAT, physical_lms);
}

// BT.2100 ICtCp of linear BT.709 colors, 1.0 = 203 nits. PQ keeps the sign of negative LMS values.
static const float3x3 CUSTOM_PSYCHO35_BT709_TO_BT2020_MAT = mul(CUSTOM_PSYCHO35_XYZ_TO_BT2020, CUSTOM_PSYCHO35_BT709_TO_XYZ);
static const float3x3 CUSTOM_PSYCHO35_BT2020_TO_ICTCP_LMS_MAT = float3x3(
                                                                    1688.f, 2146.f, 262.f,
                                                                    683.f, 2951.f, 462.f,
                                                                    99.f, 309.f, 3688.f)
                                                                / 4096.f;
static const float3x3 CUSTOM_PSYCHO35_ICTCP_LMS_TO_BT2020_MAT = float3x3(
    3.436606694f, -2.506452119f, 0.06984542432f,
    -0.7913295556f, 1.983600452f, -0.1922708962f,
    -0.02594989969f, -0.09891371471f, 1.124863614f);
static const float3x3 CUSTOM_PSYCHO35_PQ_LMS_TO_ICTCP_MAT = float3x3(
                                                                2048.f, 2048.f, 0.f,
                                                                6610.f, -13613.f, 7003.f,
                                                                17933.f, -17390.f, -543.f)
                                                            / 4096.f;
static const float3x3 CUSTOM_PSYCHO35_ICTCP_TO_PQ_LMS_MAT = float3x3(
    1.f, 0.008609037038f, 0.111029625f,
    1.f, -0.008609037038f, -0.111029625f,
    1.f, 0.5600313357f, -0.320627175f);
static const float CUSTOM_PSYCHO35_PQ_M1 = 0.1593017578125f;
static const float CUSTOM_PSYCHO35_PQ_M2 = 78.84375f;
static const float CUSTOM_PSYCHO35_PQ_C1 = 0.8359375f;
static const float CUSTOM_PSYCHO35_PQ_C2 = 18.8515625f;
static const float CUSTOM_PSYCHO35_PQ_C3 = 18.6875f;

float3 custom_psycho35_ICtCpFromBT709(float3 bt709) {
  // PQ input: 1.0 = 10000 nits.
  float3 lms = mul(CUSTOM_PSYCHO35_BT2020_TO_ICTCP_LMS_MAT, mul(CUSTOM_PSYCHO35_BT709_TO_BT2020_MAT, bt709) * (203.f / 10000.f));
  float3 lms_m1 = pow(abs(lms), CUSTOM_PSYCHO35_PQ_M1);
  float3 pq_lms = sign(lms) * pow((CUSTOM_PSYCHO35_PQ_C1 + CUSTOM_PSYCHO35_PQ_C2 * lms_m1) / (1.f + CUSTOM_PSYCHO35_PQ_C3 * lms_m1), CUSTOM_PSYCHO35_PQ_M2);
  return mul(CUSTOM_PSYCHO35_PQ_LMS_TO_ICTCP_MAT, pq_lms);
}

float3 custom_psycho35_BT709FromICtCp(float3 ictcp) {
  float3 pq_lms = mul(CUSTOM_PSYCHO35_ICTCP_TO_PQ_LMS_MAT, ictcp);
  float3 pq_m2 = pow(abs(pq_lms), 1.f / CUSTOM_PSYCHO35_PQ_M2);
  float3 lms = sign(pq_lms) * pow(max(pq_m2 - CUSTOM_PSYCHO35_PQ_C1, 0.f) / (CUSTOM_PSYCHO35_PQ_C2 - CUSTOM_PSYCHO35_PQ_C3 * pq_m2), 1.f / CUSTOM_PSYCHO35_PQ_M1);
  return mul(CUSTOM_PSYCHO35_BT2020_TO_BT709_MAT, mul(CUSTOM_PSYCHO35_ICTCP_LMS_TO_BT2020_MAT, lms) * (10000.f / 203.f));
}

// Brings an angle at most one turn out of range back to -pi to pi.
float custom_psycho35_WrapRadians(float angle) {
  if (angle > 3.14159265358979f) {
    angle -= 6.28318530717959f;
  } else if (angle <= -3.14159265358979f) {
    angle += 6.28318530717959f;
  }
  return angle;
}

// CIE 1976 u'v' saturation of a linear BT.709 color. Negative BT.2020 channels go to 0 first.
float custom_psycho35_Saturation(float3 bt709) {
  const float3 bt2020 = max(mul(CUSTOM_PSYCHO35_BT709_TO_BT2020_MAT, bt709), 0.f);
  const float3 xyz = mul(CUSTOM_PSYCHO35_BT2020_TO_XYZ, bt2020);
  const float denominator = dot(xyz, float3(1.f, 15.f, 3.f));
  if (!(denominator > 0.f)) return 0.f;
  const float2 uv = float2(4.f, 9.f) * xyz.xy / denominator;
  return 13.f * length(uv - float2(0.1978300066f, 0.4683199950f));  // D65
}

// Maps a finite input white to peak and leaves values up to the anchor as they are.
// Requires anchor < peak, compression_strength >= 1, and anchor < clip.
float3 custom_psycho35_CInfinityRollOff(float3 color, float3 peak, float3 anchor, float compression_strength, float3 clip) {
  float3 shoulder_range = peak - anchor;
  float3 clip_range = clip - anchor;
  float3 clipped_distance = min(max(color - anchor, 0.f), clip_range);
  float3 remaining_distance = clip_range - clipped_distance;
  float3 inverse_position = renodx::math::DivideSafe(
      shoulder_range * remaining_distance, abs(clip - peak) * clipped_distance, 0.f);
  float3 flat_weight = exp2(-inverse_position * rcp(compression_strength));
  float3 denominator = flat_weight + inverse_position;
  float3 transition = clipped_distance * flat_weight * rcp(clip_range * denominator);
  float3 exponent = log(2.f) * inverse_position * rcp(compression_strength);
  float3 one_minus_weight = select(exponent < 0.01f,
                                   exponent * (1.f + exponent * (-0.5f + exponent * (1.f / 6.f - exponent / 24.f))),
                                   1.f - flat_weight);
  float3 deficit = select(peak < clip, inverse_position - one_minus_weight, denominator + sign(peak - clip));
  float3 headroom = shoulder_range * (remaining_distance / clip_range) * (deficit / denominator);
  float3 response = select(clipped_distance > 0.5f * shoulder_range, peak - headroom,
                           mad(peak - clip, transition, min(color, clip)));
  return select(color >= clip, peak, response);
}

// Contrast around the anchor. Input and output are cone signals relative to it, so 1 stays 1.
float3 custom_psycho35_ApplyAnchoredTonalGrading(
    float3 normalized, float contrast, float highlight_contrast, float shadow_contrast) {
  float3 graded = normalized;
  if (contrast != 1.f) {
    // Exact zero cones stay zero; they do not acquire an arbitrary log floor.
    const float3 stops = log2(select(normalized == 0.f, 1.f, normalized));
    const float3 highlight_stops = max(stops, 0.f);
    const float3 displacement = (contrast - 1.f) * highlight_stops;
    const float3 magnitude = abs(displacement);
    const float3 weight = select(magnitude > 0.f, exp2(-rcp(magnitude)), 0.f);
    const float3 output_highlights = highlight_stops + displacement / mad(magnitude, weight, 1.f);
    graded = exp2(mad(contrast, min(stops, 0.f), output_highlights));
    graded = select(normalized == 0.f, 0.f, graded);
  }
  if (highlight_contrast != 1.f) {
    const float3 distance = max(graded - 1.f, 0.f);
    const float3 squared = distance * distance;
    const float3 weight = select(squared > 0.f, exp2(-rcp(squared)), 0.f);
    graded += distance * (pow(1.f + (1.f + squared) * weight, 0.5f * (highlight_contrast - 1.f)) - 1.f);
  }
  if (shadow_contrast != 1.f) {
    const float3 distance = saturate(1.f - graded);
    const float3 squared = distance * distance;
    const float3 weight = select(squared > 0.f, exp2(1.f - rcp(squared)), 0.f);
    graded *= pow(1.f + squared * distance * weight, 1.f - shadow_contrast);
  }
  return graded;
}

float3 custom_psychotm_test35(
    float3 bt709_linear_input,
    float peak_value,
    float contrast,
    float highlight_contrast,
    float shadow_contrast,
    float3 adaptive_state_bt709,
    bool bt2020_target,
    float compression,
    float clip_point,
    float fit_power,
    float hue_weight,
    float3 hue_target_bt709,
    float3 green_cyan_hue_target_bt709,
    float saturation_limit_strength,
    float3 saturation_limit_bt709,
    float3 film_toe,
    float lamp_weight,
    float lamp_core,
    float cyan_weight) {
  const float3 anchor = mul(CUSTOM_PSYCHO35_BT709_TO_LMS_MAT, adaptive_state_bt709);
  const float3 source_ratio = mul(CUSTOM_PSYCHO35_BT709_TO_LMS_MAT, bt709_linear_input) / anchor;
  if (all(source_ratio == 0.f)) return 0.f;

  // Cone response, 1.0 = peak.
  const float3 peak_lms = peak_value * CUSTOM_PSYCHO35_D65_WHITE_LMS;
  const float3 graded = anchor * custom_psycho35_ApplyAnchoredTonalGrading(source_ratio, contrast, highlight_contrast, shadow_contrast);
  float3 response = custom_psycho35_CInfinityRollOff(graded, peak_lms, anchor, compression, clip_point * CUSTOM_PSYCHO35_D65_WHITE_LMS);
  response = select(response == peak_lms, 1.f, response / peak_lms);
  // Below the anchor, where the rolloff is the identity, each cone takes the darker of its response and the film toe.
  response = select(source_ratio < 1.f, min(response, film_toe * anchor / peak_lms), response);

  const float3 deficit = 1.f - response;
  const float response_mean = custom_psycho35_Mean(response);
  const float mean = peak_value * response_mean;
  const float headroom = peak_value * custom_psycho35_Mean(deficit);
  float3 residual = response_mean > 0.5f ? custom_psycho35_Mean(deficit) - deficit : response - response_mean;
  const float scale = max(abs(residual.x), max(abs(residual.y), abs(residual.z)));
  const float3 scaled = scale > 0.f ? residual / scale : 0.f;
  const float radius = length(scaled);
  float3 direction = radius > 0.f ? scaled / radius : 0.f;
  // The direction is halfway between the source, before the tonal response, and the response.
  const float drive = max(abs(source_ratio.x), max(abs(source_ratio.y), abs(source_ratio.z)));
  const float3 normalized_source = source_ratio / drive;
  const float3 source_residual = normalized_source - custom_psycho35_Mean(normalized_source);
  const float source_radius = length(source_residual);
  if (source_radius > 0.f && radius > 0.f) {
    const float3 midpoint = source_residual / source_radius + direction;
    const float midpoint_length = length(midpoint);
    if (midpoint_length > 0.f) direction = midpoint / midpoint_length;
  }
  residual = peak_value * scale * radius * direction;
  if (hue_weight > 0.f || saturation_limit_strength > 0.f) {
    float3 color = mean + custom_psycho35_TargetResidual(residual, false);
    const float3 ictcp = custom_psycho35_ICtCpFromBT709(color);
    const float chroma = length(ictcp.yz);
    float hue = atan2(ictcp.z, ictcp.y);
    bool changed = false;
    if (hue_weight > 0.f) {
      const float3 ictcp_target = custom_psycho35_ICtCpFromBT709(hue_target_bt709);
      float hue_target = atan2(ictcp_target.z, ictcp_target.y);
      const float3 ictcp_sector = custom_psycho35_ICtCpFromBT709(green_cyan_hue_target_bt709);
      if (all(isfinite(ictcp_sector)) && dot(ictcp_sector.yz, ictcp_sector.yz) > 1e-12f) {
        // Green-cyan sector: in over 180 to 192 degrees, out over 255 to 270. A neutral or black target has no hue and is skipped.
        const float hue_sector = atan2(ictcp_sector.z, ictcp_sector.y);
        float from_start = degrees(hue_sector) - 180.f;
        from_start -= 360.f * floor(from_start / 360.f);
        const float sector_weight = smoothstep(0.f, 12.f, from_start) * (1.f - smoothstep(75.f, 90.f, from_start));
        hue_target = custom_psycho35_WrapRadians(hue_target + sector_weight * custom_psycho35_WrapRadians(hue_sector - hue_target));
      }
      hue += hue_weight * custom_psycho35_WrapRadians(hue_target - hue);
      color = custom_psycho35_BT709FromICtCp(float3(ictcp.x, chroma * cos(hue), chroma * sin(hue)));
      changed = true;
    }
    if (saturation_limit_strength > 0.f) {
      // Scales chroma only: intensity and hue stay.
      const float saturation = custom_psycho35_Saturation(color);
      if (saturation > 1e-4f && all(isfinite(saturation_limit_bt709))) {
        const float limit_scale = custom_psycho35_Saturation(saturation_limit_bt709) / saturation;
        float chroma_scale = 1.f - saturation_limit_strength * max(0.f, 1.f - limit_scale);
        if (lamp_weight > 0.f) {
          // Lamps from orange to green are not limited, and get up to 20% more chroma. Reds have their own share of the limit;
          // blues, magentas and near neutrals stay limited, and so does the core of orange and yellow lamps, which then
          // fades toward its center.
          float hue_degrees = degrees(hue);
          hue_degrees -= 360.f * floor(hue_degrees / 360.f);
          const float lamp = lamp_weight * smoothstep(100.f, 155.f, hue_degrees) * (1.f - smoothstep(190.f, 275.f, hue_degrees))
                             * smoothstep(0.03f, 0.12f, chroma)
                             * (1.f - lamp_core * (1.f - smoothstep(160.f, 190.f, hue_degrees)));
          chroma_scale = lerp(chroma_scale, 1.f, lamp) * (1.f + 0.2f * lamp);
        }
        // Strong cyan lights leave the rolloff paler than the limit: their chroma goes up toward 1.2 times it, never down.
        // The cap is for lights that the rolloff has already turned almost white.
        chroma_scale = lerp(chroma_scale, max(chroma_scale, min(1.2f * limit_scale, 2.5f)), cyan_weight);
        if (chroma_scale != 1.f) {
          color = custom_psycho35_BT709FromICtCp(float3(ictcp.x, chroma_scale * chroma * cos(hue), chroma_scale * chroma * sin(hue)));
          changed = true;
        }
      }
    }
    if (changed) residual = mul(CUSTOM_PSYCHO35_BT709_TO_LMS_MAT, color - mean) / CUSTOM_PSYCHO35_D65_WHITE_LMS;
  }
  if (all(residual == 0.f)) return mean.xxx;

  // Gamut fit: pulls the color toward the neutral of equal mean, by the pressure of each channel on its limit.
  const float3 target_displacement = custom_psycho35_TargetResidual(residual, bt2020_target);
  float3 log_pressure = asfloat(0xff800000u);
  bool endpoint_contact = false;
  [unroll]
  for (int channel = 0; channel < 3; ++channel) {
    if (target_displacement[channel] != 0.f) {
      const float available = target_displacement[channel] > 0.f ? headroom : mean;
      if (available == 0.f)
        endpoint_contact = true;
      else
        log_pressure[channel] = log(abs(target_displacement[channel])) - log(available);
    }
  }
  const float largest_log = max(0.f, max(log_pressure.x, max(log_pressure.y, log_pressure.z)));
  const float3 scaled_pressure = exp(fit_power * (log_pressure - largest_log));
  const float support = endpoint_contact ? 0.f
                                         : exp(-largest_log - log(exp(-fit_power * largest_log) + scaled_pressure.x + scaled_pressure.y + scaled_pressure.z) / fit_power);
  return mean + custom_psycho35_TargetResidual(residual * support, false);
}

}  // namespace psychov
}  // namespace tonemap
}  // namespace renodx

#endif  // PSYCHOV_CUSTOMTEST35_HLSLI_

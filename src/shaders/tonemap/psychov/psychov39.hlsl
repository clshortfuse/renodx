#ifndef RENODX_SHADERS_TONEMAP_PSYCHOV_PSYCHOV39_HLSL_
#define RENODX_SHADERS_TONEMAP_PSYCHOV_PSYCHOV39_HLSL_

#include "../../color/rgb.hlsl"

/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 *
 * PsychoV39: Clean extension of frozen PsychoV37 (Stockman-CVRL 2-degree LMS,
 * Yf default observer, finite Naka-Rushton, and Log 1-Step gamut fit) adding:
 *   1. Scene-referred hue-clip emulation (hue_clip_strength in [0, 1],
 *      hue_clip_gamut: 0=AP1, 1=BT.709, 2=BT.2020, hue_clip_point = 1.0):
 *      Neutwo per-channel middle-channel position transfer (no whitening),
 *      restoring exact Stockman Yf luminance so the tone curve stays invariant.
 *   2. Anchor-preserving viewing-flare black-cutout SNR gate (flare >= 0,
 *      in diffuse-white-relative units; e.g. ~0.0056 for 2.2/sRGB, ~0.031 for
 *      2.4/BT.709 OETF). Leaves the adapted midgray anchor invariant.
 *   3. Post-Naka-Rushton Hill n=2 Michaelis-Menten ON/OFF contrast stage around
 *      the adapted output anchor z = output_level / peak_value (strength s = 0
 *      is exact no-op; s > -1; C1-smooth slope=1 at z for independent ON/OFF).
 *      Shared midtones composes multiplicatively onto both pathways:
 *        s_on  = (1 + midtones) * (1 + highlights) - 1
 *        s_off = (1 + midtones) * (1 + shadows)    - 1
 *      - OFF (shadows, axis < z): u_off = (z - axis) / z,
 *        axis' = axis / (1 + s_off * u_off^2).
 *      - ON  (highlights, axis > z): v_on = log2(axis / z) / log2(1 / z),
 *        1 - v_on' = (1 - v_on) / (1 + s_on * v_on^2),
 *        axis' = z * exp2(v_on' * log2(1 / z)).
 *   4. Per-cone Naka-Rushton photopigment bleaching (cone_bleach in [0, 1]):
 *      evaluates independent per-cone Naka-Rushton on (sr0, sr1, sr2) using
 *      the same (anchor_power, input_exponent, h) and blends log-cone ratios
 *      before Log 1-Step gamut fit (preserving Yf axis and 0 OOG).
 *
 * At neutral defaults (exposure = 1, flare = 0, highlights = 0, shadows = 0,
 * midtones = 0, cone_bleach = 0, hue_clip_strength = 0), PsychoV39 is bit-exact
 * with frozen PsychoV37 (Yf + Log 1-Step).
 *
 * Standalone; no dependencies on other PsychoV experiments.
 * Input/output: extended linear BT.709 encoding, diffuse-white-relative units.
 * Peak uses the same relative units (e.g. peak_nits / diffuse_white_nits).
 */

namespace renodx {
namespace tonemap {
namespace psychov {

static const float PSYCHO39_FLOAT_MIN_NORMAL = 1.17549435e-38f;
static const float PSYCHO39_LOG_ZERO_WEIGHT = -1000.f;
static const float PSYCHO39_REFERENCE_SIMULTANEOUS_RANGE_LOG10 = 3.7f;
static const int PSYCHO39_UNKNOWN_INPUT_POWER = 20;
static const float PSYCHO39_RELATIVE_CONE_FLOOR = 1e-20f;
static const int PSYCHO39_SOURCE_GAMUT_BT709 = 1;
static const int PSYCHO39_SOURCE_GAMUT_BT2020 = 2;
static const int PSYCHO39_SOURCE_GAMUT_AP1 = 3;
static const int PSYCHO39_SOURCE_GAMUT_AP0 = 4;
static const int PSYCHO39_SOURCE_GAMUT_UNKNOWN = 5;

static const float3x3 PSYCHO39_BT709_TO_LMS = mul(renodx::color::XYZ_TO_STOCKMAN_SHARP_LMS_MAT, renodx::color::BT709_TO_XYZ_MAT);
static const float3x3 PSYCHO39_LMS_TO_BT709 = mul(renodx::color::XYZ_TO_BT709_MAT, renodx::color::STOCKMAN_SHARP_LMS_TO_XYZ_MAT);
static const float3x3 PSYCHO39_LMS_TO_BT2020 = mul(renodx::color::XYZ_TO_BT2020_MAT, renodx::color::STOCKMAN_SHARP_LMS_TO_XYZ_MAT);
static const float3 PSYCHO39_WHITE_LMS = mul(PSYCHO39_BT709_TO_LMS, float3(1.f, 1.f, 1.f));
static const float3x3 PSYCHO39_BT709_TO_LMS_D65 = float3x3(
    PSYCHO39_BT709_TO_LMS[0] / PSYCHO39_WHITE_LMS.x,
    PSYCHO39_BT709_TO_LMS[1] / PSYCHO39_WHITE_LMS.y,
    PSYCHO39_BT709_TO_LMS[2] / PSYCHO39_WHITE_LMS.z);
static const float3x3 PSYCHO39_LMS_D65_TO_BT709 = float3x3(
    PSYCHO39_LMS_TO_BT709[0] * PSYCHO39_WHITE_LMS,
    PSYCHO39_LMS_TO_BT709[1] * PSYCHO39_WHITE_LMS,
    PSYCHO39_LMS_TO_BT709[2] * PSYCHO39_WHITE_LMS);
static const float3x3 PSYCHO39_LMS_D65_TO_BT2020 = float3x3(
    PSYCHO39_LMS_TO_BT2020[0] * PSYCHO39_WHITE_LMS,
    PSYCHO39_LMS_TO_BT2020[1] * PSYCHO39_WHITE_LMS,
    PSYCHO39_LMS_TO_BT2020[2] * PSYCHO39_WHITE_LMS);

float3 psychotm_test39(
    float3 bt709_linear_input,
    float peak_value = 1000.f / 203.f,
    int gamut_compression_mode = 1,  // 0 = BT.709, nonzero = BT.2020; transport remains linear BT.709.
    float gamut_compression = 1.f,   // 0 = bypass gamut fit, 1 = full Log 1-Step fit.
    float cone_response_exponent = 1.f,
    float compression = 1.f,         // Scalar response shape h; 0 = automatic simultaneous-range h.
    float exposure = 1.f,            // Linear scene exposure multiplier.
    float flare = 0.f,               // Anchor-preserving viewing-flare black cutout (fraction of diffuse white).
    float highlights = 0.f,          // Post-NR ON-pathway Michaelis-Menten strength around z (0 = neutral, > -1).
    float shadows = 0.f,             // Post-NR OFF-pathway Michaelis-Menten strength around z (0 = neutral, > -1).
    float midtones = 0.f,            // Shared symmetrical ON/OFF contrast around z (0 = neutral, > -1).
    float cone_bleach = 0.f,         // 0 = scalar PV37 path, 1 = per-cone Naka-Rushton photopigment bleaching.
    float hue_clip_strength = 0.f,   // 0 = off, 1 = full per-channel Neutwo clip-bend hue emulation.
    int hue_clip_gamut = 0,          // 0 = AP1, 1 = BT.709, 2 = BT.2020.
    float hue_clip_point = 1.f,      // Scene-referred clip point for hue_clip_strength (diffuse-white units).
    float3 current_adaptive_state_bt709 = 0.18f,
    float3 current_background_state_bt709 = 0.18f,
    float3 measurement_lms = renodx::color::STOCKMAN_SHARP_LMS_TO_XFYFZF_MAT[1],
    bool lms_precompression = false,
    int source_gamut = PSYCHO39_SOURCE_GAMUT_UNKNOWN) {
  // 0. Optional scene-referred Neutwo clip-bend hue emulation (no whitening, exact Yf preservation).
  float3 scene_bt709 = bt709_linear_input;
  if (hue_clip_strength > 0.f) {
    float3 c_exp = scene_bt709 * exposure;
    float3 src_g = (hue_clip_gamut == 0)
                       ? mul(renodx::color::BT709_TO_AP1_MAT, c_exp)
                       : (hue_clip_gamut == 2 ? mul(renodx::color::BT709_TO_BT2020_MAT, c_exp) : c_exp);
    float3 mag = abs(src_g);
    float3 scaled_mag = mag / max(hue_clip_point, 1e-6f);
    float3 ref_c = scaled_mag * rsqrt(1.f + scaled_mag * scaled_mag);
    float ref_min = min(ref_c.x, min(ref_c.y, ref_c.z));
    float ref_max = max(ref_c.x, max(ref_c.y, ref_c.z));
    float ref_range = ref_max - ref_min;
    if (ref_range > 1e-12f) {
      float mag_min = min(mag.x, min(mag.y, mag.z));
      float mag_max = max(mag.x, max(mag.y, mag.z));
      float3 transferred = mag_min + ((ref_c - ref_min) / ref_range) * (mag_max - mag_min);
      transferred = float3(
          src_g.x < 0.f ? -transferred.x : transferred.x,
          src_g.y < 0.f ? -transferred.y : transferred.y,
          src_g.z < 0.f ? -transferred.z : transferred.z);
      float3 bent_g = lerp(src_g, transferred, saturate(hue_clip_strength));
      float3 bent_709 = (hue_clip_gamut == 0)
                            ? mul(renodx::color::AP1_TO_BT709_MAT, bent_g)
                            : (hue_clip_gamut == 2 ? mul(renodx::color::BT2020_TO_BT709_MAT, bent_g) : bent_g);
      float3 yf_w = measurement_lms * PSYCHO39_WHITE_LMS;
      float orig_yf = dot(yf_w, mul(PSYCHO39_BT709_TO_LMS_D65, c_exp));
      float bent_yf = dot(yf_w, mul(PSYCHO39_BT709_TO_LMS_D65, bent_709));
      if (orig_yf > 0.f && bent_yf > 0.f) {
        scene_bt709 = (bent_709 * (orig_yf / bent_yf)) / max(exposure, 1e-38f);
      }
    }
  }

  // 1. Extended linear BT.709 -> D65-normalized Stockman-CVRL 2-deg LMS relative to adapted input state.
  bool neutral_input = all(current_adaptive_state_bt709 == current_adaptive_state_bt709.x);
  bool neutral_output = all(current_background_state_bt709 == current_background_state_bt709.x);
  float3 neutral_weights = measurement_lms * PSYCHO39_WHITE_LMS / dot(measurement_lms, PSYCHO39_WHITE_LMS);

  float input_level = neutral_input ? current_adaptive_state_bt709.x : dot(renodx::color::BT709_TO_XYZ_MAT[1], current_adaptive_state_bt709);
  float3 source_ratio;
  float3 axis_weights;
  if (!lms_precompression && neutral_input) {
    source_ratio = mul(PSYCHO39_BT709_TO_LMS_D65, scene_bt709) * (exposure / input_level);
    axis_weights = neutral_weights;
  } else {
    float3 anchor_in = neutral_input
                           ? (current_adaptive_state_bt709.x * PSYCHO39_WHITE_LMS)
                           : mul(PSYCHO39_BT709_TO_LMS, current_adaptive_state_bt709);
    axis_weights = neutral_input
                       ? neutral_weights
                       : (measurement_lms * anchor_in / dot(measurement_lms, anchor_in));
    float3 input_lms = mul(PSYCHO39_BT709_TO_LMS, scene_bt709 * exposure);
    if (lms_precompression) {
      float input_magnitude = max(abs(input_lms.x), max(abs(input_lms.y), abs(input_lms.z)));
      if (input_magnitude == 0.f) return float3(0.f, 0.f, 0.f);
      float3 normalized_lms = (input_lms / input_magnitude) / anchor_in;
      float magnitude = max(abs(normalized_lms.x), max(abs(normalized_lms.y), abs(normalized_lms.z)));
      if (magnitude == 0.f) return float3(0.f, 0.f, 0.f);
      float3 scaled_lms = normalized_lms / magnitude;
      float axis_in = scaled_lms.x + ((scaled_lms.y - scaled_lms.x) + (scaled_lms.z - scaled_lms.x)) / 3.f;
      float minimum = min(scaled_lms.x, min(scaled_lms.y, scaled_lms.z));
      float distance = axis_in - minimum;
      if (source_gamut == PSYCHO39_SOURCE_GAMUT_UNKNOWN && axis_in > 0.f) {
        float norm = max(axis_in, distance);
        float inverse_length = pow(
            pow(axis_in / norm, PSYCHO39_UNKNOWN_INPUT_POWER) + pow(distance / norm, PSYCHO39_UNKNOWN_INPUT_POWER),
            -0.05f);
        float mapped_radius = (distance / norm) * inverse_length;
        float radial_scale = (axis_in / norm) * inverse_length;
        float geometric_sum = 1.f;
        [unroll]
        for (int term = 1; term < PSYCHO39_UNKNOWN_INPUT_POWER; ++term) {
          geometric_sum = 1.f + mapped_radius * geometric_sum;
        }
        float deficit = pow(radial_scale, PSYCHO39_UNKNOWN_INPUT_POWER) / geometric_sum;
        scaled_lms = deficit * axis_in + (scaled_lms - minimum) * radial_scale;
        scaled_lms = max(scaled_lms, PSYCHO39_RELATIVE_CONE_FLOOR * max(scaled_lms.x, max(scaled_lms.y, scaled_lms.z)));
        input_lms = ((scaled_lms * anchor_in) * magnitude) * input_magnitude;
      } else if (source_gamut != PSYCHO39_SOURCE_GAMUT_UNKNOWN && axis_in > 0.f && distance > 0.f) {
        float3x3 bt709_to_source = renodx::color::IDENTITY_MAT;
        if (source_gamut == PSYCHO39_SOURCE_GAMUT_BT2020) {
          bt709_to_source = renodx::color::BT709_TO_BT2020_MAT;
        } else if (source_gamut == PSYCHO39_SOURCE_GAMUT_AP1) {
          bt709_to_source = renodx::color::BT709_TO_AP1_MAT;
        } else if (source_gamut == PSYCHO39_SOURCE_GAMUT_AP0) {
          bt709_to_source = renodx::color::BT709_TO_AP0_MAT;
        }
        float3x3 lms_to_source = mul(bt709_to_source, PSYCHO39_LMS_TO_BT709);
        float3 origin = mul(lms_to_source, anchor_in);
        float3 inverse_reach = -mul(lms_to_source, anchor_in * ((scaled_lms - axis_in) / distance)) / origin;
        float inverse_source_radius = max(0.f, max(inverse_reach.x, max(inverse_reach.y, inverse_reach.z)));
        if (inverse_source_radius < 1.f) {
          float norm = max(distance, axis_in);
          float x = distance / norm;
          float h = axis_in / norm;
          float mapped = axis_in * x * rsqrt(h * h + x * x * (1.f - inverse_source_radius * inverse_source_radius));
          float deficit = max(0.f, (axis_in - mapped) / axis_in);
          float3 boundary = (scaled_lms - minimum) * (axis_in / distance);
          scaled_lms = deficit * axis_in + (1.f - deficit) * boundary;
          input_lms = ((scaled_lms * anchor_in) * magnitude) * input_magnitude;
        }
      }
      input_lms = max(input_lms, 0.f);
    }
    source_ratio = input_lms / anchor_in;
  }
  if (all(source_ratio == 0.f)) return float3(0.f, 0.f, 0.f);
  if (lms_precompression && source_gamut == PSYCHO39_SOURCE_GAMUT_UNKNOWN) {
    source_ratio = max(source_ratio, max(PSYCHO39_FLOAT_MIN_NORMAL,
                                         PSYCHO39_RELATIVE_CONE_FLOOR * max(source_ratio.x, max(source_ratio.y, source_ratio.z))));
  } else {
    source_ratio = max(source_ratio, PSYCHO39_FLOAT_MIN_NORMAL);
  }

  // Optional anchor-preserving viewing-flare black-cutout SNR gate:
  // x_flared / g_flared = (x^2 / (x + f)) / (g^2 / (g + f)) = (x/g) * (A_in / (A_in + f_rel)) * (1 + f_rel).
  if (flare > 0.f) {
    float f_rel = flare / max(input_level, 1e-6f);
    float A_in = dot(axis_weights, source_ratio);
    if (A_in > 0.f) {
      float flare_gain = (A_in / (A_in + f_rel)) * (1.f + f_rel);
      source_ratio = max(source_ratio * flare_gain, PSYCHO39_FLOAT_MIN_NORMAL);
    }
  }

  // 2. Photoreceptor finite Naka-Rushton (exact frozen PsychoV37 log2 formulation).
  float output_level = neutral_output ? current_background_state_bt709.x : dot(renodx::color::BT709_TO_XYZ_MAT[1], current_background_state_bt709);
  float response_compression = (compression == 0.f
                                    ? max((PSYCHO39_REFERENCE_SIMULTANEOUS_RANGE_LOG10 * 0.5f)
                                              / log10(peak_value / output_level),
                                          1.f)
                                    : compression);
  float anchor_power = pow(output_level / peak_value, response_compression);
  float input_exponent = cone_response_exponent * response_compression / (1.f - anchor_power);

  float3 output_white_lms = PSYCHO39_WHITE_LMS;
  float3 output_white_target = float3(1.f, 1.f, 1.f);
  float3 output_axis_weights = neutral_weights;
  float3x3 eff_target;
  if (neutral_output) {
    eff_target = (gamut_compression == 0.f || gamut_compression_mode == 0)
                     ? PSYCHO39_LMS_D65_TO_BT709
                     : PSYCHO39_LMS_D65_TO_BT2020;
  } else {
    float3 anchor_out = mul(PSYCHO39_BT709_TO_LMS, current_background_state_bt709);
    output_white_lms = anchor_out / output_level;
    output_axis_weights = measurement_lms * anchor_out / dot(measurement_lms, anchor_out);
    float3x3 lms_to_target = (gamut_compression_mode == 0 ? PSYCHO39_LMS_TO_BT709 : PSYCHO39_LMS_TO_BT2020);
    output_white_target = mul(lms_to_target, output_white_lms);
    if (gamut_compression == 0.f) {
      eff_target = float3x3(PSYCHO39_LMS_TO_BT709[0] * output_white_lms,
                            PSYCHO39_LMS_TO_BT709[1] * output_white_lms,
                            PSYCHO39_LMS_TO_BT709[2] * output_white_lms);
    } else {
      eff_target = float3x3(lms_to_target[0] * output_white_lms / output_white_target.x,
                            lms_to_target[1] * output_white_lms / output_white_target.y,
                            lms_to_target[2] * output_white_lms / output_white_target.z);
    }
  }

  float3 T_col0 = float3(eff_target[0].x, eff_target[1].x, eff_target[2].x);
  float3 T_col1 = float3(eff_target[0].y, eff_target[1].y, eff_target[2].y);
  float3 T_col2 = float3(eff_target[0].z, eff_target[1].z, eff_target[2].z);

  // 2-swap max-cone selection.
  float sr0 = source_ratio.x, sr1 = source_ratio.y, sr2 = source_ratio.z;
  float aw0 = axis_weights.x, aw1 = axis_weights.y, aw2 = axis_weights.z;
  float ow0 = output_axis_weights.x, ow1 = output_axis_weights.y, ow2 = output_axis_weights.z;
  if (sr0 < sr1) {
    float ts = sr0; sr0 = sr1; sr1 = ts;
    float3 tc = T_col0; T_col0 = T_col1; T_col1 = tc;
    float ta = aw0; aw0 = aw1; aw1 = ta;
    float to = ow0; ow0 = ow1; ow1 = to;
  }
  if (sr0 < sr2) {
    float ts = sr0; sr0 = sr2; sr2 = ts;
    float3 tc = T_col0; T_col0 = T_col2; T_col2 = tc;
    float ta = aw0; aw0 = aw2; aw2 = ta;
    float to = ow0; ow0 = ow2; ow2 = to;
  }

  float inv_sr0 = rcp(sr0);
  float2 r12 = float2(sr1, sr2) * inv_sr0;
  float source_axis = aw0 + r12.x * aw1 + r12.y * aw2;
  float A = source_axis * sr0;
  float log_A = (A > 1e-30f && A < 1e30f) ? log2(A) : (log2(source_axis) + log2(sr0));
  float latent = log2(anchor_power) - log2(1.f - anchor_power) + input_exponent * log_A;
  float e = exp2(-abs(latent));
  float inv_1pe = rcp(1.f + e);
  float tail = latent >= 0.f ? (e * inv_1pe) : inv_1pe;
  float axis = (response_compression == 1.f)
                   ? (latent >= 0.f ? inv_1pe : (e * inv_1pe))
                   : exp2((min(latent, 0.f) - log2(1.f + e)) / response_compression);

  // 3. Post-NR Hill n=2 Michaelis-Menten ON / OFF contrast around adapted output anchor z = output_level / peak_value.
  float s_mid = max(midtones, -0.99f);
  float s_on = (1.f + s_mid) * (1.f + max(highlights, -0.99f)) - 1.f;
  float s_off = (1.f + s_mid) * (1.f + max(shadows, -0.99f)) - 1.f;
  bool on_off_active = (s_on != 0.f || s_off != 0.f);
  if (on_off_active && axis > 0.f && axis < 1.f) {
    float z = saturate(output_level / peak_value);
    if (axis < z && s_off != 0.f) {
      float u_off = saturate((z - axis) / max(z, 1e-6f));
      axis = axis / (1.f + s_off * u_off * u_off);
    } else if (axis > z && s_on != 0.f) {
      float log_range = max(log2(peak_value / max(output_level, 1e-6f)), 1e-6f);
      float v_on = saturate(log2(axis / max(z, 1e-6f)) / log_range);
      float v_on_out = 1.f - (1.f - v_on) / (1.f + s_on * v_on * v_on);
      axis = saturate(z * exp2(v_on_out * log_range));
    }
  }

  if (gamut_compression != 0.f && (axis == 0.f || axis == 1.f)) {
    if (neutral_output) return float3(peak_value * axis, peak_value * axis, peak_value * axis);
    return peak_value * axis * mul(PSYCHO39_LMS_TO_BT709, output_white_lms);
  }

  // 4. Frozen PsychoV37 Log 1-Step gamut fit (C0-continuous SafeQuad + log-sum-exp fallback).
  float gain = (cone_response_exponent / (1.f - anchor_power)) * tail;
  float2 log_r12 = (r12.x >= PSYCHO39_FLOAT_MIN_NORMAL && r12.y >= PSYCHO39_FLOAT_MIN_NORMAL)
                       ? log2(r12)
                       : (log2(float2(sr1, sr2)) - log2(sr0));
  float2 ed = gain * log_r12;
  if (cone_bleach > 0.f) {
    // Per-cone Naka-Rushton saturation / photopigment bleaching in Stockman-CVRL 2-deg LMS.
    // Monotonicity preserves sr0 >= sr1, sr2 => nr0 >= nr1, nr2 => ed_bleach <= 0 for Log 1-Step.
    float log_k_ratio = log2(anchor_power) - log2(1.f - anchor_power);
    float3 lat_c = log_k_ratio + input_exponent * log2(max(float3(sr0, sr1, sr2), PSYCHO39_FLOAT_MIN_NORMAL));
    float3 ec = exp2(-abs(lat_c));
    float3 inv_ec = rcp(1.f + ec);
    float3 nr_c = (response_compression == 1.f)
                      ? float3(lat_c.x >= 0.f ? inv_ec.x : ec.x * inv_ec.x,
                               lat_c.y >= 0.f ? inv_ec.y : ec.y * inv_ec.y,
                               lat_c.z >= 0.f ? inv_ec.z : ec.z * inv_ec.z)
                      : exp2((min(lat_c, 0.f) - log2(1.f + ec)) / response_compression);
    nr_c = max(nr_c, PSYCHO39_FLOAT_MIN_NORMAL);
    float2 ed_bleach = min(log2(nr_c.yz) - log2(nr_c.x), float2(0.f, 0.f));
    ed = lerp(ed, ed_bleach, saturate(cone_bleach));
  }
  float2 p1 = exp2(ed);
  float denom1 = ow0 + p1.x * ow1 + p1.y * ow2;
  float3 target_rgb;
  [branch]
  if (denom1 > 1e-20f) {
    float inv_d1 = axis / denom1;
    target_rgb = inv_d1 * (T_col0 + p1.x * T_col1 + p1.y * T_col2);
  } else {
    float3 log_ow = float3(ow0 > 0.f ? log2(ow0) : PSYCHO39_LOG_ZERO_WEIGHT,
                           ow1 > 0.f ? log2(ow1) : PSYCHO39_LOG_ZERO_WEIGHT,
                           ow2 > 0.f ? log2(ow2) : PSYCHO39_LOG_ZERO_WEIGHT);
    float3 opp_s = float3(0.f, ed.x, ed.y);
    float3 w_logs = opp_s + log_ow;
    float m_w = max(w_logs.x, max(w_logs.y, w_logs.z));
    float3 n_w = exp2(w_logs - m_w);
    float w_sum = n_w.x + n_w.y + n_w.z;
    float log_ax = on_off_active ? log2(max(axis, 1e-38f)) : ((min(latent, 0.f) - log2(1.f + e)) / response_compression);
    float3 shape0 = exp2(log_ax + opp_s - m_w - log2(w_sum));
    target_rgb = shape0.x * T_col0 + shape0.y * T_col1 + shape0.z * T_col2;
  }
  if (gamut_compression == 0.f) {
    return peak_value * target_rgb;
  }

  float max_rgb = max(target_rgb.x, max(target_rgb.y, target_rgb.z));
  float excursion = max_rgb - axis;
  float3 fitted_target = target_rgb;
  [branch]
  if (excursion > 0.f) {
    float headroom = max(1.f - axis, 0.f);
    float desired_excursion = 0.f;
    if (headroom > 0.f) {
      float norm = max(excursion, headroom);
      float x = excursion / norm;
      float h = headroom / norm;
      desired_excursion = x * headroom * rsqrt(x * x + h * h);
    }
    float inv_ga = rcp(max(axis, 1e-38f));
    float r = 1.f + desired_excursion * inv_ga;
    float s = (excursion > 1e-4f * axis && axis > 1e-12f)
                  ? clamp(log2(max(r, 1e-12f)) / max(log2(max_rgb * inv_ga), 1e-7f), 0.f, 1.f)
                  : saturate(desired_excursion / excursion);
    float2 p = exp2(s * ed);
    float d = ow0 + p.x * ow1 + p.y * ow2;
    [branch]
    if (d > 1e-20f) {
      float3 fv = (T_col0 + p.x * T_col1 + p.y * T_col2) - (r * d);
      float f = fv.x, t1k = T_col1.x, t2k = T_col2.x;
      if (fv.y > f) { f = fv.y; t1k = T_col1.y; t2k = T_col2.y; }
      if (fv.z > f) { f = fv.z; t1k = T_col1.z; t2k = T_col2.z; }
      float c1k = t1k - r * ow1;
      float c2k = t2k - r * ow2;
      float2 pe = p * ed;
      float df = pe.x * c1k + pe.y * c2k;
      float d2f = pe.x * ed.x * c1k + pe.y * ed.y * c2k;
      if (df > 0.f) {
        float df2 = df * df;
        float disc = df2 - 2.f * f * d2f;
        float ds;
        if (disc >= 0.f) {
          float sd = sqrt(disc);
          float qden = df + sd;
          float w = (f > 0.f && d2f < 0.f) ? saturate((2.f * df) / max(sd, 1e-30f)) : 1.f;
          ds = qden > 1e-30f ? (w * (2.8853900817779268f * f) / qden) : 0.f;
        } else {
          ds = (1.4426950408889634f * df) / d2f;
        }
        s = saturate(s - ds);
      }
    }
    s = lerp(1.f, s, saturate(gamut_compression));
    float2 pf = exp2(s * ed);
    float denom_f = ow0 + pf.x * ow1 + pf.y * ow2;
    [branch]
    if (denom_f > 1e-20f) {
      fitted_target = (axis / denom_f) * (T_col0 + pf.x * T_col1 + pf.y * T_col2);
    } else {
      float3 log_ow = float3(ow0 > 0.f ? log2(ow0) : PSYCHO39_LOG_ZERO_WEIGHT,
                             ow1 > 0.f ? log2(ow1) : PSYCHO39_LOG_ZERO_WEIGHT,
                             ow2 > 0.f ? log2(ow2) : PSYCHO39_LOG_ZERO_WEIGHT);
      float3 opp_f = s * float3(0.f, ed.x, ed.y);
      float3 w_logs = opp_f + log_ow;
      float m_w = max(w_logs.x, max(w_logs.y, w_logs.z));
      float3 n_w = exp2(w_logs - m_w);
      float w_sum = n_w.x + n_w.y + n_w.z;
      float log_ax = on_off_active ? log2(max(axis, 1e-38f)) : ((min(latent, 0.f) - log2(1.f + e)) / response_compression);
      float3 shape_f = exp2(log_ax + opp_f - m_w - log2(w_sum));
      fitted_target = shape_f.x * T_col0 + shape_f.y * T_col1 + shape_f.z * T_col2;
    }
  }

  float3 clamped_target = saturate(fitted_target);
  if (!neutral_output) {
    clamped_target *= output_white_target;
  }
  return peak_value * (gamut_compression_mode == 0
                           ? clamped_target
                           : mul(renodx::color::BT2020_TO_BT709_MAT, clamped_target));
}

float3 PsychoV39(
    float3 bt709_linear_input,
    float peak_value = 1000.f / 203.f,
    int gamut_compression_mode = 1,
    float gamut_compression = 1.f,
    float cone_response_exponent = 1.f,
    float compression = 1.f,
    float exposure = 1.f,
    float flare = 0.f,
    float highlights = 0.f,
    float shadows = 0.f,
    float midtones = 0.f,
    float cone_bleach = 0.f,
    float hue_clip_strength = 0.f,
    int hue_clip_gamut = 0,
    float hue_clip_point = 1.f,
    float3 current_adaptive_state_bt709 = 0.18f,
    float3 current_background_state_bt709 = 0.18f,
    float3 measurement_lms = renodx::color::STOCKMAN_SHARP_LMS_TO_XFYFZF_MAT[1],
    bool lms_precompression = false,
    int source_gamut = PSYCHO39_SOURCE_GAMUT_UNKNOWN) {
  return psychotm_test39(
      bt709_linear_input,
      peak_value,
      gamut_compression_mode,
      gamut_compression,
      cone_response_exponent,
      compression,
      exposure,
      flare,
      highlights,
      shadows,
      midtones,
      cone_bleach,
      hue_clip_strength,
      hue_clip_gamut,
      hue_clip_point,
      current_adaptive_state_bt709,
      current_background_state_bt709,
      measurement_lms,
      lms_precompression,
      source_gamut);
}

}  // namespace psychov
}  // namespace tonemap
}  // namespace renodx

#endif  // RENODX_SHADERS_TONEMAP_PSYCHOV_PSYCHOV39_HLSL_

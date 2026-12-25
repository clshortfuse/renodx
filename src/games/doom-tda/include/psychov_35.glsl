/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 *
 * GLSL 450 port of renodx::tonemap::psychov::psychotm_test35
 * (src/shaders/tonemap/psychov/test35.hlsl) for Vulkan compute shaders.
 * Input/output: extended linear BT.709, D65, reference-white-relative units.
 * Target: BT.709 for mode 0, otherwise BT.2020; output stays BT.709.
 */

#ifndef SRC_DOOMTDA_INCLUDE_PSYCHOV_35_GLSL_
#define SRC_DOOMTDA_INCLUDE_PSYCHOV_35_GLSL_

// Column-major GLSL matrices matching row-major HLSL PSYCHO35_* matrices.
const mat3 PSYCHO35_BT709_TO_XYZ = mat3(
    vec3(0.4123907993, 0.2126390059, 0.0193308187),
    vec3(0.3575843394, 0.7151686788, 0.1191947798),
    vec3(0.1804807884, 0.0721923154, 0.9505321522));

const mat3 PSYCHO35_XYZ_TO_BT709 = mat3(
    vec3(3.2409699419, -0.9692436363, 0.0556300797),
    vec3(-1.5373831776, 1.8759675015, -0.2039769589),
    vec3(-0.4986107603, 0.0415550574, 1.0569715142));

const mat3 PSYCHO35_XYZ_TO_BT2020 = mat3(
    vec3(1.7166511880, -0.6666843518, 0.0176398574),
    vec3(-0.3556707838, 1.6164812366, -0.0427706133),
    vec3(-0.2533662814, 0.0157685458, 0.9421031212));

const mat3 PSYCHO35_XYZ_TO_LMS = mat3(
    vec3(0.2670502842655792, -0.38706882411220156, 0.026727793989083093),
    vec3(0.8471990148492798, 1.165429935890458, -0.02729131667566509),
    vec3(-0.03470416612462053, 0.10302286696614202, 0.5333267257603284));

const mat3 PSYCHO35_LMS_TO_XYZ = mat3(
    vec3(1.8114629636873623, 0.60691240573143257, -0.059725059170197797),
    vec3(-1.3081492612535468, 0.41590625928300012, 0.086840900997811554),
    vec3(0.37056946406094754, -0.040848255331370223, 1.8543617734965625));
const mat3 PSYCHO35_BT709_TO_LMS_MAT = PSYCHO35_XYZ_TO_LMS * PSYCHO35_BT709_TO_XYZ;
const mat3 PSYCHO35_LMS_TO_BT709_MAT = PSYCHO35_XYZ_TO_BT709 * PSYCHO35_LMS_TO_XYZ;
const mat3 PSYCHO35_LMS_TO_BT2020_MAT = PSYCHO35_XYZ_TO_BT2020 * PSYCHO35_LMS_TO_XYZ;

const vec3 PSYCHO35_YF_WEIGHTS = vec3(0.68990272, 0.34832189, 0.0);
const vec3 PSYCHO35_D65_WHITE_LMS = PSYCHO35_BT709_TO_LMS_MAT * vec3(1.0);

struct Psycho35Reference {
  vec3 source_ratio;
  vec3 log_source_ratio;
  vec3 anchor_power;
  vec3 input_exponent;
  float response_power;
  float response_compression;
  float peak;
  int target;
};

struct Psycho35Sample {
  float mean;
  float headroom;
  vec3 residual;
};

float psycho35_Mean(vec3 v) {
  return v.x + ((v.y - v.x) + (v.z - v.x)) / 3.0;
}

float psycho35_Log1p(float x) {
  return log(1.0 + x);
}

vec3 psycho35_TargetResidual(vec3 normalized_lms, int target) {
  vec3 physical_lms = normalized_lms * PSYCHO35_D65_WHITE_LMS;
  return (target == 0) ? (PSYCHO35_LMS_TO_BT709_MAT * physical_lms)
                       : (PSYCHO35_LMS_TO_BT2020_MAT * physical_lms);
}

void psycho35_ResponseLogs(
    float log_q, float k, float n, float h,
    out float log_u, out float log_tail, out float log_deficit) {
  float latent = log(k) - psycho35_Log1p(-k) + n * log_q;
  float correction = psycho35_Log1p(exp(-abs(latent)));
  log_u = (min(latent, 0.0) - correction) / h;
  log_tail = -max(latent, 0.0) - correction;
  log_deficit = (latent > 20.0)
                    ? (log_tail - log(h))
                    : log((abs(log_u) < 0.01)
                              ? (-log_u * (1.0 + log_u * (0.5 + log_u * (1.0 / 6.0 + log_u / 24.0))))
                              : (1.0 - exp(log_u)));
}

Psycho35Sample psycho35_ReferenceAt(Psycho35Reference reference, float exposure_stops) {
  Psycho35Sample s;
  vec3 response;
  vec3 deficit;
  for (int i = 0; i < 3; ++i) {
    if (reference.source_ratio[i] == 0.0) {
      response[i] = 0.0;
      deficit[i] = 1.0;
    } else {
      float log_u;
      float log_tail;
      float log_deficit;
      psycho35_ResponseLogs(
          reference.log_source_ratio[i] + exposure_stops * log(2.0),
          reference.anchor_power[i],
          reference.input_exponent[i],
          reference.response_compression,
          log_u,
          log_tail,
          log_deficit);
      response[i] = exp(log_u);
      deficit[i] = exp(log_deficit);
    }
  }
  float response_mean = psycho35_Mean(response);
  vec3 response_residual = (response_mean > 0.5)
                               ? (vec3(psycho35_Mean(deficit)) - deficit)
                               : (response - vec3(response_mean));
  float residual_scale = max(abs(response_residual.x), max(abs(response_residual.y), abs(response_residual.z)));
  vec3 scaled_residual = (residual_scale > 0.0) ? (response_residual / residual_scale) : vec3(0.0);
  float scaled_radius = length(scaled_residual);
  float radius = residual_scale * scaled_radius;
  vec3 direction = (scaled_radius > 0.0) ? (scaled_residual / scaled_radius) : vec3(0.0);
  vec3 source = reference.source_ratio - vec3(psycho35_Mean(reference.source_ratio));
  float source_radius = length(source);
  if (source_radius > 0.0 && radius > 0.0) {
    vec3 midpoint_direction = source / source_radius + direction;
    float midpoint_length = length(midpoint_direction);
    if (midpoint_length > 0.0) {
      direction = midpoint_direction / midpoint_length;
    }
  }
  s.mean = reference.peak * response_mean;
  s.headroom = reference.peak * psycho35_Mean(deficit);
  s.residual = reference.peak * radius * direction;
  return s;
}

vec3 PsychoV35Tonemap(
    vec3 bt709_linear_input,
    float peak_value,
    float cone_response_exponent,
    float purity_scale,
    vec3 anchor_in_bt709,
    vec3 anchor_out_bt709,
    float gamut_compression,
    int gamut_compression_mode,
    float compression) {
  vec3 input_lms = PSYCHO35_BT709_TO_LMS_MAT * max(bt709_linear_input, vec3(0.0));
  vec3 anchor_in = PSYCHO35_BT709_TO_LMS_MAT * anchor_in_bt709;
  vec3 anchor_out = PSYCHO35_BT709_TO_LMS_MAT * anchor_out_bt709;

  vec3 source_ratio = max(input_lms / anchor_in, vec3(0.0));
  if (purity_scale != 1.0) {
    float neutral_ratio = dot(PSYCHO35_YF_WEIGHTS, input_lms) / dot(PSYCHO35_YF_WEIGHTS, anchor_in);
    vec3 purity_direction = source_ratio - vec3(neutral_ratio);
    float purity_amount = purity_scale;
    if (neutral_ratio > 0.0 && purity_amount > 1.0) {
      for (int cone = 0; cone < 3; ++cone) {
        if (purity_direction[cone] < 0.0) {
          purity_amount = min(purity_amount, neutral_ratio / -purity_direction[cone]);
        }
      }
      source_ratio = max(vec3(neutral_ratio) + purity_amount * purity_direction, vec3(0.0));
    } else {
      source_ratio = max(vec3(neutral_ratio) + purity_amount * purity_direction, vec3(0.0));
    }
  }
  if (all(equal(source_ratio, vec3(0.0)))) {
    return vec3(0.0);
  }

  Psycho35Reference reference;
  reference.response_power = cone_response_exponent;
  vec3 anchor_target = (gamut_compression_mode == 0)
                           ? (PSYCHO35_LMS_TO_BT709_MAT * anchor_in)
                           : (PSYCHO35_LMS_TO_BT2020_MAT * anchor_in);
  float neutral_yf_limit = peak_value * dot(PSYCHO35_YF_WEIGHTS, anchor_in)
                           / max(anchor_target.x, max(anchor_target.y, anchor_target.z));
  reference.response_compression = (compression == 0.0)
                                       ? max(1.85 / log10(neutral_yf_limit / dot(PSYCHO35_YF_WEIGHTS, anchor_out)), 1.0)
                                       : compression;
  reference.peak = peak_value;
  reference.target = gamut_compression_mode;
  reference.anchor_power = pow(anchor_out / (PSYCHO35_D65_WHITE_LMS * reference.peak), vec3(reference.response_compression));
  reference.input_exponent = reference.response_power * reference.response_compression / (vec3(1.0) - reference.anchor_power);

  float drive = max(abs(source_ratio.x), max(abs(source_ratio.y), abs(source_ratio.z)));
  reference.source_ratio = source_ratio / drive;
  reference.log_source_ratio = log(vec3(
      (reference.source_ratio.x != 0.0) ? reference.source_ratio.x : 1.0,
      (reference.source_ratio.y != 0.0) ? reference.source_ratio.y : 1.0,
      (reference.source_ratio.z != 0.0) ? reference.source_ratio.z : 1.0));

  float exposure_stops = log2(drive);
  Psycho35Sample actual = psycho35_ReferenceAt(reference, exposure_stops);
  if (gamut_compression == 0.0 || all(equal(actual.residual, vec3(0.0)))) {
    return vec3(actual.mean) + psycho35_TargetResidual(actual.residual, 0);
  }

  vec3 target_displacement = psycho35_TargetResidual(actual.residual, reference.target);
  float scale = 1.0;
  for (int channel = 0; channel < 3; ++channel) {
    if (target_displacement[channel] > 0.0) {
      scale = min(scale, actual.headroom / target_displacement[channel]);
    } else if (target_displacement[channel] < 0.0) {
      scale = min(scale, actual.mean / -target_displacement[channel]);
    }
  }
  scale = mix(1.0, scale, gamut_compression);
  return max(vec3(actual.mean) + psycho35_TargetResidual(actual.residual * scale, 0), vec3(0.0));
}

#endif  // SRC_DOOMTDA_INCLUDE_PSYCHOV_35_GLSL_

#ifndef DOOM2016_TONEMAPPERS_GLSL
#define DOOM2016_TONEMAPPERS_GLSL

// ----------------------------------------------------------------- Hable Inflection
// Analytic inflection point f''(x) = 0 of DOOM's Hable/Uncharted 2 curve
// (matches Uncharted2::FindSecondDerivativeRoot used across RenoDX UC2 mods).
float findDoomHableInflection(float A, float B, float CB, float DE, float DF) {
  float A3 = A * A * (CB - B);
  if (abs(A3) < 1e-12) return 0.0;
  float B_DE_minus_CB_DF = (B * DE) - (CB * DF);
  float A2 = 3.0 * A * A * (DE - DF);
  float A1 = 3.0 * A * B_DE_minus_CB_DF;
  float A0 = (A * DF * (DF - DE)) + (B * B_DE_minus_CB_DF);

  float invA3 = 1.0 / A3;
  float an = A2 * invA3;
  float bn = A1 * invA3;
  float cn = A0 * invA3;

  float an_3 = an / 3.0;
  float p = bn - (an * an_3);
  float q = ((2.0 * an * an * an) / 27.0) - ((an * bn) / 3.0) + cn;

  float half_q = 0.5 * q;
  float p_over_3 = p / 3.0;
  float delta = (half_q * half_q) + (p_over_3 * p_over_3 * p_over_3);

  float t;
  if (delta >= 0.0) {
    float sqrt_d = sqrt(delta);
    float u = -half_q + sqrt_d;
    float v = -half_q - sqrt_d;
    t = sign(u) * pow(abs(u), 1.0 / 3.0) + sign(v) * pow(abs(v), 1.0 / 3.0);
  } else {
    float neg_p_over_3 = max(-p_over_3, 1e-12);
    float m = 2.0 * sqrt(neg_p_over_3);
    float denom = max(sqrt(neg_p_over_3 * neg_p_over_3 * neg_p_over_3), 1e-12);
    float angle = acos(clamp(-half_q / denom, -1.0, 1.0));
    t = m * cos(angle / 3.0);
  }

  return max(t - an_3, 0.0);
}

// ----------------------------------------------------------------- PrismTM v1.1.1
// Ported from OopyDoopy/Prism-Primary-Tool (reference/prism.hlsl v1.1.1).

const mat3 PRISM_DEFAULT_INSET_LOW = mat3(
    vec3(0.973350552, 0.012119424, 0.006223085),
    vec3(0.022717800, 0.975147125, 0.015837236),
    vec3(0.003931648, 0.012733451, 0.977939679));

const mat3 PRISM_DEFAULT_INSET_MID = mat3(
    vec3(0.722870501, 0.085309256, 0.063217175),
    vec3(0.215897356, 0.816556990, 0.172480004),
    vec3(0.061232142, 0.098133754, 0.764302821));

const mat3 PRISM_DEFAULT_INSET_HIGH = mat3(
    vec3(0.415864958, 0.248168346, 0.187437208),
    vec3(0.408929830, 0.534817959, 0.305461026),
    vec3(0.175205211, 0.217013696, 0.507101766));

const mat3 PRISM_BT709_TO_P3 = mat3(
    vec3(0.8224619687, 0.0331941989, 0.0170826307),
    vec3(0.1775380313, 0.9668058011, 0.0723974407),
    vec3(0.0000000000, 0.0000000000, 0.9105199286));

const mat3 PRISM_BT709_TO_BT2020 = mat3(
    vec3(0.6274039149, 0.0690972880, 0.0163914394),
    vec3(0.3292830288, 0.9195404053, 0.0880133062),
    vec3(0.0433130674, 0.0113623152, 0.8955952525));

float prismCInfinityTransition(float position) {
  position = clamp(position, 0.0, 1.0);
  return 1.0 / (1.0 + exp2((1.0 - 2.0 * position) / max(position * (1.0 - position), 1e-12)));
}

float prismReinhardCInfinityShoulder(float color, float peak, float anchor, float white_clip) {
  float magnitude = abs(color);
  peak = max(peak, anchor + 1e-6);
  float clip = max(white_clip, peak + max(peak * 1e-6, 1e-6));
  if (magnitude <= anchor) return color;
  if (magnitude >= clip) return sign(color) * peak;
  float range = peak - anchor;
  float len = clip - anchor;
  float dist = magnitude - anchor;
  float t = dist / len;
  float q = log(2.0) * (2.0 * t - 1.0) / max(t * (1.0 - t), 1e-12);
  float log_warp = log(dist / range) + max(q, 0.0) + log(1.0 + exp(-abs(q)));
  float log_base = max(log_warp, 0.0) + log(1.0 + exp(-abs(log_warp)));
  float reinhard = range * (1.0 - exp(-log_base));
  float start_pos = dist / min(range / 16.0, len * 0.25);
  float start = (start_pos >= 1.0) ? 1.0 : prismCInfinityTransition(start_pos);
  return sign(color) * (anchor + mix(dist, reinhard, start));
}

vec3 prismReinhardCInfinityShoulder(vec3 color, float peak, float anchor, float white_clip) {
  return vec3(
      prismReinhardCInfinityShoulder(color.r, peak, anchor, white_clip),
      prismReinhardCInfinityShoulder(color.g, peak, anchor, white_clip),
      prismReinhardCInfinityShoulder(color.b, peak, anchor, white_clip));
}

float prismGamutSmoothUnitLimit(float demand) {
  const float sharpness = 16.0;
  float zero_offset = 1.0 - log2(1.0 + exp2(sharpness)) / sharpness;
  if (demand <= 1e-4) {
    float origin_slope = 1.0 / (1.0 + exp2(-sharpness));
    return demand * origin_slope
           * (1.0 - 0.5 * sharpness * log(2.0) * (1.0 - origin_slope) * demand)
           / (1.0 - zero_offset);
  }
  float limited = 1.0 - log2(1.0 + exp2(sharpness * (1.0 - demand))) / sharpness;
  return (limited - zero_offset) / (1.0 - zero_offset);
}

vec3 prismBT709ToGamut(vec3 c, int mode) {
  if (mode == 2) return PRISM_BT709_TO_P3 * c;
  if (mode == 3) return PRISM_BT709_TO_BT2020 * c;
  return c;
}

vec3 prismGamutToBT709(vec3 c, int mode) {
  if (mode == 2) return inverse(PRISM_BT709_TO_P3) * c;
  if (mode == 3) return inverse(PRISM_BT709_TO_BT2020) * c;
  return c;
}

vec3 prismToneMap(vec3 bt709, float peak, float anchor_in, float anchor_out, float attenuation, int output_gamut) {
  bt709 = max(bt709, vec3(0.0));
  float b = clamp(attenuation, 0.0, 1.0);
  mat3 inset;
  if (b <= 0.5) {
    float t = b * 2.0;
    float w = t * t;
    inset = mat3(
        mix(PRISM_DEFAULT_INSET_LOW[0], PRISM_DEFAULT_INSET_MID[0], w),
        mix(PRISM_DEFAULT_INSET_LOW[1], PRISM_DEFAULT_INSET_MID[1], w),
        mix(PRISM_DEFAULT_INSET_LOW[2], PRISM_DEFAULT_INSET_MID[2], w));
  } else {
    float w = (b - 0.5) * 2.0;
    inset = mat3(
        mix(PRISM_DEFAULT_INSET_MID[0], PRISM_DEFAULT_INSET_HIGH[0], w),
        mix(PRISM_DEFAULT_INSET_MID[1], PRISM_DEFAULT_INSET_HIGH[1], w),
        mix(PRISM_DEFAULT_INSET_MID[2], PRISM_DEFAULT_INSET_HIGH[2], w));
  }
  mat3 outset = inverse(inset);
  vec3 y_weights = transpose(outset) * vec3(0.2126390059, 0.7151686788, 0.0721923154);

  vec3 color = inset * bt709;
  float anchor_scale = anchor_out / max(anchor_in, 1e-6);
  vec3 shouldered = prismReinhardCInfinityShoulder(color * anchor_scale, peak, anchor_out, 100.0);

  // Gamut expansion guard in formation basis.
  float y = dot(color, y_weights);
  vec3 guarded = shouldered;
  if (y > 1e-9 && output_gamut != 0) {
    float y_shouldered = prismReinhardCInfinityShoulder(y * anchor_scale, peak, anchor_out, 100.0);
    vec3 ref_lum = color * (y_shouldered / y);
    vec3 origin = prismBT709ToGamut(outset * ref_lum, output_gamut);
    vec3 delta = prismBT709ToGamut(outset * (shouldered - ref_lum), output_gamut);
    float floor_eps = max(max(origin.x, max(origin.y, origin.z)), 1e-6) * 1e-5;
    float demand = 0.0;
    for (int i = 0; i < 3; ++i) {
      if (delta[i] < 0.0) {
        demand = max(demand, -delta[i] / (max(origin[i], 0.0) + floor_eps));
      }
    }
    if (demand > 0.0) {
      guarded = mix(ref_lum, shouldered, prismGamutSmoothUnitLimit(demand) / demand);
    }
  }

  vec3 out709 = outset * guarded;
  out709 = vec3(
      (!isnan(out709.r) && !isinf(out709.r)) ? out709.r : 0.0,
      (!isnan(out709.g) && !isinf(out709.g)) ? out709.g : 0.0,
      (!isnan(out709.b) && !isinf(out709.b)) ? out709.b : 0.0);
  if (output_gamut == 0) return max(out709, vec3(0.0));
  vec3 target = prismBT709ToGamut(out709, output_gamut);
  return max(prismGamutToBT709(clamp(target, vec3(0.0), vec3(max(peak, 1e-6))), output_gamut), vec3(0.0));
}

// ----------------------------------------------------------------- PsychoV35
// Ported from src/shaders/tonemap/psychov/test35.hlsl.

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

const mat3 PSYCHO35_BT2020_TO_BT709 = mat3(
    vec3(1.6604909896850586, -0.12455047667026520, -0.01815076358616352),
    vec3(-0.5876411199569702, 1.1328998804092407, -0.10057889670133591),
    vec3(-0.07284986227750778, -0.00834942236542702, 1.1187297105789185));

const vec3 PSYCHO35_YF_WEIGHTS = vec3(0.68990272, 0.34832189, 0.0);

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

mat3 psycho35_LmsToXyz() {
  return inverse(PSYCHO35_XYZ_TO_LMS);
}

vec3 psycho35_TargetResidual(vec3 normalized_lms, int target, vec3 d65_white_lms, mat3 lms_to_bt709, mat3 lms_to_bt2020) {
  vec3 physical_lms = normalized_lms * d65_white_lms;
  return (target == 0) ? (lms_to_bt709 * physical_lms) : (lms_to_bt2020 * physical_lms);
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
  Psycho35Sample sample_out;
  vec3 response;
  vec3 deficit;
  for (int i = 0; i < 3; ++i) {
    if (reference.source_ratio[i] == 0.0) {
      response[i] = 0.0;
      deficit[i] = 1.0;
    } else {
      float log_u, log_tail, log_deficit;
      psycho35_ResponseLogs(
          reference.log_source_ratio[i] + exposure_stops * log(2.0),
          reference.anchor_power[i],
          reference.input_exponent[i],
          reference.response_compression,
          log_u, log_tail, log_deficit);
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
  sample_out.mean = reference.peak * response_mean;
  sample_out.headroom = reference.peak * psycho35_Mean(deficit);
  sample_out.residual = reference.peak * radius * direction;
  return sample_out;
}

vec3 psychotm_test35(
    vec3 bt709_linear_input,
    float peak_value,
    float purity_scale,
    float cone_response_exponent,
    vec3 current_adaptive_state_bt709,
    vec3 current_background_state_bt709,
    float gamut_compression,
    int gamut_compression_mode,
    float compression,
    int fit_mode,
    float fit_power) {
  mat3 bt709_to_lms = PSYCHO35_XYZ_TO_LMS * PSYCHO35_BT709_TO_XYZ;
  mat3 lms_to_xyz = psycho35_LmsToXyz();
  mat3 lms_to_bt709 = PSYCHO35_XYZ_TO_BT709 * lms_to_xyz;
  mat3 lms_to_bt2020 = PSYCHO35_XYZ_TO_BT2020 * lms_to_xyz;
  vec3 d65_white_lms = bt709_to_lms * vec3(1.0);

  vec3 input_lms = bt709_to_lms * max(bt709_linear_input, vec3(0.0));
  vec3 anchor_in = bt709_to_lms * current_adaptive_state_bt709;
  vec3 anchor_out = (current_background_state_bt709 == current_adaptive_state_bt709)
                        ? anchor_in
                        : (bt709_to_lms * current_background_state_bt709);

  vec3 source_ratio = input_lms / anchor_in;
  if (purity_scale != 1.0) {
    float neutral_ratio = dot(PSYCHO35_YF_WEIGHTS, input_lms) / dot(PSYCHO35_YF_WEIGHTS, anchor_in);
    vec3 purity_direction = source_ratio - vec3(neutral_ratio);
    float purity_amount = purity_scale;
    if (all(greaterThanEqual(source_ratio, vec3(0.0))) && neutral_ratio > 0.0 && purity_amount > 1.0) {
      for (int cone = 0; cone < 3; ++cone) {
        if (purity_direction[cone] < 0.0) {
          purity_amount = min(purity_amount, neutral_ratio / -purity_direction[cone]);
        }
      }
      source_ratio = max(vec3(neutral_ratio) + purity_amount * purity_direction, vec3(0.0));
    } else {
      source_ratio = vec3(neutral_ratio) + purity_amount * purity_direction;
    }
  }

  Psycho35Reference reference;
  reference.response_power = cone_response_exponent;
  vec3 anchor_target = (gamut_compression_mode == 0)
                           ? (lms_to_bt709 * anchor_in)
                           : (lms_to_bt2020 * anchor_in);
  float neutral_yf_limit = peak_value * dot(PSYCHO35_YF_WEIGHTS, anchor_in)
                           / max(anchor_target.x, max(anchor_target.y, anchor_target.z));
  reference.response_compression = (compression == 0.0)
                                       ? max(1.85 / (log(neutral_yf_limit / dot(PSYCHO35_YF_WEIGHTS, anchor_out)) / log(10.0)), 1.0)
                                       : compression;
  reference.peak = peak_value;
  reference.target = gamut_compression_mode;
  reference.anchor_power = pow(anchor_out / (d65_white_lms * reference.peak), vec3(reference.response_compression));
  reference.input_exponent = reference.response_power * reference.response_compression / (vec3(1.0) - reference.anchor_power);

  source_ratio = max(source_ratio, vec3(0.0));
  if (source_ratio == vec3(0.0)) return vec3(0.0);

  float drive = max(abs(source_ratio.x), max(abs(source_ratio.y), abs(source_ratio.z)));
  reference.source_ratio = source_ratio / drive;
  reference.log_source_ratio = log(vec3(
      (reference.source_ratio.x != 0.0) ? reference.source_ratio.x : 1.0,
      (reference.source_ratio.y != 0.0) ? reference.source_ratio.y : 1.0,
      (reference.source_ratio.z != 0.0) ? reference.source_ratio.z : 1.0));
  float exposure_stops = log2(drive);
  Psycho35Sample actual = psycho35_ReferenceAt(reference, exposure_stops);

  if (gamut_compression == 0.0 || fit_mode == 0) {
    return vec3(actual.mean) + psycho35_TargetResidual(actual.residual, 0, d65_white_lms, lms_to_bt709, lms_to_bt2020);
  }
  if (actual.residual == vec3(0.0)) return vec3(actual.mean);

  vec3 target_displacement = psycho35_TargetResidual(actual.residual, reference.target, d65_white_lms, lms_to_bt709, lms_to_bt2020);
  if (fit_mode == 1) {
    vec3 clipped = clamp(vec3(actual.mean) + target_displacement, vec3(0.0), vec3(reference.peak));
    if (reference.target != 0) {
      clipped = PSYCHO35_BT2020_TO_BT709 * clipped;
    }
    return mix(vec3(actual.mean) + psycho35_TargetResidual(actual.residual, 0, d65_white_lms, lms_to_bt709, lms_to_bt2020), clipped, gamut_compression);
  }
  if (fit_power == 0.0 || fit_mode == 2) {
    float scale = 1.0;
    for (int channel = 0; channel < 3; ++channel) {
      if (target_displacement[channel] > 0.0) {
        scale = min(scale, actual.headroom / target_displacement[channel]);
      } else if (target_displacement[channel] < 0.0) {
        scale = min(scale, actual.mean / -target_displacement[channel]);
      }
    }
    scale = mix(1.0, scale, gamut_compression);
    return vec3(actual.mean) + psycho35_TargetResidual(actual.residual * scale, 0, d65_white_lms, lms_to_bt709, lms_to_bt2020);
  }
  if (fit_power == 2.0) {
    vec3 pressure = vec3(0.0);
    bool endpoint_contact = false;
    for (int channel = 0; channel < 3; ++channel) {
      if (target_displacement[channel] != 0.0) {
        float available = (target_displacement[channel] > 0.0) ? actual.headroom : actual.mean;
        if (available == 0.0) {
          endpoint_contact = true;
        } else {
          pressure[channel] = abs(target_displacement[channel]) / available;
        }
      }
    }
    if (endpoint_contact) {
      return vec3(actual.mean) + psycho35_TargetResidual(actual.residual * (1.0 - gamut_compression), 0, d65_white_lms, lms_to_bt709, lms_to_bt2020);
    }
    float normalization = max(1.0, max(pressure.x, max(pressure.y, pressure.z)));
    if (!any(isnan(pressure)) && !any(isinf(pressure))) {
      float inverse_normalization = 1.0 / normalization;
      vec3 normalized_pressure = pressure / normalization;
      float scale = inverse_normalization * inversesqrt(
          inverse_normalization * inverse_normalization
          + normalized_pressure.x * normalized_pressure.x
          + normalized_pressure.y * normalized_pressure.y
          + normalized_pressure.z * normalized_pressure.z);
      scale = mix(1.0, scale, gamut_compression);
      return vec3(actual.mean) + psycho35_TargetResidual(actual.residual * scale, 0, d65_white_lms, lms_to_bt709, lms_to_bt2020);
    }
  }

  vec3 log_pressure = vec3(uintBitsToFloat(0xff800000u));
  bool endpoint_contact = false;
  for (int channel = 0; channel < 3; ++channel) {
    if (target_displacement[channel] != 0.0) {
      float available = (target_displacement[channel] > 0.0) ? actual.headroom : actual.mean;
      if (available == 0.0) {
        endpoint_contact = true;
      } else {
        log_pressure[channel] = log(abs(target_displacement[channel])) - log(available);
      }
    }
  }
  float largest_log = max(0.0, max(log_pressure.x, max(log_pressure.y, log_pressure.z)));
  vec3 scaled_pressure = exp(fit_power * (log_pressure - vec3(largest_log)));
  float scale = endpoint_contact
                    ? 0.0
                    : exp(-largest_log - log(exp(-fit_power * largest_log)
                                             + scaled_pressure.x + scaled_pressure.y + scaled_pressure.z)
                                             / fit_power);
  scale = mix(1.0, scale, gamut_compression);
  return vec3(actual.mean) + psycho35_TargetResidual(actual.residual * scale, 0, d65_white_lms, lms_to_bt709, lms_to_bt2020);
}

#endif

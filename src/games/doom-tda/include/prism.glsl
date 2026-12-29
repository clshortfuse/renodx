// MIT License
//
// Copyright (c) 2026 OopyDoopy
// Ported from OopyDoopy/Prism-Primary-Tool (reference/prism.hlsl v1.1.1).

#ifndef SRC_DOOMTDA_INCLUDE_PRISM_GLSL_
#define SRC_DOOMTDA_INCLUDE_PRISM_GLSL_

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

float PrismCInfinityTransition(float position) {
  position = clamp(position, 0.0, 1.0);
  return 1.0 / (1.0 + exp2((1.0 - 2.0 * position) / max(position * (1.0 - position), 1e-12)));
}

float PrismReinhardCInfinityShoulder(float color, float peak, float anchor, float white_clip) {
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
  float start = (start_pos >= 1.0) ? 1.0 : PrismCInfinityTransition(start_pos);
  return sign(color) * (anchor + mix(dist, reinhard, start));
}

vec3 PrismReinhardCInfinityShoulder(vec3 color, float peak, float anchor, float white_clip) {
  return vec3(
      PrismReinhardCInfinityShoulder(color.r, peak, anchor, white_clip),
      PrismReinhardCInfinityShoulder(color.g, peak, anchor, white_clip),
      PrismReinhardCInfinityShoulder(color.b, peak, anchor, white_clip));
}

float PrismGamutSmoothUnitLimit(float demand) {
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

vec3 PrismBT709ToGamut(vec3 c, int mode) {
  if (mode == 2) return PRISM_BT709_TO_P3 * c;
  if (mode == 3) return PRISM_BT709_TO_BT2020 * c;
  return c;
}

vec3 PrismGamutToBT709(vec3 c, int mode) {
  if (mode == 2) return inverse(PRISM_BT709_TO_P3) * c;
  if (mode == 3) return inverse(PRISM_BT709_TO_BT2020) * c;
  return c;
}

vec3 PrismTonemap(vec3 bt709, float peak, float anchor_in, float anchor_out, float attenuation, int output_gamut) {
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
  vec3 shouldered = PrismReinhardCInfinityShoulder(color * anchor_scale, peak, anchor_out, 100.0);

  float y = dot(color, y_weights);
  vec3 guarded = shouldered;
  if (y > 1e-9 && output_gamut != 0) {
    float y_shouldered = PrismReinhardCInfinityShoulder(y * anchor_scale, peak, anchor_out, 100.0);
    vec3 ref_lum = color * (y_shouldered / y);
    vec3 origin = PrismBT709ToGamut(outset * ref_lum, output_gamut);
    vec3 delta = PrismBT709ToGamut(outset * (shouldered - ref_lum), output_gamut);
    float floor_eps = max(max(origin.x, max(origin.y, origin.z)), 1e-6) * 1e-5;
    float demand = 0.0;
    for (int i = 0; i < 3; ++i) {
      if (delta[i] < 0.0) {
        demand = max(demand, -delta[i] / (max(origin[i], 0.0) + floor_eps));
      }
    }
    if (demand > 0.0) {
      guarded = mix(ref_lum, shouldered, PrismGamutSmoothUnitLimit(demand) / demand);
    }
  }

  vec3 out709 = outset * guarded;
  out709 = vec3(
      (!isnan(out709.r) && !isinf(out709.r)) ? out709.r : 0.0,
      (!isnan(out709.g) && !isinf(out709.g)) ? out709.g : 0.0,
      (!isnan(out709.b) && !isinf(out709.b)) ? out709.b : 0.0);
  if (output_gamut == 0) return max(out709, vec3(0.0));
  vec3 target = PrismBT709ToGamut(out709, output_gamut);
  return max(PrismGamutToBT709(clamp(target, vec3(0.0), vec3(max(peak, 1e-6))), output_gamut), vec3(0.0));
}

#endif  // SRC_DOOMTDA_INCLUDE_PRISM_GLSL_

// MIT License
//
// Copyright (c) 2026 Musa Haji
// Copyright (c) 2026 OopyDoopy / KickFister / Jon

#ifndef SRC_DOOMTDA_INCLUDE_PRISM_GLSL_
#define SRC_DOOMTDA_INCLUDE_PRISM_GLSL_

const float PRISM_ANCHOR = 0.18;

// GLSL mat3 is column-major; columns below match row-major HLSL prismInset/prismOutset.
const mat3 PRISM_INSET = mat3(
    vec3(0.726346493, 0.134236977, 0.072639547),
    vec3(0.166654825, 0.700138867, 0.060120508),
    vec3(0.106998682, 0.165624142, 0.867239952));

const mat3 PRISM_OUTSET = mat3(
    vec3(1.450212359, -0.253468722, -0.103896290),
    vec3(-0.335329264, 1.510707617, -0.076639965),
    vec3(-0.114883065, -0.257238865, 1.180536270));

vec3 PrismReinhardPiecewiseSmooth(vec3 color, float peak, float anchor) {
  color = max(color, vec3(0.0));
  peak = max(peak, 1e-6);
  anchor = clamp(anchor, 0.0, peak);
  vec3 distance = max(color - vec3(anchor), vec3(0.0));
  float range = max(peak - anchor, 1e-6);
  vec3 t = distance / range;
  vec3 shoulder = exp(vec3(-0.01) / max(t * t, vec3(1e-6)));
  return min(color, vec3(anchor)) + range * t / (vec3(1.0) + t * shoulder);
}

vec3 PrismTonemap(vec3 color, float peak, float anchor) {
  color = max(color, vec3(0.0));
  color = PRISM_INSET * color;
  color = PrismReinhardPiecewiseSmooth(color, peak, anchor);
  color = PRISM_OUTSET * color;
  color = vec3(
      (!isnan(color.r) && !isinf(color.r)) ? color.r : 0.0,
      (!isnan(color.g) && !isinf(color.g)) ? color.g : 0.0,
      (!isnan(color.b) && !isinf(color.b)) ? color.b : 0.0);
  return max(color, vec3(0.0));
}

vec3 PrismTonemap(vec3 color, float peak) {
  return PrismTonemap(color, peak, PRISM_ANCHOR);
}

#endif  // SRC_DOOMTDA_INCLUDE_PRISM_GLSL_

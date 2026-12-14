// MIT License
//
// Copyright (c) 2026 Musa Haji
// Copyright (c) 2026 OopyDoopy / KickFister / Jon

#ifndef SRC_GAMES_ACLIBERATION_PRISMTM_HLSL_
#define SRC_GAMES_ACLIBERATION_PRISMTM_HLSL_

static const float prismAnchor = 0.18f;

static const float3x3 prismInset = float3x3(
    0.726346493f, 0.166654825f, 0.106998682f,
    0.134236977f, 0.700138867f, 0.165624142f,
    0.072639547f, 0.060120508f, 0.867239952f);

static const float3x3 prismOutset = float3x3(
    1.450212359f, -0.335329264f, -0.114883065f,
    -0.253468722f, 1.510707617f, -0.257238865f,
    -0.103896290f, -0.076639965f, 1.180536270f);

float3 prismReinhardPiecewiseSmooth(float3 color, float peak, float anchor) {
  color = max(color, 0.f);
  peak = max(peak, 1e-6f);
  anchor = clamp(anchor, 0.f, peak);
  float3 distance = max(color - anchor, 0.f);
  float range = max(peak - anchor, 1e-6f);
  float3 t = distance / range;
  float3 shoulder = exp(-0.01f / max(t * t, 1e-6f));
  return min(color, anchor) + range * t / (1.f + t * shoulder);
}

float3 prism(float3 color, float peak) {
  color = max(color, 0.f);
  color = mul(prismInset, color);
  color = prismReinhardPiecewiseSmooth(color, peak, prismAnchor);
  color = mul(prismOutset, color);
  color = float3(
      isfinite(color.r) ? color.r : 0.f,
      isfinite(color.g) ? color.g : 0.f,
      isfinite(color.b) ? color.b : 0.f);
  return max(color, 0.f);
}

#endif  // SRC_GAMES_ACLIBERATION_PRISMTM_HLSL_

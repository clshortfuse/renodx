#include "shared.h"

cbuffer cb0 : register(b0) {
  float4 cb0[4];
}
Texture2D<float4> t0 : register(t0);
Texture2D<float4> t1 : register(t1);
SamplerState s0 : register(s0);
SamplerState s1 : register(s1);

float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
  float4 bloom = t1.Sample(s0, uv);
  float4 scene = t0.Sample(s1, uv);
  // CUSTOM: Attenuate only the bloom contribution; an unbound buffer keeps vanilla strength.
  return float4(mad(bloom.rgb, cb0[3].z * (1.f - shader_injection.bloom_reduction), scene.rgb), scene.a);
}

#include "shared.h"

// Baseline reconstructed from the original ps_4_0 disassembly: scene RGB
// passes through unchanged; alpha holds the depth-derived blur amount.
cbuffer cb0 : register(b0) {
  float4 cb0[3];
}
cbuffer cb1 : register(b1) {
  float4 cb1[8];
}
Texture2D<float4> t0 : register(t0);
Texture2D<float4> t1 : register(t1);
SamplerState s0 : register(s0);
SamplerState s1 : register(s1);

float4 main(
    float4 position : SV_Position,
    float2 texcoord0 : TEXCOORD0,
    float2 texcoord1 : TEXCOORD1) : SV_Target {
  float4 r0 = t1.Sample(s1, texcoord1);
  r0.x = mad(cb1[7].x, r0.x, cb1[7].y);
  r0.x = 1.f / r0.x;
  r0.y = r0.x - cb0[2].w;
  r0.x = r0.x + 0.00001f;
  r0.y = abs(r0.y) * cb0[2].z;
  r0.x = r0.y / r0.x;
  r0.x = r0.x - cb0[2].y;
  r0.x = max(r0.x, 0.f);
  float4 output;
  output.a = min(r0.x, cb0[2].x);
  r0 = t0.Sample(s0, texcoord1);
  output.rgb = r0.rgb;
  // CUSTOM: Scale only the original circle-of-confusion mask.
  if (shader_injection.peak_white_nits > 0.f) {
    output.a *= shader_injection.custom_depth_of_field;
  }
  return output;
}
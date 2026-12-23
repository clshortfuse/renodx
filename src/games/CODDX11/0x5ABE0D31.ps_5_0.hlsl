// H1 (MWR) world motion vectors (0x5ABE0D31)
#include "./shared.h"

Texture2D<float4> t2 : register(t2);
SamplerState s0_s : register(s0);

cbuffer cb2 : register(b2) {
  float4 cb2[27];
}

#define cmp -

void main(
    float4 v0 : SV_POSITION0,
    float4 v1 : TEXCOORD0,
    out float4 o0 : SV_TARGET0) {
  float4 r0, r1;
  o0.zw = float2(0, 0);

  r0.z = t2.SampleLevel(s0_s, v1.xy, 0).x;  // depth

  // Motion vectors for viewmodel are just the world behind it scaled ~1000x
  if (r0.z >= 0.9f) {
    o0.xy = float2(0, 0);
    return;
  }

  r0.xy = v1.xy;
  r0.w = 1;
  r1.x = dot(r0.xyzw, cb2[6].xyzw);
  r1.y = dot(r0.xyzw, cb2[7].xyzw);
  r0.x = dot(r0.xyzw, cb2[8].xyzw);
  r0.xy = r1.xy / r0.xx;
  r0.xy = v1.xy + -r0.xy;      // linear uv space
  r0.xy = cb2[26].xy * r0.xy;  // scale by internal resolution

  // Encoding (unclamped for upgraded FP16 motion vector RT)
  r0.zw = float2(0.25, 0.25) * abs(r0.xy);
  r0.zw = min(float2(1, 1), r0.zw);
  r1.xy = float2(-4, -4) + abs(r0.xy);
  r0.xy = cmp(r0.xy >= float2(0, 0));
  r1.xy = saturate(float2(0.027777778, 0.027777778) * r1.xy);
  r1.xy = sqrt(r1.xy);
  r0.zw = -r1.xy + r0.zw;
  r0.zw = r0.zw * float2(0.5, 0.5) + r1.xy;
  r0.xy = r0.xy ? r0.zw : -r0.zw;

  o0.xy = r0.xy;
}

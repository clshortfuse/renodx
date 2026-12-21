// S1 (AW) / shared rolloff + exposure + bloom pass (0x32A122B5)
#include "./common.hlsl"

Texture2D<float4> t4 : register(t4);
Texture2D<float4> t2 : register(t2);

SamplerState s4_s : register(s4);
SamplerState s0_s : register(s0);

cbuffer cb4 : register(b4) {
  float4 cb4[4];
}

cbuffer cb2 : register(b2) {
  float4 cb2[30];
}

void main(
    float4 v0 : SV_POSITION0,
    float2 v1 : TEXCOORD0,
    out float4 o0 : SV_TARGET0) {
  float4 r0, r1;

  // Color + Bloom
  r0.xy = max(cb2[29].xy, v1.xy);
  r0.xy = min(cb2[29].zw, r0.xy);
  r0.xyz = t2.Sample(s0_s, r0.xy).xyz;

  r0.xyz = cb2[27].x * CUSTOM_BLOOM * r0.xyz;
  r1.xy = max(cb2[28].xy, v1.xy);
  r1.xy = min(cb2[28].zw, r1.xy);
  r1.xyz = t4.Sample(s4_s, r1.xy).xyz;
  r0.xyz = cb2[27].yyy * r1.xyz + r0.xyz;

  RolloffResult r = RolloffComplete(r0.xyz, cb4[0].x, cb4[1], cb4[2]);
  r0.xyz = r.color;
  o0.w = r.y;

  r0.xyz = pow(max(r0.xyz, 0.f), cb4[3].zzz);

  o0.xyz = r0.xyz;
}

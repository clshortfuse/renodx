// H1 (MWR) rolloff + exposure + bloom pass (0x5BD08BA5)
#include "./common.hlsl"

Texture2D<float4> t4 : register(t4);  // linear color
Texture2D<float4> t2 : register(t2);  // bloom

SamplerState s4_s : register(s4);
SamplerState s0_s : register(s0);

cbuffer cb4 : register(b4) {
  float4 cb4[4];
}

cbuffer cb2 : register(b2) {
  float4 cb2[33];
}

void main(
    float4 v0 : SV_POSITION0,
    float2 v1 : TEXCOORD0,
    out float4 o0 : SV_TARGET0) {
  float4 r0, r1;
  o0 = 0;

  // Bloom
  r0.xy = clamp(v1.xy, cb2[32].xy, cb2[32].zw);
  r0.xyz = t2.Sample(s0_s, r0.xy).xyz;
  r0.xyz = cb2[28].xxx * r0.xyz * CUSTOM_BLOOM;

  // Color
  r1.xy = clamp(v1.xy, cb2[31].xy, cb2[31].zw);
  r1.xyz = t4.Sample(s4_s, r1.xy).xyz;

  // Exposure & Bloom
  r1.xyz = cb2[28].y * r1.xyz;
  r0.xyz = r1.xyz + r0.xyz;

  RolloffResult r = RolloffComplete(r0.xyz, cb4[0].x, cb4[1], cb4[2]);
  r0.xyz = r.color;
  o0.w = r.y;

  // Gamma (not user, usually 1)
  r0.xyz = pow(max(r0.xyz, 0.f), cb4[3].z);

  o0.xyz = r0.xyz;
}

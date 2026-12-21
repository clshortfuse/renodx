// H2 (MW2CR) tonemap02 with UV distortion (0xA4860451)
#include "./h2_common.hlsl"

Texture2D<float4> t4 : register(t4);
Texture2D<float4> t3 : register(t3);
Texture2D<float4> t2 : register(t2);

SamplerState s4_s : register(s4);
SamplerState s2_s : register(s2);
SamplerState s0_s : register(s0);

cbuffer cb4 : register(b4) {
  float4 cb4[68];
}

cbuffer cb2 : register(b2) {
  float4 cb2[43];
}

void main(
    float4 v0 : SV_POSITION0,
    float2 v1 : TEXCOORD0,
    out float4 o0 : SV_TARGET0) {
  float4 r0, r1;

  // UV Distortion
  r0.x = cb2[41].x * cb2[20].x;
  r0.z = -cb2[20].w * cb2[41].z + v1.y;
  r1.x = v1.x;
  r1.y = 1;
  r0.xy = r1.xy + r0.xz;
  r0.zw = float2(0.5, 0.5) * r0.xy;
  r0.xy = t3.Sample(s2_s, r0.xy).xy;
  r0.xy = cb2[20].yy * r0.xy;
  r0.zw = t3.Sample(s2_s, r0.zw).xy;
  r0.zw = cb2[20].xx * r0.zw;
  r0.zw = float2(0.5, 0.5) * r0.zw;
  r0.xy = r0.xy * float2(0.5, 0.5) + r0.zw;
  r0.z = -cb2[42].w * 2 + v1.y;
  r0.z = saturate(1 + r0.z);
  r0.z = r0.z * r0.z;
  r0.z = cb2[41].w * r0.z;
  r0.xy = saturate(r0.xy * r0.zz + v1.xy);
  r0.zw = max(cb2[37].xy, r0.xy);
  r1.xyz = t4.Sample(s4_s, r0.xy).xyz;

  // Bloom
  r0.xy = min(cb2[37].zw, r0.zw);
  r0.xyz = t2.Sample(s0_s, r0.xy).xyz;
  r0.xyz = cb2[33].xxx * CUSTOM_BLOOM * r0.xyz;
  r0.xyz = cb2[33].yyy * r1.xyz + r0.xyz;

  H2TMState st = H2TMColorInit(r0.xyz);
  H2TMRolloff(st, cb4[0].x, cb4[1], cb4[2], cb4[3].z);
  H2TMLumaMatrix(st, cb4[65].xyz, cb4[66].xyz, cb4[67].xyz);
  H2TMGammaEncode(st);
  H2TMSaturationAndTint(st, cb2[0], cb2[1], cb2[2], cb2[3]);
  H2TMUpgradeAndTonemap(st);

  o0 = float4(st.rgb, 1.f);
}

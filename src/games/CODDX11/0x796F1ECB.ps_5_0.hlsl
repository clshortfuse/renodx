// H2 (MW2CR) rolloff pass (0x796F1ECB)
#include "./common.hlsl"

Texture2D<float4> t4 : register(t4);
SamplerState s4_s : register(s4);

cbuffer cb4 : register(b4) {
  float4 cb4[68];
}

cbuffer cb2 : register(b2) {
  float4 cb2[33];
}

void main(
    float4 v0 : SV_POSITION0,
    float2 v1 : TEXCOORD0,
    out float4 o0 : SV_TARGET0) {
  float4 r0;

  r0.xy = max(cb2[32].xy, v1.xy);
  r0.xy = min(cb2[32].zw, r0.xy);
  r0.xyz = t4.Sample(s4_s, r0.xy).xyz;

  RolloffResult r = RolloffComplete(r0.xyz, cb4[0].x, cb4[1], cb4[2]);
  r0.xyz = r.color;
  o0.w = r.y;

  r0.xyz = pow(max(r0.xyz, 0.f), cb4[3].z);

  o0.x = dot(r0.xyz, cb4[65].xyz);
  o0.y = dot(r0.xyz, cb4[66].xyz);
  o0.z = dot(r0.xyz, cb4[67].xyz);
  o0.xyz = max(o0.xyz, 0.f);
}

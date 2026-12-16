#include "./shared.h"

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[6];
}




void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  float3 v2 : TEXCOORD1,
  float3 v3 : TEXCOORD2,
  float4 v4 : TEXCOORD3,
  float4 v5 : TEXCOORD4,
  float3 v6 : TEXCOORD5,
  float4 v7 : TEXCOORD7,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2;

  r0.xyzw = t1.Sample(s1_s, v5.xy).xyzw;
  r1.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  float3 grab = r0.xyz;
  float3 sdr_grab = saturate(grab);
  r2.xyzw = v4.xyzw * r1.xyzw;
  r2.w = saturate(r2.w);
  float3 dodged = (r2.xyz < 1.f) ? (sdr_grab / max(1e-6f, 1.f - saturate(r2.xyz))) : r2.xyz;
  r0.xyz = lerp(r2.xyz, dodged, cb0[5].xxx);
  r2.xyz = r0.xyz * r2.www;
  r0.xyz = v6.xyz * r2.xyz;
  o0.xyz = saturate(r0.xyz + r2.xyz);
  if (RENODX_TONE_MAP_TYPE != 0.f) {
    o0.xyz += max(0.f, grab - sdr_grab) * cb0[5].xxx;
  }
  o0.w = r2.w;
}

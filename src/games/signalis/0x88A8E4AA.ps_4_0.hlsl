#include "./shared.h"

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[3];
}




void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  float2 in_v2_xy[1] : TEXCOORD1,
  out float4 o0 : SV_Target0)
{
  float4 v2 = 0;
  v2.xy = in_v2_xy[0];
  float4 r0,r1;

  r0.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  r1.xyzw = t1.Sample(s1_s, v2.xy).xyzw;
  float3 src = saturate(r0.xyz);
  float3 sdr = saturate(r1.xyz);
  float3 overlay_low = 2.f * sdr * src;
  float3 overlay_high = 1.f - (1.f - 2.f * (sdr - 0.5f)) * (1.f - src);
  float3 overlay = (sdr >= 0.5f) ? overlay_high : overlay_low;
  if (RENODX_TONE_MAP_TYPE != 0.f) {
    overlay += (r1.xyz - sdr);
  }
  o0.xyz = lerp((RENODX_TONE_MAP_TYPE == 0.f) ? sdr : r1.xyz, overlay, cb0[2].xxx);
  o0.w = saturate(r1.w);
}

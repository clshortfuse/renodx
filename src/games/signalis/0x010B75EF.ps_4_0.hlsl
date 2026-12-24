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

  r0.xyzw = t0.Sample(s0_s, v1.xy).xyzw * cb0[2].xxxx;
  r1.xyzw = t1.Sample(s1_s, v2.xy).xyzw;
  float3 sdr_base = saturate(r1.xyz);
  float3 screen_rgb = 1.f - (1.f - sdr_base) * (1.f - saturate(r0.xyz));
  o0.xyz = (RENODX_TONE_MAP_TYPE == 0.f) ? screen_rgb : (screen_rgb + (r1.xyz - sdr_base));
  o0.w = 1.f - (1.f - saturate(r1.w)) * (1.f - saturate(r0.w));
}

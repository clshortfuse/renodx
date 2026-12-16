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
  float2 v0 : TEXCOORD2,
  float4 v1 : TEXCOORD1,
  float4 v2 : SV_POSITION0,
  out float4 o0 : SV_Target0)
{
  float3 scene = t0.Sample(s0_s, v1.xy).xyz;
  float3 feedback = saturate(t1.Sample(s1_s, v1.xy).xyz * cb0[2].xxx);
  float3 sdr = saturate(scene);
  float3 screen = 1.f - (1.f - sdr) * (1.f - feedback);
  o0.xyz = (RENODX_TONE_MAP_TYPE == 0.f) ? screen : (screen + max(0.f, scene - sdr));
  o0.w = 1.0;
}

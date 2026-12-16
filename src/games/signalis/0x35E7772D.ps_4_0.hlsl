#include "./shared.h"

// ---- Created with 3Dmigoto v1.3.16 on Fri Jul 31 20:11:27 2026
Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[3];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  float2 w1 : TEXCOORD1,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xy = float2(-0.5,-0.5) + v1.xy;
  r0.xy = r0.xy + r0.xy;
  r0.x = dot(r0.xy, r0.xy);
  r1.x = cb0[2].y * r0.x * shader_injection.fx_vignette_blur;
  r0.x = max(0.f, -r0.x * cb0[2].x * shader_injection.fx_vignette + 1.f);
  r1.x = saturate(r1.x);
  r2.xyzw = t1.Sample(s1_s, w1.xy).xyzw;
  r2.xyzw = ((asuint(r2.xyzw) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r2.xyzw;
  r3.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  r3.xyzw = ((asuint(r3.xyzw) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r3.xyzw;
  r2.xyzw = -r3.xyzw + r2.xyzw;
  r1.xyzw = r1.xxxx * r2.xyzw + r3.xyzw;
  o0.xyzw = r1.xyzw * r0.xxxx;
  return;
}
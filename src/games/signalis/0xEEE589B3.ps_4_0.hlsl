#include "./shared.h"

// ---- Created with 3Dmigoto v1.3.16 on Fri Jul 31 20:11:30 2026
Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[4];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  out float4 o0 : SV_Target0)
{
  float4 r0;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xy = cb0[3].xx * cb0[2].xy * shader_injection.fx_chromatic_aberration;
  r0.zw = float2(-0.5,-0.5) + v1.xy;
  r0.zw = r0.zw + r0.zw;
  r0.xy = r0.xy * r0.zw;
  r0.z = dot(r0.zw, r0.zw);
  r0.xy = -r0.xy * r0.zz + v1.xy;
  r0.xyzw = t0.Sample(s0_s, r0.xy).xyzw;
  o0.y = r0.y;
  r0.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  o0.xzw = r0.xzw;
  return;
}
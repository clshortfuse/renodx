// ---- Created with 3Dmigoto v1.3.16 on Fri Oct 30 23:26:29 2026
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
  float4 v1 : TEXCOORD0,
  float2 v2 : TEXCOORD1,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  r1.x = cb0[2].x * r0.w;
  r2.xyzw = t1.Sample(s1_s, v2.xy).xyzw;
  // The damage vignette is the first image effect on MainScreen. Scene shaders
  // that output NaN or Inf wrote 0 into the UNORM target; the RGBA16F upgrade
  // keeps them, and the vignette blur spreads them into black squares. Store 0
  // as UNORM did, keeping negative and over-range values. fxc deletes isnan()
  // and isinf() at every optimization level, so test the exponent bits.
  r2.xyzw = ((asuint(r2.xyzw) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r2.xyzw;
  r0.xyzw = -r2.xyzw + r0.xyzw;
  o0.xyzw = r1.xxxx * r0.xyzw + r2.xyzw;
  return;
}

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[3];
}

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
  // Zero upstream NaN/Inf via exponent bits (fxc folds isnan/isinf away) before vignette blur
  // spreads them, while preserving negative and over-range values.
  r2.xyzw = ((asuint(r2.xyzw) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r2.xyzw;
  r0.xyzw = -r2.xyzw + r0.xyzw;
  o0.xyzw = r1.xxxx * r0.xyzw + r2.xyzw;
  return;
}

Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

#define cmp -


void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  out float4 o0 : SV_Target0)
{
  float4 r0;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  // LDR deferred decode (-log2(x)) turns 0 in R10G10B10A2_UNORM into +inf, which float targets
  // preserve into downstream fog/blur NaNs. Clamp zero to the last UNORM step and saturate alpha.
  r0.xyzw = log2(max(r0.xyzw, 1.0 / 1023.0));
  o0.xyzw = -r0.xyzw;
  o0.w = saturate(o0.w);
  return;
}

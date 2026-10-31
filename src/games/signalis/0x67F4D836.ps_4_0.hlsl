// ---- Created with 3Dmigoto v1.3.16 on Fri Oct 30 15:30:14 2026
Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);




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

  r0.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  // Unity's LDR deferred decode. The light buffer stays R10G10B10A2_UNORM, so
  // texels lit past its last step, and its alpha (always 0), read 0 and decode
  // to +inf. UNORM MainScreen clamped that to 1; the float upgrade keeps it,
  // and the global fog's lerp turns it into NaN that the blur passes spread
  // into black squares. Read 0 as the last step instead, and keep UNORM alpha.
  r0.xyzw = log2(max(r0.xyzw, 1.0 / 1023.0));
  o0.xyzw = -r0.xyzw;
  o0.w = saturate(o0.w);
  return;
}

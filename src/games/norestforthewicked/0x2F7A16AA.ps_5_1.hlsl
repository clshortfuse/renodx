// ---- Created with 3Dmigoto v1.3.16 on Sun Dec 27 10:23:43 2026
// CUSTOM: retain the game's gamut conversion, alpha and PQ encoding.
#include "./shared.h"
Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[7];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3,r4,r5;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  r1.xyz = cmp(float3(0.0404499993,0.0404499993,0.0404499993) >= r0.xyz);
  r2.xyz = float3(0.0773993805,0.0773993805,0.0773993805) * r0.xyz;
  r3.xyz = cmp(r0.xyz < float3(1,1,1));
  r4.xyz = float3(0.0549999997,0.0549999997,0.0549999997) + r0.xyz;
  r4.xyz = float3(0.947867334,0.947867334,0.947867334) * r4.xyz;
  r4.xyz = log2(r4.xyz);
  r4.xyz = float3(2.4000001,2.4000001,2.4000001) * r4.xyz;
  r4.xyz = exp2(r4.xyz);
  r5.xyz = log2(r0.xyz);
  r5.xyz = float3(2.20000005,2.20000005,2.20000005) * r5.xyz;
  r5.xyz = exp2(r5.xyz);
  r3.xyz = r3.xyz ? r4.xyz : r5.xyz;
  r1.xyz = r1.xyz ? r2.xyz : r3.xyz;
  r1.xyz = asuint(cb0[5].www) ? r1.xyz : r0.xyz;
  if (asuint(cb0[5].z) == 0) {
    r2.xyz = cmp(r1.xyz < float3(0.00313080009,0.00313080009,0.00313080009));
    r3.xyz = float3(12.9200001,12.9200001,12.9200001) * r1.xyz;
    r4.xyz = log2(abs(r1.xyz));
    r4.xyz = float3(0.416666657,0.416666657,0.416666657) * r4.xyz;
    r4.xyz = exp2(r4.xyz);
    r4.xyz = r4.xyz * float3(1.05499995,1.05499995,1.05499995) + float3(-0.0549999997,-0.0549999997,-0.0549999997);
    r0.xyz = r2.xyz ? r3.xyz : r4.xyz;
  } else {
    r1.w = cmp(asint(cb0[5].z) == 4);
    if (r1.w != 0) {
      r1.w = 9.99999975e-005 * cb0[5].x;
      // CUSTOM: scene is in units of UI white. Resolve only linear HDR10
      // compositions before the engine's luminance-dependent gamut mix.
      if (WickedDRTEnabled() && asuint(cb0[5].w) == 0u && cb0[5].x > 0.f) {
        r1.xyz *= RENODX_GRAPHICS_WHITE_NITS / cb0[5].x;
      }
      r2.x = dot(float3(0.627403975,0.329281986,0.0433136001), r1.xyz);
      r2.y = dot(float3(0.0457456,0.941776991,0.0124771995), r1.xyz);
      r2.z = dot(float3(-0.00121054996,0.0176040996,0.983606994), r1.xyz);
      r3.x = dot(float3(0.710796118,0.247670293,0.0415336005), r1.xyz);
      r3.y = dot(float3(0.0434204005,0.943510771,0.0130687999), r1.xyz);
      r3.z = dot(float3(-0.00108149997,0.0272474997,0.973834097), r1.xyz);
      r2.w = max(r1.x, r1.y);
      r2.w = max(r2.w, r1.z);
      r2.w = -2 + r2.w;
      r2.w = saturate(0.125 * r2.w);
      r3.w = 1 + -r2.w;
      r3.xyz = r2.www * r3.xyz;
      r2.xyz = r3.www * r2.xyz + r3.xyz;
      r2.w = 1 + -cb0[5].y;
      r3.x = dot(float3(0.627403975,0.329281986,0.0433136001), r1.xyz);
      r3.y = dot(float3(0.0690969974,0.919539988,0.0113612004), r1.xyz);
      r3.z = dot(float3(0.0163915996,0.088013202,0.895595014), r1.xyz);
      r2.xyz = cb0[5].yyy * r2.xyz;
      r2.xyz = r2.www * r3.xyz + r2.xyz;
      r2.xyz = r2.xyz * r1.www;
      r2.xyz = log2(abs(r2.xyz));
      r2.xyz = float3(0.159301758,0.159301758,0.159301758) * r2.xyz;
      r2.xyz = exp2(r2.xyz);
      r3.xyz = r2.xyz * float3(18.8515625,18.8515625,18.8515625) + float3(0.8359375,0.8359375,0.8359375);
      r2.xyz = r2.xyz * float3(18.6875,18.6875,18.6875) + float3(1,1,1);
      r2.xyz = r3.xyz / r2.xyz;
      r2.xyz = log2(r2.xyz);
      r2.xyz = float3(78.84375,78.84375,78.84375) * r2.xyz;
      r0.xyz = exp2(r2.xyz);
    } else {
      r1.w = cmp(asint(cb0[5].z) == 6);
      r2.x = cb0[5].x / cb0[6].x;
      r3.x = dot(float2(0.822462022,0.177537993), r1.xy);
      r3.y = dot(float2(0.0331940018,0.966805995), r1.xy);
      r3.z = dot(float3(0.0170830004,0.0723970011,0.910520017), r1.xyz);
      r2.xyz = r3.xyz * r2.xxx;
      r2.xyz = log2(abs(r2.xyz));
      r2.xyz = float3(0.454545468,0.454545468,0.454545468) * r2.xyz;
      r2.xyz = exp2(r2.xyz);
      r2.w = 0.0125000002 * cb0[5].x;
      r1.xyz = r2.www * r1.xyz;
      r0.xyz = r1.www ? r2.xyz : r1.xyz;
    }
  }
  o0.xyzw = r0.xyzw;
  return;
}

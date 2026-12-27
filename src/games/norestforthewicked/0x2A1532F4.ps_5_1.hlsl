// ---- Created with 3Dmigoto v1.3.16 on Sun Dec 27 14:48:47 2026
// CUSTOM: pre-HUD scene, after DLSS and sharpening.
#include "./shared.h"
Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[2];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_POSITION0,
  linear noperspective float2 v1 : TEXCOORD0,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3;
  uint4 bitmask, uiDest;
  float4 fDest;

  // CUSTOM: only paired with the scene pass. Decode peak-normalized HDR
  // into units of UI white before alpha blending, bypassing native remapping.
  [branch]
  if (WickedDRTEnabled()) {
    float4 custom_scene = t0.Sample(s0_s, v1.xy);
    o0 = float4(custom_scene.rgb * (RENODX_PEAK_WHITE_NITS / RENODX_GRAPHICS_WHITE_NITS), custom_scene.a);
    return;
  }
  r0.x = cb0[0].z / cb0[0].x;
  r0.xy = float2(9.99999975e-005,-0.999899983) + r0.xx;
  r0.x = r0.x / r0.y;
  r0.y = 0.5 * r0.x;
  r0.z = -0.5 + r0.x;
  r0.y = r0.y / r0.z;
  r0.y = 1 + -r0.y;
  r0.z = 1 + -cb0[1].z;
  r0.z = max(9.99999975e-005, r0.z);
  r1.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  r1.xyz = max(float3(0,0,0), r1.xyz);
  o0.w = r1.w;
  r2.xyz = -cb0[1].zzz + r1.xyz;
  r1.xyz = min(cb0[1].zzz, r1.xyz);
  r2.xyz = max(float3(0,0,0), r2.xyz);
  r3.xyz = r2.xyz / r0.zzz;
  r3.xyz = float3(1,1,1) + r3.xyz;
  r2.xyz = r2.xyz / r3.xyz;
  r1.xyz = r2.xyz + r1.xyz;
  r1.w = dot(r1.xyz, float3(0.212670997,0.715160012,0.0721689984));
  r2.xyzw = r1.xyzw * r0.xxxx;
  r3.xyzw = -r1.xyzw + r0.xxxx;
  r2.xyzw = r2.xyzw / r3.xyzw;
  r0.xyzw = r2.xyzw + r0.yyyy;
  r2.xyzw = float4(1.00010002,1.00010002,1.00010002,1.00010002) + -r1.xyzw;
  r2.xyzw = r1.xyzw / r2.xyzw;
  r3.xyzw = cmp(float4(0.5,0.5,0.5,0.5) < r1.xyzw);
  r1.w = 9.99999975e-005 + r1.w;
  r1.xyz = r1.xyz / r1.www;
  r0.xyzw = r3.xyzw ? r0.xyzw : r2.xyzw;
  r1.xyz = r1.xyz * r0.www;
  r0.xyz = cb0[0].yyy * r0.xyz;
  r0.w = 1 + -cb0[0].y;
  o0.xyz = r0.www * r1.xyz + r0.xyz;
  return;
}

// ---- Created with 3Dmigoto v1.3.16 on Fri Nov 27 09:04:11 2026
#include "./shared.h"  // CUSTOM:
Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb2 : register(b2)
{
  float4 cb2[22];
}

cbuffer cb1 : register(b1)
{
  float4 cb1[8];
}

cbuffer cb0 : register(b0)
{
  float4 cb0[10];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_POSITION0,
  float4 v1 : TEXCOORD0,
  float3 v2 : TEXCOORD1,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xyzw = t0.Sample(s0_s, v1.xy).xyzw;

  // CUSTOM: Reproject jittered depth with the unjittered camera matrices.
  float2 custom_jitter = float2(shader_injection.motion_jitter_x, shader_injection.motion_jitter_y);
  if (any(custom_jitter != 0.f)) {
    float2 custom_ndc = v1.xy * float2(2.f, -2.f) + float2(-1.f, 1.f) - custom_jitter;
    float4 custom_world = mul(float4(custom_ndc, r0.x, 1.f), shader_injection.current_clip_to_world);
    float4 custom_previous_clip = mul(custom_world, float4x4(cb0[6], cb0[7], cb0[8], cb0[9]));
    o0 = float4((custom_ndc - custom_previous_clip.xy / custom_previous_clip.w) * float2(0.5f, -0.5f), 0.f, 1.f);
    return;
  }

  r0.x = cb1[7].x * r0.x + cb1[7].y;
  r0.x = 1 / r0.x;
  r0.y = cb1[5].z / v2.z;
  r0.yzw = v2.xyz * r0.yyy;
  r0.xyz = r0.yzw * r0.xxx;
  r1.xyzw = cb2[19].xyzw * r0.yyyy;
  r1.xyzw = cb2[18].xyzw * r0.xxxx + r1.xyzw;
  r0.xyzw = cb2[20].xyzw * r0.zzzz + r1.xyzw;
  r0.xyzw = cb2[21].xyzw + r0.xyzw;
  r1.xyz = cb0[7].xyw * r0.yyy;
  r1.xyz = cb0[6].xyw * r0.xxx + r1.xyz;
  r1.xyz = cb0[8].xyw * r0.zzz + r1.xyz;
  r1.xyz = cb0[9].xyw * r0.www + r1.xyz;
  r1.xy = r1.xy / r1.zz;
  r1.xy = float2(1,1) + r1.xy;
  r1.x = 0.5 * r1.x;
  r1.z = -r1.y * 0.5 + 1;
  r2.xyz = cb0[3].xyw * r0.yyy;
  r2.xyz = cb0[2].xyw * r0.xxx + r2.xyz;
  r0.xyz = cb0[4].xyw * r0.zzz + r2.xyz;
  r0.xyz = cb0[5].xyw * r0.www + r0.xyz;
  r0.xy = r0.xy / r0.zz;
  r0.xy = float2(1,1) + r0.xy;
  r0.x = 0.5 * r0.x;
  r0.z = -r0.y * 0.5 + 1;
  o0.xy = r0.xz + -r1.xz;
  o0.zw = float2(0,1);
  return;
}
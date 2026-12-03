// Original body: 3Dmigoto decompilation of the captured native shader.
#include "shared.h"

Texture2D<float4> t0 : register(t0);
SamplerState s0_s : register(s0);
cbuffer cb2 : register(b2) { float4 cb2[22]; }
cbuffer cb1 : register(b1) { float4 cb1[8]; }
cbuffer cb0 : register(b0) { float4 cb0[10]; }

void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  float3 v2 : TEXCOORD1,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  r0.x = cb1[7].x * r0.x + cb1[7].y;
  r0.x = 1 / r0.x;
  r0.y = cb1[5].z / v2.z;
  r0.yzw = v2.xyz * r0.yyy;
  r0.xyz = r0.yzw * r0.xxx;
  r1.xyzw = cb2[19].xyzw * r0.yyyy;
  r1.xyzw = cb2[18].xyzw * r0.xxxx + r1.xyzw;
  r0.xyzw = cb2[20].xyzw * r0.zzzz + r1.xyzw;
  r0.xyzw = cb2[21].xyzw + r0.xyzw;

  // CUSTOM: The native path above scales a perspective ray by reciprocal
  // depth. Orthographic pixels instead have independent XY and affine device
  // depth. Invert the actual current GPU VP, removing the measured raster
  // jitter first. Keep the original previous/current VP and UV encoding below.
  if (shader_injection.camera_orthographic_motion_enabled == 1.f
      && abs(cb0[2].w) < 0.00001f && abs(cb0[3].w) < 0.00001f
      && abs(cb0[4].w) < 0.00001f && abs(cb0[5].w - 1.f) < 0.00001f) {
    float3 custom_clip = float3(
        v1.x * 2.f - 1.f - shader_injection.camera_jitter_ndc_x,
        1.f - v1.y * 2.f - shader_injection.camera_jitter_ndc_y,
        t0.Sample(s0_s, v1.xy).x);
    float3 custom_rhs = custom_clip - cb0[5].xyz;
    float custom_determinant = dot(cb0[2].xyz, cross(cb0[3].xyz, cb0[4].xyz));
    r0 = float4(
        dot(custom_rhs, cross(cb0[3].xyz, cb0[4].xyz)),
        dot(cb0[2].xyz, cross(custom_rhs, cb0[4].xyz)),
        dot(cb0[2].xyz, cross(cb0[3].xyz, custom_rhs)),
        custom_determinant) / custom_determinant;
  }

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
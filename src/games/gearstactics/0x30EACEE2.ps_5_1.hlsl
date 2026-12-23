#include "./common.hlsl"

// ---- Created with 3Dmigoto v1.3.16 on Mon Nov 30 19:29:01 2026
Texture3D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[47];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : TEXCOORD0,
  float2 v1 : TEXCOORD1,
  float4 position : SV_Position,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3,r4,r5;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xyz = t0.SampleLevel(s0_s, v0.xy, 0).xyz;
  r0.w = cmp(0 >= cb0[46].x);
  if (r0.w != 0) {
    r1.xy = cb0[0].xy * v0.xy;
    r1.xy = (uint2)r1.xy;
    r1.xy = (int2)r1.xy & int2(1,1);
    r1.xy = (uint2)r1.xy;
    r1.xy = r1.xy * float2(2,2) + float2(-1,-1);
    r1.zw = (uint2)r1.xy;
    r0.w = 0.166666672 * cb0[40].y;
    r2.xy = (uint2)r1.zw;
    r3.x = cb0[0].z * r2.x;
    r3.y = 0;
    r1.zw = v0.xy + r3.xy;
    r3.xyz = t0.SampleLevel(s0_s, r1.zw, 0).xyz;
    r2.z = 0;
    r1.zw = r2.zy * cb0[0].zw + v0.xy;
    r2.xyz = t0.SampleLevel(s0_s, r1.zw, 0).xyz;
    r4.xyz = ddx_fine(r0.xyz);
    r1.xzw = -r4.xyz * r1.xxx + r0.xyz;
    r4.xyz = ddy_fine(r0.xyz);
    r4.xyz = -r4.xyz * r1.yyy + r0.xyz;
    r5.x = r3.y;
    r5.y = r1.z;
    r5.z = r2.y;
    r5.w = r4.y;
    r5.xyzw = -r5.xyzw + r0.yyyy;
    r1.y = max(abs(r5.x), abs(r5.y));
    r1.y = max(r1.y, abs(r5.z));
    r1.y = max(r1.y, abs(r5.w));
    r1.y = saturate(-v0.z * r1.y + 1);
    r0.w = -r1.y * r0.w;
    r1.xyz = r3.xyz + r1.xzw;
    r1.xyz = r1.xyz + r2.xyz;
    r1.xyz = r1.xyz + r4.xyz;
    r1.xyz = -r0.xyz * float3(4,4,4) + r1.xyz;
    r1.xyz = r1.xyz * r0.www + r0.xyz;
    r0.xyz = max(float3(0,0,0), r1.xyz);
  } else {
    r1.xy = float2(-0.5,-0.5) + v0.xy;
    r1.zw = r1.xy * -cb0[46].xx + v0.xy;
    r0.x = t0.SampleLevel(s0_s, r1.zw, 0).x;
    r1.xy = r1.xy * cb0[46].xx + v0.xy;
    r0.z = t0.SampleLevel(s0_s, r1.xy, 0).z;
  }
  r1.xyz = t1.SampleLevel(s0_s, v0.xy, 0).xyz;
  r1.xyz = cb0[38].xyz * r1.xyz;
  r0.xyz = r0.xyz * cb0[37].xyz + r1.xyz;
  r1.xy = v1.xy * float2(2,2) + float2(-1,-1);
  r1.xy = cb0[45].xx * r1.xy;
  r0.w = dot(r1.xy, r1.xy);
  r0.w = 1 + -r0.w;
  r0.w = max(0, r0.w);
  r0.w = r0.w * r0.w + -1;
  r0.w = saturate(cb0[45].y * r0.w + 1);
  r0.w = v0.z * r0.w;
  r0.xyz = r0.xyz * r0.www + float3(0.00300000003,0.00300000003,0.00300000003);
  r0.xyz = log2(r0.xyz);
  r0.xyz = saturate(r0.xyz * float3(0.0714285746,0.0714285746,0.0714285746) + float3(0.610726953,0.610726953,0.610726953));
  r0.xyz = r0.xyz * float3(0.96875,0.96875,0.96875) + float3(0.015625,0.015625,0.015625);
  r0.xyz = t2.Sample(s1_s, r0.xyz).xyz;
  o0.xyz = float3(1.04999995,1.04999995,1.04999995) * r0.xyz;
  if (GEARSTACTICS_CUSTOM_HDR_ENABLED) {
    // Dither before the BGRA8 scene write, with one offset for all channels.
    float noise = frac(52.9829189f * frac(dot(floor(position.xy), float2(0.06711056f, 0.00583715f)))) - 0.5f;
    o0.xyz += noise / 255.f;
  }
  o0.w = 0;
  return;
}

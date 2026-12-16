#include "../common.hlsl"

// ---- Created with 3Dmigoto v1.3.2 on Wed Nov 04 01:17:35 2026
Texture2D<float4> t7 : register(t7);

Texture2D<float4> t6 : register(t6);

Texture2D<float4> t5 : register(t5);

Texture2D<float4> t4 : register(t4);

Texture2D<float4> t3 : register(t3);

Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s7_s : register(s7);

SamplerState s6_s : register(s6);

SamplerState s5_s : register(s5);

SamplerState s4_s : register(s4);

SamplerState s3_s : register(s3);

SamplerState s2_s : register(s2);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb2 : register(b2)
{
  float4 cb2[1];
}

cbuffer cb1 : register(b1)
{
  float4 cb1[24];
}

cbuffer cb0 : register(b0)
{
  float4 cb0[19];
}

float SDRToneMapCurve(float x) {
  return ToneMapCurve2(x);
}

float HDRToneMapCurve(float x) {
  return ToneMapCurve2Extended(x);
}

// 3Dmigoto declarations
#define cmp -

void main(
  float4 v0 : SV_Position0,
  float4 v1 : TEXCOORD0,
  float2 v2 : TEXCOORD1,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xy = float2(1,1) + -cb0[6].zw;
  r0.xy = min(v2.xy, r0.xy);
  r0.xy = cb0[6].xy * r0.xy;
  r0.xy = t1.SampleLevel(s3_s, r0.xy, 0).xy;
  r0.xy = v2.xy + r0.xy;
  r0.zw = float2(1,1) + -cb0[3].zw;
  r0.zw = min(r0.xy, r0.zw);
  r0.zw = cb0[3].xy * r0.zw;
  r1.xyz = t2.SampleLevel(s0_s, r0.zw, 0).xyz;
  r0.zw = float2(1,1) + -cb0[8].zw;
  r0.zw = min(v2.xy, r0.zw);
  r0.zw = cb0[8].xy * r0.zw;
  r2.xyzw = t4.SampleLevel(s4_s, r0.zw, 0).xyzw;
  r2.xyzw = cb0[12].yyyy * r2.wxyz;
  r2.x = saturate(r2.x);
  r2.yzw = cb0[11].xyz * r2.yzw;
  r3.xyz = t3.SampleLevel(s7_s, v2.xy, 0).xyz;
  r0.z = dot(r3.xyz, float3(0.212500006,0.715399981,0.0720999986));
  r3.xyz = r3.xyz * r3.xyz + float3(0.0500000007,0.0500000007,0.0500000007);
  r3.xyz = float3(20,20,20) * r3.xyz;
  r0.z = -1 + r0.z;
  r0.z = cb0[12].z * r0.z + 1;
  r0.z = saturate(cb0[12].x * r0.z);
  r0.w = -r2.x * r0.z + 1;
  r2.xyz = r2.yzw * r0.zzz;
  r1.xyz = r1.xyz * r0.www + r2.xyz;
  r0.zw = float2(1,1) + -cb0[4].zw;
  r0.xy = min(r0.xy, r0.zw);
  r0.xy = cb0[4].xy * r0.xy;
  r0.x = t5.Sample(s1_s, r0.xy).x;
  r0.xyz = cb0[18].xyz * r0.xxx;
  r0.xyz = max(float3(0,0,0), r0.xyz);
  r0.xyz = r1.xyz + r0.xyz;
  r1.xy = float2(1,1) + -cb0[5].zw;
  r1.xy = min(v2.xy, r1.xy);
  r1.xy = cb0[5].xy * r1.xy;
  r1.xyz = t6.Sample(s2_s, r1.xy).xyz;
  r1.xyz = max(float3(0,0,0), r1.xyz);
  r0.xyz = r3.xyz * r1.xyz + r0.xyz;
  r1.y = cb0[2].x + -v2.y;
  r1.x = v2.x;
  r2.w = 1;
  r2.xz = cb0[1].xx;
  r1.xy = r2.zw + r1.xy;
  r0.w = dot(r1.xy, float2(103.918404,625.864014));
  r0.w = sin(r0.w);
  r0.w = 43758.5469 * r0.w;
  r1.w = frac(r0.w);
  r3.xyzw = cb2[0].xyxy * v2.xyxy;
  r3.xyzw = float4(0.5,0.5,0.75,0.75) * r3.xyzw;
  r3.xyzw = floor(r3.xyzw);
  r2.y = cb0[2].x;
  r2.zw = -r3.zw + r2.xy;
  r2.xy = r3.xy + r2.xy;
  r0.w = dot(r2.xy, float2(103.918404,625.864014));
  r0.w = sin(r0.w);
  r0.w = 43758.5469 * r0.w;
  r1.y = frac(r0.w);
  r2.xy = float2(1,1) + r2.zw;
  r0.w = dot(r2.xy, float2(103.918404,625.864014));
  r0.w = sin(r0.w);
  r0.w = 43758.5469 * r0.w;
  r1.z = frac(r0.w);
  r1.xyz = r1.yzw * cb0[1].yzw + cb0[2].yzw;
  r0.xyz = r0.xyz * r1.xyz + -cb0[15].xyz;
  r1.xy = v2.xy * float2(2,-2) + float2(-1,1);
  r1.xy = cb0[15].ww * r1.xy;
  r0.w = dot(r1.xy, r1.xy);
  r0.w = 1 + r0.w;
  r0.w = 1 / r0.w;
  r0.w = r0.w * r0.w;
  r0.xyz = r0.www * r0.xyz + cb0[15].xyz;
  r0.w = t0.Sample(s5_s, float2(0,0)).x;
  r0.xyz = r0.xyz / r0.www;

  float3 untonemapped = r0.rgb;

  r0.rgb = ToneMapAndGrade(untonemapped, t7, s6_s);

  r1.xyz = cb0[16].xyz + -r0.xyz;
  o0.xyz = cb0[16].www * r1.xyz + r0.xyz;

  o0.rgb = renodx::draw::RenderIntermediatePass(o0.rgb);
  o0.a = 0;

  // r1.xyz = r0.xyz * float3(2.50999999,2.50999999,2.50999999) + float3(0.0299999993,0.0299999993,0.0299999993);
  // r1.xyz = r1.xyz * r0.xyz;
  // r2.xyz = r0.xyz * float3(2.43000007,2.43000007,2.43000007) + float3(0.589999974,0.589999974,0.589999974);
  // r0.xyz = r0.xyz * r2.xyz + float3(0.140000001,0.140000001,0.140000001);
  // r0.xyz = saturate(r1.xyz / r0.xyz);

  // r0.xyz = log2(r0.xyz);
  // r0.xyz = cb1[23].www * r0.xyz;
  // r0.xyz = exp2(r0.xyz);
  // r0.xyz = min(float3(1,1,1), r0.xyz);
  // r0.yzw = r0.xyz * float3(0.9375,0.9375,0.9375) + float3(0.03125,0.03125,0);
  // r1.x = 16 * r0.w;
  // r1.x = frac(r1.x);
  // r0.w = r0.w * 16 + -r1.x;
  // r0.y = r0.y + r0.w;
  // r0.x = 0.0625 * r0.y;
  // r0.yw = float2(0.0625,0) + r0.xz;
  // r1.yzw = t7.SampleLevel(s6_s, r0.xz, 0).xyz;
  // r0.xyz = t7.SampleLevel(s6_s, r0.yw, 0).xyz;
  // r0.xyz = r0.xyz + -r1.yzw;
  // r0.xyz = r0.xyz * r1.xxx + r1.yzw;
  return;
}
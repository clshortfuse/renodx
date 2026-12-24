#include "./shared.h"

#define cmp
#define asfloatbits(value) asfloat((asuint(value) * 3u) * 0xaaaaaaabu)

Texture2D<float4> t8 : register(t8);

Texture2D<float4> t7 : register(t7);

Texture2D<float4> t6 : register(t6);

Texture2D<float4> t5 : register(t5);

Texture2D<float4> t4 : register(t4);

Texture2D<float4> t3 : register(t3);

Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s8_s : register(s8);

SamplerState s7_s : register(s7);

SamplerState s6_s : register(s6);

SamplerState s5_s : register(s5);

SamplerState s4_s : register(s4);

SamplerState s3_s : register(s3);

SamplerState s2_s : register(s2);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb5 : register(b5)
{
  float4 cb5[2];
}

cbuffer cb4 : register(b4)
{
  float4 cb4[2];
}

cbuffer cb3 : register(b3)
{
  float4 cb3[8];
}

cbuffer cb2 : register(b2)
{
  float4 cb2[1];
}

cbuffer cb1 : register(b1)
{
  float4 cb1[9];
}

cbuffer cb0 : register(b0)
{
  float4 cb0[20];
}




void main(
  float4 v0 : SV_POSITION0,
  float4 v1 : TEXCOORD0,
  float4 v2 : TEXCOORD1,
  float4 v3 : TEXCOORD2,
  float4 v4 : TEXCOORD3,
  float4 v5 : COLOR0,
  float4 v6 : TEXCOORD4,
  float4 v7 : TEXCOORD5,
  float2 in_v8_xy : TEXCOORD6,
  float in_v8_z : TEXCOORD8,
  float3 v9 : TEXCOORD7,
  float4 v10 : TEXCOORD10,
  out float4 o0 : SV_Target0)
{
  float4 v8 = 0;
  v8.xy = in_v8_xy;
  v8.z = in_v8_z;
  float4 r0,r1,r2,r3,r4,r5,r6,r7,r8,r9,r10;

  r0.xy = float2(-20.0,-20.0) * v6.xy;
  r0.zw = -v6.xy * float2(-20.0,-20.0) + v6.zw;
  r0.xy = cb0[4].ww * r0.zw + r0.xy;
  r0.zw = cb0[4].zz * r0.xy + -v7.xy;
  r1.xyzw = t0.Sample(s1_s, r0.zw).xyzw;
  r1.x = r1.x * r1.w;
  r0.zw = r1.xy * float2(2.0,2.0) + float2(-1.0,-1.0);
  r1.x = dot(r0.zw, r0.zw);
  r1.x = min(1.0, r1.x);
  r1.x = 1.0 + -r1.x;
  r1.x = sqrt(r1.x);
  r2.xyzw = cb0[4].zzzz * r0.xyxy;
  r2.xyzw = r2.xyzw * float4(0.5,0.5,0.100000001,0.100000001) + v7.xyxy;
  r3.xyzw = t0.Sample(s1_s, r2.xy).xyzw;
  r2.xyzw = t0.Sample(s1_s, r2.zw).xyzw;
  r3.x = r3.x * r3.w;
  r1.yz = r3.xy * float2(2.0,2.0) + float2(-1.0,-1.0);
  r1.w = dot(r1.yz, r1.yz);
  r3.xy = r1.yz + r0.zw;
  r0.z = min(1.0, r1.w);
  r0.z = 1.0 + -r0.z;
  r0.z = sqrt(r0.z);
  r3.z = r1.x * r0.z;
  r0.z = dot(r3.xyz, r3.xyz);
  r0.z = rsqrt(r0.z);
  r1.xyz = r3.xyz * r0.zzz;
  r4.x = v4.x;
  r0.w = 9.99999996e-12 + v4.w;
  r1.w = 0.5 * r0.w;
  r2.z = -r0.w * 0.5 + v4.y;
  r4.y = -r2.z * cb1[5].x + r1.w;
  r4.xy = r4.xy / r0.ww;
  r5.xyz = v4.zxy / r0.www;
  r4.zw = cb0[4].yy * r1.xy + r4.xy;
  r6.xyzw = t2.Sample(s2_s, r4.zw).xyzw;
  r7.xyzw = t1.Sample(s0_s, r4.zw).xyzw;
  r6.xyz = -r7.xyz + r6.xyz;
  r6.xyz = cb0[4].xxx * r6.xyz + r7.xyz;
  r7.xyzw = t3.Sample(s3_s, r5.yz).xyzw;
  r0.w = cb1[7].z * r5.x + cb1[7].w;
  r0.w = 1.0 / r0.w;
  r1.w = cb1[7].z * r7.x + cb1[7].w;
  r1.w = 1.0 / r1.w;
  r0.w = r1.w + -r0.w;
  r1.w = 1.0 / cb1[5].z;
  r1.w = -1.0 + r1.w;
  r1.w = cb1[8].w * r1.w + 1.0;
  r0.w = r0.w / r1.w;
  r5.x = saturate(abs(r0.w) / cb0[9].x);
  r7.xyz = cb0[8].xyz + -cb0[7].xyz;
  r7.xyz = r5.xxx * r7.xyz + cb0[7].xyz;
  r5.y = 1.0;
  r8.xyzw = t4.Sample(s4_s, r5.xy).xyzw;
  r1.w = 1.0 + -r5.x;
  r5.xyz = r8.xyz + -r7.xyz;
  r5.xyz = cb0[9].yyy * r5.xyz + r7.xyz;
  r5.xyz = r5.xyz + -r6.xyz;
  r2.z = -cb0[7].w + r8.w;
  r2.z = cb0[9].y * r2.z + cb0[7].w;
  r2.z = 1.0 + -r2.z;
  r3.w = -cb0[11].y * v5.x + 1.0;
  r3.w = r3.w + -abs(r0.w);
  r3.w = cb0[11].x * r3.w + abs(r0.w);
  r0.w = saturate(abs(r0.w) / cb0[19].w);
  r7.xyzw = t5.Sample(s5_s, v7.zw).xyzw;
  r4.z = 1.0 + -r7.x;
  r4.w = saturate(cb0[11].y * v5.y + r7.y);
  o0.w = saturate(-r4.w + r0.w);
  r0.w = r4.z + r3.w;
  r3.w = r0.w / cb0[13].x;
  r0.w = r0.w / cb0[14].x;
  r4.zw = r0.xy * cb0[13].yy + v7.xy;
  r7.xyzw = t6.Sample(s6_s, r4.zw).xyzw;
  r8.xyzw = cb0[13].yyzz * r0.xyxy;
  r9.xyzw = float4(0.5,0.5,-0.25,-0.25) * v7.xyxy;
  r9.xyzw = r8.zwzw * float4(0.100000001,0.100000001,0.200000003,0.200000003) + r9.xyzw;
  r10.xyzw = t6.Sample(s6_s, r9.xy).xyzw;
  r9.xyzw = t6.Sample(s6_s, r9.zw).xyzw;
  r4.z = r10.y + r9.y;
  r4.w = cb0[13].w * r4.z;
  r7.xy = r8.xy * float2(0.5,0.5) + r4.ww;
  r8.xyzw = t6.Sample(s6_s, r7.xy).xyzw;
  r4.w = r8.z * r7.z;
  r0.w = r3.w * r4.w + r0.w;
  r0.w = 1.0 + -r0.w;
  r0.w = saturate(cb0[10].w * r0.w);
  r3.w = cb0[9].z + r0.w;
  r1.w = saturate(-r1.w * r2.z + r3.w);
  r5.xyz = r1.www * r5.xyz + r6.xyz;
  r1.w = cb0[14].z * r1.w;
  r6.xy = r3.xy * r0.zz + r4.zz;
  r6.xy = r6.xy * cb0[14].yy + r4.xy;
  r7.xyzw = t8.Sample(s8_s, r4.xy).xyzw;
  r6.xyzw = t7.Sample(s7_s, r6.xy).xyzw;
  r4.xyw = r6.xyz + -r5.xyz;
  r6.x = v1.w;
  r6.y = v2.w;
  r6.z = v3.w;
  r6.xyz = cb1[4].xyz + -r6.xyz;
  r2.z = dot(r6.xyz, r6.xyz);
  r2.z = rsqrt(r2.z);
  r6.xyz = r6.xyz * r2.zzz;
  r8.x = v1.z;
  r8.y = v2.z;
  r8.z = v3.z;
  r2.z = dot(r8.xyz, r6.xyz);
  r2.z = 1.0 + -r2.z;
  r3.w = r2.z * r2.z;
  r3.w = r3.w * r3.w;
  r2.z = r3.w * r2.z;
  r2.z = cb0[14].w * r2.z;
  r1.w = saturate(r2.z * r1.w);
  r4.xyw = r1.www * r4.xyw + r5.xyz;
  r4.xyw = (RENODX_TONE_MAP_TYPE == 0.f) ? saturate(-r4.zzz * cb0[15].xxx + r4.xyw) : max(0.f, -r4.zzz * cb0[15].xxx + r4.xyw);
  r5.xyz = cb0[10].xyz * float3(3.0,3.0,3.0) + -r4.xyw;
  r4.xyw = r0.www * r5.xyz + r4.xyw;
  r0.w = saturate(cb0[19].x + r0.w);
  r1.w = -v2.z * v2.z + 1.0;
  r1.w = max(0.0, r1.w);
  r1.w = cb0[15].y + r1.w;
  r2.z = cb0[15].w * r4.z;
  r5.xy = r0.xy * float2(0.5,0.5) + r2.zz;
  r0.xy = -r4.zz * cb0[15].ww + r0.xy;
  r2.z = r4.z * r4.z;
  r2.z = cb0[18].y * r2.z;
  r5.zw = cb0[16].yy * v7.xy;
  r5.xy = r5.xy * cb0[16].xx + r5.zw;
  r0.xy = cb0[16].xx * r0.xy + r5.zw;
  r8.xyzw = t6.Sample(s6_s, r0.xy).xyzw;
  r5.xyzw = t6.Sample(s6_s, r5.xy).xyzw;
  r0.x = r5.x + -r8.x;
  r0.y = 1.0 + -r8.z;
  r0.x = asfloat(cmp(r0.x >= cb0[15].z) ? ~0u : 0u);
  r3.w = asfloatbits(asuint(r0.x) ? asuint(-1082130432) : asuint(-2147483648));
  r0.x = asfloatbits(asint(r0.x) & 1065353216);
  r0.y = r3.w + r0.y;
  r0.x = cb0[16].z * r0.y + r0.x;
  r4.xyz = r1.www * r0.xxx + r4.xyw;
  r4.xyz = max(0.f, r4.xyz);
  r0.x = saturate(r2.z * r0.x);
  r5.xyz = cb0[17].xyz + -r4.xyz;
  r7.yzw = cb3[5].xyz * v2.zzz;
  r7.yzw = cb3[4].xyz * v1.zzz + r7.yzw;
  r7.yzw = cb3[6].xyz * v3.zzz + r7.yzw;
  r0.y = dot(r7.yzw, r6.xyz);
  r0.y = 1.0 + -r0.y;
  r0.y = log2(r0.y);
  r1.w = 100.0 * cb0[18].x;
  r0.y = r1.w * r0.y;
  r0.y = exp2(r0.y);
  r0.y = saturate(cb0[17].w * r0.y);
  r4.xyz = r0.yyy * r5.xyz + r4.xyz;
  r5.xyz = float3(2.0,2.0,2.0) + -r4.xyz;
  r4.xyz = r0.xxx * r5.xyz + r4.xyz;
  r0.x = 1.0 + -r7.x;
  r5.xyz = saturate(cb4[1].xyz / r0.xxx);
  r5.xyz = float3(-1.0,-1.0,-1.0) + r5.xyz;
  r5.xyz = cb0[18].zzz * r5.xyz + float3(1.0,1.0,1.0);
  r7.yzw = r5.xyz * r4.xyz;
  r7.yzw = cb0[2].xyz * r7.yzw;
  r4.xyz = r4.xyz * r5.xyz + -r7.yzw;
  r4.xyz = cb0[19].zzz * r4.xyz + r7.yzw;
  r2.x = r2.x * r2.w;
  r2.xy = r2.xy * float2(2.0,2.0) + float2(-1.0,-1.0);
  r0.x = dot(r2.xy, r2.xy);
  r0.x = min(1.0, r0.x);
  r0.x = 1.0 + -r0.x;
  r2.z = sqrt(r0.x);
  r0.xyz = -r3.xyz * r0.zzz + r2.xyz;
  r2.xyz = cb3[5].xyz * v2.www;
  r2.xyz = cb3[4].xyz * v1.www + r2.xyz;
  r2.xyz = cb3[6].xyz * v3.www + r2.xyz;
  r2.xyz = cb3[7].xyz + r2.xyz;
  r2.xyz = -cb1[4].xyz + r2.xyz;
  r1.w = dot(r2.xyz, r2.xyz);
  r1.w = sqrt(r1.w);
  r1.w = saturate(r1.w / cb0[18].w);
  r0.xyz = r1.www * r0.xyz + r1.xyz;
  r0.xyz = float3(asfloat(0x80000000u),asfloat(0x80000000u),-1.0) + r0.xyz;
  r0.xyz = r0.www * r0.xyz + float3(0.0,0.0,1.0);
  r1.x = dot(v1.xyz, r0.xyz);
  r1.y = dot(v2.xyz, r0.xyz);
  r1.z = dot(v3.xyz, r0.xyz);
  r0.x = dot(-r6.xyz, r1.xyz);
  r0.x = r0.x + r0.x;
  r0.xyz = r1.xyz * -r0.xxx + -r6.xyz;
  r0.w = dot(cb2[0].xyz, cb2[0].xyz);
  r0.w = rsqrt(r0.w);
  r1.xyz = cb2[0].xyz * r0.www;
  r0.x = dot(r1.xyz, r0.xyz);
  r0.x = max(0.0, r0.x);
  r0.x = log2(r0.x);
  r0.y = 128.0 * cb0[19].y;
  r0.x = r0.y * r0.x;
  r0.x = exp2(r0.x);
  r0.xyz = (RENODX_TONE_MAP_TYPE == 0.f) ? saturate(r7.xxx * r0.xxx + r4.xyz) : max(0.f, r7.xxx * r0.xxx + r4.xyz);
  r0.xyz = -cb5[0].xyz + r0.xyz;
  r0.w = v8.z / cb1[5].y;
  r0.w = 1.0 + -r0.w;
  r0.w = cb1[5].z * r0.w;
  r0.w = max(0.0, r0.w);
  r0.w = saturate(r0.w * cb5[1].z + cb5[1].w);
  o0.xyz = r0.www * r0.xyz + cb5[0].xyz;
}

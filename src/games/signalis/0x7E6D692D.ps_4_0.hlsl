#include "./shared.h"

#define cmp

Texture3D<float4> t11 : register(t11);

TextureCube<float4> t10 : register(t10);

TextureCube<float4> t9 : register(t9);

Texture2D<float4> t8 : register(t8);

Texture2D<float4> t7 : register(t7);

Texture2D<float4> t6 : register(t6);

Texture2D<float4> t5 : register(t5);

Texture2D<float4> t4 : register(t4);

Texture2D<float4> t3 : register(t3);

Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s10_s : register(s10);

SamplerState s9_s : register(s9);

SamplerState s8_s : register(s8);

SamplerState s7_s : register(s7);

SamplerState s6_s : register(s6);

SamplerState s5_s : register(s5);

SamplerState s4_s : register(s4);

SamplerState s3_s : register(s3);

SamplerState s2_s : register(s2);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb7 : register(b7)
{
  float4 cb7[7];
}

cbuffer cb6 : register(b6)
{
  float4 cb6[8];
}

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
  float4 cb2[47];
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
  float4 r0,r1,r2,r4,r5,r6,r7,r9,r11,r13,r14;
  uint4 r3,r8,r10,r12;

  r0.x = v1.w;
  r0.y = v2.w;
  r0.z = v3.w;
  r1.xyz = cb1[4].xyz + -r0.xyz;
  r0.w = dot(r1.xyz, r1.xyz);
  r0.w = rsqrt(r0.w);
  r2.xyz = r1.xyz * r0.www;
  r1.w = asfloat(cmp(cb7[0].x == 1.0) ? ~0u : 0u);
  if (asuint(r1.w) != 0) {
    r2.w = asfloat(cmp(cb7[0].y == 1.0) ? ~0u : 0u);
    r3.xyz = asuint((float3)(cb7[2].xyz * v2.www));
    r3.xyz = asuint((float3)(cb7[1].xyz * v1.www + asfloat(r3.xyz)));
    r3.xyz = asuint((float3)(cb7[3].xyz * v3.www + asfloat(r3.xyz)));
    r3.xyz = asuint((float3)(cb7[4].xyz + asfloat(r3.xyz)));
    r3.xyz = (uint3)(asuint(r2.www) ? r3.xyz : asuint(r0.xyz));
    r3.xyz = asuint((float3)(-cb7[6].xyz + asfloat(r3.xyz)));
    r3.yzw = asuint((float3)(cb7[5].xyz * asfloat(r3.xyz)));
    r2.w = asfloat(r3.y) * 0.25 + 0.75;
    r3.y = asuint((float)(cb7[0].z * 0.5 + 0.75));
    r3.x = asuint((float)(max(asfloat(r3.y), r2.w)));
    r3.xyzw = asuint((float4)(t11.Sample(s1_s, asfloat(r3.xzw)).xyzw));
  } else {
    r3.xyzw = asuint((float4)(float4(1.0,1.0,1.0,1.0)));
  }
  r2.w = saturate(dot(asfloat(r3.xyzw), cb2[46].xyzw));
  r3.xy = asuint((float2)(float2(-20.0,-20.0) * v6.xy));
  r3.zw = asuint((float2)(-v6.xy * float2(-20.0,-20.0) + v6.zw));
  r3.xy = asuint((float2)(cb0[4].ww * asfloat(r3.zw) + asfloat(r3.xy)));
  r4.xyzw = cb0[4].zzzz * asfloat(r3.xyxy);
  r3.zw = asuint((float2)(cb0[4].zz * asfloat(r3.xy) + -v7.xy));
  r5.xyzw = t0.Sample(s3_s, asfloat(r3.zw)).xyzw;
  r5.x = r5.x * r5.w;
  r3.zw = asuint((float2)(r5.xy * float2(2.0,2.0) + float2(-1.0,-1.0)));
  r5.x = dot(asfloat(r3.zw), asfloat(r3.zw));
  r5.x = min(1.0, r5.x);
  r5.x = 1.0 + -r5.x;
  r4.xyzw = r4.xyzw * float4(0.5,0.5,0.100000001,0.100000001) + v7.xyxy;
  r6.xyzw = t0.Sample(s3_s, r4.xy).xyzw;
  r6.x = r6.x * r6.w;
  r4.xy = r6.xy * float2(2.0,2.0) + float2(-1.0,-1.0);
  r5.y = dot(r4.xy, r4.xy);
  r5.y = min(1.0, r5.y);
  r5.y = 1.0 + -r5.y;
  r5.xy = sqrt(r5.xy);
  r6.xy = r4.xy + asfloat(r3.zw);
  r6.z = r5.x * r5.y;
  r3.z = asuint((float)(dot(r6.xyz, r6.xyz)));
  r3.z = asuint((float)(rsqrt(asfloat(r3.z))));
  r5.xyz = r6.xyz * asfloat(r3.zzz);
  r3.w = asuint((float)(9.99999996e-12 + v4.w));
  r4.x = 0.5 * asfloat(r3.w);
  r4.y = -asfloat(r3.w) * 0.5 + v4.y;
  r4.y = -r4.y * cb1[5].x + r4.x;
  r4.x = v4.x;
  r4.xy = r4.xy / asfloat(r3.ww);
  r7.xy = cb0[4].yy * r5.xy + r4.xy;
  r8.xyzw = asuint((float4)(t1.Sample(s2_s, r7.xy).xyzw));
  r7.xyzw = t2.Sample(s4_s, r7.xy).xyzw;
  r7.xyz = r7.xyz + -asfloat(r8.xyz);
  r7.xyz = cb0[4].xxx * r7.xyz + asfloat(r8.xyz);
  r8.xyz = asuint((float3)(v4.zxy / asfloat(r3.www)));
  r9.xyzw = t3.Sample(s5_s, asfloat(r8.yz)).xyzw;
  r3.w = asuint((float)(cb1[7].z * r9.x + cb1[7].w));
  r3.w = asuint((float)(1.0 / asfloat(r3.w)));
  r5.w = cb1[7].z * asfloat(r8.x) + cb1[7].w;
  r5.w = 1.0 / r5.w;
  r3.w = asuint((float)(-r5.w + asfloat(r3.w)));
  r5.w = 1.0 / cb1[5].z;
  r5.w = -1.0 + r5.w;
  r5.w = cb1[8].w * r5.w + 1.0;
  r3.w = asuint((float)(asfloat(r3.w) / r5.w));
  r8.x = asuint((float)(saturate(abs(asfloat(r3.w)) / cb0[9].x)));
  r9.xyz = cb0[8].xyz + -cb0[7].xyz;
  r9.xyz = asfloat(r8.xxx) * r9.xyz + cb0[7].xyz;
  r8.y = asuint((float)(1.0));
  r10.xyzw = asuint((float4)(t4.Sample(s6_s, asfloat(r8.xy)).xyzw));
  r8.yzw = asuint((float3)(asfloat(r10.xyz) + -r9.xyz));
  r8.yzw = asuint((float3)(cb0[9].yyy * asfloat(r8.yzw) + r9.xyz));
  r9.xyzw = t5.Sample(s7_s, v7.zw).xyzw;
  r5.w = 1.0 + -r9.x;
  r6.w = -cb0[11].y * v5.x + 1.0;
  r6.w = r6.w + -abs(asfloat(r3.w));
  r6.w = cb0[11].x * r6.w + abs(asfloat(r3.w));
  r5.w = r6.w + r5.w;
  r11.xyzw = cb0[13].yyzz * asfloat(r3.xyxy);
  r12.xyzw = asuint((float4)(float4(0.5,0.5,-0.25,-0.25) * v7.xyxy));
  r12.xyzw = asuint((float4)(r11.zwzw * float4(0.100000001,0.100000001,0.200000003,0.200000003) + asfloat(r12.xyzw)));
  r13.xyzw = t6.Sample(s8_s, asfloat(r12.xy)).xyzw;
  r12.xyzw = asuint((float4)(t6.Sample(s8_s, asfloat(r12.zw)).xyzw));
  r6.w = r13.y + asfloat(r12.y);
  r7.w = cb0[13].w * r6.w;
  r9.xz = r11.xy * float2(0.5,0.5) + r7.ww;
  r11.xyzw = t6.Sample(s8_s, r9.xz).xyzw;
  r9.xz = asfloat(r3.xy) * cb0[13].yy + v7.xy;
  r12.xyzw = asuint((float4)(t6.Sample(s8_s, r9.xz).xyzw));
  r7.w = asfloat(r12.z) * r11.z;
  r9.x = r5.w / cb0[13].x;
  r5.w = r5.w / cb0[14].x;
  r5.w = r9.x * r7.w + r5.w;
  r5.w = 1.0 + -r5.w;
  r5.w = saturate(cb0[10].w * r5.w);
  r7.w = -cb0[7].w + asfloat(r10.w);
  r7.w = cb0[9].y * r7.w + cb0[7].w;
  r9.x = cb0[9].z + r5.w;
  r8.x = asuint((float)(1.0 + -asfloat(r8.x)));
  r7.w = 1.0 + -r7.w;
  r7.w = saturate(-asfloat(r8.x) * r7.w + r9.x);
  r8.xyz = asuint((float3)(asfloat(r8.yzw) + -r7.xyz));
  r7.xyz = r7.www * asfloat(r8.xyz) + r7.xyz;
  r8.xy = asuint((float2)(r6.xy * asfloat(r3.zz) + r6.ww));
  r8.xy = asuint((float2)(asfloat(r8.xy) * cb0[14].yy + r4.xy));
  r8.xyzw = asuint((float4)(t7.Sample(s9_s, asfloat(r8.xy)).xyzw));
  r10.x = asuint((float)(v1.z));
  r10.y = asuint((float)(v2.z));
  r10.z = asuint((float)(v3.z));
  r8.w = asuint((float)(dot(asfloat(r10.xyz), r2.xyz)));
  r8.w = asuint((float)(1.0 + -asfloat(r8.w)));
  r9.x = asfloat(r8.w) * asfloat(r8.w);
  r9.x = r9.x * r9.x;
  r8.w = asuint((float)(r9.x * asfloat(r8.w)));
  r8.w = asuint((float)(cb0[14].w * asfloat(r8.w)));
  r7.w = cb0[14].z * r7.w;
  r7.w = saturate(r7.w * asfloat(r8.w));
  r8.xyz = asuint((float3)(asfloat(r8.xyz) + -r7.xyz));
  r7.xyz = r7.www * asfloat(r8.xyz) + r7.xyz;
  r7.w = cb0[15].w * r6.w;
  r7.xyz = (RENODX_TONE_MAP_TYPE == 0.f) ? saturate(-r6.www * cb0[15].xxx + r7.xyz) : max(0.f, -r6.www * cb0[15].xxx + r7.xyz);
  r8.xyz = asuint((float3)(cb0[10].xyz * float3(3.0,3.0,3.0) + -r7.xyz));
  r7.xyz = r5.www * asfloat(r8.xyz) + r7.xyz;
  r8.x = asuint((float)(-v2.z * v2.z + 1.0));
  r8.x = asuint((float)(max(0.0, asfloat(r8.x))));
  r8.yz = asuint((float2)(cb0[16].yy * v7.xy));
  r9.xz = -r6.ww * cb0[15].ww + asfloat(r3.xy);
  r9.xz = cb0[16].xx * r9.xz + asfloat(r8.yz);
  r10.xyzw = asuint((float4)(t6.Sample(s8_s, r9.xz).xyzw));
  r3.xy = asuint((float2)(asfloat(r3.xy) * float2(0.5,0.5) + r7.ww));
  r3.xy = asuint((float2)(asfloat(r3.xy) * cb0[16].xx + asfloat(r8.yz)));
  r11.xyzw = t6.Sample(s8_s, asfloat(r3.xy)).xyzw;
  r3.x = asuint((float)(r11.x + -asfloat(r10.x)));
  r3.x = cmp(asfloat(r3.x) >= cb0[15].z) ? ~0u : 0u;
  r3.y = asuint((float)(r3.x ? 1.0 : 0.0));
  r7.w = 1.0 + -asfloat(r10.z);
  r3.x = (uint)(r3.x ? asuint(-1082130432) : asuint(-2147483648));
  r3.x = asuint((float)(r7.w + asfloat(r3.x)));
  r3.x = asuint((float)(cb0[16].z * asfloat(r3.x) + asfloat(r3.y)));
  r3.y = asuint((float)(cb0[15].y + asfloat(r8.x)));
  r8.xyz = asuint((float3)(cb3[5].xyz * v2.zzz));
  r8.xyz = asuint((float3)(cb3[4].xyz * v1.zzz + asfloat(r8.xyz)));
  r8.xyz = asuint((float3)(cb3[6].xyz * v3.zzz + asfloat(r8.xyz)));
  r7.w = dot(asfloat(r8.xyz), r2.xyz);
  r7.w = 1.0 + -r7.w;
  r8.x = asuint((float)(100.0 * cb0[18].x));
  r7.w = log2(r7.w);
  r7.w = asfloat(r8.x) * r7.w;
  r7.w = exp2(r7.w);
  r7.w = saturate(cb0[17].w * r7.w);
  r7.xyz = asfloat(r3.yyy) * asfloat(r3.xxx) + r7.xyz;
  r7.xyz = max(0.f, r7.xyz);
  r8.xyz = asuint((float3)(cb0[17].xyz + -r7.xyz));
  r7.xyz = r7.www * asfloat(r8.xyz) + r7.xyz;
  r3.y = asuint((float)(r6.w * r6.w));
  r3.y = asuint((float)(cb0[18].y * asfloat(r3.y)));
  r3.x = asuint((float)(saturate(asfloat(r3.y) * asfloat(r3.x))));
  r8.xyz = asuint((float3)(float3(2.0,2.0,2.0) + -r7.xyz));
  r7.xyz = asfloat(r3.xxx) * asfloat(r8.xyz) + r7.xyz;
  r8.xyzw = asuint((float4)(t8.Sample(s10_s, r4.xy).xyzw));
  r3.x = asuint((float)(1.0 + -asfloat(r8.x)));
  r8.xyz = asuint((float3)(saturate(cb4[1].xyz / asfloat(r3.xxx))));
  r8.xyz = asuint((float3)(float3(-1.0,-1.0,-1.0) + asfloat(r8.xyz)));
  r8.xyz = asuint((float3)(cb0[18].zzz * asfloat(r8.xyz) + float3(1.0,1.0,1.0)));
  r7.xyz = asfloat(r8.xyz) * r7.xyz;
  r4.xyzw = t0.Sample(s3_s, r4.zw).xyzw;
  r4.x = r4.x * r4.w;
  r4.xy = r4.xy * float2(2.0,2.0) + float2(-1.0,-1.0);
  r3.x = asuint((float)(dot(r4.xy, r4.xy)));
  r3.x = asuint((float)(min(1.0, asfloat(r3.x))));
  r3.x = asuint((float)(1.0 + -asfloat(r3.x)));
  r4.z = sqrt(asfloat(r3.x));
  r8.xyz = asuint((float3)(cb3[5].xyz * v2.www));
  r8.xyz = asuint((float3)(cb3[4].xyz * v1.www + asfloat(r8.xyz)));
  r8.xyz = asuint((float3)(cb3[6].xyz * v3.www + asfloat(r8.xyz)));
  r8.xyz = asuint((float3)(cb3[7].xyz + asfloat(r8.xyz)));
  r8.xyz = asuint((float3)(-cb1[4].xyz + asfloat(r8.xyz)));
  r3.x = asuint((float)(dot(asfloat(r8.xyz), asfloat(r8.xyz))));
  r3.x = asuint((float)(sqrt(asfloat(r3.x))));
  r3.x = asuint((float)(saturate(asfloat(r3.x) / cb0[18].w)));
  r4.xyz = -r6.xyz * asfloat(r3.zzz) + r4.xyz;
  r3.xyz = asuint((float3)(asfloat(r3.xxx) * r4.xyz + r5.xyz));
  r4.x = saturate(cb0[19].x + r5.w);
  r3.xyz = asuint((float3)(float3(asfloat(0x80000000u),asfloat(0x80000000u),-1.0) + asfloat(r3.xyz)));
  r3.xyz = asuint((float3)(r4.xxx * asfloat(r3.xyz) + float3(0.0,0.0,1.0)));
  r4.x = dot(v1.xyz, asfloat(r3.xyz));
  r4.y = dot(v2.xyz, asfloat(r3.xyz));
  r4.z = dot(v3.xyz, asfloat(r3.xyz));
  r3.x = asuint((float)(1.0 + -cb0[19].y));
  r3.y = asuint((float)(dot(-r2.xyz, r4.xyz)));
  r3.y = asuint((float)(asfloat(r3.y) + asfloat(r3.y)));
  r5.xyz = r4.xyz * -asfloat(r3.yyy) + -r2.xyz;
  r6.xyz = cb0[2].xyz * r2.www;
  if (asuint(r1.w) != 0) {
    r1.w = asfloat(cmp(cb7[0].y == 1.0) ? ~0u : 0u);
    r8.xyz = asuint((float3)(cb7[2].xyz * v2.www));
    r8.xyz = asuint((float3)(cb7[1].xyz * v1.www + asfloat(r8.xyz)));
    r8.xyz = asuint((float3)(cb7[3].xyz * v3.www + asfloat(r8.xyz)));
    r8.xyz = asuint((float3)(cb7[4].xyz + asfloat(r8.xyz)));
    r8.xyz = (uint3)(asuint(r1.www) ? r8.xyz : asuint(r0.xyz));
    r8.xyz = asuint((float3)(-cb7[6].xyz + asfloat(r8.xyz)));
    r8.yzw = asuint((float3)(cb7[5].xyz * asfloat(r8.xyz)));
    r1.w = 0.25 * asfloat(r8.y);
    r2.w = 0.5 * cb7[0].z;
    r3.y = asuint((float)(-cb7[0].z * 0.5 + 0.25));
    r1.w = max(r2.w, r1.w);
    r8.x = asuint((float)(min(r1.w, asfloat(r3.y))));
    r10.xyzw = asuint((float4)(t11.Sample(s1_s, asfloat(r8.xzw)).xyzw));
    r9.xzw = float3(0.25,0.0,0.0) + asfloat(r8.xzw);
    r11.xyzw = t11.Sample(s1_s, r9.xzw).xyzw;
    r8.xyz = asuint((float3)(float3(0.5,0.0,0.0) + asfloat(r8.xzw)));
    r8.xyzw = asuint((float4)(t11.Sample(s1_s, asfloat(r8.xyz)).xyzw));
    r4.w = 1.0;
    r10.x = asuint((float)(dot(asfloat(r10.xyzw), r4.xyzw)));
    r10.y = asuint((float)(dot(r11.xyzw, r4.xyzw)));
    r10.z = asuint((float)(dot(asfloat(r8.xyzw), r4.xyzw)));
  } else {
    r4.w = 1.0;
    r10.x = asuint((float)(dot(cb2[39].xyzw, r4.xyzw)));
    r10.y = asuint((float)(dot(cb2[40].xyzw, r4.xyzw)));
    r10.z = asuint((float)(dot(cb2[41].xyzw, r4.xyzw)));
  }
  r8.xyz = asuint((float3)(v9.xyz + asfloat(r10.xyz)));
  r8.xyz = asuint((float3)(max(float3(0.0,0.0,0.0), asfloat(r8.xyz))));
  r8.xyz = asuint((float3)(log2(asfloat(r8.xyz))));
  r8.xyz = asuint((float3)(float3(0.416666657,0.416666657,0.416666657) * asfloat(r8.xyz)));
  r8.xyz = asuint((float3)(exp2(asfloat(r8.xyz))));
  r8.xyz = asuint((float3)(asfloat(r8.xyz) * float3(1.05499995,1.05499995,1.05499995) + float3(-0.0549999997,-0.0549999997,-0.0549999997)));
  r8.xyz = asuint((float3)(max(float3(0.0,0.0,0.0), asfloat(r8.xyz))));
  r1.w = asfloat(cmp(0.0 < cb6[2].w) ? ~0u : 0u);
  if (asuint(r1.w) != 0) {
    r1.w = dot(r5.xyz, r5.xyz);
    r1.w = rsqrt(r1.w);
    r9.xzw = r5.xyz * r1.www;
    r10.xyz = asuint((float3)(cb6[0].xyz + -r0.xyz));
    r10.xyz = asuint((float3)(asfloat(r10.xyz) / r9.xzw));
    r11.xyz = cb6[1].xyz + -r0.xyz;
    r11.xyz = r11.xyz / r9.xzw;
    r12.xyz = cmp(float3(0.0,0.0,0.0) < r9.xzw) ? ~0u : 0u;
    r10.xyz = (uint3)(r12.xyz ? r10.xyz : asuint(r11.xyz));
    r1.w = min(asfloat(r10.x), asfloat(r10.y));
    r1.w = min(r1.w, asfloat(r10.z));
    r10.xyz = asuint((float3)(-cb6[2].xyz + r0.xyz));
    r9.xzw = r9.xzw * r1.www + asfloat(r10.xyz);
  } else {
    r9.xzw = r5.xyz;
  }
  r1.w = -asfloat(r3.x) * 0.699999988 + 1.70000005;
  r1.w = asfloat(r3.x) * r1.w;
  r1.w = 6.0 * r1.w;
  r10.xyzw = asuint((float4)(t9.SampleLevel(s0_s, r9.xzw, r1.w).xyzw));
  r2.w = -1.0 + asfloat(r10.w);
  r2.w = cb6[3].w * r2.w + 1.0;
  r2.w = cb6[3].x * r2.w;
  r9.xzw = r2.www * asfloat(r10.xyz);
  r3.y = cmp(cb6[1].w < 0.999989986) ? ~0u : 0u;
  if (r3.y != 0) {
    r3.y = cmp(0.0 < cb6[6].w) ? ~0u : 0u;
    if (r3.y != 0) {
      r3.y = asuint((float)(dot(r5.xyz, r5.xyz)));
      r3.y = asuint((float)(rsqrt(asfloat(r3.y))));
      r11.xyz = r5.xyz * asfloat(r3.yyy);
      r12.xyz = asuint((float3)(cb6[4].xyz + -r0.xyz));
      r12.xyz = asuint((float3)(asfloat(r12.xyz) / r11.xyz));
      r13.xyz = cb6[5].xyz + -r0.xyz;
      r13.xyz = r13.xyz / r11.xyz;
      r14.xyz = asfloat(cmp(float3(0.0,0.0,0.0) < r11.xyz) ? ~0u : 0u);
      r12.xyz = (uint3)(asuint(r14.xyz) ? r12.xyz : asuint(r13.xyz));
      r3.y = asuint((float)(min(asfloat(r12.x), asfloat(r12.y))));
      r3.y = asuint((float)(min(asfloat(r3.y), asfloat(r12.z))));
      r0.xyz = -cb6[6].xyz + r0.xyz;
      r5.xyz = r11.xyz * asfloat(r3.yyy) + r0.xyz;
    }
    r5.xyzw = t10.SampleLevel(s0_s, r5.xyz, r1.w).xyzw;
    r0.x = -1.0 + r5.w;
    r0.x = cb6[7].w * r0.x + 1.0;
    r0.x = cb6[7].x * r0.x;
    r0.xyz = r0.xxx * r5.xyz;
    r5.xyz = r2.www * asfloat(r10.xyz) + -r0.xyz;
    r9.xzw = cb6[1].www * r5.xyz + r0.xyz;
  }
  r0.x = dot(r4.xyz, r4.xyz);
  r0.x = rsqrt(r0.x);
  r0.xyz = r4.xyz * r0.xxx;
  r4.xyz = float3(0.779083729,0.779083729,0.779083729) * r7.xyz;
  r1.xyz = r1.xyz * r0.www + cb2[0].xyz;
  r0.w = dot(r1.xyz, r1.xyz);
  r0.w = max(0.00100000005, r0.w);
  r0.w = rsqrt(r0.w);
  r1.xyz = r1.xyz * r0.www;
  r0.w = dot(r0.xyz, r2.xyz);
  r1.w = saturate(dot(r0.xyz, cb2[0].xyz));
  r0.x = saturate(dot(r0.xyz, r1.xyz));
  r0.y = saturate(dot(cb2[0].xyz, r1.xyz));
  r0.z = r0.y * r0.y;
  r0.z = dot(r0.zz, asfloat(r3.xx));
  r0.z = -0.5 + r0.z;
  r1.x = 1.0 + -r1.w;
  r1.y = r1.x * r1.x;
  r1.y = r1.y * r1.y;
  r1.x = r1.y * r1.x;
  r1.x = r0.z * r1.x + 1.0;
  r1.y = 1.0 + -abs(r0.w);
  r1.z = r1.y * r1.y;
  r1.z = r1.z * r1.z;
  r1.y = r1.z * r1.y;
  r0.z = r0.z * r1.y + 1.0;
  r0.z = r1.x * r0.z;
  r1.x = asfloat(r3.x) * asfloat(r3.x);
  r1.x = max(0.00200000009, r1.x);
  r1.z = 1.0 + -r1.x;
  r2.x = abs(r0.w) * r1.z + r1.x;
  r1.z = r1.w * r1.z + r1.x;
  r0.w = r1.z * abs(r0.w);
  r0.w = r1.w * r2.x + r0.w;
  r0.w = 9.99999975e-06 + r0.w;
  r0.w = 0.5 / r0.w;
  r1.z = r1.x * r1.x;
  r2.x = r0.x * r1.z + -r0.x;
  r0.x = r2.x * r0.x + 1.0;
  r1.z = 0.318309873 * r1.z;
  r0.x = r0.x * r0.x + 1.00000001e-07;
  r0.x = r1.z / r0.x;
  r0.x = r0.w * r0.x;
  r0.x = 3.14159274 * r0.x;
  r0.x = max(9.99999975e-05, r0.x);
  r0.x = sqrt(r0.x);
  r0.xz = r0.xz * r1.ww;
  r0.w = 0.280000001 * r1.x;
  r0.w = -r0.w * asfloat(r3.x) + 1.0;
  r1.x = saturate(0.220916271 + cb0[19].y);
  r2.xyz = r6.xyz * r0.zzz + asfloat(r8.xyz);
  r3.xyz = asuint((float3)(r0.xxx * r6.xyz));
  r0.x = 1.0 + -r0.y;
  r0.y = r0.x * r0.x;
  r0.y = r0.y * r0.y;
  r0.x = r0.y * r0.x;
  r0.x = r0.x * 0.779083729 + 0.220916301;
  r0.xyz = asfloat(r3.xyz) * r0.xxx;
  r0.xyz = r4.xyz * r2.xyz + r0.xyz;
  r2.xyz = r0.www * r9.xzw;
  r0.w = -0.220916301 + r1.x;
  r0.w = r1.y * r0.w + 0.220916301;
  r0.xyz = r2.xyz * r0.www + r0.xyz;
  r0.w = saturate(abs(asfloat(r3.w)) / cb0[19].w);
  r1.x = saturate(cb0[11].y * v5.y + r9.y);
  o0.w = saturate(-r1.x + r0.w);
  r0.w = v8.z / cb1[5].y;
  r0.w = 1.0 + -r0.w;
  r0.w = cb1[5].z * r0.w;
  r0.w = max(0.0, r0.w);
  r0.w = saturate(r0.w * cb5[1].z + cb5[1].w);
  r0.xyz = -cb5[0].xyz + r0.xyz;
  o0.xyz = r0.www * r0.xyz + cb5[0].xyz;
}

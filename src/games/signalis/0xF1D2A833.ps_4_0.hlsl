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
  float4 v9 : TEXCOORD10,
  out float4 o0 : SV_Target0)
{
  float4 v8 = 0;
  v8.xy = in_v8_xy;
  v8.z = in_v8_z;
  float4 r0,r1,r2,r4,r5,r6,r7,r9,r11,r12,r13;
  uint4 r3,r8,r10;

  r0.x = v1.w;
  r0.y = v2.w;
  r0.z = v3.w;
  r1.xyz = cb1[4].xyz + -r0.xyz;
  r0.w = dot(r1.xyz, r1.xyz);
  r0.w = rsqrt(r0.w);
  r2.xyz = r1.xyz * r0.www;
  r1.w = asfloat(cmp(cb7[0].x == 1.0) ? ~0u : 0u);
  if (asuint(r1.w) != 0) {
    r1.w = asfloat(cmp(cb7[0].y == 1.0) ? ~0u : 0u);
    r3.xyz = asuint((float3)(cb7[2].xyz * v2.www));
    r3.xyz = asuint((float3)(cb7[1].xyz * v1.www + asfloat(r3.xyz)));
    r3.xyz = asuint((float3)(cb7[3].xyz * v3.www + asfloat(r3.xyz)));
    r3.xyz = asuint((float3)(cb7[4].xyz + asfloat(r3.xyz)));
    r3.xyz = (uint3)(asuint(r1.www) ? r3.xyz : asuint(r0.xyz));
    r3.xyz = asuint((float3)(-cb7[6].xyz + asfloat(r3.xyz)));
    r3.yzw = asuint((float3)(cb7[5].xyz * asfloat(r3.xyz)));
    r1.w = asfloat(r3.y) * 0.25 + 0.75;
    r2.w = cb7[0].z * 0.5 + 0.75;
    r3.x = asuint((float)(max(r2.w, r1.w)));
    r3.xyzw = asuint((float4)(t11.Sample(s1_s, asfloat(r3.xzw)).xyzw));
  } else {
    r3.xyzw = asuint((float4)(float4(1.0,1.0,1.0,1.0)));
  }
  r1.w = saturate(dot(asfloat(r3.xyzw), cb2[46].xyzw));
  r3.xy = asuint((float2)(float2(-20.0,-20.0) * v6.xy));
  r3.zw = asuint((float2)(-v6.xy * float2(-20.0,-20.0) + v6.zw));
  r3.xy = asuint((float2)(cb0[4].ww * asfloat(r3.zw) + asfloat(r3.xy)));
  r4.xyzw = cb0[4].zzzz * asfloat(r3.xyxy);
  r3.zw = asuint((float2)(cb0[4].zz * asfloat(r3.xy) + -v7.xy));
  r5.xyzw = t0.Sample(s3_s, asfloat(r3.zw)).xyzw;
  r5.x = r5.x * r5.w;
  r3.zw = asuint((float2)(r5.xy * float2(2.0,2.0) + float2(-1.0,-1.0)));
  r2.w = dot(asfloat(r3.zw), asfloat(r3.zw));
  r2.w = min(1.0, r2.w);
  r2.w = 1.0 + -r2.w;
  r2.w = sqrt(r2.w);
  r4.xyzw = r4.xyzw * float4(0.5,0.5,0.100000001,0.100000001) + v7.xyxy;
  r5.xyzw = t0.Sample(s3_s, r4.xy).xyzw;
  r5.x = r5.x * r5.w;
  r4.xy = r5.xy * float2(2.0,2.0) + float2(-1.0,-1.0);
  r5.x = dot(r4.xy, r4.xy);
  r5.x = min(1.0, r5.x);
  r5.x = 1.0 + -r5.x;
  r5.x = sqrt(r5.x);
  r6.xy = r4.xy + asfloat(r3.zw);
  r6.z = r5.x * r2.w;
  r2.w = dot(r6.xyz, r6.xyz);
  r2.w = rsqrt(r2.w);
  r5.xyz = r6.xyz * r2.www;
  r3.z = asuint((float)(9.99999996e-12 + v4.w));
  r3.w = asuint((float)(0.5 * asfloat(r3.z)));
  r4.x = -asfloat(r3.z) * 0.5 + v4.y;
  r4.y = -r4.x * cb1[5].x + asfloat(r3.w);
  r4.x = v4.x;
  r4.xy = r4.xy / asfloat(r3.zz);
  r7.xy = cb0[4].yy * r5.xy + r4.xy;
  r8.xyzw = asuint((float4)(t1.Sample(s2_s, r7.xy).xyzw));
  r7.xyzw = t2.Sample(s4_s, r7.xy).xyzw;
  r7.xyz = r7.xyz + -asfloat(r8.xyz);
  r7.xyz = cb0[4].xxx * r7.xyz + asfloat(r8.xyz);
  r8.xyz = asuint((float3)(v4.zxy / asfloat(r3.zzz)));
  r9.xyzw = t3.Sample(s5_s, asfloat(r8.yz)).xyzw;
  r3.z = asuint((float)(cb1[7].z * r9.x + cb1[7].w));
  r3.z = asuint((float)(1.0 / asfloat(r3.z)));
  r3.w = asuint((float)(cb1[7].z * asfloat(r8.x) + cb1[7].w));
  r3.w = asuint((float)(1.0 / asfloat(r3.w)));
  r3.z = asuint((float)(asfloat(r3.z) + -asfloat(r3.w)));
  r3.w = asuint((float)(1.0 / cb1[5].z));
  r3.w = asuint((float)(-1.0 + asfloat(r3.w)));
  r3.w = asuint((float)(cb1[8].w * asfloat(r3.w) + 1.0));
  r3.z = asuint((float)(asfloat(r3.z) / asfloat(r3.w)));
  r8.x = asuint((float)(saturate(abs(asfloat(r3.z)) / cb0[9].x)));
  r9.xyz = cb0[8].xyz + -cb0[7].xyz;
  r9.xyz = asfloat(r8.xxx) * r9.xyz + cb0[7].xyz;
  r8.y = asuint((float)(1.0));
  r10.xyzw = asuint((float4)(t4.Sample(s6_s, asfloat(r8.xy)).xyzw));
  r8.yzw = asuint((float3)(asfloat(r10.xyz) + -r9.xyz));
  r8.yzw = asuint((float3)(cb0[9].yyy * asfloat(r8.yzw) + r9.xyz));
  r9.xyzw = t5.Sample(s7_s, v7.zw).xyzw;
  r3.w = asuint((float)(1.0 + -r9.x));
  r5.w = -cb0[11].y * v5.x + 1.0;
  r5.w = r5.w + -abs(asfloat(r3.z));
  r5.w = cb0[11].x * r5.w + abs(asfloat(r3.z));
  r3.w = asuint((float)(r5.w + asfloat(r3.w)));
  r11.xyzw = cb0[13].yyzz * asfloat(r3.xyxy);
  r12.xyzw = float4(0.5,0.5,-0.25,-0.25) * v7.xyxy;
  r12.xyzw = r11.zwzw * float4(0.100000001,0.100000001,0.200000003,0.200000003) + r12.xyzw;
  r13.xyzw = t6.Sample(s8_s, r12.xy).xyzw;
  r12.xyzw = t6.Sample(s8_s, r12.zw).xyzw;
  r5.w = r13.y + r12.y;
  r6.w = cb0[13].w * r5.w;
  r9.xz = r11.xy * float2(0.5,0.5) + r6.ww;
  r11.xyzw = t6.Sample(s8_s, r9.xz).xyzw;
  r9.xz = asfloat(r3.xy) * cb0[13].yy + v7.xy;
  r12.xyzw = t6.Sample(s8_s, r9.xz).xyzw;
  r6.w = r12.z * r11.z;
  r7.w = asfloat(r3.w) / cb0[13].x;
  r3.w = asuint((float)(asfloat(r3.w) / cb0[14].x));
  r3.w = asuint((float)(r7.w * r6.w + asfloat(r3.w)));
  r3.w = asuint((float)(1.0 + -asfloat(r3.w)));
  r3.w = asuint((float)(saturate(cb0[10].w * asfloat(r3.w))));
  r6.w = -cb0[7].w + asfloat(r10.w);
  r6.w = cb0[9].y * r6.w + cb0[7].w;
  r7.w = cb0[9].z + asfloat(r3.w);
  r8.x = asuint((float)(1.0 + -asfloat(r8.x)));
  r6.w = 1.0 + -r6.w;
  r6.w = saturate(-asfloat(r8.x) * r6.w + r7.w);
  r8.xyz = asuint((float3)(asfloat(r8.yzw) + -r7.xyz));
  r7.xyz = r6.www * asfloat(r8.xyz) + r7.xyz;
  r8.xy = asuint((float2)(r6.xy * r2.ww + r5.ww));
  r8.xy = asuint((float2)(asfloat(r8.xy) * cb0[14].yy + r4.xy));
  r8.xyzw = asuint((float4)(t7.Sample(s9_s, asfloat(r8.xy)).xyzw));
  r10.x = asuint((float)(v1.z));
  r10.y = asuint((float)(v2.z));
  r10.z = asuint((float)(v3.z));
  r7.w = dot(asfloat(r10.xyz), r2.xyz);
  r7.w = 1.0 + -r7.w;
  r8.w = asuint((float)(r7.w * r7.w));
  r8.w = asuint((float)(asfloat(r8.w) * asfloat(r8.w)));
  r7.w = asfloat(r8.w) * r7.w;
  r7.w = cb0[14].w * r7.w;
  r6.w = cb0[14].z * r6.w;
  r6.w = saturate(r6.w * r7.w);
  r8.xyz = asuint((float3)(asfloat(r8.xyz) + -r7.xyz));
  r7.xyz = r6.www * asfloat(r8.xyz) + r7.xyz;
  r6.w = cb0[15].w * r5.w;
  r7.xyz = (RENODX_TONE_MAP_TYPE == 0.f) ? saturate(-r5.www * cb0[15].xxx + r7.xyz) : max(0.f, -r5.www * cb0[15].xxx + r7.xyz);
  r8.xyz = asuint((float3)(cb0[10].xyz * float3(3.0,3.0,3.0) + -r7.xyz));
  r7.xyz = asfloat(r3.www) * asfloat(r8.xyz) + r7.xyz;
  r7.w = -v2.z * v2.z + 1.0;
  r7.w = max(0.0, r7.w);
  r8.xy = asuint((float2)(cb0[16].yy * v7.xy));
  r8.zw = asuint((float2)(-r5.ww * cb0[15].ww + asfloat(r3.xy)));
  r8.zw = asuint((float2)(cb0[16].xx * asfloat(r8.zw) + asfloat(r8.xy)));
  r10.xyzw = asuint((float4)(t6.Sample(s8_s, asfloat(r8.zw)).xyzw));
  r3.xy = asuint((float2)(asfloat(r3.xy) * float2(0.5,0.5) + r6.ww));
  r3.xy = asuint((float2)(asfloat(r3.xy) * cb0[16].xx + asfloat(r8.xy)));
  r8.xyzw = asuint((float4)(t6.Sample(s8_s, asfloat(r3.xy)).xyzw));
  r3.x = asuint((float)(asfloat(r8.x) + -asfloat(r10.x)));
  r3.x = cmp(asfloat(r3.x) >= cb0[15].z) ? ~0u : 0u;
  r3.y = asuint((float)(r3.x ? 1.0 : 0.0));
  r6.w = 1.0 + -asfloat(r10.z);
  r3.x = (uint)(r3.x ? asuint(-1082130432) : asuint(-2147483648));
  r3.x = asuint((float)(r6.w + asfloat(r3.x)));
  r3.x = asuint((float)(cb0[16].z * asfloat(r3.x) + asfloat(r3.y)));
  r3.y = asuint((float)(cb0[15].y + r7.w));
  r8.xyz = asuint((float3)(cb3[5].xyz * v2.zzz));
  r8.xyz = asuint((float3)(cb3[4].xyz * v1.zzz + asfloat(r8.xyz)));
  r8.xyz = asuint((float3)(cb3[6].xyz * v3.zzz + asfloat(r8.xyz)));
  r6.w = dot(asfloat(r8.xyz), r2.xyz);
  r6.w = 1.0 + -r6.w;
  r7.w = 100.0 * cb0[18].x;
  r6.w = log2(r6.w);
  r6.w = r7.w * r6.w;
  r6.w = exp2(r6.w);
  r6.w = saturate(cb0[17].w * r6.w);
  r7.xyz = asfloat(r3.yyy) * asfloat(r3.xxx) + r7.xyz;
  r7.xyz = max(0.f, r7.xyz);
  r8.xyz = asuint((float3)(cb0[17].xyz + -r7.xyz));
  r7.xyz = r6.www * asfloat(r8.xyz) + r7.xyz;
  r3.y = asuint((float)(r5.w * r5.w));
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
  r4.xyz = -r6.xyz * r2.www + r4.xyz;
  r4.xyz = asfloat(r3.xxx) * r4.xyz + r5.xyz;
  r2.w = saturate(cb0[19].x + asfloat(r3.w));
  r3.xyw = asuint((float3)(float3(asfloat(0x80000000u),asfloat(0x80000000u),-1.0) + r4.xyz));
  r3.xyw = asuint((float3)(r2.www * asfloat(r3.xyw) + float3(0.0,0.0,1.0)));
  r4.x = dot(v1.xyz, asfloat(r3.xyw));
  r4.y = dot(v2.xyz, asfloat(r3.xyw));
  r4.z = dot(v3.xyz, asfloat(r3.xyw));
  r2.w = 1.0 + -cb0[19].y;
  r3.x = asuint((float)(dot(-r2.xyz, r4.xyz)));
  r3.x = asuint((float)(asfloat(r3.x) + asfloat(r3.x)));
  r3.xyw = asuint((float3)(r4.xyz * -asfloat(r3.xxx) + -r2.xyz));
  r5.xyz = cb0[2].xyz * r1.www;
  r1.w = asfloat(cmp(0.0 < cb6[2].w) ? ~0u : 0u);
  if (asuint(r1.w) != 0) {
    r1.w = dot(asfloat(r3.xyw), asfloat(r3.xyw));
    r1.w = rsqrt(r1.w);
    r6.xyz = asfloat(r3.xyw) * r1.www;
    r8.xyz = asuint((float3)(cb6[0].xyz + -r0.xyz));
    r8.xyz = asuint((float3)(asfloat(r8.xyz) / r6.xyz));
    r9.xzw = cb6[1].xyz + -r0.xyz;
    r9.xzw = r9.xzw / r6.xyz;
    r10.xyz = cmp(float3(0.0,0.0,0.0) < r6.xyz) ? ~0u : 0u;
    r8.xyz = (uint3)(r10.xyz ? r8.xyz : asuint(r9.xzw));
    r1.w = min(asfloat(r8.x), asfloat(r8.y));
    r1.w = min(r1.w, asfloat(r8.z));
    r8.xyz = asuint((float3)(-cb6[2].xyz + r0.xyz));
    r6.xyz = r6.xyz * r1.www + asfloat(r8.xyz);
  } else {
    r6.xyz = asfloat(r3.xyw);
  }
  r1.w = -r2.w * 0.699999988 + 1.70000005;
  r1.w = r2.w * r1.w;
  r1.w = 6.0 * r1.w;
  r6.xyzw = t9.SampleLevel(s0_s, r6.xyz, r1.w).xyzw;
  r4.w = -1.0 + r6.w;
  r4.w = cb6[3].w * r4.w + 1.0;
  r4.w = cb6[3].x * r4.w;
  r8.xyz = asuint((float3)(r4.www * r6.xyz));
  r5.w = asfloat(cmp(cb6[1].w < 0.999989986) ? ~0u : 0u);
  if (asuint(r5.w) != 0) {
    r5.w = asfloat(cmp(0.0 < cb6[6].w) ? ~0u : 0u);
    if (asuint(r5.w) != 0) {
      r5.w = dot(asfloat(r3.xyw), asfloat(r3.xyw));
      r5.w = rsqrt(r5.w);
      r9.xzw = r5.www * asfloat(r3.xyw);
      r10.xyz = asuint((float3)(cb6[4].xyz + -r0.xyz));
      r10.xyz = asuint((float3)(asfloat(r10.xyz) / r9.xzw));
      r11.xyz = cb6[5].xyz + -r0.xyz;
      r11.xyz = r11.xyz / r9.xzw;
      r12.xyz = asfloat(cmp(float3(0.0,0.0,0.0) < r9.xzw) ? ~0u : 0u);
      r10.xyz = (uint3)(asuint(r12.xyz) ? r10.xyz : asuint(r11.xyz));
      r5.w = min(asfloat(r10.x), asfloat(r10.y));
      r5.w = min(r5.w, asfloat(r10.z));
      r0.xyz = -cb6[6].xyz + r0.xyz;
      r3.xyw = asuint((float3)(r9.xzw * r5.www + r0.xyz));
    }
    r10.xyzw = asuint((float4)(t10.SampleLevel(s0_s, asfloat(r3.xyw), r1.w).xyzw));
    r0.x = -1.0 + asfloat(r10.w);
    r0.x = cb6[7].w * r0.x + 1.0;
    r0.x = cb6[7].x * r0.x;
    r0.xyz = r0.xxx * asfloat(r10.xyz);
    r3.xyw = asuint((float3)(r4.www * r6.xyz + -r0.xyz));
    r8.xyz = asuint((float3)(cb6[1].www * asfloat(r3.xyw) + r0.xyz));
  }
  r0.x = dot(r4.xyz, r4.xyz);
  r0.x = rsqrt(r0.x);
  r0.xyz = r4.xyz * r0.xxx;
  r3.xyw = asuint((float3)(float3(0.779083729,0.779083729,0.779083729) * r7.xyz));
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
  r0.z = dot(r0.zz, r2.ww);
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
  r1.x = r2.w * r2.w;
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
  r0.w = -r0.w * r2.w + 1.0;
  r1.x = saturate(0.220916271 + cb0[19].y);
  r2.xyz = r5.xyz * r0.zzz;
  r4.xyz = r0.xxx * r5.xyz;
  r0.x = 1.0 + -r0.y;
  r0.y = r0.x * r0.x;
  r0.y = r0.y * r0.y;
  r0.x = r0.y * r0.x;
  r0.x = r0.x * 0.779083729 + 0.220916301;
  r0.xyz = r4.xyz * r0.xxx;
  r0.xyz = asfloat(r3.xyw) * r2.xyz + r0.xyz;
  r2.xyz = r0.www * asfloat(r8.xyz);
  r0.w = -0.220916301 + r1.x;
  r0.w = r1.y * r0.w + 0.220916301;
  r0.xyz = r2.xyz * r0.www + r0.xyz;
  r0.w = saturate(abs(asfloat(r3.z)) / cb0[19].w);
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

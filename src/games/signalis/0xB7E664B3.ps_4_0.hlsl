#include "./shared.h"

#define cmp

Texture3D<float4> t11 : register(t11);

Texture2D<float4> t10 : register(t10);

Texture2D<float4> t9 : register(t9);

Texture2D<float4> t8 : register(t8);

Texture2D<float4> t7 : register(t7);

Texture2D<float4> t6 : register(t6);

Texture2D<float4> t5 : register(t5);

Texture2D<float4> t4 : register(t4);

Texture2D<float4> t3 : register(t3);

Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s11_s : register(s11);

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

cbuffer cb5 : register(b5)
{
  float4 cb5[7];
}

cbuffer cb4 : register(b4)
{
  float4 cb4[2];
}

cbuffer cb3 : register(b3)
{
  float4 cb3[7];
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
  float4 cb0[24];
}




void main(
  float4 v0 : SV_POSITION0,
  float3 v1 : TEXCOORD0,
  float3 v2 : TEXCOORD1,
  float3 v3 : TEXCOORD2,
  float3 v4 : TEXCOORD3,
  float4 v5 : TEXCOORD4,
  float4 v6 : COLOR0,
  float4 v7 : TEXCOORD5,
  float4 v8 : TEXCOORD6,
  float2 v9 : TEXCOORD7,
  float4 v10 : TEXCOORD8,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3,r5,r6,r7,r8,r9,r10,r11,r12,r13;
  uint4 r4;

  r0.xyz = cb2[0].xyz + -v4.xyz;
  r0.w = dot(r0.xyz, r0.xyz);
  r0.w = rsqrt(r0.w);
  r1.xyz = r0.xyz * r0.www;
  r2.xyz = cb1[4].xyz + -v4.xyz;
  r1.w = dot(r2.xyz, r2.xyz);
  r1.w = rsqrt(r1.w);
  r2.xyz = r2.xyz * r1.www;
  r3.xyzw = cb0[5].xyzw * v4.yyyy;
  r3.xyzw = cb0[4].xyzw * v4.xxxx + r3.xyzw;
  r3.xyzw = cb0[6].xyzw * v4.zzzz + r3.xyzw;
  r3.xyzw = cb0[7].xyzw + r3.xyzw;
  r1.w = asfloat(cmp(cb5[0].x == 1.0) ? ~0u : 0u);
  if (asuint(r1.w) != 0) {
    r1.w = asfloat(cmp(cb5[0].y == 1.0) ? ~0u : 0u);
    r4.xyz = asuint((float3)(cb5[2].xyz * v4.yyy));
    r4.xyz = asuint((float3)(cb5[1].xyz * v4.xxx + asfloat(r4.xyz)));
    r4.xyz = asuint((float3)(cb5[3].xyz * v4.zzz + asfloat(r4.xyz)));
    r4.xyz = asuint((float3)(cb5[4].xyz + asfloat(r4.xyz)));
    r4.xyz = (uint3)(asuint(r1.www) ? r4.xyz : asuint(v4.xyz));
    r4.xyz = asuint((float3)(-cb5[6].xyz + asfloat(r4.xyz)));
    r4.yzw = asuint((float3)(cb5[5].xyz * asfloat(r4.xyz)));
    r1.w = asfloat(r4.y) * 0.25 + 0.75;
    r2.w = cb5[0].z * 0.5 + 0.75;
    r4.x = asuint((float)(max(r2.w, r1.w)));
    r4.xyzw = asuint((float4)(t11.Sample(s0_s, asfloat(r4.xzw)).xyzw));
  } else {
    r4.xyzw = asuint((float4)(float4(1.0,1.0,1.0,1.0)));
  }
  r1.w = saturate(dot(asfloat(r4.xyzw), cb2[46].xyzw));
  r2.w = asfloat(cmp(0.0 < r3.z) ? ~0u : 0u);
  r2.w = asuint(r2.w) ? 1.0 : 0.0;
  r4.xy = asuint((float2)(r3.xy / r3.ww));
  r4.xy = asuint((float2)(float2(0.5,0.5) + asfloat(r4.xy)));
  r4.xyzw = asuint((float4)(t0.Sample(s1_s, asfloat(r4.xy)).xyzw));
  r2.w = asfloat(r4.w) * r2.w;
  r3.x = dot(r3.xyz, r3.xyz);
  r3.xyzw = t1.Sample(s2_s, r3.xx).xyzw;
  r2.w = r3.x * r2.w;
  r1.w = r2.w * r1.w;
  r3.xyz = cb0[2].xyz * r1.www;
  r4.xy = asuint((float2)(float2(-20.0,-20.0) * v7.xy));
  r4.zw = asuint((float2)(-v7.xy * float2(-20.0,-20.0) + v7.zw));
  r4.xy = asuint((float2)(cb0[8].ww * asfloat(r4.zw) + asfloat(r4.xy)));
  r4.zw = asuint((float2)(cb0[8].zz * asfloat(r4.xy)));
  r5.xy = cb0[8].zz * asfloat(r4.xy) + -v8.xy;
  r5.xyzw = t2.Sample(s4_s, r5.xy).xyzw;
  r5.x = r5.x * r5.w;
  r5.xy = r5.xy * float2(2.0,2.0) + float2(-1.0,-1.0);
  r1.w = dot(r5.xy, r5.xy);
  r1.w = min(1.0, r1.w);
  r1.w = 1.0 + -r1.w;
  r1.w = sqrt(r1.w);
  r4.zw = asuint((float2)(asfloat(r4.zw) * float2(0.5,0.5) + v8.xy));
  r6.xyzw = t2.Sample(s4_s, asfloat(r4.zw)).xyzw;
  r6.x = r6.x * r6.w;
  r4.zw = asuint((float2)(r6.xy * float2(2.0,2.0) + float2(-1.0,-1.0)));
  r2.w = dot(asfloat(r4.zw), asfloat(r4.zw));
  r2.w = min(1.0, r2.w);
  r2.w = 1.0 + -r2.w;
  r2.w = sqrt(r2.w);
  r5.xy = r5.xy + asfloat(r4.zw);
  r5.z = r2.w * r1.w;
  r1.w = dot(r5.xyz, r5.xyz);
  r1.w = rsqrt(r1.w);
  r4.zw = asuint((float2)(r5.xy * r1.ww));
  r2.w = 9.99999996e-12 + v5.w;
  r3.w = 0.5 * r2.w;
  r5.w = -r2.w * 0.5 + v5.y;
  r6.y = -r5.w * cb1[5].x + r3.w;
  r6.x = v5.x;
  r6.xy = r6.xy / r2.ww;
  r4.zw = asuint((float2)(cb0[8].yy * asfloat(r4.zw) + r6.xy));
  r7.xyzw = t3.Sample(s3_s, asfloat(r4.zw)).xyzw;
  r8.xyzw = t4.Sample(s5_s, asfloat(r4.zw)).xyzw;
  r8.xyz = r8.xyz + -r7.xyz;
  r7.xyz = cb0[8].xxx * r8.xyz + r7.xyz;
  r8.xyz = v5.zxy / r2.www;
  r9.xyzw = t5.Sample(s6_s, r8.yz).xyzw;
  r2.w = cb1[7].z * r9.x + cb1[7].w;
  r2.w = 1.0 / r2.w;
  r3.w = cb1[7].z * r8.x + cb1[7].w;
  r3.w = 1.0 / r3.w;
  r2.w = -r3.w + r2.w;
  r3.w = 1.0 / cb1[5].z;
  r3.w = -1.0 + r3.w;
  r3.w = cb1[8].w * r3.w + 1.0;
  r2.w = r2.w / r3.w;
  r8.x = saturate(abs(r2.w) / cb0[13].x);
  r9.xyz = cb0[12].xyz + -cb0[11].xyz;
  r9.xyz = r8.xxx * r9.xyz + cb0[11].xyz;
  r8.y = 1.0;
  r10.xyzw = t6.Sample(s7_s, r8.xy).xyzw;
  r8.yzw = r10.xyz + -r9.xyz;
  r8.yzw = cb0[13].yyy * r8.yzw + r9.xyz;
  r9.xyzw = t7.Sample(s8_s, v8.zw).xyzw;
  r3.w = 1.0 + -r9.x;
  r4.z = asuint((float)(-cb0[15].y * v6.x + 1.0));
  r4.z = asuint((float)(asfloat(r4.z) + -abs(r2.w)));
  r4.z = asuint((float)(cb0[15].x * asfloat(r4.z) + abs(r2.w)));
  r3.w = asfloat(r4.z) + r3.w;
  r11.xyzw = cb0[17].zzyy * asfloat(r4.xyxy);
  r11.xyzw = float4(0.100000001,0.100000001,0.5,0.5) * r11.xyzw;
  r4.zw = asuint((float2)(v8.xy * float2(0.5,0.5) + r11.xy));
  r12.xyzw = t8.Sample(s9_s, asfloat(r4.zw)).xyzw;
  r4.zw = asuint((float2)(r12.yy * cb0[17].ww + r11.zw));
  r11.xyzw = t8.Sample(s9_s, asfloat(r4.zw)).xyzw;
  r4.zw = asuint((float2)(asfloat(r4.xy) * cb0[17].yy + v8.xy));
  r13.xyzw = t8.Sample(s9_s, asfloat(r4.zw)).xyzw;
  r4.z = asuint((float)(r13.z * r11.z));
  r4.w = asuint((float)(r3.w / cb0[17].x));
  r3.w = r3.w / cb0[18].x;
  r3.w = asfloat(r4.w) * asfloat(r4.z) + r3.w;
  r3.w = 1.0 + -r3.w;
  r3.w = saturate(cb0[14].w * r3.w);
  r4.z = asuint((float)(-cb0[11].w + r10.w));
  r4.z = asuint((float)(cb0[13].y * asfloat(r4.z) + cb0[11].w));
  r4.w = asuint((float)(cb0[13].z + r3.w));
  r5.w = 1.0 + -r8.x;
  r4.z = asuint((float)(1.0 + -asfloat(r4.z)));
  r4.z = asuint((float)(saturate(-r5.w * asfloat(r4.z) + asfloat(r4.w))));
  r8.xyz = r8.yzw + -r7.xyz;
  r7.xyz = asfloat(r4.zzz) * r8.xyz + r7.xyz;
  r6.zw = r5.xy * r1.ww + r12.yy;
  r6.zw = r6.zw * cb0[18].yy + r6.xy;
  r8.xyzw = t9.Sample(s10_s, r6.zw).xyzw;
  r10.x = v1.z;
  r10.y = v2.z;
  r10.z = v3.z;
  r4.w = asuint((float)(dot(r10.xyz, r2.xyz)));
  r4.w = asuint((float)(1.0 + -asfloat(r4.w)));
  r5.w = asfloat(r4.w) * asfloat(r4.w);
  r5.w = r5.w * r5.w;
  r4.w = asuint((float)(r5.w * asfloat(r4.w)));
  r4.w = asuint((float)(cb0[18].w * asfloat(r4.w)));
  r4.z = asuint((float)(cb0[18].z * asfloat(r4.z)));
  r4.z = asuint((float)(saturate(asfloat(r4.z) * asfloat(r4.w))));
  r8.xyz = r8.xyz + -r7.xyz;
  r7.xyz = asfloat(r4.zzz) * r8.xyz + r7.xyz;
  r4.z = asuint((float)(cb0[19].w * r12.y));
  r7.xyz = (RENODX_TONE_MAP_TYPE == 0.f) ? saturate(-r12.yyy * cb0[19].xxx + r7.xyz) : max(0.f, -r12.yyy * cb0[19].xxx + r7.xyz);
  r8.xyz = cb0[14].xyz * float3(3.0,3.0,3.0) + -r7.xyz;
  r7.xyz = r3.www * r8.xyz + r7.xyz;
  r4.w = asuint((float)(-v2.z * v2.z + 1.0));
  r4.w = asuint((float)(max(0.0, asfloat(r4.w))));
  r6.zw = cb0[20].yy * v8.xy;
  r8.xy = -r12.yy * cb0[19].ww + asfloat(r4.xy);
  r8.xy = cb0[20].xx * r8.xy + r6.zw;
  r8.xyzw = t8.Sample(s9_s, r8.xy).xyzw;
  r4.xy = asuint((float2)(asfloat(r4.xy) * float2(0.5,0.5) + asfloat(r4.zz)));
  r4.xy = asuint((float2)(asfloat(r4.xy) * cb0[20].xx + r6.zw));
  r10.xyzw = t8.Sample(s9_s, asfloat(r4.xy)).xyzw;
  r4.x = asuint((float)(r10.x + -r8.x));
  r4.x = cmp(asfloat(r4.x) >= cb0[19].z) ? ~0u : 0u;
  r4.y = asuint((float)(r4.x ? 1.0 : 0.0));
  r4.z = asuint((float)(1.0 + -r8.z));
  r4.x = (uint)(r4.x ? asuint(-1082130432) : asuint(-2147483648));
  r4.x = asuint((float)(asfloat(r4.z) + asfloat(r4.x)));
  r4.x = asuint((float)(cb0[20].z * asfloat(r4.x) + asfloat(r4.y)));
  r4.y = asuint((float)(cb0[19].y + asfloat(r4.w)));
  r8.xyz = cb3[5].xyz * v2.zzz;
  r8.xyz = cb3[4].xyz * v1.zzz + r8.xyz;
  r8.xyz = cb3[6].xyz * v3.zzz + r8.xyz;
  r4.z = asuint((float)(dot(r8.xyz, r2.xyz)));
  r4.z = asuint((float)(1.0 + -asfloat(r4.z)));
  r4.w = asuint((float)(100.0 * cb0[22].x));
  r4.z = asuint((float)(log2(asfloat(r4.z))));
  r4.z = asuint((float)(asfloat(r4.w) * asfloat(r4.z)));
  r4.z = asuint((float)(exp2(asfloat(r4.z))));
  r4.z = asuint((float)(saturate(cb0[21].w * asfloat(r4.z))));
  r7.xyz = asfloat(r4.yyy) * asfloat(r4.xxx) + r7.xyz;
  r7.xyz = max(0.f, r7.xyz);
  r8.xyz = cb0[21].xyz + -r7.xyz;
  r4.yzw = asuint((float3)(asfloat(r4.zzz) * r8.xyz + r7.xyz));
  r5.w = r12.y * r12.y;
  r5.w = cb0[22].y * r5.w;
  r4.x = asuint((float)(saturate(r5.w * asfloat(r4.x))));
  r7.xyz = float3(2.0,2.0,2.0) + -asfloat(r4.yzw);
  r4.xyz = asuint((float3)(asfloat(r4.xxx) * r7.xyz + asfloat(r4.yzw)));
  r6.xyzw = t10.Sample(s11_s, r6.xy).xyzw;
  r4.w = asuint((float)(1.0 + -r6.x));
  r6.xyz = saturate(cb4[1].xyz / asfloat(r4.www));
  r6.xyz = float3(-1.0,-1.0,-1.0) + r6.xyz;
  r6.xyz = cb0[22].zzz * r6.xyz + float3(1.0,1.0,1.0);
  r4.xyz = asuint((float3)(r6.xyz * asfloat(r4.xyz)));
  r3.w = saturate(cb0[23].x + r3.w);
  r5.xyz = r5.xyz * r1.www + float3(asfloat(0x80000000u),asfloat(0x80000000u),-1.0);
  r5.xyz = r3.www * r5.xyz + float3(0.0,0.0,1.0);
  r6.x = dot(v1.xyz, r5.xyz);
  r6.y = dot(v2.xyz, r5.xyz);
  r6.z = dot(v3.xyz, r5.xyz);
  r1.w = dot(r6.xyz, r6.xyz);
  r1.w = rsqrt(r1.w);
  r5.xyz = r6.xyz * r1.www;
  r4.xyz = asuint((float3)(float3(0.779083729,0.779083729,0.779083729) * asfloat(r4.xyz)));
  r1.w = 1.0 + -cb0[23].y;
  r0.xyz = r0.xyz * r0.www + r2.xyz;
  r0.w = dot(r0.xyz, r0.xyz);
  r0.w = max(0.00100000005, r0.w);
  r0.w = rsqrt(r0.w);
  r0.xyz = r0.xyz * r0.www;
  r0.w = dot(r5.xyz, r2.xyz);
  r2.x = saturate(dot(r5.xyz, r1.xyz));
  r2.y = saturate(dot(r5.xyz, r0.xyz));
  r0.x = saturate(dot(r1.xyz, r0.xyz));
  r0.y = r0.x * r0.x;
  r0.y = dot(r0.yy, r1.ww);
  r0.y = -0.5 + r0.y;
  r0.z = 1.0 + -r2.x;
  r1.x = r0.z * r0.z;
  r1.x = r1.x * r1.x;
  r0.z = r1.x * r0.z;
  r0.z = r0.y * r0.z + 1.0;
  r1.x = 1.0 + -abs(r0.w);
  r1.y = r1.x * r1.x;
  r1.y = r1.y * r1.y;
  r1.x = r1.y * r1.x;
  r0.y = r0.y * r1.x + 1.0;
  r0.y = r0.z * r0.y;
  r0.z = r1.w * r1.w;
  r0.z = max(0.00200000009, r0.z);
  r1.x = 1.0 + -r0.z;
  r1.y = abs(r0.w) * r1.x + r0.z;
  r1.x = r2.x * r1.x + r0.z;
  r0.w = r1.x * abs(r0.w);
  r0.w = r2.x * r1.y + r0.w;
  r0.w = 9.99999975e-06 + r0.w;
  r0.w = 0.5 / r0.w;
  r0.z = r0.z * r0.z;
  r1.x = r2.y * r0.z + -r2.y;
  r1.x = r1.x * r2.y + 1.0;
  r0.z = 0.318309873 * r0.z;
  r1.x = r1.x * r1.x + 1.00000001e-07;
  r0.z = r0.z / r1.x;
  r0.z = r0.w * r0.z;
  r0.z = 3.14159274 * r0.z;
  r0.z = max(9.99999975e-05, r0.z);
  r0.z = sqrt(r0.z);
  r0.yz = r0.yz * r2.xx;
  r1.xyz = r3.xyz * r0.yyy;
  r0.yzw = r0.zzz * r3.xyz;
  r0.x = 1.0 + -r0.x;
  r1.w = r0.x * r0.x;
  r1.w = r1.w * r1.w;
  r0.x = r1.w * r0.x;
  r0.x = r0.x * 0.779083729 + 0.220916301;
  r0.xyz = r0.yzw * r0.xxx;
  o0.xyz = asfloat(r4.xyz) * r1.xyz + r0.xyz;
  r0.x = saturate(abs(r2.w) / cb0[23].w);
  r0.y = saturate(cb0[15].y * v6.y + r9.y);
  o0.w = saturate(r0.x + -r0.y);
}

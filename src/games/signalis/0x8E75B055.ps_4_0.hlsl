#include "./shared.h"

#define cmp
#define asfloatbits(value) asfloat((asuint(value) * 3u) * 0xaaaaaaabu)

Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[8];
}




void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3;

  r0.xy = -cb0[5].yy + v1.xy;
  r0.z = dot(r0.xy, r0.xy);
  r0.w = r0.z * cb0[4].w + cb0[5].z;
  r0.z = cb0[4].w * r0.z;
  r0.xy = r0.xy * r0.ww;
  r0.xy = r0.xy * r0.zz + v1.xy;
  r0.x = cb0[3].x * r0.x;
  r0.y = r0.y * cb0[3].y + -0.5;
  r1.x = r0.x / cb0[3].x;
  r0.x = floor(r0.y);
  r0.y = frac(r0.y);
  r0.x = cb0[5].w + r0.x;
  r1.y = r0.x / cb0[3].x;
  r2.y = 1.0 / cb0[3].y;
  r2.x = 0.0;
  r0.xz = r2.xy + r1.xy;
  r1.xyzw = t0.Sample(s0_s, r1.xy).xyzw;
  r2.xyzw = t0.Sample(s0_s, r0.xz).xyzw;
  r1.xyz = ((asuint(r1.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r1.xyz;
  r2.xyz = ((asuint(r2.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r2.xyz;
  r1.xyz = (RENODX_TONE_MAP_TYPE == 0.f) ? saturate(r1.xyz) : max(0.f, r1.xyz);
  r2.xyz = (RENODX_TONE_MAP_TYPE == 0.f) ? saturate(r2.xyz) : max(0.f, r2.xyz);
  float3 safe_r2 = saturate(r2.xyz);
  r0.xzw = safe_r2 * safe_r2;
  r0.xzw = r0.xzw * r0.xzw;
  r0.xzw = r0.xzw * float3(2.0,2.0,2.0) + float3(2.0,2.0,2.0);
  r3.xyz = float3(0.5,0.5,0.5) * r0.xzw;
  r3.xyz = rsqrt(r3.xyz);
  r1.w = 1.0 + -r0.y;
  r0.y = r0.y + r0.y;
  r1.w = r1.w + r1.w;
  r3.xyz = r1.www * r3.xyz;
  r3.xyz = log2(r3.xyz);
  r3.xyz = r3.xyz * r0.xzw;
  r0.xzw = r0.xzw * float3(0.200000003,0.200000003,0.200000003) + float3(0.300000012,0.300000012,0.300000012);
  r3.xyz = exp2(r3.xyz);
  r3.xyz = float3(-1.44269502,-1.44269502,-1.44269502) * r3.xyz;
  r3.xyz = exp2(r3.xyz);
  r3.xyz = float3(1.39999998,1.39999998,1.39999998) * r3.xyz;
  r0.xzw = r3.xyz / r0.xzw;
  r0.xzw = r2.xyz * r0.xzw;
  float3 safe_r1 = saturate(r1.xyz);
  r2.xyz = safe_r1 * safe_r1;
  r2.xyz = r2.xyz * r2.xyz;
  r2.xyz = r2.xyz * float3(2.0,2.0,2.0) + float3(2.0,2.0,2.0);
  r3.xyz = float3(0.5,0.5,0.5) * r2.xyz;
  r3.xyz = rsqrt(r3.xyz);
  r3.xyz = r3.xyz * r0.yyy;
  r3.xyz = log2(r3.xyz);
  r3.xyz = r3.xyz * r2.xyz;
  r2.xyz = r2.xyz * float3(0.200000003,0.200000003,0.200000003) + float3(0.300000012,0.300000012,0.300000012);
  r3.xyz = exp2(r3.xyz);
  r3.xyz = float3(-1.44269502,-1.44269502,-1.44269502) * r3.xyz;
  r3.xyz = exp2(r3.xyz);
  r3.xyz = float3(1.39999998,1.39999998,1.39999998) * r3.xyz;
  r2.xyz = r3.xyz / r2.xyz;
  r0.xyz = r1.xyz * r2.xyz + r0.xzw;
  r0.w = cb0[3].x * v1.x;
  r0.w = cb0[3].x * r0.w;
  r0.w = r0.w / cb0[3].x;
  r0.w = r0.w / cb0[7].z;
  r1.x = asfloat(cmp(r0.w >= -r0.w) ? ~0u : 0u);
  r0.w = frac(abs(r0.w));
  r0.w = asfloatbits(asuint(r1.x) ? asuint(r0.w) : asuint(-r0.w));
  r0.w = cb0[7].z * r0.w;
  r0.w = floor(r0.w);
  r1.x = cb0[6].w + -cb0[6].x;
  r1.yz = cb0[7].xy + -cb0[6].yz;
  r1.xyz = r0.www * r1.xyz + cb0[6].xyz;
  r0.xyz = max(0.f, r1.xyz * r0.xyz);
  r0.w = 1.0 / cb0[5].x;
  o0.xyz = (r0.xyz > 0.f) ? exp2(r0.www * log2(max(r0.xyz, 1.17549435e-38f))) : 0.f;
  o0.w = 1.0;
}

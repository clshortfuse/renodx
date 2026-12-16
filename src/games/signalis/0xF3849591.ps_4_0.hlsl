#include "./shared.h"

#define cmp
#define asfloatbits(value) asfloat((asuint(value) * 3u) * 0xaaaaaaabu)

Texture2D<float4> t4 : register(t4);

Texture2D<float4> t3 : register(t3);

Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s4_s : register(s4);

SamplerState s3_s : register(s3);

SamplerState s2_s : register(s2);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb1 : register(b1)
{
  float4 cb1[7];
}

cbuffer cb0 : register(b0)
{
  float4 cb0[17];
}




void main(
  float4 v0 : SV_POSITION0,
  float2 in_v1_xy : TEXCOORD0,
  float2 in_v1_zw : TEXCOORD1,
  float2 in_v2_xy : TEXCOORD2,
  float2 in_v2_zw : TEXCOORD3,
  out float4 o0 : SV_Target0)
{
  float4 v1 = 0;
  v1.xy = in_v1_xy;
  v1.zw = in_v1_zw;
  float4 v2 = 0;
  v2.xy = in_v2_xy;
  v2.zw = in_v2_zw;
  float4 r0,r1,r2,r3;

  r0.xyzw = float4(1.0,1.0,-1.0,0.0) * cb0[10].xyxy;
  r1.xyzw = -r0.xywy * cb0[11].xxxx + v2.zwzw;
  r2.xyzw = t2.Sample(s3_s, r1.xy).xyzw;
  r1.xyzw = t2.Sample(s3_s, r1.zw).xyzw;
  r1.xyz = r1.xyz * float3(2.0,2.0,2.0) + r2.xyz;
  r2.xy = -r0.zy * cb0[11].xx + v2.zw;
  r2.xyzw = t2.Sample(s3_s, r2.xy).xyzw;
  r1.xyz = r2.xyz + r1.xyz;
  r2.xyzw = r0.zwxw * cb0[11].xxxx + v2.zwzw;
  r3.xyzw = t2.Sample(s3_s, r2.xy).xyzw;
  r2.xyzw = t2.Sample(s3_s, r2.zw).xyzw;
  r1.xyz = r3.xyz * float3(2.0,2.0,2.0) + r1.xyz;
  r3.xyzw = t2.Sample(s3_s, v2.zw).xyzw;
  r1.xyz = r3.xyz * float3(4.0,4.0,4.0) + r1.xyz;
  r1.xyz = r2.xyz * float3(2.0,2.0,2.0) + r1.xyz;
  r2.xyzw = r0.zywy * cb0[11].xxxx + v2.zwzw;
  r0.xy = r0.xy * cb0[11].xx + v2.zw;
  r0.xyzw = t2.Sample(s3_s, r0.xy).xyzw;
  r3.xyzw = t2.Sample(s3_s, r2.xy).xyzw;
  r2.xyzw = t2.Sample(s3_s, r2.zw).xyzw;
  r1.xyz = r3.xyz + r1.xyz;
  r1.xyz = r2.xyz * float3(2.0,2.0,2.0) + r1.xyz;
  r0.xyz = r1.xyz + r0.xyz;
  r0.xyz = cb0[11].yyy * r0.xyz;
  r0.xyz = float3(0.0625,0.0625,0.0625) * r0.xyz;
  r1.xyzw = t0.Sample(s2_s, v1.xy).xyzw;
  r2.xyzw = t1.Sample(s0_s, v1.zw).xyzw;
  r1.xyz = r2.xyz * r1.xxx;
  r1.xyz = ((asuint(r1.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : max(0.f, r1.xyz);
  r2.xyz = r1.xyz * float3(0.305306017,0.305306017,0.305306017) + float3(0.682171106,0.682171106,0.682171106);
  r2.xyz = r1.xyz * r2.xyz + float3(0.0125228781,0.0125228781,0.0125228781);
  r1.xyz = r1.xyz * r2.xyz + r0.xyz;
  r2.xyzw = t3.Sample(s4_s, v2.xy).xyzw;
  r2.xyz = cb0[11].zzz * r2.xyz;
  r0.xyz = r0.xyz * r2.xyz + r1.xyz;
  r0.w = cb1[6].x / cb1[6].y;
  r0.w = -1.0 + r0.w;
  r0.w = cb0[16].w * r0.w + 1.0;
  r1.xy = -cb0[15].xy + v1.xy;
  r1.xy = (cb0[16].xx * shader_injection.fx_vignette) * abs(r1.xy);
  r0.w = r1.x * r0.w;
  float2 vig_d = float2(r0.w, r1.y);
  vig_d = (vig_d > 0.f) ? exp2(cb0[16].zz * log2(max(vig_d, 1.17549435e-38f))) : (cb0[16].zz == 0.f ? 1.f : 0.f);
  r0.w = max(0.0, 1.0 - dot(vig_d, vig_d));
  r0.w = (r0.w > 0.f) ? exp2(cb0[16].y * log2(max(r0.w, 1.17549435e-38f))) : (cb0[16].y == 0.f ? 1.f : 0.f);
  if (shader_injection.fx_vignette == 0.f) r0.w = 1.f;
  r1.xyz = float3(1.0,1.0,1.0) + -cb0[14].xyz;
  r1.xyz = r0.www * r1.xyz + cb0[14].xyz;
  r0.xyz = r1.xyz * r0.xyz;
  r0.xyz = ((asuint(r0.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : ((RENODX_TONE_MAP_TYPE == 0.f) ? saturate(r0.xyz) : max(0.f, r0.xyz));
  r0.xyz = log2(r0.xyz);
  r0.xyz = float3(0.416666657,0.416666657,0.416666657) * r0.xyz;
  r0.xyz = exp2(r0.xyz);
  r0.xyz = r0.xyz * float3(1.05499995,1.05499995,1.05499995) + float3(-0.0549999997,-0.0549999997,-0.0549999997);
  r0.xyz = max(float3(0.0,0.0,0.0), r0.xyz);
  r1.xy = v1.xy * cb0[6].xy + cb0[6].zw;
  r1.xyzw = t4.Sample(s1_s, r1.xy).xyzw;
  r0.w = r1.w * 2.0 + -1.0;
  r1.x = asfloat(cmp(0.0 < r0.w) ? ~0u : 0u);
  r1.y = asfloat(cmp(r0.w < 0.0) ? ~0u : 0u);
  r0.w = 1.0 + -abs(r0.w);
  r0.w = sqrt(r0.w);
  r0.w = 1.0 + -r0.w;
  r1.x = asfloatbits(-asint(r1.x) + asint(r1.y));
  r1.x = asint(r1.x);
  r0.w = r1.x * r0.w;
  o0.xyz = r0.www * float3(0.00392156886,0.00392156886,0.00392156886) + r0.xyz;
  o0.w = 1.0;
}

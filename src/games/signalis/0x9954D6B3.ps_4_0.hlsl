#include "./shared.h"

#define cmp
#define asfloatbits(value) asfloat((asuint(value) * 3u) * 0xaaaaaaabu)

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[9];
}




void main(
  float4 v0 : SV_POSITION0,
  float2 in_v1_xy : TEXCOORD0,
  float2 in_v1_zw : TEXCOORD2,
  float4 v2 : TEXCOORD1,
  out float4 o0 : SV_Target0)
{
  float4 v1 = 0;
  v1.xy = in_v1_xy;
  v1.zw = in_v1_zw;
  float4 r0,r1,r2,r3;

  r0.xyzw = t1.Sample(s1_s, v2.zw).xyzw;
  r0.xyz = float3(0.0,1.0,0.0) * r0.xyz;
  r1.xyzw = t1.Sample(s1_s, v2.xy).xyzw;
  r0.xyz = r1.xyz * float3(1.0,0.0,0.0) + r0.xyz;
  r1.xyzw = t1.Sample(s1_s, v1.zw).xyzw;
  r0.xyz = r1.xyz * float3(0.0,0.0,1.0) + r0.xyz;
  r0.xyz = float3(-0.5,-0.5,-0.5) + r0.xyz;
  r1.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  r1.xyz = ((asuint(r1.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r1.xyz;
  if (RENODX_TONE_MAP_TYPE == 0.f) {
    r1.xyz = saturate(r1.xyz);
  }
  r0.w = dot(r1.xyz, float3(0.219999999,0.707000017,0.0710000023));
  r0.w = -cb0[8].x + r0.w;
  r2.xy = saturate(cb0[8].yz * r0.ww);
  r0.w = dot(cb0[6].zy, r2.xy);
  r0.w = max(0.0, r0.w);
  r0.w = cb0[6].x + r0.w;
  r2.xyz = cb0[4].xyz * r0.www;
  r0.xyz = saturate(r2.xyz * r0.xyz + float3(0.5,0.5,0.5));
  r2.xyz = float3(1.0,1.0,1.0) + -r0.xyz;
  float3 scene = r1.xyz;
  float3 sdr = saturate(scene);
  r1.xyz = sdr;
  o0.w = saturate(r1.w);
  r3.xyz = float3(-0.5,-0.5,-0.5) + r1.xyz;
  r3.xyz = -r3.xyz * float3(2.0,2.0,2.0) + float3(1.0,1.0,1.0);
  r2.xyz = -r3.xyz * r2.xyz + float3(1.0,1.0,1.0);
  r0.xyz = r1.xyz * r0.xyz;
  r1.xyz = asfloat(cmp(r1.xyz >= float3(0.5,0.5,0.5)) ? ~0u : 0u);
  r0.xyz = asfloatbits(asuint(r1.xyz) ? uint3(0,0,0) : asuint(r0.xyz));
  r1.xyz = asfloatbits(asint(r1.xyz) & int3(1065353216,1065353216,1065353216));
  r0.xyz = r0.xyz + r0.xyz;
  float3 overlaid = (r1.xyz * r2.xyz + r0.xyz) + (scene - sdr);
  o0.xyz = lerp(scene, overlaid, shader_injection.fx_film_grain);
}

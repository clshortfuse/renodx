#include "./shared.h"

#define cmp
#define asfloatbits(value) asfloat((asuint(value) * 3u) * 0xaaaaaaabu)

Texture2D<float4> t0 : register(t0);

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
  float2 v3 : TEXCOORD4,
  out float4 o0 : SV_Target0)
{
  float4 v1 = 0;
  v1.xy = in_v1_xy;
  v1.zw = in_v1_zw;
  float4 r0,r1,r2;

  r0.xy = v3.xy + v1.xy;
  r0.xy = cb0[3].zw * r0.xy;
  r0.xy = asfloatbits((int2)r0.xy);
  r0.z = asfloatbits((int)cb0[8].w);
  r0.yz = asfloatbits(asuint(r0.zy) << int2(16,8));
  r0.y = asfloatbits(asint(r0.z) + asint(r0.y));
  r0.x = asfloatbits(asint(r0.x) + asint(r0.y));
  r0.y = asfloatbits(asuint(r0.x) << 13);
  r0.x = asfloatbits(asint(r0.x) ^ asint(r0.y));
  r0.y = asfloatbits(asuint(r0.x) * asuint(r0.x));
  r0.y = asfloatbits(asint(r0.y) * 15731 + 789221);
  r0.x = asfloatbits(asint(r0.x) * asint(r0.y) + 1376312589);
  r0.x = asfloatbits(asint(r0.x) & 2147483647);
  r0.x = asint(r0.x);
  r0.x = r0.x * 4.65661287e-10 + -0.5;
  r1.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  r1.xyz = ((asuint(r1.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r1.xyz;
  if (RENODX_TONE_MAP_TYPE == 0.f) {
    r1.xyz = saturate(r1.xyz);
  }
  r1.w = saturate(r1.w);
  r0.y = dot(r1.xyz, float3(0.219999999,0.707000017,0.0710000023));
  r0.y = -cb0[8].x + r0.y;
  r0.yz = saturate(cb0[8].yz * r0.yy);
  r0.y = dot(cb0[6].zy, r0.yz);
  r0.y = max(0.0, r0.y);
  r0.y = cb0[6].x + r0.y;
  r0.x = saturate(r0.y * r0.x + 0.5);
  r0.y = 1.0 + -r0.x;
  float3 scene = r1.xyz;
  float3 sdr = saturate(scene);
  r1.xyz = sdr;
  r2.xyz = float3(-0.5,-0.5,-0.5) + r1.xyz;
  r2.xyz = -r2.xyz * float3(2.0,2.0,2.0) + float3(1.0,1.0,1.0);
  r0.yzw = -r2.xyz * r0.yyy + float3(1.0,1.0,1.0);
  r2.xyz = r1.xyz + r1.xyz;
  r2.xyz = r2.xyz * r0.xxx;
  r1.xyz = asfloat(cmp(r1.xyz >= float3(0.5,0.5,0.5)) ? ~0u : 0u);
  o0.w = r1.w;
  r2.xyz = asfloatbits(asuint(r1.xyz) ? uint3(0,0,0) : asuint(r2.xyz));
  r1.xyz = asfloatbits(asint(r1.xyz) & int3(1065353216,1065353216,1065353216));
  float3 overlaid = (r1.xyz * r0.yzw + r2.xyz) + (scene - sdr);
  o0.xyz = lerp(scene, overlaid, shader_injection.fx_film_grain);
}

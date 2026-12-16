#include "./shared.h"

#define cmp
#define asfloatbits(value) asfloat((asuint(value) * 3u) * 0xaaaaaaabu)

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);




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

  r0.xyzw = t1.Sample(s1_s, v1.xy).xyzw;
  r0.xyz = saturate(r0.xyz);
  r1.xyz = float3(1.0,1.0,1.0) + -r0.xyz;
  r2.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  r2.xyz = ((asuint(r2.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r2.xyz;
  if (RENODX_TONE_MAP_TYPE == 0.f) {
    r2.xyz = saturate(r2.xyz);
  }
  float3 scene = r2.xyz;
  float3 sdr = saturate(scene);
  r2.xyz = sdr;
  o0.w = saturate(r2.w);
  r3.xyz = float3(-0.5,-0.5,-0.5) + r2.xyz;
  r3.xyz = -r3.xyz * float3(2.0,2.0,2.0) + float3(1.0,1.0,1.0);
  r1.xyz = -r3.xyz * r1.xyz + float3(1.0,1.0,1.0);
  r3.xyz = asfloat(cmp(r2.xyz >= float3(0.5,0.5,0.5)) ? ~0u : 0u);
  r2.xyz = asfloatbits(asuint(r3.xyz) ? uint3(0,0,0) : asuint(r2.xyz));
  r3.xyz = asfloatbits(asint(r3.xyz) & int3(1065353216,1065353216,1065353216));
  r0.xyz = r2.xyz * r0.xyz;
  r0.xyz = r0.xyz + r0.xyz;
  float3 overlaid = (r3.xyz * r1.xyz + r0.xyz) + (scene - sdr);
  o0.xyz = lerp(scene, overlaid, shader_injection.fx_film_grain);
}

#include "./shared.h"

#define cmp
#define asfloatbits(value) asfloat((asuint(value) * 3u) * 0xaaaaaaabu)

Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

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
  float4 r0,r1,r2,r3,r4,r5;

  r0.xyzw = t0.Sample(s1_s, v1.xy).xyzw;
  r0.yz = v1.xy * float2(2.0,2.0) + float2(-1.0,-1.0);
  r0.w = dot(r0.yz, r0.yz);
  r0.yz = r0.yz * r0.ww;
  r0.yz = (cb0[7].xx * shader_injection.fx_chromatic_aberration) * r0.yz;
  r1.xy = cb0[2].zw * -r0.yz;
  r1.xy = float2(0.5,0.5) * r1.xy;
  r0.w = dot(r1.xy, r1.xy);
  r0.w = sqrt(r0.w);
  r0.w = asfloatbits((int)r0.w);
  r0.w = asfloatbits(max(3, asint(r0.w)));
  r0.w = asfloatbits(min(16, asint(r0.w)));
  r1.x = asint(r0.w);
  r0.yz = -r0.yz / r1.xx;
  r2.y = 0.0;
  r1.yzw = float3(0.0,0.0,0.0);
  r2.zw = v1.xy;
  r3.xyzw = float4(0.0,0.0,0.0,0.0);
  [loop] while (true) {
    r4.x = asfloat(cmp(asint(r3.w) >= asint(r0.w)) ? ~0u : 0u);
    if (asuint(r4.x) != 0) break;
    r4.x = asint(r3.w);
    r4.x = 0.5 + r4.x;
    r2.x = r4.x / r1.x;
    r4.xy = r2.zw * cb0[3].xy + cb0[3].zw;
    r4.xyzw = t1.SampleLevel(s0_s, r4.xy, 0.0).xyzw;
    r4.xyz = ((asuint(r4.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r4.xyz;
    r5.xyzw = t2.SampleLevel(s2_s, r2.xy, 0.0).xyzw;
    r1.yzw = r4.xyz * r5.xyz + r1.yzw;
    r3.xyz = r5.xyz + r3.xyz;
    r2.zw = r2.zw + r0.yz;
    r3.w = asfloatbits(asint(r3.w) + 1);
  }
  r0.yzw = r1.yzw / r3.xyz;
  r0.xyz = r0.yzw * r0.xxx;
  r0.xyz = ((asuint(r0.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : max(0.f, r0.xyz);
  r1.xyz = r0.xyz * float3(0.305306017,0.305306017,0.305306017) + float3(0.682171106,0.682171106,0.682171106);
  r1.xyz = r0.xyz * r1.xyz + float3(0.0125228781,0.0125228781,0.0125228781);
  r0.xyz = r1.xyz * r0.xyz;
  r1.xy = -cb0[15].xy + v1.xy;
  r1.xy = (cb0[16].xx * shader_injection.fx_vignette) * abs(r1.xy);
  r0.w = cb1[6].x / cb1[6].y;
  r0.w = -1.0 + r0.w;
  r0.w = cb0[16].w * r0.w + 1.0;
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
  o0.xyz = max(float3(0.0,0.0,0.0), r0.xyz);
  o0.w = 1.0;
}

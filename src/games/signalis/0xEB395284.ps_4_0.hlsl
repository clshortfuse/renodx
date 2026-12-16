#define cmp

Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s2_s : register(s2);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb2 : register(b2)
{
  float4 cb2[1];
}

cbuffer cb1 : register(b1)
{
  float4 cb1[5];
}

cbuffer cb0 : register(b0)
{
  float4 cb0[13];
}




void main(
  float4 v0 : SV_POSITION0,
  float4 v1 : TEXCOORD0,
  float3 v2 : TEXCOORD1,
  float4 v3 : TEXCOORD2,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3,r4;

  r0.xy = v3.xy / v3.ww;
  r0.xy = float2(0.5,0.5) + r0.xy;
  r0.xyzw = t0.Sample(s0_s, r0.xy).xyzw;
  r0.x = asfloat(cmp(0.0 < v3.z) ? ~0u : 0u);
  r0.x = asuint(r0.x) ? 1.0 : 0.0;
  r0.x = r0.x * r0.w;
  r0.y = dot(v3.xyz, v3.xyz);
  r1.xyzw = t1.Sample(s1_s, r0.yy).xyzw;
  r0.x = r1.x * r0.x;
  r0.xyz = cb0[6].xyz * r0.xxx;
  r1.xyz = cb2[0].www * -v1.xyz + cb2[0].xyz;
  r0.w = dot(r1.xyz, r1.xyz);
  r0.w = rsqrt(r0.w);
  r1.xyz = r1.xyz * r0.www;
  r2.xyz = cb1[4].xyz + -v1.xyz;
  r0.w = dot(r2.xyz, r2.xyz);
  r0.w = rsqrt(r0.w);
  r3.xyz = r2.xyz * r0.www + r1.xyz;
  r2.xyz = r2.xyz * r0.www;
  r0.w = dot(r3.xyz, r3.xyz);
  r0.w = rsqrt(r0.w);
  r3.xyz = r3.xyz * r0.www;
  r0.w = dot(v2.xyz, v2.xyz);
  r0.w = rsqrt(r0.w);
  r4.xyz = v2.xyz * r0.www;
  r0.w = saturate(dot(r4.xyz, r3.xyz));
  r1.w = saturate(dot(r1.xyz, r3.xyz));
  r1.x = dot(r4.xyz, r1.xyz);
  r1.y = dot(r4.xyz, r2.xyz);
  r0.w = r0.w * r0.w;
  r0.w = r0.w * -0.9375 + 1.0;
  r0.w = r0.w * r0.w + 1.00000001e-07;
  r0.w = 0.0198943671 / r0.w;
  r1.z = abs(r1.y) * 0.75 + 0.25;
  r2.x = max(0.0, r1.x);
  r2.y = min(1.0, r2.x);
  r2.z = r2.y * 0.75 + 0.25;
  r2.z = r2.z * abs(r1.y);
  r1.y = 1.0 + -abs(r1.y);
  r1.z = r2.y * r1.z + r2.z;
  r1.z = 9.99999975e-06 + r1.z;
  r1.z = 0.5 / r1.z;
  r0.w = r1.z * r0.w;
  r0.w = 3.14159274 * r0.w;
  r0.w = max(9.99999975e-05, r0.w);
  r0.w = sqrt(r0.w);
  r0.w = r0.w * r2.y;
  r2.yzw = float3(-0.220916301,-0.220916301,-0.220916301) + cb0[8].xyz;
  r2.yzw = cb0[10].xxx * r2.yzw + float3(0.220916301,0.220916301,0.220916301);
  r1.z = dot(r2.yzw, r2.yzw);
  r1.z = asfloat(cmp(r1.z != 0.0) ? ~0u : 0u);
  r1.z = asuint(r1.z) ? 1.0 : 0.0;
  r0.w = r1.z * r0.w;
  r3.xyz = r0.xyz * r0.www;
  r0.w = 1.0 + -r1.w;
  r1.z = r0.w * r0.w;
  r1.z = r1.z * r1.z;
  r0.w = r1.z * r0.w;
  r4.xyz = float3(1.0,1.0,1.0) + -r2.yzw;
  r2.yzw = r4.xyz * r0.www + r2.yzw;
  r2.yzw = r3.xyz * r2.yzw;
  r0.w = r1.y * r1.y;
  r0.w = r0.w * r0.w;
  r0.w = r0.w * r1.y;
  r1.y = r1.w + r1.w;
  r1.y = r1.y * r1.w;
  r1.y = r1.y * 0.5 + -0.5;
  r0.w = r1.y * r0.w + 1.0;
  r1.z = -cb0[12].y * 0.5 + 1.0;
  r1.w = -r1.x * r1.z + 1.0;
  r1.x = r1.x * r1.z;
  r1.x = cb0[12].y * 0.5 + r1.x;
  r1.x = max(0.0, r1.x);
  r1.x = log2(r1.x);
  r1.x = cb0[12].x * r1.x;
  r1.x = exp2(r1.x);
  r1.z = r1.w * r1.w;
  r1.z = r1.z * r1.z;
  r1.z = r1.z * r1.w;
  r1.y = r1.y * r1.z + 1.0;
  r0.w = r1.y * r0.w;
  r0.w = r0.w * r2.x + r1.x;
  r0.xyz = r0.www * r0.xyz;
  r0.w = -cb0[10].x * 0.779083729 + 0.779083729;
  r1.xyz = cb0[8].xyz * r0.www;
  r0.xyz = r0.xyz * r1.xyz + r2.yzw;
  r1.xy = cb1[0].xx * cb0[10].zw + v1.xy;
  r1.xy = r1.xy * cb0[9].xy + cb0[9].zw;
  r1.xyzw = t2.Sample(s2_s, r1.xy).xyzw;
  r0.w = r1.x * 0.200000003 + 0.5;
  r1.x = v1.z / cb0[12].z;
  r1.x = 1.0 + r1.x;
  r1.x = cb0[10].y * r1.x;
  r0.w = r1.x * r0.w;
  r0.xyz = max(0.f, r0.xyz);
  r0.w = saturate(r0.w);
  o0.xyz = r0.xyz * r0.www;
  o0.w = 0.0;
}

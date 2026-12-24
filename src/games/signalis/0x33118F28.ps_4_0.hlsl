#define cmp

Texture2D<float4> t2 : register(t2);

TextureCube<float4> t1 : register(t1);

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
  float3 v3 : TEXCOORD2,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3,r4,r5;

  r0.xyz = cb2[0].www * -v1.xyz + cb2[0].xyz;
  r0.w = dot(r0.xyz, r0.xyz);
  r0.w = rsqrt(r0.w);
  r0.xyz = r0.xyz * r0.www;
  r1.xyz = cb1[4].xyz + -v1.xyz;
  r0.w = dot(r1.xyz, r1.xyz);
  r0.w = rsqrt(r0.w);
  r2.xyz = r1.xyz * r0.www + r0.xyz;
  r1.xyz = r1.xyz * r0.www;
  r0.w = dot(r2.xyz, r2.xyz);
  r0.w = rsqrt(r0.w);
  r2.xyz = r2.xyz * r0.www;
  r0.w = dot(v2.xyz, v2.xyz);
  r0.w = rsqrt(r0.w);
  r3.xyz = v2.xyz * r0.www;
  r0.w = saturate(dot(r3.xyz, r2.xyz));
  r1.w = saturate(dot(r0.xyz, r2.xyz));
  r0.x = dot(r3.xyz, r0.xyz);
  r0.y = dot(r3.xyz, r1.xyz);
  r0.z = r0.w * r0.w;
  r0.z = r0.z * -0.9375 + 1.0;
  r0.z = r0.z * r0.z + 1.00000001e-07;
  r0.w = abs(r0.y) * 0.75 + 0.25;
  r1.x = max(0.0, r0.x);
  r1.y = min(1.0, r1.x);
  r1.z = r1.y * 0.75 + 0.25;
  r1.z = r1.z * abs(r0.y);
  r0.y = 1.0 + -abs(r0.y);
  r0.w = r1.y * r0.w + r1.z;
  r0.w = 9.99999975e-06 + r0.w;
  r0.zw = float2(0.0198943671,0.5) / r0.zw;
  r0.z = r0.w * r0.z;
  r0.z = 3.14159274 * r0.z;
  r0.z = max(9.99999975e-05, r0.z);
  r0.z = sqrt(r0.z);
  r0.z = r0.z * r1.y;
  r2.xyz = float3(-0.220916301,-0.220916301,-0.220916301) + cb0[8].xyz;
  r2.xyz = cb0[10].xxx * r2.xyz + float3(0.220916301,0.220916301,0.220916301);
  r0.w = dot(r2.xyz, r2.xyz);
  r0.w = asfloat(cmp(r0.w != 0.0) ? ~0u : 0u);
  r0.w = asuint(r0.w) ? 1.0 : 0.0;
  r0.z = r0.z * r0.w;
  r0.w = dot(v3.xyz, v3.xyz);
  r3.xyzw = t0.Sample(s1_s, r0.ww).xyzw;
  r4.xyzw = t1.Sample(s0_s, v3.xyz).xyzw;
  r0.w = r4.w * r3.x;
  r3.xyz = cb0[6].xyz * r0.www;
  r4.xyz = r3.xyz * r0.zzz;
  r0.z = 1.0 + -r1.w;
  r0.w = r0.z * r0.z;
  r0.w = r0.w * r0.w;
  r0.z = r0.w * r0.z;
  r5.xyz = float3(1.0,1.0,1.0) + -r2.xyz;
  r2.xyz = r5.xyz * r0.zzz + r2.xyz;
  r2.xyz = r4.xyz * r2.xyz;
  r0.z = r0.y * r0.y;
  r0.z = r0.z * r0.z;
  r0.y = r0.z * r0.y;
  r0.z = r1.w + r1.w;
  r0.z = r0.z * r1.w;
  r0.z = r0.z * 0.5 + -0.5;
  r0.y = r0.z * r0.y + 1.0;
  r0.w = -cb0[12].y * 0.5 + 1.0;
  r1.y = -r0.x * r0.w + 1.0;
  r0.x = r0.x * r0.w;
  r0.x = cb0[12].y * 0.5 + r0.x;
  r0.x = max(0.0, r0.x);
  r0.x = log2(r0.x);
  r0.x = cb0[12].x * r0.x;
  r0.x = exp2(r0.x);
  r0.w = r1.y * r1.y;
  r0.w = r0.w * r0.w;
  r0.w = r0.w * r1.y;
  r0.z = r0.z * r0.w + 1.0;
  r0.y = r0.z * r0.y;
  r0.x = r0.y * r1.x + r0.x;
  r0.xyz = r0.xxx * r3.xyz;
  r0.w = -cb0[10].x * 0.779083729 + 0.779083729;
  r1.xyz = cb0[8].xyz * r0.www;
  r0.xyz = r0.xyz * r1.xyz + r2.xyz;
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

Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb1 : register(b1)
{
  float4 cb1[7];
}

cbuffer cb0 : register(b0)
{
  float4 cb0[8];
}




void main(
  float4 v0 : SV_POSITION0,
  float2 in_v1_xy : TEXCOORD0,
  float2 in_v1_zw : TEXCOORD1,
  out float4 o0 : SV_Target0,
  out float4 o1 : SV_Target1)
{
  float4 v1 = 0;
  v1.xy = in_v1_xy;
  v1.zw = in_v1_zw;
  float4 r0,r1,r2,r3,r4;

  r0.xy = float2(-1.0,-1.0) + cb1[6].zw;
  r0.xy = r0.xy / cb0[7].zz;
  r1.xy = v1.zw + -r0.xy;
  r1.xyzw = t0.Sample(s0_s, r1.xy).xyzw;
  r1.x = saturate(r1.x);
  r1.yzw = r1.yzw * float3(2.0,2.0,2.0) + float3(-1.0,-1.0,-1.0);
  r2.xyzw = t0.Sample(s0_s, v1.zw).xyzw;
  r2.x = saturate(r2.x);
  r2.yzw = r2.yzw * float3(2.0,2.0,2.0) + float3(-1.0,-1.0,-1.0);
  r1.y = dot(r2.yzw, r1.yzw);
  r1.y = -0.800000012 + r1.y;
  r1.y = saturate(5.00000048 * r1.y);
  r1.z = r1.y * -2.0 + 3.0;
  r1.y = r1.y * r1.y;
  r1.y = r1.z * r1.y;
  r1.x = r1.x * r1.y + r2.x;
  r0.zw = -r0.yx;
  r3.xyzw = v1.zwzw + r0.xzwy;
  r0.xy = v1.zw + r0.xy;
  r0.xyzw = t0.Sample(s0_s, r0.xy).xyzw;
  r0.x = saturate(r0.x);
  r4.xyzw = t0.Sample(s0_s, r3.xy).xyzw;
  r4.x = saturate(r4.x);
  r3.xyzw = t0.Sample(s0_s, r3.zw).xyzw;
  r3.x = saturate(r3.x);
  r4.yzw = r4.yzw * float3(2.0,2.0,2.0) + float3(-1.0,-1.0,-1.0);
  r1.z = dot(r2.yzw, r4.yzw);
  r1.z = -0.800000012 + r1.z;
  r1.z = saturate(5.00000048 * r1.z);
  r1.w = r1.z * -2.0 + 3.0;
  r1.z = r1.z * r1.z;
  r2.x = r1.w * r1.z;
  r1.y = r1.w * r1.z + r1.y;
  r1.x = r4.x * r2.x + r1.x;
  r3.yzw = r3.yzw * float3(2.0,2.0,2.0) + float3(-1.0,-1.0,-1.0);
  r1.z = dot(r2.yzw, r3.yzw);
  r1.z = -0.800000012 + r1.z;
  r1.z = saturate(5.00000048 * r1.z);
  r1.w = r1.z * -2.0 + 3.0;
  r1.z = r1.z * r1.z;
  r2.x = r1.w * r1.z;
  r1.y = r1.w * r1.z + r1.y;
  r1.x = r3.x * r2.x + r1.x;
  r0.yzw = r0.yzw * float3(2.0,2.0,2.0) + float3(-1.0,-1.0,-1.0);
  r0.y = dot(r2.yzw, r0.yzw);
  r0.y = -0.800000012 + r0.y;
  r0.y = saturate(5.00000048 * r0.y);
  r0.z = r0.y * -2.0 + 3.0;
  r0.y = r0.y * r0.y;
  r0.w = r0.z * r0.y;
  r0.y = r0.z * r0.y + r1.y;
  r0.y = 1.0 + r0.y;
  r0.x = r0.x * r0.w + r1.x;
  r0.x = saturate(r0.x / r0.y);
  o0.w = r0.x;
  r0.x = 1.0 + -r0.x;
  r0.x = max(0.0, r0.x);
  r0.x = log2(r0.x);
  r0.x = 0.416666657 * r0.x;
  r0.x = exp2(r0.x);
  r0.x = r0.x * 1.05499995 + -0.0549999997;
  r0.x = max(0.0, r0.x);
  o1.xyz = float3(1.0,1.0,1.0) + -r0.xxx;
  o0.xyz = float3(0.0,0.0,0.0);
  o1.w = 0.0;
}

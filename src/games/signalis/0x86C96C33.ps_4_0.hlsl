Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[6];
}




void main(
  float4 v0 : SV_POSITION0,
  float4 v1 : COLOR0,
  float4 v2 : TEXCOORD0,
  bool in_v3_x : SV_IsFrontFace0,
  out float4 o0 : SV_Target0)
{
  float4 v3 = 0;
  v3.x = asfloat(in_v3_x ? ~0u : 0u);
  float4 r0,r1;

  r0.xy = v2.xy / v2.ww;
  r0.xy = r0.xy * float2(2.0,2.0) + float2(-1.0,-1.0);
  r0.z = cb0[5].x * cb0[3].y;
  r0.z = -0.00999999978 * r0.z;
  r0.xy = r0.xy * cb0[3].xx + r0.zz;
  r0.xy = r0.xy * cb0[2].xy + cb0[2].zw;
  r0.xyzw = t0.Sample(s0_s, r0.xy).xyzw;
  r0.xyz = -cb0[4].xxx + r0.xyz;
  r1.xy = cb0[4].wy + -cb0[4].zx;
  r0.xyz = r1.xxx * r0.xyz;
  r0.xyz = r0.xyz / r1.yyy;
  r0.xyz = cb0[4].zzz + r0.xyz;
  r0.xyz = v1.xyz * r0.xyz;
  o0.xyz = saturate(v1.www * r0.xyz);
  o0.w = 1.0;
}

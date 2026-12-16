#define cmp

Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[4];
}




void main(
  float4 v0 : SV_POSITION0,
  float4 v1 : COLOR0,
  float2 v2 : TEXCOORD0,
  float4 v3 : TEXCOORD1,
  float4 v4 : TEXCOORD2,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1;

  r0.xyzw = t0.Sample(s0_s, v2.xy).xyzw;
  r0.w = saturate(r0.w);
  r0.xyzw = cb0[3].xyzw + r0.xyzw;
  r1.x = v1.w * r0.w + -0.00100000005;
  r0.xyzw = v1.xyzw * r0.xyzw;
  r1.x = asfloat(cmp(r1.x < 0.0) ? ~0u : 0u);
  if (asuint(r1.x) != 0) discard;
  o0.xyz = r0.xyz * r0.www;
  o0.w = r0.w;
}

Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[4];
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
  float4 r0,r1;

  r0.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  r0.xyzw = ((asuint(r0.xyzw) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r0.xyzw;
  r1.xyzw = t0.Sample(s0_s, v1.zw).xyzw;
  r1.xyzw = ((asuint(r1.xyzw) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r1.xyzw;
  r0.xyzw = r1.xyzw + r0.xyzw;
  r1.xyzw = t0.Sample(s0_s, v2.xy).xyzw;
  r1.xyzw = ((asuint(r1.xyzw) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r1.xyzw;
  r0.xyzw = r1.xyzw + r0.xyzw;
  r1.xyzw = t0.Sample(s0_s, v2.zw).xyzw;
  r1.xyzw = ((asuint(r1.xyzw) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r1.xyzw;
  r0.xyzw = r1.xyzw + r0.xyzw;
  r0.xyzw = r0.xyzw * float4(0.25,0.25,0.25,0.25) + -cb0[3].zzzz;
  r0.xyzw = max(float4(0.0,0.0,0.0,0.0), r0.xyzw);
  o0.xyzw = cb0[3].wwww * r0.xyzw;
}

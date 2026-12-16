Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[3];
}




void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3;

  r0.xyzw = cb0[2].xyxy * float4(0.5,0.5,0.5,-0.5) + v1.xyxy;
  r1.xyzw = t0.Sample(s0_s, r0.xy).xyzw;
  r1.xyzw = ((asuint(r1.xyzw) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r1.xyzw;
  r0.xyzw = t0.Sample(s0_s, r0.zw).xyzw;
  r0.xyzw = ((asuint(r0.xyzw) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r0.xyzw;
  r2.xyzw = -cb0[2].xyxy * float4(0.5,0.5,0.5,-0.5) + v1.xyxy;
  r3.xyzw = t0.Sample(s0_s, r2.xy).xyzw;
  r3.xyzw = ((asuint(r3.xyzw) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r3.xyzw;
  r2.xyzw = t0.Sample(s0_s, r2.zw).xyzw;
  r2.xyzw = ((asuint(r2.xyzw) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r2.xyzw;
  r1.xyzw = r3.xyzw + r1.xyzw;
  r0.xyzw = r1.xyzw + r0.xyzw;
  r0.xyzw = r0.xyzw + r2.xyzw;
  o0.xyzw = float4(0.25,0.25,0.25,0.25) * r0.xyzw;
}

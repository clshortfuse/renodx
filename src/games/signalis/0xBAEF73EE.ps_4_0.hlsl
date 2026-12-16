Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[3];
}




void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  float4 v2 : TEXCOORD1,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1;

  r0.xy = v2.xy / v2.ww;
  r0.xy = float2(1.0,1.0) + r0.xy;
  r0.x = 0.5 * r0.x;
  r0.z = -r0.y * 0.5 + 1.0;
  r0.xyzw = t1.Sample(s1_s, r0.xz).xyzw;
  r1.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  r0.xyz = ((asuint(r0.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r0.xyz;
  r1.xyz = ((asuint(r1.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : r1.xyz;
  o0.xyz = r1.xyz * cb0[2].xyz + r0.xyz;
  r0.x = cb0[2].w * r1.w;
  o0.w = saturate(r0.x);
}

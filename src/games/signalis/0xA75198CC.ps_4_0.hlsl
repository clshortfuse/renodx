// ---- Created with 3Dmigoto v1.3.16 on Wed Oct 28 02:22:05 2026
Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[8];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  float3 v2 : TEXCOORD1,
  float3 v3 : TEXCOORD2,
  float4 v4 : TEXCOORD3,
  float3 v5 : TEXCOORD4,
  float4 v6 : TEXCOORD6,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3,r4;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xy = cb0[7].xx * v1.xy;
  r0.xyzw = t1.Sample(s1_s, r0.xy).xyzw;
  r0.x = -r0.x * cb0[7].z + cb0[7].y;
  r0.y = -cb0[5].x + r0.x;
  r0.y = 0.99000001 + r0.y;
  r0.z = cb0[5].x + cb0[5].y;
  r0.x = r0.x + -r0.z;
  r0.x = 0.99000001 + r0.x;
  r0.xy = trunc(r0.xy);
  r1.xyz = float3(1,1,1) + -cb0[6].xyz;
  r2.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  r3.xyzw = v4.xyzw * r2.xyzw;
  r1.xyz = r1.xyz / r3.xyz;
  r1.xyz = float3(1,1,1) + -r1.xyz;
  r1.xyz = r0.xxx * -r1.xyz + r1.xyz;
  r0.x = 1 + -r0.x;
  r4.w = r0.x * r3.w;
  r0.xzw = -r2.xyz * v4.xyz + r1.xyz;
  r4.xyz = r0.yyy * r0.xzw + r3.xyz;
  r0.xyz = v5.xyz * r4.xyz;
  r0.w = 0;
  o0.xyzw = r0.xyzw + r4.xyzw;

  // SpriteColorFX's colour-burn border divides by the sprite colour, so black
  // and transparent texels give -inf, and the still-hidden region multiplies it
  // by 0 into NaN. UNORM targets turned NaN into 0 and clamped before blending;
  // float targets kept it and blacked out the face under the dissolve.
  o0.xyzw = saturate(o0.xyzw);
  return;
}
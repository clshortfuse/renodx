// ---- Created with 3Dmigoto v1.3.16 on Tue Nov 10 02:35:28 2026
Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s2_s : register(s2);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[7];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_Position0,
  float4 v1 : TEXCOORD0,
  float2 v2 : TEXCOORD1,
  float2 w2 : TEXCOORD2,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xyzw = t0.Sample(s1_s, v2.xy).xyzw;
  r0.x = r0.x * r0.w;
  r0.xy = r0.xy * float2(2,2) + float2(-1,-1);
  r0.xy = cb0[5].xx * r0.xy;
  r0.xy = cb0[6].xy * r0.xy;
  r0.xy = r0.xy * v1.zz + v1.xy;
  r0.xy = r0.xy / v1.ww;
  r0.xyzw = t1.Sample(s2_s, r0.xy).xyzw;
  // MED_IncineratorGlass (BlendModes/Extra/GlassDistortion, BmMultiply) multiplies
  // this GrabPass sample by its soot texture and blends it SrcAlpha/OneMinusSrcAlpha
  // over the same scene. UNORM clipped the grab and the scene at 1, so the soot
  // darkened a clipped fire. Float keeps the fire several times brighter: the
  // translucent soot stops darkening it and the window clips to flat yellow with
  // black specks. Clip the grab as UNORM did.
  r0.xyz = saturate(r0.xyz);
  r1.xyzw = t2.Sample(s0_s, w2.xy).xyzw;
  r2.xyzw = cb0[3].xyzw * r1.xyzw;
  r0.w = -cb0[3].w * r1.w + 1;
  r0.xyz = r2.xyz * r0.xyz;
  // Blend against the clipped scene in the shader. The unnamed GrabPass copies the
  // target just before this draw, so the grab texture at this pixel is the
  // destination. With alpha 1, the fixed SrcAlpha/OneMinusSrcAlpha blend writes
  // this color unchanged.
  r1.xyzw = t1.Load(int3(int2(v0.xy), 0)).xyzw;
  r1.xyz = saturate(r1.xyz);
  r1.xyz = r1.xyz * r0.www;
  o0.xyz = r0.xyz * r2.www + r1.xyz;
  o0.w = 1;
  return;
}

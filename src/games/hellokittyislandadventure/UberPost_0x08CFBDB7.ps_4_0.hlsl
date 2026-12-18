// CUSTOM: RenoDX shader injection, LUT, and tone-map helpers.
#include "./tonemap.hlsli"

// ---- Created with 3Dmigoto v1.3.16 on Thu Jun  4 20:01:32 2026
Texture2D<float4> t3 : register(t3);

Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0) {
  float4 cb0[134];
}

// 3Dmigoto declarations
#define cmp -

void main(
    float4 v0: SV_POSITION0,
    float2 v1: TEXCOORD0,
    out float4 o0: SV_Target0) {
  float4 r0, r1, r2, r3, r4;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xyzw = t0.SampleBias(s0_s, v1.xy, cb0[19].x).xyzw;
  r1.xyzw = t1.SampleBias(s0_s, v1.xy, cb0[19].x).xyzw;
  r2.x = cmp(0 < cb0[131].x);
  if (r2.x != 0) {
    r2.xyz = r1.xyz * r1.www;
    r1.xyz = float3(8, 8, 8) * r2.xyz;
  }
  r1.xyz = cb0[130].xxx * r1.xyz;
  r0.xyz = r1.xyz * cb0[130].yzw + r0.xyz;
  r1.x = cmp(0 < cb0[133].z);
  if (r1.x != 0) {
    r1.xy = -cb0[133].xy + v1.xy;
    r1.yz = cb0[133].zz * abs(r1.xy);
    r1.x = cb0[132].w * r1.y;
    r1.x = dot(r1.xz, r1.xz);
    r1.x = 1 + -r1.x;
    r1.x = max(0, r1.x);
    r1.x = log2(r1.x);
    r1.x = cb0[133].w * r1.x;
    r1.x = exp2(r1.x);
    r1.yzw = float3(1, 1, 1) + -cb0[132].xyz;
    r1.xyz = r1.xxx * r1.yzw + cb0[132].xyz;
    r0.xyz = r1.xyz * r0.xyz;
  }

  // CUSTOM: preserve post-exposure/fade-scaled linear scene color after bloom/vignette and before clipping and LUTs.
  float3 custom_untonemapped = max(0.f, cb0[128].www * r0.xyz);

  // CUSTOM: do not run the vanilla SDR clip/LUT path when the custom HDR path will replace it.
  if (RENODX_TONE_MAP_TYPE != RENODX_TONE_MAP_TYPE_PSYCHOV35) {
    r0.xyz = saturate(cb0[128].www * r0.xyz);
    r1.x = cmp(0 < cb0[129].w);
    if (r1.x != 0) {
      r1.xyz = cmp(float3(0.00313080009, 0.00313080009, 0.00313080009) >= r0.xyz);
      r2.xyz = float3(12.9232101, 12.9232101, 12.9232101) * r0.xyz;
      r3.xyz = log2(r0.xyz);
      r3.xyz = float3(0.416666657, 0.416666657, 0.416666657) * r3.xyz;
      r3.xyz = exp2(r3.xyz);
      r3.xyz = r3.xyz * float3(1.05499995, 1.05499995, 1.05499995) + float3(-0.0549999997, -0.0549999997, -0.0549999997);
      r1.xyz = r1.xyz ? r2.xyz : r3.xyz;
      r2.xyz = cb0[129].zzz * r1.zxy;
      r1.w = floor(r2.x);
      r2.xw = float2(0.5, 0.5) * cb0[129].xy;
      r2.yz = r2.yz * cb0[129].xy + r2.xw;
      r2.x = r1.w * cb0[129].y + r2.y;
      r3.xyzw = t3.SampleLevel(s0_s, r2.xz, 0).xyzw;
      r4.x = cb0[129].y;
      r4.y = 0;
      r2.xy = r4.xy + r2.xz;
      r2.xyzw = t3.SampleLevel(s0_s, r2.xy, 0).xyzw;
      r1.w = r1.z * cb0[129].z + -r1.w;
      r2.xyz = r2.xyz + -r3.xyz;
      r2.xyz = r1.www * r2.xyz + r3.xyz;
      r2.xyz = r2.xyz + -r1.xyz;
      r1.xyz = cb0[129].www * r2.xyz + r1.xyz;
      r2.xyz = float3(0.0773993805, 0.0773993805, 0.0773993805) * r1.xyz;
      r3.xyz = float3(0.0549999997, 0.0549999997, 0.0549999997) + r1.xyz;
      r3.xyz = float3(0.947867334, 0.947867334, 0.947867334) * r3.xyz;
      r3.xyz = log2(abs(r3.xyz));
      r3.xyz = float3(2.4000001, 2.4000001, 2.4000001) * r3.xyz;
      r3.xyz = exp2(r3.xyz);
      r1.xyz = cmp(float3(0.0404499993, 0.0404499993, 0.0404499993) >= r1.xyz);
      r0.xyz = r1.xyz ? r2.xyz : r3.xyz;
    }
    r1.x = cb0[128].z * r0.z;
    r1.x = floor(r1.x);
    r0.xy = cb0[128].zz * r0.xy;
    r1.yz = float2(0.5, 0.5) * cb0[128].xy;
    r2.yz = r0.xy * cb0[128].xy + r1.yz;
    r2.x = r1.x * cb0[128].y + r2.y;
    r3.xyzw = t2.SampleLevel(s0_s, r2.xz, 0).xyzw;
    r0.x = cb0[128].y;
    r0.y = 0;
    r0.xy = r2.xz + r0.xy;
    r2.xyzw = t2.SampleLevel(s0_s, r0.xy, 0).xyzw;
    r0.x = r0.z * cb0[128].z + -r1.x;
    r1.xyz = r2.xyz + -r3.xyz;
    o0.xyz = r0.xxx * r1.xyz + r3.xyz;
  } else {
    // CUSTOM: replace vanilla clip/LUT SDR output only when a RenoDX tone mapper is selected.
    o0.xyz = HelloKittyToneMap(custom_untonemapped, t3, t2, s0_s, cb0[129], cb0[128]);
  }
  if (RENODX_PEAK_WHITE_NITS > 0.f) o0.rgb = renodx::draw::RenderIntermediatePass(o0.rgb);
  o0.w = r0.w;
  return;
}

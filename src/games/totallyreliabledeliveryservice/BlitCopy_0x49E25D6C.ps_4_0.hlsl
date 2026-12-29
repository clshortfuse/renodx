// ---- Created with 3Dmigoto v1.3.16 on Fri Nov 27 08:25:36 2026
#include "./shared.h"  // CUSTOM:
#include "../../shaders/tonemap/psychov/test35.hlsl"  // CUSTOM:

Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[4];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  out float4 o0 : SV_Target0)
{
  float4 r0;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xyzw = t0.Sample(s0_s, v1.xy).xyzw;
  o0.xyzw = cb0[3].xyzw * r0.xyzw;

  // CUSTOM: Restore the original UNORM clamp for Vanilla, before UI blending.
  if (RENODX_PEAK_WHITE_NITS > 0.f) {
    if (RENODX_TONE_MAP_TYPE == 0.f) {
      if (shader_injection.preset_off == 0.f) {
        o0.rgb = renodx::draw::ToneMapPass(o0.rgb);
      }
      o0.rgb = saturate(o0.rgb);
    } else if (RENODX_TONE_MAP_TYPE == 4.f) {
      o0.rgb = renodx::tonemap::psychov::psychotm_test35(
          o0.rgb, max(1.f, RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS),
          RENODX_TONE_MAP_EXPOSURE, RENODX_TONE_MAP_HIGHLIGHTS,
          RENODX_TONE_MAP_SHADOWS, RENODX_TONE_MAP_CONTRAST, RENODX_TONE_MAP_SATURATION,
          1.f, 100.f, 1.f, 1.f, 0,  // Test 35 reserved arguments.
          shader_injection.psychov_cone_response, 0.18f, 0.18f, shader_injection.psychov_gamut_compression,
          RENODX_SWAP_CHAIN_OUTPUT_PRESET == renodx::draw::SWAP_CHAIN_OUTPUT_PRESET_SDR ? 0 : 1,
          1.f, shader_injection.psychov_compression,
          renodx::tonemap::psychov::PSYCHO35_SOURCE_BOUNDARY_NONE);
    } else {
      o0.rgb = renodx::draw::ToneMapPass(o0.rgb);
    }
    o0.rgb *= RENODX_DIFFUSE_WHITE_NITS / RENODX_GRAPHICS_WHITE_NITS;
    o0.a = saturate(o0.a);
  }
  return;
}
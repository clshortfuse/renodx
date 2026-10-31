#include "./shared.h"

// Vanilla copies encoded RGB into a non-sRGB backbuffer. The float resource
// upgrades must preserve over-range through the CRT chain before this draw;
// this pass cannot recover values already clipped in earlier UNORM targets.

SamplerState BlitSampler_s : register(s0);
Texture2D<float4> BlitTexture : register(t0);

void main(
    float2 v0 : TEXCOORD0,
    float4 v1 : SV_POSITION0,
    out float4 o0 : SV_Target0) {
  float4 color = BlitTexture.Sample(BlitSampler_s, v0.xy);

  if (RENODX_TONE_MAP_TYPE == 0.f) {
    // Emulate the final UNORM write for the vanilla/reset mode only.
    color.rgb = saturate(color.rgb);
  }

  color.rgb = renodx::color::srgb::DecodeSafe(color.rgb);

  color.rgb = renodx::draw::ToneMapPass(color.rgb);
  color.rgb = renodx::draw::RenderIntermediatePass(color.rgb);

  o0 = color;
}

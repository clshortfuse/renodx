#include "./shared.h"

SamplerState BlitSampler_s : register(s0);
Texture2D<float4> BlitTexture : register(t0);

void main(
    float2 v0: TEXCOORD0,
    float4 v1: SV_POSITION0,
    out float4 o0: SV_Target0) {
  o0 = BlitTexture.Sample(BlitSampler_s, v0.xy);
  // CUSTOM: Without the FG proxy, the visible D3D11 back buffer owns encoding.
  if (shader_injection.output_proxy == 0.f && RENODX_PEAK_WHITE_NITS > 0.f) {
    o0.rgb = renodx::draw::SwapChainPass(o0.rgb, v0.xy);
  }
}

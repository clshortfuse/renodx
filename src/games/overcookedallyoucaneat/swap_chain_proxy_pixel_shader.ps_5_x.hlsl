#include "./shared.h"

Texture2D<float4> source : register(t0);
SamplerState source_sampler : register(s0);

float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0) : SV_Target0 {
  return renodx::draw::SwapChainPass(source.Sample(source_sampler, uv), position.xy);
}

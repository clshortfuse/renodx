#include "./final_output.hlsli"

float gXfGammaFactor : register(c0);
sampler2D XfBaseMipSampler : register(s0);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float4 sample_color = tex2D(XfBaseMipSampler, texcoord);
  return RenderFinalSwapchainOutput(sample_color, texcoord, gXfGammaFactor, true);
}

#include "./final_output.hlsli"

sampler2D XfBaseSampler : register(s0);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float4 sample_color = tex2D(XfBaseSampler, texcoord);
  return RenderFinalSwapchainOutput(sample_color, texcoord, 1.f, false);
}

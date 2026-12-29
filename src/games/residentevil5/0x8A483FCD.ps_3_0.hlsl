#include "./final_output.hlsli"

float4 gXfScreen : register(c0);
float gXfGammaFactor : register(c1);
sampler2D XfBaseSampler : register(s0);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float4 s00 = tex2D(XfBaseSampler, texcoord);
  float4 s10 = tex2D(XfBaseSampler, texcoord + float2(gXfScreen.z, 0.f));
  float4 s01 = tex2D(XfBaseSampler, texcoord + float2(0.f, gXfScreen.w));
  float4 s11 = tex2D(XfBaseSampler, texcoord + gXfScreen.zw);
  float2 f = frac(texcoord * gXfScreen.xy);
  float4 sample_color = lerp(lerp(s00, s10, f.x), lerp(s01, s11, f.x), f.y);
  return RenderFinalSwapchainOutput(sample_color, texcoord, gXfGammaFactor, true);
}

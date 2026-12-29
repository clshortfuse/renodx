#include "./color_grade.hlsli"

float4 gXfLHDREncodeFactor : register(c48);
float4 gXfLHDRDecodeFactor : register(c49);
float gXfBrightPassThreshold : register(c50);
sampler2D PointSampler0 : register(s0);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float3 color = max(tex2D(PointSampler0, texcoord).rgb, 0.f);
  color *= gXfLHDRDecodeFactor.x * gXfLHDREncodeFactor.y;
  float maximum = max(color.r, max(color.g, color.b));
  float excess = max(maximum - gXfBrightPassThreshold, 0.f);
  // Preserve native threshold and RGB ratios while retaining HDR energy.
  float intensity = UseSceneHDR() ? excess : min(excess, 1.f);
  return float4(color * (intensity / max(maximum, 1.e-20f)), 1.f);
}

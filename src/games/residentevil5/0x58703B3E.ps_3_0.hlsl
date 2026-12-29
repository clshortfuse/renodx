#include "./color_grade.hlsli"

float4 gXfLHDREncodeFactor : register(c0);
float4 gXfLHDRDecodeFactor : register(c1);
sampler2D XfBaseSampler : register(s0);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float3 sampled = tex2D(XfBaseSampler, texcoord).rgb;
  float3 color = all(abs(sampled) <= 65504.f) ? max(sampled, 0.f) : 0.f;
  color *= gXfLHDRDecodeFactor.x * gXfLHDREncodeFactor.y;
  color *= GameHDRExposureRatio(gXfLHDREncodeFactor.y);
  if (!UseSceneHDR()) {
    // Original Reinhard SDR curve: x / (x + 1)
    color = saturate(color / (color + 1.f));
  }
  return float4(color, 1.f);
}

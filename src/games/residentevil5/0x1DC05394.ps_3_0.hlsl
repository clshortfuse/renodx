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
    // Original power-exponential SDR curve: pow(1 - exp(-2 * x), 1.5)
    color = saturate(pow(max(1.f - exp(-2.f * color), 0.f), 1.5f));
  }
  return float4(color, 1.f);
}

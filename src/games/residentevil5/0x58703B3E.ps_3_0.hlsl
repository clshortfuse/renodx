#include "./color_grade.hlsli"

float4 gXfLHDREncodeFactor : register(c0);
float4 gXfLHDRDecodeFactor : register(c1);
sampler2D XfBaseSampler : register(s0);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float3 color = max(tex2D(XfBaseSampler, texcoord).rgb, 0.f);
  color *= gXfLHDRDecodeFactor.x * gXfLHDREncodeFactor.y;
  if (!UseSceneHDR()) {
    // Original Reinhard SDR curve: x / (x + 1)
    color = saturate(color / (color + 1.f));
  }
  return float4(color, 1.f);
}

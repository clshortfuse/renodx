#include "./color_grade.hlsli"

float4 gXfLHDREncodeFactor : register(c48);
float4 gXfLHDRDecodeFactor : register(c49);
float gXfBrightPassThreshold : register(c50);
sampler2D PointSampler0 : register(s0);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float3 sampled = tex2D(PointSampler0, texcoord).rgb;
  if (!all(abs(sampled) <= 65504.f)) return float4(0.f, 0.f, 0.f, 1.f);
  float3 color = max(sampled, 0.f);
  color *= gXfLHDRDecodeFactor.x * gXfLHDREncodeFactor.y;
  color *= GameHDRExposureRatio(gXfLHDREncodeFactor.y);
  float maximum = max(color.r, max(color.g, color.b));
  float excess = max(maximum - gXfBrightPassThreshold, 0.f);
  // Preserve native threshold and unit slope up to vanilla's 1.0 cap, then
  // roll off extreme subpixel HDR spikes smoothly before the blur pyramid.
  float intensity = min(excess, 1.f);
  if (UseSceneHDR()) {
    const float knee = 1.f;
    const float headroom = 1.5f;
    float over = max(excess - knee, 0.f);
    intensity = min(excess, knee) + headroom * log(1.f + over / headroom);
  }
  return float4(color * (intensity / max(maximum, 1.e-20f)), 1.f);
}

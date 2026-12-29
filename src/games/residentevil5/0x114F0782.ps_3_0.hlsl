#include "./color_grade.hlsli"

float4 gXfScaleColor : register(c48);
sampler2D LinearSampler0 : register(s0);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float3 bloom = max(tex2D(LinearSampler0, texcoord).rgb, 0.f) * gXfScaleColor.rgb;
  if (UseSceneHDR()) {
    // Softly compress extreme uncapped HDR bloom halos with a common RGB scale
    // so faint glow keeps its authored strength and emitters keep their tint.
    float maximum = max(bloom.r, max(bloom.g, bloom.b));
    const float knee = 0.25f;
    const float headroom = 0.65f;
    float excess = max(maximum - knee, 0.f);
    float compressed = min(maximum, knee) + headroom * log(1.f + excess / headroom);
    bloom *= compressed / max(maximum, 1.e-6f);
  }
  return float4(bloom, 1.f);
}

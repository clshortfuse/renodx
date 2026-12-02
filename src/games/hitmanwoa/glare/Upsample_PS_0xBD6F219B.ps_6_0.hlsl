#include "./bloom.hlsli"

struct S_cbGlareUpsample {
  float2 vPixelSize;
  float fAlpha;
  float fColorScale;
  float fSize;
};

Texture2D<float4> mapInputBuffer : register(t0);

cbuffer _cbGlareUpsample : register(b5) {
  S_cbGlareUpsample cbGlareUpsample : packoffset(c0);
};

SamplerState samplerLinearClampNode : register(s4);

// A 3x3 tent filter, scaled by fColorScale and clamped below the format's range. The blend adds it to the larger level
// below as color + destination * (1 - fAlpha).
float4 main(
    noperspective float4 SV_Position: SV_Position,
    linear float4 COLOR: COLOR,
    linear float2 TEXCOORD: TEXCOORD) : SV_Target {
  float2 offset = cbGlareUpsample.fSize * cbGlareUpsample.vPixelSize;
  float2 low = TEXCOORD - offset;
  float2 high = TEXCOORD + offset;
  float3 top_left = mapInputBuffer.SampleLevel(samplerLinearClampNode, low, 0.f).rgb;
  float3 top = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(TEXCOORD.x, low.y), 0.f).rgb;
  float3 top_right = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(high.x, low.y), 0.f).rgb;
  float3 left = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(low.x, TEXCOORD.y), 0.f).rgb;
  float3 middle = mapInputBuffer.SampleLevel(samplerLinearClampNode, TEXCOORD, 0.f).rgb;
  float3 right = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(high.x, TEXCOORD.y), 0.f).rgb;
  float3 bottom_left = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(low.x, high.y), 0.f).rgb;
  float3 bottom = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(TEXCOORD.x, high.y), 0.f).rgb;
  float3 bottom_right = mapInputBuffer.SampleLevel(samplerLinearClampNode, high, 0.f).rgb;

  float3 tent = ((top_left + top_right + bottom_left + bottom_right) + (2.f * (top + left + right + bottom)) + (4.f * middle)) / 16.f;

  float color_scale = cbGlareUpsample.fColorScale;
  float alpha = cbGlareUpsample.fAlpha;
  [branch]
  if (FX_BLOOM_TYPE != 0.f) {
    // The level weights are geometric: each wider level gets ratio times the one before, and they add up to 1. The middle passes
    // (fAlpha 0) scale by the ratio; the last keeps the finest level at 1 - fAlpha and the rest at fColorScale. Enhanced raises
    // the ratio to BLOOM_FALLOFF_POWER and renormalizes, so the total glow stays the same.
    if (alpha == 0.f) {
      color_scale = pow(color_scale, BLOOM_FALLOFF_POWER);
    } else {
      float finest = 1.f - alpha;
      float ratio = color_scale / finest;
      if (abs(ratio - 1.f) > 1e-3f) {
        float level_count = log2(1.f + ((ratio - 1.f) / finest)) / log2(ratio);
        float new_ratio = pow(ratio, BLOOM_FALLOFF_POWER);
        float new_finest = (new_ratio - 1.f) / (pow(new_ratio, level_count) - 1.f);
        alpha = 1.f - new_finest;
        color_scale = new_finest * new_ratio;
      }
    }
  }
  return float4(min(tent * color_scale, 7936.f), alpha);
}

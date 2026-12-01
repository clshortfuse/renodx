#include "../common.hlsli"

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
  return float4(min(tent * cbGlareUpsample.fColorScale, 7936.f), cbGlareUpsample.fAlpha);
}

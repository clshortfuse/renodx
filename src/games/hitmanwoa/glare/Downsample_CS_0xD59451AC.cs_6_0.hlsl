#include "../common.hlsli"

struct S_cbGlareDownsample {
  float4 vHighResPixelToUV;
  float fSize;
};

Texture2D<float4> mapInputBuffer : register(t0);

RWTexture2D<float3> uavOutput : register(u0);

cbuffer _cbGlareDownsample : register(b5) {
  S_cbGlareDownsample cbGlareDownsample : packoffset(c0);
};

SamplerState samplerLinearClampNode : register(s4);

[numthreads(8, 8, 1)]
void main(uint3 SV_DispatchThreadID: SV_DispatchThreadID) {
  float2 center = float2(int2((SV_DispatchThreadID.xy * 2u) + 1u));
  float2 uv = center * cbGlareDownsample.vHighResPixelToUV.xy;
  float2 step = cbGlareDownsample.fSize * cbGlareDownsample.vHighResPixelToUV.xy;
  float2 low = uv - (2.f * step);
  float2 high = uv + (2.f * step);
  float3 top_left = mapInputBuffer.SampleLevel(samplerLinearClampNode, low, 0.f).rgb;
  float3 top = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(uv.x, low.y), 0.f).rgb;
  float3 top_right = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(high.x, low.y), 0.f).rgb;
  float3 left = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(low.x, uv.y), 0.f).rgb;
  float3 middle = mapInputBuffer.SampleLevel(samplerLinearClampNode, uv, 0.f).rgb;
  float3 right = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(high.x, uv.y), 0.f).rgb;
  float3 bottom_left = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(low.x, high.y), 0.f).rgb;
  float3 bottom = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(uv.x, high.y), 0.f).rgb;
  float3 bottom_right = mapInputBuffer.SampleLevel(samplerLinearClampNode, high, 0.f).rgb;

  float2 inner_low = (center - cbGlareDownsample.fSize) * cbGlareDownsample.vHighResPixelToUV.xy;
  float2 inner_high = (center + cbGlareDownsample.fSize) * cbGlareDownsample.vHighResPixelToUV.xy;
  float3 inner_top_left = mapInputBuffer.SampleLevel(samplerLinearClampNode, inner_low, 0.f).rgb;
  float3 inner_top_right = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(inner_high.x, inner_low.y), 0.f).rgb;
  float3 inner_bottom_left = mapInputBuffer.SampleLevel(samplerLinearClampNode, float2(inner_low.x, inner_high.y), 0.f).rgb;
  float3 inner_bottom_right = mapInputBuffer.SampleLevel(samplerLinearClampNode, inner_high, 0.f).rgb;

  // 13 taps: 1/8 for the center and the four inner taps, 1/16 for the four edge taps, 1/32 for the four corners.
  float3 inner = middle + inner_top_left + inner_top_right + inner_bottom_left + inner_bottom_right;
  float3 edges = top + left + right + bottom;
  float3 corners = top_left + top_right + bottom_left + bottom_right;
  uavOutput[SV_DispatchThreadID.xy] = ((inner / 2.f) + (edges / 4.f) + (corners / 8.f)) / 4.f;
}

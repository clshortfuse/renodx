#include "./bloom.hlsli"

struct S_cbGlareStar {
  float4 avSampleWeights[16];
  float4 avSampleOffsets[16];
  float2 vPixelSize;
  float fStarScale;
};

Texture2D<float4> mapTLB0 : register(t0);
Texture2D<float4> mapTLB1 : register(t1);

RWTexture2D<float3> uavOutput : register(u0);

cbuffer _cbGlareStar : register(b5) {
  S_cbGlareStar cbGlareStar : packoffset(c0);
};

SamplerState samplerLinearBorderBlackNode : register(s6);

// The last pass of a star streak, added to the streaks so far at fStarScale. Enhanced takes fStarScale of the glare so far and spreads
// it along the ray, so each ray keeps the light it moves; only a tint the level authors adds light.
[numthreads(8, 8, 1)]
void main(uint3 SV_DispatchThreadID: SV_DispatchThreadID) {
  float2 uv = (float2(int2(SV_DispatchThreadID.xy)) + 0.5f) * cbGlareStar.vPixelSize;
  float3 star = 0.f;
  [unroll]
  for (int i = 0; i < 8; ++i) {
    star += mapTLB0.SampleLevel(samplerLinearBorderBlackNode, cbGlareStar.avSampleOffsets[i].xy + uv, 0.f).rgb
            * cbGlareStar.avSampleWeights[i].rgb;
  }
  float3 streaks = mapTLB1.SampleLevel(samplerLinearBorderBlackNode, cbGlareStar.avSampleOffsets[0].xy + uv, 0.f).rgb;
  [branch]
  if (FX_BLOOM_TYPE != 0.f) {
    uavOutput[SV_DispatchThreadID.xy] = lerp(streaks, star / MinStarWeightSum(cbGlareStar.avSampleWeights), cbGlareStar.fStarScale);
    return;
  }
  uavOutput[SV_DispatchThreadID.xy] = streaks + (star * cbGlareStar.fStarScale);
}

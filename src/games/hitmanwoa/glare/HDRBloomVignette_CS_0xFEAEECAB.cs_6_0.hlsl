#include "../common.hlsli"

struct S_cbGlareBloom {
  float4 vLensFlareColorA;
  float4 vLensFlareColorB;
  float4 vLensFlareColorC;
  float4 vLensFlareColorD;
  float4 vLensFlareThresholds;
  float2 vPixelSize;
  float fLensFlareAttenuation;
  float fBloomScale;
};

Texture2D<float4> mapTLB0 : register(t0);

RWTexture2D<float3> uavOutput : register(u0);

cbuffer _cbGlareBloom : register(b5) {
  S_cbGlareBloom cbGlareBloom : packoffset(c0);
};

SamplerState samplerLinearBorderBlackNode : register(s6);

// The bloom faded with distance from the center, the source of the lens-flare ghosts.
[numthreads(8, 8, 1)]
void main(uint3 SV_DispatchThreadID: SV_DispatchThreadID) {
  float2 uv = (float2(int2(SV_DispatchThreadID.xy)) + 0.5f) * cbGlareBloom.vPixelSize;
  float4 bloom = mapTLB0.SampleLevel(samplerLinearBorderBlackNode, uv, 0.f);
  float2 position = mad(uv, 2.f, -1.f);
  float vignette = cbGlareBloom.fLensFlareAttenuation - length(position);
  uavOutput[SV_DispatchThreadID.xy] = vignette * bloom.rgb;
}

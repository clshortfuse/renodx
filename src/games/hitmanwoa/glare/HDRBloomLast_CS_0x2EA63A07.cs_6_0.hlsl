#include "./bloom.hlsli"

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
Texture2D<float4> mapTLB2 : register(t2);

RWTexture2D<float3> uavOutput : register(u0);

cbuffer _cbGlareBloom : register(b5) {
  S_cbGlareBloom cbGlareBloom : packoffset(c0);
};

SamplerState samplerLinearBorderBlackNode : register(s6);

// The bloom scaled by fBloomScale, plus each lens-flare ghost above its threshold. Enhanced keeps the bloom and defocuses the ghosts
// (bloom.hlsli).
[numthreads(8, 8, 1)]
void main(uint3 SV_DispatchThreadID: SV_DispatchThreadID) {
  float2 uv = (float2(int2(SV_DispatchThreadID.xy)) + 0.5f) * cbGlareBloom.vPixelSize;
  float4 bloom = mapTLB0.SampleLevel(samplerLinearBorderBlackNode, uv, 0.f);
  float3 ghost_colors[4] = { cbGlareBloom.vLensFlareColorA.rgb, cbGlareBloom.vLensFlareColorB.rgb, cbGlareBloom.vLensFlareColorC.rgb,
                             cbGlareBloom.vLensFlareColorD.rgb };
  [branch]
  if (FX_BLOOM_TYPE != 0.f) {
    uavOutput[SV_DispatchThreadID.xy] = ComposeEnhancedGlare(mapTLB2, samplerLinearBorderBlackNode, uv, bloom.rgb, ghost_colors,
                                                             cbGlareBloom.vLensFlareThresholds, cbGlareBloom.fLensFlareAttenuation);
    return;
  }
  float3 glare = cbGlareBloom.fBloomScale * bloom.rgb;
  // Four lens-flare ghosts: the vignetted bloom mirrored through the center at four scales.
  [unroll]
  for (int i = 0; i < 4; ++i) {
    float3 ghost_sample = mapTLB2.SampleLevel(samplerLinearBorderBlackNode, 0.5f - ((uv - 0.5f) * GAME_GHOST_SCALES[i]), 0.f).rgb;
    glare += ghost_colors[i] * saturate(ghost_sample - cbGlareBloom.vLensFlareThresholds[i]);
  }
  uavOutput[SV_DispatchThreadID.xy] = glare;
}

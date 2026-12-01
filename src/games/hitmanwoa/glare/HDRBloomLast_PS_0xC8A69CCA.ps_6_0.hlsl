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

cbuffer _cbGlareBloom : register(b5) {
  S_cbGlareBloom cbGlareBloom : packoffset(c0);
};

SamplerState samplerLinearBorderBlackNode : register(s6);

// The bloom scaled by fBloomScale, plus each lens-flare ghost above its threshold. Enhanced keeps the bloom and defocuses the ghosts
// (bloom.hlsli).
void main(
    noperspective float4 SV_Position: SV_Position,
    linear float4 COLOR: COLOR,
    linear float2 TEXCOORD: TEXCOORD,
    out float4 SV_Target: SV_Target) {
  SV_Target = 0.f;
  float2 uv = TEXCOORD;
  float4 bloom = mapTLB0.SampleLevel(samplerLinearBorderBlackNode, uv, 0.f);
  float3 ghost_colors[4] = { cbGlareBloom.vLensFlareColorA.rgb, cbGlareBloom.vLensFlareColorB.rgb, cbGlareBloom.vLensFlareColorC.rgb,
                             cbGlareBloom.vLensFlareColorD.rgb };
  [branch]
  if (FX_BLOOM_TYPE != 0.f) {
    float3 glare = ComposeEnhancedGlare(mapTLB2, samplerLinearBorderBlackNode, uv, bloom.rgb, ghost_colors, cbGlareBloom.vLensFlareThresholds,
                                        cbGlareBloom.fLensFlareAttenuation);
    SV_Target = float4(glare, bloom.w);
    return;
  }
  float3 glare = cbGlareBloom.fBloomScale * bloom.rgb;
  // Four lens-flare ghosts: the vignetted bloom mirrored through the center at four scales.
  [unroll]
  for (int i = 0; i < 4; ++i) {
    float3 ghost_sample = mapTLB2.SampleLevel(samplerLinearBorderBlackNode, 0.5f - ((uv - 0.5f) * GAME_GHOST_SCALES[i]), 0.f).rgb;
    glare += ghost_colors[i] * saturate(ghost_sample - cbGlareBloom.vLensFlareThresholds[i]);
  }
  SV_Target = float4(glare, cbGlareBloom.fBloomScale * bloom.w);
}

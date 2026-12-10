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

cbuffer _cbGlareBloom : register(b5) {
  S_cbGlareBloom cbGlareBloom : packoffset(c0);
};

SamplerState samplerLinearBorderBlackNode : register(s6);

// The bloom faded with distance from the center, the source of the lens-flare ghosts.
void main(
    noperspective float4 SV_Position: SV_Position,
    linear float4 COLOR: COLOR,
    linear float2 TEXCOORD: TEXCOORD,
    out float4 SV_Target: SV_Target) {
  SV_Target = 0.f;
  float2 uv = TEXCOORD;
  float4 bloom = mapTLB0.SampleLevel(samplerLinearBorderBlackNode, uv, 0.f);
  float2 position = mad(uv, 2.f, -1.f);
  float vignette = cbGlareBloom.fLensFlareAttenuation - length(position);
  SV_Target = float4(vignette * bloom.rgb, vignette);
}

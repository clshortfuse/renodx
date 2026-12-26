#include "./bloom.hlsli"

struct S_cbGlareStar {
  float4 avSampleWeights[16];
  float4 avSampleOffsets[16];
  float2 vPixelSize;
  float fStarScale;
};

Texture2D<float4> mapTLB0 : register(t0);
Texture2D<float4> mapTLB1 : register(t1);

cbuffer _cbGlareStar : register(b5) {
  S_cbGlareStar cbGlareStar : packoffset(c0);
};

SamplerState samplerLinearBorderBlackNode : register(s6);

// The last pass of a star streak, added to the streaks so far at fStarScale. Enhanced takes fStarScale of the glare so far and spreads
// it along the ray, so each ray keeps the light it moves; only a tint the level authors adds light.
float4 main(
    noperspective float4 SV_Position: SV_Position,
    linear float4 TEXCOORD: TEXCOORD,
    linear float4 TEXCOORD_1: TEXCOORD1,
    linear float4 TEXCOORD_2: TEXCOORD2,
    linear float4 TEXCOORD_3: TEXCOORD3) : SV_Target {
  float2 tap_uvs[8] = {
    TEXCOORD.xy,
    TEXCOORD.zw,
    TEXCOORD_1.xy,
    TEXCOORD_1.zw,
    TEXCOORD_2.xy,
    TEXCOORD_2.zw,
    TEXCOORD_3.xy,
    TEXCOORD_3.zw,
  };
  float4 star = 0.f;
  [unroll]
  for (int i = 0; i < 8; ++i) {
    star += mapTLB0.SampleLevel(samplerLinearBorderBlackNode, tap_uvs[i], 0.f) * cbGlareStar.avSampleWeights[i];
  }
  float4 streaks = mapTLB1.SampleLevel(samplerLinearBorderBlackNode, TEXCOORD.xy, 0.f);
  [branch]
  if (FX_BLOOM_TYPE != 0.f) {
    star.rgb /= MinStarWeightSum(cbGlareStar.avSampleWeights);
    return lerp(streaks, star, cbGlareStar.fStarScale);
  }
  return streaks + (star * cbGlareStar.fStarScale);
}

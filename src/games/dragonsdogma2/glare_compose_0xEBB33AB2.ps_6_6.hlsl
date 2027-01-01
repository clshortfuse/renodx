#include "./shared.h"

Texture2D<float4> blurTex0 : register(t0);

Texture2D<float4> blurTex1 : register(t1);

Texture2D<float4> blurTex2 : register(t2);

Texture2D<float4> blurTex3 : register(t3);

Texture2D<float4> streakTex0 : register(t4);

Texture2D<float4> streakTex1 : register(t5);

Texture2D<float4> streakTex2 : register(t6);

Texture2D<float4> streakTex3 : register(t7);

Texture2D<float4> streakTex4 : register(t8);

Texture2D<float4> streakTex5 : register(t9);

Texture2D<float4> streakTex6 : register(t10);

Texture2D<float4> streakTex7 : register(t11);

Texture2D<float4> ghostTex : register(t12);

cbuffer ComposeConstant : register(b0) {
  float4 cbMixCoefficient : packoffset(c000.x);
  float4 cbBlurCoefficient : packoffset(c001.x);
};

SamplerState BilinearClamp : register(s5, space32);

float4 main(
  linear float2 TexCoord : TexCoord,
  nointerpolation float2 Exposure : Exposure,
  noperspective float4 SV_Position : SV_Position
) : SV_Target {
  float4 SV_Target;
  float4 _21 = blurTex0.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  float4 _33 = blurTex1.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  float4 _48 = blurTex2.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  float4 _63 = blurTex3.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  float4 _78 = streakTex0.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  float4 _84 = streakTex1.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  float4 _94 = streakTex2.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  float4 _104 = streakTex3.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  float4 _114 = streakTex4.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  float4 _124 = streakTex5.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  float4 _134 = streakTex6.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  float4 _144 = streakTex7.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  float4 _154 = ghostTex.SampleLevel(BilinearClamp, float2(TexCoord.x, TexCoord.y), 0.0f);
  // CUSTOM: Scale bloom and lens ghost contributions independently (1 = vanilla)
  float custom_bloom_mix = cbMixCoefficient.x * CUSTOM_BLOOM;
  float custom_ghost_mix = cbMixCoefficient.z * CUSTOM_LENS_GHOST;
  SV_Target.x = (((cbMixCoefficient.y * (((((((_84.x + _78.x) + _94.x) + _104.x) + _114.x) + _124.x) + _134.x) + _144.x)) + (custom_bloom_mix * ((((_33.x * cbBlurCoefficient.y) + (cbBlurCoefficient.x * _21.x)) + (_48.x * cbBlurCoefficient.z)) + (_63.x * cbBlurCoefficient.w)))) + (custom_ghost_mix * _154.x));
  SV_Target.y = (((cbMixCoefficient.y * (((((((_84.y + _78.y) + _94.y) + _104.y) + _114.y) + _124.y) + _134.y) + _144.y)) + (custom_bloom_mix * ((((_33.y * cbBlurCoefficient.y) + (cbBlurCoefficient.x * _21.y)) + (_48.y * cbBlurCoefficient.z)) + (_63.y * cbBlurCoefficient.w)))) + (custom_ghost_mix * _154.y));
  SV_Target.z = (((cbMixCoefficient.y * (((((((_84.z + _78.z) + _94.z) + _104.z) + _114.z) + _124.z) + _134.z) + _144.z)) + (custom_bloom_mix * ((((_33.z * cbBlurCoefficient.y) + (cbBlurCoefficient.x * _21.z)) + (_48.z * cbBlurCoefficient.z)) + (_63.z * cbBlurCoefficient.w)))) + (custom_ghost_mix * _154.z));
  SV_Target.w = (((cbMixCoefficient.y * (((((((_84.w + _78.w) + _94.w) + _104.w) + _114.w) + _124.w) + _134.w) + _144.w)) + (custom_bloom_mix * ((((_33.w * cbBlurCoefficient.y) + (cbBlurCoefficient.x * _21.w)) + (_48.w * cbBlurCoefficient.z)) + (_63.w * cbBlurCoefficient.w)))) + (custom_ghost_mix * _154.w));
  return SV_Target;
}

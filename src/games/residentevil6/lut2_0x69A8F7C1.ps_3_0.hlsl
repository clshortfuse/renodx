#include "./color_grade.hlsli"

sampler2D SSFilter__tBaseMap             : register(s0);
sampler2D SSWrapPoint__tTVNoiseMap       : register(s1);
sampler2D SSWrapPoint__tTVNoiseMaskMap   : register(s2);
sampler2D SSLinear__tFilterTempMap2      : register(s3);
sampler2D SSPoint__tColorCorrectTableMap : register(s4);

row_major float4x4 fColorCorrectMatrix : register(c1);
float4 fTVNoisePower                   : register(c5);
float2 fTVNoiseUVOffset                : register(c6);
float4 fTVNoiseScanline                : register(c7);
float4 fTVNoiseHVSync                  : register(c8);
float4 CBBloomFilter__packed0          : register(c9);
float4 fColorCorrectColor              : register(c10);

float4 main(float2 texcoord : TEXCOORD0, float2 noise_uv : TEXCOORD1) : COLOR0 {
  bool hdr = UseSceneHDR();
  float3 base = tex2D(SSFilter__tBaseMap, texcoord).rgb;
  float3 color = DecodeGameSRGB(hdr ? base : saturate(base));
  color = ApplyGameTVNoise(
      color, noise_uv, SSWrapPoint__tTVNoiseMap, SSWrapPoint__tTVNoiseMaskMap,
      fTVNoisePower, fTVNoiseUVOffset, fTVNoiseScanline, fTVNoiseHVSync);
  float3 bloom = tex2D(SSLinear__tFilterTempMap2, texcoord).rgb;
  bloom = DecodeGameSRGB(hdr ? bloom : saturate(bloom)) * CBBloomFilter__packed0.rgb;
  if (!hdr) color += bloom;
  float3 graded = ApplyGameColorGrade(
      color, fColorCorrectMatrix, SSPoint__tColorCorrectTableMap, fColorCorrectColor.w, hdr);
  if (hdr) {
    graded += CompressGameBloomHalo(bloom, graded);
    return float4(EncodeGameSRGB(CompressGameGamut(graded)), 1.f);
  }
  return float4(saturate(EncodeGameSRGB(graded)), 1.f);
}

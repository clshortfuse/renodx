#include "./color_grade.hlsli"

sampler2D SSLinear__tFilterTempMap2 : register(s0);
sampler2D SSPoint__tBlendMap        : register(s1);

float4 CBBloomFilter__packed0 : register(c1);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  bool hdr = UseSceneHDR();
  float3 bloom = tex2D(SSLinear__tFilterTempMap2, texcoord).rgb;
  bloom = DecodeGameSRGB(hdr ? bloom : saturate(bloom)) * CBBloomFilter__packed0.rgb;
  float3 scene = tex2D(SSPoint__tBlendMap, texcoord).rgb;
  scene = DecodeGameSRGB(hdr ? scene : saturate(scene));
  if (hdr) {
    float3 combined = scene + CompressGameBloomHalo(bloom, scene);
    return float4(EncodeGameSRGB(CompressGameGamut(combined)), 1.f);
  }
  return float4(saturate(EncodeGameSRGB(scene + bloom)), 1.f);
}

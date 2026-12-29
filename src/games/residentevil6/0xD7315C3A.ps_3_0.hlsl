#include "./color_grade.hlsli"

sampler2D SSLinear__tFilterTempMap2 : register(s0);

float4 CBBloomFilter__packed0 : register(c1);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  bool hdr = UseSceneHDR();
  float3 bloom = tex2D(SSLinear__tFilterTempMap2, texcoord).rgb;
  bloom = DecodeGameSRGB(hdr ? bloom : saturate(bloom)) * CBBloomFilter__packed0.rgb;
  if (hdr) {
    bloom = CompressGameBloomHalo(bloom, 0.f);
    return float4(EncodeGameSRGB(CompressGameGamut(bloom)), 1.f);
  }
  return float4(saturate(EncodeGameSRGB(bloom)), 1.f);
}

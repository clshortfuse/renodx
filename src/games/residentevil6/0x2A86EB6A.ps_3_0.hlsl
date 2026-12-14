#include "./color_grade.hlsli"

sampler2D SSPoint__tBaseMap : register(s0);
float4 CBHDRFactor__packed0 : register(c1);
float4 CBBloomFilter__packed0 : register(c2);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float4 source = tex2D(SSPoint__tBaseMap, texcoord);
  float3 color = DecodeGameSRGB(source.rgb) / max(source.a, 1.e-20f);
  color *= CBHDRFactor__packed0.w * CBHDRFactor__packed0.z;
  float maximum = max(color.r, max(color.g, color.b));
  float excess = max(maximum - CBBloomFilter__packed0.w, 0.f);
  // Preserve the native threshold and RGB ratios while retaining HDR energy.
  float intensity = UseSceneHDR() ? excess : min(excess, 1.f);
  color *= intensity / max(maximum, 1.e-20f);
  return float4(EncodeGameSRGB(color), 1.f);
}

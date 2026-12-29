#include "./color_grade.hlsli"

sampler2D SSPoint__tBaseMap : register(s0);
float4 CBHDRFactor__packed0 : register(c1);
float4 CBBloomFilter__packed0 : register(c2);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float4 source = tex2D(SSPoint__tBaseMap, texcoord);
  if (!all(abs(source) <= 65504.f) || source.a <= 0.f) return float4(0.f, 0.f, 0.f, 1.f);
  float3 color = DecodeGameSRGB(max(source.rgb, 0.f)) / max(source.a, 1.e-5f);
  color *= CBHDRFactor__packed0.w * CBHDRFactor__packed0.z;
  color *= GameHDRExposureRatio(CBHDRFactor__packed0);
  float maximum = max(color.r, max(color.g, color.b));
  float excess = max(maximum - CBBloomFilter__packed0.w, 0.f);
  // Preserve the native threshold and unit slope up to vanilla's 1.0 cap, then
  // roll off extreme subpixel HDR spikes smoothly before the blur pyramid.
  float intensity = min(excess, 1.f);
  if (UseSceneHDR()) {
    const float knee = 1.f;
    const float headroom = 1.5f;
    float over = max(excess - knee, 0.f);
    intensity = min(excess, knee) + headroom * log(1.f + over / headroom);
  }
  color *= intensity / max(maximum, 1.e-20f);
  return float4(EncodeGameSRGB(color), 1.f);
}

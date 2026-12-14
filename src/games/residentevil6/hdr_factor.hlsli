#ifndef RENODX_RE6_HDR_FACTOR_HLSLI_
#define RENODX_RE6_HDR_FACTOR_HLSLI_

#include "./color_grade.hlsli"

sampler2D SSPoint__tBaseMap : register(s0);
float4 CBHDRFactor__packed0 : register(c1);

#ifndef RENODX_HDR_FACTOR_INPUT_IS_SRGB
#define RENODX_HDR_FACTOR_INPUT_IS_SRGB 1
#endif
#ifndef RENODX_HDR_FACTOR_OUTPUT_SRGB
#define RENODX_HDR_FACTOR_OUTPUT_SRGB 1
#endif
#ifndef RENODX_HDR_FACTOR_ALPHA_SDR_LUMA
#define RENODX_HDR_FACTOR_ALPHA_SDR_LUMA 1
#endif
#ifndef RE6_HDR_FACTOR_SCALE
#define RE6_HDR_FACTOR_SCALE (CBHDRFactor__packed0.y * CBHDRFactor__packed0.z)
#endif
#ifndef RE6_HDR_FACTOR_FILTER_EXPOSURE
#define RE6_HDR_FACTOR_FILTER_EXPOSURE 0
#endif

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float4 source = tex2D(SSPoint__tBaseMap, texcoord);
  bool hdr = UseSceneHDR();
  float3 color = hdr ? source.rgb : max(source.rgb, 0.f);
#if RENODX_HDR_FACTOR_INPUT_IS_SRGB
  color = DecodeGameSRGB(color);
#endif
  color *= RE6_HDR_FACTOR_SCALE;
#if RE6_HDR_FACTOR_FILTER_EXPOSURE
  color *= GameHDRExposureRatio(CBHDRFactor__packed0);
#endif
  // Preserve the native alpha before compressing the exposed HDR RGB.
  float alpha = source.a;
#if RENODX_HDR_FACTOR_ALPHA_SDR_LUMA
  alpha = dot(saturate(color), float3(0.299f, 0.587f, 0.114f));
#endif
  color = hdr ? CompressGameGamut(color) : saturate(color);
#if RENODX_HDR_FACTOR_OUTPUT_SRGB
  color = EncodeGameSRGB(color);
#endif
  return float4(color, alpha);
}

#endif

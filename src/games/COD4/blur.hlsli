#ifndef RENODX_COD4_BLUR_HLSLI_
#define RENODX_COD4_BLUR_HLSLI_

#include "./shared.h"

// Preserve the native UV pairs, signed weights, alpha and accumulation order.
// SDR paths restore the clamp formerly supplied by their scene copy.
float4 SampleBlurSource(sampler2D source, float2 uv) {
  float4 color = tex2D(source, uv);
  if (RENODX_COD4_SDR_CAMERA > 0.5f
      || (RENODX_PEAK_WHITE_NITS > 0.f && RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA)) {
    return saturate(color);
  }
  return color;
}

#endif

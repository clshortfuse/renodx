// RE4 (2005) eye adaptation input: log luminance of the scene (128x128).
// Same as vanilla, but the scene sample is clamped to SDR so adaptation matches the 8-bit original.
#include "./shared.h"

sampler2D s0 : register(s0);

float4 main(float2 uv: TEXCOORD0) : COLOR {
  float3 color = saturate(tex2D(s0, uv).rgb);
  float lum = dot(color, float3(0.212599993f, 0.715200007f, 0.722000003f));  // vanilla weights (sic)
  float log_lum = log2(lum) * 0.693147182f;
  float o = (9.99999975e-005f - lum >= 0.f) ? -9.2103405f : log_lum;
  return float4(o, o, o, 1.f);
}

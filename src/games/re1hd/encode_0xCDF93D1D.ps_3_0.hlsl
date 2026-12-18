// REmake screen chain: linear FP16 image (upscaled grade output + bloom) re-encoded to gamma 2.0 for FXAA.
// Vanilla saturates first, which would clip every HDR highlight; FXAA's luma in alpha keeps the clamp.
#include "./shared.h"

sampler2D s0 : register(s0);

float4 main(float2 uv: TEXCOORD0) : COLOR {
  float3 color = max(tex2D(s0, uv).rgb, 0.f);
  float4 o;
  o.a = dot(saturate(color), float3(0.299f, 0.587f, 0.114f));
  o.rgb = sqrt(color);
  return o;
}

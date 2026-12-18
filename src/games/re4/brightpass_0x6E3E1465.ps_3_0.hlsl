// RE4 (2005) bloom bright pass. Same as vanilla, but the scene sample is clamped to SDR so the
// bloom matches the 8-bit original.
#include "./shared.h"

float4 c0 : register(c0);
sampler2D s0 : register(s0);  // scene
sampler2D s1 : register(s1);  // adapted luminance (1x1)

float4 main(float2 uv: TEXCOORD0) : COLOR {
  float3 color = saturate(tex2D(s0, uv).rgb);
  float lum = dot(color, float3(0.308600008f, 0.609399974f, 0.0820000023f));
  float t = max(lum * 2.f - c0.z, 0.f);
  color *= (t + 1.f) * c0.x;
  if (t - 9.99999975e-005f < 0.f) color = 0.f;
  float adapted = tex2D(s1, 0.5f).x;
  color = saturate(color / (adapted * c0.y));
  return float4(pow(color, 2.20000005f), 1.f);
}

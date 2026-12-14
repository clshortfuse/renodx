#ifndef RENODX_COD4_BLOOM_HLSLI_
#define RENODX_COD4_BLOOM_HLSLI_

// Preserve dim halos and RGB ratios while avoiding flat UNORM-clipped cores.
float3 ApplyBloomShoulder(float3 color) {
  color = max(color, 0.f);
  float peak = max(color.r, max(color.g, color.b));
  if (peak <= 0.25f) return color;
  float shoulder = peak - 0.25f;
  return color * ((0.25f + shoulder / (1.f + shoulder / 0.75f)) / peak);
}

#endif

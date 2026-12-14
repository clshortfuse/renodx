#ifndef MW2_BLOOM_HDR_HLSL
#define MW2_BLOOM_HDR_HLSL
float MW2Positive(float value) {
  return (value == value) ? clamp(value, 0.0f, 65504.0f) : 0.0f;
}
float3 MW2Positive(float3 value) {
  return float3(MW2Positive(value.r), MW2Positive(value.g), MW2Positive(value.b));
}
float MW2Coverage(float value) {
  return (value == value) ? saturate(value) : 0.0f;
}
// Keep bright bloom cores graded instead of flattening them with a hard clamp.
float3 MW2RollOffBloom(float3 color) {
  color = MW2Positive(color);
  float peak = max(color.r, max(color.g, color.b));
  float excess = max(peak - 0.5f, 0.f);
  float rolled_peak = 0.5f + excess / (1.f + 2.f * excess);
  return color * (peak > 0.5f ? rolled_peak / max(peak, 1e-6f) : 1.f);
}
#endif

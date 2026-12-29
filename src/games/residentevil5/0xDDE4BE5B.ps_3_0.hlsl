float2 gXfScreenScale : register(c0);

float4 main(float4 v0 : TEXCOORD0, float4 v1 : TEXCOORD1) : COLOR0 {
  float2 velocity = (v0.xy / v0.w - v1.xy / v1.w) * gXfScreenScale;
  // Preserve native UNORM [0, 1] clamp on upgraded FP16 velocity buffers.
  return saturate(float4(velocity * 4.f + 0.501960814f, v0.z, 1.f));
}

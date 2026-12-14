// MW2 glow apply: s0, c3.w and sampled alpha, verified against original bytecode.
// Pair with bloom_blend.hpp: SDR screen blending is unsafe on HDR targets.
#include "bloom_hdr.hlsl"
sampler2D colorMapSampler : register(s0);
float4 glowApply : register(c3);
float4 bloomControls : register(c59); // ShaderInjectData: bloom_brightness in y.
float4 main(float2 uv : TEXCOORD0) : COLOR0 {
  float4 sampled = tex2D(colorMapSampler, uv);
  // Bound the native gain before the explicit user strength in HDR blending.
  float3 glow = MW2RollOffBloom(MW2Positive(sampled.rgb) * MW2Positive(glowApply.w));
  glow = MW2Positive(glow * MW2Positive(bloomControls.y));
  // Unlike WaW, MW2 explicitly forwards texture alpha in this shader.
  return float4(glow, MW2Coverage(sampled.a));
}

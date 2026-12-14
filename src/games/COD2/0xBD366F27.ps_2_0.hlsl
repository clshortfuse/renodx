sampler2D colorMapSampler : register(s0);
float4 materialColor : register(c0);

// Upgraded from ps_1_1 to ps_2_0 to prevent D3D9 ps_1_1 hardware [0, 1] clamping
// on FP16 backbuffer/overlay surfaces.
float4 main(float4 color : COLOR0, float2 uv : TEXCOORD0) : COLOR0 {
  const float4 sampled = tex2D(colorMapSampler, uv) * color;
  return float4(lerp(sampled.rgb, materialColor.rgb, materialColor.a), sampled.a);
}

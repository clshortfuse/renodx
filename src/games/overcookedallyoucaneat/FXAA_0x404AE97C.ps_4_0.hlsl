Texture2D<float4> source : register(t0);
SamplerState source_sampler : register(s0);
cbuffer FxaaConstants : register(b0) {
  float4 uv_transform : packoffset(c3);
}

// CUSTOM: Only selected after DLAA replaces this frame's scene. The native shader runs otherwise.
float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0, float2 unused : TEXCOORD1) : SV_Target0 {
  return float4(source.SampleLevel(source_sampler, uv * uv_transform.xy + uv_transform.zw, 0).rgb, 1.f);
}

sampler2D colorMapSampler : register(s0);

// Upgraded from ps_1_1 to ps_2_0 to prevent D3D9 ps_1_1 hardware [0, 1] clamping
// on FP16 backbuffer/feedback surfaces (passthru_vertalpha / feedbackblend).
float4 main(float4 color : COLOR0, float2 uv : TEXCOORD0) : COLOR0 {
  return float4(tex2D(colorMapSampler, uv).rgb * color.rgb, color.a);
}

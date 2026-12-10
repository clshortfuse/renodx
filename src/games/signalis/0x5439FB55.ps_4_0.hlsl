Texture2D<float4> UiTexture : register(t0);
SamplerState UiSampler : register(s0);

cbuffer UiSettings : register(b0) {
  float4 cb0[4];
}

void main(
    float4 position : SV_POSITION0,
    float4 vertex_color : COLOR0,
    float4 uv : TEXCOORD0,
    float4 unused_uv : TEXCOORD1,
    float4 unused_clip_position : TEXCOORD2,
    out float4 output : SV_Target0) {
  float4 color = UiTexture.Sample(UiSampler, uv.xy);

  // Same UI/Default shader as 0x44A59156 without the clip rect. Float
  // RenderTexture sources can carry alpha above one; restore the original
  // UNORM opacity before tinting/premultiplication and keep RGB unclipped.
  color.a = saturate(color.a);
  color = vertex_color * (color + cb0[3]);

  output = float4(color.rgb * color.a, color.a);
}

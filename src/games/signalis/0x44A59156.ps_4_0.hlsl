Texture2D<float4> UiTexture : register(t0);
SamplerState UiSampler : register(s0);

cbuffer UiSettings : register(b0) {
  float4 cb0[5];
}

void main(
    float4 position : SV_POSITION0,
    float4 vertex_color : COLOR0,
    float4 uv : TEXCOORD0,
    float4 unused_uv : TEXCOORD1,
    float4 clip_position : TEXCOORD2,
    out float4 output : SV_Target0) {
  float2 clip_mask = saturate((cb0[4].zw - cb0[4].xy - abs(clip_position.xy))
                              * clip_position.zw);
  float4 color = UiTexture.Sample(UiSampler, uv.xy);

  // Additive model lighting can accumulate alpha above one in float targets.
  // Restore the original UNORM opacity before tinting/premultiplication; RGB
  // stays unclipped. Otherwise 1-alpha subtracts the inventory background and
  // the CRT gamma pass takes a power of the resulting negative colors.
  color.a = saturate(color.a);
  color = vertex_color * (color + cb0[3]);
  color.a *= clip_mask.x * clip_mask.y;

  output = float4(color.rgb * color.a, color.a);
}

#include "./color_grade.hlsli"

float4 gXfConversionMatrix[3] : register(c48);
sampler2D TableSampler : register(s0);
sampler2D PointSampler0 : register(s1);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float4 base = tex2D(PointSampler0, texcoord);
  bool hdr = UseSceneHDR();
  float3 input_rgb = hdr ? base.rgb : saturate(base.rgb);
  float4 color4 = float4(input_rgb, 1.f);
  float3 address = float3(
      dot(color4, gXfConversionMatrix[0]),
      dot(color4, gXfConversionMatrix[1]),
      dot(color4, gXfConversionMatrix[2]));
  float3 graded = ApplyGameColorGrade(input_rgb, address, TableSampler, hdr);
  return float4(graded, hdr ? max(base.a, 0.f) : saturate(base.a));
}

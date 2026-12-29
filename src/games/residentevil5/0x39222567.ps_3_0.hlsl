#include "./color_grade.hlsli"

float4 gXfConversionMatrix[3] : register(c48);
float3 gXfInGamma : register(c51);
sampler2D PointSampler0 : register(s0);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float4 base = tex2D(PointSampler0, texcoord);
  bool hdr = UseSceneHDR();
  float3 input_rgb = hdr ? base.rgb : saturate(base.rgb);
  float4 color4 = float4(input_rgb, 1.f);
  float3 matrix_rgb = float3(
      dot(color4, gXfConversionMatrix[0]),
      dot(color4, gXfConversionMatrix[1]),
      dot(color4, gXfConversionMatrix[2]));
  float3 graded_encoded = hdr
      ? renodx::math::SignPow(matrix_rgb, gXfInGamma)
      : pow(max(matrix_rgb, 0.f), gXfInGamma);
  float3 graded = ApplyGameDirectColorGrade(input_rgb, graded_encoded, hdr);
  return float4(graded, hdr ? max(base.a, 0.f) : saturate(base.a));
}

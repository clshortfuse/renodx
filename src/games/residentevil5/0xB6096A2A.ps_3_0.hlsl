#include "./color_grade.hlsli"

float3 gXfInBlack : register(c48);
float3 gXfInGamma : register(c49);
float3 gXfInWhite : register(c50);
float3 gXfOutBlack : register(c51);
float3 gXfOutWhite : register(c52);
sampler2D PointSampler0 : register(s0);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float4 base = tex2D(PointSampler0, texcoord);
  bool hdr = UseSceneHDR();
  float3 input_rgb = hdr ? base.rgb : saturate(base.rgb);
  float3 levels = ((input_rgb - gXfInBlack) * gXfInWhite) * gXfOutWhite + gXfOutBlack;
  levels = hdr ? max(levels, 0.f) : saturate(levels);
  float3 graded_encoded = pow(levels, gXfInGamma);
  float3 graded = ApplyGameDirectColorGrade(input_rgb, graded_encoded, hdr);
  return float4(graded, hdr ? max(base.a, 0.f) : saturate(base.a));
}

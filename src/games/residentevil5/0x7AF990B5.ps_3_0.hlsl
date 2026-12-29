#include "./color_grade.hlsli"

sampler2D PointSampler0 : register(s0);
sampler2D ToneCurveSampler : register(s1);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float4 base = tex2D(PointSampler0, texcoord);
  bool hdr = UseSceneHDR();
  float3 input_rgb = hdr ? base.rgb : saturate(base.rgb);
  float3 graded = ApplyGameColorGrade(input_rgb, input_rgb, ToneCurveSampler, hdr);
  return float4(graded, hdr ? max(base.a, 0.f) : saturate(base.a));
}

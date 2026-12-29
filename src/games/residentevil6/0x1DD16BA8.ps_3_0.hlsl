#include "./color_grade.hlsli"

sampler2D SSPoint__tDepthMap : register(s0);
sampler2D SSPoint__tBaseMap  : register(s1);

row_major float4x4 fProj              : register(c1);
row_major float4x4 fColorCorrectMatrix : register(c5);
float4 fColorCorrectColor             : register(c9);
float3 fColorCorrectGamma             : register(c10);
float4 CBColorCorrectFilter__packed0  : register(c11);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float depth = dot(tex2D(SSPoint__tDepthMap, texcoord).rgb,
                    float3(1.f, 0.00392156886f, 1.53787005e-005f));
  float view_z = fProj[3].z / (depth + fProj[2].z);
  float weight = max(
      1.f - saturate((view_z - CBColorCorrectFilter__packed0.x) * CBColorCorrectFilter__packed0.y),
      CBColorCorrectFilter__packed0.z);

  float4 base = tex2D(SSPoint__tBaseMap, texcoord);
  bool hdr = UseSceneHDR();
  float3 color = DecodeGameSRGB(hdr ? base.rgb : saturate(base.rgb));
  float3 graded = ApplyGameGammaColorGrade(
      color, fColorCorrectMatrix, fColorCorrectGamma, fColorCorrectColor.w, hdr);
  float3 result = lerp(color, graded, weight);
  if (hdr) return float4(EncodeGameSRGB(CompressGameGamut(result)), max(base.a, 0.f));
  return saturate(float4(EncodeGameSRGB(result), base.a));
}

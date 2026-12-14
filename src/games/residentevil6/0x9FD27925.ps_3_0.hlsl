#include "./color_grade.hlsli"

sampler2D SSWrapLinear__tBaseMap : register(s0);
float4 CBHDRFactor__packed0 : register(c1);
float4 CBROPTest__packed0 : register(c2);

float4 main(float4 color : TEXCOORD0, float2 uv : TEXCOORD1) : COLOR0 {
  float4 glow = tex2D(SSWrapLinear__tBaseMap, uv) * color;
  if (glow.a <= CBROPTest__packed0.x) discard;
  float3 encoded = EncodeGameSRGB(glow.rgb * glow.a * CBHDRFactor__packed0.x);
  // These authored additive glow sprites become overpowering on float targets.
  // Scale their encoded blend contribution to keep the surrounding halo faint.
  if (UseSceneHDR()) encoded *= 0.1f;
  return float4(encoded, glow.a);
}

// CoD4 SP color remap. Original arithmetic reused from the matching WaW pass;
// verified against the captured 0x71F3F9D1 disassembly (c5/c6/c7, s0).
#include "./display_mapping.hlsli"

sampler2D colorMapSampler : register(s0);
float4 colorTintBase : register(c5);
float4 colorTintDelta : register(c6);
float4 colorBias : register(c7);

float4 main(float2 texCoord : TEXCOORD0) : COLOR0 {
  float3 sampledColor = tex2D(colorMapSampler, texCoord).rgb;

  // Vanilla originally lost HDR at the BGRA8 scene copy, before this remap.
  // Keep the matching WaW baseline arithmetic intact for standalone DevKit use.
  bool injected = RENODX_PEAK_WHITE_NITS > 0.f && RENODX_DIFFUSE_WHITE_NITS > 0.f;
  bool vanilla = injected && RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA;
  float3 source = vanilla ? saturate(sampledColor) : sampledColor;
  float luminance = dot(source, float3(0.298999995f, 0.587000012f, 0.114f));
  float3 adjustedColor = source * colorBias.w + luminance.xxx;
  float3 tint = colorTintDelta.rgb * luminance + colorTintBase.rgb;
  float3 originalColor = adjustedColor * tint + colorBias.rgb;
  if (!injected) return float4(originalColor, 1.f);
  if (!vanilla) originalColor = PreserveFilmHighlights(source, originalColor, colorBias.rgb);

  return float4(ApplyDisplayMapping(sampledColor, originalColor), 1.f);
}

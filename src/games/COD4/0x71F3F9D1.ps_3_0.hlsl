// CoD4 SP color remap. Original arithmetic reused from the matching WaW pass;
// verified against the captured 0x71F3F9D1 disassembly (c5/c6/c7, s0).
#include "./display_mapping.hlsli"

sampler2D colorMapSampler : register(s0);
float4 colorTintBase : register(c5);
float4 colorTintDelta : register(c6);
float4 colorBias : register(c7);

float4 main(float2 texCoord : TEXCOORD0) : COLOR0 {
  float3 sampledColor = tex2D(colorMapSampler, texCoord).rgb;
  if (RENODX_COD4_SDR_CAMERA > 0.5f) {
    // A 960x540 sensor footprint keeps the camera soft at high output resolutions.
    // Clamp each tap before filtering, matching the original UNORM scene copy.
    float2 step = float2(1.f / 960.f, 1.f / 540.f);
    sampledColor = saturate(sampledColor) * 0.25f;
    sampledColor += saturate(tex2D(colorMapSampler, texCoord + float2(step.x, 0.f)).rgb) * 0.125f;
    sampledColor += saturate(tex2D(colorMapSampler, texCoord - float2(step.x, 0.f)).rgb) * 0.125f;
    sampledColor += saturate(tex2D(colorMapSampler, texCoord + float2(0.f, step.y)).rgb) * 0.125f;
    sampledColor += saturate(tex2D(colorMapSampler, texCoord - float2(0.f, step.y)).rgb) * 0.125f;
    sampledColor += saturate(tex2D(colorMapSampler, texCoord + step).rgb) * 0.0625f;
    sampledColor += saturate(tex2D(colorMapSampler, texCoord - step).rgb) * 0.0625f;
    sampledColor += saturate(tex2D(colorMapSampler, texCoord + float2(step.x, -step.y)).rgb) * 0.0625f;
    sampledColor += saturate(tex2D(colorMapSampler, texCoord + float2(-step.x, step.y)).rgb) * 0.0625f;
  }

  // Vanilla originally lost HDR at the BGRA8 scene copy, before this remap.
  // Keep the matching WaW baseline arithmetic intact for standalone DevKit use.
  bool injected = RENODX_PEAK_WHITE_NITS > 0.f && RENODX_DIFFUSE_WHITE_NITS > 0.f;
  bool vanilla = injected && (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA
                              || RENODX_COD4_SDR_CAMERA > 0.5f);
  float3 source = vanilla ? saturate(sampledColor) : sampledColor;
  float luminance = dot(source, float3(0.298999995f, 0.587000012f, 0.114f));
  float3 adjustedColor = source * colorBias.w + luminance.xxx;
  float3 tint = colorTintDelta.rgb * luminance + colorTintBase.rgb;
  float3 originalColor = adjustedColor * tint + colorBias.rgb;
  if (!injected) return float4(originalColor, 1.f);

  return float4(ApplyDisplayMapping(sampledColor, originalColor), 1.f);
}

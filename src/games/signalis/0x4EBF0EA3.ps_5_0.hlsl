#include "./shared.h"

Texture2D<float4> SceneTexture : register(t0);
Texture2D<float4> GrainTexture : register(t1);

SamplerState SceneSampler : register(s0);
SamplerState GrainSampler : register(s1);

void main(
    float4 position : SV_POSITION0,
    float2 uv : TEXCOORD0,
    float2 unused_uv : TEXCOORD2,
    float4 unused_color : TEXCOORD1,
    float2 unused_offset : TEXCOORD4,
    out float4 output : SV_Target0) {
  float4 color = SceneTexture.Sample(SceneSampler, uv);
  color.a = saturate(color.a);

  if (RENODX_TONE_MAP_TYPE == 0.f) {
    color.rgb = saturate(color.rgb);
  }

  if (shader_injection.fx_film_grain_type == 0.f) {
    float3 grain = saturate(GrainTexture.Sample(GrainSampler, uv).rgb);
    // Keep noise bounded while preserving signed/over-range scene RGB.
    float3 overlay = lerp(2.f * grain * color.rgb,
                          1.f - 2.f * (1.f - grain) * (1.f - color.rgb),
                          step(0.5f, color.rgb));
    output.rgb = lerp(color.rgb, overlay, shader_injection.fx_film_grain);
  } else {
    // Match the generic addon's perceptual grain in linear light.
    output.rgb = renodx::color::srgb::EncodeSafe(renodx::effects::ApplyFilmGrain(
        renodx::color::srgb::DecodeSafe(color.rgb), uv, shader_injection.random,
        shader_injection.fx_film_grain * 0.03f, 1.f));
  }
  output.a = color.a;
}

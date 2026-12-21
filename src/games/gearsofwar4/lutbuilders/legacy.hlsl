#ifndef GEARSOFWAR4_LEGACY_LUT_HLSL_
#define GEARSOFWAR4_LEGACY_LUT_HLSL_

#include "../common.hlsl"
#include "../lut_domain.hlsl"

// The legacy tint belongs to the game's grade, downstream of the HDR capture.
float3 ApplyGearsShadowTint(float3 matrix_color, float3 tint) {
  if (RENODX_TONE_MAP_TYPE == 0.f || shader_injection.color_grade_shadow_tint >= 1.f) return matrix_color * tint;
  return matrix_color * lerp(1.f.xxx, tint, saturate(shader_injection.color_grade_shadow_tint));
}

// These older builders finish their pre-film grading in BT.709, not AP1.
void SetGearsUntonemappedBT709(float3 color) {
  RENODX_UE_CONFIG.untonemapped_bt709 = color;
  RENODX_UE_CONFIG.untonemapped_ap1 = renodx::color::ap1::from::BT709(color);
  RENODX_UE_CONFIG.tonemapped_bt709 = abs(color);
}

float4 GenerateGearsLutOutput(float3 graded, uint output_device) {
  SetGradedBT709(graded);
  renodx::draw::Config config = GetOutputConfig(output_device);
  // Match the UE builders: derive neutral SDR from the pre-film source so
  // grading strength also controls the legacy matrix and shadow tint.
  float3 color = renodx::draw::ComputeUntonemappedGraded(
      RENODX_UE_CONFIG.untonemapped_bt709, RENODX_UE_CONFIG.graded_bt709, config);

  // UpgradeToneMap restores luminance using the SDR LUT's RGB ratios. Recover
  // lost highlight chroma from the pre-film signal at that same luminance.
  float3 source = max(RENODX_UE_CONFIG.untonemapped_bt709, 0.f);
  float source_max = max(source.r, max(source.g, source.b));
  if ((config.tone_map_type == GEARS4_TONE_MAP_PSYCHOV35 || config.tone_map_type == GEARS4_TONE_MAP_PRISM)
      && source_max > 1.f && config.color_grade_strength > 0.f) {
    float3 graded_hdr = max(color, 0.f);
    float graded_max = max(graded_hdr.r, max(graded_hdr.g, graded_hdr.b));
    float source_sat = 1.f - min(source.r, min(source.g, source.b)) / source_max;
    float graded_sat = 1.f - min(graded_hdr.r, min(graded_hdr.g, graded_hdr.b)) / max(graded_max, 1.e-6f);
    float loss = saturate((source_sat - graded_sat) / max(source_sat, 1.e-6f));
    float3 matched = source * (renodx::color::y::from::BT709(graded_hdr) / renodx::color::y::from::BT709(source));
    color = lerp(color, matched, smoothstep(1.f, 4.f, source_max) * loss);
  }

  if (CUSTOM_LUT_OPTIMIZATION == 0.f) {
    config.gamma_correction = 0.f;
  } else {
    color = Gears4ToneMapPass(color, config);
  }
  color = renodx::draw::RenderIntermediatePass(color, config);
  return float4(color / 1.05f, 1.f);
}

#endif  // GEARSOFWAR4_LEGACY_LUT_HLSL_

#ifndef RENODX_CODMW2_TONE_MAPPING_HLSLI_
#define RENODX_CODMW2_TONE_MAPPING_HLSLI_

#include "bloom_hdr.hlsl"
#include "../../shaders/tonemap/neutwo.hlsl"
#include "display_mapping.hlsli"
#include "../../shaders/tonemap/psychov/psychov-24.hlsl"

float3 ApplyPsychoV24Tonemap(float3 linearColor)
{
    linearColor =
        MW2Positive(linearColor);


    float peakValue = max(
        RENODX_PEAK_WHITE_NITS
        / max(
            RENODX_DIFFUSE_WHITE_NITS,
            1.0f
        ),
        1.0f
    );

    int gamutMode =
        (RENODX_PSYCHOV24_GAMUT_MODE > 0.5f)
        ? 1
        : 0;

    linearColor =
        renodx::tonemap::psychov::psychotm_test24(
            linearColor,

            // Display peak relative to diffuse white.
            peakValue,

            // RenoDX tone-map controls.
            RENODX_TONE_MAP_EXPOSURE,
            RENODX_TONE_MAP_HIGHLIGHTS,
            RENODX_TONE_MAP_SHADOWS,
            RENODX_TONE_MAP_CONTRAST,
            RENODX_TONE_MAP_SATURATION,

            // PsychoV24 controls.
            1.0f,                            // bleaching_intensity
            100.0f,                          // clip_point

            RENODX_TONE_MAP_HUE_CORRECTION,

            1.0f,                            // adaptation_contrast
            0,                               // white_curve_mode

            RENODX_PSYCHOV24_CONE_RESPONSE,

            0.18f.xxx,                       // current adaptation anchor
            0.18f.xxx,                       // desired adaptation anchor

            RENODX_PSYCHOV24_GAMUT_COMPRESSION,
            gamutMode,

            1.0f,                            // adaptive_normalization
            RENODX_PSYCHOV24_COMPRESSION,
            RENODX_PSYCHOV24_HIGHLIGHT_SATURATION, // highlight_saturation
            RENODX_PSYCHOV24_GAMUT_HUE_RESTORE     // gamut_hue_restore
        );

    return MW2Positive(linearColor);
}


// ============================================================================
// RenoDX tonemapping
// ============================================================================

float3 ApplyRenoDXTonemap(float3 linearColor)
{
    if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PSYCHOV35
        || RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PRISM) {
        return ApplyMW2CustomTonemap(linearColor);
    }

    linearColor =
        MW2Positive(linearColor);

    if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PSYCHOV24)
    {
        return ApplyPsychoV24Tonemap(
            linearColor
        );
    }

    renodx::draw::Config config =
        renodx::draw::BuildConfig();

    config.reno_drt_tone_map_method =
        renodx::tonemap::renodrt::config::tone_map_method::HERMITE_SPLINE;

    linearColor =
        renodx::draw::ToneMapPass(
            linearColor,
            config
        );

    return MW2Positive(linearColor);
}




// Matches MW3's post-tonemap highlight headroom restoration: restores only the
// missing >1.0 pre-tonemap excess using the original highlight's RGB ratios.
float3 MW2RestorePostTonemapBloomHeadroom(float3 pre_tonemap_color, float3 post_tonemap_color) {
  pre_tonemap_color = MW2Positive(pre_tonemap_color);
  post_tonemap_color = MW2Positive(post_tonemap_color);

  float bloom_strength = max((float)RENODX_BLOOM_BRIGHTNESS, 0.f);
  if (bloom_strength <= 0.f) return post_tonemap_color;

  float source_peak = max(pre_tonemap_color.r, max(pre_tonemap_color.g, pre_tonemap_color.b));
  if (source_peak <= 1.f) return post_tonemap_color;

  float mapped_peak = max(post_tonemap_color.r, max(post_tonemap_color.g, post_tonemap_color.b));
  float display_peak = max(
      RENODX_PEAK_WHITE_NITS / max(RENODX_DIFFUSE_WHITE_NITS, 1.f),
      1.f);

  float target_peak = min(1.f + (source_peak - 1.f) * bloom_strength, display_peak);
  if (target_peak <= mapped_peak) return post_tonemap_color;

  float3 source_shape = pre_tonemap_color / max(source_peak, 1e-6f);
  float3 restored = MW2Positive(post_tonemap_color + source_shape * (target_peak - mapped_peak));

  float restored_peak = max(restored.r, max(restored.g, restored.b));
  if (restored_peak > display_peak) {
    restored *= display_peak / max(restored_peak, 1e-6f);
  }
  return MW2Positive(restored);
}

// Both plain and DOF remaps enter here before their original color grade.
// Uses MW3's direct unclamped HDR grading (clamping only the luminance lookup
// for the quadratic tint term) instead of squashing through an SDR Neutwo bridge.
float3 MW2ColorRemap(float3 scene, float4 tint_base, float4 tint_delta,
                     float4 tint_quadratic, float4 bias) {
  float3 original_scene = MW2Positive(scene);

  // Preserve the game's gamma-2 tint, desaturation, quadratic gain and bias
  // directly on unclamped HDR values.
  scene = sqrt(original_scene);
  float luminance = dot(scene, float3(0.298999995f, 0.587000012f, 0.114f));
  float grading_luminance = saturate(luminance);
  float4 tint = tint_delta.wxyz * grading_luminance + tint_base.wxyz;
  float3 tinted = lerp(scene, luminance.xxx, tint.x);
  float3 gain = grading_luminance * grading_luminance * tint_quadratic.rgb + tint.yzw;
  float3 graded = MW2Positive(tinted * gain + bias.rgb);
  float3 linear_color = MW2Positive(graded * graded);

  float3 mapped_color = MW2Positive(ApplyRenoDXTonemap(linear_color));
  if (RENODX_TONE_MAP_TYPE != RENODX_TONE_MAP_TYPE_VANILLA) {
    // Restore missing >1.0 peak headroom in linear light BEFORE RenderIntermediatePass
    // so display_peak (linear) matches mapped_color (linear) and never overshoots in gamma space.
    mapped_color = MW2RestorePostTonemapBloomHeadroom(linear_color, mapped_color);
  }
  float3 color = MW2Positive(renodx::draw::RenderIntermediatePass(mapped_color));
  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA) return saturate(color);
  return color;
}

#endif

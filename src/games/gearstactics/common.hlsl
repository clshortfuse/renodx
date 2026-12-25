#ifndef SRC_GAMES_GEARSTACTICS_COMMON_HLSL_
#define SRC_GAMES_GEARSTACTICS_COMMON_HLSL_

#include "./shared.h"
#include "../../shaders/tonemap/psychov/test35.hlsl"
#include "./prismTM.hlsl"

#define GEARSTACTICS_CUSTOM_HDR_ENABLED (RENODX_PEAK_WHITE_NITS >= 48.f && RENODX_TONE_MAP_TYPE != GEARSTACTICS_TONE_MAP_TYPE_VANILLA)
#define GEARSTACTICS_HDR_PEAK_NITS clamp(RENODX_PEAK_WHITE_NITS, 48.f, 10000.f)
#define GEARSTACTICS_HDR_PAPER_WHITE_NITS clamp(RENODX_DIFFUSE_WHITE_NITS, 1.f, GEARSTACTICS_HDR_PEAK_NITS)
#define GEARSTACTICS_HDR_UI_NITS clamp((RENODX_GRAPHICS_WHITE_NITS > 0.f ? RENODX_GRAPHICS_WHITE_NITS : 203.f), 1.f, 203.f)

// Native UE filmic curve, evaluated at nearby neutral inputs to measure the
// current scene's midgray tangent rather than assuming fixed film parameters.
float GearsTacticsFilmicCurve(float input, float slope, float toe, float shoulder, float black_clip, float white_clip) {
  float toe_width = max(1.f + black_clip - toe, 1.e-5f);
  float shoulder_width = max(1.f + white_clip - shoulder, 1.e-5f);
  slope = max(slope, 1.e-5f);
  float toe_norm = clamp((black_clip + 0.18f) / toe_width, 1.e-5f, 2.f - 1.e-5f);
  float toe_threshold = (toe > 0.8f
      ? (0.82f - toe) / slope - 0.744727492f
      : -0.744727492f - 0.5f * log(toe_norm / (2.f - toe_norm)) * toe_width / slope);
  float mid_anchor = (1.f - toe) / slope - toe_threshold;
  float shoulder_threshold = shoulder / slope - mid_anchor;
  float log_input = log10(max(input, 1.e-10f));
  float straight = slope * (log_input + mid_anchor);
  float toe_curve = (log_input < toe_threshold
      ? 2.f * toe_width / (1.f + exp(-2.f * slope * (log_input - toe_threshold) / toe_width)) - black_clip
      : straight);
  float shoulder_curve = (log_input > shoulder_threshold
      ? 1.f + white_clip - 2.f * shoulder_width / (1.f + exp(2.f * slope * (log_input - shoulder_threshold) / shoulder_width))
      : straight);
  float threshold_range = shoulder_threshold - toe_threshold;
  float blend = saturate((log_input - toe_threshold)
      / (abs(threshold_range) < 1.e-6f ? 1.e-6f : threshold_range));
  if (shoulder_threshold < toe_threshold) {
    blend = 1.f - blend;
  }
  return lerp(toe_curve, shoulder_curve, blend * blend * (3.f - 2.f * blend));
}

// Extend the actual pre-clip filmic signal, before the artist LUT. Like other
// UE Vanilla+ paths, keep the toe and blend toward a linear midgray tangent.
float3 GearsTacticsExtendFilmic(float3 input, float3 vanilla, float slope, float toe, float shoulder, float black_clip, float white_clip) {
  const float pivot = 0.18f;
  const float epsilon = pivot / 1024.f;
  float pivot_output = GearsTacticsFilmicCurve(pivot, slope, toe, shoulder, black_clip, white_clip);
  float pivot_slope = max(0.f,
      (GearsTacticsFilmicCurve(pivot + epsilon, slope, toe, shoulder, black_clip, white_clip)
       - GearsTacticsFilmicCurve(pivot - epsilon, slope, toe, shoulder, black_clip, white_clip)) / (2.f * epsilon));
  float3 tail = pivot_output + pivot_slope * (input - pivot);
  float3 extended = (input > pivot ? max(vanilla, tail) : vanilla);
  float headroom = saturate(GEARSTACTICS_HDR_PEAK_NITS / GEARSTACTICS_HDR_PAPER_WHITE_NITS - 1.f);
  extended = lerp(vanilla, extended, 0.8f * saturate(vanilla / 0.5f) * headroom);
  // Preserve the native post-curve desaturation in the same working space.
  float luminance = dot(extended, float3(0.272228718f, 0.674081743f, 0.0536895171f));
  return max(lerp(luminance.xxx, extended, 0.93f), 0.f);
}

// Input to GearsTacticsToneMapPass is already post-UE4-filmic
// (extended_filmic), so the residual vanilla curve at midgray is identity:
// V(0.18) = 0.18, cone = 1.0.
static const float GEARSTACTICS_VANILLA_ANCHOR_IN = 0.18f;
static const float GEARSTACTICS_VANILLA_ANCHOR_OUT = 0.18f;
static const float GEARSTACTICS_VANILLA_BASELINE_CONE = 1.0f;

// Input and output are linear BT.709, relative to diffuse white. Call only at
// a verified scene-linear tone-map input; preserve the game's output encoding
// and UI composition separately in the eventual Gears Tactics shader replacement.
float3 GearsTacticsToneMapPass(float3 untonemapped) {
  if (!GEARSTACTICS_CUSTOM_HDR_ENABLED) return untonemapped;

  float peak_nits = clamp(RENODX_PEAK_WHITE_NITS, 48.f, 10000.f);
  float paper_white_nits = clamp(RENODX_DIFFUSE_WHITE_NITS, 1.f, peak_nits);
  float peak = peak_nits / paper_white_nits;

  if (RENODX_TONE_MAP_TYPE == GEARSTACTICS_TONE_MAP_TYPE_RENODRT) {
    renodx::draw::Config config = renodx::draw::BuildConfig();
    config.peak_white_nits = peak_nits;
    config.diffuse_white_nits = paper_white_nits;
    // GearsTacticsCompositeHDR owns display gamma correction after carrier decode.
    config.gamma_correction = renodx::draw::GAMMA_CORRECTION_NONE;
    return renodx::draw::ToneMapPass(untonemapped, config);
  }

  float3 graded = renodx::color::grade::config::ApplyUserColorGrading(
      max(untonemapped, 0.f),
      renodx::color::grade::config::Create(
          RENODX_TONE_MAP_EXPOSURE, RENODX_TONE_MAP_HIGHLIGHTS, RENODX_TONE_MAP_SHADOWS,
          RENODX_TONE_MAP_CONTRAST, 0.10f * pow(RENODX_TONE_MAP_FLARE, 10.f),
          RENODX_TONE_MAP_SATURATION, RENODX_TONE_MAP_BLOWOUT, 0.f, 0.f,
          renodx::color::grade::config::hue_correction_type::INPUT,
          1.f - RENODX_TONE_MAP_HIGHLIGHT_SATURATION));
  graded = max(graded, 0.f);

  float3 mapped = graded;
  if (RENODX_TONE_MAP_TYPE == GEARSTACTICS_TONE_MAP_TYPE_PSYCHOV35) {
    mapped = renodx::tonemap::psychov::psychotm_test35(
        graded, peak, 1.f, 1.f, 1.f, 1.f, RENODX_PSYCHOV35_PURITY_SCALE,
        1.f, 100.f, 1.f, 1.f, 0,
        GEARSTACTICS_VANILLA_BASELINE_CONE * max(RENODX_PSYCHOV35_CONE_RESPONSE, 0.01f),
        GEARSTACTICS_VANILLA_ANCHOR_IN.xxx, GEARSTACTICS_VANILLA_ANCHOR_OUT.xxx,
        RENODX_PSYCHOV35_GAMUT_COMPRESSION,
        (int)RENODX_PSYCHOV35_GAMUT_TARGET, 1.f, RENODX_PSYCHOV35_COMPRESSION,
        renodx::tonemap::psychov::PSYCHO35_SOURCE_BOUNDARY_BT709,
        false, false, 3, 2.f);
  } else if (RENODX_TONE_MAP_TYPE == GEARSTACTICS_TONE_MAP_TYPE_PRISM) {
    mapped = max(prism(graded, peak), 0.f);
    mapped *= min(1.f, peak / max(max(mapped.r, max(mapped.g, mapped.b)), 1e-6f));
  } else if (RENODX_TONE_MAP_TYPE == GEARSTACTICS_TONE_MAP_TYPE_VANILLA_PLUS) {
    // Leave SDR-range values untouched; roll HDR highlights toward peak while
    // preserving highlight hue (luminance roll-off + uniform peak containment).
    if (peak <= 1.f) return saturate(graded);
    float y = renodx::color::y::from::BT709(graded);
    if (y > 1.f) {
      float mapped_y = 1.f + renodx::tonemap::Reinhard(y - 1.f, peak - 1.f);
      mapped = graded * (mapped_y / max(y, 1e-6f));
    }
    mapped *= min(1.f, peak / max(max(mapped.r, max(mapped.g, mapped.b)), 1e-6f));
  }

  if (!all(isfinite(mapped))) {
    mapped = graded / (1.f + max(graded.r, max(graded.g, graded.b)) / peak);
  }
  return mapped;
}

// Use the native filmic result as the neutral baseline for the artist grade.
// Preserves Gears Tactics' UE filmic toe/midtones and native LUT addressing
// across all HDR tonemappers while each mapper owns the HDR highlight shoulder.
float3 GearsTacticsToneMapPass(float3 untonemapped, float3 graded_sdr, float3 neutral_sdr, float3 extended_filmic) {
  return GearsTacticsToneMapPass(renodx::draw::ComputeUntonemappedGraded(
      extended_filmic, graded_sdr, neutral_sdr, renodx::draw::BuildConfig()));
}

float3 GearsTacticsMatchSDR(float3 mapped, float3 reference) {
  float reference_luminance = renodx::color::y::from::BT709(saturate(reference));
  // A bright saturated channel must not be treated as a low-luminance shadow.
  float reference_level = max(reference_luminance, max(reference.r, max(reference.g, reference.b)));
  float mapped_luminance = max(renodx::color::y::from::BT709(mapped), 0.f);
  float weight = 1.f - smoothstep(0.01f, 0.05f, reference_level);
  // Multiplying zero cannot recover SDR shadow detail lost by the HDR mapper.
  float3 matched = reference;
  if (mapped_luminance > 1.e-6f) {
    matched = mapped * (reference_luminance / mapped_luminance);
  }
  float3 shadow_matched = lerp(mapped, matched, weight);
  if (RENODX_TONE_MAP_TYPE == GEARSTACTICS_TONE_MAP_TYPE_VANILLA_PLUS) return shadow_matched;

  // Restore the native contrast and chroma in the SDR midtones. Keep the
  // selected mapper's highlights, including bright colors with low luminance.
  float display_level = max(reference_level, max(mapped.r, max(mapped.g, mapped.b)));
  float midtone_weight = 0.75f * (1.f - weight) * (1.f - smoothstep(0.35f, 1.f, display_level));
  return lerp(shadow_matched, saturate(reference), midtone_weight);
}

// Preserve the native post-tonemap color scale and fade before encoding the
// PQ scene carrier (superior dark-shadow precision vs gamma-2). The fade color
// is in the game's linear reference-white units.
float3 GearsTacticsEncodeSceneCarrier(float3 mapped, float3 color_scale, float4 scene_fade) {
  float peak = GEARSTACTICS_HDR_PEAK_NITS / GEARSTACTICS_HDR_PAPER_WHITE_NITS;
  mapped = max(lerp(mapped * color_scale, scene_fade.rgb, scene_fade.a), 0.f);
  mapped *= min(1.f, peak / max(max(mapped.r, max(mapped.g, mapped.b)), 1.e-6f));
  // Compensate for the native LUT application's 1.05 gain.
  return renodx::color::pq::EncodeSafe(mapped * GEARSTACTICS_HDR_PAPER_WHITE_NITS, 1.f) / 1.05f;
}

// Decode the PQ scene carrier and blend the separate SDR UI in linear nits.
float3 GearsTacticsCompositeHDR(float3 scene_carrier, float4 ui) {
  float3 scene_linear = renodx::color::pq::DecodeSafe(max(scene_carrier, 0.f), 1.f)
      / GEARSTACTICS_HDR_PAPER_WHITE_NITS;
  if (RENODX_GAMMA_CORRECTION == renodx::draw::GAMMA_CORRECTION_GAMMA_2_2) {
    scene_linear = renodx::color::correct::GammaSafe(scene_linear, false, 2.2f);
  } else if (RENODX_GAMMA_CORRECTION == renodx::draw::GAMMA_CORRECTION_GAMMA_2_4) {
    scene_linear = renodx::color::correct::GammaSafe(scene_linear, false, 2.4f);
  }
  float3 scene_nits = max(scene_linear, 0.f) * GEARSTACTICS_HDR_PAPER_WHITE_NITS;
  scene_nits *= min(1.f, GEARSTACTICS_HDR_PEAK_NITS / max(max(scene_nits.r, max(scene_nits.g, scene_nits.b)), 1.e-6f));
  float3 ui_nits = renodx::color::srgb::Decode(saturate(ui.rgb)) * GEARSTACTICS_HDR_UI_NITS;
  float3 composited = lerp(scene_nits, ui_nits, saturate(ui.a));
  float3 bt2020 = max(renodx::color::bt2020::from::BT709(composited), 0.f);
  return renodx::color::pq::EncodeSafe(bt2020, 1.f);
}

#endif  // SRC_GAMES_GEARSTACTICS_COMMON_HLSL_

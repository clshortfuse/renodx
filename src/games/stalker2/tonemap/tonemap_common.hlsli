#ifndef SRC_GAMES_STALKER2_TONEMAP_COMMON_HLSLI_
#define SRC_GAMES_STALKER2_TONEMAP_COMMON_HLSLI_

#include "../lutbuilder/lutbuilderoutput.hlsli"

// Precomputed input where UE5 default ACES filmic curve (slope=0.88, toe=0.55,
// shoulder=0.26, black_clip=0.0, white_clip=0.04) reaches inverse log-slope = 8.0.
static const float UE5_FILMIC_SAFE_STABLE_INPUT = 2.93770087f;

float3 ApplyLiveHDRToneMap(
    float3 raw_scene_bt709,
    float4 lut_sample,
    float output_max_nits,
    float2 pixel_pos) {
  const bool is_decoupled = (lut_sample.w > 0.5f);
  if (!is_decoupled) {
    float3 vanilla_pq = max(0.f, lut_sample.rgb * 1.0499999523162842f);
    if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA) {
      return vanilla_pq;
    }

    float3 vanilla_bt2020 = renodx::color::pq::DecodeSafe(vanilla_pq, 203.f);
    float3 graded_bt709 = renodx::color::bt709::from::BT2020(vanilla_bt2020);
    graded_bt709 *= RENODX_TONE_MAP_EXPOSURE;
    graded_bt709 = ApplyColorTemperatureTint(graded_bt709, CUSTOM_COLOR_TEMPERATURE, CUSTOM_COLOR_TINT);

    const float peak_ratio = RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS;
    renodx::color::grade::Config cg_config = CreateColorGradingConfig();
    cg_config.exposure = 1.f;
    graded_bt709 = ApplyPerChannelTonalGrading(graded_bt709, 0.085f.xxx, cg_config);
    graded_bt709 = ApplyPerChannelSaturation(graded_bt709, peak_ratio.xxx, cg_config);

    float3 bt2020_color = renodx::color::bt2020::from::BT709(graded_bt709);
    bt2020_color = renodx::color::gamut::GamutCompressBT2020(SanitizeGamutInputBT2020(bt2020_color));
    bt2020_color = min(bt2020_color, peak_ratio);
    return renodx::color::pq::EncodeSafe(bt2020_color, RENODX_DIFFUSE_WHITE_NITS);
  }

  float3 graded_bt2020 = renodx::color::pq::DecodeSafe(
      max(0.f, lut_sample.rgb * 1.0499999523162842f),
      100.f);

  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA) {
    float3 graded_ap1 = max(0.f, renodx::color::ap1::from::BT2020(graded_bt2020));
    float3 color_ap0 = mul(renodx::color::AP1_TO_AP0_MAT, graded_ap1 * 1.5f);
    float3 rrt = renodx::tonemap::aces::RRT(color_ap0);
    float peak_nits = (output_max_nits > 100.f) ? output_max_nits : 1000.f;
    float3 odt_ap1_nits = renodx::tonemap::aces::ODT(rrt, 0.0001f, peak_nits, renodx::color::IDENTITY_MAT);
    float3 odt_bt2020_nits = renodx::color::bt2020::from::AP1(max(0.f, odt_ap1_nits));
    return renodx::color::pq::EncodeSafe(max(0.f, odt_bt2020_nits), 1.f);
  }

  float3 graded_bt709 = renodx::color::bt709::from::BT2020(graded_bt2020);
  float3 scene_bt709 = lerp(max(0.f, raw_scene_bt709), graded_bt709, saturate(CUSTOM_LUT_STRENGTH));

  UECbufferConfig cb_config = CreateCbufferConfig(
      0.f,
      0.55f,
      0.26f,
      0.88f,
      0.04f,
      1.f,
      float4(1.f, 1.f, 1.f, 1.f),
      float4(1.f, 1.f, 1.f, 1.f),
      float3(0.f, 1.f, 0.f),
      float4(0.f, 0.f, 0.f, 0.f),
      float3(1.f, 1.f, 1.f),
      0.6f,
      false,
      false);

  const float peak_ratio = RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS;
  float3 output_bt709;

  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_UE_FILMIC) {
    const float ue_filmic_exposure_match = 0.50f;
    float3 scene_ap1 = max(0.f, renodx::color::ap1::from::BT709(scene_bt709)) * ue_filmic_exposure_match;
    float3 tonemapped_ap1;
    ApplyFilmicToneMap(scene_ap1, tonemapped_ap1, cb_config);
    output_bt709 = renodx::color::bt709::from::AP1(tonemapped_ap1);
    float3 mid_gray_ap1;
    ApplyFilmicToneMap((0.18f * ue_filmic_exposure_match).xxx, mid_gray_ap1, cb_config);
    float3 safe_mid_gray_bt709 = renodx::color::bt709::from::AP1(mid_gray_ap1);

    output_bt709 = ApplyColorTemperatureTint(output_bt709, CUSTOM_COLOR_TEMPERATURE, CUSTOM_COLOR_TINT);

    float grading_peak_ratio = (RENODX_GAMMA_CORRECTION != 0.f)
                                   ? ApplyGammaCorrection(peak_ratio.xxx, true, cb_config.ue_bluecorrection).x
                                   : peak_ratio;
    float3 tracked_mid_gray_bt709 = ApplyPostLUTColorGrading(
        safe_mid_gray_bt709,
        safe_mid_gray_bt709,
        grading_peak_ratio,
        cb_config.ue_bluecorrection);
    output_bt709 = ApplyPostLUTColorGrading(
        output_bt709,
        safe_mid_gray_bt709,
        grading_peak_ratio,
        cb_config.ue_bluecorrection);
    safe_mid_gray_bt709 = tracked_mid_gray_bt709;

    float shoulder_peak_ratio = peak_ratio;
    if (RENODX_SAFE_LIMIT_WHITE_CLIP_ENABLED) {
      float safe_inv_peak = lerp(1.f, UE5_FILMIC_SAFE_STABLE_INPUT / max(RENODX_TONE_MAP_EXPOSURE, 1e-6f), BLEND_FACTOR);
      shoulder_peak_ratio = min(peak_ratio, safe_inv_peak);
    }

    float effective_shoulder_peak = (RENODX_GAMMA_CORRECTION != 0.f)
                                        ? ApplyGammaCorrection(shoulder_peak_ratio.xxx, true, cb_config.ue_bluecorrection).x
                                        : shoulder_peak_ratio;

    float default_hue_strength = 0.1f
                                 + 0.075f * saturate(effective_shoulder_peak - 1.f)
                                 + 0.075f * saturate((effective_shoulder_peak - 2.f) / 2.f)
                                 + 0.13f * saturate((effective_shoulder_peak - 4.f) / 3.f)
                                 + 0.32f * saturate((effective_shoulder_peak - 7.f) / 3.f);
    float hue_slider = saturate(RENODX_TONE_MAP_HUE_CORRECTION);
    float hue_strength = lerp(
        default_hue_strength * saturate(hue_slider * 2.f),
        0.7f,
        saturate(hue_slider * 2.f - 1.f));
    output_bt709 = ApplyHueClipEmulationBT709(
        output_bt709,
        hue_strength,
        RENODX_TONE_MAP_HUE_CORRECTION_PEAK == 0.f ? effective_shoulder_peak : RENODX_TONE_MAP_HUE_CORRECTION_PEAK,
        renodx::math::Max(abs(safe_mid_gray_bt709)));
    output_bt709 = DisplayMapByScaling(output_bt709, safe_mid_gray_bt709, effective_shoulder_peak, cb_config.ue_bluecorrection);
    output_bt709 = ApplyGammaCorrection(output_bt709, false, cb_config.ue_bluecorrection);
  } else {
    scene_bt709 = ApplyColorTemperatureTint(scene_bt709, CUSTOM_COLOR_TEMPERATURE, CUSTOM_COLOR_TINT);
    float effective_peak_ratio = (RENODX_GAMMA_CORRECTION != 0.f)
                                     ? ApplyGammaCorrection(peak_ratio.xxx, true, cb_config.ue_bluecorrection).x
                                     : peak_ratio;
    if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PRISM) {
      output_bt709 = ApplyPrismLutbuilderToneMap(scene_bt709, effective_peak_ratio, false);
    } else {
      output_bt709 = ApplyRenoDRTLutbuilderToneMap(scene_bt709, effective_peak_ratio);
    }
    output_bt709 = ApplyGammaCorrection(output_bt709, false, cb_config.ue_bluecorrection);
  }

  float3 bt2020_color = renodx::color::bt2020::from::BT709(output_bt709);
  bt2020_color = renodx::color::gamut::GamutCompressBT2020(SanitizeGamutInputBT2020(bt2020_color));
  bt2020_color = min(bt2020_color, peak_ratio);
  return renodx::color::pq::EncodeSafe(bt2020_color, RENODX_DIFFUSE_WHITE_NITS);
}

#endif  // SRC_GAMES_STALKER2_TONEMAP_COMMON_HLSLI_

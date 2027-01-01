#ifndef INCLUDE_LUTBUILDER_OUTPUT
#define INCLUDE_LUTBUILDER_OUTPUT

#include "../prism.hlsl"
#include "./filmiclutbuilder.hlsli"
#include "./lutbuildercommon.hlsli"

// Encodes static, slider-independent graded linear BT.2020 (1.0 = 100 nits) into PQ with alpha sentinel = 1.0f.
float4 EncodeDecoupledHDRLut(float3 graded_ap1, UECbufferConfig cb_config) {
  float3 graded_bt2020 = max(0.f, renodx::color::bt2020::from::AP1(max(0.f, graded_ap1)));
  if (any(cb_config.ue_colorscale != 1.f) || cb_config.ue_overlaycolor.w > 0.f) {
    float3 graded_bt709 = renodx::color::bt709::from::BT2020(graded_bt2020);
    float3 scaled = cb_config.ue_colorscale * graded_bt709;
    float3 overlaid = lerp(scaled, cb_config.ue_overlaycolor.xyz, saturate(cb_config.ue_overlaycolor.w));
    graded_bt2020 = max(0.f, renodx::color::bt2020::from::BT709(overlaid));
  }
  float3 encoded_pq = renodx::color::pq::EncodeSafe(graded_bt2020, 100.f);
  return float4(encoded_pq / 1.05f, 1.0f);
}

// input: untonemapped AP1 linear and processed BT.709 linear
// output: BT.709 linear
float4 ProcessOutputDevice89(float3 untonemapped_ap1, float3 processed, uint outputdevice, UECbufferConfig cb_config) {
  float3 output = processed;

  if (outputdevice == 8u) {
    float3 linear_output = cb_config.ue_colorscale.xyz * renodx::color::bt709::from::AP1(untonemapped_ap1);
    linear_output = ((cb_config.ue_overlaycolor.xyz - linear_output) * cb_config.ue_overlaycolor.w) + linear_output;
    output = linear_output;
  }
  if (outputdevice == 9u) {
    output = renodx::tonemap::neutwo::PerChannel(processed, 1.f);
  }

  return float4((output / 1.05f), 0.f);
}

// input: BT.709 linear
// output: BT.709 linear
float3 ApplyMappingAndOverlay(float3 color_bt709, UECbufferConfig cb_config) {
  if (!RENODX_NEUTRAL_COLOR_MAPPING) {
    if (RENODX_TONE_MAP_TYPE == 0.f) {
      color_bt709 = ((cb_config.ue_mappingpolynomial.y + cb_config.ue_mappingpolynomial.x * color_bt709)
                     * color_bt709)
                    + cb_config.ue_mappingpolynomial.z;
    } else {
      LUTBridgeState bridge_state;
      float3 mapping_input = PrepareLUTInput(color_bt709, bridge_state);
      float3 mapped = ((cb_config.ue_mappingpolynomial.y + cb_config.ue_mappingpolynomial.x * mapping_input)
                       * mapping_input)
                      + cb_config.ue_mappingpolynomial.z;
      color_bt709 = RestoreLUTOutput(mapped, bridge_state);
    }
  }
  float3 scaled = cb_config.ue_colorscale.xyz * color_bt709;
  float3 output = ((cb_config.ue_overlaycolor.xyz - scaled) * cb_config.ue_overlaycolor.w) + scaled;
  if (cb_config.ue_srgb_only) {
    output = renodx::math::SafePow(output, cb_config.ue_output_exponent);
  }
  return output;
}

float3 ApplyPrismLutbuilderToneMap(float3 untonemapped_bt709, float effective_peak_ratio, bool srgb_only) {
  const float safe_peak = max(effective_peak_ratio, 0.0002f);
  const float safe_anchor_out = min(0.065f, safe_peak - 0.0001f);

  const renodx::tonemap::prism::Config prism_config =
      renodx::tonemap::prism::config::CreateResolved(
          safe_peak,
          0.18f.xxx,
          safe_anchor_out.xxx,
          PRISM_DEFAULT_INSET_LOW,
          PRISM_DEFAULT_INSET_MID,
          PRISM_DEFAULT_INSET_HIGH,
          1.5f,
          renodx::tonemap::prism::CONTRAST_FUNCTION_POW,
          RENODX_TONE_MAP_HIGHLIGHTS,
          RENODX_TONE_MAP_SHADOWS,
          1.25f * RENODX_TONE_MAP_CONTRAST,
          RENODX_TONE_MAP_SATURATION,
          RENODX_TONE_MAP_HIGHLIGHT_SATURATION,
          RENODX_TONE_MAP_ATTENUATION,
          RENODX_TONE_MAP_FLARE,
          RENODX_TONE_MAP_HIGHLIGHT_CONTRAST,
          RENODX_TONE_MAP_SHADOW_CONTRAST,
          100.f,
          renodx::tonemap::prism::SHOUDER_CINFINITY_ROLLOFF,
          srgb_only ? renodx::tonemap::prism::GAMUT_TARGET_BT709 : renodx::tonemap::prism::GAMUT_TARGET_P3,
          true,
          renodx::tonemap::prism::INPUT_GAMUT_BT709);

  return renodx::tonemap::prism::BT709(
      max(0.f, untonemapped_bt709) * RENODX_TONE_MAP_EXPOSURE,
      prism_config);
}

float3 ApplyRenoDRTLutbuilderToneMap(float3 untonemapped_bt709, float effective_peak_ratio) {
  renodx::tonemap::renodrt::Config config = renodx::tonemap::renodrt::config::Create();
  config.nits_peak = max(effective_peak_ratio, 0.01f) * 100.f;
  config.mid_gray_value = 0.18f;
  config.mid_gray_nits = 6.5f;
  config.exposure = RENODX_TONE_MAP_EXPOSURE;
  config.highlights = RENODX_TONE_MAP_HIGHLIGHTS;
  config.shadows = RENODX_TONE_MAP_SHADOWS;
  config.contrast = 1.28f * RENODX_TONE_MAP_CONTRAST;
  config.saturation = RENODX_TONE_MAP_SATURATION;
  config.dechroma = RENODX_TONE_MAP_BLOWOUT;
  config.flare = RENODX_TONE_MAP_FLARE;
  config.blowout = -1.f * (RENODX_TONE_MAP_HIGHLIGHT_SATURATION - 1.f);
  config.hue_correction_strength = RENODX_TONE_MAP_HUE_CORRECTION;
  config.hue_correction_type = renodx::tonemap::renodrt::config::hue_correction_type::INPUT;
  config.hue_correction_method = renodx::tonemap::renodrt::config::hue_correction_method::OKLAB;
  config.tone_map_method = renodx::tonemap::renodrt::config::tone_map_method::DANIELE;
  config.working_color_space = 2.f;
  config.clamp_color_space = 1.f;
  config.clamp_peak = 1.f;
  config.white_clip = 100.f;
  config.scaling_method = renodx::tonemap::renodrt::config::scaling_method::PER_CHANNEL;

  return renodx::tonemap::renodrt::BT709(max(0.f, untonemapped_bt709), config);
}

float4 FinalizeAlternateToneMapOutput(
    float3 untonemapped_ap1,
    float3 lutted_bt709,
    UECbufferConfig cb_config,
    float4 SV_Target,
    uint outputdevice) {
  lutted_bt709 = ApplyColorTemperatureTint(lutted_bt709, CUSTOM_COLOR_TEMPERATURE, CUSTOM_COLOR_TINT);

  const float peak_ratio = cb_config.ue_srgb_only ? 1.f : (RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS);
  float effective_peak_ratio = peak_ratio;
  if (!cb_config.ue_srgb_only && RENODX_GAMMA_CORRECTION != 0.f) {
    effective_peak_ratio = ApplyGammaCorrection(peak_ratio.xxx, true, cb_config.ue_bluecorrection).x;
  }

  float3 tonemapped_bt709;
  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PRISM) {
    tonemapped_bt709 = ApplyPrismLutbuilderToneMap(lutted_bt709, effective_peak_ratio, cb_config.ue_srgb_only);
  } else {
    tonemapped_bt709 = ApplyRenoDRTLutbuilderToneMap(lutted_bt709, effective_peak_ratio);
  }

  tonemapped_bt709 = lerp(min(100.f, lutted_bt709), tonemapped_bt709, saturate(cb_config.ue_tonecurveammount));
  float3 output_bt709 = ApplyMappingAndOverlay(tonemapped_bt709, cb_config);

  if (outputdevice == 8u || outputdevice == 9u) {
    return ProcessOutputDevice89(untonemapped_ap1, output_bt709, outputdevice, cb_config);
  }

  float3 encoded_color;
  if (cb_config.ue_srgb_only) {
    encoded_color = renodx::color::srgb::EncodeSafe(saturate(output_bt709));
  } else {
    output_bt709 = ApplyGammaCorrection(output_bt709, false, cb_config.ue_bluecorrection);
    float3 bt2020_color = renodx::color::bt2020::from::BT709(output_bt709);
    bt2020_color = renodx::color::gamut::GamutCompressBT2020(SanitizeGamutInputBT2020(bt2020_color));
    bt2020_color = min(bt2020_color, peak_ratio);
    encoded_color = renodx::color::pq::EncodeSafe(bt2020_color, RENODX_DIFFUSE_WHITE_NITS);
  }

  return SV_Target = float4(encoded_color / 1.05f, 0.f);
}

// input: untonemapped AP1 linear and processed BT.709 linear
// output: linear BT.709, PQ-encoded BT.2020, or sRGB-encoded BT.709
float4 FinalizeLutbuilderOutput(
    float3 untonemapped_ap1,
    float3 processed_bt709,
    float3 safe_mid_gray_bt709,
    UECbufferConfig cb_config,
    float4 SV_Target,
    uint outputdevice) {
  float3 output_bt709 = ApplyMappingAndOverlay(processed_bt709, cb_config);
  safe_mid_gray_bt709 = ApplyMappingAndOverlay(safe_mid_gray_bt709, cb_config);

  if (RENODX_TONE_MAP_TYPE != 0.f) {
    output_bt709 = ApplyColorTemperatureTint(output_bt709, CUSTOM_COLOR_TEMPERATURE, CUSTOM_COLOR_TINT);
  }

  float peak_ratio = RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS;
  float grading_peak_ratio = peak_ratio;
  if (RENODX_TONE_MAP_TYPE != 0.f && RENODX_GAMMA_CORRECTION != 0.f) {
    grading_peak_ratio = ApplyGammaCorrection(grading_peak_ratio.xxx, true, cb_config.ue_bluecorrection).x;
  }
  if (RENODX_TONE_MAP_TYPE != 0.f) {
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
  }

  bool is_linear = (outputdevice == 8u || outputdevice == 9u);
  if (is_linear) {
    return ProcessOutputDevice89(untonemapped_ap1, output_bt709, outputdevice, cb_config);
  }

  float shoulder_peak_ratio = peak_ratio;
  if (RENODX_TONE_MAP_TYPE != 0.f
      && RENODX_SAFE_LIMIT_WHITE_CLIP_ENABLED) {
    shoulder_peak_ratio = min(peak_ratio, ComputeFilmicSafeInversePeakRatio(cb_config));
  }
  return GenerateOutput(
      output_bt709,
      safe_mid_gray_bt709,
      SV_Target,
      outputdevice,
      cb_config.ue_bluecorrection,
      shoulder_peak_ratio,
      cb_config.ue_srgb_only);
}

// No SDR Lut
float4 ProcessLutbuilder(float3 untonemapped_ap1, UECbufferConfig cb_config, float4 SV_Target, uint outputdevice) {
  const bool is_decoupled_hdr = (!cb_config.ue_srgb_only && outputdevice > 2u && outputdevice != 8u && outputdevice != 9u);
  if (is_decoupled_hdr) {
    return SV_Target = EncodeDecoupledHDRLut(untonemapped_ap1, cb_config);
  }

  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PRISM || RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_RENODRT) {
    float3 base_bt709 = renodx::color::bt709::from::AP1(max(0.f, untonemapped_ap1));
    return FinalizeAlternateToneMapOutput(untonemapped_ap1, base_bt709, cb_config, SV_Target, outputdevice);
  }

  float3 tonemapped_ap1;
  ApplyFilmicToneMap(untonemapped_ap1, tonemapped_ap1, cb_config);
  float3 tonemapped_bt709 = renodx::color::bt709::from::AP1(tonemapped_ap1);
  float3 tracked_mid_gray_bt709 = ComputeFilmicMidGrayBT709(cb_config);
  return FinalizeLutbuilderOutput(untonemapped_ap1, tonemapped_bt709, tracked_mid_gray_bt709, cb_config, SV_Target, outputdevice);
}

// 1 SDR Lut
float4 ProcessLutbuilder(float3 untonemapped_ap1, SamplerState lut_sampler, Texture2D<float4> lut_texture, UECbufferConfig cb_config, float4 SV_Target, uint outputdevice) {
  const bool is_decoupled_hdr = (!cb_config.ue_srgb_only && outputdevice > 2u && outputdevice != 8u && outputdevice != 9u);
  if (is_decoupled_hdr) {
    float3 base_bt709 = renodx::color::bt709::from::AP1(max(0.f, untonemapped_ap1));
    LUTBridgeState bridge_state;
    float3 lut_input = PrepareLUTInput(base_bt709, bridge_state);
    float3 lutted = SampleLUTSRGBInSRGBOut(lut_texture, lut_sampler, lut_input, cb_config, true);
    float3 lutted_bt709 = RestoreLUTOutput(lutted, bridge_state);
    return SV_Target = EncodeDecoupledHDRLut(renodx::color::ap1::from::BT709(lutted_bt709), cb_config);
  }

  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PRISM || RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_RENODRT) {
    float3 base_bt709 = renodx::color::bt709::from::AP1(max(0.f, untonemapped_ap1));
    float3 lutted_bt709;
    SampleLUTUpgradeToneMap(base_bt709, lut_sampler, lut_texture, lutted_bt709.r, lutted_bt709.g, lutted_bt709.b, cb_config);
    return FinalizeAlternateToneMapOutput(untonemapped_ap1, lutted_bt709, cb_config, SV_Target, outputdevice);
  }

  float3 tonemapped_ap1;
  ApplyFilmicToneMap(untonemapped_ap1, tonemapped_ap1, cb_config);
  float3 tonemapped_bt709 = renodx::color::bt709::from::AP1(tonemapped_ap1);

  float3 lutted_bt709;
  SampleLUTUpgradeToneMap(tonemapped_bt709, lut_sampler, lut_texture, lutted_bt709.r, lutted_bt709.g, lutted_bt709.b, cb_config);

  float3 mid_gray_before_lut = ComputeFilmicMidGrayBT709(cb_config);
  float3 tracked_mid_gray_bt709;
  SampleLUTUpgradeToneMap(mid_gray_before_lut, lut_sampler, lut_texture, tracked_mid_gray_bt709.r, tracked_mid_gray_bt709.g, tracked_mid_gray_bt709.b, cb_config);

  return FinalizeLutbuilderOutput(untonemapped_ap1, lutted_bt709, tracked_mid_gray_bt709, cb_config, SV_Target, outputdevice);
}

// 2 SDR Luts
float4 ProcessLutbuilder(float3 untonemapped_ap1, SamplerState lut_sampler1, SamplerState lut_sampler2, Texture2D<float4> lut_texture1, Texture2D<float4> lut_texture2, UECbufferConfig cb_config, float4 SV_Target, uint outputdevice) {
  const bool is_decoupled_hdr = (!cb_config.ue_srgb_only && outputdevice > 2u && outputdevice != 8u && outputdevice != 9u);
  if (is_decoupled_hdr) {
    float3 base_bt709 = renodx::color::bt709::from::AP1(max(0.f, untonemapped_ap1));
    LUTBridgeState bridge_state;
    float3 lut_input = PrepareLUTInput(base_bt709, bridge_state);
    float3 lutted = Sample2LUTSRGBInSRGBOut(lut_texture1, lut_texture2, lut_sampler1, lut_sampler2, lut_input, cb_config, true);
    float3 lutted_bt709 = RestoreLUTOutput(lutted, bridge_state);
    return SV_Target = EncodeDecoupledHDRLut(renodx::color::ap1::from::BT709(lutted_bt709), cb_config);
  }

  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PRISM || RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_RENODRT) {
    float3 base_bt709 = renodx::color::bt709::from::AP1(max(0.f, untonemapped_ap1));
    float3 lutted_bt709;
    Sample2LUTsUpgradeToneMap(base_bt709, lut_sampler1, lut_sampler2, lut_texture1, lut_texture2, lutted_bt709.r, lutted_bt709.g, lutted_bt709.b, cb_config);
    return FinalizeAlternateToneMapOutput(untonemapped_ap1, lutted_bt709, cb_config, SV_Target, outputdevice);
  }

  float3 tonemapped_ap1;
  ApplyFilmicToneMap(untonemapped_ap1, tonemapped_ap1, cb_config);
  float3 tonemapped_bt709 = renodx::color::bt709::from::AP1(tonemapped_ap1);

  float3 lutted_bt709;
  Sample2LUTsUpgradeToneMap(tonemapped_bt709, lut_sampler1, lut_sampler2, lut_texture1, lut_texture2, lutted_bt709.r, lutted_bt709.g, lutted_bt709.b, cb_config);

  float3 mid_gray_before_lut = ComputeFilmicMidGrayBT709(cb_config);
  float3 tracked_mid_gray_bt709;
  Sample2LUTsUpgradeToneMap(mid_gray_before_lut, lut_sampler1, lut_sampler2, lut_texture1, lut_texture2, tracked_mid_gray_bt709.r, tracked_mid_gray_bt709.g, tracked_mid_gray_bt709.b, cb_config);

  return FinalizeLutbuilderOutput(untonemapped_ap1, lutted_bt709, tracked_mid_gray_bt709, cb_config, SV_Target, outputdevice);
}

// 3 SDR Luts
float4 ProcessLutbuilder(float3 untonemapped_ap1, SamplerState lut_sampler1, SamplerState lut_sampler2, SamplerState lut_sampler3, Texture2D<float4> lut_texture1, Texture2D<float4> lut_texture2, Texture2D<float4> lut_texture3, UECbufferConfig cb_config, float4 SV_Target, uint outputdevice) {
  const bool is_decoupled_hdr = (!cb_config.ue_srgb_only && outputdevice > 2u && outputdevice != 8u && outputdevice != 9u);
  if (is_decoupled_hdr) {
    float3 base_bt709 = renodx::color::bt709::from::AP1(max(0.f, untonemapped_ap1));
    LUTBridgeState bridge_state;
    float3 lut_input = PrepareLUTInput(base_bt709, bridge_state);
    float3 lutted = Sample3LUTSRGBInSRGBOut(lut_texture1, lut_texture2, lut_texture3, lut_sampler1, lut_sampler2, lut_sampler3, lut_input, cb_config, true);
    float3 lutted_bt709 = RestoreLUTOutput(lutted, bridge_state);
    return SV_Target = EncodeDecoupledHDRLut(renodx::color::ap1::from::BT709(lutted_bt709), cb_config);
  }

  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PRISM || RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_RENODRT) {
    float3 base_bt709 = renodx::color::bt709::from::AP1(max(0.f, untonemapped_ap1));
    float3 lutted_bt709;
    Sample3LUTsUpgradeToneMap(base_bt709, lut_sampler1, lut_sampler2, lut_sampler3, lut_texture1, lut_texture2, lut_texture3, lutted_bt709.r, lutted_bt709.g, lutted_bt709.b, cb_config);
    return FinalizeAlternateToneMapOutput(untonemapped_ap1, lutted_bt709, cb_config, SV_Target, outputdevice);
  }

  float3 tonemapped_ap1;
  ApplyFilmicToneMap(untonemapped_ap1, tonemapped_ap1, cb_config);
  float3 tonemapped_bt709 = renodx::color::bt709::from::AP1(tonemapped_ap1);

  float3 lutted_bt709;
  Sample3LUTsUpgradeToneMap(tonemapped_bt709, lut_sampler1, lut_sampler2, lut_sampler3, lut_texture1, lut_texture2, lut_texture3, lutted_bt709.r, lutted_bt709.g, lutted_bt709.b, cb_config);

  float3 mid_gray_before_lut = ComputeFilmicMidGrayBT709(cb_config);
  float3 tracked_mid_gray_bt709;
  Sample3LUTsUpgradeToneMap(mid_gray_before_lut, lut_sampler1, lut_sampler2, lut_sampler3, lut_texture1, lut_texture2, lut_texture3, tracked_mid_gray_bt709.r, tracked_mid_gray_bt709.g, tracked_mid_gray_bt709.b, cb_config);

  return FinalizeLutbuilderOutput(untonemapped_ap1, lutted_bt709, tracked_mid_gray_bt709, cb_config, SV_Target, outputdevice);
}

// 4 SDR Luts
float4 ProcessLutbuilder(float3 untonemapped_ap1, SamplerState lut_sampler1, SamplerState lut_sampler2, SamplerState lut_sampler3, SamplerState lut_sampler4, Texture2D<float4> lut_texture1, Texture2D<float4> lut_texture2, Texture2D<float4> lut_texture3, Texture2D<float4> lut_texture4, UECbufferConfig cb_config, float4 SV_Target, uint outputdevice) {
  const bool is_decoupled_hdr = (!cb_config.ue_srgb_only && outputdevice > 2u && outputdevice != 8u && outputdevice != 9u);
  if (is_decoupled_hdr) {
    float3 base_bt709 = renodx::color::bt709::from::AP1(max(0.f, untonemapped_ap1));
    LUTBridgeState bridge_state;
    float3 lut_input = PrepareLUTInput(base_bt709, bridge_state);
    float3 lutted = Sample4LUTSRGBInSRGBOut(lut_texture1, lut_texture2, lut_texture3, lut_texture4, lut_sampler1, lut_sampler2, lut_sampler3, lut_sampler4, lut_input, cb_config, true);
    float3 lutted_bt709 = RestoreLUTOutput(lutted, bridge_state);
    return SV_Target = EncodeDecoupledHDRLut(renodx::color::ap1::from::BT709(lutted_bt709), cb_config);
  }

  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_PRISM || RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_RENODRT) {
    float3 base_bt709 = renodx::color::bt709::from::AP1(max(0.f, untonemapped_ap1));
    float3 lutted_bt709;
    Sample4LUTsUpgradeToneMap(base_bt709, lut_sampler1, lut_sampler2, lut_sampler3, lut_sampler4, lut_texture1, lut_texture2, lut_texture3, lut_texture4, lutted_bt709.r, lutted_bt709.g, lutted_bt709.b, cb_config);
    return FinalizeAlternateToneMapOutput(untonemapped_ap1, lutted_bt709, cb_config, SV_Target, outputdevice);
  }

  float3 tonemapped_ap1;
  ApplyFilmicToneMap(untonemapped_ap1, tonemapped_ap1, cb_config);
  float3 tonemapped_bt709 = renodx::color::bt709::from::AP1(tonemapped_ap1);

  float3 lutted_bt709;
  Sample4LUTsUpgradeToneMap(tonemapped_bt709, lut_sampler1, lut_sampler2, lut_sampler3, lut_sampler4, lut_texture1, lut_texture2, lut_texture3, lut_texture4, lutted_bt709.r, lutted_bt709.g, lutted_bt709.b, cb_config);

  float3 mid_gray_before_lut = ComputeFilmicMidGrayBT709(cb_config);
  float3 tracked_mid_gray_bt709;
  Sample4LUTsUpgradeToneMap(mid_gray_before_lut, lut_sampler1, lut_sampler2, lut_sampler3, lut_sampler4, lut_texture1, lut_texture2, lut_texture3, lut_texture4, tracked_mid_gray_bt709.r, tracked_mid_gray_bt709.g, tracked_mid_gray_bt709.b, cb_config);

  return FinalizeLutbuilderOutput(untonemapped_ap1, lutted_bt709, tracked_mid_gray_bt709, cb_config, SV_Target, outputdevice);
}

#endif  // INCLUDE_LUTBUILDER_OUTPUT

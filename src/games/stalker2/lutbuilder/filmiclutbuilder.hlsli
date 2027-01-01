#ifndef INCLUDE_FILMIC_LUTBUILDER
#define INCLUDE_FILMIC_LUTBUILDER

#include "./filmtonemap.hlsli"
#include "./lutbuildercommon.hlsli"

// Tonemap to 1 using N2 Max Channel
float3 MaxChTonemapToOne(float3 color) {
  return renodx::tonemap::neutwo::MaxChannel(color);
}

// Create cbuffer struct

struct UECbufferConfig {
  // Filmic paramaters
  float ue_filmblackclip;
  float ue_filmtoe;
  float ue_filmshoulder;
  float ue_filmslope;
  float ue_filmwhiteclip;
  float ue_tonecurveammount;
  // "SDR Luts"
  float4 ue_lutweights[2];
  // "etc"
  float3 ue_mappingpolynomial;
  float4 ue_overlaycolor;
  float3 ue_colorscale;
  float ue_bluecorrection;
  bool ue_haslut;
  bool ue_srgb_only;
  float ue_output_exponent;
};

// // Config builder

UECbufferConfig CreateCbufferConfig(
    float ue_filmblackclip = 1.f,
    float ue_filmtoe = 1.f,
    float ue_filmshoulder = 1.f,
    float ue_filmslope = 1.f,
    float ue_filmwhiteclip = 1.f,
    float ue_tonecurveammount = 1.f,
    // float4 ue_lutweights[2], Doesn't work
    float4 ue_lutweights0 = float4(1.0, 1.0, 1.0, 1.0),  // First member of LutWeights[2] array
    float4 ue_lutweights1 = float4(1.0, 1.0, 1.0, 1.0),  // Second member of LutWeights[2] array
    float3 ue_mappingpolynomail = 1.f,
    float4 ue_overlaycolor = 1.f,
    float3 ue_colorscale = 1.f,
    float ue_bluecorrection = 1.f,
    bool ue_haslut = false,
    bool ue_srgb_only = false,
    float ue_output_exponent = 1.f / 2.2f) {
  UECbufferConfig cb_config;
  cb_config.ue_filmblackclip = ue_filmblackclip;
  cb_config.ue_filmtoe = ue_filmtoe;
  cb_config.ue_filmshoulder = ue_filmshoulder;
  cb_config.ue_filmslope = ue_filmslope;
  cb_config.ue_filmwhiteclip = ue_filmwhiteclip;
  cb_config.ue_tonecurveammount = ue_tonecurveammount;
  cb_config.ue_lutweights[0] = ue_lutweights0;
  cb_config.ue_lutweights[1] = ue_lutweights1;
  cb_config.ue_mappingpolynomial = ue_mappingpolynomail;
  cb_config.ue_overlaycolor = ue_overlaycolor;
  cb_config.ue_colorscale = ue_colorscale;
  cb_config.ue_bluecorrection = ue_bluecorrection;
  cb_config.ue_haslut = ue_haslut;
  cb_config.ue_srgb_only = ue_srgb_only;
  cb_config.ue_output_exponent = ue_output_exponent;

  return cb_config;
}

float3 ApplyACESRRTAndODT(float3 untonemapped_ap1) {
  untonemapped_ap1 *= 1.5f;
  untonemapped_ap1 = renodx::tonemap::aces::RRT(mul(renodx::color::AP1_TO_AP0_MAT, untonemapped_ap1));

  const float ACES_MID = 0.1f;
  const float ACES_MIN = 0.0001f;
  float aces_min = ACES_MIN / RENODX_DIFFUSE_WHITE_NITS;
  float aces_max = (RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS);

  if (RENODX_GAMMA_CORRECTION != 0.f) {
    aces_max = renodx::color::correct::Gamma(aces_max, true);
    aces_min = renodx::color::correct::Gamma(aces_min, true);
  }

  float3 tonemapped_ap1 = renodx::tonemap::aces::ODT(untonemapped_ap1, aces_min * 48.f, aces_max * 48.f, renodx::color::IDENTITY_MAT) / 48.f;

  return tonemapped_ap1;
}

// input: blue-corrected AP1 linear
// output: blue-corrected AP1 linear
float3 ApplyPostToneMapDesaturation(float3 tonemapped_blue_corrected_ap1) {
  float grayscale = renodx::color::y::from::AP1(tonemapped_blue_corrected_ap1);
  return max(0.f, lerp(grayscale, tonemapped_blue_corrected_ap1, 0.93f));
}

// input: white-normalized LMS linear
// output: white-normalized LMS linear
float3 ApplyToneMapDesaturationLMS(float3 tonemapped_lms_normalized, float strength = 0.93f) {
  float yf_white = renodx::color::yf::from::LMS(RENODX_BT709_LMS_WHITE);

  float yf = renodx::color::yf::from::LMS(tonemapped_lms_normalized * RENODX_BT709_LMS_WHITE);

  float grayscale = renodx::math::DivideSafe(yf, yf_white, 0.f);

  return max(0.f, lerp(grayscale, tonemapped_lms_normalized, strength));
}

// input/output: same linear working space
float3 LerpToneMapStrength(float3 tonemapped, float3 pre_tonemap, UECbufferConfig cb_config) {
  pre_tonemap = min(100.f, pre_tonemap);  // prevents artifacts during night vision in Robocop
  return lerp(pre_tonemap, tonemapped, saturate(cb_config.ue_tonecurveammount));
}

// input: AP1 linear
// output: blue-corrected AP1 linear
float3 PrepareFilmicInputAP1Path(float3 untonemapped_ap1, UECbufferConfig cb_config) {
  return ApplyBlueCorrectionPre(untonemapped_ap1, cb_config.ue_bluecorrection);
}

// input: AP1 linear
// output: white-normalized LMS linear
float3 PrepareFilmicInputLMSPath(float3 untonemapped_ap1) {
  float3 untonemapped_lms_normalized =
      renodx::color::lms::from::AP1(untonemapped_ap1) / RENODX_BT709_LMS_WHITE;
  return ApplyToneMapDesaturationLMS(untonemapped_lms_normalized, 0.96f);
}

// input: AP1 linear
// output: AP1 linear
void ApplyFilmicToneMap(
    float3 untonemapped_ap1,
    inout float3 tonemapped_ap1,
    UECbufferConfig cb_config) {
  untonemapped_ap1 = max(0.f, untonemapped_ap1);  // Clamp input from lutbuilder just to be safe / potentially catch NaNs
  if (RENODX_TONE_MAP_TYPE != 0.f) {
    untonemapped_ap1 *= RENODX_TONE_MAP_EXPOSURE;
  }
  if (RENODX_TONE_MAP_TYPE != 0.f && (OVERRIDE_BLACK_CLIP == 1.f || (OVERRIDE_BLACK_CLIP == 2.f && cb_config.ue_filmblackclip > 0.f))) {
    cb_config.ue_filmblackclip = 0.f;
  }

  if (RENODX_TONE_MAP_TYPE != 0.f && RENODX_TONE_MAP_SCALING == RENODX_TONE_MAP_SCALING_LMS) {
    float3 untonemapped_lms_normalized = PrepareFilmicInputLMSPath(untonemapped_ap1);
    unrealengine::filmtonemap::Config filmic_params =
        unrealengine::filmtonemap::config::Create(
            cb_config.ue_filmslope,
            cb_config.ue_filmtoe,
            cb_config.ue_filmshoulder,
            cb_config.ue_filmblackclip,
            cb_config.ue_filmwhiteclip);
    float3 tonemapped_lms_normalized = ApplyExtendedToneCurveLMS(
        untonemapped_lms_normalized,
        filmic_params);
    tonemapped_lms_normalized = ApplyToneMapDesaturationLMS(
        tonemapped_lms_normalized,
        0.93f);
    tonemapped_lms_normalized = LerpToneMapStrength(
        tonemapped_lms_normalized,
        untonemapped_lms_normalized,
        cb_config);
    tonemapped_ap1 = renodx::color::ap1::from::LMS(
        max(0.f, tonemapped_lms_normalized) * RENODX_BT709_LMS_WHITE);
    return;
  }

  float3 untonemapped_blue_corrected_ap1;
  if (RENODX_TONE_MAP_TYPE == 0.f) {
    untonemapped_blue_corrected_ap1 = ApplyBlueCorrectionPre(untonemapped_ap1, cb_config.ue_bluecorrection);
  } else {
    untonemapped_blue_corrected_ap1 = PrepareFilmicInputAP1Path(untonemapped_ap1, cb_config);
  }

  // Vanilla+ and UE Filmic
  float3 untonemapped_rrt_blue_corrected_ap1 = renodx::tonemap::aces::RRT(
      mul(renodx::color::AP1_TO_AP0_MAT, untonemapped_blue_corrected_ap1));

  float3 tonemapped_blue_corrected_ap1;

  if (RENODX_TONE_MAP_TYPE == 0.f) {
    tonemapped_blue_corrected_ap1 =
        unrealengine::filmtonemap::ApplyToneCurve(untonemapped_rrt_blue_corrected_ap1, cb_config.ue_filmslope, cb_config.ue_filmtoe, cb_config.ue_filmshoulder, cb_config.ue_filmblackclip, cb_config.ue_filmwhiteclip);
  } else {
    tonemapped_blue_corrected_ap1 =
        ApplyToneCurveExtended(untonemapped_rrt_blue_corrected_ap1, cb_config.ue_bluecorrection, cb_config.ue_filmslope, cb_config.ue_filmtoe, cb_config.ue_filmshoulder, cb_config.ue_filmblackclip, cb_config.ue_filmwhiteclip);
  }

  tonemapped_blue_corrected_ap1 = ApplyPostToneMapDesaturation(tonemapped_blue_corrected_ap1);
  tonemapped_blue_corrected_ap1 = LerpToneMapStrength(tonemapped_blue_corrected_ap1, untonemapped_blue_corrected_ap1, cb_config);
  tonemapped_ap1 = ApplyBlueCorrectionPost(tonemapped_blue_corrected_ap1, cb_config.ue_bluecorrection);
  tonemapped_ap1 = max(0, tonemapped_ap1);

  // Moved to GenerateOutput
  // if (RENODX_TONE_MAP_TYPE != 0.f) {
  //   tonemapped_ap1 = ApplySaturationBlowoutHueCorrectionHighlightSaturationAP1(tonemapped_ap1, hue_reference_color, y, cg_config, RENODX_TONE_MAP_HUE_CORRECTION_TYPE);
  // }

  return;
}

// Track the actual UE filmic output corresponding to a scene-linear mid-gray input.
float3 ComputeFilmicMidGrayBT709(UECbufferConfig cb_config) {
  float3 mid_gray_ap1;
  ApplyFilmicToneMap(0.18f.xxx, mid_gray_ap1, cb_config);
  return renodx::color::bt709::from::AP1(mid_gray_ap1);
}

// Returns the largest selected-peak-relative input for which inverting the UE Filmic shoulder remains stable.
float ComputeFilmicSafeInversePeakRatio(
    UECbufferConfig cb_config) {
  unrealengine::filmtonemap::Config filmic_params =
      unrealengine::filmtonemap::config::Create(
          cb_config.ue_filmslope,
          cb_config.ue_filmtoe,
          cb_config.ue_filmshoulder,
          0.f,
          cb_config.ue_filmwhiteclip);

  // The inverse log-slope tends toward infinity as the vanilla shoulder approaches its white clip.
  const float maximum_inverse_log_slope = 8.f;
  const float maximum_probe_ratio = 256.f;
  const uint sample_count = 16u;
  const float probe_log_peak_ratio = log2(maximum_probe_ratio);
  float stable_log_peak_ratio = 0.f;
  float unstable_log_peak_ratio = probe_log_peak_ratio;
  bool found_unstable = false;

  [loop]
  for (uint sample_index = 1u; sample_index <= sample_count; ++sample_index) {
    float sample_t = (float)sample_index / (float)sample_count;
    float sample_log_input = sample_t * probe_log_peak_ratio;
    float sample_input = exp2(sample_log_input) * max(RENODX_TONE_MAP_EXPOSURE, 1e-6f);
    float sample_output = max(
      unrealengine::filmtonemap::ApplyToneCurve(sample_input, filmic_params),
      1e-6f);
    float sample_slope = max(
      unrealengine::filmtonemap::extended::ComputeFilmicSlopeAtInput(
        filmic_params,
        sample_input),
      1e-6f);
    float inverse_log_slope = sample_output / max(sample_input * sample_slope, 1e-6f);

    if (inverse_log_slope <= maximum_inverse_log_slope) {
      stable_log_peak_ratio = sample_log_input;
    } else {
      unstable_log_peak_ratio = sample_log_input;
      found_unstable = true;
      break;
    }
  }

  if (!found_unstable) return maximum_probe_ratio;

  [loop]
  for (uint iteration = 0u; iteration < 8u; ++iteration) {
    float sample_log_input = (stable_log_peak_ratio + unstable_log_peak_ratio) * 0.5f;
    float sample_input = exp2(sample_log_input) * max(RENODX_TONE_MAP_EXPOSURE, 1e-6f);
    float sample_output = max(
      unrealengine::filmtonemap::ApplyToneCurve(sample_input, filmic_params),
      1e-6f);
    float sample_slope = max(
      unrealengine::filmtonemap::extended::ComputeFilmicSlopeAtInput(
        filmic_params,
        sample_input),
      1e-6f);
    float inverse_log_slope = sample_output / max(sample_input * sample_slope, 1e-6f);

    if (inverse_log_slope <= maximum_inverse_log_slope) {
      stable_log_peak_ratio = sample_log_input;
    } else {
      unstable_log_peak_ratio = sample_log_input;
    }
  }

  return lerp(1.f, exp2(stable_log_peak_ratio), BLEND_FACTOR);
}

// SDR Luts
// #if 1

renodx::lut::Config CreateSRGBInSRGBOutLUTConfig() {
  renodx::lut::Config lut_config = renodx::lut::config::Create();
  lut_config.scaling = CUSTOM_LUT_SCALING;
  lut_config.type_input = renodx::lut::config::type::SRGB;
  lut_config.type_output = renodx::lut::config::type::SRGB;
  lut_config.recolor = 0.f;
  lut_config.max_channel = 0.f;
  lut_config.gamut_compress = 0.f;
  return lut_config;
}

float3 CompensateHuePreservingLUTBlackRaise(
    float3 graded,
    float3 source,
    float3 grading_zero_output,
    float half_weight_stops) {
  // Split the grading output at zero into a shared RGB offset and its unequal-channel residual.
  const float common_offset = max(renodx::math::Min(grading_zero_output), 0.f);
  const float3 channel_residual = grading_zero_output - common_offset;

  // Express the relative linear-light RMS source level in units of the chosen half-weight level.
  const float source_magnitude = sqrt(dot(source, source) / 3.f);
  const float source_to_common_offset = renodx::math::DivideSafe(source_magnitude, common_offset, 0.f);
  const float source_half_weight_units = source_to_common_offset * exp2(half_weight_stops);
  // Approximate exp2(-x), matching x = 0, 1, and 2 exactly at weights 1, 1/2, and 1/4.
  const float source_release_denominator = 1.f + 0.5f * source_half_weight_units * (1.f + source_half_weight_units);

  // Reduce compensation when the zero-input output contains unequal-channel structure; never subtract that residual.
  const float common_offset_squared_magnitude = 3.f * common_offset * common_offset;
  const float compensation_weight = renodx::math::DivideSafe(
      common_offset_squared_magnitude,
      source_release_denominator
          * (common_offset_squared_magnitude + dot(channel_residual, channel_residual)),
      0.f);

  //compensation_weight = lerp(1.f, compensation_weight, 0.f);

  // Subtract one bounded scalar, preserving channel differences and keeping every channel at or above its source.
  const float removable_common_offset = max(renodx::math::Min(graded - source), 0.f);
  const float offset_compensation = min(common_offset * compensation_weight, removable_common_offset);

  return graded - offset_compensation;
}

float3 CompensateColorRestoringLUTBlackRaise(
    float3 graded,
    float3 source,
    float3 grading_zero_output) {
  const float3 channel_offset = max(grading_zero_output, 0.f);

  // Remove each channel's full zero-input offset, while keeping every channel at or above its source.
  const float3 removable_channel_offset = max(graded - source, 0.f);
  const float3 offset_compensation = min(channel_offset, removable_channel_offset);

  return graded - offset_compensation;
}

float3 ApplyHuePreservingLUTScaling(
    float3 graded,
    float3 source,
    float3 grading_zero_output,
    float strength,
    float blue_correction,
    bool static_lut = false) {
  float3 graded_for_scaling = graded;
  float3 source_for_scaling = source;
  float3 grading_zero_output_for_scaling = grading_zero_output;

  if (!static_lut && RENODX_GAMMA_CORRECTION != 0.f) {
    graded_for_scaling = ApplyGammaCorrection(graded_for_scaling, false, blue_correction);
    source_for_scaling = ApplyGammaCorrection(source_for_scaling, false, blue_correction);
    grading_zero_output_for_scaling = ApplyGammaCorrection(
        grading_zero_output_for_scaling,
        false,
        blue_correction);
  }

  float3 compensated = CompensateHuePreservingLUTBlackRaise(
      graded_for_scaling,
      source_for_scaling,
      grading_zero_output_for_scaling,
      1.f);

  if (!static_lut && RENODX_GAMMA_CORRECTION != 0.f) {
    compensated = ApplyGammaCorrection(compensated, true, blue_correction);
  }

  return lerp(graded, compensated, saturate(static_lut ? 1.f : strength));
}

float3 ApplyColorRestoringLUTScaling(
    float3 graded,
    float3 source,
    float3 grading_zero_output,
    float strength,
    float blue_correction) {
  float3 graded_for_scaling = graded;
  float3 source_for_scaling = source;
  float3 grading_zero_output_for_scaling = grading_zero_output;

  if (RENODX_GAMMA_CORRECTION != 0.f) {
    graded_for_scaling = ApplyGammaCorrection(graded_for_scaling, false, blue_correction);
    source_for_scaling = ApplyGammaCorrection(source_for_scaling, false, blue_correction);
    grading_zero_output_for_scaling = ApplyGammaCorrection(
        grading_zero_output_for_scaling,
        false,
        blue_correction);
  }

  float3 compensated = CompensateColorRestoringLUTBlackRaise(
      graded_for_scaling,
      source_for_scaling,
      grading_zero_output_for_scaling);

  if (RENODX_GAMMA_CORRECTION != 0.f) {
    compensated = ApplyGammaCorrection(compensated, true, blue_correction);
  }

  return lerp(graded, compensated, saturate(strength));
}

struct LUTBridgeState {
  float3 adaptive_state_lms;
  float gamut_compression_scale;
  float max_channel_scale;
};

// input: BT.709 linear
// output: compressed BT.709 linear
float3 PrepareLUTInput(float3 color_bt709, out LUTBridgeState state) {
  state.adaptive_state_lms = renodx::color::lms::from::BT709(0.18f.xxx);
  state.gamut_compression_scale = 1.f;

  if (CUSTOM_LUT_GAMUT_RESTORATION != 0.f) {
    color_bt709 = SanitizeGamutInputBT709(color_bt709);
    if (CUSTOM_LUT_GAMUT_COMPRESSION_METHOD == 0.f) {
      const float mid_gray_gamma = log(1.f / pow(10.f, 0.75f)) / log(0.5f);
      float3 encoded = renodx::color::gamma::EncodeSafe(color_bt709, mid_gray_gamma);
      float encoded_gray = renodx::color::gamma::Encode(
          renodx::color::y::from::BT709(color_bt709),
          mid_gray_gamma);
      state.gamut_compression_scale = renodx::color::correct::ComputeGamutCompressionScale(
          encoded,
          encoded_gray);
      color_bt709 = renodx::color::gamma::DecodeSafe(
          renodx::color::correct::GamutCompress(
              encoded,
              encoded_gray,
              state.gamut_compression_scale),
          mid_gray_gamma);
    } else {
      state.gamut_compression_scale = renodx::color::gamut::ComputeGamutCompressionScaleBT709AdaptiveD65(
          color_bt709,
          state.adaptive_state_lms,
          1.f);
      color_bt709 = renodx::color::gamut::GamutCompressBT709AdaptiveD65(
          color_bt709,
          state.adaptive_state_lms,
          state.gamut_compression_scale);
    }
  }

  state.max_channel_scale = renodx::tonemap::neutwo::ComputeMaxChannelScale(color_bt709);
  return color_bt709 * state.max_channel_scale;
}

// input: compressed BT.709 linear
// output: restored BT.709 linear
float3 RestoreLUTOutput(float3 color_bt709, LUTBridgeState state) {
  color_bt709 = renodx::math::DivideSafe(
      color_bt709,
      state.max_channel_scale.xxx,
      color_bt709);
  if (CUSTOM_LUT_GAMUT_RESTORATION == 0.f) return color_bt709;

  if (CUSTOM_LUT_GAMUT_COMPRESSION_METHOD == 0.f) {
    const float mid_gray_gamma = log(1.f / pow(10.f, 0.75f)) / log(0.5f);
    float3 encoded = renodx::color::gamma::EncodeSafe(color_bt709, mid_gray_gamma);
    float encoded_gray = renodx::color::gamma::Encode(
        renodx::color::y::from::BT709(color_bt709),
        mid_gray_gamma);
    return renodx::color::gamma::DecodeSafe(
        renodx::color::correct::GamutDecompress(
            encoded,
            encoded_gray,
            state.gamut_compression_scale),
        mid_gray_gamma);
  }

  return renodx::color::gamut::GamutDecompressBT709AdaptiveD65(
      color_bt709,
      state.adaptive_state_lms,
      state.gamut_compression_scale);
}

// single LUT
// input: BT.709 sRGB encoded
// output: BT.709 sRGB encoded
float3 SamplePacked1DLut(
    float3 color_srgb,
    SamplerState lut_sampler,
    Texture2D<float4> lut_texture,
    UECbufferConfig cb_config) {
  color_srgb = saturate(color_srgb);

  float _952 = (color_srgb.g * 0.9375f) + 0.03125f;
  float _959 = color_srgb.b * 15.0f;
  float _960 = floor(_959);
  float _961 = _959 - _960;
  float _963 = (((color_srgb.r * 0.9375f) + 0.03125f) + _960) * 0.0625f;
  // float4 _966 = lut_texture.Sample(lut_sampler, float2(_963, _952));
  // float4 _973 = lut_texture.Sample(lut_sampler, float2((_963 + 0.0625f), _952));
  float4 _966 = lut_texture.SampleLevel(lut_sampler, float2(_963, _952), 0.f);
  float4 _973 = lut_texture.SampleLevel(lut_sampler, float2((_963 + 0.0625f), _952), 0.f);
  float _992 = (((lerp(_966.x, _973.x, _961)) * (cb_config.ue_lutweights[0].y)) + ((cb_config.ue_lutweights[0].x) * color_srgb.r));
  float _993 = (((lerp(_966.y, _973.y, _961)) * (cb_config.ue_lutweights[0].y)) + ((cb_config.ue_lutweights[0].x) * color_srgb.g));
  float _994 = (((lerp(_966.z, _973.z, _961)) * (cb_config.ue_lutweights[0].y)) + ((cb_config.ue_lutweights[0].x) * color_srgb.b));

  float3 lutted_srgb = float3(_992, _993, _994);

  return lutted_srgb;
}

// input: BT.709 linear
// output: BT.709 linear
float3 SampleLUTSRGBInSRGBOut(Texture2D<float4> lut_texture, SamplerState lut_sampler, float3 color_input, UECbufferConfig cb_config, bool static_lut = false) {
  renodx::lut::Config lut_config = CreateSRGBInSRGBOutLUTConfig();
  if (static_lut) {
    lut_config.scaling = 1.f;
  }

  float3 lut_input_color = renodx::lut::ConvertInput(color_input, lut_config);
  float3 lut_output_color = SamplePacked1DLut(lut_input_color, lut_sampler, lut_texture, cb_config);
  float3 color_output = renodx::lut::LinearOutput(lut_output_color, lut_config);

  [branch]
  if (lut_config.scaling != 0.f) {
    float3 lut_black = SamplePacked1DLut(float3(0, 0, 0), lut_sampler, lut_texture, cb_config);
    float3 lut_black_linear = renodx::lut::LinearOutput(lut_black, lut_config);
    float lut_black_y = max(0, renodx::color::y::from::BT709(lut_black_linear));
    if (lut_black_y > 0.f) {
      if (static_lut || CUSTOM_LUT_SCALING_METHOD == CUSTOM_LUT_SCALING_METHOD_HUE_PRESERVING) {
        color_output = ApplyHuePreservingLUTScaling(
            color_output,
            color_input,
            lut_black_linear,
            lut_config.scaling,
            cb_config.ue_bluecorrection,
            static_lut);
        return color_output;
      }
      if (CUSTOM_LUT_SCALING_METHOD == CUSTOM_LUT_SCALING_METHOD_COLOR_RESTORING) {
        color_output = ApplyColorRestoringLUTScaling(
            color_output,
            color_input,
            lut_black_linear,
            lut_config.scaling,
            cb_config.ue_bluecorrection);
        return color_output;
      }

    }
  } else {
  }

  return color_output;
}

// input: BT.709 linear
// output: BT.709 linear
float3 ApplyVanillaLUT(float3 color_lut_input, float3 lutted_srgb) {
  return lerp(
      color_lut_input,
      renodx::color::srgb::DecodeSafe(lutted_srgb),
      saturate(CUSTOM_LUT_STRENGTH));
}

void SampleLUTUpgradeToneMap(float3 color_lut_input, SamplerState lut_sampler, Texture2D<float4> lut_texture, inout float output_r, inout float output_g, inout float output_b, UECbufferConfig cb_config) {
  float3 color_output = color_lut_input;
  if (RENODX_TONE_MAP_TYPE == 0.f) {
    float3 color_srgb = renodx::color::srgb::EncodeSafe(color_lut_input);
    float3 lutted_srgb = SamplePacked1DLut(color_srgb, lut_sampler, lut_texture, cb_config);
    color_output = ApplyVanillaLUT(color_lut_input, lutted_srgb);
  } else {
    LUTBridgeState bridge_state;
    float3 lut_input = PrepareLUTInput(color_lut_input, bridge_state);
    float3 lutted = SampleLUTSRGBInSRGBOut(lut_texture, lut_sampler, lut_input, cb_config);
    color_output = lerp(
        color_lut_input,
        RestoreLUTOutput(lutted, bridge_state),
        saturate(CUSTOM_LUT_STRENGTH));

  }

  output_r = color_output.r;
  output_g = color_output.g;
  output_b = color_output.b;
}

// blending 2 LUTs
// input: BT.709 sRGB encoded
// output: BT.709 sRGB encoded
float3 Sample2Packed1DLuts(
    float3 color_srgb,
    SamplerState lut_sampler1,
    SamplerState lut_sampler2,
    Texture2D<float4> lut_texture1,
    Texture2D<float4> lut_texture2,
    UECbufferConfig cb_config) {
  color_srgb = saturate(color_srgb);

  float _928 = color_srgb.r;
  float _939 = color_srgb.g;
  float _950 = color_srgb.b;

  float _954 = (_939 * 0.9375f) + 0.03125f;
  float _961 = _950 * 15.0f;
  float _962 = floor(_961);
  float _963 = _961 - _962;
  float _965 = (_962 + ((_928 * 0.9375f) + 0.03125f)) * 0.0625f;
  // float4 _968 = lut_texture1.Sample(lut_sampler1, float2(_965, _954));
  float4 _968 = lut_texture1.SampleLevel(lut_sampler1, float2(_965, _954), 0.f);
  float _972 = _965 + 0.0625f;
  // float4 _975 = lut_texture1.Sample(lut_sampler1, float2(_972, _954));
  float4 _975 = lut_texture1.SampleLevel(lut_sampler1, float2(_972, _954), 0.f);
  // float4 _998 = lut_texture2.Sample(lut_sampler2, float2(_965, _954));
  float4 _998 = lut_texture2.SampleLevel(lut_sampler2, float2(_965, _954), 0.f);
  // float4 _1004 = lut_texture2.Sample(lut_sampler2, float2(_972, _954));
  float4 _1004 = lut_texture2.SampleLevel(lut_sampler2, float2(_972, _954), 0.f);
  float _1023 = ((((lerp(_968.x, _975.x, _963)) * (cb_config.ue_lutweights[0].y)) + ((cb_config.ue_lutweights[0].x) * _928)) + ((lerp(_998.x, _1004.x, _963)) * (cb_config.ue_lutweights[0].z)));
  float _1024 = ((((lerp(_968.y, _975.y, _963)) * (cb_config.ue_lutweights[0].y)) + ((cb_config.ue_lutweights[0].x) * _939)) + ((lerp(_998.y, _1004.y, _963)) * (cb_config.ue_lutweights[0].z)));
  float _1025 = ((((lerp(_968.z, _975.z, _963)) * (cb_config.ue_lutweights[0].y)) + ((cb_config.ue_lutweights[0].x) * _950)) + ((lerp(_998.z, _1004.z, _963)) * (cb_config.ue_lutweights[0].z)));

  float3 lutted_srgb = float3(_1023, _1024, _1025);

  return lutted_srgb;
}

// input: BT.709 linear
// output: BT.709 linear
float3 Sample2LUTSRGBInSRGBOut(Texture2D<float4> lut_texture1, Texture2D<float4> lut_texture2, SamplerState lut_sampler1, SamplerState lut_sampler2, float3 color_input, UECbufferConfig cb_config, bool static_lut = false) {
  renodx::lut::Config lut_config = CreateSRGBInSRGBOutLUTConfig();
  if (static_lut) {
    lut_config.scaling = 1.f;
  }

  float3 lut_input_color = renodx::lut::ConvertInput(color_input, lut_config);
  float3 lut_output_color = Sample2Packed1DLuts(lut_input_color, lut_sampler1, lut_sampler2, lut_texture1, lut_texture2, cb_config);
  float3 color_output = renodx::lut::LinearOutput(lut_output_color, lut_config);

  [branch]
  if (lut_config.scaling != 0.f) {
    float3 lut_black = Sample2Packed1DLuts(float3(0, 0, 0), lut_sampler1, lut_sampler2, lut_texture1, lut_texture2, cb_config);
    float3 lut_black_linear = renodx::lut::LinearOutput(lut_black, lut_config);
    float lut_black_y = max(0, renodx::color::y::from::BT709(lut_black_linear));
    if (lut_black_y > 0.f) {
      if (static_lut || CUSTOM_LUT_SCALING_METHOD == CUSTOM_LUT_SCALING_METHOD_HUE_PRESERVING) {
        color_output = ApplyHuePreservingLUTScaling(
            color_output,
            color_input,
            lut_black_linear,
            lut_config.scaling,
            cb_config.ue_bluecorrection,
            static_lut);
        return color_output;
      }
      if (CUSTOM_LUT_SCALING_METHOD == CUSTOM_LUT_SCALING_METHOD_COLOR_RESTORING) {
        color_output = ApplyColorRestoringLUTScaling(
            color_output,
            color_input,
            lut_black_linear,
            lut_config.scaling,
            cb_config.ue_bluecorrection);
        return color_output;
      }

    }
  } else {
  }

  return color_output;
}

// input: BT.709 linear
// output: BT.709 linear
void Sample2LUTsUpgradeToneMap(float3 color_lut_input, SamplerState lut_sampler1, SamplerState lut_sampler2, Texture2D<float4> lut_texture1, Texture2D<float4> lut_texture2, inout float output_r, inout float output_g, inout float output_b, UECbufferConfig cb_config) {
  float3 color_output = color_lut_input;
  if (RENODX_TONE_MAP_TYPE == 0.f) {
    float3 color_srgb = renodx::color::srgb::EncodeSafe(color_lut_input);
    float3 lutted_srgb = Sample2Packed1DLuts(
        color_srgb,
        lut_sampler1,
        lut_sampler2,
        lut_texture1,
        lut_texture2,
        cb_config);
    color_output = ApplyVanillaLUT(color_lut_input, lutted_srgb);
  } else {
    LUTBridgeState bridge_state;
    float3 lut_input = PrepareLUTInput(color_lut_input, bridge_state);
    float3 lutted = Sample2LUTSRGBInSRGBOut(
        lut_texture1,
        lut_texture2,
        lut_sampler1,
        lut_sampler2,
        lut_input,
        cb_config);
    color_output = lerp(
        color_lut_input,
        RestoreLUTOutput(lutted, bridge_state),
        saturate(CUSTOM_LUT_STRENGTH));

  }

  output_r = color_output.r;
  output_g = color_output.g;
  output_b = color_output.b;
}

// blending 3 LUTs
// input: BT.709 sRGB encoded
// output: BT.709 sRGB encoded
float3 Sample3Packed1DLuts(
    float3 color_srgb,
    SamplerState Samplers_1,
    SamplerState Samplers_2,
    SamplerState Samplers_3,
    Texture2D<float4> Textures_1,
    Texture2D<float4> Textures_2,
    Texture2D<float4> Textures_3,
    UECbufferConfig cb_config) {
  color_srgb = saturate(color_srgb);

  float _1189 = color_srgb.r, _1200 = color_srgb.g, _1211 = color_srgb.b;

  float _1215 = (_1200 * 0.9375f) + 0.03125f;
  float _1222 = _1211 * 15.0f;
  float _1223 = floor(_1222);
  float _1224 = _1222 - _1223;
  float _1226 = (_1223 + ((_1189 * 0.9375f) + 0.03125f)) * 0.0625f;
  float4 _1229 = Textures_1.SampleLevel(Samplers_1, float2(_1226, _1215), 0.0f);
  float _1233 = _1226 + 0.0625f;
  float4 _1234 = Textures_1.SampleLevel(Samplers_1, float2(_1233, _1215), 0.0f);
  float4 _1256 = Textures_2.SampleLevel(Samplers_2, float2(_1226, _1215), 0.0f);
  float4 _1260 = Textures_2.SampleLevel(Samplers_2, float2(_1233, _1215), 0.0f);
  float4 _1282 = Textures_3.SampleLevel(Samplers_3, float2(_1226, _1215), 0.0f);
  float4 _1286 = Textures_3.SampleLevel(Samplers_3, float2(_1233, _1215), 0.0f);
  // float _1305 = ((((((lerp(_1229.x, _1234.x, _1224)) * cb0_005y) + (cb0_005x * _1189)) + ((lerp(_1256.x, _1260.x, _1224)) * cb0_005z)) + ((lerp(_1282.x, _1286.x, _1224)) * cb0_005w)));
  // float _1306 = ((((((lerp(_1229.y, _1234.y, _1224)) * cb0_005y) + (cb0_005x * _1200)) + ((lerp(_1256.y, _1260.y, _1224)) * cb0_005z)) + ((lerp(_1282.y, _1286.y, _1224)) * cb0_005w)));
  // float _1307 = ((((((lerp(_1229.z, _1234.z, _1224)) * cb0_005y) + (cb0_005x * _1211)) + ((lerp(_1256.z, _1260.z, _1224)) * cb0_005z)) + ((lerp(_1282.z, _1286.z, _1224)) * cb0_005w)));
  float _1305 = ((((((lerp(_1229.x, _1234.x, _1224)) * cb_config.ue_lutweights[0].y) + (cb_config.ue_lutweights[0].x * _1189)) + ((lerp(_1256.x, _1260.x, _1224)) * cb_config.ue_lutweights[0].z)) + ((lerp(_1282.x, _1286.x, _1224)) * cb_config.ue_lutweights[0].w)));
  float _1306 = ((((((lerp(_1229.y, _1234.y, _1224)) * cb_config.ue_lutweights[0].y) + (cb_config.ue_lutweights[0].x * _1200)) + ((lerp(_1256.y, _1260.y, _1224)) * cb_config.ue_lutweights[0].z)) + ((lerp(_1282.y, _1286.y, _1224)) * cb_config.ue_lutweights[0].w)));
  float _1307 = ((((((lerp(_1229.z, _1234.z, _1224)) * cb_config.ue_lutweights[0].y) + (cb_config.ue_lutweights[0].x * _1211)) + ((lerp(_1256.z, _1260.z, _1224)) * cb_config.ue_lutweights[0].z)) + ((lerp(_1282.z, _1286.z, _1224)) * cb_config.ue_lutweights[0].w)));

  float3 lutted_srgb = float3(_1305, _1306, _1307);

  return lutted_srgb;
}

// input: BT.709 linear
// output: BT.709 linear
float3 Sample3LUTSRGBInSRGBOut(
    Texture2D<float4> lut_texture1, Texture2D<float4> lut_texture2, Texture2D<float4> lut_texture3,
    SamplerState lut_sampler1, SamplerState lut_sampler2, SamplerState lut_sampler3,
    float3 color_input, UECbufferConfig cb_config, bool static_lut = false) {
  renodx::lut::Config lut_config = CreateSRGBInSRGBOutLUTConfig();
  if (static_lut) {
    lut_config.scaling = 1.f;
  }

  float3 lut_input_color = renodx::lut::ConvertInput(color_input, lut_config);
  float3 lut_output_color = Sample3Packed1DLuts(
      lut_input_color,
      lut_sampler1, lut_sampler2, lut_sampler3,
      lut_texture1, lut_texture2, lut_texture3,
      cb_config);
  float3 color_output = renodx::lut::LinearOutput(lut_output_color, lut_config);

  [branch]
  if (lut_config.scaling != 0.f) {
    float3 lut_black = Sample3Packed1DLuts(float3(0, 0, 0),
                                           lut_sampler1, lut_sampler2, lut_sampler3,
                                           lut_texture1, lut_texture2, lut_texture3,
                                           cb_config);
    float3 lut_black_linear = renodx::lut::LinearOutput(lut_black, lut_config);
    float lut_black_y = max(0, renodx::color::y::from::BT709(lut_black_linear));
    if (lut_black_y > 0.f) {
      if (static_lut || CUSTOM_LUT_SCALING_METHOD == CUSTOM_LUT_SCALING_METHOD_HUE_PRESERVING) {
        color_output = ApplyHuePreservingLUTScaling(
            color_output,
            color_input,
            lut_black_linear,
            lut_config.scaling,
            cb_config.ue_bluecorrection,
            static_lut);
        return color_output;
      }
      if (CUSTOM_LUT_SCALING_METHOD == CUSTOM_LUT_SCALING_METHOD_COLOR_RESTORING) {
        color_output = ApplyColorRestoringLUTScaling(
            color_output,
            color_input,
            lut_black_linear,
            lut_config.scaling,
            cb_config.ue_bluecorrection);
        return color_output;
      }

    }
  } else {
  }

  return color_output;
}

// input: BT.709 linear
// output: BT.709 linear
void Sample3LUTsUpgradeToneMap(
    float3 color_lut_input,
    SamplerState lut_sampler1, SamplerState lut_sampler2, SamplerState lut_sampler3,
    Texture2D<float4> lut_texture1, Texture2D<float4> lut_texture2, Texture2D<float4> lut_texture3,
    inout float output_r, inout float output_g, inout float output_b, UECbufferConfig cb_config) {
  float3 color_output = color_lut_input;
  if (RENODX_TONE_MAP_TYPE == 0.f) {
    float3 color_srgb = renodx::color::srgb::EncodeSafe(color_lut_input);
    float3 lutted_srgb = Sample3Packed1DLuts(
        color_srgb,
        lut_sampler1,
        lut_sampler2,
        lut_sampler3,
        lut_texture1,
        lut_texture2,
        lut_texture3,
        cb_config);
    color_output = ApplyVanillaLUT(color_lut_input, lutted_srgb);
  } else {
    LUTBridgeState bridge_state;
    float3 lut_input = PrepareLUTInput(color_lut_input, bridge_state);
    float3 lutted = Sample3LUTSRGBInSRGBOut(
        lut_texture1, lut_texture2, lut_texture3,
        lut_sampler1, lut_sampler2, lut_sampler3,
        lut_input,
        cb_config);
    color_output = lerp(
        color_lut_input,
        RestoreLUTOutput(lutted, bridge_state),
        saturate(CUSTOM_LUT_STRENGTH));

  }

  output_r = color_output.r;
  output_g = color_output.g;
  output_b = color_output.b;
}

// // blending 4 LUTs
// input: BT.709 sRGB encoded
// output: BT.709 sRGB encoded
float3 Sample4Packed1DLuts(
    float3 color_srgb,
    SamplerState Samplers_1,
    SamplerState Samplers_2,
    SamplerState Samplers_3,
    SamplerState Samplers_4,
    Texture2D<float4> Textures_1,
    Texture2D<float4> Textures_2,
    Texture2D<float4> Textures_3,
    Texture2D<float4> Textures_4,
    UECbufferConfig cb_config) {
  color_srgb = saturate(color_srgb);

  float _884 = color_srgb.r, _895 = color_srgb.g, _906 = color_srgb.b;

  float _910 = (_895 * 0.9375f) + 0.03125f;
  float _917 = _906 * 15.0f;
  float _918 = floor(_917);
  float _919 = _917 - _918;
  float _921 = (_918 + ((_884 * 0.9375f) + 0.03125f)) * 0.0625f;
  float4 _924 = Textures_1.SampleLevel(Samplers_1, float2(_921, _910), 0.0f);
  float _928 = _921 + 0.0625f;
  float4 _929 = Textures_1.SampleLevel(Samplers_1, float2(_928, _910), 0.0f);
  float4 _951 = Textures_2.SampleLevel(Samplers_2, float2(_921, _910), 0.0f);
  float4 _955 = Textures_2.SampleLevel(Samplers_2, float2(_928, _910), 0.0f);
  float4 _977 = Textures_3.SampleLevel(Samplers_3, float2(_921, _910), 0.0f);
  float4 _981 = Textures_3.SampleLevel(Samplers_3, float2(_928, _910), 0.0f);
  float4 _1004 = Textures_4.SampleLevel(Samplers_4, float2(_921, _910), 0.0f);
  float4 _1008 = Textures_4.SampleLevel(Samplers_4, float2(_928, _910), 0.0f);
  float _1027 = (((((((lerp(_924.x, _929.x, _919)) * (cb_config.ue_lutweights[0].y)) + ((cb_config.ue_lutweights[0].x) * _884)) + ((lerp(_951.x, _955.x, _919)) * (cb_config.ue_lutweights[0].z))) + ((lerp(_977.x, _981.x, _919)) * (cb_config.ue_lutweights[0].w))) + ((lerp(_1004.x, _1008.x, _919)) * (cb_config.ue_lutweights[1].x))));
  float _1028 = (((((((lerp(_924.y, _929.y, _919)) * (cb_config.ue_lutweights[0].y)) + ((cb_config.ue_lutweights[0].x) * _895)) + ((lerp(_951.y, _955.y, _919)) * (cb_config.ue_lutweights[0].z))) + ((lerp(_977.y, _981.y, _919)) * (cb_config.ue_lutweights[0].w))) + ((lerp(_1004.y, _1008.y, _919)) * (cb_config.ue_lutweights[1].x))));
  float _1029 = (((((((lerp(_924.z, _929.z, _919)) * (cb_config.ue_lutweights[0].y)) + ((cb_config.ue_lutweights[0].x) * _906)) + ((lerp(_951.z, _955.z, _919)) * (cb_config.ue_lutweights[0].z))) + ((lerp(_977.z, _981.z, _919)) * (cb_config.ue_lutweights[0].w))) + ((lerp(_1004.z, _1008.z, _919)) * (cb_config.ue_lutweights[1].x))));

  float3 lutted_srgb = float3(_1027, _1028, _1029);

  return lutted_srgb;
}

// input: BT.709 linear
// output: BT.709 linear
float3 Sample4LUTSRGBInSRGBOut(
    Texture2D<float4> lut_texture1, Texture2D<float4> lut_texture2, Texture2D<float4> lut_texture3, Texture2D<float4> lut_texture4,
    SamplerState lut_sampler1, SamplerState lut_sampler2, SamplerState lut_sampler3, SamplerState lut_sampler4,
    float3 color_input, UECbufferConfig cb_config, bool static_lut = false) {
  renodx::lut::Config lut_config = CreateSRGBInSRGBOutLUTConfig();
  if (static_lut) {
    lut_config.scaling = 1.f;
  }

  float3 lut_input_color = renodx::lut::ConvertInput(color_input, lut_config);
  float3 lut_output_color = Sample4Packed1DLuts(
      lut_input_color,
      lut_sampler1, lut_sampler2, lut_sampler3, lut_sampler4,
      lut_texture1, lut_texture2, lut_texture3, lut_texture4,
      cb_config);
  float3 color_output = renodx::lut::LinearOutput(lut_output_color, lut_config);

  [branch]
  if (lut_config.scaling != 0.f) {
    float3 lut_black = Sample4Packed1DLuts(float3(0, 0, 0),
                                           lut_sampler1, lut_sampler2, lut_sampler3, lut_sampler4,
                                           lut_texture1, lut_texture2, lut_texture3, lut_texture4,
                                           cb_config);
    float3 lut_black_linear = renodx::lut::LinearOutput(lut_black, lut_config);
    float lut_black_y = max(0, renodx::color::y::from::BT709(lut_black_linear));
    if (lut_black_y > 0.f) {
      if (static_lut || CUSTOM_LUT_SCALING_METHOD == CUSTOM_LUT_SCALING_METHOD_HUE_PRESERVING) {
        color_output = ApplyHuePreservingLUTScaling(
            color_output,
            color_input,
            lut_black_linear,
            lut_config.scaling,
            cb_config.ue_bluecorrection,
            static_lut);
        return color_output;
      }
      if (CUSTOM_LUT_SCALING_METHOD == CUSTOM_LUT_SCALING_METHOD_COLOR_RESTORING) {
        color_output = ApplyColorRestoringLUTScaling(
            color_output,
            color_input,
            lut_black_linear,
            lut_config.scaling,
            cb_config.ue_bluecorrection);
        return color_output;
      }

    }
  } else {
  }

  return color_output;
}

// input: BT.709 linear
// output: BT.709 linear
void Sample4LUTsUpgradeToneMap(
    float3 color_lut_input,
    SamplerState lut_sampler1, SamplerState lut_sampler2, SamplerState lut_sampler3, SamplerState lut_sampler4,
    Texture2D<float4> lut_texture1, Texture2D<float4> lut_texture2, Texture2D<float4> lut_texture3, Texture2D<float4> lut_texture4,
    inout float output_r, inout float output_g, inout float output_b, UECbufferConfig cb_config) {
  float3 color_output = color_lut_input;
  if (RENODX_TONE_MAP_TYPE == 0.f) {
    float3 color_srgb = renodx::color::srgb::EncodeSafe(color_lut_input);
    float3 lutted_srgb = Sample4Packed1DLuts(
        color_srgb,
        lut_sampler1,
        lut_sampler2,
        lut_sampler3,
        lut_sampler4,
        lut_texture1,
        lut_texture2,
        lut_texture3,
        lut_texture4,
        cb_config);
    color_output = ApplyVanillaLUT(color_lut_input, lutted_srgb);
  } else {
    LUTBridgeState bridge_state;
    float3 lut_input = PrepareLUTInput(color_lut_input, bridge_state);
    float3 lutted = Sample4LUTSRGBInSRGBOut(
        lut_texture1, lut_texture2, lut_texture3, lut_texture4,
        lut_sampler1, lut_sampler2, lut_sampler3, lut_sampler4,
        lut_input,
        cb_config);
    color_output = lerp(
        color_lut_input,
        RestoreLUTOutput(lutted, bridge_state),
        saturate(CUSTOM_LUT_STRENGTH));

  }

  output_r = color_output.r;
  output_g = color_output.g;
  output_b = color_output.b;
}

// //#endif  // End Use SDR Luts

#endif  // INCLUDE_FILMIC_LUTBUILDER
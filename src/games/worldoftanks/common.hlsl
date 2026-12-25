#include "./shared.h"

static const float3 lms_white = renodx::color::lms::from::BT709(1.f);
static const float3 adaptive_state_lms = renodx::color::lms::from::BT709(0.18f);

float3 LUTSampling(float3 color, Texture2D lut_texture, SamplerState lut_sampler, float size) {
  [branch]
  if (CUSTOM_COLOR_GRADE_LUT_SAMPLING == 0.f) {
    return renodx::lut::Sample(lut_texture, lut_sampler, color, size);
  } else {
    return renodx::lut::SampleTetrahedral(lut_texture, color, size);
  }
}

float3 ApplyCustomLuminanceGrade(float3 color) {
  [branch]
  if (RENODX_TONE_MAP_EXPOSURE == 1.f
      && RENODX_TONE_MAP_HIGHLIGHTS == 1.f
      && RENODX_TONE_MAP_SHADOWS == 1.f
      && RENODX_TONE_MAP_CONTRAST == 1.f
      && RENODX_TONE_MAP_FLARE == 0.f) {
    return color;
  }

  color *= RENODX_TONE_MAP_EXPOSURE;

  const float mid_gray = 0.18f;

  const float color_y = max(0.f, renodx::color::yf::from::BT709(color));
  const float color_y_normalized = color_y / mid_gray;
  const float flare = renodx::math::DivideSafe(color_y_normalized + RENODX_TONE_MAP_FLARE, color_y_normalized, 1.f);
  const float exponent = RENODX_TONE_MAP_CONTRAST * flare;

  float y = pow(color_y_normalized, exponent) * mid_gray;
  y = renodx::color::grade::Highlights(y, RENODX_TONE_MAP_HIGHLIGHTS, mid_gray);
  y = renodx::color::grade::Shadows(y, RENODX_TONE_MAP_SHADOWS, mid_gray);
  y = max(0.f, y);

  color = renodx::color::correct::Luminance(color, color_y, y);

  return color;
}

float3 ApplyCustomSaturationGrade(float3 color) {
  [branch]
  if (RENODX_TONE_MAP_SATURATION != 1.f
      || RENODX_TONE_MAP_HIGHLIGHT_SATURATION != 1.f
      || RENODX_TONE_MAP_BLOWOUT != 0.f) {
    const float color_y = max(0.f, renodx::color::yf::from::BT709(color));
    float3 color_perceptual = renodx::color::ictcp::from::BT709(color);

    const float highlight_saturation = -1.f * (RENODX_TONE_MAP_HIGHLIGHT_SATURATION - 1.f);

    [branch]
    if (RENODX_TONE_MAP_BLOWOUT != 0.f) {
      color_perceptual.yz *= lerp(1.f, 0.f, saturate(pow(color_y / (10000.f / 100.f), (1.f - RENODX_TONE_MAP_BLOWOUT))));
    }

    [branch]
    if (highlight_saturation != 0.f) {
      const float percent_max = saturate(color_y * 100.f / 10000.f);
      const float blowout_strength = 100.f;
      float blowout_change = pow(1.f - percent_max, blowout_strength * abs(highlight_saturation));
      if (highlight_saturation < 0.f) {
        blowout_change = (2.f - blowout_change);
      }
      color_perceptual.yz *= blowout_change;
    }

    color_perceptual.yz *= RENODX_TONE_MAP_SATURATION;
    color = renodx::color::bt709::from::ICtCp(color_perceptual);
  }

  return renodx::color::bt709::clamp::AP1(color);
}

float ToneMapCurve1(float x, float4 cb13) {
  return cb13.x * (exp2(-1.f / (2.f * max(x, 0.f) + cb13.z)) - cb13.w);
}

float ToneMapCurve1Extended(float x, float4 cb13) {
  const float pivot_out = 0.18f;
  const float pivot_in = (-1.f / log2(pivot_out / cb13.x + cb13.w) - cb13.z) * 0.5f;
  const float scale = (max(PEAK_RATIO, 1.f) - pivot_out) / (1.f - pivot_out);

  const float x_offset = x - pivot_in;
  const float y = (ToneMapCurve1(pivot_in + min(x_offset, x_offset / scale), cb13));
  const float y_offset = y - pivot_out;
  return pivot_out + max(y_offset, y_offset * scale);
}

float ToneMapCurve2(float x) {
  return (x * (2.51f * x + 0.03f)) / (x * (2.43f * x + 0.59f) + 0.14f);
}

float ToneMapCurve2Extended(float x) {
  const float pivot_out = 0.18f;
  const float qa = 2.51f - 2.43f * pivot_out;
  const float qb = 0.03f - 0.59f * pivot_out;
  const float qc = -0.14f * pivot_out;
  const float pivot_in = (-qb + sqrt(qb * qb - 4.f * qa * qc)) / (2.f * qa);

  const float vanilla_peak = 2.51f / 2.43f;
  const float scale = max((max(PEAK_RATIO, 1.f) - pivot_out) / (vanilla_peak - pivot_out), 1.f);
  const float x_offset = x - pivot_in;
  const float y = ToneMapCurve2(max(pivot_in + min(x_offset, x_offset / scale), 0.f));
  const float y_offset = y - pivot_out;
  return min(pivot_out + max(y_offset, y_offset * scale), max(PEAK_RATIO, 1.f));
}

float SDRToneMapCurve(float x);
float HDRToneMapCurve(float x);

float3 ToneMapAndGrade(float3 untonemapped, texture2D lut_texture, SamplerState lut_sampler) {
  untonemapped = ApplyCustomLuminanceGrade(max(0.f, untonemapped));

  const float3 vanilla_color = saturate(float3(SDRToneMapCurve(untonemapped.r),
                                               SDRToneMapCurve(untonemapped.g),
                                               SDRToneMapCurve(untonemapped.b)));

  float3 tonemapped;
  [branch]
  if (RENODX_TONE_MAP_TYPE == 0.f) {
    [branch]
    if (CUSTOM_TONE_MAP_COLOR_SPACE == 0.f) {
      tonemapped = vanilla_color;
    } else {
      float3 lms_untonemapped = renodx::color::lms::from::BT709(untonemapped) / lms_white;
      lms_untonemapped = max(1e-7f, lms_untonemapped);

      float3 lms_tonemapped = float3(SDRToneMapCurve(lms_untonemapped.r),
                                     SDRToneMapCurve(lms_untonemapped.g),
                                     SDRToneMapCurve(lms_untonemapped.b));
      lms_tonemapped = renodx::color::gamut::GamutCompressLMSBoundBT709(lms_tonemapped * lms_white);

      tonemapped = renodx::color::bt709::from::LMS(lms_tonemapped);
      tonemapped = saturate(renodx::color::correct::HueICtCp(tonemapped, vanilla_color));
    }
  } else {
    [branch]
    if (CUSTOM_TONE_MAP_COLOR_SPACE == 0.f) {
      tonemapped = max(0.f, float3(HDRToneMapCurve(untonemapped.r),
                                   HDRToneMapCurve(untonemapped.g),
                                   HDRToneMapCurve(untonemapped.b)));
    } else {
      float3 lms_untonemapped = renodx::color::lms::from::BT709(untonemapped) / lms_white;
      lms_untonemapped = max(1e-7f, lms_untonemapped);

      float3 lms_tonemapped = float3(HDRToneMapCurve(lms_untonemapped.r),
                                     HDRToneMapCurve(lms_untonemapped.g),
                                     HDRToneMapCurve(lms_untonemapped.b));
      lms_tonemapped = renodx::color::gamut::GamutCompressLMSBoundBT2020(lms_tonemapped * lms_white);

      tonemapped = renodx::color::bt709::from::LMS(lms_tonemapped);
    }
    tonemapped = renodx::color::correct::HueICtCp(
        tonemapped,
        vanilla_color,
        saturate((1.f - renodx::color::yf::from::BT709(vanilla_color)) / (1.f - 0.18f)));
  }
  tonemapped = ApplyCustomSaturationGrade(tonemapped);

  [branch]
  if (RENODX_COLOR_GRADE_STRENGTH == 0.f) return tonemapped;

  float3 color_graded;
  [branch]
  if (RENODX_TONE_MAP_TYPE == 0.f) {
    float3 color_encoded = renodx::color::gamma::EncodeSafe(tonemapped);

    color_graded = LUTSampling(color_encoded, lut_texture, lut_sampler, 16.f);
    color_graded = renodx::color::gamma::DecodeSafe(color_graded);
  } else {
    const float gamut_scale = renodx::color::gamut::ComputeGamutCompressionScaleBT709AdaptiveD65(
        tonemapped, adaptive_state_lms, 1.f);
    const float3 gamut_compressed = renodx::color::gamut::GamutCompressBT709AdaptiveD65(
        tonemapped, adaptive_state_lms, gamut_scale);
    const float sdr_scale = renodx::tonemap::neutwo::ComputeMaxChannelScale(gamut_compressed);

    float3 color_encoded = renodx::color::gamma::EncodeSafe(max(0, gamut_compressed * sdr_scale));

    color_graded = LUTSampling(color_encoded, lut_texture, lut_sampler, 16.f);
    color_graded = renodx::color::gamma::DecodeSafe(color_graded);
    color_graded /= sdr_scale;
    color_graded = renodx::color::gamut::GamutDecompressBT709AdaptiveD65(color_graded, adaptive_state_lms, gamut_scale);
    color_graded = renodx::color::bt709::clamp::AP1(color_graded);
  }
  return lerp(tonemapped, color_graded, RENODX_COLOR_GRADE_STRENGTH);
}
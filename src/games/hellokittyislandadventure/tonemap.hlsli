#ifndef HELLOKITTYISLANDADVENTURE_TONEMAP_HLSLI
#define HELLOKITTYISLANDADVENTURE_TONEMAP_HLSLI

#include "./shared.h"
#include "../../shaders/tonemap/psychov/test35.hlsl"

float3 HelloKittyToneMap(float3 untonemapped, Texture2D<float4> user_lut,
                       Texture2D<float4> internal_lut, SamplerState lut_sampler,
                       float4 user_lut_params, float4 internal_lut_params) {
  float custom_peak = RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS;
  if (RENODX_GAMMA_CORRECTION == renodx::draw::GAMMA_CORRECTION_GAMMA_2_2) {
    custom_peak = renodx::color::correct::Gamma(custom_peak, true, 2.2f);
  } else if (RENODX_GAMMA_CORRECTION == renodx::draw::GAMMA_CORRECTION_GAMMA_2_4) {
    custom_peak = renodx::color::correct::Gamma(custom_peak, true, 2.4f);
  }
  float3 custom_hdr = renodx::tonemap::psychov::psychotm_test35(
      untonemapped, custom_peak, RENODX_TONE_MAP_EXPOSURE,
      RENODX_TONE_MAP_HIGHLIGHTS, RENODX_TONE_MAP_SHADOWS,
      RENODX_TONE_MAP_CONTRAST, RENODX_TONE_MAP_SATURATION,
      1.f, 100.f, 1.f, 1.f, 0, max(0.f, CUSTOM_CONE_RESPONSE),
      float3(0.18f, 0.18f, 0.18f), float3(0.18f, 0.18f, 0.18f), 1.f,
      (int)(RENODX_SWAP_CHAIN_OUTPUT_PRESET != renodx::draw::SWAP_CHAIN_OUTPUT_PRESET_SDR),
      1.f, 0.f);

  float3 custom_adaptive_state_lms = renodx::color::lms::from::BT709(
      max(float3(0.18f, 0.18f, 0.18f), renodx::math::FLT_EPSILON));
  float custom_gamut_compression_scale = renodx::color::gamut::ComputeGamutCompressionScaleBT709AdaptiveD65(
      custom_hdr, custom_adaptive_state_lms, 1.f);
  float3 custom_hdr_compressed = renodx::color::gamut::GamutCompressBT709AdaptiveD65(
      custom_hdr, custom_adaptive_state_lms, custom_gamut_compression_scale);
  float custom_n2_scale = renodx::tonemap::neutwo::ComputeMaxChannelScale(custom_hdr_compressed);
  float3 custom_sdr = max(0.f, custom_hdr_compressed * custom_n2_scale);
  if (user_lut_params.w > 0.f) {
    renodx::lut::Config custom_user_lut_config = renodx::lut::config::Create(
        lut_sampler, user_lut_params.w, CUSTOM_LUT_SCALING,
        renodx::lut::config::type::SRGB, renodx::lut::config::type::SRGB,
        user_lut_params.z + 1.f);
    custom_user_lut_config.tetrahedral = true;
    custom_sdr = renodx::lut::Sample(user_lut, custom_user_lut_config, custom_sdr);
  }
  renodx::lut::Config custom_internal_lut_config = renodx::lut::config::Create(
      lut_sampler, CUSTOM_LUT_STRENGTH, CUSTOM_LUT_SCALING,
      renodx::lut::config::type::LINEAR, renodx::lut::config::type::LINEAR,
      internal_lut_params.z + 1.f);
  custom_internal_lut_config.tetrahedral = true;
  float3 custom_graded_sdr = renodx::lut::Sample(internal_lut, custom_internal_lut_config, custom_sdr);
  float3 custom_graded_hdr_compressed = renodx::math::DivideSafe(custom_graded_sdr, custom_n2_scale, custom_graded_sdr);
  float3 custom_graded_hdr = renodx::color::gamut::GamutDecompressBT709AdaptiveD65(
      custom_graded_hdr_compressed, custom_adaptive_state_lms, custom_gamut_compression_scale);
  return custom_graded_hdr;
}

#endif

/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#include "src/mods/streamline.hpp"

int main() {
  namespace sl_output = renodx::mods::streamline;
  sl_output::ShaderConstants output = {
      .peak_white_nits = 800.f,
      .diffuse_white_nits = 200.f,
      .graphics_white_nits = 100.f,
      .gamma_correction = sl_output::GAMMA_CORRECTION_GAMMA_2_2,
      .swap_chain_output_preset = sl_output::SWAP_CHAIN_OUTPUT_PRESET_HDR10,
  };
  const auto linear = sl_output::MakeHudlessConstants(output, {
      .source_encoding = sl_output::ENCODING_NONE,
      .swap_chain_gamma_correction = sl_output::GAMMA_CORRECTION_GAMMA_2_2,
  });
  output.swap_chain_output_preset = sl_output::SWAP_CHAIN_OUTPUT_PRESET_SDR;
  const auto automatic = sl_output::MakeHudlessConstants(output, {.gamma_correction = output.gamma_correction});
  if (linear.swap_chain_decoding != sl_output::ENCODING_NONE
      || linear.swap_chain_gamma_correction != sl_output::GAMMA_CORRECTION_GAMMA_2_2
      || linear.swap_chain_output_preset != sl_output::SWAP_CHAIN_OUTPUT_PRESET_HDR10
      || linear.intermediate_scaling != 2.f || linear.swap_chain_scaling_nits != 100.f || linear.swap_chain_clamp_nits != 800.f
      || automatic.swap_chain_output_preset != sl_output::SWAP_CHAIN_OUTPUT_PRESET_SDR
      || automatic.swap_chain_decoding != sl_output::ENCODING_GAMMA_2_2
      || automatic.swap_chain_gamma_correction != sl_output::GAMMA_CORRECTION_NONE
      || linear.intermediate_encoding != sl_output::ENCODING_NONE
      || automatic.intermediate_encoding != automatic.swap_chain_decoding) {
    return 1;
  }
  const auto srgb = sl_output::MakeHudlessConstants(output, {
      .source_encoding = sl_output::ENCODING_SRGB,
      .swap_chain_gamma_correction = sl_output::GAMMA_CORRECTION_GAMMA_2_4,
  });
  if (srgb.swap_chain_decoding != sl_output::ENCODING_SRGB
      || srgb.swap_chain_gamma_correction != sl_output::GAMMA_CORRECTION_GAMMA_2_4) {
    return 1;
  }
  return 0;
}

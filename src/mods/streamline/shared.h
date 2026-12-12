#ifndef SRC_MODS_STREAMLINE_SHARED_H_
#define SRC_MODS_STREAMLINE_SHARED_H_

#ifdef __cplusplus
namespace renodx::mods::streamline {
#endif

struct ShaderConstants {
  float peak_white_nits;
  float diffuse_white_nits;
  float graphics_white_nits;
  float gamma_correction;
  float intermediate_scaling;
  float intermediate_encoding;
  float intermediate_color_space;
  float swap_chain_decoding;
  float swap_chain_decoding_color_space;
  float swap_chain_scaling_nits;
  float swap_chain_clamp_nits;
  float swap_chain_clamp_color_space;
  float swap_chain_encoding;
  float swap_chain_encoding_color_space;
  float swap_chain_output_preset;
  float swap_chain_gamma_correction;
};

#ifdef __cplusplus
}  // namespace renodx::mods::streamline
#else
cbuffer streamline_constant_buffer : register(b13, space50) {
  ShaderConstants streamline_constants : packoffset(c0);
  float opaque_alpha : packoffset(c4.x);
}

#define RENODX_PEAK_WHITE_NITS                 streamline_constants.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS              streamline_constants.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS             streamline_constants.graphics_white_nits
#define RENODX_GAMMA_CORRECTION                streamline_constants.gamma_correction
#define RENODX_INTERMEDIATE_SCALING            streamline_constants.intermediate_scaling
#define RENODX_INTERMEDIATE_ENCODING           streamline_constants.intermediate_encoding
#define RENODX_INTERMEDIATE_COLOR_SPACE        streamline_constants.intermediate_color_space
#define RENODX_SWAP_CHAIN_DECODING             streamline_constants.swap_chain_decoding
#define RENODX_SWAP_CHAIN_DECODING_COLOR_SPACE streamline_constants.swap_chain_decoding_color_space
#define RENODX_SWAP_CHAIN_GAMMA_CORRECTION     streamline_constants.swap_chain_gamma_correction
#define RENODX_SWAP_CHAIN_SCALING_NITS         streamline_constants.swap_chain_scaling_nits
#define RENODX_SWAP_CHAIN_CLAMP_NITS           streamline_constants.swap_chain_clamp_nits
#define RENODX_SWAP_CHAIN_CLAMP_COLOR_SPACE    streamline_constants.swap_chain_clamp_color_space
#define RENODX_SWAP_CHAIN_ENCODING             streamline_constants.swap_chain_encoding
#define RENODX_SWAP_CHAIN_ENCODING_COLOR_SPACE streamline_constants.swap_chain_encoding_color_space
#define RENODX_SWAP_CHAIN_OUTPUT_PRESET        streamline_constants.swap_chain_output_preset

#include "../../shaders/renodx.hlsl"

#endif

#endif  // SRC_MODS_STREAMLINE_SHARED_H_

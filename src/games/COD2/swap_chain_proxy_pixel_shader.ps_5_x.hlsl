#include "./display_mapping.hlsli"
#include "./shared.h"

Texture2D t0 : register(t0);
SamplerState s0 : register(s0);
float4 main(float4 vpos : SV_POSITION, float2 uv : TEXCOORD0)
    : SV_TARGET {
  // Used for OpenGL support
  uv.y = lerp(uv.y, 1.0 - uv.y, shader_injection.custom_flip_uv_y);

  const float3 sampled = t0.Sample(s0, uv).rgb;
  const float3 mapped = ApplyDisplayMapping(sampled, sampled);

  renodx::draw::Config config = renodx::draw::BuildConfig();
  config.swap_chain_decoding = RENODX_COD4_SCENE_ENCODING;
  config.swap_chain_gamma_correction = renodx::draw::GAMMA_CORRECTION_NONE;
  config.swap_chain_decoding_color_space = renodx::color::convert::COLOR_SPACE_BT709;
  config.swap_chain_custom_color_space = renodx::draw::COLOR_SPACE_CUSTOM_BT709D65;
  config.swap_chain_scaling_nits = RENODX_GRAPHICS_WHITE_NITS;
  // Native bloom and overlays composite after the scene mapper. Enforce the
  // selected peak on that final composite without adding a second shoulder.
  config.swap_chain_clamp_nits = max(RENODX_PEAK_WHITE_NITS, 1.f);
  if (RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA) {
    // Include bloom and HUD in Vanilla's SDR ceiling, even in an HDR transport.
    config.swap_chain_scaling_nits = min(max(RENODX_GRAPHICS_WHITE_NITS, 1.f), 203.f);
    config.swap_chain_clamp_nits = 203.f;
  }
  if (RENODX_COD4_SDR_CAMERA > 0.5f) {
    config.swap_chain_scaling_nits = min(RENODX_GRAPHICS_WHITE_NITS, 203.f);
    config.swap_chain_clamp_nits = config.swap_chain_scaling_nits;
  }
  config.swap_chain_output_preset = (RENODX_SWAP_CHAIN_ENCODING == renodx::draw::ENCODING_PQ)
                                        ? renodx::draw::SWAP_CHAIN_OUTPUT_PRESET_HDR10
                                        : ((RENODX_SWAP_CHAIN_ENCODING == renodx::draw::ENCODING_SCRGB)
                                               ? renodx::draw::SWAP_CHAIN_OUTPUT_PRESET_SCRGB
                                               : renodx::draw::SWAP_CHAIN_OUTPUT_PRESET_SDR);
  return float4(renodx::draw::SwapChainPass(mapped, config), 1.f);
}

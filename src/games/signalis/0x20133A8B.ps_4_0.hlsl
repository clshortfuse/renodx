#include "./shared.h"
#include "../../shaders/tonemap/psychov/test35.hlsl"

SamplerState BlitSampler_s : register(s0);
Texture2D<float4> BlitTexture : register(t0);

void main(
    float2 v0 : TEXCOORD0,
    float4 v1 : SV_POSITION0,
    out float4 o0 : SV_Target0) {
  float4 color = BlitTexture.Sample(BlitSampler_s, v0.xy);

  if (RENODX_TONE_MAP_TYPE == 0.f) {
    // Emulate the final UNORM write for the vanilla/reset mode only.
    color.rgb = saturate(color.rgb);
  }

  color.rgb = renodx::color::srgb::DecodeSafe(color.rgb);

  [branch]
  if (shader_injection.tone_map_type == TONE_MAP_TYPE_PSYCHOV35) {
    const float mid_gray = 0.18f;
    // The cone response is singular once peak reaches the mid-gray anchor (Peak Brightness below
    // 18% of Game Brightness), so keep peak at least a stop above it.
    float peak = max(RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS, 2.f * mid_gray);
    // RenderIntermediatePass applies the SDR EOTF emulation afterwards. Pre-invert it on the peak,
    // as ToneMapPass does for RenoDRT, so highlights still land on Peak Brightness.
    [branch]
    if (RENODX_GAMMA_CORRECTION != 0.f) {
      peak = renodx::color::correct::Gamma(peak, true, (RENODX_GAMMA_CORRECTION == 1.f) ? 2.2f : 2.4f);
    }
    // Anchor PsychoV35 at mid gray and clamp negative CRT/NTSC ringing so cone logarithms stay finite.
    color.rgb = renodx::tonemap::psychov::psychotm_test35(
        max(0.f, color.rgb),
        peak,
        RENODX_TONE_MAP_EXPOSURE,
        RENODX_TONE_MAP_HIGHLIGHTS,
        RENODX_TONE_MAP_SHADOWS,
        // Contrast also divides purity; at 0 that turns float rounding in neutrals into random hues.
        max(RENODX_TONE_MAP_CONTRAST, 0.02f),
        RENODX_TONE_MAP_SATURATION,
        1.f, 100.f, 1.f, 1.f, 0,  // reserved compatibility arguments
        RENODX_TONE_MAP_CONE_RESPONSE,
        mid_gray,  // input adaptation anchor
        mid_gray,  // output adaptation anchor
        1.f,       // full target fit
        1,         // BT.2020 target
        1.f,       // reserved compatibility argument
        0.f);      // automatic response compression
  } else {
    color.rgb = renodx::draw::ToneMapPass(color.rgb);
  }
  // Reject NaN/Inf via exponent bits (fxc folds isnan() away) before intermediate encoding.
  color.rgb = any((asuint(color.rgb) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : color.rgb;
  color.rgb = renodx::draw::RenderIntermediatePass(color.rgb);

  o0 = color;
}

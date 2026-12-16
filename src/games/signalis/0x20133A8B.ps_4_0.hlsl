#include "./shared.h"
#include "../../shaders/tonemap/psychov/test35.hlsl"

// Vanilla copies encoded RGB into a non-sRGB backbuffer. The float resource
// upgrades must preserve over-range through the CRT chain before this draw;
// this pass cannot recover values already clipped in earlier UNORM targets.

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
    // ShortFuse's PsychoV35 anchored at mid gray. Vanilla is linear up to its UNORM clip, so its cone
    // response x * V'(x) / V(x) is 1 and the Cone Response slider alone sets the slope. CRT/NTSC
    // ringing leaves small negative channels, which can make a cone negative and its logarithm NaN;
    // UNORM stored them as 0.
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
  // fxc folds isnan() away, so reject NaN and inf by exponent bits. PsychoV35 shadows below 50
  // can push the deepest blacks negative (NaN cone logarithms), and other tone mappers or
  // upstream passes can also produce non-finite RGB before intermediate encoding.
  color.rgb = any((asuint(color.rgb) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : color.rgb;
  color.rgb = renodx::draw::RenderIntermediatePass(color.rgb);

  o0 = color;
}

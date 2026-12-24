#include "./shared.h"

Texture2D<float4> t0 : register(t0);
SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0) {
  float4 cb0[130];
}

void main(
    float4 v0 : SV_POSITION0,
    float2 v1 : TEXCOORD0,
    out float4 o0 : SV_Target0) {
  o0.xyzw = t0.SampleLevel(s0_s, v1.xy, cb0[129].x).xyzw;

  if (shader_injection.custom_is_final_blit != 0.f) {
    if (RENODX_TONE_MAP_TYPE != 0.f) {
      float3 untonemapped = o0.rgb;
      o0.rgb = renodx::draw::ToneMapPass(untonemapped);

      if (shader_injection.custom_hue_correction_type == 1.f) {
        o0.rgb = renodx::color::correct::Hue(
            o0.rgb, renodx::tonemap::Reinhard(untonemapped), shader_injection.custom_hue_correction_strength);
      } else if (shader_injection.custom_hue_correction_type == 2.f) {
        o0.rgb = renodx::color::correct::Hue(
            o0.rgb, renodx::tonemap::uncharted2::BT709(untonemapped), shader_injection.custom_hue_correction_strength);
      }
    }
    o0.rgb = renodx::draw::RenderIntermediatePass(o0.rgb);
  }
}

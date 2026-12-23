#ifndef SRC_CODDX11_H2_COMMON_HLSL_
#define SRC_CODDX11_H2_COMMON_HLSL_

#include "./common.hlsl"

struct H2TMState {
  float3 rgb;
  float r0y;
  float color_n_y;
  float ldr_peak;
};

H2TMState H2TMColorInit(float3 col) {
  H2TMState st;
  st.rgb = max(0.f, col);
  st.r0y = renodx::color::y::from::BT709(st.rgb);
  st.color_n_y = st.r0y;
  st.ldr_peak = 1.f;
  return st;
}

void H2TMRolloff(inout H2TMState st, float cb4_0x, float4 cb4_1, float4 cb4_2, float gamma_exp) {
  RolloffResult r = RolloffComplete(st.rgb, cb4_0x, cb4_1, cb4_2);
  st.rgb = pow(max(r.color, 0.f), gamma_exp);
  st.r0y = r.y;

  if (RENODX_TONE_MAP_TYPE == 0.f) {
    st.color_n_y = st.r0y;
    st.rgb = saturate(st.rgb);
    return;
  }

  float y0 = st.r0y;
  float y1 = renodx::tonemap::HermiteSplineLuminanceRolloff(y0, 0.96f, 100.f * CUSTOM_EXPECTED_MAX);
  st.color_n_y = y1;
  st.rgb *= renodx::math::DivideSafe(y1, y0, 1.f);
  st.rgb = saturate(st.rgb);
}

void H2TMLumaMatrix(inout H2TMState st, float3 row0, float3 row1, float3 row2) {
  if (CUSTOM_ALLOW_VANILLA_COLOR_GRADE < 0.5f) return;

  float3 r1;
  r1.x = dot(st.rgb, row0);
  r1.y = dot(st.rgb, row1);
  r1.z = dot(st.rgb, row2);
  r1 = ClampByMaxChannel(max(r1, 0.f), 1.f);
  st.rgb = r1;

  if (RENODX_TONE_MAP_TYPE != 0.f) {
    float mg_in = 0.18f;
    float3 r2;
    r2.x = dot(float3(mg_in, mg_in, mg_in), row0);
    r2.y = dot(float3(mg_in, mg_in, mg_in), row1);
    r2.z = dot(float3(mg_in, mg_in, mg_in), row2);
    r2 = max(r2, 0.f);
    float mg_out = renodx::color::y::from::BT709(r2);
    st.r0y *= renodx::math::DivideSafe(mg_out, mg_in, 1.f);
  }
}

void H2TMGammaEncode(inout H2TMState st) {
  st.rgb = renodx::color::srgb::EncodeSafe(st.rgb);
}

void H2TMSaturationAndTint(inout H2TMState st, float4 c0, float4 c1, float4 c2, float4 c3) {
  if (CUSTOM_ALLOW_VANILLA_COLOR_GRADE < 0.5f) return;

  float l = saturate(dot(st.rgb, float3(0.298999995f, 0.587000012f, 0.114f)));
  float sat = c1.w * l + c0.w;
  st.rgb = sat * (l - st.rgb) + st.rgb;
  st.rgb = LUTTintEval(st.rgb, l, c0, c1, c2, c3);
  st.rgb = max(st.rgb, 0.f);

  if (RENODX_TONE_MAP_TYPE != 0.f) {
    float mg_in = 0.46f;
    float3 mg = LUTTintEval(float3(mg_in, mg_in, mg_in), mg_in, c0, c1, c2, c3);
    mg = renodx::color::srgb::DecodeSafe(mg);
    float mg_luma = renodx::color::y::from::BT709(mg);
    st.r0y *= renodx::math::DivideSafe(mg_luma, 0.18f, 1.f);

    float3 peak = LUTTintEval(float3(1.f, 1.f, 1.f), 1.f, c0, c1, c2, c3);
    float peak_max = max(peak.x, max(peak.y, peak.z));
    if (peak_max > 1.f) {
      st.ldr_peak = renodx::color::srgb::DecodeSafe(peak_max);
    }
  }
}

void H2TMOverlay(inout H2TMState st, float2 uv, Texture2D<float4> overlay_tex, SamplerState overlay_sampler) {
  if (CUSTOM_ALLOW_VANILLA_COLOR_GRADE < 0.5f) return;

  float3 r1 = float3(1.f, 1.f, 1.f) - st.rgb;
  float3 r2 = overlay_tex.Sample(overlay_sampler, uv).xyz;
  st.rgb = max(r2 * r1 + st.rgb, 0.f);
}

void H2TMUpgradeAndTonemap(inout H2TMState st) {
  float3 graded_linear = renodx::color::srgb::DecodeSafe(st.rgb);

  if (RENODX_TONE_MAP_TYPE == 0.f) {
    st.rgb = renodx::draw::RenderIntermediatePass(max(graded_linear, 0.f));
    return;
  }

  float y_untonemapped = st.r0y;
  float y_tonemapped = renodx::tonemap::HermiteSplineLuminanceRolloff(
      st.r0y, st.ldr_peak, 100.f * CUSTOM_EXPECTED_MAX);
  float y_tonemapped_graded = renodx::color::y::from::BT709(graded_linear);

  float ratio = 1.f;
  if (y_untonemapped < y_tonemapped) {
    ratio = renodx::math::DivideSafe(y_untonemapped, y_tonemapped, 1.f);
  } else {
    float y_delta = max(0.f, y_untonemapped - y_tonemapped);
    float y_new = y_tonemapped_graded + y_delta;
    ratio = (y_tonemapped_graded > 0.f) ? (y_new / y_tonemapped_graded) : 0.f;
  }

  float3 hdr_linear = max(graded_linear * ratio, 0.f);
  float3 mapped_linear = LumaDisplayTonemap(hdr_linear);

  st.rgb = renodx::draw::RenderIntermediatePass(max(mapped_linear, 0.f));
}

#endif  // SRC_CODDX11_H2_COMMON_HLSL_

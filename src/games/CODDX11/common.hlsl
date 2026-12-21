#ifndef SRC_CODMWR_COMMON_HLSL_
#define SRC_CODMWR_COMMON_HLSL_

#include "./shared.h"

float3 ClampByMaxChannel(float3 x, float peak) {
  float max_channel = max(x.r, max(x.g, x.b));
  if (max_channel > peak) {
    x *= peak / max_channel;
  }
  return x;
}

float3 MobiusRolloff(float3 x, float4 c) {
  return (x * c.x + c.z) / (x * c.y + c.w);
}

float MobiusRolloff(float x, float4 c) {
  return (x * c.x + c.z) / (x * c.y + c.w);
}

float MobiusRolloffDerivative(float x, float4 c) {
  float numer = c.y * c.z - c.w * c.x;
  float denom = c.y * x + c.w;
  return -numer / (denom * denom);
}

float3 RolloffHDRBlowout(float3 color_u, float output_at_piecewise_safe) {
  if (CUSTOM_PCC_TONEMAP >= 0.5f) {
    return renodx::tonemap::ExponentialRollOff(color_u, output_at_piecewise_safe, CUSTOM_PCC_PEAK);
  }
  return renodx::tonemap::ReinhardPiecewise(color_u, CUSTOM_PCC_PEAK, output_at_piecewise_safe);
}

struct RolloffResult {
  float3 color;
  float3 color_sdr;
  float y;
};

RolloffResult RolloffComplete(float3 x, float cb4_0x, float4 cb4_1, float4 cb4_2) {
  RolloffResult r;

  float3 x_eff = (RENODX_TONE_MAP_TYPE == 0.f) ? x : (x * CUSTOM_EXPOSURE_PRE);

  float3 lower = MobiusRolloff(x_eff, cb4_2);
  float3 upper = MobiusRolloff(x_eff, cb4_1);
  float3 color_t = (x_eff < cb4_0x) ? lower : upper;
  color_t = ClampByMaxChannel(color_t, 1.f);
  color_t = max(color_t, 0.f);
  r.color_sdr = color_t;

  if (RENODX_TONE_MAP_TYPE == 0.f) {
    r.color = color_t;
    r.y = renodx::color::y::from::BT709(color_t);
    return r;
  }

  float4 c = (cb4_0x > 0.f) ? cb4_2 : cb4_1;
  float slope_at_piecewise = MobiusRolloffDerivative(cb4_0x, c);
  float output_at_piecewise = MobiusRolloff(cb4_0x, c);
  float output_at_piecewise_safe = max(output_at_piecewise, 0.0001f);

  float3 upper_hdr = slope_at_piecewise * (x_eff - cb4_0x) + output_at_piecewise;
  float3 color_u_ext = (x_eff < cb4_0x) ? color_t : upper_hdr;
  float color_u_ext_y = renodx::color::y::from::BT709(color_u_ext);

  float3 color_u_ext_roll = RolloffHDRBlowout(color_u_ext, output_at_piecewise_safe);
  float color_u_ext_roll_y = renodx::color::y::from::BT709(color_u_ext_roll);

  r.color = color_u_ext_roll * renodx::math::DivideSafe(color_u_ext_y, color_u_ext_roll_y, 1.f);
  r.color = max(r.color, 0.f);
  r.y = color_u_ext_y;
  return r;
}

struct LUTState {
  float color_u_y;
  float color_n_y;
  float3 rgb;
  float y_sat_tint;
  float ldr_peak;
};

LUTState LUTColorInit(float3 col, float y) {
  LUTState st;
  st.color_u_y = y;
  st.rgb = col;
  st.y_sat_tint = 0.f;
  st.ldr_peak = 1.f;

  if (RENODX_TONE_MAP_TYPE == 0.f) {
    st.color_n_y = y;
    st.rgb = saturate(st.rgb);
    return st;
  }

  float y0 = st.color_u_y;
  float y1 = renodx::tonemap::HermiteSplineLuminanceRolloff(y0, 0.96f, 100.f * CUSTOM_EXPECTED_MAX);
  st.color_n_y = y1;
  st.rgb *= renodx::math::DivideSafe(y1, y0, 1.f);
  st.rgb = saturate(st.rgb);
  return st;
}

void LUTGammaEncode(inout LUTState st) {
  st.rgb = renodx::color::srgb::EncodeSafe(st.rgb);
}

void LUTApply3D(inout LUTState st, Texture3D<float4> lut, SamplerState lut_sampler) {
  if (CUSTOM_ALLOW_VANILLA_COLOR_GRADE < 0.5f) return;

  st.rgb = st.rgb * 0.96875f + 0.015625f;
  st.rgb = lut.Sample(lut_sampler, st.rgb).xyz;

  if (RENODX_TONE_MAP_TYPE != 0.f) {
    float mg_in = 0.46f * 0.96875f + 0.015625f;
    float3 mg = lut.Sample(lut_sampler, mg_in).xyz;
    mg = renodx::color::srgb::DecodeSafe(mg);
    float mg_luma = renodx::color::y::from::BT709(mg);
    float ratio = renodx::math::DivideSafe(mg_luma, 0.18f, 1.f);
    st.color_u_y *= ratio;
  }
}

float3 LUTTintEval(float3 x, float l, float4 c0, float4 c1, float4 c2, float4 c3) {
  float3 r1 = c2.xyz * l + c1.xyz;
  r1 = r1 * l + c0.xyz;
  return x * r1 + c3.xyz;
}

void LUTSaturationAndTint(inout LUTState st, float4 c0, float4 c1, float4 c2, float4 c3) {
  if (CUSTOM_ALLOW_VANILLA_COLOR_GRADE < 0.5f) return;

  st.y_sat_tint = dot(st.rgb, float3(0.298999995f, 0.587000012f, 0.114f));

  float sat = c1.w * st.y_sat_tint + c0.w;
  st.y_sat_tint = saturate(st.y_sat_tint);
  st.rgb = sat * (st.y_sat_tint - st.rgb) + st.rgb;

  st.rgb = LUTTintEval(st.rgb, st.y_sat_tint, c0, c1, c2, c3);
  st.rgb = max(st.rgb, 0.f);

  if (RENODX_TONE_MAP_TYPE != 0.f) {
    float mg_in = 0.46f;
    float3 mg = LUTTintEval(float3(mg_in, mg_in, mg_in), mg_in, c0, c1, c2, c3);
    mg = renodx::color::srgb::DecodeSafe(mg);
    float mg_luma = renodx::color::y::from::BT709(mg);
    float ratio = renodx::math::DivideSafe(mg_luma, 0.18f, 1.f);
    st.color_u_y *= ratio;

    float3 peak = LUTTintEval(float3(1.f, 1.f, 1.f), 1.f, c0, c1, c2, c3);
    float peak_max = max(peak.x, max(peak.y, peak.z));
    if (peak_max > 1.f) {
      st.ldr_peak = renodx::color::srgb::DecodeSafe(peak_max);
    }
  }
}

void LUTOverlay(inout LUTState st, float2 uv, Texture2D<float4> overlay_tex, SamplerState overlay_sampler) {
  if (CUSTOM_ALLOW_VANILLA_COLOR_GRADE < 0.5f) return;

  float3 r1 = float3(1.f, 1.f, 1.f) - st.rgb;
  float3 r2 = overlay_tex.Sample(overlay_sampler, uv).xyz;
  st.rgb = r2 * r1 + st.rgb;
  st.rgb = max(st.rgb, 0.f);
}

float3 LumaDisplayTonemap(float3 linear_color) {
  float peak = RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS;
  if (RENODX_GAMMA_CORRECTION != 0.f) {
    peak = renodx::color::correct::GammaSafe(peak, true);
  }
  float em = CUSTOM_EXPECTED_MAX * 100.f;

  float y = renodx::color::y::from::BT709(linear_color);
  float y1 = y * CUSTOM_EXPOSURE_POST;
  y1 = renodx::tonemap::HermiteSplineLuminanceRolloff(y1, peak, em);
  linear_color *= renodx::math::DivideSafe(y1, y, 1.f);
  return clamp(linear_color, 0.f, peak);
}

void LUTUpgradeAndTonemap(inout LUTState st) {
  float3 graded_linear = renodx::color::srgb::DecodeSafe(st.rgb);

  if (RENODX_TONE_MAP_TYPE == 0.f) {
    st.rgb = renodx::draw::RenderIntermediatePass(max(graded_linear, 0.f));
    return;
  }

  float y_untonemapped = st.color_u_y;
  float y_tonemapped = renodx::tonemap::HermiteSplineLuminanceRolloff(
      st.color_u_y, st.ldr_peak, 100.f * CUSTOM_EXPECTED_MAX);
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

void MovPass(inout float4 o0) {
  o0 = saturate(o0);
  float3 linear_color = renodx::color::srgb::DecodeSafe(o0.rgb);
  if (RENODX_GAMMA_CORRECTION != 0.f) {
    linear_color = renodx::color::correct::GammaSafe(linear_color);
  }
  linear_color *= CUSTOM_FMV_PAPER_WHITE / RENODX_GRAPHICS_WHITE_NITS;
  o0.rgb = renodx::draw::EncodeColor(linear_color, RENODX_INTERMEDIATE_ENCODING);
}

#endif  // SRC_CODMWR_COMMON_HLSL_

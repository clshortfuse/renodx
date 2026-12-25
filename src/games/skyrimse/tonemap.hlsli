#ifndef RENODX_SKYRIMSE_TONEMAP_HLSLI_
#define RENODX_SKYRIMSE_TONEMAP_HLSLI_

#include "./shared.h"
#include "../../shaders/tonemap/psychov/test35.hlsl"
#include "./prismTM.hlsl"

float SafeFinite1(float value) {
  return isfinite(value) ? clamp(value, 0.f, 65504.f) : 0.f;
}

float3 SafePositive(float3 color) {
  return float3(SafeFinite1(color.r), SafeFinite1(color.g), SafeFinite1(color.b));
}

bool IsPsychoV35Mode() {
  return abs(RENODX_TONE_MAP_TYPE - RENODX_TONE_MAP_TYPE_PSYCHOV35) < 0.5f;
}

bool IsPrismMode() {
  return abs(RENODX_TONE_MAP_TYPE - RENODX_TONE_MAP_TYPE_PRISM) < 0.5f;
}

bool IsCustomHDRMode() {
  return abs(RENODX_TONE_MAP_TYPE - renodx::draw::TONE_MAP_TYPE_RENO_DRT) < 0.5f
      || IsPsychoV35Mode()
      || IsPrismMode();
}

// Solve Skyrim SE's vanilla curve V_lin(X) = T(X^(1/2.2))^2.2 at V_lin(X) = 0.18.
// Returns float3(anchor_in, anchor_out, baseline_cone) where baseline_cone = X * V_lin'(X) / V_lin(X)
// = x * T'(x) / T(x) (the gamma 2.2 power cancels in log-slope).
float3 ComputeSkyrimVanillaPsychoVAnchor(float4 parameters) {
  static const float TARGET_OUT = 0.18f;
  static const float TARGET_T = 0.45865645f;  // pow(0.18, 1 / 2.2)

  if (parameters.z > 0.5f) {
    // Filmic (Hejl-Burgess-Dawson): T(x) = a * ((fx*(6.2*fx+0.5))/(fx*(6.2*fx+1.7)+0.06))^2.2
    float a = max(parameters.y, 0.f);
    if (a <= 1e-4f) return float3(TARGET_OUT, TARGET_OUT, 1.f);

    float fx;
    float anchor_out = TARGET_OUT;
    if (a > TARGET_T + 1e-3f) {
      float r = pow(TARGET_T / a, 1.f / 2.20000005f);
      float qa = 6.19999981f * (r - 1.f);
      float qb = 1.70000005f * r - 0.5f;
      float qc = 0.0599999987f * r;
      float disc = max(qb * qb - 4.f * qa * qc, 0.f);
      fx = (-qb - sqrt(disc)) / (2.f * qa);
    } else {
      fx = max(TARGET_T - 0.00400000019f, 1e-4f);
      float f_num = fx * (fx * 6.19999981f + 0.5f);
      float f_den = fx * (fx * 6.19999981f + 1.70000005f) + 0.0599999987f;
      float t_val = a * pow(f_num / f_den, 2.20000005f);
      anchor_out = max(pow(max(t_val, 0.f), 2.2f), 1e-4f);
    }

    float x = fx + 0.00400000019f;
    float n_val = fx * (fx * 6.19999981f + 0.5f);
    float d_val = fx * (fx * 6.19999981f + 1.70000005f) + 0.0599999987f;
    float n_slope = 12.3999996f * fx + 0.5f;
    float d_slope = 12.3999996f * fx + 1.70000005f;
    float cone = 2.20000005f * x * (n_slope / max(n_val, 1e-6f) - d_slope / max(d_val, 1e-6f));
    float anchor_in = clamp(pow(max(x, 1e-4f), 2.2f), 1e-4f, 65504.f);
    return float3(anchor_in, anchor_out, max(cone, 0.01f));
  }

  // Extended Reinhard: T(x) = x * (a * x + 1) / (x + 1)
  float a = max(parameters.y, 0.f);
  float b = 1.f - TARGET_T;
  float x = (2.f * TARGET_T) / (b + sqrt(b * b + 4.f * a * TARGET_T));
  float cone = rcp(x + 1.f) + (a * x) / (a * x + 1.f);
  float anchor_in = clamp(pow(max(x, 1e-4f), 2.2f), 1e-4f, 65504.f);
  return float3(anchor_in, TARGET_OUT, max(cone, 0.01f));
}

float3 ApplyPsychoV35HDRTonemap(float3 color, float native_gamma, float4 parameters) {
  native_gamma = max(native_gamma, 1e-4f);
  float peak = max(RENODX_PEAK_WHITE_NITS / max(RENODX_DIFFUSE_WHITE_NITS, 1.f), 1.f);
  // Reserve headroom for the EOTF emulation in RenderIntermediatePass,
  // then for Skyrim's native gamma, both of which follow the tone mapper.
  if (RENODX_GAMMA_CORRECTION == 1.f) peak = renodx::color::correct::GammaSafe(peak, true, 2.2f);
  if (RENODX_GAMMA_CORRECTION == 2.f) peak = renodx::color::correct::GammaSafe(peak, true, 2.4f);
  peak = pow(peak, rcp(native_gamma));

  float3 anchor = ComputeSkyrimVanillaPsychoVAnchor(parameters);

  color = renodx::tonemap::psychov::psychotm_test35(
      SafePositive(color), peak,
      RENODX_TONE_MAP_EXPOSURE, RENODX_TONE_MAP_HIGHLIGHTS, RENODX_TONE_MAP_SHADOWS,
      max(RENODX_TONE_MAP_CONTRAST, 1e-4f), RENODX_TONE_MAP_SATURATION,
      1.f, 100.f, 1.f, 1.f, 0,
      anchor.z * max(RENODX_PSYCHOV35_CONE_RESPONSE, 0.01f),
      anchor.x.xxx, anchor.y.xxx,
      RENODX_PSYCHOV35_GAMUT_COMPRESSION,
      RENODX_PSYCHOV35_GAMUT_MODE > 0.5f ? 1 : 0,
      1.f, RENODX_PSYCHOV35_COMPRESSION,
      renodx::tonemap::psychov::PSYCHO35_SOURCE_BOUNDARY_BT709,
      false, false, 3, 2.f);  // Smooth Neutwo-style target fit, without hard face contact.

  // Native pow in the game's gamma domain is equivalent to this power in
  // linear light. Preserve signed BT.709 excursions until BT.2020 conversion.
  color = sign(color) * pow(abs(color), native_gamma);
  return float3(isfinite(color.r) ? color.r : 0.f,
      isfinite(color.g) ? color.g : 0.f, isfinite(color.b) ? color.b : 0.f);
}

float3 ApplyPrismHDRTonemap(float3 color, float native_gamma) {
  native_gamma = max(native_gamma, 1e-4f);
  float peak = max(RENODX_PEAK_WHITE_NITS / max(RENODX_DIFFUSE_WHITE_NITS, 1.f), 1.f);
  if (RENODX_GAMMA_CORRECTION == 1.f) peak = renodx::color::correct::GammaSafe(peak, true, 2.2f);
  if (RENODX_GAMMA_CORRECTION == 2.f) peak = renodx::color::correct::GammaSafe(peak, true, 2.4f);
  peak = pow(peak, rcp(native_gamma));

  renodx::color::grade::Config grade = renodx::color::grade::config::Create();
  grade.exposure = RENODX_TONE_MAP_EXPOSURE;
  grade.highlights = RENODX_TONE_MAP_HIGHLIGHTS;
  grade.shadows = RENODX_TONE_MAP_SHADOWS;
  grade.contrast = RENODX_TONE_MAP_CONTRAST;
  grade.flare = 0.10f * pow(max(RENODX_TONE_MAP_FLARE, 0.f), 10.f);
  grade.saturation = RENODX_TONE_MAP_SATURATION;
  grade.dechroma = RENODX_TONE_MAP_BLOWOUT;
  grade.blowout = 1.f - RENODX_TONE_MAP_HIGHLIGHT_SATURATION;
  grade.hue_correction_strength = 0.f;

  color = renodx::color::grade::config::ApplyUserColorGrading(SafePositive(color), grade);
  color = prism(color, peak);
  color = sign(color) * pow(abs(color), native_gamma);
  return float3(isfinite(color.r) ? color.r : 0.f,
      isfinite(color.g) ? color.g : 0.f, isfinite(color.b) ? color.b : 0.f);
}

float3 ApplyRenoDRTHDRTonemap(float3 color, float native_gamma) {
  native_gamma = max(native_gamma, 1e-4f);
  renodx::draw::Config config = renodx::draw::BuildConfig();
  config.reno_drt_tone_map_method = renodx::tonemap::renodrt::config::tone_map_method::REINHARD;
  float peak = max(config.peak_white_nits / max(config.diffuse_white_nits, 1.f), 1.f);
  if (RENODX_GAMMA_CORRECTION == 1.f) peak = renodx::color::correct::GammaSafe(peak, true, 2.2f);
  if (RENODX_GAMMA_CORRECTION == 2.f) peak = renodx::color::correct::GammaSafe(peak, true, 2.4f);
  float pre_gamma_peak = pow(peak, rcp(native_gamma));
  if (RENODX_GAMMA_CORRECTION == 1.f) pre_gamma_peak = renodx::color::correct::GammaSafe(pre_gamma_peak, false, 2.2f);
  if (RENODX_GAMMA_CORRECTION == 2.f) pre_gamma_peak = renodx::color::correct::GammaSafe(pre_gamma_peak, false, 2.4f);
  config.peak_white_nits = pre_gamma_peak * max(config.diffuse_white_nits, 1.f);

  color = renodx::draw::ToneMapPass(SafePositive(color), config);
  color = sign(color) * pow(abs(color), native_gamma);
  return float3(isfinite(color.r) ? color.r : 0.f,
      isfinite(color.g) ? color.g : 0.f, isfinite(color.b) ? color.b : 0.f);
}

float3 FinalizeSkyrimHDRIntermediate(float3 color) {
  if (CUSTOM_TAA_ACTIVE > 0.5f) {
    // Encode to BT.2020 to preserve WCG through PQ TAA (0x675543CF converts back to BT.709).
    color = renodx::color::bt2020::from::BT709(color);
    color = max(0.f, color);
  }
  return renodx::draw::RenderIntermediatePass(color);
}

float3 CompositeSkyrimHDRBloom(float3 scene, float3 bloom, float exposure, float4 parameters) {
  // Vanilla gates bloom with its SDR-mapped luminance, not raw HDR brightness.
  // Use that exact reference for the mix while retaining the HDR scene signal.
  float scene_y = max(dot(scene, float3(0.212500006f, 0.715399981f, 0.0720999986f)), 1e-5f);
  float exposed_y = scene_y * exposure;
  float mapped_y;
  if (parameters.z > 0.5f) {
    float x = max(exposed_y - 0.00400000019f, 0.f);
    float ratio = (x * (x * 6.19999981f + 0.5f))
        / (x * (x * 6.19999981f + 1.70000005f) + 0.0599999987f);
    mapped_y = parameters.y * pow(ratio, 2.20000005f);
  } else {
    mapped_y = exposed_y * (exposed_y * parameters.y + 1.f) / (exposed_y + 1.f);
  }

  // Restore the native gamma-domain addition and receiver fade at neutral vanilla strength.
  float bloom_mix = saturate(parameters.x - mapped_y);
  return SafePositive(scene * exposure) + SafePositive(bloom) * bloom_mix;
}

#endif

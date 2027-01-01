#ifndef SRC_GAMES_STALKER2_COMMON_HLSLI_
#define SRC_GAMES_STALKER2_COMMON_HLSLI_

#include "./shared.h"

#define RENODX_BT709_LMS_WHITE renodx::color::lms::from::BT709(1.f.xxx)

float3 SanitizeGamutInput(float3 color, float3x3 gamut_xyz) {
  const float3 luminance_weights = gamut_xyz[1];
  const float y = dot(color, luminance_weights);
  [branch]
  if (y >= 0.f) return color;

  const float3 positive = max(color, 0.f);
  const float positive_y = dot(positive, luminance_weights);
  const float scale = positive_y / (positive_y - y);
  return mad(color - positive, scale, positive);
}

float3 SanitizeGamutInputBT709(float3 color) {
  return SanitizeGamutInput(color, renodx::color::BT709_TO_XYZ_MAT);
}

float3 SanitizeGamutInputBT2020(float3 color) {
  return SanitizeGamutInput(color, renodx::color::BT2020_TO_XYZ_MAT);
}

// White balance via Kang 2002 Planckian locus and Bradford chromatic adaptation.
float3 ApplyColorTemperatureTint(float3 color_bt709, float temp_k, float tint) {
  if (temp_k == 6500.f && tint == 0.f) return color_bt709;

  float T = clamp(temp_k, 2500.f, 15000.f);
  float inv_T = 1.f / T;
  float inv_T2 = inv_T * inv_T;
  float inv_T3 = inv_T2 * inv_T;

  float x = (T <= 4000.f)
                ? (-0.2661239e9f * inv_T3 - 0.2343589e6f * inv_T2 + 0.8776956e3f * inv_T + 0.179910f)
                : (-3.0258469e9f * inv_T3 + 2.1070379e6f * inv_T2 + 0.2226347e3f * inv_T + 0.240390f);
  float x2 = x * x;
  float x3 = x2 * x;
  float y = (T <= 4000.f)
                ? (-0.9549476f * x3 - 1.37418593f * x2 + 2.09137015f * x - 0.16748867f)
                : (3.0817580f * x3 - 5.87338670f * x2 + 3.75112997f * x - 0.37001483f);

  const float2 xy_ref = float2(0.313524f, 0.323664f);
  float2 xy_target = float2(x, max(y - tint * 0.0008f, 1e-4f));

  float3 xyz_ref = float3(xy_ref.x / xy_ref.y, 1.f, (1.f - xy_ref.x - xy_ref.y) / xy_ref.y);
  float3 xyz_target = float3(xy_target.x / xy_target.y, 1.f, (1.f - xy_target.x - xy_target.y) / xy_target.y);

  const float3x3 M_bradford = float3x3(
      0.8951f, 0.2664f, -0.1614f,
      -0.7502f, 1.7135f, 0.0367f,
      0.0389f, -0.0685f, 1.0296f);
  const float3x3 M_bradford_inv = renodx::math::Invert3x3(M_bradford);

  float3 lms_ref = mul(M_bradford, xyz_ref);
  float3 lms_target = mul(M_bradford, xyz_target);
  float3 gain = lms_target / max(lms_ref, float3(1e-6f, 1e-6f, 1e-6f));

  float3 xyz_in = renodx::color::xyz::from::BT709(color_bt709);
  float3 lms_out = mul(M_bradford, xyz_in) * gain;
  float3 xyz_out = mul(M_bradford_inv, lms_out);
  return renodx::color::bt709::from::XYZ(xyz_out);
}

// Pumbo's "accurate blue correct"
float3 ApplyBlueCorrectionPrePumbo(float3 untonemapped_ap1, float blue_correction) {
  if (FORCE_BLUE_CORRECT == 1.f) {
    blue_correction = 0.6f;
  }

  float R = lerp(1.0, 0.9387864139, blue_correction);
  float G = lerp(1.0, 0.8308209395, blue_correction);

  float corrected_r = lerp(untonemapped_ap1.b, untonemapped_ap1.r, R);
  float corrected_g = lerp(untonemapped_ap1.b, untonemapped_ap1.g, G);

  return float3(corrected_r, corrected_g, untonemapped_ap1.b);
}

float3 ApplyBlueCorrectionPostPumbo(float3 tonemapped_ap1, float blue_correction) {
  if (FORCE_BLUE_CORRECT == 1.f) {
    blue_correction = 0.6f;
  }

  float R = lerp(1.0, 0.9387864139, blue_correction);
  float G = lerp(1.0, 0.8308209395, blue_correction);

  float InvR = rcp(R);
  float InvG = rcp(G);

  float corrected_r = lerp(tonemapped_ap1.b, tonemapped_ap1.r, InvR);
  float corrected_g = lerp(tonemapped_ap1.b, tonemapped_ap1.g, InvG);

  return float3(corrected_r, corrected_g, tonemapped_ap1.b);
}

float3 ApplyBlueCorrectionPre(float3 untonemapped_ap1, float blue_correction) {
  return (ApplyBlueCorrectionPrePumbo(untonemapped_ap1, blue_correction));
}

float3 ApplyBlueCorrectionPost(float3 tonemapped_ap1, float blue_correction) {
  return (ApplyBlueCorrectionPostPumbo(tonemapped_ap1, blue_correction));
}

float3 BlueCorrectedAP1FromBT709(float3 color_bt709, float blue_correction) {
  return ApplyBlueCorrectionPre(
      renodx::color::ap1::from::BT709(color_bt709),
      blue_correction);
}

float3 BT709FromBlueCorrectedAP1(float3 color_ap1, float blue_correction) {
  return renodx::color::bt709::from::AP1(
      ApplyBlueCorrectionPost(color_ap1, blue_correction));
}

float3 BlueCorrectedAP1FromLMS(float3 color_lms, float blue_correction) {
  return ApplyBlueCorrectionPre(
      renodx::color::ap1::from::LMS(color_lms),
      blue_correction);
}

float3 LMSFromBlueCorrectedAP1(float3 color_ap1, float blue_correction) {
  return renodx::color::lms::from::AP1(
      ApplyBlueCorrectionPost(color_ap1, blue_correction));
}

// input: BT.709 linear
// output: BT.709 linear
float3 ApplyGammaCorrectionAP1(float3 color_bt709, bool inverse, float blue_correction) {
  float3 color_blue_corrected_ap1 = BlueCorrectedAP1FromBT709(color_bt709, blue_correction);
  return BT709FromBlueCorrectedAP1(
      renodx::color::correct::GammaSafe(color_blue_corrected_ap1, inverse),
      blue_correction);
}

// input: BT.709 linear
// output: BT.709 linear
float3 ApplyGammaCorrectionLMS(float3 color_bt709, bool inverse) {
  float3 color_lms_normalized = renodx::color::lms::from::BT709(color_bt709) / RENODX_BT709_LMS_WHITE;
  return renodx::color::bt709::from::LMS(
      renodx::color::correct::GammaSafe(color_lms_normalized, inverse) * RENODX_BT709_LMS_WHITE);
}

// input: BT.709 linear
// output: BT.709 linear
float3 ApplyGammaCorrection(float3 color_bt709, bool inverse = false, float blue_correction = 0.6f) {
  if (RENODX_GAMMA_CORRECTION == 0.f) return color_bt709;

  if (RENODX_GAMMA_CORRECTION_WORKING_SPACE == 0.f || RENODX_TONE_MAP_TYPE == 0.f) {
    return renodx::color::correct::GammaSafe(color_bt709, inverse);
  }

  if (RENODX_TONE_MAP_SCALING != RENODX_TONE_MAP_SCALING_LMS) {
    return ApplyGammaCorrectionAP1(color_bt709, inverse, blue_correction);
  }
  return ApplyGammaCorrectionLMS(color_bt709, inverse);
}

// input: sRGB-encoded BT.709; output: BT.709 linear before EOTF emulation
float3 InverseGammaCorrectionFromSrgb(float3 color_srgb, float blue_correction = 0.f) {
  return ApplyGammaCorrection(renodx::color::srgb::DecodeSafe(color_srgb), true, blue_correction);
}

#endif  // SRC_GAMES_STALKER2_COMMON_HLSLI_

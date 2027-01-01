#include "./shared.h"
#include "./lilium_rcas.hlsl"
#include "./macleod_boynton.hlsli"

float NR(float x, float sigma, float n) {
  float ax = abs(x);
  float xn = pow(max(ax, 0.0f), n);
  float sn = pow(max(sigma, 1e-6f), n);
  float r = xn / (xn + sn);
  return (x < 0.0f) ? -r : r;
}

float NR_inv(float r, float sigma, float n) {
  float ar = abs(r);
  float rc = min(ar, 1.0f - 1e-6f);
  float denom = max(1.0f - rc, 1e-6f);
  float x = sigma * pow(rc / denom, 1.0f / n);
  return (r < 0.0f) ? -x : x;
}

// CVVDP-style chroma plateau, but with a cone-domain Naka-Rushton stage.
// The NR semi-saturation is anchored to CastleCSF achromatic sensitivity
// at the adapting background (heuristic tie between detectability and cone gain).
float3 CastleDechroma_CVVDPStyle_NakaRushton(
    float3 rgb_lin,
    float Lbkg_nits = 100.f,
    float diffuse_white = 100.f,
    float nr_n = 1.00f,
    float nr_response_at_thr = 0.18f) {
  // --------------------------------------------------------------------------
  // 1) Convert stimulus + background to LMS and apply cone-domain NR
  // --------------------------------------------------------------------------
  float3x3 XYZ_TO_LMS_2006 = float3x3(
      0.185082982238733f, 0.584081279463687f, -0.0240722415044404f,
      -0.134433056469973f, 0.405752392775348f, 0.0358252602217631f,
      0.000789456671966863f, -0.000912281325916184f, 0.0198490812339463f);

  float3x3 XYZ_TO_LMS_PROPOSED_2023 = float3x3(
      0.185083290265044, 0.584080232530060, -0.0240724126371618,
      -0.134432464433222, 0.405751419882862, 0.0358251078084051,
      0.000789395399878065, -0.000912213029667692, 0.0198489810108856);

  XYZ_TO_LMS_2006 = XYZ_TO_LMS_PROPOSED_2023;

  const float3x3 LMS_TO_XYZ_2006 = renodx::math::Invert3x3(XYZ_TO_LMS_2006);
  const float3x3 BT709_TO_XYZ = renodx::color::BT709_TO_XYZ_MAT;
  const float3x3 XYZ_TO_BT709 = renodx::color::XYZ_TO_BT709_MAT;
  float3x3 BT709_TO_LMS = mul(XYZ_TO_LMS_2006, BT709_TO_XYZ);

  float3 stim_nits = rgb_lin * diffuse_white;
  float3 lms_stim = mul(BT709_TO_LMS, stim_nits);

  float3 lms_bg = mul(BT709_TO_LMS, float3(1, 1, 1) * Lbkg_nits);

  // CastleCSF sensitivity at background (achromatic) -> contrast threshold proxy.
  const float rho = 1.0f;
  const float omega = 0.0f;
  const float ecc = 0.0f;
  const float vis_field = 0.0f;
  const float area = 3.14159265358979323846f;
  float S_ach = renodx::color::castlecsf::Eq27_29_MechSens(rho, omega, ecc, vis_field, area, Lbkg_nits).x;
  float c_thr = 1.0f / max(S_ach, 1e-6f);

  float r_target = clamp(nr_response_at_thr, 1e-3f, 0.999f);
  float sigma_scale = pow((1.0f - r_target) / r_target, 1.0f / max(nr_n, 1e-3f));
  float x_ref = 1.0f + c_thr;

  // Contrast-domain NR: normalize by background LMS so neutral stays neutral.
  float sigma_rel = max(x_ref * sigma_scale, 1e-6f);
  float3 lms_rel = lms_stim / max(abs(lms_bg), float3(1e-6f, 1e-6f, 1e-6f));

  float3 lms_rel_nr = float3(
      NR(lms_rel.x, sigma_rel, nr_n),
      NR(lms_rel.y, sigma_rel, nr_n),
      NR(lms_rel.z, sigma_rel, nr_n));
  float bg_rel_nr = NR(1.0f, sigma_rel, nr_n);

  float3 lms_stim_nr = lms_rel_nr * lms_bg;
  float3 lms_bg_nr = bg_rel_nr.xxx * lms_bg;

  // Test output
  float luminance_in = renodx::color::y::from::BT709(rgb_lin);
  float3 testout = mul(XYZ_TO_BT709, mul(LMS_TO_XYZ_2006, lms_stim_nr)) / diffuse_white;
  float luminance_out = renodx::color::y::from::BT709(testout);
  return testout * luminance_in / luminance_out;
}

float Highlights(float x, float highlights, float mid_gray) {
  if (highlights == 1.f) return x;

  if (highlights > 1.f) {
    return max(x, lerp(x, mid_gray * pow(x / mid_gray, highlights), min(x, 1.f)));
  } else {  // highlights < 1.f
    x /= mid_gray;
    return lerp(x, pow(x, highlights), step(1.f, x)) * mid_gray;
  }
}

float3 ApplyExposureContrastFlareHighlightsShadowsByLuminance(float3 untonemapped, float y, renodx::color::grade::Config config, float mid_gray = 0.18f) {
  if (config.exposure == 1.f && config.shadows == 1.f && config.highlights == 1.f && config.contrast == 1.f && config.flare == 0.f) {
    return untonemapped;
  }
  float3 color = untonemapped;

  color *= config.exposure;

  // contrast & flare
  const float y_normalized = y / mid_gray;
  float flare = renodx::math::DivideSafe(y_normalized + config.flare, y_normalized, 1.f);
  float exponent = config.contrast * flare;
  const float y_contrasted = pow(y_normalized, exponent) * mid_gray;

  // highlights
  float y_highlighted = Highlights(y_contrasted, config.highlights, mid_gray);
  // float y_highlighted = HDRBoost(y_contrasted, config.highlights - 1.f, mid_gray);
  // float y_highlighted = renodx::color::grade::Highlights(y_contrasted, config.highlights, mid_gray);

  // shadows
  float y_shadowed = renodx::color::grade::Shadows(y_highlighted, config.shadows, mid_gray, 1.f);
  y_shadowed = max(0, y_shadowed);  // clamp to prevent artifacts

  const float y_final = y_shadowed;

  color = renodx::color::correct::Luminance(color, y, y_final);

  return color;
}

float3 ApplySaturationBlowoutHighlightSaturation(float3 tonemapped, float y, renodx::color::grade::Config config) {
  float3 color = tonemapped;
  if (config.saturation != 1.f || config.dechroma != 0.f || config.blowout != 0.f) {
    if (config.dechroma != 0.f) {
      // perceptual_new.yz *= lerp(1.f, 0.f, saturate(pow(y / (10000.f / 100.f), (1.f - config.dechroma))));
      //  perceptual_new.yz *= lerp(1.f, 0.f, saturate(pow(exp2(y) / (10000.f / 100.f), (1.f - config.dechroma))));
      color = CastleDechroma_CVVDPStyle_NakaRushton(color, lerp(1.f, 10000.f, saturate(1.f - pow(config.dechroma, 0.0144f))));
    }

    float3 perceptual_new = renodx::color::oklab::from::BT709(color);

    if (config.blowout != 0.f) {
      float percent_max = saturate(y * 100.f / 10000.f);
      // positive = 1 to 0, negative = 1 to 2
      float blowout_strength = 100.f;
      float blowout_change = pow(1.f - percent_max, blowout_strength * abs(config.blowout));
      if (config.blowout < 0) {
        blowout_change = (2.f - blowout_change);
      }

      perceptual_new.yz *= blowout_change;
    }

    perceptual_new.yz *= config.saturation;

    color = renodx::color::bt709::from::OkLab(perceptual_new);

    color = renodx::color::bt709::clamp::AP1(color);
  }
  return color;
}

float3 PreTonemapSliders(float3 untonemapped, float mid_gray = 0.18f) {
  // if (RENODX_TONE_MAP_TYPE == 0.f) return untonemapped;

  renodx::color::grade::Config config = renodx::color::grade::config::Create();
  config.exposure = RENODX_TONE_MAP_EXPOSURE;
  config.contrast = RENODX_TONE_MAP_CONTRAST;
  config.flare = RENODX_TONE_MAP_FLARE;
  config.shadows = RENODX_TONE_MAP_SHADOWS;
  config.highlights = RENODX_TONE_MAP_HIGHLIGHTS;

  float y = renodx::color::y::from::BT709(untonemapped);
  float3 outputColor = ApplyExposureContrastFlareHighlightsShadowsByLuminance(untonemapped, y, config, mid_gray);
  return outputColor;
}

float3 PostTonemapSliders(float3 hdr_color) {
  renodx::color::grade::Config config = renodx::color::grade::config::Create();
  config.saturation = RENODX_TONE_MAP_SATURATION;
  config.blowout = RENODX_TONE_MAP_HIGHLIGHT_SATURATION;
  config.dechroma = RENODX_TONE_MAP_BLOWOUT;
  config.blowout = -1.f * (RENODX_TONE_MAP_HIGHLIGHT_SATURATION - 1.f);

  float y = renodx::color::y::from::BT709(hdr_color);
  hdr_color = ApplySaturationBlowoutHighlightSaturation(hdr_color, y, config);
  //hdr_color = ApplyPerChannelBlowoutHueShift(hdr_color, 0.5f);
  return hdr_color;
}

float3 CustomPostProcessing(float3 color, float2 uv) {
  if (CUSTOM_FILM_GRAIN_TYPE == 1.f) {
    color = renodx::effects::ApplyFilmGrain(color, uv, CUSTOM_RANDOM, CUSTOM_FILM_GRAIN_STRENGTH * 0.03f);
  }
  return color;
}

float ComputeReinhardSmoothClampScale(float3 untonemapped, float rolloff_start = 0.375f, float output_max = 1.f, float white_clip = 100.f) {
  if (RENODX_TONE_MAP_TYPE < 2.f) return 1.f;
  float peak = renodx::math::Max(untonemapped);
  float mapped_peak = renodx::tonemap::ReinhardPiecewiseExtended(peak, white_clip, output_max, rolloff_start);
  float scale = renodx::math::DivideSafe(mapped_peak, peak, 1.f);

  return scale;
}

float3 CustomPsychoTest(float3 untonemapped_bt709, float peak_value) {
  float3 bt709_scene = untonemapped_bt709 * PSYCHO_EXPOSURE;

  float3 lms_in = renodx::color::lms::from::BT709(bt709_scene);
  float yf_input = renodx::color::yf::from::LMS(lms_in);
  float yf_midgray = renodx::color::yf::from::BT709(0.18f);
  float yf_target = yf_input;

  if (PSYCHO_HIGHLIGHTS != 1.f) {
    yf_target = renodx::color::grade::Highlights(yf_target, PSYCHO_HIGHLIGHTS, yf_midgray);
  }
  if (PSYCHO_SHADOWS != 1.f) {
    yf_target = renodx::color::grade::Shadows(yf_target, PSYCHO_SHADOWS, yf_midgray);
  }
  if (PSYCHO_CONTRAST != 1.f) {
    yf_target = renodx::color::grade::ContrastSafe(yf_target, PSYCHO_CONTRAST, yf_midgray);
  }

  float yf_scale = renodx::math::DivideSafe(yf_target, yf_input, 1.f);
  bt709_scene *= yf_scale;

  return renodx::tonemap::psychov::psychotm_test17(
      bt709_scene,
      peak_value,
      1.f,
      1.f,
      1.f,
      1.f,
      PSYCHO_PURITY,
      PSYCHO_BLEACH,
      100.f,
      PSYCHO_HUE_RESTORE,
      PSYCHO_ADAPTATION_CONTRAST,
      1,
      PSYCHO_CONE_RESPONSE,
      0.18f,
      0.18f,
      1.f,
      1);
}

float3 GammaCorrectionByLuminosity(float3 color, bool pow_to_srgb = false, float gamma = 2.2f) {
  float lumin_in = LuminosityFromBT709(color);
  float lumin_out = renodx::color::correct::GammaSafe(lumin_in, pow_to_srgb, gamma);
  float3 color_out = renodx::color::correct::Luminance(color, lumin_in, lumin_out);
  return color_out;
}

float3 CustomTonemap(float3 untonemapped_bt709, float3 graded_bt709, float mid_gray, float2 uv) {

  float calculated_peak = RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS;

  if (RENODX_GAMMA_CORRECTION > 0.f) {
    calculated_peak = RENODX_GAMMA_CORRECTION == 1.f ? renodx::color::correct::GammaSafe(calculated_peak, true) : GammaCorrectionByLuminosity(calculated_peak, true).x;
  }

  const float ACES_MIN = 0.0001f;

  float3 output_color = untonemapped_bt709;
  if (RENODX_TONE_MAP_TYPE == 0.f) {
    // graded_bt709 = PreTonemapSliders(graded_bt709, mid_gray);
    // graded_bt709 = PostTonemapSliders(graded_bt709);
    // output_color = renodx::tonemap::neutwo::MaxChannel(graded_bt709, calculated_peak);
    output_color = renodx::tonemap::psychov::psychotm_test17(
      graded_bt709 * 0.5f,  // magic number, it's too bright, but the mid gray adjustment seems right :(
      calculated_peak,
      1.f,
      1.f,
      1.f,
      1.f,
      1.f,
      PSYCHO_BLEACH,
      100.f,
      PSYCHO_HUE_RESTORE,
      1.f,
      1,
      PSYCHO_CONE_RESPONSE,
      0.18f,
      0.18f,
      1.f,
      1);
  }
  else if (RENODX_TONE_MAP_TYPE == 1.f) {  // ACES
    

    // untonemapped_bt709 = PreTonemapSliders(untonemapped_bt709, mid_gray);
    // untonemapped_bt709 = PostTonemapSliders(untonemapped_bt709);

    float3 untonemapped_ap0 = mul(renodx::color::BT709_TO_AP0_MAT, untonemapped_bt709);
    float3 rrt_out = renodx::tonemap::aces::RRT(untonemapped_ap0);
    float3 tonemapped_bt709_ch = renodx::tonemap::aces::ODT(rrt_out, (ACES_MIN) * 48.f, calculated_peak * 48.f) / 48.f;

    output_color = tonemapped_bt709_ch;
  }
  else if (RENODX_TONE_MAP_TYPE == 2.f) {  // PsychoV-17
    output_color = CustomPsychoTest(untonemapped_bt709, calculated_peak);
  }

  output_color = CustomPostProcessing(output_color, uv);

  if (RENODX_GAMMA_CORRECTION > 0.f) {
    output_color = RENODX_GAMMA_CORRECTION == 1.f ? renodx::color::correct::GammaSafe(output_color) : GammaCorrectionByLuminosity(output_color);
  }
  output_color = renodx::color::bt2020::from::BT709(output_color);
  return renodx::color::pq::EncodeSafe(output_color, RENODX_DIFFUSE_WHITE_NITS);
}

void CustomVignette(inout float vignette) {
  vignette = lerp(1.f, vignette, CUSTOM_VIGNETTE);
}

// Bradford chromatic adaptation white-point picker using Kang (2002) Planckian locus (6500K, tint 0 = identity)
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

float3 SampleSDRLUT(float3 color, SamplerState TrilinearClamp, Texture3D SrcLUT) {
  //color = renodx::color::pq::EncodeSafe(mul(renodx::color::AP1_TO_AP0_MAT, color), 100.f);  // Mimic first LUT
  color = renodx::color::pq::EncodeSafe(color, 100.f); // encode for lutbuilder input
  float4 _66 = SrcLUT.SampleLevel(TrilinearClamp, float3(((color.x * 0.984375f) + 0.0078125f), ((color.y * 0.984375f) + 0.0078125f), ((color.z * 0.984375f) + 0.0078125f)), 0.0f);
  _66.xyz = renodx::color::pq::DecodeSafe(_66.xyz, 100.f); // decode so it's linear out
  return _66.xyz;
}

float3 UpgradeToneMapMaxChannel(
    float3 color_untonemapped,
    float3 color_tonemapped,
    float3 color_tonemapped_graded,
    float post_process_strength = 1.f,
    float auto_correction = 1.f) {
  float ratio = 1.f;

  float max_untonemapped = renodx::math::Max(color_untonemapped);
  float max_tonemapped = renodx::math::Max(color_tonemapped);
  float max_tonemapped_graded = renodx::math::Max(color_tonemapped_graded);

  if (max_untonemapped < max_tonemapped) {
    // If substracting (user contrast or paperwhite) scale down instead
    // Should only apply on mismatched HDR
    ratio = max_untonemapped / max_tonemapped;
  } else {
    float max_delta = max_untonemapped - max_tonemapped;
    max_delta = max(0, max_delta);  // Cleans up NaN
    const float max_new = max_tonemapped_graded + max_delta;

    const bool max_valid = (max_tonemapped_graded > 0);  // Cleans up NaN and ignore black
    ratio = max_valid ? (max_new / max_tonemapped_graded) : 0;
  }
  float auto_correct_ratio = lerp(1.f, ratio, saturate(max_untonemapped));
  ratio = lerp(ratio, auto_correct_ratio, auto_correction);

  float3 color_scaled = color_tonemapped_graded * ratio;

  return lerp(color_untonemapped, color_scaled, post_process_strength);
}

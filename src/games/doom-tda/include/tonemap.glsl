#ifndef SRC_DOOMTDA_INCLUDE_TONEMAP_GLSL_
#define SRC_DOOMTDA_INCLUDE_TONEMAP_GLSL_

#include "./common.glsl"
#include "./prism.glsl"
#include "./psychov_17.glsl"
#include "./psychov_35.glsl"

bool IsRenoDXActive() {
  return RENODX_DIFFUSE_WHITE_NITS > 0.0
         && RENODX_PEAK_WHITE_NITS > 0.0
         && RENODX_TONE_MAP_TYPE > DOOM_TDA_TM_VANILLA;
}

float ApplyLuminanceHighlights(float x, float highlights, float mid_gray) {
  if (highlights == 1.0) return x;
  if (highlights > 1.0) {
    return max(x, mix(x, mid_gray * pow(max(x / mid_gray, 0.0), highlights), clamp(x, 0.0, 1.0)));
  } else {
    float b = mid_gray * pow(max(x / mid_gray, 0.0), 2.0 - highlights);
    float t = 1.0 - clamp(x, 0.0, 1.0);
    return mix(x, b, 1.0 - t);
  }
}

float ApplyLuminanceShadows(float x, float shadows, float mid_gray) {
  if (shadows == 1.0) return x;
  float ratio = max(x / mid_gray, 0.0);
  float t = clamp(1.0 - ratio, 0.0, 1.0);
  if (shadows > 1.0) {
    return mix(x, mid_gray * pow(ratio, 1.0 / shadows), t);
  } else {
    return mix(x, mid_gray * pow(ratio, 2.0 - shadows), t);
  }
}

vec3 ApplyPreTonemapGrading(vec3 color_bt709, float mid_gray) {
  color_bt709 = max(color_bt709, vec3(0.0));
  float y = luminanceBT709(color_bt709);
  if (y <= 0.0) return color_bt709;

  float y_new = y;
  y_new *= RENODX_TONE_MAP_EXPOSURE;

  if (RENODX_TONE_MAP_CONTRAST != 1.0) {
    y_new = mid_gray * pow(max(y_new / mid_gray, 0.0), RENODX_TONE_MAP_CONTRAST);
  }

  float flare = 0.10 * pow(max(RENODX_TONE_MAP_FLARE, 0.0), 10.0);
  if (flare > 0.0) {
    y_new = (y_new * y_new) / (y_new + flare);
  }

  y_new = ApplyLuminanceHighlights(y_new, RENODX_TONE_MAP_HIGHLIGHTS, mid_gray);
  y_new = ApplyLuminanceShadows(y_new, RENODX_TONE_MAP_SHADOWS, mid_gray);

  return color_bt709 * DivideSafe(y_new, y, 1.0);
}

vec3 ApplyPostTonemapGrading(vec3 color_bt709, float untonemapped_lum) {
  float saturation = RENODX_TONE_MAP_SATURATION;
  float highlight_saturation = RENODX_TONE_MAP_HIGHLIGHT_SATURATION;
  float blowout = RENODX_TONE_MAP_BLOWOUT;

  if (saturation == 1.0 && highlight_saturation == 1.0 && blowout == 0.0) {
    return color_bt709;
  }

  vec3 perceptual = okLabFromBT709(max(color_bt709, vec3(0.0)));
  perceptual.yz *= saturation;

  if (blowout != 0.0) {
    perceptual.yz *= mix(1.0, 0.0, clamp(pow(max(untonemapped_lum, 0.0) / 100.0, 1.0 - blowout), 0.0, 1.0));
  }

  if (highlight_saturation != 1.0) {
    float highlight_mask = clamp(perceptual.x, 0.0, 1.0);
    perceptual.yz *= mix(1.0, highlight_saturation, highlight_mask);
  }

  return max(bt709FromOKLab(perceptual), vec3(0.0));
}

ODTConfig CreateDoomTDAODTConfig(float peak, float diffuse_white) {
  const float ACES_MID = 10.0;
  const float EXP_SHIFT_REFERENCE_MAX = 1000.0;
  const float EXP_SHIFT_REFERENCE_MIN = 0.0001;
  const float ACES_MIN = 0.0001;
  const float ACES_DIFFUSE_WHITE = ACES_MID * 10.0;

  float aces_min = (ACES_MIN / diffuse_white) / 100000.0;
  return CreateODTConfig(
      aces_min * ACES_DIFFUSE_WHITE,
      peak * ACES_DIFFUSE_WHITE,
      ACES_MID,
      true,
      EXP_SHIFT_REFERENCE_MAX,
      EXP_SHIFT_REFERENCE_MIN);
}

vec3 ToneMapVanillaPlusACES(vec3 graded_bt709, ODTConfig odt_config) {
  const float ACES_DIFFUSE_WHITE = 100.0;

  vec3 untonemapped_ap0 = BT709_TO_AP0_MAT * graded_bt709;
  vec3 untonemapped_graded_ap1 = RRT(untonemapped_ap0);

  float y_in = psycho17_YFFromAP1(untonemapped_graded_ap1);
  vec4 tonemapped_ap1_combined = max(
      vec4(0.0),
      ODT(vec4(untonemapped_graded_ap1, y_in), odt_config, mat3(1.0)) / ACES_DIFFUSE_WHITE);
  vec3 tonemapped_ap1 = tonemapped_ap1_combined.rgb;
  float y_out = tonemapped_ap1_combined.a;

  vec3 luminance_tonemapped_ap1 = untonemapped_graded_ap1 * DivideSafe(y_out, y_in, 0.0);
  vec3 tonemapped_source_bt2020 = BT2020FromAP1(max(vec3(0.0), tonemapped_ap1));
  vec3 tonemapped_lum_bt2020 = BT2020FromAP1(max(vec3(0.0), luminance_tonemapped_ap1));
  float t = clamp((y_out - 0.1) / 0.9, 0.0, 1.0);
  float hue_amount = mix(0.5, 1.0, t);

  tonemapped_ap1 = max(
      vec3(0.0),
      AP1FromBT2020(psycho17_ApplyPurityAndHueFromBT2020(
          tonemapped_source_bt2020,
          tonemapped_lum_bt2020,
          1.0,
          hue_amount,
          0.0,
          1e-7,
          true,
          false)));

  return max(AP1_TO_BT709_MAT * tonemapped_ap1, vec3(0.0));
}

// Preserves DOOM: The Dark Ages' ACES shadow toe up to scene midgray (x_pivot = 0.18),
// then continues linearly at y_pivot / x_pivot into PrismTM's highlight shoulder.
vec3 BuildACESAnchoredHDRInput(vec3 graded_bt709, ODTConfig odt_config, float x_pivot, float y_pivot) {
  const float ACES_DIFFUSE_WHITE = 100.0;
  vec3 aces_toe = max(vec3(0.0), ODTToneMap(graded_bt709, odt_config) / ACES_DIFFUSE_WHITE);
  vec3 scene_scaled = graded_bt709 * (y_pivot / x_pivot);
  return max(vec3(0.0), vec3(
      (graded_bt709.r <= x_pivot) ? aces_toe.r : scene_scaled.r,
      (graded_bt709.g <= x_pivot) ? aces_toe.g : scene_scaled.g,
      (graded_bt709.b <= x_pivot) ? aces_toe.b : scene_scaled.b));
}

// Linear BT.709 untonemapped scene -> linear BT.2020 in nits.
vec3 ToneMapDoomTDA(vec3 untonemapped_bt709) {
  float diffuse_white = RENODX_DIFFUSE_WHITE_NITS;
  float peak = max(RENODX_PEAK_WHITE_NITS / diffuse_white, 1.0);
  const float X_PIVOT = 0.18;
  const float ACES_DIFFUSE_WHITE = 100.0;

  vec3 graded_bt709 = ApplyPreTonemapGrading(untonemapped_bt709, X_PIVOT);
  float graded_lum = luminanceBT709(graded_bt709);

  ODTConfig odt_config = CreateDoomTDAODTConfig(peak, diffuse_white);
  float y_pivot = max(ODTToneMap(X_PIVOT, odt_config) / ACES_DIFFUSE_WHITE, 1e-4);

  vec3 tonemapped_bt709;
  if (RENODX_TONE_MAP_TYPE == DOOM_TDA_TM_PSYCHOV35) {
    // Starfield-style ACES midgray exposure & slope matching: V(0.18) = y_pivot,
    // baseline cone = 0.18 * V'(0.18) / y_pivot, scaled by the user Cone Response slider.
    bool match_midgray = CUSTOM_PSYCHO_VANILLA_MIDGRAY >= 0.5;
    bool match_slope = CUSTOM_PSYCHO_VANILLA_SLOPE >= 0.5;
    float anchor_out = match_midgray ? y_pivot : X_PIVOT;
    float cone_base = 1.0;
    if (match_slope) {
      float dx = X_PIVOT * 0.01;
      float y_lo = ODTToneMap(X_PIVOT - dx, odt_config) / ACES_DIFFUSE_WHITE;
      float y_hi = ODTToneMap(X_PIVOT + dx, odt_config) / ACES_DIFFUSE_WHITE;
      float aces_slope = max((y_hi - y_lo) / (2.0 * dx), 1e-4);
      cone_base = clamp(X_PIVOT * aces_slope / y_pivot, 0.25, 4.0);
    }
    float cone_response = max(cone_base * max(CUSTOM_PSYCHO_CONE_RESPONSE, 1e-4), 1e-4);
    tonemapped_bt709 = PsychoV35Tonemap(
        graded_bt709,
        peak,
        cone_response,
        max(CUSTOM_PSYCHO_PURITY, 0.0),
        vec3(X_PIVOT),
        vec3(anchor_out),
        clamp(CUSTOM_PSYCHO_GAMUT_COMPRESSION, 0.0, 1.0),
        int(CUSTOM_PSYCHO_GAMUT_MODE + 0.5),
        max(CUSTOM_PSYCHO_COMPRESSION, 0.0));
  } else if (RENODX_TONE_MAP_TYPE == DOOM_TDA_TM_PRISM) {
    tonemapped_bt709 = PrismTonemap(
        graded_bt709,
        peak,
        X_PIVOT,
        y_pivot,
        CUSTOM_PRISM_ATTENUATION,
        int(CUSTOM_PRISM_OUTPUT_GAMUT + 0.5));
  } else {
    // DOOM_TDA_TM_VANILLA_PLUS (default)
    tonemapped_bt709 = ToneMapVanillaPlusACES(graded_bt709, odt_config);
  }

  tonemapped_bt709 = ApplyPostTonemapGrading(tonemapped_bt709, graded_lum);

  return max(BT709_TO_BT2020_MAT * tonemapped_bt709, vec3(0.0)) * diffuse_white;
}

#endif  // SRC_DOOMTDA_INCLUDE_TONEMAP_GLSL_

#ifndef SRC_GAMES_DEADSPACE_COLORCUBEINTERPOLATECS_ACES_HLSLI_
#define SRC_GAMES_DEADSPACE_COLORCUBEINTERPOLATECS_ACES_HLSLI_

#include "../common.hlsli"

namespace deadspace {
namespace aces {

// Standard ACES c5 / SSTS reference points (evaluated natively in log2 / stops space)
static const float ACES_MIN_LUM_SDR = 0.02f;
static const float ACES_MID_LUM = 4.8f;
static const float ACES_MAX_LUM_SDR = 48.f;
static const float ACES_MID_GRAY_IN = 0.18f;
static const float ACES_MID_SLOPE = 1.55f;

static const float LOG2_ACES_MIN_SDR = log2(ACES_MIN_LUM_SDR);
static const float LOG2_ACES_MID = log2(ACES_MID_LUM);
static const float LOG2_ACES_MAX_SDR = log2(ACES_MAX_LUM_SDR);
static const float LOG2_MID_GRAY_IN = log2(ACES_MID_GRAY_IN);

// Dead Space vanilla 10k ACES c5 parameters (from ColorCubeInterpolateCS icb)
static const float VANILLA_MIN_Y = 0.0001f;
static const float VANILLA_MAX_Y = 10000.f;
static const float VANILLA_EFFECTIVE_PEAK = 3750.f;  // Effective upper ceiling of grading LUTs (x_clip ~ 56.7)
static const float VANILLA_MID_LOG2 = -3.59411049f;
static const float VANILLA_MAX_LOG2 = 14.4214821f;

static const float LOG2_VANILLA_MIN_Y = log2(VANILLA_MIN_Y);
static const float LOG2_VANILLA_MAX_Y = log2(VANILLA_MAX_Y);
static const float LOG2_VANILLA_EFFECTIVE_PEAK = log2(VANILLA_EFFECTIVE_PEAK + VANILLA_MIN_Y);
static const float VANILLA_SPAN_HIGH = VANILLA_MAX_LOG2 - VANILLA_MID_LOG2;
static const float VANILLA_RCP_KNOT_HIGH = 3.f / VANILLA_SPAN_HIGH;
static const float VANILLA_EXTRA_STOPS = VANILLA_SPAN_HIGH - 18.f;

// Vanilla 10k ACES c5 upper segment 0 (built from the 18-stop RRT knot increment)
static const float VANILLA_HALF_K_HIGH_SLOPE = 18.f * (ACES_MID_SLOPE / 6.f);
static const float3 VANILLA_HIGH_SEG0_COEFS = float3(
    LOG2_ACES_MID - VANILLA_HALF_K_HIGH_SLOPE,
    LOG2_ACES_MID + VANILLA_HALF_K_HIGH_SLOPE,
    LOG2_ACES_MID + 0.90f * (LOG2_VANILLA_MAX_Y - LOG2_ACES_MID));
static const float3 VANILLA_HIGH_SEG0_QUAD = float3(
    0.5f * (VANILLA_HIGH_SEG0_COEFS.x + VANILLA_HIGH_SEG0_COEFS.z) - VANILLA_HIGH_SEG0_COEFS.y,
    VANILLA_HIGH_SEG0_COEFS.y - VANILLA_HIGH_SEG0_COEFS.x,
    0.5f * (VANILLA_HIGH_SEG0_COEFS.x + VANILLA_HIGH_SEG0_COEFS.y));

// Pre-folded quadratic evaluating vanilla upper segment 0 directly in log2(x)
static const float VANILLA_SEG0_K = -VANILLA_MID_LOG2 * VANILLA_RCP_KNOT_HIGH;
static const float3 VANILLA_HIGH_SEG0_LOG2_QUAD = float3(
    VANILLA_HIGH_SEG0_QUAD.x * VANILLA_RCP_KNOT_HIGH * VANILLA_RCP_KNOT_HIGH,
    (2.f * VANILLA_HIGH_SEG0_QUAD.x * VANILLA_SEG0_K + VANILLA_HIGH_SEG0_QUAD.y) * VANILLA_RCP_KNOT_HIGH,
    (VANILLA_HIGH_SEG0_QUAD.x * VANILLA_SEG0_K + VANILLA_HIGH_SEG0_QUAD.y) * VANILLA_SEG0_K
        + VANILLA_HIGH_SEG0_QUAD.z);

// Exact vanilla output and log-slope at scene midgray (x = 0.18, inside segment 0)
static const float VANILLA_MID_T = (LOG2_MID_GRAY_IN - VANILLA_MID_LOG2) * VANILLA_RCP_KNOT_HIGH;
static const float LOG2_VANILLA_MID_Y =
    (VANILLA_HIGH_SEG0_QUAD.x * VANILLA_MID_T + VANILLA_HIGH_SEG0_QUAD.y) * VANILLA_MID_T
    + VANILLA_HIGH_SEG0_QUAD.z;
static const float VANILLA_MID_Y_RAW = exp2(LOG2_VANILLA_MID_Y);
static const float VANILLA_MID_Y = VANILLA_MID_Y_RAW - VANILLA_MIN_Y;
static const float VANILLA_MID_SLOPE =
    (2.f * VANILLA_HIGH_SEG0_QUAD.x * VANILLA_MID_T + VANILLA_HIGH_SEG0_QUAD.y) * VANILLA_RCP_KNOT_HIGH;

// Exact vanilla log2 input where vanilla 10k ACES hits VANILLA_EFFECTIVE_PEAK (inside segment 1)
static const float3 VANILLA_HIGH_SEG1_COEFS = float3(
    VANILLA_HIGH_SEG0_COEFS.y,
    VANILLA_HIGH_SEG0_COEFS.z,
    LOG2_VANILLA_MAX_Y);
static const float3 VANILLA_HIGH_SEG1_QUAD = float3(
    0.5f * (VANILLA_HIGH_SEG1_COEFS.x + VANILLA_HIGH_SEG1_COEFS.z) - VANILLA_HIGH_SEG1_COEFS.y,
    VANILLA_HIGH_SEG1_COEFS.y - VANILLA_HIGH_SEG1_COEFS.x,
    0.5f * (VANILLA_HIGH_SEG1_COEFS.x + VANILLA_HIGH_SEG1_COEFS.y));
static const float VANILLA_CLIP_C = VANILLA_HIGH_SEG1_QUAD.z - LOG2_VANILLA_EFFECTIVE_PEAK;
static const float VANILLA_CLIP_T =
    (2.f * VANILLA_CLIP_C)
    / (-sqrt(VANILLA_HIGH_SEG1_QUAD.y * VANILLA_HIGH_SEG1_QUAD.y - 4.f * VANILLA_HIGH_SEG1_QUAD.x * VANILLA_CLIP_C)
       - VANILLA_HIGH_SEG1_QUAD.y);
static const float VANILLA_LOG2_CLIP_X = VANILLA_MID_LOG2 + (1.f + VANILLA_CLIP_T) / VANILLA_RCP_KNOT_HIGH;

// One half (3 quadratic B-spline segments, 5 control points) of an ACES c5 spline in log2 space.
// Pre-biased knot mapping (kc = mad(log2_x, rcp_knot_inc, knot_bias)) and float4 + float packing
// keep all coefficients in registers with no SM 5.0 indexable temp spills.
struct SplineHalf {
  float rcp_knot_inc;
  float knot_bias;    // -log2_x0 * rcp_knot_inc
  float4 coefs_0123;  // (c0, c1, c2, c3)
  float coef_4;       // c4
};

struct ODTConfig {
  float min_y;
  float min_log2;
  float peak_log2;
  float low_log2_min;
  float high_log2_max;
  SplineHalf low;   // [low_log2_min, VANILLA_MID_LOG2]
  SplineHalf high;  // [LOG2_MID_GRAY_IN, high_log2_max]
};

// Converts 3 consecutive B-spline control points to quadratic coefficients (a, b, c) for a*t^2 + b*t + c.
float3 GetQuadratic(float3 cf) {
  float b = cf.y - cf.x;
  return float3(
      mad(0.5f, cf.x + cf.z, -cf.y),
      b,
      mad(0.5f, b, cf.x));
}

// Selects control points (c[j], c[j+1], c[j+2]) for j = floor(kc) in [0, 2] using register-only moves.
float3 SelectSegmentCoefs(float kc, float4 c0123, float c4) {
  return (kc < 1.f) ? c0123.xyz : ((kc < 2.f) ? c0123.yzw : float3(c0123.zw, c4));
}

float EvalSplineHalf(float log2_x, SplineHalf half_spline) {
  float kc = mad(log2_x, half_spline.rcp_knot_inc, half_spline.knot_bias);
  float t = kc - floor(kc);
  float3 q = GetQuadratic(SelectSegmentCoefs(kc, half_spline.coefs_0123, half_spline.coef_4));
  return mad(mad(q.x, t, q.y), t, q.z);
}

ODTConfig CreateODTConfig(float min_y, float max_y) {
  // 1. Lower half (shadows, depends only on min_y)
  float min_log2 = log2(min_y);
  float s_low = saturate((min_log2 - LOG2_VANILLA_MIN_Y) * (1.f / (LOG2_ACES_MIN_SDR - LOG2_VANILLA_MIN_Y)));
  float min_stop = mad(s_low, 8.5f, -15.f);  // lerp(-15, -6.5, s_low)
  float pct_low = mad(s_low, 0.17f, 0.18f);  // lerp(0.18, 0.35, s_low)
  float low_span = -min_stop;
  float half_k_low_slope = low_span * (ACES_MID_SLOPE / 6.f);
  float low_log2_min = VANILLA_MID_LOG2 - low_span;

  SplineHalf low;
  low.rcp_knot_inc = 3.f / low_span;
  low.knot_bias = -low_log2_min * low.rcp_knot_inc;
  low.coefs_0123 = float4(
      min_log2,
      min_log2,
      mad(pct_low, LOG2_ACES_MID - min_log2, min_log2),
      LOG2_ACES_MID - half_k_low_slope);
  low.coef_4 = LOG2_ACES_MID + half_k_low_slope;

  // 2. Uncapped ACES reference upper half
  // Map target peak on [48, 3750] to ACES [48, 10000] in log space so 3750 nits matches vanilla 10k ACES.
  float target_peak_raw = max(max_y + min_y, VANILLA_MID_Y_RAW + 1e-3f);
  float peak_log2 = log2(target_peak_raw);
  float s_high = max((peak_log2 - LOG2_ACES_MAX_SDR) * (1.f / (LOG2_VANILLA_EFFECTIVE_PEAK - LOG2_ACES_MAX_SDR)), 0.f);
  float s_high_sat = min(s_high, 1.f);

  float unc_log2_max_y = mad(s_high, LOG2_VANILLA_MAX_Y - LOG2_ACES_MAX_SDR, LOG2_ACES_MAX_SDR);
  float unc_stop = mad(s_high_sat, 11.5f, 6.5f);  // lerp(6.5, 18, s_high_sat)
  float unc_pct = mad(s_high_sat, 0.01f, 0.89f);  // lerp(0.89, 0.90, s_high_sat)
  float unc_half_k_slope = unc_stop * (ACES_MID_SLOPE / 6.f);
  float unc_span = unc_stop + VANILLA_EXTRA_STOPS;
  float unc_log2_max_x = VANILLA_MID_LOG2 + unc_span;

  SplineHalf uncapped;
  uncapped.rcp_knot_inc = 3.f / unc_span;
  uncapped.knot_bias = -VANILLA_MID_LOG2 * uncapped.rcp_knot_inc;
  uncapped.coefs_0123 = float4(
      LOG2_ACES_MID - unc_half_k_slope,
      LOG2_ACES_MID + unc_half_k_slope,
      mad(unc_pct, unc_log2_max_y - LOG2_ACES_MID, LOG2_ACES_MID),
      unc_log2_max_y);
  uncapped.coef_4 = unc_log2_max_y;

  // 3. Clip-adjusted upper half anchored C1-continuously at midgray (x = 0.18)
  // x = 0.18 is always inside segment 0 of uncapped (t <= 0.52).
  float t_mid = mad(LOG2_MID_GRAY_IN, uncapped.rcp_knot_inc, uncapped.knot_bias);
  float3 q_mid = GetQuadratic(uncapped.coefs_0123.xyz);
  float unc_mid_y = mad(mad(q_mid.x, t_mid, q_mid.y), t_mid, q_mid.z);

  float high_log2_max = max(min(unc_log2_max_x, VANILLA_LOG2_CLIP_X), LOG2_MID_GRAY_IN + 1e-4f);
  float y_at_cap = unc_log2_max_y;
  float s_at_cap = 0.f;
  if (high_log2_max < unc_log2_max_x) {
    float kc = mad(high_log2_max, uncapped.rcp_knot_inc, uncapped.knot_bias);
    float t = kc - floor(kc);
    float3 q_cap = GetQuadratic(SelectSegmentCoefs(kc, uncapped.coefs_0123, uncapped.coef_4));
    y_at_cap = mad(mad(q_cap.x, t, q_cap.y), t, q_cap.z);
    s_at_cap = mad(2.f * q_cap.x, t, q_cap.y) * uncapped.rcp_knot_inc;
  }
  float y_at_mid = EvalSplineHalf(0.5f * (LOG2_MID_GRAY_IN + high_log2_max), uncapped);

  float scale_y = (peak_log2 - LOG2_VANILLA_MID_Y) / max(y_at_cap - unc_mid_y, 1e-6f);
  float top_slope = s_at_cap * scale_y;
  float ly_mid = mad(y_at_mid - unc_mid_y, scale_y, LOG2_VANILLA_MID_Y);

  float high_span = high_log2_max - LOG2_MID_GRAY_IN;
  float k = high_span * (1.f / 3.f);
  float mid_k = VANILLA_MID_SLOPE * k;
  float top_k = top_slope * k;
  float c0 = mad(-0.5f, mid_k, LOG2_VANILLA_MID_Y);
  float c1 = mad(0.5f, mid_k, LOG2_VANILLA_MID_Y);
  float c3 = mad(-0.5f, top_k, peak_log2);
  float c4 = mad(0.5f, top_k, peak_log2);
  float c2_raw = mad(-0.125f, c1 + c3, ly_mid) * (4.f / 3.f);
  float c2_min = 0.5f * (c1 + c3);
  float c2_max = min(c1 + mid_k, c3 - top_k);
  float c2 = clamp(c2_raw, c2_min, max(c2_min, c2_max));

  SplineHalf high;
  high.rcp_knot_inc = 3.f / high_span;
  high.knot_bias = -LOG2_MID_GRAY_IN * high.rcp_knot_inc;
  high.coefs_0123 = float4(c0, c1, c2, c3);
  high.coef_4 = c4;

  ODTConfig result;
  result.min_y = min_y;
  result.min_log2 = min_log2;
  result.peak_log2 = peak_log2;
  result.low_log2_min = low_log2_min;
  result.high_log2_max = high_log2_max;
  result.low = low;
  result.high = high;
  return result;
}

float ODTToneMap(float x, ODTConfig config) {
  float log2_x = log2(max(x, renodx::math::FLT_MIN));
  float log2_y;
  if (log2_x <= config.low_log2_min) {
    log2_y = config.min_log2;
  } else if (log2_x < VANILLA_MID_LOG2) {
    log2_y = EvalSplineHalf(log2_x, config.low);
  } else if (log2_x <= LOG2_MID_GRAY_IN) {
    log2_y = mad(mad(VANILLA_HIGH_SEG0_LOG2_QUAD.x, log2_x, VANILLA_HIGH_SEG0_LOG2_QUAD.y),
                 log2_x,
                 VANILLA_HIGH_SEG0_LOG2_QUAD.z);
  } else if (log2_x < config.high_log2_max) {
    log2_y = EvalSplineHalf(log2_x, config.high);
  } else {
    log2_y = config.peak_log2;
  }
  float raw = min(exp2(log2_y), 65535.f);
  return max(0.f, raw - config.min_y);
}

// Keep scalar 3x dispatch: verified on RTX 5080 (SM120) SASS to use 11 fewer GPRs (27 vs 38)
// and 18-42% fewer dynamic instructions on coherent warps than a branchless float3 generator.
float3 ODTToneMap(float3 rgb, ODTConfig config) {
  return float3(
      ODTToneMap(rgb.r, config),
      ODTToneMap(rgb.g, config),
      ODTToneMap(rgb.b, config));
}

}  // namespace aces
}  // namespace deadspace

#endif  // SRC_GAMES_DEADSPACE_COLORCUBEINTERPOLATECS_ACES_HLSLI_

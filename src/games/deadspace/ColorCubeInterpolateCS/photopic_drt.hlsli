#ifndef PHOTOPIC_DRT_HLSLI_
#define PHOTOPIC_DRT_HLSLI_

/*
 * Copyright (C) 2026 Musa Haji
 * SPDX-License-Identifier: MIT
 */

// Stage 2 Yf-preserving gamut compression strength (0 = bypass Stage 2/3,
// 1 = full compression into config.gamut_to_xyz).
#ifndef PHOTOPIC_DRT_GAMUT_COMPRESSION_STRENGTH
#define PHOTOPIC_DRT_GAMUT_COMPRESSION_STRENGTH 1.f
#endif

// Helmholtz-Kohlrausch luminance compensation when Stage 2 compresses OOG
// saturation (0 = constant Yf, 1 = full H-K).
#ifndef PHOTOPIC_DRT_HK_COMPENSATION_STRENGTH
#define PHOTOPIC_DRT_HK_COMPENSATION_STRENGTH 1.f
#endif

// PhotopicDRT: Standalone display rendering transform in D65-normalized
// CIE CAM16 M16. Zero external includes; diffuse-white-relative I/O.
//
// Pipeline:
//   1. Per-channel M16 grading and highlight shoulder anchored at
//      anchor_in -> anchor_out (https://www.desmos.com/calculator/ovt6nff5au).
//   2. Yf-preserving 6-face gamut compression into an arbitrary D65 target
//      gamut [0, peak]^3 along M16^(1/3) opponent rays (Yf = Stockman-Sharpe
//      2-deg V*(lambda)).
//   3. Optional zero-trig Hellwig, Stolitzka & Fairchild (2022) CAM16-HK
//      luminance compensation on OOG-compressed pixels, capped to peak.
//
// Design rationale:
//   - Why not retinal-cone simulation:
//     Retinal cones emit locally adapted graded membrane potentials and do
//     not saturate like a global display LUT at monitor luminances; the
//     optic nerve carries 6 half-rectified spatial center-surround RGC
//     channels (Lum, RG, BY ON/OFF), and physiological Bezold-Brucke shifts
//     arise from differential opponent-pathway nonlinearity (Yager & Taylor
//     1970, https://link.springer.com/article/10.3758/BF03208666; Akita &
//     Ejima 1988,
//     https://www.jstage.jst.go.jp/article/psysoc/31/2/31_1988.63/_article)
//     rather than independent cone clipping. Meanwhile, a real-time
//     per-pixel / 3D-LUT transform cannot run spatial RGC pyramids (and
//     games already run spatial local exposure and bloom upstream). PhotopicDRT therefore
//     treats M16 strictly as a well-behaved 3x3 working basis and uses
//     neutral-surround psychophysical models as engineering approximations,
//     not biophysical retinal simulation.
//   - Why highlight hue skew is wanted, and its directions across peaks:
//     Real-world emissives and sunlight (10,000-100,000+ nits) are far
//     brighter than displays (100-1,000 nits), so the viewer's eyes do not
//     receive the real-world intensity. A strictly hue-locked curve clips
//     bright primaries into flat, chalky highlights, whereas per-channel
//     M16 compression shifts warm highlights toward high-luminance yellow
//     and automatically backs off as display peak rises. Measured on 10x
//     bright BT.709 lights into DCI-P3 (Oklab dH, neutral defaults):
//       * Red -> Orange/Yellow: +24.5 deg (SDR 1.0), +16.0 deg (400 nits),
//         +8.1 deg (1000 nits), +2.1 deg (4000 nits).
//       * Orange -> Yellow: +31.6 deg (SDR) -> +5.7 deg (4000 nits).
//       * Green -> Yellow: -17.5 deg (SDR) -> -4.1 deg (4000 nits).
//       * Blue -> gentle Cyan/White: -12.5 deg (SDR), -3.8 deg (1000 nits),
//         -1.1 deg (4000 nits) -- avoiding violent cyan clipping.
//       * Cyan (-3.0 deg at 1000 nits) and Magenta (+5.0 deg toward pink/
//         red) stay away from low-luminance Blue, where the tight B = peak
//         ceiling of [0, peak]^3 forces heavy desaturation.
//     Stage 2's cube-root opponent rays preserve Stage 1's highlight hue
//     flight within ~0.3 deg while rolling smoothly into the target gamut.
//
// Design choices and rejected alternatives:
//   - CAM16 M16 over unsharpened Stockman-Sharpe / HPE LMS:
//     Unsharpened LMS^-1 has strong +S -> X coupling (~+0.40), twisting
//     bright Blue ~-15 deg toward Cyan under per-channel compression. M16
//     (Li et al. 2017; open-access CAM16 formulation:
//     https://arxiv.org/abs/1802.06067) is a mathematically optimized
//     spectrally sharpened chromatic-adaptation basis (~+0.15 coupling)
//     that stays strictly positive on the CIE 1931 spectral locus, holds
//     pure P3 Blue within ~-0.6 deg under Michaelis-Menten compression,
//     and unifies all three stages. Luminance Yf
//     uses Stockman-Sharpe 2-deg V*(lambda) (Stockman & Sharpe 2000;
//     Sharpe et al. 2005 / CIE 170-2:
//     https://github.com/colour-science/colour/blob/v0.4.7/colour/colorimetry/transformations.py#L289-L293),
//     whose weights are strictly positive on all three M16 channels (unlike
//     CIE 1931 Y in M16, whose third weight is negative).
//   - Wide M16 + Stage 2 over pure target-gamut inset, inset/outset +
//     hard clip (AgX / Prism), scalar + hue tables, or explicit RG/YB:
//     * Pure target-gamut inset stays non-negative for in-gamut inputs but
//       sacrifices saturation headroom near the boundary and still needs a
//       policy when scene light starts wider than the display (e.g.
//       BT.2020/AP1 -> DCI-P3/BT.709).
//     * Inset + outset + hard clip restores midtone punch via negative
//       off-diagonals (the same Euclidean 3x3 boundary crossing as
//       M16 -> target_rgb), but hard clipping creates visible ridges and
//       hue kinks on bright game emissives.
//     * Scalar luminance + hue tables require ad-hoc per-hue fits, while
//       explicit opponent RG/YB nonlinearities do not align with
//       [0, peak]^3 (pushing bright cyan/magenta into the blue ceiling)
//       and risk shifting midtone skin/foliage hues.
//     * M16 + Stage 2 keeps one display-independent Stage 1 basis (leaving
//       r <= 0.80 >99.5% untouched) and rolls off all 6 display faces
//       smoothly into any gamut_to_xyz without creases.
//   - Bounded midtone contrast + linear-headroom log-normal shoulder over
//     unbounded Naka-Rushton or exp2 CInfinityRollOff:
//     An unbounded c > 1 curve inflates diffuse white and upper midtones
//     as display peak rises (400 -> 10000 nits). Relaxing contrast smoothly
//     toward highlights (1.0 neutral) above mid gray keeps diffuse white
//     consistent across peaks while carrying a proportional midtone boost
//     upward. The linear-headroom log-normal shoulder (u = exp2(stops) - 1,
//     default highlight_rolloff = 1.35) tracks Michaelis-Menten (n = 1)
//     behavior with C-infinity anchor continuity and much lower
//     third-derivative jerk and primary saturation pinch than exp2-based
//     CInfinityRollOff.
//   - Post-shoulder M16^(1/3) saturation + opponent rays over linear RGB
//     lerp, pre-tonemap log-ratio (m16/Yf)^s, or Oklab / IPT:
//     Linear RGB lerp suffers Abney blue-to-purple drift and slams channels
//     into 0 early on boosts. Pre-tonemap (m16 / Yf)^s bends midtone Orange
//     ~-7 deg (L and M sit close while S drops exponentially) and makes
//     channels hit the per-channel shoulder at mismatched stops, twisting
//     hot highlights 6-13 deg while leaving them more saturated instead of
//     rolling to white. Post-shoulder M16^(1/3) scaling stays uniform in
//     chroma (< 2 deg drift), cuts uniform-patch Abney error ~2.5x vs.
//     linear rays (cf. Mizokami et al. 2006,
//     https://pmc.ncbi.nlm.nih.gov/articles/PMC2583218/), needs no extra
//     color-space round-trips, has an exact cubic inverse (v^3) for
//     matrix-free Newton that preserves Yf analytically, and lets Stage 2's
//     narrowing upper hull taper boosted hot highlights back to ~1.00x at
//     0.0 deg drift. Stage 2 uses 1/3 (2.26 deg avg Abney error vs.
//     2.41 deg for 0.42) with q = 32 corner-smoothed hull and asymmetric
//     p = 16 in-gamut / p = 8 OOG thresholdless roll-off (pure boundary
//     primaries r = 1 pull inward ~6% for seam-free OOG gradation).
//   - Optional Stage 3 Hellwig 2022 CAM16-HK over Nayatani (1997) or
//     CIELAB Fairchild-Pirrotta (1991):
//     Runs only when Stage 2 actually compresses an OOG color
//     (final_s < 0.9995; bypassed on in-gamut pixels) to counter apparent
//     darkening under desaturation, and can be disabled
//     (PHOTOPIC_DRT_HK_COMPENSATION_STRENGTH 0) for pure constant-Yf
//     compression. Fairchild-Pirrotta goes negative above diffuse white
//     (Y > 1), and Nayatani's luminance-invariant u'v' H-K overpredicts on
//     wide-gamut displays. Hellwig 2022 (Hellwig, Stolitzka & Fairchild
//     2022;
//     https://github.com/colour-science/colour/blob/v0.4.7/colour/appearance/hellwig2022.py)
//     runs directly in M16 (0.42 exponent verbatim) and decays cleanly at
//     HDR highlights. Configured for Dim surround at L_A = 20 cd/m^2 (20%
//     of 100 nits, matching ACES 2.0); because F_L nearly cancels in the
//     J_HK ratio, the H-K boost stays within ~0.5% across 80-1000 nits
//     diffuse white even on heavily compressed wide-gamut blue.
//
// Validation summary:
//   - Working basis: Tested Michaelis-Menten (n = 1.0) and Valeton-van
//     Norren (n = 0.74) per-channel compression across M16, Stockman-Sharpe
//     (CIE 170-2 / Wuerger 2020), HPE, and Smith-Pokorny. Under Michaelis-
//     Menten compression, M16 holds pure P3 Blue within ~-0.6 deg (vs.
//     ~-15 deg in unsharpened LMS) and halves mid-gray max hue error.
//   - Gamut rays: Uniform-patch Abney sweeps across M16^(1/3) (2.26 deg
//     avg) vs. M16^0.42 (2.41 deg) and linear M16 (5.65 deg).
//   - Shoulder & precision: Cross-peak benchmarks (203-10000 nits; 3.3 nits
//     diffuse-white drift from 4k -> 10k), third-derivative jerk |d3|
//     (0.041 vs. 0.103-0.152 for CInfinityRollOff), 6-primary saturation
//     smoothness, and float32 cancellation up to ~1e8 headroom (1 ULP).
//   - H-K & portability: ~0.5% worst-case Hellwig 2022 H-K boost variance
//     across 80-1000 nits diffuse white; verified /WX across FXC SM5, DXC
//     SM6.0/6.6, SPIR-V, and Slang.
//
// Contract, limitations, and non-goals:
//   - Single-pixel, static D65 neutral-surround scope: Stage 2 Abney rays
//     and Stage 3 CAM16-HK are isolated-patch, neutral-surround
//     approximations rather than spatially local appearance models, and
//     Stage 2 is a practical Euclidean boundary roll-off rather than a
//     non-Euclidean transport model. Intentionally omits spatial RGC
//     filtering, temporal adaptation, glare, cone noise, scotopic/Purkinje
//     rod shifts, and absolute-luminance Hunt/Stevens scaling (keeping the
//     authored look scale-invariant across 400-10000 nits peaks).
//   - Input sanitization: BT.709, DCI-P3, BT.2020, AP1, and the CIE 1931
//     spectral locus all sit strictly inside M16 >= 0 (0% touched).
//     Non-positive Yf luminance zeroes cleanly to black; positive-Yf
//     negative-M16 inputs (e.g. imaginary AP0 Blue or aggressive
//     negative-RGB grading) project onto M16 >= 0 at constant Yf (C0;
//     optional smooth precompression deferred to future work).
//   - Inputs and parameters are trusted finite values; callers enforce
//     valid parameter ranges and avoid extreme white_clip that overflows
//     exp2(clip_stops) in float32 (no runtime parameter clamps).
//   - Entry points: ApplyBT709, ApplyBT2020, ApplyAP1 (overloaded for both
//     Config and PreparedConfig).
namespace photopic_drt {

// ---------------------------------------------------------------------------
// 1. Internal color matrices, math helpers, and curve primitives
// ---------------------------------------------------------------------------

namespace internal {

// -- Color matrices and luminance weights --

// CIE CAM16 spectrally sharpened working matrix M16 (Li et al. 2017; CAM16
// formulation: https://arxiv.org/abs/1802.06067).
static const float3x3 XYZ_TO_M16_MAT = float3x3(
    0.401288f, 0.650173f, -0.051461f,
    -0.250268f, 1.204414f, 0.045854f,
    -0.002079f, 0.048952f, 0.953127f);
static const float3x3 M16_TO_XYZ_MAT = float3x3(
    1.8620678551f, -1.0112546305f, 0.1491867754f,
    0.3875265432f, 0.6214474419f, -0.0089739852f,
    -0.0158414989f, -0.0341229380f, 1.0499644369f);

static const float2 D65_XY = float2(0.3127f, 0.3290f);
static const float3 D65_XYZ = float3(D65_XY.x / D65_XY.y, 1.f, (1.f - D65_XY.x - D65_XY.y) / D65_XY.y);
static const float3x3 D65_TO_D60_MAT = float3x3(
    1.01303493f, 0.00610525766f, -0.0149709433f,
    0.00769822997f, 0.998163342f, -0.00503203831f,
    -0.00284131732f, 0.00468515651f, 0.924506127f);
static const float3x3 D60_TO_D65_MAT = float3x3(
    0.9872239937f, -0.0061132284f, 0.0159532879f,
    -0.0075983716f, 1.0018614950f, 0.0053300357f,
    0.0030725769f, -0.0050959614f, 1.0816806153f);

static const float3x3 BT709_TO_XYZ_MAT = float3x3(
    0.4123907993f, 0.3575843394f, 0.1804807884f,
    0.2126390059f, 0.7151686788f, 0.0721923154f,
    0.0193308187f, 0.1191947798f, 0.9505321522f);
static const float3x3 XYZ_TO_BT709_MAT = float3x3(
    3.2409699419f, -1.5373831776f, -0.4986107603f,
    -0.9692436363f, 1.8759675015f, 0.0415550574f,
    0.0556300797f, -0.2039769589f, 1.0569715142f);
static const float3x3 DCI_P3_TO_XYZ_MAT = float3x3(
    0.4865709486f, 0.2656676932f, 0.1982172852f,
    0.2289745641f, 0.6917385218f, 0.0792869141f,
    0.0000000000f, 0.0451133819f, 1.0439443689f);
static const float3x3 BT2020_TO_XYZ_MAT = float3x3(
    0.6369580483f, 0.1446169036f, 0.1688809752f,
    0.2627002120f, 0.6779980715f, 0.0593017165f,
    0.0000000000f, 0.0280726930f, 1.0609850577f);
static const float3x3 XYZ_TO_BT2020_MAT = float3x3(
    1.7166511880f, -0.3556707838f, -0.2533662814f,
    -0.6666843518f, 1.6164812366f, 0.0157685458f,
    0.0176398574f, -0.0427706133f, 0.9421031212f);
static const float3x3 AP1_TO_XYZ_MAT = float3x3(
    0.6624541811f, 0.1340042065f, 0.1561876870f,
    0.2722287168f, 0.6740817658f, 0.0536895174f,
    -0.0055746495f, 0.0040607335f, 1.0103391003f);
static const float3x3 XYZ_TO_AP1_MAT = float3x3(
    1.6410233797f, -0.3248032942f, -0.2364246952f,
    -0.6636628587f, 1.6153315917f, 0.0167563477f,
    0.0117218943f, -0.0082844420f, 0.9883948585f);

// Stockman-Sharpe 2-deg LMS fit and photopic luminance V*(lambda) weights.
static const float3x3 XYZ_TO_STOCKMAN_LMS_MAT = float3x3(
    0.2670502842655792f, 0.8471990148492798f, -0.03470416612462053f,
    -0.38706882411220156f, 1.165429935890458f, 0.10302286696614202f,
    0.026727793989083093f, -0.02729131667566509f, 0.5333267257603284f);
static const float3 STOCKMAN_LMS_TO_YF = float3(0.68990272f, 0.34832189f, 0.f);

static const float3x3 BT709_TO_M16_MAT = mul(XYZ_TO_M16_MAT, BT709_TO_XYZ_MAT);
static const float3 WHITE_M16 = mul(BT709_TO_M16_MAT, 1.f.xxx);
static const float3x3 XYZ_TO_M16_D65_MAT = float3x3(
    XYZ_TO_M16_MAT[0] / WHITE_M16.x,
    XYZ_TO_M16_MAT[1] / WHITE_M16.y,
    XYZ_TO_M16_MAT[2] / WHITE_M16.z);
static const float3x3 M16_D65_TO_XYZ_MAT = float3x3(
    M16_TO_XYZ_MAT[0] * WHITE_M16,
    M16_TO_XYZ_MAT[1] * WHITE_M16,
    M16_TO_XYZ_MAT[2] * WHITE_M16);
static const float3x3 BT709_TO_M16_D65_MAT = mul(XYZ_TO_M16_D65_MAT, BT709_TO_XYZ_MAT);
static const float3x3 BT2020_TO_M16_D65_MAT = mul(XYZ_TO_M16_D65_MAT, BT2020_TO_XYZ_MAT);
static const float3x3 AP1_TO_M16_D65_MAT = mul(XYZ_TO_M16_D65_MAT, mul(D60_TO_D65_MAT, AP1_TO_XYZ_MAT));
static const float3x3 XYZ_D65_TO_AP1_MAT = mul(XYZ_TO_AP1_MAT, D65_TO_D60_MAT);

static const float3 RAW_YF_WEIGHTS = mul(mul(STOCKMAN_LMS_TO_YF, XYZ_TO_STOCKMAN_LMS_MAT), M16_TO_XYZ_MAT) * WHITE_M16;
static const float3 YF_AXIS_WEIGHTS = RAW_YF_WEIGHTS / (RAW_YF_WEIGHTS.x + RAW_YF_WEIGHTS.y + RAW_YF_WEIGHTS.z);

// -- Scalar, vector, and matrix math helpers --

static const float FLOAT_MIN_NORMAL = 1.17549435e-38f;

float Min3(float3 v) {
  return min(v.x, min(v.y, v.z));
}

float Max3(float3 v) {
  return max(v.x, max(v.y, v.z));
}

#if defined(VULKAN) || defined(__SLANG__)
#define PHOTOPIC_DRT_USE_SELECT 1
#elif defined(__SHADER_TARGET_MAJOR)
#if __SHADER_TARGET_MAJOR >= 6
#define PHOTOPIC_DRT_USE_SELECT 1
#endif
#endif

#ifdef PHOTOPIC_DRT_USE_SELECT
#undef PHOTOPIC_DRT_USE_SELECT
#define PHOTOPIC_DRT_SELECT_GENERATOR(B, T)            \
  T Select(B condition, T true_value, T false_value) { \
    return select(condition, true_value, false_value); \
  }
#else
#define PHOTOPIC_DRT_SELECT_GENERATOR(B, T)            \
  T Select(B condition, T true_value, T false_value) { \
    return condition ? true_value : false_value;       \
  }
#endif
PHOTOPIC_DRT_SELECT_GENERATOR(bool, float)
PHOTOPIC_DRT_SELECT_GENERATOR(bool3, float3)
#undef PHOTOPIC_DRT_SELECT_GENERATOR

float3 Select(bool3 condition, float true_value, float false_value) {
  return Select(condition, true_value.xxx, false_value.xxx);
}

float3x3 Invert3x3(float3x3 m) {
  float a = m[0][0], b = m[0][1], c = m[0][2];
  float d = m[1][0], e = m[1][1], f = m[1][2];
  float g = m[2][0], h = m[2][1], i = m[2][2];

  float A = e * i - f * h;
  float B = -(d * i - f * g);
  float C = d * h - e * g;
  float D = -(b * i - c * h);
  float E = a * i - c * g;
  float F = -(a * h - b * g);
  float G = b * f - c * e;
  float H = -(a * f - c * d);
  float I = a * e - b * d;

  float det = a * A + b * B + c * C;
  float inv_det = (det != 0.f) ? (1.f / det) : 0.f;
  return float3x3(
             A, D, G,
             B, E, H,
             C, F, I)
         * inv_det;
}

// -- Log-normal curve primitives --

// 5-coeff rational erf fit (max error 1.44e-6) using the logistic identity
// 0.5 * tanh(a) + 0.5 = 1 / (1 + exp(-2 * a)). Kept over tanh() because tanh()
// cancels to 0 past x = -5.5, whereas exp(-2 * a) keeps float32 tail precision
// down to ~2e-19 at x = -8.5 for the complementary CDF bar_hi.
#define PHOTOPIC_DRT_NORMAL_CDF_GENERATOR(T)                      \
  T NormalCdfFromScaled(T x) {                                    \
    x = clamp(x, -8.5f, 8.5f);                                    \
    T x2 = x * x;                                                 \
    T arg = x * (1.128388f + x2 * (0.3982305f + x2 * 0.0365043f)) \
            / (1.f + x2 * (0.261925f + x2 * 0.0084701f));         \
    return 1.f / (1.f + exp(-2.f * arg));                         \
  }
PHOTOPIC_DRT_NORMAL_CDF_GENERATOR(float)
PHOTOPIC_DRT_NORMAL_CDF_GENERATOR(float3)
#undef PHOTOPIC_DRT_NORMAL_CDF_GENERATOR

// Integral of the log-normal CDF parameterized by:
//   mean       = pivot * exp(0.5 * sigma^2)
//   log2_scale = ln(2) / (sqrt(2) * sigma)
//   half_sigma = 0.5 * sigma / sqrt(2)
static const float LN2_INV_SQRT2 = log(2.f) / sqrt(2.f);
static const float HALF_INV_SQRT2 = 0.5f / sqrt(2.f);
static const float GRADE_PIVOT_STOPS = 1.5f;
static const float GRADE_SIGMA = 0.65f;
static const float GRADE_MEAN_SCALE = exp(0.5f * GRADE_SIGMA * GRADE_SIGMA);
static const float GRADE_MEAN_STOPS = GRADE_PIVOT_STOPS * GRADE_MEAN_SCALE;
static const float GRADE_INV_MEAN_STOPS = 1.f / GRADE_MEAN_STOPS;
static const float GRADE_LOG2_SCALE = LN2_INV_SQRT2 / GRADE_SIGMA;
static const float GRADE_HALF_SIGMA = HALF_INV_SQRT2 * GRADE_SIGMA;

#define PHOTOPIC_DRT_LOG_NORMAL_RAMP_GENERATOR(B, T)            \
  T LogNormalRampFromMean(T t, float inv_mean, float mean,      \
                          float log2_scale, float half_sigma) { \
    const B pos = t > 0.f;                                      \
    T safe_t = Select(pos, t, (T)1.f);                          \
    T mid = log2(safe_t * inv_mean) * log2_scale;               \
    T value = safe_t * NormalCdfFromScaled(mid + half_sigma)    \
              - mean * NormalCdfFromScaled(mid - half_sigma);   \
    return Select(pos, value, (T)0.f);                          \
  }
PHOTOPIC_DRT_LOG_NORMAL_RAMP_GENERATOR(bool, float)
PHOTOPIC_DRT_LOG_NORMAL_RAMP_GENERATOR(bool3, float3)
#undef PHOTOPIC_DRT_LOG_NORMAL_RAMP_GENERATOR

}  // namespace internal

// ---------------------------------------------------------------------------
// 2. Public color constants and target gamuts
// ---------------------------------------------------------------------------

static const float3x3 XYZ_TO_M16_MAT = internal::XYZ_TO_M16_MAT;
static const float3x3 M16_TO_XYZ_MAT = internal::M16_TO_XYZ_MAT;
static const float3x3 BT709_TO_M16_MAT = internal::BT709_TO_M16_MAT;
static const float3 WHITE_M16 = internal::WHITE_M16;
static const float3x3 M16_TO_BT709_MAT = mul(internal::XYZ_TO_BT709_MAT, internal::M16_TO_XYZ_MAT);

namespace gamut {

// Builds a D65-balanced target-RGB-to-XYZ matrix from CIE 1931 xy primaries.
float3x3 FromPrimaries(float2 red_xy, float2 green_xy, float2 blue_xy) {
  float3x3 primaries = float3x3(
      red_xy.x / red_xy.y, green_xy.x / green_xy.y, blue_xy.x / blue_xy.y,
      1.f, 1.f, 1.f,
      (1.f - red_xy.x - red_xy.y) / red_xy.y,
      (1.f - green_xy.x - green_xy.y) / green_xy.y,
      (1.f - blue_xy.x - blue_xy.y) / blue_xy.y);
  float3 scale = mul(internal::Invert3x3(primaries), internal::D65_XYZ);
  return float3x3(
      primaries[0] * scale,
      primaries[1] * scale,
      primaries[2] * scale);
}

// Built-in D65 target gamut matrices (target RGB -> CIE XYZ).
static const float3x3 BT709 = internal::BT709_TO_XYZ_MAT;
static const float3x3 DCI_P3 = internal::DCI_P3_TO_XYZ_MAT;
static const float3x3 BT2020 = internal::BT2020_TO_XYZ_MAT;

}  // namespace gamut

// ---------------------------------------------------------------------------
// 3. Configuration and precomputation
// ---------------------------------------------------------------------------

// Callers must enforce valid parameter ranges:
//   peak > anchor_out > 0, anchor_in > 0, white_clip > anchor_in, exposure >= 0,
//   contrast > 0, highlights > 0, shadows in [0, 2] (higher = brighter),
//   flare in [0, 1.5], highlight_rolloff in [0.25, 2.5],
//   saturation >= 0, blowout in [0, 1].
struct Config {
  float peak;               // Peak-to-diffuse-white ratio (peak_nits / diffuse_white_nits)
  float anchor_in;          // Scene mid-gray input anchor (default 0.18)
  float anchor_out;         // Display mid-gray output anchor (default 0.18)
  float exposure;           // Pre-tonemap linear scale (typical UI [0, 2], neutral 1)
  float contrast;           // Mid-gray log-slope multiplier (typical UI (0, 2], neutral 1)
  float highlights;         // Upper-highlight target slope (UI (0, 2], neutral 1; higher = brighter)
  float shadows;            // Shadow-toe factor (UI [0, 2], neutral 1; higher = brighter)
  float flare;              // Deep-black flare compensation (UI [0, 1], neutral 0; higher = darker)
  float highlight_rolloff;  // Shoulder log-normal width (UI [0.25, 2.5], default 1.35; higher = softer)
  float white_clip;         // Scene value reaching peak (default 100, or LUT input ceiling)
  float saturation;         // M16^(1/3) opponent chroma scale (typical UI [0, 2], neutral 1)
  float blowout;            // Analytic highlight desaturation (UI [0, 1], neutral 0)
  float3x3 gamut_to_xyz;    // D65 target RGB -> CIE XYZ (use gamut::* or gamut::FromPrimaries)
};

Config CreateConfig(float peak = 1000.f / 203.f) {
  Config config;
  config.peak = peak;
  config.anchor_in = 0.18f;
  config.anchor_out = 0.18f;
  config.exposure = 1.f;
  config.contrast = 1.f;
  config.highlights = 1.f;
  config.shadows = 1.f;
  config.flare = 0.f;
  config.highlight_rolloff = 1.35f;
  config.white_clip = 100.f;
  config.saturation = 1.f;
  config.blowout = 0.f;
  config.gamut_to_xyz = gamut::BT2020;
  return config;
}

// Precomputed uniform constants and matrices for per-pixel / LUT evaluation.
struct PreparedConfig {
  float peak;
  float anchor_out;
  float exposure_over_anchor_in;
  float anchor_over_peak;

  float contrast;
  float highlight_delta;
  float shadow_delta;
  float flare;
  float flare_mean;
  float flare_inv_mean;

  float peak_over_anchor;
  float clip_stops;
  float shoulder_mean;
  float shoulder_inv_mean;
  float shoulder_log2_scale;
  float shoulder_half_sigma;
  float shoulder_k;
  float shoulder_one_minus_k;

  float blowout;
  float saturation;
  float3x3 gamut_to_xyz;
  float3x3 m16_d65_to_target;
};

PreparedConfig PrepareConfig(Config config) {
  PreparedConfig prepared;
  prepared.peak = config.peak;
  prepared.anchor_out = config.anchor_out;
  prepared.exposure_over_anchor_in = config.exposure / config.anchor_in;
  prepared.anchor_over_peak = config.anchor_out / config.peak;

  // Contrast relaxes smoothly toward highlights (1.0) above mid gray;
  // shadows mirror highlights symmetrically via c_s = c * (2 - shadows).
  float c = config.contrast;
  prepared.contrast = c;
  prepared.highlight_delta = config.highlights - c;
  prepared.shadow_delta = c * (config.shadows - 1.f);

  prepared.flare = config.flare;
  prepared.flare_mean = (config.flare > 0.f) ? (3.f - 2.f * log2(config.flare)) * internal::GRADE_MEAN_SCALE : 1.f;
  prepared.flare_inv_mean = 1.f / prepared.flare_mean;

  prepared.peak_over_anchor = config.peak / config.anchor_out;
  float clip_in_stops = log2(config.white_clip / config.anchor_in);
  float clip_stops = c * clip_in_stops;
  if (prepared.highlight_delta != 0.f) {
    clip_stops += prepared.highlight_delta
                  * internal::LogNormalRampFromMean(
                      clip_in_stops, internal::GRADE_INV_MEAN_STOPS, internal::GRADE_MEAN_STOPS,
                      internal::GRADE_LOG2_SCALE, internal::GRADE_HALF_SIGMA);
  }
  prepared.clip_stops = clip_stops;

  float peak_headroom = prepared.peak_over_anchor - 1.f;
  float clip_headroom = exp2(clip_stops) - 1.f;
  prepared.shoulder_log2_scale = internal::LN2_INV_SQRT2 / config.highlight_rolloff;
  prepared.shoulder_half_sigma = internal::HALF_INV_SQRT2 * config.highlight_rolloff;
  prepared.shoulder_mean = min(clip_headroom, peak_headroom);
  prepared.shoulder_inv_mean = 1.f / prepared.shoulder_mean;
  float mid_c = log2(clip_headroom * prepared.shoulder_inv_mean) * prepared.shoulder_log2_scale;
  float hi_c = internal::NormalCdfFromScaled(mid_c + prepared.shoulder_half_sigma);
  float lo_c = internal::NormalCdfFromScaled(mid_c - prepared.shoulder_half_sigma);
  float bar_hi_c = internal::NormalCdfFromScaled(-(mid_c + prepared.shoulder_half_sigma));
  float bar_lo_c = internal::NormalCdfFromScaled(-(mid_c - prepared.shoulder_half_sigma));
  float denom_c = clip_headroom * hi_c - prepared.shoulder_mean * lo_c;
  float inv_denom_c = 1.f / denom_c;
  prepared.shoulder_k = (clip_headroom - peak_headroom) * inv_denom_c;
  float num_omk = ((clip_headroom >= peak_headroom)
                       ? (peak_headroom * bar_lo_c)
                       : (peak_headroom - prepared.shoulder_mean * lo_c))
                  - clip_headroom * bar_hi_c;
  prepared.shoulder_one_minus_k = num_omk * inv_denom_c;

  prepared.blowout = config.blowout;
  prepared.saturation = config.saturation;
  prepared.gamut_to_xyz = config.gamut_to_xyz;
  prepared.m16_d65_to_target = mul(internal::Invert3x3(config.gamut_to_xyz), internal::M16_D65_TO_XYZ_MAT);
  return prepared;
}

// ---------------------------------------------------------------------------
// 4. Transform stages and entry points
// ---------------------------------------------------------------------------

namespace internal {

// -- Stage 1: Highlight shoulder --

// Engineered C-infinity log-normal survival shoulder in linear headroom
// u = exp2(stops) - 1, mapping [0, clip_stops] -> [1, peak_over_anchor]
// (compresses when clip_headroom > peak_headroom, stretches when below), flat
// above. Uses the complementary CDF bar_hi = Phi(-(mid + half_sigma)) so
// large u values have zero float32 cancellation.
float3 ApplyHighlightShoulder(float3 stops, PreparedConfig config, out float3 highlight_compression) {
  float3 lin = exp2(min(stops, config.clip_stops));
  float3 result = lin;
  highlight_compression = 0.f;
  [branch]
  if (any(stops > 0.f)) {
    float3 u = max(lin - 1.f, 0.f);
    const bool3 u_pos = u > 0.f;
    float3 safe_u = Select(u_pos, u, 1.f);
    float3 mid = log2(safe_u * config.shoulder_inv_mean) * config.shoulder_log2_scale;
    float3 bar_hi = Select(u_pos, NormalCdfFromScaled(-(mid + config.shoulder_half_sigma)), 1.f);
    float3 lo = Select(u_pos, NormalCdfFromScaled(mid - config.shoulder_half_sigma), 0.f);
    float3 y_lin = 1.f + config.shoulder_one_minus_k * u
                   + config.shoulder_k * (u * bar_hi + config.shoulder_mean * lo);
    float3 shoulder = Select(stops >= config.clip_stops, config.peak_over_anchor, y_lin);
    result = Select(stops > 0.f, shoulder, lin);
    highlight_compression = Select(stops > 0.f, saturate(config.shoulder_k * (1.f - bar_hi)), 0.f);
  }
  return result;
}

// -- Stage 3: Hellwig, Stolitzka & Fairchild (2022) CAM16-HK --

// Hellwig, Stolitzka & Fairchild (2022) CAM16-HK
// (https://github.com/colour-science/colour/blob/v0.4.7/colour/appearance/hellwig2022.py),
// Dim surround at L_A = 20 cd/m^2 (20% of 100 nits, matching ACES 2.0).
static const float HK_C = 0.59f;
static const float HK_NC = 0.9f;
static const float HK_YB = 20.f;
static const float HK_YW = 100.f;
static const float HK_LA = 20.f;
static const float HK_K = 1.f / (5.f * HK_LA + 1.f);
static const float HK_K4 = HK_K * HK_K * HK_K * HK_K;
static const float HK_FL = 0.2f * HK_K4 * (5.f * HK_LA)
                           + 0.1f * (1.f - HK_K4) * (1.f - HK_K4) * pow(5.f * HK_LA, 1.f / 3.f);
static const float HK_N = HK_YB / HK_YW;
static const float HK_NBB = 0.725f * pow(HK_N, -0.2f);
static const float HK_CZ = HK_C * (1.48f + sqrt(HK_N));
static const float HK_PW = pow(HK_FL, 0.42f);
static const float HK_RAW = 400.f * HK_PW / (HK_PW + 27.13f) + 0.1f;
static const float HK_AW = (3.05f * HK_RAW - 0.305f) * HK_NBB;
static const float HK_INV_AW = 1.f / HK_AW;
static const float HK_C_SCALE = 35.f * 43.f * HK_NC * HK_INV_AW;

// Evaluates J_HK = J + f(h) * C^0.587 on unit-Yf D65-normalized M16.
// Uses Chebyshev harmonics for cos/sin(k * h) to avoid atan2 + trig ops.
float EvalHellwig2022JHK(float3 m16_unit, float y_rel, out float lightness_j, out float hk_add) {
  float3 p = pow(max((HK_FL * y_rel) * m16_unit, 0.f), 0.42f);
  float3 ra = (400.f * p) / (p + 27.13f) + 0.1f;
  float a = ra.x - (12.f / 11.f) * ra.y + (1.f / 11.f) * ra.z;
  float b = (1.f / 9.f) * (ra.x + ra.y - 2.f * ra.z);
  float r2 = a * a + b * b;
  float ach = max((2.f * ra.x + ra.y + 0.05f * ra.z - 0.305f) * HK_NBB, 1e-6f);
  lightness_j = 100.f * pow(ach * HK_INV_AW, HK_CZ);
  hk_add = 0.f;
  if (r2 > 1e-24f) {
    float inv_r = rsqrt(r2);
    float r = r2 * inv_r;
    float c1 = a * inv_r;
    float s1 = b * inv_r;
    float c2 = 2.f * c1 * c1 - 1.f;
    float s2 = 2.f * s1 * c1;
    float c3 = c1 * (2.f * c2 - 1.f);
    float s3 = s1 * (2.f * c2 + 1.f);
    float c4 = 2.f * c2 * c2 - 1.f;
    float s4 = 2.f * s2 * c2;
    float fh = 0.792f - 0.160f * c1 + 0.132f * c2 - 0.405f * s1 + 0.080f * s2;
    float et = 1.f
               - 0.0582f * c1 - 0.0258f * c2 - 0.1347f * c3 + 0.0289f * c4
               - 0.1475f * s1 - 0.0308f * s2 + 0.0385f * s3 + 0.0096f * s4;
    float chroma = max((HK_C_SCALE * et) * r, 0.f);
    hk_add = fh * pow(chroma, 0.587f);
  }
  return lightness_j + hk_add;
}

// Helmholtz-Kohlrausch luminance ratio Y_comp / Y_final solving
// J_HK(k * m16_final) == J_HK(m16_orig) via 1-step local-exponent inversion.
float ComputeHKLuminanceRatio(float3 v_orig, float3 v_final, float inv_denom_final, float y_rel) {
  float3 ps_orig = v_orig * v_orig * v_orig;
  float3 m16_orig_unit = ps_orig / max(dot(YF_AXIS_WEIGHTS, ps_orig), 1e-12f);
  float3 m16_final_unit = (v_final * v_final * v_final) * inv_denom_final;
  float j_orig, hk_orig;
  float jhk_orig = EvalHellwig2022JHK(m16_orig_unit, y_rel, j_orig, hk_orig);
  float j_final, hk_final;
  float jhk_final = EvalHellwig2022JHK(m16_final_unit, y_rel, j_final, hk_final);
  float ratio = 1.f;
  if (jhk_orig > jhk_final) {
    float p_mid = pow(max(HK_FL * y_rel, 0.f), 0.42f);
    float slope_mm = (0.42f * 27.13f) / (p_mid + 27.13f);
    float inv_jhk_final = 1.f / max(jhk_final, 1e-6f);
    float eff_exp = max(slope_mm * (HK_CZ * j_final + 0.587f * hk_final) * inv_jhk_final, 0.15f);
    ratio = pow(max(jhk_orig * inv_jhk_final, 1.f), 1.f / eff_exp);
  }
  return ratio;
}

// -- Core transform (Stages 1-3) --

// Core transform operating on D65-normalized M16; returns D65 CIE XYZ.
float3 ApplyCore(float3 m16_in, PreparedConfig config) {
  // 1. Input sanitization & per-channel M16 grading / highlight shoulder.
  float min_in = Min3(m16_in);
  [branch]
  if (min_in < 0.f) {
    float yf_in = dot(YF_AXIS_WEIGHTS, m16_in);
    m16_in = (yf_in > 0.f) ? ((m16_in - min_in) * (yf_in / max(yf_in - min_in, FLOAT_MIN_NORMAL))) : 0.f;
  }
  if (all(m16_in == 0.f)) return 0.f;

  const bool3 pos = m16_in > 0.f;
  float3 safe_m16 = Select(pos, m16_in, 1.f);
  float3 stops = log2(safe_m16);

  float3 graded_stops = config.contrast * stops;
  [branch]
  if ((config.highlight_delta != 0.f && any(stops > 0.f)) || (config.shadow_delta != 0.f && any(stops < 0.f))) {
    float3 grade_ramp = LogNormalRampFromMean(
        abs(stops), GRADE_INV_MEAN_STOPS, GRADE_MEAN_STOPS, GRADE_LOG2_SCALE, GRADE_HALF_SIGMA);
    graded_stops += Select(stops >= 0.f, config.highlight_delta, config.shadow_delta) * grade_ramp;
  }
  [branch]
  if (config.flare > 0.f && any(stops < 0.f)) {
    graded_stops -= LogNormalRampFromMean(
        -stops, config.flare_inv_mean, config.flare_mean, GRADE_LOG2_SCALE, GRADE_HALF_SIGMA);
  }

  if (all(pos) && all(graded_stops >= config.clip_stops)) return config.peak * D65_XYZ;

  float3 highlight_compression;
  float3 m16_out = Select(pos, ApplyHighlightShoulder(graded_stops, config, highlight_compression), 0.f);

  float yf_out = dot(YF_AXIS_WEIGHTS, m16_out);
  if (yf_out <= 0.f) return 0.f;
  float axis = yf_out * config.anchor_over_peak;
  if (axis >= 1.f) return config.peak * D65_XYZ;

  // Cube-root opponent offset around Yf in M16 with zero-cost analytic shoulder blowout.
  float inv_yf_out = 1.f / max(yf_out, FLOAT_MIN_NORMAL);
  float3 cbrt_m16 = Select(m16_out > 0.f, pow(max(m16_out * inv_yf_out, 0.f), 1.f / 3.f), 0.f);
  float chroma_gain = config.saturation * (1.f - config.blowout * dot(YF_AXIS_WEIGHTS, highlight_compression));
  float3 d = chroma_gain * (cbrt_m16 - 1.f);
  if (Max3(abs(d)) <= 1e-7f) {
    return (axis * config.peak) * D65_XYZ;
  }

  // 2. Unified 6-face Yf-preserving cube-root gamut compression into target
  // gamut [0, peak]^3. Precomputes the cubic coefficients of
  // M * (1 + s * d)^3 - dot(W, (1 + s * d)^3) once so Newton runs without
  // matrix multiplies, decoupling the q = 32 corner-smoothed hull from the
  // asymmetric p = 16 in-gamut / p = 8 out-of-gamut thresholdless roll-off.
  float3 target_rgb = 0.f;
  float final_s = 1.f;
  float inv_denom_final = 1.f;
  bool reconstructed = false;
  if (PHOTOPIC_DRT_GAMUT_COMPRESSION_STRENGTH > 0.f) {
    float hi_weight = axis / (1.f - axis);
    // Keep all M16 channels non-negative: 1 + s * d >= 0.
    float min_d = Min3(d);
    float s_cap = (min_d < -1e-6f) ? min(16.f, -1.f / min_d) : 16.f;

    float3 d2 = d * d;
    float w1 = 3.f * dot(YF_AXIS_WEIGHTS, d);
    float w2 = 3.f * dot(YF_AXIS_WEIGHTS, d2);
    float3 a1 = 3.f * mul(config.m16_d65_to_target, d) - w1;
    float3 a2 = 3.f * mul(config.m16_d65_to_target, d2) - w2;

    // 2nd-order face-intersection seed along the cube-root opponent ray.
    float3 sc0 = Select(a1 >= 0.f, hi_weight, -1.f);
    float3 qa = sc0 * a2 - w2;
    float3 qb = sc0 * a1 - w1;
    float3 denom_q = qb + sqrt(max(qb * qb + 4.f * qa, 0.f));
    float3 s_face = Select(denom_q > 1e-12f, 2.f / denom_q, s_cap);
    float s = clamp(Min3(s_face), 1e-6f, s_cap);

    // Safeguarded Newton on sqrt(||face_distance||_32) == 1 and thresholdless
    // asymmetric roll-off (p = 16 in-gamut, p = 8 out-of-gamut; skipped for
    // s >= 3 where compressed_s rounds to 1.0 in float32).
    [branch]
    if (s < 3.f) {
      float3 d3 = d2 * d;
      float w3 = dot(YF_AXIS_WEIGHTS, d3);
      float3 a3 = mul(config.m16_d65_to_target, d3) - w3;

      float lo = 0.f;
      float hi = s_cap;
      bool has_hi = false;
      [loop]
      for (int i = 0; i < 3; ++i) {
        float3 q = s * (s * (s * a3 + a2) + a1);
        float3 dq = s * (s * (3.f * a3) + 2.f * a2) + a1;
        float den = s * (s * (s * w3 + w2) + w1) + 1.f;
        float dden = s * (s * (3.f * w3) + 2.f * w2) + w1;
        float inv_den = 1.f / den;

        float3 sc = Select(q >= 0.f, hi_weight, -1.f);
        float3 fd_raw = max(q * sc, 0.f);
        float mx_raw = max(Max3(fd_raw), 1e-12f);
        float3 u = fd_raw / mx_raw;
        float3 u2 = u * u;
        float3 u4 = u2 * u2;
        float3 u8 = u4 * u4;
        float3 u16 = u8 * u8;
        float sum_p32 = max(dot(u16, u16), FLOAT_MIN_NORMAL);
        float norm_p32 = pow(sum_p32, 1.f / 32.f);
        float dist = (mx_raw * inv_den) * norm_p32;
        float3 d_raw = (dq - (dden * inv_den) * q) * sc;
        float ddist = dot((u16 * u8) * (u4 * u2 * u), d_raw) * (inv_den * norm_p32 / sum_p32);

        if (abs(dist - 1.f) <= 1e-5f || (s >= s_cap && dist < 1.f)) break;

        float s_cand = s - 2.f * (dist - sqrt(dist)) / max(ddist, 1e-12f);
        if (dist < 1.f) {
          lo = max(lo, s);
          if (ddist > 1e-6f) {
            s = has_hi
                    ? ((s_cand >= lo && s_cand <= hi) ? s_cand : 0.5f * (lo + hi))
                    : min(s_cand, min(s * 2.f, s_cap));
          } else {
            s = has_hi ? 0.5f * (lo + hi) : min(s * 1.5f, s_cap);
          }
        } else {
          hi = min(hi, s);
          has_hi = true;
          s = (ddist > 1e-6f && s_cand >= lo && s_cand <= hi) ? s_cand : 0.5f * (lo + hi);
        }
        s = clamp(s, 1e-6f, s_cap);
      }

      // Overflow- and underflow-safe form of r / (1 + r^16 / (0.5 + r^8))^(1/8) in s = 1 / r.
      // Three nested sqrt() compute the 1/8th power without log2/exp2.
      float compressed_s = s;
      if (s >= 0.02f) {
        float inv_m = 1.f / max(s, 1.f);
        float2 t2 = float2(inv_m, s * inv_m);
        t2 *= t2;
        float2 t4 = t2 * t2;
        float2 t8 = t4 * t4;
        float roll_denom = 0.5f * t8.y * t8.y + t8.x * t8.y;
        compressed_s = sqrt(sqrt(sqrt(roll_denom / (t8.x * t8.x + roll_denom))));
      }
      final_s = lerp(1.f, compressed_s, (float)(PHOTOPIC_DRT_GAMUT_COMPRESSION_STRENGTH));

      // Reconstruct target RGB from the precomputed cubic: M * ps / D = 1 + Q / D.
      if (PHOTOPIC_DRT_GAMUT_COMPRESSION_STRENGTH == 1.f || final_s <= s_cap) {
        inv_denom_final = 1.f / (final_s * (final_s * (final_s * w3 + w2) + w1) + 1.f);
        float3 q_final = final_s * (final_s * (final_s * a3 + a2) + a1);
        target_rgb = (axis * config.peak) * (q_final * inv_denom_final + 1.f);
        reconstructed = true;
      }
    }
  }
  if (!reconstructed) {
    float3 v_final = max(1.f + final_s * d, 0.f);
    float3 ps_final = v_final * v_final * v_final;
    inv_denom_final = 1.f / dot(YF_AXIS_WEIGHTS, ps_final);
    target_rgb = (axis * config.peak * inv_denom_final) * mul(config.m16_d65_to_target, ps_final);
  }

  // 3. Hellwig et al. (2022) CAM16-HK luminance compensation (headroom-capped to peak).
  if (PHOTOPIC_DRT_HK_COMPENSATION_STRENGTH > 0.f && final_s < 0.9995f) {
    float max_rgb = Max3(target_rgb);
    [branch]
    if (max_rgb < config.peak * 0.9999f) {
      float hk_ratio = ComputeHKLuminanceRatio(
          max(1.f + d, 0.f), max(1.f + final_s * d, 0.f), inv_denom_final, max(yf_out * config.anchor_out, 1e-4f));
      float desired_boost = max(hk_ratio - 1.f, 0.f)
                            * (float)(PHOTOPIC_DRT_HK_COMPENSATION_STRENGTH);
      if (desired_boost > 0.f) {
        float headroom = config.peak / max(max_rgb, 1e-12f) - 1.f;
        target_rgb *= 1.f + (desired_boost * headroom) / (desired_boost + headroom);
      }
    }
  }
  return mul(config.gamut_to_xyz, clamp(target_rgb, 0.f, config.peak));
}

}  // namespace internal

// Entry points: scene-linear in, display-linear out, diffuse-white-relative
// (1.0 = diffuse white, config.peak = peak white).
//   - ApplyBT709 / ApplyBT2020: D65 linear RGB in and out.
//   - ApplyAP1: D60 ACEScg/AP1 in and out (Bradford-adapted to D65 internally).
// For per-pixel use, call PrepareConfig(config) once per frame/dispatch (or
// pass PreparedConfig via cbuffer). The Config overloads prepare inline:
//   photopic_drt::Config cfg = photopic_drt::CreateConfig(peak_nits / diffuse_white_nits);
//   cfg.gamut_to_xyz = photopic_drt::gamut::DCI_P3;
//   float3 out_rgb = photopic_drt::ApplyBT709(in_rgb, cfg);
#define PHOTOPIC_DRT_APPLY_GENERATOR(Name, ToM16Mat, FromXyzMat)           \
  float3 Name(float3 color, PreparedConfig config) {                       \
    float3 m16_in = mul(ToM16Mat, color * config.exposure_over_anchor_in); \
    return mul(FromXyzMat, internal::ApplyCore(m16_in, config));           \
  }                                                                        \
  float3 Name(float3 color, Config config) {                               \
    return Name(color, PrepareConfig(config));                             \
  }
PHOTOPIC_DRT_APPLY_GENERATOR(ApplyBT709, internal::BT709_TO_M16_D65_MAT, internal::XYZ_TO_BT709_MAT)
PHOTOPIC_DRT_APPLY_GENERATOR(ApplyBT2020, internal::BT2020_TO_M16_D65_MAT, internal::XYZ_TO_BT2020_MAT)
PHOTOPIC_DRT_APPLY_GENERATOR(ApplyAP1, internal::AP1_TO_M16_D65_MAT, internal::XYZ_D65_TO_AP1_MAT)
#undef PHOTOPIC_DRT_APPLY_GENERATOR

}  // namespace photopic_drt

#endif  // PHOTOPIC_DRT_HLSLI_

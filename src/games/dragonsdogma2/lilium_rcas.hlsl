#include "./shared.h"

float Max(float x, float y, float z) {
  return max(x, max(y, z));
}

float Max(float x, float y, float z, float w) {
  return max(x, max(y, max(z, w)));
}

float Min(float x, float y, float z) {
  return min(x, min(y, z));
}

float Min(float x, float y, float z, float w) {
  return min(x, min(y, min(z, w)));
}

// decode type: 0 = PQ, 1 = sRGB, 2 = Gamma 2.2, 3 = Linear, 4 = Linear AP1
float3 CustomDecode(float3 color, int decode_type, float pq_scaling) {
  if (decode_type == 0) {
    color.xyz = renodx::color::pq::DecodeSafe(color.xyz, pq_scaling);
    color.xyz = renodx::color::bt709::from::BT2020(color.xyz);
  }
  else if (decode_type == 1) {
    color.xyz = renodx::color::srgb::Decode(color.xyz);
  }
  else if (decode_type == 2) {
    color.xyz = renodx::color::gamma::Decode(color.xyz);
  }
  else if (decode_type == 3) {
    // Linear
  }
  else if (decode_type == 4) {
    color.xyz = renodx::color::bt709::from::AP1(color.xyz);
  }
  return color.xyz;
}

// from Lilium
// RCAS - Robust Contrast Adaptive Sharpening
// decode_type: 0 = PQ, 1 = sRGB, 2 = Gamma 2.2, 3 = Linear, 4 = Linear AP1
float3 ApplyRCAS(
    float3 center_color, float2 tex_coord,
    Texture2D<float4> SamplerFrameBuffer_TEX, SamplerState SamplerFrameBuffer_SMP_s, int decode_type = 3, float pq_scaling = 100.f) {
  if (CUSTOM_SHARPENING == 0.f) return center_color;  // Skip sharpening if amount is zero

#define ENABLE_NOISE_REMOVAL 1u  // Always good to be enabled

  uint width, height;
  SamplerFrameBuffer_TEX.GetDimensions(width, height);
  float2 texel_size = 1.0 / float2(width, height);

  // Algorithm uses minimal 3x3 pixel neighborhood.
  //    b
  //  d e f
  //    h
  float3 b =
      CustomDecode(SamplerFrameBuffer_TEX.SampleLevel(SamplerFrameBuffer_SMP_s, tex_coord + float2(0, -1) * texel_size, 0).rgb, decode_type, pq_scaling);
  float3 d =
      CustomDecode(SamplerFrameBuffer_TEX.SampleLevel(SamplerFrameBuffer_SMP_s, tex_coord + float2(-1, 0) * texel_size, 0).rgb, decode_type, pq_scaling);
  float3 e =
      center_color;
  float3 f =
      CustomDecode(SamplerFrameBuffer_TEX.SampleLevel(SamplerFrameBuffer_SMP_s, tex_coord + float2(1, 0) * texel_size, 0).rgb, decode_type, pq_scaling);
  float3 h =
      CustomDecode(SamplerFrameBuffer_TEX.SampleLevel(SamplerFrameBuffer_SMP_s, tex_coord + float2(0, 1) * texel_size, 0).rgb, decode_type, pq_scaling);

  // Immediate constants for peak range.
  static const float2 peakC = float2(1.f, -4.f);

  // Evaluate RCAS in perceptual PQ space to avoid linear HDR noise amplification
  float bLumLin = max(renodx::color::y::from::BT709(b), 0.f);
  float dLumLin = max(renodx::color::y::from::BT709(d), 0.f);
  float eLumLin = max(renodx::color::y::from::BT709(e), 0.f);
  float fLumLin = max(renodx::color::y::from::BT709(f), 0.f);
  float hLumLin = max(renodx::color::y::from::BT709(h), 0.f);

  float bLum = renodx::color::pq::EncodeSafe(bLumLin, 100.f).x;
  float dLum = renodx::color::pq::EncodeSafe(dLumLin, 100.f).x;
  float eLum = renodx::color::pq::EncodeSafe(eLumLin, 100.f).x;
  float fLum = renodx::color::pq::EncodeSafe(fLumLin, 100.f).x;
  float hLum = renodx::color::pq::EncodeSafe(hLumLin, 100.f).x;

  // Min and max of ring.
  float min4Lum = Min(bLum, dLum, fLum, hLum);
  float max4Lum = Max(bLum, dLum, fLum, hLum);

  // 0.99 found through testing -> see my latest desmos or https://www.desmos.com/calculator/4dyqhishpl
  // this helps reducing massive overshoot that would happen otherwise
  // normal CAS applies a limiter too so that there is no overshoot
  float limited_max4Lum = min(max4Lum, 0.99f);

  float hitMinLum = renodx::math::DivideSafe(min4Lum, 4.f * limited_max4Lum, 0.f);

  float hitMaxLum = renodx::math::DivideSafe(peakC.x - limited_max4Lum, 4.f * min4Lum + peakC.y, 0.f);

  float localLobe = max(-hitMinLum, hitMaxLum);

// This is set at the limit of providing unnatural results for sharpening.
// 0.25f - (1.f / 16.f)
#define FSR_RCAS_LIMIT 0.1875f

  float lobe = max(float(-FSR_RCAS_LIMIT),
                   min(localLobe, 0.f))
               * CUSTOM_SHARPENING;

#if ENABLE_NOISE_REMOVAL
  float bLuma2x = bLum * 2.f;
  float dLuma2x = dLum * 2.f;
  float eLuma2x = eLum * 2.f;
  float fLuma2x = fLum * 2.f;
  float hLuma2x = hLum * 2.f;
  // Noise detection.
  float nz = 0.25f * bLuma2x
             + 0.25f * dLuma2x
             + 0.25f * fLuma2x
             + 0.25f * hLuma2x
             - eLuma2x;

  float maxLuma2x = Max(Max(bLuma2x, dLuma2x, eLuma2x), fLuma2x, hLuma2x);
  float minLuma2x = Min(Min(bLuma2x, dLuma2x, eLuma2x), fLuma2x, hLuma2x);

  // Safe division, stronger single-pixel noise attenuation, and PQ micro-contrast deadzone
  nz = saturate(renodx::math::DivideSafe(abs(nz), maxLuma2x - minLuma2x, 0.f));
  nz = saturate(1.f - 0.85f * nz);

  float maxLuma = Max(Max(bLum, dLum, eLum), fLum, hLum);
  float minLuma = Min(Min(bLum, dLum, eLum), fLum, hLum);
  float contrast_mask = smoothstep(0.008f, 0.035f, maxLuma - minLuma);

  lobe *= nz * contrast_mask;
#endif

  // Resolve, which needs the medium precision rcp approximation to avoid visible tonality changes.
  float rcpL = rcp(4.f * lobe + 1.f);

  float pixLumPq = saturate(((bLum + dLum + hLum + fLum) * lobe + eLum) * rcpL);
  float pixLumLin = renodx::color::pq::DecodeSafe(pixLumPq, 100.f).x;
  float ratio = clamp(renodx::math::DivideSafe(pixLumLin, eLumLin, 1.f), 0.25f, 2.5f);
  return center_color * ratio;
}

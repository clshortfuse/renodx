#include "./tonemap.hlsli"

Texture2D t2 : register(t2);
Texture2D t1 : register(t1);
Texture2D t0 : register(t0);

SamplerState s2_s : register(s2);
SamplerState s1_s : register(s1);
SamplerState s0_s : register(s0);

cbuffer cb2 : register(b2) {
  float4 cb2[6];  // This variant has 6 elements, extra fade/tint
}

cbuffer cb12 : register(b12) {
  float4 cb12[45];
}

#define cmp -

void main(
    float4 v0 : SV_POSITION0,
    float2 v1 : TEXCOORD0,
    out float4 o0 : SV_Target0)
{
  float4 r0, r1, r2, r3;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xy = cb12[43].xy * v1.xy;
  r0.xy = max(float2(0, 0), r0.xy);
  r1.x = min(cb12[44].z, r0.x);
  r1.y = min(cb12[43].y, r0.y);
  r0.xyz = t1.Sample(s1_s, r1.xy).xyz;

  r0.w = cmp(0.5 < cb2[0].x);
  if (r0.w != 0) {
    r1.xyz = t0.Sample(s0_s, r1.xy).xyz;
  } else {
    r1.xyz = t0.Sample(s0_s, v1.xy).xyz;
  }

  r2.xy = t2.Sample(s2_s, v1.xy).xy;

  // ===== VANILLA PATH =====
  if (!IsCustomHDRMode()) {
    // Auto exposure
    float vLum = dot(float3(0.212500006, 0.715399981, 0.0720999986), r0.xyz);
    vLum = max(9.99999975e-006, vLum);
    float vLumAdjusted = vLum * r2.y / r2.x;

    // Two tonemap branches selected by cb2[2].z (filmic vs Reinhard)
    float vMapped;
    if (cb2[2].z > 0.5f) {
      // Filmic (Uncharted/Hable approximation):
      // (x*(6.2x+0.5))/(x*(6.2x+1.7)+0.06), then ^2.2, then * cb2[2].y
      float fx = max(0.0f, vLumAdjusted - 0.00400000019f);
      float fNum = fx * (fx * 6.19999981f + 0.5f);
      float fDen = fx * (fx * 6.19999981f + 1.70000005f) + 0.0599999987f;
      float fRatio = fNum / fDen;
      fRatio = pow(fRatio, 2.20000005f);
      vMapped = cb2[2].y * fRatio;
    } else {
      // Extended Reinhard: x*(x*a+1)/(x+1)
      float rW = vLumAdjusted * cb2[2].y + 1.0f;
      float rNum = vLumAdjusted * rW;
      vMapped = rNum / (vLumAdjusted + 1.0f);
    }

    float scale = vMapped / vLum;
    r0.xyz = r0.xyz * scale;

    // Bloom
    float bloomMix = saturate(cb2[2].x - vMapped);
    r0.xyz = r1.xyz * bloomMix + r0.xyz;

    // Color grading (gamma space, vanilla)
    r1.x = dot(r0.xyz, float3(0.212500006, 0.715399981, 0.0720999986));
    r0.w = 1;
    r0.xyzw = -r1.xxxx + r0.xyzw;
    r0.xyzw = cb2[3].xxxx * r0.xyzw + r1.xxxx;
    r1.xyzw = r1.xxxx * cb2[4].xyzw + -r0.xyzw;
    r0.xyzw = cb2[4].wwww * r1.xyzw + r0.xyzw;
    r0.xyzw = cb2[3].wwww * r0.xyzw + -r2.xxxx;
    r0.xyzw = cb2[3].zzzz * r0.xyzw + r2.xxxx;

    // Vanilla SDR finishing: saturate + gamma scale (cb12[42].x)
    r0.xyz = saturate(r0.xyz);
    r0.xyz = log2(max(r0.xyz, 1e-10));
    r0.xyz = cb12[42].xxx * r0.xyz;
    r0.xyz = exp2(r0.xyz);

    // Vanilla fade/tint blend (cb2[5]) — exclusive to this variant
    r1.xyzw = cb2[5].xyzw - r0.xyzw;
    r0.xyzw = cb2[5].wwww * r1.xyzw + r0.xyzw;

    // Push through swapchain pass for HDR scaling/encoding
    r0.xyz = renodx::color::gamma::DecodeSafe(r0.xyz);
    r0.xyz = FinalizeSkyrimHDRIntermediate(r0.xyz);

    o0.xyz = r0.xyz;
    o0.w = r0.w;
    return;
  }

  // ===== HDR PATH (RenoDRT / PsychoV35) =====
  {
    // Apply eye adaptation once, consistently in both HDR variants.
    float exposure = SafeFinite1(r2.y / max(r2.x, 1e-5f));
    r0.xyz = CompositeSkyrimHDRBloom(r0.xyz, r1.xyz, exposure, cb2[2]);

    // Native bloom composition and grading use the same gamma domain.
    // Color grading
    r1.x = dot(r0.xyz, float3(0.212500006, 0.715399981, 0.0720999986));
    r0.w = 1;
    float3 outputColor = r0.xyz;
    r0.xyzw = -r1.xxxx + r0.xyzw;
    r0.xyzw = cb2[3].xxxx * r0.xyzw + r1.xxxx;
    r1.xyzw = r1.xxxx * cb2[4].xyzw + -r0.xyzw;
    r0.xyzw = cb2[4].wwww * r1.xyzw + r0.xyzw;
    r0.xyzw = cb2[3].wwww * r0.xyzw + -r2.xxxx;
    r0.xyzw = cb2[3].zzzz * r0.xyzw + r2.xxxx;
    // Apply the native grade consistently: luminance-dependent fading can
    // reverse the highlight response when the grade raises brightness.
    float gradeStrength = RENODX_COLOR_GRADE_STRENGTH;
    r0.xyz = lerp(outputColor, r0.xyz, gradeStrength);

    // Linearize and encode
    r0.xyz = renodx::color::gamma::DecodeSafe(r0.xyz);

    if (IsPsychoV35Mode()) {
      r0.xyz = ApplyPsychoV35HDRTonemap(r0.xyz, cb12[42].x, cb2[2]);
    } else if (IsPrismMode()) {
      r0.xyz = ApplyPrismHDRTonemap(r0.xyz, cb12[42].x);
    } else {
      r0.xyz = ApplyRenoDRTHDRTonemap(r0.xyz, cb12[42].x);
    }

    // Apply Skyrim's screen fade/tint cleanly in linear BT.709 space.
    float blendStrength = saturate(cb2[5].w);
    if (blendStrength > 0.f) {
      float3 fadeColor = renodx::color::gamma::DecodeSafe(saturate(cb2[5].xyz));
      r0.xyz = lerp(r0.xyz, fadeColor, blendStrength);
    }

    // Final output
    r0.xyz = FinalizeSkyrimHDRIntermediate(r0.xyz);

    o0.xyz = r0.xyz;
    o0.w = r0.w;
    return;
  }
}

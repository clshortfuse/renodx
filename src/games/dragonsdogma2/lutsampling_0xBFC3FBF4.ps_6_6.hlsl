#include "./common.hlsl"

Texture2D<float4> SrcTexture : register(t0);

Texture3D<float4> SrcLUT : register(t1);

cbuffer HDRMapping : register(b0) {
  float whitePaperNits : packoffset(c000.x);
  float configImageAlphaScale : packoffset(c000.y);
  float displayMaxNits : packoffset(c000.z);
  float displayMinNits : packoffset(c000.w);
  float4 displayMaxNitsRect : packoffset(c001.x);
  float4 secondaryDisplayMaxNitsRect : packoffset(c002.x);
  float4 standardMaxNitsRect : packoffset(c003.x);
  float4 secondaryStandardMaxNitsRect : packoffset(c004.x);
  float2 displayMaxNitsRectSize : packoffset(c005.x);
  float2 standardMaxNitsRectSize : packoffset(c005.z);
  float4 mdrOutRangeRect : packoffset(c006.x);
  uint drawMode : packoffset(c007.x);
  float gammaForHDR : packoffset(c007.y);
  float displayMaxNitsST2084 : packoffset(c007.z);
  float displayMinNitsST2084 : packoffset(c007.w);
  uint drawModeOnMDRPass : packoffset(c008.x);
  float saturationForHDR : packoffset(c008.y);
  float2 targetInvSize : packoffset(c008.z);
  float toeEnd : packoffset(c009.x);
  float toeStrength : packoffset(c009.y);
  float blackPoint : packoffset(c009.z);
  float shoulderStartPoint : packoffset(c009.w);
  float shoulderStrength : packoffset(c010.x);
  float whitePaperNitsForOverlay : packoffset(c010.y);
  float saturationOnDisplayMapping : packoffset(c010.z);
  float graphScale : packoffset(c010.w);
  float4 hdrImageRect : packoffset(c011.x);
  float2 hdrImageRectSize : packoffset(c012.x);
  float secondaryDisplayMaxNits : packoffset(c012.z);
  float secondaryDisplayMinNits : packoffset(c012.w);
  float2 secondaryDisplayMaxNitsRectSize : packoffset(c013.x);
  float2 secondaryStandardMaxNitsRectSize : packoffset(c013.z);
  float shoulderAngle : packoffset(c014.x);
  uint enableHDRAdjustmentForOverlay : packoffset(c014.y);
  float brightnessAdjustmentForOverlay : packoffset(c014.z);
  float saturateAdjustmentForOverlay : packoffset(c014.w);
};

SamplerState PointBorder : register(s2, space32);

SamplerState TrilinearClamp : register(s9, space32);

float4 main(
  noperspective float4 SV_Position : SV_Position,
  linear float2 TEXCOORD : TEXCOORD
) : SV_Target {
  float4 SV_Target;
  float4 _11 = SrcTexture.SampleLevel(PointBorder, float2(TEXCOORD.x, TEXCOORD.y), 0.0f);
  // CUSTOM: PQ-indexed LUT sampling, RCAS, Kelvin WB, grading, and CustomTonemap
#if 1
  const float mid_gray_ap1 = 0.18f;
  const float mid_gray_bt709 = renodx::color::bt709::from::AP1(float3(mid_gray_ap1, mid_gray_ap1, mid_gray_ap1)).x;
  const float mid_gray_pq = renodx::color::pq::Encode(mid_gray_ap1, 100.f).x;
  float out_mid_gray_pq = SrcLUT.SampleLevel(TrilinearClamp, ((mid_gray_pq * 0.984375f) + 0.0078125f), 0.0f).x;
  float out_mid_gray = renodx::color::bt709::from::BT2020(renodx::color::pq::Decode(out_mid_gray_pq, 100.f)).x;

  float4 ungraded_ap1 = _11;
  float3 ungraded_bt709 = renodx::color::bt709::from::AP1(ungraded_ap1.xyz);
  // Lilium RCAS sharpening on linear scene input
  if (CUSTOM_SHARPENING > 0.f) {
    ungraded_bt709 = ApplyRCAS(ungraded_bt709, TEXCOORD, SrcTexture, PointBorder, 4);
  }
  // Kelvin color temperature and tint (6500K, 0 = identity)
  ungraded_bt709 = ApplyColorTemperatureTint(ungraded_bt709, CUSTOM_COLOR_TEMP, CUSTOM_COLOR_TINT);
  // PsychoV-17 applies its own PSYCHO_* grading controls inside CustomPsychoTest
  if (RENODX_TONE_MAP_TYPE < 2.f) {
    ungraded_bt709 = PreTonemapSliders(ungraded_bt709, out_mid_gray);
    ungraded_bt709 = PostTonemapSliders(ungraded_bt709);
  }
  ungraded_ap1.xyz = renodx::color::ap1::from::BT709(ungraded_bt709);

  float3 pq_encode = renodx::color::pq::EncodeSafe(ungraded_ap1.xyz, 100.f);

  float4 graded_bt2020_pq_ch = SrcLUT.SampleLevel(TrilinearClamp, float3(((pq_encode.x * 0.984375f) + 0.0078125f), ((pq_encode.y * 0.984375f) + 0.0078125f), ((pq_encode.z * 0.984375f) + 0.0078125f)), 0.0f);
  float3 graded_bt709_ch = renodx::color::bt709::from::BT2020(renodx::color::pq::DecodeSafe(graded_bt2020_pq_ch.xyz, 100.f));

  float lumin_ungraded = LuminosityFromBT709(ungraded_bt709.xyz);
  float lumin_graded_bt709_ch = LuminosityFromBT709(graded_bt709_ch);
  float3 graded_bt709_lumin = renodx::color::correct::Luminance(ungraded_bt709.xyz, lumin_ungraded, lumin_graded_bt709_ch);

  float3 graded_bt709 = renodx::color::correct::Chrominance(graded_bt709_lumin, graded_bt709_ch, 1.f - SCENE_GRADE_SATURATION_CORRECTION, SCENE_GRADE_BLOWOUT_RESTORATION, 1);

  float3 ungraded_bt709_scaled = ungraded_bt709 * (out_mid_gray / mid_gray_bt709);

  SV_Target.xyz = CustomTonemap(ungraded_bt709_scaled, graded_bt709, out_mid_gray, TEXCOORD);
  SV_Target.w = 1.0f;
  return SV_Target;
#else
  float _17 = whitePaperNits * 0.009999999776482582f;
  float _18 = _17 * _11.x;
  float _19 = _17 * _11.y;
  float _20 = _17 * _11.z;
  float _35;
  float _50;
  float _65;
  if (!(_18 <= 0.0f)) {
    if (_18 < 3.0517578125e-05f) {
      _35 = ((log2((_18 * 0.5f) + 1.52587890625e-05f) * 0.05707760155200958f) + 0.5547950267791748f);
    } else {
      _35 = ((log2(_18) * 0.05707760155200958f) + 0.5547950267791748f);
    }
  } else {
    _35 = -0.35844698548316956f;
  }
  if (!(_19 <= 0.0f)) {
    if (_19 < 3.0517578125e-05f) {
      _50 = ((log2((_19 * 0.5f) + 1.52587890625e-05f) * 0.05707760155200958f) + 0.5547950267791748f);
    } else {
      _50 = ((log2(_19) * 0.05707760155200958f) + 0.5547950267791748f);
    }
  } else {
    _50 = -0.35844698548316956f;
  }
  if (!(_20 <= 0.0f)) {
    if (_20 < 3.0517578125e-05f) {
      _65 = ((log2((_20 * 0.5f) + 1.52587890625e-05f) * 0.05707760155200958f) + 0.5547950267791748f);
    } else {
      _65 = ((log2(_20) * 0.05707760155200958f) + 0.5547950267791748f);
    }
  } else {
    _65 = -0.35844698548316956f;
  }
  float4 _74 = SrcLUT.SampleLevel(TrilinearClamp, float3(((_35 * 0.984375f) + 0.0078125f), ((_50 * 0.984375f) + 0.0078125f), ((_65 * 0.984375f) + 0.0078125f)), 0.0f);
  SV_Target.x = _74.x;
  SV_Target.y = _74.y;
  SV_Target.z = _74.z;
  SV_Target.w = 1.0f;
  return SV_Target;
#endif
}

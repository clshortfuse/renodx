#ifndef SRC_CODDX11_IW7_COMMON_HLSL_
#define SRC_CODDX11_IW7_COMMON_HLSL_

#include "./common.hlsl"

struct IW7TMInfo {
  float2 uvRaw;
  float3 r0;
  float3 colorHDR;
  float3 colorNeutral;
  float aay;
  bool restoreGrade;
};

static IW7TMInfo tmi = {
    float2(0.f, 0.f),
    float3(0.f, 0.f, 0.f),
    float3(0.f, 0.f, 0.f),
    float3(0.f, 0.f, 0.f),
    0.f,
    false
};

float IW7GetHDRPeak() {
  float peak = RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS;
  if (RENODX_GAMMA_CORRECTION != 0.f) {
    peak = renodx::color::correct::GammaSafe(peak, true);
  }
  return max(peak, 1.f);
}

void TM_UV(float2 uv) {
  tmi.uvRaw = uv;
}

void TM_Color(float3 col) {
  tmi.r0 = max(0.f, col);
  tmi.restoreGrade = false;
}

#ifndef COMMON_NOCB13
void TM_Rolloff() {
  float3 scene = (RENODX_TONE_MAP_TYPE == 0.f) ? tmi.r0 : (tmi.r0 * CUSTOM_EXPOSURE_PRE);
  float3 vanilla = saturate(
      (scene < cb13[0].x) ? MobiusRolloff(scene, cb13[2]) : MobiusRolloff(scene, cb13[1]));

  float peak = IW7GetHDRPeak();
  if (RENODX_TONE_MAP_TYPE == 0.f || peak <= 1.f) {
    tmi.r0 = vanilla;
    return;
  }

  float4 coefficients = (cb13[0].x > 0.f) ? cb13[2] : cb13[1];
  float shoulder = MobiusRolloff(cb13[0].x, coefficients);
  float slope = MobiusRolloffDerivative(cb13[0].x, coefficients);
  float3 extended = max(0.f, (scene < cb13[0].x) ? vanilla : (slope * (scene - cb13[0].x) + shoulder));
  float shoulder_safe = clamp(shoulder, 0.0001f, peak * 0.99f);

  if (CUSTOM_PCC_TONEMAP >= 0.5f) {
    tmi.colorHDR = renodx::tonemap::ExponentialRollOff(extended, shoulder_safe, peak);
  } else {
    tmi.colorHDR = renodx::tonemap::ReinhardPiecewise(extended, peak, shoulder_safe);
  }
  tmi.colorHDR = clamp(tmi.colorHDR, 0.f, peak);

  float y = renodx::color::y::from::BT709(tmi.colorHDR);
  float proxy_y = renodx::tonemap::ReinhardPiecewiseExtended(y, peak, 1.f, 0.18f);
  tmi.colorNeutral = ClampByMaxChannel(tmi.colorHDR * renodx::math::DivideSafe(proxy_y, y, 0.f), 1.f);
  tmi.r0 = tmi.colorNeutral;

  float3 hue_ref = extended * renodx::math::DivideSafe(
      renodx::color::y::from::BT709(tmi.colorNeutral),
      renodx::color::y::from::BT709(extended),
      0.f);
  tmi.r0 = renodx::color::correct::Hue(tmi.r0, hue_ref, 1.f);
  tmi.r0 = ClampByMaxChannel(max(tmi.r0, 0.f), 1.f);
  tmi.colorNeutral = tmi.r0;
  tmi.colorHDR = tmi.colorNeutral * renodx::math::DivideSafe(
      y, renodx::color::y::from::BT709(tmi.colorNeutral), 0.f);
  tmi.colorHDR = ClampByMaxChannel(tmi.colorHDR, peak);

  tmi.r0 = tmi.colorNeutral;
  tmi.restoreGrade = true;
}
#endif

void TM_Rolloff_Insert() {
  tmi.restoreGrade = false;
}

void TM_LumaThingy(int cb_start) {
  if (CUSTOM_ALLOW_VANILLA_COLOR_GRADE < 0.5f) return;
  tmi.r0 = saturate(float3(
      dot(tmi.r0, cb2[cb_start + 0].xyz),
      dot(tmi.r0, cb2[cb_start + 1].xyz),
      dot(tmi.r0, cb2[cb_start + 2].xyz)));
}

void TM_Gamma() {
  // IW7's original shaper has no piecewise sRGB linear toe.
  tmi.r0 = max(0.f, pow(max(tmi.r0, 0.f), 0.416666657f) * 1.05499995f - 0.0549999997f);
}

void TM_LUT(Texture3D<float4> lut, SamplerState lut_sampler) {
  if (CUSTOM_ALLOW_VANILLA_COLOR_GRADE < 0.5f) return;
  tmi.r0 = lut.SampleLevel(lut_sampler, mad(tmi.r0, 0.96875f, 0.015625f), 0).xyz;
}

float TM_LumaForAA(float3 x, bool decode_gamma, bool encode_gamma) {
  float peak = IW7GetHDRPeak();
  if ((RENODX_TONE_MAP_TYPE == 0.f || peak <= 1.f) && decode_gamma && encode_gamma) {
    return renodx::color::y::from::BT709(x);
  }
  if (decode_gamma) x = renodx::color::srgb::DecodeSafe(x);
  float y = renodx::tonemap::Neutwo(renodx::color::y::from::BT709(x));
  if (encode_gamma) y = renodx::color::srgb::EncodeSafe(y);
  return y;
}

void TM_Upgrade() {
  float peak = IW7GetHDRPeak();
  if (RENODX_TONE_MAP_TYPE == 0.f || !tmi.restoreGrade) {
    tmi.aay = dot(tmi.r0, float3(0.212599993f, 0.715200007f, 0.0722000003f));
    if (RENODX_TONE_MAP_TYPE == 0.f && tmi.restoreGrade) {
      float3 linear_sdr = renodx::color::srgb::DecodeSafe(tmi.r0);
      tmi.r0 = renodx::draw::RenderIntermediatePass(max(linear_sdr, 0.f));
    }
    return;
  }

  float3 color = tmi.colorHDR;
  if (CUSTOM_ALLOW_VANILLA_COLOR_GRADE >= 0.5f) {
    float3 graded_linear = renodx::color::srgb::DecodeSafe(tmi.r0);
    color = renodx::tonemap::UpgradeToneMap(tmi.colorHDR, tmi.colorNeutral, graded_linear, 1.f);
  }

  color = ClampByMaxChannel(max(color * CUSTOM_EXPOSURE_POST, 0.f), peak);

  tmi.aay = TM_LumaForAA(color, false, true);
  tmi.r0 = renodx::draw::RenderIntermediatePass(max(color, 0.f));
}

#endif  // SRC_CODDX11_IW7_COMMON_HLSL_

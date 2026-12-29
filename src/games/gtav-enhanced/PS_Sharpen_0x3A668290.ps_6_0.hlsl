#include "./shared.h"

Texture2D<float4> t12_space1 : register(t12, space1);

cbuffer cb9_space1 : register(b9, space1) {
  float4 SharpenParams_000 : packoffset(c000.x);
};

SamplerState s1_space1 : register(s1, space1);

float4 main(
    noperspective float4 SV_Position: SV_Position,
    linear float2 TEXCOORD: TEXCOORD) : SV_Target {
  float4 SV_Target;
  float4 _9 = t12_space1.Sample(s1_space1, float2(TEXCOORD.x, (TEXCOORD.y - SharpenParams_000.z)));
  float4 _17 = t12_space1.Sample(s1_space1, float2((TEXCOORD.x - SharpenParams_000.y), TEXCOORD.y));
  float4 _22 = t12_space1.Sample(s1_space1, float2(TEXCOORD.x, TEXCOORD.y));
  float4 _30 = t12_space1.Sample(s1_space1, float2((SharpenParams_000.y + TEXCOORD.x), TEXCOORD.y));
  float4 _38 = t12_space1.Sample(s1_space1, float2(TEXCOORD.x, (SharpenParams_000.z + TEXCOORD.y)));

  // CUSTOM: Keep the game's encoded-domain filter, but apply the BT.2020 bound in linear light.
  if (RENODX_TONE_MAP_TYPE != 0.f && RENODX_SWAP_CHAIN_OUTPUT_PRESET == renodx::draw::SWAP_CHAIN_OUTPUT_PRESET_HDR10) {
    float4 custom_sharpened = (((-_9 - _17 + _22 * 4.f) - _30) - _38) * SharpenParams_000.x + _22;
    if (any(custom_sharpened.rgb < 0.f)) {
      float custom_encoding = renodx::draw::BuildConfig().intermediate_encoding;
      float3 custom_linear = renodx::draw::DecodeColor(custom_sharpened.rgb, custom_encoding);
      custom_sharpened.rgb = renodx::draw::EncodeColor(renodx::color::bt709::clamp::BT2020(custom_linear), custom_encoding);
    }
    return float4(custom_sharpened.rgb, max(custom_sharpened.a, 0.f));
  }

  // Preserve the existing Vanilla and SDR paths.
  _9.rgb = renodx::color::bt2020::from::BT709(_9.rgb);
  _17.rgb = renodx::color::bt2020::from::BT709(_17.rgb);
  _22.rgb = renodx::color::bt2020::from::BT709(_22.rgb);
  _30.rgb = renodx::color::bt2020::from::BT709(_30.rgb);
  _38.rgb = renodx::color::bt2020::from::BT709(_38.rgb);

  SV_Target.x = max((((((((-0.0f - _9.x) - _17.x) + (_22.x * 4.0f)) - _30.x) - _38.x) * SharpenParams_000.x) + _22.x), 0.0f);
  SV_Target.y = max((((((((-0.0f - _9.y) - _17.y) + (_22.y * 4.0f)) - _30.y) - _38.y) * SharpenParams_000.x) + _22.y), 0.0f);
  SV_Target.z = max((((((((-0.0f - _9.z) - _17.z) + (_22.z * 4.0f)) - _30.z) - _38.z) * SharpenParams_000.x) + _22.z), 0.0f);
  SV_Target.w = max((((((((-0.0f - _9.w) - _17.w) + (_22.w * 4.0f)) - _30.w) - _38.w) * SharpenParams_000.x) + _22.w), 0.0f);

  SV_Target.rgb = renodx::color::bt709::from::BT2020(SV_Target.rgb);

  return SV_Target;
}

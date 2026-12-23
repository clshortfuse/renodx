// H2 (MW2CR) tonemap01 (0x02A618A0)
#include "./h2_common.hlsl"

Texture2D<float4> t4 : register(t4);
SamplerState s4_s : register(s4);

cbuffer cb2 : register(b2) {
  float4 cb2[22];
}

cbuffer cb4 : register(b4) {
  float4 cb4[68];
}

void main(
    float4 v0 : SV_POSITION0,
    float2 v1 : TEXCOORD0,
    out float4 o0 : SV_TARGET0) {
  float3 color = t4.Sample(s4_s, v1.xy).xyz;

  H2TMState st = H2TMColorInit(color);
  H2TMGammaEncode(st);
  H2TMSaturationAndTint(st, cb2[0], cb2[1], cb2[2], cb2[3]);

  float3 linear_color = max(renodx::color::srgb::DecodeSafe(st.rgb), 0.f);
  if (RENODX_TONE_MAP_TYPE != 0.f) {
    linear_color = LumaDisplayTonemap(linear_color);
  }
  o0 = float4(renodx::draw::RenderIntermediatePass(max(linear_color, 0.f)), 1.f);
}

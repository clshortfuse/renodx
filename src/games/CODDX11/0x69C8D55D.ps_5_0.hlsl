// H1 (MWR) 3D LUT + saturation/tint + HDR upgrade (0x69C8D55D)
#include "./common.hlsl"

Texture2D<float4> t4 : register(t4);
Texture3D<float4> t2 : register(t2);

SamplerState s4_s : register(s4);
SamplerState s0_s : register(s0);

cbuffer cb2 : register(b2) {
  float4 cb2[4];
}

void main(
    float4 v0 : SV_POSITION0,
    float2 v1 : TEXCOORD0,
    out float4 o0 : SV_TARGET0) {
  float4 col = t4.Sample(s4_s, v1.xy);
  LUTState st = LUTColorInit(col.xyz, col.w);

  LUTGammaEncode(st);
  LUTApply3D(st, t2, s0_s);
  LUTSaturationAndTint(st, cb2[0], cb2[1], cb2[2], cb2[3]);
  LUTUpgradeAndTonemap(st);

  o0 = float4(st.rgb, 1.f);
}

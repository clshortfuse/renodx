// H1 (MWR) chromatic aberration + 3D LUT + saturation/tint + HDR upgrade (0x06858E94)
#include "./common.hlsl"

Texture2D<float4> t4 : register(t4);
Texture3D<float4> t2 : register(t2);

SamplerState s4_s : register(s4);
SamplerState s0_s : register(s0);

cbuffer cb2 : register(b2) {
  float4 cb2[23];
}

void main(
    float4 v0 : SV_POSITION0,
    float2 v1 : TEXCOORD0,
    out float4 o0 : SV_TARGET0) {
  float4 r0, r1;

  // CA coords offset
  r0.xyz = cb2[22].zzz * cb2[0].xyz;
  r0.w = 0;
  r1.xy = v1.xy + r0.zw;
  r0.xyzw = v1.xyxy + r0.xwyw;

  // CA sample
  r1.z = t4.Sample(s4_s, r1.xy).z;
  r1.x = t4.Sample(s4_s, r0.xy).x;
  r1.y = t4.Sample(s4_s, r0.zw).y;

  // Color
  r0.xyzw = t4.Sample(s4_s, v1.xy).xyzw;

  // CA composite (preserve HDR RGB until LUTColorInit normalizes it using saved luminance)
  r1.xyz = r1.xyz + -r0.xyz;
  r0.xyz = cb2[0].www * r1.xyz + r0.xyz;
  r0.xyz = max(r0.xyz, 0.0f);

  LUTState st = LUTColorInit(r0.xyz, r0.w);

  LUTGammaEncode(st);
  LUTApply3D(st, t2, s0_s);
  LUTSaturationAndTint(st, cb2[1], cb2[2], cb2[3], cb2[4]);
  LUTUpgradeAndTonemap(st);

  o0 = float4(st.rgb, 1.f);
}

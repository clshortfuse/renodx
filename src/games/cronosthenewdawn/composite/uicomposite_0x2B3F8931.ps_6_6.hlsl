// Cronos: The New Dawn (buildid 27089355), UI composite to the intermediate linear BT.2020 buffer, in units of 80 nits.
#include "./composite.hlsli"

Texture2D<float4> t0 : register(t0);

Texture2D<float4> t1 : register(t1);

cbuffer cb0 : register(b0) {
  float cb0_002x : packoffset(c002.x);  // UILevel
  float cb0_002y : packoffset(c002.y);  // UILuminance
};

SamplerState s0 : register(s0);

float4 main(
  noperspective float4 TEXCOORD : TEXCOORD,
  noperspective float4 SV_Position : SV_Position
) : SV_Target {
  float4 SV_Target;
  float4 _10 = t0.Sample(s0, float2(TEXCOORD.x, TEXCOORD.y));
  float _15 = max(6.103519990574569e-05f, _10.x);
  float _16 = max(6.103519990574569e-05f, _10.y);
  float _17 = max(6.103519990574569e-05f, _10.z);
  float _18 = _15 * 0.07739938050508499f;
  float _19 = _16 * 0.07739938050508499f;
  float _20 = _17 * 0.07739938050508499f;
  float _21 = _15 * 0.9478672742843628f;
  float _22 = _16 * 0.9478672742843628f;
  float _23 = _17 * 0.9478672742843628f;
  float _24 = _21 + 0.05213269963860512f;
  float _25 = _22 + 0.05213269963860512f;
  float _26 = _23 + 0.05213269963860512f;
  float _27 = log2(_24);
  float _28 = log2(_25);
  float _29 = log2(_26);
  float _30 = _27 * 2.4000000953674316f;
  float _31 = _28 * 2.4000000953674316f;
  float _32 = _29 * 2.4000000953674316f;
  float _33 = exp2(_30);
  float _34 = exp2(_31);
  float _35 = exp2(_32);
  bool _36 = (_15 > 0.040449999272823334f);
  bool _37 = (_16 > 0.040449999272823334f);
  bool _38 = (_17 > 0.040449999272823334f);
  float _39 = select(_36, _33, _18);
  float _40 = select(_37, _34, _19);
  float _41 = select(_38, _35, _20);
  float _42 = _39 * 0.6274039149284363f;
  float _43 = mad(0.3292830288410187f, _40, _42);
  float _44 = mad(0.043313056230545044f, _41, _43);
  float _45 = _39 * 0.06909731030464172f;
  float _46 = mad(0.919540286064148f, _40, _45);
  float _47 = mad(0.011362319812178612f, _41, _46);
  float _48 = _39 * 0.016391439363360405f;
  float _49 = mad(0.08801331371068954f, _40, _48);
  float _50 = mad(0.8955953121185303f, _41, _49);
  float _53 = cb0_002y * _44;
  float _54 = cb0_002y * _47;
  float _55 = cb0_002y * _50;
  float4 _58 = t1.Sample(s0, float2(TEXCOORD.x, TEXCOORD.y));

  // CUSTOM: the mod composites the UI itself, unless the tone mapper is Vanilla.
  if (HandleIntermediateCompositing(_10, _58, SV_Target)) {
    return SV_Target;
  }

  float _62 = max(9.999999747378752e-05f, _58.x);
  float _63 = max(9.999999747378752e-05f, _58.y);
  float _64 = max(9.999999747378752e-05f, _58.z);
  float _65 = log2(_62);
  float _66 = log2(_63);
  float _67 = log2(_64);
  float _68 = _65 * 0.012683313339948654f;
  float _69 = _66 * 0.012683313339948654f;
  float _70 = _67 * 0.012683313339948654f;
  float _71 = exp2(_68);
  float _72 = exp2(_69);
  float _73 = exp2(_70);
  float _74 = _71 + -0.8359375f;
  float _75 = _72 + -0.8359375f;
  float _76 = _73 + -0.8359375f;
  float _77 = max(0.0f, _74);
  float _78 = max(0.0f, _75);
  float _79 = max(0.0f, _76);
  float _80 = _71 * 18.6875f;
  float _81 = _72 * 18.6875f;
  float _82 = _73 * 18.6875f;
  float _83 = 18.8515625f - _80;
  float _84 = 18.8515625f - _81;
  float _85 = 18.8515625f - _82;
  float _86 = _77 / _83;
  float _87 = _78 / _84;
  float _88 = _79 / _85;
  float _89 = log2(_86);
  float _90 = log2(_87);
  float _91 = log2(_88);
  float _92 = _89 * 6.277394771575928f;
  float _93 = _90 * 6.277394771575928f;
  float _94 = _91 * 6.277394771575928f;
  float _95 = exp2(_92);
  float _96 = exp2(_93);
  float _97 = exp2(_94);
  float _98 = _95 * 10000.0f;
  float _99 = _96 * 10000.0f;
  float _100 = _97 * 10000.0f;
  bool _103 = (_10.w > 0.0f);
  bool _104 = (_10.w < 1.0f);
  bool _105 = _103 && _104;
  float _122;
  float _123;
  float _124;
  if (_105) {
    float _107 = max(_98, 0.0f);
    float _108 = max(_99, 0.0f);
    float _109 = max(_100, 0.0f);
    float _110 = dot(float3(_107, _108, _109), float3(0.26269999146461487f, 0.6779999732971191f, 0.059300001710653305f));
    float _111 = _110 / cb0_002x;
    float _112 = _111 + 1.0f;
    float _113 = 1.0f / _112;
    float _114 = _113 * cb0_002x;
    float _115 = _114 + -1.0f;
    float _116 = _115 * _10.w;
    float _117 = _116 + 1.0f;
    float _118 = _117 * _107;
    float _119 = _117 * _108;
    float _120 = _117 * _109;
    _122 = _118;
    _123 = _119;
    _124 = _120;
  } else {
    _122 = _98;
    _123 = _99;
    _124 = _100;
  }
  float _125 = 1.0f - _10.w;
  float _126 = _122 * _125;
  float _127 = _123 * _125;
  float _128 = _124 * _125;
  float _129 = _53 * cb0_002x;
  float _130 = _54 * cb0_002x;
  float _131 = _55 * cb0_002x;
  float _132 = _126 + _129;
  float _133 = _127 + _130;
  float _134 = _128 + _131;
  float _135 = _132 * 0.012500000186264515f;
  float _136 = _133 * 0.012500000186264515f;
  float _137 = _134 * 0.012500000186264515f;
  SV_Target.x = _135;
  SV_Target.y = _136;
  SV_Target.z = _137;
  SV_Target.w = 1.0f;
  return SV_Target;
}

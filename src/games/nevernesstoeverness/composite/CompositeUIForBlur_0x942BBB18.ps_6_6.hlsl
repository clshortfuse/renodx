#include "./composite.hlsli"

Texture2D<float4> t0 : register(t0);

Texture2D<float4> t1 : register(t1);

cbuffer cb0 : register(b0) {
  float cb0_002x : packoffset(c002.x);
  float cb0_002y : packoffset(c002.y);
};

SamplerState s0 : register(s0);

float4 main(
  noperspective float2 TEXCOORD : TEXCOORD,
  noperspective float4 SV_Position : SV_Position
) : SV_Target {
  float4 SV_Target;
  float4 _10 = t0.Sample(s0, float2(TEXCOORD.x, TEXCOORD.y));
  float _15 = _10.x * 0.07739938050508499f;
  float _16 = _10.y * 0.07739938050508499f;
  float _17 = _10.z * 0.07739938050508499f;
  float _18 = abs(_10.x);
  float _19 = abs(_10.y);
  float _20 = abs(_10.z);
  float _21 = _18 * 0.9478672742843628f;
  float _22 = _19 * 0.9478672742843628f;
  float _23 = _20 * 0.9478672742843628f;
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
  bool _36 = (_10.x > 0.040449999272823334f);
  bool _37 = (_10.y > 0.040449999272823334f);
  bool _38 = (_10.z > 0.040449999272823334f);
  float _39 = select(_36, _33, _15);
  float _40 = select(_37, _34, _16);
  float _41 = select(_38, _35, _17);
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
  float4 _57 = t1.Sample(s0, float2(TEXCOORD.x, TEXCOORD.y));
  float _61 = log2(_57.x);
  float _62 = log2(_57.y);
  float _63 = log2(_57.z);
  float _64 = _61 * 0.012683313339948654f;
  float _65 = _62 * 0.012683313339948654f;
  float _66 = _63 * 0.012683313339948654f;
  float _67 = exp2(_64);
  float _68 = exp2(_65);
  float _69 = exp2(_66);
  float _70 = _67 + -0.8359375f;
  float _71 = _68 + -0.8359375f;
  float _72 = _69 + -0.8359375f;
  float _73 = max(0.0f, _70);
  float _74 = max(0.0f, _71);
  float _75 = max(0.0f, _72);
  float _76 = _67 * 18.6875f;
  float _77 = _68 * 18.6875f;
  float _78 = _69 * 18.6875f;
  float _79 = 18.8515625f - _76;
  float _80 = 18.8515625f - _77;
  float _81 = 18.8515625f - _78;
  float _82 = _73 / _79;
  float _83 = _74 / _80;
  float _84 = _75 / _81;
  float _85 = log2(_82);
  float _86 = log2(_83);
  float _87 = log2(_84);
  float _88 = _85 * 6.277394771575928f;
  float _89 = _86 * 6.277394771575928f;
  float _90 = _87 * 6.277394771575928f;
  float _91 = exp2(_88);
  float _92 = exp2(_89);
  float _93 = exp2(_90);
  float _94 = _91 * 10000.0f;
  float _95 = _92 * 10000.0f;
  float _96 = _93 * 10000.0f;
  bool _98 = (_10.w > 0.0f);
  bool _99 = (_10.w < 1.0f);
  bool _100 = _98 && _99;
  float _117;
  float _118;
  float _119;
  if (_100) {
    float _102 = max(_94, 0.0f);
    float _103 = max(_95, 0.0f);
    float _104 = max(_96, 0.0f);
    float _105 = dot(float3(_102, _103, _104), float3(0.26269999146461487f, 0.6779999732971191f, 0.059300001710653305f));
    float _106 = _105 / cb0_002x;
    float _107 = _106 + 1.0f;
    float _108 = 1.0f / _107;
    float _109 = _108 * cb0_002x;
    float _110 = _109 + -1.0f;
    float _111 = _110 * _10.w;
    float _112 = _111 + 1.0f;
    float _113 = _112 * _102;
    float _114 = _112 * _103;
    float _115 = _112 * _104;
    _117 = _113;
    _118 = _114;
    _119 = _115;
  } else {
    _117 = _94;
    _118 = _95;
    _119 = _96;
  }
  float _120 = 1.0f - _10.w;
  float _121 = _117 * _120;
  float _122 = _118 * _120;
  float _123 = _119 * _120;
  float _124 = _53 * cb0_002x;
  float _125 = _54 * cb0_002x;
  float _126 = _55 * cb0_002x;
  float _127 = _121 + _124;
  float _128 = _122 + _125;
  float _129 = _123 + _126;
  float _130 = _127 * 0.012500000186264515f;
  float _131 = _128 * 0.012500000186264515f;
  float _132 = _129 * 0.012500000186264515f;
  // CUSTOM: same blend as the main composite, stored so the UNORM blur targets do not clip it
  if (RENODX_TONE_MAP_TYPE != 0.f) {
    return float4(nte::EncodeBlur(nte::BlendUI(_10, _57.rgb)), 1.f);
  }
  SV_Target.x = _130;
  SV_Target.y = _131;
  SV_Target.z = _132;
  SV_Target.w = 1.0f;
  return SV_Target;
}

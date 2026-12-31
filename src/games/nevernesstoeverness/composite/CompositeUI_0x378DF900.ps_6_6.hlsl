#include "./composite.hlsli"

Texture2D<float4> t0 : register(t0);

Texture2D<float4> t1 : register(t1);

cbuffer cb0 : register(b0) {
  float cb0_001z : packoffset(c001.z);
  float cb0_001w : packoffset(c001.w);
};

SamplerState s0 : register(s0);

SamplerState s1 : register(s1);

float4 main(
  noperspective float2 TEXCOORD : TEXCOORD,
  noperspective float4 SV_Position : SV_Position
) : SV_Target {
  float4 SV_Target;
  float4 _11 = t0.Sample(s0, float2(TEXCOORD.x, TEXCOORD.y));
  float _16 = _11.x * 0.07739938050508499f;
  float _17 = _11.y * 0.07739938050508499f;
  float _18 = _11.z * 0.07739938050508499f;
  float _19 = abs(_11.x);
  float _20 = abs(_11.y);
  float _21 = abs(_11.z);
  float _22 = _19 * 0.9478672742843628f;
  float _23 = _20 * 0.9478672742843628f;
  float _24 = _21 * 0.9478672742843628f;
  float _25 = _22 + 0.05213269963860512f;
  float _26 = _23 + 0.05213269963860512f;
  float _27 = _24 + 0.05213269963860512f;
  float _28 = log2(_25);
  float _29 = log2(_26);
  float _30 = log2(_27);
  float _31 = _28 * 2.4000000953674316f;
  float _32 = _29 * 2.4000000953674316f;
  float _33 = _30 * 2.4000000953674316f;
  float _34 = exp2(_31);
  float _35 = exp2(_32);
  float _36 = exp2(_33);
  bool _37 = (_11.x > 0.040449999272823334f);
  bool _38 = (_11.y > 0.040449999272823334f);
  bool _39 = (_11.z > 0.040449999272823334f);
  float _40 = select(_37, _34, _16);
  float _41 = select(_38, _35, _17);
  float _42 = select(_39, _36, _18);
  float _43 = _40 * 0.6274039149284363f;
  float _44 = mad(0.3292830288410187f, _41, _43);
  float _45 = mad(0.043313056230545044f, _42, _44);
  float _46 = _40 * 0.06909731030464172f;
  float _47 = mad(0.919540286064148f, _41, _46);
  float _48 = mad(0.011362319812178612f, _42, _47);
  float _49 = _40 * 0.016391439363360405f;
  float _50 = mad(0.08801331371068954f, _41, _49);
  float _51 = mad(0.8955953121185303f, _42, _50);
  float _54 = cb0_001w * _45;
  float _55 = cb0_001w * _48;
  float _56 = cb0_001w * _51;
  float4 _59 = t1.Sample(s1, float2(TEXCOORD.x, TEXCOORD.y));
  float _63 = log2(_59.x);
  float _64 = log2(_59.y);
  float _65 = log2(_59.z);
  float _66 = _63 * 0.012683313339948654f;
  float _67 = _64 * 0.012683313339948654f;
  float _68 = _65 * 0.012683313339948654f;
  float _69 = exp2(_66);
  float _70 = exp2(_67);
  float _71 = exp2(_68);
  float _72 = _69 + -0.8359375f;
  float _73 = _70 + -0.8359375f;
  float _74 = _71 + -0.8359375f;
  float _75 = max(0.0f, _72);
  float _76 = max(0.0f, _73);
  float _77 = max(0.0f, _74);
  float _78 = _69 * 18.6875f;
  float _79 = _70 * 18.6875f;
  float _80 = _71 * 18.6875f;
  float _81 = 18.8515625f - _78;
  float _82 = 18.8515625f - _79;
  float _83 = 18.8515625f - _80;
  float _84 = _75 / _81;
  float _85 = _76 / _82;
  float _86 = _77 / _83;
  float _87 = log2(_84);
  float _88 = log2(_85);
  float _89 = log2(_86);
  float _90 = _87 * 6.277394771575928f;
  float _91 = _88 * 6.277394771575928f;
  float _92 = _89 * 6.277394771575928f;
  float _93 = exp2(_90);
  float _94 = exp2(_91);
  float _95 = exp2(_92);
  float _96 = _93 * 10000.0f;
  float _97 = _94 * 10000.0f;
  float _98 = _95 * 10000.0f;
  bool _100 = (_11.w > 0.0f);
  bool _101 = (_11.w < 1.0f);
  bool _102 = _100 && _101;
  float _119;
  float _120;
  float _121;
  if (_102) {
    float _104 = max(_96, 0.0f);
    float _105 = max(_97, 0.0f);
    float _106 = max(_98, 0.0f);
    float _107 = dot(float3(_104, _105, _106), float3(0.26269999146461487f, 0.6779999732971191f, 0.059300001710653305f));
    float _108 = _107 / cb0_001z;
    float _109 = _108 + 1.0f;
    float _110 = 1.0f / _109;
    float _111 = _110 * cb0_001z;
    float _112 = _111 + -1.0f;
    float _113 = _112 * _11.w;
    float _114 = _113 + 1.0f;
    float _115 = _114 * _104;
    float _116 = _114 * _105;
    float _117 = _114 * _106;
    _119 = _115;
    _120 = _116;
    _121 = _117;
  } else {
    _119 = _96;
    _120 = _97;
    _121 = _98;
  }
  float _122 = 1.0f - _11.w;
  float _123 = _119 * _122;
  float _124 = _120 * _122;
  float _125 = _121 * _122;
  float _126 = _54 * cb0_001z;
  float _127 = _55 * cb0_001z;
  float _128 = _56 * cb0_001z;
  float _129 = _123 + _126;
  float _130 = _124 + _127;
  float _131 = _125 + _128;
  float _132 = _129 * 9.999999747378752e-05f;
  float _133 = _130 * 9.999999747378752e-05f;
  float _134 = _131 * 9.999999747378752e-05f;
  float _135 = log2(_132);
  float _136 = log2(_133);
  float _137 = log2(_134);
  float _138 = _135 * 0.1593017578125f;
  float _139 = _136 * 0.1593017578125f;
  float _140 = _137 * 0.1593017578125f;
  float _141 = exp2(_138);
  float _142 = exp2(_139);
  float _143 = exp2(_140);
  float _144 = _141 * 18.8515625f;
  float _145 = _142 * 18.8515625f;
  float _146 = _143 * 18.8515625f;
  float _147 = _144 + 0.8359375f;
  float _148 = _145 + 0.8359375f;
  float _149 = _146 + 0.8359375f;
  float _150 = _141 * 18.6875f;
  float _151 = _142 * 18.6875f;
  float _152 = _143 * 18.6875f;
  float _153 = _150 + 1.0f;
  float _154 = _151 + 1.0f;
  float _155 = _152 + 1.0f;
  float _156 = 1.0f / _153;
  float _157 = 1.0f / _154;
  float _158 = 1.0f / _155;
  float _159 = _156 * _147;
  float _160 = _157 * _148;
  float _161 = _158 * _149;
  float _162 = log2(_159);
  float _163 = log2(_160);
  float _164 = log2(_161);
  float _165 = _162 * 78.84375f;
  float _166 = _163 * 78.84375f;
  float _167 = _164 * 78.84375f;
  float _168 = exp2(_165);
  float _169 = exp2(_166);
  float _170 = exp2(_167);
  // CUSTOM: separate UI brightness, blended as in SDR
  if (RENODX_TONE_MAP_TYPE != 0.f) {
    return float4(renodx::color::pq::EncodeSafe(nte::BlendUI(_11, _59.rgb), 1.f), _11.w);
  }
  SV_Target.x = _168;
  SV_Target.y = _169;
  SV_Target.z = _170;
  SV_Target.w = _11.w;
  return SV_Target;
}

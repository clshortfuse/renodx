// Cronos: The New Dawn (buildid 27089355), UI composite to the HDR10 swapchain.
#include "./composite.hlsli"

Texture2D<float4> t0 : register(t0);

Texture2D<float4> t1 : register(t1);

cbuffer cb0 : register(b0) {
  float cb0_001z : packoffset(c001.z);  // UILevel
  float cb0_001w : packoffset(c001.w);  // UILuminance
};

SamplerState s0 : register(s0);

SamplerState s1 : register(s1);

float4 main(
  noperspective float4 TEXCOORD : TEXCOORD,
  noperspective float4 SV_Position : SV_Position
) : SV_Target {
  float4 SV_Target;
  float4 _11 = t0.Sample(s0, float2(TEXCOORD.x, TEXCOORD.y));
  float _16 = max(6.103519990574569e-05f, _11.x);
  float _17 = max(6.103519990574569e-05f, _11.y);
  float _18 = max(6.103519990574569e-05f, _11.z);
  float _19 = _16 * 0.07739938050508499f;
  float _20 = _17 * 0.07739938050508499f;
  float _21 = _18 * 0.07739938050508499f;
  float _22 = _16 * 0.9478672742843628f;
  float _23 = _17 * 0.9478672742843628f;
  float _24 = _18 * 0.9478672742843628f;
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
  bool _37 = (_16 > 0.040449999272823334f);
  bool _38 = (_17 > 0.040449999272823334f);
  bool _39 = (_18 > 0.040449999272823334f);
  float _40 = select(_37, _34, _19);
  float _41 = select(_38, _35, _20);
  float _42 = select(_39, _36, _21);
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

  // CUSTOM: the mod composites the UI itself, unless the tone mapper is Vanilla.
  if (HandleUICompositing(_11, _59, SV_Target, t1, s1, TEXCOORD.xy)) {
    return SV_Target;
  }

  float _63 = max(9.999999747378752e-05f, _59.x);
  float _64 = max(9.999999747378752e-05f, _59.y);
  float _65 = max(9.999999747378752e-05f, _59.z);
  float _66 = log2(_63);
  float _67 = log2(_64);
  float _68 = log2(_65);
  float _69 = _66 * 0.012683313339948654f;
  float _70 = _67 * 0.012683313339948654f;
  float _71 = _68 * 0.012683313339948654f;
  float _72 = exp2(_69);
  float _73 = exp2(_70);
  float _74 = exp2(_71);
  float _75 = _72 + -0.8359375f;
  float _76 = _73 + -0.8359375f;
  float _77 = _74 + -0.8359375f;
  float _78 = max(0.0f, _75);
  float _79 = max(0.0f, _76);
  float _80 = max(0.0f, _77);
  float _81 = _72 * 18.6875f;
  float _82 = _73 * 18.6875f;
  float _83 = _74 * 18.6875f;
  float _84 = 18.8515625f - _81;
  float _85 = 18.8515625f - _82;
  float _86 = 18.8515625f - _83;
  float _87 = _78 / _84;
  float _88 = _79 / _85;
  float _89 = _80 / _86;
  float _90 = log2(_87);
  float _91 = log2(_88);
  float _92 = log2(_89);
  float _93 = _90 * 6.277394771575928f;
  float _94 = _91 * 6.277394771575928f;
  float _95 = _92 * 6.277394771575928f;
  float _96 = exp2(_93);
  float _97 = exp2(_94);
  float _98 = exp2(_95);
  float _99 = _96 * 10000.0f;
  float _100 = _97 * 10000.0f;
  float _101 = _98 * 10000.0f;
  bool _104 = (_11.w > 0.0f);
  bool _105 = (_11.w < 1.0f);
  bool _106 = _104 && _105;
  float _123;
  float _124;
  float _125;
  if (_106) {
    float _108 = max(_99, 0.0f);
    float _109 = max(_100, 0.0f);
    float _110 = max(_101, 0.0f);
    float _111 = dot(float3(_108, _109, _110), float3(0.26269999146461487f, 0.6779999732971191f, 0.059300001710653305f));
    float _112 = _111 / cb0_001z;
    float _113 = _112 + 1.0f;
    float _114 = 1.0f / _113;
    float _115 = _114 * cb0_001z;
    float _116 = _115 + -1.0f;
    float _117 = _116 * _11.w;
    float _118 = _117 + 1.0f;
    float _119 = _118 * _108;
    float _120 = _118 * _109;
    float _121 = _118 * _110;
    _123 = _119;
    _124 = _120;
    _125 = _121;
  } else {
    _123 = _99;
    _124 = _100;
    _125 = _101;
  }
  float _126 = 1.0f - _11.w;
  float _127 = _123 * _126;
  float _128 = _124 * _126;
  float _129 = _125 * _126;
  float _130 = _54 * cb0_001z;
  float _131 = _55 * cb0_001z;
  float _132 = _56 * cb0_001z;
  float _133 = _127 + _130;
  float _134 = _128 + _131;
  float _135 = _129 + _132;
  float _136 = max(9.999999747378752e-05f, _133);
  float _137 = max(9.999999747378752e-05f, _134);
  float _138 = max(9.999999747378752e-05f, _135);
  float _139 = _136 * 9.999999747378752e-05f;
  float _140 = _137 * 9.999999747378752e-05f;
  float _141 = _138 * 9.999999747378752e-05f;
  float _142 = log2(_139);
  float _143 = log2(_140);
  float _144 = log2(_141);
  float _145 = _142 * 0.1593017578125f;
  float _146 = _143 * 0.1593017578125f;
  float _147 = _144 * 0.1593017578125f;
  float _148 = exp2(_145);
  float _149 = exp2(_146);
  float _150 = exp2(_147);
  float _151 = _148 * 18.8515625f;
  float _152 = _149 * 18.8515625f;
  float _153 = _150 * 18.8515625f;
  float _154 = _151 + 0.8359375f;
  float _155 = _152 + 0.8359375f;
  float _156 = _153 + 0.8359375f;
  float _157 = _148 * 18.6875f;
  float _158 = _149 * 18.6875f;
  float _159 = _150 * 18.6875f;
  float _160 = _157 + 1.0f;
  float _161 = _158 + 1.0f;
  float _162 = _159 + 1.0f;
  float _163 = 1.0f / _160;
  float _164 = 1.0f / _161;
  float _165 = 1.0f / _162;
  float _166 = _163 * _154;
  float _167 = _164 * _155;
  float _168 = _165 * _156;
  float _169 = log2(_166);
  float _170 = log2(_167);
  float _171 = log2(_168);
  float _172 = _169 * 78.84375f;
  float _173 = _170 * 78.84375f;
  float _174 = _171 * 78.84375f;
  float _175 = exp2(_172);
  float _176 = exp2(_173);
  float _177 = exp2(_174);
  SV_Target.x = _175;
  SV_Target.y = _176;
  SV_Target.z = _177;
  SV_Target.w = _11.w;
  return SV_Target;
}

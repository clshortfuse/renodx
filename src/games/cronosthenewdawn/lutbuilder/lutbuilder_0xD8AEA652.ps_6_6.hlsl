// Cronos: The New Dawn (buildid 27089355), PostProcessCombineLUTs without grading LUTs: SDR output, white balance, pixel shader.
// Vanilla, with the black floor fix only.
#include "./colorcorrectall.hlsli"

cbuffer cb0 : register(b0) {
  float cb0_012w : packoffset(c012.w);  // PostVibrance
  float cb0_013x : packoffset(c013.x);  // PostSaturation
  float cb0_013y : packoffset(c013.y);  // PostContrast
  float cb0_013z : packoffset(c013.z);  // PostBlackLevel
  float cb0_014x : packoffset(c014.x);  // OverlayColor.x
  float cb0_014y : packoffset(c014.y);  // OverlayColor.y
  float cb0_014z : packoffset(c014.z);  // OverlayColor.z
  float cb0_014w : packoffset(c014.w);  // OverlayColor.w
  float cb0_015x : packoffset(c015.x);  // ColorScale.x
  float cb0_015y : packoffset(c015.y);  // ColorScale.y
  float cb0_015z : packoffset(c015.z);  // ColorScale.z
  float cb0_016x : packoffset(c016.x);  // ColorSaturation.x
  float cb0_016y : packoffset(c016.y);  // ColorSaturation.y
  float cb0_016z : packoffset(c016.z);  // ColorSaturation.z
  float cb0_016w : packoffset(c016.w);  // ColorSaturation.w
  float cb0_017x : packoffset(c017.x);  // ColorContrast.x
  float cb0_017y : packoffset(c017.y);  // ColorContrast.y
  float cb0_017z : packoffset(c017.z);  // ColorContrast.z
  float cb0_017w : packoffset(c017.w);  // ColorContrast.w
  float cb0_018x : packoffset(c018.x);  // ColorGamma.x
  float cb0_018y : packoffset(c018.y);  // ColorGamma.y
  float cb0_018z : packoffset(c018.z);  // ColorGamma.z
  float cb0_018w : packoffset(c018.w);  // ColorGamma.w
  float cb0_019x : packoffset(c019.x);  // ColorGain.x
  float cb0_019y : packoffset(c019.y);  // ColorGain.y
  float cb0_019z : packoffset(c019.z);  // ColorGain.z
  float cb0_019w : packoffset(c019.w);  // ColorGain.w
  float cb0_020x : packoffset(c020.x);  // ColorOffset.x
  float cb0_020y : packoffset(c020.y);  // ColorOffset.y
  float cb0_020z : packoffset(c020.z);  // ColorOffset.z
  float cb0_020w : packoffset(c020.w);  // ColorOffset.w
  float cb0_021x : packoffset(c021.x);  // ColorSaturationShadows.x
  float cb0_021y : packoffset(c021.y);  // ColorSaturationShadows.y
  float cb0_021z : packoffset(c021.z);  // ColorSaturationShadows.z
  float cb0_021w : packoffset(c021.w);  // ColorSaturationShadows.w
  float cb0_022x : packoffset(c022.x);  // ColorContrastShadows.x
  float cb0_022y : packoffset(c022.y);  // ColorContrastShadows.y
  float cb0_022z : packoffset(c022.z);  // ColorContrastShadows.z
  float cb0_022w : packoffset(c022.w);  // ColorContrastShadows.w
  float cb0_023x : packoffset(c023.x);  // ColorGammaShadows.x
  float cb0_023y : packoffset(c023.y);  // ColorGammaShadows.y
  float cb0_023z : packoffset(c023.z);  // ColorGammaShadows.z
  float cb0_023w : packoffset(c023.w);  // ColorGammaShadows.w
  float cb0_024x : packoffset(c024.x);  // ColorGainShadows.x
  float cb0_024y : packoffset(c024.y);  // ColorGainShadows.y
  float cb0_024z : packoffset(c024.z);  // ColorGainShadows.z
  float cb0_024w : packoffset(c024.w);  // ColorGainShadows.w
  float cb0_025x : packoffset(c025.x);  // ColorOffsetShadows.x
  float cb0_025y : packoffset(c025.y);  // ColorOffsetShadows.y
  float cb0_025z : packoffset(c025.z);  // ColorOffsetShadows.z
  float cb0_025w : packoffset(c025.w);  // ColorOffsetShadows.w
  float cb0_026x : packoffset(c026.x);  // ColorSaturationMidtones.x
  float cb0_026y : packoffset(c026.y);  // ColorSaturationMidtones.y
  float cb0_026z : packoffset(c026.z);  // ColorSaturationMidtones.z
  float cb0_026w : packoffset(c026.w);  // ColorSaturationMidtones.w
  float cb0_027x : packoffset(c027.x);  // ColorContrastMidtones.x
  float cb0_027y : packoffset(c027.y);  // ColorContrastMidtones.y
  float cb0_027z : packoffset(c027.z);  // ColorContrastMidtones.z
  float cb0_027w : packoffset(c027.w);  // ColorContrastMidtones.w
  float cb0_028x : packoffset(c028.x);  // ColorGammaMidtones.x
  float cb0_028y : packoffset(c028.y);  // ColorGammaMidtones.y
  float cb0_028z : packoffset(c028.z);  // ColorGammaMidtones.z
  float cb0_028w : packoffset(c028.w);  // ColorGammaMidtones.w
  float cb0_029x : packoffset(c029.x);  // ColorGainMidtones.x
  float cb0_029y : packoffset(c029.y);  // ColorGainMidtones.y
  float cb0_029z : packoffset(c029.z);  // ColorGainMidtones.z
  float cb0_029w : packoffset(c029.w);  // ColorGainMidtones.w
  float cb0_030x : packoffset(c030.x);  // ColorOffsetMidtones.x
  float cb0_030y : packoffset(c030.y);  // ColorOffsetMidtones.y
  float cb0_030z : packoffset(c030.z);  // ColorOffsetMidtones.z
  float cb0_030w : packoffset(c030.w);  // ColorOffsetMidtones.w
  float cb0_031x : packoffset(c031.x);  // ColorSaturationHighlights.x
  float cb0_031y : packoffset(c031.y);  // ColorSaturationHighlights.y
  float cb0_031z : packoffset(c031.z);  // ColorSaturationHighlights.z
  float cb0_031w : packoffset(c031.w);  // ColorSaturationHighlights.w
  float cb0_032x : packoffset(c032.x);  // ColorContrastHighlights.x
  float cb0_032y : packoffset(c032.y);  // ColorContrastHighlights.y
  float cb0_032z : packoffset(c032.z);  // ColorContrastHighlights.z
  float cb0_032w : packoffset(c032.w);  // ColorContrastHighlights.w
  float cb0_033x : packoffset(c033.x);  // ColorGammaHighlights.x
  float cb0_033y : packoffset(c033.y);  // ColorGammaHighlights.y
  float cb0_033z : packoffset(c033.z);  // ColorGammaHighlights.z
  float cb0_033w : packoffset(c033.w);  // ColorGammaHighlights.w
  float cb0_034x : packoffset(c034.x);  // ColorGainHighlights.x
  float cb0_034y : packoffset(c034.y);  // ColorGainHighlights.y
  float cb0_034z : packoffset(c034.z);  // ColorGainHighlights.z
  float cb0_034w : packoffset(c034.w);  // ColorGainHighlights.w
  float cb0_035x : packoffset(c035.x);  // ColorOffsetHighlights.x
  float cb0_035y : packoffset(c035.y);  // ColorOffsetHighlights.y
  float cb0_035z : packoffset(c035.z);  // ColorOffsetHighlights.z
  float cb0_035w : packoffset(c035.w);  // ColorOffsetHighlights.w
  float cb0_036x : packoffset(c036.x);  // LUTSize
  float cb0_036y : packoffset(c036.y);  // WhiteTemp
  float cb0_036z : packoffset(c036.z);  // WhiteTint
  float cb0_036w : packoffset(c036.w);  // ColorCorrectionShadowsMax
  float cb0_037x : packoffset(c037.x);  // ColorCorrectionHighlightsMin
  float cb0_037y : packoffset(c037.y);  // ColorCorrectionHighlightsMax
  float cb0_037z : packoffset(c037.z);  // BlueCorrection
  float cb0_037w : packoffset(c037.w);  // ExpandGamut
  float cb0_038x : packoffset(c038.x);  // ToneCurveAmount
  float cb0_038y : packoffset(c038.y);  // FilmSlope
  float cb0_038z : packoffset(c038.z);  // FilmToe
  float cb0_038w : packoffset(c038.w);  // FilmShoulder
  float cb0_039x : packoffset(c039.x);  // FilmBlackClip
  float cb0_039y : packoffset(c039.y);  // FilmWhiteClip
  int cb0_039w : packoffset(c039.w);  // bIsTemperatureWhiteBalance
  float cb0_040x : packoffset(c040.x);  // MappingPolynomial.x
  float cb0_040y : packoffset(c040.y);  // MappingPolynomial.y
  float cb0_040z : packoffset(c040.z);  // MappingPolynomial.z
  float cb0_041y : packoffset(c041.y);  // InverseGamma.y
  int cb0_042x : packoffset(c042.x);  // OutputGamut
};

cbuffer cb1 : register(b1) {
  float4 WorkingColorSpace_000[4] : packoffset(c000.x);  // WorkingColorSpace.ToXYZ
  float4 WorkingColorSpace_064[4] : packoffset(c004.x);  // WorkingColorSpace.FromXYZ
  float4 WorkingColorSpace_128[4] : packoffset(c008.x);  // WorkingColorSpace.ToAP1
  float4 WorkingColorSpace_192[4] : packoffset(c012.x);  // WorkingColorSpace.FromAP1
  float4 WorkingColorSpace_256[4] : packoffset(c016.x);  // WorkingColorSpace.ToAP0
  int WorkingColorSpace_320 : packoffset(c020.x);  // WorkingColorSpace.bIsSRGB
};

float4 main(
  noperspective float2 TEXCOORD : TEXCOORD,
  noperspective float4 SV_Position : SV_Position,
  nointerpolation uint SV_RenderTargetArrayIndex : SV_RenderTargetArrayIndex
) : SV_Target {
  float4 SV_Target;
  float _10 = 0.5f / cb0_036x;
  float _11 = TEXCOORD.x - _10;
  float _12 = TEXCOORD.y - _10;
  float _13 = cb0_036x * _11;
  float _14 = cb0_036x * _12;
  float _15 = cb0_036x + -1.0f;
  float _16 = _13 / _15;
  float _17 = _14 / _15;
  float _18 = float((uint)(int)(SV_RenderTargetArrayIndex));
  float _19 = _18 / _15;
  bool _22 = (cb0_042x == 1);
  float _39;
  float _40;
  float _41;
  float _42;
  float _43;
  float _44;
  float _45;
  float _46;
  float _47;
  float _110;
  float _817;
  float _850;
  float _864;
  float _928;
  float _1172;
  float _1173;
  float _1174;
  float _1190;
  float _1191;
  float _1192;
  float _1228;
  float _1229;
  float _1230;
  float _1254;
  float _1255;
  float _1256;
  float _1267;
  float _1278;
  float _1289;
  if (!_22) {
    bool _24 = (cb0_042x == 2);
    if (!_24) {
      bool _26 = (cb0_042x == 3);
      if (!_26) {
        bool _28 = (cb0_042x == 4);
        float _29 = select(_28, 1.0f, 1.705051064491272f);
        float _30 = select(_28, 0.0f, -0.6217921376228333f);
        float _31 = select(_28, 0.0f, -0.0832589864730835f);
        float _32 = select(_28, 0.0f, -0.13025647401809692f);
        float _33 = select(_28, 1.0f, 1.140804648399353f);
        float _34 = select(_28, 0.0f, -0.010548308491706848f);
        float _35 = select(_28, 0.0f, -0.024003351107239723f);
        float _36 = select(_28, 0.0f, -0.1289689838886261f);
        float _37 = select(_28, 1.0f, 1.1529725790023804f);
        _39 = _29;
        _40 = _30;
        _41 = _31;
        _42 = _32;
        _43 = _33;
        _44 = _34;
        _45 = _35;
        _46 = _36;
        _47 = _37;
      } else {
        _39 = 0.6954522132873535f;
        _40 = 0.14067870378494263f;
        _41 = 0.16386906802654266f;
        _42 = 0.044794563204050064f;
        _43 = 0.8596711158752441f;
        _44 = 0.0955343171954155f;
        _45 = -0.005525882821530104f;
        _46 = 0.004025210160762072f;
        _47 = 1.0015007257461548f;
      }
    } else {
      _39 = 1.0258246660232544f;
      _40 = -0.020053181797266006f;
      _41 = -0.005771636962890625f;
      _42 = -0.002234415616840124f;
      _43 = 1.0045864582061768f;
      _44 = -0.002352118492126465f;
      _45 = -0.005013350863009691f;
      _46 = -0.025290070101618767f;
      _47 = 1.0303035974502563f;
    }
  } else {
    _39 = 1.3792141675949097f;
    _40 = -0.30886411666870117f;
    _41 = -0.0703500509262085f;
    _42 = -0.06933490186929703f;
    _43 = 1.08229660987854f;
    _44 = -0.012961871922016144f;
    _45 = -0.0021590073592960835f;
    _46 = -0.0454593189060688f;
    _47 = 1.0476183891296387f;
  }
  float _48 = _16 + -0.4340175986289978f;
  float _49 = _17 + -0.4340175986289978f;
  float _50 = _19 + -0.4340175986289978f;
  float _51 = _48 * 14.0f;
  float _52 = _49 * 14.0f;
  float _53 = _50 * 14.0f;
  float _54 = exp2(_51);
  float _55 = exp2(_52);
  float _56 = exp2(_53);
  float _57 = _54 * 0.18000000715255737f;
  float _58 = _55 * 0.18000000715255737f;
  float _59 = _56 * 0.18000000715255737f;
  float _60 = _57 + -0.002667719265446067f;
  float _61 = _58 + -0.002667719265446067f;
  float _62 = _59 + -0.002667719265446067f;
  bool _89 = (cb0_039w != 0);
  float _92 = cb0_036y * 1.0005563497543335f;
  float _93 = 0.9994439482688904f / cb0_036y;
  bool _94 = !(_92 <= 7000.0f);
  if (!_94) {
    float _96 = _93 * 4607000064.0f;
    float _97 = 2967800.0f - _96;
    float _98 = _97 * _93;
    float _99 = _98 + 99.11000061035156f;
    float _100 = _99 * _93;
    float _101 = _100 + 0.24406300485134125f;
    _110 = _101;
  } else {
    float _103 = _93 * 2006400000.0f;
    float _104 = 1901800.0f - _103;
    float _105 = _104 * _93;
    float _106 = _105 + 247.47999572753906f;
    float _107 = _106 * _93;
    float _108 = _107 + 0.23703999817371368f;
    _110 = _108;
  }
  float _111 = _110 * _110;
  float _112 = _111 * 3.0f;
  float _113 = _110 * 2.869999885559082f;
  float _114 = _113 + -0.2750000059604645f;
  float _115 = _114 - _112;
  float _116 = cb0_036y * 1.2864121856637212e-07f;
  float _117 = _116 + 0.00015411825734190643f;
  float _118 = _117 * cb0_036y;
  float _119 = _118 + 0.8601177334785461f;
  float _120 = cb0_036y * 7.081451371959702e-07f;
  float _121 = _120 + 0.0008424202096648514f;
  float _122 = _121 * cb0_036y;
  float _123 = _122 + 1.0f;
  float _124 = _119 / _123;
  float _125 = cb0_036y * 4.204816761443908e-08f;
  float _126 = _125 + 4.228062607580796e-05f;
  float _127 = _126 * cb0_036y;
  float _128 = _127 + 0.31739872694015503f;
  float _129 = cb0_036y * 2.8974181986995973e-05f;
  float _130 = 1.0f - _129;
  float _131 = cb0_036y * cb0_036y;
  float _132 = _131 * 1.6145605741257896e-07f;
  float _133 = _130 + _132;
  float _134 = _128 / _133;
  float _135 = _124 * 3.0f;
  float _136 = _124 * 2.0f;
  float _137 = _134 * 8.0f;
  float _138 = _136 + 4.0f;
  float _139 = _138 - _137;
  float _140 = _135 / _139;
  float _141 = _134 * 2.0f;
  float _142 = _141 / _139;
  bool _143 = (cb0_036y < 4000.0f);
  float _144 = select(_143, _140, _110);
  float _145 = select(_143, _142, _115);
  float _146 = cb0_036y * 1916156.25f;
  float _147 = -1137581184.0f - _146;
  float _148 = _131 * 1.5317699909210205f;
  float _149 = _147 - _148;
  float _150 = cb0_036y + 1189.6199951171875f;
  float _151 = _150 * cb0_036y;
  float _152 = _151 + 1412139.875f;
  float _153 = _152 * _152;
  float _154 = _149 / _153;
  float _155 = cb0_036y * 705674.0f;
  float _156 = 1974715392.0f - _155;
  float _157 = _131 * 308.60699462890625f;
  float _158 = _156 - _157;
  float _159 = cb0_036y * 179.45599365234375f;
  float _160 = 6193636.0f - _159;
  float _161 = _160 + _131;
  float _162 = _161 * _161;
  float _163 = _158 / _162;
  float _164 = dot(float2(_154, _163), float2(_154, _163));
  float _165 = rsqrt(_164);
  float _166 = cb0_036z * 0.05000000074505806f;
  float _167 = _166 * _163;
  float _168 = _167 * _165;
  float _169 = _168 + _124;
  float _170 = _166 * _154;
  float _171 = _170 * _165;
  float _172 = _134 - _171;
  float _173 = _169 * 3.0f;
  float _174 = _169 * 2.0f;
  float _175 = _172 * 8.0f;
  float _176 = 4.0f - _175;
  float _177 = _176 + _174;
  float _178 = _173 / _177;
  float _179 = _172 * 2.0f;
  float _180 = _179 / _177;
  float _181 = _178 - _140;
  float _182 = _180 - _142;
  float _183 = _181 + _144;
  float _184 = _182 + _145;
  float _185 = select(_89, _183, 0.3127000033855438f);
  float _186 = select(_89, _184, 0.32899999618530273f);
  float _187 = select(_89, 0.3127000033855438f, _183);
  float _188 = select(_89, 0.32899999618530273f, _184);
  float _189 = max(_186, 1.000000013351432e-10f);
  float _190 = _185 / _189;
  float _191 = 1.0f - _185;
  float _192 = _191 - _186;
  float _193 = _192 / _189;
  float _194 = max(_188, 1.000000013351432e-10f);
  float _195 = _187 / _194;
  float _196 = 1.0f - _187;
  float _197 = _196 - _188;
  float _198 = _197 / _194;
  float _199 = _190 * 0.8950999975204468f;
  float _200 = _199 + 0.266400009393692f;
  float _201 = mad(-0.16140000522136688f, _193, _200);
  float _202 = _190 * 0.7501999735832214f;
  float _203 = 1.7135000228881836f - _202;
  float _204 = mad(0.03669999912381172f, _193, _203);
  float _205 = _190 * 0.03889999911189079f;
  float _206 = _205 + -0.06849999725818634f;
  float _207 = mad(1.0296000242233276f, _193, _206);
  float _208 = _195 * 0.8950999975204468f;
  float _209 = _208 + 0.266400009393692f;
  float _210 = mad(-0.16140000522136688f, _198, _209);
  float _211 = _195 * 0.7501999735832214f;
  float _212 = 1.7135000228881836f - _211;
  float _213 = mad(0.03669999912381172f, _198, _212);
  float _214 = _195 * 0.03889999911189079f;
  float _215 = _214 + -0.06849999725818634f;
  float _216 = mad(1.0296000242233276f, _198, _215);
  float _217 = _210 / _201;
  float _218 = _213 / _204;
  float _219 = _216 / _207;
  float _220 = mad(_218, -0.7501999735832214f, 0.0f);
  float _221 = mad(_218, 1.7135000228881836f, 0.0f);
  float _222 = mad(_218, 0.03669999912381172f, -0.0f);
  float _223 = mad(_219, 0.03889999911189079f, 0.0f);
  float _224 = mad(_219, -0.06849999725818634f, 0.0f);
  float _225 = mad(_219, 1.0296000242233276f, 0.0f);
  float _226 = _217 * 0.883457362651825f;
  float _227 = mad(-0.1470542997121811f, _220, _226);
  float _228 = mad(0.1599626988172531f, _223, _227);
  float _229 = _217 * 0.26293492317199707f;
  float _230 = mad(-0.1470542997121811f, _221, _229);
  float _231 = mad(0.1599626988172531f, _224, _230);
  float _232 = _217 * -0.15930065512657166f;
  float _233 = mad(-0.1470542997121811f, _222, _232);
  float _234 = mad(0.1599626988172531f, _225, _233);
  float _235 = _217 * 0.38695648312568665f;
  float _236 = mad(0.5183603167533875f, _220, _235);
  float _237 = mad(0.04929120093584061f, _223, _236);
  float _238 = _217 * 0.11516613513231277f;
  float _239 = mad(0.5183603167533875f, _221, _238);
  float _240 = mad(0.04929120093584061f, _224, _239);
  float _241 = _217 * -0.0697740763425827f;
  float _242 = mad(0.5183603167533875f, _222, _241);
  float _243 = mad(0.04929120093584061f, _225, _242);
  float _244 = _217 * -0.007634039502590895f;
  float _245 = mad(0.04004279896616936f, _220, _244);
  float _246 = mad(0.9684867262840271f, _223, _245);
  float _247 = _217 * -0.0022720457054674625f;
  float _248 = mad(0.04004279896616936f, _221, _247);
  float _249 = mad(0.9684867262840271f, _224, _248);
  float _250 = _217 * 0.0013765322510153055f;
  float _251 = mad(0.04004279896616936f, _222, _250);
  float _252 = mad(0.9684867262840271f, _225, _251);
  float _253 = _228 * (WorkingColorSpace_000[0].x);
  float _254 = mad(_231, (WorkingColorSpace_000[1].x), _253);
  float _255 = mad(_234, (WorkingColorSpace_000[2].x), _254);
  float _256 = _228 * (WorkingColorSpace_000[0].y);
  float _257 = mad(_231, (WorkingColorSpace_000[1].y), _256);
  float _258 = mad(_234, (WorkingColorSpace_000[2].y), _257);
  float _259 = _228 * (WorkingColorSpace_000[0].z);
  float _260 = mad(_231, (WorkingColorSpace_000[1].z), _259);
  float _261 = mad(_234, (WorkingColorSpace_000[2].z), _260);
  float _262 = _237 * (WorkingColorSpace_000[0].x);
  float _263 = mad(_240, (WorkingColorSpace_000[1].x), _262);
  float _264 = mad(_243, (WorkingColorSpace_000[2].x), _263);
  float _265 = _237 * (WorkingColorSpace_000[0].y);
  float _266 = mad(_240, (WorkingColorSpace_000[1].y), _265);
  float _267 = mad(_243, (WorkingColorSpace_000[2].y), _266);
  float _268 = _237 * (WorkingColorSpace_000[0].z);
  float _269 = mad(_240, (WorkingColorSpace_000[1].z), _268);
  float _270 = mad(_243, (WorkingColorSpace_000[2].z), _269);
  float _271 = _246 * (WorkingColorSpace_000[0].x);
  float _272 = mad(_249, (WorkingColorSpace_000[1].x), _271);
  float _273 = mad(_252, (WorkingColorSpace_000[2].x), _272);
  float _274 = _246 * (WorkingColorSpace_000[0].y);
  float _275 = mad(_249, (WorkingColorSpace_000[1].y), _274);
  float _276 = mad(_252, (WorkingColorSpace_000[2].y), _275);
  float _277 = _246 * (WorkingColorSpace_000[0].z);
  float _278 = mad(_249, (WorkingColorSpace_000[1].z), _277);
  float _279 = mad(_252, (WorkingColorSpace_000[2].z), _278);
  float _280 = _255 * (WorkingColorSpace_064[0].x);
  float _281 = mad((WorkingColorSpace_064[0].y), _264, _280);
  float _282 = mad((WorkingColorSpace_064[0].z), _273, _281);
  float _283 = _258 * (WorkingColorSpace_064[0].x);
  float _284 = mad((WorkingColorSpace_064[0].y), _267, _283);
  float _285 = mad((WorkingColorSpace_064[0].z), _276, _284);
  float _286 = _261 * (WorkingColorSpace_064[0].x);
  float _287 = mad((WorkingColorSpace_064[0].y), _270, _286);
  float _288 = mad((WorkingColorSpace_064[0].z), _279, _287);
  float _289 = _255 * (WorkingColorSpace_064[1].x);
  float _290 = mad((WorkingColorSpace_064[1].y), _264, _289);
  float _291 = mad((WorkingColorSpace_064[1].z), _273, _290);
  float _292 = _258 * (WorkingColorSpace_064[1].x);
  float _293 = mad((WorkingColorSpace_064[1].y), _267, _292);
  float _294 = mad((WorkingColorSpace_064[1].z), _276, _293);
  float _295 = _261 * (WorkingColorSpace_064[1].x);
  float _296 = mad((WorkingColorSpace_064[1].y), _270, _295);
  float _297 = mad((WorkingColorSpace_064[1].z), _279, _296);
  float _298 = _255 * (WorkingColorSpace_064[2].x);
  float _299 = mad((WorkingColorSpace_064[2].y), _264, _298);
  float _300 = mad((WorkingColorSpace_064[2].z), _273, _299);
  float _301 = _258 * (WorkingColorSpace_064[2].x);
  float _302 = mad((WorkingColorSpace_064[2].y), _267, _301);
  float _303 = mad((WorkingColorSpace_064[2].z), _276, _302);
  float _304 = _261 * (WorkingColorSpace_064[2].x);
  float _305 = mad((WorkingColorSpace_064[2].y), _270, _304);
  float _306 = mad((WorkingColorSpace_064[2].z), _279, _305);
  float _307 = _282 * _60;
  float _308 = mad(_285, _61, _307);
  float _309 = mad(_288, _62, _308);
  float _310 = _291 * _60;
  float _311 = mad(_294, _61, _310);
  float _312 = mad(_297, _62, _311);
  float _313 = _300 * _60;
  float _314 = mad(_303, _61, _313);
  float _315 = mad(_306, _62, _314);
  float _328 = (WorkingColorSpace_128[0].x) * _309;
  float _329 = mad((WorkingColorSpace_128[0].y), _312, _328);
  float _330 = mad((WorkingColorSpace_128[0].z), _315, _329);
  float _331 = (WorkingColorSpace_128[1].x) * _309;
  float _332 = mad((WorkingColorSpace_128[1].y), _312, _331);
  float _333 = mad((WorkingColorSpace_128[1].z), _315, _332);
  float _334 = (WorkingColorSpace_128[2].x) * _309;
  float _335 = mad((WorkingColorSpace_128[2].y), _312, _334);
  float _336 = mad((WorkingColorSpace_128[2].z), _315, _335);
  float _337 = dot(float3(_330, _333, _336), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _338 = _330 / _337;
  float _339 = _333 / _337;
  float _340 = _336 / _337;
  float _341 = _338 + -1.0f;
  float _342 = _339 + -1.0f;
  float _343 = _340 + -1.0f;
  float _344 = dot(float3(_341, _342, _343), float3(_341, _342, _343));
  float _345 = _344 * -4.0f;
  float _346 = exp2(_345);
  float _347 = 1.0f - _346;
  float _350 = _337 * _337;
  float _351 = _350 * -4.0f;
  float _352 = _351 * cb0_037w;
  float _353 = exp2(_352);
  float _354 = 1.0f - _353;
  float _355 = _354 * _347;
  float _356 = _330 * 1.3704125881195068f;
  float _357 = mad(-0.3292922377586365f, _333, _356);
  float _358 = mad(-0.06368321925401688f, _336, _357);
  float _359 = _330 * -0.08343357592821121f;
  float _360 = mad(1.0970927476882935f, _333, _359);
  float _361 = mad(-0.010861365124583244f, _336, _360);
  float _362 = _330 * -0.02579331398010254f;
  float _363 = mad(-0.09862580895423889f, _333, _362);
  float _364 = mad(1.2036951780319214f, _336, _363);
  float _365 = _358 - _330;
  float _366 = _361 - _333;
  float _367 = _364 - _336;
  float _368 = _365 * _355;
  float _369 = _366 * _355;
  float _370 = _367 * _355;
  float _371 = _368 + _330;
  float _372 = _369 + _333;
  float _373 = _370 + _336;
  float _374 = dot(float3(_371, _372, _373), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _385 = cb0_020x + cb0_025x;
  float _386 = cb0_020y + cb0_025y;
  float _387 = cb0_020z + cb0_025z;
  float _388 = cb0_020w + cb0_025w;
  float _399 = cb0_019x * cb0_024x;
  float _400 = cb0_019y * cb0_024y;
  float _401 = cb0_019z * cb0_024z;
  float _402 = cb0_019w * cb0_024w;
  float _413 = cb0_018x * cb0_023x;
  float _414 = cb0_018y * cb0_023y;
  float _415 = cb0_018z * cb0_023z;
  float _416 = cb0_018w * cb0_023w;
  float _427 = cb0_017x * cb0_022x;
  float _428 = cb0_017y * cb0_022y;
  float _429 = cb0_017z * cb0_022z;
  float _430 = cb0_017w * cb0_022w;
  float _441 = cb0_016x * cb0_021x;
  float _442 = cb0_016y * cb0_021y;
  float _443 = cb0_016z * cb0_021z;
  float _444 = cb0_016w * cb0_021w;
  float _445 = _441 * _444;
  float _446 = _442 * _444;
  float _447 = _443 * _444;
  float _448 = _371 - _374;
  float _449 = _372 - _374;
  float _450 = _373 - _374;
  float _451 = _445 * _448;
  float _452 = _446 * _449;
  float _453 = _447 * _450;
  float _454 = _451 + _374;
  float _455 = _452 + _374;
  float _456 = _453 + _374;
  float _457 = max(0.0f, _454);
  float _458 = max(0.0f, _455);
  float _459 = max(0.0f, _456);
  float _460 = _427 * _430;
  float _461 = _428 * _430;
  float _462 = _429 * _430;
  float _463 = _457 * 5.55555534362793f;
  float _464 = _458 * 5.55555534362793f;
  float _465 = _459 * 5.55555534362793f;
  float _466 = log2(_463);
  float _467 = log2(_464);
  float _468 = log2(_465);
  float _469 = _460 * _466;
  float _470 = _461 * _467;
  float _471 = _462 * _468;
  float _472 = exp2(_469);
  float _473 = exp2(_470);
  float _474 = exp2(_471);
  float _475 = _472 * 0.18000000715255737f;
  float _476 = _473 * 0.18000000715255737f;
  float _477 = _474 * 0.18000000715255737f;
  float _478 = _413 * _416;
  float _479 = _414 * _416;
  float _480 = _415 * _416;
  float _481 = 1.0f / _478;
  float _482 = 1.0f / _479;
  float _483 = 1.0f / _480;
  float _484 = log2(_475);
  float _485 = log2(_476);
  float _486 = log2(_477);
  float _487 = _484 * _481;
  float _488 = _485 * _482;
  float _489 = _486 * _483;
  float _490 = exp2(_487);
  float _491 = exp2(_488);
  float _492 = exp2(_489);
  float _493 = _399 * _402;
  float _494 = _400 * _402;
  float _495 = _401 * _402;
  float _496 = _493 * _490;
  float _497 = _494 * _491;
  float _498 = _495 * _492;
  float _499 = _385 + _388;
  float _500 = _386 + _388;
  float _501 = _387 + _388;
  float _502 = _499 + _496;
  float _503 = _500 + _497;
  float _504 = _501 + _498;
  float _506 = _374 / cb0_036w;
  float _507 = saturate(_506);
  float _508 = _507 * 2.0f;
  float _509 = 3.0f - _508;
  float _510 = _507 * _507;
  float _511 = _510 * _509;
  float _512 = 1.0f - _511;
  float _518 = cb0_020x + cb0_035x;
  float _519 = cb0_020y + cb0_035y;
  float _520 = cb0_020z + cb0_035z;
  float _521 = cb0_020w + cb0_035w;
  float _527 = cb0_019x * cb0_034x;
  float _528 = cb0_019y * cb0_034y;
  float _529 = cb0_019z * cb0_034z;
  float _530 = cb0_019w * cb0_034w;
  float _536 = cb0_018x * cb0_033x;
  float _537 = cb0_018y * cb0_033y;
  float _538 = cb0_018z * cb0_033z;
  float _539 = cb0_018w * cb0_033w;
  float _545 = cb0_017x * cb0_032x;
  float _546 = cb0_017y * cb0_032y;
  float _547 = cb0_017z * cb0_032z;
  float _548 = cb0_017w * cb0_032w;
  float _554 = cb0_016x * cb0_031x;
  float _555 = cb0_016y * cb0_031y;
  float _556 = cb0_016z * cb0_031z;
  float _557 = cb0_016w * cb0_031w;
  float _558 = _554 * _557;
  float _559 = _555 * _557;
  float _560 = _556 * _557;
  float _561 = _558 * _448;
  float _562 = _559 * _449;
  float _563 = _560 * _450;
  float _564 = _561 + _374;
  float _565 = _562 + _374;
  float _566 = _563 + _374;
  float _567 = max(0.0f, _564);
  float _568 = max(0.0f, _565);
  float _569 = max(0.0f, _566);
  float _570 = _545 * _548;
  float _571 = _546 * _548;
  float _572 = _547 * _548;
  float _573 = _567 * 5.55555534362793f;
  float _574 = _568 * 5.55555534362793f;
  float _575 = _569 * 5.55555534362793f;
  float _576 = log2(_573);
  float _577 = log2(_574);
  float _578 = log2(_575);
  float _579 = _570 * _576;
  float _580 = _571 * _577;
  float _581 = _572 * _578;
  float _582 = exp2(_579);
  float _583 = exp2(_580);
  float _584 = exp2(_581);
  float _585 = _582 * 0.18000000715255737f;
  float _586 = _583 * 0.18000000715255737f;
  float _587 = _584 * 0.18000000715255737f;
  float _588 = _536 * _539;
  float _589 = _537 * _539;
  float _590 = _538 * _539;
  float _591 = 1.0f / _588;
  float _592 = 1.0f / _589;
  float _593 = 1.0f / _590;
  float _594 = log2(_585);
  float _595 = log2(_586);
  float _596 = log2(_587);
  float _597 = _594 * _591;
  float _598 = _595 * _592;
  float _599 = _596 * _593;
  float _600 = exp2(_597);
  float _601 = exp2(_598);
  float _602 = exp2(_599);
  float _603 = _527 * _530;
  float _604 = _528 * _530;
  float _605 = _529 * _530;
  float _606 = _603 * _600;
  float _607 = _604 * _601;
  float _608 = _605 * _602;
  float _609 = _518 + _521;
  float _610 = _519 + _521;
  float _611 = _520 + _521;
  float _612 = _609 + _606;
  float _613 = _610 + _607;
  float _614 = _611 + _608;
  float _617 = cb0_037y - cb0_037x;
  float _618 = _374 - cb0_037x;
  float _619 = _618 / _617;
  float _620 = saturate(_619);
  float _621 = _620 * 2.0f;
  float _622 = 3.0f - _621;
  float _623 = _620 * _620;
  float _624 = _623 * _622;
  float _630 = cb0_020x + cb0_030x;
  float _631 = cb0_020y + cb0_030y;
  float _632 = cb0_020z + cb0_030z;
  float _633 = cb0_020w + cb0_030w;
  float _639 = cb0_019x * cb0_029x;
  float _640 = cb0_019y * cb0_029y;
  float _641 = cb0_019z * cb0_029z;
  float _642 = cb0_019w * cb0_029w;
  float _648 = cb0_018x * cb0_028x;
  float _649 = cb0_018y * cb0_028y;
  float _650 = cb0_018z * cb0_028z;
  float _651 = cb0_018w * cb0_028w;
  float _657 = cb0_017x * cb0_027x;
  float _658 = cb0_017y * cb0_027y;
  float _659 = cb0_017z * cb0_027z;
  float _660 = cb0_017w * cb0_027w;
  float _666 = cb0_016x * cb0_026x;
  float _667 = cb0_016y * cb0_026y;
  float _668 = cb0_016z * cb0_026z;
  float _669 = cb0_016w * cb0_026w;
  float _670 = _666 * _669;
  float _671 = _667 * _669;
  float _672 = _668 * _669;
  float _673 = _670 * _448;
  float _674 = _671 * _449;
  float _675 = _672 * _450;
  float _676 = _673 + _374;
  float _677 = _674 + _374;
  float _678 = _675 + _374;
  float _679 = max(0.0f, _676);
  float _680 = max(0.0f, _677);
  float _681 = max(0.0f, _678);
  float _682 = _657 * _660;
  float _683 = _658 * _660;
  float _684 = _659 * _660;
  float _685 = _679 * 5.55555534362793f;
  float _686 = _680 * 5.55555534362793f;
  float _687 = _681 * 5.55555534362793f;
  float _688 = log2(_685);
  float _689 = log2(_686);
  float _690 = log2(_687);
  float _691 = _682 * _688;
  float _692 = _683 * _689;
  float _693 = _684 * _690;
  float _694 = exp2(_691);
  float _695 = exp2(_692);
  float _696 = exp2(_693);
  float _697 = _694 * 0.18000000715255737f;
  float _698 = _695 * 0.18000000715255737f;
  float _699 = _696 * 0.18000000715255737f;
  float _700 = _648 * _651;
  float _701 = _649 * _651;
  float _702 = _650 * _651;
  float _703 = 1.0f / _700;
  float _704 = 1.0f / _701;
  float _705 = 1.0f / _702;
  float _706 = log2(_697);
  float _707 = log2(_698);
  float _708 = log2(_699);
  float _709 = _706 * _703;
  float _710 = _707 * _704;
  float _711 = _708 * _705;
  float _712 = exp2(_709);
  float _713 = exp2(_710);
  float _714 = exp2(_711);
  float _715 = _639 * _642;
  float _716 = _640 * _642;
  float _717 = _641 * _642;
  float _718 = _715 * _712;
  float _719 = _716 * _713;
  float _720 = _717 * _714;
  float _721 = _630 + _633;
  float _722 = _631 + _633;
  float _723 = _632 + _633;
  float _724 = _721 + _718;
  float _725 = _722 + _719;
  float _726 = _723 + _720;
  float _727 = _511 - _624;
  float _728 = _512 * _502;
  float _729 = _512 * _503;
  float _730 = _512 * _504;
  float _731 = _724 * _727;
  float _732 = _725 * _727;
  float _733 = _726 * _727;
  float _734 = _624 * _612;
  float _735 = _624 * _613;
  float _736 = _624 * _614;
  float _737 = _734 + _728;
  float _738 = _737 + _731;
  float _739 = _735 + _729;
  float _740 = _739 + _732;
  float _741 = _736 + _730;
  float _742 = _741 + _733;

  // CUSTOM: black floor fix. Computes ColorCorrectAll again from the color after ExpandGamut and replaces the vanilla result.
  if (SHADOW_COLOR_OFFSET_FIX_TYPE != 0.f) {
    unrealengine::lutbuilder::Config custom_config = unrealengine::lutbuilder::config::Create();
    custom_config.color_correction.global.saturation = float4(cb0_016x, cb0_016y, cb0_016z, cb0_016w);
    custom_config.color_correction.global.contrast = float4(cb0_017x, cb0_017y, cb0_017z, cb0_017w);
    custom_config.color_correction.global.gamma = float4(cb0_018x, cb0_018y, cb0_018z, cb0_018w);
    custom_config.color_correction.global.gain = float4(cb0_019x, cb0_019y, cb0_019z, cb0_019w);
    custom_config.color_correction.global.offset = float4(cb0_020x, cb0_020y, cb0_020z, cb0_020w);
    custom_config.color_correction.shadows.saturation = float4(cb0_021x, cb0_021y, cb0_021z, cb0_021w);
    custom_config.color_correction.shadows.contrast = float4(cb0_022x, cb0_022y, cb0_022z, cb0_022w);
    custom_config.color_correction.shadows.gamma = float4(cb0_023x, cb0_023y, cb0_023z, cb0_023w);
    custom_config.color_correction.shadows.gain = float4(cb0_024x, cb0_024y, cb0_024z, cb0_024w);
    custom_config.color_correction.shadows.offset = float4(cb0_025x, cb0_025y, cb0_025z, cb0_025w);
    custom_config.color_correction.midtones.saturation = float4(cb0_026x, cb0_026y, cb0_026z, cb0_026w);
    custom_config.color_correction.midtones.contrast = float4(cb0_027x, cb0_027y, cb0_027z, cb0_027w);
    custom_config.color_correction.midtones.gamma = float4(cb0_028x, cb0_028y, cb0_028z, cb0_028w);
    custom_config.color_correction.midtones.gain = float4(cb0_029x, cb0_029y, cb0_029z, cb0_029w);
    custom_config.color_correction.midtones.offset = float4(cb0_030x, cb0_030y, cb0_030z, cb0_030w);
    custom_config.color_correction.highlights.saturation = float4(cb0_031x, cb0_031y, cb0_031z, cb0_031w);
    custom_config.color_correction.highlights.contrast = float4(cb0_032x, cb0_032y, cb0_032z, cb0_032w);
    custom_config.color_correction.highlights.gamma = float4(cb0_033x, cb0_033y, cb0_033z, cb0_033w);
    custom_config.color_correction.highlights.gain = float4(cb0_034x, cb0_034y, cb0_034z, cb0_034w);
    custom_config.color_correction.highlights.offset = float4(cb0_035x, cb0_035y, cb0_035z, cb0_035w);
    custom_config.color_correction.shadows_max = cb0_036w;
    custom_config.color_correction.highlights_min = cb0_037x;
    custom_config.color_correction.highlights_max = cb0_037y;
    float3 fixed_color = unrealengine::lutbuilder::ColorCorrectAllFixed(float3(_371, _372, _373), custom_config.color_correction);
    _738 = fixed_color.x;
    _740 = fixed_color.y;
    _742 = fixed_color.z;
  }

  float _744 = _738 * 0.9386394023895264f;
  float _745 = mad(-4.540197551250458e-09f, _740, _744);
  float _746 = mad(0.061360642313957214f, _742, _745);
  float _747 = _738 * 6.775371730327606e-08f;
  float _748 = mad(0.8307942152023315f, _740, _747);
  float _749 = mad(0.169205904006958f, _742, _748);
  float _750 = _738 * -9.313225746154785e-10f;
  float _751 = mad(-2.3283064365386963e-10f, _740, _750);
  float _752 = _746 - _738;
  float _753 = _749 - _740;
  float _754 = _752 * cb0_037z;
  float _755 = _753 * cb0_037z;
  float _756 = _751 * cb0_037z;
  float _757 = _754 + _738;
  float _758 = _755 + _740;
  float _759 = _756 + _742;
  float _760 = _757 * 0.6954522132873535f;
  float _761 = mad(0.14067868888378143f, _758, _760);
  float _762 = mad(0.16386905312538147f, _759, _761);
  float _763 = _757 * 0.044794581830501556f;
  float _764 = mad(0.8596711158752441f, _758, _763);
  float _765 = mad(0.0955343246459961f, _759, _764);
  float _766 = _757 * -0.005525882821530104f;
  float _767 = mad(0.004025210160762072f, _758, _766);
  float _768 = mad(1.0015007257461548f, _759, _767);
  float _769 = min(_762, _765);
  float _770 = min(_769, _768);
  float _771 = max(_762, _765);
  float _772 = max(_771, _768);
  float _773 = max(_772, 1.000000013351432e-10f);
  float _774 = max(_770, 1.000000013351432e-10f);
  float _775 = _773 - _774;
  float _776 = max(_772, 0.009999999776482582f);
  float _777 = _775 / _776;
  float _778 = _768 - _765;
  float _779 = _778 * _768;
  float _780 = _765 - _762;
  float _781 = _780 * _765;
  float _782 = _779 + _781;
  float _783 = _762 - _768;
  float _784 = _783 * _762;
  float _785 = _782 + _784;
  float _786 = sqrt(_785);
  float _787 = _786 * 1.75f;
  float _788 = _765 + _762;
  float _789 = _788 + _768;
  float _790 = _789 + _787;
  float _791 = _790 * 0.3333333432674408f;
  float _792 = _777 + -0.4000000059604645f;
  float _793 = _792 * 5.0f;
  float _794 = _792 * 2.5f;
  float _795 = abs(_794);
  float _796 = 1.0f - _795;
  float _797 = max(_796, 0.0f);
  bool _798 = (_793 > 0.0f);
  bool _799 = (_793 < 0.0f);
  int _800 = (int)(uint)(_798);
  int _801 = (int)(uint)(_799);
  int _802 = _800 - _801;
  float _803 = float((int)(_802));
  float _804 = _797 * _797;
  float _805 = 1.0f - _804;
  float _806 = _803 * _805;
  float _807 = _806 + 1.0f;
  float _808 = _807 * 0.02500000037252903f;
  bool _809 = !(_791 <= 0.0533333346247673f);
  if (_809) {
    bool _811 = !(_791 >= 0.1599999964237213f);
    if (_811) {
      float _813 = 0.23999999463558197f / _790;
      float _814 = _813 + -0.5f;
      float _815 = _814 * _808;
      _817 = _815;
    } else {
      _817 = 0.0f;
    }
  } else {
    _817 = _808;
  }
  float _818 = _817 + 1.0f;
  float _819 = _818 * _762;
  float _820 = _818 * _765;
  float _821 = _818 * _768;
  bool _822 = (_819 == _820);
  bool _823 = (_820 == _821);
  bool _824 = _822 && _823;
  if (!_824) {
    float _826 = _819 * 2.0f;
    float _827 = _826 - _820;
    float _828 = _827 - _821;
    float _829 = _765 - _768;
    float _830 = _829 * 1.7320507764816284f;
    float _831 = _830 * _818;
    float _832 = _831 / _828;
    float _833 = atan(_832);
    float _834 = _833 + 3.1415927410125732f;
    float _835 = _833 + -3.1415927410125732f;
    bool _836 = (_828 < 0.0f);
    bool _837 = (_828 == 0.0f);
    bool _838 = (_831 >= 0.0f);
    bool _839 = (_831 < 0.0f);
    bool _840 = _838 && _836;
    float _841 = select(_840, _834, _833);
    bool _842 = _839 && _836;
    float _843 = select(_842, _835, _841);
    bool _844 = _839 && _837;
    bool _845 = _838 && _837;
    float _846 = _843 * 57.2957763671875f;
    float _847 = select(_844, -90.0f, _846);
    float _848 = select(_845, 90.0f, _847);
    _850 = _848;
  } else {
    _850 = 0.0f;
  }
  bool _851 = (_850 < 0.0f);
  float _852 = _850 + 360.0f;
  float _853 = select(_851, _852, _850);
  float _854 = max(_853, 0.0f);
  float _855 = min(_854, 360.0f);
  bool _856 = (_855 < -180.0f);
  if (_856) {
    float _858 = _855 + 360.0f;
    _864 = _858;
  } else {
    bool _860 = (_855 > 180.0f);
    if (_860) {
      float _862 = _855 + -360.0f;
      _864 = _862;
    } else {
      _864 = _855;
    }
  }
  float _865 = _864 * 0.014814814552664757f;
  float _866 = abs(_865);
  float _867 = 1.0f - _866;
  float _868 = saturate(_867);
  float _869 = _868 * 2.0f;
  float _870 = 3.0f - _869;
  float _871 = _868 * _868;
  float _872 = _871 * _870;
  float _873 = 0.029999999329447746f - _819;
  float _874 = _777 * 0.18000000715255737f;
  float _875 = _874 * _873;
  float _876 = _872 * _872;
  float _877 = _876 * _875;
  float _878 = _877 + _819;
  float _879 = _878 * 1.4514392614364624f;
  float _880 = mad(-0.2365107536315918f, _820, _879);
  float _881 = mad(-0.21492856740951538f, _821, _880);
  float _882 = _878 * -0.07655377686023712f;
  float _883 = mad(1.17622971534729f, _820, _882);
  float _884 = mad(-0.09967592358589172f, _821, _883);
  float _885 = _878 * 0.008316148072481155f;
  float _886 = mad(-0.006032449658960104f, _820, _885);
  float _887 = mad(0.9977163076400757f, _821, _886);
  float _888 = max(0.0f, _881);
  float _889 = max(0.0f, _884);
  float _890 = max(0.0f, _887);
  float _891 = dot(float3(_888, _889, _890), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _892 = _888 - _891;
  float _893 = _889 - _891;
  float _894 = _890 - _891;
  float _895 = _892 * 0.9599999785423279f;
  float _896 = _893 * 0.9599999785423279f;
  float _897 = _894 * 0.9599999785423279f;
  float _898 = _895 + _891;
  float _899 = _896 + _891;
  float _900 = _897 + _891;
  float _903 = cb0_039x + 1.0f;
  float _906 = _903 - cb0_038z;
  float _908 = cb0_039y + 1.0f;
  float _910 = _908 - cb0_038w;
  bool _911 = (cb0_038z > 0.800000011920929f);
  if (_911) {
    float _914 = 0.8199999928474426f - cb0_038z;
    float _915 = _914 / cb0_038y;
    float _916 = _915 + -0.7447274923324585f;
    _928 = _916;
  } else {
    float _918 = cb0_039x + 0.18000000715255737f;
    float _919 = _918 / _906;
    float _920 = 2.0f - _919;
    float _921 = _919 / _920;
    float _922 = log2(_921);
    float _923 = _922 * 0.3465735912322998f;
    float _924 = _906 / cb0_038y;
    float _925 = _923 * _924;
    float _926 = -0.7447274923324585f - _925;
    _928 = _926;
  }
  float _929 = 1.0f - cb0_038z;
  float _930 = _929 / cb0_038y;
  float _931 = _930 - _928;
  float _932 = cb0_038w / cb0_038y;
  float _933 = _932 - _931;
  float _934 = log2(_898);
  float _935 = log2(_899);
  float _936 = log2(_900);
  float _937 = _934 * 0.3010300099849701f;
  float _938 = _935 * 0.3010300099849701f;
  float _939 = _936 * 0.3010300099849701f;
  float _940 = _937 + _931;
  float _941 = _938 + _931;
  float _942 = _939 + _931;
  float _943 = cb0_038y * _940;
  float _944 = cb0_038y * _941;
  float _945 = cb0_038y * _942;
  float _946 = _906 * 2.0f;
  float _947 = cb0_038y * -2.0f;
  float _948 = _947 / _906;
  float _949 = _937 - _928;
  float _950 = _938 - _928;
  float _951 = _939 - _928;
  float _952 = _949 * 1.4426950216293335f;
  float _953 = _952 * _948;
  float _954 = _950 * 1.4426950216293335f;
  float _955 = _954 * _948;
  float _956 = _951 * 1.4426950216293335f;
  float _957 = _956 * _948;
  float _958 = exp2(_953);
  float _959 = exp2(_955);
  float _960 = exp2(_957);
  float _961 = _958 + 1.0f;
  float _962 = _959 + 1.0f;
  float _963 = _960 + 1.0f;
  float _964 = _946 / _961;
  float _965 = _946 / _962;
  float _966 = _946 / _963;
  float _967 = _964 - cb0_039x;
  float _968 = _965 - cb0_039x;
  float _969 = _966 - cb0_039x;
  float _970 = _910 * 2.0f;
  float _971 = cb0_038y * 2.0f;
  float _972 = _971 / _910;
  float _973 = _937 - _933;
  float _974 = _938 - _933;
  float _975 = _939 - _933;
  float _976 = _973 * 1.4426950216293335f;
  float _977 = _976 * _972;
  float _978 = _974 * 1.4426950216293335f;
  float _979 = _978 * _972;
  float _980 = _975 * 1.4426950216293335f;
  float _981 = _980 * _972;
  float _982 = exp2(_977);
  float _983 = exp2(_979);
  float _984 = exp2(_981);
  float _985 = _982 + 1.0f;
  float _986 = _983 + 1.0f;
  float _987 = _984 + 1.0f;
  float _988 = _970 / _985;
  float _989 = _970 / _986;
  float _990 = _970 / _987;
  float _991 = _908 - _988;
  float _992 = _908 - _989;
  float _993 = _908 - _990;
  bool _994 = (_937 < _928);
  bool _995 = (_938 < _928);
  bool _996 = (_939 < _928);
  float _997 = select(_994, _967, _943);
  float _998 = select(_995, _968, _944);
  float _999 = select(_996, _969, _945);
  bool _1000 = (_937 > _933);
  bool _1001 = (_938 > _933);
  bool _1002 = (_939 > _933);
  float _1003 = select(_1000, _991, _943);
  float _1004 = select(_1001, _992, _944);
  float _1005 = select(_1002, _993, _945);
  float _1006 = _933 - _928;
  float _1007 = _949 / _1006;
  float _1008 = _950 / _1006;
  float _1009 = _951 / _1006;
  float _1010 = saturate(_1007);
  float _1011 = saturate(_1008);
  float _1012 = saturate(_1009);
  bool _1013 = (_933 < _928);
  float _1014 = 1.0f - _1010;
  float _1015 = 1.0f - _1011;
  float _1016 = 1.0f - _1012;
  float _1017 = select(_1013, _1014, _1010);
  float _1018 = select(_1013, _1015, _1011);
  float _1019 = select(_1013, _1016, _1012);
  float _1020 = _1017 * 2.0f;
  float _1021 = _1018 * 2.0f;
  float _1022 = _1019 * 2.0f;
  float _1023 = 3.0f - _1020;
  float _1024 = 3.0f - _1021;
  float _1025 = 3.0f - _1022;
  float _1026 = _1003 - _997;
  float _1027 = _1004 - _998;
  float _1028 = _1005 - _999;
  float _1029 = _1017 * _1017;
  float _1030 = _1029 * _1026;
  float _1031 = _1030 * _1023;
  float _1032 = _1018 * _1018;
  float _1033 = _1032 * _1027;
  float _1034 = _1033 * _1024;
  float _1035 = _1019 * _1019;
  float _1036 = _1035 * _1028;
  float _1037 = _1036 * _1025;
  float _1038 = _1031 + _997;
  float _1039 = _1034 + _998;
  float _1040 = _1037 + _999;
  float _1041 = dot(float3(_1038, _1039, _1040), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _1042 = _1038 - _1041;
  float _1043 = _1039 - _1041;
  float _1044 = _1040 - _1041;
  float _1045 = _1042 * 0.9300000071525574f;
  float _1046 = _1043 * 0.9300000071525574f;
  float _1047 = _1044 * 0.9300000071525574f;
  float _1048 = _1045 + _1041;
  float _1049 = _1046 + _1041;
  float _1050 = _1047 + _1041;
  float _1051 = max(0.0f, _1048);
  float _1052 = max(0.0f, _1049);
  float _1053 = max(0.0f, _1050);
  float _1055 = _1051 - _757;
  float _1056 = _1052 - _758;
  float _1057 = _1053 - _759;
  float _1058 = cb0_038x * _1055;
  float _1059 = cb0_038x * _1056;
  float _1060 = cb0_038x * _1057;
  float _1061 = _1058 + _757;
  float _1062 = _1059 + _758;
  float _1063 = _1060 + _759;
  float _1064 = _1061 * 1.065374732017517f;
  float _1065 = mad(1.451815478503704e-06f, _1062, _1064);
  float _1066 = mad(-0.06537103652954102f, _1063, _1065);
  float _1067 = _1061 * -2.57161445915699e-07f;
  float _1068 = mad(1.2036634683609009f, _1062, _1067);
  float _1069 = mad(-0.20366770029067993f, _1063, _1068);
  float _1070 = _1061 * 1.862645149230957e-08f;
  float _1071 = mad(2.0954757928848267e-08f, _1062, _1070);
  float _1072 = mad(0.9999996423721313f, _1063, _1071);
  float _1073 = _1066 - _1061;
  float _1074 = _1069 - _1062;
  float _1075 = _1072 - _1063;
  float _1076 = _1073 * cb0_037z;
  float _1077 = _1074 * cb0_037z;
  float _1078 = _1075 * cb0_037z;
  float _1079 = _1076 + _1061;
  float _1080 = _1077 + _1062;
  float _1081 = _1078 + _1063;
  float _1094 = (WorkingColorSpace_192[0].x) * _1079;
  float _1095 = mad((WorkingColorSpace_192[0].y), _1080, _1094);
  float _1096 = mad((WorkingColorSpace_192[0].z), _1081, _1095);
  float _1097 = (WorkingColorSpace_192[1].x) * _1079;
  float _1098 = mad((WorkingColorSpace_192[1].y), _1080, _1097);
  float _1099 = mad((WorkingColorSpace_192[1].z), _1081, _1098);
  float _1100 = (WorkingColorSpace_192[2].x) * _1079;
  float _1101 = mad((WorkingColorSpace_192[2].y), _1080, _1100);
  float _1102 = mad((WorkingColorSpace_192[2].z), _1081, _1101);
  float _1103 = max(0.0f, _1096);
  float _1104 = max(0.0f, _1099);
  float _1105 = max(0.0f, _1102);
  float _1108 = cb0_040x * _1103;
  float _1109 = cb0_040x * _1104;
  float _1110 = cb0_040x * _1105;
  float _1113 = cb0_040y + _1108;
  float _1114 = _1113 * _1103;
  float _1115 = _1114 + cb0_040z;
  float _1116 = cb0_040y + _1109;
  float _1117 = _1116 * _1104;
  float _1118 = _1117 + cb0_040z;
  float _1119 = cb0_040y + _1110;
  float _1120 = _1119 * _1105;
  float _1121 = _1120 + cb0_040z;
  float _1131 = cb0_015x * _1115;
  float _1132 = cb0_015y * _1118;
  float _1133 = cb0_015z * _1121;
  float _1134 = cb0_014x - _1131;
  float _1135 = cb0_014y - _1132;
  float _1136 = cb0_014z - _1133;
  float _1137 = _1134 * cb0_014w;
  float _1138 = _1135 * cb0_014w;
  float _1139 = _1136 * cb0_014w;
  float _1140 = _1137 + _1131;
  float _1141 = _1138 + _1132;
  float _1142 = _1139 + _1133;
  float _1145 = max(0.0f, _1140);
  float _1146 = max(0.0f, _1141);
  float _1147 = max(0.0f, _1142);
  float _1148 = log2(_1145);
  float _1149 = log2(_1146);
  float _1150 = log2(_1147);
  float _1151 = _1148 * cb0_041y;
  float _1152 = _1149 * cb0_041y;
  float _1153 = _1150 * cb0_041y;
  float _1154 = exp2(_1151);
  float _1155 = exp2(_1152);
  float _1156 = exp2(_1153);
  bool _1163 = !(cb0_013z == 0.0f);
  if (_1163) {
    float _1165 = _1154 - cb0_013z;
    float _1166 = _1155 - cb0_013z;
    float _1167 = _1156 - cb0_013z;
    float _1168 = max(0.0f, _1165);
    float _1169 = max(0.0f, _1166);
    float _1170 = max(0.0f, _1167);
    _1172 = _1168;
    _1173 = _1169;
    _1174 = _1170;
  } else {
    _1172 = _1154;
    _1173 = _1155;
    _1174 = _1156;
  }
  bool _1175 = !(cb0_013y == 1.0f);
  if (_1175) {
    float _1177 = _1172 + -0.18000000715255737f;
    float _1178 = _1173 + -0.18000000715255737f;
    float _1179 = _1174 + -0.18000000715255737f;
    float _1180 = _1177 * cb0_013y;
    float _1181 = _1178 * cb0_013y;
    float _1182 = _1179 * cb0_013y;
    float _1183 = _1180 + 0.18000000715255737f;
    float _1184 = _1181 + 0.18000000715255737f;
    float _1185 = _1182 + 0.18000000715255737f;
    float _1186 = max(0.0f, _1183);
    float _1187 = max(0.0f, _1184);
    float _1188 = max(0.0f, _1185);
    _1190 = _1186;
    _1191 = _1187;
    _1192 = _1188;
  } else {
    _1190 = _1172;
    _1191 = _1173;
    _1192 = _1174;
  }
  float _1193 = dot(float3(_1190, _1191, _1192), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
  float _1194 = _1190 - _1193;
  float _1195 = _1191 - _1193;
  float _1196 = _1192 - _1193;
  float _1197 = _1194 * cb0_013x;
  float _1198 = _1195 * cb0_013x;
  float _1199 = _1196 * cb0_013x;
  float _1200 = _1197 + _1193;
  float _1201 = _1198 + _1193;
  float _1202 = _1199 + _1193;
  bool _1203 = !(cb0_012w == 0.0f);
  if (_1203) {
    float _1205 = max(_1201, _1202);
    float _1206 = max(_1200, _1205);
    float _1207 = min(_1201, _1202);
    float _1208 = min(_1200, _1207);
    float _1209 = _1206 - _1208;
    float _1210 = saturate(_1209);
    bool _1211 = (cb0_012w > 0.0f);
    bool _1212 = (cb0_012w < 0.0f);
    int _1213 = (int)(uint)(_1211);
    int _1214 = (int)(uint)(_1212);
    int _1215 = _1213 - _1214;
    float _1216 = float((int)(_1215));
    float _1217 = _1210 * _1216;
    float _1218 = 1.0f - _1217;
    float _1219 = _1218 * cb0_012w;
    float _1220 = _1219 + 1.0f;
    float _1221 = _1220 * _1197;
    float _1222 = _1220 * _1198;
    float _1223 = _1220 * _1199;
    float _1224 = _1221 + _1193;
    float _1225 = _1222 + _1193;
    float _1226 = _1223 + _1193;
    _1228 = _1224;
    _1229 = _1225;
    _1230 = _1226;
  } else {
    _1228 = _1200;
    _1229 = _1201;
    _1230 = _1202;
  }
  bool _1233 = (WorkingColorSpace_320 == 0);
  if (_1233) {
    float _1235 = (WorkingColorSpace_128[0].x) * _1228;
    float _1236 = mad((WorkingColorSpace_128[0].y), _1229, _1235);
    float _1237 = mad((WorkingColorSpace_128[0].z), _1230, _1236);
    float _1238 = (WorkingColorSpace_128[1].x) * _1228;
    float _1239 = mad((WorkingColorSpace_128[1].y), _1229, _1238);
    float _1240 = mad((WorkingColorSpace_128[1].z), _1230, _1239);
    float _1241 = (WorkingColorSpace_128[2].x) * _1228;
    float _1242 = mad((WorkingColorSpace_128[2].y), _1229, _1241);
    float _1243 = mad((WorkingColorSpace_128[2].z), _1230, _1242);
    float _1244 = _1237 * _39;
    float _1245 = mad(_40, _1240, _1244);
    float _1246 = mad(_41, _1243, _1245);
    float _1247 = _1237 * _42;
    float _1248 = mad(_43, _1240, _1247);
    float _1249 = mad(_44, _1243, _1248);
    float _1250 = _1237 * _45;
    float _1251 = mad(_46, _1240, _1250);
    float _1252 = mad(_47, _1243, _1251);
    _1254 = _1246;
    _1255 = _1249;
    _1256 = _1252;
  } else {
    _1254 = _1228;
    _1255 = _1229;
    _1256 = _1230;
  }
  bool _1257 = (_1254 < 0.0031306699384003878f);
  if (_1257) {
    float _1259 = _1254 * 12.920000076293945f;
    _1267 = _1259;
  } else {
    float _1261 = log2(_1254);
    float _1262 = _1261 * 0.4166666567325592f;
    float _1263 = exp2(_1262);
    float _1264 = _1263 * 1.0549999475479126f;
    float _1265 = _1264 + -0.054999999701976776f;
    _1267 = _1265;
  }
  bool _1268 = (_1255 < 0.0031306699384003878f);
  if (_1268) {
    float _1270 = _1255 * 12.920000076293945f;
    _1278 = _1270;
  } else {
    float _1272 = log2(_1255);
    float _1273 = _1272 * 0.4166666567325592f;
    float _1274 = exp2(_1273);
    float _1275 = _1274 * 1.0549999475479126f;
    float _1276 = _1275 + -0.054999999701976776f;
    _1278 = _1276;
  }
  bool _1279 = (_1256 < 0.0031306699384003878f);
  if (_1279) {
    float _1281 = _1256 * 12.920000076293945f;
    _1289 = _1281;
  } else {
    float _1283 = log2(_1256);
    float _1284 = _1283 * 0.4166666567325592f;
    float _1285 = exp2(_1284);
    float _1286 = _1285 * 1.0549999475479126f;
    float _1287 = _1286 + -0.054999999701976776f;
    _1289 = _1287;
  }
  float _1290 = _1267 * 0.9523810148239136f;
  float _1291 = _1278 * 0.9523810148239136f;
  float _1292 = _1289 * 0.9523810148239136f;
  SV_Target.x = _1290;
  SV_Target.y = _1291;
  SV_Target.z = _1292;
  SV_Target.w = 0.0f;
  return SV_Target;
}

// Cronos: The New Dawn (buildid 27089355), PostProcessCombineLUTs without grading LUTs: generic OutputDevice, used in HDR, white balance.
#include "./lutbuilder.hlsli"

RWTexture3D<float4> u0 : register(u0);

cbuffer cb0 : register(b0) {
  float cb0_008x : packoffset(c008.x);  // ACESMinMaxData.x
  float cb0_008y : packoffset(c008.y);  // ACESMinMaxData.y
  float cb0_008z : packoffset(c008.z);  // ACESMinMaxData.z
  float cb0_008w : packoffset(c008.w);  // ACESMinMaxData.w
  float cb0_009x : packoffset(c009.x);  // ACESMidData.x
  float cb0_010x : packoffset(c010.x);  // ACESCoefsLow_0.x
  float cb0_010y : packoffset(c010.y);  // ACESCoefsLow_0.y
  float cb0_010z : packoffset(c010.z);  // ACESCoefsLow_0.z
  float cb0_010w : packoffset(c010.w);  // ACESCoefsLow_0.w
  float cb0_011x : packoffset(c011.x);  // ACESCoefsHigh_0.x
  float cb0_011y : packoffset(c011.y);  // ACESCoefsHigh_0.y
  float cb0_011z : packoffset(c011.z);  // ACESCoefsHigh_0.z
  float cb0_011w : packoffset(c011.w);  // ACESCoefsHigh_0.w
  float cb0_012x : packoffset(c012.x);  // ACESCoefsLow_4
  float cb0_012y : packoffset(c012.y);  // ACESCoefsHigh_4
  float cb0_012z : packoffset(c012.z);  // ACESSceneColorMultiplier
  float cb0_012w : packoffset(c012.w);  // PostVibrance
  float cb0_013x : packoffset(c013.x);  // PostSaturation
  float cb0_013y : packoffset(c013.y);  // PostContrast
  float cb0_013z : packoffset(c013.z);  // PostBlackLevel
  float cb0_013w : packoffset(c013.w);  // ACESGamutCompression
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
  float cb0_041z : packoffset(c041.z);  // InverseGamma.z
  int cb0_041w : packoffset(c041.w);  // OutputDevice
  int cb0_042x : packoffset(c042.x);  // OutputGamut
  float cb0_043x : packoffset(c043.x);  // OutputExtentInverse.x
  float cb0_043y : packoffset(c043.y);  // OutputExtentInverse.y
};

cbuffer cb1 : register(b1) {
  float4 WorkingColorSpace_000[4] : packoffset(c000.x);
  float4 WorkingColorSpace_064[4] : packoffset(c004.x);
  float4 WorkingColorSpace_128[4] : packoffset(c008.x);
  float4 WorkingColorSpace_192[4] : packoffset(c012.x);
  float4 WorkingColorSpace_256[4] : packoffset(c016.x);
  int WorkingColorSpace_320 : packoffset(c020.x);  // WorkingColorSpace.bIsSRGB
};

[numthreads(8, 8, 8)]
void main(
  uint3 SV_DispatchThreadID : SV_DispatchThreadID,
  uint3 SV_GroupID : SV_GroupID,
  uint3 SV_GroupThreadID : SV_GroupThreadID,
  uint SV_GroupIndex : SV_GroupIndex
) {
  float _9[6];
  float _10[6];
  float _11[6];
  float _12[6];
  float _13[6];
  float _14[6];
  float _15[6];
  float _16[6];
  float _17[6];
  float _18[6];
  float _19[6];
  float _20[6];
  float _21 = float((uint)SV_DispatchThreadID.x);
  float _22 = float((uint)SV_DispatchThreadID.y);
  float _23 = _21 + 0.5f;
  float _24 = _22 + 0.5f;
  float _28 = cb0_043x * _23;
  float _29 = cb0_043y * _24;
  float _32 = 0.5f / cb0_036x;
  float _33 = _28 - _32;
  float _34 = _29 - _32;
  float _35 = cb0_036x * _33;
  float _36 = cb0_036x * _34;
  float _37 = cb0_036x + -1.0f;
  float _38 = _35 / _37;
  float _39 = _36 / _37;
  float _40 = float((uint)SV_DispatchThreadID.z);
  float _41 = _40 / _37;
  bool _44 = (cb0_042x == 1);
  float _61;
  float _62;
  float _63;
  float _64;
  float _65;
  float _66;
  float _67;
  float _68;
  float _69;
  float _127;
  float _128;
  float _129;
  float _177;
  float _905;
  float _938;
  float _952;
  float _1016;
  float _1260;
  float _1261;
  float _1262;
  float _1278;
  float _1279;
  float _1280;
  float _1316;
  float _1317;
  float _1318;
  float _1358;
  float _1359;
  float _1360;
  float _1371;
  float _1382;
  float _1505;
  float _1506;
  float _1507;
  float _1523;
  float _1524;
  float _1525;
  float _1561;
  float _1562;
  float _1563;
  float _1628;
  float _1643;
  float _1658;
  float _1666;
  float _1667;
  float _1668;
  float _1735;
  float _1768;
  float _1782;
  float _1821;
  float _1943;
  float _2029;
  float _2103;
  float _2182;
  float _2183;
  float _2184;
  float _2257;
  float _2258;
  float _2259;
  float _2274;
  float _2275;
  float _2276;
  float _2311;
  float _2312;
  float _2313;
  float _2378;
  float _2393;
  float _2408;
  float _2416;
  float _2417;
  float _2418;
  float _2485;
  float _2518;
  float _2532;
  float _2571;
  float _2693;
  float _2779;
  float _2865;
  float _2944;
  float _2945;
  float _2946;
  float _3123;
  float _3124;
  float _3125;
  if (!_44) {
    bool _46 = (cb0_042x == 2);
    if (!_46) {
      bool _48 = (cb0_042x == 3);
      if (!_48) {
        bool _50 = (cb0_042x == 4);
        float _51 = select(_50, 1.0f, 1.705051064491272f);
        float _52 = select(_50, 0.0f, -0.6217921376228333f);
        float _53 = select(_50, 0.0f, -0.0832589864730835f);
        float _54 = select(_50, 0.0f, -0.13025647401809692f);
        float _55 = select(_50, 1.0f, 1.140804648399353f);
        float _56 = select(_50, 0.0f, -0.010548308491706848f);
        float _57 = select(_50, 0.0f, -0.024003351107239723f);
        float _58 = select(_50, 0.0f, -0.1289689838886261f);
        float _59 = select(_50, 1.0f, 1.1529725790023804f);
        _61 = _51;
        _62 = _52;
        _63 = _53;
        _64 = _54;
        _65 = _55;
        _66 = _56;
        _67 = _57;
        _68 = _58;
        _69 = _59;
      } else {
        _61 = 0.6954522132873535f;
        _62 = 0.14067870378494263f;
        _63 = 0.16386906802654266f;
        _64 = 0.044794563204050064f;
        _65 = 0.8596711158752441f;
        _66 = 0.0955343171954155f;
        _67 = -0.005525882821530104f;
        _68 = 0.004025210160762072f;
        _69 = 1.0015007257461548f;
      }
    } else {
      _61 = 1.0258246660232544f;
      _62 = -0.020053181797266006f;
      _63 = -0.005771636962890625f;
      _64 = -0.002234415616840124f;
      _65 = 1.0045864582061768f;
      _66 = -0.002352118492126465f;
      _67 = -0.005013350863009691f;
      _68 = -0.025290070101618767f;
      _69 = 1.0303035974502563f;
    }
  } else {
    _61 = 1.3792141675949097f;
    _62 = -0.30886411666870117f;
    _63 = -0.0703500509262085f;
    _64 = -0.06933490186929703f;
    _65 = 1.08229660987854f;
    _66 = -0.012961871922016144f;
    _67 = -0.0021590073592960835f;
    _68 = -0.0454593189060688f;
    _69 = 1.0476183891296387f;
  }
  bool _72 = ((uint)cb0_041w > (uint)2);
  [branch]
  if (_72) {
    float _74 = log2(_38);
    float _75 = log2(_39);
    float _76 = log2(_41);
    float _77 = _74 * 0.012683313339948654f;
    float _78 = _75 * 0.012683313339948654f;
    float _79 = _76 * 0.012683313339948654f;
    float _80 = exp2(_77);
    float _81 = exp2(_78);
    float _82 = exp2(_79);
    float _83 = _80 + -0.8359375f;
    float _84 = _81 + -0.8359375f;
    float _85 = _82 + -0.8359375f;
    float _86 = max(0.0f, _83);
    float _87 = max(0.0f, _84);
    float _88 = max(0.0f, _85);
    float _89 = _80 * 18.6875f;
    float _90 = _81 * 18.6875f;
    float _91 = _82 * 18.6875f;
    float _92 = 18.8515625f - _89;
    float _93 = 18.8515625f - _90;
    float _94 = 18.8515625f - _91;
    float _95 = _86 / _92;
    float _96 = _87 / _93;
    float _97 = _88 / _94;
    float _98 = log2(_95);
    float _99 = log2(_96);
    float _100 = log2(_97);
    float _101 = _98 * 6.277394771575928f;
    float _102 = _99 * 6.277394771575928f;
    float _103 = _100 * 6.277394771575928f;
    float _104 = exp2(_101);
    float _105 = exp2(_102);
    float _106 = exp2(_103);
    float _107 = _104 * 100.0f;
    float _108 = _105 * 100.0f;
    float _109 = _106 * 100.0f;
    _127 = _107;
    _128 = _108;
    _129 = _109;
  } else {
    float _111 = _38 + -0.4340175986289978f;
    float _112 = _39 + -0.4340175986289978f;
    float _113 = _41 + -0.4340175986289978f;
    float _114 = _111 * 14.0f;
    float _115 = _112 * 14.0f;
    float _116 = _113 * 14.0f;
    float _117 = exp2(_114);
    float _118 = exp2(_115);
    float _119 = exp2(_116);
    float _120 = _117 * 0.18000000715255737f;
    float _121 = _118 * 0.18000000715255737f;
    float _122 = _119 * 0.18000000715255737f;
    float _123 = _120 + -0.002667719265446067f;
    float _124 = _121 + -0.002667719265446067f;
    float _125 = _122 + -0.002667719265446067f;
    _127 = _123;
    _128 = _124;
    _129 = _125;
  }
  bool _156 = (cb0_039w != 0);
  float _159 = cb0_036y * 1.0005563497543335f;
  float _160 = 0.9994439482688904f / cb0_036y;
  bool _161 = !(_159 <= 7000.0f);
  if (!_161) {
    float _163 = _160 * 4607000064.0f;
    float _164 = 2967800.0f - _163;
    float _165 = _164 * _160;
    float _166 = _165 + 99.11000061035156f;
    float _167 = _166 * _160;
    float _168 = _167 + 0.24406300485134125f;
    _177 = _168;
  } else {
    float _170 = _160 * 2006400000.0f;
    float _171 = 1901800.0f - _170;
    float _172 = _171 * _160;
    float _173 = _172 + 247.47999572753906f;
    float _174 = _173 * _160;
    float _175 = _174 + 0.23703999817371368f;
    _177 = _175;
  }
  float _178 = _177 * _177;
  float _179 = _178 * 3.0f;
  float _180 = _177 * 2.869999885559082f;
  float _181 = _180 + -0.2750000059604645f;
  float _182 = _181 - _179;
  float _183 = cb0_036y * 1.2864121856637212e-07f;
  float _184 = _183 + 0.00015411825734190643f;
  float _185 = _184 * cb0_036y;
  float _186 = _185 + 0.8601177334785461f;
  float _187 = cb0_036y * 7.081451371959702e-07f;
  float _188 = _187 + 0.0008424202096648514f;
  float _189 = _188 * cb0_036y;
  float _190 = _189 + 1.0f;
  float _191 = _186 / _190;
  float _192 = cb0_036y * 4.204816761443908e-08f;
  float _193 = _192 + 4.228062607580796e-05f;
  float _194 = _193 * cb0_036y;
  float _195 = _194 + 0.31739872694015503f;
  float _196 = cb0_036y * 2.8974181986995973e-05f;
  float _197 = 1.0f - _196;
  float _198 = cb0_036y * cb0_036y;
  float _199 = _198 * 1.6145605741257896e-07f;
  float _200 = _197 + _199;
  float _201 = _195 / _200;
  float _202 = _191 * 3.0f;
  float _203 = _191 * 2.0f;
  float _204 = _201 * 8.0f;
  float _205 = _203 + 4.0f;
  float _206 = _205 - _204;
  float _207 = _202 / _206;
  float _208 = _201 * 2.0f;
  float _209 = _208 / _206;
  bool _210 = (cb0_036y < 4000.0f);
  float _211 = select(_210, _207, _177);
  float _212 = select(_210, _209, _182);
  float _213 = cb0_036y * 1916156.25f;
  float _214 = -1137581184.0f - _213;
  float _215 = _198 * 1.5317699909210205f;
  float _216 = _214 - _215;
  float _217 = cb0_036y + 1189.6199951171875f;
  float _218 = _217 * cb0_036y;
  float _219 = _218 + 1412139.875f;
  float _220 = _219 * _219;
  float _221 = _216 / _220;
  float _222 = cb0_036y * 705674.0f;
  float _223 = 1974715392.0f - _222;
  float _224 = _198 * 308.60699462890625f;
  float _225 = _223 - _224;
  float _226 = cb0_036y * 179.45599365234375f;
  float _227 = 6193636.0f - _226;
  float _228 = _227 + _198;
  float _229 = _228 * _228;
  float _230 = _225 / _229;
  float _231 = dot(float2(_221, _230), float2(_221, _230));
  float _232 = rsqrt(_231);
  float _233 = cb0_036z * 0.05000000074505806f;
  float _234 = _233 * _230;
  float _235 = _234 * _232;
  float _236 = _235 + _191;
  float _237 = _233 * _221;
  float _238 = _237 * _232;
  float _239 = _201 - _238;
  float _240 = _236 * 3.0f;
  float _241 = _236 * 2.0f;
  float _242 = _239 * 8.0f;
  float _243 = 4.0f - _242;
  float _244 = _243 + _241;
  float _245 = _240 / _244;
  float _246 = _239 * 2.0f;
  float _247 = _246 / _244;
  float _248 = _245 - _207;
  float _249 = _247 - _209;
  float _250 = _248 + _211;
  float _251 = _249 + _212;
  float _252 = select(_156, _250, 0.3127000033855438f);
  float _253 = select(_156, _251, 0.32899999618530273f);
  float _254 = select(_156, 0.3127000033855438f, _250);
  float _255 = select(_156, 0.32899999618530273f, _251);
  float _256 = max(_253, 1.000000013351432e-10f);
  float _257 = _252 / _256;
  float _258 = 1.0f - _252;
  float _259 = _258 - _253;
  float _260 = _259 / _256;
  float _261 = max(_255, 1.000000013351432e-10f);
  float _262 = _254 / _261;
  float _263 = 1.0f - _254;
  float _264 = _263 - _255;
  float _265 = _264 / _261;
  float _266 = _257 * 0.8950999975204468f;
  float _267 = _266 + 0.266400009393692f;
  float _268 = mad(-0.16140000522136688f, _260, _267);
  float _269 = _257 * 0.7501999735832214f;
  float _270 = 1.7135000228881836f - _269;
  float _271 = mad(0.03669999912381172f, _260, _270);
  float _272 = _257 * 0.03889999911189079f;
  float _273 = _272 + -0.06849999725818634f;
  float _274 = mad(1.0296000242233276f, _260, _273);
  float _275 = _262 * 0.8950999975204468f;
  float _276 = _275 + 0.266400009393692f;
  float _277 = mad(-0.16140000522136688f, _265, _276);
  float _278 = _262 * 0.7501999735832214f;
  float _279 = 1.7135000228881836f - _278;
  float _280 = mad(0.03669999912381172f, _265, _279);
  float _281 = _262 * 0.03889999911189079f;
  float _282 = _281 + -0.06849999725818634f;
  float _283 = mad(1.0296000242233276f, _265, _282);
  float _284 = _277 / _268;
  float _285 = _280 / _271;
  float _286 = _283 / _274;
  float _287 = mad(_285, -0.7501999735832214f, 0.0f);
  float _288 = mad(_285, 1.7135000228881836f, 0.0f);
  float _289 = mad(_285, 0.03669999912381172f, -0.0f);
  float _290 = mad(_286, 0.03889999911189079f, 0.0f);
  float _291 = mad(_286, -0.06849999725818634f, 0.0f);
  float _292 = mad(_286, 1.0296000242233276f, 0.0f);
  float _293 = _284 * 0.883457362651825f;
  float _294 = mad(-0.1470542997121811f, _287, _293);
  float _295 = mad(0.1599626988172531f, _290, _294);
  float _296 = _284 * 0.26293492317199707f;
  float _297 = mad(-0.1470542997121811f, _288, _296);
  float _298 = mad(0.1599626988172531f, _291, _297);
  float _299 = _284 * -0.15930065512657166f;
  float _300 = mad(-0.1470542997121811f, _289, _299);
  float _301 = mad(0.1599626988172531f, _292, _300);
  float _302 = _284 * 0.38695648312568665f;
  float _303 = mad(0.5183603167533875f, _287, _302);
  float _304 = mad(0.04929120093584061f, _290, _303);
  float _305 = _284 * 0.11516613513231277f;
  float _306 = mad(0.5183603167533875f, _288, _305);
  float _307 = mad(0.04929120093584061f, _291, _306);
  float _308 = _284 * -0.0697740763425827f;
  float _309 = mad(0.5183603167533875f, _289, _308);
  float _310 = mad(0.04929120093584061f, _292, _309);
  float _311 = _284 * -0.007634039502590895f;
  float _312 = mad(0.04004279896616936f, _287, _311);
  float _313 = mad(0.9684867262840271f, _290, _312);
  float _314 = _284 * -0.0022720457054674625f;
  float _315 = mad(0.04004279896616936f, _288, _314);
  float _316 = mad(0.9684867262840271f, _291, _315);
  float _317 = _284 * 0.0013765322510153055f;
  float _318 = mad(0.04004279896616936f, _289, _317);
  float _319 = mad(0.9684867262840271f, _292, _318);
  float _320 = _295 * (WorkingColorSpace_000[0].x);
  float _321 = mad(_298, (WorkingColorSpace_000[1].x), _320);
  float _322 = mad(_301, (WorkingColorSpace_000[2].x), _321);
  float _323 = _295 * (WorkingColorSpace_000[0].y);
  float _324 = mad(_298, (WorkingColorSpace_000[1].y), _323);
  float _325 = mad(_301, (WorkingColorSpace_000[2].y), _324);
  float _326 = _295 * (WorkingColorSpace_000[0].z);
  float _327 = mad(_298, (WorkingColorSpace_000[1].z), _326);
  float _328 = mad(_301, (WorkingColorSpace_000[2].z), _327);
  float _329 = _304 * (WorkingColorSpace_000[0].x);
  float _330 = mad(_307, (WorkingColorSpace_000[1].x), _329);
  float _331 = mad(_310, (WorkingColorSpace_000[2].x), _330);
  float _332 = _304 * (WorkingColorSpace_000[0].y);
  float _333 = mad(_307, (WorkingColorSpace_000[1].y), _332);
  float _334 = mad(_310, (WorkingColorSpace_000[2].y), _333);
  float _335 = _304 * (WorkingColorSpace_000[0].z);
  float _336 = mad(_307, (WorkingColorSpace_000[1].z), _335);
  float _337 = mad(_310, (WorkingColorSpace_000[2].z), _336);
  float _338 = _313 * (WorkingColorSpace_000[0].x);
  float _339 = mad(_316, (WorkingColorSpace_000[1].x), _338);
  float _340 = mad(_319, (WorkingColorSpace_000[2].x), _339);
  float _341 = _313 * (WorkingColorSpace_000[0].y);
  float _342 = mad(_316, (WorkingColorSpace_000[1].y), _341);
  float _343 = mad(_319, (WorkingColorSpace_000[2].y), _342);
  float _344 = _313 * (WorkingColorSpace_000[0].z);
  float _345 = mad(_316, (WorkingColorSpace_000[1].z), _344);
  float _346 = mad(_319, (WorkingColorSpace_000[2].z), _345);
  float _347 = _322 * (WorkingColorSpace_064[0].x);
  float _348 = mad((WorkingColorSpace_064[0].y), _331, _347);
  float _349 = mad((WorkingColorSpace_064[0].z), _340, _348);
  float _350 = _325 * (WorkingColorSpace_064[0].x);
  float _351 = mad((WorkingColorSpace_064[0].y), _334, _350);
  float _352 = mad((WorkingColorSpace_064[0].z), _343, _351);
  float _353 = _328 * (WorkingColorSpace_064[0].x);
  float _354 = mad((WorkingColorSpace_064[0].y), _337, _353);
  float _355 = mad((WorkingColorSpace_064[0].z), _346, _354);
  float _356 = _322 * (WorkingColorSpace_064[1].x);
  float _357 = mad((WorkingColorSpace_064[1].y), _331, _356);
  float _358 = mad((WorkingColorSpace_064[1].z), _340, _357);
  float _359 = _325 * (WorkingColorSpace_064[1].x);
  float _360 = mad((WorkingColorSpace_064[1].y), _334, _359);
  float _361 = mad((WorkingColorSpace_064[1].z), _343, _360);
  float _362 = _328 * (WorkingColorSpace_064[1].x);
  float _363 = mad((WorkingColorSpace_064[1].y), _337, _362);
  float _364 = mad((WorkingColorSpace_064[1].z), _346, _363);
  float _365 = _322 * (WorkingColorSpace_064[2].x);
  float _366 = mad((WorkingColorSpace_064[2].y), _331, _365);
  float _367 = mad((WorkingColorSpace_064[2].z), _340, _366);
  float _368 = _325 * (WorkingColorSpace_064[2].x);
  float _369 = mad((WorkingColorSpace_064[2].y), _334, _368);
  float _370 = mad((WorkingColorSpace_064[2].z), _343, _369);
  float _371 = _328 * (WorkingColorSpace_064[2].x);
  float _372 = mad((WorkingColorSpace_064[2].y), _337, _371);
  float _373 = mad((WorkingColorSpace_064[2].z), _346, _372);
  float _374 = _349 * _127;
  float _375 = mad(_352, _128, _374);
  float _376 = mad(_355, _129, _375);
  float _377 = _358 * _127;
  float _378 = mad(_361, _128, _377);
  float _379 = mad(_364, _129, _378);
  float _380 = _367 * _127;
  float _381 = mad(_370, _128, _380);
  float _382 = mad(_373, _129, _381);
  float _395 = (WorkingColorSpace_128[0].x) * _376;
  float _396 = mad((WorkingColorSpace_128[0].y), _379, _395);
  float _397 = mad((WorkingColorSpace_128[0].z), _382, _396);
  float _398 = (WorkingColorSpace_128[1].x) * _376;
  float _399 = mad((WorkingColorSpace_128[1].y), _379, _398);
  float _400 = mad((WorkingColorSpace_128[1].z), _382, _399);
  float _401 = (WorkingColorSpace_128[2].x) * _376;
  float _402 = mad((WorkingColorSpace_128[2].y), _379, _401);
  float _403 = mad((WorkingColorSpace_128[2].z), _382, _402);

  // CUSTOM: from here, before the game's gamut expansion, the mod builds the LUT itself, unless the tone mapper is Vanilla.
  if (RENODX_TONE_MAP_TYPE != 0.f) {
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
    custom_config.film.blue_correction = cb0_037z;
    custom_config.film.tone_curve_amount = cb0_038x;
    custom_config.film.slope = cb0_038y;
    custom_config.film.toe = cb0_038z;
    custom_config.film.shoulder = cb0_038w;
    custom_config.film.black_clip = cb0_039x;
    custom_config.film.white_clip = cb0_039y;
    custom_config.post_grade.overlay_color = float4(cb0_014x, cb0_014y, cb0_014z, cb0_014w);
    custom_config.post_grade.color_scale = float3(cb0_015x, cb0_015y, cb0_015z);
    custom_config.post_grade.mapping_polynomial = float3(cb0_040x, cb0_040y, cb0_040z);
    custom_config.output.inverse_gamma = cb0_041z;
    custom_config.output.output_device = cb0_041w;
    custom_config.output.output_gamut = cb0_042x;
    custom_config.output.working_to_ap1_row_0 = WorkingColorSpace_128[0].xyz;
    custom_config.output.working_to_ap1_row_1 = WorkingColorSpace_128[1].xyz;
    custom_config.output.working_to_ap1_row_2 = WorkingColorSpace_128[2].xyz;
    custom_config.output.working_from_ap1_row_0 = WorkingColorSpace_192[0].xyz;
    custom_config.output.working_from_ap1_row_1 = WorkingColorSpace_192[1].xyz;
    custom_config.output.working_from_ap1_row_2 = WorkingColorSpace_192[2].xyz;
    custom_config.output.working_is_srgb = WorkingColorSpace_320;
    custom_config.psychov.expand_gamut = cb0_037w;
    // PostVibrance, PostSaturation, PostContrast and PostBlackLevel (c12.w-c13.z) are not applied: they are sliders of the game's
    // HDR menu, which the mod replaces as a whole.

    float4 output;
    if (unrealengine::lutbuilder::TryApplyCustomLUTBuilder(float3(_397, _400, _403), custom_config, output)) {
      u0[SV_DispatchThreadID] = output;
      return;
    }
  }

  float _404 = dot(float3(_397, _400, _403), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _405 = _397 / _404;
  float _406 = _400 / _404;
  float _407 = _403 / _404;
  float _408 = _405 + -1.0f;
  float _409 = _406 + -1.0f;
  float _410 = _407 + -1.0f;
  float _411 = dot(float3(_408, _409, _410), float3(_408, _409, _410));
  float _412 = _411 * -4.0f;
  float _413 = exp2(_412);
  float _414 = 1.0f - _413;
  float _417 = _404 * _404;
  float _418 = _417 * -4.0f;
  float _419 = _418 * cb0_037w;
  float _420 = exp2(_419);
  float _421 = 1.0f - _420;
  float _422 = _421 * _414;
  float _423 = _397 * 1.3704125881195068f;
  float _424 = mad(-0.3292922377586365f, _400, _423);
  float _425 = mad(-0.06368321925401688f, _403, _424);
  float _426 = _397 * -0.08343357592821121f;
  float _427 = mad(1.0970927476882935f, _400, _426);
  float _428 = mad(-0.010861365124583244f, _403, _427);
  float _429 = _397 * -0.02579331398010254f;
  float _430 = mad(-0.09862580895423889f, _400, _429);
  float _431 = mad(1.2036951780319214f, _403, _430);
  float _432 = _425 - _397;
  float _433 = _428 - _400;
  float _434 = _431 - _403;
  float _435 = _432 * _422;
  float _436 = _433 * _422;
  float _437 = _434 * _422;
  float _438 = _435 + _397;
  float _439 = _436 + _400;
  float _440 = _437 + _403;
  float _441 = dot(float3(_438, _439, _440), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _452 = cb0_020x + cb0_025x;
  float _453 = cb0_020y + cb0_025y;
  float _454 = cb0_020z + cb0_025z;
  float _455 = cb0_020w + cb0_025w;
  float _466 = cb0_019x * cb0_024x;
  float _467 = cb0_019y * cb0_024y;
  float _468 = cb0_019z * cb0_024z;
  float _469 = cb0_019w * cb0_024w;
  float _480 = cb0_018x * cb0_023x;
  float _481 = cb0_018y * cb0_023y;
  float _482 = cb0_018z * cb0_023z;
  float _483 = cb0_018w * cb0_023w;
  float _494 = cb0_017x * cb0_022x;
  float _495 = cb0_017y * cb0_022y;
  float _496 = cb0_017z * cb0_022z;
  float _497 = cb0_017w * cb0_022w;
  float _508 = cb0_016x * cb0_021x;
  float _509 = cb0_016y * cb0_021y;
  float _510 = cb0_016z * cb0_021z;
  float _511 = cb0_016w * cb0_021w;
  float _512 = _508 * _511;
  float _513 = _509 * _511;
  float _514 = _510 * _511;
  float _515 = _438 - _441;
  float _516 = _439 - _441;
  float _517 = _440 - _441;
  float _518 = _512 * _515;
  float _519 = _513 * _516;
  float _520 = _514 * _517;
  float _521 = _518 + _441;
  float _522 = _519 + _441;
  float _523 = _520 + _441;
  float _524 = max(0.0f, _521);
  float _525 = max(0.0f, _522);
  float _526 = max(0.0f, _523);
  float _527 = _494 * _497;
  float _528 = _495 * _497;
  float _529 = _496 * _497;
  float _530 = _524 * 5.55555534362793f;
  float _531 = _525 * 5.55555534362793f;
  float _532 = _526 * 5.55555534362793f;
  float _533 = log2(_530);
  float _534 = log2(_531);
  float _535 = log2(_532);
  float _536 = _527 * _533;
  float _537 = _528 * _534;
  float _538 = _529 * _535;
  float _539 = exp2(_536);
  float _540 = exp2(_537);
  float _541 = exp2(_538);
  float _542 = _539 * 0.18000000715255737f;
  float _543 = _540 * 0.18000000715255737f;
  float _544 = _541 * 0.18000000715255737f;
  float _545 = _480 * _483;
  float _546 = _481 * _483;
  float _547 = _482 * _483;
  float _548 = 1.0f / _545;
  float _549 = 1.0f / _546;
  float _550 = 1.0f / _547;
  float _551 = log2(_542);
  float _552 = log2(_543);
  float _553 = log2(_544);
  float _554 = _551 * _548;
  float _555 = _552 * _549;
  float _556 = _553 * _550;
  float _557 = exp2(_554);
  float _558 = exp2(_555);
  float _559 = exp2(_556);
  float _560 = _466 * _469;
  float _561 = _467 * _469;
  float _562 = _468 * _469;
  float _563 = _560 * _557;
  float _564 = _561 * _558;
  float _565 = _562 * _559;
  float _566 = _452 + _455;
  float _567 = _453 + _455;
  float _568 = _454 + _455;
  float _569 = _566 + _563;
  float _570 = _567 + _564;
  float _571 = _568 + _565;
  float _573 = _441 / cb0_036w;
  float _574 = saturate(_573);
  float _575 = _574 * 2.0f;
  float _576 = 3.0f - _575;
  float _577 = _574 * _574;
  float _578 = _577 * _576;
  float _579 = 1.0f - _578;
  float _585 = cb0_020x + cb0_035x;
  float _586 = cb0_020y + cb0_035y;
  float _587 = cb0_020z + cb0_035z;
  float _588 = cb0_020w + cb0_035w;
  float _594 = cb0_019x * cb0_034x;
  float _595 = cb0_019y * cb0_034y;
  float _596 = cb0_019z * cb0_034z;
  float _597 = cb0_019w * cb0_034w;
  float _603 = cb0_018x * cb0_033x;
  float _604 = cb0_018y * cb0_033y;
  float _605 = cb0_018z * cb0_033z;
  float _606 = cb0_018w * cb0_033w;
  float _612 = cb0_017x * cb0_032x;
  float _613 = cb0_017y * cb0_032y;
  float _614 = cb0_017z * cb0_032z;
  float _615 = cb0_017w * cb0_032w;
  float _621 = cb0_016x * cb0_031x;
  float _622 = cb0_016y * cb0_031y;
  float _623 = cb0_016z * cb0_031z;
  float _624 = cb0_016w * cb0_031w;
  float _625 = _621 * _624;
  float _626 = _622 * _624;
  float _627 = _623 * _624;
  float _628 = _625 * _515;
  float _629 = _626 * _516;
  float _630 = _627 * _517;
  float _631 = _628 + _441;
  float _632 = _629 + _441;
  float _633 = _630 + _441;
  float _634 = max(0.0f, _631);
  float _635 = max(0.0f, _632);
  float _636 = max(0.0f, _633);
  float _637 = _612 * _615;
  float _638 = _613 * _615;
  float _639 = _614 * _615;
  float _640 = _634 * 5.55555534362793f;
  float _641 = _635 * 5.55555534362793f;
  float _642 = _636 * 5.55555534362793f;
  float _643 = log2(_640);
  float _644 = log2(_641);
  float _645 = log2(_642);
  float _646 = _637 * _643;
  float _647 = _638 * _644;
  float _648 = _639 * _645;
  float _649 = exp2(_646);
  float _650 = exp2(_647);
  float _651 = exp2(_648);
  float _652 = _649 * 0.18000000715255737f;
  float _653 = _650 * 0.18000000715255737f;
  float _654 = _651 * 0.18000000715255737f;
  float _655 = _603 * _606;
  float _656 = _604 * _606;
  float _657 = _605 * _606;
  float _658 = 1.0f / _655;
  float _659 = 1.0f / _656;
  float _660 = 1.0f / _657;
  float _661 = log2(_652);
  float _662 = log2(_653);
  float _663 = log2(_654);
  float _664 = _661 * _658;
  float _665 = _662 * _659;
  float _666 = _663 * _660;
  float _667 = exp2(_664);
  float _668 = exp2(_665);
  float _669 = exp2(_666);
  float _670 = _594 * _597;
  float _671 = _595 * _597;
  float _672 = _596 * _597;
  float _673 = _670 * _667;
  float _674 = _671 * _668;
  float _675 = _672 * _669;
  float _676 = _585 + _588;
  float _677 = _586 + _588;
  float _678 = _587 + _588;
  float _679 = _676 + _673;
  float _680 = _677 + _674;
  float _681 = _678 + _675;
  float _684 = cb0_037y - cb0_037x;
  float _685 = _441 - cb0_037x;
  float _686 = _685 / _684;
  float _687 = saturate(_686);
  float _688 = _687 * 2.0f;
  float _689 = 3.0f - _688;
  float _690 = _687 * _687;
  float _691 = _690 * _689;
  float _697 = cb0_020x + cb0_030x;
  float _698 = cb0_020y + cb0_030y;
  float _699 = cb0_020z + cb0_030z;
  float _700 = cb0_020w + cb0_030w;
  float _706 = cb0_019x * cb0_029x;
  float _707 = cb0_019y * cb0_029y;
  float _708 = cb0_019z * cb0_029z;
  float _709 = cb0_019w * cb0_029w;
  float _715 = cb0_018x * cb0_028x;
  float _716 = cb0_018y * cb0_028y;
  float _717 = cb0_018z * cb0_028z;
  float _718 = cb0_018w * cb0_028w;
  float _724 = cb0_017x * cb0_027x;
  float _725 = cb0_017y * cb0_027y;
  float _726 = cb0_017z * cb0_027z;
  float _727 = cb0_017w * cb0_027w;
  float _733 = cb0_016x * cb0_026x;
  float _734 = cb0_016y * cb0_026y;
  float _735 = cb0_016z * cb0_026z;
  float _736 = cb0_016w * cb0_026w;
  float _737 = _733 * _736;
  float _738 = _734 * _736;
  float _739 = _735 * _736;
  float _740 = _737 * _515;
  float _741 = _738 * _516;
  float _742 = _739 * _517;
  float _743 = _740 + _441;
  float _744 = _741 + _441;
  float _745 = _742 + _441;
  float _746 = max(0.0f, _743);
  float _747 = max(0.0f, _744);
  float _748 = max(0.0f, _745);
  float _749 = _724 * _727;
  float _750 = _725 * _727;
  float _751 = _726 * _727;
  float _752 = _746 * 5.55555534362793f;
  float _753 = _747 * 5.55555534362793f;
  float _754 = _748 * 5.55555534362793f;
  float _755 = log2(_752);
  float _756 = log2(_753);
  float _757 = log2(_754);
  float _758 = _749 * _755;
  float _759 = _750 * _756;
  float _760 = _751 * _757;
  float _761 = exp2(_758);
  float _762 = exp2(_759);
  float _763 = exp2(_760);
  float _764 = _761 * 0.18000000715255737f;
  float _765 = _762 * 0.18000000715255737f;
  float _766 = _763 * 0.18000000715255737f;
  float _767 = _715 * _718;
  float _768 = _716 * _718;
  float _769 = _717 * _718;
  float _770 = 1.0f / _767;
  float _771 = 1.0f / _768;
  float _772 = 1.0f / _769;
  float _773 = log2(_764);
  float _774 = log2(_765);
  float _775 = log2(_766);
  float _776 = _773 * _770;
  float _777 = _774 * _771;
  float _778 = _775 * _772;
  float _779 = exp2(_776);
  float _780 = exp2(_777);
  float _781 = exp2(_778);
  float _782 = _706 * _709;
  float _783 = _707 * _709;
  float _784 = _708 * _709;
  float _785 = _782 * _779;
  float _786 = _783 * _780;
  float _787 = _784 * _781;
  float _788 = _697 + _700;
  float _789 = _698 + _700;
  float _790 = _699 + _700;
  float _791 = _788 + _785;
  float _792 = _789 + _786;
  float _793 = _790 + _787;
  float _794 = _578 - _691;
  float _795 = _579 * _569;
  float _796 = _579 * _570;
  float _797 = _579 * _571;
  float _798 = _791 * _794;
  float _799 = _792 * _794;
  float _800 = _793 * _794;
  float _801 = _691 * _679;
  float _802 = _691 * _680;
  float _803 = _691 * _681;
  float _804 = _801 + _795;
  float _805 = _804 + _798;
  float _806 = _802 + _796;
  float _807 = _806 + _799;
  float _808 = _803 + _797;
  float _809 = _808 + _800;
  float _822 = _805 * (WorkingColorSpace_192[0].x);
  float _823 = mad((WorkingColorSpace_192[0].y), _807, _822);
  float _824 = mad((WorkingColorSpace_192[0].z), _809, _823);
  float _825 = (WorkingColorSpace_192[1].x) * _805;
  float _826 = mad((WorkingColorSpace_192[1].y), _807, _825);
  float _827 = mad((WorkingColorSpace_192[1].z), _809, _826);
  float _828 = (WorkingColorSpace_192[2].x) * _805;
  float _829 = mad((WorkingColorSpace_192[2].y), _807, _828);
  float _830 = mad((WorkingColorSpace_192[2].z), _809, _829);
  float _832 = _805 * 0.9386394023895264f;
  float _833 = mad(-4.540197551250458e-09f, _807, _832);
  float _834 = mad(0.061360642313957214f, _809, _833);
  float _835 = _805 * 6.775371730327606e-08f;
  float _836 = mad(0.8307942152023315f, _807, _835);
  float _837 = mad(0.169205904006958f, _809, _836);
  float _838 = _805 * -9.313225746154785e-10f;
  float _839 = mad(-2.3283064365386963e-10f, _807, _838);
  float _840 = _834 - _805;
  float _841 = _837 - _807;
  float _842 = _840 * cb0_037z;
  float _843 = _841 * cb0_037z;
  float _844 = _839 * cb0_037z;
  float _845 = _842 + _805;
  float _846 = _843 + _807;
  float _847 = _844 + _809;
  float _848 = _845 * 0.6954522132873535f;
  float _849 = mad(0.14067868888378143f, _846, _848);
  float _850 = mad(0.16386905312538147f, _847, _849);
  float _851 = _845 * 0.044794581830501556f;
  float _852 = mad(0.8596711158752441f, _846, _851);
  float _853 = mad(0.0955343246459961f, _847, _852);
  float _854 = _845 * -0.005525882821530104f;
  float _855 = mad(0.004025210160762072f, _846, _854);
  float _856 = mad(1.0015007257461548f, _847, _855);
  float _857 = min(_850, _853);
  float _858 = min(_857, _856);
  float _859 = max(_850, _853);
  float _860 = max(_859, _856);
  float _861 = max(_860, 1.000000013351432e-10f);
  float _862 = max(_858, 1.000000013351432e-10f);
  float _863 = _861 - _862;
  float _864 = max(_860, 0.009999999776482582f);
  float _865 = _863 / _864;
  float _866 = _856 - _853;
  float _867 = _866 * _856;
  float _868 = _853 - _850;
  float _869 = _868 * _853;
  float _870 = _867 + _869;
  float _871 = _850 - _856;
  float _872 = _871 * _850;
  float _873 = _870 + _872;
  float _874 = sqrt(_873);
  float _875 = _874 * 1.75f;
  float _876 = _853 + _850;
  float _877 = _876 + _856;
  float _878 = _877 + _875;
  float _879 = _878 * 0.3333333432674408f;
  float _880 = _865 + -0.4000000059604645f;
  float _881 = _880 * 5.0f;
  float _882 = _880 * 2.5f;
  float _883 = abs(_882);
  float _884 = 1.0f - _883;
  float _885 = max(_884, 0.0f);
  bool _886 = (_881 > 0.0f);
  bool _887 = (_881 < 0.0f);
  int _888 = (int)(uint)(_886);
  int _889 = (int)(uint)(_887);
  int _890 = _888 - _889;
  float _891 = float((int)(_890));
  float _892 = _885 * _885;
  float _893 = 1.0f - _892;
  float _894 = _891 * _893;
  float _895 = _894 + 1.0f;
  float _896 = _895 * 0.02500000037252903f;
  bool _897 = !(_879 <= 0.0533333346247673f);
  if (_897) {
    bool _899 = !(_879 >= 0.1599999964237213f);
    if (_899) {
      float _901 = 0.23999999463558197f / _878;
      float _902 = _901 + -0.5f;
      float _903 = _902 * _896;
      _905 = _903;
    } else {
      _905 = 0.0f;
    }
  } else {
    _905 = _896;
  }
  float _906 = _905 + 1.0f;
  float _907 = _906 * _850;
  float _908 = _906 * _853;
  float _909 = _906 * _856;
  bool _910 = (_907 == _908);
  bool _911 = (_908 == _909);
  bool _912 = _910 && _911;
  if (!_912) {
    float _914 = _907 * 2.0f;
    float _915 = _914 - _908;
    float _916 = _915 - _909;
    float _917 = _853 - _856;
    float _918 = _917 * 1.7320507764816284f;
    float _919 = _918 * _906;
    float _920 = _919 / _916;
    float _921 = atan(_920);
    float _922 = _921 + 3.1415927410125732f;
    float _923 = _921 + -3.1415927410125732f;
    bool _924 = (_916 < 0.0f);
    bool _925 = (_916 == 0.0f);
    bool _926 = (_919 >= 0.0f);
    bool _927 = (_919 < 0.0f);
    bool _928 = _926 && _924;
    float _929 = select(_928, _922, _921);
    bool _930 = _927 && _924;
    float _931 = select(_930, _923, _929);
    bool _932 = _927 && _925;
    bool _933 = _926 && _925;
    float _934 = _931 * 57.2957763671875f;
    float _935 = select(_932, -90.0f, _934);
    float _936 = select(_933, 90.0f, _935);
    _938 = _936;
  } else {
    _938 = 0.0f;
  }
  bool _939 = (_938 < 0.0f);
  float _940 = _938 + 360.0f;
  float _941 = select(_939, _940, _938);
  float _942 = max(_941, 0.0f);
  float _943 = min(_942, 360.0f);
  bool _944 = (_943 < -180.0f);
  if (_944) {
    float _946 = _943 + 360.0f;
    _952 = _946;
  } else {
    bool _948 = (_943 > 180.0f);
    if (_948) {
      float _950 = _943 + -360.0f;
      _952 = _950;
    } else {
      _952 = _943;
    }
  }
  float _953 = _952 * 0.014814814552664757f;
  float _954 = abs(_953);
  float _955 = 1.0f - _954;
  float _956 = saturate(_955);
  float _957 = _956 * 2.0f;
  float _958 = 3.0f - _957;
  float _959 = _956 * _956;
  float _960 = _959 * _958;
  float _961 = 0.029999999329447746f - _907;
  float _962 = _865 * 0.18000000715255737f;
  float _963 = _962 * _961;
  float _964 = _960 * _960;
  float _965 = _964 * _963;
  float _966 = _965 + _907;
  float _967 = _966 * 1.4514392614364624f;
  float _968 = mad(-0.2365107536315918f, _908, _967);
  float _969 = mad(-0.21492856740951538f, _909, _968);
  float _970 = _966 * -0.07655377686023712f;
  float _971 = mad(1.17622971534729f, _908, _970);
  float _972 = mad(-0.09967592358589172f, _909, _971);
  float _973 = _966 * 0.008316148072481155f;
  float _974 = mad(-0.006032449658960104f, _908, _973);
  float _975 = mad(0.9977163076400757f, _909, _974);
  float _976 = max(0.0f, _969);
  float _977 = max(0.0f, _972);
  float _978 = max(0.0f, _975);
  float _979 = dot(float3(_976, _977, _978), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _980 = _976 - _979;
  float _981 = _977 - _979;
  float _982 = _978 - _979;
  float _983 = _980 * 0.9599999785423279f;
  float _984 = _981 * 0.9599999785423279f;
  float _985 = _982 * 0.9599999785423279f;
  float _986 = _983 + _979;
  float _987 = _984 + _979;
  float _988 = _985 + _979;
  float _991 = cb0_039x + 1.0f;
  float _994 = _991 - cb0_038z;
  float _996 = cb0_039y + 1.0f;
  float _998 = _996 - cb0_038w;
  bool _999 = (cb0_038z > 0.800000011920929f);
  if (_999) {
    float _1002 = 0.8199999928474426f - cb0_038z;
    float _1003 = _1002 / cb0_038y;
    float _1004 = _1003 + -0.7447274923324585f;
    _1016 = _1004;
  } else {
    float _1006 = cb0_039x + 0.18000000715255737f;
    float _1007 = _1006 / _994;
    float _1008 = 2.0f - _1007;
    float _1009 = _1007 / _1008;
    float _1010 = log2(_1009);
    float _1011 = _1010 * 0.3465735912322998f;
    float _1012 = _994 / cb0_038y;
    float _1013 = _1011 * _1012;
    float _1014 = -0.7447274923324585f - _1013;
    _1016 = _1014;
  }
  float _1017 = 1.0f - cb0_038z;
  float _1018 = _1017 / cb0_038y;
  float _1019 = _1018 - _1016;
  float _1020 = cb0_038w / cb0_038y;
  float _1021 = _1020 - _1019;
  float _1022 = log2(_986);
  float _1023 = log2(_987);
  float _1024 = log2(_988);
  float _1025 = _1022 * 0.3010300099849701f;
  float _1026 = _1023 * 0.3010300099849701f;
  float _1027 = _1024 * 0.3010300099849701f;
  float _1028 = _1025 + _1019;
  float _1029 = _1026 + _1019;
  float _1030 = _1027 + _1019;
  float _1031 = cb0_038y * _1028;
  float _1032 = cb0_038y * _1029;
  float _1033 = cb0_038y * _1030;
  float _1034 = _994 * 2.0f;
  float _1035 = cb0_038y * -2.0f;
  float _1036 = _1035 / _994;
  float _1037 = _1025 - _1016;
  float _1038 = _1026 - _1016;
  float _1039 = _1027 - _1016;
  float _1040 = _1037 * 1.4426950216293335f;
  float _1041 = _1040 * _1036;
  float _1042 = _1038 * 1.4426950216293335f;
  float _1043 = _1042 * _1036;
  float _1044 = _1039 * 1.4426950216293335f;
  float _1045 = _1044 * _1036;
  float _1046 = exp2(_1041);
  float _1047 = exp2(_1043);
  float _1048 = exp2(_1045);
  float _1049 = _1046 + 1.0f;
  float _1050 = _1047 + 1.0f;
  float _1051 = _1048 + 1.0f;
  float _1052 = _1034 / _1049;
  float _1053 = _1034 / _1050;
  float _1054 = _1034 / _1051;
  float _1055 = _1052 - cb0_039x;
  float _1056 = _1053 - cb0_039x;
  float _1057 = _1054 - cb0_039x;
  float _1058 = _998 * 2.0f;
  float _1059 = cb0_038y * 2.0f;
  float _1060 = _1059 / _998;
  float _1061 = _1025 - _1021;
  float _1062 = _1026 - _1021;
  float _1063 = _1027 - _1021;
  float _1064 = _1061 * 1.4426950216293335f;
  float _1065 = _1064 * _1060;
  float _1066 = _1062 * 1.4426950216293335f;
  float _1067 = _1066 * _1060;
  float _1068 = _1063 * 1.4426950216293335f;
  float _1069 = _1068 * _1060;
  float _1070 = exp2(_1065);
  float _1071 = exp2(_1067);
  float _1072 = exp2(_1069);
  float _1073 = _1070 + 1.0f;
  float _1074 = _1071 + 1.0f;
  float _1075 = _1072 + 1.0f;
  float _1076 = _1058 / _1073;
  float _1077 = _1058 / _1074;
  float _1078 = _1058 / _1075;
  float _1079 = _996 - _1076;
  float _1080 = _996 - _1077;
  float _1081 = _996 - _1078;
  bool _1082 = (_1025 < _1016);
  bool _1083 = (_1026 < _1016);
  bool _1084 = (_1027 < _1016);
  float _1085 = select(_1082, _1055, _1031);
  float _1086 = select(_1083, _1056, _1032);
  float _1087 = select(_1084, _1057, _1033);
  bool _1088 = (_1025 > _1021);
  bool _1089 = (_1026 > _1021);
  bool _1090 = (_1027 > _1021);
  float _1091 = select(_1088, _1079, _1031);
  float _1092 = select(_1089, _1080, _1032);
  float _1093 = select(_1090, _1081, _1033);
  float _1094 = _1021 - _1016;
  float _1095 = _1037 / _1094;
  float _1096 = _1038 / _1094;
  float _1097 = _1039 / _1094;
  float _1098 = saturate(_1095);
  float _1099 = saturate(_1096);
  float _1100 = saturate(_1097);
  bool _1101 = (_1021 < _1016);
  float _1102 = 1.0f - _1098;
  float _1103 = 1.0f - _1099;
  float _1104 = 1.0f - _1100;
  float _1105 = select(_1101, _1102, _1098);
  float _1106 = select(_1101, _1103, _1099);
  float _1107 = select(_1101, _1104, _1100);
  float _1108 = _1105 * 2.0f;
  float _1109 = _1106 * 2.0f;
  float _1110 = _1107 * 2.0f;
  float _1111 = 3.0f - _1108;
  float _1112 = 3.0f - _1109;
  float _1113 = 3.0f - _1110;
  float _1114 = _1091 - _1085;
  float _1115 = _1092 - _1086;
  float _1116 = _1093 - _1087;
  float _1117 = _1105 * _1105;
  float _1118 = _1117 * _1114;
  float _1119 = _1118 * _1111;
  float _1120 = _1106 * _1106;
  float _1121 = _1120 * _1115;
  float _1122 = _1121 * _1112;
  float _1123 = _1107 * _1107;
  float _1124 = _1123 * _1116;
  float _1125 = _1124 * _1113;
  float _1126 = _1119 + _1085;
  float _1127 = _1122 + _1086;
  float _1128 = _1125 + _1087;
  float _1129 = dot(float3(_1126, _1127, _1128), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _1130 = _1126 - _1129;
  float _1131 = _1127 - _1129;
  float _1132 = _1128 - _1129;
  float _1133 = _1130 * 0.9300000071525574f;
  float _1134 = _1131 * 0.9300000071525574f;
  float _1135 = _1132 * 0.9300000071525574f;
  float _1136 = _1133 + _1129;
  float _1137 = _1134 + _1129;
  float _1138 = _1135 + _1129;
  float _1139 = max(0.0f, _1136);
  float _1140 = max(0.0f, _1137);
  float _1141 = max(0.0f, _1138);
  float _1143 = _1139 - _845;
  float _1144 = _1140 - _846;
  float _1145 = _1141 - _847;
  float _1146 = cb0_038x * _1143;
  float _1147 = cb0_038x * _1144;
  float _1148 = cb0_038x * _1145;
  float _1149 = _1146 + _845;
  float _1150 = _1147 + _846;
  float _1151 = _1148 + _847;
  float _1152 = _1149 * 1.065374732017517f;
  float _1153 = mad(1.451815478503704e-06f, _1150, _1152);
  float _1154 = mad(-0.06537103652954102f, _1151, _1153);
  float _1155 = _1149 * -2.57161445915699e-07f;
  float _1156 = mad(1.2036634683609009f, _1150, _1155);
  float _1157 = mad(-0.20366770029067993f, _1151, _1156);
  float _1158 = _1149 * 1.862645149230957e-08f;
  float _1159 = mad(2.0954757928848267e-08f, _1150, _1158);
  float _1160 = mad(0.9999996423721313f, _1151, _1159);
  float _1161 = _1154 - _1149;
  float _1162 = _1157 - _1150;
  float _1163 = _1160 - _1151;
  float _1164 = _1161 * cb0_037z;
  float _1165 = _1162 * cb0_037z;
  float _1166 = _1163 * cb0_037z;
  float _1167 = _1164 + _1149;
  float _1168 = _1165 + _1150;
  float _1169 = _1166 + _1151;
  float _1170 = (WorkingColorSpace_192[0].x) * _1167;
  float _1171 = mad((WorkingColorSpace_192[0].y), _1168, _1170);
  float _1172 = mad((WorkingColorSpace_192[0].z), _1169, _1171);
  float _1173 = (WorkingColorSpace_192[1].x) * _1167;
  float _1174 = mad((WorkingColorSpace_192[1].y), _1168, _1173);
  float _1175 = mad((WorkingColorSpace_192[1].z), _1169, _1174);
  float _1176 = (WorkingColorSpace_192[2].x) * _1167;
  float _1177 = mad((WorkingColorSpace_192[2].y), _1168, _1176);
  float _1178 = mad((WorkingColorSpace_192[2].z), _1169, _1177);
  float _1179 = max(0.0f, _1172);
  float _1180 = max(0.0f, _1175);
  float _1181 = max(0.0f, _1178);
  float _1184 = cb0_040x * _1179;
  float _1185 = cb0_040x * _1180;
  float _1186 = cb0_040x * _1181;
  float _1189 = cb0_040y + _1184;
  float _1190 = _1189 * _1179;
  float _1191 = _1190 + cb0_040z;
  float _1192 = cb0_040y + _1185;
  float _1193 = _1192 * _1180;
  float _1194 = _1193 + cb0_040z;
  float _1195 = cb0_040y + _1186;
  float _1196 = _1195 * _1181;
  float _1197 = _1196 + cb0_040z;
  float _1207 = cb0_015x * _1191;
  float _1208 = cb0_015y * _1194;
  float _1209 = cb0_015z * _1197;
  float _1210 = cb0_014x - _1207;
  float _1211 = cb0_014y - _1208;
  float _1212 = cb0_014z - _1209;
  float _1213 = _1210 * cb0_014w;
  float _1214 = _1211 * cb0_014w;
  float _1215 = _1212 * cb0_014w;
  float _1216 = _1213 + _1207;
  float _1217 = _1214 + _1208;
  float _1218 = _1215 + _1209;
  float _1219 = cb0_015x * _824;
  float _1220 = cb0_015y * _827;
  float _1221 = cb0_015z * _830;
  float _1222 = cb0_014x - _1219;
  float _1223 = cb0_014y - _1220;
  float _1224 = cb0_014z - _1221;
  float _1225 = _1222 * cb0_014w;
  float _1226 = _1223 * cb0_014w;
  float _1227 = _1224 * cb0_014w;
  float _1228 = _1225 + _1219;
  float _1229 = _1226 + _1220;
  float _1230 = _1227 + _1221;
  float _1233 = max(0.0f, _1216);
  float _1234 = max(0.0f, _1217);
  float _1235 = max(0.0f, _1218);
  float _1236 = log2(_1233);
  float _1237 = log2(_1234);
  float _1238 = log2(_1235);
  float _1239 = _1236 * cb0_041y;
  float _1240 = _1237 * cb0_041y;
  float _1241 = _1238 * cb0_041y;
  float _1242 = exp2(_1239);
  float _1243 = exp2(_1240);
  float _1244 = exp2(_1241);
  bool _1251 = !(cb0_013z == 0.0f);
  if (_1251) {
    float _1253 = _1242 - cb0_013z;
    float _1254 = _1243 - cb0_013z;
    float _1255 = _1244 - cb0_013z;
    float _1256 = max(0.0f, _1253);
    float _1257 = max(0.0f, _1254);
    float _1258 = max(0.0f, _1255);
    _1260 = _1256;
    _1261 = _1257;
    _1262 = _1258;
  } else {
    _1260 = _1242;
    _1261 = _1243;
    _1262 = _1244;
  }
  bool _1263 = !(cb0_013y == 1.0f);
  if (_1263) {
    float _1265 = _1260 + -0.18000000715255737f;
    float _1266 = _1261 + -0.18000000715255737f;
    float _1267 = _1262 + -0.18000000715255737f;
    float _1268 = _1265 * cb0_013y;
    float _1269 = _1266 * cb0_013y;
    float _1270 = _1267 * cb0_013y;
    float _1271 = _1268 + 0.18000000715255737f;
    float _1272 = _1269 + 0.18000000715255737f;
    float _1273 = _1270 + 0.18000000715255737f;
    float _1274 = max(0.0f, _1271);
    float _1275 = max(0.0f, _1272);
    float _1276 = max(0.0f, _1273);
    _1278 = _1274;
    _1279 = _1275;
    _1280 = _1276;
  } else {
    _1278 = _1260;
    _1279 = _1261;
    _1280 = _1262;
  }
  float _1281 = dot(float3(_1278, _1279, _1280), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
  float _1282 = _1278 - _1281;
  float _1283 = _1279 - _1281;
  float _1284 = _1280 - _1281;
  float _1285 = _1282 * cb0_013x;
  float _1286 = _1283 * cb0_013x;
  float _1287 = _1284 * cb0_013x;
  float _1288 = _1285 + _1281;
  float _1289 = _1286 + _1281;
  float _1290 = _1287 + _1281;
  bool _1291 = !(cb0_012w == 0.0f);
  if (_1291) {
    float _1293 = max(_1289, _1290);
    float _1294 = max(_1288, _1293);
    float _1295 = min(_1289, _1290);
    float _1296 = min(_1288, _1295);
    float _1297 = _1294 - _1296;
    float _1298 = saturate(_1297);
    bool _1299 = (cb0_012w > 0.0f);
    bool _1300 = (cb0_012w < 0.0f);
    int _1301 = (int)(uint)(_1299);
    int _1302 = (int)(uint)(_1300);
    int _1303 = _1301 - _1302;
    float _1304 = float((int)(_1303));
    float _1305 = _1298 * _1304;
    float _1306 = 1.0f - _1305;
    float _1307 = _1306 * cb0_012w;
    float _1308 = _1307 + 1.0f;
    float _1309 = _1308 * _1285;
    float _1310 = _1308 * _1286;
    float _1311 = _1308 * _1287;
    float _1312 = _1309 + _1281;
    float _1313 = _1310 + _1281;
    float _1314 = _1311 + _1281;
    _1316 = _1312;
    _1317 = _1313;
    _1318 = _1314;
  } else {
    _1316 = _1288;
    _1317 = _1289;
    _1318 = _1290;
  }
  bool _1321 = (cb0_041w == 0);
  [branch]
  if (_1321) {
    bool _1325 = (WorkingColorSpace_320 == 0);
    do {
      if (_1325) {
        float _1339 = (WorkingColorSpace_128[0].x) * _1316;
        float _1340 = mad((WorkingColorSpace_128[0].y), _1317, _1339);
        float _1341 = mad((WorkingColorSpace_128[0].z), _1318, _1340);
        float _1342 = (WorkingColorSpace_128[1].x) * _1316;
        float _1343 = mad((WorkingColorSpace_128[1].y), _1317, _1342);
        float _1344 = mad((WorkingColorSpace_128[1].z), _1318, _1343);
        float _1345 = (WorkingColorSpace_128[2].x) * _1316;
        float _1346 = mad((WorkingColorSpace_128[2].y), _1317, _1345);
        float _1347 = mad((WorkingColorSpace_128[2].z), _1318, _1346);
        float _1348 = _1341 * _61;
        float _1349 = mad(_62, _1344, _1348);
        float _1350 = mad(_63, _1347, _1349);
        float _1351 = _1341 * _64;
        float _1352 = mad(_65, _1344, _1351);
        float _1353 = mad(_66, _1347, _1352);
        float _1354 = _1341 * _67;
        float _1355 = mad(_68, _1344, _1354);
        float _1356 = mad(_69, _1347, _1355);
        _1358 = _1350;
        _1359 = _1353;
        _1360 = _1356;
      } else {
        _1358 = _1316;
        _1359 = _1317;
        _1360 = _1318;
      }
      bool _1361 = (_1358 < 0.0031306699384003878f);
      do {
        if (_1361) {
          float _1363 = _1358 * 12.920000076293945f;
          _1371 = _1363;
        } else {
          float _1365 = log2(_1358);
          float _1366 = _1365 * 0.4166666567325592f;
          float _1367 = exp2(_1366);
          float _1368 = _1367 * 1.0549999475479126f;
          float _1369 = _1368 + -0.054999999701976776f;
          _1371 = _1369;
        }
        bool _1372 = (_1359 < 0.0031306699384003878f);
        do {
          if (_1372) {
            float _1374 = _1359 * 12.920000076293945f;
            _1382 = _1374;
          } else {
            float _1376 = log2(_1359);
            float _1377 = _1376 * 0.4166666567325592f;
            float _1378 = exp2(_1377);
            float _1379 = _1378 * 1.0549999475479126f;
            float _1380 = _1379 + -0.054999999701976776f;
            _1382 = _1380;
          }
          bool _1383 = (_1360 < 0.0031306699384003878f);
          if (_1383) {
            float _1385 = _1360 * 12.920000076293945f;
            _3123 = _1371;
            _3124 = _1382;
            _3125 = _1385;
          } else {
            float _1387 = log2(_1360);
            float _1388 = _1387 * 0.4166666567325592f;
            float _1389 = exp2(_1388);
            float _1390 = _1389 * 1.0549999475479126f;
            float _1391 = _1390 + -0.054999999701976776f;
            _3123 = _1371;
            _3124 = _1382;
            _3125 = _1391;
          }
        } while (false);
      } while (false);
    } while (false);
  } else {
    bool _1393 = (cb0_041w == 1);
    if (_1393) {
      float _1407 = (WorkingColorSpace_128[0].x) * _1316;
      float _1408 = mad((WorkingColorSpace_128[0].y), _1317, _1407);
      float _1409 = mad((WorkingColorSpace_128[0].z), _1318, _1408);
      float _1410 = (WorkingColorSpace_128[1].x) * _1316;
      float _1411 = mad((WorkingColorSpace_128[1].y), _1317, _1410);
      float _1412 = mad((WorkingColorSpace_128[1].z), _1318, _1411);
      float _1413 = (WorkingColorSpace_128[2].x) * _1316;
      float _1414 = mad((WorkingColorSpace_128[2].y), _1317, _1413);
      float _1415 = mad((WorkingColorSpace_128[2].z), _1318, _1414);
      float _1416 = _1409 * _61;
      float _1417 = mad(_62, _1412, _1416);
      float _1418 = mad(_63, _1415, _1417);
      float _1419 = _1409 * _64;
      float _1420 = mad(_65, _1412, _1419);
      float _1421 = mad(_66, _1415, _1420);
      float _1422 = _1409 * _67;
      float _1423 = mad(_68, _1412, _1422);
      float _1424 = mad(_69, _1415, _1423);
      float _1425 = max(6.103519990574569e-05f, _1418);
      float _1426 = max(6.103519990574569e-05f, _1421);
      float _1427 = max(6.103519990574569e-05f, _1424);
      float _1428 = max(_1425, 0.017999999225139618f);
      float _1429 = max(_1426, 0.017999999225139618f);
      float _1430 = max(_1427, 0.017999999225139618f);
      float _1431 = log2(_1428);
      float _1432 = log2(_1429);
      float _1433 = log2(_1430);
      float _1434 = _1431 * 0.44999998807907104f;
      float _1435 = _1432 * 0.44999998807907104f;
      float _1436 = _1433 * 0.44999998807907104f;
      float _1437 = exp2(_1434);
      float _1438 = exp2(_1435);
      float _1439 = exp2(_1436);
      float _1440 = _1437 * 1.0989999771118164f;
      float _1441 = _1438 * 1.0989999771118164f;
      float _1442 = _1439 * 1.0989999771118164f;
      float _1443 = _1440 + -0.0989999994635582f;
      float _1444 = _1441 + -0.0989999994635582f;
      float _1445 = _1442 + -0.0989999994635582f;
      float _1446 = _1425 * 4.5f;
      float _1447 = _1426 * 4.5f;
      float _1448 = _1427 * 4.5f;
      float _1449 = min(_1446, _1443);
      float _1450 = min(_1447, _1444);
      float _1451 = min(_1448, _1445);
      _3123 = _1449;
      _3124 = _1450;
      _3125 = _1451;
    } else {
      bool _1453 = (cb0_041w == 3);
      bool _1454 = (cb0_041w == 5);
      bool _1455 = _1453 || _1454;
      if (_1455) {
        _11[0] = cb0_010x;
        _11[1] = cb0_010y;
        _11[2] = cb0_010z;
        _11[3] = cb0_010w;
        _11[4] = cb0_012x;
        _11[5] = cb0_012x;
        _12[0] = cb0_011x;
        _12[1] = cb0_011y;
        _12[2] = cb0_011z;
        _12[3] = cb0_011w;
        _12[4] = cb0_012y;
        _12[5] = cb0_012y;
        bool _1496 = !(cb0_013z == 0.0f);
        do {
          if (_1496) {
            float _1498 = _1228 - cb0_013z;
            float _1499 = _1229 - cb0_013z;
            float _1500 = _1230 - cb0_013z;
            float _1501 = max(0.0f, _1498);
            float _1502 = max(0.0f, _1499);
            float _1503 = max(0.0f, _1500);
            _1505 = _1501;
            _1506 = _1502;
            _1507 = _1503;
          } else {
            _1505 = _1228;
            _1506 = _1229;
            _1507 = _1230;
          }
          bool _1508 = !(cb0_013y == 1.0f);
          do {
            if (_1508) {
              float _1510 = _1505 + -0.18000000715255737f;
              float _1511 = _1506 + -0.18000000715255737f;
              float _1512 = _1507 + -0.18000000715255737f;
              float _1513 = _1510 * cb0_013y;
              float _1514 = _1511 * cb0_013y;
              float _1515 = _1512 * cb0_013y;
              float _1516 = _1513 + 0.18000000715255737f;
              float _1517 = _1514 + 0.18000000715255737f;
              float _1518 = _1515 + 0.18000000715255737f;
              float _1519 = max(0.0f, _1516);
              float _1520 = max(0.0f, _1517);
              float _1521 = max(0.0f, _1518);
              _1523 = _1519;
              _1524 = _1520;
              _1525 = _1521;
            } else {
              _1523 = _1505;
              _1524 = _1506;
              _1525 = _1507;
            }
            float _1526 = dot(float3(_1523, _1524, _1525), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
            float _1527 = _1523 - _1526;
            float _1528 = _1524 - _1526;
            float _1529 = _1525 - _1526;
            float _1530 = _1527 * cb0_013x;
            float _1531 = _1528 * cb0_013x;
            float _1532 = _1529 * cb0_013x;
            float _1533 = _1530 + _1526;
            float _1534 = _1531 + _1526;
            float _1535 = _1532 + _1526;
            bool _1536 = !(cb0_012w == 0.0f);
            do {
              if (_1536) {
                float _1538 = max(_1534, _1535);
                float _1539 = max(_1533, _1538);
                float _1540 = min(_1534, _1535);
                float _1541 = min(_1533, _1540);
                float _1542 = _1539 - _1541;
                float _1543 = saturate(_1542);
                bool _1544 = (cb0_012w > 0.0f);
                bool _1545 = (cb0_012w < 0.0f);
                int _1546 = (int)(uint)(_1544);
                int _1547 = (int)(uint)(_1545);
                int _1548 = _1546 - _1547;
                float _1549 = float((int)(_1548));
                float _1550 = _1543 * _1549;
                float _1551 = 1.0f - _1550;
                float _1552 = _1551 * cb0_012w;
                float _1553 = _1552 + 1.0f;
                float _1554 = _1553 * _1530;
                float _1555 = _1553 * _1531;
                float _1556 = _1553 * _1532;
                float _1557 = _1554 + _1526;
                float _1558 = _1555 + _1526;
                float _1559 = _1556 + _1526;
                _1561 = _1557;
                _1562 = _1558;
                _1563 = _1559;
              } else {
                _1561 = _1533;
                _1562 = _1534;
                _1563 = _1535;
              }
              float _1576 = _1561 * cb0_012z;
              float _1577 = _1562 * cb0_012z;
              float _1578 = _1563 * cb0_012z;
              float _1579 = (WorkingColorSpace_256[0].x) * _1576;
              float _1580 = mad((WorkingColorSpace_256[0].y), _1577, _1579);
              float _1581 = mad((WorkingColorSpace_256[0].z), _1578, _1580);
              float _1582 = (WorkingColorSpace_256[1].x) * _1576;
              float _1583 = mad((WorkingColorSpace_256[1].y), _1577, _1582);
              float _1584 = mad((WorkingColorSpace_256[1].z), _1578, _1583);
              float _1585 = (WorkingColorSpace_256[2].x) * _1576;
              float _1586 = mad((WorkingColorSpace_256[2].y), _1577, _1585);
              float _1587 = mad((WorkingColorSpace_256[2].z), _1578, _1586);
              float _1588 = _1581 * 1.4514392614364624f;
              float _1589 = mad(-0.2365107536315918f, _1584, _1588);
              float _1590 = mad(-0.21492856740951538f, _1587, _1589);
              float _1591 = _1581 * -0.07655377686023712f;
              float _1592 = mad(1.17622971534729f, _1584, _1591);
              float _1593 = mad(-0.09967592358589172f, _1587, _1592);
              float _1594 = _1581 * 0.008316148072481155f;
              float _1595 = mad(-0.006032449658960104f, _1584, _1594);
              float _1596 = mad(0.9977163076400757f, _1587, _1595);
              float _1597 = max(_1593, _1596);
              float _1598 = max(_1590, _1597);
              bool _1599 = (_1598 < 1.000000013351432e-10f);
              do {
                if (!_1599) {
                  bool _1601 = (_1581 < 0.0f);
                  bool _1602 = (_1584 < 0.0f);
                  bool _1603 = (_1587 < 0.0f);
                  bool _1604 = _1601 || _1602;
                  bool _1605 = _1604 || _1603;
                  if (!_1605) {
                    float _1607 = _1598 - _1590;
                    float _1608 = abs(_1598);
                    float _1609 = _1607 / _1608;
                    float _1610 = _1598 - _1593;
                    float _1611 = _1610 / _1608;
                    float _1612 = _1598 - _1596;
                    float _1613 = _1612 / _1608;
                    bool _1614 = (_1609 < 0.8149999976158142f);
                    do {
                      if (!_1614) {
                        float _1616 = _1609 + -0.8149999976158142f;
                        float _1617 = _1616 * 3.0552830696105957f;
                        float _1618 = log2(_1617);
                        float _1619 = _1618 * 1.2000000476837158f;
                        float _1620 = exp2(_1619);
                        float _1621 = _1620 + 1.0f;
                        float _1622 = log2(_1621);
                        float _1623 = _1622 * 0.8333333134651184f;
                        float _1624 = exp2(_1623);
                        float _1625 = _1616 / _1624;
                        float _1626 = _1625 + 0.8149999976158142f;
                        _1628 = _1626;
                      } else {
                        _1628 = _1609;
                      }
                      bool _1629 = (_1611 < 0.8029999732971191f);
                      do {
                        if (!_1629) {
                          float _1631 = _1611 + -0.8029999732971191f;
                          float _1632 = _1631 * 3.4972610473632812f;
                          float _1633 = log2(_1632);
                          float _1634 = _1633 * 1.2000000476837158f;
                          float _1635 = exp2(_1634);
                          float _1636 = _1635 + 1.0f;
                          float _1637 = log2(_1636);
                          float _1638 = _1637 * 0.8333333134651184f;
                          float _1639 = exp2(_1638);
                          float _1640 = _1631 / _1639;
                          float _1641 = _1640 + 0.8029999732971191f;
                          _1643 = _1641;
                        } else {
                          _1643 = _1611;
                        }
                        bool _1644 = (_1613 < 0.8799999952316284f);
                        do {
                          if (!_1644) {
                            float _1646 = _1613 + -0.8799999952316284f;
                            float _1647 = _1646 * 6.810994625091553f;
                            float _1648 = log2(_1647);
                            float _1649 = _1648 * 1.2000000476837158f;
                            float _1650 = exp2(_1649);
                            float _1651 = _1650 + 1.0f;
                            float _1652 = log2(_1651);
                            float _1653 = _1652 * 0.8333333134651184f;
                            float _1654 = exp2(_1653);
                            float _1655 = _1646 / _1654;
                            float _1656 = _1655 + 0.8799999952316284f;
                            _1658 = _1656;
                          } else {
                            _1658 = _1613;
                          }
                          float _1659 = _1608 * _1628;
                          float _1660 = _1598 - _1659;
                          float _1661 = _1608 * _1643;
                          float _1662 = _1598 - _1661;
                          float _1663 = _1608 * _1658;
                          float _1664 = _1598 - _1663;
                          _1666 = _1660;
                          _1667 = _1662;
                          _1668 = _1664;
                        } while (false);
                      } while (false);
                    } while (false);
                  } else {
                    _1666 = _1590;
                    _1667 = _1593;
                    _1668 = _1596;
                  }
                } else {
                  _1666 = _1590;
                  _1667 = _1593;
                  _1668 = _1596;
                }
                float _1669 = _1666 * 0.6954522132873535f;
                float _1670 = mad(0.14067870378494263f, _1667, _1669);
                float _1671 = mad(0.16386906802654266f, _1668, _1670);
                float _1672 = _1666 * 0.044794563204050064f;
                float _1673 = mad(0.8596711158752441f, _1667, _1672);
                float _1674 = mad(0.0955343171954155f, _1668, _1673);
                float _1675 = _1666 * -0.005525882821530104f;
                float _1676 = mad(0.004025210160762072f, _1667, _1675);
                float _1677 = mad(1.0015007257461548f, _1668, _1676);
                float _1678 = _1671 - _1581;
                float _1679 = _1674 - _1584;
                float _1680 = _1677 - _1587;
                float _1681 = _1678 * cb0_013w;
                float _1682 = _1679 * cb0_013w;
                float _1683 = _1680 * cb0_013w;
                float _1684 = _1681 + _1581;
                float _1685 = _1682 + _1584;
                float _1686 = _1683 + _1587;
                float _1687 = min(_1684, _1685);
                float _1688 = min(_1687, _1686);
                float _1689 = max(_1684, _1685);
                float _1690 = max(_1689, _1686);
                float _1691 = max(_1690, 1.000000013351432e-10f);
                float _1692 = max(_1688, 1.000000013351432e-10f);
                float _1693 = _1691 - _1692;
                float _1694 = max(_1690, 0.009999999776482582f);
                float _1695 = _1693 / _1694;
                float _1696 = _1686 - _1685;
                float _1697 = _1696 * _1686;
                float _1698 = _1685 - _1684;
                float _1699 = _1698 * _1685;
                float _1700 = _1697 + _1699;
                float _1701 = _1684 - _1686;
                float _1702 = _1701 * _1684;
                float _1703 = _1700 + _1702;
                float _1704 = sqrt(_1703);
                float _1705 = _1704 * 1.75f;
                float _1706 = _1685 + _1684;
                float _1707 = _1706 + _1686;
                float _1708 = _1707 + _1705;
                float _1709 = _1708 * 0.3333333432674408f;
                float _1710 = _1695 + -0.4000000059604645f;
                float _1711 = _1710 * 5.0f;
                float _1712 = _1710 * 2.5f;
                float _1713 = abs(_1712);
                float _1714 = 1.0f - _1713;
                float _1715 = max(_1714, 0.0f);
                bool _1716 = (_1711 > 0.0f);
                bool _1717 = (_1711 < 0.0f);
                int _1718 = (int)(uint)(_1716);
                int _1719 = (int)(uint)(_1717);
                int _1720 = _1718 - _1719;
                float _1721 = float((int)(_1720));
                float _1722 = _1715 * _1715;
                float _1723 = 1.0f - _1722;
                float _1724 = _1721 * _1723;
                float _1725 = _1724 + 1.0f;
                float _1726 = _1725 * 0.02500000037252903f;
                bool _1727 = !(_1709 <= 0.0533333346247673f);
                do {
                  if (_1727) {
                    bool _1729 = !(_1709 >= 0.1599999964237213f);
                    if (_1729) {
                      float _1731 = 0.23999999463558197f / _1708;
                      float _1732 = _1731 + -0.5f;
                      float _1733 = _1732 * _1726;
                      _1735 = _1733;
                    } else {
                      _1735 = 0.0f;
                    }
                  } else {
                    _1735 = _1726;
                  }
                  float _1736 = _1735 + 1.0f;
                  float _1737 = _1736 * _1684;
                  float _1738 = _1736 * _1685;
                  float _1739 = _1736 * _1686;
                  bool _1740 = (_1737 == _1738);
                  bool _1741 = (_1738 == _1739);
                  bool _1742 = _1740 && _1741;
                  do {
                    if (!_1742) {
                      float _1744 = _1737 * 2.0f;
                      float _1745 = _1744 - _1738;
                      float _1746 = _1745 - _1739;
                      float _1747 = _1685 - _1686;
                      float _1748 = _1747 * 1.7320507764816284f;
                      float _1749 = _1748 * _1736;
                      float _1750 = _1749 / _1746;
                      float _1751 = atan(_1750);
                      float _1752 = _1751 + 3.1415927410125732f;
                      float _1753 = _1751 + -3.1415927410125732f;
                      bool _1754 = (_1746 < 0.0f);
                      bool _1755 = (_1746 == 0.0f);
                      bool _1756 = (_1749 >= 0.0f);
                      bool _1757 = (_1749 < 0.0f);
                      bool _1758 = _1756 && _1754;
                      float _1759 = select(_1758, _1752, _1751);
                      bool _1760 = _1757 && _1754;
                      float _1761 = select(_1760, _1753, _1759);
                      bool _1762 = _1757 && _1755;
                      bool _1763 = _1756 && _1755;
                      float _1764 = _1761 * 57.2957763671875f;
                      float _1765 = select(_1762, -90.0f, _1764);
                      float _1766 = select(_1763, 90.0f, _1765);
                      _1768 = _1766;
                    } else {
                      _1768 = 0.0f;
                    }
                    bool _1769 = (_1768 < 0.0f);
                    float _1770 = _1768 + 360.0f;
                    float _1771 = select(_1769, _1770, _1768);
                    float _1772 = max(_1771, 0.0f);
                    float _1773 = min(_1772, 360.0f);
                    bool _1774 = (_1773 < -180.0f);
                    do {
                      if (_1774) {
                        float _1776 = _1773 + 360.0f;
                        _1782 = _1776;
                      } else {
                        bool _1778 = (_1773 > 180.0f);
                        if (_1778) {
                          float _1780 = _1773 + -360.0f;
                          _1782 = _1780;
                        } else {
                          _1782 = _1773;
                        }
                      }
                      bool _1783 = (_1782 > -67.5f);
                      bool _1784 = (_1782 < 67.5f);
                      bool _1785 = _1783 && _1784;
                      do {
                        if (_1785) {
                          float _1787 = _1782 + 67.5f;
                          float _1788 = _1787 * 0.029629629105329514f;
                          int _1789 = int(_1788);
                          float _1790 = float((int)(_1789));
                          float _1791 = _1788 - _1790;
                          float _1792 = _1791 * _1791;
                          float _1793 = _1792 * _1791;
                          bool _1794 = (_1789 == 3);
                          if (_1794) {
                            float _1796 = _1793 * 0.1666666716337204f;
                            float _1797 = _1792 * 0.5f;
                            float _1798 = _1791 * 0.5f;
                            float _1799 = 0.1666666716337204f - _1798;
                            float _1800 = _1799 + _1797;
                            float _1801 = _1800 - _1796;
                            _1821 = _1801;
                          } else {
                            bool _1803 = (_1789 == 2);
                            if (_1803) {
                              float _1805 = _1793 * 0.5f;
                              float _1806 = 0.6666666865348816f - _1792;
                              float _1807 = _1806 + _1805;
                              _1821 = _1807;
                            } else {
                              bool _1809 = (_1789 == 1);
                              if (_1809) {
                                float _1811 = _1793 * -0.5f;
                                float _1812 = _1792 + _1791;
                                float _1813 = _1812 * 0.5f;
                                float _1814 = _1811 + 0.1666666716337204f;
                                float _1815 = _1814 + _1813;
                                _1821 = _1815;
                              } else {
                                bool _1817 = (_1789 == 0);
                                float _1818 = _1793 * 0.1666666716337204f;
                                float _1819 = select(_1817, _1818, 0.0f);
                                _1821 = _1819;
                              }
                            }
                          }
                        } else {
                          _1821 = 0.0f;
                        }
                        float _1822 = 0.029999999329447746f - _1737;
                        float _1823 = _1695 * 0.27000001072883606f;
                        float _1824 = _1823 * _1822;
                        float _1825 = _1824 * _1821;
                        float _1826 = _1825 + _1737;
                        float _1827 = max(_1826, 0.0f);
                        float _1828 = max(_1738, 0.0f);
                        float _1829 = max(_1739, 0.0f);
                        float _1830 = min(_1827, 65535.0f);
                        float _1831 = min(_1828, 65535.0f);
                        float _1832 = min(_1829, 65535.0f);
                        float _1833 = _1830 * 1.4514392614364624f;
                        float _1834 = mad(-0.2365107536315918f, _1831, _1833);
                        float _1835 = mad(-0.21492856740951538f, _1832, _1834);
                        float _1836 = _1830 * -0.07655377686023712f;
                        float _1837 = mad(1.17622971534729f, _1831, _1836);
                        float _1838 = mad(-0.09967592358589172f, _1832, _1837);
                        float _1839 = _1830 * 0.008316148072481155f;
                        float _1840 = mad(-0.006032449658960104f, _1831, _1839);
                        float _1841 = mad(0.9977163076400757f, _1832, _1840);
                        float _1842 = max(_1835, 0.0f);
                        float _1843 = max(_1838, 0.0f);
                        float _1844 = max(_1841, 0.0f);
                        float _1845 = min(_1842, 65504.0f);
                        float _1846 = min(_1843, 65504.0f);
                        float _1847 = min(_1844, 65504.0f);
                        float _1848 = dot(float3(_1845, _1846, _1847), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
                        float _1849 = _1845 - _1848;
                        float _1850 = _1846 - _1848;
                        float _1851 = _1847 - _1848;
                        float _1852 = _1849 * 0.9599999785423279f;
                        float _1853 = _1850 * 0.9599999785423279f;
                        float _1854 = _1851 * 0.9599999785423279f;
                        float _1855 = _1852 + _1848;
                        float _1856 = _1853 + _1848;
                        float _1857 = _1854 + _1848;
                        _17[0] = cb0_010x;
                        _17[1] = cb0_010y;
                        _17[2] = cb0_010z;
                        _17[3] = cb0_010w;
                        _17[4] = cb0_012x;
                        _17[5] = cb0_012x;
                        _18[0] = cb0_011x;
                        _18[1] = cb0_011y;
                        _18[2] = cb0_011z;
                        _18[3] = cb0_011w;
                        _18[4] = cb0_012y;
                        _18[5] = cb0_012y;
                        float _1870 = max(_1855, 1.000000013351432e-10f);
                        float _1871 = log2(_1870);
                        float _1872 = _1871 * 0.3010300099849701f;
                        float _1873 = log2(cb0_008x);
                        float _1874 = _1873 * 0.3010300099849701f;
                        bool _1875 = !(_1872 <= _1874);
                        do {
                          if (!_1875) {
                            float _1877 = log2(cb0_008y);
                            float _1878 = _1877 * 0.3010300099849701f;
                            _1943 = _1878;
                          } else {
                            bool _1880 = (_1872 > _1874);
                            float _1881 = log2(cb0_009x);
                            float _1882 = _1881 * 0.3010300099849701f;
                            bool _1883 = (_1872 < _1882);
                            bool _1884 = _1880 && _1883;
                            if (_1884) {
                              float _1886 = _1871 - _1873;
                              float _1887 = _1886 * 0.9030900001525879f;
                              float _1888 = _1881 - _1873;
                              float _1889 = _1888 * 0.3010300099849701f;
                              float _1890 = _1887 / _1889;
                              int _1891 = int(_1890);
                              float _1892 = float((int)(_1891));
                              float _1893 = _1890 - _1892;
                              float _1895 = _17[_1891];
                              int _1896 = _1891 + 1;
                              float _1898 = _17[_1896];
                              int _1899 = _1891 + 2;
                              float _1901 = _17[_1899];
                              float _1902 = _1893 * _1893;
                              float _1903 = _1895 * 0.5f;
                              float _1904 = mad(_1898, -1.0f, _1903);
                              float _1905 = mad(_1901, 0.5f, _1904);
                              float _1906 = _1898 - _1895;
                              float _1907 = mad(_1898, 0.5f, _1903);
                              float _1908 = dot(float3(_1902, _1893, 1.0f), float3(_1905, _1906, _1907));
                              _1943 = _1908;
                            } else {
                              bool _1910 = !(_1872 >= _1882);
                              do {
                                if (!_1910) {
                                  float _1912 = log2(cb0_008z);
                                  float _1913 = _1912 * 0.3010300099849701f;
                                  bool _1914 = (_1872 < _1913);
                                  if (_1914) {
                                    float _1916 = _1871 - _1881;
                                    float _1917 = _1916 * 0.9030900001525879f;
                                    float _1918 = _1912 - _1881;
                                    float _1919 = _1918 * 0.3010300099849701f;
                                    float _1920 = _1917 / _1919;
                                    int _1921 = int(_1920);
                                    float _1922 = float((int)(_1921));
                                    float _1923 = _1920 - _1922;
                                    float _1925 = _18[_1921];
                                    int _1926 = _1921 + 1;
                                    float _1928 = _18[_1926];
                                    int _1929 = _1921 + 2;
                                    float _1931 = _18[_1929];
                                    float _1932 = _1923 * _1923;
                                    float _1933 = _1925 * 0.5f;
                                    float _1934 = mad(_1928, -1.0f, _1933);
                                    float _1935 = mad(_1931, 0.5f, _1934);
                                    float _1936 = _1928 - _1925;
                                    float _1937 = mad(_1928, 0.5f, _1933);
                                    float _1938 = dot(float3(_1932, _1923, 1.0f), float3(_1935, _1936, _1937));
                                    _1943 = _1938;
                                    break;
                                  }
                                }
                                float _1940 = log2(cb0_008w);
                                float _1941 = _1940 * 0.3010300099849701f;
                                _1943 = _1941;
                              } while (false);
                            }
                          }
                          float _1944 = _1943 * 3.321928024291992f;
                          float _1945 = exp2(_1944);
                          _19[0] = cb0_010x;
                          _19[1] = cb0_010y;
                          _19[2] = cb0_010z;
                          _19[3] = cb0_010w;
                          _19[4] = cb0_012x;
                          _19[5] = cb0_012x;
                          _20[0] = cb0_011x;
                          _20[1] = cb0_011y;
                          _20[2] = cb0_011z;
                          _20[3] = cb0_011w;
                          _20[4] = cb0_012y;
                          _20[5] = cb0_012y;
                          float _1958 = max(_1856, 1.000000013351432e-10f);
                          float _1959 = log2(_1958);
                          float _1960 = _1959 * 0.3010300099849701f;
                          bool _1961 = !(_1960 <= _1874);
                          do {
                            if (!_1961) {
                              float _1963 = log2(cb0_008y);
                              float _1964 = _1963 * 0.3010300099849701f;
                              _2029 = _1964;
                            } else {
                              bool _1966 = (_1960 > _1874);
                              float _1967 = log2(cb0_009x);
                              float _1968 = _1967 * 0.3010300099849701f;
                              bool _1969 = (_1960 < _1968);
                              bool _1970 = _1966 && _1969;
                              if (_1970) {
                                float _1972 = _1959 - _1873;
                                float _1973 = _1972 * 0.9030900001525879f;
                                float _1974 = _1967 - _1873;
                                float _1975 = _1974 * 0.3010300099849701f;
                                float _1976 = _1973 / _1975;
                                int _1977 = int(_1976);
                                float _1978 = float((int)(_1977));
                                float _1979 = _1976 - _1978;
                                float _1981 = _19[_1977];
                                int _1982 = _1977 + 1;
                                float _1984 = _19[_1982];
                                int _1985 = _1977 + 2;
                                float _1987 = _19[_1985];
                                float _1988 = _1979 * _1979;
                                float _1989 = _1981 * 0.5f;
                                float _1990 = mad(_1984, -1.0f, _1989);
                                float _1991 = mad(_1987, 0.5f, _1990);
                                float _1992 = _1984 - _1981;
                                float _1993 = mad(_1984, 0.5f, _1989);
                                float _1994 = dot(float3(_1988, _1979, 1.0f), float3(_1991, _1992, _1993));
                                _2029 = _1994;
                              } else {
                                bool _1996 = !(_1960 >= _1968);
                                do {
                                  if (!_1996) {
                                    float _1998 = log2(cb0_008z);
                                    float _1999 = _1998 * 0.3010300099849701f;
                                    bool _2000 = (_1960 < _1999);
                                    if (_2000) {
                                      float _2002 = _1959 - _1967;
                                      float _2003 = _2002 * 0.9030900001525879f;
                                      float _2004 = _1998 - _1967;
                                      float _2005 = _2004 * 0.3010300099849701f;
                                      float _2006 = _2003 / _2005;
                                      int _2007 = int(_2006);
                                      float _2008 = float((int)(_2007));
                                      float _2009 = _2006 - _2008;
                                      float _2011 = _20[_2007];
                                      int _2012 = _2007 + 1;
                                      float _2014 = _20[_2012];
                                      int _2015 = _2007 + 2;
                                      float _2017 = _20[_2015];
                                      float _2018 = _2009 * _2009;
                                      float _2019 = _2011 * 0.5f;
                                      float _2020 = mad(_2014, -1.0f, _2019);
                                      float _2021 = mad(_2017, 0.5f, _2020);
                                      float _2022 = _2014 - _2011;
                                      float _2023 = mad(_2014, 0.5f, _2019);
                                      float _2024 = dot(float3(_2018, _2009, 1.0f), float3(_2021, _2022, _2023));
                                      _2029 = _2024;
                                      break;
                                    }
                                  }
                                  float _2026 = log2(cb0_008w);
                                  float _2027 = _2026 * 0.3010300099849701f;
                                  _2029 = _2027;
                                } while (false);
                              }
                            }
                            float _2030 = _2029 * 3.321928024291992f;
                            float _2031 = exp2(_2030);
                            float _2032 = max(_1857, 1.000000013351432e-10f);
                            float _2033 = log2(_2032);
                            float _2034 = _2033 * 0.3010300099849701f;
                            bool _2035 = !(_2034 <= _1874);
                            do {
                              if (!_2035) {
                                float _2037 = log2(cb0_008y);
                                float _2038 = _2037 * 0.3010300099849701f;
                                _2103 = _2038;
                              } else {
                                bool _2040 = (_2034 > _1874);
                                float _2041 = log2(cb0_009x);
                                float _2042 = _2041 * 0.3010300099849701f;
                                bool _2043 = (_2034 < _2042);
                                bool _2044 = _2040 && _2043;
                                if (_2044) {
                                  float _2046 = _2033 - _1873;
                                  float _2047 = _2046 * 0.9030900001525879f;
                                  float _2048 = _2041 - _1873;
                                  float _2049 = _2048 * 0.3010300099849701f;
                                  float _2050 = _2047 / _2049;
                                  int _2051 = int(_2050);
                                  float _2052 = float((int)(_2051));
                                  float _2053 = _2050 - _2052;
                                  float _2055 = _11[_2051];
                                  int _2056 = _2051 + 1;
                                  float _2058 = _11[_2056];
                                  int _2059 = _2051 + 2;
                                  float _2061 = _11[_2059];
                                  float _2062 = _2053 * _2053;
                                  float _2063 = _2055 * 0.5f;
                                  float _2064 = mad(_2058, -1.0f, _2063);
                                  float _2065 = mad(_2061, 0.5f, _2064);
                                  float _2066 = _2058 - _2055;
                                  float _2067 = mad(_2058, 0.5f, _2063);
                                  float _2068 = dot(float3(_2062, _2053, 1.0f), float3(_2065, _2066, _2067));
                                  _2103 = _2068;
                                } else {
                                  bool _2070 = !(_2034 >= _2042);
                                  do {
                                    if (!_2070) {
                                      float _2072 = log2(cb0_008z);
                                      float _2073 = _2072 * 0.3010300099849701f;
                                      bool _2074 = (_2034 < _2073);
                                      if (_2074) {
                                        float _2076 = _2033 - _2041;
                                        float _2077 = _2076 * 0.9030900001525879f;
                                        float _2078 = _2072 - _2041;
                                        float _2079 = _2078 * 0.3010300099849701f;
                                        float _2080 = _2077 / _2079;
                                        int _2081 = int(_2080);
                                        float _2082 = float((int)(_2081));
                                        float _2083 = _2080 - _2082;
                                        float _2085 = _12[_2081];
                                        int _2086 = _2081 + 1;
                                        float _2088 = _12[_2086];
                                        int _2089 = _2081 + 2;
                                        float _2091 = _12[_2089];
                                        float _2092 = _2083 * _2083;
                                        float _2093 = _2085 * 0.5f;
                                        float _2094 = mad(_2088, -1.0f, _2093);
                                        float _2095 = mad(_2091, 0.5f, _2094);
                                        float _2096 = _2088 - _2085;
                                        float _2097 = mad(_2088, 0.5f, _2093);
                                        float _2098 = dot(float3(_2092, _2083, 1.0f), float3(_2095, _2096, _2097));
                                        _2103 = _2098;
                                        break;
                                      }
                                    }
                                    float _2100 = log2(cb0_008w);
                                    float _2101 = _2100 * 0.3010300099849701f;
                                    _2103 = _2101;
                                  } while (false);
                                }
                              }
                              float _2104 = _2103 * 3.321928024291992f;
                              float _2105 = exp2(_2104);
                              float _2106 = _1945 - cb0_008y;
                              float _2107 = cb0_008w - cb0_008y;
                              float _2108 = _2106 / _2107;
                              float _2109 = _2031 - cb0_008y;
                              float _2110 = _2109 / _2107;
                              float _2111 = _2105 - cb0_008y;
                              float _2112 = _2111 / _2107;
                              float _2113 = _2108 * 0.6624541878700256f;
                              float _2114 = mad(0.13400420546531677f, _2110, _2113);
                              float _2115 = mad(0.15618768334388733f, _2112, _2114);
                              float _2116 = _2108 * 0.2722287178039551f;
                              float _2117 = mad(0.6740817427635193f, _2110, _2116);
                              float _2118 = mad(0.053689517080783844f, _2112, _2117);
                              float _2119 = _2108 * -0.005574649665504694f;
                              float _2120 = mad(0.00406073359772563f, _2110, _2119);
                              float _2121 = mad(1.0103391408920288f, _2112, _2120);
                              float _2122 = _2115 * 1.6410233974456787f;
                              float _2123 = mad(-0.32480329275131226f, _2118, _2122);
                              float _2124 = mad(-0.23642469942569733f, _2121, _2123);
                              float _2125 = _2115 * -0.663662850856781f;
                              float _2126 = mad(1.6153316497802734f, _2118, _2125);
                              float _2127 = mad(0.016756348311901093f, _2121, _2126);
                              float _2128 = _2115 * 0.011721894145011902f;
                              float _2129 = mad(-0.008284442126750946f, _2118, _2128);
                              float _2130 = mad(0.9883948564529419f, _2121, _2129);
                              float _2131 = max(_2124, 0.0f);
                              float _2132 = max(_2127, 0.0f);
                              float _2133 = max(_2130, 0.0f);
                              float _2134 = min(_2131, 1.0f);
                              float _2135 = min(_2132, 1.0f);
                              float _2136 = min(_2133, 1.0f);
                              float _2137 = _2134 * 0.6624541878700256f;
                              float _2138 = mad(0.13400420546531677f, _2135, _2137);
                              float _2139 = mad(0.15618768334388733f, _2136, _2138);
                              float _2140 = _2134 * 0.2722287178039551f;
                              float _2141 = mad(0.6740817427635193f, _2135, _2140);
                              float _2142 = mad(0.053689517080783844f, _2136, _2141);
                              float _2143 = _2134 * -0.005574649665504694f;
                              float _2144 = mad(0.00406073359772563f, _2135, _2143);
                              float _2145 = mad(1.0103391408920288f, _2136, _2144);
                              float _2146 = _2139 * 1.6410233974456787f;
                              float _2147 = mad(-0.32480329275131226f, _2142, _2146);
                              float _2148 = mad(-0.23642469942569733f, _2145, _2147);
                              float _2149 = _2139 * -0.663662850856781f;
                              float _2150 = mad(1.6153316497802734f, _2142, _2149);
                              float _2151 = mad(0.016756348311901093f, _2145, _2150);
                              float _2152 = _2139 * 0.011721894145011902f;
                              float _2153 = mad(-0.008284442126750946f, _2142, _2152);
                              float _2154 = mad(0.9883948564529419f, _2145, _2153);
                              float _2155 = max(_2148, 0.0f);
                              float _2156 = max(_2151, 0.0f);
                              float _2157 = max(_2154, 0.0f);
                              float _2158 = min(_2155, 65535.0f);
                              float _2159 = min(_2156, 65535.0f);
                              float _2160 = min(_2157, 65535.0f);
                              float _2161 = _2158 * cb0_008w;
                              float _2162 = _2159 * cb0_008w;
                              float _2163 = _2160 * cb0_008w;
                              float _2164 = max(_2161, 0.0f);
                              float _2165 = max(_2162, 0.0f);
                              float _2166 = max(_2163, 0.0f);
                              float _2167 = min(_2164, 65535.0f);
                              float _2168 = min(_2165, 65535.0f);
                              float _2169 = min(_2166, 65535.0f);
                              bool _2170 = (cb0_041w == 5);
                              do {
                                if (!_2170) {
                                  float _2172 = _2167 * _61;
                                  float _2173 = mad(_62, _2168, _2172);
                                  float _2174 = mad(_63, _2169, _2173);
                                  float _2175 = _2167 * _64;
                                  float _2176 = mad(_65, _2168, _2175);
                                  float _2177 = mad(_66, _2169, _2176);
                                  float _2178 = _2167 * _67;
                                  float _2179 = mad(_68, _2168, _2178);
                                  float _2180 = mad(_69, _2169, _2179);
                                  _2182 = _2174;
                                  _2183 = _2177;
                                  _2184 = _2180;
                                } else {
                                  _2182 = _2167;
                                  _2183 = _2168;
                                  _2184 = _2169;
                                }
                                float _2185 = _2182 * 9.999999747378752e-05f;
                                float _2186 = _2183 * 9.999999747378752e-05f;
                                float _2187 = _2184 * 9.999999747378752e-05f;
                                float _2188 = log2(_2185);
                                float _2189 = log2(_2186);
                                float _2190 = log2(_2187);
                                float _2191 = _2188 * 0.1593017578125f;
                                float _2192 = _2189 * 0.1593017578125f;
                                float _2193 = _2190 * 0.1593017578125f;
                                float _2194 = exp2(_2191);
                                float _2195 = exp2(_2192);
                                float _2196 = exp2(_2193);
                                float _2197 = _2194 * 18.8515625f;
                                float _2198 = _2195 * 18.8515625f;
                                float _2199 = _2196 * 18.8515625f;
                                float _2200 = _2197 + 0.8359375f;
                                float _2201 = _2198 + 0.8359375f;
                                float _2202 = _2199 + 0.8359375f;
                                float _2203 = _2194 * 18.6875f;
                                float _2204 = _2195 * 18.6875f;
                                float _2205 = _2196 * 18.6875f;
                                float _2206 = _2203 + 1.0f;
                                float _2207 = _2204 + 1.0f;
                                float _2208 = _2205 + 1.0f;
                                float _2209 = 1.0f / _2206;
                                float _2210 = 1.0f / _2207;
                                float _2211 = 1.0f / _2208;
                                float _2212 = _2209 * _2200;
                                float _2213 = _2210 * _2201;
                                float _2214 = _2211 * _2202;
                                float _2215 = log2(_2212);
                                float _2216 = log2(_2213);
                                float _2217 = log2(_2214);
                                float _2218 = _2215 * 78.84375f;
                                float _2219 = _2216 * 78.84375f;
                                float _2220 = _2217 * 78.84375f;
                                float _2221 = exp2(_2218);
                                float _2222 = exp2(_2219);
                                float _2223 = exp2(_2220);
                                _3123 = _2221;
                                _3124 = _2222;
                                _3125 = _2223;
                              } while (false);
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } while (false);
          } while (false);
        } while (false);
      } else {
        int _2225 = cb0_041w & -3;
        bool _2226 = (_2225 == 4);
        if (_2226) {
          do {
            if (_1251) {
              float _2250 = _1228 - cb0_013z;
              float _2251 = _1229 - cb0_013z;
              float _2252 = _1230 - cb0_013z;
              float _2253 = max(0.0f, _2250);
              float _2254 = max(0.0f, _2251);
              float _2255 = max(0.0f, _2252);
              _2257 = _2253;
              _2258 = _2254;
              _2259 = _2255;
            } else {
              _2257 = _1228;
              _2258 = _1229;
              _2259 = _1230;
            }
            do {
              if (_1263) {
                float _2261 = _2257 + -0.18000000715255737f;
                float _2262 = _2258 + -0.18000000715255737f;
                float _2263 = _2259 + -0.18000000715255737f;
                float _2264 = _2261 * cb0_013y;
                float _2265 = _2262 * cb0_013y;
                float _2266 = _2263 * cb0_013y;
                float _2267 = _2264 + 0.18000000715255737f;
                float _2268 = _2265 + 0.18000000715255737f;
                float _2269 = _2266 + 0.18000000715255737f;
                float _2270 = max(0.0f, _2267);
                float _2271 = max(0.0f, _2268);
                float _2272 = max(0.0f, _2269);
                _2274 = _2270;
                _2275 = _2271;
                _2276 = _2272;
              } else {
                _2274 = _2257;
                _2275 = _2258;
                _2276 = _2259;
              }
              float _2277 = dot(float3(_2274, _2275, _2276), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
              float _2278 = _2274 - _2277;
              float _2279 = _2275 - _2277;
              float _2280 = _2276 - _2277;
              float _2281 = _2278 * cb0_013x;
              float _2282 = _2279 * cb0_013x;
              float _2283 = _2280 * cb0_013x;
              float _2284 = _2281 + _2277;
              float _2285 = _2282 + _2277;
              float _2286 = _2283 + _2277;
              do {
                if (_1291) {
                  float _2288 = max(_2285, _2286);
                  float _2289 = max(_2284, _2288);
                  float _2290 = min(_2285, _2286);
                  float _2291 = min(_2284, _2290);
                  float _2292 = _2289 - _2291;
                  float _2293 = saturate(_2292);
                  bool _2294 = (cb0_012w > 0.0f);
                  bool _2295 = (cb0_012w < 0.0f);
                  int _2296 = (int)(uint)(_2294);
                  int _2297 = (int)(uint)(_2295);
                  int _2298 = _2296 - _2297;
                  float _2299 = float((int)(_2298));
                  float _2300 = _2293 * _2299;
                  float _2301 = 1.0f - _2300;
                  float _2302 = _2301 * cb0_012w;
                  float _2303 = _2302 + 1.0f;
                  float _2304 = _2303 * _2281;
                  float _2305 = _2303 * _2282;
                  float _2306 = _2303 * _2283;
                  float _2307 = _2304 + _2277;
                  float _2308 = _2305 + _2277;
                  float _2309 = _2306 + _2277;
                  _2311 = _2307;
                  _2312 = _2308;
                  _2313 = _2309;
                } else {
                  _2311 = _2284;
                  _2312 = _2285;
                  _2313 = _2286;
                }
                float _2326 = _2311 * cb0_012z;
                float _2327 = _2312 * cb0_012z;
                float _2328 = _2313 * cb0_012z;
                float _2329 = (WorkingColorSpace_256[0].x) * _2326;
                float _2330 = mad((WorkingColorSpace_256[0].y), _2327, _2329);
                float _2331 = mad((WorkingColorSpace_256[0].z), _2328, _2330);
                float _2332 = (WorkingColorSpace_256[1].x) * _2326;
                float _2333 = mad((WorkingColorSpace_256[1].y), _2327, _2332);
                float _2334 = mad((WorkingColorSpace_256[1].z), _2328, _2333);
                float _2335 = (WorkingColorSpace_256[2].x) * _2326;
                float _2336 = mad((WorkingColorSpace_256[2].y), _2327, _2335);
                float _2337 = mad((WorkingColorSpace_256[2].z), _2328, _2336);
                float _2338 = _2331 * 1.4514392614364624f;
                float _2339 = mad(-0.2365107536315918f, _2334, _2338);
                float _2340 = mad(-0.21492856740951538f, _2337, _2339);
                float _2341 = _2331 * -0.07655377686023712f;
                float _2342 = mad(1.17622971534729f, _2334, _2341);
                float _2343 = mad(-0.09967592358589172f, _2337, _2342);
                float _2344 = _2331 * 0.008316148072481155f;
                float _2345 = mad(-0.006032449658960104f, _2334, _2344);
                float _2346 = mad(0.9977163076400757f, _2337, _2345);
                float _2347 = max(_2343, _2346);
                float _2348 = max(_2340, _2347);
                bool _2349 = (_2348 < 1.000000013351432e-10f);
                do {
                  if (!_2349) {
                    bool _2351 = (_2331 < 0.0f);
                    bool _2352 = (_2334 < 0.0f);
                    bool _2353 = (_2337 < 0.0f);
                    bool _2354 = _2351 || _2352;
                    bool _2355 = _2354 || _2353;
                    if (!_2355) {
                      float _2357 = _2348 - _2340;
                      float _2358 = abs(_2348);
                      float _2359 = _2357 / _2358;
                      float _2360 = _2348 - _2343;
                      float _2361 = _2360 / _2358;
                      float _2362 = _2348 - _2346;
                      float _2363 = _2362 / _2358;
                      bool _2364 = (_2359 < 0.8149999976158142f);
                      do {
                        if (!_2364) {
                          float _2366 = _2359 + -0.8149999976158142f;
                          float _2367 = _2366 * 3.0552830696105957f;
                          float _2368 = log2(_2367);
                          float _2369 = _2368 * 1.2000000476837158f;
                          float _2370 = exp2(_2369);
                          float _2371 = _2370 + 1.0f;
                          float _2372 = log2(_2371);
                          float _2373 = _2372 * 0.8333333134651184f;
                          float _2374 = exp2(_2373);
                          float _2375 = _2366 / _2374;
                          float _2376 = _2375 + 0.8149999976158142f;
                          _2378 = _2376;
                        } else {
                          _2378 = _2359;
                        }
                        bool _2379 = (_2361 < 0.8029999732971191f);
                        do {
                          if (!_2379) {
                            float _2381 = _2361 + -0.8029999732971191f;
                            float _2382 = _2381 * 3.4972610473632812f;
                            float _2383 = log2(_2382);
                            float _2384 = _2383 * 1.2000000476837158f;
                            float _2385 = exp2(_2384);
                            float _2386 = _2385 + 1.0f;
                            float _2387 = log2(_2386);
                            float _2388 = _2387 * 0.8333333134651184f;
                            float _2389 = exp2(_2388);
                            float _2390 = _2381 / _2389;
                            float _2391 = _2390 + 0.8029999732971191f;
                            _2393 = _2391;
                          } else {
                            _2393 = _2361;
                          }
                          bool _2394 = (_2363 < 0.8799999952316284f);
                          do {
                            if (!_2394) {
                              float _2396 = _2363 + -0.8799999952316284f;
                              float _2397 = _2396 * 6.810994625091553f;
                              float _2398 = log2(_2397);
                              float _2399 = _2398 * 1.2000000476837158f;
                              float _2400 = exp2(_2399);
                              float _2401 = _2400 + 1.0f;
                              float _2402 = log2(_2401);
                              float _2403 = _2402 * 0.8333333134651184f;
                              float _2404 = exp2(_2403);
                              float _2405 = _2396 / _2404;
                              float _2406 = _2405 + 0.8799999952316284f;
                              _2408 = _2406;
                            } else {
                              _2408 = _2363;
                            }
                            float _2409 = _2358 * _2378;
                            float _2410 = _2348 - _2409;
                            float _2411 = _2358 * _2393;
                            float _2412 = _2348 - _2411;
                            float _2413 = _2358 * _2408;
                            float _2414 = _2348 - _2413;
                            _2416 = _2410;
                            _2417 = _2412;
                            _2418 = _2414;
                          } while (false);
                        } while (false);
                      } while (false);
                    } else {
                      _2416 = _2340;
                      _2417 = _2343;
                      _2418 = _2346;
                    }
                  } else {
                    _2416 = _2340;
                    _2417 = _2343;
                    _2418 = _2346;
                  }
                  float _2419 = _2416 * 0.6954522132873535f;
                  float _2420 = mad(0.14067870378494263f, _2417, _2419);
                  float _2421 = mad(0.16386906802654266f, _2418, _2420);
                  float _2422 = _2416 * 0.044794563204050064f;
                  float _2423 = mad(0.8596711158752441f, _2417, _2422);
                  float _2424 = mad(0.0955343171954155f, _2418, _2423);
                  float _2425 = _2416 * -0.005525882821530104f;
                  float _2426 = mad(0.004025210160762072f, _2417, _2425);
                  float _2427 = mad(1.0015007257461548f, _2418, _2426);
                  float _2428 = _2421 - _2331;
                  float _2429 = _2424 - _2334;
                  float _2430 = _2427 - _2337;
                  float _2431 = _2428 * cb0_013w;
                  float _2432 = _2429 * cb0_013w;
                  float _2433 = _2430 * cb0_013w;
                  float _2434 = _2431 + _2331;
                  float _2435 = _2432 + _2334;
                  float _2436 = _2433 + _2337;
                  float _2437 = min(_2434, _2435);
                  float _2438 = min(_2437, _2436);
                  float _2439 = max(_2434, _2435);
                  float _2440 = max(_2439, _2436);
                  float _2441 = max(_2440, 1.000000013351432e-10f);
                  float _2442 = max(_2438, 1.000000013351432e-10f);
                  float _2443 = _2441 - _2442;
                  float _2444 = max(_2440, 0.009999999776482582f);
                  float _2445 = _2443 / _2444;
                  float _2446 = _2436 - _2435;
                  float _2447 = _2446 * _2436;
                  float _2448 = _2435 - _2434;
                  float _2449 = _2448 * _2435;
                  float _2450 = _2447 + _2449;
                  float _2451 = _2434 - _2436;
                  float _2452 = _2451 * _2434;
                  float _2453 = _2450 + _2452;
                  float _2454 = sqrt(_2453);
                  float _2455 = _2454 * 1.75f;
                  float _2456 = _2435 + _2434;
                  float _2457 = _2456 + _2436;
                  float _2458 = _2457 + _2455;
                  float _2459 = _2458 * 0.3333333432674408f;
                  float _2460 = _2445 + -0.4000000059604645f;
                  float _2461 = _2460 * 5.0f;
                  float _2462 = _2460 * 2.5f;
                  float _2463 = abs(_2462);
                  float _2464 = 1.0f - _2463;
                  float _2465 = max(_2464, 0.0f);
                  bool _2466 = (_2461 > 0.0f);
                  bool _2467 = (_2461 < 0.0f);
                  int _2468 = (int)(uint)(_2466);
                  int _2469 = (int)(uint)(_2467);
                  int _2470 = _2468 - _2469;
                  float _2471 = float((int)(_2470));
                  float _2472 = _2465 * _2465;
                  float _2473 = 1.0f - _2472;
                  float _2474 = _2471 * _2473;
                  float _2475 = _2474 + 1.0f;
                  float _2476 = _2475 * 0.02500000037252903f;
                  bool _2477 = !(_2459 <= 0.0533333346247673f);
                  do {
                    if (_2477) {
                      bool _2479 = !(_2459 >= 0.1599999964237213f);
                      if (_2479) {
                        float _2481 = 0.23999999463558197f / _2458;
                        float _2482 = _2481 + -0.5f;
                        float _2483 = _2482 * _2476;
                        _2485 = _2483;
                      } else {
                        _2485 = 0.0f;
                      }
                    } else {
                      _2485 = _2476;
                    }
                    float _2486 = _2485 + 1.0f;
                    float _2487 = _2486 * _2434;
                    float _2488 = _2486 * _2435;
                    float _2489 = _2486 * _2436;
                    bool _2490 = (_2487 == _2488);
                    bool _2491 = (_2488 == _2489);
                    bool _2492 = _2490 && _2491;
                    do {
                      if (!_2492) {
                        float _2494 = _2487 * 2.0f;
                        float _2495 = _2494 - _2488;
                        float _2496 = _2495 - _2489;
                        float _2497 = _2435 - _2436;
                        float _2498 = _2497 * 1.7320507764816284f;
                        float _2499 = _2498 * _2486;
                        float _2500 = _2499 / _2496;
                        float _2501 = atan(_2500);
                        float _2502 = _2501 + 3.1415927410125732f;
                        float _2503 = _2501 + -3.1415927410125732f;
                        bool _2504 = (_2496 < 0.0f);
                        bool _2505 = (_2496 == 0.0f);
                        bool _2506 = (_2499 >= 0.0f);
                        bool _2507 = (_2499 < 0.0f);
                        bool _2508 = _2506 && _2504;
                        float _2509 = select(_2508, _2502, _2501);
                        bool _2510 = _2507 && _2504;
                        float _2511 = select(_2510, _2503, _2509);
                        bool _2512 = _2507 && _2505;
                        bool _2513 = _2506 && _2505;
                        float _2514 = _2511 * 57.2957763671875f;
                        float _2515 = select(_2512, -90.0f, _2514);
                        float _2516 = select(_2513, 90.0f, _2515);
                        _2518 = _2516;
                      } else {
                        _2518 = 0.0f;
                      }
                      bool _2519 = (_2518 < 0.0f);
                      float _2520 = _2518 + 360.0f;
                      float _2521 = select(_2519, _2520, _2518);
                      float _2522 = max(_2521, 0.0f);
                      float _2523 = min(_2522, 360.0f);
                      bool _2524 = (_2523 < -180.0f);
                      do {
                        if (_2524) {
                          float _2526 = _2523 + 360.0f;
                          _2532 = _2526;
                        } else {
                          bool _2528 = (_2523 > 180.0f);
                          if (_2528) {
                            float _2530 = _2523 + -360.0f;
                            _2532 = _2530;
                          } else {
                            _2532 = _2523;
                          }
                        }
                        bool _2533 = (_2532 > -67.5f);
                        bool _2534 = (_2532 < 67.5f);
                        bool _2535 = _2533 && _2534;
                        do {
                          if (_2535) {
                            float _2537 = _2532 + 67.5f;
                            float _2538 = _2537 * 0.029629629105329514f;
                            int _2539 = int(_2538);
                            float _2540 = float((int)(_2539));
                            float _2541 = _2538 - _2540;
                            float _2542 = _2541 * _2541;
                            float _2543 = _2542 * _2541;
                            bool _2544 = (_2539 == 3);
                            if (_2544) {
                              float _2546 = _2543 * 0.1666666716337204f;
                              float _2547 = _2542 * 0.5f;
                              float _2548 = _2541 * 0.5f;
                              float _2549 = 0.1666666716337204f - _2548;
                              float _2550 = _2549 + _2547;
                              float _2551 = _2550 - _2546;
                              _2571 = _2551;
                            } else {
                              bool _2553 = (_2539 == 2);
                              if (_2553) {
                                float _2555 = _2543 * 0.5f;
                                float _2556 = 0.6666666865348816f - _2542;
                                float _2557 = _2556 + _2555;
                                _2571 = _2557;
                              } else {
                                bool _2559 = (_2539 == 1);
                                if (_2559) {
                                  float _2561 = _2543 * -0.5f;
                                  float _2562 = _2542 + _2541;
                                  float _2563 = _2562 * 0.5f;
                                  float _2564 = _2561 + 0.1666666716337204f;
                                  float _2565 = _2564 + _2563;
                                  _2571 = _2565;
                                } else {
                                  bool _2567 = (_2539 == 0);
                                  float _2568 = _2543 * 0.1666666716337204f;
                                  float _2569 = select(_2567, _2568, 0.0f);
                                  _2571 = _2569;
                                }
                              }
                            }
                          } else {
                            _2571 = 0.0f;
                          }
                          float _2572 = 0.029999999329447746f - _2487;
                          float _2573 = _2445 * 0.27000001072883606f;
                          float _2574 = _2573 * _2572;
                          float _2575 = _2574 * _2571;
                          float _2576 = _2575 + _2487;
                          float _2577 = max(_2576, 0.0f);
                          float _2578 = max(_2488, 0.0f);
                          float _2579 = max(_2489, 0.0f);
                          float _2580 = min(_2577, 65535.0f);
                          float _2581 = min(_2578, 65535.0f);
                          float _2582 = min(_2579, 65535.0f);
                          float _2583 = _2580 * 1.4514392614364624f;
                          float _2584 = mad(-0.2365107536315918f, _2581, _2583);
                          float _2585 = mad(-0.21492856740951538f, _2582, _2584);
                          float _2586 = _2580 * -0.07655377686023712f;
                          float _2587 = mad(1.17622971534729f, _2581, _2586);
                          float _2588 = mad(-0.09967592358589172f, _2582, _2587);
                          float _2589 = _2580 * 0.008316148072481155f;
                          float _2590 = mad(-0.006032449658960104f, _2581, _2589);
                          float _2591 = mad(0.9977163076400757f, _2582, _2590);
                          float _2592 = max(_2585, 0.0f);
                          float _2593 = max(_2588, 0.0f);
                          float _2594 = max(_2591, 0.0f);
                          float _2595 = min(_2592, 65504.0f);
                          float _2596 = min(_2593, 65504.0f);
                          float _2597 = min(_2594, 65504.0f);
                          float _2598 = dot(float3(_2595, _2596, _2597), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
                          float _2599 = _2595 - _2598;
                          float _2600 = _2596 - _2598;
                          float _2601 = _2597 - _2598;
                          float _2602 = _2599 * 0.9599999785423279f;
                          float _2603 = _2600 * 0.9599999785423279f;
                          float _2604 = _2601 * 0.9599999785423279f;
                          float _2605 = _2602 + _2598;
                          float _2606 = _2603 + _2598;
                          float _2607 = _2604 + _2598;
                          _15[0] = cb0_010x;
                          _15[1] = cb0_010y;
                          _15[2] = cb0_010z;
                          _15[3] = cb0_010w;
                          _15[4] = cb0_012x;
                          _15[5] = cb0_012x;
                          _16[0] = cb0_011x;
                          _16[1] = cb0_011y;
                          _16[2] = cb0_011z;
                          _16[3] = cb0_011w;
                          _16[4] = cb0_012y;
                          _16[5] = cb0_012y;
                          float _2620 = max(_2605, 1.000000013351432e-10f);
                          float _2621 = log2(_2620);
                          float _2622 = _2621 * 0.3010300099849701f;
                          float _2623 = log2(cb0_008x);
                          float _2624 = _2623 * 0.3010300099849701f;
                          bool _2625 = !(_2622 <= _2624);
                          do {
                            if (!_2625) {
                              float _2627 = log2(cb0_008y);
                              float _2628 = _2627 * 0.3010300099849701f;
                              _2693 = _2628;
                            } else {
                              bool _2630 = (_2622 > _2624);
                              float _2631 = log2(cb0_009x);
                              float _2632 = _2631 * 0.3010300099849701f;
                              bool _2633 = (_2622 < _2632);
                              bool _2634 = _2630 && _2633;
                              if (_2634) {
                                float _2636 = _2621 - _2623;
                                float _2637 = _2636 * 0.9030900001525879f;
                                float _2638 = _2631 - _2623;
                                float _2639 = _2638 * 0.3010300099849701f;
                                float _2640 = _2637 / _2639;
                                int _2641 = int(_2640);
                                float _2642 = float((int)(_2641));
                                float _2643 = _2640 - _2642;
                                float _2645 = _15[_2641];
                                int _2646 = _2641 + 1;
                                float _2648 = _15[_2646];
                                int _2649 = _2641 + 2;
                                float _2651 = _15[_2649];
                                float _2652 = _2643 * _2643;
                                float _2653 = _2645 * 0.5f;
                                float _2654 = mad(_2648, -1.0f, _2653);
                                float _2655 = mad(_2651, 0.5f, _2654);
                                float _2656 = _2648 - _2645;
                                float _2657 = mad(_2648, 0.5f, _2653);
                                float _2658 = dot(float3(_2652, _2643, 1.0f), float3(_2655, _2656, _2657));
                                _2693 = _2658;
                              } else {
                                bool _2660 = !(_2622 >= _2632);
                                do {
                                  if (!_2660) {
                                    float _2662 = log2(cb0_008z);
                                    float _2663 = _2662 * 0.3010300099849701f;
                                    bool _2664 = (_2622 < _2663);
                                    if (_2664) {
                                      float _2666 = _2621 - _2631;
                                      float _2667 = _2666 * 0.9030900001525879f;
                                      float _2668 = _2662 - _2631;
                                      float _2669 = _2668 * 0.3010300099849701f;
                                      float _2670 = _2667 / _2669;
                                      int _2671 = int(_2670);
                                      float _2672 = float((int)(_2671));
                                      float _2673 = _2670 - _2672;
                                      float _2675 = _16[_2671];
                                      int _2676 = _2671 + 1;
                                      float _2678 = _16[_2676];
                                      int _2679 = _2671 + 2;
                                      float _2681 = _16[_2679];
                                      float _2682 = _2673 * _2673;
                                      float _2683 = _2675 * 0.5f;
                                      float _2684 = mad(_2678, -1.0f, _2683);
                                      float _2685 = mad(_2681, 0.5f, _2684);
                                      float _2686 = _2678 - _2675;
                                      float _2687 = mad(_2678, 0.5f, _2683);
                                      float _2688 = dot(float3(_2682, _2673, 1.0f), float3(_2685, _2686, _2687));
                                      _2693 = _2688;
                                      break;
                                    }
                                  }
                                  float _2690 = log2(cb0_008w);
                                  float _2691 = _2690 * 0.3010300099849701f;
                                  _2693 = _2691;
                                } while (false);
                              }
                            }
                            float _2694 = _2693 * 3.321928024291992f;
                            float _2695 = exp2(_2694);
                            _9[0] = cb0_010x;
                            _9[1] = cb0_010y;
                            _9[2] = cb0_010z;
                            _9[3] = cb0_010w;
                            _9[4] = cb0_012x;
                            _9[5] = cb0_012x;
                            _10[0] = cb0_011x;
                            _10[1] = cb0_011y;
                            _10[2] = cb0_011z;
                            _10[3] = cb0_011w;
                            _10[4] = cb0_012y;
                            _10[5] = cb0_012y;
                            float _2708 = max(_2606, 1.000000013351432e-10f);
                            float _2709 = log2(_2708);
                            float _2710 = _2709 * 0.3010300099849701f;
                            bool _2711 = !(_2710 <= _2624);
                            do {
                              if (!_2711) {
                                float _2713 = log2(cb0_008y);
                                float _2714 = _2713 * 0.3010300099849701f;
                                _2779 = _2714;
                              } else {
                                bool _2716 = (_2710 > _2624);
                                float _2717 = log2(cb0_009x);
                                float _2718 = _2717 * 0.3010300099849701f;
                                bool _2719 = (_2710 < _2718);
                                bool _2720 = _2716 && _2719;
                                if (_2720) {
                                  float _2722 = _2709 - _2623;
                                  float _2723 = _2722 * 0.9030900001525879f;
                                  float _2724 = _2717 - _2623;
                                  float _2725 = _2724 * 0.3010300099849701f;
                                  float _2726 = _2723 / _2725;
                                  int _2727 = int(_2726);
                                  float _2728 = float((int)(_2727));
                                  float _2729 = _2726 - _2728;
                                  float _2731 = _9[_2727];
                                  int _2732 = _2727 + 1;
                                  float _2734 = _9[_2732];
                                  int _2735 = _2727 + 2;
                                  float _2737 = _9[_2735];
                                  float _2738 = _2729 * _2729;
                                  float _2739 = _2731 * 0.5f;
                                  float _2740 = mad(_2734, -1.0f, _2739);
                                  float _2741 = mad(_2737, 0.5f, _2740);
                                  float _2742 = _2734 - _2731;
                                  float _2743 = mad(_2734, 0.5f, _2739);
                                  float _2744 = dot(float3(_2738, _2729, 1.0f), float3(_2741, _2742, _2743));
                                  _2779 = _2744;
                                } else {
                                  bool _2746 = !(_2710 >= _2718);
                                  do {
                                    if (!_2746) {
                                      float _2748 = log2(cb0_008z);
                                      float _2749 = _2748 * 0.3010300099849701f;
                                      bool _2750 = (_2710 < _2749);
                                      if (_2750) {
                                        float _2752 = _2709 - _2717;
                                        float _2753 = _2752 * 0.9030900001525879f;
                                        float _2754 = _2748 - _2717;
                                        float _2755 = _2754 * 0.3010300099849701f;
                                        float _2756 = _2753 / _2755;
                                        int _2757 = int(_2756);
                                        float _2758 = float((int)(_2757));
                                        float _2759 = _2756 - _2758;
                                        float _2761 = _10[_2757];
                                        int _2762 = _2757 + 1;
                                        float _2764 = _10[_2762];
                                        int _2765 = _2757 + 2;
                                        float _2767 = _10[_2765];
                                        float _2768 = _2759 * _2759;
                                        float _2769 = _2761 * 0.5f;
                                        float _2770 = mad(_2764, -1.0f, _2769);
                                        float _2771 = mad(_2767, 0.5f, _2770);
                                        float _2772 = _2764 - _2761;
                                        float _2773 = mad(_2764, 0.5f, _2769);
                                        float _2774 = dot(float3(_2768, _2759, 1.0f), float3(_2771, _2772, _2773));
                                        _2779 = _2774;
                                        break;
                                      }
                                    }
                                    float _2776 = log2(cb0_008w);
                                    float _2777 = _2776 * 0.3010300099849701f;
                                    _2779 = _2777;
                                  } while (false);
                                }
                              }
                              float _2780 = _2779 * 3.321928024291992f;
                              float _2781 = exp2(_2780);
                              _13[0] = cb0_010x;
                              _13[1] = cb0_010y;
                              _13[2] = cb0_010z;
                              _13[3] = cb0_010w;
                              _13[4] = cb0_012x;
                              _13[5] = cb0_012x;
                              _14[0] = cb0_011x;
                              _14[1] = cb0_011y;
                              _14[2] = cb0_011z;
                              _14[3] = cb0_011w;
                              _14[4] = cb0_012y;
                              _14[5] = cb0_012y;
                              float _2794 = max(_2607, 1.000000013351432e-10f);
                              float _2795 = log2(_2794);
                              float _2796 = _2795 * 0.3010300099849701f;
                              bool _2797 = !(_2796 <= _2624);
                              do {
                                if (!_2797) {
                                  float _2799 = log2(cb0_008y);
                                  float _2800 = _2799 * 0.3010300099849701f;
                                  _2865 = _2800;
                                } else {
                                  bool _2802 = (_2796 > _2624);
                                  float _2803 = log2(cb0_009x);
                                  float _2804 = _2803 * 0.3010300099849701f;
                                  bool _2805 = (_2796 < _2804);
                                  bool _2806 = _2802 && _2805;
                                  if (_2806) {
                                    float _2808 = _2795 - _2623;
                                    float _2809 = _2808 * 0.9030900001525879f;
                                    float _2810 = _2803 - _2623;
                                    float _2811 = _2810 * 0.3010300099849701f;
                                    float _2812 = _2809 / _2811;
                                    int _2813 = int(_2812);
                                    float _2814 = float((int)(_2813));
                                    float _2815 = _2812 - _2814;
                                    float _2817 = _13[_2813];
                                    int _2818 = _2813 + 1;
                                    float _2820 = _13[_2818];
                                    int _2821 = _2813 + 2;
                                    float _2823 = _13[_2821];
                                    float _2824 = _2815 * _2815;
                                    float _2825 = _2817 * 0.5f;
                                    float _2826 = mad(_2820, -1.0f, _2825);
                                    float _2827 = mad(_2823, 0.5f, _2826);
                                    float _2828 = _2820 - _2817;
                                    float _2829 = mad(_2820, 0.5f, _2825);
                                    float _2830 = dot(float3(_2824, _2815, 1.0f), float3(_2827, _2828, _2829));
                                    _2865 = _2830;
                                  } else {
                                    bool _2832 = !(_2796 >= _2804);
                                    do {
                                      if (!_2832) {
                                        float _2834 = log2(cb0_008z);
                                        float _2835 = _2834 * 0.3010300099849701f;
                                        bool _2836 = (_2796 < _2835);
                                        if (_2836) {
                                          float _2838 = _2795 - _2803;
                                          float _2839 = _2838 * 0.9030900001525879f;
                                          float _2840 = _2834 - _2803;
                                          float _2841 = _2840 * 0.3010300099849701f;
                                          float _2842 = _2839 / _2841;
                                          int _2843 = int(_2842);
                                          float _2844 = float((int)(_2843));
                                          float _2845 = _2842 - _2844;
                                          float _2847 = _14[_2843];
                                          int _2848 = _2843 + 1;
                                          float _2850 = _14[_2848];
                                          int _2851 = _2843 + 2;
                                          float _2853 = _14[_2851];
                                          float _2854 = _2845 * _2845;
                                          float _2855 = _2847 * 0.5f;
                                          float _2856 = mad(_2850, -1.0f, _2855);
                                          float _2857 = mad(_2853, 0.5f, _2856);
                                          float _2858 = _2850 - _2847;
                                          float _2859 = mad(_2850, 0.5f, _2855);
                                          float _2860 = dot(float3(_2854, _2845, 1.0f), float3(_2857, _2858, _2859));
                                          _2865 = _2860;
                                          break;
                                        }
                                      }
                                      float _2862 = log2(cb0_008w);
                                      float _2863 = _2862 * 0.3010300099849701f;
                                      _2865 = _2863;
                                    } while (false);
                                  }
                                }
                                float _2866 = _2865 * 3.321928024291992f;
                                float _2867 = exp2(_2866);
                                float _2868 = _2695 - cb0_008y;
                                float _2869 = cb0_008w - cb0_008y;
                                float _2870 = _2868 / _2869;
                                float _2871 = _2781 - cb0_008y;
                                float _2872 = _2871 / _2869;
                                float _2873 = _2867 - cb0_008y;
                                float _2874 = _2873 / _2869;
                                float _2875 = _2870 * 0.6624541878700256f;
                                float _2876 = mad(0.13400420546531677f, _2872, _2875);
                                float _2877 = mad(0.15618768334388733f, _2874, _2876);
                                float _2878 = _2870 * 0.2722287178039551f;
                                float _2879 = mad(0.6740817427635193f, _2872, _2878);
                                float _2880 = mad(0.053689517080783844f, _2874, _2879);
                                float _2881 = _2870 * -0.005574649665504694f;
                                float _2882 = mad(0.00406073359772563f, _2872, _2881);
                                float _2883 = mad(1.0103391408920288f, _2874, _2882);
                                float _2884 = _2877 * 1.6410233974456787f;
                                float _2885 = mad(-0.32480329275131226f, _2880, _2884);
                                float _2886 = mad(-0.23642469942569733f, _2883, _2885);
                                float _2887 = _2877 * -0.663662850856781f;
                                float _2888 = mad(1.6153316497802734f, _2880, _2887);
                                float _2889 = mad(0.016756348311901093f, _2883, _2888);
                                float _2890 = _2877 * 0.011721894145011902f;
                                float _2891 = mad(-0.008284442126750946f, _2880, _2890);
                                float _2892 = mad(0.9883948564529419f, _2883, _2891);
                                float _2893 = max(_2886, 0.0f);
                                float _2894 = max(_2889, 0.0f);
                                float _2895 = max(_2892, 0.0f);
                                float _2896 = min(_2893, 1.0f);
                                float _2897 = min(_2894, 1.0f);
                                float _2898 = min(_2895, 1.0f);
                                float _2899 = _2896 * 0.6624541878700256f;
                                float _2900 = mad(0.13400420546531677f, _2897, _2899);
                                float _2901 = mad(0.15618768334388733f, _2898, _2900);
                                float _2902 = _2896 * 0.2722287178039551f;
                                float _2903 = mad(0.6740817427635193f, _2897, _2902);
                                float _2904 = mad(0.053689517080783844f, _2898, _2903);
                                float _2905 = _2896 * -0.005574649665504694f;
                                float _2906 = mad(0.00406073359772563f, _2897, _2905);
                                float _2907 = mad(1.0103391408920288f, _2898, _2906);
                                float _2908 = _2901 * 1.6410233974456787f;
                                float _2909 = mad(-0.32480329275131226f, _2904, _2908);
                                float _2910 = mad(-0.23642469942569733f, _2907, _2909);
                                float _2911 = _2901 * -0.663662850856781f;
                                float _2912 = mad(1.6153316497802734f, _2904, _2911);
                                float _2913 = mad(0.016756348311901093f, _2907, _2912);
                                float _2914 = _2901 * 0.011721894145011902f;
                                float _2915 = mad(-0.008284442126750946f, _2904, _2914);
                                float _2916 = mad(0.9883948564529419f, _2907, _2915);
                                float _2917 = max(_2910, 0.0f);
                                float _2918 = max(_2913, 0.0f);
                                float _2919 = max(_2916, 0.0f);
                                float _2920 = min(_2917, 65535.0f);
                                float _2921 = min(_2918, 65535.0f);
                                float _2922 = min(_2919, 65535.0f);
                                float _2923 = _2920 * cb0_008w;
                                float _2924 = _2921 * cb0_008w;
                                float _2925 = _2922 * cb0_008w;
                                float _2926 = max(_2923, 0.0f);
                                float _2927 = max(_2924, 0.0f);
                                float _2928 = max(_2925, 0.0f);
                                float _2929 = min(_2926, 65535.0f);
                                float _2930 = min(_2927, 65535.0f);
                                float _2931 = min(_2928, 65535.0f);
                                bool _2932 = (cb0_041w == 6);
                                do {
                                  if (!_2932) {
                                    float _2934 = _2929 * _61;
                                    float _2935 = mad(_62, _2930, _2934);
                                    float _2936 = mad(_63, _2931, _2935);
                                    float _2937 = _2929 * _64;
                                    float _2938 = mad(_65, _2930, _2937);
                                    float _2939 = mad(_66, _2931, _2938);
                                    float _2940 = _2929 * _67;
                                    float _2941 = mad(_68, _2930, _2940);
                                    float _2942 = mad(_69, _2931, _2941);
                                    _2944 = _2936;
                                    _2945 = _2939;
                                    _2946 = _2942;
                                  } else {
                                    _2944 = _2929;
                                    _2945 = _2930;
                                    _2946 = _2931;
                                  }
                                  float _2947 = _2944 * 9.999999747378752e-05f;
                                  float _2948 = _2945 * 9.999999747378752e-05f;
                                  float _2949 = _2946 * 9.999999747378752e-05f;
                                  float _2950 = log2(_2947);
                                  float _2951 = log2(_2948);
                                  float _2952 = log2(_2949);
                                  float _2953 = _2950 * 0.1593017578125f;
                                  float _2954 = _2951 * 0.1593017578125f;
                                  float _2955 = _2952 * 0.1593017578125f;
                                  float _2956 = exp2(_2953);
                                  float _2957 = exp2(_2954);
                                  float _2958 = exp2(_2955);
                                  float _2959 = _2956 * 18.8515625f;
                                  float _2960 = _2957 * 18.8515625f;
                                  float _2961 = _2958 * 18.8515625f;
                                  float _2962 = _2959 + 0.8359375f;
                                  float _2963 = _2960 + 0.8359375f;
                                  float _2964 = _2961 + 0.8359375f;
                                  float _2965 = _2956 * 18.6875f;
                                  float _2966 = _2957 * 18.6875f;
                                  float _2967 = _2958 * 18.6875f;
                                  float _2968 = _2965 + 1.0f;
                                  float _2969 = _2966 + 1.0f;
                                  float _2970 = _2967 + 1.0f;
                                  float _2971 = 1.0f / _2968;
                                  float _2972 = 1.0f / _2969;
                                  float _2973 = 1.0f / _2970;
                                  float _2974 = _2971 * _2962;
                                  float _2975 = _2972 * _2963;
                                  float _2976 = _2973 * _2964;
                                  float _2977 = log2(_2974);
                                  float _2978 = log2(_2975);
                                  float _2979 = log2(_2976);
                                  float _2980 = _2977 * 78.84375f;
                                  float _2981 = _2978 * 78.84375f;
                                  float _2982 = _2979 * 78.84375f;
                                  float _2983 = exp2(_2980);
                                  float _2984 = exp2(_2981);
                                  float _2985 = exp2(_2982);
                                  _3123 = _2983;
                                  _3124 = _2984;
                                  _3125 = _2985;
                                } while (false);
                              } while (false);
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } while (false);
          } while (false);
        } else {
          bool _2987 = (cb0_041w == 7);
          if (_2987) {
            float _3001 = (WorkingColorSpace_128[0].x) * _1228;
            float _3002 = mad((WorkingColorSpace_128[0].y), _1229, _3001);
            float _3003 = mad((WorkingColorSpace_128[0].z), _1230, _3002);
            float _3004 = (WorkingColorSpace_128[1].x) * _1228;
            float _3005 = mad((WorkingColorSpace_128[1].y), _1229, _3004);
            float _3006 = mad((WorkingColorSpace_128[1].z), _1230, _3005);
            float _3007 = (WorkingColorSpace_128[2].x) * _1228;
            float _3008 = mad((WorkingColorSpace_128[2].y), _1229, _3007);
            float _3009 = mad((WorkingColorSpace_128[2].z), _1230, _3008);
            float _3010 = _3003 * _61;
            float _3011 = mad(_62, _3006, _3010);
            float _3012 = mad(_63, _3009, _3011);
            float _3013 = _3003 * _64;
            float _3014 = mad(_65, _3006, _3013);
            float _3015 = mad(_66, _3009, _3014);
            float _3016 = _3003 * _67;
            float _3017 = mad(_68, _3006, _3016);
            float _3018 = mad(_69, _3009, _3017);
            float _3019 = _3012 * 9.999999747378752e-05f;
            float _3020 = _3015 * 9.999999747378752e-05f;
            float _3021 = _3018 * 9.999999747378752e-05f;
            float _3022 = log2(_3019);
            float _3023 = log2(_3020);
            float _3024 = log2(_3021);
            float _3025 = _3022 * 0.1593017578125f;
            float _3026 = _3023 * 0.1593017578125f;
            float _3027 = _3024 * 0.1593017578125f;
            float _3028 = exp2(_3025);
            float _3029 = exp2(_3026);
            float _3030 = exp2(_3027);
            float _3031 = _3028 * 18.8515625f;
            float _3032 = _3029 * 18.8515625f;
            float _3033 = _3030 * 18.8515625f;
            float _3034 = _3031 + 0.8359375f;
            float _3035 = _3032 + 0.8359375f;
            float _3036 = _3033 + 0.8359375f;
            float _3037 = _3028 * 18.6875f;
            float _3038 = _3029 * 18.6875f;
            float _3039 = _3030 * 18.6875f;
            float _3040 = _3037 + 1.0f;
            float _3041 = _3038 + 1.0f;
            float _3042 = _3039 + 1.0f;
            float _3043 = 1.0f / _3040;
            float _3044 = 1.0f / _3041;
            float _3045 = 1.0f / _3042;
            float _3046 = _3043 * _3034;
            float _3047 = _3044 * _3035;
            float _3048 = _3045 * _3036;
            float _3049 = log2(_3046);
            float _3050 = log2(_3047);
            float _3051 = log2(_3048);
            float _3052 = _3049 * 78.84375f;
            float _3053 = _3050 * 78.84375f;
            float _3054 = _3051 * 78.84375f;
            float _3055 = exp2(_3052);
            float _3056 = exp2(_3053);
            float _3057 = exp2(_3054);
            _3123 = _3055;
            _3124 = _3056;
            _3125 = _3057;
          } else {
            bool _3059 = (cb0_041w == 8);
            if (!_3059) {
              bool _3061 = (cb0_041w == 9);
              if (_3061) {
                float _3075 = (WorkingColorSpace_128[0].x) * _1216;
                float _3076 = mad((WorkingColorSpace_128[0].y), _1217, _3075);
                float _3077 = mad((WorkingColorSpace_128[0].z), _1218, _3076);
                float _3078 = (WorkingColorSpace_128[1].x) * _1216;
                float _3079 = mad((WorkingColorSpace_128[1].y), _1217, _3078);
                float _3080 = mad((WorkingColorSpace_128[1].z), _1218, _3079);
                float _3081 = (WorkingColorSpace_128[2].x) * _1216;
                float _3082 = mad((WorkingColorSpace_128[2].y), _1217, _3081);
                float _3083 = mad((WorkingColorSpace_128[2].z), _1218, _3082);
                float _3084 = _3077 * _61;
                float _3085 = mad(_62, _3080, _3084);
                float _3086 = mad(_63, _3083, _3085);
                float _3087 = _3077 * _64;
                float _3088 = mad(_65, _3080, _3087);
                float _3089 = mad(_66, _3083, _3088);
                float _3090 = _3077 * _67;
                float _3091 = mad(_68, _3080, _3090);
                float _3092 = mad(_69, _3083, _3091);
                _3123 = _3086;
                _3124 = _3089;
                _3125 = _3092;
              } else {
                float _3094 = (WorkingColorSpace_128[0].x) * _1316;
                float _3095 = mad((WorkingColorSpace_128[0].y), _1317, _3094);
                float _3096 = mad((WorkingColorSpace_128[0].z), _1318, _3095);
                float _3097 = (WorkingColorSpace_128[1].x) * _1316;
                float _3098 = mad((WorkingColorSpace_128[1].y), _1317, _3097);
                float _3099 = mad((WorkingColorSpace_128[1].z), _1318, _3098);
                float _3100 = (WorkingColorSpace_128[2].x) * _1316;
                float _3101 = mad((WorkingColorSpace_128[2].y), _1317, _3100);
                float _3102 = mad((WorkingColorSpace_128[2].z), _1318, _3101);
                float _3103 = _3096 * _61;
                float _3104 = mad(_62, _3099, _3103);
                float _3105 = mad(_63, _3102, _3104);
                float _3106 = _3096 * _64;
                float _3107 = mad(_65, _3099, _3106);
                float _3108 = mad(_66, _3102, _3107);
                float _3109 = _3096 * _67;
                float _3110 = mad(_68, _3099, _3109);
                float _3111 = mad(_69, _3102, _3110);
                float _3113 = log2(_3105);
                float _3114 = log2(_3108);
                float _3115 = log2(_3111);
                float _3116 = _3113 * cb0_041z;
                float _3117 = _3114 * cb0_041z;
                float _3118 = _3115 * cb0_041z;
                float _3119 = exp2(_3116);
                float _3120 = exp2(_3117);
                float _3121 = exp2(_3118);
                _3123 = _3119;
                _3124 = _3120;
                _3125 = _3121;
              }
            } else {
              _3123 = _1228;
              _3124 = _1229;
              _3125 = _1230;
            }
          }
        }
      }
    }
  }
  float _3126 = _3123 * 0.9523810148239136f;
  float _3127 = _3124 * 0.9523810148239136f;
  float _3128 = _3125 * 0.9523810148239136f;
  u0[int3((uint)(SV_DispatchThreadID.x), (uint)(SV_DispatchThreadID.y), (uint)(SV_DispatchThreadID.z))] = float4(_3126, _3127, _3128, 0.0f);
}

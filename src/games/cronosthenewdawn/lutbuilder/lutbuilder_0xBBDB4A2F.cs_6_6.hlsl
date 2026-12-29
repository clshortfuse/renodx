// Cronos: The New Dawn (buildid 27089355), PostProcessCombineLUTs without grading LUTs: generic OutputDevice, used in HDR.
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
  float4 WorkingColorSpace_000[4] : packoffset(c000.x);  // WorkingColorSpace.ToXYZ
  float4 WorkingColorSpace_064[4] : packoffset(c004.x);  // WorkingColorSpace.FromXYZ
  float4 WorkingColorSpace_128[4] : packoffset(c008.x);  // WorkingColorSpace.ToAP1
  float4 WorkingColorSpace_192[4] : packoffset(c012.x);  // WorkingColorSpace.FromAP1
  float4 WorkingColorSpace_256[4] : packoffset(c016.x);  // WorkingColorSpace.ToAP0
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
  float _652;
  float _685;
  float _699;
  float _763;
  float _1007;
  float _1008;
  float _1009;
  float _1025;
  float _1026;
  float _1027;
  float _1063;
  float _1064;
  float _1065;
  float _1105;
  float _1106;
  float _1107;
  float _1118;
  float _1129;
  float _1252;
  float _1253;
  float _1254;
  float _1270;
  float _1271;
  float _1272;
  float _1308;
  float _1309;
  float _1310;
  float _1375;
  float _1390;
  float _1405;
  float _1413;
  float _1414;
  float _1415;
  float _1482;
  float _1515;
  float _1529;
  float _1568;
  float _1690;
  float _1776;
  float _1850;
  float _1929;
  float _1930;
  float _1931;
  float _2004;
  float _2005;
  float _2006;
  float _2021;
  float _2022;
  float _2023;
  float _2058;
  float _2059;
  float _2060;
  float _2125;
  float _2140;
  float _2155;
  float _2163;
  float _2164;
  float _2165;
  float _2232;
  float _2265;
  float _2279;
  float _2318;
  float _2440;
  float _2526;
  float _2612;
  float _2691;
  float _2692;
  float _2693;
  float _2870;
  float _2871;
  float _2872;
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
  float _142 = (WorkingColorSpace_128[0].x) * _127;
  float _143 = mad((WorkingColorSpace_128[0].y), _128, _142);
  float _144 = mad((WorkingColorSpace_128[0].z), _129, _143);
  float _145 = (WorkingColorSpace_128[1].x) * _127;
  float _146 = mad((WorkingColorSpace_128[1].y), _128, _145);
  float _147 = mad((WorkingColorSpace_128[1].z), _129, _146);
  float _148 = (WorkingColorSpace_128[2].x) * _127;
  float _149 = mad((WorkingColorSpace_128[2].y), _128, _148);
  float _150 = mad((WorkingColorSpace_128[2].z), _129, _149);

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
    if (unrealengine::lutbuilder::TryApplyCustomLUTBuilder(float3(_144, _147, _150), custom_config, output)) {
      u0[SV_DispatchThreadID] = output;
      return;
    }
  }

  float _151 = dot(float3(_144, _147, _150), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _152 = _144 / _151;
  float _153 = _147 / _151;
  float _154 = _150 / _151;
  float _155 = _152 + -1.0f;
  float _156 = _153 + -1.0f;
  float _157 = _154 + -1.0f;
  float _158 = dot(float3(_155, _156, _157), float3(_155, _156, _157));
  float _159 = _158 * -4.0f;
  float _160 = exp2(_159);
  float _161 = 1.0f - _160;
  float _164 = _151 * _151;
  float _165 = _164 * -4.0f;
  float _166 = _165 * cb0_037w;
  float _167 = exp2(_166);
  float _168 = 1.0f - _167;
  float _169 = _168 * _161;
  float _170 = _144 * 1.3704125881195068f;
  float _171 = mad(-0.3292922377586365f, _147, _170);
  float _172 = mad(-0.06368321925401688f, _150, _171);
  float _173 = _144 * -0.08343357592821121f;
  float _174 = mad(1.0970927476882935f, _147, _173);
  float _175 = mad(-0.010861365124583244f, _150, _174);
  float _176 = _144 * -0.02579331398010254f;
  float _177 = mad(-0.09862580895423889f, _147, _176);
  float _178 = mad(1.2036951780319214f, _150, _177);
  float _179 = _172 - _144;
  float _180 = _175 - _147;
  float _181 = _178 - _150;
  float _182 = _179 * _169;
  float _183 = _180 * _169;
  float _184 = _181 * _169;
  float _185 = _182 + _144;
  float _186 = _183 + _147;
  float _187 = _184 + _150;
  float _188 = dot(float3(_185, _186, _187), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _199 = cb0_020x + cb0_025x;
  float _200 = cb0_020y + cb0_025y;
  float _201 = cb0_020z + cb0_025z;
  float _202 = cb0_020w + cb0_025w;
  float _213 = cb0_019x * cb0_024x;
  float _214 = cb0_019y * cb0_024y;
  float _215 = cb0_019z * cb0_024z;
  float _216 = cb0_019w * cb0_024w;
  float _227 = cb0_018x * cb0_023x;
  float _228 = cb0_018y * cb0_023y;
  float _229 = cb0_018z * cb0_023z;
  float _230 = cb0_018w * cb0_023w;
  float _241 = cb0_017x * cb0_022x;
  float _242 = cb0_017y * cb0_022y;
  float _243 = cb0_017z * cb0_022z;
  float _244 = cb0_017w * cb0_022w;
  float _255 = cb0_016x * cb0_021x;
  float _256 = cb0_016y * cb0_021y;
  float _257 = cb0_016z * cb0_021z;
  float _258 = cb0_016w * cb0_021w;
  float _259 = _255 * _258;
  float _260 = _256 * _258;
  float _261 = _257 * _258;
  float _262 = _185 - _188;
  float _263 = _186 - _188;
  float _264 = _187 - _188;
  float _265 = _259 * _262;
  float _266 = _260 * _263;
  float _267 = _261 * _264;
  float _268 = _265 + _188;
  float _269 = _266 + _188;
  float _270 = _267 + _188;
  float _271 = max(0.0f, _268);
  float _272 = max(0.0f, _269);
  float _273 = max(0.0f, _270);
  float _274 = _241 * _244;
  float _275 = _242 * _244;
  float _276 = _243 * _244;
  float _277 = _271 * 5.55555534362793f;
  float _278 = _272 * 5.55555534362793f;
  float _279 = _273 * 5.55555534362793f;
  float _280 = log2(_277);
  float _281 = log2(_278);
  float _282 = log2(_279);
  float _283 = _274 * _280;
  float _284 = _275 * _281;
  float _285 = _276 * _282;
  float _286 = exp2(_283);
  float _287 = exp2(_284);
  float _288 = exp2(_285);
  float _289 = _286 * 0.18000000715255737f;
  float _290 = _287 * 0.18000000715255737f;
  float _291 = _288 * 0.18000000715255737f;
  float _292 = _227 * _230;
  float _293 = _228 * _230;
  float _294 = _229 * _230;
  float _295 = 1.0f / _292;
  float _296 = 1.0f / _293;
  float _297 = 1.0f / _294;
  float _298 = log2(_289);
  float _299 = log2(_290);
  float _300 = log2(_291);
  float _301 = _298 * _295;
  float _302 = _299 * _296;
  float _303 = _300 * _297;
  float _304 = exp2(_301);
  float _305 = exp2(_302);
  float _306 = exp2(_303);
  float _307 = _213 * _216;
  float _308 = _214 * _216;
  float _309 = _215 * _216;
  float _310 = _307 * _304;
  float _311 = _308 * _305;
  float _312 = _309 * _306;
  float _313 = _199 + _202;
  float _314 = _200 + _202;
  float _315 = _201 + _202;
  float _316 = _313 + _310;
  float _317 = _314 + _311;
  float _318 = _315 + _312;
  float _320 = _188 / cb0_036w;
  float _321 = saturate(_320);
  float _322 = _321 * 2.0f;
  float _323 = 3.0f - _322;
  float _324 = _321 * _321;
  float _325 = _324 * _323;
  float _326 = 1.0f - _325;
  float _332 = cb0_020x + cb0_035x;
  float _333 = cb0_020y + cb0_035y;
  float _334 = cb0_020z + cb0_035z;
  float _335 = cb0_020w + cb0_035w;
  float _341 = cb0_019x * cb0_034x;
  float _342 = cb0_019y * cb0_034y;
  float _343 = cb0_019z * cb0_034z;
  float _344 = cb0_019w * cb0_034w;
  float _350 = cb0_018x * cb0_033x;
  float _351 = cb0_018y * cb0_033y;
  float _352 = cb0_018z * cb0_033z;
  float _353 = cb0_018w * cb0_033w;
  float _359 = cb0_017x * cb0_032x;
  float _360 = cb0_017y * cb0_032y;
  float _361 = cb0_017z * cb0_032z;
  float _362 = cb0_017w * cb0_032w;
  float _368 = cb0_016x * cb0_031x;
  float _369 = cb0_016y * cb0_031y;
  float _370 = cb0_016z * cb0_031z;
  float _371 = cb0_016w * cb0_031w;
  float _372 = _368 * _371;
  float _373 = _369 * _371;
  float _374 = _370 * _371;
  float _375 = _372 * _262;
  float _376 = _373 * _263;
  float _377 = _374 * _264;
  float _378 = _375 + _188;
  float _379 = _376 + _188;
  float _380 = _377 + _188;
  float _381 = max(0.0f, _378);
  float _382 = max(0.0f, _379);
  float _383 = max(0.0f, _380);
  float _384 = _359 * _362;
  float _385 = _360 * _362;
  float _386 = _361 * _362;
  float _387 = _381 * 5.55555534362793f;
  float _388 = _382 * 5.55555534362793f;
  float _389 = _383 * 5.55555534362793f;
  float _390 = log2(_387);
  float _391 = log2(_388);
  float _392 = log2(_389);
  float _393 = _384 * _390;
  float _394 = _385 * _391;
  float _395 = _386 * _392;
  float _396 = exp2(_393);
  float _397 = exp2(_394);
  float _398 = exp2(_395);
  float _399 = _396 * 0.18000000715255737f;
  float _400 = _397 * 0.18000000715255737f;
  float _401 = _398 * 0.18000000715255737f;
  float _402 = _350 * _353;
  float _403 = _351 * _353;
  float _404 = _352 * _353;
  float _405 = 1.0f / _402;
  float _406 = 1.0f / _403;
  float _407 = 1.0f / _404;
  float _408 = log2(_399);
  float _409 = log2(_400);
  float _410 = log2(_401);
  float _411 = _408 * _405;
  float _412 = _409 * _406;
  float _413 = _410 * _407;
  float _414 = exp2(_411);
  float _415 = exp2(_412);
  float _416 = exp2(_413);
  float _417 = _341 * _344;
  float _418 = _342 * _344;
  float _419 = _343 * _344;
  float _420 = _417 * _414;
  float _421 = _418 * _415;
  float _422 = _419 * _416;
  float _423 = _332 + _335;
  float _424 = _333 + _335;
  float _425 = _334 + _335;
  float _426 = _423 + _420;
  float _427 = _424 + _421;
  float _428 = _425 + _422;
  float _431 = cb0_037y - cb0_037x;
  float _432 = _188 - cb0_037x;
  float _433 = _432 / _431;
  float _434 = saturate(_433);
  float _435 = _434 * 2.0f;
  float _436 = 3.0f - _435;
  float _437 = _434 * _434;
  float _438 = _437 * _436;
  float _444 = cb0_020x + cb0_030x;
  float _445 = cb0_020y + cb0_030y;
  float _446 = cb0_020z + cb0_030z;
  float _447 = cb0_020w + cb0_030w;
  float _453 = cb0_019x * cb0_029x;
  float _454 = cb0_019y * cb0_029y;
  float _455 = cb0_019z * cb0_029z;
  float _456 = cb0_019w * cb0_029w;
  float _462 = cb0_018x * cb0_028x;
  float _463 = cb0_018y * cb0_028y;
  float _464 = cb0_018z * cb0_028z;
  float _465 = cb0_018w * cb0_028w;
  float _471 = cb0_017x * cb0_027x;
  float _472 = cb0_017y * cb0_027y;
  float _473 = cb0_017z * cb0_027z;
  float _474 = cb0_017w * cb0_027w;
  float _480 = cb0_016x * cb0_026x;
  float _481 = cb0_016y * cb0_026y;
  float _482 = cb0_016z * cb0_026z;
  float _483 = cb0_016w * cb0_026w;
  float _484 = _480 * _483;
  float _485 = _481 * _483;
  float _486 = _482 * _483;
  float _487 = _484 * _262;
  float _488 = _485 * _263;
  float _489 = _486 * _264;
  float _490 = _487 + _188;
  float _491 = _488 + _188;
  float _492 = _489 + _188;
  float _493 = max(0.0f, _490);
  float _494 = max(0.0f, _491);
  float _495 = max(0.0f, _492);
  float _496 = _471 * _474;
  float _497 = _472 * _474;
  float _498 = _473 * _474;
  float _499 = _493 * 5.55555534362793f;
  float _500 = _494 * 5.55555534362793f;
  float _501 = _495 * 5.55555534362793f;
  float _502 = log2(_499);
  float _503 = log2(_500);
  float _504 = log2(_501);
  float _505 = _496 * _502;
  float _506 = _497 * _503;
  float _507 = _498 * _504;
  float _508 = exp2(_505);
  float _509 = exp2(_506);
  float _510 = exp2(_507);
  float _511 = _508 * 0.18000000715255737f;
  float _512 = _509 * 0.18000000715255737f;
  float _513 = _510 * 0.18000000715255737f;
  float _514 = _462 * _465;
  float _515 = _463 * _465;
  float _516 = _464 * _465;
  float _517 = 1.0f / _514;
  float _518 = 1.0f / _515;
  float _519 = 1.0f / _516;
  float _520 = log2(_511);
  float _521 = log2(_512);
  float _522 = log2(_513);
  float _523 = _520 * _517;
  float _524 = _521 * _518;
  float _525 = _522 * _519;
  float _526 = exp2(_523);
  float _527 = exp2(_524);
  float _528 = exp2(_525);
  float _529 = _453 * _456;
  float _530 = _454 * _456;
  float _531 = _455 * _456;
  float _532 = _529 * _526;
  float _533 = _530 * _527;
  float _534 = _531 * _528;
  float _535 = _444 + _447;
  float _536 = _445 + _447;
  float _537 = _446 + _447;
  float _538 = _535 + _532;
  float _539 = _536 + _533;
  float _540 = _537 + _534;
  float _541 = _325 - _438;
  float _542 = _326 * _316;
  float _543 = _326 * _317;
  float _544 = _326 * _318;
  float _545 = _538 * _541;
  float _546 = _539 * _541;
  float _547 = _540 * _541;
  float _548 = _438 * _426;
  float _549 = _438 * _427;
  float _550 = _438 * _428;
  float _551 = _548 + _542;
  float _552 = _551 + _545;
  float _553 = _549 + _543;
  float _554 = _553 + _546;
  float _555 = _550 + _544;
  float _556 = _555 + _547;
  float _569 = _552 * (WorkingColorSpace_192[0].x);
  float _570 = mad((WorkingColorSpace_192[0].y), _554, _569);
  float _571 = mad((WorkingColorSpace_192[0].z), _556, _570);
  float _572 = (WorkingColorSpace_192[1].x) * _552;
  float _573 = mad((WorkingColorSpace_192[1].y), _554, _572);
  float _574 = mad((WorkingColorSpace_192[1].z), _556, _573);
  float _575 = (WorkingColorSpace_192[2].x) * _552;
  float _576 = mad((WorkingColorSpace_192[2].y), _554, _575);
  float _577 = mad((WorkingColorSpace_192[2].z), _556, _576);
  float _579 = _552 * 0.9386394023895264f;
  float _580 = mad(-4.540197551250458e-09f, _554, _579);
  float _581 = mad(0.061360642313957214f, _556, _580);
  float _582 = _552 * 6.775371730327606e-08f;
  float _583 = mad(0.8307942152023315f, _554, _582);
  float _584 = mad(0.169205904006958f, _556, _583);
  float _585 = _552 * -9.313225746154785e-10f;
  float _586 = mad(-2.3283064365386963e-10f, _554, _585);
  float _587 = _581 - _552;
  float _588 = _584 - _554;
  float _589 = _587 * cb0_037z;
  float _590 = _588 * cb0_037z;
  float _591 = _586 * cb0_037z;
  float _592 = _589 + _552;
  float _593 = _590 + _554;
  float _594 = _591 + _556;
  float _595 = _592 * 0.6954522132873535f;
  float _596 = mad(0.14067868888378143f, _593, _595);
  float _597 = mad(0.16386905312538147f, _594, _596);
  float _598 = _592 * 0.044794581830501556f;
  float _599 = mad(0.8596711158752441f, _593, _598);
  float _600 = mad(0.0955343246459961f, _594, _599);
  float _601 = _592 * -0.005525882821530104f;
  float _602 = mad(0.004025210160762072f, _593, _601);
  float _603 = mad(1.0015007257461548f, _594, _602);
  float _604 = min(_597, _600);
  float _605 = min(_604, _603);
  float _606 = max(_597, _600);
  float _607 = max(_606, _603);
  float _608 = max(_607, 1.000000013351432e-10f);
  float _609 = max(_605, 1.000000013351432e-10f);
  float _610 = _608 - _609;
  float _611 = max(_607, 0.009999999776482582f);
  float _612 = _610 / _611;
  float _613 = _603 - _600;
  float _614 = _613 * _603;
  float _615 = _600 - _597;
  float _616 = _615 * _600;
  float _617 = _614 + _616;
  float _618 = _597 - _603;
  float _619 = _618 * _597;
  float _620 = _617 + _619;
  float _621 = sqrt(_620);
  float _622 = _621 * 1.75f;
  float _623 = _600 + _597;
  float _624 = _623 + _603;
  float _625 = _624 + _622;
  float _626 = _625 * 0.3333333432674408f;
  float _627 = _612 + -0.4000000059604645f;
  float _628 = _627 * 5.0f;
  float _629 = _627 * 2.5f;
  float _630 = abs(_629);
  float _631 = 1.0f - _630;
  float _632 = max(_631, 0.0f);
  bool _633 = (_628 > 0.0f);
  bool _634 = (_628 < 0.0f);
  int _635 = (int)(uint)(_633);
  int _636 = (int)(uint)(_634);
  int _637 = _635 - _636;
  float _638 = float((int)(_637));
  float _639 = _632 * _632;
  float _640 = 1.0f - _639;
  float _641 = _638 * _640;
  float _642 = _641 + 1.0f;
  float _643 = _642 * 0.02500000037252903f;
  bool _644 = !(_626 <= 0.0533333346247673f);
  if (_644) {
    bool _646 = !(_626 >= 0.1599999964237213f);
    if (_646) {
      float _648 = 0.23999999463558197f / _625;
      float _649 = _648 + -0.5f;
      float _650 = _649 * _643;
      _652 = _650;
    } else {
      _652 = 0.0f;
    }
  } else {
    _652 = _643;
  }
  float _653 = _652 + 1.0f;
  float _654 = _653 * _597;
  float _655 = _653 * _600;
  float _656 = _653 * _603;
  bool _657 = (_654 == _655);
  bool _658 = (_655 == _656);
  bool _659 = _657 && _658;
  if (!_659) {
    float _661 = _654 * 2.0f;
    float _662 = _661 - _655;
    float _663 = _662 - _656;
    float _664 = _600 - _603;
    float _665 = _664 * 1.7320507764816284f;
    float _666 = _665 * _653;
    float _667 = _666 / _663;
    float _668 = atan(_667);
    float _669 = _668 + 3.1415927410125732f;
    float _670 = _668 + -3.1415927410125732f;
    bool _671 = (_663 < 0.0f);
    bool _672 = (_663 == 0.0f);
    bool _673 = (_666 >= 0.0f);
    bool _674 = (_666 < 0.0f);
    bool _675 = _673 && _671;
    float _676 = select(_675, _669, _668);
    bool _677 = _674 && _671;
    float _678 = select(_677, _670, _676);
    bool _679 = _674 && _672;
    bool _680 = _673 && _672;
    float _681 = _678 * 57.2957763671875f;
    float _682 = select(_679, -90.0f, _681);
    float _683 = select(_680, 90.0f, _682);
    _685 = _683;
  } else {
    _685 = 0.0f;
  }
  bool _686 = (_685 < 0.0f);
  float _687 = _685 + 360.0f;
  float _688 = select(_686, _687, _685);
  float _689 = max(_688, 0.0f);
  float _690 = min(_689, 360.0f);
  bool _691 = (_690 < -180.0f);
  if (_691) {
    float _693 = _690 + 360.0f;
    _699 = _693;
  } else {
    bool _695 = (_690 > 180.0f);
    if (_695) {
      float _697 = _690 + -360.0f;
      _699 = _697;
    } else {
      _699 = _690;
    }
  }
  float _700 = _699 * 0.014814814552664757f;
  float _701 = abs(_700);
  float _702 = 1.0f - _701;
  float _703 = saturate(_702);
  float _704 = _703 * 2.0f;
  float _705 = 3.0f - _704;
  float _706 = _703 * _703;
  float _707 = _706 * _705;
  float _708 = 0.029999999329447746f - _654;
  float _709 = _612 * 0.18000000715255737f;
  float _710 = _709 * _708;
  float _711 = _707 * _707;
  float _712 = _711 * _710;
  float _713 = _712 + _654;
  float _714 = _713 * 1.4514392614364624f;
  float _715 = mad(-0.2365107536315918f, _655, _714);
  float _716 = mad(-0.21492856740951538f, _656, _715);
  float _717 = _713 * -0.07655377686023712f;
  float _718 = mad(1.17622971534729f, _655, _717);
  float _719 = mad(-0.09967592358589172f, _656, _718);
  float _720 = _713 * 0.008316148072481155f;
  float _721 = mad(-0.006032449658960104f, _655, _720);
  float _722 = mad(0.9977163076400757f, _656, _721);
  float _723 = max(0.0f, _716);
  float _724 = max(0.0f, _719);
  float _725 = max(0.0f, _722);
  float _726 = dot(float3(_723, _724, _725), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _727 = _723 - _726;
  float _728 = _724 - _726;
  float _729 = _725 - _726;
  float _730 = _727 * 0.9599999785423279f;
  float _731 = _728 * 0.9599999785423279f;
  float _732 = _729 * 0.9599999785423279f;
  float _733 = _730 + _726;
  float _734 = _731 + _726;
  float _735 = _732 + _726;
  float _738 = cb0_039x + 1.0f;
  float _741 = _738 - cb0_038z;
  float _743 = cb0_039y + 1.0f;
  float _745 = _743 - cb0_038w;
  bool _746 = (cb0_038z > 0.800000011920929f);
  if (_746) {
    float _749 = 0.8199999928474426f - cb0_038z;
    float _750 = _749 / cb0_038y;
    float _751 = _750 + -0.7447274923324585f;
    _763 = _751;
  } else {
    float _753 = cb0_039x + 0.18000000715255737f;
    float _754 = _753 / _741;
    float _755 = 2.0f - _754;
    float _756 = _754 / _755;
    float _757 = log2(_756);
    float _758 = _757 * 0.3465735912322998f;
    float _759 = _741 / cb0_038y;
    float _760 = _758 * _759;
    float _761 = -0.7447274923324585f - _760;
    _763 = _761;
  }
  float _764 = 1.0f - cb0_038z;
  float _765 = _764 / cb0_038y;
  float _766 = _765 - _763;
  float _767 = cb0_038w / cb0_038y;
  float _768 = _767 - _766;
  float _769 = log2(_733);
  float _770 = log2(_734);
  float _771 = log2(_735);
  float _772 = _769 * 0.3010300099849701f;
  float _773 = _770 * 0.3010300099849701f;
  float _774 = _771 * 0.3010300099849701f;
  float _775 = _772 + _766;
  float _776 = _773 + _766;
  float _777 = _774 + _766;
  float _778 = cb0_038y * _775;
  float _779 = cb0_038y * _776;
  float _780 = cb0_038y * _777;
  float _781 = _741 * 2.0f;
  float _782 = cb0_038y * -2.0f;
  float _783 = _782 / _741;
  float _784 = _772 - _763;
  float _785 = _773 - _763;
  float _786 = _774 - _763;
  float _787 = _784 * 1.4426950216293335f;
  float _788 = _787 * _783;
  float _789 = _785 * 1.4426950216293335f;
  float _790 = _789 * _783;
  float _791 = _786 * 1.4426950216293335f;
  float _792 = _791 * _783;
  float _793 = exp2(_788);
  float _794 = exp2(_790);
  float _795 = exp2(_792);
  float _796 = _793 + 1.0f;
  float _797 = _794 + 1.0f;
  float _798 = _795 + 1.0f;
  float _799 = _781 / _796;
  float _800 = _781 / _797;
  float _801 = _781 / _798;
  float _802 = _799 - cb0_039x;
  float _803 = _800 - cb0_039x;
  float _804 = _801 - cb0_039x;
  float _805 = _745 * 2.0f;
  float _806 = cb0_038y * 2.0f;
  float _807 = _806 / _745;
  float _808 = _772 - _768;
  float _809 = _773 - _768;
  float _810 = _774 - _768;
  float _811 = _808 * 1.4426950216293335f;
  float _812 = _811 * _807;
  float _813 = _809 * 1.4426950216293335f;
  float _814 = _813 * _807;
  float _815 = _810 * 1.4426950216293335f;
  float _816 = _815 * _807;
  float _817 = exp2(_812);
  float _818 = exp2(_814);
  float _819 = exp2(_816);
  float _820 = _817 + 1.0f;
  float _821 = _818 + 1.0f;
  float _822 = _819 + 1.0f;
  float _823 = _805 / _820;
  float _824 = _805 / _821;
  float _825 = _805 / _822;
  float _826 = _743 - _823;
  float _827 = _743 - _824;
  float _828 = _743 - _825;
  bool _829 = (_772 < _763);
  bool _830 = (_773 < _763);
  bool _831 = (_774 < _763);
  float _832 = select(_829, _802, _778);
  float _833 = select(_830, _803, _779);
  float _834 = select(_831, _804, _780);
  bool _835 = (_772 > _768);
  bool _836 = (_773 > _768);
  bool _837 = (_774 > _768);
  float _838 = select(_835, _826, _778);
  float _839 = select(_836, _827, _779);
  float _840 = select(_837, _828, _780);
  float _841 = _768 - _763;
  float _842 = _784 / _841;
  float _843 = _785 / _841;
  float _844 = _786 / _841;
  float _845 = saturate(_842);
  float _846 = saturate(_843);
  float _847 = saturate(_844);
  bool _848 = (_768 < _763);
  float _849 = 1.0f - _845;
  float _850 = 1.0f - _846;
  float _851 = 1.0f - _847;
  float _852 = select(_848, _849, _845);
  float _853 = select(_848, _850, _846);
  float _854 = select(_848, _851, _847);
  float _855 = _852 * 2.0f;
  float _856 = _853 * 2.0f;
  float _857 = _854 * 2.0f;
  float _858 = 3.0f - _855;
  float _859 = 3.0f - _856;
  float _860 = 3.0f - _857;
  float _861 = _838 - _832;
  float _862 = _839 - _833;
  float _863 = _840 - _834;
  float _864 = _852 * _852;
  float _865 = _864 * _861;
  float _866 = _865 * _858;
  float _867 = _853 * _853;
  float _868 = _867 * _862;
  float _869 = _868 * _859;
  float _870 = _854 * _854;
  float _871 = _870 * _863;
  float _872 = _871 * _860;
  float _873 = _866 + _832;
  float _874 = _869 + _833;
  float _875 = _872 + _834;
  float _876 = dot(float3(_873, _874, _875), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _877 = _873 - _876;
  float _878 = _874 - _876;
  float _879 = _875 - _876;
  float _880 = _877 * 0.9300000071525574f;
  float _881 = _878 * 0.9300000071525574f;
  float _882 = _879 * 0.9300000071525574f;
  float _883 = _880 + _876;
  float _884 = _881 + _876;
  float _885 = _882 + _876;
  float _886 = max(0.0f, _883);
  float _887 = max(0.0f, _884);
  float _888 = max(0.0f, _885);
  float _890 = _886 - _592;
  float _891 = _887 - _593;
  float _892 = _888 - _594;
  float _893 = cb0_038x * _890;
  float _894 = cb0_038x * _891;
  float _895 = cb0_038x * _892;
  float _896 = _893 + _592;
  float _897 = _894 + _593;
  float _898 = _895 + _594;
  float _899 = _896 * 1.065374732017517f;
  float _900 = mad(1.451815478503704e-06f, _897, _899);
  float _901 = mad(-0.06537103652954102f, _898, _900);
  float _902 = _896 * -2.57161445915699e-07f;
  float _903 = mad(1.2036634683609009f, _897, _902);
  float _904 = mad(-0.20366770029067993f, _898, _903);
  float _905 = _896 * 1.862645149230957e-08f;
  float _906 = mad(2.0954757928848267e-08f, _897, _905);
  float _907 = mad(0.9999996423721313f, _898, _906);
  float _908 = _901 - _896;
  float _909 = _904 - _897;
  float _910 = _907 - _898;
  float _911 = _908 * cb0_037z;
  float _912 = _909 * cb0_037z;
  float _913 = _910 * cb0_037z;
  float _914 = _911 + _896;
  float _915 = _912 + _897;
  float _916 = _913 + _898;
  float _917 = (WorkingColorSpace_192[0].x) * _914;
  float _918 = mad((WorkingColorSpace_192[0].y), _915, _917);
  float _919 = mad((WorkingColorSpace_192[0].z), _916, _918);
  float _920 = (WorkingColorSpace_192[1].x) * _914;
  float _921 = mad((WorkingColorSpace_192[1].y), _915, _920);
  float _922 = mad((WorkingColorSpace_192[1].z), _916, _921);
  float _923 = (WorkingColorSpace_192[2].x) * _914;
  float _924 = mad((WorkingColorSpace_192[2].y), _915, _923);
  float _925 = mad((WorkingColorSpace_192[2].z), _916, _924);
  float _926 = max(0.0f, _919);
  float _927 = max(0.0f, _922);
  float _928 = max(0.0f, _925);
  float _931 = cb0_040x * _926;
  float _932 = cb0_040x * _927;
  float _933 = cb0_040x * _928;
  float _936 = cb0_040y + _931;
  float _937 = _936 * _926;
  float _938 = _937 + cb0_040z;
  float _939 = cb0_040y + _932;
  float _940 = _939 * _927;
  float _941 = _940 + cb0_040z;
  float _942 = cb0_040y + _933;
  float _943 = _942 * _928;
  float _944 = _943 + cb0_040z;
  float _954 = cb0_015x * _938;
  float _955 = cb0_015y * _941;
  float _956 = cb0_015z * _944;
  float _957 = cb0_014x - _954;
  float _958 = cb0_014y - _955;
  float _959 = cb0_014z - _956;
  float _960 = _957 * cb0_014w;
  float _961 = _958 * cb0_014w;
  float _962 = _959 * cb0_014w;
  float _963 = _960 + _954;
  float _964 = _961 + _955;
  float _965 = _962 + _956;
  float _966 = cb0_015x * _571;
  float _967 = cb0_015y * _574;
  float _968 = cb0_015z * _577;
  float _969 = cb0_014x - _966;
  float _970 = cb0_014y - _967;
  float _971 = cb0_014z - _968;
  float _972 = _969 * cb0_014w;
  float _973 = _970 * cb0_014w;
  float _974 = _971 * cb0_014w;
  float _975 = _972 + _966;
  float _976 = _973 + _967;
  float _977 = _974 + _968;
  float _980 = max(0.0f, _963);
  float _981 = max(0.0f, _964);
  float _982 = max(0.0f, _965);
  float _983 = log2(_980);
  float _984 = log2(_981);
  float _985 = log2(_982);
  float _986 = _983 * cb0_041y;
  float _987 = _984 * cb0_041y;
  float _988 = _985 * cb0_041y;
  float _989 = exp2(_986);
  float _990 = exp2(_987);
  float _991 = exp2(_988);
  bool _998 = !(cb0_013z == 0.0f);
  if (_998) {
    float _1000 = _989 - cb0_013z;
    float _1001 = _990 - cb0_013z;
    float _1002 = _991 - cb0_013z;
    float _1003 = max(0.0f, _1000);
    float _1004 = max(0.0f, _1001);
    float _1005 = max(0.0f, _1002);
    _1007 = _1003;
    _1008 = _1004;
    _1009 = _1005;
  } else {
    _1007 = _989;
    _1008 = _990;
    _1009 = _991;
  }
  bool _1010 = !(cb0_013y == 1.0f);
  if (_1010) {
    float _1012 = _1007 + -0.18000000715255737f;
    float _1013 = _1008 + -0.18000000715255737f;
    float _1014 = _1009 + -0.18000000715255737f;
    float _1015 = _1012 * cb0_013y;
    float _1016 = _1013 * cb0_013y;
    float _1017 = _1014 * cb0_013y;
    float _1018 = _1015 + 0.18000000715255737f;
    float _1019 = _1016 + 0.18000000715255737f;
    float _1020 = _1017 + 0.18000000715255737f;
    float _1021 = max(0.0f, _1018);
    float _1022 = max(0.0f, _1019);
    float _1023 = max(0.0f, _1020);
    _1025 = _1021;
    _1026 = _1022;
    _1027 = _1023;
  } else {
    _1025 = _1007;
    _1026 = _1008;
    _1027 = _1009;
  }
  float _1028 = dot(float3(_1025, _1026, _1027), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
  float _1029 = _1025 - _1028;
  float _1030 = _1026 - _1028;
  float _1031 = _1027 - _1028;
  float _1032 = _1029 * cb0_013x;
  float _1033 = _1030 * cb0_013x;
  float _1034 = _1031 * cb0_013x;
  float _1035 = _1032 + _1028;
  float _1036 = _1033 + _1028;
  float _1037 = _1034 + _1028;
  bool _1038 = !(cb0_012w == 0.0f);
  if (_1038) {
    float _1040 = max(_1036, _1037);
    float _1041 = max(_1035, _1040);
    float _1042 = min(_1036, _1037);
    float _1043 = min(_1035, _1042);
    float _1044 = _1041 - _1043;
    float _1045 = saturate(_1044);
    bool _1046 = (cb0_012w > 0.0f);
    bool _1047 = (cb0_012w < 0.0f);
    int _1048 = (int)(uint)(_1046);
    int _1049 = (int)(uint)(_1047);
    int _1050 = _1048 - _1049;
    float _1051 = float((int)(_1050));
    float _1052 = _1045 * _1051;
    float _1053 = 1.0f - _1052;
    float _1054 = _1053 * cb0_012w;
    float _1055 = _1054 + 1.0f;
    float _1056 = _1055 * _1032;
    float _1057 = _1055 * _1033;
    float _1058 = _1055 * _1034;
    float _1059 = _1056 + _1028;
    float _1060 = _1057 + _1028;
    float _1061 = _1058 + _1028;
    _1063 = _1059;
    _1064 = _1060;
    _1065 = _1061;
  } else {
    _1063 = _1035;
    _1064 = _1036;
    _1065 = _1037;
  }
  bool _1068 = (cb0_041w == 0);
  [branch]
  if (_1068) {
    bool _1072 = (WorkingColorSpace_320 == 0);
    do {
      if (_1072) {
        float _1086 = (WorkingColorSpace_128[0].x) * _1063;
        float _1087 = mad((WorkingColorSpace_128[0].y), _1064, _1086);
        float _1088 = mad((WorkingColorSpace_128[0].z), _1065, _1087);
        float _1089 = (WorkingColorSpace_128[1].x) * _1063;
        float _1090 = mad((WorkingColorSpace_128[1].y), _1064, _1089);
        float _1091 = mad((WorkingColorSpace_128[1].z), _1065, _1090);
        float _1092 = (WorkingColorSpace_128[2].x) * _1063;
        float _1093 = mad((WorkingColorSpace_128[2].y), _1064, _1092);
        float _1094 = mad((WorkingColorSpace_128[2].z), _1065, _1093);
        float _1095 = _1088 * _61;
        float _1096 = mad(_62, _1091, _1095);
        float _1097 = mad(_63, _1094, _1096);
        float _1098 = _1088 * _64;
        float _1099 = mad(_65, _1091, _1098);
        float _1100 = mad(_66, _1094, _1099);
        float _1101 = _1088 * _67;
        float _1102 = mad(_68, _1091, _1101);
        float _1103 = mad(_69, _1094, _1102);
        _1105 = _1097;
        _1106 = _1100;
        _1107 = _1103;
      } else {
        _1105 = _1063;
        _1106 = _1064;
        _1107 = _1065;
      }
      bool _1108 = (_1105 < 0.0031306699384003878f);
      do {
        if (_1108) {
          float _1110 = _1105 * 12.920000076293945f;
          _1118 = _1110;
        } else {
          float _1112 = log2(_1105);
          float _1113 = _1112 * 0.4166666567325592f;
          float _1114 = exp2(_1113);
          float _1115 = _1114 * 1.0549999475479126f;
          float _1116 = _1115 + -0.054999999701976776f;
          _1118 = _1116;
        }
        bool _1119 = (_1106 < 0.0031306699384003878f);
        do {
          if (_1119) {
            float _1121 = _1106 * 12.920000076293945f;
            _1129 = _1121;
          } else {
            float _1123 = log2(_1106);
            float _1124 = _1123 * 0.4166666567325592f;
            float _1125 = exp2(_1124);
            float _1126 = _1125 * 1.0549999475479126f;
            float _1127 = _1126 + -0.054999999701976776f;
            _1129 = _1127;
          }
          bool _1130 = (_1107 < 0.0031306699384003878f);
          if (_1130) {
            float _1132 = _1107 * 12.920000076293945f;
            _2870 = _1118;
            _2871 = _1129;
            _2872 = _1132;
          } else {
            float _1134 = log2(_1107);
            float _1135 = _1134 * 0.4166666567325592f;
            float _1136 = exp2(_1135);
            float _1137 = _1136 * 1.0549999475479126f;
            float _1138 = _1137 + -0.054999999701976776f;
            _2870 = _1118;
            _2871 = _1129;
            _2872 = _1138;
          }
        } while (false);
      } while (false);
    } while (false);
  } else {
    bool _1140 = (cb0_041w == 1);
    if (_1140) {
      float _1154 = (WorkingColorSpace_128[0].x) * _1063;
      float _1155 = mad((WorkingColorSpace_128[0].y), _1064, _1154);
      float _1156 = mad((WorkingColorSpace_128[0].z), _1065, _1155);
      float _1157 = (WorkingColorSpace_128[1].x) * _1063;
      float _1158 = mad((WorkingColorSpace_128[1].y), _1064, _1157);
      float _1159 = mad((WorkingColorSpace_128[1].z), _1065, _1158);
      float _1160 = (WorkingColorSpace_128[2].x) * _1063;
      float _1161 = mad((WorkingColorSpace_128[2].y), _1064, _1160);
      float _1162 = mad((WorkingColorSpace_128[2].z), _1065, _1161);
      float _1163 = _1156 * _61;
      float _1164 = mad(_62, _1159, _1163);
      float _1165 = mad(_63, _1162, _1164);
      float _1166 = _1156 * _64;
      float _1167 = mad(_65, _1159, _1166);
      float _1168 = mad(_66, _1162, _1167);
      float _1169 = _1156 * _67;
      float _1170 = mad(_68, _1159, _1169);
      float _1171 = mad(_69, _1162, _1170);
      float _1172 = max(6.103519990574569e-05f, _1165);
      float _1173 = max(6.103519990574569e-05f, _1168);
      float _1174 = max(6.103519990574569e-05f, _1171);
      float _1175 = max(_1172, 0.017999999225139618f);
      float _1176 = max(_1173, 0.017999999225139618f);
      float _1177 = max(_1174, 0.017999999225139618f);
      float _1178 = log2(_1175);
      float _1179 = log2(_1176);
      float _1180 = log2(_1177);
      float _1181 = _1178 * 0.44999998807907104f;
      float _1182 = _1179 * 0.44999998807907104f;
      float _1183 = _1180 * 0.44999998807907104f;
      float _1184 = exp2(_1181);
      float _1185 = exp2(_1182);
      float _1186 = exp2(_1183);
      float _1187 = _1184 * 1.0989999771118164f;
      float _1188 = _1185 * 1.0989999771118164f;
      float _1189 = _1186 * 1.0989999771118164f;
      float _1190 = _1187 + -0.0989999994635582f;
      float _1191 = _1188 + -0.0989999994635582f;
      float _1192 = _1189 + -0.0989999994635582f;
      float _1193 = _1172 * 4.5f;
      float _1194 = _1173 * 4.5f;
      float _1195 = _1174 * 4.5f;
      float _1196 = min(_1193, _1190);
      float _1197 = min(_1194, _1191);
      float _1198 = min(_1195, _1192);
      _2870 = _1196;
      _2871 = _1197;
      _2872 = _1198;
    } else {
      bool _1200 = (cb0_041w == 3);
      bool _1201 = (cb0_041w == 5);
      bool _1202 = _1200 || _1201;
      if (_1202) {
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
        bool _1243 = !(cb0_013z == 0.0f);
        do {
          if (_1243) {
            float _1245 = _975 - cb0_013z;
            float _1246 = _976 - cb0_013z;
            float _1247 = _977 - cb0_013z;
            float _1248 = max(0.0f, _1245);
            float _1249 = max(0.0f, _1246);
            float _1250 = max(0.0f, _1247);
            _1252 = _1248;
            _1253 = _1249;
            _1254 = _1250;
          } else {
            _1252 = _975;
            _1253 = _976;
            _1254 = _977;
          }
          bool _1255 = !(cb0_013y == 1.0f);
          do {
            if (_1255) {
              float _1257 = _1252 + -0.18000000715255737f;
              float _1258 = _1253 + -0.18000000715255737f;
              float _1259 = _1254 + -0.18000000715255737f;
              float _1260 = _1257 * cb0_013y;
              float _1261 = _1258 * cb0_013y;
              float _1262 = _1259 * cb0_013y;
              float _1263 = _1260 + 0.18000000715255737f;
              float _1264 = _1261 + 0.18000000715255737f;
              float _1265 = _1262 + 0.18000000715255737f;
              float _1266 = max(0.0f, _1263);
              float _1267 = max(0.0f, _1264);
              float _1268 = max(0.0f, _1265);
              _1270 = _1266;
              _1271 = _1267;
              _1272 = _1268;
            } else {
              _1270 = _1252;
              _1271 = _1253;
              _1272 = _1254;
            }
            float _1273 = dot(float3(_1270, _1271, _1272), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
            float _1274 = _1270 - _1273;
            float _1275 = _1271 - _1273;
            float _1276 = _1272 - _1273;
            float _1277 = _1274 * cb0_013x;
            float _1278 = _1275 * cb0_013x;
            float _1279 = _1276 * cb0_013x;
            float _1280 = _1277 + _1273;
            float _1281 = _1278 + _1273;
            float _1282 = _1279 + _1273;
            bool _1283 = !(cb0_012w == 0.0f);
            do {
              if (_1283) {
                float _1285 = max(_1281, _1282);
                float _1286 = max(_1280, _1285);
                float _1287 = min(_1281, _1282);
                float _1288 = min(_1280, _1287);
                float _1289 = _1286 - _1288;
                float _1290 = saturate(_1289);
                bool _1291 = (cb0_012w > 0.0f);
                bool _1292 = (cb0_012w < 0.0f);
                int _1293 = (int)(uint)(_1291);
                int _1294 = (int)(uint)(_1292);
                int _1295 = _1293 - _1294;
                float _1296 = float((int)(_1295));
                float _1297 = _1290 * _1296;
                float _1298 = 1.0f - _1297;
                float _1299 = _1298 * cb0_012w;
                float _1300 = _1299 + 1.0f;
                float _1301 = _1300 * _1277;
                float _1302 = _1300 * _1278;
                float _1303 = _1300 * _1279;
                float _1304 = _1301 + _1273;
                float _1305 = _1302 + _1273;
                float _1306 = _1303 + _1273;
                _1308 = _1304;
                _1309 = _1305;
                _1310 = _1306;
              } else {
                _1308 = _1280;
                _1309 = _1281;
                _1310 = _1282;
              }
              float _1323 = _1308 * cb0_012z;
              float _1324 = _1309 * cb0_012z;
              float _1325 = _1310 * cb0_012z;
              float _1326 = (WorkingColorSpace_256[0].x) * _1323;
              float _1327 = mad((WorkingColorSpace_256[0].y), _1324, _1326);
              float _1328 = mad((WorkingColorSpace_256[0].z), _1325, _1327);
              float _1329 = (WorkingColorSpace_256[1].x) * _1323;
              float _1330 = mad((WorkingColorSpace_256[1].y), _1324, _1329);
              float _1331 = mad((WorkingColorSpace_256[1].z), _1325, _1330);
              float _1332 = (WorkingColorSpace_256[2].x) * _1323;
              float _1333 = mad((WorkingColorSpace_256[2].y), _1324, _1332);
              float _1334 = mad((WorkingColorSpace_256[2].z), _1325, _1333);
              float _1335 = _1328 * 1.4514392614364624f;
              float _1336 = mad(-0.2365107536315918f, _1331, _1335);
              float _1337 = mad(-0.21492856740951538f, _1334, _1336);
              float _1338 = _1328 * -0.07655377686023712f;
              float _1339 = mad(1.17622971534729f, _1331, _1338);
              float _1340 = mad(-0.09967592358589172f, _1334, _1339);
              float _1341 = _1328 * 0.008316148072481155f;
              float _1342 = mad(-0.006032449658960104f, _1331, _1341);
              float _1343 = mad(0.9977163076400757f, _1334, _1342);
              float _1344 = max(_1340, _1343);
              float _1345 = max(_1337, _1344);
              bool _1346 = (_1345 < 1.000000013351432e-10f);
              do {
                if (!_1346) {
                  bool _1348 = (_1328 < 0.0f);
                  bool _1349 = (_1331 < 0.0f);
                  bool _1350 = (_1334 < 0.0f);
                  bool _1351 = _1348 || _1349;
                  bool _1352 = _1351 || _1350;
                  if (!_1352) {
                    float _1354 = _1345 - _1337;
                    float _1355 = abs(_1345);
                    float _1356 = _1354 / _1355;
                    float _1357 = _1345 - _1340;
                    float _1358 = _1357 / _1355;
                    float _1359 = _1345 - _1343;
                    float _1360 = _1359 / _1355;
                    bool _1361 = (_1356 < 0.8149999976158142f);
                    do {
                      if (!_1361) {
                        float _1363 = _1356 + -0.8149999976158142f;
                        float _1364 = _1363 * 3.0552830696105957f;
                        float _1365 = log2(_1364);
                        float _1366 = _1365 * 1.2000000476837158f;
                        float _1367 = exp2(_1366);
                        float _1368 = _1367 + 1.0f;
                        float _1369 = log2(_1368);
                        float _1370 = _1369 * 0.8333333134651184f;
                        float _1371 = exp2(_1370);
                        float _1372 = _1363 / _1371;
                        float _1373 = _1372 + 0.8149999976158142f;
                        _1375 = _1373;
                      } else {
                        _1375 = _1356;
                      }
                      bool _1376 = (_1358 < 0.8029999732971191f);
                      do {
                        if (!_1376) {
                          float _1378 = _1358 + -0.8029999732971191f;
                          float _1379 = _1378 * 3.4972610473632812f;
                          float _1380 = log2(_1379);
                          float _1381 = _1380 * 1.2000000476837158f;
                          float _1382 = exp2(_1381);
                          float _1383 = _1382 + 1.0f;
                          float _1384 = log2(_1383);
                          float _1385 = _1384 * 0.8333333134651184f;
                          float _1386 = exp2(_1385);
                          float _1387 = _1378 / _1386;
                          float _1388 = _1387 + 0.8029999732971191f;
                          _1390 = _1388;
                        } else {
                          _1390 = _1358;
                        }
                        bool _1391 = (_1360 < 0.8799999952316284f);
                        do {
                          if (!_1391) {
                            float _1393 = _1360 + -0.8799999952316284f;
                            float _1394 = _1393 * 6.810994625091553f;
                            float _1395 = log2(_1394);
                            float _1396 = _1395 * 1.2000000476837158f;
                            float _1397 = exp2(_1396);
                            float _1398 = _1397 + 1.0f;
                            float _1399 = log2(_1398);
                            float _1400 = _1399 * 0.8333333134651184f;
                            float _1401 = exp2(_1400);
                            float _1402 = _1393 / _1401;
                            float _1403 = _1402 + 0.8799999952316284f;
                            _1405 = _1403;
                          } else {
                            _1405 = _1360;
                          }
                          float _1406 = _1355 * _1375;
                          float _1407 = _1345 - _1406;
                          float _1408 = _1355 * _1390;
                          float _1409 = _1345 - _1408;
                          float _1410 = _1355 * _1405;
                          float _1411 = _1345 - _1410;
                          _1413 = _1407;
                          _1414 = _1409;
                          _1415 = _1411;
                        } while (false);
                      } while (false);
                    } while (false);
                  } else {
                    _1413 = _1337;
                    _1414 = _1340;
                    _1415 = _1343;
                  }
                } else {
                  _1413 = _1337;
                  _1414 = _1340;
                  _1415 = _1343;
                }
                float _1416 = _1413 * 0.6954522132873535f;
                float _1417 = mad(0.14067870378494263f, _1414, _1416);
                float _1418 = mad(0.16386906802654266f, _1415, _1417);
                float _1419 = _1413 * 0.044794563204050064f;
                float _1420 = mad(0.8596711158752441f, _1414, _1419);
                float _1421 = mad(0.0955343171954155f, _1415, _1420);
                float _1422 = _1413 * -0.005525882821530104f;
                float _1423 = mad(0.004025210160762072f, _1414, _1422);
                float _1424 = mad(1.0015007257461548f, _1415, _1423);
                float _1425 = _1418 - _1328;
                float _1426 = _1421 - _1331;
                float _1427 = _1424 - _1334;
                float _1428 = _1425 * cb0_013w;
                float _1429 = _1426 * cb0_013w;
                float _1430 = _1427 * cb0_013w;
                float _1431 = _1428 + _1328;
                float _1432 = _1429 + _1331;
                float _1433 = _1430 + _1334;
                float _1434 = min(_1431, _1432);
                float _1435 = min(_1434, _1433);
                float _1436 = max(_1431, _1432);
                float _1437 = max(_1436, _1433);
                float _1438 = max(_1437, 1.000000013351432e-10f);
                float _1439 = max(_1435, 1.000000013351432e-10f);
                float _1440 = _1438 - _1439;
                float _1441 = max(_1437, 0.009999999776482582f);
                float _1442 = _1440 / _1441;
                float _1443 = _1433 - _1432;
                float _1444 = _1443 * _1433;
                float _1445 = _1432 - _1431;
                float _1446 = _1445 * _1432;
                float _1447 = _1444 + _1446;
                float _1448 = _1431 - _1433;
                float _1449 = _1448 * _1431;
                float _1450 = _1447 + _1449;
                float _1451 = sqrt(_1450);
                float _1452 = _1451 * 1.75f;
                float _1453 = _1432 + _1431;
                float _1454 = _1453 + _1433;
                float _1455 = _1454 + _1452;
                float _1456 = _1455 * 0.3333333432674408f;
                float _1457 = _1442 + -0.4000000059604645f;
                float _1458 = _1457 * 5.0f;
                float _1459 = _1457 * 2.5f;
                float _1460 = abs(_1459);
                float _1461 = 1.0f - _1460;
                float _1462 = max(_1461, 0.0f);
                bool _1463 = (_1458 > 0.0f);
                bool _1464 = (_1458 < 0.0f);
                int _1465 = (int)(uint)(_1463);
                int _1466 = (int)(uint)(_1464);
                int _1467 = _1465 - _1466;
                float _1468 = float((int)(_1467));
                float _1469 = _1462 * _1462;
                float _1470 = 1.0f - _1469;
                float _1471 = _1468 * _1470;
                float _1472 = _1471 + 1.0f;
                float _1473 = _1472 * 0.02500000037252903f;
                bool _1474 = !(_1456 <= 0.0533333346247673f);
                do {
                  if (_1474) {
                    bool _1476 = !(_1456 >= 0.1599999964237213f);
                    if (_1476) {
                      float _1478 = 0.23999999463558197f / _1455;
                      float _1479 = _1478 + -0.5f;
                      float _1480 = _1479 * _1473;
                      _1482 = _1480;
                    } else {
                      _1482 = 0.0f;
                    }
                  } else {
                    _1482 = _1473;
                  }
                  float _1483 = _1482 + 1.0f;
                  float _1484 = _1483 * _1431;
                  float _1485 = _1483 * _1432;
                  float _1486 = _1483 * _1433;
                  bool _1487 = (_1484 == _1485);
                  bool _1488 = (_1485 == _1486);
                  bool _1489 = _1487 && _1488;
                  do {
                    if (!_1489) {
                      float _1491 = _1484 * 2.0f;
                      float _1492 = _1491 - _1485;
                      float _1493 = _1492 - _1486;
                      float _1494 = _1432 - _1433;
                      float _1495 = _1494 * 1.7320507764816284f;
                      float _1496 = _1495 * _1483;
                      float _1497 = _1496 / _1493;
                      float _1498 = atan(_1497);
                      float _1499 = _1498 + 3.1415927410125732f;
                      float _1500 = _1498 + -3.1415927410125732f;
                      bool _1501 = (_1493 < 0.0f);
                      bool _1502 = (_1493 == 0.0f);
                      bool _1503 = (_1496 >= 0.0f);
                      bool _1504 = (_1496 < 0.0f);
                      bool _1505 = _1503 && _1501;
                      float _1506 = select(_1505, _1499, _1498);
                      bool _1507 = _1504 && _1501;
                      float _1508 = select(_1507, _1500, _1506);
                      bool _1509 = _1504 && _1502;
                      bool _1510 = _1503 && _1502;
                      float _1511 = _1508 * 57.2957763671875f;
                      float _1512 = select(_1509, -90.0f, _1511);
                      float _1513 = select(_1510, 90.0f, _1512);
                      _1515 = _1513;
                    } else {
                      _1515 = 0.0f;
                    }
                    bool _1516 = (_1515 < 0.0f);
                    float _1517 = _1515 + 360.0f;
                    float _1518 = select(_1516, _1517, _1515);
                    float _1519 = max(_1518, 0.0f);
                    float _1520 = min(_1519, 360.0f);
                    bool _1521 = (_1520 < -180.0f);
                    do {
                      if (_1521) {
                        float _1523 = _1520 + 360.0f;
                        _1529 = _1523;
                      } else {
                        bool _1525 = (_1520 > 180.0f);
                        if (_1525) {
                          float _1527 = _1520 + -360.0f;
                          _1529 = _1527;
                        } else {
                          _1529 = _1520;
                        }
                      }
                      bool _1530 = (_1529 > -67.5f);
                      bool _1531 = (_1529 < 67.5f);
                      bool _1532 = _1530 && _1531;
                      do {
                        if (_1532) {
                          float _1534 = _1529 + 67.5f;
                          float _1535 = _1534 * 0.029629629105329514f;
                          int _1536 = int(_1535);
                          float _1537 = float((int)(_1536));
                          float _1538 = _1535 - _1537;
                          float _1539 = _1538 * _1538;
                          float _1540 = _1539 * _1538;
                          bool _1541 = (_1536 == 3);
                          if (_1541) {
                            float _1543 = _1540 * 0.1666666716337204f;
                            float _1544 = _1539 * 0.5f;
                            float _1545 = _1538 * 0.5f;
                            float _1546 = 0.1666666716337204f - _1545;
                            float _1547 = _1546 + _1544;
                            float _1548 = _1547 - _1543;
                            _1568 = _1548;
                          } else {
                            bool _1550 = (_1536 == 2);
                            if (_1550) {
                              float _1552 = _1540 * 0.5f;
                              float _1553 = 0.6666666865348816f - _1539;
                              float _1554 = _1553 + _1552;
                              _1568 = _1554;
                            } else {
                              bool _1556 = (_1536 == 1);
                              if (_1556) {
                                float _1558 = _1540 * -0.5f;
                                float _1559 = _1539 + _1538;
                                float _1560 = _1559 * 0.5f;
                                float _1561 = _1558 + 0.1666666716337204f;
                                float _1562 = _1561 + _1560;
                                _1568 = _1562;
                              } else {
                                bool _1564 = (_1536 == 0);
                                float _1565 = _1540 * 0.1666666716337204f;
                                float _1566 = select(_1564, _1565, 0.0f);
                                _1568 = _1566;
                              }
                            }
                          }
                        } else {
                          _1568 = 0.0f;
                        }
                        float _1569 = 0.029999999329447746f - _1484;
                        float _1570 = _1442 * 0.27000001072883606f;
                        float _1571 = _1570 * _1569;
                        float _1572 = _1571 * _1568;
                        float _1573 = _1572 + _1484;
                        float _1574 = max(_1573, 0.0f);
                        float _1575 = max(_1485, 0.0f);
                        float _1576 = max(_1486, 0.0f);
                        float _1577 = min(_1574, 65535.0f);
                        float _1578 = min(_1575, 65535.0f);
                        float _1579 = min(_1576, 65535.0f);
                        float _1580 = _1577 * 1.4514392614364624f;
                        float _1581 = mad(-0.2365107536315918f, _1578, _1580);
                        float _1582 = mad(-0.21492856740951538f, _1579, _1581);
                        float _1583 = _1577 * -0.07655377686023712f;
                        float _1584 = mad(1.17622971534729f, _1578, _1583);
                        float _1585 = mad(-0.09967592358589172f, _1579, _1584);
                        float _1586 = _1577 * 0.008316148072481155f;
                        float _1587 = mad(-0.006032449658960104f, _1578, _1586);
                        float _1588 = mad(0.9977163076400757f, _1579, _1587);
                        float _1589 = max(_1582, 0.0f);
                        float _1590 = max(_1585, 0.0f);
                        float _1591 = max(_1588, 0.0f);
                        float _1592 = min(_1589, 65504.0f);
                        float _1593 = min(_1590, 65504.0f);
                        float _1594 = min(_1591, 65504.0f);
                        float _1595 = dot(float3(_1592, _1593, _1594), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
                        float _1596 = _1592 - _1595;
                        float _1597 = _1593 - _1595;
                        float _1598 = _1594 - _1595;
                        float _1599 = _1596 * 0.9599999785423279f;
                        float _1600 = _1597 * 0.9599999785423279f;
                        float _1601 = _1598 * 0.9599999785423279f;
                        float _1602 = _1599 + _1595;
                        float _1603 = _1600 + _1595;
                        float _1604 = _1601 + _1595;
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
                        float _1617 = max(_1602, 1.000000013351432e-10f);
                        float _1618 = log2(_1617);
                        float _1619 = _1618 * 0.3010300099849701f;
                        float _1620 = log2(cb0_008x);
                        float _1621 = _1620 * 0.3010300099849701f;
                        bool _1622 = !(_1619 <= _1621);
                        do {
                          if (!_1622) {
                            float _1624 = log2(cb0_008y);
                            float _1625 = _1624 * 0.3010300099849701f;
                            _1690 = _1625;
                          } else {
                            bool _1627 = (_1619 > _1621);
                            float _1628 = log2(cb0_009x);
                            float _1629 = _1628 * 0.3010300099849701f;
                            bool _1630 = (_1619 < _1629);
                            bool _1631 = _1627 && _1630;
                            if (_1631) {
                              float _1633 = _1618 - _1620;
                              float _1634 = _1633 * 0.9030900001525879f;
                              float _1635 = _1628 - _1620;
                              float _1636 = _1635 * 0.3010300099849701f;
                              float _1637 = _1634 / _1636;
                              int _1638 = int(_1637);
                              float _1639 = float((int)(_1638));
                              float _1640 = _1637 - _1639;
                              float _1642 = _17[_1638];
                              int _1643 = _1638 + 1;
                              float _1645 = _17[_1643];
                              int _1646 = _1638 + 2;
                              float _1648 = _17[_1646];
                              float _1649 = _1640 * _1640;
                              float _1650 = _1642 * 0.5f;
                              float _1651 = mad(_1645, -1.0f, _1650);
                              float _1652 = mad(_1648, 0.5f, _1651);
                              float _1653 = _1645 - _1642;
                              float _1654 = mad(_1645, 0.5f, _1650);
                              float _1655 = dot(float3(_1649, _1640, 1.0f), float3(_1652, _1653, _1654));
                              _1690 = _1655;
                            } else {
                              bool _1657 = !(_1619 >= _1629);
                              do {
                                if (!_1657) {
                                  float _1659 = log2(cb0_008z);
                                  float _1660 = _1659 * 0.3010300099849701f;
                                  bool _1661 = (_1619 < _1660);
                                  if (_1661) {
                                    float _1663 = _1618 - _1628;
                                    float _1664 = _1663 * 0.9030900001525879f;
                                    float _1665 = _1659 - _1628;
                                    float _1666 = _1665 * 0.3010300099849701f;
                                    float _1667 = _1664 / _1666;
                                    int _1668 = int(_1667);
                                    float _1669 = float((int)(_1668));
                                    float _1670 = _1667 - _1669;
                                    float _1672 = _18[_1668];
                                    int _1673 = _1668 + 1;
                                    float _1675 = _18[_1673];
                                    int _1676 = _1668 + 2;
                                    float _1678 = _18[_1676];
                                    float _1679 = _1670 * _1670;
                                    float _1680 = _1672 * 0.5f;
                                    float _1681 = mad(_1675, -1.0f, _1680);
                                    float _1682 = mad(_1678, 0.5f, _1681);
                                    float _1683 = _1675 - _1672;
                                    float _1684 = mad(_1675, 0.5f, _1680);
                                    float _1685 = dot(float3(_1679, _1670, 1.0f), float3(_1682, _1683, _1684));
                                    _1690 = _1685;
                                    break;
                                  }
                                }
                                float _1687 = log2(cb0_008w);
                                float _1688 = _1687 * 0.3010300099849701f;
                                _1690 = _1688;
                              } while (false);
                            }
                          }
                          float _1691 = _1690 * 3.321928024291992f;
                          float _1692 = exp2(_1691);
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
                          float _1705 = max(_1603, 1.000000013351432e-10f);
                          float _1706 = log2(_1705);
                          float _1707 = _1706 * 0.3010300099849701f;
                          bool _1708 = !(_1707 <= _1621);
                          do {
                            if (!_1708) {
                              float _1710 = log2(cb0_008y);
                              float _1711 = _1710 * 0.3010300099849701f;
                              _1776 = _1711;
                            } else {
                              bool _1713 = (_1707 > _1621);
                              float _1714 = log2(cb0_009x);
                              float _1715 = _1714 * 0.3010300099849701f;
                              bool _1716 = (_1707 < _1715);
                              bool _1717 = _1713 && _1716;
                              if (_1717) {
                                float _1719 = _1706 - _1620;
                                float _1720 = _1719 * 0.9030900001525879f;
                                float _1721 = _1714 - _1620;
                                float _1722 = _1721 * 0.3010300099849701f;
                                float _1723 = _1720 / _1722;
                                int _1724 = int(_1723);
                                float _1725 = float((int)(_1724));
                                float _1726 = _1723 - _1725;
                                float _1728 = _19[_1724];
                                int _1729 = _1724 + 1;
                                float _1731 = _19[_1729];
                                int _1732 = _1724 + 2;
                                float _1734 = _19[_1732];
                                float _1735 = _1726 * _1726;
                                float _1736 = _1728 * 0.5f;
                                float _1737 = mad(_1731, -1.0f, _1736);
                                float _1738 = mad(_1734, 0.5f, _1737);
                                float _1739 = _1731 - _1728;
                                float _1740 = mad(_1731, 0.5f, _1736);
                                float _1741 = dot(float3(_1735, _1726, 1.0f), float3(_1738, _1739, _1740));
                                _1776 = _1741;
                              } else {
                                bool _1743 = !(_1707 >= _1715);
                                do {
                                  if (!_1743) {
                                    float _1745 = log2(cb0_008z);
                                    float _1746 = _1745 * 0.3010300099849701f;
                                    bool _1747 = (_1707 < _1746);
                                    if (_1747) {
                                      float _1749 = _1706 - _1714;
                                      float _1750 = _1749 * 0.9030900001525879f;
                                      float _1751 = _1745 - _1714;
                                      float _1752 = _1751 * 0.3010300099849701f;
                                      float _1753 = _1750 / _1752;
                                      int _1754 = int(_1753);
                                      float _1755 = float((int)(_1754));
                                      float _1756 = _1753 - _1755;
                                      float _1758 = _20[_1754];
                                      int _1759 = _1754 + 1;
                                      float _1761 = _20[_1759];
                                      int _1762 = _1754 + 2;
                                      float _1764 = _20[_1762];
                                      float _1765 = _1756 * _1756;
                                      float _1766 = _1758 * 0.5f;
                                      float _1767 = mad(_1761, -1.0f, _1766);
                                      float _1768 = mad(_1764, 0.5f, _1767);
                                      float _1769 = _1761 - _1758;
                                      float _1770 = mad(_1761, 0.5f, _1766);
                                      float _1771 = dot(float3(_1765, _1756, 1.0f), float3(_1768, _1769, _1770));
                                      _1776 = _1771;
                                      break;
                                    }
                                  }
                                  float _1773 = log2(cb0_008w);
                                  float _1774 = _1773 * 0.3010300099849701f;
                                  _1776 = _1774;
                                } while (false);
                              }
                            }
                            float _1777 = _1776 * 3.321928024291992f;
                            float _1778 = exp2(_1777);
                            float _1779 = max(_1604, 1.000000013351432e-10f);
                            float _1780 = log2(_1779);
                            float _1781 = _1780 * 0.3010300099849701f;
                            bool _1782 = !(_1781 <= _1621);
                            do {
                              if (!_1782) {
                                float _1784 = log2(cb0_008y);
                                float _1785 = _1784 * 0.3010300099849701f;
                                _1850 = _1785;
                              } else {
                                bool _1787 = (_1781 > _1621);
                                float _1788 = log2(cb0_009x);
                                float _1789 = _1788 * 0.3010300099849701f;
                                bool _1790 = (_1781 < _1789);
                                bool _1791 = _1787 && _1790;
                                if (_1791) {
                                  float _1793 = _1780 - _1620;
                                  float _1794 = _1793 * 0.9030900001525879f;
                                  float _1795 = _1788 - _1620;
                                  float _1796 = _1795 * 0.3010300099849701f;
                                  float _1797 = _1794 / _1796;
                                  int _1798 = int(_1797);
                                  float _1799 = float((int)(_1798));
                                  float _1800 = _1797 - _1799;
                                  float _1802 = _9[_1798];
                                  int _1803 = _1798 + 1;
                                  float _1805 = _9[_1803];
                                  int _1806 = _1798 + 2;
                                  float _1808 = _9[_1806];
                                  float _1809 = _1800 * _1800;
                                  float _1810 = _1802 * 0.5f;
                                  float _1811 = mad(_1805, -1.0f, _1810);
                                  float _1812 = mad(_1808, 0.5f, _1811);
                                  float _1813 = _1805 - _1802;
                                  float _1814 = mad(_1805, 0.5f, _1810);
                                  float _1815 = dot(float3(_1809, _1800, 1.0f), float3(_1812, _1813, _1814));
                                  _1850 = _1815;
                                } else {
                                  bool _1817 = !(_1781 >= _1789);
                                  do {
                                    if (!_1817) {
                                      float _1819 = log2(cb0_008z);
                                      float _1820 = _1819 * 0.3010300099849701f;
                                      bool _1821 = (_1781 < _1820);
                                      if (_1821) {
                                        float _1823 = _1780 - _1788;
                                        float _1824 = _1823 * 0.9030900001525879f;
                                        float _1825 = _1819 - _1788;
                                        float _1826 = _1825 * 0.3010300099849701f;
                                        float _1827 = _1824 / _1826;
                                        int _1828 = int(_1827);
                                        float _1829 = float((int)(_1828));
                                        float _1830 = _1827 - _1829;
                                        float _1832 = _10[_1828];
                                        int _1833 = _1828 + 1;
                                        float _1835 = _10[_1833];
                                        int _1836 = _1828 + 2;
                                        float _1838 = _10[_1836];
                                        float _1839 = _1830 * _1830;
                                        float _1840 = _1832 * 0.5f;
                                        float _1841 = mad(_1835, -1.0f, _1840);
                                        float _1842 = mad(_1838, 0.5f, _1841);
                                        float _1843 = _1835 - _1832;
                                        float _1844 = mad(_1835, 0.5f, _1840);
                                        float _1845 = dot(float3(_1839, _1830, 1.0f), float3(_1842, _1843, _1844));
                                        _1850 = _1845;
                                        break;
                                      }
                                    }
                                    float _1847 = log2(cb0_008w);
                                    float _1848 = _1847 * 0.3010300099849701f;
                                    _1850 = _1848;
                                  } while (false);
                                }
                              }
                              float _1851 = _1850 * 3.321928024291992f;
                              float _1852 = exp2(_1851);
                              float _1853 = _1692 - cb0_008y;
                              float _1854 = cb0_008w - cb0_008y;
                              float _1855 = _1853 / _1854;
                              float _1856 = _1778 - cb0_008y;
                              float _1857 = _1856 / _1854;
                              float _1858 = _1852 - cb0_008y;
                              float _1859 = _1858 / _1854;
                              float _1860 = _1855 * 0.6624541878700256f;
                              float _1861 = mad(0.13400420546531677f, _1857, _1860);
                              float _1862 = mad(0.15618768334388733f, _1859, _1861);
                              float _1863 = _1855 * 0.2722287178039551f;
                              float _1864 = mad(0.6740817427635193f, _1857, _1863);
                              float _1865 = mad(0.053689517080783844f, _1859, _1864);
                              float _1866 = _1855 * -0.005574649665504694f;
                              float _1867 = mad(0.00406073359772563f, _1857, _1866);
                              float _1868 = mad(1.0103391408920288f, _1859, _1867);
                              float _1869 = _1862 * 1.6410233974456787f;
                              float _1870 = mad(-0.32480329275131226f, _1865, _1869);
                              float _1871 = mad(-0.23642469942569733f, _1868, _1870);
                              float _1872 = _1862 * -0.663662850856781f;
                              float _1873 = mad(1.6153316497802734f, _1865, _1872);
                              float _1874 = mad(0.016756348311901093f, _1868, _1873);
                              float _1875 = _1862 * 0.011721894145011902f;
                              float _1876 = mad(-0.008284442126750946f, _1865, _1875);
                              float _1877 = mad(0.9883948564529419f, _1868, _1876);
                              float _1878 = max(_1871, 0.0f);
                              float _1879 = max(_1874, 0.0f);
                              float _1880 = max(_1877, 0.0f);
                              float _1881 = min(_1878, 1.0f);
                              float _1882 = min(_1879, 1.0f);
                              float _1883 = min(_1880, 1.0f);
                              float _1884 = _1881 * 0.6624541878700256f;
                              float _1885 = mad(0.13400420546531677f, _1882, _1884);
                              float _1886 = mad(0.15618768334388733f, _1883, _1885);
                              float _1887 = _1881 * 0.2722287178039551f;
                              float _1888 = mad(0.6740817427635193f, _1882, _1887);
                              float _1889 = mad(0.053689517080783844f, _1883, _1888);
                              float _1890 = _1881 * -0.005574649665504694f;
                              float _1891 = mad(0.00406073359772563f, _1882, _1890);
                              float _1892 = mad(1.0103391408920288f, _1883, _1891);
                              float _1893 = _1886 * 1.6410233974456787f;
                              float _1894 = mad(-0.32480329275131226f, _1889, _1893);
                              float _1895 = mad(-0.23642469942569733f, _1892, _1894);
                              float _1896 = _1886 * -0.663662850856781f;
                              float _1897 = mad(1.6153316497802734f, _1889, _1896);
                              float _1898 = mad(0.016756348311901093f, _1892, _1897);
                              float _1899 = _1886 * 0.011721894145011902f;
                              float _1900 = mad(-0.008284442126750946f, _1889, _1899);
                              float _1901 = mad(0.9883948564529419f, _1892, _1900);
                              float _1902 = max(_1895, 0.0f);
                              float _1903 = max(_1898, 0.0f);
                              float _1904 = max(_1901, 0.0f);
                              float _1905 = min(_1902, 65535.0f);
                              float _1906 = min(_1903, 65535.0f);
                              float _1907 = min(_1904, 65535.0f);
                              float _1908 = _1905 * cb0_008w;
                              float _1909 = _1906 * cb0_008w;
                              float _1910 = _1907 * cb0_008w;
                              float _1911 = max(_1908, 0.0f);
                              float _1912 = max(_1909, 0.0f);
                              float _1913 = max(_1910, 0.0f);
                              float _1914 = min(_1911, 65535.0f);
                              float _1915 = min(_1912, 65535.0f);
                              float _1916 = min(_1913, 65535.0f);
                              bool _1917 = (cb0_041w == 5);
                              do {
                                if (!_1917) {
                                  float _1919 = _1914 * _61;
                                  float _1920 = mad(_62, _1915, _1919);
                                  float _1921 = mad(_63, _1916, _1920);
                                  float _1922 = _1914 * _64;
                                  float _1923 = mad(_65, _1915, _1922);
                                  float _1924 = mad(_66, _1916, _1923);
                                  float _1925 = _1914 * _67;
                                  float _1926 = mad(_68, _1915, _1925);
                                  float _1927 = mad(_69, _1916, _1926);
                                  _1929 = _1921;
                                  _1930 = _1924;
                                  _1931 = _1927;
                                } else {
                                  _1929 = _1914;
                                  _1930 = _1915;
                                  _1931 = _1916;
                                }
                                float _1932 = _1929 * 9.999999747378752e-05f;
                                float _1933 = _1930 * 9.999999747378752e-05f;
                                float _1934 = _1931 * 9.999999747378752e-05f;
                                float _1935 = log2(_1932);
                                float _1936 = log2(_1933);
                                float _1937 = log2(_1934);
                                float _1938 = _1935 * 0.1593017578125f;
                                float _1939 = _1936 * 0.1593017578125f;
                                float _1940 = _1937 * 0.1593017578125f;
                                float _1941 = exp2(_1938);
                                float _1942 = exp2(_1939);
                                float _1943 = exp2(_1940);
                                float _1944 = _1941 * 18.8515625f;
                                float _1945 = _1942 * 18.8515625f;
                                float _1946 = _1943 * 18.8515625f;
                                float _1947 = _1944 + 0.8359375f;
                                float _1948 = _1945 + 0.8359375f;
                                float _1949 = _1946 + 0.8359375f;
                                float _1950 = _1941 * 18.6875f;
                                float _1951 = _1942 * 18.6875f;
                                float _1952 = _1943 * 18.6875f;
                                float _1953 = _1950 + 1.0f;
                                float _1954 = _1951 + 1.0f;
                                float _1955 = _1952 + 1.0f;
                                float _1956 = 1.0f / _1953;
                                float _1957 = 1.0f / _1954;
                                float _1958 = 1.0f / _1955;
                                float _1959 = _1956 * _1947;
                                float _1960 = _1957 * _1948;
                                float _1961 = _1958 * _1949;
                                float _1962 = log2(_1959);
                                float _1963 = log2(_1960);
                                float _1964 = log2(_1961);
                                float _1965 = _1962 * 78.84375f;
                                float _1966 = _1963 * 78.84375f;
                                float _1967 = _1964 * 78.84375f;
                                float _1968 = exp2(_1965);
                                float _1969 = exp2(_1966);
                                float _1970 = exp2(_1967);
                                _2870 = _1968;
                                _2871 = _1969;
                                _2872 = _1970;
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
        int _1972 = cb0_041w & -3;
        bool _1973 = (_1972 == 4);
        if (_1973) {
          do {
            if (_998) {
              float _1997 = _975 - cb0_013z;
              float _1998 = _976 - cb0_013z;
              float _1999 = _977 - cb0_013z;
              float _2000 = max(0.0f, _1997);
              float _2001 = max(0.0f, _1998);
              float _2002 = max(0.0f, _1999);
              _2004 = _2000;
              _2005 = _2001;
              _2006 = _2002;
            } else {
              _2004 = _975;
              _2005 = _976;
              _2006 = _977;
            }
            do {
              if (_1010) {
                float _2008 = _2004 + -0.18000000715255737f;
                float _2009 = _2005 + -0.18000000715255737f;
                float _2010 = _2006 + -0.18000000715255737f;
                float _2011 = _2008 * cb0_013y;
                float _2012 = _2009 * cb0_013y;
                float _2013 = _2010 * cb0_013y;
                float _2014 = _2011 + 0.18000000715255737f;
                float _2015 = _2012 + 0.18000000715255737f;
                float _2016 = _2013 + 0.18000000715255737f;
                float _2017 = max(0.0f, _2014);
                float _2018 = max(0.0f, _2015);
                float _2019 = max(0.0f, _2016);
                _2021 = _2017;
                _2022 = _2018;
                _2023 = _2019;
              } else {
                _2021 = _2004;
                _2022 = _2005;
                _2023 = _2006;
              }
              float _2024 = dot(float3(_2021, _2022, _2023), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
              float _2025 = _2021 - _2024;
              float _2026 = _2022 - _2024;
              float _2027 = _2023 - _2024;
              float _2028 = _2025 * cb0_013x;
              float _2029 = _2026 * cb0_013x;
              float _2030 = _2027 * cb0_013x;
              float _2031 = _2028 + _2024;
              float _2032 = _2029 + _2024;
              float _2033 = _2030 + _2024;
              do {
                if (_1038) {
                  float _2035 = max(_2032, _2033);
                  float _2036 = max(_2031, _2035);
                  float _2037 = min(_2032, _2033);
                  float _2038 = min(_2031, _2037);
                  float _2039 = _2036 - _2038;
                  float _2040 = saturate(_2039);
                  bool _2041 = (cb0_012w > 0.0f);
                  bool _2042 = (cb0_012w < 0.0f);
                  int _2043 = (int)(uint)(_2041);
                  int _2044 = (int)(uint)(_2042);
                  int _2045 = _2043 - _2044;
                  float _2046 = float((int)(_2045));
                  float _2047 = _2040 * _2046;
                  float _2048 = 1.0f - _2047;
                  float _2049 = _2048 * cb0_012w;
                  float _2050 = _2049 + 1.0f;
                  float _2051 = _2050 * _2028;
                  float _2052 = _2050 * _2029;
                  float _2053 = _2050 * _2030;
                  float _2054 = _2051 + _2024;
                  float _2055 = _2052 + _2024;
                  float _2056 = _2053 + _2024;
                  _2058 = _2054;
                  _2059 = _2055;
                  _2060 = _2056;
                } else {
                  _2058 = _2031;
                  _2059 = _2032;
                  _2060 = _2033;
                }
                float _2073 = _2058 * cb0_012z;
                float _2074 = _2059 * cb0_012z;
                float _2075 = _2060 * cb0_012z;
                float _2076 = (WorkingColorSpace_256[0].x) * _2073;
                float _2077 = mad((WorkingColorSpace_256[0].y), _2074, _2076);
                float _2078 = mad((WorkingColorSpace_256[0].z), _2075, _2077);
                float _2079 = (WorkingColorSpace_256[1].x) * _2073;
                float _2080 = mad((WorkingColorSpace_256[1].y), _2074, _2079);
                float _2081 = mad((WorkingColorSpace_256[1].z), _2075, _2080);
                float _2082 = (WorkingColorSpace_256[2].x) * _2073;
                float _2083 = mad((WorkingColorSpace_256[2].y), _2074, _2082);
                float _2084 = mad((WorkingColorSpace_256[2].z), _2075, _2083);
                float _2085 = _2078 * 1.4514392614364624f;
                float _2086 = mad(-0.2365107536315918f, _2081, _2085);
                float _2087 = mad(-0.21492856740951538f, _2084, _2086);
                float _2088 = _2078 * -0.07655377686023712f;
                float _2089 = mad(1.17622971534729f, _2081, _2088);
                float _2090 = mad(-0.09967592358589172f, _2084, _2089);
                float _2091 = _2078 * 0.008316148072481155f;
                float _2092 = mad(-0.006032449658960104f, _2081, _2091);
                float _2093 = mad(0.9977163076400757f, _2084, _2092);
                float _2094 = max(_2090, _2093);
                float _2095 = max(_2087, _2094);
                bool _2096 = (_2095 < 1.000000013351432e-10f);
                do {
                  if (!_2096) {
                    bool _2098 = (_2078 < 0.0f);
                    bool _2099 = (_2081 < 0.0f);
                    bool _2100 = (_2084 < 0.0f);
                    bool _2101 = _2098 || _2099;
                    bool _2102 = _2101 || _2100;
                    if (!_2102) {
                      float _2104 = _2095 - _2087;
                      float _2105 = abs(_2095);
                      float _2106 = _2104 / _2105;
                      float _2107 = _2095 - _2090;
                      float _2108 = _2107 / _2105;
                      float _2109 = _2095 - _2093;
                      float _2110 = _2109 / _2105;
                      bool _2111 = (_2106 < 0.8149999976158142f);
                      do {
                        if (!_2111) {
                          float _2113 = _2106 + -0.8149999976158142f;
                          float _2114 = _2113 * 3.0552830696105957f;
                          float _2115 = log2(_2114);
                          float _2116 = _2115 * 1.2000000476837158f;
                          float _2117 = exp2(_2116);
                          float _2118 = _2117 + 1.0f;
                          float _2119 = log2(_2118);
                          float _2120 = _2119 * 0.8333333134651184f;
                          float _2121 = exp2(_2120);
                          float _2122 = _2113 / _2121;
                          float _2123 = _2122 + 0.8149999976158142f;
                          _2125 = _2123;
                        } else {
                          _2125 = _2106;
                        }
                        bool _2126 = (_2108 < 0.8029999732971191f);
                        do {
                          if (!_2126) {
                            float _2128 = _2108 + -0.8029999732971191f;
                            float _2129 = _2128 * 3.4972610473632812f;
                            float _2130 = log2(_2129);
                            float _2131 = _2130 * 1.2000000476837158f;
                            float _2132 = exp2(_2131);
                            float _2133 = _2132 + 1.0f;
                            float _2134 = log2(_2133);
                            float _2135 = _2134 * 0.8333333134651184f;
                            float _2136 = exp2(_2135);
                            float _2137 = _2128 / _2136;
                            float _2138 = _2137 + 0.8029999732971191f;
                            _2140 = _2138;
                          } else {
                            _2140 = _2108;
                          }
                          bool _2141 = (_2110 < 0.8799999952316284f);
                          do {
                            if (!_2141) {
                              float _2143 = _2110 + -0.8799999952316284f;
                              float _2144 = _2143 * 6.810994625091553f;
                              float _2145 = log2(_2144);
                              float _2146 = _2145 * 1.2000000476837158f;
                              float _2147 = exp2(_2146);
                              float _2148 = _2147 + 1.0f;
                              float _2149 = log2(_2148);
                              float _2150 = _2149 * 0.8333333134651184f;
                              float _2151 = exp2(_2150);
                              float _2152 = _2143 / _2151;
                              float _2153 = _2152 + 0.8799999952316284f;
                              _2155 = _2153;
                            } else {
                              _2155 = _2110;
                            }
                            float _2156 = _2105 * _2125;
                            float _2157 = _2095 - _2156;
                            float _2158 = _2105 * _2140;
                            float _2159 = _2095 - _2158;
                            float _2160 = _2105 * _2155;
                            float _2161 = _2095 - _2160;
                            _2163 = _2157;
                            _2164 = _2159;
                            _2165 = _2161;
                          } while (false);
                        } while (false);
                      } while (false);
                    } else {
                      _2163 = _2087;
                      _2164 = _2090;
                      _2165 = _2093;
                    }
                  } else {
                    _2163 = _2087;
                    _2164 = _2090;
                    _2165 = _2093;
                  }
                  float _2166 = _2163 * 0.6954522132873535f;
                  float _2167 = mad(0.14067870378494263f, _2164, _2166);
                  float _2168 = mad(0.16386906802654266f, _2165, _2167);
                  float _2169 = _2163 * 0.044794563204050064f;
                  float _2170 = mad(0.8596711158752441f, _2164, _2169);
                  float _2171 = mad(0.0955343171954155f, _2165, _2170);
                  float _2172 = _2163 * -0.005525882821530104f;
                  float _2173 = mad(0.004025210160762072f, _2164, _2172);
                  float _2174 = mad(1.0015007257461548f, _2165, _2173);
                  float _2175 = _2168 - _2078;
                  float _2176 = _2171 - _2081;
                  float _2177 = _2174 - _2084;
                  float _2178 = _2175 * cb0_013w;
                  float _2179 = _2176 * cb0_013w;
                  float _2180 = _2177 * cb0_013w;
                  float _2181 = _2178 + _2078;
                  float _2182 = _2179 + _2081;
                  float _2183 = _2180 + _2084;
                  float _2184 = min(_2181, _2182);
                  float _2185 = min(_2184, _2183);
                  float _2186 = max(_2181, _2182);
                  float _2187 = max(_2186, _2183);
                  float _2188 = max(_2187, 1.000000013351432e-10f);
                  float _2189 = max(_2185, 1.000000013351432e-10f);
                  float _2190 = _2188 - _2189;
                  float _2191 = max(_2187, 0.009999999776482582f);
                  float _2192 = _2190 / _2191;
                  float _2193 = _2183 - _2182;
                  float _2194 = _2193 * _2183;
                  float _2195 = _2182 - _2181;
                  float _2196 = _2195 * _2182;
                  float _2197 = _2194 + _2196;
                  float _2198 = _2181 - _2183;
                  float _2199 = _2198 * _2181;
                  float _2200 = _2197 + _2199;
                  float _2201 = sqrt(_2200);
                  float _2202 = _2201 * 1.75f;
                  float _2203 = _2182 + _2181;
                  float _2204 = _2203 + _2183;
                  float _2205 = _2204 + _2202;
                  float _2206 = _2205 * 0.3333333432674408f;
                  float _2207 = _2192 + -0.4000000059604645f;
                  float _2208 = _2207 * 5.0f;
                  float _2209 = _2207 * 2.5f;
                  float _2210 = abs(_2209);
                  float _2211 = 1.0f - _2210;
                  float _2212 = max(_2211, 0.0f);
                  bool _2213 = (_2208 > 0.0f);
                  bool _2214 = (_2208 < 0.0f);
                  int _2215 = (int)(uint)(_2213);
                  int _2216 = (int)(uint)(_2214);
                  int _2217 = _2215 - _2216;
                  float _2218 = float((int)(_2217));
                  float _2219 = _2212 * _2212;
                  float _2220 = 1.0f - _2219;
                  float _2221 = _2218 * _2220;
                  float _2222 = _2221 + 1.0f;
                  float _2223 = _2222 * 0.02500000037252903f;
                  bool _2224 = !(_2206 <= 0.0533333346247673f);
                  do {
                    if (_2224) {
                      bool _2226 = !(_2206 >= 0.1599999964237213f);
                      if (_2226) {
                        float _2228 = 0.23999999463558197f / _2205;
                        float _2229 = _2228 + -0.5f;
                        float _2230 = _2229 * _2223;
                        _2232 = _2230;
                      } else {
                        _2232 = 0.0f;
                      }
                    } else {
                      _2232 = _2223;
                    }
                    float _2233 = _2232 + 1.0f;
                    float _2234 = _2233 * _2181;
                    float _2235 = _2233 * _2182;
                    float _2236 = _2233 * _2183;
                    bool _2237 = (_2234 == _2235);
                    bool _2238 = (_2235 == _2236);
                    bool _2239 = _2237 && _2238;
                    do {
                      if (!_2239) {
                        float _2241 = _2234 * 2.0f;
                        float _2242 = _2241 - _2235;
                        float _2243 = _2242 - _2236;
                        float _2244 = _2182 - _2183;
                        float _2245 = _2244 * 1.7320507764816284f;
                        float _2246 = _2245 * _2233;
                        float _2247 = _2246 / _2243;
                        float _2248 = atan(_2247);
                        float _2249 = _2248 + 3.1415927410125732f;
                        float _2250 = _2248 + -3.1415927410125732f;
                        bool _2251 = (_2243 < 0.0f);
                        bool _2252 = (_2243 == 0.0f);
                        bool _2253 = (_2246 >= 0.0f);
                        bool _2254 = (_2246 < 0.0f);
                        bool _2255 = _2253 && _2251;
                        float _2256 = select(_2255, _2249, _2248);
                        bool _2257 = _2254 && _2251;
                        float _2258 = select(_2257, _2250, _2256);
                        bool _2259 = _2254 && _2252;
                        bool _2260 = _2253 && _2252;
                        float _2261 = _2258 * 57.2957763671875f;
                        float _2262 = select(_2259, -90.0f, _2261);
                        float _2263 = select(_2260, 90.0f, _2262);
                        _2265 = _2263;
                      } else {
                        _2265 = 0.0f;
                      }
                      bool _2266 = (_2265 < 0.0f);
                      float _2267 = _2265 + 360.0f;
                      float _2268 = select(_2266, _2267, _2265);
                      float _2269 = max(_2268, 0.0f);
                      float _2270 = min(_2269, 360.0f);
                      bool _2271 = (_2270 < -180.0f);
                      do {
                        if (_2271) {
                          float _2273 = _2270 + 360.0f;
                          _2279 = _2273;
                        } else {
                          bool _2275 = (_2270 > 180.0f);
                          if (_2275) {
                            float _2277 = _2270 + -360.0f;
                            _2279 = _2277;
                          } else {
                            _2279 = _2270;
                          }
                        }
                        bool _2280 = (_2279 > -67.5f);
                        bool _2281 = (_2279 < 67.5f);
                        bool _2282 = _2280 && _2281;
                        do {
                          if (_2282) {
                            float _2284 = _2279 + 67.5f;
                            float _2285 = _2284 * 0.029629629105329514f;
                            int _2286 = int(_2285);
                            float _2287 = float((int)(_2286));
                            float _2288 = _2285 - _2287;
                            float _2289 = _2288 * _2288;
                            float _2290 = _2289 * _2288;
                            bool _2291 = (_2286 == 3);
                            if (_2291) {
                              float _2293 = _2290 * 0.1666666716337204f;
                              float _2294 = _2289 * 0.5f;
                              float _2295 = _2288 * 0.5f;
                              float _2296 = 0.1666666716337204f - _2295;
                              float _2297 = _2296 + _2294;
                              float _2298 = _2297 - _2293;
                              _2318 = _2298;
                            } else {
                              bool _2300 = (_2286 == 2);
                              if (_2300) {
                                float _2302 = _2290 * 0.5f;
                                float _2303 = 0.6666666865348816f - _2289;
                                float _2304 = _2303 + _2302;
                                _2318 = _2304;
                              } else {
                                bool _2306 = (_2286 == 1);
                                if (_2306) {
                                  float _2308 = _2290 * -0.5f;
                                  float _2309 = _2289 + _2288;
                                  float _2310 = _2309 * 0.5f;
                                  float _2311 = _2308 + 0.1666666716337204f;
                                  float _2312 = _2311 + _2310;
                                  _2318 = _2312;
                                } else {
                                  bool _2314 = (_2286 == 0);
                                  float _2315 = _2290 * 0.1666666716337204f;
                                  float _2316 = select(_2314, _2315, 0.0f);
                                  _2318 = _2316;
                                }
                              }
                            }
                          } else {
                            _2318 = 0.0f;
                          }
                          float _2319 = 0.029999999329447746f - _2234;
                          float _2320 = _2192 * 0.27000001072883606f;
                          float _2321 = _2320 * _2319;
                          float _2322 = _2321 * _2318;
                          float _2323 = _2322 + _2234;
                          float _2324 = max(_2323, 0.0f);
                          float _2325 = max(_2235, 0.0f);
                          float _2326 = max(_2236, 0.0f);
                          float _2327 = min(_2324, 65535.0f);
                          float _2328 = min(_2325, 65535.0f);
                          float _2329 = min(_2326, 65535.0f);
                          float _2330 = _2327 * 1.4514392614364624f;
                          float _2331 = mad(-0.2365107536315918f, _2328, _2330);
                          float _2332 = mad(-0.21492856740951538f, _2329, _2331);
                          float _2333 = _2327 * -0.07655377686023712f;
                          float _2334 = mad(1.17622971534729f, _2328, _2333);
                          float _2335 = mad(-0.09967592358589172f, _2329, _2334);
                          float _2336 = _2327 * 0.008316148072481155f;
                          float _2337 = mad(-0.006032449658960104f, _2328, _2336);
                          float _2338 = mad(0.9977163076400757f, _2329, _2337);
                          float _2339 = max(_2332, 0.0f);
                          float _2340 = max(_2335, 0.0f);
                          float _2341 = max(_2338, 0.0f);
                          float _2342 = min(_2339, 65504.0f);
                          float _2343 = min(_2340, 65504.0f);
                          float _2344 = min(_2341, 65504.0f);
                          float _2345 = dot(float3(_2342, _2343, _2344), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
                          float _2346 = _2342 - _2345;
                          float _2347 = _2343 - _2345;
                          float _2348 = _2344 - _2345;
                          float _2349 = _2346 * 0.9599999785423279f;
                          float _2350 = _2347 * 0.9599999785423279f;
                          float _2351 = _2348 * 0.9599999785423279f;
                          float _2352 = _2349 + _2345;
                          float _2353 = _2350 + _2345;
                          float _2354 = _2351 + _2345;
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
                          float _2367 = max(_2352, 1.000000013351432e-10f);
                          float _2368 = log2(_2367);
                          float _2369 = _2368 * 0.3010300099849701f;
                          float _2370 = log2(cb0_008x);
                          float _2371 = _2370 * 0.3010300099849701f;
                          bool _2372 = !(_2369 <= _2371);
                          do {
                            if (!_2372) {
                              float _2374 = log2(cb0_008y);
                              float _2375 = _2374 * 0.3010300099849701f;
                              _2440 = _2375;
                            } else {
                              bool _2377 = (_2369 > _2371);
                              float _2378 = log2(cb0_009x);
                              float _2379 = _2378 * 0.3010300099849701f;
                              bool _2380 = (_2369 < _2379);
                              bool _2381 = _2377 && _2380;
                              if (_2381) {
                                float _2383 = _2368 - _2370;
                                float _2384 = _2383 * 0.9030900001525879f;
                                float _2385 = _2378 - _2370;
                                float _2386 = _2385 * 0.3010300099849701f;
                                float _2387 = _2384 / _2386;
                                int _2388 = int(_2387);
                                float _2389 = float((int)(_2388));
                                float _2390 = _2387 - _2389;
                                float _2392 = _15[_2388];
                                int _2393 = _2388 + 1;
                                float _2395 = _15[_2393];
                                int _2396 = _2388 + 2;
                                float _2398 = _15[_2396];
                                float _2399 = _2390 * _2390;
                                float _2400 = _2392 * 0.5f;
                                float _2401 = mad(_2395, -1.0f, _2400);
                                float _2402 = mad(_2398, 0.5f, _2401);
                                float _2403 = _2395 - _2392;
                                float _2404 = mad(_2395, 0.5f, _2400);
                                float _2405 = dot(float3(_2399, _2390, 1.0f), float3(_2402, _2403, _2404));
                                _2440 = _2405;
                              } else {
                                bool _2407 = !(_2369 >= _2379);
                                do {
                                  if (!_2407) {
                                    float _2409 = log2(cb0_008z);
                                    float _2410 = _2409 * 0.3010300099849701f;
                                    bool _2411 = (_2369 < _2410);
                                    if (_2411) {
                                      float _2413 = _2368 - _2378;
                                      float _2414 = _2413 * 0.9030900001525879f;
                                      float _2415 = _2409 - _2378;
                                      float _2416 = _2415 * 0.3010300099849701f;
                                      float _2417 = _2414 / _2416;
                                      int _2418 = int(_2417);
                                      float _2419 = float((int)(_2418));
                                      float _2420 = _2417 - _2419;
                                      float _2422 = _16[_2418];
                                      int _2423 = _2418 + 1;
                                      float _2425 = _16[_2423];
                                      int _2426 = _2418 + 2;
                                      float _2428 = _16[_2426];
                                      float _2429 = _2420 * _2420;
                                      float _2430 = _2422 * 0.5f;
                                      float _2431 = mad(_2425, -1.0f, _2430);
                                      float _2432 = mad(_2428, 0.5f, _2431);
                                      float _2433 = _2425 - _2422;
                                      float _2434 = mad(_2425, 0.5f, _2430);
                                      float _2435 = dot(float3(_2429, _2420, 1.0f), float3(_2432, _2433, _2434));
                                      _2440 = _2435;
                                      break;
                                    }
                                  }
                                  float _2437 = log2(cb0_008w);
                                  float _2438 = _2437 * 0.3010300099849701f;
                                  _2440 = _2438;
                                } while (false);
                              }
                            }
                            float _2441 = _2440 * 3.321928024291992f;
                            float _2442 = exp2(_2441);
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
                            float _2455 = max(_2353, 1.000000013351432e-10f);
                            float _2456 = log2(_2455);
                            float _2457 = _2456 * 0.3010300099849701f;
                            bool _2458 = !(_2457 <= _2371);
                            do {
                              if (!_2458) {
                                float _2460 = log2(cb0_008y);
                                float _2461 = _2460 * 0.3010300099849701f;
                                _2526 = _2461;
                              } else {
                                bool _2463 = (_2457 > _2371);
                                float _2464 = log2(cb0_009x);
                                float _2465 = _2464 * 0.3010300099849701f;
                                bool _2466 = (_2457 < _2465);
                                bool _2467 = _2463 && _2466;
                                if (_2467) {
                                  float _2469 = _2456 - _2370;
                                  float _2470 = _2469 * 0.9030900001525879f;
                                  float _2471 = _2464 - _2370;
                                  float _2472 = _2471 * 0.3010300099849701f;
                                  float _2473 = _2470 / _2472;
                                  int _2474 = int(_2473);
                                  float _2475 = float((int)(_2474));
                                  float _2476 = _2473 - _2475;
                                  float _2478 = _11[_2474];
                                  int _2479 = _2474 + 1;
                                  float _2481 = _11[_2479];
                                  int _2482 = _2474 + 2;
                                  float _2484 = _11[_2482];
                                  float _2485 = _2476 * _2476;
                                  float _2486 = _2478 * 0.5f;
                                  float _2487 = mad(_2481, -1.0f, _2486);
                                  float _2488 = mad(_2484, 0.5f, _2487);
                                  float _2489 = _2481 - _2478;
                                  float _2490 = mad(_2481, 0.5f, _2486);
                                  float _2491 = dot(float3(_2485, _2476, 1.0f), float3(_2488, _2489, _2490));
                                  _2526 = _2491;
                                } else {
                                  bool _2493 = !(_2457 >= _2465);
                                  do {
                                    if (!_2493) {
                                      float _2495 = log2(cb0_008z);
                                      float _2496 = _2495 * 0.3010300099849701f;
                                      bool _2497 = (_2457 < _2496);
                                      if (_2497) {
                                        float _2499 = _2456 - _2464;
                                        float _2500 = _2499 * 0.9030900001525879f;
                                        float _2501 = _2495 - _2464;
                                        float _2502 = _2501 * 0.3010300099849701f;
                                        float _2503 = _2500 / _2502;
                                        int _2504 = int(_2503);
                                        float _2505 = float((int)(_2504));
                                        float _2506 = _2503 - _2505;
                                        float _2508 = _12[_2504];
                                        int _2509 = _2504 + 1;
                                        float _2511 = _12[_2509];
                                        int _2512 = _2504 + 2;
                                        float _2514 = _12[_2512];
                                        float _2515 = _2506 * _2506;
                                        float _2516 = _2508 * 0.5f;
                                        float _2517 = mad(_2511, -1.0f, _2516);
                                        float _2518 = mad(_2514, 0.5f, _2517);
                                        float _2519 = _2511 - _2508;
                                        float _2520 = mad(_2511, 0.5f, _2516);
                                        float _2521 = dot(float3(_2515, _2506, 1.0f), float3(_2518, _2519, _2520));
                                        _2526 = _2521;
                                        break;
                                      }
                                    }
                                    float _2523 = log2(cb0_008w);
                                    float _2524 = _2523 * 0.3010300099849701f;
                                    _2526 = _2524;
                                  } while (false);
                                }
                              }
                              float _2527 = _2526 * 3.321928024291992f;
                              float _2528 = exp2(_2527);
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
                              float _2541 = max(_2354, 1.000000013351432e-10f);
                              float _2542 = log2(_2541);
                              float _2543 = _2542 * 0.3010300099849701f;
                              bool _2544 = !(_2543 <= _2371);
                              do {
                                if (!_2544) {
                                  float _2546 = log2(cb0_008y);
                                  float _2547 = _2546 * 0.3010300099849701f;
                                  _2612 = _2547;
                                } else {
                                  bool _2549 = (_2543 > _2371);
                                  float _2550 = log2(cb0_009x);
                                  float _2551 = _2550 * 0.3010300099849701f;
                                  bool _2552 = (_2543 < _2551);
                                  bool _2553 = _2549 && _2552;
                                  if (_2553) {
                                    float _2555 = _2542 - _2370;
                                    float _2556 = _2555 * 0.9030900001525879f;
                                    float _2557 = _2550 - _2370;
                                    float _2558 = _2557 * 0.3010300099849701f;
                                    float _2559 = _2556 / _2558;
                                    int _2560 = int(_2559);
                                    float _2561 = float((int)(_2560));
                                    float _2562 = _2559 - _2561;
                                    float _2564 = _13[_2560];
                                    int _2565 = _2560 + 1;
                                    float _2567 = _13[_2565];
                                    int _2568 = _2560 + 2;
                                    float _2570 = _13[_2568];
                                    float _2571 = _2562 * _2562;
                                    float _2572 = _2564 * 0.5f;
                                    float _2573 = mad(_2567, -1.0f, _2572);
                                    float _2574 = mad(_2570, 0.5f, _2573);
                                    float _2575 = _2567 - _2564;
                                    float _2576 = mad(_2567, 0.5f, _2572);
                                    float _2577 = dot(float3(_2571, _2562, 1.0f), float3(_2574, _2575, _2576));
                                    _2612 = _2577;
                                  } else {
                                    bool _2579 = !(_2543 >= _2551);
                                    do {
                                      if (!_2579) {
                                        float _2581 = log2(cb0_008z);
                                        float _2582 = _2581 * 0.3010300099849701f;
                                        bool _2583 = (_2543 < _2582);
                                        if (_2583) {
                                          float _2585 = _2542 - _2550;
                                          float _2586 = _2585 * 0.9030900001525879f;
                                          float _2587 = _2581 - _2550;
                                          float _2588 = _2587 * 0.3010300099849701f;
                                          float _2589 = _2586 / _2588;
                                          int _2590 = int(_2589);
                                          float _2591 = float((int)(_2590));
                                          float _2592 = _2589 - _2591;
                                          float _2594 = _14[_2590];
                                          int _2595 = _2590 + 1;
                                          float _2597 = _14[_2595];
                                          int _2598 = _2590 + 2;
                                          float _2600 = _14[_2598];
                                          float _2601 = _2592 * _2592;
                                          float _2602 = _2594 * 0.5f;
                                          float _2603 = mad(_2597, -1.0f, _2602);
                                          float _2604 = mad(_2600, 0.5f, _2603);
                                          float _2605 = _2597 - _2594;
                                          float _2606 = mad(_2597, 0.5f, _2602);
                                          float _2607 = dot(float3(_2601, _2592, 1.0f), float3(_2604, _2605, _2606));
                                          _2612 = _2607;
                                          break;
                                        }
                                      }
                                      float _2609 = log2(cb0_008w);
                                      float _2610 = _2609 * 0.3010300099849701f;
                                      _2612 = _2610;
                                    } while (false);
                                  }
                                }
                                float _2613 = _2612 * 3.321928024291992f;
                                float _2614 = exp2(_2613);
                                float _2615 = _2442 - cb0_008y;
                                float _2616 = cb0_008w - cb0_008y;
                                float _2617 = _2615 / _2616;
                                float _2618 = _2528 - cb0_008y;
                                float _2619 = _2618 / _2616;
                                float _2620 = _2614 - cb0_008y;
                                float _2621 = _2620 / _2616;
                                float _2622 = _2617 * 0.6624541878700256f;
                                float _2623 = mad(0.13400420546531677f, _2619, _2622);
                                float _2624 = mad(0.15618768334388733f, _2621, _2623);
                                float _2625 = _2617 * 0.2722287178039551f;
                                float _2626 = mad(0.6740817427635193f, _2619, _2625);
                                float _2627 = mad(0.053689517080783844f, _2621, _2626);
                                float _2628 = _2617 * -0.005574649665504694f;
                                float _2629 = mad(0.00406073359772563f, _2619, _2628);
                                float _2630 = mad(1.0103391408920288f, _2621, _2629);
                                float _2631 = _2624 * 1.6410233974456787f;
                                float _2632 = mad(-0.32480329275131226f, _2627, _2631);
                                float _2633 = mad(-0.23642469942569733f, _2630, _2632);
                                float _2634 = _2624 * -0.663662850856781f;
                                float _2635 = mad(1.6153316497802734f, _2627, _2634);
                                float _2636 = mad(0.016756348311901093f, _2630, _2635);
                                float _2637 = _2624 * 0.011721894145011902f;
                                float _2638 = mad(-0.008284442126750946f, _2627, _2637);
                                float _2639 = mad(0.9883948564529419f, _2630, _2638);
                                float _2640 = max(_2633, 0.0f);
                                float _2641 = max(_2636, 0.0f);
                                float _2642 = max(_2639, 0.0f);
                                float _2643 = min(_2640, 1.0f);
                                float _2644 = min(_2641, 1.0f);
                                float _2645 = min(_2642, 1.0f);
                                float _2646 = _2643 * 0.6624541878700256f;
                                float _2647 = mad(0.13400420546531677f, _2644, _2646);
                                float _2648 = mad(0.15618768334388733f, _2645, _2647);
                                float _2649 = _2643 * 0.2722287178039551f;
                                float _2650 = mad(0.6740817427635193f, _2644, _2649);
                                float _2651 = mad(0.053689517080783844f, _2645, _2650);
                                float _2652 = _2643 * -0.005574649665504694f;
                                float _2653 = mad(0.00406073359772563f, _2644, _2652);
                                float _2654 = mad(1.0103391408920288f, _2645, _2653);
                                float _2655 = _2648 * 1.6410233974456787f;
                                float _2656 = mad(-0.32480329275131226f, _2651, _2655);
                                float _2657 = mad(-0.23642469942569733f, _2654, _2656);
                                float _2658 = _2648 * -0.663662850856781f;
                                float _2659 = mad(1.6153316497802734f, _2651, _2658);
                                float _2660 = mad(0.016756348311901093f, _2654, _2659);
                                float _2661 = _2648 * 0.011721894145011902f;
                                float _2662 = mad(-0.008284442126750946f, _2651, _2661);
                                float _2663 = mad(0.9883948564529419f, _2654, _2662);
                                float _2664 = max(_2657, 0.0f);
                                float _2665 = max(_2660, 0.0f);
                                float _2666 = max(_2663, 0.0f);
                                float _2667 = min(_2664, 65535.0f);
                                float _2668 = min(_2665, 65535.0f);
                                float _2669 = min(_2666, 65535.0f);
                                float _2670 = _2667 * cb0_008w;
                                float _2671 = _2668 * cb0_008w;
                                float _2672 = _2669 * cb0_008w;
                                float _2673 = max(_2670, 0.0f);
                                float _2674 = max(_2671, 0.0f);
                                float _2675 = max(_2672, 0.0f);
                                float _2676 = min(_2673, 65535.0f);
                                float _2677 = min(_2674, 65535.0f);
                                float _2678 = min(_2675, 65535.0f);
                                bool _2679 = (cb0_041w == 6);
                                do {
                                  if (!_2679) {
                                    float _2681 = _2676 * _61;
                                    float _2682 = mad(_62, _2677, _2681);
                                    float _2683 = mad(_63, _2678, _2682);
                                    float _2684 = _2676 * _64;
                                    float _2685 = mad(_65, _2677, _2684);
                                    float _2686 = mad(_66, _2678, _2685);
                                    float _2687 = _2676 * _67;
                                    float _2688 = mad(_68, _2677, _2687);
                                    float _2689 = mad(_69, _2678, _2688);
                                    _2691 = _2683;
                                    _2692 = _2686;
                                    _2693 = _2689;
                                  } else {
                                    _2691 = _2676;
                                    _2692 = _2677;
                                    _2693 = _2678;
                                  }
                                  float _2694 = _2691 * 9.999999747378752e-05f;
                                  float _2695 = _2692 * 9.999999747378752e-05f;
                                  float _2696 = _2693 * 9.999999747378752e-05f;
                                  float _2697 = log2(_2694);
                                  float _2698 = log2(_2695);
                                  float _2699 = log2(_2696);
                                  float _2700 = _2697 * 0.1593017578125f;
                                  float _2701 = _2698 * 0.1593017578125f;
                                  float _2702 = _2699 * 0.1593017578125f;
                                  float _2703 = exp2(_2700);
                                  float _2704 = exp2(_2701);
                                  float _2705 = exp2(_2702);
                                  float _2706 = _2703 * 18.8515625f;
                                  float _2707 = _2704 * 18.8515625f;
                                  float _2708 = _2705 * 18.8515625f;
                                  float _2709 = _2706 + 0.8359375f;
                                  float _2710 = _2707 + 0.8359375f;
                                  float _2711 = _2708 + 0.8359375f;
                                  float _2712 = _2703 * 18.6875f;
                                  float _2713 = _2704 * 18.6875f;
                                  float _2714 = _2705 * 18.6875f;
                                  float _2715 = _2712 + 1.0f;
                                  float _2716 = _2713 + 1.0f;
                                  float _2717 = _2714 + 1.0f;
                                  float _2718 = 1.0f / _2715;
                                  float _2719 = 1.0f / _2716;
                                  float _2720 = 1.0f / _2717;
                                  float _2721 = _2718 * _2709;
                                  float _2722 = _2719 * _2710;
                                  float _2723 = _2720 * _2711;
                                  float _2724 = log2(_2721);
                                  float _2725 = log2(_2722);
                                  float _2726 = log2(_2723);
                                  float _2727 = _2724 * 78.84375f;
                                  float _2728 = _2725 * 78.84375f;
                                  float _2729 = _2726 * 78.84375f;
                                  float _2730 = exp2(_2727);
                                  float _2731 = exp2(_2728);
                                  float _2732 = exp2(_2729);
                                  _2870 = _2730;
                                  _2871 = _2731;
                                  _2872 = _2732;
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
          bool _2734 = (cb0_041w == 7);
          if (_2734) {
            float _2748 = (WorkingColorSpace_128[0].x) * _975;
            float _2749 = mad((WorkingColorSpace_128[0].y), _976, _2748);
            float _2750 = mad((WorkingColorSpace_128[0].z), _977, _2749);
            float _2751 = (WorkingColorSpace_128[1].x) * _975;
            float _2752 = mad((WorkingColorSpace_128[1].y), _976, _2751);
            float _2753 = mad((WorkingColorSpace_128[1].z), _977, _2752);
            float _2754 = (WorkingColorSpace_128[2].x) * _975;
            float _2755 = mad((WorkingColorSpace_128[2].y), _976, _2754);
            float _2756 = mad((WorkingColorSpace_128[2].z), _977, _2755);
            float _2757 = _2750 * _61;
            float _2758 = mad(_62, _2753, _2757);
            float _2759 = mad(_63, _2756, _2758);
            float _2760 = _2750 * _64;
            float _2761 = mad(_65, _2753, _2760);
            float _2762 = mad(_66, _2756, _2761);
            float _2763 = _2750 * _67;
            float _2764 = mad(_68, _2753, _2763);
            float _2765 = mad(_69, _2756, _2764);
            float _2766 = _2759 * 9.999999747378752e-05f;
            float _2767 = _2762 * 9.999999747378752e-05f;
            float _2768 = _2765 * 9.999999747378752e-05f;
            float _2769 = log2(_2766);
            float _2770 = log2(_2767);
            float _2771 = log2(_2768);
            float _2772 = _2769 * 0.1593017578125f;
            float _2773 = _2770 * 0.1593017578125f;
            float _2774 = _2771 * 0.1593017578125f;
            float _2775 = exp2(_2772);
            float _2776 = exp2(_2773);
            float _2777 = exp2(_2774);
            float _2778 = _2775 * 18.8515625f;
            float _2779 = _2776 * 18.8515625f;
            float _2780 = _2777 * 18.8515625f;
            float _2781 = _2778 + 0.8359375f;
            float _2782 = _2779 + 0.8359375f;
            float _2783 = _2780 + 0.8359375f;
            float _2784 = _2775 * 18.6875f;
            float _2785 = _2776 * 18.6875f;
            float _2786 = _2777 * 18.6875f;
            float _2787 = _2784 + 1.0f;
            float _2788 = _2785 + 1.0f;
            float _2789 = _2786 + 1.0f;
            float _2790 = 1.0f / _2787;
            float _2791 = 1.0f / _2788;
            float _2792 = 1.0f / _2789;
            float _2793 = _2790 * _2781;
            float _2794 = _2791 * _2782;
            float _2795 = _2792 * _2783;
            float _2796 = log2(_2793);
            float _2797 = log2(_2794);
            float _2798 = log2(_2795);
            float _2799 = _2796 * 78.84375f;
            float _2800 = _2797 * 78.84375f;
            float _2801 = _2798 * 78.84375f;
            float _2802 = exp2(_2799);
            float _2803 = exp2(_2800);
            float _2804 = exp2(_2801);
            _2870 = _2802;
            _2871 = _2803;
            _2872 = _2804;
          } else {
            bool _2806 = (cb0_041w == 8);
            if (!_2806) {
              bool _2808 = (cb0_041w == 9);
              if (_2808) {
                float _2822 = (WorkingColorSpace_128[0].x) * _963;
                float _2823 = mad((WorkingColorSpace_128[0].y), _964, _2822);
                float _2824 = mad((WorkingColorSpace_128[0].z), _965, _2823);
                float _2825 = (WorkingColorSpace_128[1].x) * _963;
                float _2826 = mad((WorkingColorSpace_128[1].y), _964, _2825);
                float _2827 = mad((WorkingColorSpace_128[1].z), _965, _2826);
                float _2828 = (WorkingColorSpace_128[2].x) * _963;
                float _2829 = mad((WorkingColorSpace_128[2].y), _964, _2828);
                float _2830 = mad((WorkingColorSpace_128[2].z), _965, _2829);
                float _2831 = _2824 * _61;
                float _2832 = mad(_62, _2827, _2831);
                float _2833 = mad(_63, _2830, _2832);
                float _2834 = _2824 * _64;
                float _2835 = mad(_65, _2827, _2834);
                float _2836 = mad(_66, _2830, _2835);
                float _2837 = _2824 * _67;
                float _2838 = mad(_68, _2827, _2837);
                float _2839 = mad(_69, _2830, _2838);
                _2870 = _2833;
                _2871 = _2836;
                _2872 = _2839;
              } else {
                float _2841 = (WorkingColorSpace_128[0].x) * _1063;
                float _2842 = mad((WorkingColorSpace_128[0].y), _1064, _2841);
                float _2843 = mad((WorkingColorSpace_128[0].z), _1065, _2842);
                float _2844 = (WorkingColorSpace_128[1].x) * _1063;
                float _2845 = mad((WorkingColorSpace_128[1].y), _1064, _2844);
                float _2846 = mad((WorkingColorSpace_128[1].z), _1065, _2845);
                float _2847 = (WorkingColorSpace_128[2].x) * _1063;
                float _2848 = mad((WorkingColorSpace_128[2].y), _1064, _2847);
                float _2849 = mad((WorkingColorSpace_128[2].z), _1065, _2848);
                float _2850 = _2843 * _61;
                float _2851 = mad(_62, _2846, _2850);
                float _2852 = mad(_63, _2849, _2851);
                float _2853 = _2843 * _64;
                float _2854 = mad(_65, _2846, _2853);
                float _2855 = mad(_66, _2849, _2854);
                float _2856 = _2843 * _67;
                float _2857 = mad(_68, _2846, _2856);
                float _2858 = mad(_69, _2849, _2857);
                float _2860 = log2(_2852);
                float _2861 = log2(_2855);
                float _2862 = log2(_2858);
                float _2863 = _2860 * cb0_041z;
                float _2864 = _2861 * cb0_041z;
                float _2865 = _2862 * cb0_041z;
                float _2866 = exp2(_2863);
                float _2867 = exp2(_2864);
                float _2868 = exp2(_2865);
                _2870 = _2866;
                _2871 = _2867;
                _2872 = _2868;
              }
            } else {
              _2870 = _975;
              _2871 = _976;
              _2872 = _977;
            }
          }
        }
      }
    }
  }
  float _2873 = _2870 * 0.9523810148239136f;
  float _2874 = _2871 * 0.9523810148239136f;
  float _2875 = _2872 * 0.9523810148239136f;
  u0[int3((uint)(SV_DispatchThreadID.x), (uint)(SV_DispatchThreadID.y), (uint)(SV_DispatchThreadID.z))] = float4(_2873, _2874, _2875, 0.0f);
}

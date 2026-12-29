// Cronos: The New Dawn (buildid 27089355), PostProcessCombineLUTs without grading LUTs: generic OutputDevice, used in HDR, pixel shader.
#include "./lutbuilder.hlsli"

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
};

cbuffer cb1 : register(b1) {
  float4 WorkingColorSpace_000[4] : packoffset(c000.x);
  float4 WorkingColorSpace_064[4] : packoffset(c004.x);
  float4 WorkingColorSpace_128[4] : packoffset(c008.x);
  float4 WorkingColorSpace_192[4] : packoffset(c012.x);
  float4 WorkingColorSpace_256[4] : packoffset(c016.x);
  int WorkingColorSpace_320 : packoffset(c020.x);  // WorkingColorSpace.bIsSRGB
};

float4 main(
  noperspective float2 TEXCOORD : TEXCOORD,
  noperspective float4 SV_Position : SV_Position,
  nointerpolation uint SV_RenderTargetArrayIndex : SV_RenderTargetArrayIndex
) : SV_Target {
  float4 SV_Target;
  float _8[6];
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
  float _22 = 0.5f / cb0_036x;
  float _23 = TEXCOORD.x - _22;
  float _24 = TEXCOORD.y - _22;
  float _25 = cb0_036x * _23;
  float _26 = cb0_036x * _24;
  float _27 = cb0_036x + -1.0f;
  float _28 = _25 / _27;
  float _29 = _26 / _27;
  float _30 = float((uint)(int)(SV_RenderTargetArrayIndex));
  float _31 = _30 / _27;
  bool _34 = (cb0_042x == 1);
  float _51;
  float _52;
  float _53;
  float _54;
  float _55;
  float _56;
  float _57;
  float _58;
  float _59;
  float _117;
  float _118;
  float _119;
  float _642;
  float _675;
  float _689;
  float _753;
  float _997;
  float _998;
  float _999;
  float _1015;
  float _1016;
  float _1017;
  float _1053;
  float _1054;
  float _1055;
  float _1095;
  float _1096;
  float _1097;
  float _1108;
  float _1119;
  float _1242;
  float _1243;
  float _1244;
  float _1260;
  float _1261;
  float _1262;
  float _1298;
  float _1299;
  float _1300;
  float _1365;
  float _1380;
  float _1395;
  float _1403;
  float _1404;
  float _1405;
  float _1472;
  float _1505;
  float _1519;
  float _1558;
  float _1680;
  float _1766;
  float _1840;
  float _1919;
  float _1920;
  float _1921;
  float _1994;
  float _1995;
  float _1996;
  float _2011;
  float _2012;
  float _2013;
  float _2048;
  float _2049;
  float _2050;
  float _2115;
  float _2130;
  float _2145;
  float _2153;
  float _2154;
  float _2155;
  float _2222;
  float _2255;
  float _2269;
  float _2308;
  float _2430;
  float _2516;
  float _2602;
  float _2681;
  float _2682;
  float _2683;
  float _2860;
  float _2861;
  float _2862;
  if (!_34) {
    bool _36 = (cb0_042x == 2);
    if (!_36) {
      bool _38 = (cb0_042x == 3);
      if (!_38) {
        bool _40 = (cb0_042x == 4);
        float _41 = select(_40, 1.0f, 1.705051064491272f);
        float _42 = select(_40, 0.0f, -0.6217921376228333f);
        float _43 = select(_40, 0.0f, -0.0832589864730835f);
        float _44 = select(_40, 0.0f, -0.13025647401809692f);
        float _45 = select(_40, 1.0f, 1.140804648399353f);
        float _46 = select(_40, 0.0f, -0.010548308491706848f);
        float _47 = select(_40, 0.0f, -0.024003351107239723f);
        float _48 = select(_40, 0.0f, -0.1289689838886261f);
        float _49 = select(_40, 1.0f, 1.1529725790023804f);
        _51 = _41;
        _52 = _42;
        _53 = _43;
        _54 = _44;
        _55 = _45;
        _56 = _46;
        _57 = _47;
        _58 = _48;
        _59 = _49;
      } else {
        _51 = 0.6954522132873535f;
        _52 = 0.14067870378494263f;
        _53 = 0.16386906802654266f;
        _54 = 0.044794563204050064f;
        _55 = 0.8596711158752441f;
        _56 = 0.0955343171954155f;
        _57 = -0.005525882821530104f;
        _58 = 0.004025210160762072f;
        _59 = 1.0015007257461548f;
      }
    } else {
      _51 = 1.0258246660232544f;
      _52 = -0.020053181797266006f;
      _53 = -0.005771636962890625f;
      _54 = -0.002234415616840124f;
      _55 = 1.0045864582061768f;
      _56 = -0.002352118492126465f;
      _57 = -0.005013350863009691f;
      _58 = -0.025290070101618767f;
      _59 = 1.0303035974502563f;
    }
  } else {
    _51 = 1.3792141675949097f;
    _52 = -0.30886411666870117f;
    _53 = -0.0703500509262085f;
    _54 = -0.06933490186929703f;
    _55 = 1.08229660987854f;
    _56 = -0.012961871922016144f;
    _57 = -0.0021590073592960835f;
    _58 = -0.0454593189060688f;
    _59 = 1.0476183891296387f;
  }
  bool _62 = ((uint)cb0_041w > (uint)2);
  [branch]
  if (_62) {
    float _64 = log2(_28);
    float _65 = log2(_29);
    float _66 = log2(_31);
    float _67 = _64 * 0.012683313339948654f;
    float _68 = _65 * 0.012683313339948654f;
    float _69 = _66 * 0.012683313339948654f;
    float _70 = exp2(_67);
    float _71 = exp2(_68);
    float _72 = exp2(_69);
    float _73 = _70 + -0.8359375f;
    float _74 = _71 + -0.8359375f;
    float _75 = _72 + -0.8359375f;
    float _76 = max(0.0f, _73);
    float _77 = max(0.0f, _74);
    float _78 = max(0.0f, _75);
    float _79 = _70 * 18.6875f;
    float _80 = _71 * 18.6875f;
    float _81 = _72 * 18.6875f;
    float _82 = 18.8515625f - _79;
    float _83 = 18.8515625f - _80;
    float _84 = 18.8515625f - _81;
    float _85 = _76 / _82;
    float _86 = _77 / _83;
    float _87 = _78 / _84;
    float _88 = log2(_85);
    float _89 = log2(_86);
    float _90 = log2(_87);
    float _91 = _88 * 6.277394771575928f;
    float _92 = _89 * 6.277394771575928f;
    float _93 = _90 * 6.277394771575928f;
    float _94 = exp2(_91);
    float _95 = exp2(_92);
    float _96 = exp2(_93);
    float _97 = _94 * 100.0f;
    float _98 = _95 * 100.0f;
    float _99 = _96 * 100.0f;
    _117 = _97;
    _118 = _98;
    _119 = _99;
  } else {
    float _101 = _28 + -0.4340175986289978f;
    float _102 = _29 + -0.4340175986289978f;
    float _103 = _31 + -0.4340175986289978f;
    float _104 = _101 * 14.0f;
    float _105 = _102 * 14.0f;
    float _106 = _103 * 14.0f;
    float _107 = exp2(_104);
    float _108 = exp2(_105);
    float _109 = exp2(_106);
    float _110 = _107 * 0.18000000715255737f;
    float _111 = _108 * 0.18000000715255737f;
    float _112 = _109 * 0.18000000715255737f;
    float _113 = _110 + -0.002667719265446067f;
    float _114 = _111 + -0.002667719265446067f;
    float _115 = _112 + -0.002667719265446067f;
    _117 = _113;
    _118 = _114;
    _119 = _115;
  }
  float _132 = (WorkingColorSpace_128[0].x) * _117;
  float _133 = mad((WorkingColorSpace_128[0].y), _118, _132);
  float _134 = mad((WorkingColorSpace_128[0].z), _119, _133);
  float _135 = (WorkingColorSpace_128[1].x) * _117;
  float _136 = mad((WorkingColorSpace_128[1].y), _118, _135);
  float _137 = mad((WorkingColorSpace_128[1].z), _119, _136);
  float _138 = (WorkingColorSpace_128[2].x) * _117;
  float _139 = mad((WorkingColorSpace_128[2].y), _118, _138);
  float _140 = mad((WorkingColorSpace_128[2].z), _119, _139);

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
    if (unrealengine::lutbuilder::TryApplyCustomLUTBuilder(float3(_134, _137, _140), custom_config, output)) {
      return output;
    }
  }

  float _141 = dot(float3(_134, _137, _140), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _142 = _134 / _141;
  float _143 = _137 / _141;
  float _144 = _140 / _141;
  float _145 = _142 + -1.0f;
  float _146 = _143 + -1.0f;
  float _147 = _144 + -1.0f;
  float _148 = dot(float3(_145, _146, _147), float3(_145, _146, _147));
  float _149 = _148 * -4.0f;
  float _150 = exp2(_149);
  float _151 = 1.0f - _150;
  float _154 = _141 * _141;
  float _155 = _154 * -4.0f;
  float _156 = _155 * cb0_037w;
  float _157 = exp2(_156);
  float _158 = 1.0f - _157;
  float _159 = _158 * _151;
  float _160 = _134 * 1.3704125881195068f;
  float _161 = mad(-0.3292922377586365f, _137, _160);
  float _162 = mad(-0.06368321925401688f, _140, _161);
  float _163 = _134 * -0.08343357592821121f;
  float _164 = mad(1.0970927476882935f, _137, _163);
  float _165 = mad(-0.010861365124583244f, _140, _164);
  float _166 = _134 * -0.02579331398010254f;
  float _167 = mad(-0.09862580895423889f, _137, _166);
  float _168 = mad(1.2036951780319214f, _140, _167);
  float _169 = _162 - _134;
  float _170 = _165 - _137;
  float _171 = _168 - _140;
  float _172 = _169 * _159;
  float _173 = _170 * _159;
  float _174 = _171 * _159;
  float _175 = _172 + _134;
  float _176 = _173 + _137;
  float _177 = _174 + _140;
  float _178 = dot(float3(_175, _176, _177), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _189 = cb0_020x + cb0_025x;
  float _190 = cb0_020y + cb0_025y;
  float _191 = cb0_020z + cb0_025z;
  float _192 = cb0_020w + cb0_025w;
  float _203 = cb0_019x * cb0_024x;
  float _204 = cb0_019y * cb0_024y;
  float _205 = cb0_019z * cb0_024z;
  float _206 = cb0_019w * cb0_024w;
  float _217 = cb0_018x * cb0_023x;
  float _218 = cb0_018y * cb0_023y;
  float _219 = cb0_018z * cb0_023z;
  float _220 = cb0_018w * cb0_023w;
  float _231 = cb0_017x * cb0_022x;
  float _232 = cb0_017y * cb0_022y;
  float _233 = cb0_017z * cb0_022z;
  float _234 = cb0_017w * cb0_022w;
  float _245 = cb0_016x * cb0_021x;
  float _246 = cb0_016y * cb0_021y;
  float _247 = cb0_016z * cb0_021z;
  float _248 = cb0_016w * cb0_021w;
  float _249 = _245 * _248;
  float _250 = _246 * _248;
  float _251 = _247 * _248;
  float _252 = _175 - _178;
  float _253 = _176 - _178;
  float _254 = _177 - _178;
  float _255 = _249 * _252;
  float _256 = _250 * _253;
  float _257 = _251 * _254;
  float _258 = _255 + _178;
  float _259 = _256 + _178;
  float _260 = _257 + _178;
  float _261 = max(0.0f, _258);
  float _262 = max(0.0f, _259);
  float _263 = max(0.0f, _260);
  float _264 = _231 * _234;
  float _265 = _232 * _234;
  float _266 = _233 * _234;
  float _267 = _261 * 5.55555534362793f;
  float _268 = _262 * 5.55555534362793f;
  float _269 = _263 * 5.55555534362793f;
  float _270 = log2(_267);
  float _271 = log2(_268);
  float _272 = log2(_269);
  float _273 = _264 * _270;
  float _274 = _265 * _271;
  float _275 = _266 * _272;
  float _276 = exp2(_273);
  float _277 = exp2(_274);
  float _278 = exp2(_275);
  float _279 = _276 * 0.18000000715255737f;
  float _280 = _277 * 0.18000000715255737f;
  float _281 = _278 * 0.18000000715255737f;
  float _282 = _217 * _220;
  float _283 = _218 * _220;
  float _284 = _219 * _220;
  float _285 = 1.0f / _282;
  float _286 = 1.0f / _283;
  float _287 = 1.0f / _284;
  float _288 = log2(_279);
  float _289 = log2(_280);
  float _290 = log2(_281);
  float _291 = _288 * _285;
  float _292 = _289 * _286;
  float _293 = _290 * _287;
  float _294 = exp2(_291);
  float _295 = exp2(_292);
  float _296 = exp2(_293);
  float _297 = _203 * _206;
  float _298 = _204 * _206;
  float _299 = _205 * _206;
  float _300 = _297 * _294;
  float _301 = _298 * _295;
  float _302 = _299 * _296;
  float _303 = _189 + _192;
  float _304 = _190 + _192;
  float _305 = _191 + _192;
  float _306 = _303 + _300;
  float _307 = _304 + _301;
  float _308 = _305 + _302;
  float _310 = _178 / cb0_036w;
  float _311 = saturate(_310);
  float _312 = _311 * 2.0f;
  float _313 = 3.0f - _312;
  float _314 = _311 * _311;
  float _315 = _314 * _313;
  float _316 = 1.0f - _315;
  float _322 = cb0_020x + cb0_035x;
  float _323 = cb0_020y + cb0_035y;
  float _324 = cb0_020z + cb0_035z;
  float _325 = cb0_020w + cb0_035w;
  float _331 = cb0_019x * cb0_034x;
  float _332 = cb0_019y * cb0_034y;
  float _333 = cb0_019z * cb0_034z;
  float _334 = cb0_019w * cb0_034w;
  float _340 = cb0_018x * cb0_033x;
  float _341 = cb0_018y * cb0_033y;
  float _342 = cb0_018z * cb0_033z;
  float _343 = cb0_018w * cb0_033w;
  float _349 = cb0_017x * cb0_032x;
  float _350 = cb0_017y * cb0_032y;
  float _351 = cb0_017z * cb0_032z;
  float _352 = cb0_017w * cb0_032w;
  float _358 = cb0_016x * cb0_031x;
  float _359 = cb0_016y * cb0_031y;
  float _360 = cb0_016z * cb0_031z;
  float _361 = cb0_016w * cb0_031w;
  float _362 = _358 * _361;
  float _363 = _359 * _361;
  float _364 = _360 * _361;
  float _365 = _362 * _252;
  float _366 = _363 * _253;
  float _367 = _364 * _254;
  float _368 = _365 + _178;
  float _369 = _366 + _178;
  float _370 = _367 + _178;
  float _371 = max(0.0f, _368);
  float _372 = max(0.0f, _369);
  float _373 = max(0.0f, _370);
  float _374 = _349 * _352;
  float _375 = _350 * _352;
  float _376 = _351 * _352;
  float _377 = _371 * 5.55555534362793f;
  float _378 = _372 * 5.55555534362793f;
  float _379 = _373 * 5.55555534362793f;
  float _380 = log2(_377);
  float _381 = log2(_378);
  float _382 = log2(_379);
  float _383 = _374 * _380;
  float _384 = _375 * _381;
  float _385 = _376 * _382;
  float _386 = exp2(_383);
  float _387 = exp2(_384);
  float _388 = exp2(_385);
  float _389 = _386 * 0.18000000715255737f;
  float _390 = _387 * 0.18000000715255737f;
  float _391 = _388 * 0.18000000715255737f;
  float _392 = _340 * _343;
  float _393 = _341 * _343;
  float _394 = _342 * _343;
  float _395 = 1.0f / _392;
  float _396 = 1.0f / _393;
  float _397 = 1.0f / _394;
  float _398 = log2(_389);
  float _399 = log2(_390);
  float _400 = log2(_391);
  float _401 = _398 * _395;
  float _402 = _399 * _396;
  float _403 = _400 * _397;
  float _404 = exp2(_401);
  float _405 = exp2(_402);
  float _406 = exp2(_403);
  float _407 = _331 * _334;
  float _408 = _332 * _334;
  float _409 = _333 * _334;
  float _410 = _407 * _404;
  float _411 = _408 * _405;
  float _412 = _409 * _406;
  float _413 = _322 + _325;
  float _414 = _323 + _325;
  float _415 = _324 + _325;
  float _416 = _413 + _410;
  float _417 = _414 + _411;
  float _418 = _415 + _412;
  float _421 = cb0_037y - cb0_037x;
  float _422 = _178 - cb0_037x;
  float _423 = _422 / _421;
  float _424 = saturate(_423);
  float _425 = _424 * 2.0f;
  float _426 = 3.0f - _425;
  float _427 = _424 * _424;
  float _428 = _427 * _426;
  float _434 = cb0_020x + cb0_030x;
  float _435 = cb0_020y + cb0_030y;
  float _436 = cb0_020z + cb0_030z;
  float _437 = cb0_020w + cb0_030w;
  float _443 = cb0_019x * cb0_029x;
  float _444 = cb0_019y * cb0_029y;
  float _445 = cb0_019z * cb0_029z;
  float _446 = cb0_019w * cb0_029w;
  float _452 = cb0_018x * cb0_028x;
  float _453 = cb0_018y * cb0_028y;
  float _454 = cb0_018z * cb0_028z;
  float _455 = cb0_018w * cb0_028w;
  float _461 = cb0_017x * cb0_027x;
  float _462 = cb0_017y * cb0_027y;
  float _463 = cb0_017z * cb0_027z;
  float _464 = cb0_017w * cb0_027w;
  float _470 = cb0_016x * cb0_026x;
  float _471 = cb0_016y * cb0_026y;
  float _472 = cb0_016z * cb0_026z;
  float _473 = cb0_016w * cb0_026w;
  float _474 = _470 * _473;
  float _475 = _471 * _473;
  float _476 = _472 * _473;
  float _477 = _474 * _252;
  float _478 = _475 * _253;
  float _479 = _476 * _254;
  float _480 = _477 + _178;
  float _481 = _478 + _178;
  float _482 = _479 + _178;
  float _483 = max(0.0f, _480);
  float _484 = max(0.0f, _481);
  float _485 = max(0.0f, _482);
  float _486 = _461 * _464;
  float _487 = _462 * _464;
  float _488 = _463 * _464;
  float _489 = _483 * 5.55555534362793f;
  float _490 = _484 * 5.55555534362793f;
  float _491 = _485 * 5.55555534362793f;
  float _492 = log2(_489);
  float _493 = log2(_490);
  float _494 = log2(_491);
  float _495 = _486 * _492;
  float _496 = _487 * _493;
  float _497 = _488 * _494;
  float _498 = exp2(_495);
  float _499 = exp2(_496);
  float _500 = exp2(_497);
  float _501 = _498 * 0.18000000715255737f;
  float _502 = _499 * 0.18000000715255737f;
  float _503 = _500 * 0.18000000715255737f;
  float _504 = _452 * _455;
  float _505 = _453 * _455;
  float _506 = _454 * _455;
  float _507 = 1.0f / _504;
  float _508 = 1.0f / _505;
  float _509 = 1.0f / _506;
  float _510 = log2(_501);
  float _511 = log2(_502);
  float _512 = log2(_503);
  float _513 = _510 * _507;
  float _514 = _511 * _508;
  float _515 = _512 * _509;
  float _516 = exp2(_513);
  float _517 = exp2(_514);
  float _518 = exp2(_515);
  float _519 = _443 * _446;
  float _520 = _444 * _446;
  float _521 = _445 * _446;
  float _522 = _519 * _516;
  float _523 = _520 * _517;
  float _524 = _521 * _518;
  float _525 = _434 + _437;
  float _526 = _435 + _437;
  float _527 = _436 + _437;
  float _528 = _525 + _522;
  float _529 = _526 + _523;
  float _530 = _527 + _524;
  float _531 = _315 - _428;
  float _532 = _316 * _306;
  float _533 = _316 * _307;
  float _534 = _316 * _308;
  float _535 = _528 * _531;
  float _536 = _529 * _531;
  float _537 = _530 * _531;
  float _538 = _428 * _416;
  float _539 = _428 * _417;
  float _540 = _428 * _418;
  float _541 = _538 + _532;
  float _542 = _541 + _535;
  float _543 = _539 + _533;
  float _544 = _543 + _536;
  float _545 = _540 + _534;
  float _546 = _545 + _537;
  float _559 = _542 * (WorkingColorSpace_192[0].x);
  float _560 = mad((WorkingColorSpace_192[0].y), _544, _559);
  float _561 = mad((WorkingColorSpace_192[0].z), _546, _560);
  float _562 = (WorkingColorSpace_192[1].x) * _542;
  float _563 = mad((WorkingColorSpace_192[1].y), _544, _562);
  float _564 = mad((WorkingColorSpace_192[1].z), _546, _563);
  float _565 = (WorkingColorSpace_192[2].x) * _542;
  float _566 = mad((WorkingColorSpace_192[2].y), _544, _565);
  float _567 = mad((WorkingColorSpace_192[2].z), _546, _566);
  float _569 = _542 * 0.9386394023895264f;
  float _570 = mad(-4.540197551250458e-09f, _544, _569);
  float _571 = mad(0.061360642313957214f, _546, _570);
  float _572 = _542 * 6.775371730327606e-08f;
  float _573 = mad(0.8307942152023315f, _544, _572);
  float _574 = mad(0.169205904006958f, _546, _573);
  float _575 = _542 * -9.313225746154785e-10f;
  float _576 = mad(-2.3283064365386963e-10f, _544, _575);
  float _577 = _571 - _542;
  float _578 = _574 - _544;
  float _579 = _577 * cb0_037z;
  float _580 = _578 * cb0_037z;
  float _581 = _576 * cb0_037z;
  float _582 = _579 + _542;
  float _583 = _580 + _544;
  float _584 = _581 + _546;
  float _585 = _582 * 0.6954522132873535f;
  float _586 = mad(0.14067868888378143f, _583, _585);
  float _587 = mad(0.16386905312538147f, _584, _586);
  float _588 = _582 * 0.044794581830501556f;
  float _589 = mad(0.8596711158752441f, _583, _588);
  float _590 = mad(0.0955343246459961f, _584, _589);
  float _591 = _582 * -0.005525882821530104f;
  float _592 = mad(0.004025210160762072f, _583, _591);
  float _593 = mad(1.0015007257461548f, _584, _592);
  float _594 = min(_587, _590);
  float _595 = min(_594, _593);
  float _596 = max(_587, _590);
  float _597 = max(_596, _593);
  float _598 = max(_597, 1.000000013351432e-10f);
  float _599 = max(_595, 1.000000013351432e-10f);
  float _600 = _598 - _599;
  float _601 = max(_597, 0.009999999776482582f);
  float _602 = _600 / _601;
  float _603 = _593 - _590;
  float _604 = _603 * _593;
  float _605 = _590 - _587;
  float _606 = _605 * _590;
  float _607 = _604 + _606;
  float _608 = _587 - _593;
  float _609 = _608 * _587;
  float _610 = _607 + _609;
  float _611 = sqrt(_610);
  float _612 = _611 * 1.75f;
  float _613 = _590 + _587;
  float _614 = _613 + _593;
  float _615 = _614 + _612;
  float _616 = _615 * 0.3333333432674408f;
  float _617 = _602 + -0.4000000059604645f;
  float _618 = _617 * 5.0f;
  float _619 = _617 * 2.5f;
  float _620 = abs(_619);
  float _621 = 1.0f - _620;
  float _622 = max(_621, 0.0f);
  bool _623 = (_618 > 0.0f);
  bool _624 = (_618 < 0.0f);
  int _625 = (int)(uint)(_623);
  int _626 = (int)(uint)(_624);
  int _627 = _625 - _626;
  float _628 = float((int)(_627));
  float _629 = _622 * _622;
  float _630 = 1.0f - _629;
  float _631 = _628 * _630;
  float _632 = _631 + 1.0f;
  float _633 = _632 * 0.02500000037252903f;
  bool _634 = !(_616 <= 0.0533333346247673f);
  if (_634) {
    bool _636 = !(_616 >= 0.1599999964237213f);
    if (_636) {
      float _638 = 0.23999999463558197f / _615;
      float _639 = _638 + -0.5f;
      float _640 = _639 * _633;
      _642 = _640;
    } else {
      _642 = 0.0f;
    }
  } else {
    _642 = _633;
  }
  float _643 = _642 + 1.0f;
  float _644 = _643 * _587;
  float _645 = _643 * _590;
  float _646 = _643 * _593;
  bool _647 = (_644 == _645);
  bool _648 = (_645 == _646);
  bool _649 = _647 && _648;
  if (!_649) {
    float _651 = _644 * 2.0f;
    float _652 = _651 - _645;
    float _653 = _652 - _646;
    float _654 = _590 - _593;
    float _655 = _654 * 1.7320507764816284f;
    float _656 = _655 * _643;
    float _657 = _656 / _653;
    float _658 = atan(_657);
    float _659 = _658 + 3.1415927410125732f;
    float _660 = _658 + -3.1415927410125732f;
    bool _661 = (_653 < 0.0f);
    bool _662 = (_653 == 0.0f);
    bool _663 = (_656 >= 0.0f);
    bool _664 = (_656 < 0.0f);
    bool _665 = _663 && _661;
    float _666 = select(_665, _659, _658);
    bool _667 = _664 && _661;
    float _668 = select(_667, _660, _666);
    bool _669 = _664 && _662;
    bool _670 = _663 && _662;
    float _671 = _668 * 57.2957763671875f;
    float _672 = select(_669, -90.0f, _671);
    float _673 = select(_670, 90.0f, _672);
    _675 = _673;
  } else {
    _675 = 0.0f;
  }
  bool _676 = (_675 < 0.0f);
  float _677 = _675 + 360.0f;
  float _678 = select(_676, _677, _675);
  float _679 = max(_678, 0.0f);
  float _680 = min(_679, 360.0f);
  bool _681 = (_680 < -180.0f);
  if (_681) {
    float _683 = _680 + 360.0f;
    _689 = _683;
  } else {
    bool _685 = (_680 > 180.0f);
    if (_685) {
      float _687 = _680 + -360.0f;
      _689 = _687;
    } else {
      _689 = _680;
    }
  }
  float _690 = _689 * 0.014814814552664757f;
  float _691 = abs(_690);
  float _692 = 1.0f - _691;
  float _693 = saturate(_692);
  float _694 = _693 * 2.0f;
  float _695 = 3.0f - _694;
  float _696 = _693 * _693;
  float _697 = _696 * _695;
  float _698 = 0.029999999329447746f - _644;
  float _699 = _602 * 0.18000000715255737f;
  float _700 = _699 * _698;
  float _701 = _697 * _697;
  float _702 = _701 * _700;
  float _703 = _702 + _644;
  float _704 = _703 * 1.4514392614364624f;
  float _705 = mad(-0.2365107536315918f, _645, _704);
  float _706 = mad(-0.21492856740951538f, _646, _705);
  float _707 = _703 * -0.07655377686023712f;
  float _708 = mad(1.17622971534729f, _645, _707);
  float _709 = mad(-0.09967592358589172f, _646, _708);
  float _710 = _703 * 0.008316148072481155f;
  float _711 = mad(-0.006032449658960104f, _645, _710);
  float _712 = mad(0.9977163076400757f, _646, _711);
  float _713 = max(0.0f, _706);
  float _714 = max(0.0f, _709);
  float _715 = max(0.0f, _712);
  float _716 = dot(float3(_713, _714, _715), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _717 = _713 - _716;
  float _718 = _714 - _716;
  float _719 = _715 - _716;
  float _720 = _717 * 0.9599999785423279f;
  float _721 = _718 * 0.9599999785423279f;
  float _722 = _719 * 0.9599999785423279f;
  float _723 = _720 + _716;
  float _724 = _721 + _716;
  float _725 = _722 + _716;
  float _728 = cb0_039x + 1.0f;
  float _731 = _728 - cb0_038z;
  float _733 = cb0_039y + 1.0f;
  float _735 = _733 - cb0_038w;
  bool _736 = (cb0_038z > 0.800000011920929f);
  if (_736) {
    float _739 = 0.8199999928474426f - cb0_038z;
    float _740 = _739 / cb0_038y;
    float _741 = _740 + -0.7447274923324585f;
    _753 = _741;
  } else {
    float _743 = cb0_039x + 0.18000000715255737f;
    float _744 = _743 / _731;
    float _745 = 2.0f - _744;
    float _746 = _744 / _745;
    float _747 = log2(_746);
    float _748 = _747 * 0.3465735912322998f;
    float _749 = _731 / cb0_038y;
    float _750 = _748 * _749;
    float _751 = -0.7447274923324585f - _750;
    _753 = _751;
  }
  float _754 = 1.0f - cb0_038z;
  float _755 = _754 / cb0_038y;
  float _756 = _755 - _753;
  float _757 = cb0_038w / cb0_038y;
  float _758 = _757 - _756;
  float _759 = log2(_723);
  float _760 = log2(_724);
  float _761 = log2(_725);
  float _762 = _759 * 0.3010300099849701f;
  float _763 = _760 * 0.3010300099849701f;
  float _764 = _761 * 0.3010300099849701f;
  float _765 = _762 + _756;
  float _766 = _763 + _756;
  float _767 = _764 + _756;
  float _768 = cb0_038y * _765;
  float _769 = cb0_038y * _766;
  float _770 = cb0_038y * _767;
  float _771 = _731 * 2.0f;
  float _772 = cb0_038y * -2.0f;
  float _773 = _772 / _731;
  float _774 = _762 - _753;
  float _775 = _763 - _753;
  float _776 = _764 - _753;
  float _777 = _774 * 1.4426950216293335f;
  float _778 = _777 * _773;
  float _779 = _775 * 1.4426950216293335f;
  float _780 = _779 * _773;
  float _781 = _776 * 1.4426950216293335f;
  float _782 = _781 * _773;
  float _783 = exp2(_778);
  float _784 = exp2(_780);
  float _785 = exp2(_782);
  float _786 = _783 + 1.0f;
  float _787 = _784 + 1.0f;
  float _788 = _785 + 1.0f;
  float _789 = _771 / _786;
  float _790 = _771 / _787;
  float _791 = _771 / _788;
  float _792 = _789 - cb0_039x;
  float _793 = _790 - cb0_039x;
  float _794 = _791 - cb0_039x;
  float _795 = _735 * 2.0f;
  float _796 = cb0_038y * 2.0f;
  float _797 = _796 / _735;
  float _798 = _762 - _758;
  float _799 = _763 - _758;
  float _800 = _764 - _758;
  float _801 = _798 * 1.4426950216293335f;
  float _802 = _801 * _797;
  float _803 = _799 * 1.4426950216293335f;
  float _804 = _803 * _797;
  float _805 = _800 * 1.4426950216293335f;
  float _806 = _805 * _797;
  float _807 = exp2(_802);
  float _808 = exp2(_804);
  float _809 = exp2(_806);
  float _810 = _807 + 1.0f;
  float _811 = _808 + 1.0f;
  float _812 = _809 + 1.0f;
  float _813 = _795 / _810;
  float _814 = _795 / _811;
  float _815 = _795 / _812;
  float _816 = _733 - _813;
  float _817 = _733 - _814;
  float _818 = _733 - _815;
  bool _819 = (_762 < _753);
  bool _820 = (_763 < _753);
  bool _821 = (_764 < _753);
  float _822 = select(_819, _792, _768);
  float _823 = select(_820, _793, _769);
  float _824 = select(_821, _794, _770);
  bool _825 = (_762 > _758);
  bool _826 = (_763 > _758);
  bool _827 = (_764 > _758);
  float _828 = select(_825, _816, _768);
  float _829 = select(_826, _817, _769);
  float _830 = select(_827, _818, _770);
  float _831 = _758 - _753;
  float _832 = _774 / _831;
  float _833 = _775 / _831;
  float _834 = _776 / _831;
  float _835 = saturate(_832);
  float _836 = saturate(_833);
  float _837 = saturate(_834);
  bool _838 = (_758 < _753);
  float _839 = 1.0f - _835;
  float _840 = 1.0f - _836;
  float _841 = 1.0f - _837;
  float _842 = select(_838, _839, _835);
  float _843 = select(_838, _840, _836);
  float _844 = select(_838, _841, _837);
  float _845 = _842 * 2.0f;
  float _846 = _843 * 2.0f;
  float _847 = _844 * 2.0f;
  float _848 = 3.0f - _845;
  float _849 = 3.0f - _846;
  float _850 = 3.0f - _847;
  float _851 = _828 - _822;
  float _852 = _829 - _823;
  float _853 = _830 - _824;
  float _854 = _842 * _842;
  float _855 = _854 * _851;
  float _856 = _855 * _848;
  float _857 = _843 * _843;
  float _858 = _857 * _852;
  float _859 = _858 * _849;
  float _860 = _844 * _844;
  float _861 = _860 * _853;
  float _862 = _861 * _850;
  float _863 = _856 + _822;
  float _864 = _859 + _823;
  float _865 = _862 + _824;
  float _866 = dot(float3(_863, _864, _865), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _867 = _863 - _866;
  float _868 = _864 - _866;
  float _869 = _865 - _866;
  float _870 = _867 * 0.9300000071525574f;
  float _871 = _868 * 0.9300000071525574f;
  float _872 = _869 * 0.9300000071525574f;
  float _873 = _870 + _866;
  float _874 = _871 + _866;
  float _875 = _872 + _866;
  float _876 = max(0.0f, _873);
  float _877 = max(0.0f, _874);
  float _878 = max(0.0f, _875);
  float _880 = _876 - _582;
  float _881 = _877 - _583;
  float _882 = _878 - _584;
  float _883 = cb0_038x * _880;
  float _884 = cb0_038x * _881;
  float _885 = cb0_038x * _882;
  float _886 = _883 + _582;
  float _887 = _884 + _583;
  float _888 = _885 + _584;
  float _889 = _886 * 1.065374732017517f;
  float _890 = mad(1.451815478503704e-06f, _887, _889);
  float _891 = mad(-0.06537103652954102f, _888, _890);
  float _892 = _886 * -2.57161445915699e-07f;
  float _893 = mad(1.2036634683609009f, _887, _892);
  float _894 = mad(-0.20366770029067993f, _888, _893);
  float _895 = _886 * 1.862645149230957e-08f;
  float _896 = mad(2.0954757928848267e-08f, _887, _895);
  float _897 = mad(0.9999996423721313f, _888, _896);
  float _898 = _891 - _886;
  float _899 = _894 - _887;
  float _900 = _897 - _888;
  float _901 = _898 * cb0_037z;
  float _902 = _899 * cb0_037z;
  float _903 = _900 * cb0_037z;
  float _904 = _901 + _886;
  float _905 = _902 + _887;
  float _906 = _903 + _888;
  float _907 = (WorkingColorSpace_192[0].x) * _904;
  float _908 = mad((WorkingColorSpace_192[0].y), _905, _907);
  float _909 = mad((WorkingColorSpace_192[0].z), _906, _908);
  float _910 = (WorkingColorSpace_192[1].x) * _904;
  float _911 = mad((WorkingColorSpace_192[1].y), _905, _910);
  float _912 = mad((WorkingColorSpace_192[1].z), _906, _911);
  float _913 = (WorkingColorSpace_192[2].x) * _904;
  float _914 = mad((WorkingColorSpace_192[2].y), _905, _913);
  float _915 = mad((WorkingColorSpace_192[2].z), _906, _914);
  float _916 = max(0.0f, _909);
  float _917 = max(0.0f, _912);
  float _918 = max(0.0f, _915);
  float _921 = cb0_040x * _916;
  float _922 = cb0_040x * _917;
  float _923 = cb0_040x * _918;
  float _926 = cb0_040y + _921;
  float _927 = _926 * _916;
  float _928 = _927 + cb0_040z;
  float _929 = cb0_040y + _922;
  float _930 = _929 * _917;
  float _931 = _930 + cb0_040z;
  float _932 = cb0_040y + _923;
  float _933 = _932 * _918;
  float _934 = _933 + cb0_040z;
  float _944 = cb0_015x * _928;
  float _945 = cb0_015y * _931;
  float _946 = cb0_015z * _934;
  float _947 = cb0_014x - _944;
  float _948 = cb0_014y - _945;
  float _949 = cb0_014z - _946;
  float _950 = _947 * cb0_014w;
  float _951 = _948 * cb0_014w;
  float _952 = _949 * cb0_014w;
  float _953 = _950 + _944;
  float _954 = _951 + _945;
  float _955 = _952 + _946;
  float _956 = cb0_015x * _561;
  float _957 = cb0_015y * _564;
  float _958 = cb0_015z * _567;
  float _959 = cb0_014x - _956;
  float _960 = cb0_014y - _957;
  float _961 = cb0_014z - _958;
  float _962 = _959 * cb0_014w;
  float _963 = _960 * cb0_014w;
  float _964 = _961 * cb0_014w;
  float _965 = _962 + _956;
  float _966 = _963 + _957;
  float _967 = _964 + _958;
  float _970 = max(0.0f, _953);
  float _971 = max(0.0f, _954);
  float _972 = max(0.0f, _955);
  float _973 = log2(_970);
  float _974 = log2(_971);
  float _975 = log2(_972);
  float _976 = _973 * cb0_041y;
  float _977 = _974 * cb0_041y;
  float _978 = _975 * cb0_041y;
  float _979 = exp2(_976);
  float _980 = exp2(_977);
  float _981 = exp2(_978);
  bool _988 = !(cb0_013z == 0.0f);
  if (_988) {
    float _990 = _979 - cb0_013z;
    float _991 = _980 - cb0_013z;
    float _992 = _981 - cb0_013z;
    float _993 = max(0.0f, _990);
    float _994 = max(0.0f, _991);
    float _995 = max(0.0f, _992);
    _997 = _993;
    _998 = _994;
    _999 = _995;
  } else {
    _997 = _979;
    _998 = _980;
    _999 = _981;
  }
  bool _1000 = !(cb0_013y == 1.0f);
  if (_1000) {
    float _1002 = _997 + -0.18000000715255737f;
    float _1003 = _998 + -0.18000000715255737f;
    float _1004 = _999 + -0.18000000715255737f;
    float _1005 = _1002 * cb0_013y;
    float _1006 = _1003 * cb0_013y;
    float _1007 = _1004 * cb0_013y;
    float _1008 = _1005 + 0.18000000715255737f;
    float _1009 = _1006 + 0.18000000715255737f;
    float _1010 = _1007 + 0.18000000715255737f;
    float _1011 = max(0.0f, _1008);
    float _1012 = max(0.0f, _1009);
    float _1013 = max(0.0f, _1010);
    _1015 = _1011;
    _1016 = _1012;
    _1017 = _1013;
  } else {
    _1015 = _997;
    _1016 = _998;
    _1017 = _999;
  }
  float _1018 = dot(float3(_1015, _1016, _1017), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
  float _1019 = _1015 - _1018;
  float _1020 = _1016 - _1018;
  float _1021 = _1017 - _1018;
  float _1022 = _1019 * cb0_013x;
  float _1023 = _1020 * cb0_013x;
  float _1024 = _1021 * cb0_013x;
  float _1025 = _1022 + _1018;
  float _1026 = _1023 + _1018;
  float _1027 = _1024 + _1018;
  bool _1028 = !(cb0_012w == 0.0f);
  if (_1028) {
    float _1030 = max(_1026, _1027);
    float _1031 = max(_1025, _1030);
    float _1032 = min(_1026, _1027);
    float _1033 = min(_1025, _1032);
    float _1034 = _1031 - _1033;
    float _1035 = saturate(_1034);
    bool _1036 = (cb0_012w > 0.0f);
    bool _1037 = (cb0_012w < 0.0f);
    int _1038 = (int)(uint)(_1036);
    int _1039 = (int)(uint)(_1037);
    int _1040 = _1038 - _1039;
    float _1041 = float((int)(_1040));
    float _1042 = _1035 * _1041;
    float _1043 = 1.0f - _1042;
    float _1044 = _1043 * cb0_012w;
    float _1045 = _1044 + 1.0f;
    float _1046 = _1045 * _1022;
    float _1047 = _1045 * _1023;
    float _1048 = _1045 * _1024;
    float _1049 = _1046 + _1018;
    float _1050 = _1047 + _1018;
    float _1051 = _1048 + _1018;
    _1053 = _1049;
    _1054 = _1050;
    _1055 = _1051;
  } else {
    _1053 = _1025;
    _1054 = _1026;
    _1055 = _1027;
  }
  bool _1058 = (cb0_041w == 0);
  [branch]
  if (_1058) {
    bool _1062 = (WorkingColorSpace_320 == 0);
    do {
      if (_1062) {
        float _1076 = (WorkingColorSpace_128[0].x) * _1053;
        float _1077 = mad((WorkingColorSpace_128[0].y), _1054, _1076);
        float _1078 = mad((WorkingColorSpace_128[0].z), _1055, _1077);
        float _1079 = (WorkingColorSpace_128[1].x) * _1053;
        float _1080 = mad((WorkingColorSpace_128[1].y), _1054, _1079);
        float _1081 = mad((WorkingColorSpace_128[1].z), _1055, _1080);
        float _1082 = (WorkingColorSpace_128[2].x) * _1053;
        float _1083 = mad((WorkingColorSpace_128[2].y), _1054, _1082);
        float _1084 = mad((WorkingColorSpace_128[2].z), _1055, _1083);
        float _1085 = _1078 * _51;
        float _1086 = mad(_52, _1081, _1085);
        float _1087 = mad(_53, _1084, _1086);
        float _1088 = _1078 * _54;
        float _1089 = mad(_55, _1081, _1088);
        float _1090 = mad(_56, _1084, _1089);
        float _1091 = _1078 * _57;
        float _1092 = mad(_58, _1081, _1091);
        float _1093 = mad(_59, _1084, _1092);
        _1095 = _1087;
        _1096 = _1090;
        _1097 = _1093;
      } else {
        _1095 = _1053;
        _1096 = _1054;
        _1097 = _1055;
      }
      bool _1098 = (_1095 < 0.0031306699384003878f);
      do {
        if (_1098) {
          float _1100 = _1095 * 12.920000076293945f;
          _1108 = _1100;
        } else {
          float _1102 = log2(_1095);
          float _1103 = _1102 * 0.4166666567325592f;
          float _1104 = exp2(_1103);
          float _1105 = _1104 * 1.0549999475479126f;
          float _1106 = _1105 + -0.054999999701976776f;
          _1108 = _1106;
        }
        bool _1109 = (_1096 < 0.0031306699384003878f);
        do {
          if (_1109) {
            float _1111 = _1096 * 12.920000076293945f;
            _1119 = _1111;
          } else {
            float _1113 = log2(_1096);
            float _1114 = _1113 * 0.4166666567325592f;
            float _1115 = exp2(_1114);
            float _1116 = _1115 * 1.0549999475479126f;
            float _1117 = _1116 + -0.054999999701976776f;
            _1119 = _1117;
          }
          bool _1120 = (_1097 < 0.0031306699384003878f);
          if (_1120) {
            float _1122 = _1097 * 12.920000076293945f;
            _2860 = _1108;
            _2861 = _1119;
            _2862 = _1122;
          } else {
            float _1124 = log2(_1097);
            float _1125 = _1124 * 0.4166666567325592f;
            float _1126 = exp2(_1125);
            float _1127 = _1126 * 1.0549999475479126f;
            float _1128 = _1127 + -0.054999999701976776f;
            _2860 = _1108;
            _2861 = _1119;
            _2862 = _1128;
          }
        } while (false);
      } while (false);
    } while (false);
  } else {
    bool _1130 = (cb0_041w == 1);
    if (_1130) {
      float _1144 = (WorkingColorSpace_128[0].x) * _1053;
      float _1145 = mad((WorkingColorSpace_128[0].y), _1054, _1144);
      float _1146 = mad((WorkingColorSpace_128[0].z), _1055, _1145);
      float _1147 = (WorkingColorSpace_128[1].x) * _1053;
      float _1148 = mad((WorkingColorSpace_128[1].y), _1054, _1147);
      float _1149 = mad((WorkingColorSpace_128[1].z), _1055, _1148);
      float _1150 = (WorkingColorSpace_128[2].x) * _1053;
      float _1151 = mad((WorkingColorSpace_128[2].y), _1054, _1150);
      float _1152 = mad((WorkingColorSpace_128[2].z), _1055, _1151);
      float _1153 = _1146 * _51;
      float _1154 = mad(_52, _1149, _1153);
      float _1155 = mad(_53, _1152, _1154);
      float _1156 = _1146 * _54;
      float _1157 = mad(_55, _1149, _1156);
      float _1158 = mad(_56, _1152, _1157);
      float _1159 = _1146 * _57;
      float _1160 = mad(_58, _1149, _1159);
      float _1161 = mad(_59, _1152, _1160);
      float _1162 = max(6.103519990574569e-05f, _1155);
      float _1163 = max(6.103519990574569e-05f, _1158);
      float _1164 = max(6.103519990574569e-05f, _1161);
      float _1165 = max(_1162, 0.017999999225139618f);
      float _1166 = max(_1163, 0.017999999225139618f);
      float _1167 = max(_1164, 0.017999999225139618f);
      float _1168 = log2(_1165);
      float _1169 = log2(_1166);
      float _1170 = log2(_1167);
      float _1171 = _1168 * 0.44999998807907104f;
      float _1172 = _1169 * 0.44999998807907104f;
      float _1173 = _1170 * 0.44999998807907104f;
      float _1174 = exp2(_1171);
      float _1175 = exp2(_1172);
      float _1176 = exp2(_1173);
      float _1177 = _1174 * 1.0989999771118164f;
      float _1178 = _1175 * 1.0989999771118164f;
      float _1179 = _1176 * 1.0989999771118164f;
      float _1180 = _1177 + -0.0989999994635582f;
      float _1181 = _1178 + -0.0989999994635582f;
      float _1182 = _1179 + -0.0989999994635582f;
      float _1183 = _1162 * 4.5f;
      float _1184 = _1163 * 4.5f;
      float _1185 = _1164 * 4.5f;
      float _1186 = min(_1183, _1180);
      float _1187 = min(_1184, _1181);
      float _1188 = min(_1185, _1182);
      _2860 = _1186;
      _2861 = _1187;
      _2862 = _1188;
    } else {
      bool _1190 = (cb0_041w == 3);
      bool _1191 = (cb0_041w == 5);
      bool _1192 = _1190 || _1191;
      if (_1192) {
        _8[0] = cb0_010x;
        _8[1] = cb0_010y;
        _8[2] = cb0_010z;
        _8[3] = cb0_010w;
        _8[4] = cb0_012x;
        _8[5] = cb0_012x;
        _9[0] = cb0_011x;
        _9[1] = cb0_011y;
        _9[2] = cb0_011z;
        _9[3] = cb0_011w;
        _9[4] = cb0_012y;
        _9[5] = cb0_012y;
        bool _1233 = !(cb0_013z == 0.0f);
        do {
          if (_1233) {
            float _1235 = _965 - cb0_013z;
            float _1236 = _966 - cb0_013z;
            float _1237 = _967 - cb0_013z;
            float _1238 = max(0.0f, _1235);
            float _1239 = max(0.0f, _1236);
            float _1240 = max(0.0f, _1237);
            _1242 = _1238;
            _1243 = _1239;
            _1244 = _1240;
          } else {
            _1242 = _965;
            _1243 = _966;
            _1244 = _967;
          }
          bool _1245 = !(cb0_013y == 1.0f);
          do {
            if (_1245) {
              float _1247 = _1242 + -0.18000000715255737f;
              float _1248 = _1243 + -0.18000000715255737f;
              float _1249 = _1244 + -0.18000000715255737f;
              float _1250 = _1247 * cb0_013y;
              float _1251 = _1248 * cb0_013y;
              float _1252 = _1249 * cb0_013y;
              float _1253 = _1250 + 0.18000000715255737f;
              float _1254 = _1251 + 0.18000000715255737f;
              float _1255 = _1252 + 0.18000000715255737f;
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
            float _1263 = dot(float3(_1260, _1261, _1262), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
            float _1264 = _1260 - _1263;
            float _1265 = _1261 - _1263;
            float _1266 = _1262 - _1263;
            float _1267 = _1264 * cb0_013x;
            float _1268 = _1265 * cb0_013x;
            float _1269 = _1266 * cb0_013x;
            float _1270 = _1267 + _1263;
            float _1271 = _1268 + _1263;
            float _1272 = _1269 + _1263;
            bool _1273 = !(cb0_012w == 0.0f);
            do {
              if (_1273) {
                float _1275 = max(_1271, _1272);
                float _1276 = max(_1270, _1275);
                float _1277 = min(_1271, _1272);
                float _1278 = min(_1270, _1277);
                float _1279 = _1276 - _1278;
                float _1280 = saturate(_1279);
                bool _1281 = (cb0_012w > 0.0f);
                bool _1282 = (cb0_012w < 0.0f);
                int _1283 = (int)(uint)(_1281);
                int _1284 = (int)(uint)(_1282);
                int _1285 = _1283 - _1284;
                float _1286 = float((int)(_1285));
                float _1287 = _1280 * _1286;
                float _1288 = 1.0f - _1287;
                float _1289 = _1288 * cb0_012w;
                float _1290 = _1289 + 1.0f;
                float _1291 = _1290 * _1267;
                float _1292 = _1290 * _1268;
                float _1293 = _1290 * _1269;
                float _1294 = _1291 + _1263;
                float _1295 = _1292 + _1263;
                float _1296 = _1293 + _1263;
                _1298 = _1294;
                _1299 = _1295;
                _1300 = _1296;
              } else {
                _1298 = _1270;
                _1299 = _1271;
                _1300 = _1272;
              }
              float _1313 = _1298 * cb0_012z;
              float _1314 = _1299 * cb0_012z;
              float _1315 = _1300 * cb0_012z;
              float _1316 = (WorkingColorSpace_256[0].x) * _1313;
              float _1317 = mad((WorkingColorSpace_256[0].y), _1314, _1316);
              float _1318 = mad((WorkingColorSpace_256[0].z), _1315, _1317);
              float _1319 = (WorkingColorSpace_256[1].x) * _1313;
              float _1320 = mad((WorkingColorSpace_256[1].y), _1314, _1319);
              float _1321 = mad((WorkingColorSpace_256[1].z), _1315, _1320);
              float _1322 = (WorkingColorSpace_256[2].x) * _1313;
              float _1323 = mad((WorkingColorSpace_256[2].y), _1314, _1322);
              float _1324 = mad((WorkingColorSpace_256[2].z), _1315, _1323);
              float _1325 = _1318 * 1.4514392614364624f;
              float _1326 = mad(-0.2365107536315918f, _1321, _1325);
              float _1327 = mad(-0.21492856740951538f, _1324, _1326);
              float _1328 = _1318 * -0.07655377686023712f;
              float _1329 = mad(1.17622971534729f, _1321, _1328);
              float _1330 = mad(-0.09967592358589172f, _1324, _1329);
              float _1331 = _1318 * 0.008316148072481155f;
              float _1332 = mad(-0.006032449658960104f, _1321, _1331);
              float _1333 = mad(0.9977163076400757f, _1324, _1332);
              float _1334 = max(_1330, _1333);
              float _1335 = max(_1327, _1334);
              bool _1336 = (_1335 < 1.000000013351432e-10f);
              do {
                if (!_1336) {
                  bool _1338 = (_1318 < 0.0f);
                  bool _1339 = (_1321 < 0.0f);
                  bool _1340 = (_1324 < 0.0f);
                  bool _1341 = _1338 || _1339;
                  bool _1342 = _1341 || _1340;
                  if (!_1342) {
                    float _1344 = _1335 - _1327;
                    float _1345 = abs(_1335);
                    float _1346 = _1344 / _1345;
                    float _1347 = _1335 - _1330;
                    float _1348 = _1347 / _1345;
                    float _1349 = _1335 - _1333;
                    float _1350 = _1349 / _1345;
                    bool _1351 = (_1346 < 0.8149999976158142f);
                    do {
                      if (!_1351) {
                        float _1353 = _1346 + -0.8149999976158142f;
                        float _1354 = _1353 * 3.0552830696105957f;
                        float _1355 = log2(_1354);
                        float _1356 = _1355 * 1.2000000476837158f;
                        float _1357 = exp2(_1356);
                        float _1358 = _1357 + 1.0f;
                        float _1359 = log2(_1358);
                        float _1360 = _1359 * 0.8333333134651184f;
                        float _1361 = exp2(_1360);
                        float _1362 = _1353 / _1361;
                        float _1363 = _1362 + 0.8149999976158142f;
                        _1365 = _1363;
                      } else {
                        _1365 = _1346;
                      }
                      bool _1366 = (_1348 < 0.8029999732971191f);
                      do {
                        if (!_1366) {
                          float _1368 = _1348 + -0.8029999732971191f;
                          float _1369 = _1368 * 3.4972610473632812f;
                          float _1370 = log2(_1369);
                          float _1371 = _1370 * 1.2000000476837158f;
                          float _1372 = exp2(_1371);
                          float _1373 = _1372 + 1.0f;
                          float _1374 = log2(_1373);
                          float _1375 = _1374 * 0.8333333134651184f;
                          float _1376 = exp2(_1375);
                          float _1377 = _1368 / _1376;
                          float _1378 = _1377 + 0.8029999732971191f;
                          _1380 = _1378;
                        } else {
                          _1380 = _1348;
                        }
                        bool _1381 = (_1350 < 0.8799999952316284f);
                        do {
                          if (!_1381) {
                            float _1383 = _1350 + -0.8799999952316284f;
                            float _1384 = _1383 * 6.810994625091553f;
                            float _1385 = log2(_1384);
                            float _1386 = _1385 * 1.2000000476837158f;
                            float _1387 = exp2(_1386);
                            float _1388 = _1387 + 1.0f;
                            float _1389 = log2(_1388);
                            float _1390 = _1389 * 0.8333333134651184f;
                            float _1391 = exp2(_1390);
                            float _1392 = _1383 / _1391;
                            float _1393 = _1392 + 0.8799999952316284f;
                            _1395 = _1393;
                          } else {
                            _1395 = _1350;
                          }
                          float _1396 = _1345 * _1365;
                          float _1397 = _1335 - _1396;
                          float _1398 = _1345 * _1380;
                          float _1399 = _1335 - _1398;
                          float _1400 = _1345 * _1395;
                          float _1401 = _1335 - _1400;
                          _1403 = _1397;
                          _1404 = _1399;
                          _1405 = _1401;
                        } while (false);
                      } while (false);
                    } while (false);
                  } else {
                    _1403 = _1327;
                    _1404 = _1330;
                    _1405 = _1333;
                  }
                } else {
                  _1403 = _1327;
                  _1404 = _1330;
                  _1405 = _1333;
                }
                float _1406 = _1403 * 0.6954522132873535f;
                float _1407 = mad(0.14067870378494263f, _1404, _1406);
                float _1408 = mad(0.16386906802654266f, _1405, _1407);
                float _1409 = _1403 * 0.044794563204050064f;
                float _1410 = mad(0.8596711158752441f, _1404, _1409);
                float _1411 = mad(0.0955343171954155f, _1405, _1410);
                float _1412 = _1403 * -0.005525882821530104f;
                float _1413 = mad(0.004025210160762072f, _1404, _1412);
                float _1414 = mad(1.0015007257461548f, _1405, _1413);
                float _1415 = _1408 - _1318;
                float _1416 = _1411 - _1321;
                float _1417 = _1414 - _1324;
                float _1418 = _1415 * cb0_013w;
                float _1419 = _1416 * cb0_013w;
                float _1420 = _1417 * cb0_013w;
                float _1421 = _1418 + _1318;
                float _1422 = _1419 + _1321;
                float _1423 = _1420 + _1324;
                float _1424 = min(_1421, _1422);
                float _1425 = min(_1424, _1423);
                float _1426 = max(_1421, _1422);
                float _1427 = max(_1426, _1423);
                float _1428 = max(_1427, 1.000000013351432e-10f);
                float _1429 = max(_1425, 1.000000013351432e-10f);
                float _1430 = _1428 - _1429;
                float _1431 = max(_1427, 0.009999999776482582f);
                float _1432 = _1430 / _1431;
                float _1433 = _1423 - _1422;
                float _1434 = _1433 * _1423;
                float _1435 = _1422 - _1421;
                float _1436 = _1435 * _1422;
                float _1437 = _1434 + _1436;
                float _1438 = _1421 - _1423;
                float _1439 = _1438 * _1421;
                float _1440 = _1437 + _1439;
                float _1441 = sqrt(_1440);
                float _1442 = _1441 * 1.75f;
                float _1443 = _1422 + _1421;
                float _1444 = _1443 + _1423;
                float _1445 = _1444 + _1442;
                float _1446 = _1445 * 0.3333333432674408f;
                float _1447 = _1432 + -0.4000000059604645f;
                float _1448 = _1447 * 5.0f;
                float _1449 = _1447 * 2.5f;
                float _1450 = abs(_1449);
                float _1451 = 1.0f - _1450;
                float _1452 = max(_1451, 0.0f);
                bool _1453 = (_1448 > 0.0f);
                bool _1454 = (_1448 < 0.0f);
                int _1455 = (int)(uint)(_1453);
                int _1456 = (int)(uint)(_1454);
                int _1457 = _1455 - _1456;
                float _1458 = float((int)(_1457));
                float _1459 = _1452 * _1452;
                float _1460 = 1.0f - _1459;
                float _1461 = _1458 * _1460;
                float _1462 = _1461 + 1.0f;
                float _1463 = _1462 * 0.02500000037252903f;
                bool _1464 = !(_1446 <= 0.0533333346247673f);
                do {
                  if (_1464) {
                    bool _1466 = !(_1446 >= 0.1599999964237213f);
                    if (_1466) {
                      float _1468 = 0.23999999463558197f / _1445;
                      float _1469 = _1468 + -0.5f;
                      float _1470 = _1469 * _1463;
                      _1472 = _1470;
                    } else {
                      _1472 = 0.0f;
                    }
                  } else {
                    _1472 = _1463;
                  }
                  float _1473 = _1472 + 1.0f;
                  float _1474 = _1473 * _1421;
                  float _1475 = _1473 * _1422;
                  float _1476 = _1473 * _1423;
                  bool _1477 = (_1474 == _1475);
                  bool _1478 = (_1475 == _1476);
                  bool _1479 = _1477 && _1478;
                  do {
                    if (!_1479) {
                      float _1481 = _1474 * 2.0f;
                      float _1482 = _1481 - _1475;
                      float _1483 = _1482 - _1476;
                      float _1484 = _1422 - _1423;
                      float _1485 = _1484 * 1.7320507764816284f;
                      float _1486 = _1485 * _1473;
                      float _1487 = _1486 / _1483;
                      float _1488 = atan(_1487);
                      float _1489 = _1488 + 3.1415927410125732f;
                      float _1490 = _1488 + -3.1415927410125732f;
                      bool _1491 = (_1483 < 0.0f);
                      bool _1492 = (_1483 == 0.0f);
                      bool _1493 = (_1486 >= 0.0f);
                      bool _1494 = (_1486 < 0.0f);
                      bool _1495 = _1493 && _1491;
                      float _1496 = select(_1495, _1489, _1488);
                      bool _1497 = _1494 && _1491;
                      float _1498 = select(_1497, _1490, _1496);
                      bool _1499 = _1494 && _1492;
                      bool _1500 = _1493 && _1492;
                      float _1501 = _1498 * 57.2957763671875f;
                      float _1502 = select(_1499, -90.0f, _1501);
                      float _1503 = select(_1500, 90.0f, _1502);
                      _1505 = _1503;
                    } else {
                      _1505 = 0.0f;
                    }
                    bool _1506 = (_1505 < 0.0f);
                    float _1507 = _1505 + 360.0f;
                    float _1508 = select(_1506, _1507, _1505);
                    float _1509 = max(_1508, 0.0f);
                    float _1510 = min(_1509, 360.0f);
                    bool _1511 = (_1510 < -180.0f);
                    do {
                      if (_1511) {
                        float _1513 = _1510 + 360.0f;
                        _1519 = _1513;
                      } else {
                        bool _1515 = (_1510 > 180.0f);
                        if (_1515) {
                          float _1517 = _1510 + -360.0f;
                          _1519 = _1517;
                        } else {
                          _1519 = _1510;
                        }
                      }
                      bool _1520 = (_1519 > -67.5f);
                      bool _1521 = (_1519 < 67.5f);
                      bool _1522 = _1520 && _1521;
                      do {
                        if (_1522) {
                          float _1524 = _1519 + 67.5f;
                          float _1525 = _1524 * 0.029629629105329514f;
                          int _1526 = int(_1525);
                          float _1527 = float((int)(_1526));
                          float _1528 = _1525 - _1527;
                          float _1529 = _1528 * _1528;
                          float _1530 = _1529 * _1528;
                          bool _1531 = (_1526 == 3);
                          if (_1531) {
                            float _1533 = _1530 * 0.1666666716337204f;
                            float _1534 = _1529 * 0.5f;
                            float _1535 = _1528 * 0.5f;
                            float _1536 = 0.1666666716337204f - _1535;
                            float _1537 = _1536 + _1534;
                            float _1538 = _1537 - _1533;
                            _1558 = _1538;
                          } else {
                            bool _1540 = (_1526 == 2);
                            if (_1540) {
                              float _1542 = _1530 * 0.5f;
                              float _1543 = 0.6666666865348816f - _1529;
                              float _1544 = _1543 + _1542;
                              _1558 = _1544;
                            } else {
                              bool _1546 = (_1526 == 1);
                              if (_1546) {
                                float _1548 = _1530 * -0.5f;
                                float _1549 = _1529 + _1528;
                                float _1550 = _1549 * 0.5f;
                                float _1551 = _1548 + 0.1666666716337204f;
                                float _1552 = _1551 + _1550;
                                _1558 = _1552;
                              } else {
                                bool _1554 = (_1526 == 0);
                                float _1555 = _1530 * 0.1666666716337204f;
                                float _1556 = select(_1554, _1555, 0.0f);
                                _1558 = _1556;
                              }
                            }
                          }
                        } else {
                          _1558 = 0.0f;
                        }
                        float _1559 = 0.029999999329447746f - _1474;
                        float _1560 = _1432 * 0.27000001072883606f;
                        float _1561 = _1560 * _1559;
                        float _1562 = _1561 * _1558;
                        float _1563 = _1562 + _1474;
                        float _1564 = max(_1563, 0.0f);
                        float _1565 = max(_1475, 0.0f);
                        float _1566 = max(_1476, 0.0f);
                        float _1567 = min(_1564, 65535.0f);
                        float _1568 = min(_1565, 65535.0f);
                        float _1569 = min(_1566, 65535.0f);
                        float _1570 = _1567 * 1.4514392614364624f;
                        float _1571 = mad(-0.2365107536315918f, _1568, _1570);
                        float _1572 = mad(-0.21492856740951538f, _1569, _1571);
                        float _1573 = _1567 * -0.07655377686023712f;
                        float _1574 = mad(1.17622971534729f, _1568, _1573);
                        float _1575 = mad(-0.09967592358589172f, _1569, _1574);
                        float _1576 = _1567 * 0.008316148072481155f;
                        float _1577 = mad(-0.006032449658960104f, _1568, _1576);
                        float _1578 = mad(0.9977163076400757f, _1569, _1577);
                        float _1579 = max(_1572, 0.0f);
                        float _1580 = max(_1575, 0.0f);
                        float _1581 = max(_1578, 0.0f);
                        float _1582 = min(_1579, 65504.0f);
                        float _1583 = min(_1580, 65504.0f);
                        float _1584 = min(_1581, 65504.0f);
                        float _1585 = dot(float3(_1582, _1583, _1584), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
                        float _1586 = _1582 - _1585;
                        float _1587 = _1583 - _1585;
                        float _1588 = _1584 - _1585;
                        float _1589 = _1586 * 0.9599999785423279f;
                        float _1590 = _1587 * 0.9599999785423279f;
                        float _1591 = _1588 * 0.9599999785423279f;
                        float _1592 = _1589 + _1585;
                        float _1593 = _1590 + _1585;
                        float _1594 = _1591 + _1585;
                        _16[0] = cb0_010x;
                        _16[1] = cb0_010y;
                        _16[2] = cb0_010z;
                        _16[3] = cb0_010w;
                        _16[4] = cb0_012x;
                        _16[5] = cb0_012x;
                        _17[0] = cb0_011x;
                        _17[1] = cb0_011y;
                        _17[2] = cb0_011z;
                        _17[3] = cb0_011w;
                        _17[4] = cb0_012y;
                        _17[5] = cb0_012y;
                        float _1607 = max(_1592, 1.000000013351432e-10f);
                        float _1608 = log2(_1607);
                        float _1609 = _1608 * 0.3010300099849701f;
                        float _1610 = log2(cb0_008x);
                        float _1611 = _1610 * 0.3010300099849701f;
                        bool _1612 = !(_1609 <= _1611);
                        do {
                          if (!_1612) {
                            float _1614 = log2(cb0_008y);
                            float _1615 = _1614 * 0.3010300099849701f;
                            _1680 = _1615;
                          } else {
                            bool _1617 = (_1609 > _1611);
                            float _1618 = log2(cb0_009x);
                            float _1619 = _1618 * 0.3010300099849701f;
                            bool _1620 = (_1609 < _1619);
                            bool _1621 = _1617 && _1620;
                            if (_1621) {
                              float _1623 = _1608 - _1610;
                              float _1624 = _1623 * 0.9030900001525879f;
                              float _1625 = _1618 - _1610;
                              float _1626 = _1625 * 0.3010300099849701f;
                              float _1627 = _1624 / _1626;
                              int _1628 = int(_1627);
                              float _1629 = float((int)(_1628));
                              float _1630 = _1627 - _1629;
                              float _1632 = _16[_1628];
                              int _1633 = _1628 + 1;
                              float _1635 = _16[_1633];
                              int _1636 = _1628 + 2;
                              float _1638 = _16[_1636];
                              float _1639 = _1630 * _1630;
                              float _1640 = _1632 * 0.5f;
                              float _1641 = mad(_1635, -1.0f, _1640);
                              float _1642 = mad(_1638, 0.5f, _1641);
                              float _1643 = _1635 - _1632;
                              float _1644 = mad(_1635, 0.5f, _1640);
                              float _1645 = dot(float3(_1639, _1630, 1.0f), float3(_1642, _1643, _1644));
                              _1680 = _1645;
                            } else {
                              bool _1647 = !(_1609 >= _1619);
                              do {
                                if (!_1647) {
                                  float _1649 = log2(cb0_008z);
                                  float _1650 = _1649 * 0.3010300099849701f;
                                  bool _1651 = (_1609 < _1650);
                                  if (_1651) {
                                    float _1653 = _1608 - _1618;
                                    float _1654 = _1653 * 0.9030900001525879f;
                                    float _1655 = _1649 - _1618;
                                    float _1656 = _1655 * 0.3010300099849701f;
                                    float _1657 = _1654 / _1656;
                                    int _1658 = int(_1657);
                                    float _1659 = float((int)(_1658));
                                    float _1660 = _1657 - _1659;
                                    float _1662 = _17[_1658];
                                    int _1663 = _1658 + 1;
                                    float _1665 = _17[_1663];
                                    int _1666 = _1658 + 2;
                                    float _1668 = _17[_1666];
                                    float _1669 = _1660 * _1660;
                                    float _1670 = _1662 * 0.5f;
                                    float _1671 = mad(_1665, -1.0f, _1670);
                                    float _1672 = mad(_1668, 0.5f, _1671);
                                    float _1673 = _1665 - _1662;
                                    float _1674 = mad(_1665, 0.5f, _1670);
                                    float _1675 = dot(float3(_1669, _1660, 1.0f), float3(_1672, _1673, _1674));
                                    _1680 = _1675;
                                    break;
                                  }
                                }
                                float _1677 = log2(cb0_008w);
                                float _1678 = _1677 * 0.3010300099849701f;
                                _1680 = _1678;
                              } while (false);
                            }
                          }
                          float _1681 = _1680 * 3.321928024291992f;
                          float _1682 = exp2(_1681);
                          _18[0] = cb0_010x;
                          _18[1] = cb0_010y;
                          _18[2] = cb0_010z;
                          _18[3] = cb0_010w;
                          _18[4] = cb0_012x;
                          _18[5] = cb0_012x;
                          _19[0] = cb0_011x;
                          _19[1] = cb0_011y;
                          _19[2] = cb0_011z;
                          _19[3] = cb0_011w;
                          _19[4] = cb0_012y;
                          _19[5] = cb0_012y;
                          float _1695 = max(_1593, 1.000000013351432e-10f);
                          float _1696 = log2(_1695);
                          float _1697 = _1696 * 0.3010300099849701f;
                          bool _1698 = !(_1697 <= _1611);
                          do {
                            if (!_1698) {
                              float _1700 = log2(cb0_008y);
                              float _1701 = _1700 * 0.3010300099849701f;
                              _1766 = _1701;
                            } else {
                              bool _1703 = (_1697 > _1611);
                              float _1704 = log2(cb0_009x);
                              float _1705 = _1704 * 0.3010300099849701f;
                              bool _1706 = (_1697 < _1705);
                              bool _1707 = _1703 && _1706;
                              if (_1707) {
                                float _1709 = _1696 - _1610;
                                float _1710 = _1709 * 0.9030900001525879f;
                                float _1711 = _1704 - _1610;
                                float _1712 = _1711 * 0.3010300099849701f;
                                float _1713 = _1710 / _1712;
                                int _1714 = int(_1713);
                                float _1715 = float((int)(_1714));
                                float _1716 = _1713 - _1715;
                                float _1718 = _18[_1714];
                                int _1719 = _1714 + 1;
                                float _1721 = _18[_1719];
                                int _1722 = _1714 + 2;
                                float _1724 = _18[_1722];
                                float _1725 = _1716 * _1716;
                                float _1726 = _1718 * 0.5f;
                                float _1727 = mad(_1721, -1.0f, _1726);
                                float _1728 = mad(_1724, 0.5f, _1727);
                                float _1729 = _1721 - _1718;
                                float _1730 = mad(_1721, 0.5f, _1726);
                                float _1731 = dot(float3(_1725, _1716, 1.0f), float3(_1728, _1729, _1730));
                                _1766 = _1731;
                              } else {
                                bool _1733 = !(_1697 >= _1705);
                                do {
                                  if (!_1733) {
                                    float _1735 = log2(cb0_008z);
                                    float _1736 = _1735 * 0.3010300099849701f;
                                    bool _1737 = (_1697 < _1736);
                                    if (_1737) {
                                      float _1739 = _1696 - _1704;
                                      float _1740 = _1739 * 0.9030900001525879f;
                                      float _1741 = _1735 - _1704;
                                      float _1742 = _1741 * 0.3010300099849701f;
                                      float _1743 = _1740 / _1742;
                                      int _1744 = int(_1743);
                                      float _1745 = float((int)(_1744));
                                      float _1746 = _1743 - _1745;
                                      float _1748 = _19[_1744];
                                      int _1749 = _1744 + 1;
                                      float _1751 = _19[_1749];
                                      int _1752 = _1744 + 2;
                                      float _1754 = _19[_1752];
                                      float _1755 = _1746 * _1746;
                                      float _1756 = _1748 * 0.5f;
                                      float _1757 = mad(_1751, -1.0f, _1756);
                                      float _1758 = mad(_1754, 0.5f, _1757);
                                      float _1759 = _1751 - _1748;
                                      float _1760 = mad(_1751, 0.5f, _1756);
                                      float _1761 = dot(float3(_1755, _1746, 1.0f), float3(_1758, _1759, _1760));
                                      _1766 = _1761;
                                      break;
                                    }
                                  }
                                  float _1763 = log2(cb0_008w);
                                  float _1764 = _1763 * 0.3010300099849701f;
                                  _1766 = _1764;
                                } while (false);
                              }
                            }
                            float _1767 = _1766 * 3.321928024291992f;
                            float _1768 = exp2(_1767);
                            float _1769 = max(_1594, 1.000000013351432e-10f);
                            float _1770 = log2(_1769);
                            float _1771 = _1770 * 0.3010300099849701f;
                            bool _1772 = !(_1771 <= _1611);
                            do {
                              if (!_1772) {
                                float _1774 = log2(cb0_008y);
                                float _1775 = _1774 * 0.3010300099849701f;
                                _1840 = _1775;
                              } else {
                                bool _1777 = (_1771 > _1611);
                                float _1778 = log2(cb0_009x);
                                float _1779 = _1778 * 0.3010300099849701f;
                                bool _1780 = (_1771 < _1779);
                                bool _1781 = _1777 && _1780;
                                if (_1781) {
                                  float _1783 = _1770 - _1610;
                                  float _1784 = _1783 * 0.9030900001525879f;
                                  float _1785 = _1778 - _1610;
                                  float _1786 = _1785 * 0.3010300099849701f;
                                  float _1787 = _1784 / _1786;
                                  int _1788 = int(_1787);
                                  float _1789 = float((int)(_1788));
                                  float _1790 = _1787 - _1789;
                                  float _1792 = _8[_1788];
                                  int _1793 = _1788 + 1;
                                  float _1795 = _8[_1793];
                                  int _1796 = _1788 + 2;
                                  float _1798 = _8[_1796];
                                  float _1799 = _1790 * _1790;
                                  float _1800 = _1792 * 0.5f;
                                  float _1801 = mad(_1795, -1.0f, _1800);
                                  float _1802 = mad(_1798, 0.5f, _1801);
                                  float _1803 = _1795 - _1792;
                                  float _1804 = mad(_1795, 0.5f, _1800);
                                  float _1805 = dot(float3(_1799, _1790, 1.0f), float3(_1802, _1803, _1804));
                                  _1840 = _1805;
                                } else {
                                  bool _1807 = !(_1771 >= _1779);
                                  do {
                                    if (!_1807) {
                                      float _1809 = log2(cb0_008z);
                                      float _1810 = _1809 * 0.3010300099849701f;
                                      bool _1811 = (_1771 < _1810);
                                      if (_1811) {
                                        float _1813 = _1770 - _1778;
                                        float _1814 = _1813 * 0.9030900001525879f;
                                        float _1815 = _1809 - _1778;
                                        float _1816 = _1815 * 0.3010300099849701f;
                                        float _1817 = _1814 / _1816;
                                        int _1818 = int(_1817);
                                        float _1819 = float((int)(_1818));
                                        float _1820 = _1817 - _1819;
                                        float _1822 = _9[_1818];
                                        int _1823 = _1818 + 1;
                                        float _1825 = _9[_1823];
                                        int _1826 = _1818 + 2;
                                        float _1828 = _9[_1826];
                                        float _1829 = _1820 * _1820;
                                        float _1830 = _1822 * 0.5f;
                                        float _1831 = mad(_1825, -1.0f, _1830);
                                        float _1832 = mad(_1828, 0.5f, _1831);
                                        float _1833 = _1825 - _1822;
                                        float _1834 = mad(_1825, 0.5f, _1830);
                                        float _1835 = dot(float3(_1829, _1820, 1.0f), float3(_1832, _1833, _1834));
                                        _1840 = _1835;
                                        break;
                                      }
                                    }
                                    float _1837 = log2(cb0_008w);
                                    float _1838 = _1837 * 0.3010300099849701f;
                                    _1840 = _1838;
                                  } while (false);
                                }
                              }
                              float _1841 = _1840 * 3.321928024291992f;
                              float _1842 = exp2(_1841);
                              float _1843 = _1682 - cb0_008y;
                              float _1844 = cb0_008w - cb0_008y;
                              float _1845 = _1843 / _1844;
                              float _1846 = _1768 - cb0_008y;
                              float _1847 = _1846 / _1844;
                              float _1848 = _1842 - cb0_008y;
                              float _1849 = _1848 / _1844;
                              float _1850 = _1845 * 0.6624541878700256f;
                              float _1851 = mad(0.13400420546531677f, _1847, _1850);
                              float _1852 = mad(0.15618768334388733f, _1849, _1851);
                              float _1853 = _1845 * 0.2722287178039551f;
                              float _1854 = mad(0.6740817427635193f, _1847, _1853);
                              float _1855 = mad(0.053689517080783844f, _1849, _1854);
                              float _1856 = _1845 * -0.005574649665504694f;
                              float _1857 = mad(0.00406073359772563f, _1847, _1856);
                              float _1858 = mad(1.0103391408920288f, _1849, _1857);
                              float _1859 = _1852 * 1.6410233974456787f;
                              float _1860 = mad(-0.32480329275131226f, _1855, _1859);
                              float _1861 = mad(-0.23642469942569733f, _1858, _1860);
                              float _1862 = _1852 * -0.663662850856781f;
                              float _1863 = mad(1.6153316497802734f, _1855, _1862);
                              float _1864 = mad(0.016756348311901093f, _1858, _1863);
                              float _1865 = _1852 * 0.011721894145011902f;
                              float _1866 = mad(-0.008284442126750946f, _1855, _1865);
                              float _1867 = mad(0.9883948564529419f, _1858, _1866);
                              float _1868 = max(_1861, 0.0f);
                              float _1869 = max(_1864, 0.0f);
                              float _1870 = max(_1867, 0.0f);
                              float _1871 = min(_1868, 1.0f);
                              float _1872 = min(_1869, 1.0f);
                              float _1873 = min(_1870, 1.0f);
                              float _1874 = _1871 * 0.6624541878700256f;
                              float _1875 = mad(0.13400420546531677f, _1872, _1874);
                              float _1876 = mad(0.15618768334388733f, _1873, _1875);
                              float _1877 = _1871 * 0.2722287178039551f;
                              float _1878 = mad(0.6740817427635193f, _1872, _1877);
                              float _1879 = mad(0.053689517080783844f, _1873, _1878);
                              float _1880 = _1871 * -0.005574649665504694f;
                              float _1881 = mad(0.00406073359772563f, _1872, _1880);
                              float _1882 = mad(1.0103391408920288f, _1873, _1881);
                              float _1883 = _1876 * 1.6410233974456787f;
                              float _1884 = mad(-0.32480329275131226f, _1879, _1883);
                              float _1885 = mad(-0.23642469942569733f, _1882, _1884);
                              float _1886 = _1876 * -0.663662850856781f;
                              float _1887 = mad(1.6153316497802734f, _1879, _1886);
                              float _1888 = mad(0.016756348311901093f, _1882, _1887);
                              float _1889 = _1876 * 0.011721894145011902f;
                              float _1890 = mad(-0.008284442126750946f, _1879, _1889);
                              float _1891 = mad(0.9883948564529419f, _1882, _1890);
                              float _1892 = max(_1885, 0.0f);
                              float _1893 = max(_1888, 0.0f);
                              float _1894 = max(_1891, 0.0f);
                              float _1895 = min(_1892, 65535.0f);
                              float _1896 = min(_1893, 65535.0f);
                              float _1897 = min(_1894, 65535.0f);
                              float _1898 = _1895 * cb0_008w;
                              float _1899 = _1896 * cb0_008w;
                              float _1900 = _1897 * cb0_008w;
                              float _1901 = max(_1898, 0.0f);
                              float _1902 = max(_1899, 0.0f);
                              float _1903 = max(_1900, 0.0f);
                              float _1904 = min(_1901, 65535.0f);
                              float _1905 = min(_1902, 65535.0f);
                              float _1906 = min(_1903, 65535.0f);
                              bool _1907 = (cb0_041w == 5);
                              do {
                                if (!_1907) {
                                  float _1909 = _1904 * _51;
                                  float _1910 = mad(_52, _1905, _1909);
                                  float _1911 = mad(_53, _1906, _1910);
                                  float _1912 = _1904 * _54;
                                  float _1913 = mad(_55, _1905, _1912);
                                  float _1914 = mad(_56, _1906, _1913);
                                  float _1915 = _1904 * _57;
                                  float _1916 = mad(_58, _1905, _1915);
                                  float _1917 = mad(_59, _1906, _1916);
                                  _1919 = _1911;
                                  _1920 = _1914;
                                  _1921 = _1917;
                                } else {
                                  _1919 = _1904;
                                  _1920 = _1905;
                                  _1921 = _1906;
                                }
                                float _1922 = _1919 * 9.999999747378752e-05f;
                                float _1923 = _1920 * 9.999999747378752e-05f;
                                float _1924 = _1921 * 9.999999747378752e-05f;
                                float _1925 = log2(_1922);
                                float _1926 = log2(_1923);
                                float _1927 = log2(_1924);
                                float _1928 = _1925 * 0.1593017578125f;
                                float _1929 = _1926 * 0.1593017578125f;
                                float _1930 = _1927 * 0.1593017578125f;
                                float _1931 = exp2(_1928);
                                float _1932 = exp2(_1929);
                                float _1933 = exp2(_1930);
                                float _1934 = _1931 * 18.8515625f;
                                float _1935 = _1932 * 18.8515625f;
                                float _1936 = _1933 * 18.8515625f;
                                float _1937 = _1934 + 0.8359375f;
                                float _1938 = _1935 + 0.8359375f;
                                float _1939 = _1936 + 0.8359375f;
                                float _1940 = _1931 * 18.6875f;
                                float _1941 = _1932 * 18.6875f;
                                float _1942 = _1933 * 18.6875f;
                                float _1943 = _1940 + 1.0f;
                                float _1944 = _1941 + 1.0f;
                                float _1945 = _1942 + 1.0f;
                                float _1946 = 1.0f / _1943;
                                float _1947 = 1.0f / _1944;
                                float _1948 = 1.0f / _1945;
                                float _1949 = _1946 * _1937;
                                float _1950 = _1947 * _1938;
                                float _1951 = _1948 * _1939;
                                float _1952 = log2(_1949);
                                float _1953 = log2(_1950);
                                float _1954 = log2(_1951);
                                float _1955 = _1952 * 78.84375f;
                                float _1956 = _1953 * 78.84375f;
                                float _1957 = _1954 * 78.84375f;
                                float _1958 = exp2(_1955);
                                float _1959 = exp2(_1956);
                                float _1960 = exp2(_1957);
                                _2860 = _1958;
                                _2861 = _1959;
                                _2862 = _1960;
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
        int _1962 = cb0_041w & -3;
        bool _1963 = (_1962 == 4);
        if (_1963) {
          do {
            if (_988) {
              float _1987 = _965 - cb0_013z;
              float _1988 = _966 - cb0_013z;
              float _1989 = _967 - cb0_013z;
              float _1990 = max(0.0f, _1987);
              float _1991 = max(0.0f, _1988);
              float _1992 = max(0.0f, _1989);
              _1994 = _1990;
              _1995 = _1991;
              _1996 = _1992;
            } else {
              _1994 = _965;
              _1995 = _966;
              _1996 = _967;
            }
            do {
              if (_1000) {
                float _1998 = _1994 + -0.18000000715255737f;
                float _1999 = _1995 + -0.18000000715255737f;
                float _2000 = _1996 + -0.18000000715255737f;
                float _2001 = _1998 * cb0_013y;
                float _2002 = _1999 * cb0_013y;
                float _2003 = _2000 * cb0_013y;
                float _2004 = _2001 + 0.18000000715255737f;
                float _2005 = _2002 + 0.18000000715255737f;
                float _2006 = _2003 + 0.18000000715255737f;
                float _2007 = max(0.0f, _2004);
                float _2008 = max(0.0f, _2005);
                float _2009 = max(0.0f, _2006);
                _2011 = _2007;
                _2012 = _2008;
                _2013 = _2009;
              } else {
                _2011 = _1994;
                _2012 = _1995;
                _2013 = _1996;
              }
              float _2014 = dot(float3(_2011, _2012, _2013), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
              float _2015 = _2011 - _2014;
              float _2016 = _2012 - _2014;
              float _2017 = _2013 - _2014;
              float _2018 = _2015 * cb0_013x;
              float _2019 = _2016 * cb0_013x;
              float _2020 = _2017 * cb0_013x;
              float _2021 = _2018 + _2014;
              float _2022 = _2019 + _2014;
              float _2023 = _2020 + _2014;
              do {
                if (_1028) {
                  float _2025 = max(_2022, _2023);
                  float _2026 = max(_2021, _2025);
                  float _2027 = min(_2022, _2023);
                  float _2028 = min(_2021, _2027);
                  float _2029 = _2026 - _2028;
                  float _2030 = saturate(_2029);
                  bool _2031 = (cb0_012w > 0.0f);
                  bool _2032 = (cb0_012w < 0.0f);
                  int _2033 = (int)(uint)(_2031);
                  int _2034 = (int)(uint)(_2032);
                  int _2035 = _2033 - _2034;
                  float _2036 = float((int)(_2035));
                  float _2037 = _2030 * _2036;
                  float _2038 = 1.0f - _2037;
                  float _2039 = _2038 * cb0_012w;
                  float _2040 = _2039 + 1.0f;
                  float _2041 = _2040 * _2018;
                  float _2042 = _2040 * _2019;
                  float _2043 = _2040 * _2020;
                  float _2044 = _2041 + _2014;
                  float _2045 = _2042 + _2014;
                  float _2046 = _2043 + _2014;
                  _2048 = _2044;
                  _2049 = _2045;
                  _2050 = _2046;
                } else {
                  _2048 = _2021;
                  _2049 = _2022;
                  _2050 = _2023;
                }
                float _2063 = _2048 * cb0_012z;
                float _2064 = _2049 * cb0_012z;
                float _2065 = _2050 * cb0_012z;
                float _2066 = (WorkingColorSpace_256[0].x) * _2063;
                float _2067 = mad((WorkingColorSpace_256[0].y), _2064, _2066);
                float _2068 = mad((WorkingColorSpace_256[0].z), _2065, _2067);
                float _2069 = (WorkingColorSpace_256[1].x) * _2063;
                float _2070 = mad((WorkingColorSpace_256[1].y), _2064, _2069);
                float _2071 = mad((WorkingColorSpace_256[1].z), _2065, _2070);
                float _2072 = (WorkingColorSpace_256[2].x) * _2063;
                float _2073 = mad((WorkingColorSpace_256[2].y), _2064, _2072);
                float _2074 = mad((WorkingColorSpace_256[2].z), _2065, _2073);
                float _2075 = _2068 * 1.4514392614364624f;
                float _2076 = mad(-0.2365107536315918f, _2071, _2075);
                float _2077 = mad(-0.21492856740951538f, _2074, _2076);
                float _2078 = _2068 * -0.07655377686023712f;
                float _2079 = mad(1.17622971534729f, _2071, _2078);
                float _2080 = mad(-0.09967592358589172f, _2074, _2079);
                float _2081 = _2068 * 0.008316148072481155f;
                float _2082 = mad(-0.006032449658960104f, _2071, _2081);
                float _2083 = mad(0.9977163076400757f, _2074, _2082);
                float _2084 = max(_2080, _2083);
                float _2085 = max(_2077, _2084);
                bool _2086 = (_2085 < 1.000000013351432e-10f);
                do {
                  if (!_2086) {
                    bool _2088 = (_2068 < 0.0f);
                    bool _2089 = (_2071 < 0.0f);
                    bool _2090 = (_2074 < 0.0f);
                    bool _2091 = _2088 || _2089;
                    bool _2092 = _2091 || _2090;
                    if (!_2092) {
                      float _2094 = _2085 - _2077;
                      float _2095 = abs(_2085);
                      float _2096 = _2094 / _2095;
                      float _2097 = _2085 - _2080;
                      float _2098 = _2097 / _2095;
                      float _2099 = _2085 - _2083;
                      float _2100 = _2099 / _2095;
                      bool _2101 = (_2096 < 0.8149999976158142f);
                      do {
                        if (!_2101) {
                          float _2103 = _2096 + -0.8149999976158142f;
                          float _2104 = _2103 * 3.0552830696105957f;
                          float _2105 = log2(_2104);
                          float _2106 = _2105 * 1.2000000476837158f;
                          float _2107 = exp2(_2106);
                          float _2108 = _2107 + 1.0f;
                          float _2109 = log2(_2108);
                          float _2110 = _2109 * 0.8333333134651184f;
                          float _2111 = exp2(_2110);
                          float _2112 = _2103 / _2111;
                          float _2113 = _2112 + 0.8149999976158142f;
                          _2115 = _2113;
                        } else {
                          _2115 = _2096;
                        }
                        bool _2116 = (_2098 < 0.8029999732971191f);
                        do {
                          if (!_2116) {
                            float _2118 = _2098 + -0.8029999732971191f;
                            float _2119 = _2118 * 3.4972610473632812f;
                            float _2120 = log2(_2119);
                            float _2121 = _2120 * 1.2000000476837158f;
                            float _2122 = exp2(_2121);
                            float _2123 = _2122 + 1.0f;
                            float _2124 = log2(_2123);
                            float _2125 = _2124 * 0.8333333134651184f;
                            float _2126 = exp2(_2125);
                            float _2127 = _2118 / _2126;
                            float _2128 = _2127 + 0.8029999732971191f;
                            _2130 = _2128;
                          } else {
                            _2130 = _2098;
                          }
                          bool _2131 = (_2100 < 0.8799999952316284f);
                          do {
                            if (!_2131) {
                              float _2133 = _2100 + -0.8799999952316284f;
                              float _2134 = _2133 * 6.810994625091553f;
                              float _2135 = log2(_2134);
                              float _2136 = _2135 * 1.2000000476837158f;
                              float _2137 = exp2(_2136);
                              float _2138 = _2137 + 1.0f;
                              float _2139 = log2(_2138);
                              float _2140 = _2139 * 0.8333333134651184f;
                              float _2141 = exp2(_2140);
                              float _2142 = _2133 / _2141;
                              float _2143 = _2142 + 0.8799999952316284f;
                              _2145 = _2143;
                            } else {
                              _2145 = _2100;
                            }
                            float _2146 = _2095 * _2115;
                            float _2147 = _2085 - _2146;
                            float _2148 = _2095 * _2130;
                            float _2149 = _2085 - _2148;
                            float _2150 = _2095 * _2145;
                            float _2151 = _2085 - _2150;
                            _2153 = _2147;
                            _2154 = _2149;
                            _2155 = _2151;
                          } while (false);
                        } while (false);
                      } while (false);
                    } else {
                      _2153 = _2077;
                      _2154 = _2080;
                      _2155 = _2083;
                    }
                  } else {
                    _2153 = _2077;
                    _2154 = _2080;
                    _2155 = _2083;
                  }
                  float _2156 = _2153 * 0.6954522132873535f;
                  float _2157 = mad(0.14067870378494263f, _2154, _2156);
                  float _2158 = mad(0.16386906802654266f, _2155, _2157);
                  float _2159 = _2153 * 0.044794563204050064f;
                  float _2160 = mad(0.8596711158752441f, _2154, _2159);
                  float _2161 = mad(0.0955343171954155f, _2155, _2160);
                  float _2162 = _2153 * -0.005525882821530104f;
                  float _2163 = mad(0.004025210160762072f, _2154, _2162);
                  float _2164 = mad(1.0015007257461548f, _2155, _2163);
                  float _2165 = _2158 - _2068;
                  float _2166 = _2161 - _2071;
                  float _2167 = _2164 - _2074;
                  float _2168 = _2165 * cb0_013w;
                  float _2169 = _2166 * cb0_013w;
                  float _2170 = _2167 * cb0_013w;
                  float _2171 = _2168 + _2068;
                  float _2172 = _2169 + _2071;
                  float _2173 = _2170 + _2074;
                  float _2174 = min(_2171, _2172);
                  float _2175 = min(_2174, _2173);
                  float _2176 = max(_2171, _2172);
                  float _2177 = max(_2176, _2173);
                  float _2178 = max(_2177, 1.000000013351432e-10f);
                  float _2179 = max(_2175, 1.000000013351432e-10f);
                  float _2180 = _2178 - _2179;
                  float _2181 = max(_2177, 0.009999999776482582f);
                  float _2182 = _2180 / _2181;
                  float _2183 = _2173 - _2172;
                  float _2184 = _2183 * _2173;
                  float _2185 = _2172 - _2171;
                  float _2186 = _2185 * _2172;
                  float _2187 = _2184 + _2186;
                  float _2188 = _2171 - _2173;
                  float _2189 = _2188 * _2171;
                  float _2190 = _2187 + _2189;
                  float _2191 = sqrt(_2190);
                  float _2192 = _2191 * 1.75f;
                  float _2193 = _2172 + _2171;
                  float _2194 = _2193 + _2173;
                  float _2195 = _2194 + _2192;
                  float _2196 = _2195 * 0.3333333432674408f;
                  float _2197 = _2182 + -0.4000000059604645f;
                  float _2198 = _2197 * 5.0f;
                  float _2199 = _2197 * 2.5f;
                  float _2200 = abs(_2199);
                  float _2201 = 1.0f - _2200;
                  float _2202 = max(_2201, 0.0f);
                  bool _2203 = (_2198 > 0.0f);
                  bool _2204 = (_2198 < 0.0f);
                  int _2205 = (int)(uint)(_2203);
                  int _2206 = (int)(uint)(_2204);
                  int _2207 = _2205 - _2206;
                  float _2208 = float((int)(_2207));
                  float _2209 = _2202 * _2202;
                  float _2210 = 1.0f - _2209;
                  float _2211 = _2208 * _2210;
                  float _2212 = _2211 + 1.0f;
                  float _2213 = _2212 * 0.02500000037252903f;
                  bool _2214 = !(_2196 <= 0.0533333346247673f);
                  do {
                    if (_2214) {
                      bool _2216 = !(_2196 >= 0.1599999964237213f);
                      if (_2216) {
                        float _2218 = 0.23999999463558197f / _2195;
                        float _2219 = _2218 + -0.5f;
                        float _2220 = _2219 * _2213;
                        _2222 = _2220;
                      } else {
                        _2222 = 0.0f;
                      }
                    } else {
                      _2222 = _2213;
                    }
                    float _2223 = _2222 + 1.0f;
                    float _2224 = _2223 * _2171;
                    float _2225 = _2223 * _2172;
                    float _2226 = _2223 * _2173;
                    bool _2227 = (_2224 == _2225);
                    bool _2228 = (_2225 == _2226);
                    bool _2229 = _2227 && _2228;
                    do {
                      if (!_2229) {
                        float _2231 = _2224 * 2.0f;
                        float _2232 = _2231 - _2225;
                        float _2233 = _2232 - _2226;
                        float _2234 = _2172 - _2173;
                        float _2235 = _2234 * 1.7320507764816284f;
                        float _2236 = _2235 * _2223;
                        float _2237 = _2236 / _2233;
                        float _2238 = atan(_2237);
                        float _2239 = _2238 + 3.1415927410125732f;
                        float _2240 = _2238 + -3.1415927410125732f;
                        bool _2241 = (_2233 < 0.0f);
                        bool _2242 = (_2233 == 0.0f);
                        bool _2243 = (_2236 >= 0.0f);
                        bool _2244 = (_2236 < 0.0f);
                        bool _2245 = _2243 && _2241;
                        float _2246 = select(_2245, _2239, _2238);
                        bool _2247 = _2244 && _2241;
                        float _2248 = select(_2247, _2240, _2246);
                        bool _2249 = _2244 && _2242;
                        bool _2250 = _2243 && _2242;
                        float _2251 = _2248 * 57.2957763671875f;
                        float _2252 = select(_2249, -90.0f, _2251);
                        float _2253 = select(_2250, 90.0f, _2252);
                        _2255 = _2253;
                      } else {
                        _2255 = 0.0f;
                      }
                      bool _2256 = (_2255 < 0.0f);
                      float _2257 = _2255 + 360.0f;
                      float _2258 = select(_2256, _2257, _2255);
                      float _2259 = max(_2258, 0.0f);
                      float _2260 = min(_2259, 360.0f);
                      bool _2261 = (_2260 < -180.0f);
                      do {
                        if (_2261) {
                          float _2263 = _2260 + 360.0f;
                          _2269 = _2263;
                        } else {
                          bool _2265 = (_2260 > 180.0f);
                          if (_2265) {
                            float _2267 = _2260 + -360.0f;
                            _2269 = _2267;
                          } else {
                            _2269 = _2260;
                          }
                        }
                        bool _2270 = (_2269 > -67.5f);
                        bool _2271 = (_2269 < 67.5f);
                        bool _2272 = _2270 && _2271;
                        do {
                          if (_2272) {
                            float _2274 = _2269 + 67.5f;
                            float _2275 = _2274 * 0.029629629105329514f;
                            int _2276 = int(_2275);
                            float _2277 = float((int)(_2276));
                            float _2278 = _2275 - _2277;
                            float _2279 = _2278 * _2278;
                            float _2280 = _2279 * _2278;
                            bool _2281 = (_2276 == 3);
                            if (_2281) {
                              float _2283 = _2280 * 0.1666666716337204f;
                              float _2284 = _2279 * 0.5f;
                              float _2285 = _2278 * 0.5f;
                              float _2286 = 0.1666666716337204f - _2285;
                              float _2287 = _2286 + _2284;
                              float _2288 = _2287 - _2283;
                              _2308 = _2288;
                            } else {
                              bool _2290 = (_2276 == 2);
                              if (_2290) {
                                float _2292 = _2280 * 0.5f;
                                float _2293 = 0.6666666865348816f - _2279;
                                float _2294 = _2293 + _2292;
                                _2308 = _2294;
                              } else {
                                bool _2296 = (_2276 == 1);
                                if (_2296) {
                                  float _2298 = _2280 * -0.5f;
                                  float _2299 = _2279 + _2278;
                                  float _2300 = _2299 * 0.5f;
                                  float _2301 = _2298 + 0.1666666716337204f;
                                  float _2302 = _2301 + _2300;
                                  _2308 = _2302;
                                } else {
                                  bool _2304 = (_2276 == 0);
                                  float _2305 = _2280 * 0.1666666716337204f;
                                  float _2306 = select(_2304, _2305, 0.0f);
                                  _2308 = _2306;
                                }
                              }
                            }
                          } else {
                            _2308 = 0.0f;
                          }
                          float _2309 = 0.029999999329447746f - _2224;
                          float _2310 = _2182 * 0.27000001072883606f;
                          float _2311 = _2310 * _2309;
                          float _2312 = _2311 * _2308;
                          float _2313 = _2312 + _2224;
                          float _2314 = max(_2313, 0.0f);
                          float _2315 = max(_2225, 0.0f);
                          float _2316 = max(_2226, 0.0f);
                          float _2317 = min(_2314, 65535.0f);
                          float _2318 = min(_2315, 65535.0f);
                          float _2319 = min(_2316, 65535.0f);
                          float _2320 = _2317 * 1.4514392614364624f;
                          float _2321 = mad(-0.2365107536315918f, _2318, _2320);
                          float _2322 = mad(-0.21492856740951538f, _2319, _2321);
                          float _2323 = _2317 * -0.07655377686023712f;
                          float _2324 = mad(1.17622971534729f, _2318, _2323);
                          float _2325 = mad(-0.09967592358589172f, _2319, _2324);
                          float _2326 = _2317 * 0.008316148072481155f;
                          float _2327 = mad(-0.006032449658960104f, _2318, _2326);
                          float _2328 = mad(0.9977163076400757f, _2319, _2327);
                          float _2329 = max(_2322, 0.0f);
                          float _2330 = max(_2325, 0.0f);
                          float _2331 = max(_2328, 0.0f);
                          float _2332 = min(_2329, 65504.0f);
                          float _2333 = min(_2330, 65504.0f);
                          float _2334 = min(_2331, 65504.0f);
                          float _2335 = dot(float3(_2332, _2333, _2334), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
                          float _2336 = _2332 - _2335;
                          float _2337 = _2333 - _2335;
                          float _2338 = _2334 - _2335;
                          float _2339 = _2336 * 0.9599999785423279f;
                          float _2340 = _2337 * 0.9599999785423279f;
                          float _2341 = _2338 * 0.9599999785423279f;
                          float _2342 = _2339 + _2335;
                          float _2343 = _2340 + _2335;
                          float _2344 = _2341 + _2335;
                          _14[0] = cb0_010x;
                          _14[1] = cb0_010y;
                          _14[2] = cb0_010z;
                          _14[3] = cb0_010w;
                          _14[4] = cb0_012x;
                          _14[5] = cb0_012x;
                          _15[0] = cb0_011x;
                          _15[1] = cb0_011y;
                          _15[2] = cb0_011z;
                          _15[3] = cb0_011w;
                          _15[4] = cb0_012y;
                          _15[5] = cb0_012y;
                          float _2357 = max(_2342, 1.000000013351432e-10f);
                          float _2358 = log2(_2357);
                          float _2359 = _2358 * 0.3010300099849701f;
                          float _2360 = log2(cb0_008x);
                          float _2361 = _2360 * 0.3010300099849701f;
                          bool _2362 = !(_2359 <= _2361);
                          do {
                            if (!_2362) {
                              float _2364 = log2(cb0_008y);
                              float _2365 = _2364 * 0.3010300099849701f;
                              _2430 = _2365;
                            } else {
                              bool _2367 = (_2359 > _2361);
                              float _2368 = log2(cb0_009x);
                              float _2369 = _2368 * 0.3010300099849701f;
                              bool _2370 = (_2359 < _2369);
                              bool _2371 = _2367 && _2370;
                              if (_2371) {
                                float _2373 = _2358 - _2360;
                                float _2374 = _2373 * 0.9030900001525879f;
                                float _2375 = _2368 - _2360;
                                float _2376 = _2375 * 0.3010300099849701f;
                                float _2377 = _2374 / _2376;
                                int _2378 = int(_2377);
                                float _2379 = float((int)(_2378));
                                float _2380 = _2377 - _2379;
                                float _2382 = _14[_2378];
                                int _2383 = _2378 + 1;
                                float _2385 = _14[_2383];
                                int _2386 = _2378 + 2;
                                float _2388 = _14[_2386];
                                float _2389 = _2380 * _2380;
                                float _2390 = _2382 * 0.5f;
                                float _2391 = mad(_2385, -1.0f, _2390);
                                float _2392 = mad(_2388, 0.5f, _2391);
                                float _2393 = _2385 - _2382;
                                float _2394 = mad(_2385, 0.5f, _2390);
                                float _2395 = dot(float3(_2389, _2380, 1.0f), float3(_2392, _2393, _2394));
                                _2430 = _2395;
                              } else {
                                bool _2397 = !(_2359 >= _2369);
                                do {
                                  if (!_2397) {
                                    float _2399 = log2(cb0_008z);
                                    float _2400 = _2399 * 0.3010300099849701f;
                                    bool _2401 = (_2359 < _2400);
                                    if (_2401) {
                                      float _2403 = _2358 - _2368;
                                      float _2404 = _2403 * 0.9030900001525879f;
                                      float _2405 = _2399 - _2368;
                                      float _2406 = _2405 * 0.3010300099849701f;
                                      float _2407 = _2404 / _2406;
                                      int _2408 = int(_2407);
                                      float _2409 = float((int)(_2408));
                                      float _2410 = _2407 - _2409;
                                      float _2412 = _15[_2408];
                                      int _2413 = _2408 + 1;
                                      float _2415 = _15[_2413];
                                      int _2416 = _2408 + 2;
                                      float _2418 = _15[_2416];
                                      float _2419 = _2410 * _2410;
                                      float _2420 = _2412 * 0.5f;
                                      float _2421 = mad(_2415, -1.0f, _2420);
                                      float _2422 = mad(_2418, 0.5f, _2421);
                                      float _2423 = _2415 - _2412;
                                      float _2424 = mad(_2415, 0.5f, _2420);
                                      float _2425 = dot(float3(_2419, _2410, 1.0f), float3(_2422, _2423, _2424));
                                      _2430 = _2425;
                                      break;
                                    }
                                  }
                                  float _2427 = log2(cb0_008w);
                                  float _2428 = _2427 * 0.3010300099849701f;
                                  _2430 = _2428;
                                } while (false);
                              }
                            }
                            float _2431 = _2430 * 3.321928024291992f;
                            float _2432 = exp2(_2431);
                            _10[0] = cb0_010x;
                            _10[1] = cb0_010y;
                            _10[2] = cb0_010z;
                            _10[3] = cb0_010w;
                            _10[4] = cb0_012x;
                            _10[5] = cb0_012x;
                            _11[0] = cb0_011x;
                            _11[1] = cb0_011y;
                            _11[2] = cb0_011z;
                            _11[3] = cb0_011w;
                            _11[4] = cb0_012y;
                            _11[5] = cb0_012y;
                            float _2445 = max(_2343, 1.000000013351432e-10f);
                            float _2446 = log2(_2445);
                            float _2447 = _2446 * 0.3010300099849701f;
                            bool _2448 = !(_2447 <= _2361);
                            do {
                              if (!_2448) {
                                float _2450 = log2(cb0_008y);
                                float _2451 = _2450 * 0.3010300099849701f;
                                _2516 = _2451;
                              } else {
                                bool _2453 = (_2447 > _2361);
                                float _2454 = log2(cb0_009x);
                                float _2455 = _2454 * 0.3010300099849701f;
                                bool _2456 = (_2447 < _2455);
                                bool _2457 = _2453 && _2456;
                                if (_2457) {
                                  float _2459 = _2446 - _2360;
                                  float _2460 = _2459 * 0.9030900001525879f;
                                  float _2461 = _2454 - _2360;
                                  float _2462 = _2461 * 0.3010300099849701f;
                                  float _2463 = _2460 / _2462;
                                  int _2464 = int(_2463);
                                  float _2465 = float((int)(_2464));
                                  float _2466 = _2463 - _2465;
                                  float _2468 = _10[_2464];
                                  int _2469 = _2464 + 1;
                                  float _2471 = _10[_2469];
                                  int _2472 = _2464 + 2;
                                  float _2474 = _10[_2472];
                                  float _2475 = _2466 * _2466;
                                  float _2476 = _2468 * 0.5f;
                                  float _2477 = mad(_2471, -1.0f, _2476);
                                  float _2478 = mad(_2474, 0.5f, _2477);
                                  float _2479 = _2471 - _2468;
                                  float _2480 = mad(_2471, 0.5f, _2476);
                                  float _2481 = dot(float3(_2475, _2466, 1.0f), float3(_2478, _2479, _2480));
                                  _2516 = _2481;
                                } else {
                                  bool _2483 = !(_2447 >= _2455);
                                  do {
                                    if (!_2483) {
                                      float _2485 = log2(cb0_008z);
                                      float _2486 = _2485 * 0.3010300099849701f;
                                      bool _2487 = (_2447 < _2486);
                                      if (_2487) {
                                        float _2489 = _2446 - _2454;
                                        float _2490 = _2489 * 0.9030900001525879f;
                                        float _2491 = _2485 - _2454;
                                        float _2492 = _2491 * 0.3010300099849701f;
                                        float _2493 = _2490 / _2492;
                                        int _2494 = int(_2493);
                                        float _2495 = float((int)(_2494));
                                        float _2496 = _2493 - _2495;
                                        float _2498 = _11[_2494];
                                        int _2499 = _2494 + 1;
                                        float _2501 = _11[_2499];
                                        int _2502 = _2494 + 2;
                                        float _2504 = _11[_2502];
                                        float _2505 = _2496 * _2496;
                                        float _2506 = _2498 * 0.5f;
                                        float _2507 = mad(_2501, -1.0f, _2506);
                                        float _2508 = mad(_2504, 0.5f, _2507);
                                        float _2509 = _2501 - _2498;
                                        float _2510 = mad(_2501, 0.5f, _2506);
                                        float _2511 = dot(float3(_2505, _2496, 1.0f), float3(_2508, _2509, _2510));
                                        _2516 = _2511;
                                        break;
                                      }
                                    }
                                    float _2513 = log2(cb0_008w);
                                    float _2514 = _2513 * 0.3010300099849701f;
                                    _2516 = _2514;
                                  } while (false);
                                }
                              }
                              float _2517 = _2516 * 3.321928024291992f;
                              float _2518 = exp2(_2517);
                              _12[0] = cb0_010x;
                              _12[1] = cb0_010y;
                              _12[2] = cb0_010z;
                              _12[3] = cb0_010w;
                              _12[4] = cb0_012x;
                              _12[5] = cb0_012x;
                              _13[0] = cb0_011x;
                              _13[1] = cb0_011y;
                              _13[2] = cb0_011z;
                              _13[3] = cb0_011w;
                              _13[4] = cb0_012y;
                              _13[5] = cb0_012y;
                              float _2531 = max(_2344, 1.000000013351432e-10f);
                              float _2532 = log2(_2531);
                              float _2533 = _2532 * 0.3010300099849701f;
                              bool _2534 = !(_2533 <= _2361);
                              do {
                                if (!_2534) {
                                  float _2536 = log2(cb0_008y);
                                  float _2537 = _2536 * 0.3010300099849701f;
                                  _2602 = _2537;
                                } else {
                                  bool _2539 = (_2533 > _2361);
                                  float _2540 = log2(cb0_009x);
                                  float _2541 = _2540 * 0.3010300099849701f;
                                  bool _2542 = (_2533 < _2541);
                                  bool _2543 = _2539 && _2542;
                                  if (_2543) {
                                    float _2545 = _2532 - _2360;
                                    float _2546 = _2545 * 0.9030900001525879f;
                                    float _2547 = _2540 - _2360;
                                    float _2548 = _2547 * 0.3010300099849701f;
                                    float _2549 = _2546 / _2548;
                                    int _2550 = int(_2549);
                                    float _2551 = float((int)(_2550));
                                    float _2552 = _2549 - _2551;
                                    float _2554 = _12[_2550];
                                    int _2555 = _2550 + 1;
                                    float _2557 = _12[_2555];
                                    int _2558 = _2550 + 2;
                                    float _2560 = _12[_2558];
                                    float _2561 = _2552 * _2552;
                                    float _2562 = _2554 * 0.5f;
                                    float _2563 = mad(_2557, -1.0f, _2562);
                                    float _2564 = mad(_2560, 0.5f, _2563);
                                    float _2565 = _2557 - _2554;
                                    float _2566 = mad(_2557, 0.5f, _2562);
                                    float _2567 = dot(float3(_2561, _2552, 1.0f), float3(_2564, _2565, _2566));
                                    _2602 = _2567;
                                  } else {
                                    bool _2569 = !(_2533 >= _2541);
                                    do {
                                      if (!_2569) {
                                        float _2571 = log2(cb0_008z);
                                        float _2572 = _2571 * 0.3010300099849701f;
                                        bool _2573 = (_2533 < _2572);
                                        if (_2573) {
                                          float _2575 = _2532 - _2540;
                                          float _2576 = _2575 * 0.9030900001525879f;
                                          float _2577 = _2571 - _2540;
                                          float _2578 = _2577 * 0.3010300099849701f;
                                          float _2579 = _2576 / _2578;
                                          int _2580 = int(_2579);
                                          float _2581 = float((int)(_2580));
                                          float _2582 = _2579 - _2581;
                                          float _2584 = _13[_2580];
                                          int _2585 = _2580 + 1;
                                          float _2587 = _13[_2585];
                                          int _2588 = _2580 + 2;
                                          float _2590 = _13[_2588];
                                          float _2591 = _2582 * _2582;
                                          float _2592 = _2584 * 0.5f;
                                          float _2593 = mad(_2587, -1.0f, _2592);
                                          float _2594 = mad(_2590, 0.5f, _2593);
                                          float _2595 = _2587 - _2584;
                                          float _2596 = mad(_2587, 0.5f, _2592);
                                          float _2597 = dot(float3(_2591, _2582, 1.0f), float3(_2594, _2595, _2596));
                                          _2602 = _2597;
                                          break;
                                        }
                                      }
                                      float _2599 = log2(cb0_008w);
                                      float _2600 = _2599 * 0.3010300099849701f;
                                      _2602 = _2600;
                                    } while (false);
                                  }
                                }
                                float _2603 = _2602 * 3.321928024291992f;
                                float _2604 = exp2(_2603);
                                float _2605 = _2432 - cb0_008y;
                                float _2606 = cb0_008w - cb0_008y;
                                float _2607 = _2605 / _2606;
                                float _2608 = _2518 - cb0_008y;
                                float _2609 = _2608 / _2606;
                                float _2610 = _2604 - cb0_008y;
                                float _2611 = _2610 / _2606;
                                float _2612 = _2607 * 0.6624541878700256f;
                                float _2613 = mad(0.13400420546531677f, _2609, _2612);
                                float _2614 = mad(0.15618768334388733f, _2611, _2613);
                                float _2615 = _2607 * 0.2722287178039551f;
                                float _2616 = mad(0.6740817427635193f, _2609, _2615);
                                float _2617 = mad(0.053689517080783844f, _2611, _2616);
                                float _2618 = _2607 * -0.005574649665504694f;
                                float _2619 = mad(0.00406073359772563f, _2609, _2618);
                                float _2620 = mad(1.0103391408920288f, _2611, _2619);
                                float _2621 = _2614 * 1.6410233974456787f;
                                float _2622 = mad(-0.32480329275131226f, _2617, _2621);
                                float _2623 = mad(-0.23642469942569733f, _2620, _2622);
                                float _2624 = _2614 * -0.663662850856781f;
                                float _2625 = mad(1.6153316497802734f, _2617, _2624);
                                float _2626 = mad(0.016756348311901093f, _2620, _2625);
                                float _2627 = _2614 * 0.011721894145011902f;
                                float _2628 = mad(-0.008284442126750946f, _2617, _2627);
                                float _2629 = mad(0.9883948564529419f, _2620, _2628);
                                float _2630 = max(_2623, 0.0f);
                                float _2631 = max(_2626, 0.0f);
                                float _2632 = max(_2629, 0.0f);
                                float _2633 = min(_2630, 1.0f);
                                float _2634 = min(_2631, 1.0f);
                                float _2635 = min(_2632, 1.0f);
                                float _2636 = _2633 * 0.6624541878700256f;
                                float _2637 = mad(0.13400420546531677f, _2634, _2636);
                                float _2638 = mad(0.15618768334388733f, _2635, _2637);
                                float _2639 = _2633 * 0.2722287178039551f;
                                float _2640 = mad(0.6740817427635193f, _2634, _2639);
                                float _2641 = mad(0.053689517080783844f, _2635, _2640);
                                float _2642 = _2633 * -0.005574649665504694f;
                                float _2643 = mad(0.00406073359772563f, _2634, _2642);
                                float _2644 = mad(1.0103391408920288f, _2635, _2643);
                                float _2645 = _2638 * 1.6410233974456787f;
                                float _2646 = mad(-0.32480329275131226f, _2641, _2645);
                                float _2647 = mad(-0.23642469942569733f, _2644, _2646);
                                float _2648 = _2638 * -0.663662850856781f;
                                float _2649 = mad(1.6153316497802734f, _2641, _2648);
                                float _2650 = mad(0.016756348311901093f, _2644, _2649);
                                float _2651 = _2638 * 0.011721894145011902f;
                                float _2652 = mad(-0.008284442126750946f, _2641, _2651);
                                float _2653 = mad(0.9883948564529419f, _2644, _2652);
                                float _2654 = max(_2647, 0.0f);
                                float _2655 = max(_2650, 0.0f);
                                float _2656 = max(_2653, 0.0f);
                                float _2657 = min(_2654, 65535.0f);
                                float _2658 = min(_2655, 65535.0f);
                                float _2659 = min(_2656, 65535.0f);
                                float _2660 = _2657 * cb0_008w;
                                float _2661 = _2658 * cb0_008w;
                                float _2662 = _2659 * cb0_008w;
                                float _2663 = max(_2660, 0.0f);
                                float _2664 = max(_2661, 0.0f);
                                float _2665 = max(_2662, 0.0f);
                                float _2666 = min(_2663, 65535.0f);
                                float _2667 = min(_2664, 65535.0f);
                                float _2668 = min(_2665, 65535.0f);
                                bool _2669 = (cb0_041w == 6);
                                do {
                                  if (!_2669) {
                                    float _2671 = _2666 * _51;
                                    float _2672 = mad(_52, _2667, _2671);
                                    float _2673 = mad(_53, _2668, _2672);
                                    float _2674 = _2666 * _54;
                                    float _2675 = mad(_55, _2667, _2674);
                                    float _2676 = mad(_56, _2668, _2675);
                                    float _2677 = _2666 * _57;
                                    float _2678 = mad(_58, _2667, _2677);
                                    float _2679 = mad(_59, _2668, _2678);
                                    _2681 = _2673;
                                    _2682 = _2676;
                                    _2683 = _2679;
                                  } else {
                                    _2681 = _2666;
                                    _2682 = _2667;
                                    _2683 = _2668;
                                  }
                                  float _2684 = _2681 * 9.999999747378752e-05f;
                                  float _2685 = _2682 * 9.999999747378752e-05f;
                                  float _2686 = _2683 * 9.999999747378752e-05f;
                                  float _2687 = log2(_2684);
                                  float _2688 = log2(_2685);
                                  float _2689 = log2(_2686);
                                  float _2690 = _2687 * 0.1593017578125f;
                                  float _2691 = _2688 * 0.1593017578125f;
                                  float _2692 = _2689 * 0.1593017578125f;
                                  float _2693 = exp2(_2690);
                                  float _2694 = exp2(_2691);
                                  float _2695 = exp2(_2692);
                                  float _2696 = _2693 * 18.8515625f;
                                  float _2697 = _2694 * 18.8515625f;
                                  float _2698 = _2695 * 18.8515625f;
                                  float _2699 = _2696 + 0.8359375f;
                                  float _2700 = _2697 + 0.8359375f;
                                  float _2701 = _2698 + 0.8359375f;
                                  float _2702 = _2693 * 18.6875f;
                                  float _2703 = _2694 * 18.6875f;
                                  float _2704 = _2695 * 18.6875f;
                                  float _2705 = _2702 + 1.0f;
                                  float _2706 = _2703 + 1.0f;
                                  float _2707 = _2704 + 1.0f;
                                  float _2708 = 1.0f / _2705;
                                  float _2709 = 1.0f / _2706;
                                  float _2710 = 1.0f / _2707;
                                  float _2711 = _2708 * _2699;
                                  float _2712 = _2709 * _2700;
                                  float _2713 = _2710 * _2701;
                                  float _2714 = log2(_2711);
                                  float _2715 = log2(_2712);
                                  float _2716 = log2(_2713);
                                  float _2717 = _2714 * 78.84375f;
                                  float _2718 = _2715 * 78.84375f;
                                  float _2719 = _2716 * 78.84375f;
                                  float _2720 = exp2(_2717);
                                  float _2721 = exp2(_2718);
                                  float _2722 = exp2(_2719);
                                  _2860 = _2720;
                                  _2861 = _2721;
                                  _2862 = _2722;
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
          bool _2724 = (cb0_041w == 7);
          if (_2724) {
            float _2738 = (WorkingColorSpace_128[0].x) * _965;
            float _2739 = mad((WorkingColorSpace_128[0].y), _966, _2738);
            float _2740 = mad((WorkingColorSpace_128[0].z), _967, _2739);
            float _2741 = (WorkingColorSpace_128[1].x) * _965;
            float _2742 = mad((WorkingColorSpace_128[1].y), _966, _2741);
            float _2743 = mad((WorkingColorSpace_128[1].z), _967, _2742);
            float _2744 = (WorkingColorSpace_128[2].x) * _965;
            float _2745 = mad((WorkingColorSpace_128[2].y), _966, _2744);
            float _2746 = mad((WorkingColorSpace_128[2].z), _967, _2745);
            float _2747 = _2740 * _51;
            float _2748 = mad(_52, _2743, _2747);
            float _2749 = mad(_53, _2746, _2748);
            float _2750 = _2740 * _54;
            float _2751 = mad(_55, _2743, _2750);
            float _2752 = mad(_56, _2746, _2751);
            float _2753 = _2740 * _57;
            float _2754 = mad(_58, _2743, _2753);
            float _2755 = mad(_59, _2746, _2754);
            float _2756 = _2749 * 9.999999747378752e-05f;
            float _2757 = _2752 * 9.999999747378752e-05f;
            float _2758 = _2755 * 9.999999747378752e-05f;
            float _2759 = log2(_2756);
            float _2760 = log2(_2757);
            float _2761 = log2(_2758);
            float _2762 = _2759 * 0.1593017578125f;
            float _2763 = _2760 * 0.1593017578125f;
            float _2764 = _2761 * 0.1593017578125f;
            float _2765 = exp2(_2762);
            float _2766 = exp2(_2763);
            float _2767 = exp2(_2764);
            float _2768 = _2765 * 18.8515625f;
            float _2769 = _2766 * 18.8515625f;
            float _2770 = _2767 * 18.8515625f;
            float _2771 = _2768 + 0.8359375f;
            float _2772 = _2769 + 0.8359375f;
            float _2773 = _2770 + 0.8359375f;
            float _2774 = _2765 * 18.6875f;
            float _2775 = _2766 * 18.6875f;
            float _2776 = _2767 * 18.6875f;
            float _2777 = _2774 + 1.0f;
            float _2778 = _2775 + 1.0f;
            float _2779 = _2776 + 1.0f;
            float _2780 = 1.0f / _2777;
            float _2781 = 1.0f / _2778;
            float _2782 = 1.0f / _2779;
            float _2783 = _2780 * _2771;
            float _2784 = _2781 * _2772;
            float _2785 = _2782 * _2773;
            float _2786 = log2(_2783);
            float _2787 = log2(_2784);
            float _2788 = log2(_2785);
            float _2789 = _2786 * 78.84375f;
            float _2790 = _2787 * 78.84375f;
            float _2791 = _2788 * 78.84375f;
            float _2792 = exp2(_2789);
            float _2793 = exp2(_2790);
            float _2794 = exp2(_2791);
            _2860 = _2792;
            _2861 = _2793;
            _2862 = _2794;
          } else {
            bool _2796 = (cb0_041w == 8);
            if (!_2796) {
              bool _2798 = (cb0_041w == 9);
              if (_2798) {
                float _2812 = (WorkingColorSpace_128[0].x) * _953;
                float _2813 = mad((WorkingColorSpace_128[0].y), _954, _2812);
                float _2814 = mad((WorkingColorSpace_128[0].z), _955, _2813);
                float _2815 = (WorkingColorSpace_128[1].x) * _953;
                float _2816 = mad((WorkingColorSpace_128[1].y), _954, _2815);
                float _2817 = mad((WorkingColorSpace_128[1].z), _955, _2816);
                float _2818 = (WorkingColorSpace_128[2].x) * _953;
                float _2819 = mad((WorkingColorSpace_128[2].y), _954, _2818);
                float _2820 = mad((WorkingColorSpace_128[2].z), _955, _2819);
                float _2821 = _2814 * _51;
                float _2822 = mad(_52, _2817, _2821);
                float _2823 = mad(_53, _2820, _2822);
                float _2824 = _2814 * _54;
                float _2825 = mad(_55, _2817, _2824);
                float _2826 = mad(_56, _2820, _2825);
                float _2827 = _2814 * _57;
                float _2828 = mad(_58, _2817, _2827);
                float _2829 = mad(_59, _2820, _2828);
                _2860 = _2823;
                _2861 = _2826;
                _2862 = _2829;
              } else {
                float _2831 = (WorkingColorSpace_128[0].x) * _1053;
                float _2832 = mad((WorkingColorSpace_128[0].y), _1054, _2831);
                float _2833 = mad((WorkingColorSpace_128[0].z), _1055, _2832);
                float _2834 = (WorkingColorSpace_128[1].x) * _1053;
                float _2835 = mad((WorkingColorSpace_128[1].y), _1054, _2834);
                float _2836 = mad((WorkingColorSpace_128[1].z), _1055, _2835);
                float _2837 = (WorkingColorSpace_128[2].x) * _1053;
                float _2838 = mad((WorkingColorSpace_128[2].y), _1054, _2837);
                float _2839 = mad((WorkingColorSpace_128[2].z), _1055, _2838);
                float _2840 = _2833 * _51;
                float _2841 = mad(_52, _2836, _2840);
                float _2842 = mad(_53, _2839, _2841);
                float _2843 = _2833 * _54;
                float _2844 = mad(_55, _2836, _2843);
                float _2845 = mad(_56, _2839, _2844);
                float _2846 = _2833 * _57;
                float _2847 = mad(_58, _2836, _2846);
                float _2848 = mad(_59, _2839, _2847);
                float _2850 = log2(_2842);
                float _2851 = log2(_2845);
                float _2852 = log2(_2848);
                float _2853 = _2850 * cb0_041z;
                float _2854 = _2851 * cb0_041z;
                float _2855 = _2852 * cb0_041z;
                float _2856 = exp2(_2853);
                float _2857 = exp2(_2854);
                float _2858 = exp2(_2855);
                _2860 = _2856;
                _2861 = _2857;
                _2862 = _2858;
              }
            } else {
              _2860 = _965;
              _2861 = _966;
              _2862 = _967;
            }
          }
        }
      }
    }
  }
  float _2863 = _2860 * 0.9523810148239136f;
  float _2864 = _2861 * 0.9523810148239136f;
  float _2865 = _2862 * 0.9523810148239136f;
  SV_Target.x = _2863;
  SV_Target.y = _2864;
  SV_Target.z = _2865;
  SV_Target.w = 0.0f;
  return SV_Target;
}

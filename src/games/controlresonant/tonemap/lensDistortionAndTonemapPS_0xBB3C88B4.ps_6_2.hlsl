#include "./tonemap.hlsli"

StructuredBuffer<float> g_bBrightness : register(t0);

Texture2D<float4> g_tFilmGrain : register(t1);

Texture2D<float4> g_tBaseColorCorrectionMap : register(t2);

Texture2D<float4> g_tSource : register(t3);

Texture2D<float4> g_tSourceReferenceImage : register(t4);

cbuffer shared_sys_constants : register(b0) {
  float2 g_vOutputRes : packoffset(c000.x);
  float2 g_vInvOutputRes : packoffset(c000.z);
  float g_fAlphaFadeMinMultiplier : packoffset(c001.x);
  float g_fAlphaFadeStartDistance : packoffset(c001.y);
  float g_fAlphaFadeEndDistance : packoffset(c001.z);
  float g_fAlphaFadeDynamicObjectMinOpacity : packoffset(c001.w);
  float4 g_vAlphaFadeProjectionConstants : packoffset(c002.x);
  float4 g_vProjectionConstants : packoffset(c003.x);
};

cbuffer shared_sys : register(b1) {
  float2 g_vScreenRes : packoffset(c000.x);
  float2 g_vInvScreenRes : packoffset(c000.z);
};

cbuffer shared_time : register(b2) {
  float g_fWorldTime : packoffset(c000.x);
  float g_fWorldTimeDelta : packoffset(c000.y);
  float g_fRealTime : packoffset(c000.z);
  float g_fRealTimeDelta : packoffset(c000.w);
  uint g_uTemporalFrame : packoffset(c001.x);
  uint g_uCurrentFrame : packoffset(c001.y);
  int g_bCinematicActive : packoffset(c001.z);
};

cbuffer shared_hdr_global : register(b3) {
  int g_bHDR : packoffset(c000.x);
  int g_bHDR_scRGB : packoffset(c000.y);
  float g_fSDRBrightnessMultiplier : packoffset(c000.z);
  float g_fMaxOutputNits : packoffset(c000.w);
};

cbuffer shared_hdr : register(b4) {
  float g_fExposureCompensationInEV100 : packoffset(c000.x);
};

cbuffer shared_tonemap_general : register(b5) {
  float g_fVignetteExp : packoffset(c000.x);
  float g_fTonemapWhitepoint : packoffset(c000.y);
  float3 g_vTonemapCrosstalk : packoffset(c001.x);
  float3 g_vTonemapCrosstalkSaturation : packoffset(c002.x);
  float4 g_vTonemapGTParams : packoffset(c003.x);
  float g_fTonemapSaturation : packoffset(c004.x);
  float g_fTonemapBrightness : packoffset(c004.y);
  float g_fFilmGrainIntensity : packoffset(c004.z);
  int2 g_vFilmGrainOffset : packoffset(c005.x);
  int g_bEnableHDRLUT : packoffset(c005.z);
  int g_iTonemapper : packoffset(c005.w);
  float g_fAgxMinEV : packoffset(c006.x);
  float g_fAgxEVRange : packoffset(c006.y);
  float g_fAgxRcpEVRange : packoffset(c006.z);
  float g_fAgxToePower : packoffset(c006.w);
  float g_fAgxShoulderPower : packoffset(c007.x);
  float g_fAgxToeScale : packoffset(c007.y);
  float g_fAgxShoulderScale : packoffset(c007.z);
  float g_fAgxRcpToePower : packoffset(c007.w);
  float g_fAgxRcpShoulderPower : packoffset(c008.x);
  float g_fAgxSlopeOverToeScale : packoffset(c008.y);
  float g_fAgxSlopeOverShoulderScale : packoffset(c008.z);
  float3 g_vAgxInsetRow0 : packoffset(c009.x);
  float3 g_vAgxInsetRow1 : packoffset(c010.x);
  float3 g_vAgxInsetRow2 : packoffset(c011.x);
  float3 g_vAgxOutsetRow0 : packoffset(c012.x);
  float3 g_vAgxOutsetRow1 : packoffset(c013.x);
  float3 g_vAgxOutsetRow2 : packoffset(c014.x);
  float g_fAgxHDRRatio : packoffset(c014.w);
  float g_fAgxHDRHighlightContrast : packoffset(c015.x);
  float g_fAgxHDRContrastEase : packoffset(c015.y);
  float g_fAgxHDRShoulderPower : packoffset(c015.z);
  float g_fAgxHDRRcpShoulderPower : packoffset(c015.w);
  float g_fAgxHDRShoulderRange : packoffset(c016.x);
  float g_fAgxHDRMidGreyOverShoulderRange : packoffset(c016.y);
};

cbuffer shared_tonemap_post : register(b6) {
  float g_fPaperWhite : packoffset(c000.x);
  int g_bApplyVignette : packoffset(c000.y);
  int g_bApplyFilmGrain : packoffset(c000.z);
};

cbuffer sourceres : register(b7) {
  float2 g_vSourceRes : packoffset(c000.x);
};

cbuffer postprocess : register(b8) {
  float4 g_vPostClearColor : packoffset(c000.x);
  float4 g_vLensDistortionParams : packoffset(c001.x);
  float2 g_vLensDistortionUVScale : packoffset(c002.x);
  float g_fLensDistortionJincSize : packoffset(c002.z);
  float g_fLensDistortionJincLobes : packoffset(c002.w);
  float2 g_vOverriddenAspectRatioUVScale : packoffset(c003.x);
  int g_bPostProcessApplyTonemap : packoffset(c003.z);
  int g_bPostProcessApplyColorGrade : packoffset(c003.w);
  int g_bPostProcessConvertToBackBufferFormat : packoffset(c004.x);
  int g_bDebugLUT : packoffset(c004.y);
  int g_bDebugValidateOutputRange : packoffset(c004.z);
  int g_bDebugReferenceImage : packoffset(c004.w);
  float4 g_vOverlayRect : packoffset(c005.x);
  float g_fWaveformGain : packoffset(c006.x);
  float g_fCieGain : packoffset(c006.y);
};

SamplerState g_sLinearClamp_internal : register(s6, space1);

// DXIL FirstbitHi: returns bit position counting from MSB (leading zeros count)
uint firstbithigh_msb(int value) {
  return (value == 0) ? 0xFFFFFFFF : (31u - firstbithigh(value));
}
uint firstbithigh_msb(uint value) {
  return (value == 0) ? 0xFFFFFFFF : (31u - firstbithigh(value));
}

float4 main(
    precise noperspective float4 SV_Position : SV_Position) : SV_Target {
  float4 SV_Target;
  float _21;
  float _22;
  float _32;
  float _33;
  float _63;
  float _64;
  float _276;
  float _277;
  float _278;
  float _338;
  float _339;
  float _340;
  float _353;
  float _373;
  float _374;
  float _375;
  float _413;
  float _414;
  float _415;
  float _635;
  float _636;
  float _637;
  float _734;
  float _755;
  float _779;
  float _800;
  float _824;
  float _913;
  float _914;
  float _915;
  float _964;
  float _965;
  float _966;
  float _1051;
  float _1062;
  float _1073;
  float _1115;
  float _1126;
  float _1137;
  float _1150;
  float _1151;
  float _1152;
  float _1311;
  float _1312;
  float _1313;
  float _1322;
  float _1323;
  float _1324;
  float _1372;
  float _1373;
  float _1374;
  float _1431;
  float _1442;
  float _1453;
  float _1454;
  float _1455;
  bool _1484;
  float _1505;
  float _1506;
  float _1507;
  float _1540;
  float _1541;
  float _1542;
  float _1558;
  float _1559;
  float _1560;
  float _44;
  float _48;
  float _49;
  float _53;
  float _57;
  float _69;
  float _70;
  float _74;
  float _75;
  float _78;
  float _79;
  float _80;
  float _81;
  float _82;
  float _83;
  float _84;
  float _85;
  float _92;
  float _93;
  float _94;
  float _95;
  float _96;
  float _97;
  float _110;
  float _111;
  float _114;
  float _115;
  float _116;
  float _117;
  float _126;
  float _127;
  float _128;
  float _129;
  float _130;
  float _131;
  float4 _132;
  float4 _139;
  float4 _149;
  float4 _162;
  float4 _169;
  float4 _176;
  float4 _183;
  float4 _190;
  float4 _197;
  float4 _228;
  float4 _233;
  float4 _238;
  float4 _271;
  bool _280;
  uint _284;
  uint _285;
  float _293;
  float _295;
  float _296;
  float _317;
  float _318;
  float _319;
  float _321;
  float _326;
  float _330;
  bool _343;
  bool _345;
  float _377;
  float _381;
  float _382;
  float _383;
  float _384;
  float _393;
  float _394;
  float _408;
  bool _418;
  float _434;
  float _435;
  float _436;
  float _464;
  float _465;
  float _466;
  int _470;
  int _471;
  int _472;
  float _476;
  float _477;
  float _478;
  int _483;
  int _488;
  int _493;
  bool _494;
  bool _495;
  bool _496;
  float4 _514;
  float4 _529;
  float4 _544;
  float4 _559;
  float _566;
  float _573;
  float _577;
  float _578;
  float _582;
  float _586;
  float _595;
  float _598;
  float _601;
  float _603;
  float _605;
  float _607;
  float _611;
  float _612;
  float _613;
  float _616;
  float _619;
  float _622;
  float _624;
  float _668;
  float _669;
  float _670;
  float _692;
  float _693;
  float _694;
  float _704;
  float _705;
  float _706;
  bool _707;
  float _710;
  float _742;
  bool _756;
  float _758;
  float _787;
  bool _801;
  float _803;
  float _832;
  float _849;
  float _850;
  float _851;
  bool _852;
  float _859;
  bool _872;
  float _879;
  bool _892;
  float _899;
  float _934;
  float _935;
  float _936;
  float _951;
  float _952;
  float _953;
  float _954;
  float _959;
  float _972;
  float _974;
  float _980;
  float _988;
  float _1002;
  float _1003;
  float _1004;
  float _1009;
  float _1037;
  float _1038;
  float _1039;
  float _1080;
  float _1082;
  float _1083;
  float _1084;
  float _1086;
  float4 _1088;
  float4 _1092;
  float _1102;
  float _1103;
  float _1104;
  float _1139;
  float _1161;
  float _1166;
  float _1168;
  float _1169;
  float _1170;
  float _1171;
  float _1181;
  float _1185;
  float _1234;
  float _1235;
  float _1236;
  float _1241;
  float _1254;
  float _1255;
  float _1256;
  float _1288;
  float _1290;
  float _1292;
  float _1293;
  float _1306;
  float4 _1336;
  float _1346;
  float _1347;
  float _1348;
  float _1352;
  float _1358;
  uint _1378;
  uint _1379;
  uint2 _1380;
  float4 _1394;
  float _1400;
  float _1402;
  float _1404;
  float _1408;
  float _1409;
  float _1410;
  float _1461;
  float _1464;
  float _1467;
  float _1471;
  float _1490;
  float _1500;
  bool _1513;
  float _1527;
  float _1528;
  float _1529;
  _21 = g_vInvOutputRes.x * SV_Position.x;
  _22 = g_vInvOutputRes.y * SV_Position.y;
  _32 = ((_21 * 2.0f) + -1.0f) / g_vLensDistortionUVScale.x;
  _33 = ((_22 * 2.0f) + -1.0f) / g_vLensDistortionUVScale.y;
  if (!(!(g_vLensDistortionParams.w >= 0.0f))) {
    _44 = (g_vLensDistortionParams.x - ((_32 * _32) * g_vLensDistortionParams.y)) - ((_33 * _33) * g_vLensDistortionParams.z);
    _63 = (_32 / _44);
    _64 = (_33 / _44);
  } else {
    _48 = _32 * 0.5f;
    _49 = _33 * 0.5f;
    _53 = sqrt((_49 * _49) + (_48 * _48));
    _57 = (((_53 * _53) * g_vLensDistortionParams.w) + 1.0f) * _53;
    _63 = (_57 * (_32 / _53));
    _64 = (_57 * (_33 / _53));
  }
  _69 = ((_63 * g_vLensDistortionUVScale.x) + 1.0f) * 0.5f;
  _70 = ((_64 * g_vLensDistortionUVScale.y) + 1.0f) * 0.5f;
  _74 = _69 * g_vSourceRes.x;
  _75 = _70 * g_vSourceRes.y;
  _78 = floor(_74 + -0.5f);
  _79 = floor(_75 + -0.5f);
  _80 = _78 + 0.5f;
  _81 = _79 + 0.5f;
  _82 = _74 - _80;
  _83 = _75 - _81;
  _84 = _82 * 0.5f;
  _85 = _83 * 0.5f;
  _92 = (((1.0f - _84) * _82) + -0.5f) * _82;
  _93 = (((1.0f - _85) * _83) + -0.5f) * _83;
  _94 = _82 * _82;
  _95 = _83 * _83;
  _96 = _82 * 1.5f;
  _97 = _83 * 1.5f;
  _110 = (((2.0f - _96) * _82) + 0.5f) * _82;
  _111 = (((2.0f - _97) * _83) + 0.5f) * _83;
  _114 = (_84 + -0.5f) * _94;
  _115 = (_85 + -0.5f) * _95;
  _116 = (((_96 + -2.5f) * _94) + 1.0f) + _110;
  _117 = (((_97 + -2.5f) * _95) + 1.0f) + _111;
  _126 = (_78 + -0.5f) / g_vSourceRes.x;
  _127 = (_79 + -0.5f) / g_vSourceRes.y;
  _128 = (_78 + 2.5f) / g_vSourceRes.x;
  _129 = (_79 + 2.5f) / g_vSourceRes.y;
  _130 = ((_110 / _116) + _80) / g_vSourceRes.x;
  _131 = ((_111 / _117) + _81) / g_vSourceRes.y;
  _132 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_126, _127), 0.0f);
  _139 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_130, _127), 0.0f);
  _149 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_128, _127), 0.0f);
  _162 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_126, _131), 0.0f);
  _169 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_130, _131), 0.0f);
  _176 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_128, _131), 0.0f);
  _183 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_126, _129), 0.0f);
  _190 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_130, _129), 0.0f);
  _197 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_128, _129), 0.0f);
  _228 = g_tSource.GatherRed(g_sLinearClamp_internal, float2(_69, _70));
  _233 = g_tSource.GatherGreen(g_sLinearClamp_internal, float2(_69, _70));
  _238 = g_tSource.GatherBlue(g_sLinearClamp_internal, float2(_69, _70));
  if (!(g_bDebugReferenceImage == 0)) {
    _271 = g_tSourceReferenceImage.Sample(g_sLinearClamp_internal, float2(_21, _22));
    _276 = _271.x;
    _277 = _271.y;
    _278 = _271.z;
  } else {
    _276 = min(max(((((((_169.x * _116) + (_162.x * _92)) + (_176.x * _114)) * _117) + ((((_139.x * _116) + (_132.x * _92)) + (_149.x * _114)) * _93)) + ((((_190.x * _116) + (_183.x * _92)) + (_197.x * _114)) * _115)), min(min(_228.x, _228.y), min(_228.z, _228.w))), max(max(_228.x, _228.y), max(_228.z, _228.w)));
    _277 = min(max(((((((_169.y * _116) + (_162.y * _92)) + (_176.y * _114)) * _117) + ((((_139.y * _116) + (_132.y * _92)) + (_149.y * _114)) * _93)) + ((((_190.y * _116) + (_183.y * _92)) + (_197.y * _114)) * _115)), min(min(_233.x, _233.y), min(_233.z, _233.w))), max(max(_233.x, _233.y), max(_233.z, _233.w)));
    _278 = min(max(((((((_169.z * _116) + (_162.z * _92)) + (_176.z * _114)) * _117) + ((((_139.z * _116) + (_132.z * _92)) + (_149.z * _114)) * _93)) + ((((_190.z * _116) + (_183.z * _92)) + (_197.z * _114)) * _115)), min(min(_238.x, _238.y), min(_238.z, _238.w))), max(max(_238.x, _238.y), max(_238.z, _238.w)));
  }
  _280 = (g_bDebugLUT == 0);
  if (!(_280)) {
    _284 = (uint)(int(SV_Position.x)) + (uint)(-96);
    _285 = (uint)(int(SV_Position.y)) + (uint)(-112);
    if (((int)_285 < (int)300) && (((int)_284 < (int)500) && ((int)(_285 | _284) > (int)-1))) {
      _293 = float((int)(_284));
      _295 = _293 * 0.0020000000949949026f;
      _296 = float((int)(_285)) * 0.005333333276212215f;
      _317 = saturate(2.0f - (abs(frac(_296) + -0.5f) * 6.0f)) * 2.0f;
      _318 = saturate(2.0f - (abs(frac(_296 + 0.3333333432674408f) + -0.5f) * 6.0f)) * 2.0f;
      _319 = saturate(2.0f - (abs(frac(_296 + -0.3333333432674408f) + -0.5f) * 6.0f)) * 2.0f;
      _321 = g_bBrightness[0];
      _326 = _295 * _295;
      _330 = ((_293 * 0.25f) * (_326 * _326)) * (_321 / exp2(g_fExposureCompensationInEV100));
      _338 = ((_317 * _317) * _330);
      _339 = ((_318 * _318) * _330);
      _340 = ((_319 * _319) * _330);
    } else {
      _338 = _276;
      _339 = _277;
      _340 = _278;
    }
  } else {
    _338 = _276;
    _339 = _277;
    _340 = _278;
  }
  _343 = (g_bPostProcessApplyTonemap == 0);
  _345 = (g_bPostProcessApplyColorGrade != 0);
  if (!(_343)) {
    _353 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
  } else {
    _353 = 1.0f;
  }
  if (_345) {
    _373 = max(_338, 0.0f);
    _374 = max(_339, 0.0f);
    _375 = max(_340, 0.0f);
  } else {
    _373 = _338;
    _374 = _339;
    _375 = _340;
  }
  _377 = g_bBrightness[1];
  _381 = exp2(g_fExposureCompensationInEV100) * _377;
  _382 = _381 * _373;
  _383 = _381 * _374;
  _384 = _381 * _375;
  if (!(g_bApplyVignette == 0)) {
    _393 = ((((g_vOverriddenAspectRatioUVScale.x * _21) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
    _394 = (((g_vOverriddenAspectRatioUVScale.y * _22) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
    _408 = saturate(exp2(log2(saturate(1.0f - sqrt((_393 * _393) + (_394 * _394))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _413 = (_408 * _382);
    _414 = (_408 * _383);
    _415 = (_408 * _384);
  } else {
    _413 = _382;
    _414 = _383;
    _415 = _384;
  }
  _418 = (g_bEnableHDRLUT == 0);
  if (!(_418 || (!_345))) {
    _434 = exp2(log2(saturate(_413 * 0.00800000037997961f)) * 0.1593017578125f);
    _435 = exp2(log2(saturate(_414 * 0.00800000037997961f)) * 0.1593017578125f);
    _436 = exp2(log2(saturate(_415 * 0.00800000037997961f)) * 0.1593017578125f);
    _464 = saturate(exp2(log2(((_434 * 18.8515625f) + 0.8359375f) / ((_434 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _465 = saturate(exp2(log2(((_435 * 18.8515625f) + 0.8359375f) / ((_435 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _466 = saturate(exp2(log2(((_436 * 18.8515625f) + 0.8359375f) / ((_436 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _470 = int(floor(_464));
    _471 = int(floor(_465));
    _472 = int(floor(_466));
    _476 = _464 - float((int)(_470));
    _477 = _465 - float((int)(_471));
    _478 = _466 - float((int)(_472));
    _483 = ((int)(uint)((int)(_478 > _476))) + ((int)(uint)((int)(_477 > _476)));
    _488 = ((int)(uint)((int)(_478 > _477))) + ((int)(uint)((int)(_476 >= _477)));
    _493 = ((int)(uint)((int)(_476 >= _478))) + ((int)(uint)((int)(_477 >= _478)));
    _494 = (_483 == 0);
    _495 = (_488 == 0);
    _496 = (_493 == 0);
    _514 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_472), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_470), (int)(0))), (int)(47))), min((int)(max((int)(_471), (int)(0))), (int)(47)), 0));
    _529 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_496))) + _472))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_494))) + _470))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_495))) + _471))), (int)(0))), (int)(47)), 0));
    _544 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_493 < (uint)2)))) + _472))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_483 < (uint)2)))) + _470))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_488 < (uint)2)))) + _471))), (int)(0))), (int)(47)), 0));
    _559 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_472 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_470 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_471 + 1u))), (int)(0))), (int)(47)), 0));
    _566 = dot(float3(_476, _477, _478), float3(((float)((bool)_494)), ((float)((bool)_495)), ((float)((bool)_496))));
    _573 = dot(float3(_476, _477, _478), float3(((float)((bool)(uint)(_483 == 2))), ((float)((bool)(uint)(_488 == 2))), ((float)((bool)(uint)(_493 == 2)))));
    _577 = (((_477 + _476) + _478) - _566) - _573;
    _578 = 1.0f - _566;
    _582 = _566 - _577;
    _586 = _577 - _573;
    _595 = (((_573 * _559.x) + (_578 * _514.x)) + (_582 * _529.x)) + (_586 * _544.x);
    _598 = (((_573 * _559.y) + (_578 * _514.y)) + (_582 * _529.y)) + (_586 * _544.y);
    _601 = (((_573 * _559.z) + (_578 * _514.z)) + (_582 * _529.z)) + (_586 * _544.z);
    _603 = mad(0.21580375730991364f, _601, mad(0.3963377773761749f, _598, _595));
    _605 = mad(-0.0638541728258133f, _601, mad(-0.10556134581565857f, _598, _595));
    _607 = mad(-1.2914855480194092f, _601, mad(-0.08948417752981186f, _598, _595));
    _611 = (_603 * _603) * _603;
    _612 = (_605 * _605) * _605;
    _613 = (_607 * _607) * _607;
    _616 = mad(0.23096993565559387f, _613, mad(-3.307711601257324f, _612, (_611 * 4.076741695404053f)));
    _619 = mad(-0.34131938219070435f, _613, mad(2.609757423400879f, _612, (_611 * -1.2684379816055298f)));
    _622 = mad(1.7076146602630615f, _613, mad(-0.7034186124801636f, _612, (_611 * -0.004196086432784796f)));
    _624 = dot(float3(_616, _619, _622), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _635 = (lerp(_624, _616, g_fTonemapSaturation));
    _636 = (lerp(_624, _619, g_fTonemapSaturation));
    _637 = (lerp(_624, _622, g_fTonemapSaturation));
  } else {
    _635 = _413;
    _636 = _414;
    _637 = _415;
  }
  if (!(_343)) {
    do {
      _1311 = _635;
      _1312 = _636;
      _1313 = _637;
      if (!(g_iTonemapper == 0)) {
        if (g_iTonemapper == 2) {
#if 1
          float3 agx_color = ApplyRemedyAgX(
              _635, _636, _637, _353,
              g_bHDR, g_fAgxMinEV, g_fAgxEVRange, g_fAgxRcpEVRange,
              g_fAgxToePower, g_fAgxShoulderPower, g_fAgxToeScale, g_fAgxShoulderScale,
              g_fAgxRcpToePower, g_fAgxRcpShoulderPower,
              g_fAgxSlopeOverToeScale, g_fAgxSlopeOverShoulderScale,
              g_vAgxInsetRow0, g_vAgxInsetRow1, g_vAgxInsetRow2,
              g_vAgxOutsetRow0, g_vAgxOutsetRow1, g_vAgxOutsetRow2,
              g_fAgxHDRRatio, g_fAgxHDRHighlightContrast, g_fAgxHDRContrastEase,
              g_fAgxHDRShoulderPower, g_fAgxHDRRcpShoulderPower,
              g_fAgxHDRShoulderRange, g_fAgxHDRMidGreyOverShoulderRange,
              SV_Position.xy * g_vInvOutputRes);
          _1311 = agx_color.x;
          _1312 = agx_color.y;
          _1313 = agx_color.z;
#else
          _668 = max(_635, 0.0f);
          _669 = max(_636, 0.0f);
          _670 = max(_637, 0.0f);
          _692 = (log2(max(mad(g_vAgxInsetRow0.z, _670, mad(g_vAgxInsetRow0.y, _669, (_668 * g_vAgxInsetRow0.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _693 = (log2(max(mad(g_vAgxInsetRow1.z, _670, mad(g_vAgxInsetRow1.y, _669, (_668 * g_vAgxInsetRow1.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _694 = (log2(max(mad(g_vAgxInsetRow2.z, _670, mad(g_vAgxInsetRow2.y, _669, (_668 * g_vAgxInsetRow2.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          do {
            if (g_fAgxHDRRatio > 1.0f) {
              _704 = max(_692, 0.0f);
              _705 = max(_693, 0.0f);
              _706 = max(_694, 0.0f);
              _707 = (_704 >= 0.6060606241226196f);
              _710 = (_704 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_707) {
                  _734 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _710)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _710)) + -1.0f));
                } else {
                  _734 = ((0.6060606241226196f - _704) * g_fAgxSlopeOverToeScale);
                }
                _742 = _734 / exp2(log2(exp2(log2(_734) * select(_707, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_707, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_707) {
                    _755 = exp2(log2((g_fAgxHDRShoulderRange * _742) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _755 = (0.4894371032714844f - (_742 * g_fAgxToeScale));
                  }
                  _756 = (_705 >= 0.6060606241226196f);
                  _758 = (_705 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_756) {
                      _779 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _758)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _758)) + -1.0f));
                    } else {
                      _779 = ((0.6060606241226196f - _705) * g_fAgxSlopeOverToeScale);
                    }
                    _787 = _779 / exp2(log2(exp2(log2(_779) * select(_756, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_756, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_756) {
                        _800 = exp2(log2((g_fAgxHDRShoulderRange * _787) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _800 = (0.4894371032714844f - (_787 * g_fAgxToeScale));
                      }
                      _801 = (_706 >= 0.6060606241226196f);
                      _803 = (_706 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_801) {
                          _824 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _803)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _803)) + -1.0f));
                        } else {
                          _824 = ((0.6060606241226196f - _706) * g_fAgxSlopeOverToeScale);
                        }
                        _832 = _824 / exp2(log2(exp2(log2(_824) * select(_801, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_801, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        if (_801) {
                          _913 = _755;
                          _914 = _800;
                          _915 = exp2(log2((g_fAgxHDRShoulderRange * _832) + 0.18000000715255737f) * 0.4166666567325592f);
                        } else {
                          _913 = _755;
                          _914 = _800;
                          _915 = (0.4894371032714844f - (_832 * g_fAgxToeScale));
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _849 = saturate(_692);
              _850 = saturate(_693);
              _851 = saturate(_694);
              _852 = (_849 >= 0.6060606241226196f);
              _859 = abs(_849 + -0.6060606241226196f) * select(_852, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _872 = (_850 >= 0.6060606241226196f);
              _879 = abs(_850 + -0.6060606241226196f) * select(_872, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _892 = (_851 >= 0.6060606241226196f);
              _899 = abs(_851 + -0.6060606241226196f) * select(_892, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _913 = (((_859 / exp2(log2(exp2(log2(_859) * select(_852, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_852, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_852, g_fAgxShoulderScale, (-0.0f - select(_852, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _914 = (((_879 / exp2(log2(exp2(log2(_879) * select(_872, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_872, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_872, g_fAgxShoulderScale, (-0.0f - select(_872, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _915 = (((_899 / exp2(log2(exp2(log2(_899) * select(_892, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_892, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_892, g_fAgxShoulderScale, (-0.0f - select(_892, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
            }
            _934 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _915, mad(g_vAgxOutsetRow0.y, _914, (_913 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
            _935 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _915, mad(g_vAgxOutsetRow1.y, _914, (_913 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
            _936 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _915, mad(g_vAgxOutsetRow2.y, _914, (_913 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
            _1311 = (mad(-0.07283977419137955f, _936, mad(-0.5876564383506775f, _935, (_934 * 1.6604962348937988f))) * _353);
            _1312 = (mad(-0.008348013274371624f, _936, mad(1.1328951120376587f, _935, (_934 * -0.1245470941066742f))) * _353);
            _1313 = (mad(1.118751049041748f, _936, mad(-0.10059737414121628f, _935, (_934 * -0.018153680488467216f))) * _353);
          } while (false);
#endif
        } else {
          if (_418) {
            _951 = max(_635, 0.0f);
            _952 = max(_636, 0.0f);
            _953 = max(_637, 0.0f);
            _954 = dot(float3(_951, _952, _953), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            do {
              _964 = _951;
              _965 = _952;
              _966 = _953;
              if (!(_954 == 0.0f)) {
                _959 = max(dot(float3(_635, _636, _637), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _954;
                _964 = (_959 * _951);
                _965 = (_959 * _952);
                _966 = (_959 * _953);
              }
              _972 = max(max(_964, max(_965, _966)), 0.0f);
              _974 = 1.0f / max(_972, 1.1754943508222875e-38f);
              _980 = (pow(_972, g_vTonemapGTParams.x));
              _988 = _980 / (((pow(_980, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
              _1002 = exp2(log2(_974 * _964) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
              _1003 = exp2(log2(_974 * _965) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
              _1004 = exp2(log2(_974 * _966) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
              _1009 = log2(_988);
              _1037 = saturate(exp2(log2((exp2(_1009 * g_vTonemapCrosstalk.x) * (1.0f - _1002)) + _1002) * g_vTonemapCrosstalkSaturation.x) * _988);
              _1038 = saturate(exp2(log2((exp2(_1009 * g_vTonemapCrosstalk.y) * (1.0f - _1003)) + _1003) * g_vTonemapCrosstalkSaturation.y) * _988);
              _1039 = saturate(exp2(log2((exp2(_1009 * g_vTonemapCrosstalk.z) * (1.0f - _1004)) + _1004) * g_vTonemapCrosstalkSaturation.z) * _988);
              do {
                _1150 = _1037;
                _1151 = _1038;
                _1152 = _1039;
                if (_345) {
                  do {
                    [branch] if (!(_1037 <= 0.0031308000907301903f)) {
                      _1051 = (((pow(_1037, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    }
                    else {
                      _1051 = (_1037 * 12.920000076293945f);
                    }
                    do {
                      [branch] if (!(_1038 <= 0.0031308000907301903f)) {
                        _1062 = (((pow(_1038, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      }
                      else {
                        _1062 = (_1038 * 12.920000076293945f);
                      }
                      do {
                        [branch] if (!(_1039 <= 0.0031308000907301903f)) {
                          _1073 = (((pow(_1039, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _1073 = (_1039 * 12.920000076293945f);
                        }
                        _1080 = (saturate(_1062) * 0.96875f) + 0.015625f;
                        _1082 = max((saturate(_1073) * 31.0f), 0.0f);
                        _1083 = floor(_1082);
                        _1084 = _1082 - _1083;
                        _1086 = (((saturate(_1051) * 0.96875f) + 0.015625f) + _1083) * 0.03125f;
                        _1088 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_1086, _1080), 0.0f);
                        _1092 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_1086 + 0.03125f), _1080), 0.0f);
                        _1102 = ((_1092.x - _1088.x) * _1084) + _1088.x;
                        _1103 = ((_1092.y - _1088.y) * _1084) + _1088.y;
                        _1104 = ((_1092.z - _1088.z) * _1084) + _1088.z;
                        do {
                          [branch] if (!(_1102 <= 0.040449999272823334f)) {
                            _1115 = exp2(log2((_1102 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                          }
                          else {
                            _1115 = (_1102 * 0.07739938050508499f);
                          }
                          do {
                            [branch] if (!(_1103 <= 0.040449999272823334f)) {
                              _1126 = exp2(log2((_1103 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            else {
                              _1126 = (_1103 * 0.07739938050508499f);
                            }
                            do {
                              [branch] if (!(_1104 <= 0.040449999272823334f)) {
                                _1137 = exp2(log2((_1104 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _1137 = (_1104 * 0.07739938050508499f);
                              }
                              _1139 = dot(float3(_1115, _1126, _1137), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                              _1150 = (lerp(_1139, _1115, g_fTonemapSaturation));
                              _1151 = (lerp(_1139, _1126, g_fTonemapSaturation));
                              _1152 = (lerp(_1139, _1137, g_fTonemapSaturation));
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                }
                _1311 = (_1150 * _353);
                _1312 = (_1151 * _353);
                _1313 = (_1152 * _353);
              } while (false);
            } while (false);
          } else {
            _1161 = g_fMaxOutputNits * 0.012500000186264515f;
            _1166 = max(abs(_635), max(abs(_636), abs(_637)));
            _1168 = 1.0f / max(_1166, 1.1754943508222875e-38f);
            _1169 = _1168 * _635;
            _1170 = _1168 * _636;
            _1171 = _1168 * _637;
            _1181 = (_353 * 0.18000000715255737f) * exp2(log2((pow(_1166, g_vTonemapGTParams.x)) * 5.55555534362793f) * (1.0f / g_vTonemapGTParams.x));
            _1185 = dot(float3((_1181 * _1169), (_1181 * _1170), (_1181 * _1171)), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            _1234 = exp2(log2(abs(_1169)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x)) * float((int)(((int)(uint)((int)(_1169 > 0.0f))) - ((int)(uint)((int)(_1169 < 0.0f)))));
            _1235 = exp2(log2(abs(_1170)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y)) * float((int)(((int)(uint)((int)(_1170 > 0.0f))) - ((int)(uint)((int)(_1170 < 0.0f)))));
            _1236 = exp2(log2(abs(_1171)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z)) * float((int)(((int)(uint)((int)(_1171 > 0.0f))) - ((int)(uint)((int)(_1171 < 0.0f)))));
            _1241 = log2(saturate(select((_1185 <= 0.0f), _1185, ((1.0f - exp2(log2(exp2((_1185 / _1161) * -1.4426950216293335f)))) * _1161)) / _1161));
            _1254 = (exp2(_1241 * g_vTonemapCrosstalk.x) * (1.0f - _1234)) + _1234;
            _1255 = (exp2(_1241 * g_vTonemapCrosstalk.y) * (1.0f - _1235)) + _1235;
            _1256 = (exp2(_1241 * g_vTonemapCrosstalk.z) * (1.0f - _1236)) + _1236;
            _1288 = (float((int)(((int)(uint)((int)(_1254 > 0.0f))) - ((int)(uint)((int)(_1254 < 0.0f))))) * _1181) * exp2(log2(abs(_1254)) * g_vTonemapCrosstalkSaturation.x);
            _1290 = (float((int)(((int)(uint)((int)(_1255 > 0.0f))) - ((int)(uint)((int)(_1255 < 0.0f))))) * _1181) * exp2(log2(abs(_1255)) * g_vTonemapCrosstalkSaturation.y);
            _1292 = (float((int)(((int)(uint)((int)(_1256 > 0.0f))) - ((int)(uint)((int)(_1256 < 0.0f))))) * _1181) * exp2(log2(abs(_1256)) * g_vTonemapCrosstalkSaturation.z);
            _1293 = dot(float3(_1288, _1290, _1292), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            _1306 = select((_1293 <= 0.0f), _1293, ((1.0f - exp2(log2(exp2((_1293 / _1161) * -1.4426950216293335f)))) * _1161)) * select((!(_1293 == 0.0f)), (1.0f / _1293), 0.0f);
            _1311 = (_1306 * _1288);
            _1312 = (_1306 * _1290);
            _1313 = (_1306 * _1292);
          }
        }
      }
      _1322 = (_1311 * g_fTonemapBrightness);
      _1323 = (_1312 * g_fTonemapBrightness);
      _1324 = (_1313 * g_fTonemapBrightness);
    } while (false);
  } else {
    _1322 = (_635 * _353);
    _1323 = (_636 * _353);
    _1324 = (_637 * _353);
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color = ApplyFilmGrainDirect(float3(_1322, _1323, _1324), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _353, g_vInvOutputRes);
    _1372 = grain_color.x;
    _1373 = grain_color.y;
    _1374 = grain_color.z;
#else
    _1336 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
    _1346 = _1322 / _353;
    _1347 = _1323 / _353;
    _1348 = _1324 / _353;
    _1352 = 1.0f - sqrt(max(dot(float3(_1346, _1347, _1348), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
    _1358 = g_fFilmGrainIntensity * (_353 * 5.0f);
    _1372 = ((((_1358 * ((_1336.x * 2.0f) + -1.0f)) * saturate(_1346)) * _1352) + _1322);
    _1373 = ((((_1358 * ((_1336.y * 2.0f) + -1.0f)) * _1352) * saturate(_1347)) + _1323);
    _1374 = ((((_1358 * ((_1336.z * 2.0f) + -1.0f)) * _1352) * saturate(_1348)) + _1324);
#endif
  } else {
    _1372 = _1322;
    _1373 = _1323;
    _1374 = _1324;
  }
  if (!(_280)) {
    _1378 = (uint)(int(SV_Position.x)) + (uint)(-96);
    _1379 = (uint)(int(SV_Position.y)) + (uint)(-48);
    uint2 _1380;
    g_tBaseColorCorrectionMap.GetDimensions(_1380.x, _1380.y);
    if (((int)_1379 < (int)int(float((int)((int)(_1380.y))))) && (((int)(_1379 | _1378) > (int)-1) && ((int)_1378 < (int)int(float((int)((int)(_1380.x))))))) {
      _1394 = g_tBaseColorCorrectionMap.Load(int3(_1378, _1379, 0));
      if (!(_418)) {
        _1400 = mad(0.21580375730991364f, _1394.z, mad(0.3963377773761749f, _1394.y, _1394.x));
        _1402 = mad(-0.0638541728258133f, _1394.z, mad(-0.10556134581565857f, _1394.y, _1394.x));
        _1404 = mad(-1.2914855480194092f, _1394.z, mad(-0.08948417752981186f, _1394.y, _1394.x));
        _1408 = (_1400 * _1400) * _1400;
        _1409 = (_1402 * _1402) * _1402;
        _1410 = (_1404 * _1404) * _1404;
        _1453 = mad(0.23096993565559387f, _1410, mad(-3.307711601257324f, _1409, (_1408 * 4.076741695404053f)));
        _1454 = mad(-0.34131938219070435f, _1410, mad(2.609757423400879f, _1409, (_1408 * -1.2684379816055298f)));
        _1455 = mad(1.7076146602630615f, _1410, mad(-0.7034186124801636f, _1409, (_1408 * -0.004196086432784796f)));
      } else {
        do {
          [branch] if (!(_1394.x <= 0.040449999272823334f)) {
            _1431 = exp2(log2((_1394.x + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
          }
          else {
            _1431 = (_1394.x * 0.07739938050508499f);
          }
          do {
            [branch] if (!(_1394.y <= 0.040449999272823334f)) {
              _1442 = exp2(log2((_1394.y + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
            }
            else {
              _1442 = (_1394.y * 0.07739938050508499f);
            }
            [branch] if (!(_1394.z <= 0.040449999272823334f)) {
              _1453 = _1431;
              _1454 = _1442;
              _1455 = exp2(log2((_1394.z + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
            }
            else {
              _1453 = _1431;
              _1454 = _1442;
              _1455 = (_1394.z * 0.07739938050508499f);
            }
          } while (false);
        } while (false);
      }
    } else {
      _1453 = _1372;
      _1454 = _1373;
      _1455 = _1374;
    }
  } else {
    _1453 = _1372;
    _1454 = _1373;
    _1455 = _1374;
  }
  if (!(g_bDebugValidateOutputRange == 0)) {
    _1461 = mad(0.043306104838848114f, _1455, mad(0.329291969537735f, _1454, (_1453 * 0.6274019479751587f)));
    _1464 = mad(0.0113602289929986f, _1455, mad(0.9195442795753479f, _1454, (_1453 * 0.06909549236297607f)));
    _1467 = mad(0.895578145980835f, _1455, mad(0.08802816271781921f, _1454, (_1453 * 0.016393709927797318f)));
    _1471 = max(1.0f, (g_fMaxOutputNits * 0.012500000186264515f));
    do {
      _1484 = true;
      if (!(((_1461 < 0.0f) || (_1464 < 0.0f)) || (_1467 < 0.0f))) {
        _1484 = ((_1467 > _1471) || ((_1461 > _1471) || (_1464 > _1471)));
      }
      if (_1484) {
        _1490 = float((int)(int(g_fRealTime * 15.0f)));
        _1500 = select((((((int)((uint)(int(SV_Position.y - _1490)) / 5u)) ^ ((int)((uint)(int(SV_Position.x - _1490)) / 5u))) & 1) == 0), 1.0f, 0.0f);
        _1505 = (_1500 * _1453);
        _1506 = (_1500 * _1454);
        _1507 = (_1500 * _1455);
      } else {
        _1505 = _1453;
        _1506 = _1454;
        _1507 = _1455;
      }
    } while (false);
  } else {
    _1505 = _1453;
    _1506 = _1454;
    _1507 = _1455;
  }
  if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
    _1513 = (g_bHDR == 0);
    do {
      _1540 = _1505;
      _1541 = _1506;
      _1542 = _1507;
      if (!(_1513 || (g_bHDR_scRGB == 0))) {
        _1527 = max(mad(0.043306104838848114f, _1507, mad(0.329291969537735f, _1506, (_1505 * 0.6274019479751587f))), 0.0f);
        _1528 = max(mad(0.0113602289929986f, _1507, mad(0.9195442795753479f, _1506, (_1505 * 0.06909549236297607f))), 0.0f);
        _1529 = max(mad(0.895578145980835f, _1507, mad(0.08802816271781921f, _1506, (_1505 * 0.016393709927797318f))), 0.0f);
        _1540 = mad(-0.07283977419137955f, _1529, mad(-0.5876564383506775f, _1528, (_1527 * 1.6604962348937988f)));
        _1541 = mad(-0.008348013274371624f, _1529, mad(1.1328951120376587f, _1528, (_1527 * -0.1245470941066742f)));
        _1542 = mad(1.118751049041748f, _1529, mad(-0.10059737414121628f, _1528, (_1527 * -0.018153680488467216f)));
      }
      if ((g_bHDR_scRGB == 0) && (!_1513)) {
        _1558 = mad(0.043306104838848114f, _1542, mad(0.329291969537735f, _1541, (_1540 * 0.6274019479751587f)));
        _1559 = mad(0.0113602289929986f, _1542, mad(0.9195442795753479f, _1541, (_1540 * 0.06909549236297607f)));
        _1560 = mad(0.895578145980835f, _1542, mad(0.08802816271781921f, _1541, (_1540 * 0.016393709927797318f)));
      } else {
        _1558 = _1540;
        _1559 = _1541;
        _1560 = _1542;
      }
    } while (false);
  } else {
    _1558 = _1505;
    _1559 = _1506;
    _1560 = _1507;
  }
  SV_Target.x = _1558;
  SV_Target.y = _1559;
  SV_Target.z = _1560;
  SV_Target.w = 1.0f;
  return SV_Target;
}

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
  float _354;
  float _374;
  float _375;
  float _376;
  float _414;
  float _415;
  float _416;
  float _636;
  float _637;
  float _638;
  float _735;
  float _756;
  float _780;
  float _801;
  float _825;
  float _914;
  float _915;
  float _916;
  float _961;
  float _962;
  float _963;
  float _1049;
  float _1060;
  float _1071;
  float _1113;
  float _1124;
  float _1135;
  float _1148;
  float _1149;
  float _1150;
  float _1155;
  float _1156;
  float _1157;
  float _1166;
  float _1167;
  float _1168;
  float _1266;
  float _1267;
  float _1268;
  float _1325;
  float _1336;
  float _1347;
  float _1348;
  float _1349;
  bool _1369;
  float _1390;
  float _1391;
  float _1392;
  float _1425;
  float _1426;
  float _1427;
  float _1443;
  float _1444;
  float _1445;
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
  float _378;
  float _382;
  float _383;
  float _384;
  float _385;
  float _394;
  float _395;
  float _409;
  bool _419;
  float _435;
  float _436;
  float _437;
  float _465;
  float _466;
  float _467;
  int _471;
  int _472;
  int _473;
  float _477;
  float _478;
  float _479;
  int _484;
  int _489;
  int _494;
  bool _495;
  bool _496;
  bool _497;
  float4 _515;
  float4 _530;
  float4 _545;
  float4 _560;
  float _567;
  float _574;
  float _578;
  float _579;
  float _583;
  float _587;
  float _596;
  float _599;
  float _602;
  float _604;
  float _606;
  float _608;
  float _612;
  float _613;
  float _614;
  float _617;
  float _620;
  float _623;
  float _625;
  float _644;
  float _645;
  float _646;
  float _693;
  float _694;
  float _695;
  float _705;
  float _706;
  float _707;
  bool _708;
  float _711;
  float _743;
  bool _757;
  float _759;
  float _788;
  bool _802;
  float _804;
  float _833;
  float _850;
  float _851;
  float _852;
  bool _853;
  float _860;
  bool _873;
  float _880;
  bool _893;
  float _900;
  float _935;
  float _936;
  float _937;
  float _951;
  float _956;
  float _969;
  float _971;
  float _977;
  float _985;
  float _999;
  float _1000;
  float _1001;
  float _1006;
  float _1034;
  float _1035;
  float _1036;
  float _1078;
  float _1080;
  float _1081;
  float _1082;
  float _1084;
  float4 _1086;
  float4 _1090;
  float _1100;
  float _1101;
  float _1102;
  float _1137;
  float4 _1180;
  float _1187;
  float _1188;
  float _1189;
  float _1192;
  float _1193;
  float _1194;
  float _1198;
  float _1203;
  float _1217;
  float _1218;
  float _1219;
  float _1224;
  float _1225;
  float _1226;
  float _1227;
  float _1235;
  float _1242;
  float _1243;
  float _1244;
  float _1248;
  float _1255;
  uint _1272;
  uint _1273;
  uint2 _1274;
  float4 _1288;
  float _1294;
  float _1296;
  float _1298;
  float _1302;
  float _1303;
  float _1304;
  float _1356;
  float _1375;
  float _1385;
  bool _1398;
  float _1412;
  float _1413;
  float _1414;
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
  _343 = (g_bPostProcessApplyTonemap != 0);
  _345 = (g_bPostProcessApplyColorGrade != 0);
  if (!(g_bPostProcessApplyTonemap == 0)) {
    _354 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
  } else {
    _354 = 1.0f;
  }
  if (_345) {
    _374 = max(_338, 0.0f);
    _375 = max(_339, 0.0f);
    _376 = max(_340, 0.0f);
  } else {
    _374 = _338;
    _375 = _339;
    _376 = _340;
  }
  _378 = g_bBrightness[1];
  _382 = exp2(g_fExposureCompensationInEV100) * _378;
  _383 = _382 * _374;
  _384 = _382 * _375;
  _385 = _382 * _376;
  if (!(g_bApplyVignette == 0)) {
    _394 = ((((g_vOverriddenAspectRatioUVScale.x * _21) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
    _395 = (((g_vOverriddenAspectRatioUVScale.y * _22) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
    _409 = saturate(exp2(log2(saturate(1.0f - sqrt((_394 * _394) + (_395 * _395))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _414 = (_409 * _383);
    _415 = (_409 * _384);
    _416 = (_409 * _385);
  } else {
    _414 = _383;
    _415 = _384;
    _416 = _385;
  }
  _419 = (g_bEnableHDRLUT == 0);
  if (!(_419 || (!_345))) {
    _435 = exp2(log2(saturate(_414 * 0.00800000037997961f)) * 0.1593017578125f);
    _436 = exp2(log2(saturate(_415 * 0.00800000037997961f)) * 0.1593017578125f);
    _437 = exp2(log2(saturate(_416 * 0.00800000037997961f)) * 0.1593017578125f);
    _465 = saturate(exp2(log2(((_435 * 18.8515625f) + 0.8359375f) / ((_435 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _466 = saturate(exp2(log2(((_436 * 18.8515625f) + 0.8359375f) / ((_436 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _467 = saturate(exp2(log2(((_437 * 18.8515625f) + 0.8359375f) / ((_437 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _471 = int(floor(_465));
    _472 = int(floor(_466));
    _473 = int(floor(_467));
    _477 = _465 - float((int)(_471));
    _478 = _466 - float((int)(_472));
    _479 = _467 - float((int)(_473));
    _484 = ((int)(uint)((int)(_479 > _477))) + ((int)(uint)((int)(_478 > _477)));
    _489 = ((int)(uint)((int)(_479 > _478))) + ((int)(uint)((int)(_477 >= _478)));
    _494 = ((int)(uint)((int)(_477 >= _479))) + ((int)(uint)((int)(_478 >= _479)));
    _495 = (_484 == 0);
    _496 = (_489 == 0);
    _497 = (_494 == 0);
    _515 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_473), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_471), (int)(0))), (int)(47))), min((int)(max((int)(_472), (int)(0))), (int)(47)), 0));
    _530 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_497))) + _473))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_495))) + _471))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_496))) + _472))), (int)(0))), (int)(47)), 0));
    _545 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_494 < (uint)2)))) + _473))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_484 < (uint)2)))) + _471))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_489 < (uint)2)))) + _472))), (int)(0))), (int)(47)), 0));
    _560 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_473 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_471 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_472 + 1u))), (int)(0))), (int)(47)), 0));
    _567 = dot(float3(_477, _478, _479), float3(((float)((bool)_495)), ((float)((bool)_496)), ((float)((bool)_497))));
    _574 = dot(float3(_477, _478, _479), float3(((float)((bool)(uint)(_484 == 2))), ((float)((bool)(uint)(_489 == 2))), ((float)((bool)(uint)(_494 == 2)))));
    _578 = (((_478 + _477) + _479) - _567) - _574;
    _579 = 1.0f - _567;
    _583 = _567 - _578;
    _587 = _578 - _574;
    _596 = (((_574 * _560.x) + (_579 * _515.x)) + (_583 * _530.x)) + (_587 * _545.x);
    _599 = (((_574 * _560.y) + (_579 * _515.y)) + (_583 * _530.y)) + (_587 * _545.y);
    _602 = (((_574 * _560.z) + (_579 * _515.z)) + (_583 * _530.z)) + (_587 * _545.z);
    _604 = mad(0.21580375730991364f, _602, mad(0.3963377773761749f, _599, _596));
    _606 = mad(-0.0638541728258133f, _602, mad(-0.10556134581565857f, _599, _596));
    _608 = mad(-1.2914855480194092f, _602, mad(-0.08948417752981186f, _599, _596));
    _612 = (_604 * _604) * _604;
    _613 = (_606 * _606) * _606;
    _614 = (_608 * _608) * _608;
    _617 = mad(0.23096993565559387f, _614, mad(-3.307711601257324f, _613, (_612 * 4.076741695404053f)));
    _620 = mad(-0.34131938219070435f, _614, mad(2.609757423400879f, _613, (_612 * -1.2684379816055298f)));
    _623 = mad(1.7076146602630615f, _614, mad(-0.7034186124801636f, _613, (_612 * -0.004196086432784796f)));
    _625 = dot(float3(_617, _620, _623), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _636 = (lerp(_625, _617, g_fTonemapSaturation));
    _637 = (lerp(_625, _620, g_fTonemapSaturation));
    _638 = (lerp(_625, _623, g_fTonemapSaturation));
  } else {
    _636 = _414;
    _637 = _415;
    _638 = _416;
  }
  if (_343) {
    do {
      _1155 = _636;
      _1156 = _637;
      _1157 = _638;
      if (!(g_iTonemapper == 0)) {
        if (g_iTonemapper == 2) {
#if 1
          float3 agx_color = ApplyRemedyAgX(
              _636, _637, _638, _354,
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
          _1155 = agx_color.x;
          _1156 = agx_color.y;
          _1157 = agx_color.z;
#else
          _644 = max(_636, 0.0f);
          _645 = max(_637, 0.0f);
          _646 = max(_638, 0.0f);
          _693 = (log2(max(mad(g_vAgxInsetRow0.z, _646, mad(g_vAgxInsetRow0.y, _645, (g_vAgxInsetRow0.x * _644))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _694 = (log2(max(mad(g_vAgxInsetRow1.z, _646, mad(g_vAgxInsetRow1.y, _645, (g_vAgxInsetRow1.x * _644))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _695 = (log2(max(mad(g_vAgxInsetRow2.z, _646, mad(g_vAgxInsetRow2.y, _645, (g_vAgxInsetRow2.x * _644))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          do {
            if (g_fAgxHDRRatio > 1.0f) {
              _705 = max(_693, 0.0f);
              _706 = max(_694, 0.0f);
              _707 = max(_695, 0.0f);
              _708 = (_705 >= 0.6060606241226196f);
              _711 = (_705 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_708) {
                  _735 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _711)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _711)) + -1.0f));
                } else {
                  _735 = ((0.6060606241226196f - _705) * g_fAgxSlopeOverToeScale);
                }
                _743 = _735 / exp2(log2(exp2(log2(_735) * select(_708, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_708, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_708) {
                    _756 = exp2(log2((g_fAgxHDRShoulderRange * _743) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _756 = (0.4894371032714844f - (_743 * g_fAgxToeScale));
                  }
                  _757 = (_706 >= 0.6060606241226196f);
                  _759 = (_706 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_757) {
                      _780 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _759)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _759)) + -1.0f));
                    } else {
                      _780 = ((0.6060606241226196f - _706) * g_fAgxSlopeOverToeScale);
                    }
                    _788 = _780 / exp2(log2(exp2(log2(_780) * select(_757, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_757, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_757) {
                        _801 = exp2(log2((g_fAgxHDRShoulderRange * _788) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _801 = (0.4894371032714844f - (_788 * g_fAgxToeScale));
                      }
                      _802 = (_707 >= 0.6060606241226196f);
                      _804 = (_707 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_802) {
                          _825 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _804)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _804)) + -1.0f));
                        } else {
                          _825 = ((0.6060606241226196f - _707) * g_fAgxSlopeOverToeScale);
                        }
                        _833 = _825 / exp2(log2(exp2(log2(_825) * select(_802, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_802, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        if (_802) {
                          _914 = _756;
                          _915 = _801;
                          _916 = exp2(log2((g_fAgxHDRShoulderRange * _833) + 0.18000000715255737f) * 0.4166666567325592f);
                        } else {
                          _914 = _756;
                          _915 = _801;
                          _916 = (0.4894371032714844f - (_833 * g_fAgxToeScale));
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _850 = saturate(_693);
              _851 = saturate(_694);
              _852 = saturate(_695);
              _853 = (_850 >= 0.6060606241226196f);
              _860 = abs(_850 + -0.6060606241226196f) * select(_853, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _873 = (_851 >= 0.6060606241226196f);
              _880 = abs(_851 + -0.6060606241226196f) * select(_873, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _893 = (_852 >= 0.6060606241226196f);
              _900 = abs(_852 + -0.6060606241226196f) * select(_893, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _914 = (((_860 / exp2(log2(exp2(log2(_860) * select(_853, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_853, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_853, g_fAgxShoulderScale, (-0.0f - select(_853, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _915 = (((_880 / exp2(log2(exp2(log2(_880) * select(_873, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_873, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_873, g_fAgxShoulderScale, (-0.0f - select(_873, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _916 = (((_900 / exp2(log2(exp2(log2(_900) * select(_893, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_893, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_893, g_fAgxShoulderScale, (-0.0f - select(_893, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
            }
            _935 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _916, mad(g_vAgxOutsetRow0.y, _915, (_914 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
            _936 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _916, mad(g_vAgxOutsetRow1.y, _915, (_914 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
            _937 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _916, mad(g_vAgxOutsetRow2.y, _915, (_914 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
            _1155 = (mad(-0.07283977419137955f, _937, mad(-0.5876564383506775f, _936, (_935 * 1.6604962348937988f))) * _354);
            _1156 = (mad(-0.008348013274371624f, _937, mad(1.1328951120376587f, _936, (_935 * -0.1245470941066742f))) * _354);
            _1157 = (mad(1.118751049041748f, _937, mad(-0.10059737414121628f, _936, (_935 * -0.018153680488467216f))) * _354);
          } while (false);
#endif
        } else {
          _644 = max(_636, 0.0f);
          _645 = max(_637, 0.0f);
          _646 = max(_638, 0.0f);
          _951 = dot(float3(_644, _645, _646), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
          do {
            _961 = _644;
            _962 = _645;
            _963 = _646;
            if (!(_951 == 0.0f)) {
              _956 = max(dot(float3(_636, _637, _638), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _951;
              _961 = (_956 * _644);
              _962 = (_956 * _645);
              _963 = (_956 * _646);
            }
            _969 = max(max(_961, max(_962, _963)), 0.0f);
            _971 = 1.0f / max(_969, 1.1754943508222875e-38f);
            _977 = (pow(_969, g_vTonemapGTParams.x));
            _985 = _977 / (((pow(_977, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
            _999 = exp2(log2(_971 * _961) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
            _1000 = exp2(log2(_971 * _962) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
            _1001 = exp2(log2(_971 * _963) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
            _1006 = log2(_985);
            _1034 = saturate(exp2(log2((exp2(_1006 * g_vTonemapCrosstalk.x) * (1.0f - _999)) + _999) * g_vTonemapCrosstalkSaturation.x) * _985);
            _1035 = saturate(exp2(log2((exp2(_1006 * g_vTonemapCrosstalk.y) * (1.0f - _1000)) + _1000) * g_vTonemapCrosstalkSaturation.y) * _985);
            _1036 = saturate(exp2(log2((exp2(_1006 * g_vTonemapCrosstalk.z) * (1.0f - _1001)) + _1001) * g_vTonemapCrosstalkSaturation.z) * _985);
            if (_419) {
              do {
                _1148 = _1034;
                _1149 = _1035;
                _1150 = _1036;
                if (_345) {
                  do {
                    [branch] if (!(_1034 <= 0.0031308000907301903f)) {
                      _1049 = (((pow(_1034, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    }
                    else {
                      _1049 = (_1034 * 12.920000076293945f);
                    }
                    do {
                      [branch] if (!(_1035 <= 0.0031308000907301903f)) {
                        _1060 = (((pow(_1035, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      }
                      else {
                        _1060 = (_1035 * 12.920000076293945f);
                      }
                      do {
                        [branch] if (!(_1036 <= 0.0031308000907301903f)) {
                          _1071 = (((pow(_1036, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _1071 = (_1036 * 12.920000076293945f);
                        }
                        _1078 = (saturate(_1060) * 0.96875f) + 0.015625f;
                        _1080 = max((saturate(_1071) * 31.0f), 0.0f);
                        _1081 = floor(_1080);
                        _1082 = _1080 - _1081;
                        _1084 = (((saturate(_1049) * 0.96875f) + 0.015625f) + _1081) * 0.03125f;
                        _1086 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_1084, _1078), 0.0f);
                        _1090 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_1084 + 0.03125f), _1078), 0.0f);
                        _1100 = ((_1090.x - _1086.x) * _1082) + _1086.x;
                        _1101 = ((_1090.y - _1086.y) * _1082) + _1086.y;
                        _1102 = ((_1090.z - _1086.z) * _1082) + _1086.z;
                        do {
                          [branch] if (!(_1100 <= 0.040449999272823334f)) {
                            _1113 = exp2(log2((_1100 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                          }
                          else {
                            _1113 = (_1100 * 0.07739938050508499f);
                          }
                          do {
                            [branch] if (!(_1101 <= 0.040449999272823334f)) {
                              _1124 = exp2(log2((_1101 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            else {
                              _1124 = (_1101 * 0.07739938050508499f);
                            }
                            do {
                              [branch] if (!(_1102 <= 0.040449999272823334f)) {
                                _1135 = exp2(log2((_1102 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _1135 = (_1102 * 0.07739938050508499f);
                              }
                              _1137 = dot(float3(_1113, _1124, _1135), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                              _1148 = (lerp(_1137, _1113, g_fTonemapSaturation));
                              _1149 = (lerp(_1137, _1124, g_fTonemapSaturation));
                              _1150 = (lerp(_1137, _1135, g_fTonemapSaturation));
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                }
                _1155 = (_1148 * _354);
                _1156 = (_1149 * _354);
                _1157 = (_1150 * _354);
              } while (false);
            } else {
              _1155 = _1034;
              _1156 = _1035;
              _1157 = _1036;
            }
          } while (false);
        }
      }
      _1166 = (_1155 * g_fTonemapBrightness);
      _1167 = (_1156 * g_fTonemapBrightness);
      _1168 = (_1157 * g_fTonemapBrightness);
    } while (false);
  } else {
    _1166 = (_636 * _354);
    _1167 = (_637 * _354);
    _1168 = (_638 * _354);
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color;
    if (!(_343)) {
      grain_color = ApplyFilmGrainDirect(float3(_1166, _1167, _1168), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _354, g_vInvOutputRes);
    } else {
      grain_color = ApplyFilmGrainReinhardDelta(float3(_1166, _1167, _1168), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _354, g_vInvOutputRes);
    }
    _1266 = grain_color.x;
    _1267 = grain_color.y;
    _1268 = grain_color.z;
#else
    _1180 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
    _1187 = (_1180.x * 2.0f) + -1.0f;
    _1188 = (_1180.y * 2.0f) + -1.0f;
    _1189 = (_1180.z * 2.0f) + -1.0f;
    if (!(_343)) {
      _1192 = _1166 / _354;
      _1193 = _1167 / _354;
      _1194 = _1168 / _354;
      _1198 = 1.0f - sqrt(max(dot(float3(_1192, _1193, _1194), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
      _1203 = g_fFilmGrainIntensity * (_354 * 5.0f);
      _1266 = ((((_1203 * _1187) * saturate(_1192)) * _1198) + _1166);
      _1267 = ((((_1203 * _1188) * _1198) * saturate(_1193)) + _1167);
      _1268 = ((((_1203 * _1189) * _1198) * saturate(_1194)) + _1168);
    } else {
      _1217 = saturate(_1166);
      _1218 = saturate(_1167);
      _1219 = saturate(_1168);
      _1224 = 1.0f / max(1.1754943508222875e-38f, (1.0f - max(_1217, max(_1218, _1219))));
      _1225 = _1224 * _1217;
      _1226 = _1224 * _1218;
      _1227 = _1224 * _1219;
      _1235 = ((1.0f - sqrt(dot(float3(_1225, _1226, _1227), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)))) * 5.0f) * g_fFilmGrainIntensity;
      _1242 = ((_1235 * _1187) * min(1.0f, _1225)) + _1225;
      _1243 = ((_1235 * _1188) * min(1.0f, _1226)) + _1226;
      _1244 = ((_1235 * _1189) * min(1.0f, _1227)) + _1227;
      _1248 = 1.0f / (max(_1242, max(_1243, _1244)) + 1.0f);
      _1255 = 1.0f / (max(_1225, max(_1226, _1227)) + 1.0f);
      _1266 = (((_1242 * _1248) + _1166) - (_1255 * _1225));
      _1267 = (((_1243 * _1248) + _1167) - (_1255 * _1226));
      _1268 = (((_1244 * _1248) + _1168) - (_1255 * _1227));
    }
#endif
  } else {
    _1266 = _1166;
    _1267 = _1167;
    _1268 = _1168;
  }
  if (!(_280)) {
    _1272 = (uint)(int(SV_Position.x)) + (uint)(-96);
    _1273 = (uint)(int(SV_Position.y)) + (uint)(-48);
    uint2 _1274;
    g_tBaseColorCorrectionMap.GetDimensions(_1274.x, _1274.y);
    if (((int)_1273 < (int)int(float((int)((int)(_1274.y))))) && (((int)(_1273 | _1272) > (int)-1) && ((int)_1272 < (int)int(float((int)((int)(_1274.x))))))) {
      _1288 = g_tBaseColorCorrectionMap.Load(int3(_1272, _1273, 0));
      if (!(_419)) {
        _1294 = mad(0.21580375730991364f, _1288.z, mad(0.3963377773761749f, _1288.y, _1288.x));
        _1296 = mad(-0.0638541728258133f, _1288.z, mad(-0.10556134581565857f, _1288.y, _1288.x));
        _1298 = mad(-1.2914855480194092f, _1288.z, mad(-0.08948417752981186f, _1288.y, _1288.x));
        _1302 = (_1294 * _1294) * _1294;
        _1303 = (_1296 * _1296) * _1296;
        _1304 = (_1298 * _1298) * _1298;
        _1347 = mad(0.23096993565559387f, _1304, mad(-3.307711601257324f, _1303, (_1302 * 4.076741695404053f)));
        _1348 = mad(-0.34131938219070435f, _1304, mad(2.609757423400879f, _1303, (_1302 * -1.2684379816055298f)));
        _1349 = mad(1.7076146602630615f, _1304, mad(-0.7034186124801636f, _1303, (_1302 * -0.004196086432784796f)));
      } else {
        do {
          [branch] if (!(_1288.x <= 0.040449999272823334f)) {
            _1325 = exp2(log2((_1288.x + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
          }
          else {
            _1325 = (_1288.x * 0.07739938050508499f);
          }
          do {
            [branch] if (!(_1288.y <= 0.040449999272823334f)) {
              _1336 = exp2(log2((_1288.y + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
            }
            else {
              _1336 = (_1288.y * 0.07739938050508499f);
            }
            [branch] if (!(_1288.z <= 0.040449999272823334f)) {
              _1347 = _1325;
              _1348 = _1336;
              _1349 = exp2(log2((_1288.z + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
            }
            else {
              _1347 = _1325;
              _1348 = _1336;
              _1349 = (_1288.z * 0.07739938050508499f);
            }
          } while (false);
        } while (false);
      }
    } else {
      _1347 = _1266;
      _1348 = _1267;
      _1349 = _1268;
    }
  } else {
    _1347 = _1266;
    _1348 = _1267;
    _1349 = _1268;
  }
  if (!(g_bDebugValidateOutputRange == 0)) {
    _1356 = max(1.0f, (g_fMaxOutputNits * 0.012500000186264515f));
    do {
      _1369 = true;
      if (!(((_1347 < 0.0f) || (_1348 < 0.0f)) || (_1349 < 0.0f))) {
        _1369 = ((_1349 > _1356) || ((_1347 > _1356) || (_1348 > _1356)));
      }
      if (_1369) {
        _1375 = float((int)(int(g_fRealTime * 15.0f)));
        _1385 = select((((((int)((uint)(int(SV_Position.y - _1375)) / 5u)) ^ ((int)((uint)(int(SV_Position.x - _1375)) / 5u))) & 1) == 0), 1.0f, 0.0f);
        _1390 = (_1385 * _1347);
        _1391 = (_1385 * _1348);
        _1392 = (_1385 * _1349);
      } else {
        _1390 = _1347;
        _1391 = _1348;
        _1392 = _1349;
      }
    } while (false);
  } else {
    _1390 = _1347;
    _1391 = _1348;
    _1392 = _1349;
  }
  if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
    _1398 = (g_bHDR == 0);
    do {
      _1425 = _1390;
      _1426 = _1391;
      _1427 = _1392;
      if (!(_1398 || (g_bHDR_scRGB == 0))) {
        _1412 = max(mad(0.043306104838848114f, _1392, mad(0.329291969537735f, _1391, (_1390 * 0.6274019479751587f))), 0.0f);
        _1413 = max(mad(0.0113602289929986f, _1392, mad(0.9195442795753479f, _1391, (_1390 * 0.06909549236297607f))), 0.0f);
        _1414 = max(mad(0.895578145980835f, _1392, mad(0.08802816271781921f, _1391, (_1390 * 0.016393709927797318f))), 0.0f);
        _1425 = mad(-0.07283977419137955f, _1414, mad(-0.5876564383506775f, _1413, (_1412 * 1.6604962348937988f)));
        _1426 = mad(-0.008348013274371624f, _1414, mad(1.1328951120376587f, _1413, (_1412 * -0.1245470941066742f)));
        _1427 = mad(1.118751049041748f, _1414, mad(-0.10059737414121628f, _1413, (_1412 * -0.018153680488467216f)));
      }
      if ((g_bHDR_scRGB == 0) && (!_1398)) {
        _1443 = mad(0.043306104838848114f, _1427, mad(0.329291969537735f, _1426, (_1425 * 0.6274019479751587f)));
        _1444 = mad(0.0113602289929986f, _1427, mad(0.9195442795753479f, _1426, (_1425 * 0.06909549236297607f)));
        _1445 = mad(0.895578145980835f, _1427, mad(0.08802816271781921f, _1426, (_1425 * 0.016393709927797318f)));
      } else {
        _1443 = _1425;
        _1444 = _1426;
        _1445 = _1427;
      }
    } while (false);
  } else {
    _1443 = _1390;
    _1444 = _1391;
    _1445 = _1392;
  }
  SV_Target.x = _1443;
  SV_Target.y = _1444;
  SV_Target.z = _1445;
  SV_Target.w = 1.0f;
  return SV_Target;
}

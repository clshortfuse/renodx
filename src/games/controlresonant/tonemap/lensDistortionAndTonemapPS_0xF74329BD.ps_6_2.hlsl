#include "./tonemap.hlsli"

StructuredBuffer<float> g_bBrightness : register(t0);

Texture2D<float4> g_tFilmGrain : register(t1);

Texture2D<float4> g_tBaseColorCorrectionMap : register(t2);

Texture2D<float4> g_tSource : register(t3);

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

cbuffer shared_hdr_global : register(b2) {
  int g_bHDR : packoffset(c000.x);
  int g_bHDR_scRGB : packoffset(c000.y);
  float g_fSDRBrightnessMultiplier : packoffset(c000.z);
  float g_fMaxOutputNits : packoffset(c000.w);
};

cbuffer shared_hdr : register(b3) {
  float g_fExposureCompensationInEV100 : packoffset(c000.x);
};

cbuffer shared_tonemap_general : register(b4) {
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

cbuffer shared_tonemap_post : register(b5) {
  float g_fPaperWhite : packoffset(c000.x);
  int g_bApplyVignette : packoffset(c000.y);
  int g_bApplyFilmGrain : packoffset(c000.z);
};

cbuffer sourceres : register(b6) {
  float2 g_vSourceRes : packoffset(c000.x);
};

cbuffer postprocess : register(b7) {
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
  float _19;
  float _20;
  float _30;
  float _31;
  float _61;
  float _62;
  float _278;
  float _298;
  float _299;
  float _300;
  float _338;
  float _339;
  float _340;
  float _560;
  float _561;
  float _562;
  float _659;
  float _680;
  float _704;
  float _725;
  float _749;
  float _838;
  float _839;
  float _840;
  float _885;
  float _886;
  float _887;
  float _973;
  float _984;
  float _995;
  float _1037;
  float _1048;
  float _1059;
  float _1072;
  float _1073;
  float _1074;
  float _1079;
  float _1080;
  float _1081;
  float _1090;
  float _1091;
  float _1092;
  float _1190;
  float _1191;
  float _1192;
  float _1226;
  float _1227;
  float _1228;
  float _1244;
  float _1245;
  float _1246;
  float _42;
  float _46;
  float _47;
  float _51;
  float _55;
  float _67;
  float _68;
  float _72;
  float _73;
  float _76;
  float _77;
  float _78;
  float _79;
  float _80;
  float _81;
  float _82;
  float _83;
  float _90;
  float _91;
  float _92;
  float _93;
  float _94;
  float _95;
  float _108;
  float _109;
  float _112;
  float _113;
  float _114;
  float _115;
  float _124;
  float _125;
  float _126;
  float _127;
  float _128;
  float _129;
  float4 _130;
  float4 _137;
  float4 _147;
  float4 _160;
  float4 _167;
  float4 _174;
  float4 _181;
  float4 _188;
  float4 _195;
  float4 _226;
  float4 _231;
  float4 _236;
  float _262;
  float _263;
  float _264;
  bool _267;
  bool _269;
  float _302;
  float _306;
  float _307;
  float _308;
  float _309;
  float _318;
  float _319;
  float _333;
  bool _343;
  float _359;
  float _360;
  float _361;
  float _389;
  float _390;
  float _391;
  int _395;
  int _396;
  int _397;
  float _401;
  float _402;
  float _403;
  int _408;
  int _413;
  int _418;
  bool _419;
  bool _420;
  bool _421;
  float4 _439;
  float4 _454;
  float4 _469;
  float4 _484;
  float _491;
  float _498;
  float _502;
  float _503;
  float _507;
  float _511;
  float _520;
  float _523;
  float _526;
  float _528;
  float _530;
  float _532;
  float _536;
  float _537;
  float _538;
  float _541;
  float _544;
  float _547;
  float _549;
  float _568;
  float _569;
  float _570;
  float _617;
  float _618;
  float _619;
  float _629;
  float _630;
  float _631;
  bool _632;
  float _635;
  float _667;
  bool _681;
  float _683;
  float _712;
  bool _726;
  float _728;
  float _757;
  float _774;
  float _775;
  float _776;
  bool _777;
  float _784;
  bool _797;
  float _804;
  bool _817;
  float _824;
  float _859;
  float _860;
  float _861;
  float _875;
  float _880;
  float _893;
  float _895;
  float _901;
  float _909;
  float _923;
  float _924;
  float _925;
  float _930;
  float _958;
  float _959;
  float _960;
  float _1002;
  float _1004;
  float _1005;
  float _1006;
  float _1008;
  float4 _1010;
  float4 _1014;
  float _1024;
  float _1025;
  float _1026;
  float _1061;
  float4 _1104;
  float _1111;
  float _1112;
  float _1113;
  float _1116;
  float _1117;
  float _1118;
  float _1122;
  float _1127;
  float _1141;
  float _1142;
  float _1143;
  float _1148;
  float _1149;
  float _1150;
  float _1151;
  float _1159;
  float _1166;
  float _1167;
  float _1168;
  float _1172;
  float _1179;
  bool _1199;
  float _1213;
  float _1214;
  float _1215;
  _19 = g_vInvOutputRes.x * SV_Position.x;
  _20 = g_vInvOutputRes.y * SV_Position.y;
  _30 = ((_19 * 2.0f) + -1.0f) / g_vLensDistortionUVScale.x;
  _31 = ((_20 * 2.0f) + -1.0f) / g_vLensDistortionUVScale.y;
  if (!(!(g_vLensDistortionParams.w >= 0.0f))) {
    _42 = (g_vLensDistortionParams.x - ((_30 * _30) * g_vLensDistortionParams.y)) - ((_31 * _31) * g_vLensDistortionParams.z);
    _61 = (_30 / _42);
    _62 = (_31 / _42);
  } else {
    _46 = _30 * 0.5f;
    _47 = _31 * 0.5f;
    _51 = sqrt((_47 * _47) + (_46 * _46));
    _55 = (((_51 * _51) * g_vLensDistortionParams.w) + 1.0f) * _51;
    _61 = (_55 * (_30 / _51));
    _62 = (_55 * (_31 / _51));
  }
  _67 = ((_61 * g_vLensDistortionUVScale.x) + 1.0f) * 0.5f;
  _68 = ((_62 * g_vLensDistortionUVScale.y) + 1.0f) * 0.5f;
  _72 = _67 * g_vSourceRes.x;
  _73 = _68 * g_vSourceRes.y;
  _76 = floor(_72 + -0.5f);
  _77 = floor(_73 + -0.5f);
  _78 = _76 + 0.5f;
  _79 = _77 + 0.5f;
  _80 = _72 - _78;
  _81 = _73 - _79;
  _82 = _80 * 0.5f;
  _83 = _81 * 0.5f;
  _90 = (((1.0f - _82) * _80) + -0.5f) * _80;
  _91 = (((1.0f - _83) * _81) + -0.5f) * _81;
  _92 = _80 * _80;
  _93 = _81 * _81;
  _94 = _80 * 1.5f;
  _95 = _81 * 1.5f;
  _108 = (((2.0f - _94) * _80) + 0.5f) * _80;
  _109 = (((2.0f - _95) * _81) + 0.5f) * _81;
  _112 = (_82 + -0.5f) * _92;
  _113 = (_83 + -0.5f) * _93;
  _114 = (((_94 + -2.5f) * _92) + 1.0f) + _108;
  _115 = (((_95 + -2.5f) * _93) + 1.0f) + _109;
  _124 = (_76 + -0.5f) / g_vSourceRes.x;
  _125 = (_77 + -0.5f) / g_vSourceRes.y;
  _126 = (_76 + 2.5f) / g_vSourceRes.x;
  _127 = (_77 + 2.5f) / g_vSourceRes.y;
  _128 = ((_108 / _114) + _78) / g_vSourceRes.x;
  _129 = ((_109 / _115) + _79) / g_vSourceRes.y;
  _130 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_124, _125), 0.0f);
  _137 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_128, _125), 0.0f);
  _147 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_126, _125), 0.0f);
  _160 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_124, _129), 0.0f);
  _167 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_128, _129), 0.0f);
  _174 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_126, _129), 0.0f);
  _181 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_124, _127), 0.0f);
  _188 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_128, _127), 0.0f);
  _195 = g_tSource.SampleLevel(g_sLinearClamp_internal, float2(_126, _127), 0.0f);
  _226 = g_tSource.GatherRed(g_sLinearClamp_internal, float2(_67, _68));
  _231 = g_tSource.GatherGreen(g_sLinearClamp_internal, float2(_67, _68));
  _236 = g_tSource.GatherBlue(g_sLinearClamp_internal, float2(_67, _68));
  _262 = min(max(((((((_167.x * _114) + (_160.x * _90)) + (_174.x * _112)) * _115) + ((((_137.x * _114) + (_130.x * _90)) + (_147.x * _112)) * _91)) + ((((_188.x * _114) + (_181.x * _90)) + (_195.x * _112)) * _113)), min(min(_226.x, _226.y), min(_226.z, _226.w))), max(max(_226.x, _226.y), max(_226.z, _226.w)));
  _263 = min(max(((((((_167.y * _114) + (_160.y * _90)) + (_174.y * _112)) * _115) + ((((_137.y * _114) + (_130.y * _90)) + (_147.y * _112)) * _91)) + ((((_188.y * _114) + (_181.y * _90)) + (_195.y * _112)) * _113)), min(min(_231.x, _231.y), min(_231.z, _231.w))), max(max(_231.x, _231.y), max(_231.z, _231.w)));
  _264 = min(max(((((((_167.z * _114) + (_160.z * _90)) + (_174.z * _112)) * _115) + ((((_137.z * _114) + (_130.z * _90)) + (_147.z * _112)) * _91)) + ((((_188.z * _114) + (_181.z * _90)) + (_195.z * _112)) * _113)), min(min(_236.x, _236.y), min(_236.z, _236.w))), max(max(_236.x, _236.y), max(_236.z, _236.w)));
  _267 = (g_bPostProcessApplyTonemap != 0);
  _269 = (g_bPostProcessApplyColorGrade != 0);
  if (!(g_bPostProcessApplyTonemap == 0)) {
    _278 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
  } else {
    _278 = 1.0f;
  }
  if (_269) {
    _298 = max(_262, 0.0f);
    _299 = max(_263, 0.0f);
    _300 = max(_264, 0.0f);
  } else {
    _298 = _262;
    _299 = _263;
    _300 = _264;
  }
  _302 = g_bBrightness[1];
  _306 = exp2(g_fExposureCompensationInEV100) * _302;
  _307 = _306 * _298;
  _308 = _306 * _299;
  _309 = _306 * _300;
  if (!(g_bApplyVignette == 0)) {
    _318 = ((((g_vOverriddenAspectRatioUVScale.x * _19) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
    _319 = (((g_vOverriddenAspectRatioUVScale.y * _20) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
    _333 = saturate(exp2(log2(saturate(1.0f - sqrt((_318 * _318) + (_319 * _319))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _338 = (_333 * _307);
    _339 = (_333 * _308);
    _340 = (_333 * _309);
  } else {
    _338 = _307;
    _339 = _308;
    _340 = _309;
  }
  _343 = (g_bEnableHDRLUT == 0);
  if (!(_343 || (!_269))) {
    _359 = exp2(log2(saturate(_338 * 0.00800000037997961f)) * 0.1593017578125f);
    _360 = exp2(log2(saturate(_339 * 0.00800000037997961f)) * 0.1593017578125f);
    _361 = exp2(log2(saturate(_340 * 0.00800000037997961f)) * 0.1593017578125f);
    _389 = saturate(exp2(log2(((_359 * 18.8515625f) + 0.8359375f) / ((_359 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _390 = saturate(exp2(log2(((_360 * 18.8515625f) + 0.8359375f) / ((_360 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _391 = saturate(exp2(log2(((_361 * 18.8515625f) + 0.8359375f) / ((_361 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _395 = int(floor(_389));
    _396 = int(floor(_390));
    _397 = int(floor(_391));
    _401 = _389 - float((int)(_395));
    _402 = _390 - float((int)(_396));
    _403 = _391 - float((int)(_397));
    _408 = ((int)(uint)((int)(_403 > _401))) + ((int)(uint)((int)(_402 > _401)));
    _413 = ((int)(uint)((int)(_403 > _402))) + ((int)(uint)((int)(_401 >= _402)));
    _418 = ((int)(uint)((int)(_401 >= _403))) + ((int)(uint)((int)(_402 >= _403)));
    _419 = (_408 == 0);
    _420 = (_413 == 0);
    _421 = (_418 == 0);
    _439 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_397), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_395), (int)(0))), (int)(47))), min((int)(max((int)(_396), (int)(0))), (int)(47)), 0));
    _454 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_421))) + _397))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_419))) + _395))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_420))) + _396))), (int)(0))), (int)(47)), 0));
    _469 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_418 < (uint)2)))) + _397))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_408 < (uint)2)))) + _395))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_413 < (uint)2)))) + _396))), (int)(0))), (int)(47)), 0));
    _484 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_397 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_395 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_396 + 1u))), (int)(0))), (int)(47)), 0));
    _491 = dot(float3(_401, _402, _403), float3(((float)((bool)_419)), ((float)((bool)_420)), ((float)((bool)_421))));
    _498 = dot(float3(_401, _402, _403), float3(((float)((bool)(uint)(_408 == 2))), ((float)((bool)(uint)(_413 == 2))), ((float)((bool)(uint)(_418 == 2)))));
    _502 = (((_402 + _401) + _403) - _491) - _498;
    _503 = 1.0f - _491;
    _507 = _491 - _502;
    _511 = _502 - _498;
    _520 = (((_498 * _484.x) + (_503 * _439.x)) + (_507 * _454.x)) + (_511 * _469.x);
    _523 = (((_498 * _484.y) + (_503 * _439.y)) + (_507 * _454.y)) + (_511 * _469.y);
    _526 = (((_498 * _484.z) + (_503 * _439.z)) + (_507 * _454.z)) + (_511 * _469.z);
    _528 = mad(0.21580375730991364f, _526, mad(0.3963377773761749f, _523, _520));
    _530 = mad(-0.0638541728258133f, _526, mad(-0.10556134581565857f, _523, _520));
    _532 = mad(-1.2914855480194092f, _526, mad(-0.08948417752981186f, _523, _520));
    _536 = (_528 * _528) * _528;
    _537 = (_530 * _530) * _530;
    _538 = (_532 * _532) * _532;
    _541 = mad(0.23096993565559387f, _538, mad(-3.307711601257324f, _537, (_536 * 4.076741695404053f)));
    _544 = mad(-0.34131938219070435f, _538, mad(2.609757423400879f, _537, (_536 * -1.2684379816055298f)));
    _547 = mad(1.7076146602630615f, _538, mad(-0.7034186124801636f, _537, (_536 * -0.004196086432784796f)));
    _549 = dot(float3(_541, _544, _547), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _560 = (lerp(_549, _541, g_fTonemapSaturation));
    _561 = (lerp(_549, _544, g_fTonemapSaturation));
    _562 = (lerp(_549, _547, g_fTonemapSaturation));
  } else {
    _560 = _338;
    _561 = _339;
    _562 = _340;
  }
  if (_267) {
    do {
      _1079 = _560;
      _1080 = _561;
      _1081 = _562;
      if (!(g_iTonemapper == 0)) {
        if (g_iTonemapper == 2) {
#if 1
          float3 agx_color = ApplyRemedyAgX(
              _560, _561, _562, _278,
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
          _1079 = agx_color.x;
          _1080 = agx_color.y;
          _1081 = agx_color.z;
#else
          _568 = max(_560, 0.0f);
          _569 = max(_561, 0.0f);
          _570 = max(_562, 0.0f);
          _617 = (log2(max(mad(g_vAgxInsetRow0.z, _570, mad(g_vAgxInsetRow0.y, _569, (g_vAgxInsetRow0.x * _568))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _618 = (log2(max(mad(g_vAgxInsetRow1.z, _570, mad(g_vAgxInsetRow1.y, _569, (g_vAgxInsetRow1.x * _568))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _619 = (log2(max(mad(g_vAgxInsetRow2.z, _570, mad(g_vAgxInsetRow2.y, _569, (g_vAgxInsetRow2.x * _568))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          do {
            if (g_fAgxHDRRatio > 1.0f) {
              _629 = max(_617, 0.0f);
              _630 = max(_618, 0.0f);
              _631 = max(_619, 0.0f);
              _632 = (_629 >= 0.6060606241226196f);
              _635 = (_629 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_632) {
                  _659 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _635)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _635)) + -1.0f));
                } else {
                  _659 = ((0.6060606241226196f - _629) * g_fAgxSlopeOverToeScale);
                }
                _667 = _659 / exp2(log2(exp2(log2(_659) * select(_632, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_632, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_632) {
                    _680 = exp2(log2((g_fAgxHDRShoulderRange * _667) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _680 = (0.4894371032714844f - (_667 * g_fAgxToeScale));
                  }
                  _681 = (_630 >= 0.6060606241226196f);
                  _683 = (_630 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_681) {
                      _704 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _683)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _683)) + -1.0f));
                    } else {
                      _704 = ((0.6060606241226196f - _630) * g_fAgxSlopeOverToeScale);
                    }
                    _712 = _704 / exp2(log2(exp2(log2(_704) * select(_681, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_681, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_681) {
                        _725 = exp2(log2((g_fAgxHDRShoulderRange * _712) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _725 = (0.4894371032714844f - (_712 * g_fAgxToeScale));
                      }
                      _726 = (_631 >= 0.6060606241226196f);
                      _728 = (_631 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_726) {
                          _749 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _728)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _728)) + -1.0f));
                        } else {
                          _749 = ((0.6060606241226196f - _631) * g_fAgxSlopeOverToeScale);
                        }
                        _757 = _749 / exp2(log2(exp2(log2(_749) * select(_726, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_726, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        if (_726) {
                          _838 = _680;
                          _839 = _725;
                          _840 = exp2(log2((g_fAgxHDRShoulderRange * _757) + 0.18000000715255737f) * 0.4166666567325592f);
                        } else {
                          _838 = _680;
                          _839 = _725;
                          _840 = (0.4894371032714844f - (_757 * g_fAgxToeScale));
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _774 = saturate(_617);
              _775 = saturate(_618);
              _776 = saturate(_619);
              _777 = (_774 >= 0.6060606241226196f);
              _784 = abs(_774 + -0.6060606241226196f) * select(_777, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _797 = (_775 >= 0.6060606241226196f);
              _804 = abs(_775 + -0.6060606241226196f) * select(_797, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _817 = (_776 >= 0.6060606241226196f);
              _824 = abs(_776 + -0.6060606241226196f) * select(_817, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _838 = (((_784 / exp2(log2(exp2(log2(_784) * select(_777, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_777, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_777, g_fAgxShoulderScale, (-0.0f - select(_777, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _839 = (((_804 / exp2(log2(exp2(log2(_804) * select(_797, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_797, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_797, g_fAgxShoulderScale, (-0.0f - select(_797, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _840 = (((_824 / exp2(log2(exp2(log2(_824) * select(_817, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_817, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_817, g_fAgxShoulderScale, (-0.0f - select(_817, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
            }
            _859 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _840, mad(g_vAgxOutsetRow0.y, _839, (_838 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
            _860 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _840, mad(g_vAgxOutsetRow1.y, _839, (_838 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
            _861 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _840, mad(g_vAgxOutsetRow2.y, _839, (_838 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
            _1079 = (mad(-0.07283977419137955f, _861, mad(-0.5876564383506775f, _860, (_859 * 1.6604962348937988f))) * _278);
            _1080 = (mad(-0.008348013274371624f, _861, mad(1.1328951120376587f, _860, (_859 * -0.1245470941066742f))) * _278);
            _1081 = (mad(1.118751049041748f, _861, mad(-0.10059737414121628f, _860, (_859 * -0.018153680488467216f))) * _278);
          } while (false);
#endif
        } else {
          _568 = max(_560, 0.0f);
          _569 = max(_561, 0.0f);
          _570 = max(_562, 0.0f);
          _875 = dot(float3(_568, _569, _570), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
          do {
            _885 = _568;
            _886 = _569;
            _887 = _570;
            if (!(_875 == 0.0f)) {
              _880 = max(dot(float3(_560, _561, _562), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _875;
              _885 = (_880 * _568);
              _886 = (_880 * _569);
              _887 = (_880 * _570);
            }
            _893 = max(max(_885, max(_886, _887)), 0.0f);
            _895 = 1.0f / max(_893, 1.1754943508222875e-38f);
            _901 = (pow(_893, g_vTonemapGTParams.x));
            _909 = _901 / (((pow(_901, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
            _923 = exp2(log2(_895 * _885) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
            _924 = exp2(log2(_895 * _886) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
            _925 = exp2(log2(_895 * _887) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
            _930 = log2(_909);
            _958 = saturate(exp2(log2((exp2(_930 * g_vTonemapCrosstalk.x) * (1.0f - _923)) + _923) * g_vTonemapCrosstalkSaturation.x) * _909);
            _959 = saturate(exp2(log2((exp2(_930 * g_vTonemapCrosstalk.y) * (1.0f - _924)) + _924) * g_vTonemapCrosstalkSaturation.y) * _909);
            _960 = saturate(exp2(log2((exp2(_930 * g_vTonemapCrosstalk.z) * (1.0f - _925)) + _925) * g_vTonemapCrosstalkSaturation.z) * _909);
            if (_343) {
              do {
                _1072 = _958;
                _1073 = _959;
                _1074 = _960;
                if (_269) {
                  do {
                    [branch] if (!(_958 <= 0.0031308000907301903f)) {
                      _973 = (((pow(_958, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    }
                    else {
                      _973 = (_958 * 12.920000076293945f);
                    }
                    do {
                      [branch] if (!(_959 <= 0.0031308000907301903f)) {
                        _984 = (((pow(_959, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      }
                      else {
                        _984 = (_959 * 12.920000076293945f);
                      }
                      do {
                        [branch] if (!(_960 <= 0.0031308000907301903f)) {
                          _995 = (((pow(_960, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _995 = (_960 * 12.920000076293945f);
                        }
                        _1002 = (saturate(_984) * 0.96875f) + 0.015625f;
                        _1004 = max((saturate(_995) * 31.0f), 0.0f);
                        _1005 = floor(_1004);
                        _1006 = _1004 - _1005;
                        _1008 = (((saturate(_973) * 0.96875f) + 0.015625f) + _1005) * 0.03125f;
                        _1010 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_1008, _1002), 0.0f);
                        _1014 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_1008 + 0.03125f), _1002), 0.0f);
                        _1024 = ((_1014.x - _1010.x) * _1006) + _1010.x;
                        _1025 = ((_1014.y - _1010.y) * _1006) + _1010.y;
                        _1026 = ((_1014.z - _1010.z) * _1006) + _1010.z;
                        do {
                          [branch] if (!(_1024 <= 0.040449999272823334f)) {
                            _1037 = exp2(log2((_1024 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                          }
                          else {
                            _1037 = (_1024 * 0.07739938050508499f);
                          }
                          do {
                            [branch] if (!(_1025 <= 0.040449999272823334f)) {
                              _1048 = exp2(log2((_1025 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            else {
                              _1048 = (_1025 * 0.07739938050508499f);
                            }
                            do {
                              [branch] if (!(_1026 <= 0.040449999272823334f)) {
                                _1059 = exp2(log2((_1026 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _1059 = (_1026 * 0.07739938050508499f);
                              }
                              _1061 = dot(float3(_1037, _1048, _1059), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                              _1072 = (lerp(_1061, _1037, g_fTonemapSaturation));
                              _1073 = (lerp(_1061, _1048, g_fTonemapSaturation));
                              _1074 = (lerp(_1061, _1059, g_fTonemapSaturation));
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                }
                _1079 = (_1072 * _278);
                _1080 = (_1073 * _278);
                _1081 = (_1074 * _278);
              } while (false);
            } else {
              _1079 = _958;
              _1080 = _959;
              _1081 = _960;
            }
          } while (false);
        }
      }
      _1090 = (_1079 * g_fTonemapBrightness);
      _1091 = (_1080 * g_fTonemapBrightness);
      _1092 = (_1081 * g_fTonemapBrightness);
    } while (false);
  } else {
    _1090 = (_560 * _278);
    _1091 = (_561 * _278);
    _1092 = (_562 * _278);
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color;
    if (!(_267)) {
      grain_color = ApplyFilmGrainDirect(float3(_1090, _1091, _1092), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _278, g_vInvOutputRes);
    } else {
      grain_color = ApplyFilmGrainReinhardDelta(float3(_1090, _1091, _1092), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _278, g_vInvOutputRes);
    }
    _1190 = grain_color.x;
    _1191 = grain_color.y;
    _1192 = grain_color.z;
#else
    _1104 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
    _1111 = (_1104.x * 2.0f) + -1.0f;
    _1112 = (_1104.y * 2.0f) + -1.0f;
    _1113 = (_1104.z * 2.0f) + -1.0f;
    if (!(_267)) {
      _1116 = _1090 / _278;
      _1117 = _1091 / _278;
      _1118 = _1092 / _278;
      _1122 = 1.0f - sqrt(max(dot(float3(_1116, _1117, _1118), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
      _1127 = g_fFilmGrainIntensity * (_278 * 5.0f);
      _1190 = ((((_1127 * _1111) * saturate(_1116)) * _1122) + _1090);
      _1191 = ((((_1127 * _1112) * _1122) * saturate(_1117)) + _1091);
      _1192 = ((((_1127 * _1113) * _1122) * saturate(_1118)) + _1092);
    } else {
      _1141 = saturate(_1090);
      _1142 = saturate(_1091);
      _1143 = saturate(_1092);
      _1148 = 1.0f / max(1.1754943508222875e-38f, (1.0f - max(_1141, max(_1142, _1143))));
      _1149 = _1148 * _1141;
      _1150 = _1148 * _1142;
      _1151 = _1148 * _1143;
      _1159 = ((1.0f - sqrt(dot(float3(_1149, _1150, _1151), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)))) * 5.0f) * g_fFilmGrainIntensity;
      _1166 = ((_1159 * _1111) * min(1.0f, _1149)) + _1149;
      _1167 = ((_1159 * _1112) * min(1.0f, _1150)) + _1150;
      _1168 = ((_1159 * _1113) * min(1.0f, _1151)) + _1151;
      _1172 = 1.0f / (max(_1166, max(_1167, _1168)) + 1.0f);
      _1179 = 1.0f / (max(_1149, max(_1150, _1151)) + 1.0f);
      _1190 = (((_1166 * _1172) + _1090) - (_1179 * _1149));
      _1191 = (((_1167 * _1172) + _1091) - (_1179 * _1150));
      _1192 = (((_1168 * _1172) + _1092) - (_1179 * _1151));
    }
#endif
  } else {
    _1190 = _1090;
    _1191 = _1091;
    _1192 = _1092;
  }
  if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
    _1199 = (g_bHDR == 0);
    do {
      _1226 = _1190;
      _1227 = _1191;
      _1228 = _1192;
      if (!(_1199 || (g_bHDR_scRGB == 0))) {
        _1213 = max(mad(0.043306104838848114f, _1192, mad(0.329291969537735f, _1191, (_1190 * 0.6274019479751587f))), 0.0f);
        _1214 = max(mad(0.0113602289929986f, _1192, mad(0.9195442795753479f, _1191, (_1190 * 0.06909549236297607f))), 0.0f);
        _1215 = max(mad(0.895578145980835f, _1192, mad(0.08802816271781921f, _1191, (_1190 * 0.016393709927797318f))), 0.0f);
        _1226 = mad(-0.07283977419137955f, _1215, mad(-0.5876564383506775f, _1214, (_1213 * 1.6604962348937988f)));
        _1227 = mad(-0.008348013274371624f, _1215, mad(1.1328951120376587f, _1214, (_1213 * -0.1245470941066742f)));
        _1228 = mad(1.118751049041748f, _1215, mad(-0.10059737414121628f, _1214, (_1213 * -0.018153680488467216f)));
      }
      if ((g_bHDR_scRGB == 0) && (!_1199)) {
        _1244 = mad(0.043306104838848114f, _1228, mad(0.329291969537735f, _1227, (_1226 * 0.6274019479751587f)));
        _1245 = mad(0.0113602289929986f, _1228, mad(0.9195442795753479f, _1227, (_1226 * 0.06909549236297607f)));
        _1246 = mad(0.895578145980835f, _1228, mad(0.08802816271781921f, _1227, (_1226 * 0.016393709927797318f)));
      } else {
        _1244 = _1226;
        _1245 = _1227;
        _1246 = _1228;
      }
    } while (false);
  } else {
    _1244 = _1190;
    _1245 = _1191;
    _1246 = _1192;
  }
  SV_Target.x = _1244;
  SV_Target.y = _1245;
  SV_Target.z = _1246;
  SV_Target.w = 1.0f;
  return SV_Target;
}

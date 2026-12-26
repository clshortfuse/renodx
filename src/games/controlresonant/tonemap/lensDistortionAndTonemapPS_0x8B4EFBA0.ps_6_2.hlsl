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
  float _277;
  float _297;
  float _298;
  float _299;
  float _337;
  float _338;
  float _339;
  float _559;
  float _560;
  float _561;
  float _658;
  float _679;
  float _703;
  float _724;
  float _748;
  float _837;
  float _838;
  float _839;
  float _888;
  float _889;
  float _890;
  float _975;
  float _986;
  float _997;
  float _1039;
  float _1050;
  float _1061;
  float _1074;
  float _1075;
  float _1076;
  float _1235;
  float _1236;
  float _1237;
  float _1246;
  float _1247;
  float _1248;
  float _1296;
  float _1297;
  float _1298;
  float _1332;
  float _1333;
  float _1334;
  float _1350;
  float _1351;
  float _1352;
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
  float _301;
  float _305;
  float _306;
  float _307;
  float _308;
  float _317;
  float _318;
  float _332;
  bool _342;
  float _358;
  float _359;
  float _360;
  float _388;
  float _389;
  float _390;
  int _394;
  int _395;
  int _396;
  float _400;
  float _401;
  float _402;
  int _407;
  int _412;
  int _417;
  bool _418;
  bool _419;
  bool _420;
  float4 _438;
  float4 _453;
  float4 _468;
  float4 _483;
  float _490;
  float _497;
  float _501;
  float _502;
  float _506;
  float _510;
  float _519;
  float _522;
  float _525;
  float _527;
  float _529;
  float _531;
  float _535;
  float _536;
  float _537;
  float _540;
  float _543;
  float _546;
  float _548;
  float _592;
  float _593;
  float _594;
  float _616;
  float _617;
  float _618;
  float _628;
  float _629;
  float _630;
  bool _631;
  float _634;
  float _666;
  bool _680;
  float _682;
  float _711;
  bool _725;
  float _727;
  float _756;
  float _773;
  float _774;
  float _775;
  bool _776;
  float _783;
  bool _796;
  float _803;
  bool _816;
  float _823;
  float _858;
  float _859;
  float _860;
  float _875;
  float _876;
  float _877;
  float _878;
  float _883;
  float _896;
  float _898;
  float _904;
  float _912;
  float _926;
  float _927;
  float _928;
  float _933;
  float _961;
  float _962;
  float _963;
  float _1004;
  float _1006;
  float _1007;
  float _1008;
  float _1010;
  float4 _1012;
  float4 _1016;
  float _1026;
  float _1027;
  float _1028;
  float _1063;
  float _1085;
  float _1090;
  float _1092;
  float _1093;
  float _1094;
  float _1095;
  float _1105;
  float _1109;
  float _1158;
  float _1159;
  float _1160;
  float _1165;
  float _1178;
  float _1179;
  float _1180;
  float _1212;
  float _1214;
  float _1216;
  float _1217;
  float _1230;
  float4 _1260;
  float _1270;
  float _1271;
  float _1272;
  float _1276;
  float _1282;
  bool _1305;
  float _1319;
  float _1320;
  float _1321;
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
  _267 = (g_bPostProcessApplyTonemap == 0);
  _269 = (g_bPostProcessApplyColorGrade != 0);
  if (!(_267)) {
    _277 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
  } else {
    _277 = 1.0f;
  }
  if (_269) {
    _297 = max(_262, 0.0f);
    _298 = max(_263, 0.0f);
    _299 = max(_264, 0.0f);
  } else {
    _297 = _262;
    _298 = _263;
    _299 = _264;
  }
  _301 = g_bBrightness[1];
  _305 = exp2(g_fExposureCompensationInEV100) * _301;
  _306 = _305 * _297;
  _307 = _305 * _298;
  _308 = _305 * _299;
  if (!(g_bApplyVignette == 0)) {
    _317 = ((((g_vOverriddenAspectRatioUVScale.x * _19) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
    _318 = (((g_vOverriddenAspectRatioUVScale.y * _20) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
    _332 = saturate(exp2(log2(saturate(1.0f - sqrt((_317 * _317) + (_318 * _318))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _337 = (_332 * _306);
    _338 = (_332 * _307);
    _339 = (_332 * _308);
  } else {
    _337 = _306;
    _338 = _307;
    _339 = _308;
  }
  _342 = (g_bEnableHDRLUT == 0);
  if (!(_342 || (!_269))) {
    _358 = exp2(log2(saturate(_337 * 0.00800000037997961f)) * 0.1593017578125f);
    _359 = exp2(log2(saturate(_338 * 0.00800000037997961f)) * 0.1593017578125f);
    _360 = exp2(log2(saturate(_339 * 0.00800000037997961f)) * 0.1593017578125f);
    _388 = saturate(exp2(log2(((_358 * 18.8515625f) + 0.8359375f) / ((_358 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _389 = saturate(exp2(log2(((_359 * 18.8515625f) + 0.8359375f) / ((_359 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _390 = saturate(exp2(log2(((_360 * 18.8515625f) + 0.8359375f) / ((_360 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _394 = int(floor(_388));
    _395 = int(floor(_389));
    _396 = int(floor(_390));
    _400 = _388 - float((int)(_394));
    _401 = _389 - float((int)(_395));
    _402 = _390 - float((int)(_396));
    _407 = ((int)(uint)((int)(_402 > _400))) + ((int)(uint)((int)(_401 > _400)));
    _412 = ((int)(uint)((int)(_402 > _401))) + ((int)(uint)((int)(_400 >= _401)));
    _417 = ((int)(uint)((int)(_400 >= _402))) + ((int)(uint)((int)(_401 >= _402)));
    _418 = (_407 == 0);
    _419 = (_412 == 0);
    _420 = (_417 == 0);
    _438 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_396), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_394), (int)(0))), (int)(47))), min((int)(max((int)(_395), (int)(0))), (int)(47)), 0));
    _453 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_420))) + _396))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_418))) + _394))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_419))) + _395))), (int)(0))), (int)(47)), 0));
    _468 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_417 < (uint)2)))) + _396))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_407 < (uint)2)))) + _394))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_412 < (uint)2)))) + _395))), (int)(0))), (int)(47)), 0));
    _483 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_396 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_394 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_395 + 1u))), (int)(0))), (int)(47)), 0));
    _490 = dot(float3(_400, _401, _402), float3(((float)((bool)_418)), ((float)((bool)_419)), ((float)((bool)_420))));
    _497 = dot(float3(_400, _401, _402), float3(((float)((bool)(uint)(_407 == 2))), ((float)((bool)(uint)(_412 == 2))), ((float)((bool)(uint)(_417 == 2)))));
    _501 = (((_401 + _400) + _402) - _490) - _497;
    _502 = 1.0f - _490;
    _506 = _490 - _501;
    _510 = _501 - _497;
    _519 = (((_497 * _483.x) + (_502 * _438.x)) + (_506 * _453.x)) + (_510 * _468.x);
    _522 = (((_497 * _483.y) + (_502 * _438.y)) + (_506 * _453.y)) + (_510 * _468.y);
    _525 = (((_497 * _483.z) + (_502 * _438.z)) + (_506 * _453.z)) + (_510 * _468.z);
    _527 = mad(0.21580375730991364f, _525, mad(0.3963377773761749f, _522, _519));
    _529 = mad(-0.0638541728258133f, _525, mad(-0.10556134581565857f, _522, _519));
    _531 = mad(-1.2914855480194092f, _525, mad(-0.08948417752981186f, _522, _519));
    _535 = (_527 * _527) * _527;
    _536 = (_529 * _529) * _529;
    _537 = (_531 * _531) * _531;
    _540 = mad(0.23096993565559387f, _537, mad(-3.307711601257324f, _536, (_535 * 4.076741695404053f)));
    _543 = mad(-0.34131938219070435f, _537, mad(2.609757423400879f, _536, (_535 * -1.2684379816055298f)));
    _546 = mad(1.7076146602630615f, _537, mad(-0.7034186124801636f, _536, (_535 * -0.004196086432784796f)));
    _548 = dot(float3(_540, _543, _546), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _559 = (lerp(_548, _540, g_fTonemapSaturation));
    _560 = (lerp(_548, _543, g_fTonemapSaturation));
    _561 = (lerp(_548, _546, g_fTonemapSaturation));
  } else {
    _559 = _337;
    _560 = _338;
    _561 = _339;
  }
  if (!(_267)) {
    do {
      _1235 = _559;
      _1236 = _560;
      _1237 = _561;
      if (!(g_iTonemapper == 0)) {
        if (g_iTonemapper == 2) {
#if 1
          float3 agx_color = ApplyRemedyAgX(
              _559, _560, _561, _277,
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
          _1235 = agx_color.x;
          _1236 = agx_color.y;
          _1237 = agx_color.z;
#else
          _592 = max(_559, 0.0f);
          _593 = max(_560, 0.0f);
          _594 = max(_561, 0.0f);
          _616 = (log2(max(mad(g_vAgxInsetRow0.z, _594, mad(g_vAgxInsetRow0.y, _593, (_592 * g_vAgxInsetRow0.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _617 = (log2(max(mad(g_vAgxInsetRow1.z, _594, mad(g_vAgxInsetRow1.y, _593, (_592 * g_vAgxInsetRow1.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _618 = (log2(max(mad(g_vAgxInsetRow2.z, _594, mad(g_vAgxInsetRow2.y, _593, (_592 * g_vAgxInsetRow2.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          do {
            if (g_fAgxHDRRatio > 1.0f) {
              _628 = max(_616, 0.0f);
              _629 = max(_617, 0.0f);
              _630 = max(_618, 0.0f);
              _631 = (_628 >= 0.6060606241226196f);
              _634 = (_628 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_631) {
                  _658 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _634)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _634)) + -1.0f));
                } else {
                  _658 = ((0.6060606241226196f - _628) * g_fAgxSlopeOverToeScale);
                }
                _666 = _658 / exp2(log2(exp2(log2(_658) * select(_631, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_631, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_631) {
                    _679 = exp2(log2((g_fAgxHDRShoulderRange * _666) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _679 = (0.4894371032714844f - (_666 * g_fAgxToeScale));
                  }
                  _680 = (_629 >= 0.6060606241226196f);
                  _682 = (_629 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_680) {
                      _703 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _682)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _682)) + -1.0f));
                    } else {
                      _703 = ((0.6060606241226196f - _629) * g_fAgxSlopeOverToeScale);
                    }
                    _711 = _703 / exp2(log2(exp2(log2(_703) * select(_680, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_680, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_680) {
                        _724 = exp2(log2((g_fAgxHDRShoulderRange * _711) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _724 = (0.4894371032714844f - (_711 * g_fAgxToeScale));
                      }
                      _725 = (_630 >= 0.6060606241226196f);
                      _727 = (_630 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_725) {
                          _748 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _727)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _727)) + -1.0f));
                        } else {
                          _748 = ((0.6060606241226196f - _630) * g_fAgxSlopeOverToeScale);
                        }
                        _756 = _748 / exp2(log2(exp2(log2(_748) * select(_725, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_725, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        if (_725) {
                          _837 = _679;
                          _838 = _724;
                          _839 = exp2(log2((g_fAgxHDRShoulderRange * _756) + 0.18000000715255737f) * 0.4166666567325592f);
                        } else {
                          _837 = _679;
                          _838 = _724;
                          _839 = (0.4894371032714844f - (_756 * g_fAgxToeScale));
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _773 = saturate(_616);
              _774 = saturate(_617);
              _775 = saturate(_618);
              _776 = (_773 >= 0.6060606241226196f);
              _783 = abs(_773 + -0.6060606241226196f) * select(_776, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _796 = (_774 >= 0.6060606241226196f);
              _803 = abs(_774 + -0.6060606241226196f) * select(_796, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _816 = (_775 >= 0.6060606241226196f);
              _823 = abs(_775 + -0.6060606241226196f) * select(_816, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _837 = (((_783 / exp2(log2(exp2(log2(_783) * select(_776, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_776, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_776, g_fAgxShoulderScale, (-0.0f - select(_776, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _838 = (((_803 / exp2(log2(exp2(log2(_803) * select(_796, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_796, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_796, g_fAgxShoulderScale, (-0.0f - select(_796, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _839 = (((_823 / exp2(log2(exp2(log2(_823) * select(_816, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_816, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_816, g_fAgxShoulderScale, (-0.0f - select(_816, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
            }
            _858 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _839, mad(g_vAgxOutsetRow0.y, _838, (_837 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
            _859 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _839, mad(g_vAgxOutsetRow1.y, _838, (_837 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
            _860 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _839, mad(g_vAgxOutsetRow2.y, _838, (_837 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
            _1235 = (mad(-0.07283977419137955f, _860, mad(-0.5876564383506775f, _859, (_858 * 1.6604962348937988f))) * _277);
            _1236 = (mad(-0.008348013274371624f, _860, mad(1.1328951120376587f, _859, (_858 * -0.1245470941066742f))) * _277);
            _1237 = (mad(1.118751049041748f, _860, mad(-0.10059737414121628f, _859, (_858 * -0.018153680488467216f))) * _277);
          } while (false);
#endif
        } else {
          if (_342) {
            _875 = max(_559, 0.0f);
            _876 = max(_560, 0.0f);
            _877 = max(_561, 0.0f);
            _878 = dot(float3(_875, _876, _877), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            do {
              _888 = _875;
              _889 = _876;
              _890 = _877;
              if (!(_878 == 0.0f)) {
                _883 = max(dot(float3(_559, _560, _561), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _878;
                _888 = (_883 * _875);
                _889 = (_883 * _876);
                _890 = (_883 * _877);
              }
              _896 = max(max(_888, max(_889, _890)), 0.0f);
              _898 = 1.0f / max(_896, 1.1754943508222875e-38f);
              _904 = (pow(_896, g_vTonemapGTParams.x));
              _912 = _904 / (((pow(_904, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
              _926 = exp2(log2(_898 * _888) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
              _927 = exp2(log2(_898 * _889) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
              _928 = exp2(log2(_898 * _890) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
              _933 = log2(_912);
              _961 = saturate(exp2(log2((exp2(_933 * g_vTonemapCrosstalk.x) * (1.0f - _926)) + _926) * g_vTonemapCrosstalkSaturation.x) * _912);
              _962 = saturate(exp2(log2((exp2(_933 * g_vTonemapCrosstalk.y) * (1.0f - _927)) + _927) * g_vTonemapCrosstalkSaturation.y) * _912);
              _963 = saturate(exp2(log2((exp2(_933 * g_vTonemapCrosstalk.z) * (1.0f - _928)) + _928) * g_vTonemapCrosstalkSaturation.z) * _912);
              do {
                _1074 = _961;
                _1075 = _962;
                _1076 = _963;
                if (_269) {
                  do {
                    [branch] if (!(_961 <= 0.0031308000907301903f)) {
                      _975 = (((pow(_961, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    }
                    else {
                      _975 = (_961 * 12.920000076293945f);
                    }
                    do {
                      [branch] if (!(_962 <= 0.0031308000907301903f)) {
                        _986 = (((pow(_962, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      }
                      else {
                        _986 = (_962 * 12.920000076293945f);
                      }
                      do {
                        [branch] if (!(_963 <= 0.0031308000907301903f)) {
                          _997 = (((pow(_963, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _997 = (_963 * 12.920000076293945f);
                        }
                        _1004 = (saturate(_986) * 0.96875f) + 0.015625f;
                        _1006 = max((saturate(_997) * 31.0f), 0.0f);
                        _1007 = floor(_1006);
                        _1008 = _1006 - _1007;
                        _1010 = (((saturate(_975) * 0.96875f) + 0.015625f) + _1007) * 0.03125f;
                        _1012 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_1010, _1004), 0.0f);
                        _1016 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_1010 + 0.03125f), _1004), 0.0f);
                        _1026 = ((_1016.x - _1012.x) * _1008) + _1012.x;
                        _1027 = ((_1016.y - _1012.y) * _1008) + _1012.y;
                        _1028 = ((_1016.z - _1012.z) * _1008) + _1012.z;
                        do {
                          [branch] if (!(_1026 <= 0.040449999272823334f)) {
                            _1039 = exp2(log2((_1026 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                          }
                          else {
                            _1039 = (_1026 * 0.07739938050508499f);
                          }
                          do {
                            [branch] if (!(_1027 <= 0.040449999272823334f)) {
                              _1050 = exp2(log2((_1027 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            else {
                              _1050 = (_1027 * 0.07739938050508499f);
                            }
                            do {
                              [branch] if (!(_1028 <= 0.040449999272823334f)) {
                                _1061 = exp2(log2((_1028 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _1061 = (_1028 * 0.07739938050508499f);
                              }
                              _1063 = dot(float3(_1039, _1050, _1061), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                              _1074 = (lerp(_1063, _1039, g_fTonemapSaturation));
                              _1075 = (lerp(_1063, _1050, g_fTonemapSaturation));
                              _1076 = (lerp(_1063, _1061, g_fTonemapSaturation));
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                }
                _1235 = (_1074 * _277);
                _1236 = (_1075 * _277);
                _1237 = (_1076 * _277);
              } while (false);
            } while (false);
          } else {
            _1085 = g_fMaxOutputNits * 0.012500000186264515f;
            _1090 = max(abs(_559), max(abs(_560), abs(_561)));
            _1092 = 1.0f / max(_1090, 1.1754943508222875e-38f);
            _1093 = _1092 * _559;
            _1094 = _1092 * _560;
            _1095 = _1092 * _561;
            _1105 = (_277 * 0.18000000715255737f) * exp2(log2((pow(_1090, g_vTonemapGTParams.x)) * 5.55555534362793f) * (1.0f / g_vTonemapGTParams.x));
            _1109 = dot(float3((_1105 * _1093), (_1105 * _1094), (_1105 * _1095)), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            _1158 = exp2(log2(abs(_1093)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x)) * float((int)(((int)(uint)((int)(_1093 > 0.0f))) - ((int)(uint)((int)(_1093 < 0.0f)))));
            _1159 = exp2(log2(abs(_1094)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y)) * float((int)(((int)(uint)((int)(_1094 > 0.0f))) - ((int)(uint)((int)(_1094 < 0.0f)))));
            _1160 = exp2(log2(abs(_1095)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z)) * float((int)(((int)(uint)((int)(_1095 > 0.0f))) - ((int)(uint)((int)(_1095 < 0.0f)))));
            _1165 = log2(saturate(select((_1109 <= 0.0f), _1109, ((1.0f - exp2(log2(exp2((_1109 / _1085) * -1.4426950216293335f)))) * _1085)) / _1085));
            _1178 = (exp2(_1165 * g_vTonemapCrosstalk.x) * (1.0f - _1158)) + _1158;
            _1179 = (exp2(_1165 * g_vTonemapCrosstalk.y) * (1.0f - _1159)) + _1159;
            _1180 = (exp2(_1165 * g_vTonemapCrosstalk.z) * (1.0f - _1160)) + _1160;
            _1212 = (float((int)(((int)(uint)((int)(_1178 > 0.0f))) - ((int)(uint)((int)(_1178 < 0.0f))))) * _1105) * exp2(log2(abs(_1178)) * g_vTonemapCrosstalkSaturation.x);
            _1214 = (float((int)(((int)(uint)((int)(_1179 > 0.0f))) - ((int)(uint)((int)(_1179 < 0.0f))))) * _1105) * exp2(log2(abs(_1179)) * g_vTonemapCrosstalkSaturation.y);
            _1216 = (float((int)(((int)(uint)((int)(_1180 > 0.0f))) - ((int)(uint)((int)(_1180 < 0.0f))))) * _1105) * exp2(log2(abs(_1180)) * g_vTonemapCrosstalkSaturation.z);
            _1217 = dot(float3(_1212, _1214, _1216), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            _1230 = select((_1217 <= 0.0f), _1217, ((1.0f - exp2(log2(exp2((_1217 / _1085) * -1.4426950216293335f)))) * _1085)) * select((!(_1217 == 0.0f)), (1.0f / _1217), 0.0f);
            _1235 = (_1230 * _1212);
            _1236 = (_1230 * _1214);
            _1237 = (_1230 * _1216);
          }
        }
      }
      _1246 = (_1235 * g_fTonemapBrightness);
      _1247 = (_1236 * g_fTonemapBrightness);
      _1248 = (_1237 * g_fTonemapBrightness);
    } while (false);
  } else {
    _1246 = (_559 * _277);
    _1247 = (_560 * _277);
    _1248 = (_561 * _277);
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color = ApplyFilmGrainDirect(float3(_1246, _1247, _1248), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _277, g_vInvOutputRes);
    _1296 = grain_color.x;
    _1297 = grain_color.y;
    _1298 = grain_color.z;
#else
    _1260 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
    _1270 = _1246 / _277;
    _1271 = _1247 / _277;
    _1272 = _1248 / _277;
    _1276 = 1.0f - sqrt(max(dot(float3(_1270, _1271, _1272), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
    _1282 = g_fFilmGrainIntensity * (_277 * 5.0f);
    _1296 = ((((_1282 * ((_1260.x * 2.0f) + -1.0f)) * saturate(_1270)) * _1276) + _1246);
    _1297 = ((((_1282 * ((_1260.y * 2.0f) + -1.0f)) * _1276) * saturate(_1271)) + _1247);
    _1298 = ((((_1282 * ((_1260.z * 2.0f) + -1.0f)) * _1276) * saturate(_1272)) + _1248);
#endif
  } else {
    _1296 = _1246;
    _1297 = _1247;
    _1298 = _1248;
  }
  if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
    _1305 = (g_bHDR == 0);
    do {
      _1332 = _1296;
      _1333 = _1297;
      _1334 = _1298;
      if (!(_1305 || (g_bHDR_scRGB == 0))) {
        _1319 = max(mad(0.043306104838848114f, _1298, mad(0.329291969537735f, _1297, (_1296 * 0.6274019479751587f))), 0.0f);
        _1320 = max(mad(0.0113602289929986f, _1298, mad(0.9195442795753479f, _1297, (_1296 * 0.06909549236297607f))), 0.0f);
        _1321 = max(mad(0.895578145980835f, _1298, mad(0.08802816271781921f, _1297, (_1296 * 0.016393709927797318f))), 0.0f);
        _1332 = mad(-0.07283977419137955f, _1321, mad(-0.5876564383506775f, _1320, (_1319 * 1.6604962348937988f)));
        _1333 = mad(-0.008348013274371624f, _1321, mad(1.1328951120376587f, _1320, (_1319 * -0.1245470941066742f)));
        _1334 = mad(1.118751049041748f, _1321, mad(-0.10059737414121628f, _1320, (_1319 * -0.018153680488467216f)));
      }
      if ((g_bHDR_scRGB == 0) && (!_1305)) {
        _1350 = mad(0.043306104838848114f, _1334, mad(0.329291969537735f, _1333, (_1332 * 0.6274019479751587f)));
        _1351 = mad(0.0113602289929986f, _1334, mad(0.9195442795753479f, _1333, (_1332 * 0.06909549236297607f)));
        _1352 = mad(0.895578145980835f, _1334, mad(0.08802816271781921f, _1333, (_1332 * 0.016393709927797318f)));
      } else {
        _1350 = _1332;
        _1351 = _1333;
        _1352 = _1334;
      }
    } while (false);
  } else {
    _1350 = _1296;
    _1351 = _1297;
    _1352 = _1298;
  }
  SV_Target.x = _1350;
  SV_Target.y = _1351;
  SV_Target.z = _1352;
  SV_Target.w = 1.0f;
  return SV_Target;
}

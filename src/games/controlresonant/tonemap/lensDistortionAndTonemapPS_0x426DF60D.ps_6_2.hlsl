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
  float _20;
  float _21;
  float _31;
  float _32;
  float _62;
  float _63;
  float _83;
  float _84;
  float _85;
  float _145;
  float _146;
  float _147;
  float _160;
  float _180;
  float _181;
  float _182;
  float _220;
  float _221;
  float _222;
  float _442;
  float _443;
  float _444;
  float _541;
  float _562;
  float _586;
  float _607;
  float _631;
  float _720;
  float _721;
  float _722;
  float _771;
  float _772;
  float _773;
  float _858;
  float _869;
  float _880;
  float _922;
  float _933;
  float _944;
  float _957;
  float _958;
  float _959;
  float _1118;
  float _1119;
  float _1120;
  float _1129;
  float _1130;
  float _1131;
  float _1179;
  float _1180;
  float _1181;
  float _1238;
  float _1249;
  float _1260;
  float _1261;
  float _1262;
  bool _1291;
  float _1312;
  float _1313;
  float _1314;
  float _1347;
  float _1348;
  float _1349;
  float _1365;
  float _1366;
  float _1367;
  float _43;
  float _47;
  float _48;
  float _52;
  float _56;
  float4 _70;
  float4 _78;
  bool _87;
  uint _91;
  uint _92;
  float _100;
  float _102;
  float _103;
  float _124;
  float _125;
  float _126;
  float _128;
  float _133;
  float _137;
  bool _150;
  bool _152;
  float _184;
  float _188;
  float _189;
  float _190;
  float _191;
  float _200;
  float _201;
  float _215;
  bool _225;
  float _241;
  float _242;
  float _243;
  float _271;
  float _272;
  float _273;
  int _277;
  int _278;
  int _279;
  float _283;
  float _284;
  float _285;
  int _290;
  int _295;
  int _300;
  bool _301;
  bool _302;
  bool _303;
  float4 _321;
  float4 _336;
  float4 _351;
  float4 _366;
  float _373;
  float _380;
  float _384;
  float _385;
  float _389;
  float _393;
  float _402;
  float _405;
  float _408;
  float _410;
  float _412;
  float _414;
  float _418;
  float _419;
  float _420;
  float _423;
  float _426;
  float _429;
  float _431;
  float _475;
  float _476;
  float _477;
  float _499;
  float _500;
  float _501;
  float _511;
  float _512;
  float _513;
  bool _514;
  float _517;
  float _549;
  bool _563;
  float _565;
  float _594;
  bool _608;
  float _610;
  float _639;
  float _656;
  float _657;
  float _658;
  bool _659;
  float _666;
  bool _679;
  float _686;
  bool _699;
  float _706;
  float _741;
  float _742;
  float _743;
  float _758;
  float _759;
  float _760;
  float _761;
  float _766;
  float _779;
  float _781;
  float _787;
  float _795;
  float _809;
  float _810;
  float _811;
  float _816;
  float _844;
  float _845;
  float _846;
  float _887;
  float _889;
  float _890;
  float _891;
  float _893;
  float4 _895;
  float4 _899;
  float _909;
  float _910;
  float _911;
  float _946;
  float _968;
  float _973;
  float _975;
  float _976;
  float _977;
  float _978;
  float _988;
  float _992;
  float _1041;
  float _1042;
  float _1043;
  float _1048;
  float _1061;
  float _1062;
  float _1063;
  float _1095;
  float _1097;
  float _1099;
  float _1100;
  float _1113;
  float4 _1143;
  float _1153;
  float _1154;
  float _1155;
  float _1159;
  float _1165;
  uint _1185;
  uint _1186;
  uint2 _1187;
  float4 _1201;
  float _1207;
  float _1209;
  float _1211;
  float _1215;
  float _1216;
  float _1217;
  float _1268;
  float _1271;
  float _1274;
  float _1278;
  float _1297;
  float _1307;
  bool _1320;
  float _1334;
  float _1335;
  float _1336;
  _20 = g_vInvOutputRes.x * SV_Position.x;
  _21 = g_vInvOutputRes.y * SV_Position.y;
  _31 = ((_20 * 2.0f) + -1.0f) / g_vLensDistortionUVScale.x;
  _32 = ((_21 * 2.0f) + -1.0f) / g_vLensDistortionUVScale.y;
  if (!(!(g_vLensDistortionParams.w >= 0.0f))) {
    _43 = (g_vLensDistortionParams.x - ((_31 * _31) * g_vLensDistortionParams.y)) - ((_32 * _32) * g_vLensDistortionParams.z);
    _62 = (_31 / _43);
    _63 = (_32 / _43);
  } else {
    _47 = _31 * 0.5f;
    _48 = _32 * 0.5f;
    _52 = sqrt((_48 * _48) + (_47 * _47));
    _56 = (((_52 * _52) * g_vLensDistortionParams.w) + 1.0f) * _52;
    _62 = (_56 * (_31 / _52));
    _63 = (_56 * (_32 / _52));
  }
  _70 = g_tSource.Sample(g_sLinearClamp_internal, float2((((_62 * g_vLensDistortionUVScale.x) + 1.0f) * 0.5f), (((_63 * g_vLensDistortionUVScale.y) + 1.0f) * 0.5f)));
  if (!(g_bDebugReferenceImage == 0)) {
    _78 = g_tSourceReferenceImage.Sample(g_sLinearClamp_internal, float2(_20, _21));
    _83 = _78.x;
    _84 = _78.y;
    _85 = _78.z;
  } else {
    _83 = _70.x;
    _84 = _70.y;
    _85 = _70.z;
  }
  _87 = (g_bDebugLUT == 0);
  if (!(_87)) {
    _91 = (uint)(int(SV_Position.x)) + (uint)(-96);
    _92 = (uint)(int(SV_Position.y)) + (uint)(-112);
    if (((int)_92 < (int)300) && (((int)_91 < (int)500) && ((int)(_92 | _91) > (int)-1))) {
      _100 = float((int)(_91));
      _102 = _100 * 0.0020000000949949026f;
      _103 = float((int)(_92)) * 0.005333333276212215f;
      _124 = saturate(2.0f - (abs(frac(_103) + -0.5f) * 6.0f)) * 2.0f;
      _125 = saturate(2.0f - (abs(frac(_103 + 0.3333333432674408f) + -0.5f) * 6.0f)) * 2.0f;
      _126 = saturate(2.0f - (abs(frac(_103 + -0.3333333432674408f) + -0.5f) * 6.0f)) * 2.0f;
      _128 = g_bBrightness[0];
      _133 = _102 * _102;
      _137 = ((_100 * 0.25f) * (_133 * _133)) * (_128 / exp2(g_fExposureCompensationInEV100));
      _145 = ((_124 * _124) * _137);
      _146 = ((_125 * _125) * _137);
      _147 = ((_126 * _126) * _137);
    } else {
      _145 = _83;
      _146 = _84;
      _147 = _85;
    }
  } else {
    _145 = _83;
    _146 = _84;
    _147 = _85;
  }
  _150 = (g_bPostProcessApplyTonemap == 0);
  _152 = (g_bPostProcessApplyColorGrade != 0);
  if (!(_150)) {
    _160 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
  } else {
    _160 = 1.0f;
  }
  if (_152) {
    _180 = max(_145, 0.0f);
    _181 = max(_146, 0.0f);
    _182 = max(_147, 0.0f);
  } else {
    _180 = _145;
    _181 = _146;
    _182 = _147;
  }
  _184 = g_bBrightness[1];
  _188 = exp2(g_fExposureCompensationInEV100) * _184;
  _189 = _188 * _180;
  _190 = _188 * _181;
  _191 = _188 * _182;
  if (!(g_bApplyVignette == 0)) {
    _200 = ((((g_vOverriddenAspectRatioUVScale.x * _20) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
    _201 = (((g_vOverriddenAspectRatioUVScale.y * _21) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
    _215 = saturate(exp2(log2(saturate(1.0f - sqrt((_200 * _200) + (_201 * _201))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _220 = (_215 * _189);
    _221 = (_215 * _190);
    _222 = (_215 * _191);
  } else {
    _220 = _189;
    _221 = _190;
    _222 = _191;
  }
  _225 = (g_bEnableHDRLUT == 0);
  if (!(_225 || (!_152))) {
    _241 = exp2(log2(saturate(_220 * 0.00800000037997961f)) * 0.1593017578125f);
    _242 = exp2(log2(saturate(_221 * 0.00800000037997961f)) * 0.1593017578125f);
    _243 = exp2(log2(saturate(_222 * 0.00800000037997961f)) * 0.1593017578125f);
    _271 = saturate(exp2(log2(((_241 * 18.8515625f) + 0.8359375f) / ((_241 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _272 = saturate(exp2(log2(((_242 * 18.8515625f) + 0.8359375f) / ((_242 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _273 = saturate(exp2(log2(((_243 * 18.8515625f) + 0.8359375f) / ((_243 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _277 = int(floor(_271));
    _278 = int(floor(_272));
    _279 = int(floor(_273));
    _283 = _271 - float((int)(_277));
    _284 = _272 - float((int)(_278));
    _285 = _273 - float((int)(_279));
    _290 = ((int)(uint)((int)(_285 > _283))) + ((int)(uint)((int)(_284 > _283)));
    _295 = ((int)(uint)((int)(_285 > _284))) + ((int)(uint)((int)(_283 >= _284)));
    _300 = ((int)(uint)((int)(_283 >= _285))) + ((int)(uint)((int)(_284 >= _285)));
    _301 = (_290 == 0);
    _302 = (_295 == 0);
    _303 = (_300 == 0);
    _321 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_279), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_277), (int)(0))), (int)(47))), min((int)(max((int)(_278), (int)(0))), (int)(47)), 0));
    _336 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_303))) + _279))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_301))) + _277))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_302))) + _278))), (int)(0))), (int)(47)), 0));
    _351 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_300 < (uint)2)))) + _279))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_290 < (uint)2)))) + _277))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_295 < (uint)2)))) + _278))), (int)(0))), (int)(47)), 0));
    _366 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_279 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_277 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_278 + 1u))), (int)(0))), (int)(47)), 0));
    _373 = dot(float3(_283, _284, _285), float3(((float)((bool)_301)), ((float)((bool)_302)), ((float)((bool)_303))));
    _380 = dot(float3(_283, _284, _285), float3(((float)((bool)(uint)(_290 == 2))), ((float)((bool)(uint)(_295 == 2))), ((float)((bool)(uint)(_300 == 2)))));
    _384 = (((_284 + _283) + _285) - _373) - _380;
    _385 = 1.0f - _373;
    _389 = _373 - _384;
    _393 = _384 - _380;
    _402 = (((_380 * _366.x) + (_385 * _321.x)) + (_389 * _336.x)) + (_393 * _351.x);
    _405 = (((_380 * _366.y) + (_385 * _321.y)) + (_389 * _336.y)) + (_393 * _351.y);
    _408 = (((_380 * _366.z) + (_385 * _321.z)) + (_389 * _336.z)) + (_393 * _351.z);
    _410 = mad(0.21580375730991364f, _408, mad(0.3963377773761749f, _405, _402));
    _412 = mad(-0.0638541728258133f, _408, mad(-0.10556134581565857f, _405, _402));
    _414 = mad(-1.2914855480194092f, _408, mad(-0.08948417752981186f, _405, _402));
    _418 = (_410 * _410) * _410;
    _419 = (_412 * _412) * _412;
    _420 = (_414 * _414) * _414;
    _423 = mad(0.23096993565559387f, _420, mad(-3.307711601257324f, _419, (_418 * 4.076741695404053f)));
    _426 = mad(-0.34131938219070435f, _420, mad(2.609757423400879f, _419, (_418 * -1.2684379816055298f)));
    _429 = mad(1.7076146602630615f, _420, mad(-0.7034186124801636f, _419, (_418 * -0.004196086432784796f)));
    _431 = dot(float3(_423, _426, _429), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _442 = (lerp(_431, _423, g_fTonemapSaturation));
    _443 = (lerp(_431, _426, g_fTonemapSaturation));
    _444 = (lerp(_431, _429, g_fTonemapSaturation));
  } else {
    _442 = _220;
    _443 = _221;
    _444 = _222;
  }
  if (!(_150)) {
    do {
      _1118 = _442;
      _1119 = _443;
      _1120 = _444;
      if (!(g_iTonemapper == 0)) {
        if (g_iTonemapper == 2) {
#if 1
          float3 agx_color = ApplyRemedyAgX(
              _442, _443, _444, _160,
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
          _1118 = agx_color.x;
          _1119 = agx_color.y;
          _1120 = agx_color.z;
#else
          _475 = max(_442, 0.0f);
          _476 = max(_443, 0.0f);
          _477 = max(_444, 0.0f);
          _499 = (log2(max(mad(g_vAgxInsetRow0.z, _477, mad(g_vAgxInsetRow0.y, _476, (_475 * g_vAgxInsetRow0.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _500 = (log2(max(mad(g_vAgxInsetRow1.z, _477, mad(g_vAgxInsetRow1.y, _476, (_475 * g_vAgxInsetRow1.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _501 = (log2(max(mad(g_vAgxInsetRow2.z, _477, mad(g_vAgxInsetRow2.y, _476, (_475 * g_vAgxInsetRow2.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          do {
            if (g_fAgxHDRRatio > 1.0f) {
              _511 = max(_499, 0.0f);
              _512 = max(_500, 0.0f);
              _513 = max(_501, 0.0f);
              _514 = (_511 >= 0.6060606241226196f);
              _517 = (_511 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_514) {
                  _541 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _517)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _517)) + -1.0f));
                } else {
                  _541 = ((0.6060606241226196f - _511) * g_fAgxSlopeOverToeScale);
                }
                _549 = _541 / exp2(log2(exp2(log2(_541) * select(_514, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_514, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_514) {
                    _562 = exp2(log2((g_fAgxHDRShoulderRange * _549) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _562 = (0.4894371032714844f - (_549 * g_fAgxToeScale));
                  }
                  _563 = (_512 >= 0.6060606241226196f);
                  _565 = (_512 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_563) {
                      _586 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _565)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _565)) + -1.0f));
                    } else {
                      _586 = ((0.6060606241226196f - _512) * g_fAgxSlopeOverToeScale);
                    }
                    _594 = _586 / exp2(log2(exp2(log2(_586) * select(_563, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_563, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_563) {
                        _607 = exp2(log2((g_fAgxHDRShoulderRange * _594) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _607 = (0.4894371032714844f - (_594 * g_fAgxToeScale));
                      }
                      _608 = (_513 >= 0.6060606241226196f);
                      _610 = (_513 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_608) {
                          _631 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _610)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _610)) + -1.0f));
                        } else {
                          _631 = ((0.6060606241226196f - _513) * g_fAgxSlopeOverToeScale);
                        }
                        _639 = _631 / exp2(log2(exp2(log2(_631) * select(_608, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_608, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        if (_608) {
                          _720 = _562;
                          _721 = _607;
                          _722 = exp2(log2((g_fAgxHDRShoulderRange * _639) + 0.18000000715255737f) * 0.4166666567325592f);
                        } else {
                          _720 = _562;
                          _721 = _607;
                          _722 = (0.4894371032714844f - (_639 * g_fAgxToeScale));
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _656 = saturate(_499);
              _657 = saturate(_500);
              _658 = saturate(_501);
              _659 = (_656 >= 0.6060606241226196f);
              _666 = abs(_656 + -0.6060606241226196f) * select(_659, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _679 = (_657 >= 0.6060606241226196f);
              _686 = abs(_657 + -0.6060606241226196f) * select(_679, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _699 = (_658 >= 0.6060606241226196f);
              _706 = abs(_658 + -0.6060606241226196f) * select(_699, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _720 = (((_666 / exp2(log2(exp2(log2(_666) * select(_659, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_659, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_659, g_fAgxShoulderScale, (-0.0f - select(_659, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _721 = (((_686 / exp2(log2(exp2(log2(_686) * select(_679, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_679, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_679, g_fAgxShoulderScale, (-0.0f - select(_679, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _722 = (((_706 / exp2(log2(exp2(log2(_706) * select(_699, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_699, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_699, g_fAgxShoulderScale, (-0.0f - select(_699, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
            }
            _741 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _722, mad(g_vAgxOutsetRow0.y, _721, (_720 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
            _742 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _722, mad(g_vAgxOutsetRow1.y, _721, (_720 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
            _743 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _722, mad(g_vAgxOutsetRow2.y, _721, (_720 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
            _1118 = (mad(-0.07283977419137955f, _743, mad(-0.5876564383506775f, _742, (_741 * 1.6604962348937988f))) * _160);
            _1119 = (mad(-0.008348013274371624f, _743, mad(1.1328951120376587f, _742, (_741 * -0.1245470941066742f))) * _160);
            _1120 = (mad(1.118751049041748f, _743, mad(-0.10059737414121628f, _742, (_741 * -0.018153680488467216f))) * _160);
          } while (false);
#endif
        } else {
          if (_225) {
            _758 = max(_442, 0.0f);
            _759 = max(_443, 0.0f);
            _760 = max(_444, 0.0f);
            _761 = dot(float3(_758, _759, _760), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            do {
              _771 = _758;
              _772 = _759;
              _773 = _760;
              if (!(_761 == 0.0f)) {
                _766 = max(dot(float3(_442, _443, _444), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _761;
                _771 = (_766 * _758);
                _772 = (_766 * _759);
                _773 = (_766 * _760);
              }
              _779 = max(max(_771, max(_772, _773)), 0.0f);
              _781 = 1.0f / max(_779, 1.1754943508222875e-38f);
              _787 = (pow(_779, g_vTonemapGTParams.x));
              _795 = _787 / (((pow(_787, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
              _809 = exp2(log2(_781 * _771) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
              _810 = exp2(log2(_781 * _772) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
              _811 = exp2(log2(_781 * _773) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
              _816 = log2(_795);
              _844 = saturate(exp2(log2((exp2(_816 * g_vTonemapCrosstalk.x) * (1.0f - _809)) + _809) * g_vTonemapCrosstalkSaturation.x) * _795);
              _845 = saturate(exp2(log2((exp2(_816 * g_vTonemapCrosstalk.y) * (1.0f - _810)) + _810) * g_vTonemapCrosstalkSaturation.y) * _795);
              _846 = saturate(exp2(log2((exp2(_816 * g_vTonemapCrosstalk.z) * (1.0f - _811)) + _811) * g_vTonemapCrosstalkSaturation.z) * _795);
              do {
                _957 = _844;
                _958 = _845;
                _959 = _846;
                if (_152) {
                  do {
                    [branch] if (!(_844 <= 0.0031308000907301903f)) {
                      _858 = (((pow(_844, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    }
                    else {
                      _858 = (_844 * 12.920000076293945f);
                    }
                    do {
                      [branch] if (!(_845 <= 0.0031308000907301903f)) {
                        _869 = (((pow(_845, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      }
                      else {
                        _869 = (_845 * 12.920000076293945f);
                      }
                      do {
                        [branch] if (!(_846 <= 0.0031308000907301903f)) {
                          _880 = (((pow(_846, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _880 = (_846 * 12.920000076293945f);
                        }
                        _887 = (saturate(_869) * 0.96875f) + 0.015625f;
                        _889 = max((saturate(_880) * 31.0f), 0.0f);
                        _890 = floor(_889);
                        _891 = _889 - _890;
                        _893 = (((saturate(_858) * 0.96875f) + 0.015625f) + _890) * 0.03125f;
                        _895 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_893, _887), 0.0f);
                        _899 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_893 + 0.03125f), _887), 0.0f);
                        _909 = ((_899.x - _895.x) * _891) + _895.x;
                        _910 = ((_899.y - _895.y) * _891) + _895.y;
                        _911 = ((_899.z - _895.z) * _891) + _895.z;
                        do {
                          [branch] if (!(_909 <= 0.040449999272823334f)) {
                            _922 = exp2(log2((_909 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                          }
                          else {
                            _922 = (_909 * 0.07739938050508499f);
                          }
                          do {
                            [branch] if (!(_910 <= 0.040449999272823334f)) {
                              _933 = exp2(log2((_910 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            else {
                              _933 = (_910 * 0.07739938050508499f);
                            }
                            do {
                              [branch] if (!(_911 <= 0.040449999272823334f)) {
                                _944 = exp2(log2((_911 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _944 = (_911 * 0.07739938050508499f);
                              }
                              _946 = dot(float3(_922, _933, _944), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                              _957 = (lerp(_946, _922, g_fTonemapSaturation));
                              _958 = (lerp(_946, _933, g_fTonemapSaturation));
                              _959 = (lerp(_946, _944, g_fTonemapSaturation));
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                }
                _1118 = (_957 * _160);
                _1119 = (_958 * _160);
                _1120 = (_959 * _160);
              } while (false);
            } while (false);
          } else {
            _968 = g_fMaxOutputNits * 0.012500000186264515f;
            _973 = max(abs(_442), max(abs(_443), abs(_444)));
            _975 = 1.0f / max(_973, 1.1754943508222875e-38f);
            _976 = _975 * _442;
            _977 = _975 * _443;
            _978 = _975 * _444;
            _988 = (_160 * 0.18000000715255737f) * exp2(log2((pow(_973, g_vTonemapGTParams.x)) * 5.55555534362793f) * (1.0f / g_vTonemapGTParams.x));
            _992 = dot(float3((_988 * _976), (_988 * _977), (_988 * _978)), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            _1041 = exp2(log2(abs(_976)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x)) * float((int)(((int)(uint)((int)(_976 > 0.0f))) - ((int)(uint)((int)(_976 < 0.0f)))));
            _1042 = exp2(log2(abs(_977)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y)) * float((int)(((int)(uint)((int)(_977 > 0.0f))) - ((int)(uint)((int)(_977 < 0.0f)))));
            _1043 = exp2(log2(abs(_978)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z)) * float((int)(((int)(uint)((int)(_978 > 0.0f))) - ((int)(uint)((int)(_978 < 0.0f)))));
            _1048 = log2(saturate(select((_992 <= 0.0f), _992, ((1.0f - exp2(log2(exp2((_992 / _968) * -1.4426950216293335f)))) * _968)) / _968));
            _1061 = (exp2(_1048 * g_vTonemapCrosstalk.x) * (1.0f - _1041)) + _1041;
            _1062 = (exp2(_1048 * g_vTonemapCrosstalk.y) * (1.0f - _1042)) + _1042;
            _1063 = (exp2(_1048 * g_vTonemapCrosstalk.z) * (1.0f - _1043)) + _1043;
            _1095 = (float((int)(((int)(uint)((int)(_1061 > 0.0f))) - ((int)(uint)((int)(_1061 < 0.0f))))) * _988) * exp2(log2(abs(_1061)) * g_vTonemapCrosstalkSaturation.x);
            _1097 = (float((int)(((int)(uint)((int)(_1062 > 0.0f))) - ((int)(uint)((int)(_1062 < 0.0f))))) * _988) * exp2(log2(abs(_1062)) * g_vTonemapCrosstalkSaturation.y);
            _1099 = (float((int)(((int)(uint)((int)(_1063 > 0.0f))) - ((int)(uint)((int)(_1063 < 0.0f))))) * _988) * exp2(log2(abs(_1063)) * g_vTonemapCrosstalkSaturation.z);
            _1100 = dot(float3(_1095, _1097, _1099), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            _1113 = select((_1100 <= 0.0f), _1100, ((1.0f - exp2(log2(exp2((_1100 / _968) * -1.4426950216293335f)))) * _968)) * select((!(_1100 == 0.0f)), (1.0f / _1100), 0.0f);
            _1118 = (_1113 * _1095);
            _1119 = (_1113 * _1097);
            _1120 = (_1113 * _1099);
          }
        }
      }
      _1129 = (_1118 * g_fTonemapBrightness);
      _1130 = (_1119 * g_fTonemapBrightness);
      _1131 = (_1120 * g_fTonemapBrightness);
    } while (false);
  } else {
    _1129 = (_442 * _160);
    _1130 = (_443 * _160);
    _1131 = (_444 * _160);
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color = ApplyFilmGrainDirect(float3(_1129, _1130, _1131), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _160, g_vInvOutputRes);
    _1179 = grain_color.x;
    _1180 = grain_color.y;
    _1181 = grain_color.z;
#else
    _1143 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
    _1153 = _1129 / _160;
    _1154 = _1130 / _160;
    _1155 = _1131 / _160;
    _1159 = 1.0f - sqrt(max(dot(float3(_1153, _1154, _1155), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
    _1165 = g_fFilmGrainIntensity * (_160 * 5.0f);
    _1179 = ((((_1165 * ((_1143.x * 2.0f) + -1.0f)) * saturate(_1153)) * _1159) + _1129);
    _1180 = ((((_1165 * ((_1143.y * 2.0f) + -1.0f)) * _1159) * saturate(_1154)) + _1130);
    _1181 = ((((_1165 * ((_1143.z * 2.0f) + -1.0f)) * _1159) * saturate(_1155)) + _1131);
#endif
  } else {
    _1179 = _1129;
    _1180 = _1130;
    _1181 = _1131;
  }
  if (!(_87)) {
    _1185 = (uint)(int(SV_Position.x)) + (uint)(-96);
    _1186 = (uint)(int(SV_Position.y)) + (uint)(-48);
    uint2 _1187;
    g_tBaseColorCorrectionMap.GetDimensions(_1187.x, _1187.y);
    if (((int)_1186 < (int)int(float((int)((int)(_1187.y))))) && (((int)(_1186 | _1185) > (int)-1) && ((int)_1185 < (int)int(float((int)((int)(_1187.x))))))) {
      _1201 = g_tBaseColorCorrectionMap.Load(int3(_1185, _1186, 0));
      if (!(_225)) {
        _1207 = mad(0.21580375730991364f, _1201.z, mad(0.3963377773761749f, _1201.y, _1201.x));
        _1209 = mad(-0.0638541728258133f, _1201.z, mad(-0.10556134581565857f, _1201.y, _1201.x));
        _1211 = mad(-1.2914855480194092f, _1201.z, mad(-0.08948417752981186f, _1201.y, _1201.x));
        _1215 = (_1207 * _1207) * _1207;
        _1216 = (_1209 * _1209) * _1209;
        _1217 = (_1211 * _1211) * _1211;
        _1260 = mad(0.23096993565559387f, _1217, mad(-3.307711601257324f, _1216, (_1215 * 4.076741695404053f)));
        _1261 = mad(-0.34131938219070435f, _1217, mad(2.609757423400879f, _1216, (_1215 * -1.2684379816055298f)));
        _1262 = mad(1.7076146602630615f, _1217, mad(-0.7034186124801636f, _1216, (_1215 * -0.004196086432784796f)));
      } else {
        do {
          [branch] if (!(_1201.x <= 0.040449999272823334f)) {
            _1238 = exp2(log2((_1201.x + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
          }
          else {
            _1238 = (_1201.x * 0.07739938050508499f);
          }
          do {
            [branch] if (!(_1201.y <= 0.040449999272823334f)) {
              _1249 = exp2(log2((_1201.y + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
            }
            else {
              _1249 = (_1201.y * 0.07739938050508499f);
            }
            [branch] if (!(_1201.z <= 0.040449999272823334f)) {
              _1260 = _1238;
              _1261 = _1249;
              _1262 = exp2(log2((_1201.z + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
            }
            else {
              _1260 = _1238;
              _1261 = _1249;
              _1262 = (_1201.z * 0.07739938050508499f);
            }
          } while (false);
        } while (false);
      }
    } else {
      _1260 = _1179;
      _1261 = _1180;
      _1262 = _1181;
    }
  } else {
    _1260 = _1179;
    _1261 = _1180;
    _1262 = _1181;
  }
  if (!(g_bDebugValidateOutputRange == 0)) {
    _1268 = mad(0.043306104838848114f, _1262, mad(0.329291969537735f, _1261, (_1260 * 0.6274019479751587f)));
    _1271 = mad(0.0113602289929986f, _1262, mad(0.9195442795753479f, _1261, (_1260 * 0.06909549236297607f)));
    _1274 = mad(0.895578145980835f, _1262, mad(0.08802816271781921f, _1261, (_1260 * 0.016393709927797318f)));
    _1278 = max(1.0f, (g_fMaxOutputNits * 0.012500000186264515f));
    do {
      _1291 = true;
      if (!(((_1268 < 0.0f) || (_1271 < 0.0f)) || (_1274 < 0.0f))) {
        _1291 = ((_1274 > _1278) || ((_1268 > _1278) || (_1271 > _1278)));
      }
      if (_1291) {
        _1297 = float((int)(int(g_fRealTime * 15.0f)));
        _1307 = select((((((int)((uint)(int(SV_Position.y - _1297)) / 5u)) ^ ((int)((uint)(int(SV_Position.x - _1297)) / 5u))) & 1) == 0), 1.0f, 0.0f);
        _1312 = (_1307 * _1260);
        _1313 = (_1307 * _1261);
        _1314 = (_1307 * _1262);
      } else {
        _1312 = _1260;
        _1313 = _1261;
        _1314 = _1262;
      }
    } while (false);
  } else {
    _1312 = _1260;
    _1313 = _1261;
    _1314 = _1262;
  }
  if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
    _1320 = (g_bHDR == 0);
    do {
      _1347 = _1312;
      _1348 = _1313;
      _1349 = _1314;
      if (!(_1320 || (g_bHDR_scRGB == 0))) {
        _1334 = max(mad(0.043306104838848114f, _1314, mad(0.329291969537735f, _1313, (_1312 * 0.6274019479751587f))), 0.0f);
        _1335 = max(mad(0.0113602289929986f, _1314, mad(0.9195442795753479f, _1313, (_1312 * 0.06909549236297607f))), 0.0f);
        _1336 = max(mad(0.895578145980835f, _1314, mad(0.08802816271781921f, _1313, (_1312 * 0.016393709927797318f))), 0.0f);
        _1347 = mad(-0.07283977419137955f, _1336, mad(-0.5876564383506775f, _1335, (_1334 * 1.6604962348937988f)));
        _1348 = mad(-0.008348013274371624f, _1336, mad(1.1328951120376587f, _1335, (_1334 * -0.1245470941066742f)));
        _1349 = mad(1.118751049041748f, _1336, mad(-0.10059737414121628f, _1335, (_1334 * -0.018153680488467216f)));
      }
      if ((g_bHDR_scRGB == 0) && (!_1320)) {
        _1365 = mad(0.043306104838848114f, _1349, mad(0.329291969537735f, _1348, (_1347 * 0.6274019479751587f)));
        _1366 = mad(0.0113602289929986f, _1349, mad(0.9195442795753479f, _1348, (_1347 * 0.06909549236297607f)));
        _1367 = mad(0.895578145980835f, _1349, mad(0.08802816271781921f, _1348, (_1347 * 0.016393709927797318f)));
      } else {
        _1365 = _1347;
        _1366 = _1348;
        _1367 = _1349;
      }
    } while (false);
  } else {
    _1365 = _1312;
    _1366 = _1313;
    _1367 = _1314;
  }
  SV_Target.x = _1365;
  SV_Target.y = _1366;
  SV_Target.z = _1367;
  SV_Target.w = 1.0f;
  return SV_Target;
}

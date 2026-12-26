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
  float _82;
  float _83;
  float _84;
  float _85;
  int _86;
  float _88;
  float _89;
  float _90;
  float _91;
  int _92;
  float _130;
  float _148;
  float _149;
  float _150;
  float _151;
  float _170;
  float _171;
  float _172;
  float _232;
  float _233;
  float _234;
  float _247;
  float _267;
  float _268;
  float _269;
  float _307;
  float _308;
  float _309;
  float _529;
  float _530;
  float _531;
  float _628;
  float _649;
  float _673;
  float _694;
  float _718;
  float _807;
  float _808;
  float _809;
  float _858;
  float _859;
  float _860;
  float _945;
  float _956;
  float _967;
  float _1009;
  float _1020;
  float _1031;
  float _1044;
  float _1045;
  float _1046;
  float _1205;
  float _1206;
  float _1207;
  float _1216;
  float _1217;
  float _1218;
  float _1266;
  float _1267;
  float _1268;
  float _1325;
  float _1336;
  float _1347;
  float _1348;
  float _1349;
  bool _1378;
  float _1399;
  float _1400;
  float _1401;
  float _1434;
  float _1435;
  float _1436;
  float _1452;
  float _1453;
  float _1454;
  float _44;
  float _48;
  float _49;
  float _53;
  float _57;
  float _69;
  float _70;
  float _95;
  float _96;
  float _104;
  float _105;
  float _110;
  float _115;
  float _116;
  float _117;
  float _118;
  float _123;
  float _124;
  float4 _136;
  int _152;
  int _155;
  float4 _165;
  bool _174;
  uint _178;
  uint _179;
  float _187;
  float _189;
  float _190;
  float _211;
  float _212;
  float _213;
  float _215;
  float _220;
  float _224;
  bool _237;
  bool _239;
  float _271;
  float _275;
  float _276;
  float _277;
  float _278;
  float _287;
  float _288;
  float _302;
  bool _312;
  float _328;
  float _329;
  float _330;
  float _358;
  float _359;
  float _360;
  int _364;
  int _365;
  int _366;
  float _370;
  float _371;
  float _372;
  int _377;
  int _382;
  int _387;
  bool _388;
  bool _389;
  bool _390;
  float4 _408;
  float4 _423;
  float4 _438;
  float4 _453;
  float _460;
  float _467;
  float _471;
  float _472;
  float _476;
  float _480;
  float _489;
  float _492;
  float _495;
  float _497;
  float _499;
  float _501;
  float _505;
  float _506;
  float _507;
  float _510;
  float _513;
  float _516;
  float _518;
  float _562;
  float _563;
  float _564;
  float _586;
  float _587;
  float _588;
  float _598;
  float _599;
  float _600;
  bool _601;
  float _604;
  float _636;
  bool _650;
  float _652;
  float _681;
  bool _695;
  float _697;
  float _726;
  float _743;
  float _744;
  float _745;
  bool _746;
  float _753;
  bool _766;
  float _773;
  bool _786;
  float _793;
  float _828;
  float _829;
  float _830;
  float _845;
  float _846;
  float _847;
  float _848;
  float _853;
  float _866;
  float _868;
  float _874;
  float _882;
  float _896;
  float _897;
  float _898;
  float _903;
  float _931;
  float _932;
  float _933;
  float _974;
  float _976;
  float _977;
  float _978;
  float _980;
  float4 _982;
  float4 _986;
  float _996;
  float _997;
  float _998;
  float _1033;
  float _1055;
  float _1060;
  float _1062;
  float _1063;
  float _1064;
  float _1065;
  float _1075;
  float _1079;
  float _1128;
  float _1129;
  float _1130;
  float _1135;
  float _1148;
  float _1149;
  float _1150;
  float _1182;
  float _1184;
  float _1186;
  float _1187;
  float _1200;
  float4 _1230;
  float _1240;
  float _1241;
  float _1242;
  float _1246;
  float _1252;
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
  float _1355;
  float _1358;
  float _1361;
  float _1365;
  float _1384;
  float _1394;
  bool _1407;
  float _1421;
  float _1422;
  float _1423;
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
  _82 = 0.0f;
  _83 = 0.0f;
  _84 = 0.0f;
  _85 = 0.0f;
  _86 = -1;
  bool _loop_break_0 = false;
  while (true) {
    _88 = _82;
    _89 = _83;
    _90 = _84;
    _91 = _85;
    _92 = -1;
    bool _loop_break_1 = false;
    while (true) {
      _95 = (floor(_69 * g_vSourceRes.x) + 0.5f) + float((int)(_92));
      _96 = (floor(_70 * g_vSourceRes.y) + 0.5f) + float((int)(_86));
      _104 = (_69 - (_95 / g_vSourceRes.x)) * g_vSourceRes.x;
      _105 = (_70 - (_96 / g_vSourceRes.y)) * g_vSourceRes.y;
      _110 = sqrt((_105 * _105) + (_104 * _104)) * g_fLensDistortionJincSize;
      if (!(_110 > 1.2196699380874634f)) {
        _115 = 0.652899980545044f - (_110 * 1.0068999528884888f);
        _116 = (_110 * 0.59170001745224f) + 0.8378999829292297f;
        _117 = _115 * _115;
        _118 = _116 * _116;
        _123 = mad(-0.5547999739646912f, _118, (_117 * 0.5823000073432922f)) + 0.15240000188350677f;
        _124 = mad(0.4828000068664551f, _118, (_117 * -0.47380000352859497f)) + -0.22939999401569366f;
        _130 = (dot(float2((_123 * _123), (_124 * _124)), float2(-0.7231000065803528f, -0.44690001010894775f)) + 0.9991000294685364f);
      } else {
        _130 = 0.0f;
      }
      if (abs(_130) > 0.0f) {
        _136 = g_tSource.Load(int3((int)(uint(_95)), (int)(uint(_96)), 0));
        _148 = ((_136.x * _130) + _88);
        _149 = ((_136.y * _130) + _89);
        _150 = ((_136.z * _130) + _90);
        _151 = (_130 + _91);
      } else {
        _148 = _88;
        _149 = _89;
        _150 = _90;
        _151 = _91;
      }
      _152 = _92 + 1;
      if (!(_152 == 2)) {
        _88 = _148;
        _89 = _149;
        _90 = _150;
        _91 = _151;
        _92 = _152;
        continue;
      }
      _155 = _86 + 1;
      if (!(_155 == 2)) {
        _82 = _148;
        _83 = _149;
        _84 = _150;
        _85 = _151;
        _86 = _155;
        _loop_break_0 = true;
        break;
      }
      if (!(g_bDebugReferenceImage == 0)) {
        _165 = g_tSourceReferenceImage.Sample(g_sLinearClamp_internal, float2(_21, _22));
        _170 = _165.x;
        _171 = _165.y;
        _172 = _165.z;
      } else {
        _170 = (_148 / _151);
        _171 = (_149 / _151);
        _172 = (_150 / _151);
      }
      _174 = (g_bDebugLUT == 0);
      if (!(_174)) {
        _178 = (uint)(int(SV_Position.x)) + (uint)(-96);
        _179 = (uint)(int(SV_Position.y)) + (uint)(-112);
        if (((int)_179 < (int)300) && (((int)_178 < (int)500) && ((int)(_179 | _178) > (int)-1))) {
          _187 = float((int)(_178));
          _189 = _187 * 0.0020000000949949026f;
          _190 = float((int)(_179)) * 0.005333333276212215f;
          _211 = saturate(2.0f - (abs(frac(_190) + -0.5f) * 6.0f)) * 2.0f;
          _212 = saturate(2.0f - (abs(frac(_190 + 0.3333333432674408f) + -0.5f) * 6.0f)) * 2.0f;
          _213 = saturate(2.0f - (abs(frac(_190 + -0.3333333432674408f) + -0.5f) * 6.0f)) * 2.0f;
          _215 = g_bBrightness[0];
          _220 = _189 * _189;
          _224 = ((_187 * 0.25f) * (_220 * _220)) * (_215 / exp2(g_fExposureCompensationInEV100));
          _232 = ((_211 * _211) * _224);
          _233 = ((_212 * _212) * _224);
          _234 = ((_213 * _213) * _224);
        } else {
          _232 = _170;
          _233 = _171;
          _234 = _172;
        }
      } else {
        _232 = _170;
        _233 = _171;
        _234 = _172;
      }
      _237 = (g_bPostProcessApplyTonemap == 0);
      _239 = (g_bPostProcessApplyColorGrade != 0);
      if (!(_237)) {
        _247 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
      } else {
        _247 = 1.0f;
      }
      if (_239) {
        _267 = max(_232, 0.0f);
        _268 = max(_233, 0.0f);
        _269 = max(_234, 0.0f);
      } else {
        _267 = _232;
        _268 = _233;
        _269 = _234;
      }
      _271 = g_bBrightness[1];
      _275 = exp2(g_fExposureCompensationInEV100) * _271;
      _276 = _275 * _267;
      _277 = _275 * _268;
      _278 = _275 * _269;
      if (!(g_bApplyVignette == 0)) {
        _287 = ((((g_vOverriddenAspectRatioUVScale.x * _21) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
        _288 = (((g_vOverriddenAspectRatioUVScale.y * _22) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
        _302 = saturate(exp2(log2(saturate(1.0f - sqrt((_287 * _287) + (_288 * _288))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
        _307 = (_302 * _276);
        _308 = (_302 * _277);
        _309 = (_302 * _278);
      } else {
        _307 = _276;
        _308 = _277;
        _309 = _278;
      }
      _312 = (g_bEnableHDRLUT == 0);
      if (!(_312 || (!_239))) {
        _328 = exp2(log2(saturate(_307 * 0.00800000037997961f)) * 0.1593017578125f);
        _329 = exp2(log2(saturate(_308 * 0.00800000037997961f)) * 0.1593017578125f);
        _330 = exp2(log2(saturate(_309 * 0.00800000037997961f)) * 0.1593017578125f);
        _358 = saturate(exp2(log2(((_328 * 18.8515625f) + 0.8359375f) / ((_328 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
        _359 = saturate(exp2(log2(((_329 * 18.8515625f) + 0.8359375f) / ((_329 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
        _360 = saturate(exp2(log2(((_330 * 18.8515625f) + 0.8359375f) / ((_330 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
        _364 = int(floor(_358));
        _365 = int(floor(_359));
        _366 = int(floor(_360));
        _370 = _358 - float((int)(_364));
        _371 = _359 - float((int)(_365));
        _372 = _360 - float((int)(_366));
        _377 = ((int)(uint)((int)(_372 > _370))) + ((int)(uint)((int)(_371 > _370)));
        _382 = ((int)(uint)((int)(_372 > _371))) + ((int)(uint)((int)(_370 >= _371)));
        _387 = ((int)(uint)((int)(_370 >= _372))) + ((int)(uint)((int)(_371 >= _372)));
        _388 = (_377 == 0);
        _389 = (_382 == 0);
        _390 = (_387 == 0);
        _408 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_366), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_364), (int)(0))), (int)(47))), min((int)(max((int)(_365), (int)(0))), (int)(47)), 0));
        _423 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_390))) + _366))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_388))) + _364))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_389))) + _365))), (int)(0))), (int)(47)), 0));
        _438 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_387 < (uint)2)))) + _366))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_377 < (uint)2)))) + _364))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_382 < (uint)2)))) + _365))), (int)(0))), (int)(47)), 0));
        _453 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_366 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_364 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_365 + 1u))), (int)(0))), (int)(47)), 0));
        _460 = dot(float3(_370, _371, _372), float3(((float)((bool)_388)), ((float)((bool)_389)), ((float)((bool)_390))));
        _467 = dot(float3(_370, _371, _372), float3(((float)((bool)(uint)(_377 == 2))), ((float)((bool)(uint)(_382 == 2))), ((float)((bool)(uint)(_387 == 2)))));
        _471 = (((_371 + _370) + _372) - _460) - _467;
        _472 = 1.0f - _460;
        _476 = _460 - _471;
        _480 = _471 - _467;
        _489 = (((_467 * _453.x) + (_472 * _408.x)) + (_476 * _423.x)) + (_480 * _438.x);
        _492 = (((_467 * _453.y) + (_472 * _408.y)) + (_476 * _423.y)) + (_480 * _438.y);
        _495 = (((_467 * _453.z) + (_472 * _408.z)) + (_476 * _423.z)) + (_480 * _438.z);
        _497 = mad(0.21580375730991364f, _495, mad(0.3963377773761749f, _492, _489));
        _499 = mad(-0.0638541728258133f, _495, mad(-0.10556134581565857f, _492, _489));
        _501 = mad(-1.2914855480194092f, _495, mad(-0.08948417752981186f, _492, _489));
        _505 = (_497 * _497) * _497;
        _506 = (_499 * _499) * _499;
        _507 = (_501 * _501) * _501;
        _510 = mad(0.23096993565559387f, _507, mad(-3.307711601257324f, _506, (_505 * 4.076741695404053f)));
        _513 = mad(-0.34131938219070435f, _507, mad(2.609757423400879f, _506, (_505 * -1.2684379816055298f)));
        _516 = mad(1.7076146602630615f, _507, mad(-0.7034186124801636f, _506, (_505 * -0.004196086432784796f)));
        _518 = dot(float3(_510, _513, _516), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
        _529 = (lerp(_518, _510, g_fTonemapSaturation));
        _530 = (lerp(_518, _513, g_fTonemapSaturation));
        _531 = (lerp(_518, _516, g_fTonemapSaturation));
      } else {
        _529 = _307;
        _530 = _308;
        _531 = _309;
      }
      if (!(_237)) {
        do {
          _1205 = _529;
          _1206 = _530;
          _1207 = _531;
          if (!(g_iTonemapper == 0)) {
            if (g_iTonemapper == 2) {
#if 1
              float3 agx_color = ApplyRemedyAgX(
                  _529, _530, _531, _247,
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
              _1205 = agx_color.x;
              _1206 = agx_color.y;
              _1207 = agx_color.z;
#else
              _562 = max(_529, 0.0f);
              _563 = max(_530, 0.0f);
              _564 = max(_531, 0.0f);
              _586 = (log2(max(mad(g_vAgxInsetRow0.z, _564, mad(g_vAgxInsetRow0.y, _563, (_562 * g_vAgxInsetRow0.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
              _587 = (log2(max(mad(g_vAgxInsetRow1.z, _564, mad(g_vAgxInsetRow1.y, _563, (_562 * g_vAgxInsetRow1.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
              _588 = (log2(max(mad(g_vAgxInsetRow2.z, _564, mad(g_vAgxInsetRow2.y, _563, (_562 * g_vAgxInsetRow2.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
              do {
                if (g_fAgxHDRRatio > 1.0f) {
                  _598 = max(_586, 0.0f);
                  _599 = max(_587, 0.0f);
                  _600 = max(_588, 0.0f);
                  _601 = (_598 >= 0.6060606241226196f);
                  _604 = (_598 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_601) {
                      _628 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _604)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _604)) + -1.0f));
                    } else {
                      _628 = ((0.6060606241226196f - _598) * g_fAgxSlopeOverToeScale);
                    }
                    _636 = _628 / exp2(log2(exp2(log2(_628) * select(_601, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_601, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_601) {
                        _649 = exp2(log2((g_fAgxHDRShoulderRange * _636) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _649 = (0.4894371032714844f - (_636 * g_fAgxToeScale));
                      }
                      _650 = (_599 >= 0.6060606241226196f);
                      _652 = (_599 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_650) {
                          _673 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _652)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _652)) + -1.0f));
                        } else {
                          _673 = ((0.6060606241226196f - _599) * g_fAgxSlopeOverToeScale);
                        }
                        _681 = _673 / exp2(log2(exp2(log2(_673) * select(_650, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_650, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        do {
                          if (_650) {
                            _694 = exp2(log2((g_fAgxHDRShoulderRange * _681) + 0.18000000715255737f) * 0.4166666567325592f);
                          } else {
                            _694 = (0.4894371032714844f - (_681 * g_fAgxToeScale));
                          }
                          _695 = (_600 >= 0.6060606241226196f);
                          _697 = (_600 + -0.6060606241226196f) * g_fAgxEVRange;
                          do {
                            if (_695) {
                              _718 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _697)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _697)) + -1.0f));
                            } else {
                              _718 = ((0.6060606241226196f - _600) * g_fAgxSlopeOverToeScale);
                            }
                            _726 = _718 / exp2(log2(exp2(log2(_718) * select(_695, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_695, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                            if (_695) {
                              _807 = _649;
                              _808 = _694;
                              _809 = exp2(log2((g_fAgxHDRShoulderRange * _726) + 0.18000000715255737f) * 0.4166666567325592f);
                            } else {
                              _807 = _649;
                              _808 = _694;
                              _809 = (0.4894371032714844f - (_726 * g_fAgxToeScale));
                            }
                          } while (false);
                          if (_loop_break_1 && !_loop_break_0) break;
                        } while (false);
                        if (_loop_break_1 && !_loop_break_0) break;
                      } while (false);
                      if (_loop_break_1 && !_loop_break_0) break;
                    } while (false);
                    if (_loop_break_1 && !_loop_break_0) break;
                  } while (false);
                  if (_loop_break_1 && !_loop_break_0) break;
                } else {
                  _743 = saturate(_586);
                  _744 = saturate(_587);
                  _745 = saturate(_588);
                  _746 = (_743 >= 0.6060606241226196f);
                  _753 = abs(_743 + -0.6060606241226196f) * select(_746, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                  _766 = (_744 >= 0.6060606241226196f);
                  _773 = abs(_744 + -0.6060606241226196f) * select(_766, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                  _786 = (_745 >= 0.6060606241226196f);
                  _793 = abs(_745 + -0.6060606241226196f) * select(_786, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                  _807 = (((_753 / exp2(log2(exp2(log2(_753) * select(_746, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_746, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_746, g_fAgxShoulderScale, (-0.0f - select(_746, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                  _808 = (((_773 / exp2(log2(exp2(log2(_773) * select(_766, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_766, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_766, g_fAgxShoulderScale, (-0.0f - select(_766, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                  _809 = (((_793 / exp2(log2(exp2(log2(_793) * select(_786, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_786, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_786, g_fAgxShoulderScale, (-0.0f - select(_786, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                }
                _828 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _809, mad(g_vAgxOutsetRow0.y, _808, (_807 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
                _829 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _809, mad(g_vAgxOutsetRow1.y, _808, (_807 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
                _830 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _809, mad(g_vAgxOutsetRow2.y, _808, (_807 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
                _1205 = (mad(-0.07283977419137955f, _830, mad(-0.5876564383506775f, _829, (_828 * 1.6604962348937988f))) * _247);
                _1206 = (mad(-0.008348013274371624f, _830, mad(1.1328951120376587f, _829, (_828 * -0.1245470941066742f))) * _247);
                _1207 = (mad(1.118751049041748f, _830, mad(-0.10059737414121628f, _829, (_828 * -0.018153680488467216f))) * _247);
              } while (false);
              if (_loop_break_1 && !_loop_break_0) break;
#endif
              if (_loop_break_1 && !_loop_break_0) break;
            } else {
              if (_312) {
                _845 = max(_529, 0.0f);
                _846 = max(_530, 0.0f);
                _847 = max(_531, 0.0f);
                _848 = dot(float3(_845, _846, _847), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                do {
                  _858 = _845;
                  _859 = _846;
                  _860 = _847;
                  if (!(_848 == 0.0f)) {
                    _853 = max(dot(float3(_529, _530, _531), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _848;
                    _858 = (_853 * _845);
                    _859 = (_853 * _846);
                    _860 = (_853 * _847);
                  }
                  _866 = max(max(_858, max(_859, _860)), 0.0f);
                  _868 = 1.0f / max(_866, 1.1754943508222875e-38f);
                  _874 = (pow(_866, g_vTonemapGTParams.x));
                  _882 = _874 / (((pow(_874, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
                  _896 = exp2(log2(_868 * _858) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
                  _897 = exp2(log2(_868 * _859) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
                  _898 = exp2(log2(_868 * _860) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
                  _903 = log2(_882);
                  _931 = saturate(exp2(log2((exp2(_903 * g_vTonemapCrosstalk.x) * (1.0f - _896)) + _896) * g_vTonemapCrosstalkSaturation.x) * _882);
                  _932 = saturate(exp2(log2((exp2(_903 * g_vTonemapCrosstalk.y) * (1.0f - _897)) + _897) * g_vTonemapCrosstalkSaturation.y) * _882);
                  _933 = saturate(exp2(log2((exp2(_903 * g_vTonemapCrosstalk.z) * (1.0f - _898)) + _898) * g_vTonemapCrosstalkSaturation.z) * _882);
                  do {
                    _1044 = _931;
                    _1045 = _932;
                    _1046 = _933;
                    if (_239) {
                      do {
                        [branch] if (!(_931 <= 0.0031308000907301903f)) {
                          _945 = (((pow(_931, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _945 = (_931 * 12.920000076293945f);
                        }
                        do {
                          [branch] if (!(_932 <= 0.0031308000907301903f)) {
                            _956 = (((pow(_932, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                          }
                          else {
                            _956 = (_932 * 12.920000076293945f);
                          }
                          do {
                            [branch] if (!(_933 <= 0.0031308000907301903f)) {
                              _967 = (((pow(_933, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                            }
                            else {
                              _967 = (_933 * 12.920000076293945f);
                            }
                            _974 = (saturate(_956) * 0.96875f) + 0.015625f;
                            _976 = max((saturate(_967) * 31.0f), 0.0f);
                            _977 = floor(_976);
                            _978 = _976 - _977;
                            _980 = (((saturate(_945) * 0.96875f) + 0.015625f) + _977) * 0.03125f;
                            _982 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_980, _974), 0.0f);
                            _986 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_980 + 0.03125f), _974), 0.0f);
                            _996 = ((_986.x - _982.x) * _978) + _982.x;
                            _997 = ((_986.y - _982.y) * _978) + _982.y;
                            _998 = ((_986.z - _982.z) * _978) + _982.z;
                            do {
                              [branch] if (!(_996 <= 0.040449999272823334f)) {
                                _1009 = exp2(log2((_996 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _1009 = (_996 * 0.07739938050508499f);
                              }
                              do {
                                [branch] if (!(_997 <= 0.040449999272823334f)) {
                                  _1020 = exp2(log2((_997 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                                }
                                else {
                                  _1020 = (_997 * 0.07739938050508499f);
                                }
                                do {
                                  [branch] if (!(_998 <= 0.040449999272823334f)) {
                                    _1031 = exp2(log2((_998 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                                  }
                                  else {
                                    _1031 = (_998 * 0.07739938050508499f);
                                  }
                                  _1033 = dot(float3(_1009, _1020, _1031), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                                  _1044 = (lerp(_1033, _1009, g_fTonemapSaturation));
                                  _1045 = (lerp(_1033, _1020, g_fTonemapSaturation));
                                  _1046 = (lerp(_1033, _1031, g_fTonemapSaturation));
                                } while (false);
                                if (_loop_break_1 && !_loop_break_0) break;
                              } while (false);
                              if (_loop_break_1 && !_loop_break_0) break;
                            } while (false);
                            if (_loop_break_1 && !_loop_break_0) break;
                          } while (false);
                          if (_loop_break_1 && !_loop_break_0) break;
                        } while (false);
                        if (_loop_break_1 && !_loop_break_0) break;
                      } while (false);
                      if (_loop_break_1 && !_loop_break_0) break;
                    }
                    _1205 = (_1044 * _247);
                    _1206 = (_1045 * _247);
                    _1207 = (_1046 * _247);
                  } while (false);
                  if (_loop_break_1 && !_loop_break_0) break;
                } while (false);
                if (_loop_break_1 && !_loop_break_0) break;
              } else {
                _1055 = g_fMaxOutputNits * 0.012500000186264515f;
                _1060 = max(abs(_529), max(abs(_530), abs(_531)));
                _1062 = 1.0f / max(_1060, 1.1754943508222875e-38f);
                _1063 = _1062 * _529;
                _1064 = _1062 * _530;
                _1065 = _1062 * _531;
                _1075 = (_247 * 0.18000000715255737f) * exp2(log2((pow(_1060, g_vTonemapGTParams.x)) * 5.55555534362793f) * (1.0f / g_vTonemapGTParams.x));
                _1079 = dot(float3((_1075 * _1063), (_1075 * _1064), (_1075 * _1065)), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                _1128 = exp2(log2(abs(_1063)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x)) * float((int)(((int)(uint)((int)(_1063 > 0.0f))) - ((int)(uint)((int)(_1063 < 0.0f)))));
                _1129 = exp2(log2(abs(_1064)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y)) * float((int)(((int)(uint)((int)(_1064 > 0.0f))) - ((int)(uint)((int)(_1064 < 0.0f)))));
                _1130 = exp2(log2(abs(_1065)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z)) * float((int)(((int)(uint)((int)(_1065 > 0.0f))) - ((int)(uint)((int)(_1065 < 0.0f)))));
                _1135 = log2(saturate(select((_1079 <= 0.0f), _1079, ((1.0f - exp2(log2(exp2((_1079 / _1055) * -1.4426950216293335f)))) * _1055)) / _1055));
                _1148 = (exp2(_1135 * g_vTonemapCrosstalk.x) * (1.0f - _1128)) + _1128;
                _1149 = (exp2(_1135 * g_vTonemapCrosstalk.y) * (1.0f - _1129)) + _1129;
                _1150 = (exp2(_1135 * g_vTonemapCrosstalk.z) * (1.0f - _1130)) + _1130;
                _1182 = (float((int)(((int)(uint)((int)(_1148 > 0.0f))) - ((int)(uint)((int)(_1148 < 0.0f))))) * _1075) * exp2(log2(abs(_1148)) * g_vTonemapCrosstalkSaturation.x);
                _1184 = (float((int)(((int)(uint)((int)(_1149 > 0.0f))) - ((int)(uint)((int)(_1149 < 0.0f))))) * _1075) * exp2(log2(abs(_1149)) * g_vTonemapCrosstalkSaturation.y);
                _1186 = (float((int)(((int)(uint)((int)(_1150 > 0.0f))) - ((int)(uint)((int)(_1150 < 0.0f))))) * _1075) * exp2(log2(abs(_1150)) * g_vTonemapCrosstalkSaturation.z);
                _1187 = dot(float3(_1182, _1184, _1186), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                _1200 = select((_1187 <= 0.0f), _1187, ((1.0f - exp2(log2(exp2((_1187 / _1055) * -1.4426950216293335f)))) * _1055)) * select((!(_1187 == 0.0f)), (1.0f / _1187), 0.0f);
                _1205 = (_1200 * _1182);
                _1206 = (_1200 * _1184);
                _1207 = (_1200 * _1186);
              }
            }
          }
          _1216 = (_1205 * g_fTonemapBrightness);
          _1217 = (_1206 * g_fTonemapBrightness);
          _1218 = (_1207 * g_fTonemapBrightness);
        } while (false);
        if (_loop_break_1 && !_loop_break_0) {
          _loop_break_1 = false;
          continue;
        }
      } else {
        _1216 = (_529 * _247);
        _1217 = (_530 * _247);
        _1218 = (_531 * _247);
      }
      if (!(g_bApplyFilmGrain == 0)) {
#if 1
        float3 grain_color = ApplyFilmGrainDirect(float3(_1216, _1217, _1218), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _247, g_vInvOutputRes);
        _1266 = grain_color.x;
        _1267 = grain_color.y;
        _1268 = grain_color.z;
#else
        _1230 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
        _1240 = _1216 / _247;
        _1241 = _1217 / _247;
        _1242 = _1218 / _247;
        _1246 = 1.0f - sqrt(max(dot(float3(_1240, _1241, _1242), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
        _1252 = g_fFilmGrainIntensity * (_247 * 5.0f);
        _1266 = ((((_1252 * ((_1230.x * 2.0f) + -1.0f)) * saturate(_1240)) * _1246) + _1216);
        _1267 = ((((_1252 * ((_1230.y * 2.0f) + -1.0f)) * _1246) * saturate(_1241)) + _1217);
        _1268 = ((((_1252 * ((_1230.z * 2.0f) + -1.0f)) * _1246) * saturate(_1242)) + _1218);
#endif
      } else {
        _1266 = _1216;
        _1267 = _1217;
        _1268 = _1218;
      }
      if (!(_174)) {
        _1272 = (uint)(int(SV_Position.x)) + (uint)(-96);
        _1273 = (uint)(int(SV_Position.y)) + (uint)(-48);
        uint2 _1274;
        g_tBaseColorCorrectionMap.GetDimensions(_1274.x, _1274.y);
        if (((int)_1273 < (int)int(float((int)((int)(_1274.y))))) && (((int)(_1273 | _1272) > (int)-1) && ((int)_1272 < (int)int(float((int)((int)(_1274.x))))))) {
          _1288 = g_tBaseColorCorrectionMap.Load(int3(_1272, _1273, 0));
          if (!(_312)) {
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
              if (_loop_break_1 && !_loop_break_0) break;
            } while (false);
            if (_loop_break_1 && !_loop_break_0) {
              _loop_break_1 = false;
              continue;
            }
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
        _1355 = mad(0.043306104838848114f, _1349, mad(0.329291969537735f, _1348, (_1347 * 0.6274019479751587f)));
        _1358 = mad(0.0113602289929986f, _1349, mad(0.9195442795753479f, _1348, (_1347 * 0.06909549236297607f)));
        _1361 = mad(0.895578145980835f, _1349, mad(0.08802816271781921f, _1348, (_1347 * 0.016393709927797318f)));
        _1365 = max(1.0f, (g_fMaxOutputNits * 0.012500000186264515f));
        do {
          _1378 = true;
          if (!(((_1355 < 0.0f) || (_1358 < 0.0f)) || (_1361 < 0.0f))) {
            _1378 = ((_1361 > _1365) || ((_1355 > _1365) || (_1358 > _1365)));
          }
          if (_1378) {
            _1384 = float((int)(int(g_fRealTime * 15.0f)));
            _1394 = select((((((int)((uint)(int(SV_Position.y - _1384)) / 5u)) ^ ((int)((uint)(int(SV_Position.x - _1384)) / 5u))) & 1) == 0), 1.0f, 0.0f);
            _1399 = (_1394 * _1347);
            _1400 = (_1394 * _1348);
            _1401 = (_1394 * _1349);
          } else {
            _1399 = _1347;
            _1400 = _1348;
            _1401 = _1349;
          }
        } while (false);
        if (_loop_break_1 && !_loop_break_0) {
          _loop_break_1 = false;
          continue;
        }
      } else {
        _1399 = _1347;
        _1400 = _1348;
        _1401 = _1349;
      }
      if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
        _1407 = (g_bHDR == 0);
        do {
          _1434 = _1399;
          _1435 = _1400;
          _1436 = _1401;
          if (!(_1407 || (g_bHDR_scRGB == 0))) {
            _1421 = max(mad(0.043306104838848114f, _1401, mad(0.329291969537735f, _1400, (_1399 * 0.6274019479751587f))), 0.0f);
            _1422 = max(mad(0.0113602289929986f, _1401, mad(0.9195442795753479f, _1400, (_1399 * 0.06909549236297607f))), 0.0f);
            _1423 = max(mad(0.895578145980835f, _1401, mad(0.08802816271781921f, _1400, (_1399 * 0.016393709927797318f))), 0.0f);
            _1434 = mad(-0.07283977419137955f, _1423, mad(-0.5876564383506775f, _1422, (_1421 * 1.6604962348937988f)));
            _1435 = mad(-0.008348013274371624f, _1423, mad(1.1328951120376587f, _1422, (_1421 * -0.1245470941066742f)));
            _1436 = mad(1.118751049041748f, _1423, mad(-0.10059737414121628f, _1422, (_1421 * -0.018153680488467216f)));
          }
          if ((g_bHDR_scRGB == 0) && (!_1407)) {
            _1452 = mad(0.043306104838848114f, _1436, mad(0.329291969537735f, _1435, (_1434 * 0.6274019479751587f)));
            _1453 = mad(0.0113602289929986f, _1436, mad(0.9195442795753479f, _1435, (_1434 * 0.06909549236297607f)));
            _1454 = mad(0.895578145980835f, _1436, mad(0.08802816271781921f, _1435, (_1434 * 0.016393709927797318f)));
          } else {
            _1452 = _1434;
            _1453 = _1435;
            _1454 = _1436;
          }
        } while (false);
        if (_loop_break_1 && !_loop_break_0) {
          _loop_break_1 = false;
          continue;
        }
      } else {
        _1452 = _1399;
        _1453 = _1400;
        _1454 = _1401;
      }
      SV_Target.x = _1452;
      SV_Target.y = _1453;
      SV_Target.z = _1454;
      SV_Target.w = 1.0f;
      break;
    }
    if (_loop_break_0) {
      _loop_break_0 = false;
      continue;
    }
    break;
  }
  return SV_Target;
}

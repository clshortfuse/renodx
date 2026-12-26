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
  float _248;
  float _268;
  float _269;
  float _270;
  float _308;
  float _309;
  float _310;
  float _530;
  float _531;
  float _532;
  float _629;
  float _650;
  float _674;
  float _695;
  float _719;
  float _808;
  float _809;
  float _810;
  float _855;
  float _856;
  float _857;
  float _943;
  float _954;
  float _965;
  float _1007;
  float _1018;
  float _1029;
  float _1042;
  float _1043;
  float _1044;
  float _1049;
  float _1050;
  float _1051;
  float _1060;
  float _1061;
  float _1062;
  float _1160;
  float _1161;
  float _1162;
  float _1219;
  float _1230;
  float _1241;
  float _1242;
  float _1243;
  bool _1263;
  float _1284;
  float _1285;
  float _1286;
  float _1319;
  float _1320;
  float _1321;
  float _1337;
  float _1338;
  float _1339;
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
  float _272;
  float _276;
  float _277;
  float _278;
  float _279;
  float _288;
  float _289;
  float _303;
  bool _313;
  float _329;
  float _330;
  float _331;
  float _359;
  float _360;
  float _361;
  int _365;
  int _366;
  int _367;
  float _371;
  float _372;
  float _373;
  int _378;
  int _383;
  int _388;
  bool _389;
  bool _390;
  bool _391;
  float4 _409;
  float4 _424;
  float4 _439;
  float4 _454;
  float _461;
  float _468;
  float _472;
  float _473;
  float _477;
  float _481;
  float _490;
  float _493;
  float _496;
  float _498;
  float _500;
  float _502;
  float _506;
  float _507;
  float _508;
  float _511;
  float _514;
  float _517;
  float _519;
  float _538;
  float _539;
  float _540;
  float _587;
  float _588;
  float _589;
  float _599;
  float _600;
  float _601;
  bool _602;
  float _605;
  float _637;
  bool _651;
  float _653;
  float _682;
  bool _696;
  float _698;
  float _727;
  float _744;
  float _745;
  float _746;
  bool _747;
  float _754;
  bool _767;
  float _774;
  bool _787;
  float _794;
  float _829;
  float _830;
  float _831;
  float _845;
  float _850;
  float _863;
  float _865;
  float _871;
  float _879;
  float _893;
  float _894;
  float _895;
  float _900;
  float _928;
  float _929;
  float _930;
  float _972;
  float _974;
  float _975;
  float _976;
  float _978;
  float4 _980;
  float4 _984;
  float _994;
  float _995;
  float _996;
  float _1031;
  float4 _1074;
  float _1081;
  float _1082;
  float _1083;
  float _1086;
  float _1087;
  float _1088;
  float _1092;
  float _1097;
  float _1111;
  float _1112;
  float _1113;
  float _1118;
  float _1119;
  float _1120;
  float _1121;
  float _1129;
  float _1136;
  float _1137;
  float _1138;
  float _1142;
  float _1149;
  uint _1166;
  uint _1167;
  uint2 _1168;
  float4 _1182;
  float _1188;
  float _1190;
  float _1192;
  float _1196;
  float _1197;
  float _1198;
  float _1250;
  float _1269;
  float _1279;
  bool _1292;
  float _1306;
  float _1307;
  float _1308;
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
      _237 = (g_bPostProcessApplyTonemap != 0);
      _239 = (g_bPostProcessApplyColorGrade != 0);
      if (!(g_bPostProcessApplyTonemap == 0)) {
        _248 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
      } else {
        _248 = 1.0f;
      }
      if (_239) {
        _268 = max(_232, 0.0f);
        _269 = max(_233, 0.0f);
        _270 = max(_234, 0.0f);
      } else {
        _268 = _232;
        _269 = _233;
        _270 = _234;
      }
      _272 = g_bBrightness[1];
      _276 = exp2(g_fExposureCompensationInEV100) * _272;
      _277 = _276 * _268;
      _278 = _276 * _269;
      _279 = _276 * _270;
      if (!(g_bApplyVignette == 0)) {
        _288 = ((((g_vOverriddenAspectRatioUVScale.x * _21) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
        _289 = (((g_vOverriddenAspectRatioUVScale.y * _22) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
        _303 = saturate(exp2(log2(saturate(1.0f - sqrt((_288 * _288) + (_289 * _289))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
        _308 = (_303 * _277);
        _309 = (_303 * _278);
        _310 = (_303 * _279);
      } else {
        _308 = _277;
        _309 = _278;
        _310 = _279;
      }
      _313 = (g_bEnableHDRLUT == 0);
      if (!(_313 || (!_239))) {
        _329 = exp2(log2(saturate(_308 * 0.00800000037997961f)) * 0.1593017578125f);
        _330 = exp2(log2(saturate(_309 * 0.00800000037997961f)) * 0.1593017578125f);
        _331 = exp2(log2(saturate(_310 * 0.00800000037997961f)) * 0.1593017578125f);
        _359 = saturate(exp2(log2(((_329 * 18.8515625f) + 0.8359375f) / ((_329 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
        _360 = saturate(exp2(log2(((_330 * 18.8515625f) + 0.8359375f) / ((_330 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
        _361 = saturate(exp2(log2(((_331 * 18.8515625f) + 0.8359375f) / ((_331 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
        _365 = int(floor(_359));
        _366 = int(floor(_360));
        _367 = int(floor(_361));
        _371 = _359 - float((int)(_365));
        _372 = _360 - float((int)(_366));
        _373 = _361 - float((int)(_367));
        _378 = ((int)(uint)((int)(_373 > _371))) + ((int)(uint)((int)(_372 > _371)));
        _383 = ((int)(uint)((int)(_373 > _372))) + ((int)(uint)((int)(_371 >= _372)));
        _388 = ((int)(uint)((int)(_371 >= _373))) + ((int)(uint)((int)(_372 >= _373)));
        _389 = (_378 == 0);
        _390 = (_383 == 0);
        _391 = (_388 == 0);
        _409 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_367), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_365), (int)(0))), (int)(47))), min((int)(max((int)(_366), (int)(0))), (int)(47)), 0));
        _424 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_391))) + _367))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_389))) + _365))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_390))) + _366))), (int)(0))), (int)(47)), 0));
        _439 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_388 < (uint)2)))) + _367))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_378 < (uint)2)))) + _365))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_383 < (uint)2)))) + _366))), (int)(0))), (int)(47)), 0));
        _454 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_367 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_365 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_366 + 1u))), (int)(0))), (int)(47)), 0));
        _461 = dot(float3(_371, _372, _373), float3(((float)((bool)_389)), ((float)((bool)_390)), ((float)((bool)_391))));
        _468 = dot(float3(_371, _372, _373), float3(((float)((bool)(uint)(_378 == 2))), ((float)((bool)(uint)(_383 == 2))), ((float)((bool)(uint)(_388 == 2)))));
        _472 = (((_372 + _371) + _373) - _461) - _468;
        _473 = 1.0f - _461;
        _477 = _461 - _472;
        _481 = _472 - _468;
        _490 = (((_468 * _454.x) + (_473 * _409.x)) + (_477 * _424.x)) + (_481 * _439.x);
        _493 = (((_468 * _454.y) + (_473 * _409.y)) + (_477 * _424.y)) + (_481 * _439.y);
        _496 = (((_468 * _454.z) + (_473 * _409.z)) + (_477 * _424.z)) + (_481 * _439.z);
        _498 = mad(0.21580375730991364f, _496, mad(0.3963377773761749f, _493, _490));
        _500 = mad(-0.0638541728258133f, _496, mad(-0.10556134581565857f, _493, _490));
        _502 = mad(-1.2914855480194092f, _496, mad(-0.08948417752981186f, _493, _490));
        _506 = (_498 * _498) * _498;
        _507 = (_500 * _500) * _500;
        _508 = (_502 * _502) * _502;
        _511 = mad(0.23096993565559387f, _508, mad(-3.307711601257324f, _507, (_506 * 4.076741695404053f)));
        _514 = mad(-0.34131938219070435f, _508, mad(2.609757423400879f, _507, (_506 * -1.2684379816055298f)));
        _517 = mad(1.7076146602630615f, _508, mad(-0.7034186124801636f, _507, (_506 * -0.004196086432784796f)));
        _519 = dot(float3(_511, _514, _517), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
        _530 = (lerp(_519, _511, g_fTonemapSaturation));
        _531 = (lerp(_519, _514, g_fTonemapSaturation));
        _532 = (lerp(_519, _517, g_fTonemapSaturation));
      } else {
        _530 = _308;
        _531 = _309;
        _532 = _310;
      }
      if (_237) {
        do {
          _1049 = _530;
          _1050 = _531;
          _1051 = _532;
          if (!(g_iTonemapper == 0)) {
            if (g_iTonemapper == 2) {
#if 1
              float3 agx_color = ApplyRemedyAgX(
                  _530, _531, _532, _248,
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
              _1049 = agx_color.x;
              _1050 = agx_color.y;
              _1051 = agx_color.z;
#else
              _538 = max(_530, 0.0f);
              _539 = max(_531, 0.0f);
              _540 = max(_532, 0.0f);
              _587 = (log2(max(mad(g_vAgxInsetRow0.z, _540, mad(g_vAgxInsetRow0.y, _539, (g_vAgxInsetRow0.x * _538))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
              _588 = (log2(max(mad(g_vAgxInsetRow1.z, _540, mad(g_vAgxInsetRow1.y, _539, (g_vAgxInsetRow1.x * _538))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
              _589 = (log2(max(mad(g_vAgxInsetRow2.z, _540, mad(g_vAgxInsetRow2.y, _539, (g_vAgxInsetRow2.x * _538))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
              do {
                if (g_fAgxHDRRatio > 1.0f) {
                  _599 = max(_587, 0.0f);
                  _600 = max(_588, 0.0f);
                  _601 = max(_589, 0.0f);
                  _602 = (_599 >= 0.6060606241226196f);
                  _605 = (_599 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_602) {
                      _629 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _605)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _605)) + -1.0f));
                    } else {
                      _629 = ((0.6060606241226196f - _599) * g_fAgxSlopeOverToeScale);
                    }
                    _637 = _629 / exp2(log2(exp2(log2(_629) * select(_602, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_602, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_602) {
                        _650 = exp2(log2((g_fAgxHDRShoulderRange * _637) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _650 = (0.4894371032714844f - (_637 * g_fAgxToeScale));
                      }
                      _651 = (_600 >= 0.6060606241226196f);
                      _653 = (_600 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_651) {
                          _674 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _653)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _653)) + -1.0f));
                        } else {
                          _674 = ((0.6060606241226196f - _600) * g_fAgxSlopeOverToeScale);
                        }
                        _682 = _674 / exp2(log2(exp2(log2(_674) * select(_651, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_651, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        do {
                          if (_651) {
                            _695 = exp2(log2((g_fAgxHDRShoulderRange * _682) + 0.18000000715255737f) * 0.4166666567325592f);
                          } else {
                            _695 = (0.4894371032714844f - (_682 * g_fAgxToeScale));
                          }
                          _696 = (_601 >= 0.6060606241226196f);
                          _698 = (_601 + -0.6060606241226196f) * g_fAgxEVRange;
                          do {
                            if (_696) {
                              _719 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _698)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _698)) + -1.0f));
                            } else {
                              _719 = ((0.6060606241226196f - _601) * g_fAgxSlopeOverToeScale);
                            }
                            _727 = _719 / exp2(log2(exp2(log2(_719) * select(_696, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_696, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                            if (_696) {
                              _808 = _650;
                              _809 = _695;
                              _810 = exp2(log2((g_fAgxHDRShoulderRange * _727) + 0.18000000715255737f) * 0.4166666567325592f);
                            } else {
                              _808 = _650;
                              _809 = _695;
                              _810 = (0.4894371032714844f - (_727 * g_fAgxToeScale));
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
                  _744 = saturate(_587);
                  _745 = saturate(_588);
                  _746 = saturate(_589);
                  _747 = (_744 >= 0.6060606241226196f);
                  _754 = abs(_744 + -0.6060606241226196f) * select(_747, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                  _767 = (_745 >= 0.6060606241226196f);
                  _774 = abs(_745 + -0.6060606241226196f) * select(_767, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                  _787 = (_746 >= 0.6060606241226196f);
                  _794 = abs(_746 + -0.6060606241226196f) * select(_787, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                  _808 = (((_754 / exp2(log2(exp2(log2(_754) * select(_747, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_747, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_747, g_fAgxShoulderScale, (-0.0f - select(_747, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                  _809 = (((_774 / exp2(log2(exp2(log2(_774) * select(_767, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_767, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_767, g_fAgxShoulderScale, (-0.0f - select(_767, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                  _810 = (((_794 / exp2(log2(exp2(log2(_794) * select(_787, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_787, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_787, g_fAgxShoulderScale, (-0.0f - select(_787, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                }
                _829 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _810, mad(g_vAgxOutsetRow0.y, _809, (_808 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
                _830 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _810, mad(g_vAgxOutsetRow1.y, _809, (_808 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
                _831 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _810, mad(g_vAgxOutsetRow2.y, _809, (_808 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
                _1049 = (mad(-0.07283977419137955f, _831, mad(-0.5876564383506775f, _830, (_829 * 1.6604962348937988f))) * _248);
                _1050 = (mad(-0.008348013274371624f, _831, mad(1.1328951120376587f, _830, (_829 * -0.1245470941066742f))) * _248);
                _1051 = (mad(1.118751049041748f, _831, mad(-0.10059737414121628f, _830, (_829 * -0.018153680488467216f))) * _248);
              } while (false);
              if (_loop_break_1 && !_loop_break_0) break;
#endif
              if (_loop_break_1 && !_loop_break_0) break;
            } else {
              _538 = max(_530, 0.0f);
              _539 = max(_531, 0.0f);
              _540 = max(_532, 0.0f);
              _845 = dot(float3(_538, _539, _540), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
              do {
                _855 = _538;
                _856 = _539;
                _857 = _540;
                if (!(_845 == 0.0f)) {
                  _850 = max(dot(float3(_530, _531, _532), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _845;
                  _855 = (_850 * _538);
                  _856 = (_850 * _539);
                  _857 = (_850 * _540);
                }
                _863 = max(max(_855, max(_856, _857)), 0.0f);
                _865 = 1.0f / max(_863, 1.1754943508222875e-38f);
                _871 = (pow(_863, g_vTonemapGTParams.x));
                _879 = _871 / (((pow(_871, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
                _893 = exp2(log2(_865 * _855) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
                _894 = exp2(log2(_865 * _856) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
                _895 = exp2(log2(_865 * _857) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
                _900 = log2(_879);
                _928 = saturate(exp2(log2((exp2(_900 * g_vTonemapCrosstalk.x) * (1.0f - _893)) + _893) * g_vTonemapCrosstalkSaturation.x) * _879);
                _929 = saturate(exp2(log2((exp2(_900 * g_vTonemapCrosstalk.y) * (1.0f - _894)) + _894) * g_vTonemapCrosstalkSaturation.y) * _879);
                _930 = saturate(exp2(log2((exp2(_900 * g_vTonemapCrosstalk.z) * (1.0f - _895)) + _895) * g_vTonemapCrosstalkSaturation.z) * _879);
                if (_313) {
                  do {
                    _1042 = _928;
                    _1043 = _929;
                    _1044 = _930;
                    if (_239) {
                      do {
                        [branch] if (!(_928 <= 0.0031308000907301903f)) {
                          _943 = (((pow(_928, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _943 = (_928 * 12.920000076293945f);
                        }
                        do {
                          [branch] if (!(_929 <= 0.0031308000907301903f)) {
                            _954 = (((pow(_929, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                          }
                          else {
                            _954 = (_929 * 12.920000076293945f);
                          }
                          do {
                            [branch] if (!(_930 <= 0.0031308000907301903f)) {
                              _965 = (((pow(_930, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                            }
                            else {
                              _965 = (_930 * 12.920000076293945f);
                            }
                            _972 = (saturate(_954) * 0.96875f) + 0.015625f;
                            _974 = max((saturate(_965) * 31.0f), 0.0f);
                            _975 = floor(_974);
                            _976 = _974 - _975;
                            _978 = (((saturate(_943) * 0.96875f) + 0.015625f) + _975) * 0.03125f;
                            _980 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_978, _972), 0.0f);
                            _984 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_978 + 0.03125f), _972), 0.0f);
                            _994 = ((_984.x - _980.x) * _976) + _980.x;
                            _995 = ((_984.y - _980.y) * _976) + _980.y;
                            _996 = ((_984.z - _980.z) * _976) + _980.z;
                            do {
                              [branch] if (!(_994 <= 0.040449999272823334f)) {
                                _1007 = exp2(log2((_994 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _1007 = (_994 * 0.07739938050508499f);
                              }
                              do {
                                [branch] if (!(_995 <= 0.040449999272823334f)) {
                                  _1018 = exp2(log2((_995 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                                }
                                else {
                                  _1018 = (_995 * 0.07739938050508499f);
                                }
                                do {
                                  [branch] if (!(_996 <= 0.040449999272823334f)) {
                                    _1029 = exp2(log2((_996 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                                  }
                                  else {
                                    _1029 = (_996 * 0.07739938050508499f);
                                  }
                                  _1031 = dot(float3(_1007, _1018, _1029), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                                  _1042 = (lerp(_1031, _1007, g_fTonemapSaturation));
                                  _1043 = (lerp(_1031, _1018, g_fTonemapSaturation));
                                  _1044 = (lerp(_1031, _1029, g_fTonemapSaturation));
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
                    _1049 = (_1042 * _248);
                    _1050 = (_1043 * _248);
                    _1051 = (_1044 * _248);
                  } while (false);
                  if (_loop_break_1 && !_loop_break_0) break;
                } else {
                  _1049 = _928;
                  _1050 = _929;
                  _1051 = _930;
                }
              } while (false);
              if (_loop_break_1 && !_loop_break_0) break;
            }
          }
          _1060 = (_1049 * g_fTonemapBrightness);
          _1061 = (_1050 * g_fTonemapBrightness);
          _1062 = (_1051 * g_fTonemapBrightness);
        } while (false);
        if (_loop_break_1 && !_loop_break_0) {
          _loop_break_1 = false;
          continue;
        }
      } else {
        _1060 = (_530 * _248);
        _1061 = (_531 * _248);
        _1062 = (_532 * _248);
      }
      if (!(g_bApplyFilmGrain == 0)) {
#if 1
        float3 grain_color;
        if (!(_237)) {
          grain_color = ApplyFilmGrainDirect(float3(_1060, _1061, _1062), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _248, g_vInvOutputRes);
        } else {
          grain_color = ApplyFilmGrainReinhardDelta(float3(_1060, _1061, _1062), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _248, g_vInvOutputRes);
        }
        _1160 = grain_color.x;
        _1161 = grain_color.y;
        _1162 = grain_color.z;
#else
        _1074 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
        _1081 = (_1074.x * 2.0f) + -1.0f;
        _1082 = (_1074.y * 2.0f) + -1.0f;
        _1083 = (_1074.z * 2.0f) + -1.0f;
        if (!(_237)) {
          _1086 = _1060 / _248;
          _1087 = _1061 / _248;
          _1088 = _1062 / _248;
          _1092 = 1.0f - sqrt(max(dot(float3(_1086, _1087, _1088), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
          _1097 = g_fFilmGrainIntensity * (_248 * 5.0f);
          _1160 = ((((_1097 * _1081) * saturate(_1086)) * _1092) + _1060);
          _1161 = ((((_1097 * _1082) * _1092) * saturate(_1087)) + _1061);
          _1162 = ((((_1097 * _1083) * _1092) * saturate(_1088)) + _1062);
        } else {
          _1111 = saturate(_1060);
          _1112 = saturate(_1061);
          _1113 = saturate(_1062);
          _1118 = 1.0f / max(1.1754943508222875e-38f, (1.0f - max(_1111, max(_1112, _1113))));
          _1119 = _1118 * _1111;
          _1120 = _1118 * _1112;
          _1121 = _1118 * _1113;
          _1129 = ((1.0f - sqrt(dot(float3(_1119, _1120, _1121), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)))) * 5.0f) * g_fFilmGrainIntensity;
          _1136 = ((_1129 * _1081) * min(1.0f, _1119)) + _1119;
          _1137 = ((_1129 * _1082) * min(1.0f, _1120)) + _1120;
          _1138 = ((_1129 * _1083) * min(1.0f, _1121)) + _1121;
          _1142 = 1.0f / (max(_1136, max(_1137, _1138)) + 1.0f);
          _1149 = 1.0f / (max(_1119, max(_1120, _1121)) + 1.0f);
          _1160 = (((_1136 * _1142) + _1060) - (_1149 * _1119));
          _1161 = (((_1137 * _1142) + _1061) - (_1149 * _1120));
          _1162 = (((_1138 * _1142) + _1062) - (_1149 * _1121));
        }
#endif
      } else {
        _1160 = _1060;
        _1161 = _1061;
        _1162 = _1062;
      }
      if (!(_174)) {
        _1166 = (uint)(int(SV_Position.x)) + (uint)(-96);
        _1167 = (uint)(int(SV_Position.y)) + (uint)(-48);
        uint2 _1168;
        g_tBaseColorCorrectionMap.GetDimensions(_1168.x, _1168.y);
        if (((int)_1167 < (int)int(float((int)((int)(_1168.y))))) && (((int)(_1167 | _1166) > (int)-1) && ((int)_1166 < (int)int(float((int)((int)(_1168.x))))))) {
          _1182 = g_tBaseColorCorrectionMap.Load(int3(_1166, _1167, 0));
          if (!(_313)) {
            _1188 = mad(0.21580375730991364f, _1182.z, mad(0.3963377773761749f, _1182.y, _1182.x));
            _1190 = mad(-0.0638541728258133f, _1182.z, mad(-0.10556134581565857f, _1182.y, _1182.x));
            _1192 = mad(-1.2914855480194092f, _1182.z, mad(-0.08948417752981186f, _1182.y, _1182.x));
            _1196 = (_1188 * _1188) * _1188;
            _1197 = (_1190 * _1190) * _1190;
            _1198 = (_1192 * _1192) * _1192;
            _1241 = mad(0.23096993565559387f, _1198, mad(-3.307711601257324f, _1197, (_1196 * 4.076741695404053f)));
            _1242 = mad(-0.34131938219070435f, _1198, mad(2.609757423400879f, _1197, (_1196 * -1.2684379816055298f)));
            _1243 = mad(1.7076146602630615f, _1198, mad(-0.7034186124801636f, _1197, (_1196 * -0.004196086432784796f)));
          } else {
            do {
              [branch] if (!(_1182.x <= 0.040449999272823334f)) {
                _1219 = exp2(log2((_1182.x + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
              }
              else {
                _1219 = (_1182.x * 0.07739938050508499f);
              }
              do {
                [branch] if (!(_1182.y <= 0.040449999272823334f)) {
                  _1230 = exp2(log2((_1182.y + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                }
                else {
                  _1230 = (_1182.y * 0.07739938050508499f);
                }
                [branch] if (!(_1182.z <= 0.040449999272823334f)) {
                  _1241 = _1219;
                  _1242 = _1230;
                  _1243 = exp2(log2((_1182.z + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                }
                else {
                  _1241 = _1219;
                  _1242 = _1230;
                  _1243 = (_1182.z * 0.07739938050508499f);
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
          _1241 = _1160;
          _1242 = _1161;
          _1243 = _1162;
        }
      } else {
        _1241 = _1160;
        _1242 = _1161;
        _1243 = _1162;
      }
      if (!(g_bDebugValidateOutputRange == 0)) {
        _1250 = max(1.0f, (g_fMaxOutputNits * 0.012500000186264515f));
        do {
          _1263 = true;
          if (!(((_1241 < 0.0f) || (_1242 < 0.0f)) || (_1243 < 0.0f))) {
            _1263 = ((_1243 > _1250) || ((_1241 > _1250) || (_1242 > _1250)));
          }
          if (_1263) {
            _1269 = float((int)(int(g_fRealTime * 15.0f)));
            _1279 = select((((((int)((uint)(int(SV_Position.y - _1269)) / 5u)) ^ ((int)((uint)(int(SV_Position.x - _1269)) / 5u))) & 1) == 0), 1.0f, 0.0f);
            _1284 = (_1279 * _1241);
            _1285 = (_1279 * _1242);
            _1286 = (_1279 * _1243);
          } else {
            _1284 = _1241;
            _1285 = _1242;
            _1286 = _1243;
          }
        } while (false);
        if (_loop_break_1 && !_loop_break_0) {
          _loop_break_1 = false;
          continue;
        }
      } else {
        _1284 = _1241;
        _1285 = _1242;
        _1286 = _1243;
      }
      if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
        _1292 = (g_bHDR == 0);
        do {
          _1319 = _1284;
          _1320 = _1285;
          _1321 = _1286;
          if (!(_1292 || (g_bHDR_scRGB == 0))) {
            _1306 = max(mad(0.043306104838848114f, _1286, mad(0.329291969537735f, _1285, (_1284 * 0.6274019479751587f))), 0.0f);
            _1307 = max(mad(0.0113602289929986f, _1286, mad(0.9195442795753479f, _1285, (_1284 * 0.06909549236297607f))), 0.0f);
            _1308 = max(mad(0.895578145980835f, _1286, mad(0.08802816271781921f, _1285, (_1284 * 0.016393709927797318f))), 0.0f);
            _1319 = mad(-0.07283977419137955f, _1308, mad(-0.5876564383506775f, _1307, (_1306 * 1.6604962348937988f)));
            _1320 = mad(-0.008348013274371624f, _1308, mad(1.1328951120376587f, _1307, (_1306 * -0.1245470941066742f)));
            _1321 = mad(1.118751049041748f, _1308, mad(-0.10059737414121628f, _1307, (_1306 * -0.018153680488467216f)));
          }
          if ((g_bHDR_scRGB == 0) && (!_1292)) {
            _1337 = mad(0.043306104838848114f, _1321, mad(0.329291969537735f, _1320, (_1319 * 0.6274019479751587f)));
            _1338 = mad(0.0113602289929986f, _1321, mad(0.9195442795753479f, _1320, (_1319 * 0.06909549236297607f)));
            _1339 = mad(0.895578145980835f, _1321, mad(0.08802816271781921f, _1320, (_1319 * 0.016393709927797318f)));
          } else {
            _1337 = _1319;
            _1338 = _1320;
            _1339 = _1321;
          }
        } while (false);
        if (_loop_break_1 && !_loop_break_0) {
          _loop_break_1 = false;
          continue;
        }
      } else {
        _1337 = _1284;
        _1338 = _1285;
        _1339 = _1286;
      }
      SV_Target.x = _1337;
      SV_Target.y = _1338;
      SV_Target.z = _1339;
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

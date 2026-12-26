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

cbuffer postprocess : register(b6) {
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
  float _18;
  float _19;
  float _29;
  float _30;
  float _60;
  float _61;
  float _84;
  float _104;
  float _105;
  float _106;
  float _144;
  float _145;
  float _146;
  float _366;
  float _367;
  float _368;
  float _465;
  float _486;
  float _510;
  float _531;
  float _555;
  float _644;
  float _645;
  float _646;
  float _695;
  float _696;
  float _697;
  float _782;
  float _793;
  float _804;
  float _846;
  float _857;
  float _868;
  float _881;
  float _882;
  float _883;
  float _1042;
  float _1043;
  float _1044;
  float _1053;
  float _1054;
  float _1055;
  float _1103;
  float _1104;
  float _1105;
  float _1139;
  float _1140;
  float _1141;
  float _1157;
  float _1158;
  float _1159;
  float _41;
  float _45;
  float _46;
  float _50;
  float _54;
  float4 _68;
  bool _74;
  bool _76;
  float _108;
  float _112;
  float _113;
  float _114;
  float _115;
  float _124;
  float _125;
  float _139;
  bool _149;
  float _165;
  float _166;
  float _167;
  float _195;
  float _196;
  float _197;
  int _201;
  int _202;
  int _203;
  float _207;
  float _208;
  float _209;
  int _214;
  int _219;
  int _224;
  bool _225;
  bool _226;
  bool _227;
  float4 _245;
  float4 _260;
  float4 _275;
  float4 _290;
  float _297;
  float _304;
  float _308;
  float _309;
  float _313;
  float _317;
  float _326;
  float _329;
  float _332;
  float _334;
  float _336;
  float _338;
  float _342;
  float _343;
  float _344;
  float _347;
  float _350;
  float _353;
  float _355;
  float _399;
  float _400;
  float _401;
  float _423;
  float _424;
  float _425;
  float _435;
  float _436;
  float _437;
  bool _438;
  float _441;
  float _473;
  bool _487;
  float _489;
  float _518;
  bool _532;
  float _534;
  float _563;
  float _580;
  float _581;
  float _582;
  bool _583;
  float _590;
  bool _603;
  float _610;
  bool _623;
  float _630;
  float _665;
  float _666;
  float _667;
  float _682;
  float _683;
  float _684;
  float _685;
  float _690;
  float _703;
  float _705;
  float _711;
  float _719;
  float _733;
  float _734;
  float _735;
  float _740;
  float _768;
  float _769;
  float _770;
  float _811;
  float _813;
  float _814;
  float _815;
  float _817;
  float4 _819;
  float4 _823;
  float _833;
  float _834;
  float _835;
  float _870;
  float _892;
  float _897;
  float _899;
  float _900;
  float _901;
  float _902;
  float _912;
  float _916;
  float _965;
  float _966;
  float _967;
  float _972;
  float _985;
  float _986;
  float _987;
  float _1019;
  float _1021;
  float _1023;
  float _1024;
  float _1037;
  float4 _1067;
  float _1077;
  float _1078;
  float _1079;
  float _1083;
  float _1089;
  bool _1112;
  float _1126;
  float _1127;
  float _1128;
  _18 = g_vInvOutputRes.x * SV_Position.x;
  _19 = g_vInvOutputRes.y * SV_Position.y;
  _29 = ((_18 * 2.0f) + -1.0f) / g_vLensDistortionUVScale.x;
  _30 = ((_19 * 2.0f) + -1.0f) / g_vLensDistortionUVScale.y;
  if (!(!(g_vLensDistortionParams.w >= 0.0f))) {
    _41 = (g_vLensDistortionParams.x - ((_29 * _29) * g_vLensDistortionParams.y)) - ((_30 * _30) * g_vLensDistortionParams.z);
    _60 = (_29 / _41);
    _61 = (_30 / _41);
  } else {
    _45 = _29 * 0.5f;
    _46 = _30 * 0.5f;
    _50 = sqrt((_46 * _46) + (_45 * _45));
    _54 = (((_50 * _50) * g_vLensDistortionParams.w) + 1.0f) * _50;
    _60 = (_54 * (_29 / _50));
    _61 = (_54 * (_30 / _50));
  }
  _68 = g_tSource.Sample(g_sLinearClamp_internal, float2((((_60 * g_vLensDistortionUVScale.x) + 1.0f) * 0.5f), (((_61 * g_vLensDistortionUVScale.y) + 1.0f) * 0.5f)));
  _74 = (g_bPostProcessApplyTonemap == 0);
  _76 = (g_bPostProcessApplyColorGrade != 0);
  if (!(_74)) {
    _84 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
  } else {
    _84 = 1.0f;
  }
  if (_76) {
    _104 = max(_68.x, 0.0f);
    _105 = max(_68.y, 0.0f);
    _106 = max(_68.z, 0.0f);
  } else {
    _104 = _68.x;
    _105 = _68.y;
    _106 = _68.z;
  }
  _108 = g_bBrightness[1];
  _112 = exp2(g_fExposureCompensationInEV100) * _108;
  _113 = _112 * _104;
  _114 = _112 * _105;
  _115 = _112 * _106;
  if (!(g_bApplyVignette == 0)) {
    _124 = ((((g_vOverriddenAspectRatioUVScale.x * _18) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
    _125 = (((g_vOverriddenAspectRatioUVScale.y * _19) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
    _139 = saturate(exp2(log2(saturate(1.0f - sqrt((_124 * _124) + (_125 * _125))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _144 = (_139 * _113);
    _145 = (_139 * _114);
    _146 = (_139 * _115);
  } else {
    _144 = _113;
    _145 = _114;
    _146 = _115;
  }
  _149 = (g_bEnableHDRLUT == 0);
  if (!(_149 || (!_76))) {
    _165 = exp2(log2(saturate(_144 * 0.00800000037997961f)) * 0.1593017578125f);
    _166 = exp2(log2(saturate(_145 * 0.00800000037997961f)) * 0.1593017578125f);
    _167 = exp2(log2(saturate(_146 * 0.00800000037997961f)) * 0.1593017578125f);
    _195 = saturate(exp2(log2(((_165 * 18.8515625f) + 0.8359375f) / ((_165 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _196 = saturate(exp2(log2(((_166 * 18.8515625f) + 0.8359375f) / ((_166 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _197 = saturate(exp2(log2(((_167 * 18.8515625f) + 0.8359375f) / ((_167 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _201 = int(floor(_195));
    _202 = int(floor(_196));
    _203 = int(floor(_197));
    _207 = _195 - float((int)(_201));
    _208 = _196 - float((int)(_202));
    _209 = _197 - float((int)(_203));
    _214 = ((int)(uint)((int)(_209 > _207))) + ((int)(uint)((int)(_208 > _207)));
    _219 = ((int)(uint)((int)(_209 > _208))) + ((int)(uint)((int)(_207 >= _208)));
    _224 = ((int)(uint)((int)(_207 >= _209))) + ((int)(uint)((int)(_208 >= _209)));
    _225 = (_214 == 0);
    _226 = (_219 == 0);
    _227 = (_224 == 0);
    _245 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_203), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_201), (int)(0))), (int)(47))), min((int)(max((int)(_202), (int)(0))), (int)(47)), 0));
    _260 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_227))) + _203))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_225))) + _201))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_226))) + _202))), (int)(0))), (int)(47)), 0));
    _275 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_224 < (uint)2)))) + _203))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_214 < (uint)2)))) + _201))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_219 < (uint)2)))) + _202))), (int)(0))), (int)(47)), 0));
    _290 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_203 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_201 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_202 + 1u))), (int)(0))), (int)(47)), 0));
    _297 = dot(float3(_207, _208, _209), float3(((float)((bool)_225)), ((float)((bool)_226)), ((float)((bool)_227))));
    _304 = dot(float3(_207, _208, _209), float3(((float)((bool)(uint)(_214 == 2))), ((float)((bool)(uint)(_219 == 2))), ((float)((bool)(uint)(_224 == 2)))));
    _308 = (((_208 + _207) + _209) - _297) - _304;
    _309 = 1.0f - _297;
    _313 = _297 - _308;
    _317 = _308 - _304;
    _326 = (((_304 * _290.x) + (_309 * _245.x)) + (_313 * _260.x)) + (_317 * _275.x);
    _329 = (((_304 * _290.y) + (_309 * _245.y)) + (_313 * _260.y)) + (_317 * _275.y);
    _332 = (((_304 * _290.z) + (_309 * _245.z)) + (_313 * _260.z)) + (_317 * _275.z);
    _334 = mad(0.21580375730991364f, _332, mad(0.3963377773761749f, _329, _326));
    _336 = mad(-0.0638541728258133f, _332, mad(-0.10556134581565857f, _329, _326));
    _338 = mad(-1.2914855480194092f, _332, mad(-0.08948417752981186f, _329, _326));
    _342 = (_334 * _334) * _334;
    _343 = (_336 * _336) * _336;
    _344 = (_338 * _338) * _338;
    _347 = mad(0.23096993565559387f, _344, mad(-3.307711601257324f, _343, (_342 * 4.076741695404053f)));
    _350 = mad(-0.34131938219070435f, _344, mad(2.609757423400879f, _343, (_342 * -1.2684379816055298f)));
    _353 = mad(1.7076146602630615f, _344, mad(-0.7034186124801636f, _343, (_342 * -0.004196086432784796f)));
    _355 = dot(float3(_347, _350, _353), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _366 = (lerp(_355, _347, g_fTonemapSaturation));
    _367 = (lerp(_355, _350, g_fTonemapSaturation));
    _368 = (lerp(_355, _353, g_fTonemapSaturation));
  } else {
    _366 = _144;
    _367 = _145;
    _368 = _146;
  }
  if (!(_74)) {
    do {
      _1042 = _366;
      _1043 = _367;
      _1044 = _368;
      if (!(g_iTonemapper == 0)) {
        if (g_iTonemapper == 2) {
#if 1
          float3 agx_color = ApplyRemedyAgX(
              _366, _367, _368, _84,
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
          _1042 = agx_color.x;
          _1043 = agx_color.y;
          _1044 = agx_color.z;
#else
          _399 = max(_366, 0.0f);
          _400 = max(_367, 0.0f);
          _401 = max(_368, 0.0f);
          _423 = (log2(max(mad(g_vAgxInsetRow0.z, _401, mad(g_vAgxInsetRow0.y, _400, (_399 * g_vAgxInsetRow0.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _424 = (log2(max(mad(g_vAgxInsetRow1.z, _401, mad(g_vAgxInsetRow1.y, _400, (_399 * g_vAgxInsetRow1.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _425 = (log2(max(mad(g_vAgxInsetRow2.z, _401, mad(g_vAgxInsetRow2.y, _400, (_399 * g_vAgxInsetRow2.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          do {
            if (g_fAgxHDRRatio > 1.0f) {
              _435 = max(_423, 0.0f);
              _436 = max(_424, 0.0f);
              _437 = max(_425, 0.0f);
              _438 = (_435 >= 0.6060606241226196f);
              _441 = (_435 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_438) {
                  _465 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _441)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _441)) + -1.0f));
                } else {
                  _465 = ((0.6060606241226196f - _435) * g_fAgxSlopeOverToeScale);
                }
                _473 = _465 / exp2(log2(exp2(log2(_465) * select(_438, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_438, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_438) {
                    _486 = exp2(log2((g_fAgxHDRShoulderRange * _473) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _486 = (0.4894371032714844f - (_473 * g_fAgxToeScale));
                  }
                  _487 = (_436 >= 0.6060606241226196f);
                  _489 = (_436 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_487) {
                      _510 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _489)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _489)) + -1.0f));
                    } else {
                      _510 = ((0.6060606241226196f - _436) * g_fAgxSlopeOverToeScale);
                    }
                    _518 = _510 / exp2(log2(exp2(log2(_510) * select(_487, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_487, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_487) {
                        _531 = exp2(log2((g_fAgxHDRShoulderRange * _518) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _531 = (0.4894371032714844f - (_518 * g_fAgxToeScale));
                      }
                      _532 = (_437 >= 0.6060606241226196f);
                      _534 = (_437 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_532) {
                          _555 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _534)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _534)) + -1.0f));
                        } else {
                          _555 = ((0.6060606241226196f - _437) * g_fAgxSlopeOverToeScale);
                        }
                        _563 = _555 / exp2(log2(exp2(log2(_555) * select(_532, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_532, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        if (_532) {
                          _644 = _486;
                          _645 = _531;
                          _646 = exp2(log2((g_fAgxHDRShoulderRange * _563) + 0.18000000715255737f) * 0.4166666567325592f);
                        } else {
                          _644 = _486;
                          _645 = _531;
                          _646 = (0.4894371032714844f - (_563 * g_fAgxToeScale));
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _580 = saturate(_423);
              _581 = saturate(_424);
              _582 = saturate(_425);
              _583 = (_580 >= 0.6060606241226196f);
              _590 = abs(_580 + -0.6060606241226196f) * select(_583, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _603 = (_581 >= 0.6060606241226196f);
              _610 = abs(_581 + -0.6060606241226196f) * select(_603, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _623 = (_582 >= 0.6060606241226196f);
              _630 = abs(_582 + -0.6060606241226196f) * select(_623, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _644 = (((_590 / exp2(log2(exp2(log2(_590) * select(_583, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_583, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_583, g_fAgxShoulderScale, (-0.0f - select(_583, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _645 = (((_610 / exp2(log2(exp2(log2(_610) * select(_603, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_603, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_603, g_fAgxShoulderScale, (-0.0f - select(_603, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _646 = (((_630 / exp2(log2(exp2(log2(_630) * select(_623, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_623, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_623, g_fAgxShoulderScale, (-0.0f - select(_623, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
            }
            _665 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _646, mad(g_vAgxOutsetRow0.y, _645, (_644 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
            _666 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _646, mad(g_vAgxOutsetRow1.y, _645, (_644 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
            _667 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _646, mad(g_vAgxOutsetRow2.y, _645, (_644 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
            _1042 = (mad(-0.07283977419137955f, _667, mad(-0.5876564383506775f, _666, (_665 * 1.6604962348937988f))) * _84);
            _1043 = (mad(-0.008348013274371624f, _667, mad(1.1328951120376587f, _666, (_665 * -0.1245470941066742f))) * _84);
            _1044 = (mad(1.118751049041748f, _667, mad(-0.10059737414121628f, _666, (_665 * -0.018153680488467216f))) * _84);
          } while (false);
#endif
        } else {
          if (_149) {
            _682 = max(_366, 0.0f);
            _683 = max(_367, 0.0f);
            _684 = max(_368, 0.0f);
            _685 = dot(float3(_682, _683, _684), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            do {
              _695 = _682;
              _696 = _683;
              _697 = _684;
              if (!(_685 == 0.0f)) {
                _690 = max(dot(float3(_366, _367, _368), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _685;
                _695 = (_690 * _682);
                _696 = (_690 * _683);
                _697 = (_690 * _684);
              }
              _703 = max(max(_695, max(_696, _697)), 0.0f);
              _705 = 1.0f / max(_703, 1.1754943508222875e-38f);
              _711 = (pow(_703, g_vTonemapGTParams.x));
              _719 = _711 / (((pow(_711, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
              _733 = exp2(log2(_705 * _695) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
              _734 = exp2(log2(_705 * _696) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
              _735 = exp2(log2(_705 * _697) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
              _740 = log2(_719);
              _768 = saturate(exp2(log2((exp2(_740 * g_vTonemapCrosstalk.x) * (1.0f - _733)) + _733) * g_vTonemapCrosstalkSaturation.x) * _719);
              _769 = saturate(exp2(log2((exp2(_740 * g_vTonemapCrosstalk.y) * (1.0f - _734)) + _734) * g_vTonemapCrosstalkSaturation.y) * _719);
              _770 = saturate(exp2(log2((exp2(_740 * g_vTonemapCrosstalk.z) * (1.0f - _735)) + _735) * g_vTonemapCrosstalkSaturation.z) * _719);
              do {
                _881 = _768;
                _882 = _769;
                _883 = _770;
                if (_76) {
                  do {
                    [branch] if (!(_768 <= 0.0031308000907301903f)) {
                      _782 = (((pow(_768, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    }
                    else {
                      _782 = (_768 * 12.920000076293945f);
                    }
                    do {
                      [branch] if (!(_769 <= 0.0031308000907301903f)) {
                        _793 = (((pow(_769, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      }
                      else {
                        _793 = (_769 * 12.920000076293945f);
                      }
                      do {
                        [branch] if (!(_770 <= 0.0031308000907301903f)) {
                          _804 = (((pow(_770, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _804 = (_770 * 12.920000076293945f);
                        }
                        _811 = (saturate(_793) * 0.96875f) + 0.015625f;
                        _813 = max((saturate(_804) * 31.0f), 0.0f);
                        _814 = floor(_813);
                        _815 = _813 - _814;
                        _817 = (((saturate(_782) * 0.96875f) + 0.015625f) + _814) * 0.03125f;
                        _819 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_817, _811), 0.0f);
                        _823 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_817 + 0.03125f), _811), 0.0f);
                        _833 = ((_823.x - _819.x) * _815) + _819.x;
                        _834 = ((_823.y - _819.y) * _815) + _819.y;
                        _835 = ((_823.z - _819.z) * _815) + _819.z;
                        do {
                          [branch] if (!(_833 <= 0.040449999272823334f)) {
                            _846 = exp2(log2((_833 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                          }
                          else {
                            _846 = (_833 * 0.07739938050508499f);
                          }
                          do {
                            [branch] if (!(_834 <= 0.040449999272823334f)) {
                              _857 = exp2(log2((_834 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            else {
                              _857 = (_834 * 0.07739938050508499f);
                            }
                            do {
                              [branch] if (!(_835 <= 0.040449999272823334f)) {
                                _868 = exp2(log2((_835 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _868 = (_835 * 0.07739938050508499f);
                              }
                              _870 = dot(float3(_846, _857, _868), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                              _881 = (lerp(_870, _846, g_fTonemapSaturation));
                              _882 = (lerp(_870, _857, g_fTonemapSaturation));
                              _883 = (lerp(_870, _868, g_fTonemapSaturation));
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                }
                _1042 = (_881 * _84);
                _1043 = (_882 * _84);
                _1044 = (_883 * _84);
              } while (false);
            } while (false);
          } else {
            _892 = g_fMaxOutputNits * 0.012500000186264515f;
            _897 = max(abs(_366), max(abs(_367), abs(_368)));
            _899 = 1.0f / max(_897, 1.1754943508222875e-38f);
            _900 = _899 * _366;
            _901 = _899 * _367;
            _902 = _899 * _368;
            _912 = (_84 * 0.18000000715255737f) * exp2(log2((pow(_897, g_vTonemapGTParams.x)) * 5.55555534362793f) * (1.0f / g_vTonemapGTParams.x));
            _916 = dot(float3((_912 * _900), (_912 * _901), (_912 * _902)), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            _965 = exp2(log2(abs(_900)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x)) * float((int)(((int)(uint)((int)(_900 > 0.0f))) - ((int)(uint)((int)(_900 < 0.0f)))));
            _966 = exp2(log2(abs(_901)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y)) * float((int)(((int)(uint)((int)(_901 > 0.0f))) - ((int)(uint)((int)(_901 < 0.0f)))));
            _967 = exp2(log2(abs(_902)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z)) * float((int)(((int)(uint)((int)(_902 > 0.0f))) - ((int)(uint)((int)(_902 < 0.0f)))));
            _972 = log2(saturate(select((_916 <= 0.0f), _916, ((1.0f - exp2(log2(exp2((_916 / _892) * -1.4426950216293335f)))) * _892)) / _892));
            _985 = (exp2(_972 * g_vTonemapCrosstalk.x) * (1.0f - _965)) + _965;
            _986 = (exp2(_972 * g_vTonemapCrosstalk.y) * (1.0f - _966)) + _966;
            _987 = (exp2(_972 * g_vTonemapCrosstalk.z) * (1.0f - _967)) + _967;
            _1019 = (float((int)(((int)(uint)((int)(_985 > 0.0f))) - ((int)(uint)((int)(_985 < 0.0f))))) * _912) * exp2(log2(abs(_985)) * g_vTonemapCrosstalkSaturation.x);
            _1021 = (float((int)(((int)(uint)((int)(_986 > 0.0f))) - ((int)(uint)((int)(_986 < 0.0f))))) * _912) * exp2(log2(abs(_986)) * g_vTonemapCrosstalkSaturation.y);
            _1023 = (float((int)(((int)(uint)((int)(_987 > 0.0f))) - ((int)(uint)((int)(_987 < 0.0f))))) * _912) * exp2(log2(abs(_987)) * g_vTonemapCrosstalkSaturation.z);
            _1024 = dot(float3(_1019, _1021, _1023), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            _1037 = select((_1024 <= 0.0f), _1024, ((1.0f - exp2(log2(exp2((_1024 / _892) * -1.4426950216293335f)))) * _892)) * select((!(_1024 == 0.0f)), (1.0f / _1024), 0.0f);
            _1042 = (_1037 * _1019);
            _1043 = (_1037 * _1021);
            _1044 = (_1037 * _1023);
          }
        }
      }
      _1053 = (_1042 * g_fTonemapBrightness);
      _1054 = (_1043 * g_fTonemapBrightness);
      _1055 = (_1044 * g_fTonemapBrightness);
    } while (false);
  } else {
    _1053 = (_366 * _84);
    _1054 = (_367 * _84);
    _1055 = (_368 * _84);
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color = ApplyFilmGrainDirect(float3(_1053, _1054, _1055), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _84, g_vInvOutputRes);
    _1103 = grain_color.x;
    _1104 = grain_color.y;
    _1105 = grain_color.z;
#else
    _1067 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
    _1077 = _1053 / _84;
    _1078 = _1054 / _84;
    _1079 = _1055 / _84;
    _1083 = 1.0f - sqrt(max(dot(float3(_1077, _1078, _1079), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
    _1089 = g_fFilmGrainIntensity * (_84 * 5.0f);
    _1103 = ((((_1089 * ((_1067.x * 2.0f) + -1.0f)) * saturate(_1077)) * _1083) + _1053);
    _1104 = ((((_1089 * ((_1067.y * 2.0f) + -1.0f)) * _1083) * saturate(_1078)) + _1054);
    _1105 = ((((_1089 * ((_1067.z * 2.0f) + -1.0f)) * _1083) * saturate(_1079)) + _1055);
#endif
  } else {
    _1103 = _1053;
    _1104 = _1054;
    _1105 = _1055;
  }
  if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
    _1112 = (g_bHDR == 0);
    do {
      _1139 = _1103;
      _1140 = _1104;
      _1141 = _1105;
      if (!(_1112 || (g_bHDR_scRGB == 0))) {
        _1126 = max(mad(0.043306104838848114f, _1105, mad(0.329291969537735f, _1104, (_1103 * 0.6274019479751587f))), 0.0f);
        _1127 = max(mad(0.0113602289929986f, _1105, mad(0.9195442795753479f, _1104, (_1103 * 0.06909549236297607f))), 0.0f);
        _1128 = max(mad(0.895578145980835f, _1105, mad(0.08802816271781921f, _1104, (_1103 * 0.016393709927797318f))), 0.0f);
        _1139 = mad(-0.07283977419137955f, _1128, mad(-0.5876564383506775f, _1127, (_1126 * 1.6604962348937988f)));
        _1140 = mad(-0.008348013274371624f, _1128, mad(1.1328951120376587f, _1127, (_1126 * -0.1245470941066742f)));
        _1141 = mad(1.118751049041748f, _1128, mad(-0.10059737414121628f, _1127, (_1126 * -0.018153680488467216f)));
      }
      if ((g_bHDR_scRGB == 0) && (!_1112)) {
        _1157 = mad(0.043306104838848114f, _1141, mad(0.329291969537735f, _1140, (_1139 * 0.6274019479751587f)));
        _1158 = mad(0.0113602289929986f, _1141, mad(0.9195442795753479f, _1140, (_1139 * 0.06909549236297607f)));
        _1159 = mad(0.895578145980835f, _1141, mad(0.08802816271781921f, _1140, (_1139 * 0.016393709927797318f)));
      } else {
        _1157 = _1139;
        _1158 = _1140;
        _1159 = _1141;
      }
    } while (false);
  } else {
    _1157 = _1103;
    _1158 = _1104;
    _1159 = _1105;
  }
  SV_Target.x = _1157;
  SV_Target.y = _1158;
  SV_Target.z = _1159;
  SV_Target.w = 1.0f;
  return SV_Target;
}

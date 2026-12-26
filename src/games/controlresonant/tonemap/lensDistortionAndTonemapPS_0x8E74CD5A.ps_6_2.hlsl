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
  float _85;
  float _105;
  float _106;
  float _107;
  float _145;
  float _146;
  float _147;
  float _367;
  float _368;
  float _369;
  float _466;
  float _487;
  float _511;
  float _532;
  float _556;
  float _645;
  float _646;
  float _647;
  float _692;
  float _693;
  float _694;
  float _780;
  float _791;
  float _802;
  float _844;
  float _855;
  float _866;
  float _879;
  float _880;
  float _881;
  float _886;
  float _887;
  float _888;
  float _897;
  float _898;
  float _899;
  float _997;
  float _998;
  float _999;
  float _1033;
  float _1034;
  float _1035;
  float _1051;
  float _1052;
  float _1053;
  float _41;
  float _45;
  float _46;
  float _50;
  float _54;
  float4 _68;
  bool _74;
  bool _76;
  float _109;
  float _113;
  float _114;
  float _115;
  float _116;
  float _125;
  float _126;
  float _140;
  bool _150;
  float _166;
  float _167;
  float _168;
  float _196;
  float _197;
  float _198;
  int _202;
  int _203;
  int _204;
  float _208;
  float _209;
  float _210;
  int _215;
  int _220;
  int _225;
  bool _226;
  bool _227;
  bool _228;
  float4 _246;
  float4 _261;
  float4 _276;
  float4 _291;
  float _298;
  float _305;
  float _309;
  float _310;
  float _314;
  float _318;
  float _327;
  float _330;
  float _333;
  float _335;
  float _337;
  float _339;
  float _343;
  float _344;
  float _345;
  float _348;
  float _351;
  float _354;
  float _356;
  float _375;
  float _376;
  float _377;
  float _424;
  float _425;
  float _426;
  float _436;
  float _437;
  float _438;
  bool _439;
  float _442;
  float _474;
  bool _488;
  float _490;
  float _519;
  bool _533;
  float _535;
  float _564;
  float _581;
  float _582;
  float _583;
  bool _584;
  float _591;
  bool _604;
  float _611;
  bool _624;
  float _631;
  float _666;
  float _667;
  float _668;
  float _682;
  float _687;
  float _700;
  float _702;
  float _708;
  float _716;
  float _730;
  float _731;
  float _732;
  float _737;
  float _765;
  float _766;
  float _767;
  float _809;
  float _811;
  float _812;
  float _813;
  float _815;
  float4 _817;
  float4 _821;
  float _831;
  float _832;
  float _833;
  float _868;
  float4 _911;
  float _918;
  float _919;
  float _920;
  float _923;
  float _924;
  float _925;
  float _929;
  float _934;
  float _948;
  float _949;
  float _950;
  float _955;
  float _956;
  float _957;
  float _958;
  float _966;
  float _973;
  float _974;
  float _975;
  float _979;
  float _986;
  bool _1006;
  float _1020;
  float _1021;
  float _1022;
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
  _74 = (g_bPostProcessApplyTonemap != 0);
  _76 = (g_bPostProcessApplyColorGrade != 0);
  if (!(g_bPostProcessApplyTonemap == 0)) {
    _85 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
  } else {
    _85 = 1.0f;
  }
  if (_76) {
    _105 = max(_68.x, 0.0f);
    _106 = max(_68.y, 0.0f);
    _107 = max(_68.z, 0.0f);
  } else {
    _105 = _68.x;
    _106 = _68.y;
    _107 = _68.z;
  }
  _109 = g_bBrightness[1];
  _113 = exp2(g_fExposureCompensationInEV100) * _109;
  _114 = _113 * _105;
  _115 = _113 * _106;
  _116 = _113 * _107;
  if (!(g_bApplyVignette == 0)) {
    _125 = ((((g_vOverriddenAspectRatioUVScale.x * _18) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
    _126 = (((g_vOverriddenAspectRatioUVScale.y * _19) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
    _140 = saturate(exp2(log2(saturate(1.0f - sqrt((_125 * _125) + (_126 * _126))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _145 = (_140 * _114);
    _146 = (_140 * _115);
    _147 = (_140 * _116);
  } else {
    _145 = _114;
    _146 = _115;
    _147 = _116;
  }
  _150 = (g_bEnableHDRLUT == 0);
  if (!(_150 || (!_76))) {
    _166 = exp2(log2(saturate(_145 * 0.00800000037997961f)) * 0.1593017578125f);
    _167 = exp2(log2(saturate(_146 * 0.00800000037997961f)) * 0.1593017578125f);
    _168 = exp2(log2(saturate(_147 * 0.00800000037997961f)) * 0.1593017578125f);
    _196 = saturate(exp2(log2(((_166 * 18.8515625f) + 0.8359375f) / ((_166 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _197 = saturate(exp2(log2(((_167 * 18.8515625f) + 0.8359375f) / ((_167 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _198 = saturate(exp2(log2(((_168 * 18.8515625f) + 0.8359375f) / ((_168 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _202 = int(floor(_196));
    _203 = int(floor(_197));
    _204 = int(floor(_198));
    _208 = _196 - float((int)(_202));
    _209 = _197 - float((int)(_203));
    _210 = _198 - float((int)(_204));
    _215 = ((int)(uint)((int)(_210 > _208))) + ((int)(uint)((int)(_209 > _208)));
    _220 = ((int)(uint)((int)(_210 > _209))) + ((int)(uint)((int)(_208 >= _209)));
    _225 = ((int)(uint)((int)(_208 >= _210))) + ((int)(uint)((int)(_209 >= _210)));
    _226 = (_215 == 0);
    _227 = (_220 == 0);
    _228 = (_225 == 0);
    _246 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_204), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_202), (int)(0))), (int)(47))), min((int)(max((int)(_203), (int)(0))), (int)(47)), 0));
    _261 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_228))) + _204))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_226))) + _202))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_227))) + _203))), (int)(0))), (int)(47)), 0));
    _276 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_225 < (uint)2)))) + _204))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_215 < (uint)2)))) + _202))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_220 < (uint)2)))) + _203))), (int)(0))), (int)(47)), 0));
    _291 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_204 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_202 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_203 + 1u))), (int)(0))), (int)(47)), 0));
    _298 = dot(float3(_208, _209, _210), float3(((float)((bool)_226)), ((float)((bool)_227)), ((float)((bool)_228))));
    _305 = dot(float3(_208, _209, _210), float3(((float)((bool)(uint)(_215 == 2))), ((float)((bool)(uint)(_220 == 2))), ((float)((bool)(uint)(_225 == 2)))));
    _309 = (((_209 + _208) + _210) - _298) - _305;
    _310 = 1.0f - _298;
    _314 = _298 - _309;
    _318 = _309 - _305;
    _327 = (((_305 * _291.x) + (_310 * _246.x)) + (_314 * _261.x)) + (_318 * _276.x);
    _330 = (((_305 * _291.y) + (_310 * _246.y)) + (_314 * _261.y)) + (_318 * _276.y);
    _333 = (((_305 * _291.z) + (_310 * _246.z)) + (_314 * _261.z)) + (_318 * _276.z);
    _335 = mad(0.21580375730991364f, _333, mad(0.3963377773761749f, _330, _327));
    _337 = mad(-0.0638541728258133f, _333, mad(-0.10556134581565857f, _330, _327));
    _339 = mad(-1.2914855480194092f, _333, mad(-0.08948417752981186f, _330, _327));
    _343 = (_335 * _335) * _335;
    _344 = (_337 * _337) * _337;
    _345 = (_339 * _339) * _339;
    _348 = mad(0.23096993565559387f, _345, mad(-3.307711601257324f, _344, (_343 * 4.076741695404053f)));
    _351 = mad(-0.34131938219070435f, _345, mad(2.609757423400879f, _344, (_343 * -1.2684379816055298f)));
    _354 = mad(1.7076146602630615f, _345, mad(-0.7034186124801636f, _344, (_343 * -0.004196086432784796f)));
    _356 = dot(float3(_348, _351, _354), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _367 = (lerp(_356, _348, g_fTonemapSaturation));
    _368 = (lerp(_356, _351, g_fTonemapSaturation));
    _369 = (lerp(_356, _354, g_fTonemapSaturation));
  } else {
    _367 = _145;
    _368 = _146;
    _369 = _147;
  }
  if (_74) {
    do {
      _886 = _367;
      _887 = _368;
      _888 = _369;
      if (!(g_iTonemapper == 0)) {
        if (g_iTonemapper == 2) {
#if 1
          float3 agx_color = ApplyRemedyAgX(
              _367, _368, _369, _85,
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
          _886 = agx_color.x;
          _887 = agx_color.y;
          _888 = agx_color.z;
#else
          _375 = max(_367, 0.0f);
          _376 = max(_368, 0.0f);
          _377 = max(_369, 0.0f);
          _424 = (log2(max(mad(g_vAgxInsetRow0.z, _377, mad(g_vAgxInsetRow0.y, _376, (g_vAgxInsetRow0.x * _375))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _425 = (log2(max(mad(g_vAgxInsetRow1.z, _377, mad(g_vAgxInsetRow1.y, _376, (g_vAgxInsetRow1.x * _375))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _426 = (log2(max(mad(g_vAgxInsetRow2.z, _377, mad(g_vAgxInsetRow2.y, _376, (g_vAgxInsetRow2.x * _375))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          do {
            if (g_fAgxHDRRatio > 1.0f) {
              _436 = max(_424, 0.0f);
              _437 = max(_425, 0.0f);
              _438 = max(_426, 0.0f);
              _439 = (_436 >= 0.6060606241226196f);
              _442 = (_436 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_439) {
                  _466 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _442)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _442)) + -1.0f));
                } else {
                  _466 = ((0.6060606241226196f - _436) * g_fAgxSlopeOverToeScale);
                }
                _474 = _466 / exp2(log2(exp2(log2(_466) * select(_439, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_439, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_439) {
                    _487 = exp2(log2((g_fAgxHDRShoulderRange * _474) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _487 = (0.4894371032714844f - (_474 * g_fAgxToeScale));
                  }
                  _488 = (_437 >= 0.6060606241226196f);
                  _490 = (_437 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_488) {
                      _511 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _490)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _490)) + -1.0f));
                    } else {
                      _511 = ((0.6060606241226196f - _437) * g_fAgxSlopeOverToeScale);
                    }
                    _519 = _511 / exp2(log2(exp2(log2(_511) * select(_488, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_488, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_488) {
                        _532 = exp2(log2((g_fAgxHDRShoulderRange * _519) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _532 = (0.4894371032714844f - (_519 * g_fAgxToeScale));
                      }
                      _533 = (_438 >= 0.6060606241226196f);
                      _535 = (_438 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_533) {
                          _556 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _535)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _535)) + -1.0f));
                        } else {
                          _556 = ((0.6060606241226196f - _438) * g_fAgxSlopeOverToeScale);
                        }
                        _564 = _556 / exp2(log2(exp2(log2(_556) * select(_533, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_533, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        if (_533) {
                          _645 = _487;
                          _646 = _532;
                          _647 = exp2(log2((g_fAgxHDRShoulderRange * _564) + 0.18000000715255737f) * 0.4166666567325592f);
                        } else {
                          _645 = _487;
                          _646 = _532;
                          _647 = (0.4894371032714844f - (_564 * g_fAgxToeScale));
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _581 = saturate(_424);
              _582 = saturate(_425);
              _583 = saturate(_426);
              _584 = (_581 >= 0.6060606241226196f);
              _591 = abs(_581 + -0.6060606241226196f) * select(_584, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _604 = (_582 >= 0.6060606241226196f);
              _611 = abs(_582 + -0.6060606241226196f) * select(_604, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _624 = (_583 >= 0.6060606241226196f);
              _631 = abs(_583 + -0.6060606241226196f) * select(_624, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _645 = (((_591 / exp2(log2(exp2(log2(_591) * select(_584, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_584, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_584, g_fAgxShoulderScale, (-0.0f - select(_584, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _646 = (((_611 / exp2(log2(exp2(log2(_611) * select(_604, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_604, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_604, g_fAgxShoulderScale, (-0.0f - select(_604, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _647 = (((_631 / exp2(log2(exp2(log2(_631) * select(_624, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_624, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_624, g_fAgxShoulderScale, (-0.0f - select(_624, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
            }
            _666 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _647, mad(g_vAgxOutsetRow0.y, _646, (_645 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
            _667 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _647, mad(g_vAgxOutsetRow1.y, _646, (_645 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
            _668 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _647, mad(g_vAgxOutsetRow2.y, _646, (_645 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
            _886 = (mad(-0.07283977419137955f, _668, mad(-0.5876564383506775f, _667, (_666 * 1.6604962348937988f))) * _85);
            _887 = (mad(-0.008348013274371624f, _668, mad(1.1328951120376587f, _667, (_666 * -0.1245470941066742f))) * _85);
            _888 = (mad(1.118751049041748f, _668, mad(-0.10059737414121628f, _667, (_666 * -0.018153680488467216f))) * _85);
          } while (false);
#endif
        } else {
          _375 = max(_367, 0.0f);
          _376 = max(_368, 0.0f);
          _377 = max(_369, 0.0f);
          _682 = dot(float3(_375, _376, _377), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
          do {
            _692 = _375;
            _693 = _376;
            _694 = _377;
            if (!(_682 == 0.0f)) {
              _687 = max(dot(float3(_367, _368, _369), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _682;
              _692 = (_687 * _375);
              _693 = (_687 * _376);
              _694 = (_687 * _377);
            }
            _700 = max(max(_692, max(_693, _694)), 0.0f);
            _702 = 1.0f / max(_700, 1.1754943508222875e-38f);
            _708 = (pow(_700, g_vTonemapGTParams.x));
            _716 = _708 / (((pow(_708, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
            _730 = exp2(log2(_702 * _692) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
            _731 = exp2(log2(_702 * _693) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
            _732 = exp2(log2(_702 * _694) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
            _737 = log2(_716);
            _765 = saturate(exp2(log2((exp2(_737 * g_vTonemapCrosstalk.x) * (1.0f - _730)) + _730) * g_vTonemapCrosstalkSaturation.x) * _716);
            _766 = saturate(exp2(log2((exp2(_737 * g_vTonemapCrosstalk.y) * (1.0f - _731)) + _731) * g_vTonemapCrosstalkSaturation.y) * _716);
            _767 = saturate(exp2(log2((exp2(_737 * g_vTonemapCrosstalk.z) * (1.0f - _732)) + _732) * g_vTonemapCrosstalkSaturation.z) * _716);
            if (_150) {
              do {
                _879 = _765;
                _880 = _766;
                _881 = _767;
                if (_76) {
                  do {
                    [branch] if (!(_765 <= 0.0031308000907301903f)) {
                      _780 = (((pow(_765, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    }
                    else {
                      _780 = (_765 * 12.920000076293945f);
                    }
                    do {
                      [branch] if (!(_766 <= 0.0031308000907301903f)) {
                        _791 = (((pow(_766, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      }
                      else {
                        _791 = (_766 * 12.920000076293945f);
                      }
                      do {
                        [branch] if (!(_767 <= 0.0031308000907301903f)) {
                          _802 = (((pow(_767, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _802 = (_767 * 12.920000076293945f);
                        }
                        _809 = (saturate(_791) * 0.96875f) + 0.015625f;
                        _811 = max((saturate(_802) * 31.0f), 0.0f);
                        _812 = floor(_811);
                        _813 = _811 - _812;
                        _815 = (((saturate(_780) * 0.96875f) + 0.015625f) + _812) * 0.03125f;
                        _817 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_815, _809), 0.0f);
                        _821 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_815 + 0.03125f), _809), 0.0f);
                        _831 = ((_821.x - _817.x) * _813) + _817.x;
                        _832 = ((_821.y - _817.y) * _813) + _817.y;
                        _833 = ((_821.z - _817.z) * _813) + _817.z;
                        do {
                          [branch] if (!(_831 <= 0.040449999272823334f)) {
                            _844 = exp2(log2((_831 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                          }
                          else {
                            _844 = (_831 * 0.07739938050508499f);
                          }
                          do {
                            [branch] if (!(_832 <= 0.040449999272823334f)) {
                              _855 = exp2(log2((_832 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            else {
                              _855 = (_832 * 0.07739938050508499f);
                            }
                            do {
                              [branch] if (!(_833 <= 0.040449999272823334f)) {
                                _866 = exp2(log2((_833 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _866 = (_833 * 0.07739938050508499f);
                              }
                              _868 = dot(float3(_844, _855, _866), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                              _879 = (lerp(_868, _844, g_fTonemapSaturation));
                              _880 = (lerp(_868, _855, g_fTonemapSaturation));
                              _881 = (lerp(_868, _866, g_fTonemapSaturation));
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                }
                _886 = (_879 * _85);
                _887 = (_880 * _85);
                _888 = (_881 * _85);
              } while (false);
            } else {
              _886 = _765;
              _887 = _766;
              _888 = _767;
            }
          } while (false);
        }
      }
      _897 = (_886 * g_fTonemapBrightness);
      _898 = (_887 * g_fTonemapBrightness);
      _899 = (_888 * g_fTonemapBrightness);
    } while (false);
  } else {
    _897 = (_367 * _85);
    _898 = (_368 * _85);
    _899 = (_369 * _85);
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color;
    if (!(_74)) {
      grain_color = ApplyFilmGrainDirect(float3(_897, _898, _899), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _85, g_vInvOutputRes);
    } else {
      grain_color = ApplyFilmGrainReinhardDelta(float3(_897, _898, _899), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _85, g_vInvOutputRes);
    }
    _997 = grain_color.x;
    _998 = grain_color.y;
    _999 = grain_color.z;
#else
    _911 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
    _918 = (_911.x * 2.0f) + -1.0f;
    _919 = (_911.y * 2.0f) + -1.0f;
    _920 = (_911.z * 2.0f) + -1.0f;
    if (!(_74)) {
      _923 = _897 / _85;
      _924 = _898 / _85;
      _925 = _899 / _85;
      _929 = 1.0f - sqrt(max(dot(float3(_923, _924, _925), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
      _934 = g_fFilmGrainIntensity * (_85 * 5.0f);
      _997 = ((((_934 * _918) * saturate(_923)) * _929) + _897);
      _998 = ((((_934 * _919) * _929) * saturate(_924)) + _898);
      _999 = ((((_934 * _920) * _929) * saturate(_925)) + _899);
    } else {
      _948 = saturate(_897);
      _949 = saturate(_898);
      _950 = saturate(_899);
      _955 = 1.0f / max(1.1754943508222875e-38f, (1.0f - max(_948, max(_949, _950))));
      _956 = _955 * _948;
      _957 = _955 * _949;
      _958 = _955 * _950;
      _966 = ((1.0f - sqrt(dot(float3(_956, _957, _958), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)))) * 5.0f) * g_fFilmGrainIntensity;
      _973 = ((_966 * _918) * min(1.0f, _956)) + _956;
      _974 = ((_966 * _919) * min(1.0f, _957)) + _957;
      _975 = ((_966 * _920) * min(1.0f, _958)) + _958;
      _979 = 1.0f / (max(_973, max(_974, _975)) + 1.0f);
      _986 = 1.0f / (max(_956, max(_957, _958)) + 1.0f);
      _997 = (((_973 * _979) + _897) - (_986 * _956));
      _998 = (((_974 * _979) + _898) - (_986 * _957));
      _999 = (((_975 * _979) + _899) - (_986 * _958));
    }
#endif
  } else {
    _997 = _897;
    _998 = _898;
    _999 = _899;
  }
  if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
    _1006 = (g_bHDR == 0);
    do {
      _1033 = _997;
      _1034 = _998;
      _1035 = _999;
      if (!(_1006 || (g_bHDR_scRGB == 0))) {
        _1020 = max(mad(0.043306104838848114f, _999, mad(0.329291969537735f, _998, (_997 * 0.6274019479751587f))), 0.0f);
        _1021 = max(mad(0.0113602289929986f, _999, mad(0.9195442795753479f, _998, (_997 * 0.06909549236297607f))), 0.0f);
        _1022 = max(mad(0.895578145980835f, _999, mad(0.08802816271781921f, _998, (_997 * 0.016393709927797318f))), 0.0f);
        _1033 = mad(-0.07283977419137955f, _1022, mad(-0.5876564383506775f, _1021, (_1020 * 1.6604962348937988f)));
        _1034 = mad(-0.008348013274371624f, _1022, mad(1.1328951120376587f, _1021, (_1020 * -0.1245470941066742f)));
        _1035 = mad(1.118751049041748f, _1022, mad(-0.10059737414121628f, _1021, (_1020 * -0.018153680488467216f)));
      }
      if ((g_bHDR_scRGB == 0) && (!_1006)) {
        _1051 = mad(0.043306104838848114f, _1035, mad(0.329291969537735f, _1034, (_1033 * 0.6274019479751587f)));
        _1052 = mad(0.0113602289929986f, _1035, mad(0.9195442795753479f, _1034, (_1033 * 0.06909549236297607f)));
        _1053 = mad(0.895578145980835f, _1035, mad(0.08802816271781921f, _1034, (_1033 * 0.016393709927797318f)));
      } else {
        _1051 = _1033;
        _1052 = _1034;
        _1053 = _1035;
      }
    } while (false);
  } else {
    _1051 = _997;
    _1052 = _998;
    _1053 = _999;
  }
  SV_Target.x = _1051;
  SV_Target.y = _1052;
  SV_Target.z = _1053;
  SV_Target.w = 1.0f;
  return SV_Target;
}

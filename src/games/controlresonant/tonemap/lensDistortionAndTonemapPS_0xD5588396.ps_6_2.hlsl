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
  float4 _20;
  bool _26;
  bool _28;
  float _37;
  float _57;
  float _58;
  float _59;
  float _97;
  float _98;
  float _99;
  float _319;
  float _320;
  float _321;
  float _418;
  float _439;
  float _463;
  float _484;
  float _508;
  float _597;
  float _598;
  float _599;
  float _644;
  float _645;
  float _646;
  float _732;
  float _743;
  float _754;
  float _796;
  float _807;
  float _818;
  float _831;
  float _832;
  float _833;
  float _838;
  float _839;
  float _840;
  float _849;
  float _850;
  float _851;
  float _949;
  float _950;
  float _951;
  float _985;
  float _986;
  float _987;
  float _1003;
  float _1004;
  float _1005;
  float _61;
  float _65;
  float _66;
  float _67;
  float _68;
  float _77;
  float _78;
  float _92;
  bool _102;
  float _118;
  float _119;
  float _120;
  float _148;
  float _149;
  float _150;
  int _154;
  int _155;
  int _156;
  float _160;
  float _161;
  float _162;
  int _167;
  int _172;
  int _177;
  bool _178;
  bool _179;
  bool _180;
  float4 _198;
  float4 _213;
  float4 _228;
  float4 _243;
  float _250;
  float _257;
  float _261;
  float _262;
  float _266;
  float _270;
  float _279;
  float _282;
  float _285;
  float _287;
  float _289;
  float _291;
  float _295;
  float _296;
  float _297;
  float _300;
  float _303;
  float _306;
  float _308;
  float _327;
  float _328;
  float _329;
  float _376;
  float _377;
  float _378;
  float _388;
  float _389;
  float _390;
  bool _391;
  float _394;
  float _426;
  bool _440;
  float _442;
  float _471;
  bool _485;
  float _487;
  float _516;
  float _533;
  float _534;
  float _535;
  bool _536;
  float _543;
  bool _556;
  float _563;
  bool _576;
  float _583;
  float _618;
  float _619;
  float _620;
  float _634;
  float _639;
  float _652;
  float _654;
  float _660;
  float _668;
  float _682;
  float _683;
  float _684;
  float _689;
  float _717;
  float _718;
  float _719;
  float _761;
  float _763;
  float _764;
  float _765;
  float _767;
  float4 _769;
  float4 _773;
  float _783;
  float _784;
  float _785;
  float _820;
  float4 _863;
  float _870;
  float _871;
  float _872;
  float _875;
  float _876;
  float _877;
  float _881;
  float _886;
  float _900;
  float _901;
  float _902;
  float _907;
  float _908;
  float _909;
  float _910;
  float _918;
  float _925;
  float _926;
  float _927;
  float _931;
  float _938;
  bool _958;
  float _972;
  float _973;
  float _974;
  _18 = g_vInvOutputRes.x * SV_Position.x;
  _19 = g_vInvOutputRes.y * SV_Position.y;
  _20 = g_tSource.Sample(g_sLinearClamp_internal, float2(_18, _19));
  _26 = (g_bPostProcessApplyTonemap != 0);
  _28 = (g_bPostProcessApplyColorGrade != 0);
  if (!(g_bPostProcessApplyTonemap == 0)) {
    _37 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
  } else {
    _37 = 1.0f;
  }
  if (_28) {
    _57 = max(_20.x, 0.0f);
    _58 = max(_20.y, 0.0f);
    _59 = max(_20.z, 0.0f);
  } else {
    _57 = _20.x;
    _58 = _20.y;
    _59 = _20.z;
  }
  _61 = g_bBrightness[1];
  _65 = exp2(g_fExposureCompensationInEV100) * _61;
  _66 = _65 * _57;
  _67 = _65 * _58;
  _68 = _65 * _59;
  if (!(g_bApplyVignette == 0)) {
    _77 = ((((g_vOverriddenAspectRatioUVScale.x * _18) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
    _78 = (((g_vOverriddenAspectRatioUVScale.y * _19) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
    _92 = saturate(exp2(log2(saturate(1.0f - sqrt((_77 * _77) + (_78 * _78))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _97 = (_92 * _66);
    _98 = (_92 * _67);
    _99 = (_92 * _68);
  } else {
    _97 = _66;
    _98 = _67;
    _99 = _68;
  }
  _102 = (g_bEnableHDRLUT == 0);
  if (!(_102 || (!_28))) {
    _118 = exp2(log2(saturate(_97 * 0.00800000037997961f)) * 0.1593017578125f);
    _119 = exp2(log2(saturate(_98 * 0.00800000037997961f)) * 0.1593017578125f);
    _120 = exp2(log2(saturate(_99 * 0.00800000037997961f)) * 0.1593017578125f);
    _148 = saturate(exp2(log2(((_118 * 18.8515625f) + 0.8359375f) / ((_118 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _149 = saturate(exp2(log2(((_119 * 18.8515625f) + 0.8359375f) / ((_119 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _150 = saturate(exp2(log2(((_120 * 18.8515625f) + 0.8359375f) / ((_120 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _154 = int(floor(_148));
    _155 = int(floor(_149));
    _156 = int(floor(_150));
    _160 = _148 - float((int)(_154));
    _161 = _149 - float((int)(_155));
    _162 = _150 - float((int)(_156));
    _167 = ((int)(uint)((int)(_162 > _160))) + ((int)(uint)((int)(_161 > _160)));
    _172 = ((int)(uint)((int)(_162 > _161))) + ((int)(uint)((int)(_160 >= _161)));
    _177 = ((int)(uint)((int)(_160 >= _162))) + ((int)(uint)((int)(_161 >= _162)));
    _178 = (_167 == 0);
    _179 = (_172 == 0);
    _180 = (_177 == 0);
    _198 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_156), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_154), (int)(0))), (int)(47))), min((int)(max((int)(_155), (int)(0))), (int)(47)), 0));
    _213 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_180))) + _156))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_178))) + _154))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_179))) + _155))), (int)(0))), (int)(47)), 0));
    _228 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_177 < (uint)2)))) + _156))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_167 < (uint)2)))) + _154))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_172 < (uint)2)))) + _155))), (int)(0))), (int)(47)), 0));
    _243 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_156 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_154 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_155 + 1u))), (int)(0))), (int)(47)), 0));
    _250 = dot(float3(_160, _161, _162), float3(((float)((bool)_178)), ((float)((bool)_179)), ((float)((bool)_180))));
    _257 = dot(float3(_160, _161, _162), float3(((float)((bool)(uint)(_167 == 2))), ((float)((bool)(uint)(_172 == 2))), ((float)((bool)(uint)(_177 == 2)))));
    _261 = (((_161 + _160) + _162) - _250) - _257;
    _262 = 1.0f - _250;
    _266 = _250 - _261;
    _270 = _261 - _257;
    _279 = (((_257 * _243.x) + (_262 * _198.x)) + (_266 * _213.x)) + (_270 * _228.x);
    _282 = (((_257 * _243.y) + (_262 * _198.y)) + (_266 * _213.y)) + (_270 * _228.y);
    _285 = (((_257 * _243.z) + (_262 * _198.z)) + (_266 * _213.z)) + (_270 * _228.z);
    _287 = mad(0.21580375730991364f, _285, mad(0.3963377773761749f, _282, _279));
    _289 = mad(-0.0638541728258133f, _285, mad(-0.10556134581565857f, _282, _279));
    _291 = mad(-1.2914855480194092f, _285, mad(-0.08948417752981186f, _282, _279));
    _295 = (_287 * _287) * _287;
    _296 = (_289 * _289) * _289;
    _297 = (_291 * _291) * _291;
    _300 = mad(0.23096993565559387f, _297, mad(-3.307711601257324f, _296, (_295 * 4.076741695404053f)));
    _303 = mad(-0.34131938219070435f, _297, mad(2.609757423400879f, _296, (_295 * -1.2684379816055298f)));
    _306 = mad(1.7076146602630615f, _297, mad(-0.7034186124801636f, _296, (_295 * -0.004196086432784796f)));
    _308 = dot(float3(_300, _303, _306), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _319 = (lerp(_308, _300, g_fTonemapSaturation));
    _320 = (lerp(_308, _303, g_fTonemapSaturation));
    _321 = (lerp(_308, _306, g_fTonemapSaturation));
  } else {
    _319 = _97;
    _320 = _98;
    _321 = _99;
  }
  if (_26) {
    do {
      _838 = _319;
      _839 = _320;
      _840 = _321;
      if (!(g_iTonemapper == 0)) {
        if (g_iTonemapper == 2) {
#if 1
          float3 agx_color = ApplyRemedyAgX(
              _319, _320, _321, _37,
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
          _838 = agx_color.x;
          _839 = agx_color.y;
          _840 = agx_color.z;
#else
          _327 = max(_319, 0.0f);
          _328 = max(_320, 0.0f);
          _329 = max(_321, 0.0f);
          _376 = (log2(max(mad(g_vAgxInsetRow0.z, _329, mad(g_vAgxInsetRow0.y, _328, (g_vAgxInsetRow0.x * _327))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _377 = (log2(max(mad(g_vAgxInsetRow1.z, _329, mad(g_vAgxInsetRow1.y, _328, (g_vAgxInsetRow1.x * _327))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _378 = (log2(max(mad(g_vAgxInsetRow2.z, _329, mad(g_vAgxInsetRow2.y, _328, (g_vAgxInsetRow2.x * _327))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          do {
            if (g_fAgxHDRRatio > 1.0f) {
              _388 = max(_376, 0.0f);
              _389 = max(_377, 0.0f);
              _390 = max(_378, 0.0f);
              _391 = (_388 >= 0.6060606241226196f);
              _394 = (_388 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_391) {
                  _418 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _394)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _394)) + -1.0f));
                } else {
                  _418 = ((0.6060606241226196f - _388) * g_fAgxSlopeOverToeScale);
                }
                _426 = _418 / exp2(log2(exp2(log2(_418) * select(_391, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_391, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_391) {
                    _439 = exp2(log2((g_fAgxHDRShoulderRange * _426) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _439 = (0.4894371032714844f - (_426 * g_fAgxToeScale));
                  }
                  _440 = (_389 >= 0.6060606241226196f);
                  _442 = (_389 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_440) {
                      _463 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _442)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _442)) + -1.0f));
                    } else {
                      _463 = ((0.6060606241226196f - _389) * g_fAgxSlopeOverToeScale);
                    }
                    _471 = _463 / exp2(log2(exp2(log2(_463) * select(_440, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_440, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_440) {
                        _484 = exp2(log2((g_fAgxHDRShoulderRange * _471) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _484 = (0.4894371032714844f - (_471 * g_fAgxToeScale));
                      }
                      _485 = (_390 >= 0.6060606241226196f);
                      _487 = (_390 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_485) {
                          _508 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _487)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _487)) + -1.0f));
                        } else {
                          _508 = ((0.6060606241226196f - _390) * g_fAgxSlopeOverToeScale);
                        }
                        _516 = _508 / exp2(log2(exp2(log2(_508) * select(_485, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_485, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        if (_485) {
                          _597 = _439;
                          _598 = _484;
                          _599 = exp2(log2((g_fAgxHDRShoulderRange * _516) + 0.18000000715255737f) * 0.4166666567325592f);
                        } else {
                          _597 = _439;
                          _598 = _484;
                          _599 = (0.4894371032714844f - (_516 * g_fAgxToeScale));
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _533 = saturate(_376);
              _534 = saturate(_377);
              _535 = saturate(_378);
              _536 = (_533 >= 0.6060606241226196f);
              _543 = abs(_533 + -0.6060606241226196f) * select(_536, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _556 = (_534 >= 0.6060606241226196f);
              _563 = abs(_534 + -0.6060606241226196f) * select(_556, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _576 = (_535 >= 0.6060606241226196f);
              _583 = abs(_535 + -0.6060606241226196f) * select(_576, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _597 = (((_543 / exp2(log2(exp2(log2(_543) * select(_536, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_536, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_536, g_fAgxShoulderScale, (-0.0f - select(_536, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _598 = (((_563 / exp2(log2(exp2(log2(_563) * select(_556, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_556, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_556, g_fAgxShoulderScale, (-0.0f - select(_556, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _599 = (((_583 / exp2(log2(exp2(log2(_583) * select(_576, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_576, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_576, g_fAgxShoulderScale, (-0.0f - select(_576, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
            }
            _618 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _599, mad(g_vAgxOutsetRow0.y, _598, (_597 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
            _619 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _599, mad(g_vAgxOutsetRow1.y, _598, (_597 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
            _620 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _599, mad(g_vAgxOutsetRow2.y, _598, (_597 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
            _838 = (mad(-0.07283977419137955f, _620, mad(-0.5876564383506775f, _619, (_618 * 1.6604962348937988f))) * _37);
            _839 = (mad(-0.008348013274371624f, _620, mad(1.1328951120376587f, _619, (_618 * -0.1245470941066742f))) * _37);
            _840 = (mad(1.118751049041748f, _620, mad(-0.10059737414121628f, _619, (_618 * -0.018153680488467216f))) * _37);
          } while (false);
#endif
        } else {
          _327 = max(_319, 0.0f);
          _328 = max(_320, 0.0f);
          _329 = max(_321, 0.0f);
          _634 = dot(float3(_327, _328, _329), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
          do {
            _644 = _327;
            _645 = _328;
            _646 = _329;
            if (!(_634 == 0.0f)) {
              _639 = max(dot(float3(_319, _320, _321), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _634;
              _644 = (_639 * _327);
              _645 = (_639 * _328);
              _646 = (_639 * _329);
            }
            _652 = max(max(_644, max(_645, _646)), 0.0f);
            _654 = 1.0f / max(_652, 1.1754943508222875e-38f);
            _660 = (pow(_652, g_vTonemapGTParams.x));
            _668 = _660 / (((pow(_660, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
            _682 = exp2(log2(_654 * _644) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
            _683 = exp2(log2(_654 * _645) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
            _684 = exp2(log2(_654 * _646) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
            _689 = log2(_668);
            _717 = saturate(exp2(log2((exp2(_689 * g_vTonemapCrosstalk.x) * (1.0f - _682)) + _682) * g_vTonemapCrosstalkSaturation.x) * _668);
            _718 = saturate(exp2(log2((exp2(_689 * g_vTonemapCrosstalk.y) * (1.0f - _683)) + _683) * g_vTonemapCrosstalkSaturation.y) * _668);
            _719 = saturate(exp2(log2((exp2(_689 * g_vTonemapCrosstalk.z) * (1.0f - _684)) + _684) * g_vTonemapCrosstalkSaturation.z) * _668);
            if (_102) {
              do {
                _831 = _717;
                _832 = _718;
                _833 = _719;
                if (_28) {
                  do {
                    [branch] if (!(_717 <= 0.0031308000907301903f)) {
                      _732 = (((pow(_717, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    }
                    else {
                      _732 = (_717 * 12.920000076293945f);
                    }
                    do {
                      [branch] if (!(_718 <= 0.0031308000907301903f)) {
                        _743 = (((pow(_718, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      }
                      else {
                        _743 = (_718 * 12.920000076293945f);
                      }
                      do {
                        [branch] if (!(_719 <= 0.0031308000907301903f)) {
                          _754 = (((pow(_719, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _754 = (_719 * 12.920000076293945f);
                        }
                        _761 = (saturate(_743) * 0.96875f) + 0.015625f;
                        _763 = max((saturate(_754) * 31.0f), 0.0f);
                        _764 = floor(_763);
                        _765 = _763 - _764;
                        _767 = (((saturate(_732) * 0.96875f) + 0.015625f) + _764) * 0.03125f;
                        _769 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_767, _761), 0.0f);
                        _773 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_767 + 0.03125f), _761), 0.0f);
                        _783 = ((_773.x - _769.x) * _765) + _769.x;
                        _784 = ((_773.y - _769.y) * _765) + _769.y;
                        _785 = ((_773.z - _769.z) * _765) + _769.z;
                        do {
                          [branch] if (!(_783 <= 0.040449999272823334f)) {
                            _796 = exp2(log2((_783 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                          }
                          else {
                            _796 = (_783 * 0.07739938050508499f);
                          }
                          do {
                            [branch] if (!(_784 <= 0.040449999272823334f)) {
                              _807 = exp2(log2((_784 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            else {
                              _807 = (_784 * 0.07739938050508499f);
                            }
                            do {
                              [branch] if (!(_785 <= 0.040449999272823334f)) {
                                _818 = exp2(log2((_785 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _818 = (_785 * 0.07739938050508499f);
                              }
                              _820 = dot(float3(_796, _807, _818), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                              _831 = (lerp(_820, _796, g_fTonemapSaturation));
                              _832 = (lerp(_820, _807, g_fTonemapSaturation));
                              _833 = (lerp(_820, _818, g_fTonemapSaturation));
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                }
                _838 = (_831 * _37);
                _839 = (_832 * _37);
                _840 = (_833 * _37);
              } while (false);
            } else {
              _838 = _717;
              _839 = _718;
              _840 = _719;
            }
          } while (false);
        }
      }
      _849 = (_838 * g_fTonemapBrightness);
      _850 = (_839 * g_fTonemapBrightness);
      _851 = (_840 * g_fTonemapBrightness);
    } while (false);
  } else {
    _849 = (_319 * _37);
    _850 = (_320 * _37);
    _851 = (_321 * _37);
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color;
    if (!(_26)) {
      grain_color = ApplyFilmGrainDirect(float3(_849, _850, _851), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _37, g_vInvOutputRes);
    } else {
      grain_color = ApplyFilmGrainReinhardDelta(float3(_849, _850, _851), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _37, g_vInvOutputRes);
    }
    _949 = grain_color.x;
    _950 = grain_color.y;
    _951 = grain_color.z;
#else
    _863 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
    _870 = (_863.x * 2.0f) + -1.0f;
    _871 = (_863.y * 2.0f) + -1.0f;
    _872 = (_863.z * 2.0f) + -1.0f;
    if (!(_26)) {
      _875 = _849 / _37;
      _876 = _850 / _37;
      _877 = _851 / _37;
      _881 = 1.0f - sqrt(max(dot(float3(_875, _876, _877), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
      _886 = g_fFilmGrainIntensity * (_37 * 5.0f);
      _949 = ((((_886 * _870) * saturate(_875)) * _881) + _849);
      _950 = ((((_886 * _871) * _881) * saturate(_876)) + _850);
      _951 = ((((_886 * _872) * _881) * saturate(_877)) + _851);
    } else {
      _900 = saturate(_849);
      _901 = saturate(_850);
      _902 = saturate(_851);
      _907 = 1.0f / max(1.1754943508222875e-38f, (1.0f - max(_900, max(_901, _902))));
      _908 = _907 * _900;
      _909 = _907 * _901;
      _910 = _907 * _902;
      _918 = ((1.0f - sqrt(dot(float3(_908, _909, _910), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)))) * 5.0f) * g_fFilmGrainIntensity;
      _925 = ((_918 * _870) * min(1.0f, _908)) + _908;
      _926 = ((_918 * _871) * min(1.0f, _909)) + _909;
      _927 = ((_918 * _872) * min(1.0f, _910)) + _910;
      _931 = 1.0f / (max(_925, max(_926, _927)) + 1.0f);
      _938 = 1.0f / (max(_908, max(_909, _910)) + 1.0f);
      _949 = (((_925 * _931) + _849) - (_938 * _908));
      _950 = (((_926 * _931) + _850) - (_938 * _909));
      _951 = (((_927 * _931) + _851) - (_938 * _910));
    }
#endif
  } else {
    _949 = _849;
    _950 = _850;
    _951 = _851;
  }
  if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
    _958 = (g_bHDR == 0);
    do {
      _985 = _949;
      _986 = _950;
      _987 = _951;
      if (!(_958 || (g_bHDR_scRGB == 0))) {
        _972 = max(mad(0.043306104838848114f, _951, mad(0.329291969537735f, _950, (_949 * 0.6274019479751587f))), 0.0f);
        _973 = max(mad(0.0113602289929986f, _951, mad(0.9195442795753479f, _950, (_949 * 0.06909549236297607f))), 0.0f);
        _974 = max(mad(0.895578145980835f, _951, mad(0.08802816271781921f, _950, (_949 * 0.016393709927797318f))), 0.0f);
        _985 = mad(-0.07283977419137955f, _974, mad(-0.5876564383506775f, _973, (_972 * 1.6604962348937988f)));
        _986 = mad(-0.008348013274371624f, _974, mad(1.1328951120376587f, _973, (_972 * -0.1245470941066742f)));
        _987 = mad(1.118751049041748f, _974, mad(-0.10059737414121628f, _973, (_972 * -0.018153680488467216f)));
      }
      if ((g_bHDR_scRGB == 0) && (!_958)) {
        _1003 = mad(0.043306104838848114f, _987, mad(0.329291969537735f, _986, (_985 * 0.6274019479751587f)));
        _1004 = mad(0.0113602289929986f, _987, mad(0.9195442795753479f, _986, (_985 * 0.06909549236297607f)));
        _1005 = mad(0.895578145980835f, _987, mad(0.08802816271781921f, _986, (_985 * 0.016393709927797318f)));
      } else {
        _1003 = _985;
        _1004 = _986;
        _1005 = _987;
      }
    } while (false);
  } else {
    _1003 = _949;
    _1004 = _950;
    _1005 = _951;
  }
  SV_Target.x = _1003;
  SV_Target.y = _1004;
  SV_Target.z = _1005;
  SV_Target.w = 1.0f;
  return SV_Target;
}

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
  float _36;
  float _56;
  float _57;
  float _58;
  float _96;
  float _97;
  float _98;
  float _318;
  float _319;
  float _320;
  float _417;
  float _438;
  float _462;
  float _483;
  float _507;
  float _596;
  float _597;
  float _598;
  float _647;
  float _648;
  float _649;
  float _734;
  float _745;
  float _756;
  float _798;
  float _809;
  float _820;
  float _833;
  float _834;
  float _835;
  float _994;
  float _995;
  float _996;
  float _1005;
  float _1006;
  float _1007;
  float _1055;
  float _1056;
  float _1057;
  float _1091;
  float _1092;
  float _1093;
  float _1109;
  float _1110;
  float _1111;
  float _60;
  float _64;
  float _65;
  float _66;
  float _67;
  float _76;
  float _77;
  float _91;
  bool _101;
  float _117;
  float _118;
  float _119;
  float _147;
  float _148;
  float _149;
  int _153;
  int _154;
  int _155;
  float _159;
  float _160;
  float _161;
  int _166;
  int _171;
  int _176;
  bool _177;
  bool _178;
  bool _179;
  float4 _197;
  float4 _212;
  float4 _227;
  float4 _242;
  float _249;
  float _256;
  float _260;
  float _261;
  float _265;
  float _269;
  float _278;
  float _281;
  float _284;
  float _286;
  float _288;
  float _290;
  float _294;
  float _295;
  float _296;
  float _299;
  float _302;
  float _305;
  float _307;
  float _351;
  float _352;
  float _353;
  float _375;
  float _376;
  float _377;
  float _387;
  float _388;
  float _389;
  bool _390;
  float _393;
  float _425;
  bool _439;
  float _441;
  float _470;
  bool _484;
  float _486;
  float _515;
  float _532;
  float _533;
  float _534;
  bool _535;
  float _542;
  bool _555;
  float _562;
  bool _575;
  float _582;
  float _617;
  float _618;
  float _619;
  float _634;
  float _635;
  float _636;
  float _637;
  float _642;
  float _655;
  float _657;
  float _663;
  float _671;
  float _685;
  float _686;
  float _687;
  float _692;
  float _720;
  float _721;
  float _722;
  float _763;
  float _765;
  float _766;
  float _767;
  float _769;
  float4 _771;
  float4 _775;
  float _785;
  float _786;
  float _787;
  float _822;
  float _844;
  float _849;
  float _851;
  float _852;
  float _853;
  float _854;
  float _864;
  float _868;
  float _917;
  float _918;
  float _919;
  float _924;
  float _937;
  float _938;
  float _939;
  float _971;
  float _973;
  float _975;
  float _976;
  float _989;
  float4 _1019;
  float _1029;
  float _1030;
  float _1031;
  float _1035;
  float _1041;
  bool _1064;
  float _1078;
  float _1079;
  float _1080;
  _18 = g_vInvOutputRes.x * SV_Position.x;
  _19 = g_vInvOutputRes.y * SV_Position.y;
  _20 = g_tSource.Sample(g_sLinearClamp_internal, float2(_18, _19));
  _26 = (g_bPostProcessApplyTonemap == 0);
  _28 = (g_bPostProcessApplyColorGrade != 0);
  if (!(_26)) {
    _36 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
  } else {
    _36 = 1.0f;
  }
  if (_28) {
    _56 = max(_20.x, 0.0f);
    _57 = max(_20.y, 0.0f);
    _58 = max(_20.z, 0.0f);
  } else {
    _56 = _20.x;
    _57 = _20.y;
    _58 = _20.z;
  }
  _60 = g_bBrightness[1];
  _64 = exp2(g_fExposureCompensationInEV100) * _60;
  _65 = _64 * _56;
  _66 = _64 * _57;
  _67 = _64 * _58;
  if (!(g_bApplyVignette == 0)) {
    _76 = ((((g_vOverriddenAspectRatioUVScale.x * _18) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
    _77 = (((g_vOverriddenAspectRatioUVScale.y * _19) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
    _91 = saturate(exp2(log2(saturate(1.0f - sqrt((_76 * _76) + (_77 * _77))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _96 = (_91 * _65);
    _97 = (_91 * _66);
    _98 = (_91 * _67);
  } else {
    _96 = _65;
    _97 = _66;
    _98 = _67;
  }
  _101 = (g_bEnableHDRLUT == 0);
  if (!(_101 || (!_28))) {
    _117 = exp2(log2(saturate(_96 * 0.00800000037997961f)) * 0.1593017578125f);
    _118 = exp2(log2(saturate(_97 * 0.00800000037997961f)) * 0.1593017578125f);
    _119 = exp2(log2(saturate(_98 * 0.00800000037997961f)) * 0.1593017578125f);
    _147 = saturate(exp2(log2(((_117 * 18.8515625f) + 0.8359375f) / ((_117 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _148 = saturate(exp2(log2(((_118 * 18.8515625f) + 0.8359375f) / ((_118 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _149 = saturate(exp2(log2(((_119 * 18.8515625f) + 0.8359375f) / ((_119 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _153 = int(floor(_147));
    _154 = int(floor(_148));
    _155 = int(floor(_149));
    _159 = _147 - float((int)(_153));
    _160 = _148 - float((int)(_154));
    _161 = _149 - float((int)(_155));
    _166 = ((int)(uint)((int)(_161 > _159))) + ((int)(uint)((int)(_160 > _159)));
    _171 = ((int)(uint)((int)(_161 > _160))) + ((int)(uint)((int)(_159 >= _160)));
    _176 = ((int)(uint)((int)(_159 >= _161))) + ((int)(uint)((int)(_160 >= _161)));
    _177 = (_166 == 0);
    _178 = (_171 == 0);
    _179 = (_176 == 0);
    _197 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_155), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_153), (int)(0))), (int)(47))), min((int)(max((int)(_154), (int)(0))), (int)(47)), 0));
    _212 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_179))) + _155))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_177))) + _153))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_178))) + _154))), (int)(0))), (int)(47)), 0));
    _227 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_176 < (uint)2)))) + _155))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_166 < (uint)2)))) + _153))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_171 < (uint)2)))) + _154))), (int)(0))), (int)(47)), 0));
    _242 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_155 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_153 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_154 + 1u))), (int)(0))), (int)(47)), 0));
    _249 = dot(float3(_159, _160, _161), float3(((float)((bool)_177)), ((float)((bool)_178)), ((float)((bool)_179))));
    _256 = dot(float3(_159, _160, _161), float3(((float)((bool)(uint)(_166 == 2))), ((float)((bool)(uint)(_171 == 2))), ((float)((bool)(uint)(_176 == 2)))));
    _260 = (((_160 + _159) + _161) - _249) - _256;
    _261 = 1.0f - _249;
    _265 = _249 - _260;
    _269 = _260 - _256;
    _278 = (((_256 * _242.x) + (_261 * _197.x)) + (_265 * _212.x)) + (_269 * _227.x);
    _281 = (((_256 * _242.y) + (_261 * _197.y)) + (_265 * _212.y)) + (_269 * _227.y);
    _284 = (((_256 * _242.z) + (_261 * _197.z)) + (_265 * _212.z)) + (_269 * _227.z);
    _286 = mad(0.21580375730991364f, _284, mad(0.3963377773761749f, _281, _278));
    _288 = mad(-0.0638541728258133f, _284, mad(-0.10556134581565857f, _281, _278));
    _290 = mad(-1.2914855480194092f, _284, mad(-0.08948417752981186f, _281, _278));
    _294 = (_286 * _286) * _286;
    _295 = (_288 * _288) * _288;
    _296 = (_290 * _290) * _290;
    _299 = mad(0.23096993565559387f, _296, mad(-3.307711601257324f, _295, (_294 * 4.076741695404053f)));
    _302 = mad(-0.34131938219070435f, _296, mad(2.609757423400879f, _295, (_294 * -1.2684379816055298f)));
    _305 = mad(1.7076146602630615f, _296, mad(-0.7034186124801636f, _295, (_294 * -0.004196086432784796f)));
    _307 = dot(float3(_299, _302, _305), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _318 = (lerp(_307, _299, g_fTonemapSaturation));
    _319 = (lerp(_307, _302, g_fTonemapSaturation));
    _320 = (lerp(_307, _305, g_fTonemapSaturation));
  } else {
    _318 = _96;
    _319 = _97;
    _320 = _98;
  }
  if (!(_26)) {
    do {
      _994 = _318;
      _995 = _319;
      _996 = _320;
      if (!(g_iTonemapper == 0)) {
        if (g_iTonemapper == 2) {
#if 1
          float3 agx_color = ApplyRemedyAgX(
              _318, _319, _320, _36,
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
          _994 = agx_color.x;
          _995 = agx_color.y;
          _996 = agx_color.z;
#else
          _351 = max(_318, 0.0f);
          _352 = max(_319, 0.0f);
          _353 = max(_320, 0.0f);
          _375 = (log2(max(mad(g_vAgxInsetRow0.z, _353, mad(g_vAgxInsetRow0.y, _352, (_351 * g_vAgxInsetRow0.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _376 = (log2(max(mad(g_vAgxInsetRow1.z, _353, mad(g_vAgxInsetRow1.y, _352, (_351 * g_vAgxInsetRow1.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _377 = (log2(max(mad(g_vAgxInsetRow2.z, _353, mad(g_vAgxInsetRow2.y, _352, (_351 * g_vAgxInsetRow2.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          do {
            if (g_fAgxHDRRatio > 1.0f) {
              _387 = max(_375, 0.0f);
              _388 = max(_376, 0.0f);
              _389 = max(_377, 0.0f);
              _390 = (_387 >= 0.6060606241226196f);
              _393 = (_387 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_390) {
                  _417 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _393)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _393)) + -1.0f));
                } else {
                  _417 = ((0.6060606241226196f - _387) * g_fAgxSlopeOverToeScale);
                }
                _425 = _417 / exp2(log2(exp2(log2(_417) * select(_390, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_390, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_390) {
                    _438 = exp2(log2((g_fAgxHDRShoulderRange * _425) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _438 = (0.4894371032714844f - (_425 * g_fAgxToeScale));
                  }
                  _439 = (_388 >= 0.6060606241226196f);
                  _441 = (_388 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_439) {
                      _462 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _441)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _441)) + -1.0f));
                    } else {
                      _462 = ((0.6060606241226196f - _388) * g_fAgxSlopeOverToeScale);
                    }
                    _470 = _462 / exp2(log2(exp2(log2(_462) * select(_439, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_439, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_439) {
                        _483 = exp2(log2((g_fAgxHDRShoulderRange * _470) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _483 = (0.4894371032714844f - (_470 * g_fAgxToeScale));
                      }
                      _484 = (_389 >= 0.6060606241226196f);
                      _486 = (_389 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_484) {
                          _507 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _486)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _486)) + -1.0f));
                        } else {
                          _507 = ((0.6060606241226196f - _389) * g_fAgxSlopeOverToeScale);
                        }
                        _515 = _507 / exp2(log2(exp2(log2(_507) * select(_484, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_484, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        if (_484) {
                          _596 = _438;
                          _597 = _483;
                          _598 = exp2(log2((g_fAgxHDRShoulderRange * _515) + 0.18000000715255737f) * 0.4166666567325592f);
                        } else {
                          _596 = _438;
                          _597 = _483;
                          _598 = (0.4894371032714844f - (_515 * g_fAgxToeScale));
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _532 = saturate(_375);
              _533 = saturate(_376);
              _534 = saturate(_377);
              _535 = (_532 >= 0.6060606241226196f);
              _542 = abs(_532 + -0.6060606241226196f) * select(_535, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _555 = (_533 >= 0.6060606241226196f);
              _562 = abs(_533 + -0.6060606241226196f) * select(_555, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _575 = (_534 >= 0.6060606241226196f);
              _582 = abs(_534 + -0.6060606241226196f) * select(_575, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _596 = (((_542 / exp2(log2(exp2(log2(_542) * select(_535, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_535, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_535, g_fAgxShoulderScale, (-0.0f - select(_535, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _597 = (((_562 / exp2(log2(exp2(log2(_562) * select(_555, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_555, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_555, g_fAgxShoulderScale, (-0.0f - select(_555, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _598 = (((_582 / exp2(log2(exp2(log2(_582) * select(_575, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_575, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_575, g_fAgxShoulderScale, (-0.0f - select(_575, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
            }
            _617 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _598, mad(g_vAgxOutsetRow0.y, _597, (_596 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
            _618 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _598, mad(g_vAgxOutsetRow1.y, _597, (_596 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
            _619 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _598, mad(g_vAgxOutsetRow2.y, _597, (_596 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
            _994 = (mad(-0.07283977419137955f, _619, mad(-0.5876564383506775f, _618, (_617 * 1.6604962348937988f))) * _36);
            _995 = (mad(-0.008348013274371624f, _619, mad(1.1328951120376587f, _618, (_617 * -0.1245470941066742f))) * _36);
            _996 = (mad(1.118751049041748f, _619, mad(-0.10059737414121628f, _618, (_617 * -0.018153680488467216f))) * _36);
          } while (false);
#endif
        } else {
          if (_101) {
            _634 = max(_318, 0.0f);
            _635 = max(_319, 0.0f);
            _636 = max(_320, 0.0f);
            _637 = dot(float3(_634, _635, _636), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            do {
              _647 = _634;
              _648 = _635;
              _649 = _636;
              if (!(_637 == 0.0f)) {
                _642 = max(dot(float3(_318, _319, _320), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _637;
                _647 = (_642 * _634);
                _648 = (_642 * _635);
                _649 = (_642 * _636);
              }
              _655 = max(max(_647, max(_648, _649)), 0.0f);
              _657 = 1.0f / max(_655, 1.1754943508222875e-38f);
              _663 = (pow(_655, g_vTonemapGTParams.x));
              _671 = _663 / (((pow(_663, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
              _685 = exp2(log2(_657 * _647) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
              _686 = exp2(log2(_657 * _648) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
              _687 = exp2(log2(_657 * _649) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
              _692 = log2(_671);
              _720 = saturate(exp2(log2((exp2(_692 * g_vTonemapCrosstalk.x) * (1.0f - _685)) + _685) * g_vTonemapCrosstalkSaturation.x) * _671);
              _721 = saturate(exp2(log2((exp2(_692 * g_vTonemapCrosstalk.y) * (1.0f - _686)) + _686) * g_vTonemapCrosstalkSaturation.y) * _671);
              _722 = saturate(exp2(log2((exp2(_692 * g_vTonemapCrosstalk.z) * (1.0f - _687)) + _687) * g_vTonemapCrosstalkSaturation.z) * _671);
              do {
                _833 = _720;
                _834 = _721;
                _835 = _722;
                if (_28) {
                  do {
                    [branch] if (!(_720 <= 0.0031308000907301903f)) {
                      _734 = (((pow(_720, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    }
                    else {
                      _734 = (_720 * 12.920000076293945f);
                    }
                    do {
                      [branch] if (!(_721 <= 0.0031308000907301903f)) {
                        _745 = (((pow(_721, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      }
                      else {
                        _745 = (_721 * 12.920000076293945f);
                      }
                      do {
                        [branch] if (!(_722 <= 0.0031308000907301903f)) {
                          _756 = (((pow(_722, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _756 = (_722 * 12.920000076293945f);
                        }
                        _763 = (saturate(_745) * 0.96875f) + 0.015625f;
                        _765 = max((saturate(_756) * 31.0f), 0.0f);
                        _766 = floor(_765);
                        _767 = _765 - _766;
                        _769 = (((saturate(_734) * 0.96875f) + 0.015625f) + _766) * 0.03125f;
                        _771 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_769, _763), 0.0f);
                        _775 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_769 + 0.03125f), _763), 0.0f);
                        _785 = ((_775.x - _771.x) * _767) + _771.x;
                        _786 = ((_775.y - _771.y) * _767) + _771.y;
                        _787 = ((_775.z - _771.z) * _767) + _771.z;
                        do {
                          [branch] if (!(_785 <= 0.040449999272823334f)) {
                            _798 = exp2(log2((_785 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                          }
                          else {
                            _798 = (_785 * 0.07739938050508499f);
                          }
                          do {
                            [branch] if (!(_786 <= 0.040449999272823334f)) {
                              _809 = exp2(log2((_786 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            else {
                              _809 = (_786 * 0.07739938050508499f);
                            }
                            do {
                              [branch] if (!(_787 <= 0.040449999272823334f)) {
                                _820 = exp2(log2((_787 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _820 = (_787 * 0.07739938050508499f);
                              }
                              _822 = dot(float3(_798, _809, _820), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                              _833 = (lerp(_822, _798, g_fTonemapSaturation));
                              _834 = (lerp(_822, _809, g_fTonemapSaturation));
                              _835 = (lerp(_822, _820, g_fTonemapSaturation));
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                }
                _994 = (_833 * _36);
                _995 = (_834 * _36);
                _996 = (_835 * _36);
              } while (false);
            } while (false);
          } else {
            _844 = g_fMaxOutputNits * 0.012500000186264515f;
            _849 = max(abs(_318), max(abs(_319), abs(_320)));
            _851 = 1.0f / max(_849, 1.1754943508222875e-38f);
            _852 = _851 * _318;
            _853 = _851 * _319;
            _854 = _851 * _320;
            _864 = (_36 * 0.18000000715255737f) * exp2(log2((pow(_849, g_vTonemapGTParams.x)) * 5.55555534362793f) * (1.0f / g_vTonemapGTParams.x));
            _868 = dot(float3((_864 * _852), (_864 * _853), (_864 * _854)), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            _917 = exp2(log2(abs(_852)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x)) * float((int)(((int)(uint)((int)(_852 > 0.0f))) - ((int)(uint)((int)(_852 < 0.0f)))));
            _918 = exp2(log2(abs(_853)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y)) * float((int)(((int)(uint)((int)(_853 > 0.0f))) - ((int)(uint)((int)(_853 < 0.0f)))));
            _919 = exp2(log2(abs(_854)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z)) * float((int)(((int)(uint)((int)(_854 > 0.0f))) - ((int)(uint)((int)(_854 < 0.0f)))));
            _924 = log2(saturate(select((_868 <= 0.0f), _868, ((1.0f - exp2(log2(exp2((_868 / _844) * -1.4426950216293335f)))) * _844)) / _844));
            _937 = (exp2(_924 * g_vTonemapCrosstalk.x) * (1.0f - _917)) + _917;
            _938 = (exp2(_924 * g_vTonemapCrosstalk.y) * (1.0f - _918)) + _918;
            _939 = (exp2(_924 * g_vTonemapCrosstalk.z) * (1.0f - _919)) + _919;
            _971 = (float((int)(((int)(uint)((int)(_937 > 0.0f))) - ((int)(uint)((int)(_937 < 0.0f))))) * _864) * exp2(log2(abs(_937)) * g_vTonemapCrosstalkSaturation.x);
            _973 = (float((int)(((int)(uint)((int)(_938 > 0.0f))) - ((int)(uint)((int)(_938 < 0.0f))))) * _864) * exp2(log2(abs(_938)) * g_vTonemapCrosstalkSaturation.y);
            _975 = (float((int)(((int)(uint)((int)(_939 > 0.0f))) - ((int)(uint)((int)(_939 < 0.0f))))) * _864) * exp2(log2(abs(_939)) * g_vTonemapCrosstalkSaturation.z);
            _976 = dot(float3(_971, _973, _975), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            _989 = select((_976 <= 0.0f), _976, ((1.0f - exp2(log2(exp2((_976 / _844) * -1.4426950216293335f)))) * _844)) * select((!(_976 == 0.0f)), (1.0f / _976), 0.0f);
            _994 = (_989 * _971);
            _995 = (_989 * _973);
            _996 = (_989 * _975);
          }
        }
      }
      _1005 = (_994 * g_fTonemapBrightness);
      _1006 = (_995 * g_fTonemapBrightness);
      _1007 = (_996 * g_fTonemapBrightness);
    } while (false);
  } else {
    _1005 = (_318 * _36);
    _1006 = (_319 * _36);
    _1007 = (_320 * _36);
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color = ApplyFilmGrainDirect(float3(_1005, _1006, _1007), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _36, g_vInvOutputRes);
    _1055 = grain_color.x;
    _1056 = grain_color.y;
    _1057 = grain_color.z;
#else
    _1019 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
    _1029 = _1005 / _36;
    _1030 = _1006 / _36;
    _1031 = _1007 / _36;
    _1035 = 1.0f - sqrt(max(dot(float3(_1029, _1030, _1031), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
    _1041 = g_fFilmGrainIntensity * (_36 * 5.0f);
    _1055 = ((((_1041 * ((_1019.x * 2.0f) + -1.0f)) * saturate(_1029)) * _1035) + _1005);
    _1056 = ((((_1041 * ((_1019.y * 2.0f) + -1.0f)) * _1035) * saturate(_1030)) + _1006);
    _1057 = ((((_1041 * ((_1019.z * 2.0f) + -1.0f)) * _1035) * saturate(_1031)) + _1007);
#endif
  } else {
    _1055 = _1005;
    _1056 = _1006;
    _1057 = _1007;
  }
  if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
    _1064 = (g_bHDR == 0);
    do {
      _1091 = _1055;
      _1092 = _1056;
      _1093 = _1057;
      if (!(_1064 || (g_bHDR_scRGB == 0))) {
        _1078 = max(mad(0.043306104838848114f, _1057, mad(0.329291969537735f, _1056, (_1055 * 0.6274019479751587f))), 0.0f);
        _1079 = max(mad(0.0113602289929986f, _1057, mad(0.9195442795753479f, _1056, (_1055 * 0.06909549236297607f))), 0.0f);
        _1080 = max(mad(0.895578145980835f, _1057, mad(0.08802816271781921f, _1056, (_1055 * 0.016393709927797318f))), 0.0f);
        _1091 = mad(-0.07283977419137955f, _1080, mad(-0.5876564383506775f, _1079, (_1078 * 1.6604962348937988f)));
        _1092 = mad(-0.008348013274371624f, _1080, mad(1.1328951120376587f, _1079, (_1078 * -0.1245470941066742f)));
        _1093 = mad(1.118751049041748f, _1080, mad(-0.10059737414121628f, _1079, (_1078 * -0.018153680488467216f)));
      }
      if ((g_bHDR_scRGB == 0) && (!_1064)) {
        _1109 = mad(0.043306104838848114f, _1093, mad(0.329291969537735f, _1092, (_1091 * 0.6274019479751587f)));
        _1110 = mad(0.0113602289929986f, _1093, mad(0.9195442795753479f, _1092, (_1091 * 0.06909549236297607f)));
        _1111 = mad(0.895578145980835f, _1093, mad(0.08802816271781921f, _1092, (_1091 * 0.016393709927797318f)));
      } else {
        _1109 = _1091;
        _1110 = _1092;
        _1111 = _1093;
      }
    } while (false);
  } else {
    _1109 = _1055;
    _1110 = _1056;
    _1111 = _1057;
  }
  SV_Target.x = _1109;
  SV_Target.y = _1110;
  SV_Target.z = _1111;
  SV_Target.w = 1.0f;
  return SV_Target;
}

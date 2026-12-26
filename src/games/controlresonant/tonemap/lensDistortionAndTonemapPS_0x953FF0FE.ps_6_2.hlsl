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
  float4 _22;
  float _35;
  float _36;
  float _37;
  float _97;
  float _98;
  float _99;
  float _113;
  float _133;
  float _134;
  float _135;
  float _173;
  float _174;
  float _175;
  float _395;
  float _396;
  float _397;
  float _494;
  float _515;
  float _539;
  float _560;
  float _584;
  float _673;
  float _674;
  float _675;
  float _720;
  float _721;
  float _722;
  float _808;
  float _819;
  float _830;
  float _872;
  float _883;
  float _894;
  float _907;
  float _908;
  float _909;
  float _914;
  float _915;
  float _916;
  float _925;
  float _926;
  float _927;
  float _1025;
  float _1026;
  float _1027;
  float _1084;
  float _1095;
  float _1106;
  float _1107;
  float _1108;
  bool _1128;
  float _1149;
  float _1150;
  float _1151;
  float _1184;
  float _1185;
  float _1186;
  float _1202;
  float _1203;
  float _1204;
  float4 _30;
  bool _39;
  uint _43;
  uint _44;
  float _52;
  float _54;
  float _55;
  float _76;
  float _77;
  float _78;
  float _80;
  float _85;
  float _89;
  bool _102;
  bool _104;
  float _137;
  float _141;
  float _142;
  float _143;
  float _144;
  float _153;
  float _154;
  float _168;
  bool _178;
  float _194;
  float _195;
  float _196;
  float _224;
  float _225;
  float _226;
  int _230;
  int _231;
  int _232;
  float _236;
  float _237;
  float _238;
  int _243;
  int _248;
  int _253;
  bool _254;
  bool _255;
  bool _256;
  float4 _274;
  float4 _289;
  float4 _304;
  float4 _319;
  float _326;
  float _333;
  float _337;
  float _338;
  float _342;
  float _346;
  float _355;
  float _358;
  float _361;
  float _363;
  float _365;
  float _367;
  float _371;
  float _372;
  float _373;
  float _376;
  float _379;
  float _382;
  float _384;
  float _403;
  float _404;
  float _405;
  float _452;
  float _453;
  float _454;
  float _464;
  float _465;
  float _466;
  bool _467;
  float _470;
  float _502;
  bool _516;
  float _518;
  float _547;
  bool _561;
  float _563;
  float _592;
  float _609;
  float _610;
  float _611;
  bool _612;
  float _619;
  bool _632;
  float _639;
  bool _652;
  float _659;
  float _694;
  float _695;
  float _696;
  float _710;
  float _715;
  float _728;
  float _730;
  float _736;
  float _744;
  float _758;
  float _759;
  float _760;
  float _765;
  float _793;
  float _794;
  float _795;
  float _837;
  float _839;
  float _840;
  float _841;
  float _843;
  float4 _845;
  float4 _849;
  float _859;
  float _860;
  float _861;
  float _896;
  float4 _939;
  float _946;
  float _947;
  float _948;
  float _951;
  float _952;
  float _953;
  float _957;
  float _962;
  float _976;
  float _977;
  float _978;
  float _983;
  float _984;
  float _985;
  float _986;
  float _994;
  float _1001;
  float _1002;
  float _1003;
  float _1007;
  float _1014;
  uint _1031;
  uint _1032;
  uint2 _1033;
  float4 _1047;
  float _1053;
  float _1055;
  float _1057;
  float _1061;
  float _1062;
  float _1063;
  float _1115;
  float _1134;
  float _1144;
  bool _1157;
  float _1171;
  float _1172;
  float _1173;
  _20 = g_vInvOutputRes.x * SV_Position.x;
  _21 = g_vInvOutputRes.y * SV_Position.y;
  _22 = g_tSource.Sample(g_sLinearClamp_internal, float2(_20, _21));
  if (!(g_bDebugReferenceImage == 0)) {
    _30 = g_tSourceReferenceImage.Sample(g_sLinearClamp_internal, float2(_20, _21));
    _35 = _30.x;
    _36 = _30.y;
    _37 = _30.z;
  } else {
    _35 = _22.x;
    _36 = _22.y;
    _37 = _22.z;
  }
  _39 = (g_bDebugLUT == 0);
  if (!(_39)) {
    _43 = (uint)(int(SV_Position.x)) + (uint)(-96);
    _44 = (uint)(int(SV_Position.y)) + (uint)(-112);
    if (((int)_44 < (int)300) && (((int)_43 < (int)500) && ((int)(_44 | _43) > (int)-1))) {
      _52 = float((int)(_43));
      _54 = _52 * 0.0020000000949949026f;
      _55 = float((int)(_44)) * 0.005333333276212215f;
      _76 = saturate(2.0f - (abs(frac(_55) + -0.5f) * 6.0f)) * 2.0f;
      _77 = saturate(2.0f - (abs(frac(_55 + 0.3333333432674408f) + -0.5f) * 6.0f)) * 2.0f;
      _78 = saturate(2.0f - (abs(frac(_55 + -0.3333333432674408f) + -0.5f) * 6.0f)) * 2.0f;
      _80 = g_bBrightness[0];
      _85 = _54 * _54;
      _89 = ((_52 * 0.25f) * (_85 * _85)) * (_80 / exp2(g_fExposureCompensationInEV100));
      _97 = ((_76 * _76) * _89);
      _98 = ((_77 * _77) * _89);
      _99 = ((_78 * _78) * _89);
    } else {
      _97 = _35;
      _98 = _36;
      _99 = _37;
    }
  } else {
    _97 = _35;
    _98 = _36;
    _99 = _37;
  }
  _102 = (g_bPostProcessApplyTonemap != 0);
  _104 = (g_bPostProcessApplyColorGrade != 0);
  if (!(g_bPostProcessApplyTonemap == 0)) {
    _113 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
  } else {
    _113 = 1.0f;
  }
  if (_104) {
    _133 = max(_97, 0.0f);
    _134 = max(_98, 0.0f);
    _135 = max(_99, 0.0f);
  } else {
    _133 = _97;
    _134 = _98;
    _135 = _99;
  }
  _137 = g_bBrightness[1];
  _141 = exp2(g_fExposureCompensationInEV100) * _137;
  _142 = _141 * _133;
  _143 = _141 * _134;
  _144 = _141 * _135;
  if (!(g_bApplyVignette == 0)) {
    _153 = ((((g_vOverriddenAspectRatioUVScale.x * _20) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
    _154 = (((g_vOverriddenAspectRatioUVScale.y * _21) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
    _168 = saturate(exp2(log2(saturate(1.0f - sqrt((_153 * _153) + (_154 * _154))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _173 = (_168 * _142);
    _174 = (_168 * _143);
    _175 = (_168 * _144);
  } else {
    _173 = _142;
    _174 = _143;
    _175 = _144;
  }
  _178 = (g_bEnableHDRLUT == 0);
  if (!(_178 || (!_104))) {
    _194 = exp2(log2(saturate(_173 * 0.00800000037997961f)) * 0.1593017578125f);
    _195 = exp2(log2(saturate(_174 * 0.00800000037997961f)) * 0.1593017578125f);
    _196 = exp2(log2(saturate(_175 * 0.00800000037997961f)) * 0.1593017578125f);
    _224 = saturate(exp2(log2(((_194 * 18.8515625f) + 0.8359375f) / ((_194 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _225 = saturate(exp2(log2(((_195 * 18.8515625f) + 0.8359375f) / ((_195 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _226 = saturate(exp2(log2(((_196 * 18.8515625f) + 0.8359375f) / ((_196 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _230 = int(floor(_224));
    _231 = int(floor(_225));
    _232 = int(floor(_226));
    _236 = _224 - float((int)(_230));
    _237 = _225 - float((int)(_231));
    _238 = _226 - float((int)(_232));
    _243 = ((int)(uint)((int)(_238 > _236))) + ((int)(uint)((int)(_237 > _236)));
    _248 = ((int)(uint)((int)(_238 > _237))) + ((int)(uint)((int)(_236 >= _237)));
    _253 = ((int)(uint)((int)(_236 >= _238))) + ((int)(uint)((int)(_237 >= _238)));
    _254 = (_243 == 0);
    _255 = (_248 == 0);
    _256 = (_253 == 0);
    _274 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_232), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_230), (int)(0))), (int)(47))), min((int)(max((int)(_231), (int)(0))), (int)(47)), 0));
    _289 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_256))) + _232))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_254))) + _230))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_255))) + _231))), (int)(0))), (int)(47)), 0));
    _304 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_253 < (uint)2)))) + _232))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_243 < (uint)2)))) + _230))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_248 < (uint)2)))) + _231))), (int)(0))), (int)(47)), 0));
    _319 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_232 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_230 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_231 + 1u))), (int)(0))), (int)(47)), 0));
    _326 = dot(float3(_236, _237, _238), float3(((float)((bool)_254)), ((float)((bool)_255)), ((float)((bool)_256))));
    _333 = dot(float3(_236, _237, _238), float3(((float)((bool)(uint)(_243 == 2))), ((float)((bool)(uint)(_248 == 2))), ((float)((bool)(uint)(_253 == 2)))));
    _337 = (((_237 + _236) + _238) - _326) - _333;
    _338 = 1.0f - _326;
    _342 = _326 - _337;
    _346 = _337 - _333;
    _355 = (((_333 * _319.x) + (_338 * _274.x)) + (_342 * _289.x)) + (_346 * _304.x);
    _358 = (((_333 * _319.y) + (_338 * _274.y)) + (_342 * _289.y)) + (_346 * _304.y);
    _361 = (((_333 * _319.z) + (_338 * _274.z)) + (_342 * _289.z)) + (_346 * _304.z);
    _363 = mad(0.21580375730991364f, _361, mad(0.3963377773761749f, _358, _355));
    _365 = mad(-0.0638541728258133f, _361, mad(-0.10556134581565857f, _358, _355));
    _367 = mad(-1.2914855480194092f, _361, mad(-0.08948417752981186f, _358, _355));
    _371 = (_363 * _363) * _363;
    _372 = (_365 * _365) * _365;
    _373 = (_367 * _367) * _367;
    _376 = mad(0.23096993565559387f, _373, mad(-3.307711601257324f, _372, (_371 * 4.076741695404053f)));
    _379 = mad(-0.34131938219070435f, _373, mad(2.609757423400879f, _372, (_371 * -1.2684379816055298f)));
    _382 = mad(1.7076146602630615f, _373, mad(-0.7034186124801636f, _372, (_371 * -0.004196086432784796f)));
    _384 = dot(float3(_376, _379, _382), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _395 = (lerp(_384, _376, g_fTonemapSaturation));
    _396 = (lerp(_384, _379, g_fTonemapSaturation));
    _397 = (lerp(_384, _382, g_fTonemapSaturation));
  } else {
    _395 = _173;
    _396 = _174;
    _397 = _175;
  }
  if (_102) {
    do {
      _914 = _395;
      _915 = _396;
      _916 = _397;
      if (!(g_iTonemapper == 0)) {
        if (g_iTonemapper == 2) {
#if 1
          float3 agx_color = ApplyRemedyAgX(
              _395, _396, _397, _113,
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
          _914 = agx_color.x;
          _915 = agx_color.y;
          _916 = agx_color.z;
#else
          _403 = max(_395, 0.0f);
          _404 = max(_396, 0.0f);
          _405 = max(_397, 0.0f);
          _452 = (log2(max(mad(g_vAgxInsetRow0.z, _405, mad(g_vAgxInsetRow0.y, _404, (g_vAgxInsetRow0.x * _403))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _453 = (log2(max(mad(g_vAgxInsetRow1.z, _405, mad(g_vAgxInsetRow1.y, _404, (g_vAgxInsetRow1.x * _403))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _454 = (log2(max(mad(g_vAgxInsetRow2.z, _405, mad(g_vAgxInsetRow2.y, _404, (g_vAgxInsetRow2.x * _403))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          do {
            if (g_fAgxHDRRatio > 1.0f) {
              _464 = max(_452, 0.0f);
              _465 = max(_453, 0.0f);
              _466 = max(_454, 0.0f);
              _467 = (_464 >= 0.6060606241226196f);
              _470 = (_464 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_467) {
                  _494 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _470)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _470)) + -1.0f));
                } else {
                  _494 = ((0.6060606241226196f - _464) * g_fAgxSlopeOverToeScale);
                }
                _502 = _494 / exp2(log2(exp2(log2(_494) * select(_467, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_467, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_467) {
                    _515 = exp2(log2((g_fAgxHDRShoulderRange * _502) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _515 = (0.4894371032714844f - (_502 * g_fAgxToeScale));
                  }
                  _516 = (_465 >= 0.6060606241226196f);
                  _518 = (_465 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_516) {
                      _539 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _518)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _518)) + -1.0f));
                    } else {
                      _539 = ((0.6060606241226196f - _465) * g_fAgxSlopeOverToeScale);
                    }
                    _547 = _539 / exp2(log2(exp2(log2(_539) * select(_516, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_516, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_516) {
                        _560 = exp2(log2((g_fAgxHDRShoulderRange * _547) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _560 = (0.4894371032714844f - (_547 * g_fAgxToeScale));
                      }
                      _561 = (_466 >= 0.6060606241226196f);
                      _563 = (_466 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_561) {
                          _584 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _563)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _563)) + -1.0f));
                        } else {
                          _584 = ((0.6060606241226196f - _466) * g_fAgxSlopeOverToeScale);
                        }
                        _592 = _584 / exp2(log2(exp2(log2(_584) * select(_561, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_561, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        if (_561) {
                          _673 = _515;
                          _674 = _560;
                          _675 = exp2(log2((g_fAgxHDRShoulderRange * _592) + 0.18000000715255737f) * 0.4166666567325592f);
                        } else {
                          _673 = _515;
                          _674 = _560;
                          _675 = (0.4894371032714844f - (_592 * g_fAgxToeScale));
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _609 = saturate(_452);
              _610 = saturate(_453);
              _611 = saturate(_454);
              _612 = (_609 >= 0.6060606241226196f);
              _619 = abs(_609 + -0.6060606241226196f) * select(_612, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _632 = (_610 >= 0.6060606241226196f);
              _639 = abs(_610 + -0.6060606241226196f) * select(_632, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _652 = (_611 >= 0.6060606241226196f);
              _659 = abs(_611 + -0.6060606241226196f) * select(_652, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _673 = (((_619 / exp2(log2(exp2(log2(_619) * select(_612, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_612, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_612, g_fAgxShoulderScale, (-0.0f - select(_612, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _674 = (((_639 / exp2(log2(exp2(log2(_639) * select(_632, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_632, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_632, g_fAgxShoulderScale, (-0.0f - select(_632, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _675 = (((_659 / exp2(log2(exp2(log2(_659) * select(_652, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_652, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_652, g_fAgxShoulderScale, (-0.0f - select(_652, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
            }
            _694 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _675, mad(g_vAgxOutsetRow0.y, _674, (_673 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
            _695 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _675, mad(g_vAgxOutsetRow1.y, _674, (_673 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
            _696 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _675, mad(g_vAgxOutsetRow2.y, _674, (_673 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
            _914 = (mad(-0.07283977419137955f, _696, mad(-0.5876564383506775f, _695, (_694 * 1.6604962348937988f))) * _113);
            _915 = (mad(-0.008348013274371624f, _696, mad(1.1328951120376587f, _695, (_694 * -0.1245470941066742f))) * _113);
            _916 = (mad(1.118751049041748f, _696, mad(-0.10059737414121628f, _695, (_694 * -0.018153680488467216f))) * _113);
          } while (false);
#endif
        } else {
          _403 = max(_395, 0.0f);
          _404 = max(_396, 0.0f);
          _405 = max(_397, 0.0f);
          _710 = dot(float3(_403, _404, _405), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
          do {
            _720 = _403;
            _721 = _404;
            _722 = _405;
            if (!(_710 == 0.0f)) {
              _715 = max(dot(float3(_395, _396, _397), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _710;
              _720 = (_715 * _403);
              _721 = (_715 * _404);
              _722 = (_715 * _405);
            }
            _728 = max(max(_720, max(_721, _722)), 0.0f);
            _730 = 1.0f / max(_728, 1.1754943508222875e-38f);
            _736 = (pow(_728, g_vTonemapGTParams.x));
            _744 = _736 / (((pow(_736, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
            _758 = exp2(log2(_730 * _720) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
            _759 = exp2(log2(_730 * _721) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
            _760 = exp2(log2(_730 * _722) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
            _765 = log2(_744);
            _793 = saturate(exp2(log2((exp2(_765 * g_vTonemapCrosstalk.x) * (1.0f - _758)) + _758) * g_vTonemapCrosstalkSaturation.x) * _744);
            _794 = saturate(exp2(log2((exp2(_765 * g_vTonemapCrosstalk.y) * (1.0f - _759)) + _759) * g_vTonemapCrosstalkSaturation.y) * _744);
            _795 = saturate(exp2(log2((exp2(_765 * g_vTonemapCrosstalk.z) * (1.0f - _760)) + _760) * g_vTonemapCrosstalkSaturation.z) * _744);
            if (_178) {
              do {
                _907 = _793;
                _908 = _794;
                _909 = _795;
                if (_104) {
                  do {
                    [branch] if (!(_793 <= 0.0031308000907301903f)) {
                      _808 = (((pow(_793, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    }
                    else {
                      _808 = (_793 * 12.920000076293945f);
                    }
                    do {
                      [branch] if (!(_794 <= 0.0031308000907301903f)) {
                        _819 = (((pow(_794, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      }
                      else {
                        _819 = (_794 * 12.920000076293945f);
                      }
                      do {
                        [branch] if (!(_795 <= 0.0031308000907301903f)) {
                          _830 = (((pow(_795, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _830 = (_795 * 12.920000076293945f);
                        }
                        _837 = (saturate(_819) * 0.96875f) + 0.015625f;
                        _839 = max((saturate(_830) * 31.0f), 0.0f);
                        _840 = floor(_839);
                        _841 = _839 - _840;
                        _843 = (((saturate(_808) * 0.96875f) + 0.015625f) + _840) * 0.03125f;
                        _845 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_843, _837), 0.0f);
                        _849 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_843 + 0.03125f), _837), 0.0f);
                        _859 = ((_849.x - _845.x) * _841) + _845.x;
                        _860 = ((_849.y - _845.y) * _841) + _845.y;
                        _861 = ((_849.z - _845.z) * _841) + _845.z;
                        do {
                          [branch] if (!(_859 <= 0.040449999272823334f)) {
                            _872 = exp2(log2((_859 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                          }
                          else {
                            _872 = (_859 * 0.07739938050508499f);
                          }
                          do {
                            [branch] if (!(_860 <= 0.040449999272823334f)) {
                              _883 = exp2(log2((_860 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            else {
                              _883 = (_860 * 0.07739938050508499f);
                            }
                            do {
                              [branch] if (!(_861 <= 0.040449999272823334f)) {
                                _894 = exp2(log2((_861 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _894 = (_861 * 0.07739938050508499f);
                              }
                              _896 = dot(float3(_872, _883, _894), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                              _907 = (lerp(_896, _872, g_fTonemapSaturation));
                              _908 = (lerp(_896, _883, g_fTonemapSaturation));
                              _909 = (lerp(_896, _894, g_fTonemapSaturation));
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                }
                _914 = (_907 * _113);
                _915 = (_908 * _113);
                _916 = (_909 * _113);
              } while (false);
            } else {
              _914 = _793;
              _915 = _794;
              _916 = _795;
            }
          } while (false);
        }
      }
      _925 = (_914 * g_fTonemapBrightness);
      _926 = (_915 * g_fTonemapBrightness);
      _927 = (_916 * g_fTonemapBrightness);
    } while (false);
  } else {
    _925 = (_395 * _113);
    _926 = (_396 * _113);
    _927 = (_397 * _113);
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color;
    if (!(_102)) {
      grain_color = ApplyFilmGrainDirect(float3(_925, _926, _927), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _113, g_vInvOutputRes);
    } else {
      grain_color = ApplyFilmGrainReinhardDelta(float3(_925, _926, _927), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _113, g_vInvOutputRes);
    }
    _1025 = grain_color.x;
    _1026 = grain_color.y;
    _1027 = grain_color.z;
#else
    _939 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
    _946 = (_939.x * 2.0f) + -1.0f;
    _947 = (_939.y * 2.0f) + -1.0f;
    _948 = (_939.z * 2.0f) + -1.0f;
    if (!(_102)) {
      _951 = _925 / _113;
      _952 = _926 / _113;
      _953 = _927 / _113;
      _957 = 1.0f - sqrt(max(dot(float3(_951, _952, _953), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
      _962 = g_fFilmGrainIntensity * (_113 * 5.0f);
      _1025 = ((((_962 * _946) * saturate(_951)) * _957) + _925);
      _1026 = ((((_962 * _947) * _957) * saturate(_952)) + _926);
      _1027 = ((((_962 * _948) * _957) * saturate(_953)) + _927);
    } else {
      _976 = saturate(_925);
      _977 = saturate(_926);
      _978 = saturate(_927);
      _983 = 1.0f / max(1.1754943508222875e-38f, (1.0f - max(_976, max(_977, _978))));
      _984 = _983 * _976;
      _985 = _983 * _977;
      _986 = _983 * _978;
      _994 = ((1.0f - sqrt(dot(float3(_984, _985, _986), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)))) * 5.0f) * g_fFilmGrainIntensity;
      _1001 = ((_994 * _946) * min(1.0f, _984)) + _984;
      _1002 = ((_994 * _947) * min(1.0f, _985)) + _985;
      _1003 = ((_994 * _948) * min(1.0f, _986)) + _986;
      _1007 = 1.0f / (max(_1001, max(_1002, _1003)) + 1.0f);
      _1014 = 1.0f / (max(_984, max(_985, _986)) + 1.0f);
      _1025 = (((_1001 * _1007) + _925) - (_1014 * _984));
      _1026 = (((_1002 * _1007) + _926) - (_1014 * _985));
      _1027 = (((_1003 * _1007) + _927) - (_1014 * _986));
    }
#endif
  } else {
    _1025 = _925;
    _1026 = _926;
    _1027 = _927;
  }
  if (!(_39)) {
    _1031 = (uint)(int(SV_Position.x)) + (uint)(-96);
    _1032 = (uint)(int(SV_Position.y)) + (uint)(-48);
    uint2 _1033;
    g_tBaseColorCorrectionMap.GetDimensions(_1033.x, _1033.y);
    if (((int)_1032 < (int)int(float((int)((int)(_1033.y))))) && (((int)(_1032 | _1031) > (int)-1) && ((int)_1031 < (int)int(float((int)((int)(_1033.x))))))) {
      _1047 = g_tBaseColorCorrectionMap.Load(int3(_1031, _1032, 0));
      if (!(_178)) {
        _1053 = mad(0.21580375730991364f, _1047.z, mad(0.3963377773761749f, _1047.y, _1047.x));
        _1055 = mad(-0.0638541728258133f, _1047.z, mad(-0.10556134581565857f, _1047.y, _1047.x));
        _1057 = mad(-1.2914855480194092f, _1047.z, mad(-0.08948417752981186f, _1047.y, _1047.x));
        _1061 = (_1053 * _1053) * _1053;
        _1062 = (_1055 * _1055) * _1055;
        _1063 = (_1057 * _1057) * _1057;
        _1106 = mad(0.23096993565559387f, _1063, mad(-3.307711601257324f, _1062, (_1061 * 4.076741695404053f)));
        _1107 = mad(-0.34131938219070435f, _1063, mad(2.609757423400879f, _1062, (_1061 * -1.2684379816055298f)));
        _1108 = mad(1.7076146602630615f, _1063, mad(-0.7034186124801636f, _1062, (_1061 * -0.004196086432784796f)));
      } else {
        do {
          [branch] if (!(_1047.x <= 0.040449999272823334f)) {
            _1084 = exp2(log2((_1047.x + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
          }
          else {
            _1084 = (_1047.x * 0.07739938050508499f);
          }
          do {
            [branch] if (!(_1047.y <= 0.040449999272823334f)) {
              _1095 = exp2(log2((_1047.y + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
            }
            else {
              _1095 = (_1047.y * 0.07739938050508499f);
            }
            [branch] if (!(_1047.z <= 0.040449999272823334f)) {
              _1106 = _1084;
              _1107 = _1095;
              _1108 = exp2(log2((_1047.z + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
            }
            else {
              _1106 = _1084;
              _1107 = _1095;
              _1108 = (_1047.z * 0.07739938050508499f);
            }
          } while (false);
        } while (false);
      }
    } else {
      _1106 = _1025;
      _1107 = _1026;
      _1108 = _1027;
    }
  } else {
    _1106 = _1025;
    _1107 = _1026;
    _1108 = _1027;
  }
  if (!(g_bDebugValidateOutputRange == 0)) {
    _1115 = max(1.0f, (g_fMaxOutputNits * 0.012500000186264515f));
    do {
      _1128 = true;
      if (!(((_1106 < 0.0f) || (_1107 < 0.0f)) || (_1108 < 0.0f))) {
        _1128 = ((_1108 > _1115) || ((_1106 > _1115) || (_1107 > _1115)));
      }
      if (_1128) {
        _1134 = float((int)(int(g_fRealTime * 15.0f)));
        _1144 = select((((((int)((uint)(int(SV_Position.y - _1134)) / 5u)) ^ ((int)((uint)(int(SV_Position.x - _1134)) / 5u))) & 1) == 0), 1.0f, 0.0f);
        _1149 = (_1144 * _1106);
        _1150 = (_1144 * _1107);
        _1151 = (_1144 * _1108);
      } else {
        _1149 = _1106;
        _1150 = _1107;
        _1151 = _1108;
      }
    } while (false);
  } else {
    _1149 = _1106;
    _1150 = _1107;
    _1151 = _1108;
  }
  if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
    _1157 = (g_bHDR == 0);
    do {
      _1184 = _1149;
      _1185 = _1150;
      _1186 = _1151;
      if (!(_1157 || (g_bHDR_scRGB == 0))) {
        _1171 = max(mad(0.043306104838848114f, _1151, mad(0.329291969537735f, _1150, (_1149 * 0.6274019479751587f))), 0.0f);
        _1172 = max(mad(0.0113602289929986f, _1151, mad(0.9195442795753479f, _1150, (_1149 * 0.06909549236297607f))), 0.0f);
        _1173 = max(mad(0.895578145980835f, _1151, mad(0.08802816271781921f, _1150, (_1149 * 0.016393709927797318f))), 0.0f);
        _1184 = mad(-0.07283977419137955f, _1173, mad(-0.5876564383506775f, _1172, (_1171 * 1.6604962348937988f)));
        _1185 = mad(-0.008348013274371624f, _1173, mad(1.1328951120376587f, _1172, (_1171 * -0.1245470941066742f)));
        _1186 = mad(1.118751049041748f, _1173, mad(-0.10059737414121628f, _1172, (_1171 * -0.018153680488467216f)));
      }
      if ((g_bHDR_scRGB == 0) && (!_1157)) {
        _1202 = mad(0.043306104838848114f, _1186, mad(0.329291969537735f, _1185, (_1184 * 0.6274019479751587f)));
        _1203 = mad(0.0113602289929986f, _1186, mad(0.9195442795753479f, _1185, (_1184 * 0.06909549236297607f)));
        _1204 = mad(0.895578145980835f, _1186, mad(0.08802816271781921f, _1185, (_1184 * 0.016393709927797318f)));
      } else {
        _1202 = _1184;
        _1203 = _1185;
        _1204 = _1186;
      }
    } while (false);
  } else {
    _1202 = _1149;
    _1203 = _1150;
    _1204 = _1151;
  }
  SV_Target.x = _1202;
  SV_Target.y = _1203;
  SV_Target.z = _1204;
  SV_Target.w = 1.0f;
  return SV_Target;
}

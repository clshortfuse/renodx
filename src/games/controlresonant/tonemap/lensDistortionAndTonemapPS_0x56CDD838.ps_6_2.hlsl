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
  float _112;
  float _132;
  float _133;
  float _134;
  float _172;
  float _173;
  float _174;
  float _394;
  float _395;
  float _396;
  float _493;
  float _514;
  float _538;
  float _559;
  float _583;
  float _672;
  float _673;
  float _674;
  float _723;
  float _724;
  float _725;
  float _810;
  float _821;
  float _832;
  float _874;
  float _885;
  float _896;
  float _909;
  float _910;
  float _911;
  float _1070;
  float _1071;
  float _1072;
  float _1081;
  float _1082;
  float _1083;
  float _1131;
  float _1132;
  float _1133;
  float _1190;
  float _1201;
  float _1212;
  float _1213;
  float _1214;
  bool _1243;
  float _1264;
  float _1265;
  float _1266;
  float _1299;
  float _1300;
  float _1301;
  float _1317;
  float _1318;
  float _1319;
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
  float _136;
  float _140;
  float _141;
  float _142;
  float _143;
  float _152;
  float _153;
  float _167;
  bool _177;
  float _193;
  float _194;
  float _195;
  float _223;
  float _224;
  float _225;
  int _229;
  int _230;
  int _231;
  float _235;
  float _236;
  float _237;
  int _242;
  int _247;
  int _252;
  bool _253;
  bool _254;
  bool _255;
  float4 _273;
  float4 _288;
  float4 _303;
  float4 _318;
  float _325;
  float _332;
  float _336;
  float _337;
  float _341;
  float _345;
  float _354;
  float _357;
  float _360;
  float _362;
  float _364;
  float _366;
  float _370;
  float _371;
  float _372;
  float _375;
  float _378;
  float _381;
  float _383;
  float _427;
  float _428;
  float _429;
  float _451;
  float _452;
  float _453;
  float _463;
  float _464;
  float _465;
  bool _466;
  float _469;
  float _501;
  bool _515;
  float _517;
  float _546;
  bool _560;
  float _562;
  float _591;
  float _608;
  float _609;
  float _610;
  bool _611;
  float _618;
  bool _631;
  float _638;
  bool _651;
  float _658;
  float _693;
  float _694;
  float _695;
  float _710;
  float _711;
  float _712;
  float _713;
  float _718;
  float _731;
  float _733;
  float _739;
  float _747;
  float _761;
  float _762;
  float _763;
  float _768;
  float _796;
  float _797;
  float _798;
  float _839;
  float _841;
  float _842;
  float _843;
  float _845;
  float4 _847;
  float4 _851;
  float _861;
  float _862;
  float _863;
  float _898;
  float _920;
  float _925;
  float _927;
  float _928;
  float _929;
  float _930;
  float _940;
  float _944;
  float _993;
  float _994;
  float _995;
  float _1000;
  float _1013;
  float _1014;
  float _1015;
  float _1047;
  float _1049;
  float _1051;
  float _1052;
  float _1065;
  float4 _1095;
  float _1105;
  float _1106;
  float _1107;
  float _1111;
  float _1117;
  uint _1137;
  uint _1138;
  uint2 _1139;
  float4 _1153;
  float _1159;
  float _1161;
  float _1163;
  float _1167;
  float _1168;
  float _1169;
  float _1220;
  float _1223;
  float _1226;
  float _1230;
  float _1249;
  float _1259;
  bool _1272;
  float _1286;
  float _1287;
  float _1288;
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
  _102 = (g_bPostProcessApplyTonemap == 0);
  _104 = (g_bPostProcessApplyColorGrade != 0);
  if (!(_102)) {
    _112 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
  } else {
    _112 = 1.0f;
  }
  if (_104) {
    _132 = max(_97, 0.0f);
    _133 = max(_98, 0.0f);
    _134 = max(_99, 0.0f);
  } else {
    _132 = _97;
    _133 = _98;
    _134 = _99;
  }
  _136 = g_bBrightness[1];
  _140 = exp2(g_fExposureCompensationInEV100) * _136;
  _141 = _140 * _132;
  _142 = _140 * _133;
  _143 = _140 * _134;
  if (!(g_bApplyVignette == 0)) {
    _152 = ((((g_vOverriddenAspectRatioUVScale.x * _20) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
    _153 = (((g_vOverriddenAspectRatioUVScale.y * _21) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
    _167 = saturate(exp2(log2(saturate(1.0f - sqrt((_152 * _152) + (_153 * _153))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _172 = (_167 * _141);
    _173 = (_167 * _142);
    _174 = (_167 * _143);
  } else {
    _172 = _141;
    _173 = _142;
    _174 = _143;
  }
  _177 = (g_bEnableHDRLUT == 0);
  if (!(_177 || (!_104))) {
    _193 = exp2(log2(saturate(_172 * 0.00800000037997961f)) * 0.1593017578125f);
    _194 = exp2(log2(saturate(_173 * 0.00800000037997961f)) * 0.1593017578125f);
    _195 = exp2(log2(saturate(_174 * 0.00800000037997961f)) * 0.1593017578125f);
    _223 = saturate(exp2(log2(((_193 * 18.8515625f) + 0.8359375f) / ((_193 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _224 = saturate(exp2(log2(((_194 * 18.8515625f) + 0.8359375f) / ((_194 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _225 = saturate(exp2(log2(((_195 * 18.8515625f) + 0.8359375f) / ((_195 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _229 = int(floor(_223));
    _230 = int(floor(_224));
    _231 = int(floor(_225));
    _235 = _223 - float((int)(_229));
    _236 = _224 - float((int)(_230));
    _237 = _225 - float((int)(_231));
    _242 = ((int)(uint)((int)(_237 > _235))) + ((int)(uint)((int)(_236 > _235)));
    _247 = ((int)(uint)((int)(_237 > _236))) + ((int)(uint)((int)(_235 >= _236)));
    _252 = ((int)(uint)((int)(_235 >= _237))) + ((int)(uint)((int)(_236 >= _237)));
    _253 = (_242 == 0);
    _254 = (_247 == 0);
    _255 = (_252 == 0);
    _273 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_231), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_229), (int)(0))), (int)(47))), min((int)(max((int)(_230), (int)(0))), (int)(47)), 0));
    _288 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_255))) + _231))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_253))) + _229))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_254))) + _230))), (int)(0))), (int)(47)), 0));
    _303 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_252 < (uint)2)))) + _231))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_242 < (uint)2)))) + _229))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_247 < (uint)2)))) + _230))), (int)(0))), (int)(47)), 0));
    _318 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_231 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_229 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_230 + 1u))), (int)(0))), (int)(47)), 0));
    _325 = dot(float3(_235, _236, _237), float3(((float)((bool)_253)), ((float)((bool)_254)), ((float)((bool)_255))));
    _332 = dot(float3(_235, _236, _237), float3(((float)((bool)(uint)(_242 == 2))), ((float)((bool)(uint)(_247 == 2))), ((float)((bool)(uint)(_252 == 2)))));
    _336 = (((_236 + _235) + _237) - _325) - _332;
    _337 = 1.0f - _325;
    _341 = _325 - _336;
    _345 = _336 - _332;
    _354 = (((_332 * _318.x) + (_337 * _273.x)) + (_341 * _288.x)) + (_345 * _303.x);
    _357 = (((_332 * _318.y) + (_337 * _273.y)) + (_341 * _288.y)) + (_345 * _303.y);
    _360 = (((_332 * _318.z) + (_337 * _273.z)) + (_341 * _288.z)) + (_345 * _303.z);
    _362 = mad(0.21580375730991364f, _360, mad(0.3963377773761749f, _357, _354));
    _364 = mad(-0.0638541728258133f, _360, mad(-0.10556134581565857f, _357, _354));
    _366 = mad(-1.2914855480194092f, _360, mad(-0.08948417752981186f, _357, _354));
    _370 = (_362 * _362) * _362;
    _371 = (_364 * _364) * _364;
    _372 = (_366 * _366) * _366;
    _375 = mad(0.23096993565559387f, _372, mad(-3.307711601257324f, _371, (_370 * 4.076741695404053f)));
    _378 = mad(-0.34131938219070435f, _372, mad(2.609757423400879f, _371, (_370 * -1.2684379816055298f)));
    _381 = mad(1.7076146602630615f, _372, mad(-0.7034186124801636f, _371, (_370 * -0.004196086432784796f)));
    _383 = dot(float3(_375, _378, _381), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _394 = (lerp(_383, _375, g_fTonemapSaturation));
    _395 = (lerp(_383, _378, g_fTonemapSaturation));
    _396 = (lerp(_383, _381, g_fTonemapSaturation));
  } else {
    _394 = _172;
    _395 = _173;
    _396 = _174;
  }
  if (!(_102)) {
    do {
      _1070 = _394;
      _1071 = _395;
      _1072 = _396;
      if (!(g_iTonemapper == 0)) {
        if (g_iTonemapper == 2) {
#if 1
          float3 agx_color = ApplyRemedyAgX(
              _394, _395, _396, _112,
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
          _1070 = agx_color.x;
          _1071 = agx_color.y;
          _1072 = agx_color.z;
#else
          _427 = max(_394, 0.0f);
          _428 = max(_395, 0.0f);
          _429 = max(_396, 0.0f);
          _451 = (log2(max(mad(g_vAgxInsetRow0.z, _429, mad(g_vAgxInsetRow0.y, _428, (_427 * g_vAgxInsetRow0.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _452 = (log2(max(mad(g_vAgxInsetRow1.z, _429, mad(g_vAgxInsetRow1.y, _428, (_427 * g_vAgxInsetRow1.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _453 = (log2(max(mad(g_vAgxInsetRow2.z, _429, mad(g_vAgxInsetRow2.y, _428, (_427 * g_vAgxInsetRow2.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          do {
            if (g_fAgxHDRRatio > 1.0f) {
              _463 = max(_451, 0.0f);
              _464 = max(_452, 0.0f);
              _465 = max(_453, 0.0f);
              _466 = (_463 >= 0.6060606241226196f);
              _469 = (_463 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_466) {
                  _493 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _469)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _469)) + -1.0f));
                } else {
                  _493 = ((0.6060606241226196f - _463) * g_fAgxSlopeOverToeScale);
                }
                _501 = _493 / exp2(log2(exp2(log2(_493) * select(_466, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_466, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_466) {
                    _514 = exp2(log2((g_fAgxHDRShoulderRange * _501) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _514 = (0.4894371032714844f - (_501 * g_fAgxToeScale));
                  }
                  _515 = (_464 >= 0.6060606241226196f);
                  _517 = (_464 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_515) {
                      _538 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _517)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _517)) + -1.0f));
                    } else {
                      _538 = ((0.6060606241226196f - _464) * g_fAgxSlopeOverToeScale);
                    }
                    _546 = _538 / exp2(log2(exp2(log2(_538) * select(_515, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_515, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_515) {
                        _559 = exp2(log2((g_fAgxHDRShoulderRange * _546) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _559 = (0.4894371032714844f - (_546 * g_fAgxToeScale));
                      }
                      _560 = (_465 >= 0.6060606241226196f);
                      _562 = (_465 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_560) {
                          _583 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _562)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _562)) + -1.0f));
                        } else {
                          _583 = ((0.6060606241226196f - _465) * g_fAgxSlopeOverToeScale);
                        }
                        _591 = _583 / exp2(log2(exp2(log2(_583) * select(_560, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_560, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        if (_560) {
                          _672 = _514;
                          _673 = _559;
                          _674 = exp2(log2((g_fAgxHDRShoulderRange * _591) + 0.18000000715255737f) * 0.4166666567325592f);
                        } else {
                          _672 = _514;
                          _673 = _559;
                          _674 = (0.4894371032714844f - (_591 * g_fAgxToeScale));
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _608 = saturate(_451);
              _609 = saturate(_452);
              _610 = saturate(_453);
              _611 = (_608 >= 0.6060606241226196f);
              _618 = abs(_608 + -0.6060606241226196f) * select(_611, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _631 = (_609 >= 0.6060606241226196f);
              _638 = abs(_609 + -0.6060606241226196f) * select(_631, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _651 = (_610 >= 0.6060606241226196f);
              _658 = abs(_610 + -0.6060606241226196f) * select(_651, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _672 = (((_618 / exp2(log2(exp2(log2(_618) * select(_611, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_611, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_611, g_fAgxShoulderScale, (-0.0f - select(_611, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _673 = (((_638 / exp2(log2(exp2(log2(_638) * select(_631, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_631, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_631, g_fAgxShoulderScale, (-0.0f - select(_631, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _674 = (((_658 / exp2(log2(exp2(log2(_658) * select(_651, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_651, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_651, g_fAgxShoulderScale, (-0.0f - select(_651, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
            }
            _693 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _674, mad(g_vAgxOutsetRow0.y, _673, (_672 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
            _694 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _674, mad(g_vAgxOutsetRow1.y, _673, (_672 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
            _695 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _674, mad(g_vAgxOutsetRow2.y, _673, (_672 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
            _1070 = (mad(-0.07283977419137955f, _695, mad(-0.5876564383506775f, _694, (_693 * 1.6604962348937988f))) * _112);
            _1071 = (mad(-0.008348013274371624f, _695, mad(1.1328951120376587f, _694, (_693 * -0.1245470941066742f))) * _112);
            _1072 = (mad(1.118751049041748f, _695, mad(-0.10059737414121628f, _694, (_693 * -0.018153680488467216f))) * _112);
          } while (false);
#endif
        } else {
          if (_177) {
            _710 = max(_394, 0.0f);
            _711 = max(_395, 0.0f);
            _712 = max(_396, 0.0f);
            _713 = dot(float3(_710, _711, _712), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            do {
              _723 = _710;
              _724 = _711;
              _725 = _712;
              if (!(_713 == 0.0f)) {
                _718 = max(dot(float3(_394, _395, _396), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _713;
                _723 = (_718 * _710);
                _724 = (_718 * _711);
                _725 = (_718 * _712);
              }
              _731 = max(max(_723, max(_724, _725)), 0.0f);
              _733 = 1.0f / max(_731, 1.1754943508222875e-38f);
              _739 = (pow(_731, g_vTonemapGTParams.x));
              _747 = _739 / (((pow(_739, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
              _761 = exp2(log2(_733 * _723) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
              _762 = exp2(log2(_733 * _724) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
              _763 = exp2(log2(_733 * _725) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
              _768 = log2(_747);
              _796 = saturate(exp2(log2((exp2(_768 * g_vTonemapCrosstalk.x) * (1.0f - _761)) + _761) * g_vTonemapCrosstalkSaturation.x) * _747);
              _797 = saturate(exp2(log2((exp2(_768 * g_vTonemapCrosstalk.y) * (1.0f - _762)) + _762) * g_vTonemapCrosstalkSaturation.y) * _747);
              _798 = saturate(exp2(log2((exp2(_768 * g_vTonemapCrosstalk.z) * (1.0f - _763)) + _763) * g_vTonemapCrosstalkSaturation.z) * _747);
              do {
                _909 = _796;
                _910 = _797;
                _911 = _798;
                if (_104) {
                  do {
                    [branch] if (!(_796 <= 0.0031308000907301903f)) {
                      _810 = (((pow(_796, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    }
                    else {
                      _810 = (_796 * 12.920000076293945f);
                    }
                    do {
                      [branch] if (!(_797 <= 0.0031308000907301903f)) {
                        _821 = (((pow(_797, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      }
                      else {
                        _821 = (_797 * 12.920000076293945f);
                      }
                      do {
                        [branch] if (!(_798 <= 0.0031308000907301903f)) {
                          _832 = (((pow(_798, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _832 = (_798 * 12.920000076293945f);
                        }
                        _839 = (saturate(_821) * 0.96875f) + 0.015625f;
                        _841 = max((saturate(_832) * 31.0f), 0.0f);
                        _842 = floor(_841);
                        _843 = _841 - _842;
                        _845 = (((saturate(_810) * 0.96875f) + 0.015625f) + _842) * 0.03125f;
                        _847 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_845, _839), 0.0f);
                        _851 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_845 + 0.03125f), _839), 0.0f);
                        _861 = ((_851.x - _847.x) * _843) + _847.x;
                        _862 = ((_851.y - _847.y) * _843) + _847.y;
                        _863 = ((_851.z - _847.z) * _843) + _847.z;
                        do {
                          [branch] if (!(_861 <= 0.040449999272823334f)) {
                            _874 = exp2(log2((_861 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                          }
                          else {
                            _874 = (_861 * 0.07739938050508499f);
                          }
                          do {
                            [branch] if (!(_862 <= 0.040449999272823334f)) {
                              _885 = exp2(log2((_862 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            else {
                              _885 = (_862 * 0.07739938050508499f);
                            }
                            do {
                              [branch] if (!(_863 <= 0.040449999272823334f)) {
                                _896 = exp2(log2((_863 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _896 = (_863 * 0.07739938050508499f);
                              }
                              _898 = dot(float3(_874, _885, _896), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                              _909 = (lerp(_898, _874, g_fTonemapSaturation));
                              _910 = (lerp(_898, _885, g_fTonemapSaturation));
                              _911 = (lerp(_898, _896, g_fTonemapSaturation));
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                }
                _1070 = (_909 * _112);
                _1071 = (_910 * _112);
                _1072 = (_911 * _112);
              } while (false);
            } while (false);
          } else {
            _920 = g_fMaxOutputNits * 0.012500000186264515f;
            _925 = max(abs(_394), max(abs(_395), abs(_396)));
            _927 = 1.0f / max(_925, 1.1754943508222875e-38f);
            _928 = _927 * _394;
            _929 = _927 * _395;
            _930 = _927 * _396;
            _940 = (_112 * 0.18000000715255737f) * exp2(log2((pow(_925, g_vTonemapGTParams.x)) * 5.55555534362793f) * (1.0f / g_vTonemapGTParams.x));
            _944 = dot(float3((_940 * _928), (_940 * _929), (_940 * _930)), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            _993 = exp2(log2(abs(_928)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x)) * float((int)(((int)(uint)((int)(_928 > 0.0f))) - ((int)(uint)((int)(_928 < 0.0f)))));
            _994 = exp2(log2(abs(_929)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y)) * float((int)(((int)(uint)((int)(_929 > 0.0f))) - ((int)(uint)((int)(_929 < 0.0f)))));
            _995 = exp2(log2(abs(_930)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z)) * float((int)(((int)(uint)((int)(_930 > 0.0f))) - ((int)(uint)((int)(_930 < 0.0f)))));
            _1000 = log2(saturate(select((_944 <= 0.0f), _944, ((1.0f - exp2(log2(exp2((_944 / _920) * -1.4426950216293335f)))) * _920)) / _920));
            _1013 = (exp2(_1000 * g_vTonemapCrosstalk.x) * (1.0f - _993)) + _993;
            _1014 = (exp2(_1000 * g_vTonemapCrosstalk.y) * (1.0f - _994)) + _994;
            _1015 = (exp2(_1000 * g_vTonemapCrosstalk.z) * (1.0f - _995)) + _995;
            _1047 = (float((int)(((int)(uint)((int)(_1013 > 0.0f))) - ((int)(uint)((int)(_1013 < 0.0f))))) * _940) * exp2(log2(abs(_1013)) * g_vTonemapCrosstalkSaturation.x);
            _1049 = (float((int)(((int)(uint)((int)(_1014 > 0.0f))) - ((int)(uint)((int)(_1014 < 0.0f))))) * _940) * exp2(log2(abs(_1014)) * g_vTonemapCrosstalkSaturation.y);
            _1051 = (float((int)(((int)(uint)((int)(_1015 > 0.0f))) - ((int)(uint)((int)(_1015 < 0.0f))))) * _940) * exp2(log2(abs(_1015)) * g_vTonemapCrosstalkSaturation.z);
            _1052 = dot(float3(_1047, _1049, _1051), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
            _1065 = select((_1052 <= 0.0f), _1052, ((1.0f - exp2(log2(exp2((_1052 / _920) * -1.4426950216293335f)))) * _920)) * select((!(_1052 == 0.0f)), (1.0f / _1052), 0.0f);
            _1070 = (_1065 * _1047);
            _1071 = (_1065 * _1049);
            _1072 = (_1065 * _1051);
          }
        }
      }
      _1081 = (_1070 * g_fTonemapBrightness);
      _1082 = (_1071 * g_fTonemapBrightness);
      _1083 = (_1072 * g_fTonemapBrightness);
    } while (false);
  } else {
    _1081 = (_394 * _112);
    _1082 = (_395 * _112);
    _1083 = (_396 * _112);
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color = ApplyFilmGrainDirect(float3(_1081, _1082, _1083), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _112, g_vInvOutputRes);
    _1131 = grain_color.x;
    _1132 = grain_color.y;
    _1133 = grain_color.z;
#else
    _1095 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
    _1105 = _1081 / _112;
    _1106 = _1082 / _112;
    _1107 = _1083 / _112;
    _1111 = 1.0f - sqrt(max(dot(float3(_1105, _1106, _1107), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
    _1117 = g_fFilmGrainIntensity * (_112 * 5.0f);
    _1131 = ((((_1117 * ((_1095.x * 2.0f) + -1.0f)) * saturate(_1105)) * _1111) + _1081);
    _1132 = ((((_1117 * ((_1095.y * 2.0f) + -1.0f)) * _1111) * saturate(_1106)) + _1082);
    _1133 = ((((_1117 * ((_1095.z * 2.0f) + -1.0f)) * _1111) * saturate(_1107)) + _1083);
#endif
  } else {
    _1131 = _1081;
    _1132 = _1082;
    _1133 = _1083;
  }
  if (!(_39)) {
    _1137 = (uint)(int(SV_Position.x)) + (uint)(-96);
    _1138 = (uint)(int(SV_Position.y)) + (uint)(-48);
    uint2 _1139;
    g_tBaseColorCorrectionMap.GetDimensions(_1139.x, _1139.y);
    if (((int)_1138 < (int)int(float((int)((int)(_1139.y))))) && (((int)(_1138 | _1137) > (int)-1) && ((int)_1137 < (int)int(float((int)((int)(_1139.x))))))) {
      _1153 = g_tBaseColorCorrectionMap.Load(int3(_1137, _1138, 0));
      if (!(_177)) {
        _1159 = mad(0.21580375730991364f, _1153.z, mad(0.3963377773761749f, _1153.y, _1153.x));
        _1161 = mad(-0.0638541728258133f, _1153.z, mad(-0.10556134581565857f, _1153.y, _1153.x));
        _1163 = mad(-1.2914855480194092f, _1153.z, mad(-0.08948417752981186f, _1153.y, _1153.x));
        _1167 = (_1159 * _1159) * _1159;
        _1168 = (_1161 * _1161) * _1161;
        _1169 = (_1163 * _1163) * _1163;
        _1212 = mad(0.23096993565559387f, _1169, mad(-3.307711601257324f, _1168, (_1167 * 4.076741695404053f)));
        _1213 = mad(-0.34131938219070435f, _1169, mad(2.609757423400879f, _1168, (_1167 * -1.2684379816055298f)));
        _1214 = mad(1.7076146602630615f, _1169, mad(-0.7034186124801636f, _1168, (_1167 * -0.004196086432784796f)));
      } else {
        do {
          [branch] if (!(_1153.x <= 0.040449999272823334f)) {
            _1190 = exp2(log2((_1153.x + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
          }
          else {
            _1190 = (_1153.x * 0.07739938050508499f);
          }
          do {
            [branch] if (!(_1153.y <= 0.040449999272823334f)) {
              _1201 = exp2(log2((_1153.y + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
            }
            else {
              _1201 = (_1153.y * 0.07739938050508499f);
            }
            [branch] if (!(_1153.z <= 0.040449999272823334f)) {
              _1212 = _1190;
              _1213 = _1201;
              _1214 = exp2(log2((_1153.z + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
            }
            else {
              _1212 = _1190;
              _1213 = _1201;
              _1214 = (_1153.z * 0.07739938050508499f);
            }
          } while (false);
        } while (false);
      }
    } else {
      _1212 = _1131;
      _1213 = _1132;
      _1214 = _1133;
    }
  } else {
    _1212 = _1131;
    _1213 = _1132;
    _1214 = _1133;
  }
  if (!(g_bDebugValidateOutputRange == 0)) {
    _1220 = mad(0.043306104838848114f, _1214, mad(0.329291969537735f, _1213, (_1212 * 0.6274019479751587f)));
    _1223 = mad(0.0113602289929986f, _1214, mad(0.9195442795753479f, _1213, (_1212 * 0.06909549236297607f)));
    _1226 = mad(0.895578145980835f, _1214, mad(0.08802816271781921f, _1213, (_1212 * 0.016393709927797318f)));
    _1230 = max(1.0f, (g_fMaxOutputNits * 0.012500000186264515f));
    do {
      _1243 = true;
      if (!(((_1220 < 0.0f) || (_1223 < 0.0f)) || (_1226 < 0.0f))) {
        _1243 = ((_1226 > _1230) || ((_1220 > _1230) || (_1223 > _1230)));
      }
      if (_1243) {
        _1249 = float((int)(int(g_fRealTime * 15.0f)));
        _1259 = select((((((int)((uint)(int(SV_Position.y - _1249)) / 5u)) ^ ((int)((uint)(int(SV_Position.x - _1249)) / 5u))) & 1) == 0), 1.0f, 0.0f);
        _1264 = (_1259 * _1212);
        _1265 = (_1259 * _1213);
        _1266 = (_1259 * _1214);
      } else {
        _1264 = _1212;
        _1265 = _1213;
        _1266 = _1214;
      }
    } while (false);
  } else {
    _1264 = _1212;
    _1265 = _1213;
    _1266 = _1214;
  }
  if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
    _1272 = (g_bHDR == 0);
    do {
      _1299 = _1264;
      _1300 = _1265;
      _1301 = _1266;
      if (!(_1272 || (g_bHDR_scRGB == 0))) {
        _1286 = max(mad(0.043306104838848114f, _1266, mad(0.329291969537735f, _1265, (_1264 * 0.6274019479751587f))), 0.0f);
        _1287 = max(mad(0.0113602289929986f, _1266, mad(0.9195442795753479f, _1265, (_1264 * 0.06909549236297607f))), 0.0f);
        _1288 = max(mad(0.895578145980835f, _1266, mad(0.08802816271781921f, _1265, (_1264 * 0.016393709927797318f))), 0.0f);
        _1299 = mad(-0.07283977419137955f, _1288, mad(-0.5876564383506775f, _1287, (_1286 * 1.6604962348937988f)));
        _1300 = mad(-0.008348013274371624f, _1288, mad(1.1328951120376587f, _1287, (_1286 * -0.1245470941066742f)));
        _1301 = mad(1.118751049041748f, _1288, mad(-0.10059737414121628f, _1287, (_1286 * -0.018153680488467216f)));
      }
      if ((g_bHDR_scRGB == 0) && (!_1272)) {
        _1317 = mad(0.043306104838848114f, _1301, mad(0.329291969537735f, _1300, (_1299 * 0.6274019479751587f)));
        _1318 = mad(0.0113602289929986f, _1301, mad(0.9195442795753479f, _1300, (_1299 * 0.06909549236297607f)));
        _1319 = mad(0.895578145980835f, _1301, mad(0.08802816271781921f, _1300, (_1299 * 0.016393709927797318f)));
      } else {
        _1317 = _1299;
        _1318 = _1300;
        _1319 = _1301;
      }
    } while (false);
  } else {
    _1317 = _1264;
    _1318 = _1265;
    _1319 = _1266;
  }
  SV_Target.x = _1317;
  SV_Target.y = _1318;
  SV_Target.z = _1319;
  SV_Target.w = 1.0f;
  return SV_Target;
}

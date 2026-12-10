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
  float _161;
  float _181;
  float _182;
  float _183;
  float _221;
  float _222;
  float _223;
  float _443;
  float _444;
  float _445;
  float _542;
  float _563;
  float _587;
  float _608;
  float _632;
  float _721;
  float _722;
  float _723;
  float _768;
  float _769;
  float _770;
  float _856;
  float _867;
  float _878;
  float _920;
  float _931;
  float _942;
  float _955;
  float _956;
  float _957;
  float _962;
  float _963;
  float _964;
  float _973;
  float _974;
  float _975;
  float _1073;
  float _1074;
  float _1075;
  float _1132;
  float _1143;
  float _1154;
  float _1155;
  float _1156;
  bool _1176;
  float _1197;
  float _1198;
  float _1199;
  float _1232;
  float _1233;
  float _1234;
  float _1250;
  float _1251;
  float _1252;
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
  float _185;
  float _189;
  float _190;
  float _191;
  float _192;
  float _201;
  float _202;
  float _216;
  bool _226;
  float _242;
  float _243;
  float _244;
  float _272;
  float _273;
  float _274;
  int _278;
  int _279;
  int _280;
  float _284;
  float _285;
  float _286;
  int _291;
  int _296;
  int _301;
  bool _302;
  bool _303;
  bool _304;
  float4 _322;
  float4 _337;
  float4 _352;
  float4 _367;
  float _374;
  float _381;
  float _385;
  float _386;
  float _390;
  float _394;
  float _403;
  float _406;
  float _409;
  float _411;
  float _413;
  float _415;
  float _419;
  float _420;
  float _421;
  float _424;
  float _427;
  float _430;
  float _432;
  float _451;
  float _452;
  float _453;
  float _500;
  float _501;
  float _502;
  float _512;
  float _513;
  float _514;
  bool _515;
  float _518;
  float _550;
  bool _564;
  float _566;
  float _595;
  bool _609;
  float _611;
  float _640;
  float _657;
  float _658;
  float _659;
  bool _660;
  float _667;
  bool _680;
  float _687;
  bool _700;
  float _707;
  float _742;
  float _743;
  float _744;
  float _758;
  float _763;
  float _776;
  float _778;
  float _784;
  float _792;
  float _806;
  float _807;
  float _808;
  float _813;
  float _841;
  float _842;
  float _843;
  float _885;
  float _887;
  float _888;
  float _889;
  float _891;
  float4 _893;
  float4 _897;
  float _907;
  float _908;
  float _909;
  float _944;
  float4 _987;
  float _994;
  float _995;
  float _996;
  float _999;
  float _1000;
  float _1001;
  float _1005;
  float _1010;
  float _1024;
  float _1025;
  float _1026;
  float _1031;
  float _1032;
  float _1033;
  float _1034;
  float _1042;
  float _1049;
  float _1050;
  float _1051;
  float _1055;
  float _1062;
  uint _1079;
  uint _1080;
  uint2 _1081;
  float4 _1095;
  float _1101;
  float _1103;
  float _1105;
  float _1109;
  float _1110;
  float _1111;
  float _1163;
  float _1182;
  float _1192;
  bool _1205;
  float _1219;
  float _1220;
  float _1221;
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
  _150 = (g_bPostProcessApplyTonemap != 0);
  _152 = (g_bPostProcessApplyColorGrade != 0);
  if (!(g_bPostProcessApplyTonemap == 0)) {
    _161 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
  } else {
    _161 = 1.0f;
  }
  if (_152) {
    _181 = max(_145, 0.0f);
    _182 = max(_146, 0.0f);
    _183 = max(_147, 0.0f);
  } else {
    _181 = _145;
    _182 = _146;
    _183 = _147;
  }
  _185 = g_bBrightness[1];
  _189 = exp2(g_fExposureCompensationInEV100) * _185;
  _190 = _189 * _181;
  _191 = _189 * _182;
  _192 = _189 * _183;
  if (!(g_bApplyVignette == 0)) {
    _201 = ((((g_vOverriddenAspectRatioUVScale.x * _20) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
    _202 = (((g_vOverriddenAspectRatioUVScale.y * _21) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
    _216 = saturate(exp2(log2(saturate(1.0f - sqrt((_201 * _201) + (_202 * _202))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _221 = (_216 * _190);
    _222 = (_216 * _191);
    _223 = (_216 * _192);
  } else {
    _221 = _190;
    _222 = _191;
    _223 = _192;
  }
  _226 = (g_bEnableHDRLUT == 0);
  if (!(_226 || (!_152))) {
    _242 = exp2(log2(saturate(_221 * 0.00800000037997961f)) * 0.1593017578125f);
    _243 = exp2(log2(saturate(_222 * 0.00800000037997961f)) * 0.1593017578125f);
    _244 = exp2(log2(saturate(_223 * 0.00800000037997961f)) * 0.1593017578125f);
    _272 = saturate(exp2(log2(((_242 * 18.8515625f) + 0.8359375f) / ((_242 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _273 = saturate(exp2(log2(((_243 * 18.8515625f) + 0.8359375f) / ((_243 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _274 = saturate(exp2(log2(((_244 * 18.8515625f) + 0.8359375f) / ((_244 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _278 = int(floor(_272));
    _279 = int(floor(_273));
    _280 = int(floor(_274));
    _284 = _272 - float((int)(_278));
    _285 = _273 - float((int)(_279));
    _286 = _274 - float((int)(_280));
    _291 = ((int)(uint)((int)(_286 > _284))) + ((int)(uint)((int)(_285 > _284)));
    _296 = ((int)(uint)((int)(_286 > _285))) + ((int)(uint)((int)(_284 >= _285)));
    _301 = ((int)(uint)((int)(_284 >= _286))) + ((int)(uint)((int)(_285 >= _286)));
    _302 = (_291 == 0);
    _303 = (_296 == 0);
    _304 = (_301 == 0);
    _322 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_280), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_278), (int)(0))), (int)(47))), min((int)(max((int)(_279), (int)(0))), (int)(47)), 0));
    _337 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_304))) + _280))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_302))) + _278))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_303))) + _279))), (int)(0))), (int)(47)), 0));
    _352 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_301 < (uint)2)))) + _280))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_291 < (uint)2)))) + _278))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_296 < (uint)2)))) + _279))), (int)(0))), (int)(47)), 0));
    _367 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_280 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_278 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_279 + 1u))), (int)(0))), (int)(47)), 0));
    _374 = dot(float3(_284, _285, _286), float3(((float)((bool)_302)), ((float)((bool)_303)), ((float)((bool)_304))));
    _381 = dot(float3(_284, _285, _286), float3(((float)((bool)(uint)(_291 == 2))), ((float)((bool)(uint)(_296 == 2))), ((float)((bool)(uint)(_301 == 2)))));
    _385 = (((_285 + _284) + _286) - _374) - _381;
    _386 = 1.0f - _374;
    _390 = _374 - _385;
    _394 = _385 - _381;
    _403 = (((_381 * _367.x) + (_386 * _322.x)) + (_390 * _337.x)) + (_394 * _352.x);
    _406 = (((_381 * _367.y) + (_386 * _322.y)) + (_390 * _337.y)) + (_394 * _352.y);
    _409 = (((_381 * _367.z) + (_386 * _322.z)) + (_390 * _337.z)) + (_394 * _352.z);
    _411 = mad(0.21580375730991364f, _409, mad(0.3963377773761749f, _406, _403));
    _413 = mad(-0.0638541728258133f, _409, mad(-0.10556134581565857f, _406, _403));
    _415 = mad(-1.2914855480194092f, _409, mad(-0.08948417752981186f, _406, _403));
    _419 = (_411 * _411) * _411;
    _420 = (_413 * _413) * _413;
    _421 = (_415 * _415) * _415;
    _424 = mad(0.23096993565559387f, _421, mad(-3.307711601257324f, _420, (_419 * 4.076741695404053f)));
    _427 = mad(-0.34131938219070435f, _421, mad(2.609757423400879f, _420, (_419 * -1.2684379816055298f)));
    _430 = mad(1.7076146602630615f, _421, mad(-0.7034186124801636f, _420, (_419 * -0.004196086432784796f)));
    _432 = dot(float3(_424, _427, _430), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _443 = (lerp(_432, _424, g_fTonemapSaturation));
    _444 = (lerp(_432, _427, g_fTonemapSaturation));
    _445 = (lerp(_432, _430, g_fTonemapSaturation));
  } else {
    _443 = _221;
    _444 = _222;
    _445 = _223;
  }
  if (_150) {
    do {
      _962 = _443;
      _963 = _444;
      _964 = _445;
      if (!(g_iTonemapper == 0)) {
        if (g_iTonemapper == 2) {
#if 1
          float3 agx_color = ApplyRemedyAgX(
              _443, _444, _445, _161,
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
          _962 = agx_color.x;
          _963 = agx_color.y;
          _964 = agx_color.z;
#else
          _451 = max(_443, 0.0f);
          _452 = max(_444, 0.0f);
          _453 = max(_445, 0.0f);
          _500 = (log2(max(mad(g_vAgxInsetRow0.z, _453, mad(g_vAgxInsetRow0.y, _452, (g_vAgxInsetRow0.x * _451))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _501 = (log2(max(mad(g_vAgxInsetRow1.z, _453, mad(g_vAgxInsetRow1.y, _452, (g_vAgxInsetRow1.x * _451))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          _502 = (log2(max(mad(g_vAgxInsetRow2.z, _453, mad(g_vAgxInsetRow2.y, _452, (g_vAgxInsetRow2.x * _451))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
          do {
            if (g_fAgxHDRRatio > 1.0f) {
              _512 = max(_500, 0.0f);
              _513 = max(_501, 0.0f);
              _514 = max(_502, 0.0f);
              _515 = (_512 >= 0.6060606241226196f);
              _518 = (_512 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_515) {
                  _542 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _518)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _518)) + -1.0f));
                } else {
                  _542 = ((0.6060606241226196f - _512) * g_fAgxSlopeOverToeScale);
                }
                _550 = _542 / exp2(log2(exp2(log2(_542) * select(_515, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_515, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_515) {
                    _563 = exp2(log2((g_fAgxHDRShoulderRange * _550) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _563 = (0.4894371032714844f - (_550 * g_fAgxToeScale));
                  }
                  _564 = (_513 >= 0.6060606241226196f);
                  _566 = (_513 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_564) {
                      _587 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _566)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _566)) + -1.0f));
                    } else {
                      _587 = ((0.6060606241226196f - _513) * g_fAgxSlopeOverToeScale);
                    }
                    _595 = _587 / exp2(log2(exp2(log2(_587) * select(_564, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_564, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_564) {
                        _608 = exp2(log2((g_fAgxHDRShoulderRange * _595) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _608 = (0.4894371032714844f - (_595 * g_fAgxToeScale));
                      }
                      _609 = (_514 >= 0.6060606241226196f);
                      _611 = (_514 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_609) {
                          _632 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _611)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _611)) + -1.0f));
                        } else {
                          _632 = ((0.6060606241226196f - _514) * g_fAgxSlopeOverToeScale);
                        }
                        _640 = _632 / exp2(log2(exp2(log2(_632) * select(_609, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_609, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        if (_609) {
                          _721 = _563;
                          _722 = _608;
                          _723 = exp2(log2((g_fAgxHDRShoulderRange * _640) + 0.18000000715255737f) * 0.4166666567325592f);
                        } else {
                          _721 = _563;
                          _722 = _608;
                          _723 = (0.4894371032714844f - (_640 * g_fAgxToeScale));
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _657 = saturate(_500);
              _658 = saturate(_501);
              _659 = saturate(_502);
              _660 = (_657 >= 0.6060606241226196f);
              _667 = abs(_657 + -0.6060606241226196f) * select(_660, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _680 = (_658 >= 0.6060606241226196f);
              _687 = abs(_658 + -0.6060606241226196f) * select(_680, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _700 = (_659 >= 0.6060606241226196f);
              _707 = abs(_659 + -0.6060606241226196f) * select(_700, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
              _721 = (((_667 / exp2(log2(exp2(log2(_667) * select(_660, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_660, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_660, g_fAgxShoulderScale, (-0.0f - select(_660, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _722 = (((_687 / exp2(log2(exp2(log2(_687) * select(_680, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_680, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_680, g_fAgxShoulderScale, (-0.0f - select(_680, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
              _723 = (((_707 / exp2(log2(exp2(log2(_707) * select(_700, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_700, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_700, g_fAgxShoulderScale, (-0.0f - select(_700, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
            }
            _742 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _723, mad(g_vAgxOutsetRow0.y, _722, (_721 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
            _743 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _723, mad(g_vAgxOutsetRow1.y, _722, (_721 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
            _744 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _723, mad(g_vAgxOutsetRow2.y, _722, (_721 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
            _962 = (mad(-0.07283977419137955f, _744, mad(-0.5876564383506775f, _743, (_742 * 1.6604962348937988f))) * _161);
            _963 = (mad(-0.008348013274371624f, _744, mad(1.1328951120376587f, _743, (_742 * -0.1245470941066742f))) * _161);
            _964 = (mad(1.118751049041748f, _744, mad(-0.10059737414121628f, _743, (_742 * -0.018153680488467216f))) * _161);
          } while (false);
#endif
        } else {
          _451 = max(_443, 0.0f);
          _452 = max(_444, 0.0f);
          _453 = max(_445, 0.0f);
          _758 = dot(float3(_451, _452, _453), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
          do {
            _768 = _451;
            _769 = _452;
            _770 = _453;
            if (!(_758 == 0.0f)) {
              _763 = max(dot(float3(_443, _444, _445), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _758;
              _768 = (_763 * _451);
              _769 = (_763 * _452);
              _770 = (_763 * _453);
            }
            _776 = max(max(_768, max(_769, _770)), 0.0f);
            _778 = 1.0f / max(_776, 1.1754943508222875e-38f);
            _784 = (pow(_776, g_vTonemapGTParams.x));
            _792 = _784 / (((pow(_784, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
            _806 = exp2(log2(_778 * _768) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
            _807 = exp2(log2(_778 * _769) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
            _808 = exp2(log2(_778 * _770) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
            _813 = log2(_792);
            _841 = saturate(exp2(log2((exp2(_813 * g_vTonemapCrosstalk.x) * (1.0f - _806)) + _806) * g_vTonemapCrosstalkSaturation.x) * _792);
            _842 = saturate(exp2(log2((exp2(_813 * g_vTonemapCrosstalk.y) * (1.0f - _807)) + _807) * g_vTonemapCrosstalkSaturation.y) * _792);
            _843 = saturate(exp2(log2((exp2(_813 * g_vTonemapCrosstalk.z) * (1.0f - _808)) + _808) * g_vTonemapCrosstalkSaturation.z) * _792);
            if (_226) {
              do {
                _955 = _841;
                _956 = _842;
                _957 = _843;
                if (_152) {
                  do {
                    [branch] if (!(_841 <= 0.0031308000907301903f)) {
                      _856 = (((pow(_841, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    }
                    else {
                      _856 = (_841 * 12.920000076293945f);
                    }
                    do {
                      [branch] if (!(_842 <= 0.0031308000907301903f)) {
                        _867 = (((pow(_842, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      }
                      else {
                        _867 = (_842 * 12.920000076293945f);
                      }
                      do {
                        [branch] if (!(_843 <= 0.0031308000907301903f)) {
                          _878 = (((pow(_843, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _878 = (_843 * 12.920000076293945f);
                        }
                        _885 = (saturate(_867) * 0.96875f) + 0.015625f;
                        _887 = max((saturate(_878) * 31.0f), 0.0f);
                        _888 = floor(_887);
                        _889 = _887 - _888;
                        _891 = (((saturate(_856) * 0.96875f) + 0.015625f) + _888) * 0.03125f;
                        _893 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_891, _885), 0.0f);
                        _897 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_891 + 0.03125f), _885), 0.0f);
                        _907 = ((_897.x - _893.x) * _889) + _893.x;
                        _908 = ((_897.y - _893.y) * _889) + _893.y;
                        _909 = ((_897.z - _893.z) * _889) + _893.z;
                        do {
                          [branch] if (!(_907 <= 0.040449999272823334f)) {
                            _920 = exp2(log2((_907 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                          }
                          else {
                            _920 = (_907 * 0.07739938050508499f);
                          }
                          do {
                            [branch] if (!(_908 <= 0.040449999272823334f)) {
                              _931 = exp2(log2((_908 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            else {
                              _931 = (_908 * 0.07739938050508499f);
                            }
                            do {
                              [branch] if (!(_909 <= 0.040449999272823334f)) {
                                _942 = exp2(log2((_909 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _942 = (_909 * 0.07739938050508499f);
                              }
                              _944 = dot(float3(_920, _931, _942), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                              _955 = (lerp(_944, _920, g_fTonemapSaturation));
                              _956 = (lerp(_944, _931, g_fTonemapSaturation));
                              _957 = (lerp(_944, _942, g_fTonemapSaturation));
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                }
                _962 = (_955 * _161);
                _963 = (_956 * _161);
                _964 = (_957 * _161);
              } while (false);
            } else {
              _962 = _841;
              _963 = _842;
              _964 = _843;
            }
          } while (false);
        }
      }
      _973 = (_962 * g_fTonemapBrightness);
      _974 = (_963 * g_fTonemapBrightness);
      _975 = (_964 * g_fTonemapBrightness);
    } while (false);
  } else {
    _973 = (_443 * _161);
    _974 = (_444 * _161);
    _975 = (_445 * _161);
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color;
    if (!(_150)) {
      grain_color = ApplyFilmGrainDirect(float3(_973, _974, _975), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _161, g_vInvOutputRes);
    } else {
      grain_color = ApplyFilmGrainReinhardDelta(float3(_973, _974, _975), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _161, g_vInvOutputRes);
    }
    _1073 = grain_color.x;
    _1074 = grain_color.y;
    _1075 = grain_color.z;
#else
    _987 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
    _994 = (_987.x * 2.0f) + -1.0f;
    _995 = (_987.y * 2.0f) + -1.0f;
    _996 = (_987.z * 2.0f) + -1.0f;
    if (!(_150)) {
      _999 = _973 / _161;
      _1000 = _974 / _161;
      _1001 = _975 / _161;
      _1005 = 1.0f - sqrt(max(dot(float3(_999, _1000, _1001), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
      _1010 = g_fFilmGrainIntensity * (_161 * 5.0f);
      _1073 = ((((_1010 * _994) * saturate(_999)) * _1005) + _973);
      _1074 = ((((_1010 * _995) * _1005) * saturate(_1000)) + _974);
      _1075 = ((((_1010 * _996) * _1005) * saturate(_1001)) + _975);
    } else {
      _1024 = saturate(_973);
      _1025 = saturate(_974);
      _1026 = saturate(_975);
      _1031 = 1.0f / max(1.1754943508222875e-38f, (1.0f - max(_1024, max(_1025, _1026))));
      _1032 = _1031 * _1024;
      _1033 = _1031 * _1025;
      _1034 = _1031 * _1026;
      _1042 = ((1.0f - sqrt(dot(float3(_1032, _1033, _1034), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)))) * 5.0f) * g_fFilmGrainIntensity;
      _1049 = ((_1042 * _994) * min(1.0f, _1032)) + _1032;
      _1050 = ((_1042 * _995) * min(1.0f, _1033)) + _1033;
      _1051 = ((_1042 * _996) * min(1.0f, _1034)) + _1034;
      _1055 = 1.0f / (max(_1049, max(_1050, _1051)) + 1.0f);
      _1062 = 1.0f / (max(_1032, max(_1033, _1034)) + 1.0f);
      _1073 = (((_1049 * _1055) + _973) - (_1062 * _1032));
      _1074 = (((_1050 * _1055) + _974) - (_1062 * _1033));
      _1075 = (((_1051 * _1055) + _975) - (_1062 * _1034));
    }
#endif
  } else {
    _1073 = _973;
    _1074 = _974;
    _1075 = _975;
  }
  if (!(_87)) {
    _1079 = (uint)(int(SV_Position.x)) + (uint)(-96);
    _1080 = (uint)(int(SV_Position.y)) + (uint)(-48);
    uint2 _1081;
    g_tBaseColorCorrectionMap.GetDimensions(_1081.x, _1081.y);
    if (((int)_1080 < (int)int(float((int)((int)(_1081.y))))) && (((int)(_1080 | _1079) > (int)-1) && ((int)_1079 < (int)int(float((int)((int)(_1081.x))))))) {
      _1095 = g_tBaseColorCorrectionMap.Load(int3(_1079, _1080, 0));
      if (!(_226)) {
        _1101 = mad(0.21580375730991364f, _1095.z, mad(0.3963377773761749f, _1095.y, _1095.x));
        _1103 = mad(-0.0638541728258133f, _1095.z, mad(-0.10556134581565857f, _1095.y, _1095.x));
        _1105 = mad(-1.2914855480194092f, _1095.z, mad(-0.08948417752981186f, _1095.y, _1095.x));
        _1109 = (_1101 * _1101) * _1101;
        _1110 = (_1103 * _1103) * _1103;
        _1111 = (_1105 * _1105) * _1105;
        _1154 = mad(0.23096993565559387f, _1111, mad(-3.307711601257324f, _1110, (_1109 * 4.076741695404053f)));
        _1155 = mad(-0.34131938219070435f, _1111, mad(2.609757423400879f, _1110, (_1109 * -1.2684379816055298f)));
        _1156 = mad(1.7076146602630615f, _1111, mad(-0.7034186124801636f, _1110, (_1109 * -0.004196086432784796f)));
      } else {
        do {
          [branch] if (!(_1095.x <= 0.040449999272823334f)) {
            _1132 = exp2(log2((_1095.x + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
          }
          else {
            _1132 = (_1095.x * 0.07739938050508499f);
          }
          do {
            [branch] if (!(_1095.y <= 0.040449999272823334f)) {
              _1143 = exp2(log2((_1095.y + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
            }
            else {
              _1143 = (_1095.y * 0.07739938050508499f);
            }
            [branch] if (!(_1095.z <= 0.040449999272823334f)) {
              _1154 = _1132;
              _1155 = _1143;
              _1156 = exp2(log2((_1095.z + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
            }
            else {
              _1154 = _1132;
              _1155 = _1143;
              _1156 = (_1095.z * 0.07739938050508499f);
            }
          } while (false);
        } while (false);
      }
    } else {
      _1154 = _1073;
      _1155 = _1074;
      _1156 = _1075;
    }
  } else {
    _1154 = _1073;
    _1155 = _1074;
    _1156 = _1075;
  }
  if (!(g_bDebugValidateOutputRange == 0)) {
    _1163 = max(1.0f, (g_fMaxOutputNits * 0.012500000186264515f));
    do {
      _1176 = true;
      if (!(((_1154 < 0.0f) || (_1155 < 0.0f)) || (_1156 < 0.0f))) {
        _1176 = ((_1156 > _1163) || ((_1154 > _1163) || (_1155 > _1163)));
      }
      if (_1176) {
        _1182 = float((int)(int(g_fRealTime * 15.0f)));
        _1192 = select((((((int)((uint)(int(SV_Position.y - _1182)) / 5u)) ^ ((int)((uint)(int(SV_Position.x - _1182)) / 5u))) & 1) == 0), 1.0f, 0.0f);
        _1197 = (_1192 * _1154);
        _1198 = (_1192 * _1155);
        _1199 = (_1192 * _1156);
      } else {
        _1197 = _1154;
        _1198 = _1155;
        _1199 = _1156;
      }
    } while (false);
  } else {
    _1197 = _1154;
    _1198 = _1155;
    _1199 = _1156;
  }
  if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
    _1205 = (g_bHDR == 0);
    do {
      _1232 = _1197;
      _1233 = _1198;
      _1234 = _1199;
      if (!(_1205 || (g_bHDR_scRGB == 0))) {
        _1219 = max(mad(0.043306104838848114f, _1199, mad(0.329291969537735f, _1198, (_1197 * 0.6274019479751587f))), 0.0f);
        _1220 = max(mad(0.0113602289929986f, _1199, mad(0.9195442795753479f, _1198, (_1197 * 0.06909549236297607f))), 0.0f);
        _1221 = max(mad(0.895578145980835f, _1199, mad(0.08802816271781921f, _1198, (_1197 * 0.016393709927797318f))), 0.0f);
        _1232 = mad(-0.07283977419137955f, _1221, mad(-0.5876564383506775f, _1220, (_1219 * 1.6604962348937988f)));
        _1233 = mad(-0.008348013274371624f, _1221, mad(1.1328951120376587f, _1220, (_1219 * -0.1245470941066742f)));
        _1234 = mad(1.118751049041748f, _1221, mad(-0.10059737414121628f, _1220, (_1219 * -0.018153680488467216f)));
      }
      if ((g_bHDR_scRGB == 0) && (!_1205)) {
        _1250 = mad(0.043306104838848114f, _1234, mad(0.329291969537735f, _1233, (_1232 * 0.6274019479751587f)));
        _1251 = mad(0.0113602289929986f, _1234, mad(0.9195442795753479f, _1233, (_1232 * 0.06909549236297607f)));
        _1252 = mad(0.895578145980835f, _1234, mad(0.08802816271781921f, _1233, (_1232 * 0.016393709927797318f)));
      } else {
        _1250 = _1232;
        _1251 = _1233;
        _1252 = _1234;
      }
    } while (false);
  } else {
    _1250 = _1197;
    _1251 = _1198;
    _1252 = _1199;
  }
  SV_Target.x = _1250;
  SV_Target.y = _1251;
  SV_Target.z = _1252;
  SV_Target.w = 1.0f;
  return SV_Target;
}

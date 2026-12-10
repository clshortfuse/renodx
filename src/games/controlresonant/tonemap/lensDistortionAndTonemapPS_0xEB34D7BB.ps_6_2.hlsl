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

cbuffer sourceres : register(b6) {
  float2 g_vSourceRes : packoffset(c000.x);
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
  float _19;
  float _20;
  float _30;
  float _31;
  float _61;
  float _62;
  float _80;
  float _81;
  float _82;
  float _83;
  int _84;
  float _86;
  float _87;
  float _88;
  float _89;
  int _90;
  float _128;
  float _146;
  float _147;
  float _148;
  float _149;
  float _171;
  float _191;
  float _192;
  float _193;
  float _231;
  float _232;
  float _233;
  float _453;
  float _454;
  float _455;
  float _552;
  float _573;
  float _597;
  float _618;
  float _642;
  float _731;
  float _732;
  float _733;
  float _782;
  float _783;
  float _784;
  float _869;
  float _880;
  float _891;
  float _933;
  float _944;
  float _955;
  float _968;
  float _969;
  float _970;
  float _1129;
  float _1130;
  float _1131;
  float _1140;
  float _1141;
  float _1142;
  float _1190;
  float _1191;
  float _1192;
  float _1226;
  float _1227;
  float _1228;
  float _1244;
  float _1245;
  float _1246;
  float _42;
  float _46;
  float _47;
  float _51;
  float _55;
  float _67;
  float _68;
  float _93;
  float _94;
  float _102;
  float _103;
  float _108;
  float _113;
  float _114;
  float _115;
  float _116;
  float _121;
  float _122;
  float4 _134;
  int _150;
  int _153;
  float _156;
  float _157;
  float _158;
  bool _161;
  bool _163;
  float _195;
  float _199;
  float _200;
  float _201;
  float _202;
  float _211;
  float _212;
  float _226;
  bool _236;
  float _252;
  float _253;
  float _254;
  float _282;
  float _283;
  float _284;
  int _288;
  int _289;
  int _290;
  float _294;
  float _295;
  float _296;
  int _301;
  int _306;
  int _311;
  bool _312;
  bool _313;
  bool _314;
  float4 _332;
  float4 _347;
  float4 _362;
  float4 _377;
  float _384;
  float _391;
  float _395;
  float _396;
  float _400;
  float _404;
  float _413;
  float _416;
  float _419;
  float _421;
  float _423;
  float _425;
  float _429;
  float _430;
  float _431;
  float _434;
  float _437;
  float _440;
  float _442;
  float _486;
  float _487;
  float _488;
  float _510;
  float _511;
  float _512;
  float _522;
  float _523;
  float _524;
  bool _525;
  float _528;
  float _560;
  bool _574;
  float _576;
  float _605;
  bool _619;
  float _621;
  float _650;
  float _667;
  float _668;
  float _669;
  bool _670;
  float _677;
  bool _690;
  float _697;
  bool _710;
  float _717;
  float _752;
  float _753;
  float _754;
  float _769;
  float _770;
  float _771;
  float _772;
  float _777;
  float _790;
  float _792;
  float _798;
  float _806;
  float _820;
  float _821;
  float _822;
  float _827;
  float _855;
  float _856;
  float _857;
  float _898;
  float _900;
  float _901;
  float _902;
  float _904;
  float4 _906;
  float4 _910;
  float _920;
  float _921;
  float _922;
  float _957;
  float _979;
  float _984;
  float _986;
  float _987;
  float _988;
  float _989;
  float _999;
  float _1003;
  float _1052;
  float _1053;
  float _1054;
  float _1059;
  float _1072;
  float _1073;
  float _1074;
  float _1106;
  float _1108;
  float _1110;
  float _1111;
  float _1124;
  float4 _1154;
  float _1164;
  float _1165;
  float _1166;
  float _1170;
  float _1176;
  bool _1199;
  float _1213;
  float _1214;
  float _1215;
  _19 = g_vInvOutputRes.x * SV_Position.x;
  _20 = g_vInvOutputRes.y * SV_Position.y;
  _30 = ((_19 * 2.0f) + -1.0f) / g_vLensDistortionUVScale.x;
  _31 = ((_20 * 2.0f) + -1.0f) / g_vLensDistortionUVScale.y;
  if (!(!(g_vLensDistortionParams.w >= 0.0f))) {
    _42 = (g_vLensDistortionParams.x - ((_30 * _30) * g_vLensDistortionParams.y)) - ((_31 * _31) * g_vLensDistortionParams.z);
    _61 = (_30 / _42);
    _62 = (_31 / _42);
  } else {
    _46 = _30 * 0.5f;
    _47 = _31 * 0.5f;
    _51 = sqrt((_47 * _47) + (_46 * _46));
    _55 = (((_51 * _51) * g_vLensDistortionParams.w) + 1.0f) * _51;
    _61 = (_55 * (_30 / _51));
    _62 = (_55 * (_31 / _51));
  }
  _67 = ((_61 * g_vLensDistortionUVScale.x) + 1.0f) * 0.5f;
  _68 = ((_62 * g_vLensDistortionUVScale.y) + 1.0f) * 0.5f;
  _80 = 0.0f;
  _81 = 0.0f;
  _82 = 0.0f;
  _83 = 0.0f;
  _84 = -1;
  bool _loop_break_0 = false;
  while (true) {
    _86 = _80;
    _87 = _81;
    _88 = _82;
    _89 = _83;
    _90 = -1;
    bool _loop_break_1 = false;
    while (true) {
      _93 = (floor(_67 * g_vSourceRes.x) + 0.5f) + float((int)(_90));
      _94 = (floor(_68 * g_vSourceRes.y) + 0.5f) + float((int)(_84));
      _102 = (_67 - (_93 / g_vSourceRes.x)) * g_vSourceRes.x;
      _103 = (_68 - (_94 / g_vSourceRes.y)) * g_vSourceRes.y;
      _108 = sqrt((_103 * _103) + (_102 * _102)) * g_fLensDistortionJincSize;
      if (!(_108 > 1.2196699380874634f)) {
        _113 = 0.652899980545044f - (_108 * 1.0068999528884888f);
        _114 = (_108 * 0.59170001745224f) + 0.8378999829292297f;
        _115 = _113 * _113;
        _116 = _114 * _114;
        _121 = mad(-0.5547999739646912f, _116, (_115 * 0.5823000073432922f)) + 0.15240000188350677f;
        _122 = mad(0.4828000068664551f, _116, (_115 * -0.47380000352859497f)) + -0.22939999401569366f;
        _128 = (dot(float2((_121 * _121), (_122 * _122)), float2(-0.7231000065803528f, -0.44690001010894775f)) + 0.9991000294685364f);
      } else {
        _128 = 0.0f;
      }
      if (abs(_128) > 0.0f) {
        _134 = g_tSource.Load(int3((int)(uint(_93)), (int)(uint(_94)), 0));
        _146 = ((_134.x * _128) + _86);
        _147 = ((_134.y * _128) + _87);
        _148 = ((_134.z * _128) + _88);
        _149 = (_128 + _89);
      } else {
        _146 = _86;
        _147 = _87;
        _148 = _88;
        _149 = _89;
      }
      _150 = _90 + 1;
      if (!(_150 == 2)) {
        _86 = _146;
        _87 = _147;
        _88 = _148;
        _89 = _149;
        _90 = _150;
        continue;
      }
      _153 = _84 + 1;
      if (!(_153 == 2)) {
        _80 = _146;
        _81 = _147;
        _82 = _148;
        _83 = _149;
        _84 = _153;
        _loop_break_0 = true;
        break;
      }
      _156 = _146 / _149;
      _157 = _147 / _149;
      _158 = _148 / _149;
      _161 = (g_bPostProcessApplyTonemap == 0);
      _163 = (g_bPostProcessApplyColorGrade != 0);
      if (!(_161)) {
        _171 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
      } else {
        _171 = 1.0f;
      }
      if (_163) {
        _191 = max(_156, 0.0f);
        _192 = max(_157, 0.0f);
        _193 = max(_158, 0.0f);
      } else {
        _191 = _156;
        _192 = _157;
        _193 = _158;
      }
      _195 = g_bBrightness[1];
      _199 = exp2(g_fExposureCompensationInEV100) * _195;
      _200 = _199 * _191;
      _201 = _199 * _192;
      _202 = _199 * _193;
      if (!(g_bApplyVignette == 0)) {
        _211 = ((((g_vOverriddenAspectRatioUVScale.x * _19) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
        _212 = (((g_vOverriddenAspectRatioUVScale.y * _20) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
        _226 = saturate(exp2(log2(saturate(1.0f - sqrt((_211 * _211) + (_212 * _212))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
        _231 = (_226 * _200);
        _232 = (_226 * _201);
        _233 = (_226 * _202);
      } else {
        _231 = _200;
        _232 = _201;
        _233 = _202;
      }
      _236 = (g_bEnableHDRLUT == 0);
      if (!(_236 || (!_163))) {
        _252 = exp2(log2(saturate(_231 * 0.00800000037997961f)) * 0.1593017578125f);
        _253 = exp2(log2(saturate(_232 * 0.00800000037997961f)) * 0.1593017578125f);
        _254 = exp2(log2(saturate(_233 * 0.00800000037997961f)) * 0.1593017578125f);
        _282 = saturate(exp2(log2(((_252 * 18.8515625f) + 0.8359375f) / ((_252 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
        _283 = saturate(exp2(log2(((_253 * 18.8515625f) + 0.8359375f) / ((_253 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
        _284 = saturate(exp2(log2(((_254 * 18.8515625f) + 0.8359375f) / ((_254 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
        _288 = int(floor(_282));
        _289 = int(floor(_283));
        _290 = int(floor(_284));
        _294 = _282 - float((int)(_288));
        _295 = _283 - float((int)(_289));
        _296 = _284 - float((int)(_290));
        _301 = ((int)(uint)((int)(_296 > _294))) + ((int)(uint)((int)(_295 > _294)));
        _306 = ((int)(uint)((int)(_296 > _295))) + ((int)(uint)((int)(_294 >= _295)));
        _311 = ((int)(uint)((int)(_294 >= _296))) + ((int)(uint)((int)(_295 >= _296)));
        _312 = (_301 == 0);
        _313 = (_306 == 0);
        _314 = (_311 == 0);
        _332 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_290), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_288), (int)(0))), (int)(47))), min((int)(max((int)(_289), (int)(0))), (int)(47)), 0));
        _347 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_314))) + _290))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_312))) + _288))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_313))) + _289))), (int)(0))), (int)(47)), 0));
        _362 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_311 < (uint)2)))) + _290))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_301 < (uint)2)))) + _288))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_306 < (uint)2)))) + _289))), (int)(0))), (int)(47)), 0));
        _377 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_290 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_288 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_289 + 1u))), (int)(0))), (int)(47)), 0));
        _384 = dot(float3(_294, _295, _296), float3(((float)((bool)_312)), ((float)((bool)_313)), ((float)((bool)_314))));
        _391 = dot(float3(_294, _295, _296), float3(((float)((bool)(uint)(_301 == 2))), ((float)((bool)(uint)(_306 == 2))), ((float)((bool)(uint)(_311 == 2)))));
        _395 = (((_295 + _294) + _296) - _384) - _391;
        _396 = 1.0f - _384;
        _400 = _384 - _395;
        _404 = _395 - _391;
        _413 = (((_391 * _377.x) + (_396 * _332.x)) + (_400 * _347.x)) + (_404 * _362.x);
        _416 = (((_391 * _377.y) + (_396 * _332.y)) + (_400 * _347.y)) + (_404 * _362.y);
        _419 = (((_391 * _377.z) + (_396 * _332.z)) + (_400 * _347.z)) + (_404 * _362.z);
        _421 = mad(0.21580375730991364f, _419, mad(0.3963377773761749f, _416, _413));
        _423 = mad(-0.0638541728258133f, _419, mad(-0.10556134581565857f, _416, _413));
        _425 = mad(-1.2914855480194092f, _419, mad(-0.08948417752981186f, _416, _413));
        _429 = (_421 * _421) * _421;
        _430 = (_423 * _423) * _423;
        _431 = (_425 * _425) * _425;
        _434 = mad(0.23096993565559387f, _431, mad(-3.307711601257324f, _430, (_429 * 4.076741695404053f)));
        _437 = mad(-0.34131938219070435f, _431, mad(2.609757423400879f, _430, (_429 * -1.2684379816055298f)));
        _440 = mad(1.7076146602630615f, _431, mad(-0.7034186124801636f, _430, (_429 * -0.004196086432784796f)));
        _442 = dot(float3(_434, _437, _440), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
        _453 = (lerp(_442, _434, g_fTonemapSaturation));
        _454 = (lerp(_442, _437, g_fTonemapSaturation));
        _455 = (lerp(_442, _440, g_fTonemapSaturation));
      } else {
        _453 = _231;
        _454 = _232;
        _455 = _233;
      }
      if (!(_161)) {
        do {
          _1129 = _453;
          _1130 = _454;
          _1131 = _455;
          if (!(g_iTonemapper == 0)) {
            if (g_iTonemapper == 2) {
#if 1
              float3 agx_color = ApplyRemedyAgX(
                  _453, _454, _455, _171,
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
              _1129 = agx_color.x;
              _1130 = agx_color.y;
              _1131 = agx_color.z;
#else
              _486 = max(_453, 0.0f);
              _487 = max(_454, 0.0f);
              _488 = max(_455, 0.0f);
              _510 = (log2(max(mad(g_vAgxInsetRow0.z, _488, mad(g_vAgxInsetRow0.y, _487, (_486 * g_vAgxInsetRow0.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
              _511 = (log2(max(mad(g_vAgxInsetRow1.z, _488, mad(g_vAgxInsetRow1.y, _487, (_486 * g_vAgxInsetRow1.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
              _512 = (log2(max(mad(g_vAgxInsetRow2.z, _488, mad(g_vAgxInsetRow2.y, _487, (_486 * g_vAgxInsetRow2.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
              do {
                if (g_fAgxHDRRatio > 1.0f) {
                  _522 = max(_510, 0.0f);
                  _523 = max(_511, 0.0f);
                  _524 = max(_512, 0.0f);
                  _525 = (_522 >= 0.6060606241226196f);
                  _528 = (_522 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_525) {
                      _552 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _528)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _528)) + -1.0f));
                    } else {
                      _552 = ((0.6060606241226196f - _522) * g_fAgxSlopeOverToeScale);
                    }
                    _560 = _552 / exp2(log2(exp2(log2(_552) * select(_525, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_525, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_525) {
                        _573 = exp2(log2((g_fAgxHDRShoulderRange * _560) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _573 = (0.4894371032714844f - (_560 * g_fAgxToeScale));
                      }
                      _574 = (_523 >= 0.6060606241226196f);
                      _576 = (_523 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_574) {
                          _597 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _576)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _576)) + -1.0f));
                        } else {
                          _597 = ((0.6060606241226196f - _523) * g_fAgxSlopeOverToeScale);
                        }
                        _605 = _597 / exp2(log2(exp2(log2(_597) * select(_574, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_574, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        do {
                          if (_574) {
                            _618 = exp2(log2((g_fAgxHDRShoulderRange * _605) + 0.18000000715255737f) * 0.4166666567325592f);
                          } else {
                            _618 = (0.4894371032714844f - (_605 * g_fAgxToeScale));
                          }
                          _619 = (_524 >= 0.6060606241226196f);
                          _621 = (_524 + -0.6060606241226196f) * g_fAgxEVRange;
                          do {
                            if (_619) {
                              _642 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _621)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _621)) + -1.0f));
                            } else {
                              _642 = ((0.6060606241226196f - _524) * g_fAgxSlopeOverToeScale);
                            }
                            _650 = _642 / exp2(log2(exp2(log2(_642) * select(_619, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_619, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                            if (_619) {
                              _731 = _573;
                              _732 = _618;
                              _733 = exp2(log2((g_fAgxHDRShoulderRange * _650) + 0.18000000715255737f) * 0.4166666567325592f);
                            } else {
                              _731 = _573;
                              _732 = _618;
                              _733 = (0.4894371032714844f - (_650 * g_fAgxToeScale));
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
                  _667 = saturate(_510);
                  _668 = saturate(_511);
                  _669 = saturate(_512);
                  _670 = (_667 >= 0.6060606241226196f);
                  _677 = abs(_667 + -0.6060606241226196f) * select(_670, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                  _690 = (_668 >= 0.6060606241226196f);
                  _697 = abs(_668 + -0.6060606241226196f) * select(_690, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                  _710 = (_669 >= 0.6060606241226196f);
                  _717 = abs(_669 + -0.6060606241226196f) * select(_710, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                  _731 = (((_677 / exp2(log2(exp2(log2(_677) * select(_670, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_670, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_670, g_fAgxShoulderScale, (-0.0f - select(_670, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                  _732 = (((_697 / exp2(log2(exp2(log2(_697) * select(_690, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_690, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_690, g_fAgxShoulderScale, (-0.0f - select(_690, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                  _733 = (((_717 / exp2(log2(exp2(log2(_717) * select(_710, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_710, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_710, g_fAgxShoulderScale, (-0.0f - select(_710, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                }
                _752 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _733, mad(g_vAgxOutsetRow0.y, _732, (_731 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
                _753 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _733, mad(g_vAgxOutsetRow1.y, _732, (_731 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
                _754 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _733, mad(g_vAgxOutsetRow2.y, _732, (_731 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
                _1129 = (mad(-0.07283977419137955f, _754, mad(-0.5876564383506775f, _753, (_752 * 1.6604962348937988f))) * _171);
                _1130 = (mad(-0.008348013274371624f, _754, mad(1.1328951120376587f, _753, (_752 * -0.1245470941066742f))) * _171);
                _1131 = (mad(1.118751049041748f, _754, mad(-0.10059737414121628f, _753, (_752 * -0.018153680488467216f))) * _171);
              } while (false);
              if (_loop_break_1 && !_loop_break_0) break;
#endif
              if (_loop_break_1 && !_loop_break_0) break;
            } else {
              if (_236) {
                _769 = max(_453, 0.0f);
                _770 = max(_454, 0.0f);
                _771 = max(_455, 0.0f);
                _772 = dot(float3(_769, _770, _771), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                do {
                  _782 = _769;
                  _783 = _770;
                  _784 = _771;
                  if (!(_772 == 0.0f)) {
                    _777 = max(dot(float3(_453, _454, _455), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _772;
                    _782 = (_777 * _769);
                    _783 = (_777 * _770);
                    _784 = (_777 * _771);
                  }
                  _790 = max(max(_782, max(_783, _784)), 0.0f);
                  _792 = 1.0f / max(_790, 1.1754943508222875e-38f);
                  _798 = (pow(_790, g_vTonemapGTParams.x));
                  _806 = _798 / (((pow(_798, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
                  _820 = exp2(log2(_792 * _782) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
                  _821 = exp2(log2(_792 * _783) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
                  _822 = exp2(log2(_792 * _784) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
                  _827 = log2(_806);
                  _855 = saturate(exp2(log2((exp2(_827 * g_vTonemapCrosstalk.x) * (1.0f - _820)) + _820) * g_vTonemapCrosstalkSaturation.x) * _806);
                  _856 = saturate(exp2(log2((exp2(_827 * g_vTonemapCrosstalk.y) * (1.0f - _821)) + _821) * g_vTonemapCrosstalkSaturation.y) * _806);
                  _857 = saturate(exp2(log2((exp2(_827 * g_vTonemapCrosstalk.z) * (1.0f - _822)) + _822) * g_vTonemapCrosstalkSaturation.z) * _806);
                  do {
                    _968 = _855;
                    _969 = _856;
                    _970 = _857;
                    if (_163) {
                      do {
                        [branch] if (!(_855 <= 0.0031308000907301903f)) {
                          _869 = (((pow(_855, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _869 = (_855 * 12.920000076293945f);
                        }
                        do {
                          [branch] if (!(_856 <= 0.0031308000907301903f)) {
                            _880 = (((pow(_856, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                          }
                          else {
                            _880 = (_856 * 12.920000076293945f);
                          }
                          do {
                            [branch] if (!(_857 <= 0.0031308000907301903f)) {
                              _891 = (((pow(_857, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                            }
                            else {
                              _891 = (_857 * 12.920000076293945f);
                            }
                            _898 = (saturate(_880) * 0.96875f) + 0.015625f;
                            _900 = max((saturate(_891) * 31.0f), 0.0f);
                            _901 = floor(_900);
                            _902 = _900 - _901;
                            _904 = (((saturate(_869) * 0.96875f) + 0.015625f) + _901) * 0.03125f;
                            _906 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_904, _898), 0.0f);
                            _910 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_904 + 0.03125f), _898), 0.0f);
                            _920 = ((_910.x - _906.x) * _902) + _906.x;
                            _921 = ((_910.y - _906.y) * _902) + _906.y;
                            _922 = ((_910.z - _906.z) * _902) + _906.z;
                            do {
                              [branch] if (!(_920 <= 0.040449999272823334f)) {
                                _933 = exp2(log2((_920 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _933 = (_920 * 0.07739938050508499f);
                              }
                              do {
                                [branch] if (!(_921 <= 0.040449999272823334f)) {
                                  _944 = exp2(log2((_921 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                                }
                                else {
                                  _944 = (_921 * 0.07739938050508499f);
                                }
                                do {
                                  [branch] if (!(_922 <= 0.040449999272823334f)) {
                                    _955 = exp2(log2((_922 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                                  }
                                  else {
                                    _955 = (_922 * 0.07739938050508499f);
                                  }
                                  _957 = dot(float3(_933, _944, _955), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                                  _968 = (lerp(_957, _933, g_fTonemapSaturation));
                                  _969 = (lerp(_957, _944, g_fTonemapSaturation));
                                  _970 = (lerp(_957, _955, g_fTonemapSaturation));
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
                    _1129 = (_968 * _171);
                    _1130 = (_969 * _171);
                    _1131 = (_970 * _171);
                  } while (false);
                  if (_loop_break_1 && !_loop_break_0) break;
                } while (false);
                if (_loop_break_1 && !_loop_break_0) break;
              } else {
                _979 = g_fMaxOutputNits * 0.012500000186264515f;
                _984 = max(abs(_453), max(abs(_454), abs(_455)));
                _986 = 1.0f / max(_984, 1.1754943508222875e-38f);
                _987 = _986 * _453;
                _988 = _986 * _454;
                _989 = _986 * _455;
                _999 = (_171 * 0.18000000715255737f) * exp2(log2((pow(_984, g_vTonemapGTParams.x)) * 5.55555534362793f) * (1.0f / g_vTonemapGTParams.x));
                _1003 = dot(float3((_999 * _987), (_999 * _988), (_999 * _989)), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                _1052 = exp2(log2(abs(_987)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x)) * float((int)(((int)(uint)((int)(_987 > 0.0f))) - ((int)(uint)((int)(_987 < 0.0f)))));
                _1053 = exp2(log2(abs(_988)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y)) * float((int)(((int)(uint)((int)(_988 > 0.0f))) - ((int)(uint)((int)(_988 < 0.0f)))));
                _1054 = exp2(log2(abs(_989)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z)) * float((int)(((int)(uint)((int)(_989 > 0.0f))) - ((int)(uint)((int)(_989 < 0.0f)))));
                _1059 = log2(saturate(select((_1003 <= 0.0f), _1003, ((1.0f - exp2(log2(exp2((_1003 / _979) * -1.4426950216293335f)))) * _979)) / _979));
                _1072 = (exp2(_1059 * g_vTonemapCrosstalk.x) * (1.0f - _1052)) + _1052;
                _1073 = (exp2(_1059 * g_vTonemapCrosstalk.y) * (1.0f - _1053)) + _1053;
                _1074 = (exp2(_1059 * g_vTonemapCrosstalk.z) * (1.0f - _1054)) + _1054;
                _1106 = (float((int)(((int)(uint)((int)(_1072 > 0.0f))) - ((int)(uint)((int)(_1072 < 0.0f))))) * _999) * exp2(log2(abs(_1072)) * g_vTonemapCrosstalkSaturation.x);
                _1108 = (float((int)(((int)(uint)((int)(_1073 > 0.0f))) - ((int)(uint)((int)(_1073 < 0.0f))))) * _999) * exp2(log2(abs(_1073)) * g_vTonemapCrosstalkSaturation.y);
                _1110 = (float((int)(((int)(uint)((int)(_1074 > 0.0f))) - ((int)(uint)((int)(_1074 < 0.0f))))) * _999) * exp2(log2(abs(_1074)) * g_vTonemapCrosstalkSaturation.z);
                _1111 = dot(float3(_1106, _1108, _1110), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                _1124 = select((_1111 <= 0.0f), _1111, ((1.0f - exp2(log2(exp2((_1111 / _979) * -1.4426950216293335f)))) * _979)) * select((!(_1111 == 0.0f)), (1.0f / _1111), 0.0f);
                _1129 = (_1124 * _1106);
                _1130 = (_1124 * _1108);
                _1131 = (_1124 * _1110);
              }
            }
          }
          _1140 = (_1129 * g_fTonemapBrightness);
          _1141 = (_1130 * g_fTonemapBrightness);
          _1142 = (_1131 * g_fTonemapBrightness);
        } while (false);
        if (_loop_break_1 && !_loop_break_0) {
          _loop_break_1 = false;
          continue;
        }
      } else {
        _1140 = (_453 * _171);
        _1141 = (_454 * _171);
        _1142 = (_455 * _171);
      }
      if (!(g_bApplyFilmGrain == 0)) {
#if 1
        float3 grain_color = ApplyFilmGrainDirect(float3(_1140, _1141, _1142), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _171, g_vInvOutputRes);
        _1190 = grain_color.x;
        _1191 = grain_color.y;
        _1192 = grain_color.z;
#else
        _1154 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
        _1164 = _1140 / _171;
        _1165 = _1141 / _171;
        _1166 = _1142 / _171;
        _1170 = 1.0f - sqrt(max(dot(float3(_1164, _1165, _1166), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
        _1176 = g_fFilmGrainIntensity * (_171 * 5.0f);
        _1190 = ((((_1176 * ((_1154.x * 2.0f) + -1.0f)) * saturate(_1164)) * _1170) + _1140);
        _1191 = ((((_1176 * ((_1154.y * 2.0f) + -1.0f)) * _1170) * saturate(_1165)) + _1141);
        _1192 = ((((_1176 * ((_1154.z * 2.0f) + -1.0f)) * _1170) * saturate(_1166)) + _1142);
#endif
      } else {
        _1190 = _1140;
        _1191 = _1141;
        _1192 = _1142;
      }
      if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
        _1199 = (g_bHDR == 0);
        do {
          _1226 = _1190;
          _1227 = _1191;
          _1228 = _1192;
          if (!(_1199 || (g_bHDR_scRGB == 0))) {
            _1213 = max(mad(0.043306104838848114f, _1192, mad(0.329291969537735f, _1191, (_1190 * 0.6274019479751587f))), 0.0f);
            _1214 = max(mad(0.0113602289929986f, _1192, mad(0.9195442795753479f, _1191, (_1190 * 0.06909549236297607f))), 0.0f);
            _1215 = max(mad(0.895578145980835f, _1192, mad(0.08802816271781921f, _1191, (_1190 * 0.016393709927797318f))), 0.0f);
            _1226 = mad(-0.07283977419137955f, _1215, mad(-0.5876564383506775f, _1214, (_1213 * 1.6604962348937988f)));
            _1227 = mad(-0.008348013274371624f, _1215, mad(1.1328951120376587f, _1214, (_1213 * -0.1245470941066742f)));
            _1228 = mad(1.118751049041748f, _1215, mad(-0.10059737414121628f, _1214, (_1213 * -0.018153680488467216f)));
          }
          if ((g_bHDR_scRGB == 0) && (!_1199)) {
            _1244 = mad(0.043306104838848114f, _1228, mad(0.329291969537735f, _1227, (_1226 * 0.6274019479751587f)));
            _1245 = mad(0.0113602289929986f, _1228, mad(0.9195442795753479f, _1227, (_1226 * 0.06909549236297607f)));
            _1246 = mad(0.895578145980835f, _1228, mad(0.08802816271781921f, _1227, (_1226 * 0.016393709927797318f)));
          } else {
            _1244 = _1226;
            _1245 = _1227;
            _1246 = _1228;
          }
        } while (false);
        if (_loop_break_1 && !_loop_break_0) {
          _loop_break_1 = false;
          continue;
        }
      } else {
        _1244 = _1190;
        _1245 = _1191;
        _1246 = _1192;
      }
      SV_Target.x = _1244;
      SV_Target.y = _1245;
      SV_Target.z = _1246;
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

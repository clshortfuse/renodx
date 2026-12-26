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
  float _172;
  float _192;
  float _193;
  float _194;
  float _232;
  float _233;
  float _234;
  float _454;
  float _455;
  float _456;
  float _553;
  float _574;
  float _598;
  float _619;
  float _643;
  float _732;
  float _733;
  float _734;
  float _779;
  float _780;
  float _781;
  float _867;
  float _878;
  float _889;
  float _931;
  float _942;
  float _953;
  float _966;
  float _967;
  float _968;
  float _973;
  float _974;
  float _975;
  float _984;
  float _985;
  float _986;
  float _1084;
  float _1085;
  float _1086;
  float _1120;
  float _1121;
  float _1122;
  float _1138;
  float _1139;
  float _1140;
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
  float _196;
  float _200;
  float _201;
  float _202;
  float _203;
  float _212;
  float _213;
  float _227;
  bool _237;
  float _253;
  float _254;
  float _255;
  float _283;
  float _284;
  float _285;
  int _289;
  int _290;
  int _291;
  float _295;
  float _296;
  float _297;
  int _302;
  int _307;
  int _312;
  bool _313;
  bool _314;
  bool _315;
  float4 _333;
  float4 _348;
  float4 _363;
  float4 _378;
  float _385;
  float _392;
  float _396;
  float _397;
  float _401;
  float _405;
  float _414;
  float _417;
  float _420;
  float _422;
  float _424;
  float _426;
  float _430;
  float _431;
  float _432;
  float _435;
  float _438;
  float _441;
  float _443;
  float _462;
  float _463;
  float _464;
  float _511;
  float _512;
  float _513;
  float _523;
  float _524;
  float _525;
  bool _526;
  float _529;
  float _561;
  bool _575;
  float _577;
  float _606;
  bool _620;
  float _622;
  float _651;
  float _668;
  float _669;
  float _670;
  bool _671;
  float _678;
  bool _691;
  float _698;
  bool _711;
  float _718;
  float _753;
  float _754;
  float _755;
  float _769;
  float _774;
  float _787;
  float _789;
  float _795;
  float _803;
  float _817;
  float _818;
  float _819;
  float _824;
  float _852;
  float _853;
  float _854;
  float _896;
  float _898;
  float _899;
  float _900;
  float _902;
  float4 _904;
  float4 _908;
  float _918;
  float _919;
  float _920;
  float _955;
  float4 _998;
  float _1005;
  float _1006;
  float _1007;
  float _1010;
  float _1011;
  float _1012;
  float _1016;
  float _1021;
  float _1035;
  float _1036;
  float _1037;
  float _1042;
  float _1043;
  float _1044;
  float _1045;
  float _1053;
  float _1060;
  float _1061;
  float _1062;
  float _1066;
  float _1073;
  bool _1093;
  float _1107;
  float _1108;
  float _1109;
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
      _161 = (g_bPostProcessApplyTonemap != 0);
      _163 = (g_bPostProcessApplyColorGrade != 0);
      if (!(g_bPostProcessApplyTonemap == 0)) {
        _172 = ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR);
      } else {
        _172 = 1.0f;
      }
      if (_163) {
        _192 = max(_156, 0.0f);
        _193 = max(_157, 0.0f);
        _194 = max(_158, 0.0f);
      } else {
        _192 = _156;
        _193 = _157;
        _194 = _158;
      }
      _196 = g_bBrightness[1];
      _200 = exp2(g_fExposureCompensationInEV100) * _196;
      _201 = _200 * _192;
      _202 = _200 * _193;
      _203 = _200 * _194;
      if (!(g_bApplyVignette == 0)) {
        _212 = ((((g_vOverriddenAspectRatioUVScale.x * _19) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.x + -1.0f) * 0.5f)) * 0.956250011920929f) * min((g_vScreenRes.x / g_vScreenRes.y), 1.7777777910232544f);
        _213 = (((g_vOverriddenAspectRatioUVScale.y * _20) + -0.5f) - ((g_vOverriddenAspectRatioUVScale.y + -1.0f) * 0.5f)) * 0.956250011920929f;
        _227 = saturate(exp2(log2(saturate(1.0f - sqrt((_212 * _212) + (_213 * _213))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
        _232 = (_227 * _201);
        _233 = (_227 * _202);
        _234 = (_227 * _203);
      } else {
        _232 = _201;
        _233 = _202;
        _234 = _203;
      }
      _237 = (g_bEnableHDRLUT == 0);
      if (!(_237 || (!_163))) {
        _253 = exp2(log2(saturate(_232 * 0.00800000037997961f)) * 0.1593017578125f);
        _254 = exp2(log2(saturate(_233 * 0.00800000037997961f)) * 0.1593017578125f);
        _255 = exp2(log2(saturate(_234 * 0.00800000037997961f)) * 0.1593017578125f);
        _283 = saturate(exp2(log2(((_253 * 18.8515625f) + 0.8359375f) / ((_253 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
        _284 = saturate(exp2(log2(((_254 * 18.8515625f) + 0.8359375f) / ((_254 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
        _285 = saturate(exp2(log2(((_255 * 18.8515625f) + 0.8359375f) / ((_255 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
        _289 = int(floor(_283));
        _290 = int(floor(_284));
        _291 = int(floor(_285));
        _295 = _283 - float((int)(_289));
        _296 = _284 - float((int)(_290));
        _297 = _285 - float((int)(_291));
        _302 = ((int)(uint)((int)(_297 > _295))) + ((int)(uint)((int)(_296 > _295)));
        _307 = ((int)(uint)((int)(_297 > _296))) + ((int)(uint)((int)(_295 >= _296)));
        _312 = ((int)(uint)((int)(_295 >= _297))) + ((int)(uint)((int)(_296 >= _297)));
        _313 = (_302 == 0);
        _314 = (_307 == 0);
        _315 = (_312 == 0);
        _333 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_291), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_289), (int)(0))), (int)(47))), min((int)(max((int)(_290), (int)(0))), (int)(47)), 0));
        _348 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_315))) + _291))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_313))) + _289))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_314))) + _290))), (int)(0))), (int)(47)), 0));
        _363 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_312 < (uint)2)))) + _291))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_302 < (uint)2)))) + _289))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_307 < (uint)2)))) + _290))), (int)(0))), (int)(47)), 0));
        _378 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_291 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_289 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_290 + 1u))), (int)(0))), (int)(47)), 0));
        _385 = dot(float3(_295, _296, _297), float3(((float)((bool)_313)), ((float)((bool)_314)), ((float)((bool)_315))));
        _392 = dot(float3(_295, _296, _297), float3(((float)((bool)(uint)(_302 == 2))), ((float)((bool)(uint)(_307 == 2))), ((float)((bool)(uint)(_312 == 2)))));
        _396 = (((_296 + _295) + _297) - _385) - _392;
        _397 = 1.0f - _385;
        _401 = _385 - _396;
        _405 = _396 - _392;
        _414 = (((_392 * _378.x) + (_397 * _333.x)) + (_401 * _348.x)) + (_405 * _363.x);
        _417 = (((_392 * _378.y) + (_397 * _333.y)) + (_401 * _348.y)) + (_405 * _363.y);
        _420 = (((_392 * _378.z) + (_397 * _333.z)) + (_401 * _348.z)) + (_405 * _363.z);
        _422 = mad(0.21580375730991364f, _420, mad(0.3963377773761749f, _417, _414));
        _424 = mad(-0.0638541728258133f, _420, mad(-0.10556134581565857f, _417, _414));
        _426 = mad(-1.2914855480194092f, _420, mad(-0.08948417752981186f, _417, _414));
        _430 = (_422 * _422) * _422;
        _431 = (_424 * _424) * _424;
        _432 = (_426 * _426) * _426;
        _435 = mad(0.23096993565559387f, _432, mad(-3.307711601257324f, _431, (_430 * 4.076741695404053f)));
        _438 = mad(-0.34131938219070435f, _432, mad(2.609757423400879f, _431, (_430 * -1.2684379816055298f)));
        _441 = mad(1.7076146602630615f, _432, mad(-0.7034186124801636f, _431, (_430 * -0.004196086432784796f)));
        _443 = dot(float3(_435, _438, _441), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
        _454 = (lerp(_443, _435, g_fTonemapSaturation));
        _455 = (lerp(_443, _438, g_fTonemapSaturation));
        _456 = (lerp(_443, _441, g_fTonemapSaturation));
      } else {
        _454 = _232;
        _455 = _233;
        _456 = _234;
      }
      if (_161) {
        do {
          _973 = _454;
          _974 = _455;
          _975 = _456;
          if (!(g_iTonemapper == 0)) {
            if (g_iTonemapper == 2) {
#if 1
              float3 agx_color = ApplyRemedyAgX(
                  _454, _455, _456, _172,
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
              _973 = agx_color.x;
              _974 = agx_color.y;
              _975 = agx_color.z;
#else
              _462 = max(_454, 0.0f);
              _463 = max(_455, 0.0f);
              _464 = max(_456, 0.0f);
              _511 = (log2(max(mad(g_vAgxInsetRow0.z, _464, mad(g_vAgxInsetRow0.y, _463, (g_vAgxInsetRow0.x * _462))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
              _512 = (log2(max(mad(g_vAgxInsetRow1.z, _464, mad(g_vAgxInsetRow1.y, _463, (g_vAgxInsetRow1.x * _462))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
              _513 = (log2(max(mad(g_vAgxInsetRow2.z, _464, mad(g_vAgxInsetRow2.y, _463, (g_vAgxInsetRow2.x * _462))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
              do {
                if (g_fAgxHDRRatio > 1.0f) {
                  _523 = max(_511, 0.0f);
                  _524 = max(_512, 0.0f);
                  _525 = max(_513, 0.0f);
                  _526 = (_523 >= 0.6060606241226196f);
                  _529 = (_523 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_526) {
                      _553 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _529)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _529)) + -1.0f));
                    } else {
                      _553 = ((0.6060606241226196f - _523) * g_fAgxSlopeOverToeScale);
                    }
                    _561 = _553 / exp2(log2(exp2(log2(_553) * select(_526, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_526, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    do {
                      if (_526) {
                        _574 = exp2(log2((g_fAgxHDRShoulderRange * _561) + 0.18000000715255737f) * 0.4166666567325592f);
                      } else {
                        _574 = (0.4894371032714844f - (_561 * g_fAgxToeScale));
                      }
                      _575 = (_524 >= 0.6060606241226196f);
                      _577 = (_524 + -0.6060606241226196f) * g_fAgxEVRange;
                      do {
                        if (_575) {
                          _598 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _577)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _577)) + -1.0f));
                        } else {
                          _598 = ((0.6060606241226196f - _524) * g_fAgxSlopeOverToeScale);
                        }
                        _606 = _598 / exp2(log2(exp2(log2(_598) * select(_575, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_575, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                        do {
                          if (_575) {
                            _619 = exp2(log2((g_fAgxHDRShoulderRange * _606) + 0.18000000715255737f) * 0.4166666567325592f);
                          } else {
                            _619 = (0.4894371032714844f - (_606 * g_fAgxToeScale));
                          }
                          _620 = (_525 >= 0.6060606241226196f);
                          _622 = (_525 + -0.6060606241226196f) * g_fAgxEVRange;
                          do {
                            if (_620) {
                              _643 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _622)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _622)) + -1.0f));
                            } else {
                              _643 = ((0.6060606241226196f - _525) * g_fAgxSlopeOverToeScale);
                            }
                            _651 = _643 / exp2(log2(exp2(log2(_643) * select(_620, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_620, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                            if (_620) {
                              _732 = _574;
                              _733 = _619;
                              _734 = exp2(log2((g_fAgxHDRShoulderRange * _651) + 0.18000000715255737f) * 0.4166666567325592f);
                            } else {
                              _732 = _574;
                              _733 = _619;
                              _734 = (0.4894371032714844f - (_651 * g_fAgxToeScale));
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
                  _668 = saturate(_511);
                  _669 = saturate(_512);
                  _670 = saturate(_513);
                  _671 = (_668 >= 0.6060606241226196f);
                  _678 = abs(_668 + -0.6060606241226196f) * select(_671, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                  _691 = (_669 >= 0.6060606241226196f);
                  _698 = abs(_669 + -0.6060606241226196f) * select(_691, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                  _711 = (_670 >= 0.6060606241226196f);
                  _718 = abs(_670 + -0.6060606241226196f) * select(_711, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                  _732 = (((_678 / exp2(log2(exp2(log2(_678) * select(_671, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_671, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_671, g_fAgxShoulderScale, (-0.0f - select(_671, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                  _733 = (((_698 / exp2(log2(exp2(log2(_698) * select(_691, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_691, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_691, g_fAgxShoulderScale, (-0.0f - select(_691, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                  _734 = (((_718 / exp2(log2(exp2(log2(_718) * select(_711, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_711, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_711, g_fAgxShoulderScale, (-0.0f - select(_711, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                }
                _753 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _734, mad(g_vAgxOutsetRow0.y, _733, (_732 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
                _754 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _734, mad(g_vAgxOutsetRow1.y, _733, (_732 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
                _755 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _734, mad(g_vAgxOutsetRow2.y, _733, (_732 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
                _973 = (mad(-0.07283977419137955f, _755, mad(-0.5876564383506775f, _754, (_753 * 1.6604962348937988f))) * _172);
                _974 = (mad(-0.008348013274371624f, _755, mad(1.1328951120376587f, _754, (_753 * -0.1245470941066742f))) * _172);
                _975 = (mad(1.118751049041748f, _755, mad(-0.10059737414121628f, _754, (_753 * -0.018153680488467216f))) * _172);
              } while (false);
              if (_loop_break_1 && !_loop_break_0) break;
#endif
              if (_loop_break_1 && !_loop_break_0) break;
            } else {
              _462 = max(_454, 0.0f);
              _463 = max(_455, 0.0f);
              _464 = max(_456, 0.0f);
              _769 = dot(float3(_462, _463, _464), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
              do {
                _779 = _462;
                _780 = _463;
                _781 = _464;
                if (!(_769 == 0.0f)) {
                  _774 = max(dot(float3(_454, _455, _456), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _769;
                  _779 = (_774 * _462);
                  _780 = (_774 * _463);
                  _781 = (_774 * _464);
                }
                _787 = max(max(_779, max(_780, _781)), 0.0f);
                _789 = 1.0f / max(_787, 1.1754943508222875e-38f);
                _795 = (pow(_787, g_vTonemapGTParams.x));
                _803 = _795 / (((pow(_795, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
                _817 = exp2(log2(_789 * _779) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
                _818 = exp2(log2(_789 * _780) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
                _819 = exp2(log2(_789 * _781) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
                _824 = log2(_803);
                _852 = saturate(exp2(log2((exp2(_824 * g_vTonemapCrosstalk.x) * (1.0f - _817)) + _817) * g_vTonemapCrosstalkSaturation.x) * _803);
                _853 = saturate(exp2(log2((exp2(_824 * g_vTonemapCrosstalk.y) * (1.0f - _818)) + _818) * g_vTonemapCrosstalkSaturation.y) * _803);
                _854 = saturate(exp2(log2((exp2(_824 * g_vTonemapCrosstalk.z) * (1.0f - _819)) + _819) * g_vTonemapCrosstalkSaturation.z) * _803);
                if (_237) {
                  do {
                    _966 = _852;
                    _967 = _853;
                    _968 = _854;
                    if (_163) {
                      do {
                        [branch] if (!(_852 <= 0.0031308000907301903f)) {
                          _867 = (((pow(_852, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        }
                        else {
                          _867 = (_852 * 12.920000076293945f);
                        }
                        do {
                          [branch] if (!(_853 <= 0.0031308000907301903f)) {
                            _878 = (((pow(_853, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                          }
                          else {
                            _878 = (_853 * 12.920000076293945f);
                          }
                          do {
                            [branch] if (!(_854 <= 0.0031308000907301903f)) {
                              _889 = (((pow(_854, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                            }
                            else {
                              _889 = (_854 * 12.920000076293945f);
                            }
                            _896 = (saturate(_878) * 0.96875f) + 0.015625f;
                            _898 = max((saturate(_889) * 31.0f), 0.0f);
                            _899 = floor(_898);
                            _900 = _898 - _899;
                            _902 = (((saturate(_867) * 0.96875f) + 0.015625f) + _899) * 0.03125f;
                            _904 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_902, _896), 0.0f);
                            _908 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_902 + 0.03125f), _896), 0.0f);
                            _918 = ((_908.x - _904.x) * _900) + _904.x;
                            _919 = ((_908.y - _904.y) * _900) + _904.y;
                            _920 = ((_908.z - _904.z) * _900) + _904.z;
                            do {
                              [branch] if (!(_918 <= 0.040449999272823334f)) {
                                _931 = exp2(log2((_918 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              else {
                                _931 = (_918 * 0.07739938050508499f);
                              }
                              do {
                                [branch] if (!(_919 <= 0.040449999272823334f)) {
                                  _942 = exp2(log2((_919 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                                }
                                else {
                                  _942 = (_919 * 0.07739938050508499f);
                                }
                                do {
                                  [branch] if (!(_920 <= 0.040449999272823334f)) {
                                    _953 = exp2(log2((_920 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                                  }
                                  else {
                                    _953 = (_920 * 0.07739938050508499f);
                                  }
                                  _955 = dot(float3(_931, _942, _953), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                                  _966 = (lerp(_955, _931, g_fTonemapSaturation));
                                  _967 = (lerp(_955, _942, g_fTonemapSaturation));
                                  _968 = (lerp(_955, _953, g_fTonemapSaturation));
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
                    _973 = (_966 * _172);
                    _974 = (_967 * _172);
                    _975 = (_968 * _172);
                  } while (false);
                  if (_loop_break_1 && !_loop_break_0) break;
                } else {
                  _973 = _852;
                  _974 = _853;
                  _975 = _854;
                }
              } while (false);
              if (_loop_break_1 && !_loop_break_0) break;
            }
          }
          _984 = (_973 * g_fTonemapBrightness);
          _985 = (_974 * g_fTonemapBrightness);
          _986 = (_975 * g_fTonemapBrightness);
        } while (false);
        if (_loop_break_1 && !_loop_break_0) {
          _loop_break_1 = false;
          continue;
        }
      } else {
        _984 = (_454 * _172);
        _985 = (_455 * _172);
        _986 = (_456 * _172);
      }
      if (!(g_bApplyFilmGrain == 0)) {
#if 1
        float3 grain_color;
        if (!(_161)) {
          grain_color = ApplyFilmGrainDirect(float3(_984, _985, _986), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _172, g_vInvOutputRes);
        } else {
          grain_color = ApplyFilmGrainReinhardDelta(float3(_984, _985, _986), g_tFilmGrain, SV_Position, g_vFilmGrainOffset, g_fFilmGrainIntensity, _172, g_vInvOutputRes);
        }
        _1084 = grain_color.x;
        _1085 = grain_color.y;
        _1086 = grain_color.z;
#else
        _998 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(SV_Position.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(SV_Position.y)))) % 512), 0));
        _1005 = (_998.x * 2.0f) + -1.0f;
        _1006 = (_998.y * 2.0f) + -1.0f;
        _1007 = (_998.z * 2.0f) + -1.0f;
        if (!(_161)) {
          _1010 = _984 / _172;
          _1011 = _985 / _172;
          _1012 = _986 / _172;
          _1016 = 1.0f - sqrt(max(dot(float3(_1010, _1011, _1012), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f));
          _1021 = g_fFilmGrainIntensity * (_172 * 5.0f);
          _1084 = ((((_1021 * _1005) * saturate(_1010)) * _1016) + _984);
          _1085 = ((((_1021 * _1006) * _1016) * saturate(_1011)) + _985);
          _1086 = ((((_1021 * _1007) * _1016) * saturate(_1012)) + _986);
        } else {
          _1035 = saturate(_984);
          _1036 = saturate(_985);
          _1037 = saturate(_986);
          _1042 = 1.0f / max(1.1754943508222875e-38f, (1.0f - max(_1035, max(_1036, _1037))));
          _1043 = _1042 * _1035;
          _1044 = _1042 * _1036;
          _1045 = _1042 * _1037;
          _1053 = ((1.0f - sqrt(dot(float3(_1043, _1044, _1045), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)))) * 5.0f) * g_fFilmGrainIntensity;
          _1060 = ((_1053 * _1005) * min(1.0f, _1043)) + _1043;
          _1061 = ((_1053 * _1006) * min(1.0f, _1044)) + _1044;
          _1062 = ((_1053 * _1007) * min(1.0f, _1045)) + _1045;
          _1066 = 1.0f / (max(_1060, max(_1061, _1062)) + 1.0f);
          _1073 = 1.0f / (max(_1043, max(_1044, _1045)) + 1.0f);
          _1084 = (((_1060 * _1066) + _984) - (_1073 * _1043));
          _1085 = (((_1061 * _1066) + _985) - (_1073 * _1044));
          _1086 = (((_1062 * _1066) + _986) - (_1073 * _1045));
        }
#endif
      } else {
        _1084 = _984;
        _1085 = _985;
        _1086 = _986;
      }
      if (!(g_bPostProcessConvertToBackBufferFormat == 0)) {
        _1093 = (g_bHDR == 0);
        do {
          _1120 = _1084;
          _1121 = _1085;
          _1122 = _1086;
          if (!(_1093 || (g_bHDR_scRGB == 0))) {
            _1107 = max(mad(0.043306104838848114f, _1086, mad(0.329291969537735f, _1085, (_1084 * 0.6274019479751587f))), 0.0f);
            _1108 = max(mad(0.0113602289929986f, _1086, mad(0.9195442795753479f, _1085, (_1084 * 0.06909549236297607f))), 0.0f);
            _1109 = max(mad(0.895578145980835f, _1086, mad(0.08802816271781921f, _1085, (_1084 * 0.016393709927797318f))), 0.0f);
            _1120 = mad(-0.07283977419137955f, _1109, mad(-0.5876564383506775f, _1108, (_1107 * 1.6604962348937988f)));
            _1121 = mad(-0.008348013274371624f, _1109, mad(1.1328951120376587f, _1108, (_1107 * -0.1245470941066742f)));
            _1122 = mad(1.118751049041748f, _1109, mad(-0.10059737414121628f, _1108, (_1107 * -0.018153680488467216f)));
          }
          if ((g_bHDR_scRGB == 0) && (!_1093)) {
            _1138 = mad(0.043306104838848114f, _1122, mad(0.329291969537735f, _1121, (_1120 * 0.6274019479751587f)));
            _1139 = mad(0.0113602289929986f, _1122, mad(0.9195442795753479f, _1121, (_1120 * 0.06909549236297607f)));
            _1140 = mad(0.895578145980835f, _1122, mad(0.08802816271781921f, _1121, (_1120 * 0.016393709927797318f)));
          } else {
            _1138 = _1120;
            _1139 = _1121;
            _1140 = _1122;
          }
        } while (false);
        if (_loop_break_1 && !_loop_break_0) {
          _loop_break_1 = false;
          continue;
        }
      } else {
        _1138 = _1084;
        _1139 = _1085;
        _1140 = _1086;
      }
      SV_Target.x = _1138;
      SV_Target.y = _1139;
      SV_Target.z = _1140;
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

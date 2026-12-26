#include "./tonemap.hlsli"

Texture2D<float4> g_tFilmGrain : register(t0);

Texture2D<float4> g_tBaseColorCorrectionMap : register(t1);

Texture2D<float4> g_tTexture2D : register(t2);

cbuffer shared_sys : register(b0) {
  float2 g_vScreenRes : packoffset(c000.x);
  float2 g_vInvScreenRes : packoffset(c000.z);
};

cbuffer shared_hdr_global : register(b1) {
  int g_bHDR : packoffset(c000.x);
  int g_bHDR_scRGB : packoffset(c000.y);
  float g_fSDRBrightnessMultiplier : packoffset(c000.z);
  float g_fMaxOutputNits : packoffset(c000.w);
};

cbuffer shared_tonemap_general : register(b2) {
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

cbuffer shared_tonemap_post : register(b3) {
  float g_fPaperWhite : packoffset(c000.x);
  int g_bApplyVignette : packoffset(c000.y);
  int g_bApplyFilmGrain : packoffset(c000.z);
};

cbuffer embedded_shapeengine : register(b4) {
  row_major float4x4 g_mShapeEngineLocalToClip : packoffset(c000.x);
  row_major float4x4 g_mShapeEngineColorTransform : packoffset(c004.x);
  float4 g_vShapeEngineColorAdd : packoffset(c008.x);
  float4 g_vShapeEngineCircle : packoffset(c009.x);
  float2 g_vShapeEngineInvTexSize : packoffset(c010.x);
  float2 g_vShapeEngineHalfPixelOffset : packoffset(c010.z);
  uint2 g_vShapeEngineInstanceDataOffsetAndStride : packoffset(c011.x);
  float g_fShapeEnginePointSize : packoffset(c011.z);
  int g_iShapeEngineInstanceStartIndex : packoffset(c011.w);
  float g_fGridPrimaryDivisions : packoffset(c012.x);
  float g_fGridSecondaryDivisions : packoffset(c012.y);
  float g_fGridPrimaryLineThickness : packoffset(c012.z);
  float g_fGridSecondaryLineThickness : packoffset(c012.w);
  float4 g_vGridPrimaryColor : packoffset(c013.x);
  float4 g_vGridSecondaryColor : packoffset(c014.x);
};

SamplerState g_sLinearClamp_internal : register(s6, space1);

SamplerState g_sSampler : register(s0);

// DXIL FirstbitHi: returns bit position counting from MSB (leading zeros count)
uint firstbithigh_msb(int value) {
  return (value == 0) ? 0xFFFFFFFF : (31u - firstbithigh(value));
}
uint firstbithigh_msb(uint value) {
  return (value == 0) ? 0xFFFFFFFF : (31u - firstbithigh(value));
}

float4 main(
    linear float3 TEXCOORD : TEXCOORD,
    linear float4 COLOR : COLOR,
    precise noperspective float4 SV_Position : SV_Position) : SV_Target {
  float4 SV_Target;
  float4 _19;
  float _30;
  float _31;
  float _32;
  float _54;
  float _57;
  float _58;
  float _68;
  float _69;
  float _70;
  float _71;
  uint2 _117;
  float _122;
  float _126;
  bool _127;
  float _130;
  float _131;
  bool _134;
  float _144;
  float _145;
  float _148;
  float _149;
  float _150;
  float _184;
  float _185;
  float _186;
  float _228;
  float _229;
  float _230;
  float _449;
  float _450;
  float _451;
  float _547;
  float _568;
  float _592;
  float _613;
  float _637;
  float _726;
  float _727;
  float _728;
  float _778;
  float _779;
  float _780;
  float _865;
  float _876;
  float _887;
  float _929;
  float _940;
  float _951;
  float _1122;
  float _1123;
  float _1124;
  float _1140;
  float _1141;
  float _1142;
  float _164;
  float _165;
  float _179;
  float4 _197;
  float _217;
  bool _233;
  float _247;
  float _248;
  float _249;
  float _277;
  float _278;
  float _279;
  int _283;
  int _284;
  int _285;
  float _289;
  float _290;
  float _291;
  int _296;
  int _301;
  int _306;
  bool _307;
  bool _308;
  bool _309;
  float4 _327;
  float4 _342;
  float4 _357;
  float4 _372;
  float _379;
  float _386;
  float _390;
  float _391;
  float _395;
  float _399;
  float _408;
  float _411;
  float _414;
  float _416;
  float _418;
  float _420;
  float _424;
  float _425;
  float _426;
  float _429;
  float _432;
  float _435;
  float _438;
  float _481;
  float _482;
  float _483;
  float _505;
  float _506;
  float _507;
  float _517;
  float _518;
  float _519;
  bool _520;
  float _523;
  float _555;
  bool _569;
  float _571;
  float _600;
  bool _614;
  float _616;
  float _645;
  float _662;
  float _663;
  float _664;
  bool _665;
  float _672;
  bool _685;
  float _692;
  bool _705;
  float _712;
  float _747;
  float _748;
  float _749;
  float _765;
  float _766;
  float _767;
  float _768;
  float _773;
  float _786;
  float _788;
  float _794;
  float _802;
  float _816;
  float _817;
  float _818;
  float _823;
  float _851;
  float _852;
  float _853;
  float _894;
  float _896;
  float _897;
  float _898;
  float _900;
  float4 _902;
  float4 _906;
  float _916;
  float _917;
  float _918;
  float _954;
  float _972;
  float _977;
  float _979;
  float _980;
  float _981;
  float _982;
  float _992;
  float _996;
  float _1045;
  float _1046;
  float _1047;
  float _1052;
  float _1065;
  float _1066;
  float _1067;
  float _1099;
  float _1101;
  float _1103;
  float _1104;
  float _1117;
  _19 = g_tTexture2D.Sample(g_sSampler, float2(TEXCOORD.x, TEXCOORD.y));
  _30 = (pow(_19.x, 0.012683313339948654f));
  _31 = (pow(_19.y, 0.012683313339948654f));
  _32 = (pow(_19.z, 0.012683313339948654f));
  _54 = exp2(log2(max((_30 + -0.8359375f), 0.0f) / (18.8515625f - (_30 * 18.6875f))) * 6.277394771575928f);
  _57 = exp2(log2(max((_31 + -0.8359375f), 0.0f) / (18.8515625f - (_31 * 18.6875f))) * 6.277394771575928f) * 125.0f;
  _58 = exp2(log2(max((_32 + -0.8359375f), 0.0f) / (18.8515625f - (_32 * 18.6875f))) * 6.277394771575928f) * 125.0f;
  _68 = mad(-0.07283977419137955f, _58, mad(-0.5876564383506775f, _57, (_54 * 207.56202697753906f))) * COLOR.x;
  _69 = mad(-0.008348013274371624f, _58, mad(1.1328951120376587f, _57, (_54 * -15.568387031555176f))) * COLOR.y;
  _70 = mad(1.118751049041748f, _58, mad(-0.10059737414121628f, _57, (_54 * -2.26921010017395f))) * COLOR.z;
  _71 = _19.w * COLOR.w;
  g_tTexture2D.GetDimensions(_117.x, _117.y);
  _122 = float((int)((int)(_117.x))) / float((int)((int)(_117.y)));
  _126 = g_vScreenRes.x / g_vScreenRes.y;
  _127 = (_122 >= _126);
  _130 = select(_127, 1.0f, (_126 / _122));
  _131 = select(_127, (_122 / _126), 1.0f);
  _134 = (g_bHDR == 0);
  _144 = g_vInvScreenRes.x * SV_Position.x;
  _145 = g_vInvScreenRes.y * SV_Position.y;
  _148 = max((g_vShapeEngineColorAdd.x + mad((g_mShapeEngineColorTransform[3].x), _71, mad((g_mShapeEngineColorTransform[2].x), _70, mad((g_mShapeEngineColorTransform[1].x), _69, ((g_mShapeEngineColorTransform[0].x) * _68))))), 0.0f);
  _149 = max((g_vShapeEngineColorAdd.y + mad((g_mShapeEngineColorTransform[3].y), _71, mad((g_mShapeEngineColorTransform[2].y), _70, mad((g_mShapeEngineColorTransform[1].y), _69, ((g_mShapeEngineColorTransform[0].y) * _68))))), 0.0f);
  _150 = max((g_vShapeEngineColorAdd.z + mad((g_mShapeEngineColorTransform[3].z), _71, mad((g_mShapeEngineColorTransform[2].z), _70, mad((g_mShapeEngineColorTransform[1].z), _69, ((g_mShapeEngineColorTransform[0].z) * _68))))), 0.0f);
  if (!(g_bApplyVignette == 0)) {
    _164 = ((((_130 * _144) + -0.5f) - ((_130 + -1.0f) * 0.5f)) * 0.956250011920929f) * min(_126, 1.7777777910232544f);
    _165 = (((_131 * _145) + -0.5f) - ((_131 + -1.0f) * 0.5f)) * 0.956250011920929f;
    _179 = saturate(exp2(log2(saturate(1.0f - sqrt((_164 * _164) + (_165 * _165))) + 0.05000000074505806f) * g_fVignetteExp) * 1.0499999523162842f);
    _184 = (_179 * _148);
    _185 = (_179 * _149);
    _186 = (_179 * _150);
  } else {
    _184 = _148;
    _185 = _149;
    _186 = _150;
  }
  if (!(g_bApplyFilmGrain == 0)) {
#if 1
    float3 grain_color = ApplyFilmGrainDirect(float3(_184, _185, _186), g_tFilmGrain, float4(_144 * g_vScreenRes.x, _145 * g_vScreenRes.y, 0.0f, 0.0f), g_vFilmGrainOffset, g_fFilmGrainIntensity, 1.0f, g_vInvScreenRes);
    _228 = grain_color.x;
    _229 = grain_color.y;
    _230 = grain_color.z;
#else
    _197 = g_tFilmGrain.Load(int3((((int)((uint)(g_vFilmGrainOffset.x) + (uint)(int(_144 * g_vScreenRes.x)))) % 512), (((int)((uint)(g_vFilmGrainOffset.y) + (uint)(int(_145 * g_vScreenRes.y)))) % 512), 0));
    _217 = g_fFilmGrainIntensity * ((1.0f - sqrt(max(dot(float3(_184, _185, _186), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f))) * 5.0f);
    _228 = (((_217 * ((_197.x * 2.0f) + -1.0f)) * saturate(_184)) + _184);
    _229 = (((_217 * ((_197.y * 2.0f) + -1.0f)) * saturate(_185)) + _185);
    _230 = (((_217 * ((_197.z * 2.0f) + -1.0f)) * saturate(_186)) + _186);
#endif
  } else {
    _228 = _184;
    _229 = _185;
    _230 = _186;
  }
  _233 = (g_bEnableHDRLUT == 0);
  if (!(_233)) {
    _247 = exp2(log2(saturate(_228 * 0.00800000037997961f)) * 0.1593017578125f);
    _248 = exp2(log2(saturate(_229 * 0.00800000037997961f)) * 0.1593017578125f);
    _249 = exp2(log2(saturate(_230 * 0.00800000037997961f)) * 0.1593017578125f);
    _277 = saturate(exp2(log2(((_247 * 18.8515625f) + 0.8359375f) / ((_247 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _278 = saturate(exp2(log2(((_248 * 18.8515625f) + 0.8359375f) / ((_248 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _279 = saturate(exp2(log2(((_249 * 18.8515625f) + 0.8359375f) / ((_249 * 18.6875f) + 1.0f)) * 78.84375f)) * 47.0f;
    _283 = int(floor(_277));
    _284 = int(floor(_278));
    _285 = int(floor(_279));
    _289 = _277 - float((int)(_283));
    _290 = _278 - float((int)(_284));
    _291 = _279 - float((int)(_285));
    _296 = ((int)(uint)((int)(_291 > _289))) + ((int)(uint)((int)(_290 > _289)));
    _301 = ((int)(uint)((int)(_291 > _290))) + ((int)(uint)((int)(_289 >= _290)));
    _306 = ((int)(uint)((int)(_289 >= _291))) + ((int)(uint)((int)(_290 >= _291)));
    _307 = (_296 == 0);
    _308 = (_301 == 0);
    _309 = (_306 == 0);
    _327 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(_285), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(_283), (int)(0))), (int)(47))), min((int)(max((int)(_284), (int)(0))), (int)(47)), 0));
    _342 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)(_309))) + _285))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)(_307))) + _283))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)(_308))) + _284))), (int)(0))), (int)(47)), 0));
    _357 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_306 < (uint)2)))) + _285))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_296 < (uint)2)))) + _283))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(((uint)((int)(uint)((int)((uint)_301 < (uint)2)))) + _284))), (int)(0))), (int)(47)), 0));
    _372 = g_tBaseColorCorrectionMap.Load(int3(((min((int)(max((int)(((int)(_285 + 1u))), (int)(0))), (int)(47)) * 48) + min((int)(max((int)(((int)(_283 + 1u))), (int)(0))), (int)(47))), min((int)(max((int)(((int)(_284 + 1u))), (int)(0))), (int)(47)), 0));
    _379 = dot(float3(_289, _290, _291), float3(((float)((bool)_307)), ((float)((bool)_308)), ((float)((bool)_309))));
    _386 = dot(float3(_289, _290, _291), float3(((float)((bool)(uint)(_296 == 2))), ((float)((bool)(uint)(_301 == 2))), ((float)((bool)(uint)(_306 == 2)))));
    _390 = (((_290 + _289) + _291) - _379) - _386;
    _391 = 1.0f - _379;
    _395 = _379 - _390;
    _399 = _390 - _386;
    _408 = (((_386 * _372.x) + (_391 * _327.x)) + (_395 * _342.x)) + (_399 * _357.x);
    _411 = (((_386 * _372.y) + (_391 * _327.y)) + (_395 * _342.y)) + (_399 * _357.y);
    _414 = (((_386 * _372.z) + (_391 * _327.z)) + (_395 * _342.z)) + (_399 * _357.z);
    _416 = mad(0.21580375730991364f, _414, mad(0.3963377773761749f, _411, _408));
    _418 = mad(-0.0638541728258133f, _414, mad(-0.10556134581565857f, _411, _408));
    _420 = mad(-1.2914855480194092f, _414, mad(-0.08948417752981186f, _411, _408));
    _424 = (_416 * _416) * _416;
    _425 = (_418 * _418) * _418;
    _426 = (_420 * _420) * _420;
    _429 = mad(0.23096993565559387f, _426, mad(-3.307711601257324f, _425, (_424 * 4.076741695404053f)));
    _432 = mad(-0.34131938219070435f, _426, mad(2.609757423400879f, _425, (_424 * -1.2684379816055298f)));
    _435 = mad(1.7076146602630615f, _426, mad(-0.7034186124801636f, _425, (_424 * -0.004196086432784796f)));
    _438 = dot(float3(_429, _432, _435), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
    _449 = (lerp(_438, _429, g_fTonemapSaturation));
    _450 = (lerp(_438, _432, g_fTonemapSaturation));
    _451 = (lerp(_438, _435, g_fTonemapSaturation));
  } else {
    _449 = _228;
    _450 = _229;
    _451 = _230;
  }
  if (!(g_iTonemapper == 0)) {
    if (g_iTonemapper == 2) {
#if 1
      float3 agx_color = ApplyRemedyAgX(
          _449, _450, _451, ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR),
          g_bHDR, g_fAgxMinEV, g_fAgxEVRange, g_fAgxRcpEVRange,
          g_fAgxToePower, g_fAgxShoulderPower, g_fAgxToeScale, g_fAgxShoulderScale,
          g_fAgxRcpToePower, g_fAgxRcpShoulderPower,
          g_fAgxSlopeOverToeScale, g_fAgxSlopeOverShoulderScale,
          g_vAgxInsetRow0, g_vAgxInsetRow1, g_vAgxInsetRow2,
          g_vAgxOutsetRow0, g_vAgxOutsetRow1, g_vAgxOutsetRow2,
          g_fAgxHDRRatio, g_fAgxHDRHighlightContrast, g_fAgxHDRContrastEase,
          g_fAgxHDRShoulderPower, g_fAgxHDRRcpShoulderPower,
          g_fAgxHDRShoulderRange, g_fAgxHDRMidGreyOverShoulderRange,
          float2(_144, _145));
      _1122 = agx_color.x;
      _1123 = agx_color.y;
      _1124 = agx_color.z;
#else
      _481 = max(_449, 0.0f);
      _482 = max(_450, 0.0f);
      _483 = max(_451, 0.0f);
      _505 = (log2(max(mad(g_vAgxInsetRow0.z, _483, mad(g_vAgxInsetRow0.y, _482, (_481 * g_vAgxInsetRow0.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
      _506 = (log2(max(mad(g_vAgxInsetRow1.z, _483, mad(g_vAgxInsetRow1.y, _482, (_481 * g_vAgxInsetRow1.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
      _507 = (log2(max(mad(g_vAgxInsetRow2.z, _483, mad(g_vAgxInsetRow2.y, _482, (_481 * g_vAgxInsetRow2.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
      do {
        if (g_fAgxHDRRatio > 1.0f) {
          _517 = max(_505, 0.0f);
          _518 = max(_506, 0.0f);
          _519 = max(_507, 0.0f);
          _520 = (_517 >= 0.6060606241226196f);
          _523 = (_517 + -0.6060606241226196f) * g_fAgxEVRange;
          do {
            if (_520) {
              _547 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _523)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _523)) + -1.0f));
            } else {
              _547 = ((0.6060606241226196f - _517) * g_fAgxSlopeOverToeScale);
            }
            _555 = _547 / exp2(log2(exp2(log2(_547) * select(_520, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_520, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
            do {
              if (_520) {
                _568 = exp2(log2((g_fAgxHDRShoulderRange * _555) + 0.18000000715255737f) * 0.4166666567325592f);
              } else {
                _568 = (0.4894371032714844f - (_555 * g_fAgxToeScale));
              }
              _569 = (_518 >= 0.6060606241226196f);
              _571 = (_518 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_569) {
                  _592 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _571)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _571)) + -1.0f));
                } else {
                  _592 = ((0.6060606241226196f - _518) * g_fAgxSlopeOverToeScale);
                }
                _600 = _592 / exp2(log2(exp2(log2(_592) * select(_569, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_569, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_569) {
                    _613 = exp2(log2((g_fAgxHDRShoulderRange * _600) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _613 = (0.4894371032714844f - (_600 * g_fAgxToeScale));
                  }
                  _614 = (_519 >= 0.6060606241226196f);
                  _616 = (_519 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_614) {
                      _637 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _616)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _616)) + -1.0f));
                    } else {
                      _637 = ((0.6060606241226196f - _519) * g_fAgxSlopeOverToeScale);
                    }
                    _645 = _637 / exp2(log2(exp2(log2(_637) * select(_614, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_614, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    if (_614) {
                      _726 = _568;
                      _727 = _613;
                      _728 = exp2(log2((g_fAgxHDRShoulderRange * _645) + 0.18000000715255737f) * 0.4166666567325592f);
                    } else {
                      _726 = _568;
                      _727 = _613;
                      _728 = (0.4894371032714844f - (_645 * g_fAgxToeScale));
                    }
                  } while (false);
                } while (false);
              } while (false);
            } while (false);
          } while (false);
        } else {
          _662 = saturate(_505);
          _663 = saturate(_506);
          _664 = saturate(_507);
          _665 = (_662 >= 0.6060606241226196f);
          _672 = abs(_662 + -0.6060606241226196f) * select(_665, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
          _685 = (_663 >= 0.6060606241226196f);
          _692 = abs(_663 + -0.6060606241226196f) * select(_685, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
          _705 = (_664 >= 0.6060606241226196f);
          _712 = abs(_664 + -0.6060606241226196f) * select(_705, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
          _726 = (((_672 / exp2(log2(exp2(log2(_672) * select(_665, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_665, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_665, g_fAgxShoulderScale, (-0.0f - select(_665, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
          _727 = (((_692 / exp2(log2(exp2(log2(_692) * select(_685, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_685, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_685, g_fAgxShoulderScale, (-0.0f - select(_685, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
          _728 = (((_712 / exp2(log2(exp2(log2(_712) * select(_705, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_705, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_705, g_fAgxShoulderScale, (-0.0f - select(_705, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
        }
        _747 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _728, mad(g_vAgxOutsetRow0.y, _727, (_726 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
        _748 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _728, mad(g_vAgxOutsetRow1.y, _727, (_726 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
        _749 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _728, mad(g_vAgxOutsetRow2.y, _727, (_726 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
        _1122 = (mad(-0.07283977419137955f, _749, mad(-0.5876564383506775f, _748, (_747 * 1.6604962348937988f))) * g_fPaperWhite);
        _1123 = (mad(-0.008348013274371624f, _749, mad(1.1328951120376587f, _748, (_747 * -0.1245470941066742f))) * g_fPaperWhite);
        _1124 = (mad(1.118751049041748f, _749, mad(-0.10059737414121628f, _748, (_747 * -0.018153680488467216f))) * g_fPaperWhite);
      } while (false);
#endif
    } else {
      if (_134 || _233) {
        _765 = max(_449, 0.0f);
        _766 = max(_450, 0.0f);
        _767 = max(_451, 0.0f);
        _768 = dot(float3(_765, _766, _767), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
        do {
          _778 = _765;
          _779 = _766;
          _780 = _767;
          if (!(_768 == 0.0f)) {
            _773 = max(dot(float3(_449, _450, _451), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _768;
            _778 = (_773 * _765);
            _779 = (_773 * _766);
            _780 = (_773 * _767);
          }
          _786 = max(max(_778, max(_779, _780)), 0.0f);
          _788 = 1.0f / max(_786, 1.1754943508222875e-38f);
          _794 = (pow(_786, g_vTonemapGTParams.x));
          _802 = _794 / (((pow(_794, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
          _816 = exp2(log2(_788 * _778) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
          _817 = exp2(log2(_788 * _779) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
          _818 = exp2(log2(_788 * _780) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
          _823 = log2(_802);
          _851 = saturate(exp2(log2((exp2(_823 * g_vTonemapCrosstalk.x) * (1.0f - _816)) + _816) * g_vTonemapCrosstalkSaturation.x) * _802);
          _852 = saturate(exp2(log2((exp2(_823 * g_vTonemapCrosstalk.y) * (1.0f - _817)) + _817) * g_vTonemapCrosstalkSaturation.y) * _802);
          _853 = saturate(exp2(log2((exp2(_823 * g_vTonemapCrosstalk.z) * (1.0f - _818)) + _818) * g_vTonemapCrosstalkSaturation.z) * _802);
          if (_233) {
            do {
              [branch] if (!(_851 <= 0.0031308000907301903f)) {
                _865 = (((pow(_851, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
              }
              else {
                _865 = (_851 * 12.920000076293945f);
              }
              do {
                [branch] if (!(_852 <= 0.0031308000907301903f)) {
                  _876 = (((pow(_852, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                }
                else {
                  _876 = (_852 * 12.920000076293945f);
                }
                do {
                  [branch] if (!(_853 <= 0.0031308000907301903f)) {
                    _887 = (((pow(_853, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                  }
                  else {
                    _887 = (_853 * 12.920000076293945f);
                  }
                  _894 = (saturate(_876) * 0.96875f) + 0.015625f;
                  _896 = max((saturate(_887) * 31.0f), 0.0f);
                  _897 = floor(_896);
                  _898 = _896 - _897;
                  _900 = (((saturate(_865) * 0.96875f) + 0.015625f) + _897) * 0.03125f;
                  _902 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2(_900, _894), 0.0f);
                  _906 = g_tBaseColorCorrectionMap.SampleLevel(g_sLinearClamp_internal, float2((_900 + 0.03125f), _894), 0.0f);
                  _916 = ((_906.x - _902.x) * _898) + _902.x;
                  _917 = ((_906.y - _902.y) * _898) + _902.y;
                  _918 = ((_906.z - _902.z) * _898) + _902.z;
                  do {
                    [branch] if (!(_916 <= 0.040449999272823334f)) {
                      _929 = exp2(log2((_916 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                    }
                    else {
                      _929 = (_916 * 0.07739938050508499f);
                    }
                    do {
                      [branch] if (!(_917 <= 0.040449999272823334f)) {
                        _940 = exp2(log2((_917 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                      }
                      else {
                        _940 = (_917 * 0.07739938050508499f);
                      }
                      do {
                        [branch] if (!(_918 <= 0.040449999272823334f)) {
                          _951 = exp2(log2((_918 + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                        }
                        else {
                          _951 = (_918 * 0.07739938050508499f);
                        }
                        _954 = dot(float3(_929, _940, _951), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                        _1122 = ((lerp(_954, _929, g_fTonemapSaturation)) * g_fPaperWhite);
                        _1123 = ((lerp(_954, _940, g_fTonemapSaturation)) * g_fPaperWhite);
                        _1124 = ((lerp(_954, _951, g_fTonemapSaturation)) * g_fPaperWhite);
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } while (false);
          } else {
            _1122 = _851;
            _1123 = _852;
            _1124 = _853;
          }
        } while (false);
      } else {
        _972 = g_fMaxOutputNits * 0.012500000186264515f;
        _977 = max(abs(_449), max(abs(_450), abs(_451)));
        _979 = 1.0f / max(_977, 1.1754943508222875e-38f);
        _980 = _979 * _449;
        _981 = _979 * _450;
        _982 = _979 * _451;
        _992 = (g_fPaperWhite * 0.18000000715255737f) * exp2(log2((pow(_977, g_vTonemapGTParams.x)) * 5.55555534362793f) * (1.0f / g_vTonemapGTParams.x));
        _996 = dot(float3((_992 * _980), (_992 * _981), (_992 * _982)), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
        _1045 = exp2(log2(abs(_980)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x)) * float((int)(((int)(uint)((int)(_980 > 0.0f))) - ((int)(uint)((int)(_980 < 0.0f)))));
        _1046 = exp2(log2(abs(_981)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y)) * float((int)(((int)(uint)((int)(_981 > 0.0f))) - ((int)(uint)((int)(_981 < 0.0f)))));
        _1047 = exp2(log2(abs(_982)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z)) * float((int)(((int)(uint)((int)(_982 > 0.0f))) - ((int)(uint)((int)(_982 < 0.0f)))));
        _1052 = log2(saturate(select((_996 <= 0.0f), _996, ((1.0f - exp2(log2(exp2((_996 / _972) * -1.4426950216293335f)))) * _972)) / _972));
        _1065 = (exp2(_1052 * g_vTonemapCrosstalk.x) * (1.0f - _1045)) + _1045;
        _1066 = (exp2(_1052 * g_vTonemapCrosstalk.y) * (1.0f - _1046)) + _1046;
        _1067 = (exp2(_1052 * g_vTonemapCrosstalk.z) * (1.0f - _1047)) + _1047;
        _1099 = (float((int)(((int)(uint)((int)(_1065 > 0.0f))) - ((int)(uint)((int)(_1065 < 0.0f))))) * _992) * exp2(log2(abs(_1065)) * g_vTonemapCrosstalkSaturation.x);
        _1101 = (float((int)(((int)(uint)((int)(_1066 > 0.0f))) - ((int)(uint)((int)(_1066 < 0.0f))))) * _992) * exp2(log2(abs(_1066)) * g_vTonemapCrosstalkSaturation.y);
        _1103 = (float((int)(((int)(uint)((int)(_1067 > 0.0f))) - ((int)(uint)((int)(_1067 < 0.0f))))) * _992) * exp2(log2(abs(_1067)) * g_vTonemapCrosstalkSaturation.z);
        _1104 = dot(float3(_1099, _1101, _1103), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
        _1117 = select((_1104 <= 0.0f), _1104, ((1.0f - exp2(log2(exp2((_1104 / _972) * -1.4426950216293335f)))) * _972)) * select((!(_1104 == 0.0f)), (1.0f / _1104), 0.0f);
        _1122 = (_1117 * _1099);
        _1123 = (_1117 * _1101);
        _1124 = (_1117 * _1103);
      }
    }
  } else {
    _1122 = _449;
    _1123 = _450;
    _1124 = _451;
  }
  if ((g_bHDR_scRGB == 0) && (!_134)) {
    _1140 = mad(0.043306104838848114f, _1124, mad(0.329291969537735f, _1123, (_1122 * 0.6274019479751587f)));
    _1141 = mad(0.0113602289929986f, _1124, mad(0.9195442795753479f, _1123, (_1122 * 0.06909549236297607f)));
    _1142 = mad(0.895578145980835f, _1124, mad(0.08802816271781921f, _1123, (_1122 * 0.016393709927797318f)));
  } else {
    _1140 = _1122;
    _1141 = _1123;
    _1142 = _1124;
  }
  SV_Target.x = _1140;
  SV_Target.y = _1141;
  SV_Target.z = _1142;
  SV_Target.w = (g_vShapeEngineColorAdd.w + mad((g_mShapeEngineColorTransform[3].w), _71, mad((g_mShapeEngineColorTransform[2].w), _70, mad((g_mShapeEngineColorTransform[1].w), _69, ((g_mShapeEngineColorTransform[0].w) * _68)))));
  return SV_Target;
}

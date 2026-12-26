#include "./tonemap.hlsli"
#include "../UI/UI.hlsli"

Texture2D<float4> g_tRandomBlueNoiseRGBA : register(t3);

Texture2D<float4> txBuffer : register(t0);

Texture2D<float4> txBuffer1 : register(t1);

Texture2D<float4> txBuffer2 : register(t2);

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

cbuffer ManualUpdateCB_DataPS : register(b0) {
  struct {
    float4 Data_PS[2048];
  }
ManualUpdateCB_DataPS_view:
  packoffset(c000.x);

  // Raw views preserve dynamic cbufferLoadLegacy.f32/i32 access.
  float4 ManualUpdateCB_DataPS_raw[2048] : packoffset(c0);
  uint4 ManualUpdateCB_DataPS_raw_uint[2048] : packoffset(c0);
};

cbuffer GameFace_Remedy : register(b4) {
  int txBufferIsUserBackground : packoffset(c000.x);
  int txBufferIsDisplayCalibration : packoffset(c000.y);
  int txBufferIsPureAdditive : packoffset(c000.z);
  int txBufferIsBT2100Encoded : packoffset(c000.w);
  int txBufferIsLinearUserTexture : packoffset(c001.x);
  float fUIHDRBackdropBackgroundDarkeningStrength : packoffset(c001.y);
};

SamplerState samplercoherenttxBuffer : register(s0);

SamplerState samplercoherenttxBuffer1 : register(s1);

SamplerState samplercoherenttxBuffer2 : register(s2);

// DXIL FirstbitHi: returns bit position counting from MSB (leading zeros count)
uint firstbithigh_msb(int value) {
  return (value == 0) ? 0xFFFFFFFF : (31u - firstbithigh(value));
}
uint firstbithigh_msb(uint value) {
  return (value == 0) ? 0xFFFFFFFF : (31u - firstbithigh(value));
}

float4 main(
    precise noperspective float4 SV_Position: SV_Position,
    linear float4 TEXCOORD: TEXCOORD,
    linear float4 TEXCOORD_1: TEXCOORD1,
    linear float3 TEXCOORD_2: TEXCOORD2,
    nointerpolation uint4 TEXCOORD_3: TEXCOORD3,
    noperspective float4 TEXCOORD_4: TEXCOORD4) : SV_Target {
  float4 SV_Target;
  int _25;
  float4 _26;
  float4 _30;
  int _35;
  float4 _38;
  int _40;
  int _42;
  float _66;
  float _67;
  float _95;
  float _96;
  float _97;
  float _228;
  float _249;
  float _273;
  float _294;
  float _318;
  float _407;
  float _408;
  float _409;
  float _461;
  float _462;
  float _463;
  float _698;
  float _699;
  float _700;
  float _755;
  float _756;
  float _757;
  float _779;
  float _790;
  float _801;
  float _863;
  float _864;
  float _865;
  float _1024;
  float _1035;
  float _1064;
  float _1075;
  float _1086;
  float _1087;
  float _1088;
  float _1104;
  float _1113;
  float _1114;
  float _1115;
  float _1116;
  float _1117;
  float _1118;
  float _1126;
  float _1127;
  float _1128;
  float _1183;
  float _1184;
  float _1185;
  float _1186;
  float _1187;
  float4 _50;
  float4 _68;
  bool _79;
  float _104;
  float _119;
  float _162;
  float _163;
  float _164;
  float _186;
  float _187;
  float _188;
  float _198;
  float _199;
  float _200;
  bool _201;
  float _204;
  float _236;
  bool _250;
  float _252;
  float _281;
  bool _295;
  float _297;
  float _326;
  float _343;
  float _344;
  float _345;
  bool _346;
  float _353;
  bool _366;
  float _373;
  bool _386;
  float _393;
  float _428;
  float _429;
  float _430;
  float _448;
  float _449;
  float _450;
  float _451;
  float _456;
  float _469;
  float _471;
  float _477;
  float _485;
  float _499;
  float _500;
  float _501;
  float _506;
  float _534;
  float _535;
  float _536;
  float _548;
  float _553;
  float _555;
  float _556;
  float _557;
  float _558;
  float _568;
  float _572;
  float _621;
  float _622;
  float _623;
  float _628;
  float _641;
  float _642;
  float _643;
  float _675;
  float _677;
  float _679;
  float _680;
  float _693;
  float _716;
  float _717;
  float _718;
  float _740;
  float _743;
  float _744;
  float _760;
  float4 _813;
  float _817;
  float _818;
  float _819;
  float _866;
  float _875;
  float _878;
  float4 _889;
  float _897;
  float _898;
  float _899;
  float _900;
  float4 _901;
  float4 _907;
  float4 _913;
  float4 _919;
  float4 _925;
  float _940;
  float4 _948;
  float _958;
  float _963;
  float _974;
  float _978;
  float _983;
  float4 _1002;
  int _1089;
  int _1094;
  float _1131;
  float _1132;
  float _1133;
  float _1134;
  float4 _1135;
  float4 _1141;
  float4 _1147;
  float4 _1153;
  float4 _1159;
  float _1168;
  float _1169;
  float _1170;
  float _1177;
  _25 = ((int)(TEXCOORD_3.z << 4)) | (((uint)((uint)(TEXCOORD_3.y)) >> 4) & 15);
  _26 = ManualUpdateCB_DataPS_raw[_25];
  _30 = ManualUpdateCB_DataPS_raw[((int)(_25 + 1))];
  _35 = int(_26.x);
  _38 = ManualUpdateCB_DataPS_raw[(int)(max((int)(0), (int)((_35 + -1))))];
  _40 = int(_38.y);
  _42 = int(_38.z);
  if (TEXCOORD_3.w == 0) {
    _1113 = _30.x;
    _1114 = _30.y;
    _1115 = _30.z;
    _1116 = _30.w;
    _1117 = 1.0f;
    _1118 = min(1.0f, (TEXCOORD_1.w * TEXCOORD_1.z));
    do {
      _1126 = _1113;
      _1127 = _1114;
      _1128 = _1115;
      if (!((_40 & 64) == 0)) {
        _1126 = (_1116 * _1113);
        _1127 = (_1116 * _1114);
        _1128 = (_1116 * _1115);
      }
      if (!(_42 == -1)) {
        _1131 = max(_1116, 9.999999747378752e-06f);
        _1132 = _1126 / _1131;
        _1133 = _1127 / _1131;
        _1134 = _1128 / _1131;
        _1135 = ManualUpdateCB_DataPS_raw[_42];
        _1141 = ManualUpdateCB_DataPS_raw[((int)(_42 + 1))];
        _1147 = ManualUpdateCB_DataPS_raw[((int)(_42 + 2))];
        _1153 = ManualUpdateCB_DataPS_raw[((int)(_42 + 3))];
        _1159 = ManualUpdateCB_DataPS_raw[((int)(_42 + 4))];
        _1168 = dot(float4(_1132, _1133, _1134, _1131), float4(_1135.x, _1135.y, _1135.z, _1135.w)) + _1159.x;
        _1169 = dot(float4(_1132, _1133, _1134, _1131), float4(_1141.x, _1141.y, _1141.z, _1141.w)) + _1159.y;
        _1170 = dot(float4(_1132, _1133, _1134, _1131), float4(_1147.x, _1147.y, _1147.z, _1147.w)) + _1159.z;
        _1177 = saturate(((_1169 * 0.7152000069618225f) + (_1168 * 0.2125999927520752f)) + (_1170 * 0.0722000002861023f));
        _1183 = _1168;
        _1184 = _1169;
        _1185 = _1170;
        _1186 = 1.0f;
        _1187 = (((((dot(float4(_1132, _1133, _1134, _1131), float4(_1153.x, _1153.y, _1153.z, _1153.w)) + _1159.w) - _1177) * _1117) + _1177) * _1118);
      } else {
        _1183 = _1126;
        _1184 = _1127;
        _1185 = _1128;
        _1186 = _1116;
        _1187 = _1118;
      }
    } while (false);
  } else {
    do {
      if (TEXCOORD_3.w == 3) {
        _50 = ManualUpdateCB_DataPS_raw[_35];
        do {
          _66 = TEXCOORD_1.x;
          _67 = TEXCOORD_1.y;
          if ((!(_50.z == -1.0f)) || (!(_50.w == -1.0f))) {
            _66 = min(max(TEXCOORD_1.x, _50.x), (_50.x + _50.z));
            _67 = min(max(TEXCOORD_1.y, _50.y), (_50.y + _50.w));
          }
          _68 = txBuffer.Sample(samplercoherenttxBuffer, float2(_66, _67));
          const float ui_brightness = ConditionalOverrideUIBrightness(g_fSDRBrightnessMultiplier, g_bHDR);
          do {
            if (!(txBufferIsUserBackground == 0)) {
              _79 = (g_bHDR == 0);
              do {
                _95 = _68.x;
                _96 = _68.y;
                _97 = _68.z;
                if ((g_bHDR_scRGB == 0) && (!_79)) {
                  _95 = mad(-0.07283977419137955f, _68.z, mad(-0.5876564383506775f, _68.y, (_68.x * 1.6604962348937988f)));
                  _96 = mad(-0.008348013274371624f, _68.z, mad(1.1328951120376587f, _68.y, (_68.x * -0.1245470941066742f)));
                  _97 = mad(1.118751049041748f, _68.z, mad(-0.10059737414121628f, _68.y, (_68.x * -0.018153680488467216f)));
                }
                if (!(_79)) {
                  _104 = max((dot(float3(_95, _96, _97), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)) / (ui_brightness * 0.3940886855125427f)), 0.0f);
                  _119 = ((1.0f - (1.0f / (fUIHDRBackdropBackgroundDarkeningStrength + 1.0f))) * ((select((!(_104 == 0.0f)), (1.0f / _104), 0.0f) * (_104 / ((_104 + 1.0f) * ui_brightness))) + -1.0f)) + 1.0f;
                  _755 = (_119 * _95);
                  _756 = (_119 * _96);
                  _757 = (_119 * _97);
                } else {
                  _755 = _95;
                  _756 = _96;
                  _757 = _97;
                }
              } while (false);
            } else {
              if (!(txBufferIsDisplayCalibration == 0)) {
                do {
                  _698 = _68.x;
                  _699 = _68.y;
                  _700 = _68.z;
                  if (!(g_iTonemapper == 0)) {
                    if (g_iTonemapper == 2) {
#if 1
                      float3 agx_color = ApplyRemedyAgX(
                          _68.x, _68.y, _68.z, ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR),
                          g_bHDR, g_fAgxMinEV, g_fAgxEVRange, g_fAgxRcpEVRange,
                          g_fAgxToePower, g_fAgxShoulderPower, g_fAgxToeScale, g_fAgxShoulderScale,
                          g_fAgxRcpToePower, g_fAgxRcpShoulderPower,
                          g_fAgxSlopeOverToeScale, g_fAgxSlopeOverShoulderScale,
                          g_vAgxInsetRow0, g_vAgxInsetRow1, g_vAgxInsetRow2,
                          g_vAgxOutsetRow0, g_vAgxOutsetRow1, g_vAgxOutsetRow2,
                          g_fAgxHDRRatio, g_fAgxHDRHighlightContrast, g_fAgxHDRContrastEase,
                          g_fAgxHDRShoulderPower, g_fAgxHDRRcpShoulderPower,
                          g_fAgxHDRShoulderRange, g_fAgxHDRMidGreyOverShoulderRange,
                          float2(_66, _67));
                      _698 = agx_color.x;
                      _699 = agx_color.y;
                      _700 = agx_color.z;
#else
                      _162 = max(_68.x, 0.0f);
                      _163 = max(_68.y, 0.0f);
                      _164 = max(_68.z, 0.0f);
                      _186 = (log2(max(mad(g_vAgxInsetRow0.z, _164, mad(g_vAgxInsetRow0.y, _163, (_162 * g_vAgxInsetRow0.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
                      _187 = (log2(max(mad(g_vAgxInsetRow1.z, _164, mad(g_vAgxInsetRow1.y, _163, (_162 * g_vAgxInsetRow1.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
                      _188 = (log2(max(mad(g_vAgxInsetRow2.z, _164, mad(g_vAgxInsetRow2.y, _163, (_162 * g_vAgxInsetRow2.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
                      do {
                        if (g_fAgxHDRRatio > 1.0f) {
                          _198 = max(_186, 0.0f);
                          _199 = max(_187, 0.0f);
                          _200 = max(_188, 0.0f);
                          _201 = (_198 >= 0.6060606241226196f);
                          _204 = (_198 + -0.6060606241226196f) * g_fAgxEVRange;
                          do {
                            if (_201) {
                              _228 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _204)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _204)) + -1.0f));
                            } else {
                              _228 = ((0.6060606241226196f - _198) * g_fAgxSlopeOverToeScale);
                            }
                            _236 = _228 / exp2(log2(exp2(log2(_228) * select(_201, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_201, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                            do {
                              if (_201) {
                                _249 = exp2(log2((g_fAgxHDRShoulderRange * _236) + 0.18000000715255737f) * 0.4166666567325592f);
                              } else {
                                _249 = (0.4894371032714844f - (_236 * g_fAgxToeScale));
                              }
                              _250 = (_199 >= 0.6060606241226196f);
                              _252 = (_199 + -0.6060606241226196f) * g_fAgxEVRange;
                              do {
                                if (_250) {
                                  _273 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _252)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _252)) + -1.0f));
                                } else {
                                  _273 = ((0.6060606241226196f - _199) * g_fAgxSlopeOverToeScale);
                                }
                                _281 = _273 / exp2(log2(exp2(log2(_273) * select(_250, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_250, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                                do {
                                  if (_250) {
                                    _294 = exp2(log2((g_fAgxHDRShoulderRange * _281) + 0.18000000715255737f) * 0.4166666567325592f);
                                  } else {
                                    _294 = (0.4894371032714844f - (_281 * g_fAgxToeScale));
                                  }
                                  _295 = (_200 >= 0.6060606241226196f);
                                  _297 = (_200 + -0.6060606241226196f) * g_fAgxEVRange;
                                  do {
                                    if (_295) {
                                      _318 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _297)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _297)) + -1.0f));
                                    } else {
                                      _318 = ((0.6060606241226196f - _200) * g_fAgxSlopeOverToeScale);
                                    }
                                    _326 = _318 / exp2(log2(exp2(log2(_318) * select(_295, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_295, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                                    if (_295) {
                                      _407 = _249;
                                      _408 = _294;
                                      _409 = exp2(log2((g_fAgxHDRShoulderRange * _326) + 0.18000000715255737f) * 0.4166666567325592f);
                                    } else {
                                      _407 = _249;
                                      _408 = _294;
                                      _409 = (0.4894371032714844f - (_326 * g_fAgxToeScale));
                                    }
                                  } while (false);
                                } while (false);
                              } while (false);
                            } while (false);
                          } while (false);
                        } else {
                          _343 = saturate(_186);
                          _344 = saturate(_187);
                          _345 = saturate(_188);
                          _346 = (_343 >= 0.6060606241226196f);
                          _353 = abs(_343 + -0.6060606241226196f) * select(_346, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                          _366 = (_344 >= 0.6060606241226196f);
                          _373 = abs(_344 + -0.6060606241226196f) * select(_366, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                          _386 = (_345 >= 0.6060606241226196f);
                          _393 = abs(_345 + -0.6060606241226196f) * select(_386, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
                          _407 = (((_353 / exp2(log2(exp2(log2(_353) * select(_346, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_346, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_346, g_fAgxShoulderScale, (-0.0f - select(_346, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                          _408 = (((_373 / exp2(log2(exp2(log2(_373) * select(_366, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_366, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_366, g_fAgxShoulderScale, (-0.0f - select(_366, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                          _409 = (((_393 / exp2(log2(exp2(log2(_393) * select(_386, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_386, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_386, g_fAgxShoulderScale, (-0.0f - select(_386, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
                        }
                        _428 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _409, mad(g_vAgxOutsetRow0.y, _408, (_407 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
                        _429 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _409, mad(g_vAgxOutsetRow1.y, _408, (_407 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
                        _430 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _409, mad(g_vAgxOutsetRow2.y, _408, (_407 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
                        _698 = (mad(-0.07283977419137955f, _430, mad(-0.5876564383506775f, _429, (_428 * 1.6604962348937988f))) * g_fPaperWhite);
                        _699 = (mad(-0.008348013274371624f, _430, mad(1.1328951120376587f, _429, (_428 * -0.1245470941066742f))) * g_fPaperWhite);
                        _700 = (mad(1.118751049041748f, _430, mad(-0.10059737414121628f, _429, (_428 * -0.018153680488467216f))) * g_fPaperWhite);
                      } while (false);
#endif
                    } else {
                      if ((g_bHDR == 0) || (g_bEnableHDRLUT == 0)) {
                        _448 = max(_68.x, 0.0f);
                        _449 = max(_68.y, 0.0f);
                        _450 = max(_68.z, 0.0f);
                        _451 = dot(float3(_448, _449, _450), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                        do {
                          _461 = _448;
                          _462 = _449;
                          _463 = _450;
                          if (!(_451 == 0.0f)) {
                            _456 = max(dot(float3(_68.x, _68.y, _68.z), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _451;
                            _461 = (_456 * _448);
                            _462 = (_456 * _449);
                            _463 = (_456 * _450);
                          }
                          _469 = max(max(_461, max(_462, _463)), 0.0f);
                          _471 = 1.0f / max(_469, 1.1754943508222875e-38f);
                          _477 = (pow(_469, g_vTonemapGTParams.x));
                          _485 = _477 / (((pow(_477, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
                          _499 = exp2(log2(_471 * _461) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
                          _500 = exp2(log2(_471 * _462) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
                          _501 = exp2(log2(_471 * _463) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
                          _506 = log2(_485);
                          _534 = saturate(exp2(log2((exp2(_506 * g_vTonemapCrosstalk.x) * (1.0f - _499)) + _499) * g_vTonemapCrosstalkSaturation.x) * _485);
                          _535 = saturate(exp2(log2((exp2(_506 * g_vTonemapCrosstalk.y) * (1.0f - _500)) + _500) * g_vTonemapCrosstalkSaturation.y) * _485);
                          _536 = saturate(exp2(log2((exp2(_506 * g_vTonemapCrosstalk.z) * (1.0f - _501)) + _501) * g_vTonemapCrosstalkSaturation.z) * _485);
                          if (g_bEnableHDRLUT == 0) {
                            _698 = (_534 * g_fPaperWhite);
                            _699 = (_535 * g_fPaperWhite);
                            _700 = (_536 * g_fPaperWhite);
                          } else {
                            _698 = _534;
                            _699 = _535;
                            _700 = _536;
                          }
                        } while (false);
                      } else {
                        _548 = g_fMaxOutputNits * 0.012500000186264515f;
                        _553 = max(abs(_68.x), max(abs(_68.y), abs(_68.z)));
                        _555 = 1.0f / max(_553, 1.1754943508222875e-38f);
                        _556 = _555 * _68.x;
                        _557 = _555 * _68.y;
                        _558 = _555 * _68.z;
                        _568 = (g_fPaperWhite * 0.18000000715255737f) * exp2(log2((pow(_553, g_vTonemapGTParams.x)) * 5.55555534362793f) * (1.0f / g_vTonemapGTParams.x));
                        _572 = dot(float3((_568 * _556), (_568 * _557), (_568 * _558)), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                        _621 = exp2(log2(abs(_556)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x)) * float((int)(((int)(uint)((int)(_556 > 0.0f))) - ((int)(uint)((int)(_556 < 0.0f)))));
                        _622 = exp2(log2(abs(_557)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y)) * float((int)(((int)(uint)((int)(_557 > 0.0f))) - ((int)(uint)((int)(_557 < 0.0f)))));
                        _623 = exp2(log2(abs(_558)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z)) * float((int)(((int)(uint)((int)(_558 > 0.0f))) - ((int)(uint)((int)(_558 < 0.0f)))));
                        _628 = log2(saturate(select((_572 <= 0.0f), _572, ((1.0f - exp2(log2(exp2((_572 / _548) * -1.4426950216293335f)))) * _548)) / _548));
                        _641 = (exp2(_628 * g_vTonemapCrosstalk.x) * (1.0f - _621)) + _621;
                        _642 = (exp2(_628 * g_vTonemapCrosstalk.y) * (1.0f - _622)) + _622;
                        _643 = (exp2(_628 * g_vTonemapCrosstalk.z) * (1.0f - _623)) + _623;
                        _675 = (float((int)(((int)(uint)((int)(_641 > 0.0f))) - ((int)(uint)((int)(_641 < 0.0f))))) * _568) * exp2(log2(abs(_641)) * g_vTonemapCrosstalkSaturation.x);
                        _677 = (float((int)(((int)(uint)((int)(_642 > 0.0f))) - ((int)(uint)((int)(_642 < 0.0f))))) * _568) * exp2(log2(abs(_642)) * g_vTonemapCrosstalkSaturation.y);
                        _679 = (float((int)(((int)(uint)((int)(_643 > 0.0f))) - ((int)(uint)((int)(_643 < 0.0f))))) * _568) * exp2(log2(abs(_643)) * g_vTonemapCrosstalkSaturation.z);
                        _680 = dot(float3(_675, _677, _679), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
                        _693 = select((_680 <= 0.0f), _680, ((1.0f - exp2(log2(exp2((_680 / _548) * -1.4426950216293335f)))) * _548)) * select((!(_680 == 0.0f)), (1.0f / _680), 0.0f);
                        _698 = (_693 * _675);
                        _699 = (_693 * _677);
                        _700 = (_693 * _679);
                      }
                    }
                  }
                  _755 = (_698 / ui_brightness);
                  _756 = (_699 / ui_brightness);
                  _757 = (_700 / ui_brightness);
                } while (false);
              } else {
                if (!(txBufferIsBT2100Encoded == 0)) {
                  _716 = (pow(_68.x, 0.012683313339948654f));
                  _717 = (pow(_68.y, 0.012683313339948654f));
                  _718 = (pow(_68.z, 0.012683313339948654f));
                  _740 = exp2(log2(max((_716 + -0.8359375f), 0.0f) / (18.8515625f - (_716 * 18.6875f))) * 6.277394771575928f);
                  _743 = exp2(log2(max((_717 + -0.8359375f), 0.0f) / (18.8515625f - (_717 * 18.6875f))) * 6.277394771575928f) * 125.0f;
                  _744 = exp2(log2(max((_718 + -0.8359375f), 0.0f) / (18.8515625f - (_718 * 18.6875f))) * 6.277394771575928f) * 125.0f;
                  _755 = mad(-0.07283977419137955f, _744, mad(-0.5876564383506775f, _743, (_740 * 207.56202697753906f)));
                  _756 = mad(-0.008348013274371624f, _744, mad(1.1328951120376587f, _743, (_740 * -15.568387031555176f)));
                  _757 = mad(1.118751049041748f, _744, mad(-0.10059737414121628f, _743, (_740 * -2.26921010017395f)));
                } else {
                  _755 = _68.x;
                  _756 = _68.y;
                  _757 = _68.z;
                }
              }
            }
            _760 = select((txBufferIsPureAdditive != 0), 0.0f, _68.w);
            do {
              _863 = _755;
              _864 = _756;
              _865 = _757;
              if (!(txBufferIsLinearUserTexture == 0)) {
                if ((int(_26.y) & 1) == 0) {
                  do {
                    [branch]
                    if (!(_755 <= 0.0031308000907301903f)) {
                      _779 = (((pow(_755, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                    } else {
                      _779 = (_755 * 12.920000076293945f);
                    }
                    do {
                      [branch]
                      if (!(_756 <= 0.0031308000907301903f)) {
                        _790 = (((pow(_756, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                      } else {
                        _790 = (_756 * 12.920000076293945f);
                      }
                      do {
                        [branch]
                        if (!(_757 <= 0.0031308000907301903f)) {
                          _801 = (((pow(_757, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                        } else {
                          _801 = (_757 * 12.920000076293945f);
                        }
                        if (!(txBufferIsDisplayCalibration == 0)) {
                          if (g_bHDR == 0) {
                            _813 = g_tRandomBlueNoiseRGBA.Load(int3(((int)(uint(SV_Position.x)) & 255), ((int)(uint(SV_Position.y)) & 255), 0));
                            _817 = mad(_813.x, 2.0f, -1.0f);
                            _818 = mad(_813.y, 2.0f, -1.0f);
                            _819 = mad(_813.z, 2.0f, -1.0f);
                            _863 = (((float((int)(((int)(uint)((int)(_817 > 0.0f))) - ((int)(uint)((int)(_817 < 0.0f))))) * 0.003921568859368563f) * (1.0f - sqrt(max(0.0f, (1.0f - abs(_817)))))) + _779);
                            _864 = (((float((int)(((int)(uint)((int)(_818 > 0.0f))) - ((int)(uint)((int)(_818 < 0.0f))))) * 0.003921568859368563f) * (1.0f - sqrt(max(0.0f, (1.0f - abs(_818)))))) + _790);
                            _865 = (((float((int)(((int)(uint)((int)(_819 > 0.0f))) - ((int)(uint)((int)(_819 < 0.0f))))) * 0.003921568859368563f) * (1.0f - sqrt(max(0.0f, (1.0f - abs(_819)))))) + _801);
                          } else {
                            _863 = _779;
                            _864 = _790;
                            _865 = _801;
                          }
                        } else {
                          _863 = _779;
                          _864 = _790;
                          _865 = _801;
                        }
                      } while (false);
                    } while (false);
                  } while (false);
                } else {
                  _863 = _755;
                  _864 = _756;
                  _865 = _757;
                }
              }
              _866 = 1.0f - _760;
              _875 = saturate(((_864 * 0.7152000069618225f) + (_863 * 0.2125999927520752f)) + (_865 * 0.0722000002861023f));
              _878 = (((lerp(_866, _760, _30.x)) - _875) * _30.z) + _875;
              _1113 = _863;
              _1114 = _864;
              _1115 = _865;
              _1116 = (lerp(_878, 1.0f, _26.y));
              _1117 = _30.z;
              _1118 = (saturate(TEXCOORD_1.z) * _30.w);
            } while (false);
          } while (false);
        } while (false);
      } else {
        do {
          if (TEXCOORD_3.w == 17) {
            _889 = txBuffer1.Sample(samplercoherenttxBuffer1, float2(TEXCOORD_1.x, TEXCOORD_1.y));
            if (!((_40 & 8) == 0)) {
              if (!(_42 == -1)) {
                _897 = max(_889.w, 9.999999747378752e-06f);
                _898 = _889.x / _897;
                _899 = _889.y / _897;
                _900 = _889.z / _897;
                _901 = ManualUpdateCB_DataPS_raw[_42];
                _907 = ManualUpdateCB_DataPS_raw[((int)(_42 + 1))];
                _913 = ManualUpdateCB_DataPS_raw[((int)(_42 + 2))];
                _919 = ManualUpdateCB_DataPS_raw[((int)(_42 + 3))];
                _925 = ManualUpdateCB_DataPS_raw[((int)(_42 + 4))];
                _1183 = (dot(float4(_898, _899, _900, _897), float4(_901.x, _901.y, _901.z, _901.w)) + _925.x);
                _1184 = (dot(float4(_898, _899, _900, _897), float4(_907.x, _907.y, _907.z, _907.w)) + _925.y);
                _1185 = (dot(float4(_898, _899, _900, _897), float4(_913.x, _913.y, _913.z, _913.w)) + _925.z);
                _1186 = 1.0f;
                _1187 = ((dot(float4(_898, _899, _900, _897), float4(_919.x, _919.y, _919.z, _919.w)) + _925.w) * _30.w);
              } else {
                _1183 = _889.x;
                _1184 = _889.y;
                _1185 = _889.z;
                _1186 = _889.w;
                _1187 = _30.w;
              }
            } else {
              _940 = max(_889.x, 0.0f);
              _1113 = (_940 * _30.x);
              _1114 = (_940 * _30.y);
              _1115 = (_940 * _30.z);
              _1116 = (_940 * _30.w);
              _1117 = 1.0f;
              _1118 = 1.0f;
              break;
            }
          } else {
            do {
              if (TEXCOORD_3.w == 18) {
                _948 = txBuffer2.Sample(samplercoherenttxBuffer2, float2(TEXCOORD_1.x, TEXCOORD_1.y));
                do {
                  _1183 = 0.0f;
                  _1184 = 0.0f;
                  _1185 = 0.0f;
                  _1186 = 0.0f;
                  _1187 = 1.0f;
                  if (!(_948.x == 0.0f)) {
                    _958 = saturate((TEXCOORD_1.z * 0.9960936903953552f) * (((_948.x * 7.96875f) + -3.984375f) + (0.501960813999176f / TEXCOORD_1.z)));
                    _963 = max(((_958 * _958) * (3.0f - (_958 * 2.0f))), 0.0f);
                    _1113 = (_963 * _30.x);
                    _1114 = (_963 * _30.y);
                    _1115 = (_963 * _30.z);
                    _1116 = (_963 * _30.w);
                    _1117 = 1.0f;
                    _1118 = 1.0f;
                    break;
                  }
                  break;
                } while (false);
              } else {
                if (TEXCOORD_3.w == 22) {
                  _974 = 0.5f - TEXCOORD_1.z;
                  _978 = saturate(((((float4)(txBuffer2.Sample(samplercoherenttxBuffer2, float2(TEXCOORD_1.x, TEXCOORD_1.y)))).x) - _974) / ((TEXCOORD_1.z + 0.5f) - _974));
                  _983 = max(((_978 * _978) * (3.0f - (_978 * 2.0f))), 0.0f);
                  _1113 = (_983 * _30.x);
                  _1114 = (_983 * _30.y);
                  _1115 = (_983 * _30.z);
                  _1116 = (_983 * _30.w);
                  _1117 = 1.0f;
                  _1118 = 1.0f;
                } else {
                  if (TEXCOORD_3.w == 30) {
                    _1113 = _30.x;
                    _1114 = _30.y;
                    _1115 = _30.z;
                    _1116 = _30.w;
                    _1117 = 1.0f;
                    _1118 = (((float4)(txBuffer.Sample(samplercoherenttxBuffer, float2(TEXCOORD_1.x, TEXCOORD_1.y)))).x);
                  } else {
                    if (TEXCOORD_3.w == 34) {
                      _1002 = txBuffer.Sample(samplercoherenttxBuffer, float2(((frac(TEXCOORD_1.x) * _30.z) + _30.x), ((frac(TEXCOORD_1.y) * _30.w) + _30.y)));
                      do {
                        if (((_40 & 2) != 0) && (txBufferIsLinearUserTexture == 0)) {
                          do {
                            if (!(!(_1002.x <= 0.040449999272823334f))) {
                              _1024 = (_1002.x * 0.07739938050508499f);
                            } else {
                              _1024 = exp2(log2((_1002.x + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                            }
                            do {
                              if (!(!(_1002.y <= 0.040449999272823334f))) {
                                _1035 = (_1002.y * 0.07739938050508499f);
                              } else {
                                _1035 = exp2(log2((_1002.y + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                              if (!(!(_1002.z <= 0.040449999272823334f))) {
                                _1086 = _1024;
                                _1087 = _1035;
                                _1088 = (_1002.z * 0.07739938050508499f);
                              } else {
                                _1086 = _1024;
                                _1087 = _1035;
                                _1088 = exp2(log2((_1002.z + 0.054999999701976776f) * 0.9478673338890076f) * 2.4000000953674316f);
                              }
                            } while (false);
                          } while (false);
                        } else {
                          if (((_40 & 16) != 0) || (((_40 & 1) == 0) && (txBufferIsLinearUserTexture != 0))) {
                            do {
                              if (!(!(_1002.x <= 0.0031308000907301903f))) {
                                _1064 = (_1002.x * 12.920000076293945f);
                              } else {
                                _1064 = (((pow(_1002.x, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                              }
                              do {
                                if (!(!(_1002.y <= 0.0031308000907301903f))) {
                                  _1075 = (_1002.y * 12.920000076293945f);
                                } else {
                                  _1075 = (((pow(_1002.y, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                                }
                                if (!(!(_1002.z <= 0.0031308000907301903f))) {
                                  _1086 = _1064;
                                  _1087 = _1075;
                                  _1088 = (_1002.z * 12.920000076293945f);
                                } else {
                                  _1086 = _1064;
                                  _1087 = _1075;
                                  _1088 = (((pow(_1002.z, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f);
                                }
                              } while (false);
                            } while (false);
                          } else {
                            _1086 = _1002.x;
                            _1087 = _1002.y;
                            _1088 = _1002.z;
                          }
                        }
                        _1089 = int(_26.y);
                        _1094 = _1089 & 4;
                        do {
                          _1104 = select(((_1089 & 1) != 0), (1.0f - _1002.w), _1002.w);
                          if (!(_1094 == 0)) {
                            _1104 = saturate(((_1087 * 0.7152000069618225f) + (_1086 * 0.2125999927520752f)) + (_1088 * 0.0722000002861023f));
                          }
                          _1113 = _1086;
                          _1114 = _1087;
                          _1115 = _1088;
                          _1116 = select(((_1089 & 2) != 0), 1.0f, _1104);
                          _1117 = select((_1094 != 0), 0.0f, 1.0f);
                          _1118 = (saturate(TEXCOORD_1.z) * TEXCOORD_1.w);
                        } while (false);
                      } while (false);
                    } else {
                      _1113 = _30.x;
                      _1114 = _30.y;
                      _1115 = _30.z;
                      _1116 = _30.w;
                      _1117 = 1.0f;
                      _1118 = 1.0f;
                    }
                  }
                }
              }
              break;
            } while (false);
          }
          break;
        } while (false);
      }
      do {
        _1126 = _1113;
        _1127 = _1114;
        _1128 = _1115;
        if (!((_40 & 64) == 0)) {
          _1126 = (_1116 * _1113);
          _1127 = (_1116 * _1114);
          _1128 = (_1116 * _1115);
        }
        if (!(_42 == -1)) {
          _1131 = max(_1116, 9.999999747378752e-06f);
          _1132 = _1126 / _1131;
          _1133 = _1127 / _1131;
          _1134 = _1128 / _1131;
          _1135 = ManualUpdateCB_DataPS_raw[_42];
          _1141 = ManualUpdateCB_DataPS_raw[((int)(_42 + 1))];
          _1147 = ManualUpdateCB_DataPS_raw[((int)(_42 + 2))];
          _1153 = ManualUpdateCB_DataPS_raw[((int)(_42 + 3))];
          _1159 = ManualUpdateCB_DataPS_raw[((int)(_42 + 4))];
          _1168 = dot(float4(_1132, _1133, _1134, _1131), float4(_1135.x, _1135.y, _1135.z, _1135.w)) + _1159.x;
          _1169 = dot(float4(_1132, _1133, _1134, _1131), float4(_1141.x, _1141.y, _1141.z, _1141.w)) + _1159.y;
          _1170 = dot(float4(_1132, _1133, _1134, _1131), float4(_1147.x, _1147.y, _1147.z, _1147.w)) + _1159.z;
          _1177 = saturate(((_1169 * 0.7152000069618225f) + (_1168 * 0.2125999927520752f)) + (_1170 * 0.0722000002861023f));
          _1183 = _1168;
          _1184 = _1169;
          _1185 = _1170;
          _1186 = 1.0f;
          _1187 = (((((dot(float4(_1132, _1133, _1134, _1131), float4(_1153.x, _1153.y, _1153.z, _1153.w)) + _1159.w) - _1177) * _1117) + _1177) * _1118);
        } else {
          _1183 = _1126;
          _1184 = _1127;
          _1185 = _1128;
          _1186 = _1116;
          _1187 = _1118;
        }
      } while (false);
    } while (false);
  }
  SV_Target.x = (_1187 * _1183);
  SV_Target.y = (_1187 * _1184);
  SV_Target.z = (_1187 * _1185);
  SV_Target.w = (_1187 * _1186);
  return SV_Target;
}

#include "./tonemap.hlsli"
#include "../UI/UI.hlsli"

Texture2D<float4> txBuffer : register(t0);

cbuffer shared_hdr_global : register(b0) {
  int g_bHDR : packoffset(c000.x);
  int g_bHDR_scRGB : packoffset(c000.y);
  float g_fSDRBrightnessMultiplier : packoffset(c000.z);
  float g_fMaxOutputNits : packoffset(c000.w);
};

cbuffer shared_tonemap_general : register(b1) {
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

cbuffer shared_tonemap_post : register(b2) {
  float g_fPaperWhite : packoffset(c000.x);
  int g_bApplyVignette : packoffset(c000.y);
  int g_bApplyFilmGrain : packoffset(c000.z);
};

SamplerState samplercoherenttxBuffer : register(s0);

// DXIL FirstbitHi: returns bit position counting from MSB (leading zeros count)
uint firstbithigh_msb(int value) {
  return (value == 0) ? 0xFFFFFFFF : (31u - firstbithigh(value));
}
uint firstbithigh_msb(uint value) {
  return (value == 0) ? 0xFFFFFFFF : (31u - firstbithigh(value));
}

float4 main(
    precise noperspective float4 SV_Position: SV_Position,
    linear float2 TEXCOORD: TEXCOORD) : SV_Target {
  float4 SV_Target;
  float4 _8;
  float _114;
  float _135;
  float _159;
  float _180;
  float _204;
  float _293;
  float _294;
  float _295;
  float _347;
  float _348;
  float _349;
  float _584;
  float _585;
  float _586;
  float _48;
  float _49;
  float _50;
  float _72;
  float _73;
  float _74;
  float _84;
  float _85;
  float _86;
  bool _87;
  float _90;
  float _122;
  bool _136;
  float _138;
  float _167;
  bool _181;
  float _183;
  float _212;
  float _229;
  float _230;
  float _231;
  bool _232;
  float _239;
  bool _252;
  float _259;
  bool _272;
  float _279;
  float _314;
  float _315;
  float _316;
  float _334;
  float _335;
  float _336;
  float _337;
  float _342;
  float _355;
  float _357;
  float _363;
  float _371;
  float _385;
  float _386;
  float _387;
  float _392;
  float _420;
  float _421;
  float _422;
  float _434;
  float _439;
  float _441;
  float _442;
  float _443;
  float _444;
  float _454;
  float _458;
  float _507;
  float _508;
  float _509;
  float _514;
  float _527;
  float _528;
  float _529;
  float _561;
  float _563;
  float _565;
  float _566;
  float _579;
  _8 = txBuffer.Sample(samplercoherenttxBuffer, float2(TEXCOORD.x, TEXCOORD.y));
  if (!(g_iTonemapper == 0)) {
    if (g_iTonemapper == 2) {
#if 1
      float3 agx_color = ApplyRemedyAgX(
          _8.x, _8.y, _8.z, ConditionalOverrideGameBrightness(g_fPaperWhite, g_bHDR),
          g_bHDR, g_fAgxMinEV, g_fAgxEVRange, g_fAgxRcpEVRange,
          g_fAgxToePower, g_fAgxShoulderPower, g_fAgxToeScale, g_fAgxShoulderScale,
          g_fAgxRcpToePower, g_fAgxRcpShoulderPower,
          g_fAgxSlopeOverToeScale, g_fAgxSlopeOverShoulderScale,
          g_vAgxInsetRow0, g_vAgxInsetRow1, g_vAgxInsetRow2,
          g_vAgxOutsetRow0, g_vAgxOutsetRow1, g_vAgxOutsetRow2,
          g_fAgxHDRRatio, g_fAgxHDRHighlightContrast, g_fAgxHDRContrastEase,
          g_fAgxHDRShoulderPower, g_fAgxHDRRcpShoulderPower,
          g_fAgxHDRShoulderRange, g_fAgxHDRMidGreyOverShoulderRange,
          TEXCOORD.xy);
      _584 = agx_color.x;
      _585 = agx_color.y;
      _586 = agx_color.z;
#else
      _48 = max(_8.x, 0.0f);
      _49 = max(_8.y, 0.0f);
      _50 = max(_8.z, 0.0f);
      _72 = (log2(max(mad(g_vAgxInsetRow0.z, _50, mad(g_vAgxInsetRow0.y, _49, (_48 * g_vAgxInsetRow0.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
      _73 = (log2(max(mad(g_vAgxInsetRow1.z, _50, mad(g_vAgxInsetRow1.y, _49, (_48 * g_vAgxInsetRow1.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
      _74 = (log2(max(mad(g_vAgxInsetRow2.z, _50, mad(g_vAgxInsetRow2.y, _49, (_48 * g_vAgxInsetRow2.x))), 1.000000013351432e-10f)) - g_fAgxMinEV) * g_fAgxRcpEVRange;
      do {
        if (g_fAgxHDRRatio > 1.0f) {
          _84 = max(_72, 0.0f);
          _85 = max(_73, 0.0f);
          _86 = max(_74, 0.0f);
          _87 = (_84 >= 0.6060606241226196f);
          _90 = (_84 + -0.6060606241226196f) * g_fAgxEVRange;
          do {
            if (_87) {
              _114 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _90)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _90)) + -1.0f));
            } else {
              _114 = ((0.6060606241226196f - _84) * g_fAgxSlopeOverToeScale);
            }
            _122 = _114 / exp2(log2(exp2(log2(_114) * select(_87, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_87, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
            do {
              if (_87) {
                _135 = exp2(log2((g_fAgxHDRShoulderRange * _122) + 0.18000000715255737f) * 0.4166666567325592f);
              } else {
                _135 = (0.4894371032714844f - (_122 * g_fAgxToeScale));
              }
              _136 = (_85 >= 0.6060606241226196f);
              _138 = (_85 + -0.6060606241226196f) * g_fAgxEVRange;
              do {
                if (_136) {
                  _159 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _138)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _138)) + -1.0f));
                } else {
                  _159 = ((0.6060606241226196f - _85) * g_fAgxSlopeOverToeScale);
                }
                _167 = _159 / exp2(log2(exp2(log2(_159) * select(_136, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_136, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                do {
                  if (_136) {
                    _180 = exp2(log2((g_fAgxHDRShoulderRange * _167) + 0.18000000715255737f) * 0.4166666567325592f);
                  } else {
                    _180 = (0.4894371032714844f - (_167 * g_fAgxToeScale));
                  }
                  _181 = (_86 >= 0.6060606241226196f);
                  _183 = (_86 + -0.6060606241226196f) * g_fAgxEVRange;
                  do {
                    if (_181) {
                      _204 = (g_fAgxHDRMidGreyOverShoulderRange * (exp2(((1.0f - exp2(-0.0f - _183)) * g_fAgxHDRContrastEase) + (g_fAgxHDRHighlightContrast * _183)) + -1.0f));
                    } else {
                      _204 = ((0.6060606241226196f - _86) * g_fAgxSlopeOverToeScale);
                    }
                    _212 = _204 / exp2(log2(exp2(log2(_204) * select(_181, g_fAgxHDRShoulderPower, g_fAgxToePower)) + 1.0f) * select(_181, g_fAgxHDRRcpShoulderPower, g_fAgxRcpToePower));
                    if (_181) {
                      _293 = _135;
                      _294 = _180;
                      _295 = exp2(log2((g_fAgxHDRShoulderRange * _212) + 0.18000000715255737f) * 0.4166666567325592f);
                    } else {
                      _293 = _135;
                      _294 = _180;
                      _295 = (0.4894371032714844f - (_212 * g_fAgxToeScale));
                    }
                  } while (false);
                } while (false);
              } while (false);
            } while (false);
          } while (false);
        } else {
          _229 = saturate(_72);
          _230 = saturate(_73);
          _231 = saturate(_74);
          _232 = (_229 >= 0.6060606241226196f);
          _239 = abs(_229 + -0.6060606241226196f) * select(_232, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
          _252 = (_230 >= 0.6060606241226196f);
          _259 = abs(_230 + -0.6060606241226196f) * select(_252, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
          _272 = (_231 >= 0.6060606241226196f);
          _279 = abs(_231 + -0.6060606241226196f) * select(_272, g_fAgxSlopeOverShoulderScale, g_fAgxSlopeOverToeScale);
          _293 = (((_239 / exp2(log2(exp2(log2(_239) * select(_232, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_232, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_232, g_fAgxShoulderScale, (-0.0f - select(_232, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
          _294 = (((_259 / exp2(log2(exp2(log2(_259) * select(_252, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_252, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_252, g_fAgxShoulderScale, (-0.0f - select(_252, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
          _295 = (((_279 / exp2(log2(exp2(log2(_279) * select(_272, g_fAgxShoulderPower, g_fAgxToePower)) + 1.0f) * select(_272, g_fAgxRcpShoulderPower, g_fAgxRcpToePower))) * select(_272, g_fAgxShoulderScale, (-0.0f - select(_272, g_fAgxShoulderScale, g_fAgxToeScale)))) + 0.4894371032714844f);
        }
        _314 = exp2(log2(max(mad(g_vAgxOutsetRow0.z, _295, mad(g_vAgxOutsetRow0.y, _294, (_293 * g_vAgxOutsetRow0.x))), 0.0f)) * 2.4000000953674316f);
        _315 = exp2(log2(max(mad(g_vAgxOutsetRow1.z, _295, mad(g_vAgxOutsetRow1.y, _294, (_293 * g_vAgxOutsetRow1.x))), 0.0f)) * 2.4000000953674316f);
        _316 = exp2(log2(max(mad(g_vAgxOutsetRow2.z, _295, mad(g_vAgxOutsetRow2.y, _294, (_293 * g_vAgxOutsetRow2.x))), 0.0f)) * 2.4000000953674316f);
        _584 = (mad(-0.07283977419137955f, _316, mad(-0.5876564383506775f, _315, (_314 * 1.6604962348937988f))) * g_fPaperWhite);
        _585 = (mad(-0.008348013274371624f, _316, mad(1.1328951120376587f, _315, (_314 * -0.1245470941066742f))) * g_fPaperWhite);
        _586 = (mad(1.118751049041748f, _316, mad(-0.10059737414121628f, _315, (_314 * -0.018153680488467216f))) * g_fPaperWhite);
      } while (false);
#endif
    } else {
      if ((g_bHDR == 0) || (g_bEnableHDRLUT == 0)) {
        _334 = max(_8.x, 0.0f);
        _335 = max(_8.y, 0.0f);
        _336 = max(_8.z, 0.0f);
        _337 = dot(float3(_334, _335, _336), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
        do {
          _347 = _334;
          _348 = _335;
          _349 = _336;
          if (!(_337 == 0.0f)) {
            _342 = max(dot(float3(_8.x, _8.y, _8.z), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f)), 0.0f) / _337;
            _347 = (_342 * _334);
            _348 = (_342 * _335);
            _349 = (_342 * _336);
          }
          _355 = max(max(_347, max(_348, _349)), 0.0f);
          _357 = 1.0f / max(_355, 1.1754943508222875e-38f);
          _363 = (pow(_355, g_vTonemapGTParams.x));
          _371 = _363 / (((pow(_363, g_vTonemapGTParams.y)) * g_vTonemapGTParams.z) + g_vTonemapGTParams.w);
          _385 = exp2(log2(_357 * _347) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x));
          _386 = exp2(log2(_357 * _348) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y));
          _387 = exp2(log2(_357 * _349) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z));
          _392 = log2(_371);
          _420 = saturate(exp2(log2((exp2(_392 * g_vTonemapCrosstalk.x) * (1.0f - _385)) + _385) * g_vTonemapCrosstalkSaturation.x) * _371);
          _421 = saturate(exp2(log2((exp2(_392 * g_vTonemapCrosstalk.y) * (1.0f - _386)) + _386) * g_vTonemapCrosstalkSaturation.y) * _371);
          _422 = saturate(exp2(log2((exp2(_392 * g_vTonemapCrosstalk.z) * (1.0f - _387)) + _387) * g_vTonemapCrosstalkSaturation.z) * _371);
          if (g_bEnableHDRLUT == 0) {
            _584 = (_420 * g_fPaperWhite);
            _585 = (_421 * g_fPaperWhite);
            _586 = (_422 * g_fPaperWhite);
          } else {
            _584 = _420;
            _585 = _421;
            _586 = _422;
          }
        } while (false);
      } else {
        _434 = g_fMaxOutputNits * 0.012500000186264515f;
        _439 = max(abs(_8.x), max(abs(_8.y), abs(_8.z)));
        _441 = 1.0f / max(_439, 1.1754943508222875e-38f);
        _442 = _441 * _8.x;
        _443 = _441 * _8.y;
        _444 = _441 * _8.z;
        _454 = (g_fPaperWhite * 0.18000000715255737f) * exp2(log2((pow(_439, g_vTonemapGTParams.x)) * 5.55555534362793f) * (1.0f / g_vTonemapGTParams.x));
        _458 = dot(float3((_454 * _442), (_454 * _443), (_454 * _444)), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
        _507 = exp2(log2(abs(_442)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.x)) * float((int)(((int)(uint)((int)(_442 > 0.0f))) - ((int)(uint)((int)(_442 < 0.0f)))));
        _508 = exp2(log2(abs(_443)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.y)) * float((int)(((int)(uint)((int)(_443 > 0.0f))) - ((int)(uint)((int)(_443 < 0.0f)))));
        _509 = exp2(log2(abs(_444)) * (g_vTonemapGTParams.x / g_vTonemapCrosstalkSaturation.z)) * float((int)(((int)(uint)((int)(_444 > 0.0f))) - ((int)(uint)((int)(_444 < 0.0f)))));
        _514 = log2(saturate(select((_458 <= 0.0f), _458, ((1.0f - exp2(log2(exp2((_458 / _434) * -1.4426950216293335f)))) * _434)) / _434));
        _527 = (exp2(_514 * g_vTonemapCrosstalk.x) * (1.0f - _507)) + _507;
        _528 = (exp2(_514 * g_vTonemapCrosstalk.y) * (1.0f - _508)) + _508;
        _529 = (exp2(_514 * g_vTonemapCrosstalk.z) * (1.0f - _509)) + _509;
        _561 = (float((int)(((int)(uint)((int)(_527 > 0.0f))) - ((int)(uint)((int)(_527 < 0.0f))))) * _454) * exp2(log2(abs(_527)) * g_vTonemapCrosstalkSaturation.x);
        _563 = (float((int)(((int)(uint)((int)(_528 > 0.0f))) - ((int)(uint)((int)(_528 < 0.0f))))) * _454) * exp2(log2(abs(_528)) * g_vTonemapCrosstalkSaturation.y);
        _565 = (float((int)(((int)(uint)((int)(_529 > 0.0f))) - ((int)(uint)((int)(_529 < 0.0f))))) * _454) * exp2(log2(abs(_529)) * g_vTonemapCrosstalkSaturation.z);
        _566 = dot(float3(_561, _563, _565), float3(0.2126729041337967f, 0.7151520848274231f, 0.07217500358819962f));
        _579 = select((_566 <= 0.0f), _566, ((1.0f - exp2(log2(exp2((_566 / _434) * -1.4426950216293335f)))) * _434)) * select((!(_566 == 0.0f)), (1.0f / _566), 0.0f);
        _584 = (_579 * _561);
        _585 = (_579 * _563);
        _586 = (_579 * _565);
      }
    }
  } else {
    _584 = _8.x;
    _585 = _8.y;
    _586 = _8.z;
  }
  const float ui_brightness = ConditionalOverrideUIBrightness(g_fSDRBrightnessMultiplier, g_bHDR);
  SV_Target.x = (_584 / ui_brightness);
  SV_Target.y = (_585 / ui_brightness);
  SV_Target.z = (_586 / ui_brightness);
  SV_Target.w = _8.w;
  return SV_Target;
}

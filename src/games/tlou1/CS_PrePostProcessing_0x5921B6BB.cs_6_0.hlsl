#include "./common.hlsli"

struct PostProcessingShaderConst {
  float4 PostProcessingShaderConst_000[4];
  float4 PostProcessingShaderConst_064[4];
  float4 PostProcessingShaderConst_128;
  float4 PostProcessingShaderConst_144;
  float4 PostProcessingShaderConst_160;
  float4 PostProcessingShaderConst_176;
  float4 PostProcessingShaderConst_192;
  float4 PostProcessingShaderConst_208;
  float4 PostProcessingShaderConst_224;
  float4 PostProcessingShaderConst_240;
  float4 PostProcessingShaderConst_256;
  float4 PostProcessingShaderConst_272;
  float4 PostProcessingShaderConst_288;
  float4 PostProcessingShaderConst_304;
  float4 PostProcessingShaderConst_320;
  float4 PostProcessingShaderConst_336;
  float4 PostProcessingShaderConst_352;
  float4 PostProcessingShaderConst_368;
  float4 PostProcessingShaderConst_384;
  float4 PostProcessingShaderConst_400;
  float4 PostProcessingShaderConst_416;
  float4 PostProcessingShaderConst_432;
  float4 PostProcessingShaderConst_448;
  float4 PostProcessingShaderConst_464;
  float4 PostProcessingShaderConst_480;
  float4 PostProcessingShaderConst_496;
  int PostProcessingShaderConst_512;
  int PostProcessingShaderConst_516;
  float2 PostProcessingShaderConst_520;
  float2 PostProcessingShaderConst_528;
  float2 PostProcessingShaderConst_536;
  float2 PostProcessingShaderConst_544;
  float2 PostProcessingShaderConst_552;
  float2 PostProcessingShaderConst_560;
  float2 PostProcessingShaderConst_568;
  float2 PostProcessingShaderConst_576;
  float PostProcessingShaderConst_584;
  float PostProcessingShaderConst_588;
  float PostProcessingShaderConst_592;
  float PostProcessingShaderConst_596;
  float PostProcessingShaderConst_600;
  float PostProcessingShaderConst_604;
  float PostProcessingShaderConst_608;
  float PostProcessingShaderConst_612;
  float PostProcessingShaderConst_616;
  int PostProcessingShaderConst_620;
  int PostProcessingShaderConst_624;
  int PostProcessingShaderConst_628;
  int PostProcessingShaderConst_632;
  int PostProcessingShaderConst_636;
  float PostProcessingShaderConst_640;
  float PostProcessingShaderConst_644;
  float PostProcessingShaderConst_648;
  float PostProcessingShaderConst_652;
  float PostProcessingShaderConst_656;
  float PostProcessingShaderConst_660;
  float PostProcessingShaderConst_664;
  float PostProcessingShaderConst_668;
  float PostProcessingShaderConst_672;
  float PostProcessingShaderConst_676;
  int PostProcessingShaderConst_680;
  float PostProcessingShaderConst_684;
  float PostProcessingShaderConst_688;
  int PostProcessingShaderConst_692;
  float PostProcessingShaderConst_696;
  float PostProcessingShaderConst_700;
  int PostProcessingShaderConst_704;
  float PostProcessingShaderConst_708;
  float PostProcessingShaderConst_712;
  int PostProcessingShaderConst_716;
  int PostProcessingShaderConst_720;
  float PostProcessingShaderConst_724;
  float PostProcessingShaderConst_728;
  float PostProcessingShaderConst_732;
  float PostProcessingShaderConst_736;
  float PostProcessingShaderConst_740;
  int PostProcessingShaderConst_744;
  int PostProcessingShaderConst_748;
  int PostProcessingShaderConst_752;
  float PostProcessingShaderConst_756;
  float PostProcessingShaderConst_760;
  float PostProcessingShaderConst_764;
  float PostProcessingShaderConst_768;
  float PostProcessingShaderConst_772;
  float PostProcessingShaderConst_776;
  float PostProcessingShaderConst_780;
  float PostProcessingShaderConst_784;
  int PostProcessingShaderConst_788;
  float PostProcessingShaderConst_792;
  float PostProcessingShaderConst_796;
  float PostProcessingShaderConst_800;
  int PostProcessingShaderConst_804;
  int PostProcessingShaderConst_808;
  float PostProcessingShaderConst_812;
  float PostProcessingShaderConst_816;
  float PostProcessingShaderConst_820;
  float PostProcessingShaderConst_824;
  float PostProcessingShaderConst_828;
};


Texture2D<float4> t0 : register(t0);

Texture2D<float3> t1 : register(t1);

Texture2D<float> t2 : register(t2);

Texture2D<float> t3 : register(t3);

Texture2D<float> t4 : register(t4);

Texture2D<float> t5 : register(t5);

Texture2D<float4> t6 : register(t6);

Texture3D<float4> t7 : register(t7);

Texture3D<float4> t8 : register(t8);

Texture2D<float3> t9 : register(t9);

Buffer<uint4> t10 : register(t10);

RWTexture2D<float4> u0 : register(u0);

cbuffer cb0 : register(b0) {
  PostProcessingShaderConst g_prePostProcessingShaderConst_000 : packoffset(c000.x);
};

SamplerState s0 : register(s0);

SamplerState s1 : register(s1);

float3 ApplyLUTShaper(float3 encoded_color, float input_scale) {
  float3 scaled_color = encoded_color * input_scale;
  return saturate((max(pow(scaled_color, 0.75f) - 1.f, 0.f) + saturate(scaled_color)) / input_scale * 0.5f);
}

// RenoDX path: same grade as vanilla below the curve's inflection / LUT range,
// highlights kept by dividing the LUT input compression back out.
float3 RenoDXPrePost(float3 processed_scene, float exposure, bool lut_a) {
  float3 exposed_scene = processed_scene;
  float3 graded = processed_scene;
  float tm_peak = 1.f;
  if ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 4) != 0) {
    exposed_scene = max((exposure * processed_scene) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.z, 0.f);
    graded = exposed_scene;
    if (!lut_a && g_prePostProcessingShaderConst_000.PostProcessingShaderConst_208.x != 0.f) {
      const float A = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.y;
      const float B = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.z;
      const float C = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.x;
      const float D = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.y;
      const float E = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.x;
      tm_peak = E;
      if (RENODX_TONE_MAP_TYPE == 1.f) {
        graded = tlou1::tonemap::ApplyExtended(exposed_scene, A, B, C, D, E);
      } else {
        graded = tlou1::tonemap::Apply(exposed_scene, A, B, C, D, E);
      }
    }
  }
  float scale = 1.f;
  if (RENODX_TONE_MAP_TYPE == 1.f) {
    scale = ApplyAnchoredCInfinityShoulderLuminanceScale(graded, tm_peak, 0.5f);
  }
  graded *= scale;
  float3 encoded = renodx::color::srgb::Encode(graded);
  float3 primary = encoded;
  if (lut_a) {
    primary = renodx::lut::SampleTetrahedral(t7, ApplyLUTShaper(encoded, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688));
  }
  float3 final_sdr = primary;
  if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684 > 0.f) {
    final_sdr = lerp(primary, renodx::lut::SampleTetrahedral(t8, primary), g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684);
  }
  final_sdr = renodx::color::srgb::DecodeSafe(final_sdr);
  final_sdr /= scale;
  return renodx::color::srgb::EncodeSafe(final_sdr);
}

[numthreads(8, 8, 1)]
void main(
  uint3 SV_DispatchThreadID : SV_DispatchThreadID,
  uint3 SV_GroupID : SV_GroupID,
  uint3 SV_GroupThreadID : SV_GroupThreadID,
  uint SV_GroupIndex : SV_GroupIndex
) {
  bool _42 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_756 > 0.0f);
  float _43 = float((int)((uint)(SV_DispatchThreadID.x)));
  float _44 = float((int)((uint)(SV_DispatchThreadID.y)));
  float _50 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_536.x * (_43 + 0.5f);
  float _51 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_536.y * (_44 + 0.5f);
  float4 _52 = t0.SampleLevel(s1, float2(_50, _51), 0.0f);
  float _56 = t4.SampleLevel(s0, float2(_50, _51), 0.0f);
  uint4 _58 = t10.Load(0);
  float _60 = asfloat(_58.x);
  uint2 _75; t0.GetDimensions(_75.x, _75.y);
  float _77 = float((int)((uint)(_75.x)));
  float _80 = 2560.0f / _77;
  float _83 = 1.0f / ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_528.x * _56.x) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_528.y);
  float _85 = 1.0f / (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_528.x + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_528.y);
  float _86 = _83 - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_760;
  float _90 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_760 + -0.07000000029802322f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_764;
  float _91 = ((_86 / _83) * 0.004900000058114529f) / _90;
  float _99 = ((_80 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_768) * _91) * ((_90 * _91) / (((_85 - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_760) / _85) * 0.004900000058114529f));
  float _110 = 1.0f - _56.x;
  float _118 = (max(float((int)(((int)(uint)((bool)(_86 > 0.0f))) - ((int)(uint)((bool)(_86 < 0.0f))))), 0.0f) * saturate(_99 * _99)) * max(float((int)(((int)(uint)((bool)(_110 > 0.0f))) - ((int)(uint)((bool)(_110 < 0.0f))))), 0.0f);
  int _128;
  float _138;
  float _143;
  float _144;
  float _145;
  float _146;
  float _147;
  float _148;
  int _149;
  float _151;
  float _152;
  float _153;
  float _154;
  float _155;
  float _156;
  int _157;
  float _203;
  float _204;
  float _205;
  float _206;
  float _207;
  float _208;
  float _264;
  float _265;
  float _266;
  float _288;
  float _289;
  float _290;
  float _464;
  float _465;
  float _466;
  float _491;
  float _492;
  float _493;
  float _539;
  float _540;
  float _541;
  float _567;
  float _568;
  float _569;
  float _624;
  float _625;
  float _626;
  float _688;
  float _689;
  float _690;
  float _691;
  float _692;
  float _693;
  float _783;
  float _784;
  float _785;
  float _811;
  float _812;
  float _813;
  float _856;
  float _857;
  float _858;
  float _883;
  float _895;
  float _896;
  float _897;
  float _1012;
  float _1013;
  float _1014;
  float _1034;
  float _1035;
  float _1036;
  if (!(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_720 == 0)) {
    float3 _123 = t9.SampleLevel(s0, float2(_50, _51), 0.0f);
    _128 = ((int)(uint)((bool)(_123.x < 0.800000011920929f)));
  } else {
    _128 = ((int)(uint)((bool)(abs(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_708) > 0.0010000000474974513f)));
  }
  if (_60 > 0.0f) {
    _138 = max(((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_712 - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.z) / _60), 0.0f);
  } else {
    _138 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_712;
  }
  float _141 = _118 * 0.125f;
  _143 = (_52.x * 4.0f);
  _144 = (_52.y * 4.0f);
  _145 = (_52.z * 4.0f);
  _146 = 0.0f;
  _147 = 0.0f;
  _148 = 0.0f;
  _149 = -1;
  while(true) {
    _151 = _143;
    _152 = _144;
    _153 = _145;
    _154 = _146;
    _155 = _147;
    _156 = _148;
    _157 = -1;
    while(true) {
      if (!((_157 | _149) == 0)) {
        int _162 = _157 + _149;
        bool _166 = (bool)(_128 != 0) && (bool)(max(_162, (0 - _162)) == 1);
        float _167 = float((int)(_149));
        float _168 = float((int)(_157));
        float _170 = rsqrt(dot(float2(_167, _168), float2(_167, _168)));
        float _171 = _170 * _167;
        float _172 = _170 * _168;
        if (_42 || _166) {
          float _175 = _118 * 0.75f;
          float4 _186 = t0.SampleLevel(s1, float2((((((_175 * _171) + _171) * (1.0f / _77)) / _80) + _50), (((((_175 * _172) + _172) * (1.0f / float((int)((uint)(_75.y))))) / _80) + _51)), 0.0f);
          _203 = select(_166, (_151 - _186.x), _151);
          _204 = select(_166, (_152 - _186.y), _152);
          _205 = select(_166, (_153 - _186.z), _153);
          _206 = ((_186.x * _141) + _154);
          _207 = ((_186.y * _141) + _155);
          _208 = ((_186.z * _141) + _156);
          int _209 = _157 + 1;
          if (_209 == 2) {
            int _212 = _149 + 1;
            do {
              if (!(_212 == 2)) {
                _143 = _203;
                _144 = _204;
                _145 = _205;
                _146 = _206;
                _147 = _207;
                _148 = _208;
                _149 = _212;
                while(true) {
                  _151 = _143;
                  _152 = _144;
                  _153 = _145;
                  _154 = _146;
                  _155 = _147;
                  _156 = _148;
                  _157 = -1;
                  break;
                  break;
                }
              }
              float _215 = 1.0f - _118;
              bool _252 = (_128 != 0);
              float _253 = select(_252, max((((float((int)(((int)(uint)((bool)(_203 > 0.0f))) - ((int)(uint)((bool)(_203 < 0.0f))))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_708) * min(abs(_203), _138)) + _52.x), 0.0f), _52.x);
              float _254 = select(_252, max((((float((int)(((int)(uint)((bool)(_204 > 0.0f))) - ((int)(uint)((bool)(_204 < 0.0f))))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_708) * min(abs(_204), _138)) + _52.y), 0.0f), _52.y);
              float _255 = select(_252, max((((float((int)(((int)(uint)((bool)(_205 > 0.0f))) - ((int)(uint)((bool)(_205 < 0.0f))))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_708) * min(abs(_205), _138)) + _52.z), 0.0f), _52.z);
              do {
                if (_42) {
                  _264 = ((_253 * _215) + _206);
                  _265 = ((_254 * _215) + _207);
                  _266 = ((_255 * _215) + _208);
                } else {
                  _264 = _253;
                  _265 = _254;
                  _266 = _255;
                }
                do {
                  if (!((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 8) == 0)) {
                    if (!((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_516 & 16384) == 0)) {
                      float _279 = t2.SampleLevel(s1, float2(_50, _51), 0.0f);
                      do {
                        if (_279.x > 0.0f) {
                          float3 _283 = t1.SampleLevel(s1, float2(_50, _51), 0.0f);
                          _288 = _283.x;
                          _289 = _283.y;
                          _290 = _283.z;
                        } else {
                          _288 = 0.0f;
                          _289 = 0.0f;
                          _290 = 0.0f;
                        }
                        float _294 = 1.0f - _279.x;
                        _464 = ((_288 * _279.x) + (_294 * _264));
                        _465 = ((_289 * _279.x) + (_294 * _265));
                        _466 = ((_290 * _279.x) + (_294 * _266));
                      } while (false);
                    } else {
                      if (!((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_516 & 4) == 0)) {
                        float _305 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_544.x * 0.5f;
                        float _306 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_544.y * 0.5f;
                        float _309 = (_305 * _50) + -0.5f;
                        float _310 = (_306 * _51) + -0.5f;
                        int _311 = int(_309);
                        int _312 = int(_310);
                        float _313 = frac(_309);
                        float _314 = frac(_310);
                        float _315 = t3.SampleLevel(s0, float2(_50, _51), 0.0f);
                        float _321 = min(select((_315.x == 1.0f), 65535.0f, (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_520.y / (_315.x - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_520.x))), 50.0f);
                        float _322 = t5.Load(int3(_311, _312, 0));
                        uint _324 = _311 + 1u;
                        float _325 = t5.Load(int3(_324, _312, 0));
                        uint _327 = _312 + 1u;
                        float _328 = t5.Load(int3(_311, _327, 0));
                        float _330 = t5.Load(int3(_324, _327, 0));
                        float _336 = abs(_322.x - _321);
                        float _337 = abs(_325.x - _321);
                        float _338 = abs(_328.x - _321);
                        float _339 = abs(_330.x - _321);
                        float _352 = 1.0f - _313;
                        float _353 = 1.0f - _314;
                        float _358 = (_353 * _352) * max(exp2(_336 * -10.0f), 9.999999747378752e-06f);
                        float _359 = (_353 * _313) * max(exp2(_337 * -10.0f), 9.999999747378752e-06f);
                        float _360 = (_352 * _314) * max(exp2(_338 * -10.0f), 9.999999747378752e-06f);
                        float _361 = (_314 * _313) * max(exp2(_339 * -10.0f), 9.999999747378752e-06f);
                        if ((max(max(_336, max(_337, _338)), _339) / _321) < 0.00800000037997961f) {
                          float3 _368 = t1.SampleLevel(s1, float2(_50, _51), 0.0f);
                          float _372 = t2.SampleLevel(s1, float2(_50, _51), 0.0f);
                          _464 = ((_372.x * _264) + _368.x);
                          _465 = ((_372.x * _265) + _368.y);
                          _466 = ((_372.x * _266) + _368.z);
                        } else {
                          float _385 = (float((int)(_311)) + 0.5f) / _305;
                          float _386 = (float((int)(_312)) + 0.5f) / _306;
                          float3 _387 = t1.SampleLevel(s0, float2(_385, _386), 0.0f);
                          float _391 = t2.SampleLevel(s0, float2(_385, _386), 0.0f);
                          float3 _393 = t1.SampleLevel(s0, float2(_385, _386), 0.0f, int2(1, 0));
                          float _397 = t2.SampleLevel(s0, float2(_385, _386), 0.0f, int2(1, 0));
                          float3 _399 = t1.SampleLevel(s0, float2(_385, _386), 0.0f, int2(0, 1));
                          float _403 = t2.SampleLevel(s0, float2(_385, _386), 0.0f, int2(0, 1));
                          float3 _405 = t1.SampleLevel(s0, float2(_385, _386), 0.0f, int2(1, 1));
                          float _409 = t2.SampleLevel(s0, float2(_385, _386), 0.0f, int2(1, 1));
                          float _439 = dot(float4(_358, _359, _360, _361), float4(1.0f, 1.0f, 1.0f, 1.0f));
                          float _443 = ((((_397.x * _359) + (_391.x * _358)) + (_403.x * _360)) + (_409.x * _361)) / _439;
                          _464 = ((_443 * _264) + (((((_393.x * _359) + (_387.x * _358)) + (_399.x * _360)) + (_405.x * _361)) / _439));
                          _465 = ((_443 * _265) + (((((_393.y * _359) + (_387.y * _358)) + (_399.y * _360)) + (_405.y * _361)) / _439));
                          _466 = ((_443 * _266) + (((((_393.z * _359) + (_387.z * _358)) + (_399.z * _360)) + (_405.z * _361)) / _439));
                        }
                      } else {
                        float3 _451 = t1.SampleLevel(s1, float2(_50, _51), 0.0f);
                        float _455 = t2.SampleLevel(s1, float2(_50, _51), 0.0f);
                        _464 = ((_455.x * _264) + _451.x);
                        _465 = ((_455.x * _265) + _451.y);
                        _466 = ((_455.x * _266) + _451.z);
                      }
                    }
                  } else {
                    _464 = _264;
                    _465 = _265;
                    _466 = _266;
                  }
                  do {
                    if ((bool)((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 1) != 0) && ((bool)((bool)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_288.x > 0.0f) || (bool)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_272.x > 0.0f)))) {
                      float _470 = max(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_256.x, 1.0f);
                      float4 _480 = t6.SampleLevel(s1, float2(_50, _51), 0.0f);
                      _491 = ((_480.x * (1.0f - saturate(_464 / _470))) + _464);
                      _492 = ((_480.y * (1.0f - saturate(_465 / _470))) + _465);
                      _493 = ((_480.z * (1.0f - saturate(_466 / _470))) + _466);
                    } else {
                      _491 = _464;
                      _492 = _465;
                      _493 = _466;
                    }
                    do {
                      if ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 7) == 7) {
                        do {
                          if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_368.x > 0.5f) {
                            float _513 = ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_384.x * _50) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_384.z) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_368.z;
                            float _514 = ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_384.y * _51) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_384.w) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_368.w;
                            float _521 = saturate(saturate((1.0f - (sqrt(dot(float2(_513, _514), float2(_513, _514))) * 2.0f)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_368.y));
                            float _525 = (_521 * _521) * (3.0f - (_521 * 2.0f));
                            _539 = (((_525 * (1.0f - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.x)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.x) * _491);
                            _540 = (((_525 * (1.0f - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.y)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.y) * _492);
                            _541 = (((_525 * (1.0f - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.z)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.z) * _493);
                          } else {
                            _539 = _491;
                            _540 = _492;
                            _541 = _493;
                          }
                          float _546 = dot(float3(_539, _540, _541), float3(0.30000001192092896f, 0.5899999737739563f, 0.10999999940395355f));
                          float _551 = saturate(1.0f - (_546 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.y));
                          float _556 = select((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.y > 0.0f), (((_551 * _551) * (max(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.x, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.w) - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.w)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.w), g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.w);
                          _567 = ((_556 * (_546 - _539)) + _539);
                          _568 = ((_556 * (_546 - _540)) + _540);
                          _569 = ((_556 * (_546 - _541)) + _541);
                        } while (false);
                      } else {
                        _567 = _491;
                        _568 = _492;
                        _569 = _493;
                      }
                      do {
                        if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_724 > 0.0f) {
                          float _578 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_160.x * _43) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_160.z;
                          float _579 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_160.y * _44) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_160.w;
                          float _588 = dot(float4((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[0].x), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[1].x), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[2].x), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[3].x)), float4(_578, _579, 1.0f, 0.0f));
                          float _593 = dot(float4((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[0].y), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[1].y), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[2].y), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[3].y)), float4(_578, _579, 1.0f, 0.0f));
                          float _598 = dot(float4((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[0].z), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[1].z), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[2].z), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[3].z)), float4(_578, _579, 1.0f, 0.0f));
                          float _619 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_724 * (exp2(log2(saturate(1.0f - ((((rsqrt(dot(float3(_588, _593, _598), float3(_588, _593, _598))) * _593) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_736) - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_732) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_740))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_728) + -1.0f)) + 1.0f;
                          _624 = (_619 * _567);
                          _625 = (_619 * _568);
                          _626 = (_619 * _569);
                        } else {
                          _624 = _567;
                          _625 = _568;
                          _626 = _569;
                        }
                        uint4 _629 = t10.Load(0);
                        float _631 = asfloat(_629.x);
                        bool _640 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.x > 0.5f);
                        do {
                          if (!((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 4) == 0)) {
                            float _648 = max(((_631 * _624) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.z), 0.0f);
                            float _649 = max(((_631 * _625) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.z), 0.0f);
                            float _650 = max(((_631 * _626) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.z), 0.0f);
                            if ((bool)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 != 2) && ((bool)(!_640))) {
                              if (!(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_208.x == 0.0f)) {
                                _688 = ((((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.y * _648) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.z) / (((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.x + _648) * _648) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.y)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.x);
                                _689 = ((((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.y * _649) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.z) / (((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.x + _649) * _649) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.y)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.x);
                                _690 = ((((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.y * _650) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.z) / (((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.x + _650) * _650) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.y)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.x);
                                _691 = _648;
                                _692 = _649;
                                _693 = _650;
                              } else {
                                _688 = _648;
                                _689 = _649;
                                _690 = _650;
                                _691 = _648;
                                _692 = _649;
                                _693 = _650;
                              }
                            } else {
                              _688 = _648;
                              _689 = _649;
                              _690 = _650;
                              _691 = _648;
                              _692 = _649;
                              _693 = _650;
                            }
                          } else {
                            _688 = _624;
                            _689 = _625;
                            _690 = _626;
                            _691 = _624;
                            _692 = _625;
                            _693 = _626;
                          }
                          bool _712 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 == 2);
                          do {
                            if (!_712) {
                              float _735 = select((_688 < 0.0031308000907301903f), (_688 * 12.920000076293945f), (((pow(_688, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                              float _736 = select((_689 < 0.0031308000907301903f), (_689 * 12.920000076293945f), (((pow(_689, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                              float _737 = select((_690 < 0.0031308000907301903f), (_690 * 12.920000076293945f), (((pow(_690, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                              if (_640) {
                                float _739 = _735 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688;
                                float _740 = _736 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688;
                                float _741 = _737 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688;
                                float4 _778 = t7.SampleLevel(s1, float3(((saturate(((max(((pow(_739, 0.75f)) + -1.0f), 0.0f) + saturate(_739)) / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688) * 0.5f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z), ((saturate(((max(((pow(_740, 0.75f)) + -1.0f), 0.0f) + saturate(_740)) / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688) * 0.5f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z), ((saturate(((max(((pow(_741, 0.75f)) + -1.0f), 0.0f) + saturate(_741)) / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688) * 0.5f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z)), 0.0f);
                                _783 = _778.x;
                                _784 = _778.y;
                                _785 = _778.z;
                              } else {
                                _783 = _735;
                                _784 = _736;
                                _785 = _737;
                              }
                            } else {
                              _783 = _688;
                              _784 = _689;
                              _785 = _690;
                            }
                            do {
                              if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684 > 0.0f) {
                                float4 _797 = t8.SampleLevel(s1, float3(((saturate(_783) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z), ((saturate(_784) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z), ((saturate(_785) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z)), 0.0f);
                                _811 = (lerp(_783, _797.x, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684));
                                _812 = (lerp(_784, _797.y, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684));
                                _813 = (lerp(_785, _797.z, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684));
                              } else {
                                _811 = _783;
                                _812 = _784;
                                _813 = _785;
                              }
                              bool _815 = ((uint)((uint)((int)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692) + -3u)) < (uint)2);
                              do {
                                if (_712 || _815) {
                                  float _839 = select((_688 < 0.0031308000907301903f), (_688 * 12.920000076293945f), (((pow(_688, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                                  float _840 = select((_689 < 0.0031308000907301903f), (_689 * 12.920000076293945f), (((pow(_689, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                                  float _841 = select((_690 < 0.0031308000907301903f), (_690 * 12.920000076293945f), (((pow(_690, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                                  float _842 = dot(float3(_839, _840, _841), float3(0.21250000596046448f, 0.715399980545044f, 0.07209999859333038f));
                                  _856 = ((lerp(_839, _842, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.w)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.x);
                                  _857 = ((lerp(_840, _842, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.w)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.y);
                                  _858 = ((lerp(_841, _842, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.w)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.z);
                                } else {
                                  _856 = _691;
                                  _857 = _692;
                                  _858 = _693;
                                }
                                do {
                                  if (!(_712 || ((bool)(!_815)))) {
                                    float _873 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_700 * (1.0f - (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_644 * 2.5f))) * exp2(log2(max(_811, max(_812, _813))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_696);
                                    do {
                                      if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 == 4) {
                                        _883 = (saturate((((_44 * 0.25f) + _43) - float((int)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_704))) * 0.03999999910593033f) * _873);
                                      } else {
                                        _883 = _873;
                                      }
                                      float _884 = saturate(_883);
                                      _895 = ((_884 * (_856 - _811)) + _811);
                                      _896 = ((_884 * (_857 - _812)) + _812);
                                      _897 = ((_884 * (_858 - _813)) + _813);
                                    } while (false);
                                  } else {
                                    _895 = select(_712, _856, _811);
                                    _896 = select(_712, _857, _812);
                                    _897 = select(_712, _858, _813);
                                  }
                                  if (RENODX_TONE_MAP_TYPE != 0.f && g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 != 2 && !((uint)((int)g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 - 3) < 2u)) {
                                    float3 renodx_pre = RenoDXPrePost(float3(_624, _625, _626), _631, _640);
                                    _895 = renodx_pre.x;
                                    _896 = renodx_pre.y;
                                    _897 = renodx_pre.z;
                                  }
                                  do {
                                    if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w > 0.0f) {
                                      float _904 = t3.SampleLevel(s0, float2(_50, _51), 0.0f);
                                      float _940 = (((float((uint)SV_DispatchThreadID.x) + 0.5f) * 2.0f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_536.x) + -1.0f;
                                      float _943 = ((1.0f - (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_536.y * (float((uint)SV_DispatchThreadID.y) + 0.5f))) * 2.0f) + -1.0f;
                                      float _959 = mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[2].w), _904.x, mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[1].w), _943, (_940 * (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[0].w)))) + (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[3].w);
                                      float _969 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.x - (((mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[2].x), _904.x, mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[1].x), _943, (_940 * (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[0].x)))) + (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[3].x)) / _959) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_128.x);
                                      float _970 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.y - (((mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[2].y), _904.x, mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[1].y), _943, (_940 * (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[0].y)))) + (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[3].y)) / _959) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_128.y);
                                      float _971 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.z - (((mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[2].z), _904.x, mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[1].z), _943, (_940 * (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[0].z)))) + (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[3].z)) / _959) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_128.z);
                                      float _977 = sqrt(((_969 * _969) + (_970 * _970)) + (_971 * _971));
                                      float _978 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w - _977;
                                      float _980 = saturate(_978 * 2.0f);
                                      float _1007 = (saturate(exp2(log2(1.0f - (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_784)) * 6.0f) * 2.0f) * saturate(max(0.0f, ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w * 2.0f) + -2.0f)) / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_784)) * max((saturate(saturate(_978 * 10.0f) - _980) * 10.0f), (saturate(_980 - saturate(((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w + -20.0f) - _977) * 20.0f)) * 1.5f));
                                      _1012 = (_1007 + _895);
                                      _1013 = (_1007 + _896);
                                      _1014 = (_1007 + _897);
                                    } else {
                                      _1012 = _895;
                                      _1013 = _896;
                                      _1014 = _897;
                                    }
                                    do {
                                      if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_644 > 0.0f) {
                                        float _1018 = saturate(dot(float3(_1012, _1013, _1014), float3(0.21250000596046448f, 0.715399980545044f, 0.07209999859333038f)));
                                        float _1026 = 1.0f - (saturate(exp2(log2(_1018) * (1.0f / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_644)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_644) / _1018);
                                        _1034 = max(0.0f, (_1026 * _1012));
                                        _1035 = max(0.0f, (_1026 * _1013));
                                        _1036 = max(0.0f, (_1026 * _1014));
                                      } else {
                                        _1034 = _1012;
                                        _1035 = _1013;
                                        _1036 = _1014;
                                      }
                                      u0[int2((uint)(SV_DispatchThreadID.x), (uint)(SV_DispatchThreadID.y))] = float4(min(_1034, 100.0f), min(_1035, 100.0f), min(_1036, 100.0f), 0.0f);
                                      return;
                                    } while (false);
                                  } while (false);
                                } while (false);
                              } while (false);
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } while (false);
          } else {
            _151 = _203;
            _152 = _204;
            _153 = _205;
            _154 = _206;
            _155 = _207;
            _156 = _208;
            _157 = _209;
          }
        } else {
          _203 = _151;
          _204 = _152;
          _205 = _153;
          _206 = _154;
          _207 = _155;
          _208 = _156;
          int _209 = _157 + 1;
          if (_209 == 2) {
            int _212 = _149 + 1;
            do {
              if (!(_212 == 2)) {
                _143 = _203;
                _144 = _204;
                _145 = _205;
                _146 = _206;
                _147 = _207;
                _148 = _208;
                _149 = _212;
                while(true) {
                  _151 = _143;
                  _152 = _144;
                  _153 = _145;
                  _154 = _146;
                  _155 = _147;
                  _156 = _148;
                  _157 = -1;
                  break;
                  break;
                }
              }
              float _215 = 1.0f - _118;
              bool _252 = (_128 != 0);
              float _253 = select(_252, max((((float((int)(((int)(uint)((bool)(_203 > 0.0f))) - ((int)(uint)((bool)(_203 < 0.0f))))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_708) * min(abs(_203), _138)) + _52.x), 0.0f), _52.x);
              float _254 = select(_252, max((((float((int)(((int)(uint)((bool)(_204 > 0.0f))) - ((int)(uint)((bool)(_204 < 0.0f))))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_708) * min(abs(_204), _138)) + _52.y), 0.0f), _52.y);
              float _255 = select(_252, max((((float((int)(((int)(uint)((bool)(_205 > 0.0f))) - ((int)(uint)((bool)(_205 < 0.0f))))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_708) * min(abs(_205), _138)) + _52.z), 0.0f), _52.z);
              do {
                if (_42) {
                  _264 = ((_253 * _215) + _206);
                  _265 = ((_254 * _215) + _207);
                  _266 = ((_255 * _215) + _208);
                } else {
                  _264 = _253;
                  _265 = _254;
                  _266 = _255;
                }
                do {
                  if (!((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 8) == 0)) {
                    if (!((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_516 & 16384) == 0)) {
                      float _279 = t2.SampleLevel(s1, float2(_50, _51), 0.0f);
                      do {
                        if (_279.x > 0.0f) {
                          float3 _283 = t1.SampleLevel(s1, float2(_50, _51), 0.0f);
                          _288 = _283.x;
                          _289 = _283.y;
                          _290 = _283.z;
                        } else {
                          _288 = 0.0f;
                          _289 = 0.0f;
                          _290 = 0.0f;
                        }
                        float _294 = 1.0f - _279.x;
                        _464 = ((_288 * _279.x) + (_294 * _264));
                        _465 = ((_289 * _279.x) + (_294 * _265));
                        _466 = ((_290 * _279.x) + (_294 * _266));
                      } while (false);
                    } else {
                      if (!((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_516 & 4) == 0)) {
                        float _305 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_544.x * 0.5f;
                        float _306 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_544.y * 0.5f;
                        float _309 = (_305 * _50) + -0.5f;
                        float _310 = (_306 * _51) + -0.5f;
                        int _311 = int(_309);
                        int _312 = int(_310);
                        float _313 = frac(_309);
                        float _314 = frac(_310);
                        float _315 = t3.SampleLevel(s0, float2(_50, _51), 0.0f);
                        float _321 = min(select((_315.x == 1.0f), 65535.0f, (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_520.y / (_315.x - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_520.x))), 50.0f);
                        float _322 = t5.Load(int3(_311, _312, 0));
                        uint _324 = _311 + 1u;
                        float _325 = t5.Load(int3(_324, _312, 0));
                        uint _327 = _312 + 1u;
                        float _328 = t5.Load(int3(_311, _327, 0));
                        float _330 = t5.Load(int3(_324, _327, 0));
                        float _336 = abs(_322.x - _321);
                        float _337 = abs(_325.x - _321);
                        float _338 = abs(_328.x - _321);
                        float _339 = abs(_330.x - _321);
                        float _352 = 1.0f - _313;
                        float _353 = 1.0f - _314;
                        float _358 = (_353 * _352) * max(exp2(_336 * -10.0f), 9.999999747378752e-06f);
                        float _359 = (_353 * _313) * max(exp2(_337 * -10.0f), 9.999999747378752e-06f);
                        float _360 = (_352 * _314) * max(exp2(_338 * -10.0f), 9.999999747378752e-06f);
                        float _361 = (_314 * _313) * max(exp2(_339 * -10.0f), 9.999999747378752e-06f);
                        if ((max(max(_336, max(_337, _338)), _339) / _321) < 0.00800000037997961f) {
                          float3 _368 = t1.SampleLevel(s1, float2(_50, _51), 0.0f);
                          float _372 = t2.SampleLevel(s1, float2(_50, _51), 0.0f);
                          _464 = ((_372.x * _264) + _368.x);
                          _465 = ((_372.x * _265) + _368.y);
                          _466 = ((_372.x * _266) + _368.z);
                        } else {
                          float _385 = (float((int)(_311)) + 0.5f) / _305;
                          float _386 = (float((int)(_312)) + 0.5f) / _306;
                          float3 _387 = t1.SampleLevel(s0, float2(_385, _386), 0.0f);
                          float _391 = t2.SampleLevel(s0, float2(_385, _386), 0.0f);
                          float3 _393 = t1.SampleLevel(s0, float2(_385, _386), 0.0f, int2(1, 0));
                          float _397 = t2.SampleLevel(s0, float2(_385, _386), 0.0f, int2(1, 0));
                          float3 _399 = t1.SampleLevel(s0, float2(_385, _386), 0.0f, int2(0, 1));
                          float _403 = t2.SampleLevel(s0, float2(_385, _386), 0.0f, int2(0, 1));
                          float3 _405 = t1.SampleLevel(s0, float2(_385, _386), 0.0f, int2(1, 1));
                          float _409 = t2.SampleLevel(s0, float2(_385, _386), 0.0f, int2(1, 1));
                          float _439 = dot(float4(_358, _359, _360, _361), float4(1.0f, 1.0f, 1.0f, 1.0f));
                          float _443 = ((((_397.x * _359) + (_391.x * _358)) + (_403.x * _360)) + (_409.x * _361)) / _439;
                          _464 = ((_443 * _264) + (((((_393.x * _359) + (_387.x * _358)) + (_399.x * _360)) + (_405.x * _361)) / _439));
                          _465 = ((_443 * _265) + (((((_393.y * _359) + (_387.y * _358)) + (_399.y * _360)) + (_405.y * _361)) / _439));
                          _466 = ((_443 * _266) + (((((_393.z * _359) + (_387.z * _358)) + (_399.z * _360)) + (_405.z * _361)) / _439));
                        }
                      } else {
                        float3 _451 = t1.SampleLevel(s1, float2(_50, _51), 0.0f);
                        float _455 = t2.SampleLevel(s1, float2(_50, _51), 0.0f);
                        _464 = ((_455.x * _264) + _451.x);
                        _465 = ((_455.x * _265) + _451.y);
                        _466 = ((_455.x * _266) + _451.z);
                      }
                    }
                  } else {
                    _464 = _264;
                    _465 = _265;
                    _466 = _266;
                  }
                  do {
                    if ((bool)((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 1) != 0) && ((bool)((bool)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_288.x > 0.0f) || (bool)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_272.x > 0.0f)))) {
                      float _470 = max(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_256.x, 1.0f);
                      float4 _480 = t6.SampleLevel(s1, float2(_50, _51), 0.0f);
                      _491 = ((_480.x * (1.0f - saturate(_464 / _470))) + _464);
                      _492 = ((_480.y * (1.0f - saturate(_465 / _470))) + _465);
                      _493 = ((_480.z * (1.0f - saturate(_466 / _470))) + _466);
                    } else {
                      _491 = _464;
                      _492 = _465;
                      _493 = _466;
                    }
                    do {
                      if ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 7) == 7) {
                        do {
                          if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_368.x > 0.5f) {
                            float _513 = ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_384.x * _50) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_384.z) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_368.z;
                            float _514 = ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_384.y * _51) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_384.w) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_368.w;
                            float _521 = saturate(saturate((1.0f - (sqrt(dot(float2(_513, _514), float2(_513, _514))) * 2.0f)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_368.y));
                            float _525 = (_521 * _521) * (3.0f - (_521 * 2.0f));
                            _539 = (((_525 * (1.0f - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.x)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.x) * _491);
                            _540 = (((_525 * (1.0f - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.y)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.y) * _492);
                            _541 = (((_525 * (1.0f - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.z)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.z) * _493);
                          } else {
                            _539 = _491;
                            _540 = _492;
                            _541 = _493;
                          }
                          float _546 = dot(float3(_539, _540, _541), float3(0.30000001192092896f, 0.5899999737739563f, 0.10999999940395355f));
                          float _551 = saturate(1.0f - (_546 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.y));
                          float _556 = select((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.y > 0.0f), (((_551 * _551) * (max(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.x, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.w) - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.w)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.w), g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.w);
                          _567 = ((_556 * (_546 - _539)) + _539);
                          _568 = ((_556 * (_546 - _540)) + _540);
                          _569 = ((_556 * (_546 - _541)) + _541);
                        } while (false);
                      } else {
                        _567 = _491;
                        _568 = _492;
                        _569 = _493;
                      }
                      do {
                        if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_724 > 0.0f) {
                          float _578 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_160.x * _43) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_160.z;
                          float _579 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_160.y * _44) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_160.w;
                          float _588 = dot(float4((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[0].x), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[1].x), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[2].x), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[3].x)), float4(_578, _579, 1.0f, 0.0f));
                          float _593 = dot(float4((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[0].y), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[1].y), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[2].y), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[3].y)), float4(_578, _579, 1.0f, 0.0f));
                          float _598 = dot(float4((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[0].z), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[1].z), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[2].z), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[3].z)), float4(_578, _579, 1.0f, 0.0f));
                          float _619 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_724 * (exp2(log2(saturate(1.0f - ((((rsqrt(dot(float3(_588, _593, _598), float3(_588, _593, _598))) * _593) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_736) - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_732) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_740))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_728) + -1.0f)) + 1.0f;
                          _624 = (_619 * _567);
                          _625 = (_619 * _568);
                          _626 = (_619 * _569);
                        } else {
                          _624 = _567;
                          _625 = _568;
                          _626 = _569;
                        }
                        uint4 _629 = t10.Load(0);
                        float _631 = asfloat(_629.x);
                        bool _640 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.x > 0.5f);
                        do {
                          if (!((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 4) == 0)) {
                            float _648 = max(((_631 * _624) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.z), 0.0f);
                            float _649 = max(((_631 * _625) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.z), 0.0f);
                            float _650 = max(((_631 * _626) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.z), 0.0f);
                            if ((bool)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 != 2) && ((bool)(!_640))) {
                              if (!(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_208.x == 0.0f)) {
                                _688 = ((((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.y * _648) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.z) / (((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.x + _648) * _648) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.y)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.x);
                                _689 = ((((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.y * _649) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.z) / (((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.x + _649) * _649) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.y)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.x);
                                _690 = ((((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.y * _650) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.z) / (((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.x + _650) * _650) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.y)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.x);
                                _691 = _648;
                                _692 = _649;
                                _693 = _650;
                              } else {
                                _688 = _648;
                                _689 = _649;
                                _690 = _650;
                                _691 = _648;
                                _692 = _649;
                                _693 = _650;
                              }
                            } else {
                              _688 = _648;
                              _689 = _649;
                              _690 = _650;
                              _691 = _648;
                              _692 = _649;
                              _693 = _650;
                            }
                          } else {
                            _688 = _624;
                            _689 = _625;
                            _690 = _626;
                            _691 = _624;
                            _692 = _625;
                            _693 = _626;
                          }
                          bool _712 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 == 2);
                          do {
                            if (!_712) {
                              float _735 = select((_688 < 0.0031308000907301903f), (_688 * 12.920000076293945f), (((pow(_688, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                              float _736 = select((_689 < 0.0031308000907301903f), (_689 * 12.920000076293945f), (((pow(_689, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                              float _737 = select((_690 < 0.0031308000907301903f), (_690 * 12.920000076293945f), (((pow(_690, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                              if (_640) {
                                float _739 = _735 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688;
                                float _740 = _736 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688;
                                float _741 = _737 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688;
                                float4 _778 = t7.SampleLevel(s1, float3(((saturate(((max(((pow(_739, 0.75f)) + -1.0f), 0.0f) + saturate(_739)) / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688) * 0.5f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z), ((saturate(((max(((pow(_740, 0.75f)) + -1.0f), 0.0f) + saturate(_740)) / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688) * 0.5f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z), ((saturate(((max(((pow(_741, 0.75f)) + -1.0f), 0.0f) + saturate(_741)) / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688) * 0.5f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z)), 0.0f);
                                _783 = _778.x;
                                _784 = _778.y;
                                _785 = _778.z;
                              } else {
                                _783 = _735;
                                _784 = _736;
                                _785 = _737;
                              }
                            } else {
                              _783 = _688;
                              _784 = _689;
                              _785 = _690;
                            }
                            do {
                              if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684 > 0.0f) {
                                float4 _797 = t8.SampleLevel(s1, float3(((saturate(_783) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z), ((saturate(_784) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z), ((saturate(_785) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z)), 0.0f);
                                _811 = (lerp(_783, _797.x, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684));
                                _812 = (lerp(_784, _797.y, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684));
                                _813 = (lerp(_785, _797.z, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684));
                              } else {
                                _811 = _783;
                                _812 = _784;
                                _813 = _785;
                              }
                              bool _815 = ((uint)((uint)((int)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692) + -3u)) < (uint)2);
                              do {
                                if (_712 || _815) {
                                  float _839 = select((_688 < 0.0031308000907301903f), (_688 * 12.920000076293945f), (((pow(_688, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                                  float _840 = select((_689 < 0.0031308000907301903f), (_689 * 12.920000076293945f), (((pow(_689, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                                  float _841 = select((_690 < 0.0031308000907301903f), (_690 * 12.920000076293945f), (((pow(_690, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                                  float _842 = dot(float3(_839, _840, _841), float3(0.21250000596046448f, 0.715399980545044f, 0.07209999859333038f));
                                  _856 = ((lerp(_839, _842, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.w)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.x);
                                  _857 = ((lerp(_840, _842, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.w)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.y);
                                  _858 = ((lerp(_841, _842, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.w)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.z);
                                } else {
                                  _856 = _691;
                                  _857 = _692;
                                  _858 = _693;
                                }
                                do {
                                  if (!(_712 || ((bool)(!_815)))) {
                                    float _873 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_700 * (1.0f - (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_644 * 2.5f))) * exp2(log2(max(_811, max(_812, _813))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_696);
                                    do {
                                      if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 == 4) {
                                        _883 = (saturate((((_44 * 0.25f) + _43) - float((int)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_704))) * 0.03999999910593033f) * _873);
                                      } else {
                                        _883 = _873;
                                      }
                                      float _884 = saturate(_883);
                                      _895 = ((_884 * (_856 - _811)) + _811);
                                      _896 = ((_884 * (_857 - _812)) + _812);
                                      _897 = ((_884 * (_858 - _813)) + _813);
                                    } while (false);
                                  } else {
                                    _895 = select(_712, _856, _811);
                                    _896 = select(_712, _857, _812);
                                    _897 = select(_712, _858, _813);
                                  }
                                  if (RENODX_TONE_MAP_TYPE != 0.f && g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 != 2 && !((uint)((int)g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 - 3) < 2u)) {
                                    float3 renodx_pre = RenoDXPrePost(float3(_624, _625, _626), _631, _640);
                                    _895 = renodx_pre.x;
                                    _896 = renodx_pre.y;
                                    _897 = renodx_pre.z;
                                  }
                                  do {
                                    if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w > 0.0f) {
                                      float _904 = t3.SampleLevel(s0, float2(_50, _51), 0.0f);
                                      float _940 = (((float((uint)SV_DispatchThreadID.x) + 0.5f) * 2.0f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_536.x) + -1.0f;
                                      float _943 = ((1.0f - (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_536.y * (float((uint)SV_DispatchThreadID.y) + 0.5f))) * 2.0f) + -1.0f;
                                      float _959 = mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[2].w), _904.x, mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[1].w), _943, (_940 * (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[0].w)))) + (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[3].w);
                                      float _969 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.x - (((mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[2].x), _904.x, mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[1].x), _943, (_940 * (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[0].x)))) + (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[3].x)) / _959) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_128.x);
                                      float _970 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.y - (((mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[2].y), _904.x, mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[1].y), _943, (_940 * (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[0].y)))) + (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[3].y)) / _959) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_128.y);
                                      float _971 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.z - (((mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[2].z), _904.x, mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[1].z), _943, (_940 * (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[0].z)))) + (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[3].z)) / _959) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_128.z);
                                      float _977 = sqrt(((_969 * _969) + (_970 * _970)) + (_971 * _971));
                                      float _978 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w - _977;
                                      float _980 = saturate(_978 * 2.0f);
                                      float _1007 = (saturate(exp2(log2(1.0f - (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_784)) * 6.0f) * 2.0f) * saturate(max(0.0f, ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w * 2.0f) + -2.0f)) / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_784)) * max((saturate(saturate(_978 * 10.0f) - _980) * 10.0f), (saturate(_980 - saturate(((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w + -20.0f) - _977) * 20.0f)) * 1.5f));
                                      _1012 = (_1007 + _895);
                                      _1013 = (_1007 + _896);
                                      _1014 = (_1007 + _897);
                                    } else {
                                      _1012 = _895;
                                      _1013 = _896;
                                      _1014 = _897;
                                    }
                                    do {
                                      if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_644 > 0.0f) {
                                        float _1018 = saturate(dot(float3(_1012, _1013, _1014), float3(0.21250000596046448f, 0.715399980545044f, 0.07209999859333038f)));
                                        float _1026 = 1.0f - (saturate(exp2(log2(_1018) * (1.0f / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_644)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_644) / _1018);
                                        _1034 = max(0.0f, (_1026 * _1012));
                                        _1035 = max(0.0f, (_1026 * _1013));
                                        _1036 = max(0.0f, (_1026 * _1014));
                                      } else {
                                        _1034 = _1012;
                                        _1035 = _1013;
                                        _1036 = _1014;
                                      }
                                      u0[int2((uint)(SV_DispatchThreadID.x), (uint)(SV_DispatchThreadID.y))] = float4(min(_1034, 100.0f), min(_1035, 100.0f), min(_1036, 100.0f), 0.0f);
                                      return;
                                    } while (false);
                                  } while (false);
                                } while (false);
                              } while (false);
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } while (false);
          } else {
            _151 = _203;
            _152 = _204;
            _153 = _205;
            _154 = _206;
            _155 = _207;
            _156 = _208;
            _157 = _209;
          }
        }
      } else {
        _203 = _151;
        _204 = _152;
        _205 = _153;
        _206 = _154;
        _207 = _155;
        _208 = _156;
        int _209 = _157 + 1;
        if (_209 == 2) {
          int _212 = _149 + 1;
          do {
            if (!(_212 == 2)) {
              _143 = _203;
              _144 = _204;
              _145 = _205;
              _146 = _206;
              _147 = _207;
              _148 = _208;
              _149 = _212;
              while(true) {
                _151 = _143;
                _152 = _144;
                _153 = _145;
                _154 = _146;
                _155 = _147;
                _156 = _148;
                _157 = -1;
                break;
                break;
              }
            }
            float _215 = 1.0f - _118;
            bool _252 = (_128 != 0);
            float _253 = select(_252, max((((float((int)(((int)(uint)((bool)(_203 > 0.0f))) - ((int)(uint)((bool)(_203 < 0.0f))))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_708) * min(abs(_203), _138)) + _52.x), 0.0f), _52.x);
            float _254 = select(_252, max((((float((int)(((int)(uint)((bool)(_204 > 0.0f))) - ((int)(uint)((bool)(_204 < 0.0f))))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_708) * min(abs(_204), _138)) + _52.y), 0.0f), _52.y);
            float _255 = select(_252, max((((float((int)(((int)(uint)((bool)(_205 > 0.0f))) - ((int)(uint)((bool)(_205 < 0.0f))))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_708) * min(abs(_205), _138)) + _52.z), 0.0f), _52.z);
            do {
              if (_42) {
                _264 = ((_253 * _215) + _206);
                _265 = ((_254 * _215) + _207);
                _266 = ((_255 * _215) + _208);
              } else {
                _264 = _253;
                _265 = _254;
                _266 = _255;
              }
              do {
                if (!((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 8) == 0)) {
                  if (!((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_516 & 16384) == 0)) {
                    float _279 = t2.SampleLevel(s1, float2(_50, _51), 0.0f);
                    do {
                      if (_279.x > 0.0f) {
                        float3 _283 = t1.SampleLevel(s1, float2(_50, _51), 0.0f);
                        _288 = _283.x;
                        _289 = _283.y;
                        _290 = _283.z;
                      } else {
                        _288 = 0.0f;
                        _289 = 0.0f;
                        _290 = 0.0f;
                      }
                      float _294 = 1.0f - _279.x;
                      _464 = ((_288 * _279.x) + (_294 * _264));
                      _465 = ((_289 * _279.x) + (_294 * _265));
                      _466 = ((_290 * _279.x) + (_294 * _266));
                    } while (false);
                  } else {
                    if (!((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_516 & 4) == 0)) {
                      float _305 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_544.x * 0.5f;
                      float _306 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_544.y * 0.5f;
                      float _309 = (_305 * _50) + -0.5f;
                      float _310 = (_306 * _51) + -0.5f;
                      int _311 = int(_309);
                      int _312 = int(_310);
                      float _313 = frac(_309);
                      float _314 = frac(_310);
                      float _315 = t3.SampleLevel(s0, float2(_50, _51), 0.0f);
                      float _321 = min(select((_315.x == 1.0f), 65535.0f, (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_520.y / (_315.x - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_520.x))), 50.0f);
                      float _322 = t5.Load(int3(_311, _312, 0));
                      uint _324 = _311 + 1u;
                      float _325 = t5.Load(int3(_324, _312, 0));
                      uint _327 = _312 + 1u;
                      float _328 = t5.Load(int3(_311, _327, 0));
                      float _330 = t5.Load(int3(_324, _327, 0));
                      float _336 = abs(_322.x - _321);
                      float _337 = abs(_325.x - _321);
                      float _338 = abs(_328.x - _321);
                      float _339 = abs(_330.x - _321);
                      float _352 = 1.0f - _313;
                      float _353 = 1.0f - _314;
                      float _358 = (_353 * _352) * max(exp2(_336 * -10.0f), 9.999999747378752e-06f);
                      float _359 = (_353 * _313) * max(exp2(_337 * -10.0f), 9.999999747378752e-06f);
                      float _360 = (_352 * _314) * max(exp2(_338 * -10.0f), 9.999999747378752e-06f);
                      float _361 = (_314 * _313) * max(exp2(_339 * -10.0f), 9.999999747378752e-06f);
                      if ((max(max(_336, max(_337, _338)), _339) / _321) < 0.00800000037997961f) {
                        float3 _368 = t1.SampleLevel(s1, float2(_50, _51), 0.0f);
                        float _372 = t2.SampleLevel(s1, float2(_50, _51), 0.0f);
                        _464 = ((_372.x * _264) + _368.x);
                        _465 = ((_372.x * _265) + _368.y);
                        _466 = ((_372.x * _266) + _368.z);
                      } else {
                        float _385 = (float((int)(_311)) + 0.5f) / _305;
                        float _386 = (float((int)(_312)) + 0.5f) / _306;
                        float3 _387 = t1.SampleLevel(s0, float2(_385, _386), 0.0f);
                        float _391 = t2.SampleLevel(s0, float2(_385, _386), 0.0f);
                        float3 _393 = t1.SampleLevel(s0, float2(_385, _386), 0.0f, int2(1, 0));
                        float _397 = t2.SampleLevel(s0, float2(_385, _386), 0.0f, int2(1, 0));
                        float3 _399 = t1.SampleLevel(s0, float2(_385, _386), 0.0f, int2(0, 1));
                        float _403 = t2.SampleLevel(s0, float2(_385, _386), 0.0f, int2(0, 1));
                        float3 _405 = t1.SampleLevel(s0, float2(_385, _386), 0.0f, int2(1, 1));
                        float _409 = t2.SampleLevel(s0, float2(_385, _386), 0.0f, int2(1, 1));
                        float _439 = dot(float4(_358, _359, _360, _361), float4(1.0f, 1.0f, 1.0f, 1.0f));
                        float _443 = ((((_397.x * _359) + (_391.x * _358)) + (_403.x * _360)) + (_409.x * _361)) / _439;
                        _464 = ((_443 * _264) + (((((_393.x * _359) + (_387.x * _358)) + (_399.x * _360)) + (_405.x * _361)) / _439));
                        _465 = ((_443 * _265) + (((((_393.y * _359) + (_387.y * _358)) + (_399.y * _360)) + (_405.y * _361)) / _439));
                        _466 = ((_443 * _266) + (((((_393.z * _359) + (_387.z * _358)) + (_399.z * _360)) + (_405.z * _361)) / _439));
                      }
                    } else {
                      float3 _451 = t1.SampleLevel(s1, float2(_50, _51), 0.0f);
                      float _455 = t2.SampleLevel(s1, float2(_50, _51), 0.0f);
                      _464 = ((_455.x * _264) + _451.x);
                      _465 = ((_455.x * _265) + _451.y);
                      _466 = ((_455.x * _266) + _451.z);
                    }
                  }
                } else {
                  _464 = _264;
                  _465 = _265;
                  _466 = _266;
                }
                do {
                  if ((bool)((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 1) != 0) && ((bool)((bool)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_288.x > 0.0f) || (bool)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_272.x > 0.0f)))) {
                    float _470 = max(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_256.x, 1.0f);
                    float4 _480 = t6.SampleLevel(s1, float2(_50, _51), 0.0f);
                    _491 = ((_480.x * (1.0f - saturate(_464 / _470))) + _464);
                    _492 = ((_480.y * (1.0f - saturate(_465 / _470))) + _465);
                    _493 = ((_480.z * (1.0f - saturate(_466 / _470))) + _466);
                  } else {
                    _491 = _464;
                    _492 = _465;
                    _493 = _466;
                  }
                  do {
                    if ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 7) == 7) {
                      do {
                        if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_368.x > 0.5f) {
                          float _513 = ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_384.x * _50) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_384.z) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_368.z;
                          float _514 = ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_384.y * _51) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_384.w) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_368.w;
                          float _521 = saturate(saturate((1.0f - (sqrt(dot(float2(_513, _514), float2(_513, _514))) * 2.0f)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_368.y));
                          float _525 = (_521 * _521) * (3.0f - (_521 * 2.0f));
                          _539 = (((_525 * (1.0f - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.x)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.x) * _491);
                          _540 = (((_525 * (1.0f - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.y)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.y) * _492);
                          _541 = (((_525 * (1.0f - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.z)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_400.z) * _493);
                        } else {
                          _539 = _491;
                          _540 = _492;
                          _541 = _493;
                        }
                        float _546 = dot(float3(_539, _540, _541), float3(0.30000001192092896f, 0.5899999737739563f, 0.10999999940395355f));
                        float _551 = saturate(1.0f - (_546 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.y));
                        float _556 = select((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.y > 0.0f), (((_551 * _551) * (max(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.x, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.w) - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.w)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.w), g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.w);
                        _567 = ((_556 * (_546 - _539)) + _539);
                        _568 = ((_556 * (_546 - _540)) + _540);
                        _569 = ((_556 * (_546 - _541)) + _541);
                      } while (false);
                    } else {
                      _567 = _491;
                      _568 = _492;
                      _569 = _493;
                    }
                    do {
                      if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_724 > 0.0f) {
                        float _578 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_160.x * _43) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_160.z;
                        float _579 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_160.y * _44) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_160.w;
                        float _588 = dot(float4((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[0].x), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[1].x), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[2].x), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[3].x)), float4(_578, _579, 1.0f, 0.0f));
                        float _593 = dot(float4((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[0].y), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[1].y), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[2].y), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[3].y)), float4(_578, _579, 1.0f, 0.0f));
                        float _598 = dot(float4((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[0].z), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[1].z), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[2].z), (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_000[3].z)), float4(_578, _579, 1.0f, 0.0f));
                        float _619 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_724 * (exp2(log2(saturate(1.0f - ((((rsqrt(dot(float3(_588, _593, _598), float3(_588, _593, _598))) * _593) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_736) - g_prePostProcessingShaderConst_000.PostProcessingShaderConst_732) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_740))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_728) + -1.0f)) + 1.0f;
                        _624 = (_619 * _567);
                        _625 = (_619 * _568);
                        _626 = (_619 * _569);
                      } else {
                        _624 = _567;
                        _625 = _568;
                        _626 = _569;
                      }
                      uint4 _629 = t10.Load(0);
                      float _631 = asfloat(_629.x);
                      bool _640 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.x > 0.5f);
                      do {
                        if (!((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_512 & 4) == 0)) {
                          float _648 = max(((_631 * _624) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.z), 0.0f);
                          float _649 = max(((_631 * _625) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.z), 0.0f);
                          float _650 = max(((_631 * _626) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_320.z), 0.0f);
                          if ((bool)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 != 2) && ((bool)(!_640))) {
                            if (!(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_208.x == 0.0f)) {
                              _688 = ((((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.y * _648) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.z) / (((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.x + _648) * _648) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.y)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.x);
                              _689 = ((((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.y * _649) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.z) / (((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.x + _649) * _649) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.y)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.x);
                              _690 = ((((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.y * _650) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.z) / (((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.x + _650) * _650) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_176.y)) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_192.x);
                              _691 = _648;
                              _692 = _649;
                              _693 = _650;
                            } else {
                              _688 = _648;
                              _689 = _649;
                              _690 = _650;
                              _691 = _648;
                              _692 = _649;
                              _693 = _650;
                            }
                          } else {
                            _688 = _648;
                            _689 = _649;
                            _690 = _650;
                            _691 = _648;
                            _692 = _649;
                            _693 = _650;
                          }
                        } else {
                          _688 = _624;
                          _689 = _625;
                          _690 = _626;
                          _691 = _624;
                          _692 = _625;
                          _693 = _626;
                        }
                        bool _712 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 == 2);
                        do {
                          if (!_712) {
                            float _735 = select((_688 < 0.0031308000907301903f), (_688 * 12.920000076293945f), (((pow(_688, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                            float _736 = select((_689 < 0.0031308000907301903f), (_689 * 12.920000076293945f), (((pow(_689, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                            float _737 = select((_690 < 0.0031308000907301903f), (_690 * 12.920000076293945f), (((pow(_690, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                            if (_640) {
                              float _739 = _735 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688;
                              float _740 = _736 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688;
                              float _741 = _737 * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688;
                              float4 _778 = t7.SampleLevel(s1, float3(((saturate(((max(((pow(_739, 0.75f)) + -1.0f), 0.0f) + saturate(_739)) / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688) * 0.5f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z), ((saturate(((max(((pow(_740, 0.75f)) + -1.0f), 0.0f) + saturate(_740)) / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688) * 0.5f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z), ((saturate(((max(((pow(_741, 0.75f)) + -1.0f), 0.0f) + saturate(_741)) / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_688) * 0.5f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z)), 0.0f);
                              _783 = _778.x;
                              _784 = _778.y;
                              _785 = _778.z;
                            } else {
                              _783 = _735;
                              _784 = _736;
                              _785 = _737;
                            }
                          } else {
                            _783 = _688;
                            _784 = _689;
                            _785 = _690;
                          }
                          do {
                            if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684 > 0.0f) {
                              float4 _797 = t8.SampleLevel(s1, float3(((saturate(_783) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z), ((saturate(_784) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z), ((saturate(_785) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.y) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_432.z)), 0.0f);
                              _811 = (lerp(_783, _797.x, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684));
                              _812 = (lerp(_784, _797.y, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684));
                              _813 = (lerp(_785, _797.z, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_684));
                            } else {
                              _811 = _783;
                              _812 = _784;
                              _813 = _785;
                            }
                            bool _815 = ((uint)((uint)((int)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692) + -3u)) < (uint)2);
                            do {
                              if (_712 || _815) {
                                float _839 = select((_688 < 0.0031308000907301903f), (_688 * 12.920000076293945f), (((pow(_688, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                                float _840 = select((_689 < 0.0031308000907301903f), (_689 * 12.920000076293945f), (((pow(_689, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                                float _841 = select((_690 < 0.0031308000907301903f), (_690 * 12.920000076293945f), (((pow(_690, 0.4166666567325592f)) * 1.0549999475479126f) + -0.054999999701976776f));
                                float _842 = dot(float3(_839, _840, _841), float3(0.21250000596046448f, 0.715399980545044f, 0.07209999859333038f));
                                _856 = ((lerp(_839, _842, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.w)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.x);
                                _857 = ((lerp(_840, _842, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.w)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.y);
                                _858 = ((lerp(_841, _842, g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.w)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_496.z);
                              } else {
                                _856 = _691;
                                _857 = _692;
                                _858 = _693;
                              }
                              do {
                                if (!(_712 || ((bool)(!_815)))) {
                                  float _873 = (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_700 * (1.0f - (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_644 * 2.5f))) * exp2(log2(max(_811, max(_812, _813))) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_696);
                                  do {
                                    if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 == 4) {
                                      _883 = (saturate((((_44 * 0.25f) + _43) - float((int)(g_prePostProcessingShaderConst_000.PostProcessingShaderConst_704))) * 0.03999999910593033f) * _873);
                                    } else {
                                      _883 = _873;
                                    }
                                    float _884 = saturate(_883);
                                    _895 = ((_884 * (_856 - _811)) + _811);
                                    _896 = ((_884 * (_857 - _812)) + _812);
                                    _897 = ((_884 * (_858 - _813)) + _813);
                                  } while (false);
                                } else {
                                  _895 = select(_712, _856, _811);
                                  _896 = select(_712, _857, _812);
                                  _897 = select(_712, _858, _813);
                                }
                                  if (RENODX_TONE_MAP_TYPE != 0.f && g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 != 2 && !((uint)((int)g_prePostProcessingShaderConst_000.PostProcessingShaderConst_692 - 3) < 2u)) {
                                    float3 renodx_pre = RenoDXPrePost(float3(_624, _625, _626), _631, _640);
                                    _895 = renodx_pre.x;
                                    _896 = renodx_pre.y;
                                    _897 = renodx_pre.z;
                                  }
                                do {
                                  if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w > 0.0f) {
                                    float _904 = t3.SampleLevel(s0, float2(_50, _51), 0.0f);
                                    float _940 = (((float((uint)SV_DispatchThreadID.x) + 0.5f) * 2.0f) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_536.x) + -1.0f;
                                    float _943 = ((1.0f - (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_536.y * (float((uint)SV_DispatchThreadID.y) + 0.5f))) * 2.0f) + -1.0f;
                                    float _959 = mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[2].w), _904.x, mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[1].w), _943, (_940 * (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[0].w)))) + (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[3].w);
                                    float _969 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.x - (((mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[2].x), _904.x, mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[1].x), _943, (_940 * (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[0].x)))) + (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[3].x)) / _959) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_128.x);
                                    float _970 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.y - (((mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[2].y), _904.x, mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[1].y), _943, (_940 * (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[0].y)))) + (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[3].y)) / _959) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_128.y);
                                    float _971 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.z - (((mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[2].z), _904.x, mad((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[1].z), _943, (_940 * (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[0].z)))) + (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_064[3].z)) / _959) + g_prePostProcessingShaderConst_000.PostProcessingShaderConst_128.z);
                                    float _977 = sqrt(((_969 * _969) + (_970 * _970)) + (_971 * _971));
                                    float _978 = g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w - _977;
                                    float _980 = saturate(_978 * 2.0f);
                                    float _1007 = (saturate(exp2(log2(1.0f - (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_784)) * 6.0f) * 2.0f) * saturate(max(0.0f, ((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w * 2.0f) + -2.0f)) / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_784)) * max((saturate(saturate(_978 * 10.0f) - _980) * 10.0f), (saturate(_980 - saturate(((g_prePostProcessingShaderConst_000.PostProcessingShaderConst_144.w + -20.0f) - _977) * 20.0f)) * 1.5f));
                                    _1012 = (_1007 + _895);
                                    _1013 = (_1007 + _896);
                                    _1014 = (_1007 + _897);
                                  } else {
                                    _1012 = _895;
                                    _1013 = _896;
                                    _1014 = _897;
                                  }
                                  do {
                                    if (g_prePostProcessingShaderConst_000.PostProcessingShaderConst_644 > 0.0f) {
                                      float _1018 = saturate(dot(float3(_1012, _1013, _1014), float3(0.21250000596046448f, 0.715399980545044f, 0.07209999859333038f)));
                                      float _1026 = 1.0f - (saturate(exp2(log2(_1018) * (1.0f / g_prePostProcessingShaderConst_000.PostProcessingShaderConst_644)) * g_prePostProcessingShaderConst_000.PostProcessingShaderConst_644) / _1018);
                                      _1034 = max(0.0f, (_1026 * _1012));
                                      _1035 = max(0.0f, (_1026 * _1013));
                                      _1036 = max(0.0f, (_1026 * _1014));
                                    } else {
                                      _1034 = _1012;
                                      _1035 = _1013;
                                      _1036 = _1014;
                                    }
                                    u0[int2((uint)(SV_DispatchThreadID.x), (uint)(SV_DispatchThreadID.y))] = float4(min(_1034, 100.0f), min(_1035, 100.0f), min(_1036, 100.0f), 0.0f);
                                    return;
                                  } while (false);
                                } while (false);
                              } while (false);
                            } while (false);
                          } while (false);
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } while (false);
          } while (false);
        } else {
          _151 = _203;
          _152 = _204;
          _153 = _205;
          _154 = _206;
          _155 = _207;
          _156 = _208;
          _157 = _209;
        }
      }
      continue;
      break;
    }
    break;
  }
}

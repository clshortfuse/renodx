#include "./shared.h"
#include "../../shaders/tonemap/psychov/test35.hlsl"
// ---- Created with 3Dmigoto v1.3.16 on Sat Nov 21 11:53:50 2026
Texture2D<float4> t3 : register(t3);

Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s3_s : register(s3);

SamplerState s2_s : register(s2);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb1 : register(b1)
{
  float4 cb1[7];
}

cbuffer cb0 : register(b0)
{
  float4 cb0[17];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  float2 w1 : TEXCOORD1,
  float2 v2 : TEXCOORD2,
  float2 w2 : TEXCOORD3,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xyzw = float4(1,1,-1,0) * cb0[10].xyxy;
  r1.xyzw = -r0.xywy * cb0[11].xxxx + w2.xyxy;
  r2.xyzw = t2.Sample(s2_s, r1.xy).xyzw;
  r1.xyzw = t2.Sample(s2_s, r1.zw).xyzw;
  r1.xyz = r1.xyz * float3(2,2,2) + r2.xyz;
  r2.xy = -r0.zy * cb0[11].xx + w2.xy;
  r2.xyzw = t2.Sample(s2_s, r2.xy).xyzw;
  r1.xyz = r2.xyz + r1.xyz;
  r2.xyzw = r0.zwxw * cb0[11].xxxx + w2.xyxy;
  r3.xyzw = t2.Sample(s2_s, r2.xy).xyzw;
  r2.xyzw = t2.Sample(s2_s, r2.zw).xyzw;
  r1.xyz = r3.xyz * float3(2,2,2) + r1.xyz;
  r3.xyzw = t2.Sample(s2_s, w2.xy).xyzw;
  r1.xyz = r3.xyz * float3(4,4,4) + r1.xyz;
  r1.xyz = r2.xyz * float3(2,2,2) + r1.xyz;
  r2.xyzw = r0.zywy * cb0[11].xxxx + w2.xyxy;
  r0.xy = r0.xy * cb0[11].xx + w2.xy;
  r0.xyzw = t2.Sample(s2_s, r0.xy).xyzw;
  r3.xyzw = t2.Sample(s2_s, r2.xy).xyzw;
  r2.xyzw = t2.Sample(s2_s, r2.zw).xyzw;
  r1.xyz = r3.xyz + r1.xyz;
  r1.xyz = r2.xyz * float3(2,2,2) + r1.xyz;
  r0.xyz = r1.xyz + r0.xyz;
  r0.xyz = cb0[11].yyy * r0.xyz;
  r0.xyz = float3(0.0625,0.0625,0.0625) * r0.xyz;
  r1.xyzw = t0.Sample(s1_s, v1.xy).xyzw;
  r2.xyzw = t1.Sample(s0_s, w1.xy).xyzw;
  r1.xyz = r2.xyz * r1.xxx;
  r2.xyz = r1.xyz * float3(0.305306017,0.305306017,0.305306017) + float3(0.682171106,0.682171106,0.682171106);
  r2.xyz = r1.xyz * r2.xyz + float3(0.0125228781,0.0125228781,0.0125228781);
  r0.xyz = r1.xyz * r2.xyz + r0.xyz;
  r0.w = cb1[6].x / cb1[6].y;
  r0.w = -1 + r0.w;
  r0.w = cb0[16].w * r0.w + 1;
  r1.xy = -cb0[15].xy + v1.xy;
  r1.xy = cb0[16].xx * abs(r1.xy);
  r0.w = r1.x * r0.w;
  r1.y = log2(r1.y);
  r1.x = log2(r0.w);
  r1.xy = cb0[16].zz * r1.xy;
  r1.xy = exp2(r1.xy);
  r0.w = dot(r1.xy, r1.xy);
  r0.w = 1 + -r0.w;
  r0.w = max(0, r0.w);
  r0.w = log2(r0.w);
  r0.w = cb0[16].y * r0.w;
  r0.w = exp2(r0.w);
  r1.xyz = float3(1,1,1) + -cb0[14].xyz;
  r1.xyz = r0.www * r1.xyz + cb0[14].xyz;
  // CUSTOM: Fit linear scene color into the SDR LUT without clipping RGB channels independently.
  float3 custom_scene = r1.xyz * r0.xyz;
  bool custom_enabled = shader_injection.peak_white_nits > 0.f && shader_injection.preset_off == 0.f;
  if (custom_enabled && shader_injection.tone_map_type == 4.f && shader_injection.hue_clip > 0.f) {
    float3 custom_magnitude = abs(custom_scene);
    float3 custom_reference = renodx::tonemap::neutwo::PerChannel(custom_magnitude);
    float custom_min = renodx::math::Min(custom_reference);
    float custom_range = renodx::math::Max(custom_reference) - custom_min;
    if (custom_range > 0.f) {
      float3 custom_bent = lerp(custom_scene, renodx::math::CopySign(
          lerp(renodx::math::Min(custom_magnitude), renodx::math::Max(custom_magnitude),
               (custom_reference - custom_min) / custom_range), custom_scene), shader_injection.hue_clip);
      float custom_original_y = renodx::color::y::from::BT709(custom_scene);
      float custom_bent_y = renodx::color::y::from::BT709(custom_bent);
      if (custom_original_y > 0.f && custom_bent_y > 0.f) {
        custom_scene = custom_bent * (custom_original_y / custom_bent_y);
      }
    }
  }
  float custom_lut_scale = custom_enabled && shader_injection.tone_map_type != 0.f
      ? max(1.f, max(custom_scene.r, max(custom_scene.g, custom_scene.b))) : 1.f;
  r0.xyz = saturate(r1.xyz * r0.xyz);
  // CUSTOM: Vanilla retains the original clip, including when user grading is active.
  if (custom_enabled && shader_injection.tone_map_type != 0.f) {
    r0.xyz = saturate(custom_scene / custom_lut_scale);
  }
  r0.xyz = log2(r0.xyz);
  r0.xyz = float3(0.416666657,0.416666657,0.416666657) * r0.xyz;
  r0.xyz = exp2(r0.xyz);
  r0.xyz = r0.xyz * float3(1.05499995,1.05499995,1.05499995) + float3(-0.0549999997,-0.0549999997,-0.0549999997);
  r0.xyz = max(float3(0,0,0), r0.xyz);
  r1.xyz = cb0[13].zzz * r0.zxy;
  r0.w = floor(r1.x);
  r1.x = r0.z * cb0[13].z + -r0.w;
  r2.xy = float2(0.5,0.5) * cb0[13].xy;
  r2.yz = r1.yz * cb0[13].xy + r2.xy;
  r2.x = r0.w * cb0[13].y + r2.y;
  r3.x = cb0[13].y;
  r3.y = 0;
  r1.yz = r3.xy + r2.xz;
  r2.xyzw = t3.Sample(s3_s, r2.xz).xyzw;
  r3.xyzw = t3.Sample(s3_s, r1.yz).xyzw;
  r1.yzw = r3.xyz + -r2.xyz;
  r1.xyz = r1.xxx * r1.yzw + r2.xyz;
  r1.xyz = r1.xyz + -r0.xyz;
  o0.xyz = cb0[13].www * r1.xyz + r0.xyz;
  // CUSTOM: Restore scene headroom in linear light after applying the game grade.
  if (custom_enabled) {
    float3 custom_lut_sample = r0.xyz + r1.xyz;
    if (shader_injection.lut_sampling == 1.f) {
      custom_lut_sample = renodx::lut::SampleTetrahedral(t3, r0.xyz, (uint)cb0[13].z + 1u);
    }
    float custom_lut_weight = cb0[13].w * shader_injection.lut_strength;
    float3 custom_graded = renodx::color::srgb::DecodeSafe(lerp(r0.xyz, custom_lut_sample, custom_lut_weight));
    if (shader_injection.lut_scaling > 0.f && custom_lut_weight > 0.f) {
      renodx::lut::Config custom_lut = renodx::lut::config::Create();
      custom_lut.lut_sampler = s3_s;
      custom_lut.precompute = cb0[13].xyz;
      custom_lut.tetrahedral = shader_injection.lut_sampling == 1.f;
      float3 custom_black = renodx::lut::SampleColor(0.f, custom_lut, t3);
      float3 custom_gray = renodx::lut::SampleColor(renodx::color::srgb::Encode(0.18f), custom_lut, t3);
      float3 custom_white = renodx::lut::SampleColor(1.f, custom_lut, t3);
      float custom_gray_average = dot(custom_gray, float3(1.f / 3.f, 1.f / 3.f, 1.f / 3.f));
      if (custom_gray_average > 0.f && custom_gray_average < 1.f) {
        float3 custom_unclamped = renodx::lut::Unclamp(custom_lut_sample, custom_black, custom_gray, custom_white, r0.xyz);
        custom_graded = renodx::lut::RecolorUnclamped(custom_graded,
            renodx::color::srgb::DecodeSafe(lerp(r0.xyz, custom_unclamped, custom_lut_weight)), shader_injection.lut_scaling);
      }
    }
    custom_graded *= custom_lut_scale;
    if (shader_injection.tone_map_type == 4.f) {
      float custom_peak = max(1.f, RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS);
      if (RENODX_GAMMA_CORRECTION != 0.f) {
        custom_peak = renodx::color::correct::Gamma(custom_peak, true, RENODX_GAMMA_CORRECTION == 1.f ? 2.2f : 2.4f);
      }
      custom_graded = renodx::tonemap::psychov::psychotm_test35(
          custom_graded, custom_peak,
          RENODX_TONE_MAP_EXPOSURE, RENODX_TONE_MAP_HIGHLIGHTS,
          RENODX_TONE_MAP_SHADOWS, RENODX_TONE_MAP_CONTRAST, RENODX_TONE_MAP_SATURATION,
          1.f, 100.f, 1.f, 1.f, 0,
          shader_injection.psychov_cone_response, 0.18f, 0.18f,
          shader_injection.psychov_gamut_compression,
          RENODX_SWAP_CHAIN_OUTPUT_PRESET == renodx::draw::SWAP_CHAIN_OUTPUT_PRESET_SDR ? 0 : 1,
          1.f, shader_injection.psychov_compression,
          renodx::tonemap::psychov::PSYCHO35_SOURCE_BOUNDARY_NONE);
    } else {
      custom_graded = renodx::draw::ToneMapPass(custom_graded);
    }
    o0.xyz = renodx::color::srgb::EncodeSafe(custom_graded * shader_injection.diffuse_white_nits / max(shader_injection.graphics_white_nits, 1.f));
  }
  o0.w = 1;
  return;
}
// ---- Created with 3Dmigoto v1.3.16
#include "./shared.h"  // CUSTOM:

Texture2D<float4> t6 : register(t6);
Texture3D<float4> t5 : register(t5);
Texture3D<float4> t4 : register(t4);
Texture2D<float4> t3 : register(t3);
Texture2D<float4> t2 : register(t2);
Texture2D<float4> t1 : register(t1);
Texture2D<float4> t0 : register(t0);

SamplerState s6_s : register(s6);
SamplerState s5_s : register(s5);
SamplerState s4_s : register(s4);
SamplerState s3_s : register(s3);
SamplerState s2_s : register(s2);
SamplerState s1_s : register(s1);
SamplerState s0_s : register(s0);

cbuffer cb1 : register(b1)
{
  float4 cb1[8];
}

cbuffer cb0 : register(b0)
{
  float4 cb0[65];
}

// 3Dmigoto declarations
#define cmp -

void main(
  float4 v0 : SV_POSITION0,
  float2 v1 : TEXCOORD0,
  float2 w1 : TEXCOORD1,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3,r4,r5,r6;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xy = v1.xy * cb0[2].xy + cb0[2].zw;
  r0.xyzw = t0.Sample(s0_s, r0.xy).xyzw;
  r1.xy = w1.xy * cb0[45].xy + cb0[45].zw;
  r1.xyzw = t1.Sample(s3_s, r1.xy).xyzw;
  r1.w = 1 + -r1.w;
  r0.xyz = r0.xyz * r1.www + r1.xyz;
  r1.x = cmp(0 < cb0[34].z);
  if (r1.x != 0) {
    r1.x = cmp(cb0[35].z == -1.000000);
    if (r1.x != 0) {
      r1.x = 500 * cb0[34].z;
      r1.yz = float2(0.5,0.5) + -v1.xy;
      r1.w = dot(r1.yz, r1.yz);
      r1.w = sqrt(r1.w);
      r1.yz = r1.yz / r1.ww;
      r1.w = log2(r1.w);
      r1.x = r1.x * r1.w;
      r1.x = exp2(r1.x);
      r1.x = -cb0[35].x + r1.x;
      r1.x = max(0, r1.x);
      r1.xy = r1.yz * r1.xx + v1.xy;
      r2.z = dot(r0.xyz, float3(0.0396819152,0.45802179,0.00609653955));
      r2.xy = float2(5,5);
      r2.xyz = float3(0.441000015,0.156000003,5) * r2.xyz;
      r1.zw = float2(0.5,0.5) + -r1.xy;
      r2.w = dot(r1.zw, r1.zw);
      r2.w = rsqrt(r2.w);
      r1.zw = r2.ww * r1.zw;
      r2.xyz = cb0[3].xxx * r2.xyz;
      r3.xyzw = r1.zwzw * r2.xxyy + r1.xyxy;
      r3.xyzw = r3.xyzw * cb0[2].xyxy + cb0[2].zwzw;
      r4.xyzw = t0.Sample(s0_s, r3.xy).xyzw;
      r3.xyzw = t0.Sample(s0_s, r3.zw).xyzw;
      r1.xy = r1.zw * r2.zz + r1.xy;
      r1.xy = r1.xy * cb0[2].xy + cb0[2].zw;
      r1.xyzw = t0.Sample(s0_s, r1.xy).xyzw;
      r0.x = r4.x;
      r0.y = r3.y;
      r0.z = r1.z;
    } else {
      r1.x = cmp(0 < cb0[35].z);
      r1.y = r1.x ? v1.x : v1.y;
      r1.x = v1.x;
      r1.xy = float2(-0.5,-0.5) + r1.xy;
      r1.x = dot(r1.xy, r1.xy);
      r1.x = sqrt(r1.x);
      r1.y = cb0[35].y + -cb0[35].x;
      r1.x = -cb0[35].x + r1.x;
      r1.y = 1 / r1.y;
      r1.x = saturate(r1.x * r1.y);
      r1.y = r1.x * -2 + 3;
      r1.x = r1.x * r1.x;
      r1.x = r1.y * r1.x;
      r1.y = cb0[34].z * r1.x;
      r1.zw = cb0[34].zz * r1.xx + v1.xy;
      r1.zw = r1.zw * cb0[2].xy + cb0[2].zw;
      r2.xyzw = t0.Sample(s0_s, r1.zw).xyzw;
      r1.zw = -cb0[34].zz * r1.xx + v1.xy;
      r1.zw = r1.zw * cb0[2].xy + cb0[2].zw;
      r3.xyzw = t0.Sample(s0_s, r1.zw).xyzw;
      r1.y = -r1.y * 0.5 + 1;
      r3.x = r2.x;
      r3.y = r0.y;
      r1.yzw = r3.xyz * r1.yyy + -r0.xyz;
      r0.xyz = r1.xxx * r1.yzw + r0.xyz;
    }
  }
  r1.xy = cmp(float2(0,0) < cb0[63].yx);
  if (r1.x != 0) {
    r1.xz = w1.xy * cb0[64].xy + cb0[64].zw;
    r2.xyzw = t2.Sample(s6_s, r1.xz).xyzw;
    r1.x = dot(r0.xyz, float3(0.0396819152,0.45802179,0.00609653955));
    r1.x = r1.x * r1.x;
    r1.x = -r1.x * cb0[63].z + r2.x;
    r1.x = max(0, r1.x);
    r0.xyz = r1.xxx * -r0.xyz + r0.xyz;
  }
  r1.xz = cmp(float2(0,5) < cb0[6].xx);
  if (r1.x != 0) {
    r1.x = frac(cb1[0].y);
    // CUSTOM: DXBC reads v1.zwz, i.e. TEXCOORD1.xyx.
    r2.xyz = w1.xyx + r1.xxx;
    r1.x = 0.0450000018 * cb0[32].y;
    r3.xyz = float3(443.897491,397.297302,491.187103) * r2.zyz;
    r3.xyz = frac(r3.xyz);
    r4.xyz = float3(19.1900005,19.1900005,19.1900005) + r3.yzx;
    r1.w = dot(r3.xyz, r4.xyz);
    r3.xyz = r3.xyz + r1.www;
    r1.w = r3.x + r3.y;
    r1.w = r1.w * r3.z;
    r1.w = frac(r1.w);
    r3.xyzw = float4(0.593739986,0.593739986,0.100000001,0.100000001) + r2.zyzy;
    r4.xyz = float3(443.897491,397.297302,491.187103) * r3.xyx;
    r4.xyz = frac(r4.xyz);
    r5.xyz = float3(19.1900005,19.1900005,19.1900005) + r4.yzx;
    r2.w = dot(r4.xyz, r5.xyz);
    r4.xyz = r4.xyz + r2.www;
    r2.w = r4.x + r4.y;
    r2.w = r2.w * r4.z;
    r2.w = frac(r2.w);
    r1.w = r2.w + r1.w;
    r4.x = -0.5 + r1.w;
    r3.xyz = float3(443.897491,397.297302,491.187103) * r3.zwz;
    r3.xyz = frac(r3.xyz);
    r5.xyz = float3(19.1900005,19.1900005,19.1900005) + r3.yzx;
    r1.w = dot(r3.xyz, r5.xyz);
    r3.xyz = r3.xyz + r1.www;
    r1.w = r3.x + r3.y;
    r1.w = r1.w * r3.z;
    r1.w = frac(r1.w);
    r3.xyzw = float4(0.69374001,0.69374001,0.140000001,0.140000001) + r2.zyzy;
    r5.xyz = float3(443.897491,397.297302,491.187103) * r3.xyx;
    r5.xyz = frac(r5.xyz);
    r6.xyz = float3(19.1900005,19.1900005,19.1900005) + r5.yzx;
    r2.w = dot(r5.xyz, r6.xyz);
    r5.xyz = r5.xyz + r2.www;
    r2.w = r5.x + r5.y;
    r2.w = r2.w * r5.z;
    r2.w = frac(r2.w);
    r1.w = r2.w + r1.w;
    r4.y = -0.5 + r1.w;
    r3.xyz = float3(443.897491,397.297302,491.187103) * r3.zwz;
    r3.xyz = frac(r3.xyz);
    r5.xyz = float3(19.1900005,19.1900005,19.1900005) + r3.yzx;
    r1.w = dot(r3.xyz, r5.xyz);
    r3.xyz = r3.xyz + r1.www;
    r1.w = r3.x + r3.y;
    r1.w = r1.w * r3.z;
    r1.w = frac(r1.w);
    r2.xyz = float3(0.733739972,0.733739972,0.733739972) + r2.xyz;
    r2.xyz = float3(443.897491,397.297302,491.187103) * r2.xyz;
    r2.xyz = frac(r2.xyz);
    r3.xyz = float3(19.1900005,19.1900005,19.1900005) + r2.yzx;
    r2.w = dot(r2.xyz, r3.xyz);
    r2.xyz = r2.xyz + r2.www;
    r2.x = r2.x + r2.y;
    r2.x = r2.x * r2.z;
    r2.x = frac(r2.x);
    r1.w = r2.x + r1.w;
    r4.z = -0.5 + r1.w;
    r0.xyz = r4.xyz * r1.xxx + r0.xyz;
  }
  r1.x = cmp(0 < cb0[58].x);
  if (r1.x != 0) {
    r1.xw = w1.xy * cb0[5].xy + cb0[5].zw;
    r2.xyzw = t3.Sample(s1_s, r1.xw).xyzw;
    r1.xw = cb1[7].zx * r2.xx + cb1[7].wy;
    r1.xw = float2(1,1) / r1.xw;
    r1.x = -cb0[57].x + r1.x;
    r2.x = cb0[57].w + -cb0[57].x;
    r1.x = saturate(r1.x / r2.x);
    r1.x = log2(r1.x);
    r1.x = cb0[53].z * r1.x;
    r1.x = exp2(r1.x);
    r1.w = cmp(cb0[54].x < r1.w);
    r1.x = r1.w ? 0 : r1.x;
    r2.xyz = cb0[52].xyz + -r0.xyz;
    r0.xyz = r1.xxx * r2.xyz + r0.xyz;
  }

  // CUSTOM: Keep both LUTs and the stock saturation pass in their bounded domain.
  bool custom_enabled = RENODX_PEAK_WHITE_NITS > 0.f && shader_injection.preset_off == 0.f;
  float custom_sdr_scale = 1.f;
  if (custom_enabled && RENODX_TONE_MAP_TYPE == 4.f && shader_injection.hue_clip > 0.f) {
    float3 custom_magnitude = abs(r0.xyz);
    float3 custom_reference = renodx::tonemap::neutwo::PerChannel(custom_magnitude);
    float custom_min = renodx::math::Min(custom_reference);
    float custom_range = renodx::math::Max(custom_reference) - custom_min;
    if (custom_range > 0.f) {
      float3 custom_bent = lerp(r0.xyz, renodx::math::CopySign(
          lerp(renodx::math::Min(custom_magnitude), renodx::math::Max(custom_magnitude),
               (custom_reference - custom_min) / custom_range), r0.xyz), shader_injection.hue_clip);
      float custom_original_y = renodx::color::y::from::BT709(r0.xyz);
      float custom_bent_y = renodx::color::y::from::BT709(custom_bent);
      if (custom_original_y > 0.f && custom_bent_y > 0.f) {
        r0.xyz = custom_bent * (custom_original_y / custom_bent_y);
      }
    }
  }
  if (custom_enabled && RENODX_SWAP_CHAIN_OUTPUT_PRESET == renodx::draw::SWAP_CHAIN_OUTPUT_PRESET_HDR10 && RENODX_TONE_MAP_TYPE != 0.f) {
    r0.xyz = max(0.f, r0.xyz);
    custom_sdr_scale = renodx::tonemap::neutwo::ComputeMaxChannelScale(r0.xyz);
    r0.xyz *= custom_sdr_scale;
  }

  r1.x = cmp(0 < cb0[42].x);
  if (r1.x != 0) {
    r2.xyz = max(float3(0,0,0), r0.xyz);
    r2.xyz = r2.xyz / cb0[42].yyy;
    r1.x = -cb0[42].x * 0.5 + 1;
    r1.x = 1 / r1.x;
    r2.xyz = max(float3(9.99999994e-09,9.99999994e-09,9.99999994e-09), r2.xyz);
    r2.xyz = log2(r2.xyz);
    r2.xyz = r2.xyz * r1.xxx;
    r2.xyz = exp2(r2.xyz);
    r3.xyz = float3(1,1,1) + -r2.xyz;
    r4.xyz = r3.xyz * r3.xyz + cb0[42].zzz;
    r4.xyz = sqrt(r4.xyz);
    r3.xyz = -r4.xyz + r3.xyz;
    r2.xyz = r3.xyz * float3(0.5,0.5,0.5) + r2.xyz;
    r1.w = -26.5754242 * r1.x;
    r1.w = exp2(r1.w);
    r2.w = 1 + -r1.w;
    r3.x = r2.w * r2.w + cb0[42].z;
    r3.x = sqrt(r3.x);
    r2.w = -r3.x + r2.w;
    r1.w = r2.w * 0.5 + r1.w;
    r2.w = 1 / cb0[42].y;
    r2.w = max(9.99999994e-09, r2.w);
    r2.w = log2(r2.w);
    r1.x = r2.w * r1.x;
    r1.x = exp2(r1.x);
    r2.w = 1 + -r1.x;
    r3.x = r2.w * r2.w + cb0[42].z;
    r3.x = sqrt(r3.x);
    r2.w = -r3.x + r2.w;
    r1.x = r2.w * 0.5 + r1.x;
    r2.xyz = r2.xyz + -r1.www;
    r1.x = r1.x + -r1.w;
    r0.xyz = saturate(r2.xyz / r1.xxx);
  }
  r1.x = cmp(0 < cb0[28].y);
  if (r1.x != 0) {
    r1.xw = float2(-0.5,-0.5) + w1.xy;
    r1.x = dot(r1.xw, r1.xw);
    r1.x = sqrt(r1.x);
    r1.w = cb0[28].x + -cb0[27].w;
    r1.x = r1.x * cb0[28].y + -cb0[27].w;
    r1.w = 1 / r1.w;
    r1.x = saturate(r1.x * r1.w);
    r1.w = r1.x * -2 + 3;
    r1.x = r1.x * r1.x;
    r1.x = r1.w * r1.x;
    r2.xyz = cb0[29].xyz * r0.xyz;
    r3.xyz = -cb0[29].xyz * r0.xyz + r0.xyz;
    r0.xyz = r1.xxx * r3.xyz + r2.xyz;
  }
  r1.x = cmp(0 < cb0[41].x);
  if (r1.x != 0) {
    r2.xyz = log2(r0.xyz);
    r2.w = log2(r0.w);
    r2.xyzw = cb0[41].xxxx * r2.xyzw;
    r0.xyzw = exp2(r2.xyzw);
  }
  // CUSTOM: Prism addresses both cubes with gamma 2.0 and half-texel centering.
  [branch]
  if (custom_enabled
      && (shader_injection.lut_strength != 1.f || shader_injection.lut_scaling != 0.f || shader_injection.lut_sampling == 1.f)) {
    [unroll]
    for (int custom_lut_index = 0; custom_lut_index < 2; ++custom_lut_index) {
      float custom_weight = (custom_lut_index == 0 ? cb0[50].x : cb0[50].w) * shader_injection.lut_strength;
      if (custom_weight != 0.f && (custom_lut_index == 0 || cb0[50].w > 0.f)) {
        uint custom_lut_size = (uint)round(0.5f / cb0[49].w);
        float3 custom_input = sqrt(max(0.f, r0.xyz));
        float3 custom_samples[4];
        [unroll]
        for (int custom_sample_index = 0; custom_sample_index < 4; ++custom_sample_index) {
          if (custom_sample_index == 0 || shader_injection.lut_scaling != 0.f) {
            float3 custom_address = custom_sample_index == 0 ? custom_input
                : custom_sample_index == 1 ? 0.f : custom_sample_index == 2 ? sqrt(0.18f) : 1.f;
            if (shader_injection.lut_sampling == 1.f) {
              custom_samples[custom_sample_index] = custom_lut_index == 0
                  ? renodx::lut::SampleTetrahedral(t4, saturate(custom_address), custom_lut_size)
                  : renodx::lut::SampleTetrahedral(t5, saturate(custom_address), custom_lut_size);
            } else {
              custom_address = custom_address * cb0[49].z + cb0[49].w;
              custom_samples[custom_sample_index] = custom_lut_index == 0
                  ? t4.Sample(s4_s, custom_address).rgb
                  : t5.Sample(s5_s, custom_address).rgb;
            }
          } else {
            custom_samples[custom_sample_index] = 0.f;
          }
        }
        float3 custom_sample = custom_samples[0];
        float3 custom_graded = lerp(r0.xyz, custom_sample * custom_sample, custom_weight);
        if (shader_injection.lut_scaling != 0.f) {
          float custom_gray = (custom_samples[2].r + custom_samples[2].g + custom_samples[2].b) / 3.f;
          if (custom_gray > 0.f && custom_gray < 1.f) {
            float3 custom_unclamped = renodx::lut::Unclamp(custom_sample, custom_samples[1], custom_samples[2], custom_samples[3], custom_input);
            custom_graded = renodx::lut::RecolorUnclamped(custom_graded,
                lerp(r0.xyz, custom_unclamped * custom_unclamped, custom_weight), shader_injection.lut_scaling);
          }
        }
        r0.xyz = custom_graded;
      }
    }
  } else {
    r2.xyz = sqrt(r0.xyz);
    r2.xyz = r2.xyz * cb0[49].zzz + cb0[49].www;
    r2.xyzw = t4.Sample(s4_s, r2.xyz).xyzw;
    r2.xyz = r2.xyz * r2.xyz + -r0.xyz;
    r2.w = 0;
    r0.xyzw = cb0[50].xxxx * r2.xyzw + r0.xyzw;
    r1.x = cmp(0 < cb0[50].w);
    if (r1.x != 0) {
      r2.xyz = sqrt(r0.xyz);
      r2.xyz = r2.xyz * cb0[49].zzz + cb0[49].www;
      r2.xyzw = t5.Sample(s5_s, r2.xyz).xyzw;
      r2.xyz = r2.xyz * r2.xyz + -r0.xyz;
      r0.xyz = cb0[50].www * r2.xyz + r0.xyz;
    }
  }  // CUSTOM:
  if (r1.y != 0) {
    r0.xyz = saturate(r0.xyz);
    r1.x = dot(r0.xyz, float3(0.255800009,0.65109998,0.0930999964));
    r2.xyz = -r1.xxx + r0.xyz;
    r1.y = max(-1, cb0[63].x);
    r1.y = 1 + r1.y;
    r1.xyw = r2.xyz * r1.yyy + r1.xxx;
    r1.xyw = r1.xyw + -r0.xyz;
    r1.xyw = float3(1.44269502,1.44269502,1.44269502) * r1.xyw;
    r2.xyz = exp2(r1.xyw);
    r1.xyw = exp2(-r1.xyw);
    r3.xyz = r2.xyz + -r1.xyw;
    r1.xyw = r2.xyz + r1.xyw;
    r1.xyw = float3(1,1,1) / r1.xyw;
    r0.xyz = r3.xyz * r1.xyw + r0.xyz;
  }

  // CUSTOM: Restore the graded highlight range before the final scene tonemap.
  r0.xyz /= custom_sdr_scale;

  if (r1.z != 0) {
    r1.xy = asint(cb0[32].zw);
    r1.z = cb1[0].x + r1.y;
    r1.xy = w1.xy + r1.xz;
    r1.x = dot(r1.xy, float2(12.9898005,78.2330017));
    r1.x = sin(r1.x);
    r1.x = 43758.5469 * r1.x;
    r1.x = frac(r1.x);
    r1.yz = w1.xy + r1.xx;
    r1.yz = r1.yz * cb0[30].xy + cb0[30].zw;
    r2.xyzw = t6.Sample(s2_s, r1.yz).xyzw;
    r1.xyz = r2.xyz * r1.xxx;
    r2.xyz = cb0[32].xxx + r0.xyz;
    r2.xyz = min(cb0[32].yyy, r2.xyz);
    r0.xyz = r1.xyz * r2.xyz + r0.xyz;
  }
  o0.xyzw = r0.xyzw;
  return;
}

#ifndef RENODX_RE6_COLOR_GRADE_HLSLI_
#define RENODX_RE6_COLOR_GRADE_HLSLI_

#include "./shared.h"

bool UseSceneHDR() {
  return RENODX_TONE_MAP_TYPE > 0.5f
         && RENODX_DIFFUSE_WHITE_NITS > 0.f
         && RENODX_PEAK_WHITE_NITS > 0.f;
}

float GameHDRExposureRatio(float4 native_factors) {
  if (!UseSceneHDR() || native_factors.x <= 0.f || !isfinite(native_factors.x)) return 1.f;
  // Older addons contain the previous quarter-strength history. Only consume
  // history when the addon explicitly marks the new, native-exposure filter.
  if (RENODX_CAMERA_EXPOSURE_READY == 1.f
      && RENODX_CAMERA_EXPOSURE > 0.f && isfinite(RENODX_CAMERA_EXPOSURE)) {
    // x is the camera exposure. z also includes the game's brightness scale,
    // which must remain outside temporal filtering.
    return max(RENODX_CAMERA_EXPOSURE, RE6_MIN_CAMERA_EXPOSURE) / max(native_factors.x, 1.e-20f);
  }
  // Enforce the same floor live even before the addon filter is rebuilt.
  return max(native_factors.x, RE6_MIN_CAMERA_EXPOSURE) / max(native_factors.x, 1.e-20f);
}

float3 DecodeGameSRGB(float3 encoded) {
  return lerp(pow(max((encoded + 0.055f) * 0.947867274f, 0.f), 2.4f),
              encoded * 0.0773993805f, encoded <= 0.03928f);
}

float3 DecodeGameSRGBSafe(float3 encoded) {
  return sign(encoded) * DecodeGameSRGB(abs(encoded));
}

float3 EncodeGameSRGB(float3 color) {
  return lerp(1.055f * pow(max(color, 0.f), 1.f / 2.4f) - 0.055f,
              12.92f * color, color <= 0.003131f);
}

float3 CompressGameGamut(float3 linear_bt709) {
  if (all(linear_bt709 >= 0.f)) return linear_bt709;
  float luminance = renodx::color::y::from::BT709(linear_bt709);
  if (luminance <= 0.f) return 0.f;
  // Guard the zero boundary against floating-point error after compression.
  return max(renodx::color::correct::GamutCompress(linear_bt709, luminance), 0.f);
}

float3 QuantizeGameLut(float3 encoded) {
  return floor(saturate(encoded) * 255.f + 0.5f) / 255.f;
}

float3 SampleGameLut(sampler2D table, float3 address) {
  return float3(tex2D(table, address.xx).r,
                tex2D(table, address.yy).g,
                tex2D(table, address.zz).b);
}

float3 SampleGameLutAtMipZero(sampler2D table, float3 address) {
  return float3(tex2Dlod(table, float4(address.r, 0.5f, 0.f, 0.f)).r,
                tex2Dlod(table, float4(address.g, 0.5f, 0.f, 0.f)).g,
                tex2Dlod(table, float4(address.b, 0.5f, 0.f, 0.f)).b);
}

float GameLutTexelCoordinate(float index) {
  return (index + 0.5f) / 1024.f;
}

float3 SampleGameLutLinear(sampler2D table, float3 address) {
  // Keep the game's point sampler and interpolate decoded texels ourselves.
  float3 texel = saturate(address) * 1024.f - 0.5f;
  float3 first = floor(texel);
  float last = 1023.f;
  float3 a = (clamp(first, 0.f, last) + 0.5f) / 1024.f;
  float3 b = (clamp(first + 1.f, 0.f, last) + 0.5f) / 1024.f;
  float3 encoded_a = SampleGameLutAtMipZero(table, a);
  float3 encoded_b = SampleGameLutAtMipZero(table, b);
  // Match the native black floor, then fade to full-precision LUT interpolation.
  float3 black_weight = 1.f - smoothstep(0.5f / 1024.f, 4.5f / 1024.f, address);
  float3 graded = lerp(DecodeGameSRGB(encoded_a), DecodeGameSRGB(encoded_b), frac(texel));
  float3 native = DecodeGameSRGB(QuantizeGameLut(lerp(encoded_a, encoded_b, frac(texel))));
  return lerp(graded, native, black_weight);
}

float GameLutWhiteCoordinate(sampler2D table) {
  float last_index = 1023.f;
  float2 last = float2(GameLutTexelCoordinate(last_index), 0.5f);
  float3 edge = tex2Dlod(table, float4(last, 0.f, 0.f)).rgb;
  float previous_uv = GameLutTexelCoordinate(last_index - 1.f);
  float3 previous = tex2Dlod(table, float4(previous_uv, 0.5f, 0.f, 0.f)).rgb;
  // The nearest FP16 value below one can also be the encoded white plateau.
  if (!all(edge >= 0.99951171875f && edge <= 1.f) || !all(previous == edge)) return 1.f;

  // Some authored curves hit white before the end of the table. The table
  // builder maps a white knot to white in all three channels.
  float low = 0.f;
  float high = last_index;
  [unroll]
  for (int i = 0; i < 10; ++i) {
    float middle = floor((low + high) * 0.5f);
    float2 uv = float2(GameLutTexelCoordinate(middle), 0.5f);
    if (all(tex2Dlod(table, float4(uv, 0.f, 0.f)).rgb >= edge)) {
      high = middle;
    } else {
      low = middle + 1.f;
    }
  }
  return low > 0.f ? lerp(0.5f / 1024.f, 1023.5f / 1024.f, low / last_index) : 1.f;
}

float3 CompressGameBloomHalo(float3 bloom, float3 scene) {
  // Leave the scene grade and bloom independent. Softly limit extreme bloom
  // halos with a common RGB scale so emitters retain their tint.
  float maximum = max(bloom.r, max(bloom.g, bloom.b));
  float scene_maximum = max(scene.r, max(scene.g, scene.b));
  float knee = 0.15f + 0.15f * clamp(scene_maximum, 0.f, 2.f);
  float excess = max(maximum - knee, 0.f);
  const float headroom = 0.45f;
  float compressed = min(maximum, knee) + headroom * log(1.f + excess / headroom);
  return bloom * (compressed / max(maximum, 1.e-6f));
}

float3 ApplyGameTVNoise(
    float3 color,
    float2 noise_uv,
    sampler2D noise_map,
    sampler2D mask_map,
    float4 tv_power,
    float2 tv_uv_offset,
    float4 tv_scanline,
    float4 tv_hvsync) {
  float4 noise_coords = noise_uv.xyxy * tv_power.zwzw + tv_uv_offset.xyxy;
  float4 noise_a = tex2D(noise_map, noise_coords.xy);
  float4 noise_b = tex2D(noise_map, noise_coords.zw);
  float3 noise = (float3(noise_b.yz, noise_a.x) - 0.5f) * (1.f + tv_hvsync.z);

  float y = dot(color, float3(0.299f, 0.587f, 0.114f)) + tv_power.x * noise.z;
  float cb = dot(color.zxy, float3(0.5f, -0.169f, -0.331f)) + tv_power.y * noise.x;
  float cr = dot(color, float3(0.5f, -0.419f, -0.081f)) + tv_power.y * noise.y;
  float3 noisy = float3(
      y + 1.402f * cr,
      y - 0.344f * cb - 0.714f * cr,
      y + 1.772f * cb);

  float scanline = tex2D(mask_map, noise_uv * tv_scanline.z).x;
  return noisy * (1.f - (1.f - scanline) * tv_scanline.y);
}

float3 SampleGameHDRGrade(sampler2D table, float3 address, float white_coordinate) {
  // Reversible max-channel CInfinityRollOff LUT bridge anchored at 0.45 linear:
  // keeps shadows and midtones <= 0.45 linear 1:1 with vanilla LUT addressing,
  // rolls highlights into [0.45, white_coordinate) with one uniform RGB scale
  // to preserve highlight chromaticity, then undoes that scale directly.
  float peak = max(white_coordinate, 1.e-6f);
  float anchor = min(0.45f, peak * 0.5f);
  float max_channel = max(address.r, max(address.g, address.b));
  float scale = (max_channel > anchor)
      ? renodx::tonemap::CInfinityRollOff(max_channel, peak, anchor) / max_channel
      : 1.f;
  float3 graded_sdr = SampleGameLutLinear(table, address * scale);
  return max(renodx::math::DivideSafe(graded_sdr, scale, graded_sdr), 0.f);
}

float3 ApplyGameColorGrade(float3 color, float4x4 color_matrix, sampler2D table, float strength, bool hdr) {
  float3 address = mul(float4(color, 1.f), color_matrix).rgb;
  if (!hdr) {
    return lerp(color, DecodeGameSRGB(QuantizeGameLut(SampleGameLut(table, address))), strength);
  }

  strength *= saturate(RENODX_COLOR_GRADE_STRENGTH);
  if (strength <= 0.f) return color;

  float white_coordinate = min(GameLutWhiteCoordinate(table), 1023.5f / 1024.f);
  return lerp(color, SampleGameHDRGrade(table, CompressGameGamut(address), white_coordinate), strength);
}

float3 ApplyGameGammaColorGrade(
    float3 color,
    float4x4 color_matrix,
    float3 color_gamma,
    float strength,
    bool hdr) {
  float3 matrix_color = mul(float4(color, 1.f), color_matrix).rgb;
  if (!hdr) {
    float3 mixed = max(lerp(color, matrix_color, strength), 0.f);
    return pow(mixed, color_gamma);
  }

  float user_strength = saturate(RENODX_COLOR_GRADE_STRENGTH);
  if (user_strength <= 0.f) return color;

  float3 mixed = CompressGameGamut(lerp(color, matrix_color, strength * user_strength));
  float3 gamma = lerp(1.f.xxx, max(color_gamma, 1.e-6f), user_strength);
  // Match pow(x, gamma) across [0, 1] and continue with unit-boundary slope
  // above 1.0 so LUT-less HDR highlights neither explode nor crush.
  return pow(min(mixed, 1.f), gamma) + max(mixed - 1.f, 0.f) * gamma;
}

#endif

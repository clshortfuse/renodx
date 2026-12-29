#ifndef RENODX_RE5_COLOR_GRADE_HLSLI_
#define RENODX_RE5_COLOR_GRADE_HLSLI_

#include "./shared.h"

bool UseSceneHDR() {
  return RENODX_TONE_MAP_TYPE > 0.5f
         && RENODX_DIFFUSE_WHITE_NITS > 0.f
         && RENODX_PEAK_WHITE_NITS > 0.f;
}

float GameHDRExposureRatio(float native_exposure) {
  if (!UseSceneHDR() || native_exposure <= 1.e-4f || !isfinite(native_exposure)) return 1.f;
  if (RENODX_CAMERA_EXPOSURE_READY == 1.f
      && RENODX_CAMERA_EXPOSURE > 0.f && isfinite(RENODX_CAMERA_EXPOSURE)) {
    return RENODX_CAMERA_EXPOSURE / max(native_exposure, 1.e-20f);
  }
  return 1.f;
}

float3 DecodeGameSRGB(float3 encoded) {
  return lerp(
      pow(max((encoded + 0.055f) * 0.947867274f, 0.f), 2.4f),
      encoded * 0.0773993805f,
      encoded <= 0.03928f);
}

float3 DecodeGameSRGBSafe(float3 encoded) {
  return sign(encoded) * DecodeGameSRGB(abs(encoded));
}

float3 EncodeGameSRGB(float3 color) {
  return lerp(
      1.055f * pow(max(color, 0.f), 1.f / 2.4f) - 0.055f,
      12.92f * color,
      color <= 0.003131f);
}

float3 CompressGameGamut(float3 linear_bt709) {
  if (all(linear_bt709 >= 0.f)) return linear_bt709;
  float luminance = renodx::color::y::from::BT709(linear_bt709);
  if (luminance <= 0.f) return 0.f;
  return max(renodx::color::correct::GamutCompress(linear_bt709, luminance), 0.f);
}

float3 SampleGameLut256(sampler2D table, float3 address) {
  return float3(
      tex2D(table, float2(address.r, 0.f)).r,
      tex2D(table, float2(address.g, 0.f)).g,
      tex2D(table, float2(address.b, 0.f)).b);
}

float3 SampleGameLut256AtMipZero(sampler2D table, float3 address) {
  return float3(
      tex2Dlod(table, float4(address.r, 0.5f, 0.f, 0.f)).r,
      tex2Dlod(table, float4(address.g, 0.5f, 0.f, 0.f)).g,
      tex2Dlod(table, float4(address.b, 0.5f, 0.f, 0.f)).b);
}

float GameLut256TexelCoordinate(float index) {
  return (index + 0.5f) / 256.f;
}

float3 SampleGameLutLinear256(sampler2D table, float3 address) {
  float3 texel = saturate(address) * 256.f - 0.5f;
  float3 first = floor(texel);
  const float last = 255.f;
  float3 a = (clamp(first, 0.f, last) + 0.5f) / 256.f;
  float3 b = (clamp(first + 1.f, 0.f, last) + 0.5f) / 256.f;
  float3 encoded_a = SampleGameLut256AtMipZero(table, a);
  float3 encoded_b = SampleGameLut256AtMipZero(table, b);
  return lerp(DecodeGameSRGB(encoded_a), DecodeGameSRGB(encoded_b), frac(texel));
}

// RE5 builds the 256x1 LUT in three passes (independent R/G/B Hermite curves),
// and channels like blue can finish below 1.0 (e.g. 238/255). Detect any flat
// shoulder plateau per channel rather than assuming all channels hit 1.0.
float GameLutChannelWhiteCoordinate(sampler2D table, float3 channel_mask) {
  const float last_index = 255.f;
  float edge = dot(
      tex2Dlod(table, float4(GameLut256TexelCoordinate(last_index), 0.5f, 0.f, 0.f)).rgb,
      channel_mask);
  float previous = dot(
      tex2Dlod(table, float4(GameLut256TexelCoordinate(last_index - 1.f), 0.5f, 0.f, 0.f)).rgb,
      channel_mask);
  if (abs(edge - previous) > (0.5f / 255.f) || edge <= (2.f / 255.f)) {
    return 255.5f / 256.f;
  }

  float low = 0.f;
  float high = last_index;
  [unroll]
  for (int i = 0; i < 8; ++i) {
    float middle = floor((low + high) * 0.5f);
    float sample_value = dot(
        tex2Dlod(table, float4(GameLut256TexelCoordinate(middle), 0.5f, 0.f, 0.f)).rgb,
        channel_mask);
    if (sample_value >= edge - (0.5f / 255.f)) {
      high = middle;
    } else {
      low = middle + 1.f;
    }
  }
  return low > 0.f ? lerp(0.5f / 256.f, 255.5f / 256.f, low / last_index) : (255.5f / 256.f);
}

float3 GameLutWhiteCoordinates(sampler2D table) {
  return float3(
      GameLutChannelWhiteCoordinate(table, float3(1.f, 0.f, 0.f)),
      GameLutChannelWhiteCoordinate(table, float3(0.f, 1.f, 0.f)),
      GameLutChannelWhiteCoordinate(table, float3(0.f, 0.f, 1.f)));
}

float3 SampleGameHDRGrade(sampler2D table, float3 address_encoded, float3 white_coordinates) {
  // RE5's pipeline and 256x1 LUT operate in gamma-encoded space. Decode to linear,
  // compress into the LUT's non-plateau range with a single max-channel
  // CInfinityRollOff scale anchored at 0.45 linear, sample the LUT, and undo
  // that exact scale directly to reconstruct linear HDR highlights.
  float3 untonemapped = CompressGameGamut(DecodeGameSRGBSafe(address_encoded));
  float3 peak_linear = max(DecodeGameSRGB(white_coordinates), 1.e-6f);
  float peak = min(peak_linear.r, min(peak_linear.g, peak_linear.b));
  float anchor = min(0.45f, peak * 0.5f);
  float max_channel = max(untonemapped.r, max(untonemapped.g, untonemapped.b));
  float scale = (max_channel > anchor)
      ? renodx::tonemap::CInfinityRollOff(max_channel, peak, anchor) / max_channel
      : 1.f;
  float3 graded_sdr = SampleGameLutLinear256(table, EncodeGameSRGB(untonemapped * scale));
  return max(renodx::math::DivideSafe(graded_sdr, scale, graded_sdr), 0.f);
}

float3 ApplyGameColorGrade(float3 base_encoded, float3 address_encoded, sampler2D table, bool hdr) {
  if (!hdr) {
    return saturate(SampleGameLut256(table, address_encoded));
  }

  float3 base_linear = CompressGameGamut(DecodeGameSRGBSafe(base_encoded));
  float strength = saturate(RENODX_COLOR_GRADE_STRENGTH);
  if (strength <= 0.f) {
    return EncodeGameSRGB(base_linear);
  }

  float3 white_coordinates = GameLutWhiteCoordinates(table);
  float3 graded_linear = SampleGameHDRGrade(table, address_encoded, white_coordinates);
  return EncodeGameSRGB(CompressGameGamut(lerp(base_linear, graded_linear, strength)));
}

float3 ApplyGameDirectColorGrade(float3 base_encoded, float3 graded_encoded, bool hdr) {
  if (!hdr) {
    return saturate(graded_encoded);
  }

  float3 base_linear = CompressGameGamut(DecodeGameSRGBSafe(base_encoded));
  float strength = saturate(RENODX_COLOR_GRADE_STRENGTH);
  if (strength <= 0.f) {
    return EncodeGameSRGB(base_linear);
  }

  float3 graded_linear = CompressGameGamut(DecodeGameSRGBSafe(graded_encoded));
  return EncodeGameSRGB(CompressGameGamut(lerp(base_linear, graded_linear, strength)));
}

#endif

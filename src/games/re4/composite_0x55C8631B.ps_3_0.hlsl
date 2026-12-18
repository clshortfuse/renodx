// RE4 (2005) bloom composite: scene + 0.5 * bloom into the back buffer (no tone curve).
// Vanilla writes into an 8-bit target, so everything above 1.0 clips; with the scene shaders'
// colour saturates removed, the scene copy keeps lit values above 1 and they feed the HDR path here.
#include "./shared.h"

sampler2D s0 : register(s0);  // resolved scene copy
sampler2D s1 : register(s1);  // bloom

static const float3 kLumaWeights = float3(0.2126f, 0.7152f, 0.0722f);

float4 main(float2 uv: TEXCOORD0) : COLOR {
  float4 scene = tex2D(s0, uv);
  float3 color = scene.rgb + tex2D(s1, uv).rgb * 0.5f;  // gamma-encoded
  color = max(color, 0.f);

  float3 graded_sdr = saturate(color);
  float4 o;
  o.a = scene.a;

  // Decode as sRGB: the GammaCorrection setting (2.2 by default) converts to the 2.2 the display used.
  if (RENODX_TONE_MAP_TYPE == 0.f) {
    o.rgb = renodx::color::srgb::DecodeSafe(graded_sdr);
  } else {
    // Neutral HDR: the vanilla image below SDR white, and only what the 8-bit target clipped extended.
    float3 untonemapped = renodx::color::srgb::DecodeSafe(color);
    float3 vanilla_linear = renodx::color::srgb::DecodeSafe(graded_sdr);
    float y_hdr = dot(untonemapped, kLumaWeights);
    float y_sdr = dot(saturate(untonemapped), kLumaWeights);
    float peak = max(RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS, 1.001f);
    float y_out = y_hdr;
    if (y_hdr > 1.f) {
      // slope-1 shoulder from SDR white up to peak
      y_out = 1.f + (peak - 1.f) * (1.f - exp(-(y_hdr - 1.f) / (peak - 1.f)));
    }
    float ratio = y_sdr > 1e-6f ? max(y_out, y_sdr) / y_sdr : 1.f;
    o.rgb = vanilla_linear * ratio;
    o.rgb = renodx::color::grade::UserColorGrading(
        o.rgb, RENODX_TONE_MAP_EXPOSURE, RENODX_TONE_MAP_HIGHLIGHTS, RENODX_TONE_MAP_SHADOWS,
        RENODX_TONE_MAP_CONTRAST, RENODX_TONE_MAP_SATURATION);
  }
  o.rgb = renodx::draw::RenderIntermediatePass(o.rgb);
  return o;
}

// RE0 HD / REmake color grade (same shader in both games): colour matrix + 1024x1 per-channel curve, blended in by c5.w.
// Every post buffer stores sqrt(linear) (gamma 2.0); vanilla writes an 8-bit target, so values above 1 clip.
// HDR keeps the vanilla graded image below SDR white and extends only what the 8-bit target clipped.
#include "./shared.h"

sampler2D s0 : register(s0);  // scene (gamma 2.0 encoded)
sampler2D s1 : register(s1);  // 1024x1 curve (gamma 2.0 encoded)

float4 c1 : register(c1);
float4 c2 : register(c2);
float4 c3 : register(c3);
float4 c4 : register(c4);
float4 c5 : register(c5);

static const float3 kLumaWeights = float3(0.2126f, 0.7152f, 0.0722f);

float3 Grade(float3 lin) {
  float3 m = lin.r * c1.rgb + lin.g * c2.rgb + lin.b * c3.rgb + c4.rgb;
  float3 curve;
  curve.r = tex2D(s1, m.rr).r;
  curve.g = tex2D(s1, m.gg).g;
  curve.b = tex2D(s1, m.bb).b;
  curve *= curve;
  // past the curve's end (clamped lookup) continue linearly, so clipped light keeps its excess
  curve += max(m - 1.f, 0.f);
  return lerp(lin, curve, c5.w);
}

float4 main(float2 uv: TEXCOORD0) : COLOR {
  float4 scene = tex2D(s0, uv);
  float3 lin = max(scene.rgb, 0.f);
  lin *= lin;
  float3 graded = max(Grade(lin), 0.f);  // game linear (gamma 2.0 domain), unclipped
  float3 vanilla_encoded = saturate(sqrt(graded));  // what the 8-bit target stored

  float4 o;
  o.a = scene.a;
  // decode as sRGB: the GammaCorrection setting (2.2 by default) converts to the 2.2 the display used
  float3 vanilla_linear = renodx::color::srgb::DecodeSafe(vanilla_encoded);

#ifdef RE0_DEBUG_HEADROOM
  // red = values that the 8-bit target clipped (HDR material), grey = vanilla
  float y_dbg = dot(graded, kLumaWeights);
  o.rgb = y_dbg > 1.f ? float3(1.f, 0.f, 0.f) * saturate((y_dbg - 1.f) * 2.f + 0.3f) : vanilla_linear * 0.5f;
  o.rgb = renodx::draw::RenderIntermediatePass(o.rgb);
  return o;
#endif

  if (RENODX_TONE_MAP_TYPE == 0.f) {
    o.rgb = vanilla_linear;
  } else {
    float y_sdr = dot(vanilla_linear, kLumaWeights);
    float y_game_hdr = dot(graded, kLumaWeights);
    float y_game_sdr = dot(min(graded, 1.f), kLumaWeights);
    // excess the 8-bit target clipped, carried into display light (gamma 2.2 vs the game's 2.0)
    float y_hdr = y_game_sdr > 1e-6f ? y_sdr * pow(max(y_game_hdr / y_game_sdr, 1.f), 1.1f) : y_sdr;
    float peak = max(RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS, 1.001f);
    float y_out = y_hdr;
    if (y_hdr > 1.f) {
      // slope-1 shoulder from SDR white up to peak
      y_out = 1.f + (peak - 1.f) * (1.f - exp(-(y_hdr - 1.f) / (peak - 1.f)));
    }
    float ratio = y_sdr > 1e-6f ? max(y_out, y_sdr) / y_sdr : 1.f;
    o.rgb = vanilla_linear * ratio;
    // Highlight Color: the unclipped colour (in display light) at the same luminance. Below SDR white it is
    // the vanilla colour, so only clipped highlights change.
    float3 unclipped = renodx::color::srgb::DecodeSafe(sqrt(graded));
    float y_unclipped = dot(unclipped, kLumaWeights);
    if (RENODX_TONE_MAP_HUE_CORRECTION > 0.f && y_unclipped > 1e-6f) {
      o.rgb = lerp(o.rgb, unclipped * (dot(o.rgb, kLumaWeights) / y_unclipped), RENODX_TONE_MAP_HUE_CORRECTION);
    }
    o.rgb = renodx::color::grade::UserColorGrading(
        o.rgb, RENODX_TONE_MAP_EXPOSURE, RENODX_TONE_MAP_HIGHLIGHTS, RENODX_TONE_MAP_SHADOWS,
        RENODX_TONE_MAP_CONTRAST, RENODX_TONE_MAP_SATURATION);
  }
  o.rgb = renodx::draw::RenderIntermediatePass(o.rgb);
  return o;
}

float4 gXfLHDRDecodeFactor : register(c0);
sampler2D XfBaseSampler : register(s0);

float2 SampleExposureLog(float2 uv) {
  float3 sampled = tex2D(XfBaseSampler, uv).rgb;
  // On D3D9 ps_3_0 without /Gis, isfinite() is folded away; bounding against
  // FP16 max emits real comparisons that reject NaN and +/-INF.
  if (!all(abs(sampled) <= 65504.f)) return 0.f;
  // Bound metering to the native 8-bit UNORM [0, 1] encoded range without
  // clamping rendered scene HDR, preventing negative FP16 values from producing
  // NaN/-INF and preventing small extreme HDR highlights from crashing exposure.
  float3 color = saturate(sampled) * gXfLHDRDecodeFactor.x;
  float luminance = dot(color, float3(0.298999995f, 0.587000012f, 0.114f));
  if (!(luminance >= 0.f && luminance <= 65504.f)) return 0.f;
  return float2(log2(luminance + 1.e-5f) * 0.693147182f, 1.f);
}

float4 main(float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1) : COLOR0 {
  float2 measured = SampleExposureLog(uv0.zw) + SampleExposureLog(uv0.xy)
                    + SampleExposureLog(uv1.xy) + SampleExposureLog(uv1.zw);
  // 0xCCDE4F02 packs the 4-tap sum (not average) into a 24-bit fixed-point
  // RGBA8 layout consumed by 0x3F5386DB and 0xA383BB71. Rescale when any tap
  // was invalid, or emit log(1)=0 when no tap was valid.
  float sum = (measured.y > 0.f) ? (measured.x * (4.f / measured.y)) : 0.f;
  float scaled = sum * 0.0009765625f;
  float sign_value = (sum > 0.f) ? 1.f : ((sum < 0.f) ? -1.f : 0.f);
  float packed_a = (sign_value + 1.f) * 0.5f;

  float magnitude = min(abs(scaled), 255.999f / 256.f) * 256.f;
  float frac_high = frac(magnitude);
  float high_byte = magnitude - frac_high;
  float mid_scaled = frac_high * 256.f;
  float low_frac = frac(mid_scaled);
  float mid_byte = mid_scaled - low_frac;

  float4 packed = float4(
      mid_byte * 0.00392156886f,
      low_frac,
      high_byte * 0.00392156886f,
      packed_a);
  // The 480x270 target is upgraded to RGBA16F alongside bloom buffers of the
  // same resolution. Quantize to exact 8-bit UNORM steps so downstream
  // fixed-point unpacking in 0x3F5386DB and 0xA383BB71 matches native precision.
  return floor(saturate(packed) * 255.f + 0.5f) / 255.f;
}

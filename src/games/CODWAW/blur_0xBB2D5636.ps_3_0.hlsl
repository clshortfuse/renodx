// Call of Duty: World at War
// HDR-safe 12-tap separable filter / blur shader (0xBB2D5636).
// Preserves original tap positions, weights, and accumulation order while
// sanitizing NaNs/negatives for FP16 render targets.

sampler2D colorMapSampler : register(s0);

float4 filterTap[6] : register(c12);

struct PixelInput {
  float4 tap0 : TEXCOORD0;
  float4 tap1 : TEXCOORD1;
  float4 tap2 : TEXCOORD2;
  float4 tap3 : TEXCOORD3;
  float4 tap4 : TEXCOORD4;
  float4 tap5 : TEXCOORD5;
};

float SafeFinitePositive1(float value) {
  return (value == value) ? min(max(value, 0.0f), 65504.0f) : 0.0f;
}

float4 SafeFinitePositive4(float4 color) {
  return float4(
      SafeFinitePositive1(color.r),
      SafeFinitePositive1(color.g),
      SafeFinitePositive1(color.b),
      SafeFinitePositive1(color.a));
}

float SafeFilterWeight(float value) {
  return (value == value) ? clamp(value, -65504.0f, 65504.0f) : 0.0f;
}

float4 SamplePair(float4 coords) {
  float4 a = SafeFinitePositive4(tex2D(colorMapSampler, coords.xy));
  float4 b = SafeFinitePositive4(tex2D(colorMapSampler, coords.zw));
  return SafeFinitePositive4(a + b);
}

float4 main(PixelInput input) : COLOR0 {
  float4 result = SamplePair(input.tap1) * SafeFilterWeight(filterTap[1].w);
  result += SamplePair(input.tap0) * SafeFilterWeight(filterTap[0].w);
  result += SamplePair(input.tap2) * SafeFilterWeight(filterTap[2].w);
  result += SamplePair(input.tap3) * SafeFilterWeight(filterTap[3].w);
  result += SamplePair(input.tap4) * SafeFilterWeight(filterTap[4].w);
  result += SamplePair(input.tap5) * SafeFilterWeight(filterTap[5].w);
  return SafeFinitePositive4(result);
}

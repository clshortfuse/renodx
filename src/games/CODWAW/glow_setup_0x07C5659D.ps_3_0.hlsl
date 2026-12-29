// World at War bloom/glow prefilter & 4-tap downsample (original shader 0x07C5659D).
// Original UNORM targets clamped the amplified glow extract to [0, 1].
// With FP16 clones, HDR scene highlights multiplied by glowSetup.y and the
// quadratic tint term (colorTintDelta * lum + colorTintBase) explode past 100.0,
// turning the downstream Gaussian blur into a giant flat blob.
// Roll off each tap smoothly toward 1.0 while preserving RGB ratios and dim halos.

sampler2D colorMapSampler : register(s0);

float4 glowSetup      : register(c5);
float4 colorTintBase  : register(c6);
float4 colorTintDelta : register(c7);
float4 colorBias      : register(c8);

struct PixelInput {
  float2 texCoord0 : TEXCOORD0;
  float2 texCoord1 : TEXCOORD1;
  float2 texCoord2 : TEXCOORD2;
  float2 texCoord3 : TEXCOORD3;
};

static const float3 WAW_LUMINANCE = float3(0.298999995f, 0.587000012f, 0.114000000f);

float SafePositive1(float value) {
  return (value == value) ? min(max(value, 0.0f), 65504.0f) : 0.0f;
}

float3 SafePositive(float3 color) {
  return float3(SafePositive1(color.r), SafePositive1(color.g), SafePositive1(color.b));
}

float3 SoftCap(float3 color, float knee, float limit) {
  color = SafePositive(color);
  float peak = max(color.r, max(color.g, color.b));
  if (peak <= knee) return color;
  float range = max(limit - knee, 1e-6f);
  float excess = peak - knee;
  float mapped = knee + excess / (1.0f + excess / range);
  return color * (mapped / peak);
}

float3 SampleGlowTap(float2 uv) {
  float3 color = SafePositive(tex2D(colorMapSampler, uv).rgb);
  float lum = dot(color, WAW_LUMINANCE);
  float3 adjusted = color * colorBias.w + lum.xxx;
  float3 tint = colorTintDelta.rgb * saturate(lum) + colorTintBase.rgb;
  float weight = saturate(lum - glowSetup.x);
  float3 graded = adjusted * tint + colorBias.rgb;
  float3 extracted = graded * (weight * glowSetup.y);
  return SoftCap(extracted, 0.5f, 1.0f);
}

float4 main(PixelInput input) : COLOR0 {
  float3 sum = SampleGlowTap(input.texCoord1)
             + SampleGlowTap(input.texCoord0)
             + SampleGlowTap(input.texCoord2)
             + SampleGlowTap(input.texCoord3);
  float3 avg = sum * 0.25f;
  float avgLum = dot(avg, WAW_LUMINANCE);
  float3 result = lerp(avg, avgLum.xxx, glowSetup.w);
  return float4(SafePositive(result), 1.0f);
}

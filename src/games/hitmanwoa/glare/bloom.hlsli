#ifndef HITMANWOA_BLOOM_HLSLI
#define HITMANWOA_BLOOM_HLSLI

#include "../common.hlsli"

// Enhanced bloom (Bloom Type). Like a lens, every scene pixel scatters the same share of its light however bright it is, so bright
// things bloom only because they have more light. The bright pass averages that light, the game's glare passes spread it with the
// level's authored falloff (its pyramid weights add up to 1), and PostChainMerge takes it from each pixel, so bloom moves light
// instead of adding it. Only the level's tinted lens-flare ghosts and star streaks add light, as the game's do, to keep its hues.
// Nothing depends on the display. Shares are at Bloom Strength 100.

// The share of every pixel's light that scatters (veiling glare). A good modern lens scatters a few percent; 0.4 is a hazy lens, or
// rain and haze in front of it. Higher spreads more light and leaves highlights less sharp.
static const float BLOOM_SCATTER = 0.4f;
// Each lens-flare ghost adds its authored color times this of the light it comes from, so the level's tinted ghosts warm the screen
// as the game intends. Capped so all ghosts together never add more than their source's light.
static const float BLOOM_GHOST_SCALE = 2.f;
// A lens-flare ghost is an out-of-focus image of its source, so Enhanced averages each over a disc this share of the screen height
// in radius. Smaller keeps the source's shape, such as a sharp rectangle from a neon sign.
static const float BLOOM_GHOST_DEFOCUS = 0.125f;
static const uint BLOOM_GHOST_DEFOCUS_TAPS = 64u;
// Rows of the matrix that turns a direction by the golden angle, pi * (3 - sqrt(5)).
static const float4 GOLDEN_ANGLE_ROTATION = float4(-0.737368878f, -0.675490294f, 0.675490294f, -0.737368878f);

// The game's four lens-flare ghosts, mirrored through the center at these scales.
static const float4 GAME_GHOST_SCALES = float4(3.25f, 1.55f, 0.75f, 0.15f);

// The game's bright-pass fade toward the screen edges.
float ComputeBloomEdgeFade(float2 uv) {
  return 16.f * uv.x * (1.f - uv.x) * uv.y * (1.f - uv.y);
}

// The game's bright pass: four point taps a scene pixel apart, each losing the threshold in proportion to its brightness.
float3 ComputeVanillaBrightPass(Texture2D<float4> scene, SamplerState point_sampler, float2 uv, float2 tap_step, float threshold) {
  float2 tap_offsets[4] = { float2(0.f, 0.f), float2(0.f, tap_step.y), float2(tap_step.x, 0.f), tap_step };
  float3 sum = 0.f;
  [unroll]
  for (int i = 0; i < 4; ++i) {
    float3 tap = scene.SampleLevel(point_sampler, uv + tap_offsets[i], 0.f).rgb;
    sum += saturate(1.f - (threshold / (dot(tap, GAME_BT709_LUMINANCE) + 1e-6f))) * tap;
  }
  return sum / 4.f;
}

// The Enhanced bright pass: the light the scene pixels under one output pixel scatter, each faded as PostChainMerge fades it. Every
// scene pixel falls under exactly one output pixel, and dividing by the average block area keeps the total exact at any resolution.
float3 ComputeEnhancedBrightPass(Texture2D<float4> scene, uint2 output_pixel, uint2 output_size) {
  uint2 scene_size;
  scene.GetDimensions(scene_size.x, scene_size.y);
  float2 block_size = float2(scene_size) / float2(output_size);
  uint2 start = uint2(float2(output_pixel) * block_size);
  uint2 end = uint2(float2(output_pixel + 1u) * block_size);
  float3 sum = 0.f;
  [loop]
  for (uint y = start.y; y < end.y; ++y) {
    [loop]
    for (uint x = start.x; x < end.x; ++x) {
      sum += ComputeBloomEdgeFade((float2(x, y) + 0.5f) / float2(scene_size)) * scene.Load(int3(x, y, 0)).rgb;
    }
  }
  float3 average = (BLOOM_SCATTER / (block_size.x * block_size.y)) * sum;
  return select(isfinite(dot(average, 1.f)), average, 0.f);
}

// The Enhanced glare: the bloom plus its lens-flare ghosts, each read from the vignetted bloom over a defocus disc. A ghost scaled by s
// spreads its source over s^-2 the area, so s^2 keeps its light at its color times its source's. Levels author HDRBloomVignette's
// factor v up to 10 as a gain, so a ghost divides it back out where it exceeds 1.
float3 ComposeEnhancedGlare(Texture2D<float4> ghost_source, SamplerState linear_sampler, float2 uv, float3 bloom, float3 ghost_colors[4],
                            float4 thresholds, float attenuation) {
  float2 size;
  ghost_source.GetDimensions(size.x, size.y);
  float2 defocus_radius = BLOOM_GHOST_DEFOCUS * float2(size.y / size.x, 1.f);
  float3 total_color = ghost_colors[0] + ghost_colors[1] + ghost_colors[2] + ghost_colors[3];
  float reflectance_scale = BLOOM_GHOST_SCALE / max(1.f, BLOOM_GHOST_SCALE * max(total_color.r, max(total_color.g, total_color.b)));
  float3 glare = bloom;
  [unroll]
  for (int i = 0; i < 4; ++i) {
    [branch]
    if (any(ghost_colors[i] > 0.f)) {
      float2 center = 0.5f - ((uv - 0.5f) * GAME_GHOST_SCALES[i]);
      float3 ghost = 0.f;
      // Equal-area taps, each turned from the last by the golden angle (a Vogel disc).
      float2 direction = float2(1.f, 0.f);
      [loop]
      for (uint tap = 0u; tap < BLOOM_GHOST_DEFOCUS_TAPS; ++tap) {
        float2 source_uv = center + ((sqrt((float(tap) + 0.5f) / float(BLOOM_GHOST_DEFOCUS_TAPS)) * defocus_radius) * direction);
        ghost += max(ghost_source.SampleLevel(linear_sampler, source_uv, 0.f).rgb - thresholds[i], 0.f)
                 / max(attenuation - length((source_uv - 0.5f) * 2.f), 1.f);
        direction = float2(dot(direction, GOLDEN_ANGLE_ROTATION.xy), dot(direction, GOLDEN_ANGLE_ROTATION.zw));
      }
      glare += ((GAME_GHOST_SCALES[i] * GAME_GHOST_SCALES[i]) * reflectance_scale / float(BLOOM_GHOST_DEFOCUS_TAPS)) * ghost_colors[i] * ghost;
    }
  }
  return glare;
}

// A cubic B-spline read from four bilinear ones: smooth to the second derivative between texels, where bilinear creases, and its
// weights stay positive and add up to 1, so it moves no light.
float3 SampleBSpline(Texture2D<float4> source, SamplerState linear_sampler, float2 uv) {
  float2 size;
  source.GetDimensions(size.x, size.y);
  float2 texel = (uv * size) - 0.5f;
  float2 f = frac(texel);
  float2 w0 = (1.f - f) * (1.f - f) * (1.f - f) / 6.f;
  float2 w1 = (4.f + (f * f * ((3.f * f) - 6.f))) / 6.f;
  float2 w3 = f * f * f / 6.f;
  float2 g0 = w0 + w1;
  float2 low = ((texel - f) - 0.5f + (w1 / g0)) / size;
  float2 high = ((texel - f) + 1.5f + (w3 / (1.f - g0))) / size;
  return lerp(lerp(source.SampleLevel(linear_sampler, low, 0.f).rgb, source.SampleLevel(linear_sampler, float2(high.x, low.y), 0.f).rgb, 1.f - g0.x),
              lerp(source.SampleLevel(linear_sampler, float2(low.x, high.y), 0.f).rgb, source.SampleLevel(linear_sampler, high, 0.f).rgb, 1.f - g0.x),
              1.f - g0.y);
}

// The smallest per-channel sum of a streak pass's eight tap weights. Enhanced divides by it: an untinted pass keeps its light, and a
// tint the level authors in the weights adds light only in its channels, in the game's proportions.
float MinStarWeightSum(float4 weights[16]) {
  float3 sum = 0.f;
  [unroll]
  for (int i = 0; i < 8; ++i) {
    sum += weights[i].rgb;
  }
  return max(min(sum.r, min(sum.g, sum.b)), 1e-6f);
}

#endif  // HITMANWOA_BLOOM_HLSLI

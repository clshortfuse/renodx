#ifndef HITMANWOA_BLOOM_HLSLI
#define HITMANWOA_BLOOM_HLSLI

#include "../common.hlsli"

// Enhanced bloom (Bloom Type). Every scene pixel gives up a share of its light above the level's bright-pass threshold, and the
// game's glare passes spread BLOOM_GLOW_GAIN times that light with the level's falloff, tightened toward the light. PostChainMerge
// takes the given-up share from each pixel, so highlights pay for part of their glow while it still adds light, as Vanilla's does.
// Lens-flare ghosts add the level's tint. README.md gives the reason for each constant.
// Nothing depends on the display. Shares are at Bloom Strength 100.

// The share of a pixel's light above the threshold that PostChainMerge takes from it, so highlights pay for their glow. Higher
// leaves highlights less sharp.
static const float BLOOM_SCATTER = 0.4f;
// Enhanced eases the threshold in over this many thresholds above it, so bloom starts with no corner. Wider is softer and takes
// less from pixels just above the threshold.
static const float BLOOM_THRESHOLD_KNEE = 0.5f;
// The glow carries this times the light taken. 1 only moves light and looked much weaker than Vanilla; 2.5 comes close while
// highlights keep most of their light.
static const float BLOOM_GLOW_GAIN = 2.5f;
// Levels weight each wider blur level by a ratio over the one before it (1.48 on Chongqing). Enhanced raises that ratio to this
// power, so more of the glow stays close to the light, where it makes lights look brighter, and less spreads as haze. 1 keeps the
// level's falloff.
static const float BLOOM_FALLOFF_POWER = 0.5f;
// Each lens-flare ghost adds its authored color times this, enough to carry the level's tint, such as Miami's red corners. Capped
// so the ghosts' colors together never pass 1 in any channel.
static const float BLOOM_GHOST_SCALE = 0.7f;
// Ghosts level off toward this, as Vanilla's clamp at 1 does, so a very bright source can't cast a hard, solid ghost. Above 1, very
// bright sources keep a little more ghost than in Vanilla.
static const float BLOOM_GHOST_PEAK = 2.f;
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

// The game's bright-pass threshold: the share of a color it keeps, losing the threshold in proportion to the color's luminance.
float ComputeBrightPassShare(float3 color, float threshold) {
  return saturate(1.f - (threshold / (dot(color, GAME_BT709_LUMINANCE) + 1e-6f)));
}

// Enhanced's share: the game's formula times a C-infinity step from the threshold to BLOOM_THRESHOLD_KNEE thresholds above it. The
// step and all its derivatives are 0 at the threshold and its derivatives 0 at the top, so the share is smooth everywhere and still 0
// below the threshold.
float ComputeEnhancedBrightPassShare(float3 color, float threshold) {
  float threshold_ratio = renodx::color::y::from::BT709(color) / threshold;
  return saturate(1.f - rcp(threshold_ratio)) * CInfinityTransition((threshold_ratio - 1.f) / BLOOM_THRESHOLD_KNEE).x;
}

// The game's bright pass: four point taps a scene pixel apart.
float3 ComputeVanillaBrightPass(Texture2D<float4> scene, SamplerState point_sampler, float2 uv, float2 tap_step, float threshold) {
  float2 tap_offsets[4] = { float2(0.f, 0.f), float2(0.f, tap_step.y), float2(tap_step.x, 0.f), tap_step };
  float3 sum = 0.f;
  [unroll]
  for (int i = 0; i < 4; ++i) {
    float3 tap = scene.SampleLevel(point_sampler, uv + tap_offsets[i], 0.f).rgb;
    sum += ComputeBrightPassShare(tap, threshold) * tap;
  }
  return sum / 4.f;
}

// The Enhanced bright pass: the glow from the scene pixels under one output pixel, each thresholded and faded as PostChainMerge does.
// Every scene pixel falls under exactly one output pixel, and dividing by the average block area keeps the total exact at any
// resolution.
float3 ComputeEnhancedBrightPass(Texture2D<float4> scene, uint2 output_pixel, uint2 output_size, float threshold) {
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
      float3 color = scene.Load(int3(x, y, 0)).rgb;
      sum += (ComputeBloomEdgeFade((float2(x, y) + 0.5f) / float2(scene_size)) * ComputeEnhancedBrightPassShare(color, threshold)) * color;
    }
  }
  float3 average = ((BLOOM_SCATTER * BLOOM_GLOW_GAIN) / (block_size.x * block_size.y)) * sum;
  return select(isfinite(dot(average, 1.f)), average, 0.f);
}

// The Enhanced glare: the bloom plus its lens-flare ghosts, each read from the vignetted bloom over a defocus disc. Like Vanilla's,
// each ghost levels off, so its tint doesn't follow the scene's brightness, but smoothly (Neutwo) instead of with a clamp's corner.
float3 ComposeEnhancedGlare(Texture2D<float4> ghost_source, SamplerState linear_sampler, float2 uv, float3 bloom, float3 ghost_colors[4],
                            float4 thresholds) {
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
        ghost += renodx::tonemap::neutwo::PerChannel(max(ghost_source.SampleLevel(linear_sampler, source_uv, 0.f).rgb - thresholds[i], 0.f),
                                                     BLOOM_GHOST_PEAK);
        direction = float2(dot(direction, GOLDEN_ANGLE_ROTATION.xy), dot(direction, GOLDEN_ANGLE_ROTATION.zw));
      }
      glare += (reflectance_scale / float(BLOOM_GHOST_DEFOCUS_TAPS)) * ghost_colors[i] * ghost;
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

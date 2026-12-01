# Bloom (glare)

The game's shaders call bloom "glare". Bloom Type picks between two versions, and Bloom Strength (0 to 100) scales either one:

- **Vanilla** runs the game's math.
- **Enhanced** (the default) works like a lens. Each pixel gives up a share of its light, the game's passes spread that light out, and the final pass puts it back. Bloom then moves light around instead of adding it, while keeping each level's look as far as it can.

## The game's bloom passes

They run in this order once per frame. Most have a pixel and a compute version with the same math.

| Pass | Files | What it does |
|---|---|---|
| Bright pass | `BrightPass_CS`, `BrightPassDepth_CS` | Reads the scene at a quarter of its width and height and keeps what is above an adaptive threshold. Fades toward the screen edges and, in the depth version, with distance. |
| Downsamples | `Downsample_CS`, `Downsample_LDS_CS` | Halves the image six times with a 13-tap filter. |
| Upsamples | `Upsample_PS` | Goes back up five steps, adding each level. The level weights add up to 1 and set the falloff: how much of the glow stays near the light and how much spreads wide. |
| Vignette | `HDRBloomVignette_PS`, `_CS` | Scales the bloom by a radial factor before it feeds the lens-flare ghosts. |
| Ghosts | `HDRBloomLast_PS`, `_CS` | Adds four lens-flare ghosts: the bloom mirrored through the screen's center at scales 3.25, 1.55, 0.75 and 0.15, each tinted by a color the level sets. Each ghost is clamped at its color, so it shows as a flat tinted wash. |
| Star streaks | `HDRStar_PS`, `_CS` (`HDRStar_VS`) | Smears the glare along each ray in three passes. The last pass of each ray adds it to the streaks so far at the level's `fStarScale`. |
| Final pass | `../postchainmerge/PostChainMerge.hlsli` (`ApplyBloom`) | Adds the glare to the scene at `fGlareStrength`, before exposure and grading. |

Levels set the threshold, falloff, ghost colors and thresholds, ghost attenuation, star weights and `fStarScale`, and they differ a lot. Chongqing's threshold is about 0.1 and Sapienza's about 2.8; Miami sets its ghost attenuation to 10 and uses six star rays instead of four.

## How Enhanced works

The shared code is in `bloom.hlsli`.

1. **Every pixel scatters the same share of its light** (`ComputeEnhancedBrightPass`). Each scene pixel gives `BLOOM_SCATTER` (0.4) of its light, less toward the screen edges (the game's edge fade). The bright pass adds up every scene pixel under each of its output pixels, so at any resolution no pixel is skipped or counted twice.
2. **The game's passes spread it.** The downsamples and upsamples are unchanged. Their weights add up to 1, so they move light without adding or losing any, and the level's falloff shapes the glow.
3. **Ghosts are added** (`ComposeEnhancedGlare`). Each ghost adds `BLOOM_GHOST_SCALE` (2) times its color of the light it reads, times s^2, because a ghost scaled by s spreads its source over 1/s^2 the area. If a level sets the ghost attenuation above 1, that gain is divided back out, and if the colors add up past 1 in any channel, all ghosts are scaled down together. Each ghost is averaged over a 64-sample disc whose radius is 12.5% of the screen height (`BLOOM_GHOST_DEFOCUS`).
4. **Streaks keep their light** (`HDRStar_*`). The last pass of each ray leaves (1 - `fStarScale`) of the glare where it is and spreads the rest along the ray. Each pass is divided by the smallest of its three channel weight sums (`MinStarWeightSum`), so an untinted ray adds no light and a level's tint adds light only in its channels.
5. **The final pass takes back what was scattered** (`ApplyBloom`). Each pixel loses the share the bright pass took, times the bloom strength, and the glare is added. The glare is read with a cubic B-spline instead of bilinear filtering, which hides the creases of its 480x270 grid.

Measured in game, an Enhanced frame ends up within about 1% of the scene's light. The glare chain loses 7 to 13% of what it carries (most in blue), because its textures store 11- and 10-bit floats and streaks carry some light off screen; ghosts and tinted streaks add back about that much.

## Why it is built this way

**Move light, don't add it.** A lens spreads some of the light that reaches it into a glow but never makes the picture brighter overall. Vanilla's bloom adds 20 to 45% to a frame's light, so Enhanced can't match its brightness, least of all in dark scenes where Vanilla's ghosts wash over the whole screen. It matches Vanilla's shape and colors instead.

**No threshold.** A lens scatters the same share of dim and bright light. Bright things still bloom more because they have more light to give, and highlights stay sharp because most of their light stays put. Earlier versions with a threshold, a soft knee, an exposure-based aperture and a separate veil were removed, because each made scatter depend on brightness. Don't add a threshold back.

**0.4 is a hazy lens.** A clean lens scatters a few percent. 0.4 is more like rain or haze in front of it, which suits the game and keeps the glow visible.

**The level's falloff stays.** The artists tuned it per level.

**Ghosts add light, at twice their colors.** Most of Vanilla's warm or tinted look comes from its ghosts. Realistic ghosts, well under 1% of their source, lost that tint, and taking ghost light from its source made the center of the screen cooler than the scene. At 2, Enhanced's red-green shift came within a few thousandths of Vanilla's for about 1% more light. The cap stops levels with strong colors from adding more than the source's light.

**Ghosts are blurred.** A real ghost is an out-of-focus image of its source. Vanilla's clamp hides the shape, but Enhanced's ghosts follow their source, so a very bright neon sign left a sharp, solid rectangle. The disc keeps the ghost's light and color and turns it into a soft glow. Each sample's direction turns by the golden angle from the last, which avoids calling sin and cos.

**Streaks keep the level's tint.** Some levels weight a ray toward red. Dividing each channel by its own sum would remove that tint, and dividing by the largest would dim the ray; dividing by the smallest keeps the level's proportions.

**The edge fade stays.** Light scattered near the edges partly spreads off screen and is lost, so taking less there loses less. The final pass gives back the same faded share, so the balance holds.

## What Enhanced uses from the level

| Setting | Enhanced | Why |
|---|---|---|
| Bright-pass threshold | Ignored | It makes scatter depend on brightness. |
| Depth fade (`BrightPassDepth_CS`) | Ignored | A lens doesn't know distance. It also gives Vanilla part of its warmth on Sapienza, which Enhanced doesn't reproduce. |
| Level weights (falloff) | Used | The level's glow shape. |
| Ghost colors and thresholds | Used | The level's tint; the thresholds still keep dim sources from casting ghosts. |
| Ghost attenuation | Used without its gain | See step 3. |
| `fBloomScale` | Ignored | 1 on every level checked; scaling the bloom would break the balance. |
| Star weights, `fStarScale` | Used | Streak shape, tint and strength. |
| `fGlareStrength` | Used | Scales the glare and the share taken, together with Bloom Strength. |

## Tuning

| Constant | Default | Effect |
|---|---|---|
| `BLOOM_SCATTER` | 0.4 | Share of every pixel's light that scatters. Higher gives more glow and softer highlights. |
| `BLOOM_GHOST_SCALE` | 2 | Ghost strength against the level's colors. Higher gives a stronger tint and more added light. |
| `BLOOM_GHOST_DEFOCUS` | 0.125 | Ghost blur radius as a share of the screen height. Smaller keeps more of the source's shape. |
| `BLOOM_GHOST_DEFOCUS_TAPS` | 64 | Samples per ghost disc. Fewer can show the sample pattern on small bright lights. |

## Limits

- If a level ever skipped the bloom passes while its glare strength stayed above 0, Enhanced would still take the scattered share from the scene and give nothing back. Every level checked runs them and nothing suggests the game skips them, so there is no guard.
- VR uses one glare image for both eyes.

## Checking a change

- Vanilla: with Bloom Type at Vanilla, the shaders here and in postchainmerge must match the game's (see the [mod README](../README.md#shaders)).
- Enhanced: in game, compare against Vanilla on the same frame. Capture the glare texture the final pass reads and the scene, check the frame's total light against the scene without bloom, and look at bright lights for ghost shapes, streak color and highlight sharpness. Chongqing at night (neon signs), Miami (warm ghosts, six rays) and Sapienza by day (high threshold) cover most level settings.

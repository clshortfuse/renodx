# Bloom (glare)

The game's shaders call bloom "glare". Bloom Type picks between two versions, and Bloom Strength (0 to 100) scales either one:

- **Vanilla** runs the game's math.
- **Enhanced** (the default) is a middle ground between the game's authored look and a physically accurate lens that conserves light. Each pixel gives up a share of its light above the level's threshold, the game's passes spread a stronger glow from it, kept closer to the light, and the final pass adds that glow back. Highlights keep most of their light while their surroundings glow much as in Vanilla.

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

1. **Every pixel gives up a share of its light above the threshold** (`ComputeEnhancedBrightPass`). Each scene pixel keeps what the level's bright-pass threshold keeps (the game's formula, eased in by `ComputeEnhancedBrightPassShare`) and gives up `BLOOM_SCATTER` (0.4) of that, less toward the screen edges (the game's edge fade). The glow carries `BLOOM_GLOW_GAIN` (2.5) times that light. The bright pass adds up every scene pixel under each of its output pixels, so at any resolution no pixel is skipped or counted twice.
2. **The game's passes spread it, a little tighter** (`Upsample_PS`). The level weights each wider blur level by a ratio over the one before it. Enhanced raises that ratio to `BLOOM_FALLOFF_POWER` (0.5) and renormalizes, so the weights still add up to 1 and the glow keeps its total light, but more of it stays near the light. On Chongqing the widest level drops from 36% to 26% and the finest rises from 5% to 10%.
3. **Ghosts are added** (`ComposeEnhancedGlare`). As in Vanilla, each ghost reads the vignetted bloom above its threshold and levels off, here smoothly with Neutwo toward `BLOOM_GHOST_PEAK` (2) instead of with a clamp at 1: 0.89 at 1 above the threshold, 1.41 at 2. Each adds `BLOOM_GHOST_SCALE` (0.7) times that and its color, and if the colors add up past 1 in any channel, all ghosts are scaled down together. Each ghost is averaged over a 64-sample disc whose radius is 12.5% of the screen height (`BLOOM_GHOST_DEFOCUS`).
4. **Streaks keep their light** (`HDRStar_*`). The last pass of each ray leaves (1 - `fStarScale`) of the glare where it is and spreads the rest along the ray. Each pass is divided by the smallest of its three channel weight sums (`MinStarWeightSum`), so an untinted ray adds no light and a level's tint adds light only in its channels.
5. **The final pass takes the given-up share** (`ApplyBloom`). Each pixel loses its `BLOOM_SCATTER` share, times the bloom strength, and the glare is added. The glare is read with a cubic B-spline instead of bilinear filtering, which hides the creases of its 480x270 grid.

Measured in game on a Chongqing night street with the glow gain (before the falloff and ghost changes), the frame's mean output brightness is 0.117 without bloom, 0.183 with Vanilla and 0.159 with Enhanced. Where Vanilla brightens the frame by more than a quarter stop (80% of it), it adds a median 0.90 stop and Enhanced 0.68, while the brightest 1% of the scene loses 0.12 stop in Enhanced. The glare chain loses 7 to 13% of what it carries (most in blue), because its textures store 11- and 10-bit floats and streaks carry some light off screen.

## Why it is built this way

Enhanced was tuned by eye in game against Vanilla, then checked with captures. Each choice below says what was wanted and what the captures showed.

**Mostly energy-preserving.** A lens scatters light out of a highlight rather than adding light on top, so the highlight gives up some of its light to the glow around it. Vanilla adds its whole thresholded light on top, 20 to 45% of a frame's light. A strictly energy-preserving Enhanced, with the glow equal to the light taken, looked much weaker than Vanilla: on the Chongqing frame above, halos gained 0.31 stop against Vanilla's 0.90. Enhanced sits in between. It takes 0.4 of each pixel's light above the threshold and makes the glow 2.5 times that (`BLOOM_GLOW_GAIN`), so the glow comes close to Vanilla's while highlights keep most of their light. Taking a larger share instead dims highlights too much (a 0.7 share took 0.35 stop from the brightest 1%).

**Vanilla's threshold, eased in.** Without a threshold, every pixel scattered the same share, which spread a haze over dim parts of the frame that Vanilla keeps clear. With the level's threshold, only light above it blooms, as in Vanilla, and the final pass takes the same thresholded share from each pixel. The game's formula starts with a corner at the threshold, so Enhanced multiplies it by a C-infinity step over `BLOOM_THRESHOLD_KNEE` (0.5) thresholds above it: bloom fades in with no visible onset, nothing below the threshold blooms, and from 1.5 thresholds up the share is the game's.

**Concentrated glow over wide haze.** Glow kept close to a light gives it more punch and reads as a brighter light, while glow spread far only lifts the whole frame and washes it out. The artists tuned the falloff per level, so Enhanced keeps its shape and only bends it toward the light (`BLOOM_FALLOFF_POWER` 0.5). The glow within 30 pixels of the brightest objects gains about 0.07 stop, and the haze 30 to 300 pixels out loses about 0.05.

**Ghosts strong enough for the tint, but bounded.** Most of Vanilla's warm or tinted look comes from its ghosts, such as Miami's red corners. Realistic ghosts, well under 1% of their source, lost that tint, so Enhanced ghosts use the level's colors at `BLOOM_GHOST_SCALE` (0.7). Ghosts that grew with their source without limit went too far the other way: a very bright neon sign on Chongqing cast a solid blue rectangle, and a bright Miami scene turned corners far redder than Vanilla (glow red/green 9.1 against 3.9). Vanilla's ghosts, with Miami's vignette gain of 10, nearly always reach their clamp at 1, which makes a flat wash whose tint doesn't depend on the scene. Enhanced levels off the same way with Neutwo, which has no corner, toward `BLOOM_GHOST_PEAK` (2), so very bright sources keep a little more ghost than in Vanilla but can't run away. Tested with a similar roll-off on that bright Miami frame, the glow's red/green at 0.7 was 1.97, 4.33, 1.61 and 1.66 (bottom left, bottom right, center, whole frame) against Vanilla's 1.90, 3.94, 1.62 and 1.72.

**Ghosts are blurred.** A real ghost is an out-of-focus image of its source. Unblurred, a ghost keeps its source's outline, so a bright neon sign casts a sharp-edged rectangle. The disc keeps the ghost's light and color and turns it into a soft glow. Each sample's direction turns by the golden angle from the last, which avoids calling sin and cos.

**Streaks keep the level's tint.** Some levels weight a ray toward red. Dividing each channel by its own sum would remove that tint, and dividing by the largest would dim the ray; dividing by the smallest keeps the level's proportions.

**The edge fade stays.** Light scattered near the edges partly spreads off screen and is lost, so taking less there loses less. The final pass takes the same faded share.

## What Enhanced uses from the level

| Setting | Enhanced | Why |
|---|---|---|
| Bright-pass threshold | Used | Keeps dim parts of the frame from blooming, as in Vanilla. |
| Depth fade (`BrightPassDepth_CS`) | Ignored | A lens doesn't know distance. It also gives Vanilla part of its warmth on Sapienza, which Enhanced doesn't reproduce. |
| Level weights (falloff) | Used, tightened | The level's glow shape, with more of it near the light (step 2). |
| Ghost colors and thresholds | Used | The level's tint; the thresholds still keep dim sources from casting ghosts. |
| Ghost attenuation | Used | Its vignette gain sets how soon ghosts level off, as in Vanilla. |
| `fBloomScale` | Ignored | 1 on every level checked; `BLOOM_GLOW_GAIN` sets the glow instead. |
| Star weights, `fStarScale` | Used | Streak shape, tint and strength. |
| `fGlareStrength` | Used | Scales the glare and the share taken, together with Bloom Strength. |

## Tuning

| Constant | Default | Effect |
|---|---|---|
| `BLOOM_SCATTER` | 0.4 | Share of each pixel's light above the threshold that the final pass takes. Higher gives more glow and softer highlights. |
| `BLOOM_THRESHOLD_KNEE` | 0.5 | Width of the smooth fade-in above the threshold, in thresholds. Wider is softer and takes less from pixels just above it. |
| `BLOOM_GLOW_GAIN` | 2.5 | The glow's light against the light taken. Higher brightens halos and haze without dimming highlights; 1 only moves light. |
| `BLOOM_FALLOFF_POWER` | 0.5 | Power on the level's ratio between blur levels. Lower keeps more glow near the light; 1 keeps the level's falloff. |
| `BLOOM_GHOST_SCALE` | 0.7 | Ghost strength against the level's colors. Higher gives a stronger tint and more added light. |
| `BLOOM_GHOST_PEAK` | 2 | Where ghosts level off. Higher lets very bright sources cast stronger, more visible ghosts; 1 matches Vanilla's clamp. |
| `BLOOM_GHOST_DEFOCUS` | 0.125 | Ghost blur radius as a share of the screen height. Smaller keeps more of the source's shape. |
| `BLOOM_GHOST_DEFOCUS_TAPS` | 64 | Samples per ghost disc. Fewer can show the sample pattern on small bright lights. |

## Limits

- If a level ever skipped the bloom passes while its glare strength stayed above 0, Enhanced would still take the scattered share from the scene and give nothing back. Every level checked runs them and nothing suggests the game skips them, so there is no guard.
- VR uses one glare image for both eyes.

## Checking a change

- Vanilla: with Bloom Type at Vanilla, the shaders here and in postchainmerge must match the game's (see the [mod README](../README.md#shaders)).
- Enhanced: in game, compare against Vanilla on the same frame. Capture the glare texture the final pass reads and the scene, check the frame's total light against the scene without bloom, and look at bright lights for ghost shapes, streak color and highlight sharpness. Chongqing at night (neon signs), Miami (warm ghosts, six rays) and Sapienza by day (high threshold) cover most level settings.

# Bloom (glare)

HITMAN's bloom is called glare in the game's shaders. The mod offers two Bloom Types:

- **Vanilla** runs the game's math. Every decompiled shader in this folder compiles to the same DXIL dataflow as the original when Vanilla is selected, and that check must keep passing after any change.
- **Enhanced** (the default) treats bloom as light a lens scatters. Each pixel gives up a share of its light, the game's passes spread that light out, and the final merge puts it back. Bloom moves light around the screen instead of adding it, the way a real lens does, while keeping each level's authored look as far as that allows.

Bloom Strength (0 to 100) scales both types.

## The game's glare chain

The passes run in this order once per frame. Most have a pixel and a compute variant, with the same math.

| Pass | Files | What it does |
|---|---|---|
| Bright pass | `BrightPass_CS`, `BrightPassDepth_CS` | Reads the scene at a quarter of its width and height, keeps what is above an adaptive threshold, fades toward the screen edges (and, in the depth variant, with distance). |
| Downsamples | `Downsample_CS`, `Downsample_LDS_CS` | Six halvings with a 13-tap filter. |
| Upsamples | `Upsample_PS` | Five steps back up, adding each level. The level's weights add up to 1 and set its falloff (how much of the glow sits close to the light and how much spreads wide). |
| Vignette | `HDRBloomVignette_PS`, `_CS` | Scales the bloom by a radial factor that feeds the lens-flare ghosts. |
| Ghosts | `HDRBloomLast_PS`, `_CS` | Adds four lens-flare ghosts: the vignetted bloom mirrored through the center at scales 3.25, 1.55, 0.75 and 0.15, each tinted by a color the level authors. |
| Star streaks | `HDRStar_PS`, `_CS` (`HDRStar_VS`) | Three passes per ray smear the glare along each ray direction; the last pass of each ray adds it to the streaks so far at the level's `fStarScale`. |
| Merge | `../postchainmerge/PostChainMerge.hlsli` (`ApplyBloom`) | Adds the glare to the scene at `fGlareStrength` before exposure and grading. |

Levels set the threshold, falloff, ghost colors and thresholds, ghost attenuation, star weights and `fStarScale`. These differ a lot between levels: Chongqing's threshold is about 0.1 scene units and Sapienza's about 2.8, Miami authors its ghost attenuation as a gain of 10 and uses six star rays instead of four.

Vanilla adds light. Its glare is new light on top of the scene, so a frame with Vanilla bloom is 20 to 45% brighter on average than the same frame without it, and its ghosts clamp at their authored color, so they show as flat tinted washes.

## How Enhanced works

The shared code is in `bloom.hlsli`. Each step below names the pass that does it.

1. **Every pixel scatters the same share of its light** (`ComputeEnhancedBrightPass`). There is no threshold: every scene pixel gives `BLOOM_SCATTER` (0.4) of its light, faded toward the screen edges by the game's edge fade. The bright pass sums every scene pixel under each output pixel, so each one counts once at any resolution.
2. **The game's pyramid spreads it.** Downsamples and upsamples are unchanged. Their weights add up to 1, so they move light without creating or losing it, and the level's authored falloff shapes the glow.
3. **Ghosts are added** (`ComposeEnhancedGlare`). Each ghost adds `BLOOM_GHOST_SCALE` (2) times its authored color of the light it reads, scaled by s^2 because a ghost scaled by s spreads its source over 1/s^2 the area. Where a level authors the vignette factor above 1, the ghost divides it back out, and if a level's colors add up past 1 in any channel, all ghosts are scaled down together. Each ghost is averaged over a 64-tap disc (`BLOOM_GHOST_DEFOCUS`, 12.5% of the screen height in radius).
4. **Streaks keep their light** (`HDRStar_*`). The last pass of each ray takes `fStarScale` of the glare so far and spreads it along the ray, so every ray keeps (1 - fStarScale) of what is left and spreads the rest. Each pass is divided by its smallest per-channel weight sum (`MinStarWeightSum`): an untinted ray moves light without adding any, and a tint the level authors in the weights adds light only in its channels, in the game's proportions.
5. **The merge takes back what was scattered** (`ApplyBloom`). Each pixel loses `strength * BLOOM_SCATTER * edge fade` of its light, the same share the bright pass took, and the glare is added. The glare is read as a cubic B-spline instead of bilinear, so the glow is smooth to the second derivative and shows no creases at the 480x270 texel grid.

With the ghosts and tinted streaks included, an Enhanced frame ends up within about 1% of the light the scene had. Measured in game, the glare returns about 87 to 93% of the light taken (red and green higher, blue lower), because the glare textures are stored as 11- and 10-bit floats and streaks carry some light off screen. Ghosts and tinted streaks add back roughly that much.

## Why it is built this way

**Bloom should move light, not add it.** A lens scatters a fraction of the light that reaches it into a glow around bright things; it never makes the image brighter overall. Enhanced follows that and takes the light it spreads from the pixels it came from.

**No threshold.** Lens scatter is linear: a dim pixel scatters the same share of its light as a bright one. Bright things still bloom more because they have more light to give, and highlights stay sharp because most of their light stays where it is. Earlier versions with a threshold, a soft knee, an exposure-dependent aperture and a separate veil were all removed; each made scatter depend on brightness, which a lens does not do. Do not bring a threshold back into Enhanced.

**A share of 0.4 is a hazy lens.** A clean modern lens scatters a few percent. 0.4 is closer to rain or haze in front of the lens, which suits the game's look and keeps the glow visible. Higher values spread more light and soften highlights; lower values sharpen them and weaken the glow.

**Enhanced cannot match Vanilla's overall brightness.** Vanilla's glare adds 20 to 45% light. Any bloom that moves light instead tops out well below that, especially in dark scenes where Vanilla's ghosts wash the whole screen. Enhanced matches Vanilla's shape and hues instead of its brightness.

**The game's falloff is kept.** The per-level pyramid weights are what the artists tuned. They also conserve light, so Enhanced uses them as they are.

**Ghosts add light, at twice their authored colors.** Most of Vanilla's warm or tinted look comes from its ghosts. Physically correct ghosts (a fraction of a percent of their source) lost that tint completely, and ghosts taken from their source made the middle of the screen cooler than the scene. Adding ghosts at 2 brought Enhanced's hue shift to within a few thousandths of Vanilla's in red/green, at about 1% extra light. The cap keeps a level with strong colors from adding more than its source's light.

**Ghosts are defocused.** A real ghost is an out-of-focus image of its source. Vanilla hides the shape by clamping each ghost at its color, but Enhanced's ghosts scale with their source, so a very bright sign made a sharp, solid rectangle. Averaging each ghost over a disc keeps its light and tint and turns it into a soft glow. The disc's direction is turned by the golden angle each tap instead of calling sin and cos.

**Streaks keep the authored tint.** Some levels weight a ray's taps toward red. Dividing by the sum of each channel separately would cancel that tint, and dividing by the largest would dim the ray, so dividing by the smallest keeps the level's proportions and only adds light in the tinted channels.

**The edge fade is kept.** Light scattered near the edges partly spreads off screen and is lost. The fade takes less there, and the merge removes the same faded share, so the balance still holds.

## What Enhanced reads from the level

| Setting | Enhanced | Why |
|---|---|---|
| Bright-pass threshold, max percentage | Ignored | Brightness-dependent scatter is not physical (see above). |
| Depth fade (`BrightPassDepth_CS`) | Ignored | It stops distant scenery from blooming; a lens does not know distance. It also accounts for part of Vanilla's warmth on Sapienza, which Enhanced does not reproduce. |
| Pyramid weights (falloff) | Used | The authored glow shape; they conserve light. |
| Ghost colors, thresholds | Used | The authored tint; thresholds still stop ghosts from dim sources. |
| Ghost attenuation (vignette factor) | Used, gain removed | Levels that author it above 1 would otherwise multiply ghost light. |
| `fBloomScale` | Ignored | 1 on every level probed; scaling the bloom would break the light balance. |
| Star weights, `fStarScale` | Used | Streak shape, tint and strength. |
| `fGlareStrength` | Used | Multiplied with Bloom Strength in the merge, for both the glare and the share taken. |

## Tuning

| Constant | Default | Effect |
|---|---|---|
| `BLOOM_SCATTER` | 0.4 | Share of every pixel's light that scatters. Higher means more glow and softer highlights. |
| `BLOOM_GHOST_SCALE` | 2 | Ghost strength relative to the authored colors. Higher means stronger tint, at the cost of extra light. |
| `BLOOM_GHOST_DEFOCUS` | 0.125 | Ghost blur radius as a share of the screen height. Smaller keeps the source's shape. |
| `BLOOM_GHOST_DEFOCUS_TAPS` | 64 | Samples per ghost disc. Fewer can show the disc's pattern on small bright sources. |

## Limits and open questions

- If a level ever skipped the glare passes while leaving `fGlareStrength` above 0, Enhanced would still remove the scattered share from the scene and return nothing. Every level probed runs the glare passes, and no evidence was found that the game skips them, so there is no guard.
- `fBloomScale` other than 1 is ignored.
- VR shares one glare image for both eyes.
- The glare textures' 11- and 10-bit floats lose a few percent of the light over the chain; blue, with one fewer mantissa bit, loses more.

## Checking a change

- Vanilla: compile every shader in this folder and in `postchainmerge` with Bloom Type pinned to Vanilla and compare the DXIL dataflow with the game's originals; they must match.
- Enhanced: compare in game against Vanilla on the same frame. Capture the glare texture the merge reads and the scene from the frame right after it, check the frame's total light against the scene without bloom, and look at bright light sources for ghost shapes, streak tint and highlight sharpness. Chongqing at night (neon signs), Miami (warm ghosts, six rays) and Sapienza in daylight (high threshold) cover most of the level settings.

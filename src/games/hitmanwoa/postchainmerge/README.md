# PostChainMerge

PostChainMerge is the game's final scene pass. SharpenCAS runs after it, and HDR_Resolve encodes the result for the display.

All the code is in `PostChainMerge.hlsli`. Each shader file sets six defines and includes it; leaving one out is a compile error.

## Variants

The game's builds are named `PostChainMerge[H][C][SD]<0|1|2>` (compute shaders, with VR versions) and `MergePIP_<HDR|LDR><0|1|2>_PS` (picture in picture). The defines follow the name:

| Define | Name part | Meaning |
|---|---|---|
| `POSTCHAINMERGE_HDR` | `H` | HDR output. |
| `POSTCHAINMERGE_LUT_INPUT_GAMMA2` | no `C` | Reads the LUT with `sqrt(color)`, for the gamma 2 LUT builder. In HDR it also subtracts the LUT's black level. |
| `POSTCHAINMERGE_OVERLAY` | `SD` | Blends in a distorted, masked overlay image and tints it. |
| `POSTCHAINMERGE_TONEMAP` | the digit | The level's SDR curve: 0 linear, 1 Reinhard, 2 Hable. The game's HDR builds ignore it; the mod's HDR path uses it. |
| `POSTCHAINMERGE_VR` | VR builds | Works on a list of pixel groups, computes vignette and fade per eye, and writes a texture array. |
| `POSTCHAINMERGE_PIP` | `MergePIP` | Pixel shaders without bloom, vignette, grain or fade; alpha is a luminance. |

Two files start with `main_` on purpose: `main_s1-2_PostChainMergeH2` runs in HITMAN 1 and 2 levels and `main_s3_PostChainMergeHC2` in HITMAN 3 levels. No other build runs in normal play. Keep the prefixes.

## Steps

1. `SetupPixel` / `SetupVRPixel`: the pixel, where it reads the scene (with the game's lens distortion), and its vignette and vertical fade.
2. `SampleScene`: the scene in linear light.
3. `ApplyBloom`: adds the glare, scaled by `fGlareStrength` and Bloom Strength. See [glare](../glare/README.md).
4. `ApplyExposure`: the level's color tint and the adapted exposure.
5. The tone mapper below, which also adds vignette, film grain, the overlay and the vertical fade, and grades with the LUT.
6. `fFadeValue` fades the image to black.

## Tone mappers

The Tone Mapper setting applies to HDR output only. SDR output always runs the game's SDR chain (`ApplySDRPostChain`).

- **Vanilla** (`ApplyHDRPostChain`): the game's HDR chain. A fixed curve, the LUT read at a third of the color so values up to 3 fit, an inverse tone map by luminance that restores what the LUT cut off, the game's highlight compression and a PQ dither. The output is linear, with 1.0 at 80 nits.
- **RenoDX (Vanilla+)** and **RenoDX (Enhanced)** (`ApplyRenoDXPostChain`):
  - `ApplySDRTonemapExtended` uses the level's SDR curve up to mid gray. Above it, it blends the curve with its tangent line, so the shoulder keeps its shape and reaches the peak. The tone sliders (Highlights, Shadows, Contrast, Highlight Contrast, Shadow Contrast, Flare) apply first, around mid gray.
  - The LUT is read at the game's SDR color, which is what it was made for, and `UpgradeToneMapPerChannel` carries the grade over to HDR per channel.
  - LUT Scaling (`ApplyLUTScaling`) removes the lift the LUT adds to black. LUT Scaling Falloff sets, in stops, how fast that fades out above black.
  - LUT Strength mixes the finished grade with the ungraded color.
  - Saturation, Highlight Saturation and Dechroma work in BT.2020 and find highlights in the scene before tone mapping.
  - Enhanced does the tone map, the grade upgrade and the SDR EOTF emulation in custom primaries (`BT709_TO_CUSTOM_PRIMARIES_MAT` in `common.hlsli`). They are wider than BT.709, but the point is their tuning, which sets the hues and saturation the per-channel math produces. Vanilla+ does the same in BT.709.
- **SDR**: the game's SDR chain shown in HDR, to see how a level looks in SDR.

Every tone mapper but Vanilla then scales the image by Game Brightness over UI Brightness, multiplies it by 2.5, the scale the game draws its HDR UI at (`GAME_HDR_BRIGHTNESS_SCALE`), and clips each channel at the peak (`ComputeRenoDXOutputPeak`). HDR_Resolve divides the 2.5 back out.

## Other settings

- **LUT Sampling** (`SampleColorGradingLUT`): Enhanced reads the LUT with sRGB-encoded input and tetrahedral interpolation. See [colorcorrection](../colorcorrection/README.md).
- **Dither Strength**: scales the game's dither, 8-bit in SDR and PQ in the Vanilla HDR chain. The game always dithers at full strength; the mod defaults to 0, and the Off preset sets 100.

## Checking a change

With every setting at Vanilla, the shaders must match the game's (see the [mod README](../README.md#shaders)). The HDR builds match once the game's PQ decode is swapped in; it only adds an `abs` that changes nothing. In game, compare the tone mappers on the same frame, on a HITMAN 1 or 2 level and on a HITMAN 3 level.

Not yet checked in game: the picture-in-picture and VR builds.

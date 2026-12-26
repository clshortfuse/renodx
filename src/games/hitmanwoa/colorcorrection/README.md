# Color correction (LUT builders)

The game grades the image with a 3D LUT. Each frame it blends the level's grade into a 64x64 atlas: 16 tiles of 16x16, one per blue value, laid out by sRGB input. That blend isn't replaced. The AtlasToVolume shaders here turn the atlas into the 16x16x16 volume PostChainMerge reads. The volume is rebuilt every frame, so setting changes show on the next frame.

All the code is in `AtlasToVolume.hlsli`. Each shader file sets three defines and includes it.

## Builds

| File | Define | What it does |
|---|---|---|
| `AtlasToVolumeCS` | none | Copies each atlas cell and sRGB-encodes it. |
| `AtlasToVolumeInputGamma2CS` (two) | `ATLASTOVOLUME_INPUT_GAMMA2` | The gamma 2 LUT builder, used in HITMAN 1 and 2 levels with PostChainMerge builds without `C`, such as `H2`. Resamples the atlas for squared input, which PostChainMerge reads with `sqrt(color)`, and sRGB-encodes the result. |
| `AtlasToVolumeHDRCS` (two) | `ATLASTOVOLUME_HDR` | The linear LUT builder, used in HITMAN 3 levels with PostChainMerge builds with `C`, such as `HC2`. Despite its name it runs in SDR too. Resamples the atlas for linear input and keeps the result as is. |

`ATLASTOVOLUME_VR` marks the VR copies of the last two, which can also blend toward a neutral LUT (`fNeutralLUT`).

## LUT Sampling

**Vanilla** builds the volume as the game does. Resampling spaces the volume's 16 steps evenly in linear light (or its square root), which leaves few for the shadows, and PostChainMerge's trilinear reads pull grays off the LUT's gray axis.

**Enhanced** (the default) keeps the atlas's sRGB layout. The two resampling builders copy each cell instead, and PostChainMerge reads the volume with sRGB-encoded input and tetrahedral interpolation. The steps are then even in sRGB, which gives the shadows more of them, and grays stay on the LUT's grays. The gamma 2 builder also stops clamping its output at 1, so a grade above 1 survives.

The builders and PostChainMerge read the setting in the same frame, so they always agree.

## Checking a change

With LUT Sampling at Vanilla, the shaders must match the game's (see the [mod README](../README.md#shaders)); `EncodeSRGB` keeps the game's form of the sRGB curve for this. In game, compare both LUT Sampling choices on dark scenes and on grays, on a HITMAN 1 or 2 level and on a HITMAN 3 level.

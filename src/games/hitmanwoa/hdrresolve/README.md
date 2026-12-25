# HDR_Resolve

HDR_Resolve is the game's last pass. It takes the finished image, with the UI drawn on it, and encodes it for the display: PQ for HDR, a gamma curve for SDR.

All the code is in `HDR_Resolve.hlsli`. Each shader file sets three defines and includes it.

## Builds

| File | `HDR_RESOLVE_PC` | `HDR_RESOLVE_PQ` | `HDR_RESOLVE_VR` | Used for |
|---|---|---|---|---|
| `HDR_ResolvePC_PQ_PS` | 1 | 1 | 0 | HDR output in normal play |
| `HDR_ResolvePC_GammaAdjust_PS` | 1 | 0 | 0 | SDR output in normal play |
| `HDR_ResolvePQ_CS` (two) | 0 | 1 | 0 and 1 | HDR output with VR |
| `HDR_ResolveGamma22_CS` (two) | 0 | 0 | 0 and 1 | SDR output with VR |

## Vanilla

The Vanilla tone mapper runs the game's math:

- `HDR_ResolvePC_PQ_PS`: the game's gamma setting as a power, BT.709 to BT.2020, then PQ at the game's brightness.
- `HDR_ResolvePC_GammaAdjust_PS`: the game's gamma setting as a power.
- `HDR_ResolvePQ_CS`: PQ at the game's brightness, with a dither, without gamma or a BT.2020 conversion.
- `HDR_ResolveGamma22_CS`: the game's content-to-monitor matrix, an offset and a scale, then gamma 2.2.

## RenoDX

Every other tone mapper uses `ApplyRenoDXResolve`, which ignores the game's gamma and brightness settings in favor of the mod's.

- **PQ**: removes PostChainMerge's 2.5, applies SDR EOTF Emulation, converts to BT.2020 and encodes PQ with UI Brightness as paper white. Only negative BT.2020 values are clipped, so colors beyond BT.709 survive.
- **SDR pixel shader**: the game's SDR image is sRGB-encoded. Without emulation it is re-encoded so a 2.2 display shows the sRGB curve; with emulation it passes through unchanged.
- **SDR compute shader**: encodes the linear HDR image with sRGB (emulation) or 2.2.

**SDR EOTF Emulation** (2.2 by default): the game was graded on displays that decode its sRGB-encoded output with a 2.2 power, which gives deeper shadows. In HDR, emulation reproduces that look and Off uses the sRGB curve with brighter shadows. In SDR, 2.2 keeps that normal gamma 2.2 output and Off re-encodes for the sRGB curve with brighter shadows.

## Checking a change

With the Tone Mapper at Vanilla, the shaders must match the game's (see the [mod README](../README.md#shaders)). In game, check HDR and SDR output, and that UI Brightness sets the UI's white.

Not yet checked in game: the VR builds with RenoDX. Their PQ path converts to BT.2020, which the game's VR PQ build doesn't.

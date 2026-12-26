# SharpenCAS

SharpenCAS is the game's sharpening pass. It runs after PostChainMerge, and only when sharpening is on in the game's settings.

All the code is in `SharpenCAS.hlsli`. Each shader file sets two defines and includes it; the four files cover every combination.

| Define | Meaning |
|---|---|
| `SHARPENCAS_HDR_INPUT` | HDR input, which the game scales by 0.1 to fit CAS's 0 to 1 range and back by 10. Without it, the input is the sRGB-encoded SDR image, which the shader treats as gamma 2: it squares it, sharpens, and takes the square root. |
| `SHARPENCAS_VIGNETTE` | Sharpens less toward the screen edges, using the game's vignette sharpening power and strength. |

## Sharpening types

- **Vanilla** (`ApplyCAS`): the game's AMD FidelityFX CAS. Sharpening Strength scales its sharpness.
- **Lilium RCAS** (`ApplyLiliumRCAS`, the default): FSR 1's robust CAS on luminance, with a limiter that stops bright edges from overshooting. Sharpening Strength sets its sharpness from 0.5 to 1.

Both follow the game's vignette, and strength 0 leaves the image unchanged.

RCAS's limiter expects values from 0 to 1, so luminance is divided by the brightest value the tone mapper produces: the RenoDX peak (`ComputeRenoDXOutputPeak`), 10 with the Vanilla tone mapper (what the game's CAS assumes), or 1 in SDR. With a RenoDX tone mapper the result is also clipped at that peak, since the limiter only looks at neighboring pixels.

The game's CAS clips HDR input below 0 and above 10 when it scales it, which cuts bright highlights and colors beyond BT.709. RCAS doesn't, which is one reason it is the default.

## Checking a change

With Sharpening Type at Vanilla and Sharpening Strength at 100, the shaders must match the game's (see the [mod README](../README.md#shaders)). In game, turn on the game's sharpening and compare both types at a few strengths, on fine detail and on bright edges.

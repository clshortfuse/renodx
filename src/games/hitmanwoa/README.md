# HITMAN World of Assassination

RenoDX mod for HITMAN World of Assassination (HITMAN 3, D3D12). It fixes the game's HDR presentation and post-processing bottlenecks, adds tone mapping and grading for both HDR and SDR, and includes optional enhancements. The Off preset puts every setting that changes the look back to Vanilla.

## Fixes

- **HDR through DXGI and borderless fullscreen ([display](display/README.md)):** The game enables HDR via legacy NVAPI (`NvAPI_Disp_HdrColorControl`), which requires exclusive fullscreen, switches the monitor at the driver level, often leaves the wrong color space, and breaks HDR on Alt+Tab. The mod drives DXGI swapchain color spaces instead (leaving display HDR to Windows), runs exclusive fullscreen as a borderless window with tearing support, keeps HDR through Alt+Tab, and drops background input while unfocused.
- **HDR tone mapping and brightness ([postchainmerge](postchainmerge/README.md), [hdrresolve](hdrresolve/README.md)):** Native HDR replaces the game's SDR tone curve with a separate fixed curve, crushes highlights into the LUT and expands them back with a luminance inverse tone map, adds heavy PQ dithering, lacks separate peak/game/UI brightness controls, and ignores the gamma 2.2 display response the game was graded on. **RenoDX (Vanilla+)** rebuilds HDR from the game's SDR chain and LUT grade, adds separate **Peak** (auto-detected), **Game**, and **UI Brightness**, **SDR EOTF Emulation** (2.2 by default), and **Dither Strength**, plus an **SDR** reference mode. The same pipeline also runs in SDR output without the HDR brightness controls.
- **Sharpening highlight and gamut clipping ([sharpencas](sharpencas/README.md)):** The game's AMD CAS scales HDR input by 0.1 and clamps to `[0, 1]`, clipping highlights above 800 nits and colors beyond BT.709. **Lilium RCAS** sharpens on luminance relative to the output peak without clipping, and **Sharpening Strength** scales both RCAS and Vanilla CAS.

## Fix and enhancement

- **Enhanced LUT sampling ([colorcorrection](colorcorrection/README.md)):** The game resamples its 64×64 sRGB LUT atlas into a 16×16×16 volume spaced linearly (HITMAN 3) or by square root (HITMAN 1 and 2) and reads it with trilinear filtering. Linear sampling starves shadow bit depth—causing severe banding and color shifts such as a green cast in Dartmoor—while trilinear filtering pulls grays off neutral. Keeping the atlas's sRGB spacing (without clamping values above 1 in the gamma 2 builder) and sampling tetrahedrally fixes the precision loss, though the change is large enough to noticeably alter the image beyond reducing banding alone.

## Enhancements

- **RenoDX (Enhanced) and grading controls ([postchainmerge](postchainmerge/README.md)):** **Enhanced** runs the tone mapper, LUT upgrade, and SDR EOTF emulation in custom primaries tuned for more natural hues and saturation. Mid-gray-anchored tonal and saturation sliders adjust the image without breaking highlights, and **LUT Scaling** removes the raised gray black floor baked into many levels' LUTs while keeping their shadow tint.
- **Enhanced bloom ([glare](glare/README.md)):** Vanilla bloom adds its full thresholded glare on top of the scene, washing out the frame with wide haze and producing flat, sharp-edged clamped lens-flare ghosts. Enhanced scatters a share of bright pixels into a tighter, B-spline-filtered glow with smoothly rolled-off, defocused ghosts and tint-preserving star streaks.

## Folders

| Folder | What it covers |
|---|---|
| [display](display/README.md) | HDR through DXGI instead of NVAPI, borderless fullscreen that keeps HDR through Alt+Tab, background input. |
| [colorcorrection](colorcorrection/README.md) | The LUT builders, and LUT Sampling. |
| [glare](glare/README.md) | The bloom passes, and Enhanced bloom. |
| [postchainmerge](postchainmerge/README.md) | The final scene pass: bloom, exposure, tone mappers, grading, vignette and film grain. |
| [sharpencas](sharpencas/README.md) | The game's sharpening, and Lilium RCAS. |
| [hdrresolve](hdrresolve/README.md) | The final encode for the display, and SDR EOTF Emulation. |

Each frame, the LUT builders and the bloom passes run first, then PostChainMerge and SharpenCAS. HDR_Resolve runs last and encodes the image, with the UI on it, for the display.

`addon.cpp` holds the settings. `pipeline_layouts.hpp` keeps the mod's settings buffer out of the game's ray tracing root signatures, where adding it crashes the game. `common.hlsli` holds shader code that several folders share.

## Shaders

- Each shader file is named after the game's shader: `<Name>_<hash>.<target>.hlsl`. The names of passes, cbuffers, fields and textures are the game's too, taken from its executable and from older versions of its shader library.
- With a setting at Vanilla, the shaders it touches must compile to the same DXIL dataflow as the game's. Compile them with the compiler the game was built with, DXC 1.6 from Windows SDK 10.0.22621, and compare the two. Each folder's README says which settings to set to Vanilla.

## Building

```
cmake --build --preset ninja-x64-release --target hitmanwoa
```

This builds `build/Release/renodx-hitmanwoa.addon64`. Copy it next to `HITMAN3.exe` in the game's `Retail` folder.

## Checking a change

1. Compare the shaders you changed with the game's, as described above.
2. Start the game with HDR on, and also check with HDR off (SDR) and toggling HDR off and on in game. The Dubai benchmark loads a HITMAN 3 level and needs no input: `HITMAN3.exe -ao START_BENCHMARK true -ao BENCHMARK_SCENE_INDEX 1 -ao AUTO_QUIT_ENGINE 300`. HITMAN 1 and 2 levels use other shaders (`H2` and the gamma 2 LUT builder instead of `HC2` and the linear one), so also check one of those in play.
3. Do the in-game checks in the README of each folder you changed.

HDR on AMD GPUs isn't supported; see [display](display/README.md).

# HITMAN World of Assassination

RenoDX mod for HITMAN World of Assassination (HITMAN 3, D3D12). It keeps the game's HDR and SDR rendering, changes how HDR reaches the display, and adds tone mappers for both, grading controls, an Enhanced bloom, better LUT sampling and better sharpening. The Off preset puts every setting that changes the look back to Vanilla.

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

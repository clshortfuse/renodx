# SIGNALIS

RenoDX HDR addon for SIGNALIS (Unity D3D11).

## Features

- Native HDR10 (default) and scRGB output via swapchain proxy
- All-size RGBA16F render target upgrades for the 8-bit and 16-bit UNORM scene/CRT chains
- Tone mappers: PsychoV35 (default), Neutwo (RenoDRT), None, and Vanilla
- Color grading controls (Exposure, Highlights, Shadows, Contrast, Cone Response, Saturation, Output Color Space) and Neutral/Off presets
- Native effect controls: Chromatic Aberration, Vignette, Vignette Blur, Film Grain (Vanilla and Perceptual)

## Float-Pipeline Fixes

- **Mirrors, glass, and water**: Clamps destination alpha via an alpha-only `MIN` pre-pass before `One`/`DstAlpha` blends so additive ForwardAdd lights do not brighten reflections.
- **CRT / NTSC & grain**: Preserves over-range scene RGB through the grain overlay (`0x4EBF0EA3`) and CRT post-process (`0xADFFB914`), bounds CRT ghost-mask history (`0x847BDA71`), and clamps negative NTSC filter ringing (`0x1618B498`, `0x2328FE3C`, `0x377C0C39`, `0xD61403B9`, `0xEF0C93EF`, `0xF2A78431`).
- **UI & scene NaN/Inf guards**: Bounds premultiplied UI opacity (`0x44A59156`), saturates sprite dissolve burn outputs (`0x2A2A2E09`, `0x8263B14B`, `0xA75198CC`, `0xB172A2E7`, `0xC1650915`), clamps deferred lighting decode (`0x67F4D836`), zeroes scene NaNs at the damage vignette (`0xD937B2A2`), and preserves UNORM blending on the incinerator hatch glass (`0x7A4743CB`).

## How to Build

```powershell
cmake --preset clang-x64
cmake --build --preset clang-x64-debug --target signalis
```

Output: `build/Debug/renodx-signalis.addon64`.

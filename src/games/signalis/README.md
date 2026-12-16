# SIGNALIS

RenoDX HDR addon for SIGNALIS (Unity D3D11).

## Features

- Native HDR10 (default) and scRGB output via swapchain proxy
- All-size RGBA16F render target upgrades for the 8-bit and 16-bit UNORM scene/CRT chains
- Tone mappers: PsychoV35 (default), Neutwo (RenoDRT), None, and Vanilla
- Color grading controls (Exposure, Highlights, Shadows, Contrast, Cone Response, Saturation, Output Color Space) and Neutral/Off presets
- Native effect controls: Chromatic Aberration, Vignette, Vignette Blur, Film Grain (Vanilla and Perceptual)

## Float-Pipeline Fixes

- **Mirrors, water, fog & lasers**: Clamps destination alpha via an alpha-only `MIN` pre-pass before `One`/`DstAlpha` blends (`addon.cpp`), fixes shallow-edge negative alpha / foam subtraction / HDR refraction clipping across `StylizedWater/Desktop` (20 variants including `0x869D9ADF`, `0x70CB0FA0`, `0xB7E664B3`), and clamps negative lighting/remaps in `VertexFog` `FORWARDADD` (`0x33118F28`, `0x3597DAFB`, `0x5FBD39A0`, `0x9A12F4B2`, `0xEB395284`), `AimLaser` (`0x86C96C33`, `0xBBA1F746`), and `SFHologram` (`0x7733407E`).
- **CRT / VHS & post-FX**: Fixes integer noise blend dispatch (`asuint`) and divide-by-zero in `CRT/Postprocess` (`0xADFFB914`), highlight collapse / negative gamma `log2` in `Custom/CRT` (`0x8E75B055`), HDR `Screen` inversion in `postVHSPro_Forth` (`0x4A259592`), tape/YIQ/scanline HDR and NaN guards in `postVHSPro_First` (`0x00EEBAC8`, `0x8AA00D4C`, `0x2D7F02DD`), NTSC ringing/gamma guards in `postVHSPro_Second` (9 variants) and `0x847BDA71`, `Post FX/Ambient Occlusion` `GBuffer0` alpha / gamma `log2` (`0x2DA4BFE2`), `Post FX/Uber Shader` HDR/negative/NaN guards (`0x3C58524F`, `0xF3849591`, `0xABE3A771`, `0x969AC360`, `0x8C89A7D0`, `0x851392C2`), `Hidden/Vignetting` corner clamp (`0x35E7772D`), and HDR grain overlay (`0x4EBF0EA3`, `0x9954D6B3`, `0x0BF02D38`, `0xBBE32223`, `0x1B06B49D`).
- **UI, `BlendModes` & NaN/Inf guards**: Bounds premultiplied/overlay opacity across all `UI/Default` (`0x44A59156`, `0x5439FB55`, `0xE10626EA`, `0x12076A45`) and `UI_overlay` (`0xBAEF73EE`) variants, preserves HDR / clamps negatives in `BlendModes` (`0x010B75EF`, `0x367F1694`, `0xDBA80829`, `0x88A8E4AA`, `0xA4B9ABF3`, `0xF936D295`) and `Sprite Color Blend Dodge` (`0x8AC54FB1`, `0xF69F7152`), saturates sprite dissolve burn (`0x2A2A2E09`, `0x8263B14B`, `0xA75198CC`, `0xB172A2E7`, `0xC1650915`), clamps deferred lighting decode (`0x67F4D836`), preserves UNORM blending on the incinerator hatch glass (`0x7A4743CB`), and zeroes non-finite RGB/alpha at damage vignette (`0xD937B2A2`), `ChromaticAberration` (`0x4F67B14F`), `FastBloom` (`0x831FCA18`), and the final blit (`0x20133A8B`).

## How to Build

```powershell
cmake --preset clang-x64
cmake --build --preset clang-x64-debug --target signalis
```

Output: `build/Debug/renodx-signalis.addon64`.

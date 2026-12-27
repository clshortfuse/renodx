# No Rest for the Wicked

Experimental HDR10 integration by **Zima Blue**. Tested in single-player gameplay on Steam build 37081 (D3D12, x64).

## Setup

1. Enable HDR in Windows and in the game.
2. Install ReShade with full add-on support for `NoRestForTheWicked.exe` using DirectX 10/11/12.
3. Place `renodx-norestforthewicked.addon64` next to the executable. Disable other RenoDX add-ons for this game, including the Unity Engine add-on.
4. Open the RenoDX tab in ReShade (Home by default). Choose **Intermediate** to see the eight color grading controls. Compare tone mappers during gameplay, since the main menu skips the gameplay grading pass.

## Controls

| Preset | Shortcut | Tone mapper | Game white | UI white |
| --- | --- | --- | ---: | ---: |
| 1 · Default | Ctrl+F7 | RenoDRT | 203 nits | 203 nits |
| 2 · Dim room | Ctrl+F8 | RenoDRT | 155 nits | 100 nits |
| 3 · Original | Ctrl+F9 | Vanilla | Game | Game |

Ctrl+F10 temporarily bypasses the replacements. Press it again to return. Selecting a preset also clears the temporary bypass. Vanilla and Off use the original shaders.

Peak Brightness defaults to the output's reported peak when it falls within 300–4000 nits, with a 1000-nit fallback. Game Brightness and UI Brightness set reference whites. The 3D portrait can exceed UI white. UI Brightness also affects the main menu backdrop.

The default grade uses Exposure 1.00, Highlights, Shadows, Contrast, Saturation and Highlight Saturation at 50, and Blowout and Flare at 0. Advanced mode adds pre-LUT Highlight Protection. Start with Flare at zero to preserve shadow detail.

## Rendering path

- `0x3684855D` captures linear scene color after exposure and bloom, before the log LUT coordinates saturate. RenoDRT uses this signal with the game's LUT result as the grading reference. Peak normalization carries display light through the saturating sharpening pass.
- `0x2A1532F4` restores the paired scene in units of UI white before HUD blending. The menu also uses this shader without the scene pass, so unpaired calls retain the game's mapping.
- `0x2F7A16AA` scales the linear HDR10 composite before the game's gamut conversion and PQ encoding. This cancels the UI-white factor for the scene while scaling the HUD.

Pairing assumes the single ordered scene path observed in the capture. Other game builds, multiple views, other upscalers, live HDR mode changes and multiplayer are unverified.

## Build and verify

Build the `norestforthewicked` target with the `clang-x64-debug` preset. Check the three shader entries in `norestforthewicked.include/embed/shaders.h` and the generated 64-bit add-on.

In an HDR10 scene with bright reflections, shadows and visible HUD text, compare presets 1 and 3, then try the temporary bypass. Set Saturation to zero and check that the scene loses color while the HUD stays colored. Restore it and vary each remaining control separately. Finally, lower each reference white from 203 to 100 nits in isolation and check the other layer. Restore preset 1 defaults after testing.

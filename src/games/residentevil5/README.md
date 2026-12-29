# Resident Evil 5

## Installation

1. **Apply the 4GB / Large Address Aware (LAA) patch to `re5dx9.exe` (Required):**
   - Resident Evil 5 is a 32-bit (`x86`) executable limited to 2 GB of virtual address
     space by default. Upgrading render targets to 16-bit float (`RGBA16F`) plus the
     D3D12 HDR display proxy increases virtual memory usage and can crash unpatched
     installations (`0xE06D7363` / out-of-memory).
   - Patch `re5dx9.exe` with NTCore's **4GB Patch** (or **Large Address Aware**).
2. **Install ReShade (with full add-on support, Direct3D 9):**
   - Run the ReShade installer (**full add-on support** build), select `re5dx9.exe`,
     and choose **Direct3D 9** (`d3d9.dll`).
3. **Install the RenoDX add-on:**
   - Copy `renodx-residentevil5.addon32` into your Resident Evil 5 folder next to
     `re5dx9.exe` and `d3d9.dll`.
4. **Disable ReShade's D3D9 source overlay (`ReShade.ini`):**
   - Open `ReShade.ini` in the game folder and add `Disable=1` under `[GENERAL]`.
   - The D3D12 display proxy creates a separate active ReShade runtime (`ReShade2.ini`)
     for HDR output and the RenoDX overlay.
5. **Recommended In-Game & Windows Settings:**
   - **Windows HDR:** Enable HDR in Windows Display Settings before launching the game.
   - **Display Mode — Windowed (`FullScreen=OFF`) + RenoDX Windowed Borderless:**
     Run the game in **Windowed mode** (significantly more stable with D3D9->D3D12
     device proxy resets and Alt-Tab than exclusive fullscreen), then enable
     **Display Output -> Windowed Borderless** in the RenoDX overlay to fill your
     screen borderlessly.
   - **Anti-Aliasing (`MSAA=NONE`):** Turn in-game Anti-Aliasing **Off / None** so
     the main D3D9 scene render-target surface (`samples == 1`) upgrades directly to
     `RGBA16F`.
6. **Overlays, FPS Limiters & Mod Compatibility:**
   - Disable conflicting third-party overlays (Steam Overlay, RTSS overlay, etc.) if
     the D3D12 display proxy fails to initialize or flickers.
   - Avoid external FPS limiters that hook both D3D9 and D3D12 `Present` calls
     (prefer the game's framerate setting, GPU driver limiter, or a D3D12-only limiter).
   - **RE5 QOL Mod (`dinput8.dll` + `plugins/QOL.dll`):** Compatible. Leave
     `RemoveFilter=0` in `plugins/QOL.ini` if you want to control the green/yellow
     color grade live with RenoDX's **Scene Grading** slider (0%–100%).

## Building from Source

Build the `residentevil5` target with the `clang-x86-release` build preset
(configure with `clang-x86` if needed) while `re5dx9.exe` is closed. Install
the generated `build32/Release/renodx-residentevil5.addon32` beside `d3d9.dll`
in the Resident Evil 5 install folder and launch the game.

## Architecture (ported from `residentevil6` for MT Framework 1.4)

- **HDR output (D3D12 device proxy):** Floating-point linear scRGB display proxy
  (`RENODX_MODS_SWAPCHAIN_VERSION 2`, `RequireOutputDevice(d3d9, d3d12, true)`,
  `set_color_space = false`, `b13`/`space50` root constants) with BT.709
  primaries, mirroring `residentevil6`.
- **Direct FP16 render targets:** Eligible single-sample GPU color `texture_2d`
  and `surface` render targets upgrade directly to `r16g16b16a16_float`, while
  keeping the `256x1` 1D LUT (`0x312250E0`) and `<= 64x64` fixed-point
  auto-exposure reduction targets in native 8-bit UNORM.
- **Shader injection registers:** `c200–c209` (`constant_buffer_offset = 200 * 4`)
  on `ps_3_0`, clearing RE5's maximum game pixel constant register (`c79` across
  `shader.arc`).
- **Tone mapping & color grading:** `0x02F0C447` (Matrix + `256x1` LUT),
  `0x6D8A3AB1` (`256x1` LUT), `0x7AF990B5` (ToneCurve LUT), `0xA4BB9B62` /
  `0xC0D64D03` (Matrix-only), `0x39222567` (Matrix + Gamma), and `0xB6096A2A`
  (Levels + Gamma) bridge RE5's gamma-domain color grading into linear HDR using
  a reversible max-channel `CInfinityRollOff` scale with per-channel plateau
  detection. RenoDRT (Neutwo), PsychoV35, PrismTM (v1.1.1), and Vanilla are
  supported.
- **Auto exposure & bloom stability:** `0xCCDE4F02` bounds log-luminance
  metering to RE5's native 8-bit UNORM `[0, 1]` encoded range (without clamping
  scene HDR), guards negative/nonfinite FP16 samples, and quantizes its 24-bit
  fixed-point RGBA8 output on the upgraded `480x270` render target. Camera
  exposure (`gXfLHDREncodeFactor.y`) is smoothed in log2 stops across both bloom
  bright-pass (`0x50C62A02`) and all 4 LHDR resolve variants, and `0x50C62A02`
  applies a smooth logarithmic shoulder above vanilla's `1.0` excess before the
  blur pyramid so subpixel speculars do not strobe wide bloom halos.
- **Scene/HUD separation:** `scene_hud.hpp` captures the graded HDR scene after
  any of the 7 color-grade passes (with LHDR scene-resolve fallback on
  `0xAF5AC918` / `0x0F836722` / `0x1DC05394` / `0x58703B3E`), tracks post-grade
  `XfPrim` 2D UI draws onto the scene copy texture, and recomposes HUD at
  `ToneMapUINits` on the final swapchain pass (`0xE586F2AD` or `0xF93D7FE8` /
  `0xD4FF1A7B` / `0x8A483FCD`). Menus and FMVs that skip 3D scene rendering
  present directly at `ToneMapUINits`.

## D3D12 Device Proxy Runtime Notes

- Disable ReShade's D3D9 source overlay/effects by setting `Disable=1` under
  `[GENERAL]` in the D3D9 `ReShade.ini` (the D3D12 proxy swapchain provides the
  active HDR presentation/overlay).
- Disable conflicting third-party overlays (such as Steam Overlay) if the D3D12
  device proxy fails to initialize or flickers.
- Avoid external FPS limiters that hook both D3D9 and D3D12 `Present` calls
  (prefer the game's limiter, driver limiter, or a D3D12-only limiter).

## Verification Checklist

1. Build: `cmake --preset clang-x86` then
   `cmake --build --preset clang-x86-release --target residentevil5`
2. Confirm output: `build32/Release/renodx-residentevil5.addon32`
3. Check `ReShade.log` shows `RenoDX` (`RenoDX for Resident Evil 5`) loaded and
   `[RE5] Scene/HUD split active on final swapchain output.` once in gameplay.
4. In gameplay (e.g. Chapter 1-1 / 1-2 sunlight):
   - Compare Vanilla vs RenoDRT vs PsychoV35 vs PrismTM; verify sky/cloud highlights
     retain detail and respond to `Peak Brightness` (e.g. 1000 vs 4000 nits).
   - Verify `UI Brightness` adjusts HUD rings/subtitles and Chapter Select /
     Organize menus independently of `Game Brightness`.
   - Verify `Scene Grading` at 0% removes the green/yellow filter cleanly and at
     100% preserves the authored midtone look.

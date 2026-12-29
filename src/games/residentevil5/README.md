# Resident Evil 5

Build the `residentevil5` target with the `clang-x86-release` build preset
(configure with `clang-x86` if needed) while `re5dx9.exe` is closed. Install
the generated `build32/Release/renodx-residentevil5.addon32` beside `d3d9.dll`
in the Resident Evil 5 install folder and launch the game.

Disable in-game Anti-Aliasing (MSAA) so the main D3D9 scene render-target
surface (`samples == 1`) upgrades directly to `RGBA16F`.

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
- **Tone mapping & LUT bridge:** `0x02F0C447` (Matrix + `256x1` LUT) and
  `0x6D8A3AB1` (`256x1` LUT) bridge RE5's gamma-domain LUT into linear HDR using
  per-channel `CInfinityRollOff` and per-channel plateau detection. RenoDRT
  (Neutwo), PsychoV35 (under the `PsychoV30` slot), and Vanilla are supported.
- **Scene/HUD separation:** `scene_hud.hpp` captures the graded HDR scene after
  `0x02F0C447`/`0x6D8A3AB1`, tracks post-LUT `XfPrim` 2D UI draws onto the scene
  copy texture, and recomposes HUD at `ToneMapUINits` on the final swapchain
  pass (`0xE586F2AD` or `0xF93D7FE8`/`0xD4FF1A7B`/`0x8A483FCD`). Menus and FMVs
  that skip the gameplay LUT present directly at `ToneMapUINits`.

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
   - Compare Vanilla vs RenoDRT vs PsychoV30; verify sky/cloud highlights retain
     detail and respond to `Peak Brightness` (e.g. 1000 vs 4000 nits).
   - Verify `UI Brightness` adjusts HUD rings/subtitles and Chapter Select /
     Organize menus independently of `Game Brightness`.
   - Verify `Scene Grading` at 0% removes the green/yellow filter cleanly and at
     100% preserves the authored midtone look.

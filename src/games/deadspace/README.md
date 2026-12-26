# Dead Space (2023)

## Native HDR Issues

- **BT.709 gamut clamping**: The generated tonemap LUTs (`ColorCubeInterpolateCS` / `ColorCubeResample`) and scene render target output unsigned `R11G11B10F` in BT.709 (and the vanilla LUT builder clamps negatives to zero), preventing wide-gamut colors from surviving past tonemapping.
- **No peak brightness slider**: The ACES c5 / SSTS tonemapper is hardcoded to 10,000 nits, though the grading LUTs are authored so highlights rarely go past ~3,750–4,000 nits.
- **No proper game brightness slider**: The in-game Brightness slider applies an ad-hoc PQ-space offset, gamma, and gain transform (`UIBrightnessNorm` → `cb0[6]`) instead of scaling diffuse white luminance.
- **No UI brightness slider**: UI/HUD brightness is hardcoded to 200 nits (`HdrOverlayPlaneNits`) with no in-game adjustment; UI layers are decoded from sRGB to linear even though UI assets are likely authored on 2.2 gamma displays.

## What This Mod Does

- **Wide-gamut precision & HDR10 output**: Upgrades the `33×33×33` and `32×32×32` LUTs and backbuffer-sized scene render target from `R11G11B10F` to `R16G16B16A16F` (**Advanced → Render Format**, requires restart; disabled on AMD GPUs). Non-vanilla modes drop the BT.709 negative clamp so BT.2020 colors survive into `MergeRenderPlanes`, which clamps to BT.2020 and replaces the native scRGB (`R16G16B16A16_FLOAT`) swapchain with PQ HDR10 (`R10G10B10A2_UNORM` / `HDR10_ST2084`, via `DEADSPACE_FORCE_HDR10`).
- **In-game Brightness slider lockout**: Non-vanilla modes lock `cb0[6]` to its exact slider-50 transform (`x = 1`, `1/x = 1`) while preserving per-zone `ColorCorrectionComponent` (`cb0[0..2]`) and `LUTGamma` (`cb0[5]`). The three Ishimura calibration logos on the Brightness Setting screen are drawn on the UI layer and still respond to the slider even though the scene does not.
- **Grading, UI & effects**:
  - Exposure, Highlights, Shadows, Contrast, Saturation, and Flare (in AP1 for `Vanilla+`, CAM16 M16 for `PhotopicDRT`), Blowout (`PhotopicDRT` only), and Color Grade Strength for the game's 3D grading LUTs.
  - Independent UI Brightness (`48–500` nits), UI SDR 2.2 EOTF Emulation, and UI Visibility toggle.
  - Film Grain Strength (`FinalPost`) and composite screen-space Dither Strength (`MergeRenderPlanes`), skipping each block completely at `0`.
- **Automatic LUT replay**: Because Frostbite only rebuilds its HDR grading LUTs on transitions or brightness changes, `lut_replay.hpp` captures and replays `ColorCubeInterpolateCS` and `ColorCubeResample` on present whenever LUT-controlled settings change or DevKit reloads live shaders.

### Tone Mappers

According to the developers, Dead Space was authored in HDR on mastering displays, so the mod preserves the game's native HDR presentation rather than emulating the SDR tonemapper.

| Mode | Value | Behavior |
|---|---|---|
| Vanilla | `0` | Original 10,000-nit ACES RRT+ODT, BT.709 clamp, and vanilla Brightness / UI brightness behavior. |
| RenoDX (Vanilla+) | `1` (default) | Preserves ACES RRT and matches vanilla at and below midgray (default `152.18` nits diffuse white), adding exact peak-brightness and diffuse-white scaling without midtone drift. |
| RenoDX (PhotopicDRT) | `2` | Replaces ACES RRT+ODT with BT.2020-targeted PhotopicDRT calibrated to vanilla midgray, slope, shadow toe, and midtone chroma (`highlight_rolloff = 1.5`), with optional highlight Blowout. |

Dead Space shifts ACES SSTS's `4.8`-nit midpoint upward via ACES's exposure shift (`expShift`) so `0.18` midgray lands around `15.22` nits—which the mod defines as `152.18` nits diffuse white (`10×` midgray, matching SDR ACES's `4.8`-nit midgray to `48`-nit peak ratio). With that shifted curve, lowering the SSTS peak raises midtones and raising it compresses them (while recomputing `expShift` via `InvSSTS` shifts shadows instead), and because the game's grading LUTs top out around ~3,750 nits, raw SSTS also undershoots lower peaks. `Vanilla+` keeps the vanilla curve intact at and below midgray and fits an ACES-guided upper spline shoulder so highlights land directly on your configured peak.

## Future: DLSS Frame Generation

Forcing PQ HDR10 gives NVIDIA Streamline a compatible HDR10 swapchain directly (the game already runs on D3D12 with `sl.interposer.dll` and `sl.dlss.dll`). Because `MergeRenderPlanes` already has the HUD-less scene (`t0`), UI texture (`t1`), and UI alpha (`t1.a * cb0[3].z`) separated before compositing, adding DLSS-G support can write PQ-encoded HUD-less color and UI color/alpha to extra UAV(s) and tag them for Streamline alongside depth, motion vectors, camera matrices, and NVIDIA Reflex. Since the game blends UI in linear space before PQ encoding while Streamline recomposites in swapchain PQ space, the UI alpha/color outputs should be converted to swapchain-encoded recomposition values.

## Requirements

- DirectX 12 with Windows HDR and in-game HDR enabled.

## Layout

- `ColorCubeInterpolateCS/` — 4 LUT builder compute shader permutations (`0xEC2192B4`, `0x6F0456CD`, `0xD97D273F`, `0xADB4C074`), `aces.hlsli`, `photopic_drt.hlsli`, and `tonemap.hlsli`.
- `FinalPost/` — Post-process / LUT-apply pixel shaders (`0xAC97EF3A`, `0x4ECD6E31`) with Film Grain Strength control.
- `MergeRenderPlanes/` — UI composite, dither, and HDR10 encode pixel shaders (`0x2F62371D`, `0xAC57E4C8`).
- `addon.cpp` — ReShade addon entry point, settings, and shader registrations.
- `lut_replay.hpp` — On-demand D3D12 replay for nested grading LUT dispatches.
- `pipeline_layouts.hpp` — Root-signature matching for injected `b13` constants (see [pipeline_layouts.md](./pipeline_layouts.md)).
- `resource_upgrades.hpp` — Optional `R11G11B10F` → `R16G16B16A16F` upgrades.
- `shared.h` — Shared C++/HLSL cbuffer layout, feature defines, and macros.

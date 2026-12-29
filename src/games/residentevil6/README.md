# Resident Evil 6

Build the `residentevil6` target with the `clang-x86-debug` build preset while
the game is closed. Install the generated `renodx-residentevil6.addon32` and
restart the game; live HLSL reload alone cannot activate addon exposure history.

HDR output uses a floating-point scRGB display proxy with BT.709 primaries.
Saved HDR10 encoding settings migrate to scRGB when the addon loads.

The current resource test sets `USE_SCENE_RESOURCE_CLONING = false` in
`addon.cpp`. Eligible single-mip, single-sample GPU color render-target textures
are allocated directly as RGBA16F. This covers matching render targets more
broadly than the previous shader-selected scene and post-process clones.
Depth, compressed assets, and shared resources are excluded. HDR display-proxy
backbuffer cloning remains enabled because the HDR output path requires it.
Color-copy callbacks transfer into the direct float targets without creating
scene clones. Rebuild and restart to apply these allocation changes.

In DevKit, check the scene, bloom, exposure, and LUT color targets, including
the inputs and output of `0x69A8F7C1`: upgraded scene/post-process textures
should be directly RGBA16F without active clones. Proxy backbuffer clones are
expected. Check that highlights retain values above one through color copies,
and verify menus, HUD, fades, and cutscenes because allocation matching is broader.

RenoDRT (Neutwo), PsychoV35, and PrismTM (v1.1.1) process the full scene with
unified user grading controls (Exposure, Highlights, Shadows, Contrast,
Saturation, Highlight Saturation, Blowout, and Flare) and map highlights toward
the configured HDR peak. Centered grading sliders use 50 as neutral and support
adjustments in both directions. Scene Grading controls the contribution of the
game's color matrix, gamma, and LUT across both LUT and LUT-less areas.
Vanilla uses the game's SDR curve.
PsychoV35 and PrismTM receive a linear scene and linear peak. Output headroom is
calibrated after tonemapping for the selected EOTF, rather than gamma-adjusting
the peak fed into the mapper. `RenderIntermediatePass` then applies display gamma
and transport encoding after tonemapping/HUD composition. Compare PsychoV35,
PrismTM, and RenoDRT at neutral grading with EOTF Off/2.2/BT.1886 after rebuilding.
The final HDR gamma pass (`0x2BA7B029`) uses neutral gamma 1.0 for scenes and
presents UI-only menu frames directly at `UI Brightness`. RenoDX's Game
Brightness, Peak Brightness, UI Brightness, and grading settings control HDR presentation.

The archive clamp audit also identifies seven exposure variants alongside
`0x21D43B79`. Their replacements share `hdr_factor.hlsli` and preserve each
variant's native exposure multiplier, encoding, and alpha role.

| Shader | Color input and output | Multiplier | Alpha |
|---|---|---|---|
| `0x21D43B79` | sRGB | y times z, with camera exposure filtering | Bounded luma |
| `0x17908BC9` | sRGB | z, with camera exposure filtering | Passthrough |
| `0x29A8D47B` | Linear | y | Bounded luma |
| `0x9806181A` | sRGB | y | Passthrough |
| `0xADCEE88E` | sRGB | y times z, with camera exposure filtering | Passthrough |
| `0xD20B4032` | sRGB | z, with camera exposure filtering | Bounded luma |
| `0xEEE6BCC7` | sRGB | y | Bounded luma |
| `0xF45120D0` | Linear | y | Passthrough |

HDR removes the completed scene RGB cap in these passes. The current test
upgrades eligible post-process targets directly to RGBA16F. Validate each variant when an area uses it,
checking its input and output float targets and highlight values above one.
The current-area `0x21D43B79` path can be checked immediately through DevKit.
The audit's particle permutations and cooked EFL color curves remain unresolved.

The LUT builder writes the standard 1024 authored color samples with native
8-bit quantization. All 5 tone-curve LUT shaders (`0x69A8F7C1`, `0xD538F8D6`,
`0xB38CDC89`, `0xBE0FF736`, `0x18366602`) bridge highlights above `0.45` linear
with a reversible max-channel `CInfinityRollOff` scale that preserves highlight
color ratios without `UpgradeToneMap` distortion. All 8 LUT-less color-grade and
bloom-combine shaders (`0x716079AC`, `0x0074A6B0`, `0xADC5DB6A`, `0x9F40E6AB`,
`0x9F5FFC4C`, `0x1DD16BA8`, `0xD937CB7C`, `0xD7315C3A`) preserve `Scene Grading`,
keep bloom halos compressed independently in HDR, and feed Scene/HUD capture
(including HUD shader `0x6557175B` and fallback capture on the first HUD draw).

Log-luminance metering (`0x05F58077`) bounds sampled scene radiance to the native
UNORM metering ceiling (`CBHDRFactor__packed0.y`, since `0xC131F1DB`/`0x8559BC08`
already scale scene RGB by `y * z` before packing) without clamping rendered
scene HDR, preventing small extreme HDR highlights from driving dark rooms to
black while keeping bright exteriors accurate. HDR camera exposure adapts
smoothly in log2 stops (3.0 s / 0.4 stops/s darkening, 1.5 s / 0.75 stops/s
brightening) with a continuous-onset 0.05-stop noise tolerance, pause history
persistence, a 100 ms per-frame hitch clamp, and a 0.5x minimum floor, applied
consistently across scene exposure passes and bloom extraction (`0x2A86EB6A`).
Bloom extraction preserves the native threshold and unit slope through vanilla's
1.0 ceiling, then applies a smooth logarithmic shoulder before the blur pyramid
so subpixel speculars do not strobe wide bloom halos during camera movement.
Rebuild to activate the exposure filter; older addons fall back to native
exposure rather than the old quarter-strength history.

In HDR, the scene grade and the original blurred bloom are composited
separately. The bloom composite retains its channel ratios and gradually
compresses strong halos with a logarithmic shoulder while leaving faint glow
at its authored strength. The shoulder continues to rise with emitter intensity.

The shader shared by Chris's face and equipment applies a diffuse highlight
roll-off when its albedo matches the stock face texture. Check the nose bridge
and forehead against the headset, vest, and trousers in the same view.

The additive glow pass `0x9FD27925` scales its HDR RGB blend contribution to
10% of the native value. Check the vehicle tail-light halos and other
occlusion-tested light sprites. The native quad geometry and occlusion remain
in use. This shader is compiled and embedded by the `residentevil6` target.

After rebuilding, check a stationary shiny surface, pan between bright and dark
areas, then check a fade and a cutscene. Confirm bloom follows the
scene without pulsing, exposure still adapts, and fades reach black. Compare
1000- and 4000-nit settings: highlight headroom should change while the camera's
exposure behavior stays the same.

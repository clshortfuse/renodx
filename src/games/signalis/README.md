# SIGNALIS

This WIP addon was recovered from an older local stash and updated against
`main` at `374d07bf`. The resource upgrade now covers both captured UNORM chains.

## Shader findings

The original `0x20133A8B` pixel shader is a texture copy. The recovered gameplay
notes identify this chain:

`640x360 scene -> CRT/NTSC effects -> upscale -> final blit -> output proxy`

Fresh menu and gameplay captures confirm `r8g8b8a8_typeless` resources with
8-bit UNORM views in the scene/CRT chain. They also reveal a second bottleneck
missed by the recovered addon: `MainScreen`, `GrabPass Temp`, and bloom use
`r16g16b16a16_typeless` resources with 16-bit UNORM views. Both UNORM formats
implicitly clip every write to `[0, 1]`, regardless of bit depth or shader
`saturate` statements. The addon upgrades both resource families at all render
target sizes to RGBA16F; the existing view map changes UNORM views to float.
A swapchain-only upgrade cannot recover values lost in the 640x360 scene target.

The shader dumps also contain explicit destructive operations:

- `0x3C58524F`: scene/bloom/vignette composite, then RGB `saturate` and sRGB encoding.
- `0x8C89A7D0`: bounded log-shaped SDR LUT coordinates and a clipped LUT result.
- `0xFE6C02F9`: bounded LUT generation; its output clamps are not evidence of a scene tonemap.
- `0x92600160`: smooth blend weights are saturated; the sampled color is not clipped by those statements.
- `0x00EEBAC8`: CRT sampling/effects with an unclipped final RGB assignment.
- `0x4EBF0EA3`: active grain overlay clamps both the sampled scene and noise.
  The new replacement preserves scene RGB for None/HDR tone modes, keeps
  noise and alpha bounded, and retains the scene clamp for Vanilla/Off.
- `0x67AF8F9C`: creates a bounded grayscale noise field from scene intensity.
  Its clamps remain because this output is an effect control, not scene RGB.
- `0x289A455D`: conditional glitch/channel effect; its bounded branch remains.
- `0x847BDA71`: temporal CRT ghost-mask generation. Float history exposed
  persistent NaN pixels in inventory, producing a large black band in output.
  Its sampled comparison/ghost controls and output mask are now saturated to
  reproduce the original UNORM state bounds and NaN-to-zero behavior. The
  separate `0x4A259592` scene composite retains over-range RGB.
- `0x44A59156`: premultiplied UI composition. The stun prod's additive model
  lighting accumulates alpha to 6.0 in the float preview target. This consumer
  now bounds sampled opacity before tinting and premultiplication, matching
  the original UNORM alpha while keeping sampled RGB unclipped.

The first two shaders are absent from the newly captured menu and gameplay
routes, confirming the recovered notes for those frames. They remain
unmodified: a dumped shader alone does not prove it is active. Other routes,
particularly cutscenes and alternative graphics settings, still need captures.

The final blit's input is treated as sRGB-encoded, relative display RGB with
BT.709 primaries and D65 white. It is not calibrated scene radiance. Float
targets can preserve over-range blending/effects; they cannot recover clipping
that happened before an upgrade.

## Changes

The recovered final shader decoded sRGB and called `ToneMapPass`, but omitted
`RenderIntermediatePass`. It wrote linear RGB while the output proxy expected
an encoded intermediate. The added intermediate pass supplies the matching
encoding and the game/reference-white scaling before the proxy decodes it.

Gamma correction and SDR hue-shift emulation default to zero. Existing saved
grading preferences remain effective. Auto intermediate/output decoding is refreshed
each present, including after gamma changes. Preset Off now resets custom
grading and emulates the final vanilla UNORM clip. It cannot reproduce every
earlier UNORM write while the float resource upgrades remain enabled.

UI and video are already inside the final composite. The separate UI-brightness
and scene-LUT-strength controls were removed because this shader cannot apply
them independently. Game Brightness controls the composite's reference white.
Presentation Output now exposes HDR10/scRGB, with HDR10 as the default. The old
generic diagnostic presentation encodings are removed. The new selection uses
`PresentationOutput`, so the previous `SwapChainEncoding` preference is not
carried over. Changes remain pending until restart, so changing the encoding
does not immediately encode pixels for a different swapchain.

The grain overlay uses the original blend formula with an unclipped scene
input. Hardware tests against the dumped original shader match for bounded
SDR inputs and Vanilla/Off. Removing its scene clamp is necessary even after
the render targets are upgraded. It does not expand already-clipped textures.

## Mirror, glass and water surfaces

`Custom/Mirror Transparent Test` (Talos's `0x30E8FFF3`/`0xD5B2CB11`, one of
134 pixel shader variants) draws planar reflections over the finished scene
with `Blend One DstAlpha`: reflection × `_ReflectionColor` plus the scene ×
destination alpha. UNORM targets held destination alpha at 1. In the RGBA16F
targets, each opaque Standard ForwardAdd light adds 1 to alpha, so the scene
behind mirrors, glass and water is multiplied by one plus the light count.
Talos's RES floor 8 capture averages 11.3 nits; the rooms on his route average
0.2–2.4 nits. The shader math itself is benign.

The addon tracks D3D11 blend states whose color factors are `one`/`dest_alpha`.
Before each draw with one, it repeats the draw with an alpha-only `min` blend.
Every forward variant of the shader writes alpha 1, so this restores the UNORM
bound without a shader replacement. `ReShade.log` reports `Clamping destination
alpha before One/DstAlpha blend` once per tracked blend state.

A `data.unity3d` scan found no other forward blend that reads destination
alpha. The legacy `UnityStandardAssets.ImageEffects.DepthOfField` is enabled on
cameras in PEN_Hole, DET_Detention, MED_Medical, LAB_Labyrinth, MEM_Memory and
ROT_Rotfront. Its composite passes blend with `DstAlpha` after accumulating the
blur radius with `One One` alpha. If those passes appear, they need the same
bound from a dedicated clamp shader, because their pixel shaders do not write
alpha 1.

Verified in the RES floor 8 lift lobby (Bücherei door) with the same camera in
three runs. A vanilla DevKit frame draws the floor with `0x30E8FFF3` (draw 854
of 1023), after 35 opaque draws and 190 additive light draws that also add
alpha. Against vanilla at 203 nits, the floor measured 24–35× with the previous
build (`tmp/signalis/pre-mirror-dstalpha-fix.addon64`) and 0.98× with the fix.
The walls measured 1.01× and 0.98×. The log line appeared once. DevKit and this
addon crash when loaded together, so the addon runs were compared through
ReShade HDR10 screenshots (`tmp/signalis/mirror-dstalpha/live-2026-10-18/`).
The PEN_Wreck mirrors and Talos's shower room are not checked yet.

## Code-room face melt

PEN_Hole's code room plays a 2D cut (`Events/PEN_CodeRoom#/2D Cuts`, camera
into `MainScreen`) in which Elster's skin melts off her face. Four
`dissolve3 (1)` sprites draw a skull mask (`dissolve-mask`) over the face with
`SpriteColorFX.SpriteColorDissolve`, set to `BorderColor` + `Burn`, the `Grow`
texture, border width 0.0632 and border color (0.809, 0, 0). `AutoDissolve`
moves the amount. The runtime shader is `Sprites/Sprite Color FX/Sprite Color
Dissolve Border Color Burn`, which blends `SrcAlpha OneMinusSrcAlpha` with
`ColorMask RGB`.

Its burn computes `1 - (1 - border) / spriteColor`. On the 10.6% of mask texels
with a zero channel, that is -inf. The edge masks then multiply it by 0 into
NaN, even while the sprite is hidden (alpha 0). UNORM targets turned NaN into 0
and clamped before blending, so the hidden sprite left the background intact.
Float targets keep the NaN, `NaN × 0` stays NaN, and the CRT/NTSC and blur
passes spread it into a black patch over the face. A player reported this as
"her face covered in black instead of melting off".

`0x2A2A2E09`, `0x8263B14B`, `0xA75198CC`, `0xB172A2E7` and `0xC1650915` are all
five pixel shader variants. They saturate their output, which is exactly the
UNORM conversion; a CPU emulation on the real textures differs from UNORM by 0.
Input signatures match the originals. The other dissolve in the game (the LSTR
logo, `Normal` variant) has no division. The SpriteColorBlend ops in use (Dodge,
PinLight) guard or avoid division.

Runtime check: play the PEN_Hole code-room event. The skull should dissolve in
with a dark red edge instead of a black patch. Not verified in-game yet; found
offline from `data.unity3d` and the IL2CPP metadata
(`tmp/signalis/face-melt/`).

## Deferred lighting decode

First-person cameras such as the DET radio station's render with Unity's LDR
deferred path. Lights multiply `exp2(-light)` into the light buffer, which stays
`R10G10B10A2_UNORM`, and the final pass of `Hidden/Internal-DeferredShading`
(`0x67F4D836`) writes `-log2` of it into `MainScreen`. A texel lit past the
buffer's last step reads 0, and the buffer's alpha is always 0, so both decode
to +inf. UNORM `MainScreen` clamped that to 1; the RGBA16F upgrade keeps it. The
global fog (`0x0348B3A5`) lerps every channel and turns inf into NaN. The
vignette's downsample and four blur passes spread it, and its
`(blur - scene) * w + scene` lerp puts the NaN on screen at any weight, as black
squares. The Kino glitch (`0x289A455D`) copies frames into float trash textures,
which held the squares too.

At the radio station bunker the red keypad light underflowed the red channel
of 4 pixels. The final frame had 420 NaN pixels in two 14×14 squares under the
keypad, and alpha was +inf on 150,368 pixels after the decode. The replacement
decodes 0 as the last 10-bit step (`log2(1023)`, about 10) and saturates alpha,
which is what UNORM stored. Every other texel decodes as before.

DevKit's live override reported the replacement active without changing the
frame, so it was checked with an addon build. Verified 2026-10-30 at the bunker
with DevKit loaded alongside a build from the same commit: in three snapshots
the decode copy, the trash texture and the final frame had no NaN or inf, and
the brightest red decoded to 9.992 instead of inf.

## Scene NaN from lit props

Third-person rooms draw props with Unity's forward path straight into
`MainScreen`. In a Detention dining room (`DET_kitchen` textures), the
lower-left face of a small box tipped over on the right-hand table drew NaN on
30 pixels. The box gets a base pass and three ForwardAdd light passes (alpha 4,
against 5 on the table), and the top-down camera sees that face almost edge-on.
UNORM `MainScreen` stored NaN as 0, so the face rendered black. RGBA16F keeps
the NaN, and later light passes add to NaN without clearing it. The vignette's
downsample and blur (`0x4F67B14F`, `0x88E852B9`) grew the 30 pixels into a
21×21 black square: 417 NaN pixels at 640×360 and 15,012 at 4K. That is exactly
the number of black pixels in the reported screenshot.

The damage vignette (`0xD937B2A2`, lerping toward `Red_Damage_Vignette` and
then `Green_Damage_Vignette`) is the first image effect on `MainScreen` in both
the first- and third-person captures. Its second pass writes back into
`MainScreen` before the UI, the vignette blur, the glitch and the upscale. The
replacement zeroes NaN in its scene sample, like Unity's Stop NaN Propagation
option, so NaN from any scene shader stops there. Negative and over-range
values pass unchanged. The first-person capture also uses this shader to fade
the 4K frame. The box face itself stays black, which is what UNORM stored.

fxc removes `isnan()` tests at every optimization level, `/Od` and `/Gis`
included. `renodx::math::ZeroNaN` relied on it and compiled to nothing in SM4/SM5
shaders in the library at `374d07bf`, which this addon builds against. The
replacement tests the exponent and mantissa bits itself, and the compiled
`build/signalis.include/embed/0xD937B2A2.cso` keeps the `and`/`ult`/`movc`. Its
inputs stay in `v1` and `v2` as in the original; with a two-component
`TEXCOORD0`, fxc packs `TEXCOORD1` into `v1.zw`.

Verified 2026-10-30 in that room, with DevKit loaded alongside a build from the
same commit and the box where the failing capture had it. In three snapshots,
`GrabPass Temp`, `MainScreen`, the vignette composite, the 4K upscale and the
glitch trash had no NaN or inf. The 344 box and table pixels around the face
matched the failing capture within 0.012. The 30 former NaN pixels held only
the damage vignette's own red (R/G 6.5, B 0, at most 0.004), following its
weight from snapshot to snapshot, so the scene sample under them was zeroed.

## Incinerator hatch glass

MED's incinerator (`Events/MED_Incinerator`) is seen through
`MED_Incinerator_HatchWindow`. Its material, `MED_IncineratorGlass`, is the only
one in the game using `BlendModes/Extra/GlassDistortion`, and its `BmMultiply`
keyword selects pixel shader `0x7A4743CB`. The shader grabs the scene, offsets
the grab with a normal map, multiplies it by the soot texture
`MED_Incinerator_Glass`, and blends the result SrcAlpha/OneMinusSrcAlpha over
the same scene. UNORM held both the grab and the scene at 1, so the soot darkened
a clipped fire. Float keeps the fire several times brighter. Translucent soot
no longer darkens it; only opaque soot shows, as black blotches, and the rest
clips to saturated yellow. A player reported it with Preset Off: red and green
at 255, blue near 0, hard black specks. Blowout made it worse.

The replacement clips the grab sample and blends against the clipped scene
itself, then writes alpha 1. It reads the scene from the grab texture at its own
pixel, because the unnamed GrabPass copies the target just before this draw.
That reproduces the UNORM result, so the window no longer passes over-range
light. Two small differences remain: the distorted grab is clipped after
filtering, not per texel, and destination alpha under the glass is 1 instead of
a² + dst × (1 − a). No material uses the other 24 blend-mode variants.

Found offline in `data.unity3d` (level12 `MED_Medical`; shader `resources.assets`
#988; variants mapped through the pass keyword table). The reporting player
tested the 2026-11-02 Release build and said the window now looks identical to
SDR. Runtime check: play the incinerator event before and after lighting it. The
soot should shade the fire smoothly, with no black blotches on flat yellow.

## Earlier Talos addon

Talos's May 2025 attempt (shaders and `addon.cpp` in the game folder under
`talos-shaders/`) used the same two RGBA16F upgrades, without a usage filter,
and differs in these ways:

- It tone-mapped in the `BlendModes/MeshDefault/Grab` pass `0xBAEF73EE`
  (`MainScreen` copy + 640x360 `UI Overlay`) and called `SwapChainPass` in the
  final blit, which allowed a separate UI Brightness setting. The inventory
  capture shows `UI Overlay` as RGB 0, alpha 1, with the inventory UI already
  inside `MainScreen`. That separation covers only the overlay and the later
  text draws, and bloom, vignette, CA and grain then run on tone-mapped data.
  This addon keeps tone mapping in the final blit.
- It clamped all UI/Default output; this addon bounds only sampled opacity.
- It made the in-game brightness slider `0x00594BA2` a passthrough. This
  addon leaves that slider vanilla: in float targets it acts as a linear gain.
- Its `0x3C58524F` rewrote the input signature as `float4 TEXCOORD0/1`, so
  bloom and dirt sampled undeclared interpolants. `0x969AC360` was
  unregistered work in progress. His mirror captures led to the
  destination-alpha fix above.

Every Talos hash exists in the current build. A UnityPy scan of
`data.unity3d` found the hashes, and the extracted bytecode matches the
DevKit dumps byte for byte. The scan also identified five consumers that
were never captured here. They are now replaced:

- `0xADFFB914` (`CRT/Postprocess`, drawn only with the in-game CRT mode).
  Its noise blends (including `color / noise`), scanlines and white level
  were bounded by `saturate`/`min`. Each bound remains exact for Vanilla and
  SDR-range channels; otherwise a channel may keep its own over-range
  reference magnitude, so noise cannot spike past it. The black level, history
  alpha and output alpha retain their UNORM bounds.
- `0x3C58524F` (Post FX v1 uber, one scene): its final clip now applies only
  to Vanilla.
- `0x7733407E` (`SFHologram`) and `0x6AECFDC5` (Shader Forge vertex fog):
  unbounded opacity is saturated, and fog RGB is floored at 0. This is the
  same failure class as the stun prod.
- `0x5439FB55` (UI/Default without a clip rect): same fix as `0x44A59156`.

A D3D11 harness compares `0xADFFB914` with the unmodified decompile compiled
using the addon's FXC flags. The comparison covered 42.5 million channels,
all 36 blend-mode pairs and Vanilla/None/RenoDRT. SDR input and Vanilla
mode matched exactly. Outputs were finite and nonnegative, never exceeded the
input peak, and retained over-range in HDR modes. The original CSO differs from
any recompile, including Talos's and the Unity addon's. Its
`frac(343.42 * cos(...))` noise hash is not bit-stable, so noise
patterns change while their distribution remains the same.

The generic Unity addon (`NotVoosh/renodx-unity`) already contains
`0xEEE589B3`, `0x35E7772D`, `0xADFFB914`, `0x5439FB55`, `0x49E25D6C` and
`0x20133A8B`. It lacks the grain, CRT ghost, UI clip-rect, hologram, vertex
fog and Post FX v1 fixes. A SIGNALIS entry there would need both all-size
upgrades.

## Build and verification

### Settings and effects

The menu follows the current [Unity generic settings](https://github.com/NotVoosh/renodx-unity/blob/b2e938b622e2dd23fc5654af34329f84e8017a1a/src/games/unityengine/addon.cpp)
layout and section colors, with logarithmic peak brightness up to 10,000 nits,
Neutwo, max-channel scaling, clipping, and a neutral color-grading template.
Existing settings keys/mode values and the tested Reinhard/sRGB defaults are
preserved. Neutwo is appended as mode 4 and dispatched through RenoDRT in HLSL.

The Effects section controls native chromatic aberration (`0xEEE589B3`),
vignette and peripheral blur (`0x35E7772D`), and grain (`0x4EBF0EA3`). The
default strengths reproduce the original effects; zero disables them. Grain
also offers the generic addon's opt-in perceptual variant in linear light.
Preset Off restores original effect strengths and Vanilla grain.

Only controls connected to the captured SIGNALIS path are exposed. Separate UI
brightness, Unity LUT controls, bloom/lens/DoF/dither overrides, and FakeHDR
Boost are not imported: no applicable independent passes are proven here, and
this addon preserves upstream over-range rather than inverse-tonemapping SDR.
The game's vignette blur is labeled explicitly instead of calling it DoF.

Resource upgrades are fixed in code. The Resource Upgrades menu and its config
loading were removed; saved `Upgrade_*` entries cannot change this addon's
two required all-size RGBA16F upgrades.

The Clang debug target and compiled D3D11 checks pass. Default CA/vignette
outputs match the dumped originals exactly; zero-strength checks pass. Native
and perceptual grain endpoint sweeps remain finite. The tone parameter sweep
covers Reinhard/Neutwo, all three scaling modes, clipping 0/25/100, peaks
48/1000/10000, whites 48/203/500, and sRGB/2.2/BT.1886 with HDR10/scRGB output.
Small rounding fluctuations at flat/clipped neutral output are bounded by
5e-4 absolute and 5e-5 relative tolerance. New settings/effect visual checks in
gameplay and inventory remain pending.

Runtime checks: load gameplay and inventory, inspect the Effects section,
toggle each strength between zero and its default, compare Vanilla/Perceptual
grain, and check Neutwo/max-channel/clipping. Confirm no black band or item
opacity regression. Resource Upgrades must be absent in all settings modes.

Build with the configured MSVC SDK environment:

```powershell
cmake --preset clang-x64
cmake --build --preset clang-x64-debug --target signalis
```

Output: `build/Debug/renodx-signalis.addon64`. Inspect the generated
`build/signalis.include/embed/0x20133A8B.cso`, `0x4EBF0EA3.cso` and proxy binaries.
The inventory repair also embeds `build/signalis.include/embed/0x847BDA71.cso`.
The item-preview repair embeds `build/signalis.include/embed/0x44A59156.cso`.

The candidate builds successfully. A temporary D3D11 hardware harness ran the
actual compiled scene and proxy shaders over 331,776 channel samples: Vanilla,
None and RenoDRT; sRGB/2.2/2.4 intermediate paths; reference white at 48/203/500
nits; HDR10 and scRGB; black, near-black, neutral and colored ramps up to encoded
4.0, plus mixed signed CRT-like values. No NaN/Inf, neutral monotonicity failures,
or output-peak violations were found using the default BT.2020 output clamp.
Vanilla/None matched an independent
transfer/scaling reference within `3.13e-5` normalized error (tolerance `5e-4`).
The harness used FP32 textures; it does not verify FP16 resource/view cloning.
An additional 114,688 hardware channel checks verified the grain replacement
against the original shader and an independent overlay formula, with zero
finite/formula/compatibility failures and maximum absolute error `2.39e-7`
(tolerance `2e-6`). Neutral noise preserves 2,268 tested over-range channels.
A further 331,776 checks ran the actual grain, tone-map and output shaders
together, reaching encoded 7.0 after the grain blend. Finite, monotonic and
peak checks passed; Vanilla/None matched the reference within `2.67e-5`.
The inventory ghost-mask fix passed 983,040 additional hardware channel checks
against the original CSO with emulated UNORM inputs/output. Tests cover bounded
SDR, signed/over-range inputs, NaN history/current samples and both infinities,
with varied feedback/strength settings. All results were finite and matched
within `2.39e-7` absolute error (tolerance `2e-6`).

The earlier loader startup stall was resolved before the resumed inspection.
DevKit connected to the running D3D11 game. Menu and gameplay snapshots prove
the UNORM resource/view chains above. A temporary DevKit clone experiment
created RGBA16F views at 320x180, 544x306, 640x360 and 3840x2160; live MainScreen
and final-input readbacks were finite. The sampled scene remained at or below
encoded white, so this is not evidence of recovered HDR highlight range.
Clones were disabled afterward. Readbacks are live, not frozen snapshots;
the user changed areas between captures, so they are not matched image A/Bs.

The rebuilt candidate was then loaded after a restart. DevKit reports the
`0x20133A8B` replacement as an addon shader. Captured gameplay render targets
use FP16 resources and views, including the MainScreen/bloom chain. ReShade
reports a `r10g10b10a2_unorm` swapchain in `hdr10_st2084`; live output is finite
and an earlier output sample peaked at approximately 202.92 nits with 203-nit
Game Brightness. The user reported correct gameplay appearance for the build
preceding the grain fix. Its source readbacks stayed at or below encoded 1.0.

The grain build was restarted and both replacements were active. One live
final-input sample ranges from approximately -0.0872 to 1.00586, with 108 of
8,294,400 pixels above encoded 1.0. The unclipped grain route therefore retains
small CRT over/undershoot; this does not establish a large hidden HDR scene
range. Subsequent intermediate and HDR10 output reads contain no NaN/Inf.
The later native output sample peaks at about 416.40 nits with the user's
1137-nit peak setting. The enabled Lilium analysis overlay and changing scenes
prevent using these sequential readbacks as a controlled white or visual A/B
measurement. Shader transfer/white scaling is verified by the hardware harness.

The tested addon is installed as `renodx-signalis.addon64`. A matching packaged
copy remains at `renodx-signalis.candidate.addon64.disabled` in the game
directory. The original disabled addon is preserved. scRGB runtime, preset
reset, dynamic gamma Auto, cutscenes, and matched visual/performance checks
remain pending.

The active gameplay audit found 50 pixel shaders, with existing decompiled
HLSL available for 26. This analysis does not assert that every remaining
shader or game route is free of destructive color operations.

Inventory regression: the reported black bar is present as NaN pixels in the
CRT history, GrabPass and MainScreen buffers before the grain/final passes.
One sampled MainScreen has 84,448 NaN pixels of 230,400 (36.65%). The current
CRT source feeding the ghost generator is finite while its history inputs are
invalid. DevKit live overrides report activation but a constant-zero diagnostic
does not change this pass's contents, so live status alone is not runtime proof.
After embedding the ghost fix and restarting, DevKit reports all three addon
replacements active with no disk override. The inventory image has no band,
and all nine sampled CRT current/history views, MainScreen, final input,
intermediate output and native HDR10 output contain zero NaN/Inf pixels.
The final input still reaches encoded RGB 1.43945, so the repair does not
restore a scene highlight clamp. The rebuilt addon is installed; the preceding
build is saved at `tmp/signalis/pre-inventory-fix.addon64` for rollback.
These are sequential live reads; the separate gamma/output/art-direction and
performance checks above remain pending. See `tmp/signalis/inventory-regression.json`
for scoped evidence. To check for recurrence, close/reopen inventory, switch
items and pages, then check map/diagnostics with CRT enabled and disabled.

Stun prod regression: its 246x184 model preview is finite, with RGB above 2.0
and alpha reaching 6.0. The original UI shader uses this alpha both to
premultiply RGB and as the blend opacity. The resulting inventory color reaches
about -0.35 before CRT, whose gamma power creates NaN pixels over the model.
Bounding only sampled opacity preserves the HDR model colors and restores
valid background blending. An additional 983,040 GPU channel checks cover
alpha -0.5 through 6.0, NaN and infinities; tint alpha, clipping masks, texture
color offsets and the actual premultiplied blend state. Results match the
original CSO with normalized source alpha within `8.95e-8` (tolerance `2e-6`),
with zero non-finite, formula, compatibility or opacity failures. Tests retain
1,014 over-range color channels. The rebuilt addon is installed and its UI
replacement is active. After restart the user reports the black pixels gone;
the final-input PNG shows the selected stun prod without the invalid patch.
The live model target remains finite with alpha 6.0 and RGB up to 1.99121.
The pre-CRT inventory buffer now has nonnegative RGB, reaching 2.15234, and
sampled history/final HDR10 buffers contain zero NaN/Inf pixels. The cached
snapshot starts before the selection changes; these are live readbacks while
the preview rotates, not matched frozen A/B frames. The prior addon is saved
at `tmp/signalis/pre-stun-prod-fix.addon64`. See `tmp/signalis/stun-prod-regression.json`.

The in-game CRT mode (`0xADFFB914`) was checked in HDR10 on 2026-10-19 with
on/off screenshots of the same room. Highlights still peak near 500 nits, and
the brightest door light keeps the same red/green ratio (0.51), so there are no
fringes or clipping. With the mode on, the shader's own black level lifts pure
black to 0.5–0.6 nits and its color matrix adds a green tint. Vanilla does
the same, so the hazy look is intended. Still to check: change the in-game
brightness, and find hologram and fog scenes for dark or inverted patches.

For remaining verification, compare vanilla, Off, None and RenoDRT at
the same bright gameplay scene; vary peak/reference white and check gamma Auto
after changing gamma correction. Check darkness, saturated lights,
menus, subtitles, UI, video and fades. Verify HDR10/scRGB color space after a
restart and measure GPU cost. See `psychovisual-validation.json` for pending
evidence and declared assumptions.

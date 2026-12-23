Call of Duty 4: Modern Warfare - RenoDX HDR (single-player)

Based on World at War, covering both the plain 0x71F3F9D1 color remap and
the aiming/DOF variant 0xDB7372A5.
Only iw3sp.exe can load this addon. Multiplayer is excluded.
Experimental: source and shader checks pass; the updated addon still requires
user build/installation and final in-game verification.

Features and defaults
  Performance: In-Game FPS Limit (com_maxfps), 0-500 FPS, default 120.
  Ctrl-click the slider to type a custom limit; 0 is uncapped.
  Smooth Frame Pacing defaults on: native engine timing remains intact, with
  adaptive high-resolution timer/QPC finishing on the visible display proxy.
  Native D3D9 is paced instead when the display proxy is disabled; the two
  presentation paths are never capped together. Late frames pass immediately.
  Verified against the live unpacked Steam iw3sp.exe (timestamp 0x473CCEB0,
  image size 0x01D03000): com_maxfps registration 0x53435B, pointer 0xF8DFEC,
  frame-loop load 0x53541D, integer current/latched offsets +0x0C/+0x1C.
  Build identity, instruction bytes, dvar name/type and writable memory are
  checked before applying a limit. No executable code is patched.
  These controls require rebuilding COD4 with clang-x86-debug and installing
  build32/Debug/renodx-COD4.addon32. Then compare frame timings at 120/144 FPS,
  test a typed custom value, 0/uncapped, smoothing off, and proxy off/on.
  Runtime smoothness verification is pending that user build; the existing
  WaW-specific scheduler remains disabled.
  Tone Mapper: RenoDRT. Other modes: Vanilla, PsychoV35, Pragmap.
  Output Encoding: scRGB. Other modes: SDR, HDR10.
  Game/UI brightness: 203 nits; scene peak: 1000 nits.
  Exposure, contrast, saturation and other grading default neutral.
  HDR Boost has been removed from both the controls and shader math. Old
  HDRBoost preset entries are ignored. Its c59.w slot is reserved so existing
  c50-c60 shader injection offsets remain unchanged.
  PsychoV35 uses the shared test35 implementation, smooth target fitting,
  BT.709 target by default, and the existing purity/cone/compression/gamut controls.
  Its existing shader injection fields and setting keys remain compatible.
  Gamma 2.2 scene/UI transport follows the WaW path. Engine Color Encoding is
  exposed in Advanced settings for explicit linear/sRGB/gamma validation.
  Both scene and proxy use that encoding; every mapper receives linear RGB.
  PsychoV35's preliminary grading explicitly disables gamma correction.
  Selected display gamma and engine encoding are applied after tonemapping;
  source decoding remains before mapping. This makes the existing ordering
  explicit without adding a second gamma operation.

HDR pipeline
  Native scene lighting renders to the float backbuffer clone.
  Full-resolution BGRA8 render-target scene-copy textures receive RGBA16F clones,
  using backbuffer width/height matching at any aspect ratio. The copied D3D9
  copy/region/resolve callbacks chain float copies between those clones.
  CoD4 shaders 0x71F3F9D1 and 0xDB7372A5 retain the original tint/bias
  arithmetic; the latter also retains the captured DOF filtering and masks. HDR receives the UNCLIPPED scene copy, applies the native
  grade, decodes to linear BT.709, then runs RenoDRT/PsychoV35/Pragmap.
  Game/UI paper-white scaling happens in linear light before re-encoding into
  the engine blend domain. Native UI then composites through its normal draws.
  The display proxy decodes once, scales by UI nits, and uses SwapChainPass for
  SDR/sRGB, HDR10/PQ BT.2020 or scRGB. It does not apply a second scene shoulder.
  Its final RGB-ratio-preserving ceiling follows Peak Brightness, since native
  glow and overlays composite after the scene mapper. The previous 10000-nit
  transport ceiling allowed those late contributions to bypass the chosen peak.
  Output mode updates shader encoding, proxy target format and color space.
  UI Brightness controls native overlays through final scaling; Game Brightness
  controls the scene independently through its game/UI ratio. Blended overlay
  transitions and unusual UI draws still require visual verification.
  No final-SDR inverse tonemap is used.

Display proxy settings
  The addon uses the standard renodx/SwapChainDeviceProxy boot setting.
  The temporary CoD4DisplayProxy key is ignored. It had diverged from the
  inherited key (CoD4DisplayProxy=0, SwapChainDeviceProxy=1), disabling the
  D3D9Ex startup bridge while the old value still appeared enabled in config.
  The addon control is labeled Use Display Proxy and requires a restart. This is the
  same shared RenoDX device proxy, not an additional CoD4 proxy implementation.
  DevKit Device Proxy / Proxy Mode is a separate development control. When the
  game addon owns the proxy, DevKit can report External device proxy is active.
  The known working ReShade setup disables the base runtime in ReShade.ini
  and uses ReShade2.ini on the proxy output; disabling the bridge removes that
  output. Do not interpret GENERAL/Disable=1 alone as a new ReShade failure.
  Current installed-addon recovery: both keys were set to 1 before restarting.
  DevKit confirmed D3D9Ex was restored (previously non-Ex), and the user
  confirmed ReShade returned. Standard-key cleanup above needs the next build.
  The user subsequently confirmed that using the original RenoDX proxy also
  resolved the launch hangs. Prevent Fullscreen now defaults enabled. Existing
  saved choices are retained; the previous all-overrides-off diagnostic is not
  the recommended final configuration.

Settings layout
  Matches the CODWAW/CODMW3x86 section layout: Tone Mapping (including peak,
  game/UI brightness and Gamma Correction), Color Grading (including the
  selected mapper's specialized controls), Bloom, Display Output, Performance,
  and Display Proxy. Sections remain contiguous when boot controls are added.
  Output Encoding and proxy controls are Advanced, as in the other CoD mods.
  The internal Engine Color Encoding control is hidden; its configured Gamma
  2.2 transport remains separate from the visible Gamma Correction control.
  CoD4OutputMode defaults to 2, which parses to scRGB encoding 5. Existing
  saved choices are retained. Setting keys and saved values are otherwise
  retained except for the retired HDRBoost key. Rebuild COD4 for the new UI.

Vanilla / Off
  Vanilla restores the original scene-copy clamp before native tint/bias and
  the original output clamp, while permitting standard user grading controls.
  Graded Vanilla remains bounded SDR; game/UI white are limited to 203 nits.
  The final composite, including late bloom and HUD, has a 203-nit ceiling
  independent of HDR Peak Brightness. SDR output keeps the normal SDR encoding;
  HDR10/scRGB retain their selected transport while carrying an SDR-range image.
  The shared blur also bounds Vanilla samples before accumulation, matching the
  original UNORM scene copy. The final output ceiling needs an addon rebuild.
  Preset Off resets the mapper to Vanilla, neutralizes grading and
  restores 203-nit scene/UI white. Resource clones and the selected output
  transport remain active; full bitwise vanilla equivalence is not claimed.
  With no valid injected buffer, the shader takes the original arithmetic path.

Retained engine support
  Raw Mouse Input defaults enabled. It retains native sensitivity, ADS, buttons,
  wheel, menus, focus handling and overlay capture. ReShade.log confirmed raw
  capture in single-player and also a signature-matched per-message execution-
  state call when the optional mouse lag fix was enabled by the user.
  WaW-specific native FPS/dvar/renderer scheduler addresses remain disabled.
  Optional windowed borderless and frame timing diagnostics remain available.
  GPU FP16-to-SDR readback blit, compatible SDR redirection and cached CPU
  conversion remain registered. CPU conversion is the last fallback, not the
  scene HDR path. A CPU-fallback execution has not been observed in this session.
  The nine original hashed WaW shader templates remain inactive .reference files.
  No WaW bloom blend callback is registered against an unverified CoD4 shader.

Build / install (user workflow)
  API/architecture: Direct3D 9 / x86
  Target: COD4; configure: clang-x86; build preset: clang-x86-debug
  From the repository root in an x86 Visual Studio developer environment:
    cmake --preset clang-x86
    cmake --build --preset clang-x86-debug --target COD4
  Output: build32/Debug/renodx-COD4.addon32
  Install/link it beside iw3sp.exe in:
    C:\Program Files (x86)\Steam\steamapps\common\Call of Duty 4
  ReShade must be the 32-bit addon-enabled D3D9 loader (d3d9.dll).
  Do not rebuild while the game has that addon loaded. Restart after installing.
  For DevKit investigation use the existing renodx-devkit.addon32. If needed:
    cmake --build --preset clang-x86-debug --target devkit mcp_bridge
  ToolsPath: repository bin; LivePath: src/games/COD4.
  Dumps belong in the game-local renodx-dev/dump, never beside editable HLSL.

Verification
  Passed: FXC ps_3_0 compilation of the full CoD4 HDR shader with PsychoV35;
  FXC ps_5_0 and DXC ps_6_0 display-proxy compilation. Shared ACES code emits
  its existing loop-variable shadow warning in FXC.
  Source register layout retains c50-c60. Native c5/c6/c7 and s0 are unchanged.
  Live DevKit proof: enabling a float clone for the scene-copy resource let
  values above 1 survive into the color-pass input (max RGB 1.2266/1.2119/1.1143,
  444 pixels above 1 in that live readback). This is not a frozen draw capture.
  The live clone remains enabled in the current session. Addon rules persist it
  after restart; the new HDR shader/output changes require the updated addon.
  Original SM3 bytecode/disassembly remain in renodx-dev/dump. The matching WaW
  original arithmetic was reused; no invented decompiler baseline was used.
  Final checks after user build/restart:
    - Inspect generated shaders.h for 0x71F3F9D1, 0xDB7372A5, 0x5D2568B1,
      0x2D49E498, 0x51906B83, 0x8713648C, 0x058CB879, 0xDFBDA465,
      0x57B82A98 and 0x6EFB71DE.
    - Confirm the addon replacement is active and its scene input is FP16.
    - Compare Vanilla + SDR at 203 nits with the original, especially dark areas.
    - Check RenoDRT, PsychoV35 and Pragmap highlights in a bright scene.
    - Check UI/Game brightness independently, fades, menus and translucent HUD.
    - Switch SDR/HDR10/scRGB and verify proxy format/color-space changes.
    - Check mouse behavior, focus changes, readback effects and resolution changes.
  No updated addon build or full HDR visual validation was run by the agent.

Single-player executable scan (installed Steam build)
  File: iw3sp.exe, PE32 x86, Direct3DCreate9 import present
  PE timestamp: 0x473CCEB0; entry point RVA: 0x01D013DB (.bind section)
  SHA256: 7aec4e2e3fa9ed188809d09fc08149c9024f6208e2f296149ffd0fc90757a2ed
  Preferred-image IAT addresses (not hardcoded by the mouse bridge):
    GetCursorPos              0x0065D2A8
    SetCursorPos              0x0065D2A4
    PeekMessageA              0x0065D234
    GetMessageA               0x0065D240
    SetThreadExecutionState   0x0065D1D0
  The .text section has approximately 8 bits/byte entropy and the entry point
  is in .bind, consistent with Steam-protected/encrypted code. Offline scanning
  does not prove the runtime call sites. No SP scheduler or execution-state
  suppression call site has been verified; inspect initialized runtime code
  before enabling or porting these native hooks.


Borderless and sight corrections
  Startup follow-up: enabling Prevent Fullscreen hung the rebuilt addon.
  Windows recorded AppHangB1, and Wait Chain Traversal found a blocked
  cross-thread SendMessage. Disabling SwapChainPreventFullscreen restored
  responsive startup and DevKit connectivity with the same addon/shaders.
  ApplyWindowedBorderless now refuses to change a window from a different
  thread. Present posts a registered message to the owner thread, where a
  thread-scoped WH_CALLWNDPROC hook applies both styles and position. At most
  one update is pending, and the hook is removed on thread replacement/unload.
  SetWindowPos also retains SWP_ASYNCWINDOWPOS. This handles synchronous style
  notifications as well as position notifications. The source correction needs
  user rebuild and verification with each override and on repeated launches.
  It has not been compiled or tested in the installed addon. The workaround
  currently leaves SwapChainForceBorderless=0, SwapChainPreventFullscreen=0 and
  SwapChainWindowedBorderless=0. Any of these options activates the old synchronous
  correction; disabling only Prevent Fullscreen does not protect a windowed
  launch when another override remains enabled. The native config.cfg
  r_fullscreen setting does not need to alternate as a workaround. Keep all
  three overrides off until rebuilding the asynchronous correction above.
  The user confirmed a second normal launch without changing r_fullscreen
  after all three overrides were disabled. Native r_fullscreen remained 0.
  Borderless positioning no longer exits early once the window is a popup.
  It checks the physical client origin/size on the D3D9 presentation path,
  handles retained non-client insets, and restores the thread DPI context.
  The live 3840x2160 window was at (3,22) on a (0,0) monitor with 288 DPI;
  moving the client origin to (0,0) fixed the reported top gap.
  The user confirmed the live sight fix for 0x5D2568B1. Its original output
  produced negative green/blue and alpha above one; the FP16 target exposed
  values that UNORM previously bounded. Only that lens shader now saturates
  its RGBA output. Captures showed finite values, not a NaN failure.
  The mechanically translated sight baseline compiled to the original exact
  instruction stream. The final HLSL matches the confirmed one-bit MUL_SAT
  bytecode change after stripping shader metadata comments.
  Aiming used unregistered 0xDB7372A5 instead of the existing tone-map shader.
  Its original DOF and grade operations were mechanically translated from the
  MCP disassembly; both color variants now call display_mapping.hlsli.
  The user confirmed that its live HDR replacement removed purple highlights
  and the major night-vision inversion; residual bloom tuning is separate.
  All source shader variants compile. Source changes to window positioning
  and permanent shader registrations require the user's COD4 rebuild/restart.

Night-vision glow follow-up
  The user confirmed that discarding only final glow 0x8713648C removes the
  remaining blobs. The discard diagnostic has been removed; bloom is active.
  0x2D49E498 restores bounded detector samples without clipping scene HDR.
  bloom.hlsli fits hot cores smoothly before blur and after final glow gain.
  Final glow RGB stays bounded so inverse-source screen factors cannot turn
  negative. The existing Bloom Strength slider now scales this glow pass.
  Soft core fitting alone did not satisfy the user's bloom-shape test.
  The latest live trial contracts the symmetric UV offsets in the captured
  late five-pair glow filter 0x51906B83 to 35%, preserving native tap weights.
  The shared eight-pair DOF filter 0x058CB879 is unchanged. User confirmation
  of this final bloom-radius adjustment is pending; do not call it validated.
  All six source replacements compiled and activated successfully in DevKit.
  LivePath is restored to src/games/COD4, not the scratch diagnostic directory.
  Permanent registrations and borderless correction need a COD4 rebuild.

AC-130 thermal camera
  The user requested SDR brightness and a softer sensor image for this level.
  Captures found optional spatial blur 0x058CB879 / 0xDFBDA465, composite
  0x57B82A98, and persistent previous-frame feedback 0x6EFB71DE. The spatial
  chain is absent in some camera states, so it cannot alone identify the level.
  These four replacements retain the captured original tap coordinates,
  weights, vertex tint, desaturation and alpha. History is not tone mapped twice.
  The feedback draw marks the camera active for the next frame using spare
  c57.w; its absence clears the flag on presentation. Verify this marker in
  other levels after rebuilding, including level transitions and menus.
  While active, the plain color pass uses a normalized nine-tap tent with a
  960x540 sensor footprint before the native thermal grade. This is deliberate
  added softening at the user's request, not a claim of exact vanilla blur.
  The native optional blur chain remains intact. HUD draws occur afterward.
  The camera bypasses RenoDRT/PsychoV35/Pragmap and user HDR expansion, restores
  SDR sample/output bounds, and caps proxy white at min(UI white, 203 nits).
  The selected display transport remains active; no HDR/SDR mode switch occurs.
  All ten ps_3_0 replacements and the ps_5_0 proxy compile with FXC. The user
  confirmed the live softer SDR test looks right. Automatic camera detection
  and the proxy white cap require the user's addon rebuild/install/restart.
  Follow-up: the temporary forced-SDR live test also softened other levels.
  DevKit LivePath has been restored to src/games/COD4 and all ten normal source
  replacements reloaded. The scratch/cod4-fixes/level-live binaries have also
  been recompiled WITHOUT RENODX_COD4_SDR_CAMERA=1 to prevent accidental reuse
  of the global override. The affected non-camera level had no 0x6EFB71DE draw
  in its 2147-draw snapshot. No dumped binaries were added to the source folder.

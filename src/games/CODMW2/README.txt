Call of Duty: Modern Warfare 2 - x64 single-player development port

Copied from CODMW3 (the x64 mod), with the source MW3 folder unchanged.
The captured x64 IW4 rendering path is ported; broader level/variant coverage
and engine-specific archive/filter hooks remain under development.

Installed executable scan
  iw4sp.exe: AMD64 / PE32+, Direct3D 9.
  Timestamp: 0x6AAAA257. SizeOfImage: 0x04942000.
  SHA256: 2f8c9cfda1b8c0fb308fd9719577154e8222fc7654f5e8f1bf54579bca69d805
  The addon checks the executable name, architecture, timestamp and image size.
  CoDCleaner.exe is a separate x86 utility and is not the addon target.

MW2-specific input and pacing port
  Native CL_MouseEvent: RVA 0x000CFC30, guarded by its actual 16-byte prologue.
  Its call at 0x0028EE87 passes the cursor x/y and legacy dx/dy in ECX, EDX,
  R8D and R9D. The function consumes R8D/R9D in the native mouse accumulator
  and returns whether relative capture/recentering is active.
  The inherited Plutonium-style path supplies WM_INPUT deltas at that boundary,
  preserving the game's sensitivity, ADS, native camera and menu behavior.
  Runtime input, focus, overlay capture and high-polling tests are still needed.

  Cbuf_AddText: RVA 0x001EE890, verified against the native screenshot command
  call at 0x00257CA7 and its MW2-specific prologue (critical-section index 0x24).
  Native com_maxfps dvar registration at 0x001FC7C8 stores its result in
  RVA 0x01325C28. The native limiter reads it at 0x001FBF2B / 0x001FBF4C.
  Smooth visible-frame pacing checks those instructions without rewriting them.
  The native FPS slider and shader-preload command use this guarded command
  queue. r_preloadShaders and snd_touchStreamFilesOnLoad exist in this build.

Targeted window-message stutter test (2026-12-08)
  Performance > Window Message Mouse Lag Fix defaults to Plutonium-style fix.
  Suppresses only ES_DISPLAY_REQUIRED from the verified window procedure call
  at RVA 0x294ABA (return 0x294AC0, import slot 0x31C380). The 16-byte instruction
  signature, exact executable identity and resolved import slot are checked.
  Other callers/flags use the original SetThreadExecutionState target.
  The existing atomic IAT installer publishes the call-through target first.
  This control is independent of raw input and the sound-stream cache.
  It targets a suspect seen around residual post-load spikes in the follow-up
  trace; its in-game benefit is not yet established. Rebuild/install, confirm
  [MW2 Message Fix] verified per-message SetThreadExecutionState fix installed
  in ReShade.log, then A/B the toggle in one unchanged loaded scene.
  Graphics presentation/driver waits remain a separate unresolved suspect.

Live D3D9 shader draw precompilation (2026-12-09)
  Performance > Live Shader Draw Precompile defaults to Enabled (Disabled is
  the A/B control). ETW trace analysis of the 87.06 ms / 56.95 ms first camera-
  turn gaps and direct RTX 4080 SUPER D3D9Ex probes established three causes:
  1. NVIDIA's D3D9 driver defers heavy nvgpucomp64 SASS compilation until a
     shader's first Draw* call (Create*Shader alone does not compile SASS), and
     compiled SASS is tied to the live IDirect3D*Shader9 COM object: releasing
     and recreating the same bytecode recompiles from scratch (explaining why
     Prepare All Native Shaders could not prevent the hitch and why mission
     restarts avoided it while quit/reload recreated it).
  2. IW4's r_preloadShaders defaults to 0 at startup (so common.ff's 1,018
     unique shaders are never enqueued before the first Present sets it to 1),
     its ring buffer at 0x144888AB0 holds only 768 entries without overflow
     checks, and R_PreloadShaders_Pump (0x140029070) stops after 1 draw per
     frame (cmp r15d, 1), taking 20-40+ seconds to drain a level.
  3. Live Shader Draw Precompile hooks ReShade init_pipeline on D3D9 to capture
     every live IDirect3DVertexShader9 and IDirect3DPixelShader9 created by the
     game (common.ff, mission FastFiles, and custom shaders), parses SM3
     dcl_* sampler types (2D/Cube/Volume) and CTAB shadowmap samplers
     (shadowmapSamplerSun + shadowmapSamplerSpot), and issues zero-area
     offscreen DrawPrimitiveUP calls to a private 4x4 scratch render target in
     batches during OnPresent with exact per-sampler D3DFMT_D24S8 hardware-PCF
     shadow variants, VS clip-plane variants, and full D3DSBT_ALL + RT0/DS
     state save/restore.
  Standalone D3D9Ex verification on the RTX 4080 SUPER reduced first-draw time
  for 40 VS + 200 PS from ~101.8 ms to 0.76 ms with exact state restoration and
  zero COM leaks.
  Build target: cmake --build build --target CODMW2 --config Release
  Copy build/Release/renodx-CODMW2.addon64 to the game folder, launch a
  mission, confirm [MW2 Live Shader Precompile] warmed ... in ReShade.log, and
  compare the first camera turn with Enabled vs Disabled.

All-native-shader preparation (2026-12-09)
  Performance > Prepare All Native Shaders is an optional main-menu action.
  It adds an all-game shader-creation pass alongside the existing native level
  preload. It does not replace engine shaders, issue synthetic draws, change
  render state or disable GPU completion waits. Driver acceptance is reported
  as submission; it is not a guarantee that all driver compilation has finished.
  D3D9 draw-state-dependent variants can still compile during gameplay.

  Generate the pack from this local installation:
    python src/games/CODMW2/pack_native_shaders.py "<game-folder>/renodx-dev/native-shaders.bin" "<game-folder>/zone"
  The script reads intact SM3 bytecode from IW4 v276 unsigned FastFiles and
  validates each unique shader using Windows D3DDisassemble. The manifest
  reports archive coverage, duplicates, rejected candidates and any failures.
  Extraction failures prevent replacing an existing pack. Signed multiplayer
  archives are excluded from this single-player/Spec Ops pack.
  The checked installation produced 4,604 shaders (4,267 pixel, 337 vertex)
  from all 52 unsigned single-player/Spec Ops archives; 44 signed multiplayer
  archives were excluded. The 9,549,940-byte pack contains original game data
  and is generated locally, not committed as part of the mod.

  After rebuilding/installing the addon, run the action at the main menu before
  loading a mission. It processes at most 64 shaders per frame with an 8 ms
  soft submission budget; an individual driver call can exceed that budget.
  Preparation can be cancelled. Device destruction cancels/clears pending work.
  Runtime pack size, count, profiles and token boundaries are checked before
  any shader is submitted. All created shader objects are released normally.
  The complete pack was accepted by a separate hidden-window NVIDIA RTX 4080
  SUPER D3D9Ex test: 4,604 accepted, zero rejected, no draws or Present issued.
  A focused harness compiled the production callback and checked the real pack,
  batching, cancellation, device cleanup, unsupported builds, malformed inputs
  and driver rejection. No game addon was built or installed by the agent.
  Verify ReShade.log reports [MW2 Shader Warmup] accepted 4604 / 4604, then
  reload the mission and compare its first camera turn in another trace.
  In-game hitch reduction remains unverified. Native r_preloadShaders remains
  enabled; its existing renderer-side pass warm-up is preserved.

Trace-guided cursor visibility fix (2026-12-09)
  Performance > Cursor Visibility Stutter Fix defaults to Cached; Native is the
  A/B control. The follow-up trace caught a 27.96 ms main-thread wait through
  Steam's ShowCursor hook, win32k/cdd and the NVIDIA kernel driver. The native
  cursor wrapper normalizes the display counter to -1 (hidden) or 0 (visible)
  on each invocation, needlessly toggling the hardware cursor twice when the
  desired visibility already matches the normalized counter.
  The fix targets only this executable's ShowCursor calls returning to RVAs
  0x28F0A6 and 0x28F0BD, through IAT slot 0x31C620. The complete 55-byte wrapper
  at 0x28F090 and the import slot are checked. A per-thread counter cache skips
  only the initial call when its previously normalized result and the current
  GetCursorInfo visibility agree. Transitions, suppressed cursors, query errors,
  disabled mode and unrelated callers retain the original API chain, including
  Steam's hook. No cursor or mouse-delta state is fabricated for other callers.
  Focused tests passed repeated hide/show, transitions, external visibility,
  suppressed cursor, query failure, unrelated calls and the Native toggle.
  Rebuild/install, check [MW2 Cursor Fix] verified redundant ShowCursor in the
  log, then verify camera motion, menus, overlay, alt-tab and level transitions.
  This change is source-only until rebuilt; in-game benefit is unverified.

  With the affinity fix active, a 60-second follow-up had p99 frame interval
  8.9271 ms and maximum simulation ready delay 4.7882 ms. Eight intervals over
  16.7 ms remained, all in the first 11.3 seconds; the largest was 55.09 ms.
  Separate native D3D9 draw/driver waits and a 22.41 ms DXGI Present wait were
  captured. Required GPU/cross-device synchronization is preserved. The already
  available HDR Proxy Frame Latency setting can test 2 Frames against 1 Frame;
  that queue change alone is not proof of eliminating these distinct waits.
  A second 60-second capture with 2 Frames had p99 8.8688 ms, maximum 34.8656 ms
  and four gaps over 16.7 ms, all before 11.024 seconds. A 22.53 ms Present wait
  remained. User reported no real large stutters after the initial hitch, and
  that restarting the mission avoids it while quitting/reloading recreates it.
  Warm-up and gameplay differences prevent attributing the change to queue depth.
  Keep the user's selected queue value; the source default remains 1 Frame.
  Cold mission-load attribution is deferred at the user's request.

Trace-guided simulation-thread affinity test (2026-12-08)
  Performance > Simulation Thread Affinity defaults to Relaxed; Native restores
  the original mask. Only the verified IW4 simulation/window thread's CPU-0 pin
  is relaxed. The render thread, process affinity and priorities are unchanged.
  On single-group systems, the simulation thread can use allowed process CPUs,
  excluding the render CPU when it is pinned and at least two CPUs remain.
  Custom masks and later external affinity changes are respected. Unsupported
  executables, window procedures and multi-group processes remain untouched.
  Hot unload restores the original mask if this addon still owns the override.

  The deeper same-scene trace found the simulation thread pinned to CPU 0,
  waiting ready for up to 21.34 ms while System/NVIDIA work occupied that CPU.
  Other gaps involved presentation and resource waits, so this is a targeted
  mitigation, not proof that all stutters are fixed. A focused actual-Win32
  worker test passed apply/restore, external-change protection, processor-group
  checks, destructor restoration and thread-exit cleanup.
  Build/install CODMW2 using the commands below, then check ReShade.log for
  [MW2 Affinity] simulation thread and compare Native/Relaxed in the same scene.
  Verify level transitions and capture another trace to measure ready delays.
  The live scheduling test needs no addon rebuild and ends when the game exits;
  the persistent setting requires the rebuilt addon. Runtime benefit is pending.

Trace-guided streamed-sound cache (2026-12-08)
  Performance > Sound Stream Cache defaults to Cached. Native is the A/B control.
  Dedicated MW2 hooks: FS_Seek 0x261A40 and FS_Read 0x2614A0, restricted to
  the sound worker's 0x2AF012/0x2AF023 return addresses. Six code signatures
  verify the call pair, function entries, filesystem stride/table and CRT layout.
  FS handle records are 0x130 bytes at RVA 0x1A8A650; names begin at +0x2C.
  Native FILE descriptor is +0x18; CRT table/limit RVAs 0x4071670/0x4071A70.
  Five live sound handles were checked against their actual archive ZIP metadata.

  The trace showed repeated sound seeks decompressing iw_07.iwd entries again
  from their beginnings. Fifteen of sixteen frame gaps over 30 ms in the
  correlated interval overlapped these bursts and main-thread waits.
  The new cache independently maps the current native archive and incrementally
  decodes each requested sound prefix once. Backward/repeated reads reuse bytes.
  Native ZIP/zlib state is never edited. Unrelated filesystem callers stay native;
  passthrough/disabled reads synchronize the native cursor before continuing.
  Prefix identity includes the current archive file identity, modification time,
  entry offset/sizes and sound name. Changed entries reset their cached decoder.
  Decode/allocation failures use native seek/read behavior. At most 32 MiB per
  sound and 256 MiB of decoded-sound reservations are cached; oversized requests
  fall back to native. Initial uncached prefix decoding still has its normal cost.
  This uses ReShade's existing buminiz decoder; no decoder DLL is required.
  The old MW3 runtime guards remain unchanged and continue rejecting this EXE.

  Completed focused checks: exact bytes for the three traced ambient sounds,
  forward/backward/random/EOF/reset/truncated-input reads, native metadata ABI,
  and cursor restoration for disabled reads, relative seeks and absolute seeks.
  Production signature checks match the supplied executable. No game addon was
  built/installed by the agent, and no engine hook was injected into the live game.
  After the user build/install, check ReShade.log for:
    [MW2 Audio Cache] verified IW4 sound seek/read hooks installed
    [MW2 Audio Cache] streamed-sound prefix reuse active
  Verify ambient loops/music/voices, level changes and the Native/Cached toggle.
  Repeat the same airport traversal and compare traces after warming the sounds.
  Live stutter reduction and audio behavior remain pending this runtime test.

Retained MW3 infrastructure
  scRGB display proxy, FP16 resource support, settings, GPU SDR readback blit,
  clone-copy chaining and CPU conversion fallback are retained.
  Windowed Borderless starts disabled; window positioning uses asynchronous
  SetWindowPos. Source DX9 dimensions and the readback handlers stay coherent.
  MW3 archive/sound-cache, CRT, minizip, renderer waits and native half-filter
  addresses are NOT MW2 addresses. Their old exact-build guards intentionally
  reject this executable; their controls are hidden/default-off while porting.
  Do not change those fingerprints alone to enable the old addresses.
  The optional MW3 decoder DLL has not been copied or installed.

Tone mapper preparation
  Selector: Vanilla, RenoDRT, PsychoV24, PsychoV35, PrismTM.
  PsychoV35 shares compression/cone/gamut controls and has its own purity.
  PrismTM uses the fixed curve/matrices from the existing CoD mods.
  Both new paths grade in linear space and leave gamma/encoding to the
  intermediate output pass. The captured 0x822A44B8 path now uses them;
  additional output variants remain inactive pending their own captures.

Captured rendering path (DevKit, 2026-12-07)
  Active color remap: 0x822A44B8, after the scene copy and before bloom/HUD.
  s0 is the full-resolution scene copy. Its FP16 clone preserves RGB above 1
  (observed up to 3.08), proving an upstream high-range source.
  Ported MW3 gamma-2 encode before original SDR-authored tint/bias, followed
  by decode to linear before the selected tonemapper/intermediate output.
  Tint coefficient luminance remains bounded to its authored SDR range.
  PsychoV35 and Prism use linear input/peak and post-map gamma/encoding.

  Exact captured shader matches enabled with CRC-only filenames:
    0x822A44B8: color remap / tone-map insertion, including vanilla fallback.
    0xD44356D9: action-triggered DOF + color remap; original DOF retained.
      Live gamma test confirmed by the user: brightness and blur look right.
      Plain and DOF variants share the entire MW2ColorRemap implementation,
      including gamma, grading, mapping and encoding.
    0x0B48BE20: hurt blur from the pre-remap scene copy, using that same
      complete mapping before original vertex modulation and fade.
    0xFD4788D4: blood-mask overlay with bounded coverage and SDR texture color.
    0xADA800C4: original bloom taps/tint with a soft bright-core shoulder.
    0x73C978D2: finite-safe 16-tap filter, original weights/order retained.
    0x2FE19554: matching 14-tap filter, original weights/order retained.
    0x95D04DFA: bloom apply, native alpha and user bloom strength; native
      gain gets the same soft shoulder before the user strength multiplier.
      User confirmed this bloom-only test removes the flat blobs. Night-vision
      grading and scene tone mapping remain unchanged.
    0x411AEC47, 0xAF7D4D6D: soft-particle feather/coverage and finite RGB.
  Bloom screen blending is converted to additive only for the targeted HDR
  draws; native draw scopes restore state without replaying the game draw.
  That restoration now uses D3D9 vtable hooks without requiring MW3's engine
  half-filter profile. The latter remains disabled for MW2.

  Original bytecode was dumped through DevKit into game-local renodx-dev/dump.
  SM3 decompilation was unavailable, so seven original baselines were strictly
  translated from MCP disassembly and loaded successfully before custom edits.
  Baseline/reference luminance means differed by about 0.018% in sequential
  live readbacks; these are not frozen-frame or pixel-exact comparisons.
  The initial addon registered zero game hashes; the subsequent eight-shader
  build activates injection and native bloom restoration. Current live files
  add a shared complete remap for normal/DOF/hurt and the blood overlay fix.
  Rebuild/install again to embed these ten current shaders and register the two
  added hurt hashes independently of inherited live D3D9 constant state.
  The old graded/encoded highlight reinjection caused a near-death brightness
  spike and was removed. The confirmed replacement uses original pre-grade
  scene highlights at full strength, before intermediate gamma/encoding.
  It preserves mapped RGB ratios and smoothly limits recovery to remaining
  display headroom; hurt tint/bias alone cannot qualify as source highlights.
  User preferred the full-strength replacement over the 10% test.
  Verify transitions, bloom, overlays, mapper controls and final peak.
  Uncaptured MW3 shaders stay inactive as .hlsl.reference templates.

  DevKit ToolsPath: C:\Users\ctied\Documents\renodx\bin
  DevKit LivePath: C:\Users\ctied\Documents\renodx\src\games\CODMW2

DPI scaling
  This executable has no embedded DPI-awareness declaration. At high desktop
  scaling, use the iw4sp.exe compatibility override: High DPI scaling override
  -> Application. This avoids Windows bitmap scaling and virtualized window
  dimensions. The local per-user HIGHDPIAWARE override is installed for the
  supplied executable path and applies on the next launch, without an addon
  rebuild. Keep the native game resolution equal to the monitor resolution;
  this machine currently uses 3840x2160 at 120 Hz. Verify fullscreen framing
  and borderless sharpness after restarting; runtime confirmation is pending.

Build and manual verification (user workflow)
  cmake --preset clang-x64
  cmake --build --preset clang-x64-debug --target CODMW2
  Output: build/Debug/renodx-CODMW2.addon64
  Install beside iw4sp.exe in the supplied Steam game folder, then restart.
  Do not rebuild while that addon is loaded. No addon build was run here.
  Confirm the MW2 addon title, exact-build guards, mouse activation, native FPS
  updates and proxy presentation in ReShade.log. Check mouse/buttons/wheel,
  ADS, menus, alt-tab, overlay input and representative traversal/load stutters.
  Additional shader variants, rebuilt runtime checks and the deeper archive/sync
  port remain pending.

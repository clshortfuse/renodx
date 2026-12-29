---
name: streamline
description: "Use when adding or debugging NVIDIA Streamline, DLAA, DLSS Frame Generation, DLSS-G, latest SDK/development DLL deployment, built-in Streamline/NGX visualizers, UI alpha validation, shared DLSS diagnostics/settings, temporal input discovery, camera matrices, jitter, depth, motion vectors, HUD-less capture, shared game capture adapters, paused FG status, or scene-transition failures. Defines the agent-driven workflow from gameplay snapshot to proven inputs and working DLAA plus FG with minimal user interaction."
argument-hint: "game/mod and current scene; infer installed paths and backend"
---

# Add DLAA and Frame Generation

## Boundaries

Own temporal input discovery, capture scheduling, shared integration, and manual
acceptance. Use `setup-game-mod-dev` for installation/build setup,
`swapchain-resource-analysis` for output/resource topology,
`debug-live` for live failures, `graphics-runtime-testing` for shared utility
regressions, and `review-code` for final source review. Read
[`docs/DLSS_WORKFLOW.md`](../../../docs/DLSS_WORKFLOW.md) before implementation.
This skill does not authorize DLSS Super Resolution where the game lacks native
resolution scaling. Do not copy a whole working game's integration.

## Interaction contract: the agent drives the investigation

The normal user handoff is **a running game in a representative 3D gameplay
scene**. From there, execute the workflow rather than asking the user to approve
each next step. This skill is an execution procedure, not just a checklist to
describe back to the user. Skills guide tool use; they do not themselves install
tools, grant permissions, or provide capabilities absent from the environment.

- Own setup verification, necessary development symlinks, focused builds,
  authorized Steam launch/relaunch, DevKit connection/device selection,
  snapshots, shader/resource inspection, debugger investigation, implementation,
  rebuild, and verification. Reuse existing permissions; request missing
  lifecycle authorization once rather than for every iteration.
- Use existing repository setup/build/deployment facilities. Inspect conflicts
  before modifying links; preserve unrelated addons and user files. Do not
  enable competing feature owners or silently change runtime configurations.
- Route debugger and Ghidra work to the verified game/module. Resolve target
  identity and addresses automatically rather than ask the user to calculate
  RVAs, supply stacks, click breakpoints, or inspect buffers manually.
- Continue safe work across stages without a new "continue" prompt. Report
  intermediate evidence concisely while performing the next available action.
  Stop only for necessary user interaction, missing authorization/capability,
  a genuine unresolved design decision, or a concrete failure requiring input.

- Infer executable, installation, addon links, architecture, and backend from
  metadata, Steam manifests, existing source, logs, and runtime evidence.
- Ask only for actions the agent cannot safely perform: loading a save,
  a specific movement/camera action, a visual judgment, or necessary permission.
  Do not repeatedly ask for information already available through tools.
- Once the user says they are in gameplay, capture and inspect it immediately.
  Do not end every successful query with a proposed next step: execute the next
  safe inspection and continue until a concrete blocker or meaningful handoff.
- Do not move the mouse or send gameplay input without explicit authorization.
  Do not restart workloads without authorization; record any game-specific
  standing close/build/Steam-relaunch permission in the task notes.
- Batch necessary observations into one short request, for example:
  "Stay still briefly, then move the character and pan the camera; tell me when
  each begins." Capture corresponding evidence; never infer motion semantics
  from a single still frame.

## Working record

Maintain one game-local `.dev/` Markdown record with the current stage, evidence,
input manifest, next agent action, exact blocker, and remaining user action.
Use the [input manifest](templates/input-manifest.md). Store captures and shader
dumps there, not in live-scanned shader roots. Keep this skill free of scratch
logs, process IDs, transient addresses, and executable-version catalogs.

## Procedure and gates

### 1. Establish a clean baseline

Inspect existing user changes and preserve them. Verify loaded addons and avoid
competing feature owners: identify any generic DLSS addon before changing it.
Enable DevKit when requested, verify links, and use focused Clang Debug builds.
Confirm the actual active rendering device, not merely device index zero.
Record supported backend, render/output sizes, and current scene.

#### Verify current SDK and development runtimes before feature testing

- SDK acquisition/version selection, extraction, development-versus-production
  layout and artifact identity belong to the managed `bin` setup workflow
  ([scripts/setup-dev-env.ps1](../../../scripts/setup-dev-env.ps1)), not each
  game adapter or an agent's one-off download commands. Use that setup entry
  point to provision/check NVIDIA tooling. If it does not yet support the
  required SDK, extend the existing setup workflow rather than creating a
  parallel downloader or manually replacing `bin/nvngx_dlss.dll`.
- The managed setup must expose the NVIDIA package version and explicit
  development/production runtime locations, preserve existing install/update
  semantics, and report provenance/versions so game deployment can select the
  right variant without guessing. Put the pinned version/download metadata in
  its authoritative setup manifest when adding support; this skill should then
  reference that manifest instead of maintaining a second version pin.
- Read `RENODX_STREAMLINE_MIN_VERSION` from the authoritative
  [managed tool manifest](../../../cmake/tool-versions.cmake); the setup script
  derives the official NVIDIA release URL and installs versioned development
  and production artifacts with `manifest.json` provenance. Check the official
  release listing for newer releases on future tasks and update that single
  pin when appropriate. Record the exact release selected; do not silently
  fall back to an older local DLL.
- The setup implementation downloads through direct command-line transfer and
  inspects the archive layout. For development/runtime validation, select its
  managed NVIDIA **development/debug
  runtime variant**, including the DLSS reconstruction DLL and the Streamline
  components actually needed by the selected integration. A Debug addon build
  does **not** make a production `nvngx_dlss.dll` a development DLL. If the
  selected archive lacks a required development binary, report that specific
  gap and obtain it from the corresponding official NVIDIA SDK; do not label a
  production binary as debug or guess a package path/version.
- Verify each selected binary's product/file version, architecture, source
  release and development/production provenance. Record its full SHA-256 when
  recording identity. The Streamline release number is not necessarily the
  version number embedded in its bundled DLSS binaries. Do not infer variant
  or currency from a filename, `bin/` location, symlink, or successful load.
- Deploy a documented compatible set of the required components. Do not mix
  arbitrary old/new interposers and feature plugins, or assume shared headers
  match newly downloaded binaries. Preserve game-owned runtimes and unrelated
  installs; updating vendored SDKs/submodules still requires repository-policy
  approval. Do not mutate a shared runtime target used by other running games.
  Use authorized target-only restart and verify the **actually loaded module
  paths and versions**, not just the intended deployment links.
- Enable/use the selected SDK's documented development logging and built-in
  visualizers. Deploying the development `nvngx_dlssg.dll` and Streamline
  plugins unlocks the NGX DLSS-G In-Game Visualizer (`Ctrl+Shift+V`), HUD
  indicator text (`Ctrl+Shift+T`, `ngxdlssg.json`, or `__NGX_SHOW_INDICATOR=1024`
  / `ShowDlssIndicator = 0x400`), and Streamline's `sl.dlss_g.dll` input overlay
  (`Ctrl+Shift+Insert`). Inspect their concrete errors alongside shared RenoDX
  status and previews before claiming acceptance. Record any unavailable
  development diagnostics explicitly. Production/release-runtime testing is a
  separate, named compatibility check, not a substitute for the development pass.
- Watch for **NVIDIA App / DRS DLSS overrides** (`Feature dlssg override
  enabled` in `sl.log`): they can silently substitute a cached **production**
  OTA snippet (`C:\ProgramData\NVIDIA\NGX\models\dlssg\...\*.bin`) over a
  locally deployed development `nvngx_dlssg.dll`, stripping the In-Game
  Visualizer (`Ctrl+Shift+V`) and HUD indicator text (`Ctrl+Shift+T`) even when
  Streamline skips plugin OTA (`SL_PRODUCTION not defined`). Always verify the
  actually loaded module path and `sl.log` `Loaded from path`, and disable the
  game's NVIDIA App / DRS DLSS-G override during development visualizer testing.

### 2. Capture and map the scene — immediate next step after "in gameplay"

1. Discover DevKit connections and select the one matching the verified game PID.
2. Inspect status; queue a normal snapshot and read its completed draw inventory.
3. Identify scene geometry, depth production/use, postprocessing, UI, and output.
4. Inspect detailed draws and follow resource identities through producers,
   copies, and consumers. Bound-but-unused descriptors are not input evidence.
5. Read shader declarations/disassembly for relevant passes. Resource names and
   formats are navigation aids, not proof of semantics.
6. Populate the manifest before implementing a capture path.

Record whether every trigger is unconditional, optional, or variant-dependent.
Verify another representative scene and relevant graphics-setting variants.
An optional DOF/bloom/AA pass is not a reliable sole producer of shared temporal
inputs. When a trigger disappears, inspect the current snapshot for the actual
producer before labeling the scene a menu/loading screen. Preserve an existing
user snapshot before queuing a replacement.

Do not assume advertised MCP tools are wired. If footprint capture reports an
unregistered callback, use ordinary snapshot capture and draw filtering; record
the tooling gap. Do not repeatedly retry the same unavailable tool. Retain full
error text and structured content. Omit dimensionTolerance when no relative
dimensions are requested. A caught input exception is not proof of a crash.

### 3. Prove each required input

| Input | Evidence to establish |
| --- | --- |
| Scene color | Appropriate reconstruction boundary, dimensions, sample count, representation, pre-UI status, and overwrite point |
| Depth | Actual source/channel, projection convention, reversed/forward depth, clear/background behavior, and camera correspondence |
| Motion | Producer, encoding, direction, units, jitter inclusion, camera versus object motion, and disocclusion behavior |
| Camera | Current/previous transforms, layout, multiplication convention, projection type, and matching frame |
| Jitter | Existing sequence or controlled application point, units/sign, and propagation to scene rendering |
| Exposure | Explicit exposure/pre-exposure policy appropriate to the actual reconstruction input; not a guessed mandatory texture |
| FG scene/UI | Last appropriate HUD-less capture, UI coverage/composition contract, and output representation |

Use stationary and moving observations to distinguish candidate meanings.
Derive quantities only from proven inputs and documented transformations.
Never silently substitute camera-only motion for object motion. Missing motion
or an unproven jitter application point is a design blocker to report, not an
invitation to claim DLAA/FG enabled.

Prefer GPU bindings. For CPU sources, trace from the consumed GPU data to the
producer; establish module/version identity, RVA/field layout, safe capture
event, lifetime, and frame association. Avoid a generic pointer-chain framework
unless actual independent consumers justify it.

### Repeatable GPU-first investigation

#### Default loop: build, attach, break, inspect the stack tree

1. Build/deploy the focused game Debug addon with symbols, then use the authorized
  running game and its verified module versions. Do not begin with broad binary
  string/symbol searches when an observed rendering operation provides an anchor.
2. Attach the debugger to that exact process. Set a focused breakpoint at an
  existing shader callback, resource/constant update, camera/renderer callback,
  or suspected decision gate relevant to the observed symptom. Inspect arguments,
  return values and the branch actually taken; distinguish a breakpoint that
  never fired from one that proved an absent value.
3. Capture the call stack at the hit, including thread, module bases and return
  addresses. Use it as the root of a bounded caller/callee tree in Ghidra.
  Decompile the actual engine/game ancestors and relevant producer branches,
  one justified edge at a time. Match live bytes and account for inlining,
  trampolines and render-thread handoffs before trusting inferred prototypes.
4. Use those findings to select the next breakpoint or producer-side data
  breakpoint, then inspect again. Do not replace this reasoned loop with repeated
  disassembly dumps, whole-program analysis or needle-in-a-haystack searches.
5. Record the observed stack, selected edges and proven condition; validate the
  resulting change through the same runtime path and DevKit visual previews.

Keep sessions bounded and detach explicitly without terminating the game. Never
kill/cancel an attached debugger as cleanup. Preserve unrelated breakpoints and
sessions. Noninvasive read-only inspection is useful for initial state, but does
not prove live arguments/returns or substitute for a hit when timing/selection is
the unresolved question. If invasive attachment is unsafe or unavailable, report
that concrete limitation and distinguish static/state evidence from hit evidence.

#### Use Ghidra for native engine discovery

When temporal-input provenance or a required engine control needs native
reverse engineering, use Ghidra alongside live inspection; do not spend repeated
debugger sessions manually disassembling functions instead of decompiling them.
Discover available Ghidra instances, verify the target module/build, and analyze
the observed producer, renderer scheduling methods and relevant callers/callees.
Do not reuse an unrelated game's program or disturb its analysis session.

Use the debugger to establish live addresses, bindings, values and timing;
use Ghidra to establish control flow, field accesses, calling conventions and
hook boundaries. For protected trampolines, follow the observed live destination
and verify that Ghidra's bytes match before trusting static analysis. Missing
IL2CPP metadata on disk is not a reason to defer Ghidra: combine loaded runtime
metadata with analysis of the resolved native methods. Export presence, aliases
and a familiar engine version alone do not prove an accessor or MethodInfo ABI.
Record the analyzed module identity, functions and evidence in the game record.
If Ghidra is unavailable or the matching code cannot be analyzed, state that
specific blocker rather than silently replacing this step with disassembly loops.

#### Draw-seeded CPU provenance for the mapping table

1. Select an observed draw that consumes the candidate input. Break in its
  existing shader callback or use DevKit's matching constant-update breakpoint;
  do not add a game-local logging/probe framework merely to obtain a stack.
2. Capture the live stack and module identities. Follow engine/game callers from
  that specific operation instead of starting with broad Ghidra searches.
3. Distinguish draw submission from input construction. Locate the corresponding
  constant-buffer map/update/upload and trace its source to the matrix/resource
  producer, accounting for render-thread staging or deferred command recording.
4. Compare the producer's values and layout with the observed GPU bytes. Use
  Ghidra at the observed functions to establish transform direction, projection,
  history fields, and call timing. CPU reverse-engineered provenance is strong
  evidence; stationary values alone are not the only available proof.
5. Add the result to the mapping table with its stable GPU binding, interpretation,
  CPU proof locations/version, and repeatable breakpoint/trace steps. Retain CPU
  addresses as investigation evidence unless runtime use is independently needed.

- Start from the consumed GPU binding: record shader hash/stage, register/space,
  buffer-relative byte range or texture subresource, producer, and consumer.
  Runtime pointers, PIDs, and draw indexes are capture-local evidence, not mappings.
- Use the live debugger to inspect existing capture/binding callbacks and step
  through resolution and interpretation. Verify values rather than infer camera
  or motion semantics from names. Keep only task-owned breakpoints and remove
  them afterward; preserve user breakpoints and unrelated debug sessions.
- Reproduce observations in stationary, camera-moving, and object-moving cases
  where applicable. Record scene/actions, capture identity, expected relationship,
  observed values, and how to repeat the inspection after a fresh launch.
- Prefer GPU-derived camera/motion sources for patch resilience. Evaluate GPU
  sources before selecting CPU hooks. CPU remains acceptable when no reliable
  GPU alternative exists, including required control before GPU submission;
  record the missing capability and evidence supporting that decision.
- **CPU investigation is not a runtime dependency.** Freely use live CPU
  debugging, upload-call tracing, IL2CPP/engine metadata, and Ghidra static
  analysis to understand how the game constructs GPU inputs. Trace backward
  from the consumed buffer to its CPU producer when useful; do not postpone
  that investigation merely because GPU runtime capture is preferred.
- Prefer consuming proven GPU bindings in the final mod even when CPU reverse
  engineering established their meaning. Introduce version-sensitive CPU
  runtime dependencies only for a demonstrated need, such as applying jitter
  before rendering in a game without a suitable existing mechanism. Distinguish
  investigation-only addresses from retained runtime hooks in the manifest.
- Keep a compact playbook alongside the input manifest: prerequisites, exact
  inspection steps, acceptance checks, and failure interpretation. Re-run it
  after implementation and distinguish discovery evidence from runtime acceptance.
  A shader hash is also version-sensitive; validate its binding/semantic contract
  rather than treating either GPU hashes or CPU offsets as universally stable.

### 4. Implement the smallest shared capture contract

#### Wire live DevKit validation before reconstruction

Use **NVIDIA's built-in Streamline and NGX DLSS-G visualizers** as the standard
verification path for Streamline/DLSS-G inputs (`HUDless`, `UI Color and Alpha`,
`UI Alpha`, `Motion Vectors`, `Depth`, `Distortion`):

- **NGX DLSS-G development build (`nvngx_dlssg.dll`):**
  - Open the **In-Game Visualizer** with `Ctrl+Shift+V` (keybinds may be
    overridden via `ngx_keybinds.json`). Use `F5` to switch modes (for example,
    `Test - UI Hints`), `F7`/`F8` to cycle subviews (`HUDless Texture`,
    `UI Color and Alpha`, `UI Alpha`), `F6` for the output thumbnail, and
    `Ctrl+Shift+F` to toggle fill screen.
  - Toggle the **HUD indicator text** with `Ctrl+Shift+T` (or configure
    `ngxdlssg.json` / `__NGX_SHOW_INDICATOR=1024` / `ShowDlssIndicator = 0x400`)
    to confirm `- Hudless`, `- UIAlpha: Yes(1)` vs `Yes(4)`, and `- UIR`.
- **Streamline (`sl.dlss_g.dll`):**
  - Use `Ctrl+Shift+Insert` (`visualize-inputs`) for Streamline-side quad
    overlays when checking Streamline-tagged inputs.
  - Note: `sl.dlss_g.dll`'s `debug.cs` does not bind/visualize single-channel
    `kBufferTypeUIAlpha` (its `t3` quadrant remains black). Validate
    `kBufferTypeUIAlpha` with `nvngx_dlssg.dll`'s `Ctrl+Shift+V`
    (`Test - UI Hints` → `UI Alpha`) together with `sl.log`
    (`HasAlphaUI = 1, UIChannels = 1`).
- Do **not** build custom ad-hoc visualizers, one-off preview shaders, or
  offline EXR-to-PNG visualization scripts when NVIDIA's built-in visualizers or
  existing shared RenoDX debug views already cover the target input. Reserve raw
  resource dumps/offline inspection for lower-level format or pipeline
  root-cause work that built-in visualizers cannot expose.

As soon as candidate depth/motion/camera inputs can be captured, publish them
through the existing shared reconstruction debug/tagged-resource provider and
DevKit controls. Do this before spending repeated capture cycles trying to prove
coverage solely from shader counts, EXR statistics or offline inspection. Use
the current shared provider APIs; inspect their actual contracts rather than
creating game-local debug controls or a parallel visualization framework.

Make live depth, motion and alignment/dynamic-object previews available for the
user to judge during camera and character movement. When controlled jitter is
implemented, expose its existing control/status and preview path as well; do not
enable unproven jitter merely to fill a debug selector. State which inputs are
native/raw versus decoded/converted, the displacement scale/convention, and
whether jitter is actually active. Keep debug publication usable with DLAA/FG
Off, so validating inputs does not depend on successful vendor evaluation.

Select the requested preview through DevKit when authorized and ask for a brief
visual judgment of depth continuity, motion direction, moving-object coverage,
alignment and jitter stability. Restore the prior debug output after the check.
User visual feedback complements producer/encoding/frame-identity evidence; it
does not replace it. If a preview is unavailable, wire the existing shared path
or report the exact missing capability instead of silently skipping this gate.

Describe inputs as **trigger + location + interpretation + capture lifetime +
frame association + consumer**. Reuse existing shader callbacks and state APIs;
do not introduce a parallel shader registration or command scheduling system.

- Shared code owns binding mechanics, copies/synchronization, common conversion,
  temporal submission, and status. Game code owns locations and proven semantics.
- Declare supported device APIs through the shared integration at module load.
  That owner must establish its required tracking/subscriptions before recording
  begins and balance them at detach. Developers must not need to know when to
  set `use_snapshot`, enable constant-buffer shadows, or snapshot/restore around
  vendor evaluation. If a shared path requires these, fix that owner's setup;
  do not patch every game with low-level flags. API registration must reject
  unsupported paths rather than advertise unimplemented backend contracts.
- Use the shared provider/settings path for requested-versus-actual status,
  retained suspension, rejection reasons and recovery reset. Do not copy a
  game-local status enum, status UI, or pause state machine into the next mod.
  Reuse `mods/dlss_settings.hpp` and the shared reconstruction integration where
  supported; do not author ad-hoc DLAA settings with `utils::settings` in the
  game. Shared toggle/model/status definitions remain authoritative. Extend an
  existing shared owner if needed instead of adding parallel game-local controls.
  Promote proven reusable behavior into existing shared owners, not a new
  framework. Keep game hashes, pass scheduling, motion decoding, coordinate
  conventions and engine hooks local unless independently proven reusable.
- A register lookup must resolve the backend's real binding forms, including
  D3D12 root CBVs and descriptor tables, preserving buffer offset/range.
- Do not rely on internal storage or on per-stage push-state allocation to prove
  a canonical D3D12 root binding absent. Shared owners establish their state
  tracking requirements before Use; adapters supply supported APIs and mappings.
- Keep uncommon game decoding local. Extract only demonstrated common behavior;
  no one-use private wrapper chains or speculative universal render graph.
- Establish resource overwrite/retirement and cross-API ownership before keeping
  handles beyond the capture callback. ReShade addon API calls do not emit events.

### 5. Establish working DLAA first

Capture a coherent input set, apply controlled jitter if needed, evaluate through
existing shared infrastructure, and replace output at the proven scene boundary.
Verify evaluation success AND that its output is consumed/displayed. Check
moving objects, camera motion, disocclusion, scene cuts, and resource changes.
Do not treat DLL loading or a selected On control as acceptance.

DLAA-first is an implementation sequence, not a scheduling dependency. Depth,
motion and camera production must remain usable when DLAA is Off, evaluation
fails, or an optional reconstruction effect does not run. Share coherent input
data, not a requirement that FG wait for a successful DLAA evaluation.

### 6. Add FG using the same temporal inputs

Prove HUD-less/UI capture and presentation topology separately. Preserve the
application queue/list versus independent output-worker ownership. Host input
preparation, D3D12 evaluation, and generated-output presentation are distinct
stages; do not flush a worker-owned immediate list from application callbacks.
Keep CPU simulation/frame markers associated with actual rendered frames.

Prove same-HWND ReShade runtime/input ownership as well as graphics ownership.
One visible output must not acquire competing overlay/input runtimes. Establish
host/output roles from creation and event contracts, never private-data markers
alone. Match CPU camera snapshots to rendered GPU data; the newest CPU snapshot
may belong to a later frame. Do not hide mismatches by loosening tolerances.

### 7. Make failure visible and validate

Use **both** NVIDIA development-runtime diagnostics/built-in visualizers
(`nvngx_dlssg.dll` `Ctrl+Shift+V` / `Ctrl+Shift+T`, `sl.dlss_g.dll`
`Ctrl+Shift+Insert`, and `sl.log`) and the existing shared RenoDX DLSS
debug/tagged-resource/DevKit path; neither replaces the other. Prefer those
built-in vendor visualizers over custom visualizers or offline EXR-to-PNG
scripts whenever they cover the input under test (including `UI Alpha` and
`HUDless Texture` via `Test - UI Hints`). An On checkbox, a generic success log,
raw EXR dumps or a custom ImGui status panel is not a substitute for that
shared diagnostic integration.

Install shared status UI before live feature testing. Show requested mode
separately from actual state: Off, Paused with a reason, Ready without generated
frame evidence, Active with generated frame evidence, or Failed. Mark waiting only for established
normal absence, not indefinite operational failure. Log required-operation
failures and assert proven developer invariants at their origin; do not assert
merely because a menu/loading frame lacks temporal inputs. Failed or incomplete
capture must never be reported as successful evaluation.

For temporary invalid/missing inputs, preserve the requested On setting and
pause interpolation using `eOff` plus `eRetainResourcesWhenOff`, null invalid
resource tags, and reset interpolation history on recovery. Do not call
`slFreeResources`, unload the plugin, or recreate the swapchain for a temporary
gap. Explicit user Off and fatal/device-loss handling are separate operations.
Follow [NVIDIA DLSS-G section 6.4](https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuideDLSS_G.md#64-disabling-frame-generation).
An SDK Off log alone does not prove resource teardown. Persistent missing inputs
in gameplay remain an investigation task, not successful pause acceptance.

Report distinct evidence checkpoints: **compiled**, **deployed**, **loaded**,
**evaluated**, **output consumed**, **generated frames reported**, and **user
visually accepted**. Never collapse a successful build/submission into "fixed".
Record coverage for camera movement, moving objects, optional-pass absence,
scene changes, pause/resume, UI, resize and enable/disable independently.

Use focused Debug builds and manual game verification; shared utility changes
need focused native regressions under their guidance. Do not create game-local
automated harnesses without an explicit request. Record enable/disable, scene
transition, camera cut, resize, and supported-mode results and remaining limits.

## Tooling improvements

When inspection cannot answer a necessary question, state it precisely before
adding tooling: missing binding provenance, resource producer, constant-buffer
range, cross-frame value comparison, or capture completion/generation evidence.
Extend the existing shared DevKit/MCP path with useful errors and focused tests,
not one-off game discovery hooks. Do not advertise a working capability until
its production callback is wired and exercised. Resume game discovery after
the tooling gap is closed or a supported alternative is established.
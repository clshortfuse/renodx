---
name: setup-game-mod-dev
description: "RenoDX workflow for setting up or resuming game mod development, selecting a minimal scaffold instead of copying generic template baggage, auditing backend capabilities and unused settings, Clang debug builds, DevKit, MCP bridge, official ReShade installation, Lilium analysis shaders, metadata, descriptive shader naming, and dump/decompile/recompile validation. Use when starting a new src/games/{game} mod, continuing addon work, choosing template capabilities or common.hlsli wiring, configuring DevKit, or validating a decompilation."
argument-hint: "game title/folder, install path, graphics API, and fresh vs continuing"
---

# Setup Game Mod Development

Set up **RenoDX mod development for a specific game**. Cover the local toolchain, DevKit/MCP inspection, game-folder ReShade/addon links, and the initial or continued `src/games/{game}` workflow.

Before planning, reviewing, creating, or editing RenoDX-authored C++ under
`src/` outside `src/games/**`, read `docs/CXX_STYLE.md` in full and follow it. Loading an instruction
that references the guide is not a substitute for reading the guide itself.

Focus on the **development environment and mod scaffold**. For swapchain/resource tracing, HDR source proof, resource upgrades, or rejecting final-SDR inverse-tonemap approaches, use `swapchain-resource-analysis`. For shader-side tonemap/LUT math after the target pass is known, use `handle-sdr-tonemap-lut`.

## Related skills and scope

| Need | Use |
|---|---|
| Create/resume a game folder, build targets, link ReShade/addons, configure DevKit paths | This skill |
| Trace final output, resource formats, swapchain proxy, `SwapChainPass`, SDR/HDR output toggle, or HDR source proof | `swapchain-resource-analysis` |
| Edit the proven game shader for RenoDRT/PsychoV/LUT bridge math | `handle-sdr-tonemap-lut` |

Keep this skill focused on getting the mod development environment and baseline workflow ready. Record enough facts for handoff, but do not duplicate the specialized swapchain/resource or shader-math workflows.

## Boundaries

### User workflow preferences

These preferences apply to RenoDX game-mod work unless the user explicitly changes them in chat.

- The user builds and installs game addons. Prepare source changes and provide the exact build target, preset, and output path. Treat addon build steps below as a handoff to the user, including compilation-only CMake targets. Do not ask the user to close the game for an agent-run build or installation.
- Always check the RenoDX DevKit MCP first (`renodx_list_connections`, `renodx_connect`, `devkit_status`, snapshots/draws/shaders/resources) when investigating live runtime behavior, clamping shaders, FMVs, or resource/output issues in a running game — do not guess from static files or logs alone when DevKit is available.
- Use RenoDX DevKit MCP, repository inspection, and command-line tools for investigation and verification. Computer use, desktop screenshots, mouse input, and keyboard automation are disabled by user preference.
- Continue authorized investigation and fixes without routine confirmation questions. Ask only when a required decision or permission is genuinely missing.
- Keep changes scoped to the requested game and preserve existing work. Report which changes are active through DevKit and which require the user's build and installation.

- Keep changes local to one `src/games/{game}` folder unless cross-mod work is explicitly requested.
- Keep repo-local investigation dumps, captures, decompilations, and scratch notes under `src/games/{mod}/.dev/`. Do not suggest an ambiguous repo-root temporary folder. The dot-prefixed child is excluded from normal mod compilation and DevKit live scanning.
- Do not change global CMake presets, CI workflows, vendored dependencies, or external submodules.
- Use `src/games/generic` as a reference, not a mandatory whole-folder template.
   Apply the capability inventory below before retaining any scaffold behavior.
- Use the CMake target named after the mod folder; the output artifact is `renodx-{mod}.addon64` or `.addon32`.
- Use the `devkit` and `mcp_bridge` targets for local inspection; their debug outputs are `renodx-devkit.addon64` and `renodx-mcp-bridge.exe`.
- Prefer Clang CMake presets for real development builds. Use VS Code CMake build integration when available, but select the `clang-*` configure/build presets. Treat `ninja-*` and `vs-*` presets as workflow testing paths only, not normal mod development paths.
- Do not build a game addon while that game is running with the addon loaded; the DLL can be locked.
- Do not put dumped `.cso` files in `src/games/{game}`. They can shadow editable HLSL during live shader loading.

## Required setup facts

Collect or infer these before editing files or changing a game folder:

| Fact | Notes |
|---|---|
| Work mode | `continue` if `src/games/{game}` exists or the user says resume; `fresh` otherwise. |
| Mod folder id | Lowercase folder name under `src/games`, usually no spaces. |
| Game title | Human-readable metadata title. |
| Game binary folder | The folder where ReShade and `.addon64`/`.addon32` files must load from. Infer from metadata when possible, but verify because it may be a subfolder such as `...\Binaries\Win64`. |
| Executable/process | `game_exe` or `process_name` for metadata and runtime checks. |
| Graphics API | Usually `d3d11`, `d3d12`, or `vulkan`; affects loader DLL naming and shader targets. |
| Architecture | Usually `x64`; use `.addon32` only for 32-bit games. |
| Swapchain/output state | Optional early fact: known swapchain format/color space, especially RGBA8U/UNORM bottlenecks or existing HDR/scRGB/PQ paths. |
| Proxy/resource need | Optional early fact: whether evidence suggests a RGBA16F proxy, resource upgrade, `SwapChainPass` output shader, or output preset cbuffer is needed before shader-side tonemap work. |
| Store ids | Steam/GOG/Microsoft/Nexus ids if known. |
| Loader name | Default is often `dxgi.dll`; honor `deploy.reshade_preferred_name` or game-specific requirements. |
| ReShade state | Whether the game folder already has a ReShade loader DLL, `ReShade.ini`, and `ReShade.log`. |

Before asking for missing facts, read `src/games/{mod}/metadata.json` when it exists. Use `deploy.steam_appid`, `deploy.game_exe`, `deploy.process_name`, `deploy.api`, `deploy.architecture`, `deploy.reshade_preferred_name`, and `deploy.detection.default_install_paths` to reduce guessing. If `steam_appid` is present, resolve the local Steam install by reading Steam `libraryfolders.vdf` and `appmanifest_{appid}.acf`, then use `game_exe`/`process_name` to locate the binary folder. Steam metadata alone usually resolves only the install root; still ask when executable metadata is missing, the game is not locally installed, or multiple executable matches make the injection folder ambiguous.

## Expected agent output

When invoked, produce or maintain these sections in the response or working notes:

1. **Setup facts** - game folder, install/binary folder, API, arch, and mode.
2. **Existing state** - mod folder files, metadata, registered shaders, current build artifacts, and relevant scratch/verification notes.
3. **Build plan** - exact Clang debug CMake targets (`devkit`, `mcp_bridge`, `{mod}`) and any game-shutdown requirement.
4. **Game-folder install/link plan** - official ReShade setup state and loader DLL, Lilium's HDR analysis shaders, plus DevKit/game addon symlink targets; list conflicts instead of deleting unknown files.
5. **DevKit plan** - MCP connection, tools path, live shader path, snapshot, draw/resource/shader inspection steps, and any handoff needed for swapchain/resource proof.
6. **Baseline plan** - original capture, dump/decompile location, original-versus-recompiled assembly comparison, editable HLSL location, and 1:1 live baseline validation.
7. **Verification checklist** - target built, files generated, addon loaded, shader replacement active, runtime output validated.

## Continue an existing mod

Use this path when `src/games/{mod}` already exists.

1. Inspect the existing folder:
   - `metadata.json`
   - `addon.cpp`
   - `shared.h`
   - existing shader replacements and includes
   - committed `README.md`, verification/dev notes, or repo memory if present
2. Treat the folder name as the build target unless CMake target listing proves otherwise.
3. Preserve existing shader registrations and settings unless the user asks to replace them.
4. Rebuild only the smallest relevant targets:
   - `devkit` and `mcp_bridge` if inspection tooling changed or is missing
   - `{mod}` for the game addon
5. Refresh only the game folder artifacts needed for this session:
   - install or update the ReShade loader with the official setup CLI if missing or outdated
   - `renodx-devkit.addon64` or `.addon32`
   - `renodx-{mod}.addon64` or `.addon32`
6. Point DevKit live shaders at the existing mod folder only if it is clean of dumped binaries and unrelated scratch files.
7. Keep concise build/runtime checks in the agent response or existing committed mod docs when setup knowledge changes.

## Start a fresh mod

1. Establish the supported API and capability inventory below, then create
   `src/games/{mod}` using only the required parts of the reference scaffold.
2. Keep the first scaffold minimal:
   - `addon.cpp`
   - `shared.h`
   - `metadata.json`
   - shader files only after a real target shader is proven
3. Update exported addon text in `addon.cpp`:
   - `NAME` should identify RenoDX for the game.
   - `DESCRIPTION` should identify the game-specific module.
4. Create `metadata.json` with the schema, `id`, `title`, `status`, optional `summary`/`tags`, and `deploy` fields such as `game_exe`, `api`, `steam_appid`, and `architecture`.
5. Let the top-level CMake auto-discover the mod through `addon.cpp`; do not edit global CMake just to add a game folder.
6. Build the new mod target before adding shader complexity.
7. Add shader registrations only after DevKit identifies stable target shader hashes.

### Required scaffold capability inventory

Record this table in the task notes and summarize it in the mod PR description.
Review the complete new addon, shared layout, includes, and proxy shaders, not
just the author's custom shader edits. Copying code from generic or a working mod
does not prove that the new game needs it.

| Retained capability / symbols | Game evidence and consumer | Decision | Verification |
|---|---|---|---|
| Actual backend(s), shader profiles, buffer binding | Metadata plus runtime device/shader evidence | Keep only supported paths | Build/runtime check per advertised backend |
| Callbacks, parsing, compatibility flags, tracking | Reachable operation and required consumer | Keep / omit / unresolved | Registration, use, cleanup, observed behavior |
| Proxy shaders and resource upgrades | Identified resource/pass and format limitation | Keep / omit / unresolved | Captured resource/output evidence |
| Settings and shared fields/macros | Setting → field → shader or C++ consumer | Keep / omit / unresolved | Neutral default, reset, observable effect |

- A D3D11-only game should not inherit OpenGL detection, GLSL parsing, UV flipping,
   D3D12 proxy entries, Vulkan handling, or other backend-specific work without
   evidence it supports those paths. OpenGL mods may need that code; the rule is
   evidence-based selection, not a blanket ban on an API.
- Remove copied behavior as a coherent unit: callback registration/unregistration,
   implementation, includes, settings, fields/macros, and shader consumers. Check
   layout alignment and all consumers before deleting a shared field.
- Do not retain generic format/size selectors, diagnostic dump paths, broad
   resource upgrades, forced cloning, or binding/compatibility flags just because
   the template enabled them. Identify the specific game requirement first.
- Every visible control needs a real consumer. Unused controls and arbitrary
   encoding/color-space switches are not a useful starter UI. Keep engineering
   rationale in notes or code comments, not user-facing labels/tooltips.
- A game-local `common.hlsli` can provide shared layout/library wiring and genuinely
   reused game logic. Prefer existing RenoDX helpers; do not duplicate the shader
   library or create single-use wrappers. Record domains at the integration point;
   a helper include cannot establish the game's source signal or LUT semantics.
- Unknown need is `unresolved`, not permission to ship every template feature.
   For a new scaffold, omit optional unproven behavior. For an existing mod,
   investigate before removing potentially required compatibility paths.
- Before handoff, recheck the inventory against the final source and include list.
   A shorter `addon.cpp` that merely hides the same baggage in headers is not a
   reduced scaffold.

## Local toolchain and build setup

Clang debug is the default path for mod development builds.

| Architecture | Configure preset | Development build preset |
|---|---|---|
| x64 | `clang-x64` | `clang-x64-debug` |
| x86 | `clang-x86` | `clang-x86-debug` |

When working on mods, assume debug build artifacts. Use release presets only for explicit packaging/deploy requests, not normal development or DevKit iteration. Do not use `ninja-*`, `vs-*`, or ad-hoc build folders for real mod development; reserve them for workflow testing or explicit user requests.

1. Ensure repo-local shader tools exist in `bin` when DevKit decompilation or DXC isolation is needed:
   - `dxc.exe`
   - `dxcompiler.dll`
   - `cmd_Decompiler.exe` (3Dmigoto's useful but best-effort DXBC decompiler)
   - optional SPIR-V tools
2. If tools are missing, run the repo setup script from the repo root with install/update intent.
3. Build these targets for live inspection:
   - `devkit`
   - `mcp_bridge`
4. Build the game target named `{mod}`.
5. If a build fails because the output `.addon64`/`.addon32` is locked, stop the game and rebuild; do not work around it by renaming random artifacts.

## Game-folder ReShade installation and addon links

Install the ReShade loader with the official setup executable using its headless CLI. Always use symbolic links for RenoDX development addons, including DevKit and game addons. Verify the link target after creation. If link creation fails, report the failure and stop; do not silently fall back to copying. Copy an addon only when the user explicitly requests a copy or deploy-like installation.

1. Resolve the **game binary folder** from metadata when possible. Prefer `deploy.detection.default_install_paths`, then Steam `deploy.steam_appid` via local `appmanifest_{appid}.acf`, then locate `deploy.game_exe`/`process_name` under that root. Do not assume the Steam install root is the injection folder.
2. Check for existing loader/addon files:
   - ReShade loader DLL, usually `dxgi.dll`
   - `ReShade.ini`
   - `renodx-devkit.addon64`/`.addon32`
   - `renodx-{mod}.addon64`/`.addon32`
3. If a loader target exists and does not identify itself as ReShade, report it as a conflict instead of deleting it. The setup script may replace a legacy RenoDX-created ReShade symlink with an official installation.
4. Use `scripts/setup-reshade.ps1` against the game binary folder to install/update ReShade through the official full-add-on setup CLI and configure `ReShade.ini`.
5. Ensure Lilium's ReShade HDR shader suite is installed under `reshade-shaders`; `scripts/setup-reshade.ps1` installs it when missing, and `-UpdateShaders` refreshes an existing installation.
6. Link the DevKit addon from the active build output.
7. Link the game addon from the active build output.
8. Launch the game and confirm `ReShade.log` shows both addons loaded and Lilium's HDR/SDR analysis effect compiles.

### If the game folder has no ReShade yet

First use `scripts/setup-dev-env.ps1 -Update` or `-Install` to download the official ReShade setup executable **with full add-on support** into repo-local `bin`. Then use `scripts/setup-reshade.ps1` against the resolved game binary folder before linking addons. If a mod folder already has metadata, prefer `scripts/setup-reshade.ps1 -Mod {mod}` so the script can infer the Steam install and loader defaults from `metadata.json`.

The script currently does useful development setup tasks:

- invokes the official ReShade setup executable with `--headless`, the game executable, and the selected `--api`; this performs architecture detection and writes a real loader DLL such as `dxgi.dll`;
- updates an older official ReShade installation with `--state update` and replaces a legacy ReShade loader symlink created by the old RenoDX workflow;
- preserves the installer-created `ReShade.ini`, or copies `%ProgramData%\ReShade\ReShade.ini` only when the installer did not create one;
- updates `EffectSearchPaths` and `TextureSearchPaths` in `ReShade.ini` for the game folder and common ReShade shader folders.
- installs Lilium's ReShade HDR shader suite when its HDR/SDR analysis effect is missing; pass `-UpdateShaders` to refresh an existing copy.
- writes `[renodx-dev] ToolsPath` to the repo `bin` folder and `[renodx-dev] LivePath` to `src/games/{mod}` when `-Mod` resolves an existing mod folder, otherwise to the game folder's `renodx-dev\live` path. This avoids starting DevKit with no tools directory configured.

If setup reports that the official full-add-on ReShade setup executable is missing, rerun `scripts/setup-dev-env.ps1 -Update`, then rerun the game-folder setup. Do not fabricate, copy, or symlink a loader DLL.

Treat these as script limitations unless the user asks to change it:

- it defaults to `-LoaderName dxgi.dll`, which maps to the setup CLI's `--api dxgi` option;
- it leaves an existing non-ReShade loader DLL untouched and reports the conflict.

The official setup executable detects x86/x64 from the target game executable. For a non-`dxgi.dll` loader or a game that needs `deploy.reshade_preferred_name`, pass `-LoaderName` explicitly and still report any existing non-ReShade conflict.

Pass `-LivePath <path>` when the DevKit live shader directory should differ from the mod folder or game-local `renodx-dev\live` directory.

## DevKit MCP setup

When the game is running with DevKit loaded:

1. Connect to the DevKit backend. If multiple connections exist, select the one for the target game.
2. Select the active rendering device; ignore devices with no tracked shaders/draws unless proven relevant.
3. Verify DevKit tools path is the repo `bin` directory. `scripts/setup-reshade.ps1` should preconfigure `[renodx-dev] ToolsPath`, but use the MCP/overlay setter if the running game loaded an older `ReShade.ini` or another profile:
   - `hasDxcompilerDll: true`
   - `hasCmdDecompiler: true` for DXBC SM4/5 decompilation
   - optional `hasDxilSpirv`/`hasSpirvCross` if SPIR-V paths are needed
4. Set live shader path deliberately:
   - `src/games/{mod}` for an existing clean editable mod folder
   - keep investigation-only files under `src/games/{mod}/.dev`; DevKit skips that dot-prefixed child when the mod folder is the live path
5. Queue a snapshot and inspect late-frame draws first.
6. If no shader target is known, capture the late-frame anchors needed for handoff:
   - final blit/swapchain pass
   - last scene composite/tonemap pass candidates
   - UI/HUD/text pass candidates
7. Hand off to `swapchain-resource-analysis` when the task becomes resource-format proof, `SwapChainPass` output planning, SDR/HDR toggle behavior, or rejection of a final-SDR inverse-tonemap idea.
8. If the only proven input is the completed SDR backbuffer, do not build a RenoDX mod by inverse-tonemapping it; report the missing HDR-source/resource-upgrade problem instead.

## Shader dump and baseline workflow

Follow this strictly to avoid common baseline/decompilation mistakes.

### Disk-first artifacts and minimal patches

- Export/download original bytecode, disassembly, and decompiled HLSL directly to `src/games/{mod}/.dev/dump/`. Use DevKit's file-output/export capabilities or a local bridge client that saves the response directly to disk; do not request full shader text in chat merely to write it back into a file.
- Do not round-trip entire shader payloads through the model or reproduce a whole decompilation in an edit patch. Inspect only relevant bindings, changed regions, and compact local diff/validation summaries.
- Promote the on-disk decompiled baseline to the new hash-addressed shader file using a direct artifact copy, then use `apply_patch` for small, marked custom-code edits. Artifact export/copy is not permission to perform source transformations with terminal scripts or string replacement.
- For game updates, decompile each new shader independently and port only the mod logic from the old shader. Preserve old files and registrations when compatibility is required; never substitute an include of the entire old shader for the new vanilla body.
- If the advertised DevKit tool only returns shader text, inspect the documented local bridge/export path before requesting a large response. If no disk-output path is available, report that limitation rather than silently consuming tokens with a full payload round-trip.
- Compilation and live activation prove only compilation and activation. Do not claim assembly or output equivalence without the corresponding comparisons below.

### Snapshot debug names and shader organization

- Inspect the original, pre-replacement snapshot for engine shader/pipeline debug names before naming or organizing shader files. Preserve the name-to-hash association in investigation notes before activating replacements; replacement pipelines may not retain the original names.
- A reduced MCP draw/shader response that omits debug names is not evidence that the snapshot lacks them. Inspect the full snapshot/debug-name data or the corresponding DevKit implementation/export route rather than inventing names or declaring names unavailable from a summary response.
- Shader replacement filenames must follow `{OPTIONALNAME_}{CRC32}.{TARGET}.hlsl`. This is a compilation/live-loader requirement, not a naming preference: `{CRC32}` must be the shader's hex-formatted CRC32 (for example, `0x06815A08`), `{TARGET}` must be its shader profile (for example, `ps_6_6`), and `.hlsl` must remain the extension. Only the descriptive name and its trailing underscore are optional.
- Do not leave shaders identified only by bare hashes at the mod root. Use a descriptive optional prefix, for example `EnginePass_0x06815A08.ps_6_6.hlsl`, or collect correctly named files such as `0x06815A08.ps_6_6.hlsl` in a descriptively named pass/feature folder. Folder organization does not replace the required filename syntax. Apply the same descriptive organization to shader investigation artifacts under `.dev/`.
- Prefer exposed engine names over guessed functional names. When engine names genuinely are unavailable, use a role supported by draw/resource analysis; keep uncertain shaders in an explicitly named investigation group until their role is established.
- Retain the hash and shader profile required by compilation/live loading. After renaming or grouping, check shader discovery, generated embed references, registrations, and live loading; do not leave duplicate old/new paths for the same replacement hash.

1. Do not hand-reconstruct a baseline shader from scratch.
2. Capture or analyze the original resource output before any replacement.
3. Dump the original bytecode and disassembly, then decompile through DevKit MCP first; do not manually call `cmd_Decompiler.exe` as the primary workflow.
4. Treat 3Dmigoto's `cmd_Decompiler.exe` output as a highly useful reconstruction aid, not an authoritative representation of the original HLSL. It can infer types, declarations, expressions, and structured control flow imperfectly. The original bytecode and disassembly remain the source of truth.
5. Make the decompiled HLSL recompilable with the original shader profile and, where known, the matching compiler family and flags. Do not fix compilation by casually changing resource bindings, input/output semantics, precision, control flow, or arithmetic behavior.
6. Disassemble the recompiled shader and compare it with the original assembly before calling the HLSL a baseline. A successful compile is not validation.
7. Prefer exact bytecode or assembly identity when achievable. When compiler normalization, register allocation, or instruction scheduling prevents an exact textual match, require a documented structural comparison covering input/output signatures, resource and constant bindings, texture sample modes, relative addressing, branches/loops, discard/clip behavior, derivatives, precision-sensitive arithmetic, and every output write. Do not accept unexplained material differences.
8. Preserve the original bytecode, original assembly, decompiler output, corrected HLSL, recompiled bytecode, recompiled assembly, compiler profile/flags, and comparison notes together. When keeping these artifacts in the workspace, use `src/games/{mod}/.dev/dump`; the game-local `renodx-dev/dump` remains valid for transient output. Do not invent a repo-root temporary path.
9. Copy decompiled HLSL into `src/games/{mod}` only after the recompilation/assembly comparison supports it as the editable baseline.
10. Keep `src/games/{mod}` free of dumped `.cso` binaries.
11. Live-load only the assembly-validated 1:1 baseline replacement first.
12. Capture/analyze the same output again and compare original vs baseline before adding HDR/tone-map changes. Runtime image/resource equivalence complements the assembly comparison; it does not replace it.
13. Keep vanilla logic readable or commented while proving equivalence.
14. After the custom path is active, branch around expensive vanilla clip/LUT work instead of running vanilla and custom grading in the same pixel.
15. Guard shader injection paths so live shaders pass through when DevKit is active but the game addon/buffer binding is not loaded, for example by checking a valid injected peak value before using custom behavior.

## Turning DevKit findings into a real mod

DevKit experiments are proof, not the shipping path.

1. Move proven resource upgrades and shader registrations into `addon.cpp`.
2. Move final editable shader replacements into files matching `{OPTIONALNAME_}{CRC32}.{TARGET}.hlsl`, using descriptive optional prefixes or pass/feature folders as described in **Snapshot debug names and shader organization** above.
3. Put substantial reusable shader logic in game-local `common.hlsl`, `common.hlsli`, or an existing purpose-specific include.
4. Keep `shared.h` aligned between C++ `ShaderInjectData` layout and HLSL macros.
5. For a proven swapchain proxy path, move only the validated pieces into the game addon: resource clone/upgrade configuration, fullscreen output shader registration, `SwapChainPass` proxy pixel shader, final scRGB/PQ or engine-native encoding state, and any injected output preset cbuffer field.
6. Keep UI/HUD/video scaling and composition decisions explicit; do not bury them in a final inverse-tonemap postprocess.
7. If the mod exposes an SDR/HDR output toggle, synchronize the user setting with the swapchain target/color space and the shader preset cbuffer during runtime presentation rather than hardcoding one output mode at startup.
8. Ensure the non-DevKit path works after restarting the game with only the game addon enabled, unless DevKit is explicitly part of the current verification.

## Verification checklist

Produce a concise verification checklist in the response. Only add or update a mod-local verification document when a committed convention already exists for that mod or the user asks for one. Prefer an existing `README.md` or existing committed dev/verification note over inventing a new filename.

Use [verification checklist template](./templates/verification-checklist.md) when a durable mod-local checklist is requested.

Include:

- Build target: `{mod}`.
- Expected output artifact: `renodx-{mod}.addon64` or `.addon32`.
- Generated shader embeds to inspect, if any.
- Game binary folder and addon/link expectations.
- Runtime checks:
   - ReShade loads.
   - Lilium's HDR/SDR analysis effect is available and compiles.
   - DevKit loads when needed.
   - Game addon loads and shows the expected RenoDX title.
   - Relevant settings respond.
   - Target shader replacement is active.
   - Resource upgrades/clones preserve HDR values when applicable.
   - RGBA8U/UNORM bottlenecks are either intentionally left SDR-only or upgraded before HDR-critical data is lost.
   - Any proxy/output shader encodes the proven float signal through `SwapChainPass` or an equivalent output path without inverse-tonemapping final SDR.
   - SDR/HDR output toggles update the swapchain color space and injected output preset cbuffer consistently.
   - Final output mode/color space follows the selected setting.

Keep verification notes short and actionable: include the exact debug preset/target, expected artifact names, game-folder links, and runtime log/UI checks. Do not turn committed verification docs into scratch logs. For long investigations where agent context, tool output, or session limits can lose important state, keep `src/games/{mod}/.dev/notes.md` with hypotheses, failed attempts, commands, captures, shader hashes, and next steps; migrate only stable game-specific facts into committed mod docs, metadata, or repo memory.

## Useful references

- `docs/DEVKIT_MCP.md` - deeper DevKit/MCP workflow and tool details.
- `src/games/AGENTS.md` - game-folder conventions.
- `src/games/generic` - minimal authoring reference; select capabilities explicitly.

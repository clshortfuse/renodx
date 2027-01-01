# AGENTS: game mod folders

Scope: `src/games/{gamename}` folders.

## Mod structure

- Each folder under `src/games/` is a mod.
- Keep changes local to one game folder unless cross-mod work is explicitly requested.
- Build new mods from only the capabilities the game needs; `src/games/generic`
  is a reference, not a folder to copy wholesale. Follow the capability inventory
  in `.agents/skills/setup-game-mod-dev/SKILL.md` before retaining template code.

## Shader files

- Shader files must follow `{OPTIONALNAME_}{CRC32}.{TARGET}.hlsl`.
- Do not leave shaders as bare hashes at the mod root. Use a descriptive `{OPTIONALNAME_}` prefix (preferring engine debug names or proven pass roles, e.g., `UberPost_0xC0DEC0DE.ps_6_6.hlsl`) or organize them into descriptively named pass/feature subfolders (e.g., `tonemap/lensDistortionAndTonemapPS_0xC0DEC0DE.ps_6_6.hlsl`).
- `{CRC32}` is a hex-formatted CRC32 such as `0xC0DEC0DE`.
- `{TARGET}` is the shader target such as `ps_6_6`.
- Generated shader headers are written to `embed/{CRC32}.h`.

## HLSL readability

- Follow the file-scope include-placement rule in `docs/CXX_STYLE.md`: never
  include executable statement fragments inside functions or control-flow blocks.
- Follow the root HLSL readability rules instead of restating them here.
- Keep decompiled/original shader edits readable at the point of use, with game-specific reusable logic in nearby shared includes when warranted.
- Treat a decompiled shader body as a forensic baseline: do not rename its original registers/temporaries, refactor its expressions, reorder instructions, or silently replace original assignments.
- Mark every injected region with `// CUSTOM:`. Preserve the original decompiled path in place, capture inputs with clearly prefixed custom locals when needed, and override only the narrow output or branch required by the mod.
- Move substantial custom math into a nearby game-local include so future authors can distinguish the decompile from RenoDX logic without reconstructing intent from a broad rewrite.

## Addon targets

- An `addon.cpp` in a game folder creates `renodx-{mod}.addon64` for 64-bit builds or `.addon32` for 32-bit builds.
- Prefer building the specific mod target instead of rebuilding the whole repository.
- Put game-specific link libraries and target properties in the game's optional `CMakeLists.txt`. It runs after the `${ADDON}` target is created and before shader setup. Modify that target rather than defining it again or adding a game-name condition to the root build.

## Verification

- Include concise manual verification steps in the mod README or PR description.
- State the addon target to build, generated files to inspect, and runtime steps needed in the game.
- For game-local work, validate with focused shader compilation, the specific
  addon Debug build, and DevKit/in-game verification. Do not build Release unless
  explicitly requested. Compilation alone does not establish visual correctness.
- Do not create, expand, build, or run automated tests or test harnesses for game
  mods unless the user explicitly requests them. This includes scratch Python
  shader interpreters, randomized equivalence suites, synthetic regression apps,
  and game-specific CTest targets. Putting a harness in `.dev/` does not exempt it.
- Automated regression tests belong to shared/core utility work, under that
  subsystem's guidance. A task that also changes a core utility may require a
  focused utility regression test; that does not authorize a game-local suite.
- Shader compilation probes and decompile/recompile checks are allowed build
  validation, not permission to develop an automated testing framework. Keep
  them narrowly scoped and proceed to real-game verification.
- If live validation needs the game focused or the addon reloaded, ask the user
  for that action instead of inventing a test harness or assuming a runtime bug.

## PR notes

- PR title format: `[mod:{gamename}] Short summary`.
- Describe what changed, why it changed, and how it was manually verified.

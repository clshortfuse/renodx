---
name: graphics-runtime-testing
description: "RenoDX workflow for proper E2E graphics tests using real Direct3D 9, Direct3D 10, Direct3D 11, Direct3D 12, OpenGL, and Vulkan applications. Use when testing utils::state, utils::shader, mods::shader, ReShade callbacks, shader replacement, pipeline tracking, resource state, draw replay, push constants, descriptors, addon lifecycle, GPU output, backend regressions, stress tests, or when a smoke/unit test is insufficient."
argument-hint: "Describe the graphics behavior and affected backends"
---

# Graphics Runtime Testing

Use this workflow for shared graphics infrastructure and backend-sensitive game
mod behavior. A test does not prove runtime behavior merely because it includes
production headers or calls a C++ helper.

Before planning, reviewing, creating, or editing RenoDX-authored C++ under
`src/`, read `docs/CXX_STYLE.md` in full and follow it. Apply the same guide to
RenoDX-authored C++ test and harness code where its rules are relevant; external
or vendored code retains its upstream style.

## Boundary

- This skill owns deterministic automated tests that execute real graphics API
  calls through a native test application and a loaded ReShade addon.
- Commercial games and full engines remain manual validation targets. They are
  valuable acceptance tests, but are not deterministic CI substitutes.
- Pure math, parsing, serialization, and container invariants may use unit
  tests. Do not use those tests as evidence for callback ordering, pipeline
  identity, resource transitions, replacement behavior, or GPU output.

## Required test classification

Classify every new test explicitly:

1. **E2E runtime test**: separate native application process, real API device,
   ReShade proxy/runtime, addon callbacks, actual GPU commands, and an observed
   runtime result. This is the default for graphics behavior.
2. **Integration test**: multiple production components without a real graphics
   process. Useful as supporting coverage, never a substitute for E2E proof.
3. **Unit test**: isolated deterministic logic. Keep it narrow and label it as
   unit coverage.
4. **Compile/API compatibility test**: proves source compatibility only. Never
   describe it as behavioral validation.

If the defect occurred in a game, at least one E2E test must reproduce the same
class of API events. A unit test that restates the intended implementation is
not a regression test.

## Per-suite native test layout

Add and extend focused native test suites directly under `test/<suite>/`, wired
from `test/CMakeLists.txt`, and use the pinned ReShade download/staging setup in
`test/download_reshade.cmake` rather than downloading an arbitrary runtime from
an individual test.

| Backend | ReShade proxy / runtime |
|---|---|
| D3D9 | `d3d9.dll` |
| D3D10 / D3D11 / D3D12 | `dxgi.dll` |
| OpenGL | `opengl32.dll` |
| Vulkan | explicit ReShade layer/runtime |

## E2E test contract

Every graphics E2E test must prove all relevant layers independently:

1. **Runtime loaded**
   - Stage the native application, addon, and correctly named ReShade proxy in
     an isolated temporary directory.
   - Verify the process exits normally and `ReShade.log` proves both ReShade and
     the intended addon loaded.
2. **Real API work executed**
   - Create a real device/context or command queue, swapchain or render target,
     shaders, pipeline state, resources, and draw/dispatch commands.
   - Exercise presents or queue submission as required by the callback path.
3. **Target callbacks occurred**
   - Record compact addon telemetry for the exact callbacks, stages, original
     shader hashes, replacement pipelines, constants, descriptors, or barriers
     under test.
   - Logs alone are insufficient when the result can be checked structurally.
4. **GPU-visible behavior is correct**
   - Prefer deterministic GPU readback of pixels, buffers, counters, or copied
     resources.
   - Compare exact integer values where possible; use justified tolerances for
     floating-point formats.
5. **Pass-through remains correct**
   - Include an unmodified control draw/resource and verify it is unchanged.
   - For shader replacement, verify replacement-on and replacement-off output,
     original shader identity, unrelated shader isolation, and restoration.
6. **Lifecycle is clean**
   - Cover creation, repeated binds/draws, reset/resize where applicable,
     destruction, and process shutdown without validation errors or crashes.

## Regression-first procedure

Before applying a fix:

1. Build the smallest native scenario reproducing the faulty event sequence.
2. Run the focused E2E test against behavior equivalent to the unfixed code and
   capture the expected failure.
3. Apply the production fix without weakening or rewriting the assertion.
4. Run the same test unchanged and show it passes.
5. Run neighboring backend tests to detect collateral regressions.

A test added only after the fix must still include a controlled negative mode
or fixture that proves the assertion detects the original failure class.

## Backend matrix

Choose coverage from the production path, not convenience:

- A D3D9 constant/register or shader-token bug requires D3D9 E2E coverage.
- DXGI/device-proxy logic requires each affected D3D10, D3D11, and D3D12 path.
- Generic `utils::state`, `utils::shader`, or `mods::shader` changes require all
  affected native harnesses. Do not infer D3D9 behavior from D3D12 success.
- OpenGL and Vulkan require their own tests when shared abstractions claim
  support; descriptor sets and image layouts cannot be inferred from DirectX.
- If a backend cannot run in the current environment, configure an explicit
  skip with a concrete dependency reason. Never silently count it as passed.

## Stress patterns

For state and shader infrastructure, exercise more than a single draw:

- Alternate target and unrelated shaders for hundreds or thousands of draws.
- Rebind original and generated replacement pipelines recursively.
- Change constants at low and maximum legal register offsets.
- Use sparse descriptor bindings and multiple pipeline layouts.
- Reset command lists/state blocks and resize or recreate swapchains.
- Create/destroy pipelines repeatedly and verify no stale identity survives.
- Include multithreaded creation/binding only where the backend permits it.

Stress loops must still end in deterministic telemetry and GPU assertions; a
non-crash loop is only a smoke test.

## Shader replacement checklist

For `utils::shader` or `mods::shader` replacement changes, assert:

- the original bytecode hash is captured at pipeline creation;
- the generated replacement is actually bound;
- draw callbacks still identify the original shader intentionally;
- recursive replacement binds do not erase or substitute source identity;
- only requested stages are replaced;
- unrelated pipelines and constants remain untouched;
- disabling/removing the replacement restores vanilla output;
- generated pipelines are destroyed exactly once.

## Build and execution

Follow `docs/CONTRIBUTING.md` and use command-line presets:

- Configure with `cmake --preset clang-x64 -DRENODX_BUILD_TESTS=ON`.
- Build focused targets with
  `cmake --build --preset clang-x64-debug --target <targets>`.
- The repository currently has no CTest preset; run focused tests with
  `ctest --test-dir build -C Debug -R '<regex>' --output-on-failure`.

Do not use editor-specific CMake tooling for this repository.

## Reporting

Report each backend separately with:

- native application and graphics API used;
- ReShade/addon load status;
- event sequence exercised;
- GPU readback or telemetry assertion;
- negative/unfixed behavior demonstrated;
- pass, fail, or explicit skip reason.

Never summarize unit, compile, or smoke coverage as E2E runtime validation.

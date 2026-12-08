# Runtime tests

Configure with `RENODX_BUILD_TESTS=ON`, build the `renodx_test_suites` target,
then run the registered CTest tests.

## Compatibility contract

- Existing Direct3D and OpenGL mods built from `main` retain their public
  defaults and source conventions. In particular, an omitted
  `ViewBinding::space` remains register space 50 outside Vulkan, and ordinary
  `.frag.glsl`, `.vert.glsl`, and `.comp.glsl` files remain OpenGL sources.
- Mods based on the initial Vulkan PR only rename Vulkan entry shaders from
  `.glsl` to `.vk.glsl`; addon source and binding declarations do not change.
- On Vulkan, the legacy omitted `ViewBinding::space` value resolves to
  descriptor set 0. Explicit non-default descriptor sets remain unchanged.

The runtime tests use native D3D12 or Vulkan helpers and ReShade addon callbacks
or GPU readback. ReShade 6.7.3 is pinned by SHA-256. A matching
`bin/ReShade64.dll` is used when available; otherwise the official addon
package is downloaded and extracted when the test suite is built.

- `api_compatibility` compile-checks the public `main` configuration fields and
  the shader factory and macro exposed by the initial PR, then verifies
  backend-aware default-space resolution.
- `shader_source_compatibility` verifies that a main-style plain `.glsl` entry
  is still copied unchanged, while a renamed `.vk.glsl` entry is compiled to
  Vulkan SPIR-V and both remain available through `__ALL_CUSTOM_SHADERS`.
- `render_pass_behavior` verifies automatic, legacy mutable, and caller-owned
  descriptor-table paths with deterministic GPU readback.
- `bound_table_view_d3d12` rebinds a compute descriptor table between dispatches.
  GPU readback and the addon's `GetBoundResourceView` lookup must both report
  texture widths 13 then 29 for `t2, space3`; the lookup in space 4 must stay empty.
- `resource_upgrade_transfer` verifies RGBA8 and RGB10A2 upload/readback through
  cloned RGBA16F resources. Vulkan controls first verify native packed transfer
  behavior, then independently validate application-visible readback and the
  normalized half-float texels stored by the upgraded transfer path.
- `swapchain_proxy_barrier_states` runs the production compatibility copy and
  `RenderPass` draw for 12 frames in Vulkan SDK `vkcube` with ReShade and the
  Khronos validation layer, covering image-layout and descriptor-set lifetime
  regressions.
- `shader_injection_behavior` verifies exact 64-DWORD root-signature injection,
  no-budget rejection, the exact `main` register-space 50 default across
  Direct3D and OpenGL, the safe Vulkan descriptor-set 0 interpretation,
  explicit Vulkan descriptor sets, descriptor mapping, and pipeline-layout
  destruction.

### DevKit panel: native D3D11 pixel test

From the repository root in an x64 Visual Studio Developer PowerShell, with the
usual DevKit build dependencies installed, run the standalone fixture build.
Supply the x64 DLL from ReShade 6.8.0 **with add-on support**; the runner checks
its SHA-256 before loading it.

```powershell
cmake -S test\devkit_panel -B build\panel-test -G Ninja -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_BUILD_TYPE=Debug '-DRESHADE_DLL=C:\path\to\ReShade64.dll'
cmake --build build\panel-test --target panel_host devkit
ctest --test-dir build\panel-test -R '^devkit_panel_d3d11$' --output-on-failure
```

The test selects the diagnostic tab and activates Capture programmatically. It
checks native readback from the SRV submitted to ImGui for depth, changed-range
recapture, motion direction, and magnitude, then checks runtime cleanup. A
negative control substitutes the first capture for the second and requires the
pixel check to reject it. This tests the D3D11 rendering path, not mouse input.
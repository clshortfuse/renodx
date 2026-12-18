# RenoDX Devkit MCP

This guide covers the current RenoDX devkit and MCP workflow for inspecting a running game, dumping shaders, iterating on replacements, and validating HDR resource behavior.

See also:

- `docs/CONTRIBUTING.md`

## 1. What the pieces are

The live inspection stack has three parts:

1. the game-side `devkit` addon
2. the `renodx-mcp-bridge` process
3. an MCP client such as Codex or another JSON-RPC MCP host

The game addon exposes frame, shader, and resource inspection over a named pipe. The bridge exposes that pipe as an MCP tool server.

## 2. What to build

For live inspection and MCP-driven modding, build:

```powershell
cmake --preset clang-x64
cmake --build --preset clang-x64-debug --target devkit mcp_bridge
```

The debug artifacts are:

- `build/Debug/renodx-mcp-bridge.exe`
- `build/Debug/renodx-devkit.addon64`

The bridge advertises the DevKit tool surface up front. If there is exactly one live backend pipe, it auto-connects on first use. Otherwise use the bridge tools first:

- `renodx_list_connections`
- `renodx_connect`

## 3. Tool groups

The exact MCP schema can evolve, but the current workflow is built around these groups.

### Connection and frame state

- `renodx_list_connections`
- `renodx_connect`
- `devkit_status`
- `devkit_select_device`
- `devkit_queue_snapshot`
- `devkit_snapshot_summary`

### Frame inspection

- `devkit_list_shaders`
- `devkit_list_draws`
- `devkit_get_draw`
- `devkit_get_snapshot_graph`
- `devkit_get_shader`

### Resource inspection

- `devkit_analyze_resource`
- `devkit_get_resource_history`
- `devkit_dump_resource_with_hash`
- `devkit_set_resource_clone`

`devkit_get_reconstruction_debug` lists providers on the selected device (or an explicit `deviceIndex`). No providers means none are registered on that device. For a registered provider, `publicationSequence` distinguishes two cases:

- **Zero:** the provider has not published yet.
- **Nonzero:** `resources` describes the latest publication. An empty list means the provider published no valid inputs. Each entry identifies a resource by tag, name, handle, and frame index.

The handles identify resources at publication time. Reading them does not retain a texture or prove SDK evaluation.

The `unity-temporal-inputs` provider lists current-device, current-frame snapshots independently: scene depth (64), motion vectors (8), and scene color (2) where captured. Missing entries are not reused from older frames. `unity-fg-inputs` separately reports the HUD-less scene and optional UI coverage (128).

When a provider includes `status`, compare `dlaaRequested` with `dlaaCopyRecorded` at `frameIndex`. A recorded copy means evaluation succeeded and the copy back to the scene was issued, not that GPU execution or presentation finished. `frameGenerationRequested` is the setting. `frameGenerationState` (Off, Paused, Ready, Active or Failed) and `frameGenerationReason` sample the shared runtime status at `frameGenerationFrameIndex`, which can differ from the capture frame because presentation is asynchronous. Only Active indicates measured generation. Rebuild DevKit and publishing addons together after a registry ABI change.

Use `devkit_get_snapshot_graph` for a Mermaid overview of the capture. To follow one resource, pass its resource handle to `devkit_get_resource_history`, then use a returned draw index with `devkit_get_draw`. A captured binding is not proof that a shader accessed a pixel. See the [snapshot tool reference](../src/addons/devkit/mcp/README.md) for graph filters and history pagination.

`commandListNodes` counts distinct recordings, not distinct command-list handles. If a list is reset and recorded again, the graph shows two nodes with the same handle but different `commandListRecordingId` values. A recording-to-draw edge means the draw was recorded, not necessarily submitted. A draw with no known recording still appears without that edge.

To include Streamline v2 resource-tag calls in D3D12 snapshots, set `HookNVNGXAndStreamline=1` under `[renodx-dev]` in `ReShade.ini` before starting the application. Draw summaries include `vendorEvent` only for calls attributed to the selected device's command lists. `frame` is null for unframed calls. A tag records what the application submitted to Streamline, not whether Streamline evaluated a feature or the GPU executed the command list.

Texture-region copy rows include `copyRegion`: source and destination subresource indexes, boxes, extents, and the reported filter. A null box denotes a whole subresource; its extent is implicit, not zero. `extent.depthOrLayers` follows the backend's box convention. `aspect` is null because the callback does not expose an aspect mask. Whole-resource copies omit `copyRegion` in draw summaries and report null in resource-history metadata.

To find a potential depth writer in `devkit_get_snapshot_graph`, follow the
bidirectional edge between the depth attachment and a draw. A resource-to-draw
arrow means depth testing was enabled with writes disabled; a draw-to-resource
arrow marks a clear. An undirected edge means the attachment was bound but
depth access was disabled or unknown. Use `devkit_get_resource_history` to
distinguish those cases (`none` versus `attachment`) and inspect the clear's
depth and stencil values separately. A potential writer is not proof that a
sample passed the depth test.

### Texture replacement rules (experimental)

- `devkit_set_texture_replace_enabled`
- `devkit_set_texture_replace_rules`
- `devkit_get_texture_replace_state`
- `devkit_list_texture_replace_observations`
- `devkit_clear_texture_replace_observations`
- `devkit_dump_texture_replace_observation`

### Shader dump and live iteration

- `devkit_dump_shader`
- `devkit_set_tools_path`
- `devkit_set_live_shader_path`
- `devkit_reload_live_shader`
- `devkit_load_live_shaders`
- `devkit_unload_live_shaders`

Default devkit folder layout under the ReShade base path:

- `renodx-dev/live`
- `renodx-dev/dump`
- `renodx-dev/boot`

`boot/` is scanned and decoded at devkit startup so matching `initial_data` uploads can be replaced immediately.
If boot assets are found, devkit texture replacement is enabled automatically.
Texture replacement lookup checks `live` first, then the decoded `boot` cache.
When upload tracking is enabled, DevKit can also report signatures for complete
3D texture uploads. Texture replacement itself remains limited to 2D textures.

An upload signature's `crc32` covers `sourceSize` bytes from the source pointer
through the last storage row. It includes padding between rows or depth slices,
but not padding after the final row. For example, two 8-byte rows at a 16-byte
pitch contribute 24 bytes to the upload CRC. A readback of the same two rows
contributes only 16 bytes to `liveCrc32`, so the CRCs need not match even if no
pixels changed. If a replacement stopped matching after updating DevKit, check
its key against the new upload signature rather than the live readback CRC.

## 4. Recommended investigation loop

For a new game, work backward from the end of the frame.

1. Connect and choose the active device.
2. Queue a snapshot and wait for the next present.
3. Inspect late draws first.
4. Identify the likely scene composite, UI, and final blit stages.
5. Inspect the candidate draw with `devkit_get_draw`.
6. Read back the relevant resources with `devkit_analyze_resource`.
7. Only after the target pass is clear, dump and edit shaders.

This usually answers the important question first:

- is HDR already gone before the final blit
- or is the final blit still carrying recoverable scene data

Do not start from the first bright shader you find. Start from the latest pass that still has scene HDR potential.

## 5. Choosing the right device

Many games expose multiple D3D devices. Only one may be the active renderer.

Check `devkit_status` and `devkit_select_device` before analyzing anything:

- active swapchains
- pipeline counts
- tracked shaders
- captured draws

If one device shows `0` draws or `0` tracked shaders, it is usually not the one you want.

## 6. Reading frame structure

Use `devkit_list_draws` to find likely late-frame candidates, then `devkit_get_draw` for the exact pass.

The useful fields are:

- pixel and vertex shader hashes
- render target view details and format
- SRV inputs and format
- blend state
- swapchain and clone flags

For HDR work, the most important draw categories are:

- the last scene composite or tonemap pass
- later SDR UI and text passes
- the actual final copy or swapchain pass

If the final pass is only a one-texture blit from an already SDR target, it is not the place to recover HDR.

## 7. Shader inspection and dumping

`devkit_get_shader` returns metadata plus optional disassembly or decompilation text over MCP. It does not send raw shader bytecode by default.

If the game ships its own `dxcompiler.dll` or other conflicting shader tools, point `devkit_set_tools_path` at the repo `bin` directory first so devkit loads the repo toolchain instead of the game-local copy.

Use `devkit_dump_shader` when you want the original compiled shader on disk.

Important rule:

- dump original `.cso` files outside `src/games/**`

Do not place dumped `.cso` files in your live shader folder. If both a dumped binary and an editable HLSL replacement exist for the same hash, the binary can shadow the editable source.

Recommended layout:

- originals: `tmp/{game}/original/`
- editable live replacements: `src/games/{game}/`

For dumped DXBC shaders, the repo-standard external decompiler is:

- `bin/cmd_Decompiler.exe`

If it is missing, bootstrap the repo tools from the repo root before using the decompiler:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\setup-dev-env.ps1 -Install
```

That installs `cmd_Decompiler.exe` into `.\bin`. For the full tool bootstrap and the remaining optional reverse-engineering binaries, see `docs/CONTRIBUTING.md`.

Devkit MCP can already disassemble tracked DirectX shaders. Decompilation is best-effort: DXBC SM4/5 shaders use `cmd_Decompiler.exe` from the configured tools path, while DXIL SM6 shaders use the internal DXC decompiler path. The external tools in `.\bin` are still useful when you want standalone files on disk or alternate reverse-engineering workflows.

Example:

```powershell
bin\cmd_Decompiler.exe --decompile tmp\road96\original\0x1561F9BA.cso
```

## 8. Live shader iteration

`devkit_list_shaders` and `devkit_get_shader` include `pipelineTags`: distinct pipeline debug names observed for that shader during captures on the selected device. Names that are not valid UTF-8 are omitted. An empty array means no usable name was observed; tags are not shader identifiers.

For a specific draw, `devkit_get_draw` reports the debug `name` on each `pipelines` entry as it was observed during capture, or null if no usable name was available. Later renames do not change earlier draws.

The safe loop is:

1. dump original shader to `tmp`
2. decompile it when available, or fall back to disassembly / external tools
3. copy the editable HLSL into `src/games/{game}`
4. point `devkit_set_tools_path` at your repo `bin` folder if the game has conflicting DXC DLLs
5. point `devkit_set_live_shader_path` at that folder
6. call `devkit_load_live_shaders`
7. verify with `devkit_get_shader` that the source is `File`

To reload only one tracked shader, call `devkit_reload_live_shader` with `shaderHash`, optional `deviceIndex`, and an optional absolute `path` using the live shader naming convention. Omit `path` to reuse the associated disk file. The request runs on the next present without scanning the directory or changing continuous live reload. Compilation failure leaves the active replacement intact.

Keep the live shader folder clean:

- only editable HLSL replacements
- no dumped `.cso`
- no unrelated experiment artifacts

When editing a dumped shader:

- preserve the original register bindings
- keep the vanilla logic visible in comments if you are testing an HDR change
- do not silently delete the original behavior when you still need an SDR reference

## 9. Resource cloning and HDR validation

Resource cloning is often the fastest way to prove whether a scene path can carry HDR.

Important distinction:

- the original view may still be `r8g8b8a8_unorm_srgb`
- the clone can be `r16g16b16a16_float`

That means:

- the original view can look clipped
- the clone can still hold values above `1.0`

Use `devkit_set_resource_clone` to enable cloning, then analyze the same resource with:

- the original view
- `preferClone: true`

This is the authoritative way to answer whether the upgraded path is actually preserving HDR data.

## 10. Dump formats

`devkit_analyze_resource` can write both preview and HDR-preserving outputs.

For an in-game check without writing a file, select the **Resource** or **Dimensions** row of a captured shader resource view. Choose **Diagnostic**, set the depth range or motion-vector scales, and click **Capture**. The image is frozen; click **Capture** again to sample the live view with new settings. **Preview** remains the ordinary texture view.

- `.png`
  SDR preview only
  Set `diagnosticDisplay: "depth"` to map the decoded red channel to opaque grayscale.
  `displayMinimum` and `displayMaximum` select the black and white endpoints (default `0` and `1`)
  before preview encoding. This does not linearize device depth, infer reversed Z, or change the reported statistics.
  Use `motionMagnitude` for opaque grayscale speed or `motionDirection` for direction encoded as color.
  Both read decoded R and G as X and Y. `motionScaleX` and `motionScaleY` default to `1`; set them to convert the source units or flip an axis.
  Zero motion is black. Magnitude reaches full scale at `displayMaximum` (default `64` in the scaled units).
- `.exr`
  HDR-preserving `RGBA16F` dump

- `.bin`
  Raw texture bytes, without mapped row or slice padding. The adjacent `.json` records the format, dimensions, compact pitches, byte count and CRC32. On D3D11 a volume dump contains only the selected depth slices of the view's first mip. Block-compressed data stays compressed; when no pixel decoder is available, `analysis.statisticsAvailable` is false and channel statistics are omitted.

Float view analysis supports `R16G16_FLOAT`, `R32_FLOAT`, and `R32G32B32A32_FLOAT` in addition to `R16_FLOAT` and `R16G16B16A16_FLOAT`. Missing color channels read as zero and missing alpha as one; `analysis.channelCount` counts only stored channels.

Do not use the PNG alone to decide whether HDR survived. Use:

- the numeric analysis
- the EXR dump
- or the clone readback stats

The PNG is for quick visual inspection, not for HDR truth.

## 11. Current practical caveats

- Some clone and preview workflows may still behave better when the devkit overlay has already touched the resource in the current session. Treat that as a devkit limitation, not as a mod requirement.
- If a game stalls during live shader reload, rebuild the latest devkit. Live shader load and unload are designed to be queued and processed on present, not on the MCP thread.
- Shader decompilation is not guaranteed for every tracked DirectX shader. If `devkit_get_shader` reports the decompilation section as unavailable, use disassembly or a dumped shader with external tools instead.
- If an MCP client loses its transport, that does not necessarily mean the game-side devkit backend is gone. Reconnect the bridge and check `devkit_status`.

## 12. What to turn into a real mod

Devkit MCP is for narrowing the problem and proving a path. The shipping mod should then move the proven behavior into `src/games/{gamename}`:

- `addon.cpp` for resource upgrades and shader registration
- CRC-addressed shader replacements
- manual verification notes

Do not ship a mod that still depends on manual devkit clone toggles or the overlay being open.

The usual progression is:

1. prove the target pass with MCP
2. prove HDR survival with clone readback
3. convert the successful path into addon logic
4. validate the real non-devkit path

## 13. Client configuration examples

These examples assume you built the local debug bridge at:

- `C:\Mods\renodx\build\Debug\renodx-mcp-bridge.exe`

### Codex

Add this to `.codex/config.toml`:

```toml
[mcp_servers.renodx]
command = "C:\\Mods\\renodx\\build\\Debug\\renodx-mcp-bridge.exe"
args = []
```

Typical first prompt:

```text
Use the RenoDX MCP bridge. List the available DevKit connections, connect if needed, queue a snapshot on the active device, then show me the last 10 draws and the first 10 tracked shaders.
```

### Claude Desktop

Add this to `claude_desktop_config.json`:

```json
{
  "mcpServers": {
    "renodx": {
      "type": "stdio",
      "command": "C:\\Mods\\renodx\\build\\Debug\\renodx-mcp-bridge.exe",
      "args": []
    }
  }
}
```

### VS Code / Copilot Chat

Add this to `.vscode/mcp.json` in your workspace:

```json
{
  "servers": {
    "renodx": {
      "command": "C:\\Mods\\renodx\\build\\Debug\\renodx-mcp-bridge.exe",
      "args": []
    }
  }
}
```

Notes:

- VS Code can also keep the same MCP server config in user `settings.json` instead of a workspace `.vscode/mcp.json`.
- GitHub-hosted Copilot coding agent is not a good fit for this bridge. `renodx-mcp-bridge.exe` is a local Windows process that expects a running game and DevKit addon on the same machine.

# DevKit MCP Structure

This folder contains the RenoDX DevKit MCP tool surface.

The design is intentionally split into layers:

- `src/utils/json_rpc.hpp`: JSON-RPC framing and parsing
- `src/utils/ipc/ipc.hpp`: named-pipe transport
- `src/utils/mcp/mcp.hpp`: umbrella include for generic MCP
- `src/utils/mcp/types.hpp`: generic MCP wire/model types
- `src/utils/mcp/protocol.hpp`: generic MCP protocol constants and tool-result envelope helpers
- `src/utils/mcp/server.hpp`: generic MCP server runtime
- `src/addons/devkit/mcp/runtime.hpp`: DevKit MCP wiring helpers for tool registration
- `src/addons/devkit/mcp/*.hpp`: DevKit tool metadata, argument parsing, and per-tool handlers
- `src/addons/devkit/addon.cpp`: actual runtime wiring to tracked devices, resources, shaders, and snapshot state

## Architecture

The stdio bridge forwards one backend request at a time. While a tool call or tool listing is pending, overlapping requests receive JSON-RPC error `-32001` (`Backend is busy`); `ping` remains available. A matching `notifications/cancelled` drops the pending response and closes the backend connection. This stops the bridge waiting, but does not guarantee that the backend undid an operation. Closing stdin shuts down the bridge; keep stdin open until you receive any reply you need.

To verify cancellation without a game or GPU, run the [serial bridge regression](../../../../test/mcp_bridge/serial.ps1) from the repository root: `pwsh -File test\mcp_bridge\serial.ps1 -Bridge build\Debug\renodx-mcp-bridge.exe`. It uses an isolated Windows named pipe and a backend that intentionally never replies to the tool call.

```mermaid
flowchart LR
    Client["MCP Client"]
    Bridge["renodx-mcp-bridge<br/>stdio <-> pipe proxy"]
    Pipe["IPC named pipe"]
    Rpc["utils/json_rpc.hpp"]
    Types["utils/mcp/types.hpp<br/>generic MCP types"]
    Protocol["utils/mcp/protocol.hpp<br/>protocol helpers"]
    Server["utils/mcp/server.hpp<br/>generic MCP Server"]
    Catalog["tool_catalog.hpp<br/>typed metadata"]
    Handlers["tool headers<br/>snapshot_tools / shader_inspection / live_shaders / resource_analysis / resource_clone / texture_replace"]
    Context["ToolContext callbacks"]
    Addon["addons/devkit/addon.cpp"]
    Runtime["tracked devices / shaders / resources / snapshots"]

    Client --> Bridge
    Bridge --> Pipe
    Pipe --> Rpc
    Rpc --> Types
    Types --> Protocol
    Protocol --> Server
    Server --> Catalog
    Server --> Handlers
    Handlers --> Context
    Context --> Addon
    Addon --> Runtime
```

## Data Model

The main rule is:

- typed C++ inside
- `json` at the protocol boundary

That means:

- `InputSchema`, `InputSchemaProperty`, `ToolAnnotations`, `ToolMetadata`, `ToolDescriptor`, and `ToolResult` are typed C++ structures in [`types.hpp`](/C:/Mods/renodx/src/utils/mcp/types.hpp)
- [`tool_catalog.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/tool_catalog.hpp) only provides the static DevKit metadata table
- conversion to wire JSON happens through `to_json(...)` only when MCP descriptors or payloads are emitted

`ToolResult` is the main boundary parcel:

- `text`: human-readable result text
- `structured_content`: machine-readable JSON payload
- `is_error`: MCP tool failure flag

This keeps tool definitions readable without building large raw JSON blobs by hand.

## Folder Roles

| File | Role |
| --- | --- |
| [`runtime.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/runtime.hpp) | DevKit MCP registration helpers that map tool names and handlers onto the generic MCP server. |
| [`tool_catalog.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/tool_catalog.hpp) | Static DevKit metadata table built from the generic MCP metadata types. |
| [`device_selection.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/device_selection.hpp) | DevKit-specific device index resolution against the currently tracked device list. |
| [`snapshot_summary.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/snapshot_summary.hpp) | Typed MCP parcel for per-device snapshot-cache summaries. |
| [`shader_hash.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/shader_hash.hpp) | Shader hash parsing for shader-inspection and live-shader tools. |
| [`resource_handle.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/resource_handle.hpp) | Resource-handle parsing for resource-clone and resource-analysis tools. |
| [`snapshot_tools.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/snapshot_tools.hpp) | Snapshot/status/list/select tool handlers over a callback context. |
| [`shader_inspection.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/shader_inspection.hpp) | Shader summary/disassembly/decompilation tool handlers. |
| [`live_shaders.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/live_shaders.hpp) | Dump/load/unload live shader tool handlers. |
| [`resource_analysis.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/resource_analysis.hpp) | Resource readback, preview, EXR/PNG dump, and hash-named dump handlers. |
| [`resource_clone.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/resource_clone.hpp) | Clone hotswap toggle tool handler. |
| [`texture_replace.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/texture_replace.hpp) | Texture replacement rule, observation, dump, and enable-state tool handlers. |
| [`virtual_input.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/virtual_input.hpp) | Focus-free in-process virtual keyboard, Raw Input mouse, XInput gamepad, and scoped focus-spoof tool handlers (`devkit_send_input`, `devkit_clear_input`). |

## Runtime Flow

```mermaid
sequenceDiagram
    participant C as MCP Client
    participant B as Bridge or Pipe Client
    participant S as utils::mcp::Server
    participant H as DevKit Tool Handler
    participant A as addon.cpp

    C->>B: tools/call
    B->>S: JSON-RPC over IPC
    S->>S: validate session and parse args
    S->>H: invoke Tool.handler(arguments)
    H->>A: call ToolContext callback(s)
    A-->>H: typed runtime data
    H-->>S: ToolResult{text, structured_content, is_error}
    S-->>B: MCP tool result envelope
    B-->>C: JSON-RPC response
```

## Practical Notes

- The bridge advertises the DevKit tool surface up front and auto-connects when exactly one backend pipe is available.
- `renodx_list_connections` includes `bridgeInfo` so MCP clients can inspect the active bridge version/build.
- `devkit_status` includes `serverInfo` so MCP clients can inspect the connected devkit backend version/build.
- Snapshot-backed inspection tools stay empty until a frame snapshot is queued and captured with `devkit_queue_snapshot`.
- `snapshotGeneration` is per device. It starts at zero and advances when capture starts and replaces the previous draw list, not when capture is queued, finishes, or the UI rebuilds rows.
- `devkit_set_tools_path` should usually point at the repo `bin` directory for the DirectX and Vulkan shader tools, especially when a game ships conflicting binaries.
- Default devkit content folders live under `renodx-dev/`:
  `live/`, `dump/`, and `boot/`.
- `boot/` contains decoded PNG texture replacements for early upload paths like `create_resource` + `initial_data`.
- Boot texture replacement is create-time only; it does not scan `live/` for runtime hotswap replacements.
- Use `devkit_dump_texture_replace_observation` with `outputPath` set to the `boot/` directory to create the canonical replacement filename, edit that PNG, then reload with `devkit_reload_texture_replace_boot_cache` or restart the game.
- Use resource clone tools for immediate live hotswap comparison.
- `devkit_search_shaders` searches tracked shader disassembly for a case-insensitive literal match. It accepts an optional shader stage and result limit, and reports shaders whose disassembly was unavailable.
- `devkit_send_input` lazily installs in-process `user32.dll` Raw Input / key-state / focus-spoof hooks and XInput detours (preferring the `System32` copy when a proxy DLL is loaded) without calling OS-global `SendInput` or stealing foreground focus. Holds release automatically on timeout, request cancellation, client disconnect, `devkit_clear_input`, or addon detach. Pass a `sequence` array of up to 64 steps (sharing top-level defaults such as `delivery`, `holdMs`, `holdFrames`, `waitAfterMs`, `waitAfterFrames`, `gamepadUserIndex`, `gamepadKeepConnected`, `spoofFocus`, and `steps`) to execute multi-step input scripts in one call; all steps are pre-validated before execution. Frame-counted holds/waits (`holdFrames`, `waitAfterFrames`) track `OnPresent` count (`telemetry.presentCount`), `clear: true` steps call `ClearAll()`, and `timeoutMs` (default `60000`, max `120000`) bounds total call duration.
- Shader decompilation is best-effort. Disassembly is generally available first. DXBC SM4/5 decompilation uses `cmd_Decompiler.exe` from the configured tools path; DXIL SM6 decompilation uses the internal DXC decompiler path.

## Why `ToolContext` Exists

The tool headers do not own DevKit runtime state.

Instead, each tool group defines a `ToolContext` of callbacks. That keeps the headers:

- reusable
- testable in isolation
- independent from the large `addon.cpp` state model

`addon.cpp` is the composition root. It builds the larger snapshot context in `BuildSnapshotToolsContext()`
and the narrower per-tool contexts in `RegisterDevkitMcpTools()`, then passes those into the registration call in
[`runtime.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/runtime.hpp).

## Why `tool_catalog.hpp` Uses `std::map`

The tool catalog is metadata, not a hot runtime lookup table.

`std::map` is used there because:

- deterministic ordering is useful for stable MCP `tools/list` output
- the catalog is small
- lookup cost is irrelevant at this size

By contrast, the generic MCP server uses `std::unordered_map` for runtime registries like tool handlers and session state.

## Adding a New Tool

1. Add metadata in [`tool_catalog.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/tool_catalog.hpp).
2. Add or extend a handler header in this folder.
3. Add any needed callback(s) to the relevant `ToolContext`.
4. Implement those callbacks in [`addon.cpp`](/C:/Mods/renodx/src/addons/devkit/addon.cpp).
5. Add the tool-name registration in [`runtime.hpp`](/C:/Mods/renodx/src/addons/devkit/mcp/runtime.hpp) and wire its concrete `ToolContext` callback(s) in `RegisterDevkitMcpTools()` in [`addon.cpp`](/C:/Mods/renodx/src/addons/devkit/addon.cpp).

Keep the split consistent:

- parsing and handler policy in `src/addons/devkit/mcp/*.hpp`
- runtime state access in `addon.cpp`
- protocol transport logic in `src/utils/*`

## Draw Search via `devkit_list_draws`

Draw summaries include `commandListDrawIndex` (the tracked index within the recording) and `submissionOrder` (zero when no submission was observed). These are capture metadata, not GPU completion timestamps.

`commandListHandle` identifies the ReShade command list that recorded the row. `commandQueueHandle` identifies the queue where DevKit first observed its submission. Unavailable handles are `null`; neither handle identifies a native API object or a unique recording across resets.

`commandListRecordingId` identifies one tracked recording during this DevKit session. Rows recorded on the same list share an ID until the list is reset. Zero means no tracked recording was available. Resource-history metadata carries the same ID; it does not indicate submission or GPU execution order.

`recordSequence` is the one-based order in which DevKit appended rows to this snapshot, before sorting by submission. Use it to reconstruct capture order across command lists, including unsubmitted recordings. It is not GPU execution order or a cross-snapshot identifier.

Depth/stencil clears recorded during a snapshot appear as `ClearDepthStencil` rows in `devkit_list_draws` and `devkit_get_draw`. The `depthStencil` field identifies the view; `depthClear` gives the cleared aspects (an absent aspect is `null`) and any rectangles exposed by ReShade. Vulkan rows set `rangeKnown` to `false` because the event does not expose the exact cleared range.

Draws with a tracked depth/stencil view also report `depthStencil` and `depthState`. Unavailable depth-test, write-enable, and comparison values are `null`.

`devkit_list_draws` now supports optional filtering so MCP clients can narrow large snapshots before paging.

Supported filter fields:

- `method` (string, case-insensitive exact match)
- `shaderHash` (string, case-insensitive exact match against `shaderHashes`)
- `activeShaderStage` (string, case-insensitive exact match)
- `minSrvCount` (integer)
- `minUavCount` (integer)
- `minConstantCount` (integer)
- `minRenderTargetCount` (integer)
- `minPipelineCount` (integer)

Example tool arguments:

```json
{
  "deviceIndex": 0,
  "method": "Draw",
  "minRenderTargetCount": 1,
  "shaderHash": "0x1AD0E9A5",
  "limit": 50,
  "offset": 0
}
```

Response additions:

- `totalDraws`: unfiltered snapshot draw count
- `totalFilteredDraws`: count after filter application
- `filters`: echo of applied filter fields

## Version Metadata

- `bridgeInfo` contains `name`, `title`, `version`, and when available `sourceDateEpoch` and `buildTimestampUtc`.
- `serverInfo` contains the same fields for the connected devkit backend.
- Agents can compare `version` and optionally `sourceDateEpoch` or `buildTimestampUtc` to detect an older bridge or backend.

## Snapshot graph

`devkit_get_snapshot_graph` returns Mermaid source for recorded draws, shaders and resource bindings. Set `includeUnusedBindings` to keep bindings not referenced by a reflected shader, or `includeReadOnlyResources` to include shader reads of resources with no recorded output binding. Edges describe captured bindings and clear/copy commands, not proof of execution or per-pixel access.

`devkit_get_resource_history` lists the captured bindings, clears and copies for a resource handle in snapshot order. It supports `offset` and `limit` and returns draw indexes for `devkit_get_draw`. Access labels reflect the recorded operation or binding, not proven per-pixel access.

Each event's metadata includes the same `commandListHandle` and `commandQueueHandle` as its draw. An unavailable handle is `null`; in particular, an unsubmitted recording has no submitting queue.

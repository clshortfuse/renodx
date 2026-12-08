# DevKit D3D12 snapshot regression

The snapshot graph exposes `commandListNodes`, the number of distinct (command-list handle, recording ID) pairs. The test checks one Mermaid node per pair and an edge to each recorded draw, including recordings never submitted. Rows without a known pair have no recording edge.

This standalone E2E test needs Windows, a D3D12 device, Python 3, a Visual Studio Developer PowerShell, and matching x64 DevKit and MCP bridge builds. From a fresh directory containing the add-on-enabled ReShade `dxgi.dll`, `renodx-devkit.addon64`, and `renodx-mcp-bridge.exe`, run:

```powershell
$test = 'C:\Mods\renodx\test\devkit_snapshot' # adjust to your checkout
cl /nologo /std:c++20 /EHsc "$test\d3d12_app.cpp" /Fe:probe.exe d3d12.lib dxgi.lib user32.lib
python "$test\snapshot.py" .
```

The driver connects to the host's PID-specific pipe and samples capture generation before queueing, while queued, at capture start and after completion. Two command lists submit copies on different queues; a third is recorded, reset and never submitted. The test checks ordered destination identities, queue and list grouping, recording indices across reset, and readback of the three submitted copies. Unsubmitted rows are capture evidence, not proof that GPU work ran. Use a fresh directory for each run; the logs and synchronization markers remain there for diagnosis.

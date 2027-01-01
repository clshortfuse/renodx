### Getting Started

RenoDX is an engine for modifying DirectX games. Recommended configuration:

* [VSCode](https://code.visualstudio.com/) - Recommended IDE
* [vs_buildTools.exe](https://aka.ms/vs/17/release/vs_BuildTools.exe) - MSVC 2022 Build Tools
* [cmake](https://cmake.org/download/) - Build System
* [llvm](https://github.com/llvm/llvm-project/releases/) - Used for compiling, linting and formatting
* [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages) - For faster building
* [Windows SDK](https://developer.microsoft.com/en-us/windows/downloads/windows-sdk/) - Used to build addons and compile HLSL. Minimum supported version: `10.0.26100.0`
* [glslang](https://github.com/KhronosGroup/glslang/releases) - Compiles explicitly tagged `.gl.glsl` and `.vk.glsl` files to OpenGL- and Vulkan-targeted SPIR-V. CMake accepts the current `glslang.exe` standalone tool or the legacy `glslangValidator.exe` name, checking `bin` before optional fallback locations.
* [DirectXShaderCompiler](https://github.com/microsoft/DirectXShaderCompiler/releases/) - Provides `dxc.exe` and `dxcompiler.dll` for Shader Model 6.x compilation and devkit tooling. DXC-based decompilation is also used by devkit where supported. Some releases also include `dxil.dll`, but it is not required for the RenoDX MCP workflow.
* [cmd_decompiler.exe](https://github.com/bo3b/3Dmigoto/releases) - Decompiles upto Shader Model 5.0 to HLSL
* [slangc.exe](https://github.com/shader-slang/slang/releases) - Compiles .slang files for DXBC, DXIL, and SPIR-V



RenoDX uses the Reshade Addon API meaning [Reshade](https://reshade.me/) is a **core requirement** for RenoDX.

## Setup (CLI)

[Clone](https://docs.github.com/en/repositories/creating-and-managing-repositories/cloning-a-repository) or [fork](https://docs.github.com/en/pull-requests/collaborating-with-pull-requests/working-with-forks/fork-a-repo) the repository:

* `git clone https://github.com/clshortfuse/renodx.git`

Bootstrap helper binaries from the repo root. The recommended path is the setup script:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\setup-dev-env.ps1
powershell -ExecutionPolicy Bypass -File .\scripts\setup-dev-env.ps1 -Update
powershell -ExecutionPolicy Bypass -File .\scripts\setup-dev-env.ps1 -Install
powershell -ExecutionPolicy Bypass -File .\scripts\setup-dev-env.ps1 -Bin .\bin -Install
powershell -ExecutionPolicy Bypass -File .\scripts\setup-dev-env.ps1 -Update -Tools dxc,slang,glslang
```

- The default invocation is a preview. It does not change files. Instead it reports the Windows SDK version it found and the current versus configured versions for the managed toolchain components.
- `-Install` creates `.\bin` when needed, applies managed tool installs or updates, attempts Windows SDK installation when the SDK is missing, and copies `fxc.exe` into `.\bin` when the SDK is already installed.
- Use `-Bin` when running the script outside the repo root. The default `bin` path is relative to the current working directory, not the script directory.
- Use `-Tools` to limit setup to a comma-separated selection of `dxc`, `slang`, `glslang`, and `3dmigoto`.
- `-Update` re-runs the same version-aware checks and applies managed tool installs or updates without attempting Windows SDK installation. If the SDK is already installed, it can still copy `fxc.exe` into `.\bin`.
- The script will not downgrade a newer local managed tool install. It updates only when the configured package is newer than the installed one. It does not currently force-refresh same-version cached tool archives.
- When you use the in-game devkit overlay or MCP workflow, point `devkit_set_tools_path` at this same `.\bin` directory if the game ships a conflicting `dxcompiler.dll` or other toolchain helpers.

Managed tool minimum versions have a single source in `cmake/tool-versions.cmake`. The setup script reads that CMake file rather than maintaining another set of version constants. To print the currently configured versions, run:

```powershell
cmake -P .\cmake\tool-versions.cmake
```

Manual tool setup is still supported if you prefer to manage `.\bin` yourself. Download the corresponding Windows x64 archives from the release pages linked above, then copy `dxc.exe` with `dxcompiler.dll`, `slangc.exe`, `glslang.exe`, and `cmd_Decompiler.exe` into `.\bin`. CMake checks the reported DXC, Slang, and glslang semantic versions during configuration and warns about versions older than the configured minimums; newer compatible versions are accepted. Run `scripts/setup-dev-env.ps1 -Update` to update managed tools to those configured versions.

Install the Windows SDK if it is not already present. The setup script will attempt this automatically when run with `-Install`, or you can do it manually:

* `winget install --id Microsoft.WindowsSDK -e --silent`

The setup script downloads the official Windows release archive for the configured glslang minimum version. The standalone compiler in `.\bin` is sufficient for GLSL builds.

Use Windows SDK `10.0.26100.0` or newer. `fxc.exe` comes from the Windows SDK. CMake can find it in the SDK install path, and the setup script will also copy it into `.\bin` when it can. The DXC package should provide `dxc.exe` together with `dxcompiler.dll`; some DXC releases also ship `dxil.dll`, which is fine to keep alongside them in `.\bin` but is not required by the current devkit MCP path. `slangc.exe` and `cmd_Decompiler.exe` are also expected there unless you have an equivalent toolchain arrangement of your own.

Update the submodules

* `git submodule update --init --recursive`

Configure the project

* `cmake --preset clang-x64`

Build the project

* `cmake --build --preset clang-x64-release`

### LLVM shader sources

DXIL LLVM text can be checked in as `name_0x12345678.ll` or
`name_0x12345678.lib_6_6.ll` (other SM6 profiles may be used in the suffix).
The module itself specifies the shader model and entry points; assembly does
not compile HLSL or retarget the module. Keep only one active source per hash.
Rename working variants such as `name_0x12345678.patched.ll` to the canonical
name before placing them in the addon source folder.

CMake builds `assemble_shader` from `src/assemble_shader.cpp`, loads
`dxcompiler.dll` from the repo `bin` directory, assembles and
validates the source, then embeds the generated `.cso` through the normal shader
pipeline. Validation uses the compiler's internal validator; `dxil.dll` is not
required with the supported modern DXC toolchain. Generated binaries stay in
the build tree; do not check them into the game folder. No `dxa.exe` is required.
Live shader watching does not yet support `.ll`.
The assembler builds normally for the addon architecture: x64 builds load
`bin/dxcompiler.dll`, and x86 builds load `bin/x86/dxcompiler.dll`. The setup
script installs both from the same DXC package. For manual setup, extract the
package's `bin/x86/dxcompiler.dll` into the repo's `bin/x86` directory as well.

Build the live inspection tooling

* `cmake --build --preset clang-x64-debug --target devkit mcp_bridge`

----------------

*Note: for 32bit binaries use:*

* `cmake --preset clang-x86`
* `cmake --build --preset clang-x86-release --target generic`

----------------

*Note: for MSVC use:*

* `cmake --preset ninja-x64`
* `cmake --build --preset ninja-x64-release --target generic`

----------------

*Note: for Visual Studio use:*

* `cmake --preset vs-x64`
* `cmake --build --preset vs-x64-release --target generic`

### Automated configuration

Every folder inside `src/games/` is considered a game mod. The `CMakeLists.txt` file will perform the following steps:

* Search for `C:/Program Files (x86)/Windows Kits/10` for locations of `fxc.exe` and `dxc.exe`
* Search `src/games/**/*.hlsl` for shader HLSL files matching `{OPTIONALNAME_}{CRC32}.{TARGET}.hlsl` (prefer descriptive prefixes or pass/feature subfolders rather than bare hashes at the mod root):
  * shader CRC32 in hex formatted as `0xC0DEC0DE`
  * shader target including `{TYPE}_{MAJOR}_{MINOR}` (eg: `ps_6_6`)
  * the `hlsl` extension
* Associate each shader file with an output `embed/{CRC32}.h`
* Search for `src/games/**/addon.cpp` and associate a target based on the folder name with the output being `renodx-{target}.addon64` (or `.addon32` if targetted Win32)
* Add `src/addons/devkit/addon.cpp` as a target.


### Building a mod

Treat `src/games/generic` as a minimal authoring reference, not a folder to copy wholesale. Select only the capabilities proven by the target game's rendering pipeline; see [Making a RenoDX HDR mod](./MAKING_MODS.md) and `.agents/skills/setup-game-mod-dev/SKILL.md`.

### Devkit and MCP bridge

For live inspection, RenoDX also ships:

- `devkit`
  the game-side inspection addon
- `mcp_bridge`
  the MCP bridge process that exposes devkit to MCP clients

Common debug build command:

```powershell
cmake --build --preset clang-x64-debug --target devkit mcp_bridge
```

The bridge binary is written to:

- `build/Debug/renodx-mcp-bridge.exe`

For the practical inspection workflow and live shader iteration rules, see:

- `docs/DEVKIT_MCP.md`

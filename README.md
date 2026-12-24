[![Clang](https://github.com/clshortfuse/renodx/actions/workflows/clang-x64.yml/badge.svg)](https://github.com/clshortfuse/renodx/actions/workflows/clang-x64.yml) [![Ninja](https://github.com/clshortfuse/renodx/actions/workflows/ninja-x64.yml/badge.svg)](https://github.com/clshortfuse/renodx/actions/workflows/ninja-x64.yml) [![Visual Studio](https://github.com/clshortfuse/renodx/actions/workflows/visual-studio-x64.yml/badge.svg)](https://github.com/clshortfuse/renodx/actions/workflows/visual-studio-x64.yml) 

[![Discord](https://img.shields.io/discord/1408098019194310818?logo=discord&logoColor=%23fff&label=Discord&labelColor=%235865F2)](https://discord.gg/F6AUTeWJHM)

# renodx
RenoDX, short for "Renovation Engine for DirectX Games", is a toolset to mod games. Currently it can replace shaders, inject buffers, add overlays, upgrade swapchains, upgrade texture resources, and write user settings to disk. Because RenoDX uses Reshade's add-on system, compatibility is expected to be pretty wide. Using Reshade simplifies all the hooks necessary to tap into DirectX without worrying about patching version-specific exe files.


# Uses

RenoDX provides building blocks and development tools you can leverage when making game mods. Use only the capabilities your mod needs.

## HDR

Change a game's shaders and resource/output formats to preserve range through its rendering pipeline and present HDR correctly. This requires game-specific investigation and runtime validation, not just enabling an HDR swapchain.

If all you want is **postprocess HDR**, use **[RenoFX](https://github.com/clshortfuse/renofx)** instead of making a RenoDX mod. RenoFX is the alternative for applying HDR postprocessing; game-specific RenoDX mod development is for changing the game's rendering pipeline.

For game-specific HDR development, start with **[Making a RenoDX HDR mod](./docs/MAKING_MODS.md)**. It covers investigation, implementation, and validation, including a starter prompt for AI assistants that do not have local game access.

Modern RenoDX HDR mods generally use one of two schemes: **extend** (preserving and extending the game's vanilla look into HDR with Neutwo, a `ToneMapPass` option) or **replace** (replacing the game's tonemapper directly with PsychoV).

## Shader replacement

Replace game shaders to change rendering behavior, fix effects, or implement custom visuals. Supply additional parameters through shader buffers and expose controls through the addon's settings UI. Shader replacement is not limited to HDR mods.

## Resource and swapchain upgrades

Change render-resource and presentation formats where needed to preserve precision and range. Resource upgrades, shader replacements, and output conversion can be combined to suit the game's pipeline; format changes require compatible views, pipelines, and copy/resolve paths.

## Mod controls and overlays

Add settings and overlays, pass user-controlled values to replacement shaders, and persist configuration. These are reusable pieces for game-specific addons, not a requirement to copy every feature into each mod.

## Development tools

- **DevKit** provides live game inspection: capture frames, inspect draws, shaders, and resources, and iterate on shader replacements. It can also dump and decompile shaders. See the [DevKit and MCP workflow](./docs/DEVKIT_MCP.md).
- **decomp** provides standalone Shader Model 6.0+ decompilation. Shader decompilation is also available through DevKit, so authors can use the standalone tool or the integrated inspection workflow.

# Contributing

* See [CONTRIBUTING.md](./docs/CONTRIBUTING.md)
* For the live devkit and MCP workflow, see [DEVKIT_MCP.md](./docs/DEVKIT_MCP.md)

# Mods

* See [Mods page](https://github.com/clshortfuse/renodx/wiki/Mods)

# Utilities

* [renodx-fpslimiter.addon64](https://clshortfuse.github.io/renodx/renodx-fpslimiter.addon64) &ndash; FPS Limiter
* [renodx-devkit.addon64](https://clshortfuse.github.io/renodx/renodx-devkit.addon64) &ndash; Developer kit to help build addons
* [decomp.exe](https://clshortfuse.github.io/renodx/decomp.exe) &ndash; Shader Model 6.0+ Decompiler


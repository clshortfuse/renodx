# A Hat in Time: NVIDIA DLAA

The 64-bit addon uses a D3D12 output proxy for the game's D3D9 renderer.
Use a ReShade build containing both D3D9 user-pointer draw fixes
(`927b9f18` and `9fa8c6ec`). The final game draw relies on this behavior even
with DLAA Off. Older runtimes are not supported for this addon configuration.

DLAA is Off by default. On supported NVIDIA hardware, switch **NVIDIA DLAA**
on or off in gameplay without restarting. Reconstruction runs at the active
render resolution; it does not enable upscaling or frame generation.

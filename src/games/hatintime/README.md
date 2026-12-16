# A Hat in Time: NVIDIA DLAA

The 64-bit addon uses a D3D12 output proxy for the game's D3D9 renderer.
The entire addon requires a fixed ReShade runtime, even with DLAA Off.
Stock ReShade 6.8.0 is not supported. The tested 6.8.0.3 development build
includes `927b9f18` (separate vertex and index buffer handles), `b7e7882e`
(correct vertex range for indexed user-pointer draws), and `9fa8c6ec`
(release vertex sampler textures on D3D9 reset).

DLAA is Off by default. On supported NVIDIA hardware, switch **NVIDIA DLAA**
on or off in gameplay without restarting. Reconstruction runs at the active
render resolution; it does not enable upscaling or frame generation.

## Checking reconstruction in gameplay

With DLAA enabled, check a moving camera with both standard and complex
depth of field. Projection jitter should start only after a final scene draw
uses the reconstructed texture. Enter a menu or a scene without that draw,
then return to gameplay. Check that jitter stops and reconstruction resumes
without toggling DLAA. Check a sudden camera cut for trails from the previous
view, then pan slowly to confirm stable reconstruction. Preset Off must
disable DLAA.

## Checking brightness in gameplay

Start with **Game Brightness** and **UI Brightness** at their defaults of
203 nits. With the HUD visible, change **Game Brightness**: the scene should
change while the HUD stays fixed. Restore it to 203, then change **UI
Brightness**: the HUD should change while the scene stays fixed. Text drawn
as part of the scene follows **Game Brightness** instead.

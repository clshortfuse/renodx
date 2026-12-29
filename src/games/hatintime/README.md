# A Hat in Time: NVIDIA DLAA and Frame Generation

The 64-bit addon uses a D3D12 output proxy for the game's D3D9 renderer.
The entire addon requires a fixed ReShade runtime, even with DLAA Off.
Stock ReShade 6.8.0 is not supported. The tested 6.8.0.3 development build
includes `927b9f18` (separate vertex and index buffer handles), `b7e7882e`
(correct vertex range for indexed user-pointer draws), and `9fa8c6ec`
(release vertex sampler textures on D3D9 reset).

DLAA is Off by default. On supported NVIDIA hardware, switch **NVIDIA DLAA**
on or off in gameplay without restarting. Reconstruction runs at the active
render resolution; it does not enable upscaling or frame generation.

**Output Mode** switches between SDR and HDR10 (default) independently of
DLAA and Frame Generation. Both modes use RGB10A2. The final proxy and
HUD-less image use the same output preset. The legacy `SwapChainEncoding`
setting is no longer used.

## Checking Frame Generation in gameplay

Frame Generation is separate and defaults to Off. With compatible NVIDIA
Streamline libraries installed, enable **Frame Generation** and restart the
game to select the presentation path. After that restart, toggle it during
play. Preset Off disables both features without changing display encoding.

Build the `hatintime` Debug target and check the generated `prepare_fg.cso`.
With DLAA Off, move the camera and character and check the Streamline log for
multiple presented frames. Repeat with DLAA On. Check that missing scene
inputs pause generation and that returning to gameplay resumes it. Test a
resize and camera cut. For HDR, verify RGB10A2 and PQ/BT.2020 on the final
swapchain. The scRGB-nl proxy is an intermediate, not a supported scRGB
swapchain. **UI Reconstruction** uses a best-effort opacity mask for known
HUD draws after the scene. Check text, menu edges, and translucent elements
with the option on and off. Unsupported draws do not erase prior coverage.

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

# Display

These C++ modules change how the game reaches the display; they don't change rendering. `display.hpp` attaches `nvapi_hdr`, `borderless` and `focus` in that order, since focus reads the borderless state.

## HDR through DXGI (`nvapi_hdr.hpp`)

The game turns HDR on with NVAPI's old `NvAPI_Disp_HdrColorControl`, which switches the display itself, needs exclusive fullscreen and often leaves the wrong color space. The mod hooks it:

- When the game sets the mode, the call is recorded but not passed on. When it reads the mode, it gets the recorded one back.
- The swapchain events turn the recorded mode into the swapchain's color space: scRGB for FP16 back buffers, HDR10 (PQ) for 10-bit ones, sRGB with HDR off. Windows handles the display.
- ReShade's overlay is told about each change, since it otherwise reads the color space only at startup.
- When the swapchain gets an HDR color space, the add-on reads the display's peak brightness for the Peak Brightness default, retrying on later HDR transitions until Windows reports a peak.

## Borderless fullscreen (`borderless.hpp`)

Exclusive fullscreen is refused and shown as a borderless window at the back buffer size, centered on the monitor. ReShade reports the refused request back to the game, so it still believes it is fullscreen.

- The window style changes only during the game's swapchain calls, when DXGI would message the window anyway.
- DXGI's Alt+Enter is turned off, since it would enter exclusive fullscreen without going through ReShade.
- While fullscreen is faked, presents with VSync off add `DXGI_PRESENT_ALLOW_TEARING`, which a borderless window needs to show frames immediately.
- Leaving fullscreen restores the window's earlier style and position, as DXGI does.

A back buffer larger than the monitor (DSR) gets a window covering the monitor, which DXGI scales down. This is untested.

## Focus and background input (`focus.hpp`)

In exclusive fullscreen the game leaves fullscreen and turns HDR off when it loses focus, and doesn't always come back. While fullscreen is faked, focus loss is hidden from it: focus messages don't reach its window, and `GetForegroundWindow` returns its window when the game asks. Minimizing isn't hidden, because the game sizes itself from its window.

Since the game no longer knows when it is in the background, its input is dropped while it is, in any window mode: keyboard and mouse messages, `GetAsyncKeyState` and `GetKeyboardState`, cursor reads, moves and clipping, XInput pads (centered sticks, nothing pressed), and DirectInput 8 keyboard and mouse. Key and button releases still get through, so nothing stays held. Only calls made by the game's executable are affected. ReShade.log notes the first drop from each source.

## The game's swapchain (`game_swapchain.hpp`)

ReShade also reports VR swapchains (OpenVR, OpenXR) on the game's device. They have no window and aren't DXGI swapchains, so every module skips swapchains that `IsGameSwapchain` rejects.

## Limits

- AMD: the game also sets HDR through AMD AGS, which the mod doesn't handle, so AMD GPUs get no HDR from the mod.
- Pads read through libScePad, and DirectInput devices other than keyboard and mouse, still reach the game in the background.
- Unloading the add-on while the game runs could crash a thread waiting in the hooked `GetMessageW`.

## Checking a change

Checked in game so far: HDR in borderless fullscreen, Alt+Tab keeping fullscreen and HDR, turning HDR off and on in the game's menu, and the background input drops in ReShade.log. Check these again after a change, plus minimizing to the taskbar and restoring.

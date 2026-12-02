# DLSS workflow: rendering, frame handoff, and presentation

## SDR/HDR ownership on a D3D12 presentation proxy

Swapchain v2 decides whether the game outputs SDR or HDR. Requesting a D3D12
device for Frame Generation does not select an output mode. RGB10A2 can carry
either SDR or HDR10: the final shader encoding and DXGI color space must agree.
The bridge's intermediate texture format is a separate decision.

For D3D11-to-D3D12 presentation, the device proxy applies the selected color
space to the swapchain returned by its final `CreateSwapChainForHwnd` call.
The optional same-window non-flip bootstrap belongs to the **D3D11 output**
path; a D3D11 source with a D3D12 output does not use it.

Do not classify a ReShade swapchain as game-facing just because
`IsCreatingSwapchain()` is false. When ReShade's Streamline hook is effective
and installed, the factory forwards before entering RenoDX's outer creation
scope. ReShade can therefore report both initialization and resize of the
physical output outside that scope. Use the creation contract to establish
which chain receives the output; a shared HWND is not sufficient evidence.

To verify a mode switch, check the output chain's actual format, successful
`SetColorSpace1` result and rendered output separately. Host GPU readback proves
the host image, not what the display received. A successful `Present` does not
prove that Streamline generated a frame.

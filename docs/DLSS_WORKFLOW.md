# DLSS workflow: rendering, frame handoff, and presentation

The standalone **DLSS Fix** add-on is deprecated and unmaintained on `dev`.
Do not use it as the starting point for new Streamline integrations.

## Required per-game Streamline verification

Before moving on from a game's Streamline integration, run it in representative
gameplay with NVIDIA's development runtime. Record the selected SDK release,
resolve the DLLs actually loaded by the game, and compare their SHA-256 hashes
with that release's managed development binaries. A Debug addon build, matching
DLL names, or a production-runtime pass does not establish this.

Inspect the development diagnostics for the feature under test. For frame
generation, record successful post-Present state queries for consecutive
application frames, with exactly one application Present per query interval.
Record the SDK status and `numFramesActuallyPresented`; a count above one in
such an interval distinguishes generation from readiness. Use the existing
query rather than polling again and changing the interval. If the development
runtime or the feature evidence is missing, mark that game unverified.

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

## Capturing D3D9 user-pointer draws in A Hat in Time

Use the full-add-on ReShade runtime specified in the [Hat addon requirements](../src/games/hatintime/README.md).
Check the runtime loaded by the game, not just the headers used to build the addon.
For an indexed user-pointer draw with a nonzero `MinVertexIndex`, the uploaded
vertex buffer must cover `MinVertexIndex + NumVertices` vertices; correctly
separating the vertex and index buffer handles alone is insufficient.

To verify capture, inspect the standard depth-of-field sequence immediately
before motion blur (`0xA49E8882`). Expect one plain draw and seven indexed
draws. Each indexed draw needs a 12-byte upload and a matching 16-bit index
buffer binding. Copy the geometry before ReShade reuses its scratch buffers;
an indexed draw event alone does not establish that its indices were captured.
If the sequence is incomplete, leave the game's draws unchanged.

For a final `DrawPrimitiveUP`, adding an `on_drawn` callback changes how the
draw executes: RenoDX replays it through the command list before calling the
callback. ReShade reports the uploaded buffer through `bind_vertex_buffers`,
but that notification does not bind native stream 0. For this replay, bind
the buffer and stride from the matching upload before drawing and clear stream
0 afterward, as a successful `DrawPrimitiveUP` would. Check pixels on both
sides of the final target's diagonal: a successful present and a correctly
bound scene texture did not catch missing lower-right coverage in Hat.

`UIReplayBlend` classifies full-RGB source-over draws (straight or premultiplied)
for both D3D9 and D3D11. Only Hat's known UI shaders also replay opaque
replacement draws. Skip unsupported draws without discarding earlier coverage.
Unity omits incomplete coverage but still invalidates a scene when its UI target
is overwritten by a copy or clear.

For HUD coverage, start at the destination of the completed final scene draw
after `RenderIntermediatePass`. Check both the translucent credits and the red
star over the character in gameplay. The star shaders discard on texture
alpha but write zero output alpha at visible pixels with blending disabled.
Replaying every draw as source-over therefore misses the star, even on FP16.
Preserve the original shader's discard. For these two observed blend modes,
replay can track the fraction of background left in each pixel: start at one,
multiply by `1 - source_alpha` for source-over, and write zero for surviving
replacement fragments. Publish **one minus** that fraction as opacity. Check
the actual R8 input independently: D3D9 A8 readback proves producer coverage,
not the format, channel, or lifetime of the resource tagged for Streamline.

When accumulating in D3D9 target alpha, set **both** the color and alpha
blend equations for replay and for the complement draw. Leave separate-alpha
enable unchanged and restore both original equations afterward. Setting only
color factors passed with unified blending but made even untouched pixels
opaque with separate alpha enabled. A D3D9Ex-to-D3D12 test transported
opacity in BGRA8 alpha and extracted it into a separate R8 UNORM texture:
replacement, overlapping half-opacity layers, one layer, and untouched pixels
read `255, 192, 128, 0` in both blend configurations. This tests transport,
not Streamline's release of a tagged frame.

For a gameplay check, sample the imported BGRA8 and the extracted R8 on the
application's coprocessor queue, after extraction and before either texture is
reused. Compare each R8 byte to `255 - imported_alpha` at the same pixel.
Gate the sample on the gameplay star draws as well as the indexed credits
shader: the credits shader also runs on the title screen. In a 1280x720 Hat
capture, the star-and-credits frame had 2,252 fractional R8 pixels, all in
the lower-right quadrant; a star-only frame had 397 opaque pixels and no
fractional pixels. Neither frame had a mismatch in 921,600 comparisons.
Use these counts as observations, not thresholds for animated content.

Verify reuse separately from mask contents. For each rotating input set,
record the application frame ID and slot at submission. After its Present,
record the SDK's presented-frame count, input fence identity, target value,
and completed value. At the next write to that slot, match the old frame,
slot, and fence; its completed value must have reached the recorded target.
Exclude the device-removed sentinel (`UINT64_MAX`). In Hat gameplay, frame
3582 reported two presented frames and target 3582 while the fence was still
at zero. The same slot was reused at 3584. Startup receipts with target zero
and one presented frame do not exercise this case. Normal reuse does not
establish safe cleanup on reset or when a completion receipt is missing.

## Registering the outer D3D12 presentation provider

When the adapter selects ReShade on Streamline output, initialize the device
proxy registry before calling `compatible_presentation::Use(DLL_PROCESS_ATTACH)`.
The registry accepts one D3D12 backend provider; an occupied slot is not
replaced. On unload, call `Use(DLL_PROCESS_DETACH)` before tearing down the
registry. A rejected attach has nothing to withdraw.

Registration installs the outer provider but does not establish readiness. The
device proxy publishes readiness only after creating the final D3D12 output
chain and applying its color space. An in-place buffer resize keeps the same
chain; releasing it clears readiness before native release, even when the
device survives. Readiness is not a generated-frame count.

For a D3D11 host with a separate D3D12 output, a host `ResizeBuffers` resets
frame inputs and releases host sources without destroying the output chain.
The next host Present checks the new dimensions and required buffer count.
A same-size reset with enough buffers should not recreate or resize the output
unless recovery was already pending. Test this after FG becomes active: verify
retained Off, recovery, current input tags and consecutive generated-frame
evidence. Test an actual size change separately from a same-size reset.

### Capturing D3D11 temporal inputs

Call `unity_frame_capture::Use` on attach and detach even when frame generation
is off. It registers the constant-buffer shadows that `D3D11PixelConstants`
reads for camera capture. Unity adapters must not register them a second time.

Use a separate `D3D11Texture` for each input. Capture on the immediate context
at the draw where the source is still bound, before the engine reuses it. A
later draw with an unbound slot or unsupported texture leaves the previous
copy intact. Before consuming it, check `View()` for a non-null handle and
match `FrameIndex()` to the application frame: zero is a valid frame ID, not
an absence sentinel. The copy preserves source pixels; it does not establish
that another queue or the SDK has finished reading them.

For a pre-UI scene, use `CreateSnapshot` with a compatible typed view. Copy
before the source is overwritten and keep the snapshot and view alive through
handoff. Unity's direct and intermediate copies both finish in `AfterCopy`.

`Preprocessor` now takes a ReShade device, resource handles and an immediate
command list instead of native D3D11 pointers. Prepare motion before exposure,
keep shader bytecode alive for the cached passes, and clear compute bindings
between dispatches and vendor evaluation. Restore the game's original compute
state afterward. Reset cached outputs before destroying the device.

Pass the immediate ReShade command list and a `D3D11Reconstruction::Evaluation`
to `TryEvaluate`. The host initializes NGX and copies successful output back
into the scene on that list. Keep the caller's state scope around the entire
operation: Batman saves native compute bindings before preprocessing, whereas
Unity restores its command-list snapshot after evaluation, including failure.

For a D3D11 capture like Tunic's, supply frame-matched inputs and orientation
to `D3D11Integration`. Missing UI coverage disables recomposition for that
submission only. Leave the alpha slot empty without moving scene color from
`u3`. A failed synchronization is not a missing mask: do not reuse busy inputs.

Borrow `HudlessInput::producer_commands` only during synchronous resolve.
Copy on the producer's immediate list between its reuse wait and ready signal.
The D3D12 output queue encodes the pre-UI snapshot using the captured output
settings. Do not record source work on the output worker.

### Submitting an application frame

Call `TryBeginSimulation(frame_index)` only from a known application
simulation-start callback. If the adapter observes only rendering or Present,
skip that call. `SubmitFrame` can acquire the application's frame token without
issuing Reflex sleep or a simulation-start marker. Use the actual frame ID;
captured frames need not be consecutive.

On the D3D12 output proxy, prepare frame inputs in the selected handler's
`before_render` callback. Use its `before_present` callback to submit them:
it runs after the outer backbuffer's composition commands have been submitted
and before native Present. If composition is rejected, no such notification
is issued. The general proxy before-present callback runs before composition;
it is not interchangeable with the selected handler's submission callback.

After the submitted application's Present completes, call `FinishFrame`.
An output-worker or generated Present is not that completion. Finishing releases
the active token, but does not withdraw its resource tags. The host withdraws
outstanding tags before another token allocation, on disable, or when the
output chain is invalidated. Chain invalidation does not emit `PresentEnd`.
For a temporary input gap, request Off with resource retention; this is not
SDK shutdown. On a bound, feature-ready runtime, Off does not require input
dimensions, formats, or a backbuffer count. Leave unknown values unset rather
than inventing sizes before the first capture. Fixed and Automatic still
require valid frame dimensions, formats, and a backbuffer count.
The shared provider reports **Ready** on successful submission. It promotes
that same frame to **Active** only when the completion reports more than one
present across consecutive application frame IDs. The first measurement after
a gap, reset, failed marker or failed query cannot establish generation.
Discarding an ambiguous count does not discard a valid retirement fence.
Neither Ready nor Active forces a temporal history reset.

Pass the current saved Reflex preference even when frame generation is Off or
temporarily suspended. Active frame generation promotes Reflex Off to On without
changing the saved preference; On + Boost stays On + Boost. A previous frame's
output dimensions may still be useful during suspension, but its Reflex setting
may be stale.

When another queue will overwrite or release the tagged inputs, call
`FinishFrame(options, &completion)` and deliver that result to the producer
that handed off the matching frame. Use its owned fence and value, not a
later status query or the producer's newest capture ID. A valid fence with
value zero requires no wait; a missing fence does not establish retirement.

When D3D11 writes a shared texture and Streamline reads its D3D12 view
directly, both handles refer to the same allocation. Before signaling that
D3D11 may write again, make the D3D12 queue wait for the SDK completion of
the frame that tagged that allocation. Waiting only for output composition
does not order the SDK reader. Before releasing the pair on reset, wait for
the queued work, including that SDK dependency, to finish.

For HUD-less conversion, track SDK completion against the **converted texture**
that was tagged, not its copy source. Reuse a free or retired texture first.
If every texture in the pool is busy, enqueue a GPU wait on the writing queue
for the oldest texture with matching completion evidence. If none has that
evidence, skip interpolation for this application frame rather than overwrite
a texture the SDK may still read. A queued wait orders future GPU writes; it
does not by itself make immediate CPU-side destruction safe.

Replacing a HUD-less tag submitted by the game does not transfer frame ownership
to RenoDX. Before enabling replacement, identify how the game-submitted frame
signals that the SDK has finished reading that replacement texture. Completion
from a separate RenoDX submission is not evidence for the game-submitted tag.

`DLSSGState::numFramesActuallyPresented` counts all frames presented since
the preceding `slDLSSGGetState` call, not just generated frames. For example,
two real frames with no interpolation can produce a count of two. Use a count
above one as evidence of generation only when the measurement interval covers
exactly one real frame on the selected output. Discard the initial sample and
re-establish that interval after a gap or failed query.

For settings, read `utils::dlss::frame_generation::CopyStatus()` rather than
calling `slDLSSGGetState`: a UI query would restart that measurement interval.
`frames_to_generate_max` counts generated frames only; add the real frame when
displaying a multiplier. Zero and `dynamic_mfg_supported == false` are also
the initial and shutdown values, not proof that a capability query succeeded.

## Streamline hook-owner lifetime

For a Streamline 2.x mod that suppresses submitted tags by type, set the
module's `v2::drop_submitted_tag_type` predicate before `streamline::Use`
attaches and clear it before detach. Both `slSetTag` and `slSetTagForFrame`
apply it to top-level tags, including null-resource clears. Return false for
unrelated types. Do not use this predicate to replace resources or to suppress
clears for a type whose live tags the mod forwards.

Add-ons participating in the shared Streamline hook owner stay loaded for the
life of the process. Register participants before rendering starts. An explicit
owner handoff requires all participating callers to stop issuing rendering and
Streamline calls and wait for in-flight callbacks to return before changing the
registry. Detach withdraws that add-on's callbacks before the successor refreshes
its hooks. Resume rendering only after handoff completes. Pinning a DLL keeps
its code mapped; it does not make callback registration or detachment safe
during rendering.

A failed detach does not necessarily mean the old add-on is still elected. If
hook removal failed, keep rendering stopped and retry detach after resolving
the failure. If the successor was elected but could not refresh its hooks,
recover from the successor; retrying detach on the old add-on does not refresh
those hooks.

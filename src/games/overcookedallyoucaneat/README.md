# Overcooked! All You Can Eat

The D3D11 addon embeds the Uber replacement (`0x3806037E`, SM 4.0, `b13`). PsychoV 35 and Neutwo preserve bloom and vignette, scale linear RGB by its maximum channel to fit the packed SDR LUT and restore that scale after decoding the grade. Vanilla keeps the original clip and allows user grading. Preset Off bypasses custom grading and disables DLAA and frame generation without selecting a different output mode.

DLAA uses the scene before tilt shift (`0x200666E0`, `t0`) when available. Kitchens without that pass use Uber's scene input (`t1`), not its scalar texture (`t0`). Both paths refresh motion after object draws. Native FXAA runs unless DLAA produced output for that frame. Frame generation uses the post-FXAA scene before UI and requires a restart when enabling the D3D12 output proxy.

## Verification

Build `cmake --build --preset clang-x64-debug --target overcookedallyoucaneat`. The build generates `build/overcookedallyoucaneat.include/embed/0x3806037E.h` and links `build/Debug/renodx-overcookedallyoucaneat.addon64`. No loose Uber shader is required.

Test Arcade → Co-op → Couch. Verify that frame generation resumes after the title resize, pauses while the lobby has no scene, and becomes Active in the kitchen. Check moving characters, camera motion, HUD orientation and fallback FXAA with DLAA off. Compare Preset Off, Vanilla, Neutwo and PsychoV 35 in SDR and HDR10.

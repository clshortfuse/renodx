# Final Fantasy VII Remake Intergrade

## Native DLAA (D3D12, x64)

DLAA is off by default. It uses the game's temporal jitter at native resolution. Keep game TAA enabled. The game can rotate up to four TAA targets during gameplay. After enabling DLAA or encountering a new target, allow 120 matching scene frames for the targets to settle. Missing inputs leave game TAA in place.

### Manual verification

1. Build `cmake --build --preset clang-x64-debug --target ff7remake`. Verify `renodx-ff7remake.addon64` and the `dense_motion` and `compose_dlaa` compute embeds.
2. In gameplay, compare Off, K and M while panning and moving a character. Check that the scene TAA draw (`0x4729683B`) is followed by motion decode, NGX evaluation and composition. Verify downstream scene sampling uses reconstructed RGB and original TAA alpha.
3. Check a camera cut, loading, menu return and resolution change. Confirm the game keeps rendering during gaps and reconstruction resumes without stale history. Check Preset Off, then exit cleanly.

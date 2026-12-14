# Gears Tactics native HDR tone mapping

Enable native HDR. The custom path uses the captured compute and raster LUT
builders and the native HDR raster composite. Vanilla+ is the
initial setting for new configurations. Existing configurations retain their
saved selection. Vanilla and Preset Off restore the game shaders.

Vanilla+ keeps the SDR filmic toe and extends highlights along the curve's
midgray tangent. The other choices are PsychoV35, PrismTM and RenoDRT. Dark
shadows reference the game's SDR grade. RenoDRT, PsychoV35, and PrismTM also
blend toward the SDR midtone contrast and color, fading out toward highlights.
The game still handles scene exposure,
bloom and vignette before sampling the LUT. The generated LUT preserves the
artist LUT's original SDR sampling coordinates and blend weights.

The custom LUTs apply the game's post-tonemap color scale and scene fade
before encoding the HDR scene carrier. The final composite blends the
separate UI in linear light with a 203-nit UI cap.
Translucent UI can still show brighter scene pixels through it.

## Captured HDR shaders

- `0xC29D7F6F` and `0xEA1C6FF4` build 32³ LUTs without and with an artist LUT,
  respectively. Both hashes were captured in Tactics HDR. The replacements
  bake a peak-relative gamma-2 scene value, compensating for the native 1.05 gain.
- `0xEC96FD43` builds the same type of LUT in raster draws. The menu and
  cinematic captures use it for the full scene with Async Compute disabled.
  A 640×480 scene pass also uses this shader during the Async Compute cinematic.
- `0x4334A02D` reads the scene and BGRA8 UI and writes to the RGB10A2 swapchain.
  The custom branch encodes BT.2020/PQ. The addon checks the native HDR10 color
  space before enabling any replacement.
- The cinematic scene writes directly to RGB10A2 in both Async Compute modes.
  The compute path upgrades backbuffer-sized RGBA8 typeless UAVs to 16-bit
  UNORM views on supported D3D12 devices. The raster tonemap (`0x30EACEE2`)
  dithers before the scene write to soften the steps in its 8-bit path.
  Other LUT variants and in-scene overlays need coverage checks.

## Build and test

Build with `cmake --build --preset clang-x64-debug --target gearstactics`.
The output is `build/Debug/renodx-gearstactics.addon64`. The five hashes above
should be present in `build/gearstactics.include/embed/shaders.h`.

Start the game via the manual ReShade launcher and verify both LUT and composite
replacements in DevKit. Compare Vanilla+ to native SDR in a matching scene, cycle
PsychoV35, PrismTM and RenoDRT, and confirm bright opaque UI follows the UI slider.
Check Vanilla and Preset Off, HDR-to-SDR switching, and gameplay, menus, and
cinematics with Async Compute on and off.
Compare the cutscene fade to Vanilla from the same scene and check that
transparent overlays, opaque UI, and HDR highlights still render correctly.
For fog, compare the same camera view and confirm that the compute scene UAV
and the following SRV both use R16G16B16A16_UNORM.

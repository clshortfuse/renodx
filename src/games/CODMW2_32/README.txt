Call of Duty: Modern Warfare 2 - separate 32-bit single-player RenoDX port

Target: CODMW2_32. The existing CODMW2 x64 source is unchanged.
Requested executable: C:\Users\ctied\Desktop\New folder\iw4sp.exe.
The live verification process ran from F:\SteamLibrary\steamapps\common\Call of Duty Modern Warfare 2.
Both match the engine targets used here. Desktop executable SHA256:
  9f1f1b3c75c5401fc54cd85ad2edb1946a449189da7bfd0b25d3d8299407fca9
The running Steam executable has a different whole-file hash:
  1b7f0d45b44a39a17898aa3dcf924da92f4ce30bd0cd0a74c8c997c00e170bb6
Build identity: x86/PE32, timestamp 0x4B7215E1, SizeOfImage 0x02150000.
The addon rejects other executable names, architectures and build identities.

Rendering
  Ten MW2 x64-captured ps_3_0 replacements are inherited as candidates.
  Their HLSL, injection layout, RenoDRT/PsychoV24/PsychoV35/PrismTM,
  post-tonemap gamma order, finite-safe bloom/particles and pre-tonemap N2
  grade/highlight reconstruction are preserved. No post-tonemap 4000-nit
  expansion is added. Vanilla retains the existing SDR bounds.
  Float resource clones, GPU readback blit with CPU fallback, display proxy,
  and native D3D9 draw-scoped bloom blend restoration are retained.
  D3D9 shader bytecode is independent of CPU bitness, but matching API alone
  does not prove matching shaders or grading. Verify hashes and appearance
  through x86 DevKit before calling coverage confirmed.
  No x64 native engine filter, archive/sound-cache or command console is enabled.

Input defaults
  Raw mouse input: on. Ported from the existing x86 COD4 cursor-relative IAT
  bridge. WM_INPUT movement retains native sensitivity, ADS and camera math;
  menus/buttons/wheel and overlay capture keep their native handling.
  The x64 CL_MouseEvent address/calling convention is not reused.
  Plutonium-style mouse lag fix: on. Only the exact push 2 / IAT-call sequence
  to SetThreadExecutionState is suppressed. Other display wake calls survive.
  Verified import slots in the supplied executable:
    GetCursorPos 0x691308, SetCursorPos 0x6912F4,
    PeekMessageA 0x691328, GetMessageA 0x691324.
  Matching execution-state call: 0x4D89E5 (IAT slot 0x691238).
  Installation locates imports by name; it does not write fixed import addresses.

FPS defaults
  Performance > In-Game FPS Limit (com_maxfps): 120 FPS, range 0-500.
  Ctrl-click to type a custom value. 0 = uncapped.
  Smooth Frame Pacing: on. Retains the engine limiter and finishes fractional
  display-frame deadlines with an adaptive high-resolution timer plus short
  spin finish. Late frames pass immediately. No competing RenoDX FPS cap.
  The visible D3D11/12 proxy is paced once; native D3D9 is used when proxy is off.
  Native registration: 0x600B90; dvar pointer: 0x145B6F8.
  Frame-loop load: 0x496AD9; native 1000/FPS division: 0x496B24.
  Current integer +0x10, latched +0x20, type +0x0C = 5, modified +0x0D.
  Live read-only scan confirmed name, type, value offsets and frame signature;
  the console value at capture was 0. No runtime memory writes were used.
  The addon checks identity, instruction bytes, dvar name/type and writable
  memory before writing a requested limit. It never patches the frame loop.

Build/install - user workflow
  cmake --preset clang-x86
  cmake --build --preset clang-x86-debug --target CODMW2_32
  Output: build32/Debug/renodx-CODMW2_32.addon32.
  Use 32-bit addon-enabled ReShade as d3d9.dll beside the chosen iw4sp.exe.
  Install the addon beside it. Do not use the x64 addon or x64 ReShade loader.
  No game-folder files were installed or overwritten during source preparation.
  For runtime inspection, install the x86 DevKit addon and use LivePath:
    C:/Users/ctied/Documents/renodx/src/games/CODMW2_32
  If needed, build the tools with the same clang-x86-debug preset and targets:
    devkit mcp_bridge

Validation
  Completed: x86 CMake configure/target discovery; ten ps_3_0 shader compiles;
  D3D11 display-proxy vertex/pixel and D3D9 readback-blit vertex/pixel compiles;
  live read-only native FPS scan; offline mouse import/call-site scan.
  Pending user addon build/install and runtime checks:
  - Confirm RenoDX loads and the ten inherited shader hashes match.
  - Compare normal, DOF/hurt and night-vision scenes; check bloom/UI/gamma.
  - Test look movement, ADS, sensitivity, menus, buttons/wheel and overlay input.
  - Test 120/144 FPS and a typed custom cap, 0/uncapped and smoothing off.
  - Compare frame timings, then repeat with display proxy on/off.
  No DevKit connection was available during preparation, so no live shader
  replacements or native input/pacing changes were activated in the running game.

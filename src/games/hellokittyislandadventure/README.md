# Hello Kitty Island Adventure

Experimental Windows x64 Direct3D 11 addon. SDR and HDR10 output work independently of the optional motion bundle. Vanilla keeps the game's grade. PsychoV-35 is opt-in. Preset Off resets grading and disables DLAA and frame generation without forcing SDR.

## Optional character motion

The stock motion pass misses animated characters. Both temporal features require a local bundle built from your own compatible installation. Do not redistribute the bundle or commit it. The generator reads the installed data without modifying it and writes only to the current directory.

1. Close the game. In an empty working directory outside the game and repository, use Windows x64 Python 3.12 with UnityPy 1.25.4 and lz4 4.4.5. The generator uses the Windows system D3D compiler.
2. Set the two paths below and run in PowerShell:

```powershell
$game = 'D:\SteamLibrary\steamapps\common\Hello Kitty Island Adventure'
$tool = 'C:\path\to\renodx\src\games\hellokittyislandadventure\tools\build_character_motion_bundle.py'
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install UnityPy==1.25.4 lz4==4.4.5
.\.venv\Scripts\python.exe $tool "$game\Hello Kitty_Data\StreamingAssets\aa\StandaloneWindows64\definitions"
```

3. Only after generation succeeds, copy `renodx-character-motion-marked.bundle` beside `Hello Kitty.exe`. Keep the JSON verification report locally. Do not replace existing files or alter the game's `definitions`. If the input version or marked shader IDs do not match, leave temporal features off.
4. Enable DLAA or frame generation in RenoDX. Restart after enabling frame generation so the presentation proxy can start. To uninstall the optional component, close the game and remove only the bundle you added.

## Verification and limits

The addon uses private material copies for eligible opaque characters. It requires a marked character draw on the current camera motion target before the bloom pass. Menus, loading screens and views without that draw can pause reconstruction and generation. A missing or incompatible bundle is not a reason to substitute camera-only motion. Check the ReShade log for load errors and restart after correcting the bundle.

Use DevKit reconstruction diagnostics to check matching frame IDs for depth, motion and the HUD-less scene, DLAA copy recording, and **Active** rather than **Ready** for generation. Compare animated edges, camera movement and UI against both features off. The marker proves a draw was issued, not that every moving pixel is covered. Transparent materials, game updates and other camera paths require separate verification.

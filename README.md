# FREECRAFT 3D

Single-player voxel survival project for Unreal Engine 5.7 on Windows. Early source milestone. The native terrain tests run independently. Both Win64 Development targets compile and link. Content generation, play and packaging remain unverified. See [development progress](PROGRESS.md).

## Play the standalone Windows preview

[Highlands](Preview/README.md) runs on 64-bit Windows independently of Unreal. Run Preview\Build.cmd to compile and test it, then launch Preview\Highlands.exe. Its 160 × 160 world uses the same terrain generator. It has separate saves and a CPU renderer. The Unreal target continues to stream chunks.

## Unreal build

1. Install UE 5.7 and Visual Studio 2022 with Game development with C++, MSVC and the Windows SDK.
2. Right-click FreeCraft3D.uproject and generate Visual Studio project files. Build FreeCraft3DEditor with Development Editor / Win64. Open the project.
3. In a clean editor session run Tools → Execute Python Script and choose Content/Python/build_content.py. Save any open work first because the script switches levels. This is intended to generate BP_Ranger, M_Strata, M_Tide and Highlands under /Game/Frontier. Restart to use the assets. Without generation, missing asset log messages are expected and the code falls back to the native character and the engine shape material. Water is opaque in fallback mode.
4. Use Play in a new editor window. The engine Entry map is the default empty host. The game mode constructs lighting and terrain at runtime. The generated Highlands map is an optional empty host.
5. Close the editor, then run PackageWindows.bat from a Windows command prompt for a Development build in Saved/WindowsBuild. Set UE_ROOT if the engine is outside its default location.

## Wildlife

Both versions use the same rabbit movement code. Up to six rabbits hop on level dry ground and flee within four blocks of the player. They have no collision or drops. Unreal draws instanced cube parts. The Windows preview tests the same parts against the terrain depth buffer.

## Playing

Select one of three slots with Up/Down. Left/Right selects Survival, Creative or Exploration for a new slot. N rolls a seed. Enter opens the slot. For a named save launch with a map argument such as `/Engine/Maps/Entry?World=Vale?Seed=91?Mode=1`. Existing saves retain their mode and seed.

- Move with WASD and mouse. Space jumps, Shift sprints and Ctrl crouches. R toggles creative flight. Space and Ctrl change altitude in flight or water.
- Mine with left click. Select material with 1–9 and place with right click. Harvest leaves for food. E toggles the field kit. C in the kit consumes two wood and three stone to make a pick. Three copper replaces stone when available. Use a copper pick for crystal.
- F5 toggles a collision-aware chase camera. Mining and building have a 6.5 m reach in both views. F6 saves. P pauses and saves. Escape works in standalone play and may stop PIE in the editor. Autosave runs every minute of gameplay.
- F2 cycles scalability, brackets adjust chunk radius, minus and equals change sensitivity.

## Portable tests

Run `bash Tests/check.sh` on Linux with Python 3 and g++. This checks project JSON, Python syntax, generated header order and the standalone terrain kernel with ASan and UBSan.

# FreeCraft 3D • Highlands preview

Extract the ZIP and open Highlands.exe on 64-bit Windows. This native, software-rendered preview shares the Unreal terrain generator. It has its own controls, save files and 160 × 160 world. The terrain edge stops movement.

Six wild rabbits can appear near you on dry ground. Approach one to see it flee. They are decorative and regenerate when you reopen a world.

## Play

- Choose Survival or Creative with Left / Right. N changes the seed for a new world. Enter opens the selected mode's existing save or starts a world.
- Move with WASD and aim with the mouse. Space jumps or swims up, Ctrl swims down, Shift sprints. R toggles flight in Creative.
- Left click mines a block. Select a material with 1–9 and right click to build. Collect leaves to restore food.
- E opens the field kit. C crafts a pick from 2 wood and 3 stone or copper. Copper takes priority. A stone pick mines copper and a copper pick mines crystal.
- F6 saves. Esc pauses or resumes. Q while paused saves and exits. The game also saves every 45 seconds during play.
- Survival and Creative each use one local file in %LOCALAPPDATA%\FreeCraft3DPreview. These files are separate from Unreal saves.

## Source and checks

In the source repository run Preview\Build.cmd with Visual Studio C++ and the Windows SDK installed. It builds a standalone executable and checks mining, placement, crafting, reloading and rendering. Highlands.exe --smoke exercises a hidden window and one paint cycle. The renderer uses a 480 × 270 internal resolution and four CPU threads.

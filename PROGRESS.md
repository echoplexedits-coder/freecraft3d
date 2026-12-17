# Development record — 0.2

## Windows validation

UE 5.7 Development Win64 builds of FreeCraft3DEditor and FreeCraft3D compiled and linked with MSVC 14.51 and the Windows SDK 10.0.26100.0. UnrealBuildTool flags were `-NoUBA -NoDebugInfo -NoPCH -MaxParallelActions=2`. Native terrain tests passed under MSVC. The editor command exited without producing the expected assets. No play session, cook or package has been verified.

## Terrain checks

The terrain kernel uses a dense byte grid with a neighbor halo, deterministic integer hashing, interpolated heights, surface bands, caves, ores, trees and sea fill. Tests compare every visible face of four 16-wide chunks with a 32-wide build across 20 seeds. They also exercise negative coordinates, boundary removals, replacement and seed variation.

## Implemented in source, awaiting Unreal verification

- Game and editor targets, procedural mesh plugin, map defaults and Windows UAT script.
- Three concurrent worker jobs at most. Immutable edit snapshots, stale result rejection, hidden-face culling and per-material sections. Game thread creates collision and unloads distant tiles.
- Input, camera, interaction traces, block inventory, two pick tiers, survival meters, respawn, flight and simplified swimming. Three save slots, selection HUD, pause, manual and periodic saves. A failed load disables overwriting the affected slot.
- Movable sun, atmosphere, fog, skylight and graphics presets. Lumen, TSR and virtual shadows requested by config. Editor script for a character Blueprint subclass, two procedural materials and empty host level. No binary Unreal assets generated yet.

## Next validation pass

1. Run the editor content script. Resolve UHT, engine API and shader errors. Check the cooked asset list and confirm correct colors and translucent water.
2. In PIE check initial spawn, movement, exposed face winding, trace section IDs, cave collision and cross-border mining. Travel quickly during chunk rebuilds and verify fall recovery. Check save/reload after editing both sides of a boundary and after a failed load. Test pause and slot travel in standalone.
3. Profile mesh section collision cooking and frame times in Unreal Insights on integrated and discrete GPUs. Snapshots now query the local chunk and its eight neighbors. Profile this index on edited worlds and investigate greedy meshing and collision batching. No performance numbers yet.
4. Test the spring arm against walls and cave ceilings and add an animated body. Swimming currently approximates natural sea columns. Add fluid simulation, underwater effects, weather, more biomes and structures, wildlife, spatial audio, PBR art and effects.
5. Expand inventory, equipment, food, recipes, stations and construction parts. Add custom world and difficulty forms, settings persistence, accessibility and full menu navigation. Verify packaged Windows gameplay before distributing.

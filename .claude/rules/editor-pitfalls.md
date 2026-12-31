---
paths:
  - "pipeline/unreal/**"
---

# Editor pitfalls (maps, Blueprint DSL, asset edits, retargeting, materials, castle_level, sf-city-level)

<!-- moved from CLAUDE.md (2026-10-23) to load only when these files are opened -->

## Editor pitfalls

**Maps**
- Never `duplicate_asset` a map. Use `EditorLoadingAndSavingUtils.save_map` (Save As), then restart the editor (`unreal.SystemLibrary.quit_editor()` and relaunch) before opening the copy.
- Save As fails ("Unable to overwrite existing package") when the target map was loaded earlier in the session. Quit, move the old `.umap` out of `Content/`, relaunch and Save As again.
- Never reload the currently open map from Python.
- Before stopping PIE, wait a couple of seconds after `HighResShot`; once the editor asserted on `GameViewport.IsUnique()`.

**Blueprint DSL** (`editor_toolset` `write_graph_dsl`)
- `elif` nests as the last form of the previous branch.
- FText pins take no literals; enum pins take quoted names (`:Channel "ECC_Pawn"`).
- `Utilities|IsValid` is a macro with no bool output.
- One bad form leaves an empty graph. Read the graph back and check `LogScript: Warning` in the log.

**Asset edits**
- Struct arrays such as SkeletalMesh materials and BlendSpace samples are copies. Rebuild the whole array, call `modify()`, then `save_loaded_asset(..., only_if_is_dirty=False)` and verify after a reload.

**Retargeting**
- `add_default_ops()` leaves the Root Motion op without bones. Set root/pelvis yourself.
- Keep the template `CR_Mannequin_FootIK` alpha at 0 on UE4-style skeletons.
- CharacterMovement floats the capsule about 2.2 cm, so drop the mesh by that much.
- Tripo clips pin the hips; ground them per clip (FF2 scripts `275`–`289`).

**Materials**
- A TextureSample on an sRGB-off grayscale texture needs `SAMPLERTYPE_LINEAR_GRAYSCALE`. Otherwise the compile fails silently: `MaterialEditingLibrary.get_statistics(m).num_pixel_shader_instructions == 0`.
- The landscape grass mask (`383`) must be `never_stream` with no mipmaps. After changing it, run `grass.FlushCache`.

**Collision cooked in play** (the list of 2026-12-01)
- A spline mesh (or anything whose collision is cooked at run time from triangles) has its collision in the editor and none in a cooked game unless its mesh has Allow CPU Access: the game logs "UStaticMesh::GetPhysicsTriMeshData: Triangle data from ... cannot be accessed at runtime". The caves' tunnels let her through in the package only. `package_mistward.ps1` fails a Development run whose log has the line.

**castle_level**
- Run `340` before `380`.
- `340`'s traces skip pack foliage and props (`trace_to`).
- Interiors need their own capped-exposure PostProcessVolume.
- The scanned barrels (`SM_Scan_Barrel*`) render as a grey patchwork; use the pack's `SM_barrel_01/02`.


- **sf-city-level safety:** after changing anything walkable, re-run `708` (flood fill + barrier walls) and check it reports 0 remaining fall edges; the walk test (`709` plan, `710` in PIE) reports clipping, falls, doors and stuck legs.

## UE 5.9 (the move of 2026-11-29, `docs/ue59_report.md`)

- **Cascade is a plugin**: `UParticleSystem` and its spawns live in the `Cascade` plugin's `CascadeRuntime` module (in the module's dependencies and the uproject's plugins); spawn through `UCascadeFunctionLibrary`, not `UGameplayStatics`.
- **`Printf`'s format is checked when it compiles**: `FMath::RoundToInt` / `FloorToInt` of a double are `int64`; given to `%d` they fail (C7595). Cast to `int32`.
- **Python's trace channels have names**: `TraceTypeQuery.ECC_VISIBILITY` / `ECC_CAMERA` (the old `TRACE_TYPE_QUERY1` / `2`, the same values, warn); `EditorLevelLibrary` is `UnrealEditorSubsystem` / `LevelEditorSubsystem`.
- **A Niagara system saved by 5.8 compiles again in every session** when play first asks for it: `952` compiles and saves them all; run it after importing a pack's systems.
- **Brokenspire's play logged matrix ensures on 5.9 and now and then ended on `LumenMeshCards.cpp`'s `WorldOBB` assertion** (2026-11-29 to 2026-12-29): the wilds' plant groups, registered empty and filled in parts (`rd.PlantsFull34`, `wilderness.md`). "InverseFast ... non-invertible" lines in the log again mean another group filled that way.
- **A procedural mesh's collision is keyed by its mesh id** (the list of 2026-12-01, PR 6): 5.9 derives a body setup's GUID from its simple shapes and flags (`UBodySetup::InvalidatePhysicsData`), leaving the triangles to the provider's `GetMeshId`, which `UProceduralMeshComponent` does not give: every procedural mesh cooked on the game thread with the same flags got the first one's triangles from the derived data cache (every town's walked ground one shape, up to 3.9 m off its own vertices). Make procedural meshes with `RDNewProcMesh21` (`URDProcMesh21`, its triangles' hash as its id). Measure a collision against the mesh's own vertices (`884 walk21`), never against the formula that made them: both are the code's. The old levels' default subobjects (`IVSection`'s and `RTCell`'s ground) are still the engine's class.
- **A session's first play is slow**: brokenspire's first load took 108 to 186 s against 5.8's 80. A test step reads what it measures once it is built (`IsBuilding()` false, its counters set), never after a fixed wait.

## The list of 2026-12-03b (list 23)

- **`unreal.Rotator`'s positional places are roll, pitch, yaw**: `Rotator(0, yaw, 0)` is a pitch. Name the arguments. `Rotator` has no `rotate_vector` in Python.
- **`TextureExporterTGA` asserts and takes the editor down** on a texture whose source format it does not take (`SupportsTexture`: `T_FloorTile_v1_BaseColor`). Do not export textures to read their colour in a stage that must finish.
- **A handle held across a level load**: `SystemLibrary.is_valid` on it raises ("Cannot nativize ... ObjectInstance is null") instead of returning False. Wrap it in a try.
- **A zero or NaN scale is a crash**: a transform the renderer cannot invert makes Lumen's cards assert (the palisaded villages' crash: `InverseFast` errors 20 ms after each palisade was laid). Refuse it where it is laid (`RDLaySane23`) and log it.

## Stopping what a script is in the middle of (2026-12-23)

- **A package run stopped from outside leaves `DefaultEngine.ini` changed**: `package_mistward.ps1` sets the packaged game's start map and game mode for the cook and puts them back in its `finally`, which a killed process never runs; the next run then refuses ("no GameDefaultMap / GlobalDefaultGameMode to set"). Look at `git diff claude_ue5/Config/DefaultEngine.ini` after stopping one and put the two lines back (`L_Fig4_Meadow`, `BP_Fig4GameMode`).
- **PowerShell hands `$null` to a Windows call as an empty string**: `FindWindow($null, "Wait for ZenServer?")` asked for a window of class "" and never found the dialog, so `editor.ps1`'s launch hung behind it. Pass `[NullString]::Value`.

## The list of 2026-12-28 (list 34)

- **A texture's new size limit is seen after a restart**: the asset registry keeps the old size tag in the session that changed it (`987 texsize`). Count what is left from a fresh editor.
- **The uncooked game started off screen must open a map with a hero**: `/Game/RandomDungeon/Maps/mistward_castle_select` with the start switches, as the package does. Its first run at a new place can stall on loading; repeat it before reading a frame rate.
- **`git apply --unidiff-zero` lays a hunk at the line number given**, wherever that is by now: a hunk landed in another function and compiled. Read the diff after it, or copy whole files.
- **A cherry-pick can bring its neighbour's block with it** without a conflict: compare the result with the file it should equal.
- **One run of a new measuring script before five are queued**: five queued runs of a script with a wrong path gave five empty files.
- **Try each switch in a session of its own when the first try changes the next**: a textures' pool that fills over a session made every later switch look slower.
- **A Shipping crash can be read**: its report (`%LOCALAPPDATA%\claude_ue5\Saved\Crashes`) holds the stack's addresses, and the program's `.pdb` in `claude_ue5\Binaries\Win64` names them (`llvm-symbolizer`). Do it before guessing: the crash of 2026-12-31 was the engine's texture streaming thread, not the change made that day.
- **A full-screen test needs its window in front**: `display20f` started by a script opened behind Explorer, and Windows kept the monitor's resolution (seen on 2026-12-31; it had failed on 12-24 and 12-26 too, unwatched). Look at which window is in front before looking for a fault in the game.
- **A failure once in many runs is repeated before it is explained or waved off**, and the report says how often it was seen.

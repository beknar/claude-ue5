# Unreal 5.9 Preview 2: the test on the older copy, and the conversion

The repository moved to 5.9 for good on 2026-11-29: section 7. Sections 1 to 6 are the test on the older copy that came first.

Tested 2026-11-28/29 on `E:\code\claude-ue59`. The copy stands at `a781fa1`, after PR #149 (list 18's stands); the current repository is 13 commits ahead, with the gates, the tents and the giants (PRs #150–#152). The engine was UE 5.9.0-60738873 (Preview 2) at `E:\Program Files\Epic Games\UE_5.9`. Each result is compared with the same test's 5.8.3 record.

**Summary:** with two small source changes the project builds, cooks and plays on 5.9. Every test step passes once the editor is warm, except one strict window check (5 rays in 38,575). All 23 runs of the packaged game passed. The behaviour that differs most is a long compile at the start of each new editor session. It makes the tests' first steps fail.

## 1. What broke

| What | In 5.9 | Fix in the copy |
|---|---|---|
| Cascade (`UParticleSystem`, `SpawnEmitterAtLocation` / `Attached`) | moved into a plugin: link errors | `CascadeRuntime` added to `PublicDependencyModuleNames` in `claude_ue5.Build.cs` (only for 5.9 and later); `{ "Name": "Cascade", "Enabled": true }` in the `.uproject` |
| `FString::Printf` with `%d` given `FMath::RoundToInt` / `FloorToInt` of a double | the format is checked at compile time; these return `int64`: error C7595 | `(int32)` casts: `RDWildRoads14.cpp:22, 24`, `RDCave16g.cpp:235`, `RDCave16h.cpp:626` |

Nothing else needed changing: no Python stage, test or asset was edited for 5.9.

## 2. New warnings (they build)

- **Cascade's spawn functions are deprecated** in favour of `UCascadeFunctionLibrary` (C4996): `RDCombat.cpp:2422–2423`, `RDMistward.cpp:51–52`, `RDFortress25.cpp:95`, `SSArena.cpp:243, 253`, `SSFighter.cpp:151`.
- **`ReadFloat16Pixels` is deprecated** (C4996): `RDTower24.cpp:1204`.
- **Possibly uninitialised locals** (C4701; not new: 5.8's builds give the same four): `RDCave16g.cpp:164` `S`, `RDReel16.cpp:136` `Out` and `Shore`, `RDWildWorld.cpp:2120` `At`.
- **An engine header's** `CountBits` 64-bit deprecation (not ours).
- **The editor's Python**: a `DeprecationWarning` for `TraceTypeQuery.TRACE_TYPE_QUERY1`, and `EditorLevelLibrary` deprecated in favour of `UnrealEditorSubsystem`. Both still work.
- **The cook**: an ini section renamed. `Config/DefaultEditorPerProjectUserSettings.ini`'s `[/Script/ModelContextProtocolEngine.ModelContextProtocolSettings]` should be `[/Script/ModelContextProtocol.ModelContextProtocolSettings]`.

## 3. What behaves differently

- **Each new editor session compiles before it plays.** The first play of a session compiles 112 Niagara effects (about 90 s, for example "NS_Hit_Arrow05 took 89 s"). It also waits on about 314 static meshes "being ready before playing" and creates pipeline states, which takes 2–3 minutes in all. Test steps that start in that window fail: their first city's windows not boarded, the first house not entered, `HighResShot` pictures missing, the `lod16` hitch, `closed17w` and `trade16`. Every one passed when the same run was repeated in the warm editor. (Corrected during the conversion: 5.8 compiled them too, about 190 a session, the longest 40 s; 5.9 takes longer, and its first map load is longer: brokenspire's 108 to 186 s against 5.8's 80.)
- **The first-ever play of brokenspire on 5.9 blocked for 25 minutes** on mesh rebuilds, so the first `884` run reported NO_EDITOR. The assets were saved by 5.8 and were not re-saved in 5.9. Re-saving them would likely end this, but 5.8 could then no longer open them.
- **A new ensure, not fatal:** `!Geometry->IsEvicted()` (`RayTracing.cpp:1105`), "Dynamic ray tracing instance skipped because geometry 'Ground' is evicted": the wilds' dynamic ground.
- **Scalability defaults changed:** `r.VolumetricCloud` per Effects quality, MegaLights' transmission, the virtual shadow maps' PCSS for directional lights at High and Epic, Lumen's `CardClipSphereCulling`, and the media's HDR precision. Their effect on the project's pictures was not compared with 5.8's.
- **Five 5.8 Fab plugins are not in 5.9's engine.** The code uses none of them.
- **Frame times differ.** The wilds were faster: `lod16`'s p50 was 24.1 ms with the drawn levels of detail and 25.0 ms without, against 35.2 and 33.6 ms in 5.8. The medieval square in `windows18` was slower: 11.9 fps with boards and 11.4 without, against 22.5 and 25.1 in 5.8. Those were measured in different sessions on a loaded machine, so treat them as a hint, not a measure.

## 4. The tests (warm editor, 5.9 against 5.8's records)

| Test | 5.9 | Notes |
|---|---|---|
| `868` (castle, `all`) | the same as 5.8 | 12 steps fail on both engines (`basics`, `torch`, `heights`, `helmet`, `tomemana`, `martial`, `harvest`, `recipes`, `options`, `names`, `ranged`, `growth`: steps not kept up since the later lists); no step fails on 5.9 alone |
| `884 stalls18, closed17, services, shops17, minimap17, nanite16` | pass | |
| `884 building17` | passes | `view_corr` 0.66–0.99 (5.8: 0.52–0.79) |
| `884 panes17` | passes | 49 glowing, 1,294 dark, 0 mismatched |
| `884 windows18` | **fails narrowly** | every city boarded (Heaven 2,331 glass); 5 stray rays of 38,575 at Brokenspire met "other" instead of a board, failing the strict `board_out == rays_out`. It failed the same way on every 5.9 run. |
| `888 scrub18, closed17w, loading17, minimap17w, nanite16, trade16, lod16` | pass | |

## 5. The Shipping package (`package_mistward.ps1 -Test -Out builds\ue59_ship`)

- **The cook and build:** 1 h 24 min with nothing cached for 5.9; `BUILD SUCCESSFUL`; 0 cook errors. 238 warning lines against list 18's 161 (5.8). They are the same kinds: the Unarmed animation blueprints' Control Rig hierarchy notes (156 against 100), materials without a valid shader map (27 against 20), the 20 duplicate external actors and the same three failed material instances. 5.9 adds the ini rename above and a MetaHuman "Optional Content folder not found" note.
- **The game:** 30.1 GB in 83 files (5.8's list 18 package: 30.7 GB in 95; the copy lacks the gates, tents and giants).
- **Its runs: all 23 passed, with no crash reports:**
  - the menu, Brokenspire, the castle and every dungeon, and the fortress's open alien tiers;
  - the five wild cities, the skyscraper, Closed Structures' store, the horse, a village and the cave tower;
  - the window's size and scaling, and the console.
  - **The wilds' long run:** 20 minutes and 3.88 km at 58–89 fps, its memory in use 6.5 to 6.6 GB.
  - **Peak memory:** 4.0 GB in the menu (5.8: 3.0), 5.7 to 7.3 GB elsewhere (5.8: 5.8 to 7.1).
- **The package showed no warm-up problem:** every run passed on its first try (the cook builds the game's shaders and meshes beforehand).

## 6. What the current repository would need for 5.9

1. **The Cascade module and plugin** (done 2026-11-29): the `Build.cs` line, version-gated to 5.9 and later, and the `.uproject`'s `Cascade` plugin entry. 5.8 has a `Cascade` plugin too (`Engine/Plugins/FX/Cascade`, enabled by default, the Cascade editor only); in 5.9 it also holds the runtime (`CascadeRuntime`). With both in place 5.8 builds the module and its editor opens the project with no plugin prompt.
2. **The same three `int32` casts** (done 2026-11-29; 5.8 builds them): `RDWildRoads14.cpp:22, 24`, `RDCave16g.cpp:235`, `RDCave16h.cpp:626`. All are unchanged in the current code. A grep of one-line `Printf` calls found no others that are doubles (`RDCave16.cpp:1221` and `RDList15l.cpp:287` compiled in the copy).
3. **Compile the 13 newer commits' code** under 5.9 (`RDList18d.cpp`, `RDList18e.cpp`, `RDList18f.cpp` and their hooks). They were never built against it, and a multi-line `Printf` would not show in the grep.
4. **Soon, not now:** move the seven Cascade spawns to `UCascadeFunctionLibrary`, replace `ReadFloat16Pixels`, and rename the MCP ini section (the four C4701 locals can be initialised too, though 5.8 warns of them already).
5. **The tests:** let the editor warm up (one play of the level, or wait for Niagara's compile) before a timed run, or have the drivers wait for it. Otherwise each session's first steps fail.
6. **The assets:** decide whether to re-save them in 5.9 to avoid the long first-play rebuild. That cannot be undone for 5.8.

## 7. The conversion (2026-11-29)

The repository itself on UE 5.9.0 Preview 2: what changed, and how it was tested.

**What changed:**
- **The engine:** the `.uproject`'s `EngineAssociation` is "5.9"; `build_cpp.ps1`, `package_mistward.ps1`, `package_starship.ps1`, `799`, `ue_exec.py`, the hand-off launchers, `CLAUDE.md`, `README.md` and the documents name `UE_5.9`. The 5.8 engine's Fab plugins (`docs/assets.md`) are not in 5.9; nothing uses them.
- **The build, with no warning left:** the Cascade module (`CascadeRuntime`) and plugin; the seven Cascade spawns through `UCascadeFunctionLibrary`; the three `int32` casts; `CountBits64` for a 64-bit mask (`RDList17.cpp`); `ReadFloat16Pixels` with `FReadSurfaceDataFlags`; the four C4701 locals given a value; the MCP ini section renamed.
- **Python:** the 59 `TRACE_TYPE_QUERY1` / `2` uses are `ECC_VISIBILITY` / `ECC_CAMERA`; `EditorLevelLibrary` is gone from the pipeline.
- **The assets:** `952` asked all 858 Niagara systems under `/Game` to compile in 5.9 and saved them (0 saves failed; a compile's own failure is in the editor's log, not counted), and `869` saved the materials' usages again. They no longer open in 5.8. In a fresh session 134 of the 183 systems play asks for load ready; 49 (MagicProjectilesVol4's and Hearthvale's) still compile once a session, why not found.
- **The tests:**
  - **The drivers wait for play to settle** (`868`, `884`, `888` through `settle_play.py`): no Niagara system still compiling (`URDEditorPlay::NiagaraCompilesPending`, which polls the ones nothing uses) and no set still building, before arming. A fresh session then settled in 1 to 7 s after the wilds' wait.
  - **`884 windows18`** waits for each city's boards, names what a stray ray meets (`TraceWindow18`'s fifth field), and from outside looks past what stands before a window (a market tent, the invisible walking ground where the street rises to a low sill).
  - **`884 panes17`** reads until the panes agree with the lights (they follow them half a second late), at 20:30: at 23:00 every household could be asleep and no light burn.
- **A fault found on the way, fixed in the game:** an inside board left out for the furniture (in the towns' buildings and the wild houses alike) now stays out only when the furniture lies across the board's own line through the window, at three points along it (`FilterBoards18`, a trace against the building level's actor only). A shelf's box had held three of a board's points while the shelf stood clear of the opening: a Graymourne window showed the street on 25 of its 525 inside rays. A board is now kept, partly in a piece, where the piece covers only part of it; a piece laid without collision never keeps a board out.
- **PR #155's review:** the test's inside rays count what they meet beyond the window's outer face as seen through (before, any "other" passed, the street too, so the Graymourne fault would have passed the test).

**The tests on 5.9, in the editor:**

| Test | Result |
|---|---|
| `884 windows18, stalls18, gates18, gateprobe18, building17, closed17, panes17, services, shops17, minimap17, nanite16` | all pass (`building17` and `panes17` after the fixes above; `building17`'s failure was one window onto a near-flat view, 0.18 at a spread of 12.2, the rerun 0.57 to 0.95) |
| `888 scrub18, lod16, closed17w, loading17, minimap17w, nanite16, trade16, tents18, giants18, giants18p` | all pass, first run |
| `868 all` | as 5.8: the same 12 steps fail on both (section 4); `traps` failed once (the ward's throw read at 195 cm/s, sampled once a frame, as `.claude/rules/mistward.md` says) and passed with `tiers` |

**The Shipping package** (`869`, then `package_mistward.ps1 -Test -Out builds\ue59final`):
- **The cook:** 14 minutes (the copy's first 5.9 cook took 84); `BUILD SUCCESSFUL`, 0 errors, 162 warning lines (list 18's on 5.8: 161).
- **The game:** 30.8 GB in 83 files.
- **Its runs:** all 23 passed with no crash reports. The wilds' run out of Brokenspire's gate by its lever, the journey, a save and a load (0.0 m from where she saved), and 20 minutes' walk (3.87 km) at 61.5 to 84.2 frames a second (5.8: 62 to 89), its memory in use 6.5 GB at the start and 6.3 at the end. Peak memory 3.2 GB in the menu (5.8: 3.0), 5.8 to 7.6 elsewhere (5.8: 5.8 to 7.1).

**Not done:** the 12 stale `868` steps (stale on 5.8 too) were not brought up to date; the 49 systems that still compile each session were not explained; the scalability defaults' effect on the pictures was not compared.

## The copy's state

The copy is changed locally and nothing is committed; its push URL is disabled.
- **Changes:** its pipeline paths point at `claude-ue59` and `UE_5.9` (174 files); `build_cpp.ps1` takes `-Ver 5.9`; the `Build.cs`, `.uproject` and three source fixes above.
- **Left as it was:** the current repository `E:\code\claude-ue5` was only read.
- **The editor:** reopened on the copy in 5.9 at the end.

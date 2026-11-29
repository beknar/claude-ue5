# Unreal 5.9 Preview 2 on the older copy: the report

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

- **Each new editor session compiles before it plays.** The first play of a session compiles 112 Niagara effects (about 90 s, for example "NS_Hit_Arrow05 took 89 s"). It also waits on about 314 static meshes "being ready before playing" and creates pipeline states, which takes 2–3 minutes in all. Test steps that start in that window fail: their first city's windows not boarded, the first house not entered, `HighResShot` pictures missing, the `lod16` hitch, `closed17w` and `trade16`. Every one passed when the same run was repeated in the warm editor. 5.8 did not do this.
- **The first-ever play of brokenspire on 5.9 blocked for 25 minutes** on mesh rebuilds, so the first `884` run reported NO_EDITOR. The assets were saved by 5.8 and were not re-saved in 5.9. Re-saving them would likely end this, but 5.8 could then no longer open them.
- **A new ensure, not fatal:** `!Geometry->IsEvicted()` (`RayTracing.cpp:1105`), "Dynamic ray tracing instance skipped because geometry 'Ground' is evicted": the wilds' dynamic ground.
- **Scalability defaults changed:** `r.VolumetricCloud` per Effects quality, MegaLights' transmission, the virtual shadow maps' PCSS for directional lights at High and Epic, Lumen's `CardClipSphereCulling`, and the media's HDR precision. Their effect on the project's pictures was not compared with 5.8's.
- **Five 5.8 Fab plugins are not in 5.9's engine.** The code uses none of them.
- **Frame times differ.** The wilds were faster: `lod16`'s p50 was 24.1 ms with the drawn levels of detail and 25.0 ms without, against 35.2 and 33.6 ms in 5.8. The medieval square in `windows18` was slower: 11.9 fps with boards and 11.4 without, against 22.5 and 25.1 in 5.8. Those were measured in different sessions on a loaded machine, so treat them as a hint, not a measure.

## 4. The tests (warm editor, 5.9 against 5.8's records)

| Test | 5.9 | Notes |
|---|---|---|
| `868` (castle) | passes | no regression |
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

1. **The Cascade module and plugin:** the `Build.cs` line (it can stay version-gated so 5.8 still builds) and the `.uproject`'s `Cascade` plugin entry. 5.8's engine has no `Cascade` plugin (no `Cascade*.uplugin` under its `Engine/Plugins`), so 5.8 would warn about the entry or refuse it (not tried): add it when the project moves.
2. **The same three `int32` casts:** `RDWildRoads14.cpp:22, 24`, `RDCave16g.cpp:235`, `RDCave16h.cpp:626`. All are unchanged in the current code. A grep of one-line `Printf` calls found no others that are doubles (`RDCave16.cpp:1221` and `RDList15l.cpp:287` compiled in the copy).
3. **Compile the 13 newer commits' code** under 5.9 (`RDList18d.cpp`, `RDList18e.cpp`, `RDList18f.cpp` and their hooks). They were never built against it, and a multi-line `Printf` would not show in the grep.
4. **Soon, not now:** move the seven Cascade spawns to `UCascadeFunctionLibrary`, replace `ReadFloat16Pixels`, and rename the MCP ini section (the four C4701 locals can be initialised too, though 5.8 warns of them already).
5. **The tests:** let the editor warm up (one play of the level, or wait for Niagara's compile) before a timed run, or have the drivers wait for it. Otherwise each session's first steps fail.
6. **The assets:** decide whether to re-save them in 5.9 to avoid the long first-play rebuild. That cannot be undone for 5.8.

## The copy's state

The copy is changed locally and nothing is committed; its push URL is disabled.
- **Changes:** its pipeline paths point at `claude-ue59` and `UE_5.9` (174 files); `build_cpp.ps1` takes `-Ver 5.9`; the `Build.cs`, `.uproject` and three source fixes above.
- **Left as it was:** the current repository `E:\code\claude-ue5` was only read.
- **The editor:** reopened on the copy in 5.9 at the end.

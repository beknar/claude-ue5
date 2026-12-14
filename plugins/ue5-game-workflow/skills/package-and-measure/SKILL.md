---
name: package-and-measure
description: Build claude-ue5's packaged Windows game (869 material usages, the full cook, package_mistward.ps1 into builds\<name>, its -Test runs), rebuild just the Shipping exe after a code-only change, and measure frame rates in the package (perf_mistward.ps1, square_fps.ps1, perf_doc.py / square_fps_doc.py into docs/performance.md and docs/square_fps.md). Use at the end of an improvement plan or to measure a change's cost.
when_to_use: The user asks to build the shipping binary; a plan's last PR; measuring frames per second in cities, biomes or squares; comparing before and after a change in the packaged game.
---

# The package and its measures

## Building

1. **Editor closed** (`editor-session` skill: `editor.ps1 quit`).
2. **`869`** (`pipeline/unreal/869_*.py`) first, in the editor, after any stage that brought new materials or meshes
   into a map. It saves the materials' usage flags a packaged game needs (Nanite, voxels, spline meshes, skeletal).
3. **The full package:** `pipeline\package_mistward.ps1 -Out builds\<name> [-Config Shipping|Development] [-Test]
   [-Only run,run]`. It cooks every map, stages, archives, copies the runtime DLLs next to the exe, and puts
   `DefaultEngine.ini` back whatever happens. Its whole log is `<Out>\package.log`. It fails on any cook error
   except the known bad assets.
4. **`-Test`** plays the package in each of its places (menu, town, castle, each city and dungeon, the console and
   display runs, the wilds' half-hour walk) and checks each got there, kept running and left no crash report. A run
   that fails once and passes alone is a flake: say so.
5. **A code-only change** (no UPROPERTY, asset or default object change) needs only the Shipping exe:
   `Build.bat claude_ue5 Win64 Shipping -Project=<uproject>` with the editor closed (`build_cpp.ps1`'s NETFXSDK
   stand-in, and Fab plugins without source disabled). Copy
   `claude_ue5\Binaries\Win64\claude_ue5-Win64-Shipping.exe` over the package's
   `Windows\claude_ue5\Binaries\Win64\` copy, then check its size and time.
6. `builds/` and `renders/` are never committed: a package holds the packs' cooked content.

## Measuring

- **`pipeline\perf_mistward.ps1 -Out <package> -Label "<label>" [-Res 3840x2160,1920x1080] [-Only kind:name,...]
  [-PlacesFrom <places>] [-NoDoc] [-NoProfile] [-GpuCaptures n] [-Upscaler 0..5] [-Quality27 n] [-SquareDynRes n]`**
  plays `-RDPerf` (each city's square and street, each biome at its nearest site) and writes `perf|` lines (plus
  `cpu25|`/`gpu25|`) to `claude_ue5\SourceArt\perf16\perf_<label>_<res>.txt`. `perf_doc.py` writes the tables into
  `docs/performance.md`. Never reuse the reference label ("BEFORE LIST16 changes"): every later run replays its
  places.
- **`pipeline\square_fps.ps1`** maps the squares point by point at 4K (`-RDSquareMap`). `-AB` measures a rule on and
  off. `square_fps_doc.py` and `square_dynres_doc.py` write the docs.
- **The GPU's passes** come from a Development package only. Shipping compiles ProfileGPU out.
- The player's saves and settings are set aside and put back by the scripts. Check that the user's own
  `GameUserSettings.ini` choices survive.

## Rules learnt

- **Three cities a game at most.** A long game slowed the GPU to a third. Readings from games run close together
  only: the same points read 28 fps in the morning and 20 to 25 later.
- **A slow GPU spell** after a scalability or dynamic resolution change lasts seconds. Settle before measuring, and
  average two readings or take the faster where they are more than 5 fps apart.
- **Shipping and Development logs differ.** A Shipping log lacks the stats. Read the run's own lines.
- **A reading of one run is not a measure.** Run with, without and with again in one session. Say when a difference
  is within the machine's drift.
- Keep a run's records under `SourceArt/perf16/` only when the docs cite them. Move probes and smoke runs to the
  scratch folder.

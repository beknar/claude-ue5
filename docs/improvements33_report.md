# The list of 2026-12-26: the forge windows, the wasteland's villages, forts and camps, the maps, the recorder (report)

The list ([improvements33.txt](improvements33.txt)) asked for windows that differ from building to building in the forge cities, a village
kind of the wasteland's own, the new lands' places on the map and in the console, raiders' forts and scavengers' camps five times as large,
a bar of the way to the dungeon's next part, a Gameplay page of its own with a difficulty slider, and a way to record a game. The plan
([improvements33_plan.md](improvements33_plan.md)) has eight pieces, a pull request each. What each built is in
[wilderness.md](levels/wilderness.md) and [mistward_castle.md](levels/mistward_castle.md). This page gathers what was shown, what was not,
and the package.

## The pieces

| Piece (pull request) | What it did | Switch (0: as before) | Shown by |
|---|---|---|---|
| 1 (#353) | The plan | | |
| 2 (#354) | The Gameplay page's own lines, the difficulty a slider, the bar of the next tier under the tier panel | `rd.TierBar33` | `868 menu33,tierbar33` |
| 3 (#355) | The two lands' 23 kinds of place on the maps and in `rd.GoToPoi` | `rd.Places33` | `888 places33` |
| 4 (#356) | The game records itself | `rd.RecordButton` hides its button | `868 record33`, the package's `record` run |
| 5 (#357) | A fire and a smoke of its own for each forge building's windows | `rd.ForgeWindows33` | `884 windows33`, `888 windows33` |
| 6 (#358) | The raiders' forts and the scavengers' camps five times as large | `rd.Forts33` | `888 forts33`, `RDWildProbe -Forts33` |
| 7 (#359) | The wasteland's villages | `rd.Village33` | `888 village33` |
| 8 (#360) | The Shipping package and its measures | | `888 fortkeep33`, the package's 47 runs |

## Getting there

In the game's console: `rd.GoToVillage wasteland`, `rd.GoToPoi raiders' fort`, `rd.GoToPoi scavengers' camp`, `rd.GoToPoi petrol station`,
`rd.GoToPoi giants' nest`, `rd.Pois` for the rest. `rd.Record` starts and stops a recording, as F9 does; `rd.RecordButton 0` or the Gameplay
page's line takes its button off the screen, and 1 brings it back.

## Checked besides

- **What a fort keeps** (`888 fortkeep33 -Light`): three raiders killed, the chief among them, stay dead after a save and a load, the other twelve are back, the chief's chest gave three things and stays open, and nothing of another place was kept.
- **What a wasteland village stands on** (the same step): no house or landmark of the one looked at has a corner over a gap.

## The package

`builds\list33\Windows\claude_ue5.exe`: Shipping, a full cook without an error, 40.8 GB. Its tests are 47 runs of the packaged game (`package_mistward.ps1 -Test`): every one reached its place and kept
running, with no crash report. The new ones, at 1280 x 720 offscreen:

| Run | What it did | Frames a second |
|---|---|---|
| `fort` | put her before a raiders' fort by `rd.GoToPoi`'s way; its 57 pieces stand | 111.0 |
| `camp` | put her before a scavengers' camp; its 64 pieces stand | 107.7 |
| `village_waste` | put her in a wasteland village | 99.4 |
| `forge_windows` | Ashenreach at noon with its windows | not counted |
| `record` | recorded itself for 168.7 s from the wilds, over the load, into a tower's level: 9661 frames, 8 left out, sound as long as the picture | not counted |

- **`record`** found a fault in the recorder, corrected in this piece. Over a long level load the recording hung and its file was never finished: Windows' writer made the silence of the load wait for the
  next picture, which the same thread was to bring. Before that the run had two faults of its own: drawn offscreen, the game was muted by the engine (its file was silent), and it began when she was already in the
  castle. It now unmutes the game, records from the wilds and Heaven into a tower's level, and asks for a sound that is not silent. The other 46 runs passed the first time; they were not run again after the
  correction, which touches the recorder's file alone.
- **`display20f`**, which failed in list 32's and list 31's packages, passed. Why it failed then is still not known.
- **`wild`**, the 20-minute walk: 3.96 km, the committed memory falling from 13.8 to 13.2 GB. List 31's step of 1.6 GB was not met.

## The frame rate

The Shipping packages before (`builds\list32`) and after ([improvements33.txt](improvements33.txt), `builds\list33`), 3840 x 2160 on the RTX 3060, two games each, turn about
(`perf_mistward.ps1 -Upscaler 5 -SquareDynRes 0`, the same places in the same world; `SourceArt/perf16/perf_L33_old_a`, `old_b`, `new_a`, `new_b`):

| Place | Before (two games) | After | Change | GPU ms, before | after |
|---|---|---|---|---|---|
| Ashenreach, square, 12:00 | 37.0 / 37.3 | 35.3 / 38.1 | -1 % | 25.8 / 25.6 | 26.9 / 25.0 |
| Graymourne, square, 12:00 | 40.2 / 41.2 | 39.7 / 37.8 | -5 % | 23.8 / 23.2 | 24.1 / 25.1 |
| Vel Morrath, square, 12:00 | 35.2 / 35.9 | 35.1 / 36.1 | +0 % | 26.9 / 26.5 | 27.1 / 26.2 |
| Kethrys Spire, square, 12:00 | 35.4 / 35.5 | 34.7 / 35.3 | -1 % | 26.7 / 26.8 | 27.4 / 26.8 |
| grasslands, biome, 12:00 | 46.1 / 45.3 | 46.0 / 44.2 | -1 % | 20.7 / 21.2 | 20.7 / 21.6 |
| marshes, biome, 12:00 | 43.3 / 43.8 | 43.3 / 44.2 | +0 % | 22.2 / 22.0 | 22.2 / 21.7 |
| dinosaur steppes, biome, 12:00 | 43.6 / 44.4 | 43.6 / 44.4 | +0 % | 22.1 / 21.7 | 22.0 / 21.7 |
| wasteland, biome, 12:00 | 45.6 / 45.9 | 45.5 / 46.5 | +1 % | 21.1 / 20.9 | 21.1 / 20.6 |
| wasteland, run, 12:00 | 44.5 / 44.8 | 44.5 / 45.4 | +1 % | 21.5 / 21.5 | 21.6 / 21.1 |

No change is claimed. Nothing of this list is in Graymourne, and the builds before it read 37.1 to 41.2 there over two days, so its -5 % is within what one place reads from game to game.

The new places at the same 4K settings, each game counted for 15 seconds (`SourceArt/perf16/wasteland33_3840x2160.txt`):

| Place | Frames a second (two games) | With its switch at 0 |
|---|---|---|
| before a raiders' fort | 45.8 / 45.7 | 37.4 / 35.3 (a small fort) |
| before a scavengers' camp | 46.2 / 46.3 | 48.2 / 48.3 (a small camp) |
| a wasteland village | 41.8 / 43.9 | not measured (the command finds no such village then) |
| the wasteland while the game records itself | 40.7 / 40.7 | 43.3 / 43.2 (not recording): recording costs about 6 % |

The switch at 0 puts her before the nearest small one, which may be another place with another view, so the two columns are not the cost of the size alone.

More in [performance.md](performance.md).

## Not shown, or left

- **Not every fort and camp is large.** Where the land has no level room clear of roads, water and other places the small one stays: 7 of the wasteland's first 50 cells; of the 25 nearest of each kind to
  Brokenspire one camp.
- **The camp is not the plan's to the letter:** six homes and a healer's tent where the plan had eight homes, one market stand where it had three; 18 people where it had 12. The fort has 15 raiders where it had 14.
- **The kit's houses are heavy:** up to 24,300 triangles, drawn as Nanite.
- **The villages' music** is the wasteland's own; none was chosen for the villages.
- **Not measured:** the villages against plain ones at the same place; the new places at night in the package; Closed Structures in the big forts and camps.
- **The recorder:** no microphone, and not while the screen is in HDR (it says so). A flash and a tone recorded together lay 5 and 128 ms apart in the file in two runs, so its sound can be up to about an eighth of a
  second off its picture. Its files were read by a program; nobody here has watched or heard one.
- **Ashenreach's windows** were looked at by seven of its 95 buildings.
- **`display20f`** failed in two packages and passed in this one, without a known cause.

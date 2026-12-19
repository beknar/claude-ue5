# The list of 2026-12-17: fixes, biomes, wild encounters and damage types (report)

The list ([improvements29.txt](improvements29.txt)) asked for fixes in the towns and the wilds, the console's wrapping and help,
the marshes, volcanoes and peaks brought to life, loot, mechanics and enemies of the wilds' own, damage types with blunt weapons,
resistances on armour and monsters, and the potions, wards, books and quests that go with them. The plan
([improvements29_plan.md](improvements29_plan.md)) split it into 26 PRs (some in two parts). Each one's own record, lessons and
limits are under its "Done" in the plan and in [the wilderness's document](levels/wilderness.md); the damage types, every weapon's,
spell's and monster's type and every resistance are in [damage_types.md](damage_types.md). This page gathers what was shown, what
was not, and the package.

The user's two choices (2026-12-17): the potions' and wards' permutations are rolled by rule; the resistances sit on armour.

## The PRs

| PR | What it did | Switch (0: as before) | Shown by |
|---|---|---|---|
| 1 | The game's console wraps its long lines; `help <name>` prints a variable's or command's whole help, and a name not found lists the names that contain it | `rd.ConsoleWrap29` | `884 console29` |
| 2 | The square's floating platform (list 24's awning hung on a wall) stands on its own posts or hangs from the wall, and every piece of every city's square over 20 cm with nothing under it is fixed by the same rule | `rd.Awning29` | `884 awning29` |
| 3 | The wilds' floating bushes and thatch: the plants whose wind moved them off the ground, the croft's gables; logs that collide | `rd.Float29`, `rd.Logs29`, `rd.Croft29` | `888 float29,logs29,croft29` |
| 4 | A locked box names who would hear or see it opened; theft noticed only by those who hear or see it (in 3D, in both Structures modes); the villagers kept off the stairs' flights | `rd.LockWarn29`, `rd.Hear29`, `rd.Steps29` | `888 lockwarn29,witness29,steps29` |
| 5 | The wilds' map teleports to any mark on it, revealed or not, she put down clear of it | `rd.MapAnyTp29` | `888 maptp29` |
| 6 | Brokenspire's ground blends into the farms outside its wall, no hard line | `rd.EdgeBlend29` | `884 edge29` |
| 7 | No shimmer on dark walls lit from inside, far from her | `rd.Shimmer29` | `884 shimmer29,shimmer29v` |
| 8 | No stutter in a walking line (the procession's file, the walkers' steps) | `rd.Smooth29` | `884 stutter29` |
| 9 | The square at dawn and dusk: the low sun's shadow cache kept steady while the clock turns it, the still clutter cached | `rd.Dusk29` (0 by default) | `884 dusk29`, the package by hour |
| 10 | The volcanoes' frame rate: the far monsters' poses ticked only while drawn | `rd.Volcano29` | `888 volcano29`, the package at 4K |
| 11 | The marshes wet (pools in the walked ground, reeds, mist) and Nature Water FX at the wilds' water and wet places; the world's `WorldVersion` 8 | `rd.Marsh29`, `rd.WaterFx29` | `888 marsh29,waterfx29` |
| 12 | The peaks alive: blown snow off the ridges, flocks, an eagle, goats and wolves, gusts | `rd.Peaks29` | `888 peaks29` |
| 13 | Lava rivers and pools that burn, ash falling, burned land and burning houses in the volcanoes | `rd.Lava29` | `888 lava29,ash29,burned29` |
| 14 | Twelve damage types on every hit | `rd.Types29` | `868 types29`, `888 types29` |
| 15 | Resistances and weaknesses on armour and monsters, capped at 75 % a type | `rd.Resist29` | `868 resist29`, `888 resist29` |
| 16 | The damage numbers on the cards; the balance check by hero and tier | none | `868 balance29` |
| 17 | Fourteen blunt weapons (maces, hammers, a maul, flails, staffs) | `rd.Blunt29` | `868 blunt29` |
| 18 | Blunt clips for every hero (a smash, a swing and a thrust each) | none | `868 bluntclips29` |
| 19 | Loot of each structure's and ruin's own, 26 new things | `rd.PlaceLoot29` | `888 placeloot29` |
| 20 | A mechanic for each of the 34 structure kinds: levers, a trap gauntlet, waves, climbing, a timed escape | `rd.Mechanics29` | `888 lever29,gauntlet29,waves29,climb29,escape29` |
| 21 | Enemies of the wilds only, by biome, giants at most four; their behaviours: packs circling, ambushes, casters keeping their distance, charges, swoops | `rd.WildFoes29`, `rd.WildBehave29` | `888 wildfoes29,behave29` |
| 22 | Resistance potions brewed from components found in their land, rolled by rule | `rd.Potions29` | `888 potions29` |
| 23 | Wards: runes set into a weapon or armour and glyphs bound to a spell | `rd.Wards29` | `888 wards29` |
| 24 | Books, notices and givers that point to where the potions' and wards' parts are, their rewards cached in the wilds | `rd.Lore29` | `888 questmark29`, `884 lore29`, `868 lore29` |
| 25 | The wilds' rewards varied with the new things | `rd.Rewards29` | `888 rewards29` |
| 26 | The Shipping package and the measures | | `package_mistward.ps1 -Test` |

Every switch above is on by default except `rd.Dusk29`.

The test rounds play in the editor in a 1280 x 720 window of its own (`-Light`); only the package's measures are at 4K.

## The package

The Shipping package with a full cook (`869` first) built with no cook errors: 39,829 MB in `builds\list29`. Its cook named
the same ten pack materials that fall back to the default as list 28's did, none new. 31 of `package_mistward.ps1 -Test`'s 32
runs passed in the full run and the 32nd alone, with no crash report, peak memory 7.3 to 15.4 GB:
- the menu, the town, the castle, every city and dungeon, the open fortress, the caves and the cave tower;
- the horse ride, the village, the tower level and Closed Structures;
- the display modes, the hero menu's textures and the console;
- the list's three new runs (`-RDTownGo=biome:<name>`, `RD/RDPackage29.cpp`): put down in the biome by `rd.GoToBiome`'s way,
  25 s to settle, the frames counted over 15 s of real time in the test's window (not 4K): the volcanoes 95.4 frames a second,
  the marshes 118.3, the mountains and peaks 144.1;
- the 20-minute walk in the wilds: 4.02 km, memory in use 11,756 then 11,178 MB, no hit points taken.

`display20f` failed once in the full run: the game went fullscreen at 2560 x 1440 (its view and output that size) and Windows
left the monitor at 3840 x 2160. Run alone straight after, it passed (the monitor at 2560 x 1440). No display code changed in
the list: a flake of the machine's mode switch. Most of the runs start in Brokenspire, and the game autosaves there and in the wilds: the runs not guarded by `saves` wrote the player's `autosave.sav` (last at 04:36, the display run alone), as every package's test has since the runs began; the named saves were untouched. PR #307's review: `lava`, `marsh` and `peaks`, which stand her far out in the wilds among finds, are guarded now (`saves = $true`), as the horse, village and cave tower runs are.

## The frame rates

The Shipping package at 3840 x 2160 on the RTX 3060, the game's defaults (DLSS Ultra Performance), every place of list 28's
after-run measured again at the same point (`perf_mistward.ps1 -PlacesFrom`), each settled 20 s and measured 15 s
([performance.md's "List 29: before and after"](performance.md#list-29-before-and-after)):

| The biomes the list changed | Before (list 28) | After (list 29) | After / before |
|---|---|---|---|
| volcanoes | 22.6 | 51.3 | 227 % |
| volcanic tundra | 41.1 | 41.8 | 102 % |
| geothermal caldera | 38.3 | 39.2 | 102 % |
| burned plain | 44.0 | 41.9 | 95 % |
| marshes | 43.7 | 44.0 | 101 % |
| wetlands | 40.6 | 36.9 | 91 % |
| mountains and peaks | 47.3 | 44.6 | 94 % |

- **The volcanoes are FAST:** 51.3 frames a second where list 28's package gave 22.6 (the plan's mark is 25). The game
  thread went from 14.2 to 3.8 ms a frame and the p99 frame from 49.2 to 21.0 ms: the far effects paused, the far meshes
  ticking only while drawn and the far lights without shadows (PR 10) took the CPU's cost away; the GPU's was 18.8 and
  18.4 ms.
- **The wetlands' place is now under water:** the world's change (the marshes' pools, PR 11) put the measured point in a
  pool, her waist-deep in the picture, with a mutant of the wilds' own (PR 21) beside her; the 9 % is a different scene,
  not the same one slower.
- **The peaks and the burned plain** gave 6 and 5 % less. What costs them was not measured: the peaks' picture shows the
  soaring bird (PR 12), the burned plain's nothing new in view.
- **Everything else** (75 places in both, the list's biomes aside): the median after / before 100 %, from 89 % (Heaven's
  square at midnight) to 105 %. The cities' squares and streets are 89 to 104 % (most 92 to 101 %), with no change made
  to them but the dusk rule (off by default). Two of list 28's biome places were not measured after: pine forests (46.0
  before) and arctic regions (41.4 before); the run's places of those names were (43.0 -> 43.3 and 41.1 -> 41.5). One run
  place was skipped (canyon networks: she was moved 13 km in a frame, as in earlier runs).
- **The square by the hour** is in the PR 9 entry below: 31.9 at 07:00, 26.4 at 17:00 and 24.9 at 18:00 with the dusk rule
  off, and no gain shown with it on.

## Before and after

Each pair is the same place and view, list 28's package then list 29's, at noon, cut down from 3840 x 2160.

| Before | After |
|---|---|
| ![volcanoes before](images/list29/volcanoes_before.jpg) | ![volcanoes after](images/list29/volcanoes_after.jpg) |

**The volcanoes:** the same grey valley. After, burned grass tufts and dead bushes stand on the slopes where there was bare
ground (PR 13's burned plants); the red shrubs and burned trees are as before. No ash is seen falling in a still at noon.

| Before | After |
|---|---|
| ![wetlands before](images/list29/wetlands_before.jpg) | ![wetlands after](images/list29/wetlands_after.jpg) |

**The wetlands:** before, dry grassland with a brigand beside her; after, the same trees on the skyline with her waist-deep
in a pool (PR 11) and a mutant of the wilds' own kinds (PR 21) beside her. The water far off reads rough and white at the
grazing angle.

| Before | After |
|---|---|
| ![marshes before](images/list29/marshes_before.jpg) | ![marshes after](images/list29/marshes_after.jpg) |

**The marshes:** the same reeds round her. After, the water beyond is wider, pools reaching across the middle distance, and
the cattails before her are gone where the ground has changed.

| Before | After |
|---|---|
| ![mountains and peaks before](images/list29/mountains_and_peaks_before.jpg) | ![mountains and peaks after](images/list29/mountains_and_peaks_after.jpg) |

**The mountains and peaks:** the same slope. After, the soaring bird (PR 12) glides over the slope on the left; no snow plume
or flock is in this view.

| Before | After |
|---|---|
| ![burned plain before](images/list29/burned_plain_before.jpg) | ![burned plain after](images/list29/burned_plain_after.jpg) |
| ![volcanic tundra before](images/list29/volcanic_tundra_before.jpg) | ![volcanic tundra after](images/list29/volcanic_tundra_after.jpg) |
| ![geothermal caldera before](images/list29/geothermal_caldera_before.jpg) | ![geothermal caldera after](images/list29/geothermal_caldera_after.jpg) |
| ![Brokenspire's square before](images/list29/square_Brokenspire_before.jpg) | ![Brokenspire's square after](images/list29/square_Brokenspire_after.jpg) |

**The burned plain:** bare grey ground and dead trees after, as before. **The geothermal caldera:** burned grass tufts and dead bushes over its pale ground after. **Brokenspire's square at noon:** a different moment of its crowd (a covered wagon coming down the street after). The timber awnings that hung over the doors left and right before are not in the after picture, a lower frame on the right; whether PR 2 left them out here (it refuses an awning whose posts' feet fall on a blocked tile, a doorway or a stand) was not checked.

| 07:00 | 18:00 |
|---|---|
| ![the square at 07:00](images/list29/square_Brokenspire_0700.jpg) | ![the square at 18:00](images/list29/square_Brokenspire_1800.jpg) |

**Brokenspire's square at 07:00 and 18:00**, with the clock running and the dusk rule off: at 18:00 the sun has gone
(1.6 degrees under the horizon at the run's end) and the square is lit by its lamps. Both pictures have a long straight dark band across the cobbles at her knees' height, broken by the people standing before it, which the noon pictures have not: not explained (a low shadow, or a thin piece near the camera).

## Not shown, not done, not fast

- **The floating thatch (PR 3): NOT SHOWN.** The user's case was not reproduced, so the fix is judged on the fixed case
  alone. The bushes' wind offset's cause is NOT SHOWN (no plant of that material was loaded in either biome tried), and
  the plan's sink changes and `978 debris` are NOT DONE.
- **The villagers walking through the stairs (PR 4): NOT SHOWN.** The fault was not reproduced; the rule stands behind
  `rd.Steps29`.
- **The shimmer's pan sparkle (PR 7): NOT SHOWN.** The plan's measure saw no difference; the far rule is kept behind its
  switch.
- **The dawn and dusk rule (PR 9): its gain NOT SHOWN, in the package too.** At 4K the square slows at dusk as the user
  saw: 31.9 and 28.6 frames a second at 07:00 and 11:00, 26.4 at 17:00 and 24.9 at 18:00 with the rule off. With it on,
  -5 %, +5 % and +4 % at 07:00, 17:00 and 18:00, while 11:00, where the rule does nothing (the sun high), moved +16 %
  between the two runs: the differences are within one run's noise. `rd.Dusk29` stays 0 by default
  ([performance.md's "List 29: the square at dawn and dusk"](performance.md#list-29-the-square-at-dawn-and-dusk)). The
  slowdown itself is still open ([TODO.md](../TODO.md)).
- **Nature Water FX (PR 11):** the river's stream and the hot spring's steam were alive at their places and NOT SHOWN in
  their pictures. The wells, the dungeons' fountain rooms, the sewers' channels and the caves' flooded tunnels are NOT DONE.
- **The peaks (PR 12):** no pack has a blown-snow effect, so the plumes are our own puffs; the crow flocks the plan named
  (`NS_Crows_01`) are not in the project, and Volstok District's birds stand in; no pack has an eagle, so one was made in
  Blender. Not measured: the wolves (none in view), the pines' sway.
- **The volcanoes (PR 13):** not measured: the lava rivers' ribbons (none near the test's pool). The ash and burned land
  steps are in [TODO.md](../TODO.md).
- **The blunt clips (PR 18):** each clip's wrists are within 25 degrees past their limits by the solver's own measure;
  the pictures at the blow were looked at, not judged by a number.
- **The wilds' enemies (PR 21):** the Swine Brute and the Hell Brute are not downloaded (only their manifests are in the
  vault cache). Not measured: every kind's behaviour (one of each behaviour was), a giant laid by its cell.
- **Potions, wards, books (PRs 22 to 24):** not measured: a dungeon's or town's containers opened for potions, the HUD's
  badges and the inventory's line in a picture, the wards carried through a level-changing teleporter, a book read in a
  dungeon then marked in the wilds.
- **A contract's kill (PR 25):** the message naming the things on the beast is replaced at once by the bounty's (it stays
  in the message log).
- **A crash in the editor:** one test run (round r29's `wildfoes29`) ended on Lumen's mesh cards assertion
  (`MeshCards.WorldToLocalRotation ... GetMeshCardsOBB().AxisX`), just after six loot piles were dropped and the engine
  logged six matrices it could not invert; the run again passed ([TODO.md](../TODO.md)).

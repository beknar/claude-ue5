# The list of 2026-12-28: bunkers, the lush dinosaur steppes, Heaven's cars, whole dungeons played without a picture (report)

The list ([improvements34.txt](improvements34.txt)) asked for nine faults to be cured, dungeons under the wasteland's bunkers, a dinosaur land like four pictures with ten times the kinds, and whole dungeon runs by every hero on the Linux servers. The plan ([improvements34_plan.md](improvements34_plan.md)) broke it into seventeen pieces. What each built is in the levels' documents. This page gathers what was shown, what was not, and the package.

## The pieces

| Piece (pull request) | What it did | Switch (0: as before) | Shown by |
|---|---|---|---|
| 1 (#363) | The plan | | |
| 2 to 4, 8, 9 (#364) | The squares' grey discs gone, no thin air inside a town's walls, the arch's flicker, lava that hurts wherever it is drawn; nothing hangs over furniture; the foundry's brick from far away; the dinosaurs' steps; a way out of every room | `rd.Puddles34`, `rd.TownAir34`, `rd.LavaHurt34`, `rd.Rest34`, `rd.Brick34`, `rd.Gait34`, `rd.WayOut34` | `884 discs34,thinair34,arch34,rest34`, `888 lava34,rest34,gait34`, `868 rest34,wayout34`; `884 brick34` FAILED, see below |
| 5 (#367, and the last piece) | Kethrys Spire's and Heaven's frame rate: textures give way when the graphics card's memory runs over, and room is kept on it | `rd.Vram34`, `rd.Vram34HeadMB`, `rd.Cover34` | the package's runs `pause`, `vram34`; long games ([frame rates](#frame-rates)) |
| 6, 7 (#365) | Heaven's cars at their real size, the people scaled to fit them, many more car bodies | `rd.CarSize34` | `884 cars34` |
| 9, 10 (#366, #370) | Whole dungeons played without a picture by every hero, and what they taught | | [dungeon_runs.md](dungeon_runs.md), [combat_simulation_lessons.md](combat_simulation_lessons.md) |
| 10b (#374) | Gathering in the wilds and the bunkers' fights played on the servers, a map of the wilds on the runs' status page | | [dungeon_runs.md](dungeon_runs.md#gathering-in-the-wilds), [bunkers.md](levels/bunkers.md#its-fights) |
| 11 (#371) | The bunkers, and no dungeon room without a way | `rd.Bunkers34`, `rd.WayOut34` | `888 bunkerdoor34`, `868 bunker34,ways34` |
| 13 (#372) | The bunkers' treasure and her guns | `rd.Guns34` | `868 guns34,bunkerloot34` |
| 12, 14 (#373) | Eight kinds of the bunkers' own, a boss by tier, the vehicle hall | `rd.BunkerCars34` | `868 bunkerfoes34,bunkercars34`, `888 junkcars32` |
| 15 (#369) | The dinosaur steppes lush: woods, meadows, 48 lakes, 927 pools, falls | `rd.Steppes34` | `888 steppes34`, `RDWildProbe -Pools34` |
| 16 (#368) | 138 more kinds of animal there | `rd.Dinos34` | `888 dinos34,herds34,lean34` |

## Getting there

In the game's console: `rd.GoToBunker [tier]`, `rd.GoToPoi bunker`, `rd.GoToBiome dinosaur steppes`, `rd.GoToLava river`, `rd.GoTo kethrys`, `rd.GoTo heaven`.

## The package

`builds\list34\Windows\claude_ue5.exe`: Shipping, Unreal Engine 5.9 (build 61469031), 41.8 GB in 86 files, cooked on 2026-12-30, its program built once more on 2026-12-31 without a new cook. Every run below was made with that last program. Its runs, one game after another, drawn off the screen at 1280 x 720:

| Runs | Result |
|---|---|
| 43 places: the menu, every town by day, four by night, every dungeon, the wilds' villages, forts and camps, the recorder, a bunker, the lava's bank, the steppes, the wasteland | 42 passed, no crash report, at most 17.2 GB of memory. **The ride on the horse failed once**: after 15 seconds she had gone 6 m and was off the horse. It passed in the three repeats and in the two rounds before (31 m each, still mounted). Why she came off that time is not known |
| `pause`: Heaven before and after two minutes of the Escape menu | passed: 79.5 frames a second before, 79.6 after |
| `vram34`: Kethrys Spire with the graphics card counted as 6 GB smaller | passed: the card gave 5.3 GB, the game used 6.7, the textures gave up 1,500 MB and had it all back 90 seconds after. The first try, with 4 GB, failed: that was no shortage (6.0 GB used of 7.3), so nothing had to give way |
| `wild`: half an hour in the wilds, 20 minutes of it walking | passed: 4.0 km, 93 to 140 frames a second. The memory in use stayed at 13.1 to 13.3 GB, the memory committed at 12.7 to 13.2 GB. In the two rounds before, the committed memory had risen by 0.8 and 1.1 GB (the limit is 1.5); this time it ended 0.1 GB over its start. Past 20 minutes nothing was measured |
| `display`, `display20f`, `display20b`, `console`: a window, full screen at 2560 x 1440 and back at 4K, borderless drawn at 1920 x 1080, the game's console in a window | passed. `display20f` failed twice first: in the repeat that was watched, the game's window had opened behind Explorer, and Windows changes the monitor's resolution only for a window in front. Brought to the front, it passed |

**A crash found by these runs, and its cure.** In the round before, one run of 46 (`war_engine`) crashed while one level was left for the next. Its report, read with the program's symbols, shows the engine's texture streaming thread reading a texture whose data the game had just freed: a race in the engine, not in the game's own code. The game waits for that thread now before it opens another level (`rd.LoadWait34`). Three repeats without the cure passed too, so that no crash was seen since is no proof of it: the cure rests on the crash's report and the engine's source.

## Frame rates

A Shipping game off the screen at 3840 x 2160 with the user's settings (DLSS Ultra Performance, RTX 3060 12 GB), the other programs on the PC open as they were. The six squares are one game each time, one city after the other.

| Square at noon | List 33's build (6 games) | This list's, as first built (8 games) | This list's, with the room kept (4 games) |
|---|---|---|---|
| Brokenspire | 33.1 to 38.8 | 33.7 to 38.6 | 37.6 to 39.3 |
| Ashenreach | 25.7 to 36.9 | 29.3 to 37.9 | 38.7 to 40.1 |
| Graymourne | 37.5 to 41.0 | **25.5** to 41.0 | 39.5 to 41.1 |
| Vel Morrath | 26.1 to 33.8 | **10.7** to 35.2 | 35.7 to 36.5 |
| Kethrys Spire | 27.6 to 35.3 | **23.2** to 35.1 | 34.0 to 35.1 |
| Heaven | 34.6 to 37.4 | **10.5** to 34.9 | 33.8 to 34.8 |
| Games with a square under 25 | 0 of 6 | 7 of 8 | 0 of 4 |

**The fault found here, and its cure.** As first built, seven long games of eight fell to 10 to 25 frames a second in one square, a different one from game to game, and in the games that went on it was gone at the next city. The picture was no heavier: the same number of draws took the graphics card up to three or four times as long. The game was using 9.3 GB of a 12 GB card, and `rd.Vram34`, on or off, saw no shortage. With 1.5 GB less of texture memory the falls were gone. The game keeps that room free now (`rd.Vram34HeadMB`, 2400 MB under what the card gives it), out of texture memory no picture asks for: no texture was short of its place, and pictures taken both ways measured about equally sharp. What exactly is moved out of the card in a slow spell was not seen.

| Region at noon | List 33's build (1 game) | This list's (2 games) |
|---|---|---|
| Grasslands | 44.9 | 45.6, 44.2 |
| Pine forests | 47.0 | 48.0, 47.0 |
| Marshes | 43.8 | 44.7, 43.1 |
| Volcanoes | 54.5 | 55.5, 52.1 |
| Dinosaur steppes | 45.4 | 42.4, 43.4 |
| Wasteland | 45.1 | 45.7, 46.3 |

In the steppes the wood reads 42 to 43 frames with `rd.Steppes34` on and 44 to 48 with it off, a lake 38 to 39 against 47. A bunker's first hall reads 41 to 44. A seventh long game of list 33's build is left out: its city vanished part way and it measured an empty sea. That was seen once, and only in that build.

## Found by the runs, for the user to decide

Nothing here was changed: each is a matter of balance, or of what the game means to be.

- **The Rogue has the fewest things to make**: 56 of the 157 usable crafts, against 107 for the Mage ([crafts](dungeon_runs.md#crafts)).
- **The Martial Artist hardly gets through tier 5** once she has fallen: she loses her rings and with them her hit points. With her things kept she won all four dungeons she had lost ([why](dungeon_runs.md#why-the-martial-artist-does-not-get-through-tier-5)).
- **The Mage lost one dungeon of four**, on her 112 hit points.
- **Dark Fire is stronger than most of the spells that come after it**, and Dexterity Rings do nothing for the Rogue's blows ([what each thing is worth](dungeon_runs.md#what-each-thing-is-worth)).
- **Three Wardens or three sentry guns at once** are more than most heroes can take ([its fights](levels/bunkers.md#its-fights)).
- **Seraph Feathers lie about everywhere** (2,241 in 234 gathering runs), and hardly any recipe asks for them.
- **Frostleaf, the herb that keeps the cold off, does not grow in the coldest lands**: the arctic regions, glaciers, tundras and cold steppes have none of the places a region's herb lies at ([gathering](dungeon_runs.md#gathering-in-the-wilds)).
- **The Rogue can craft no poison**: the game has none to craft.

## Failed or not checked

- **`884 brick34` fails in the editor**: the foundry's sparkle does not show there, so its cure cannot be read there. In the package it was read: filmed from 130 m down the street at noon (2560 x 1440, two games each way), 20 and 20 light dots a frame on the wall with the cure, 77 and 75 without.
- **Heaven at 12 frames a second after the Escape menu** was not seen again by opening that menu. Falls like it (10 to 23 frames, in Heaven three times) came in long games and are cured (see "Frame rates"); that this is what the user saw is likely, not proved.
- **A pale blue cloth lies on Ashenreach's square** in some games; which piece it is was not found. **A stretch of Heaven's road beyond the square is drawn nearly black** at noon, in list 33's build too.
- **25 of 544 bunker fights played twice were not alike**, two with another winner. Why is not known.
- **The dinosaurs**: each family's smallest and largest were tested, not all 138 kinds. The flying and swimming ones cannot be struck.
- **Nobody has listened** to the voices of the bunkers' kinds, or tried the reload on a pad's left stick, which is the run's button too.
- **The bunkers' room names** were not looked at in a picture.

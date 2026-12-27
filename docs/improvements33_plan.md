# The list of 2026-12-26: plan (`docs/improvements33.txt`)

Eight PRs: the Gameplay page and the tier bar, the two new lands' places on the maps and the console, a recorder, the forge windows, bigger
raiders' forts and scavengers' camps, wasteland villages, the package. This file is the resume point: each PR's section says its state.

- **Work:** a PR a piece, reviewed and merged by itself; one editor at a time, in the main tree. Blender and picture work goes beside the C++.
- **Code:** C++ `RD/RDList33<letter>.cpp`; stage `986_improvements33.py <part>`; Blender `pipeline/blender_numpy/*33.py`; data in
  `SourceArt/list33/` (its FBX, pictures and sounds ignored by git, as list 32's).
- **Tests:** steps ending in `33` of `868`, `884` and `888`, each naming its false conditions in `failed`. Each feature has a switch `rd.<Name>33`
  whose 0 is the game before it, and its test is seen failing with the switch at 0.

## How the list is read

- **"Every forge city, including Ashenreach":** Ashenreach is the one forge city; the forge villages are the others like it. All of them.
- **"5x as large":** five times the ground: a ring of 25 m instead of 11 m (about 50 m across, from 22). Five times the width would be 110 m across,
  larger than a village, and the wasteland has few level spots of that size. Radius is one number in the data, so it can be raised.
- **"Other places in the two new biomes":** all 23 kinds of list 32's `places32.json`, not only the ones named.
- **"A way to start recording":** the game records itself to an MP4 file, picture and sound. Only the game's own picture is taken, never the
  desktop, and the microphone is never opened.
- **"A configuration to make it disappear or re-appear":** the record button on the screen; the key works either way.

## What the code does now

1. **The Gameplay page** (`RDDungeonGenerator.cpp`, `MenuItems`): list 24's crowd work (commit `3fa049ad`, 2026-12-05) took out the line for page 5, so
   Gameplay falls through to the Options list. `GetMenuLines` and `StepMenuValue` still know its three lines; only the list of them is gone.
   So "When you die", "Difficulty" and "Crowd" have been out of reach since. No test read the page's lines after that.
2. **The tier panel** (`ARDHUD::DrawTiers`) draws rows of rooms, monsters and chests and says at what share the next tier opens; how near she
   is to it (`IsTierOpen`: `TierOpenShare` of each of the three, or every set cleared) she must work out from the rows.
3. **Scenery places** (`FRDWildWorld::SceneryIn`: one a cell, laid by `LayWildScenery`) are on neither map, nor in `rd.Pois` / `rd.GoToPoi`, which ask
   towns, quest places, `PlacesIn`, `PoisIn` and list 29's marks. All of list 32's 23 kinds are scenery.
4. **Forge windows** (`forge31.py`'s `pane`): one painted picture, bars, fire and smoke together, laid once over every pane.
5. **Forts and camps:** a ring of 14 wall pieces at 11 m, a gate, one tower, a brazier, two beds; 5 raiders or 3 scavengers. A scenery's spot is asked
   for level ground over a 10 m ring only. A place's guards are kept by `id * 16 + n`: 16 at most.
6. **Villages** (`RDList32e.cpp`): the kind is a number 0 to 3 (forge, holy, arcane), its pieces found by name (`<Kind>.House1`...) in data.
7. **Recording:** none in the game. The engine's `GameplayMediaEncoder` and `HardwareEncoders` are tied to the platform's AV encoders and untried in our package;
   Windows' Media Foundation (`mfplat`, `mfreadwrite`) writes H.264 and AAC into MP4, needs no plugin, and uses the GPU's encoder where there is one.

## PR 1: this plan

## PR 2: the Gameplay page and the tier bar (C++ `RDList33a.cpp`; no stage)

- **The page:** page 5's line comes back: When you die, Difficulty, Crowd, Back; `crowd` gets its line and its step.
- **Difficulty as a slider:** a new kind of line, `slider|<name>|<value>|<step>|<steps>`, drawn as the volumes' bar with four stops and the name beside it (Easy,
  Fair, Difficult, Hell); left and right, the D-pad and a click on a stop set it. The volumes keep theirs. A note line says what the choice does.
- **The tier bar** under the tier panel's rows: "Tier 3 opens" and a bar filled by the rule itself: the mean of the three shares, each `min(done, need) / need` with
  the rule's own `need`, so it is full exactly when `IsTierOpen` turns true (held just under full until then); with the older rule, sets cleared over sets. What is still missing is said under it ("2 rooms,
  5 monsters, 1 chest to go"). At the last tier "All tiers are open". Not in a town or the tower level. `rd.TierBar33`.
- **Tests:** `868 menu33` (each page's lines read and compared: Gameplay is not Options; the slider set by key, pad and click, kept over a restart; the hero
  screen's Menu the same), `868 tierbar33` (kills, rooms and chests done one by one: the bar grows, is under 1 before the tier opens and 1 when it does, checked
  against `IsTierOpen` each time; pictures); `list11`, `heromenu20`, `options` again.

## PR 3: the two lands' places on the maps and the console (C++ `RDList33b.cpp`, `986 places`, `887 symbols`)

- **A known place:** a scenery place of the two lands is found as she comes within 500 m, as every other place is, kept in `WildFound` (its id is its cell's, so a save
  keeps it) and drawn from then on.
- **Symbols:** `wild_symbols.py` gains fifteen; each of the 23 kinds names one and says how far its pieces reach (`SourceArt/list33/places33.json`, on `FRDWildSceneryKind`).
- **Console:** `rd.Pois` lists those within its 3 km; `rd.GoToPoi <name>` goes to the nearest of a kind on the whole continent, so "raiders", "scavengers", "petrol", "nest" work from
  anywhere: the search goes outward by cells and works out only those whose region the kind lives in (the two lands are 11 regions; the review: every cell would have been tens of
  seconds). She is put down outside its reach, on its front's side (a fort's gate), facing it. `rd.MapTeleport`'s click takes them too.
- `rd.Places33`. Other lands' scenery stays off the maps (not asked, and there are hundreds).
- **Tests:** `888 places33 -Light`: every kind gone to by name from far off (told place, distance, her stand clear of its pieces, on dry ground, the search timed); its mark drawn on
  both maps where it is (pixels at its projected point against the same picture with the switch at 0); found, saved, loaded, still found.

## PR 4: the recorder (C++ `RDList33c.cpp`; no stage)

- **Whose:** the game instance's, not a level's generator's, which goes with its level.
- **Start and stop:** F9 (the engine's own F9 screenshot binding taken off it), a click on the button while the pointer shows, "Record" on the Escape menu's Gameplay page (Options is full), or `rd.Record [start|stop]`.
- **The button:** a small plate at the screen's top right corner clear of the minimap: a red dot, "F9". Shown or hidden by "Record button" on the Gameplay page and
  `rd.RecordButton 0|1`, kept in `GameUserSettings.ini`. While it records the plate is not drawn, so it is not in the video; the message "Recording. F9 stops" is
  shown for 2 s before the first frame is taken, and the file's name once it stops.
- **Picture:** the finished frame with the HUD (Slate's `OnBackBufferReadyToPresent`), drawn to an 8-bit target of our own (the screen's own format may be 10-bit) at at most 1440 lines (`rd.RecordLines33`), read back over three
  buffers without waiting, at most 60 a second, each with its own time; encoded on a worker thread (H.264, 24 Mbit/s at 1440 lines). A frame the encoder has no room for is dropped and counted.
- **Sound:** the main submix's own buffers (an `ISubmixBufferListener`), as AAC, timed by their samples against the same clock.
- **File:** `<Videos>\claude_ue5\<date>_<time>.mp4`. It is closed properly on stop and on quitting; a level's change, the return to the menu among them, keeps recording.
  Under 2 GB of free disk it stops and says so. A machine without the encoder gets a message, not a crash.
- **Tests:** `868 record33`: 10 s recorded, the file read back with ffprobe / imageio (length within 0.3 s, frames against the count written, picture not black and alike to the game's own
  screenshot, sound not silent, sound and picture ends within 0.1 s); the button's pixels with the setting on and off; stopped by the menu; a second one straight after. In the package:
  a `record` run over a level change, and the frame rate with and without at 4K. Nobody here watches or hears it: said in the report.

## PR 5: the forge windows (Blender none; `tex33_paint.py`, `986 windows`, C++ `RDList33d.cpp`)

- **The picture taken apart:** the bars become a mask of their own; behind them a new material `M_T33_Window` draws the furnace: six painted
  sheets of fire glow and smoke in the same colours (FLUX, looked at one by one), lit brighter toward the sill as now.
- **Varied for each building:** a building's number (a hash of its place) picks two of the sheets, where on them it looks, how thick the smoke is, how
  bright and how warm it burns (within the old picture's range: ember orange to amber), how fast the smoke drifts, a slow swell of the fire, and that some
  windows (0 to 25 %) are banked low. The sheet is laid by the window's place on the building in metres, so two windows of one building show two parts of the same furnace.
- **How the number arrives:** per-instance custom data on the instanced pieces whose mesh has the window (set as the instances are flushed; the records Closed Structures lays
  inside keep it, or a window would change as she walks in), custom primitive data on single pieces. Both feed the same parameter. The number is the building's being laid, or for a
  landmark its own; never the piece's, or one wall would show several furnaces. No kit is exported again.
- **The night's sparkle must not come back:** glow kept out of Lumen's scene, soft sheets with their mips, a drift under 4 cm/s and a swell over 6 to 12 s; measured by list 31's night bursts.
- `rd.ForgeWindows33` (0: the one picture).
- **Tests:** `884 windows33 -Light`: each building's windows cut from pictures at one distance: any two buildings differ (their correlation under 0.6, today 0.95 or more) while one building pictured twice does not, their mean
  hue and brightness inside the band of the old picture; `nightlight31`'s burst no worse; `888 windows33 -Light` the forge villages'.

## PR 6: raiders' forts and scavengers' camps (Blender `forts33.py`; `986 forts`; C++ `RDList33e.cpp`)

- **Size:** a ring of 25 m. The big fort and camp are rows of their own with no weight of their own: a cell that draws the small one takes the big one in its place.
- **Ground:** asked level over 27 m, off water, roads and fields all round, 60 m inside its cell, clear of the farmsteads and small places by the new size; many more tries in the cell
  than the small one had. No cell's kind changes, so nothing a save keeps by a cell's id comes to mean another thing (the review: raised weights would have done that). A cell
  with no room for the big one: counted by the probe before deciding (a rise of more metres first; else the small one stays there, and the report says how many).
- **The fort:** a scrap wall with a firing walk and stairs, a gate with two leaves and a gatehouse over it, three watchtowers (climbed), a bunkhouse, the boss's hall made from a bus and a
  container, a workshop with a war rig on blocks, a cookhouse, a cage, a fuel store, a generator with lights, a flag, target dummies. **14 raiders:** two on the towers, two at the gate, the rest at
  their buildings, and a boss (its own name, stronger, the fort's best chest in its hall). They are in two groups so all do not come at once: the yard's within its walls first.
- **The camp:** the same wall lower and patched, a gate that stands open, eight homes of scrap, a market of three stands, a kitchen, a healer's tent, a water still, a garden under
  glass, a mechanic's shed, a radio mast. **12 scavengers** with jobs (list 29's rounds are a village's; here each has two or three spots of work by day and a bed at night), a trader, a healer, a mechanic,
  two guards at the gate who fight what comes near.
- **Buildings are entered:** doors open, floors walked, containers inside opened. Meshes Nanite; a fort under 90 components near, its lights within 40 m only.
- **Posts:** each raider and scavenger a place of its own from the data, clear of the pieces (today's guards are put 3 to 9 m from the middle, whatever stands there). Kept under a
  range of keys of their own: `id * 16 + n`, the old way, holds 16 a place.
- `rd.Forts33`, read as the world is made (0: the small ones and their old spots). No save version.
- **Tests:** `888 forts33 -Light`: a fort and a camp walked: every building entered, the towers climbed, the ring's radius measured, 14 and 12 inhabitants standing on ground and outside pieces, the
  raiders fight, the scavengers do not and go to bed, the boss's chest gives, the kills stay after a load, the next cells' kills and chests untouched, a save made before it loads; the frame rate in the yard against list 32's fort.

## PR 7: wasteland villages (Blender `village33.py`; `986 villages`; C++ `RDList33f.cpp`, and in `RDList32a`, `32e`, `22f`, `22g`, `RDWildPlaces`, `RDWildHUD`)

- **Which:** every village of the wasteland biome that is not already a forge, holy or arcane one: 47 of the 114 there (counted by `RDWildProbe -Places`; 19 are forge, 27 holy, 21 arcane).
- **The world is not changed:** they keep the plain village's pads and houses (the other three kinds have pads of their own for landmarks, which move houses: given to these villages it
  would have changed the ground under old saves). So the kind is a look asked of the biome (`VillageLook33`), beside `Style32` and not in it, and every place that reads a kind asks it.
- **The look:** houses built from what is left: container homes, a house of car bodies and tin, a patched-up ruin, a bus home, a home in an aircraft's hull, all on the houses' pads and
  through `FitWildHouse` (door, floor, furniture, lamp, beds, Closed Structures). A water tower with a wind pump stands by the square. A fire barrel ring, a well with a hand pump,
  stalls, strings of lamps, solar panels, a scrap wall and a gate of bus doors, junk and planted tubs in the yards.
- **Its people:** list 32's scavengers' clothes and lines of their own, the villages' rounds of work, two militia with rusted arms at the gate.
- **Marked and reached:** its own symbol on both maps and in the key; `rd.GoToVillage wasteland`; its own names; music of its own by measurement.
- `rd.Village33` (0: as before: a plain village).
- **Tests:** `888 village33 -Light` (list 32's village step for the new kind: every house entered, people abed and at work, gate, lamps by night, symbol in both maps' pixels, the command), `888 village32=0`, `villages15`; the pads and households with the switch at 1 and at 0 the same.

## PR 8: the package and the report

`869`, the full cook, `package_mistward.ps1 -Test` into `builds\list33` (Shipping) with the new runs `fort`, `camp`, `village_waste`, `record`, `forge_windows`; frame rates against list 32's
places; `docs/improvements33_report.md`, `docs/capabilities.md`, the game guide, CLAUDE.md, `TODO.md`, the level documents.

## The order, and what goes side by side

1. PR 2 first (small, a fault the user met), PR 3 and PR 4 written beside it, one build and one editor session for the three.
2. While those are tested: the sheets of PR 5, the models of PR 6 and PR 7 (Blender and the image server need no editor).
3. PR 5, PR 6, PR 7, each in the editor in turn; PR 7 shares the scrap pieces of PR 6, so it follows it.
4. One package after the last merge.

## Rules kept

- The stage is `986`, the next free number. `985 waste` writes the forts' kinds anew: after it, `986 forts` runs again.
- The upscaler's setting is left as it is; `obj gc` before each new piece of editor work; no desktop screenshots.
- What was not checked is said so.

## The review (2026-12-26, a reader of its own, given the plan and the code)

It found the plan wrong in these, all taken in above: raised weights would have changed cells' kinds under a save; a fourth village kind in `Style32` would have changed the ground; guards'
keys overflowed into the next cell's; scenery guards are put down among the buildings; the 60 km search would have taken tens of seconds and still not reached the whole
continent; the recorder may not live in the generator; the windows' numbers were lost in Closed Structures' records; the Gameplay page's crowd line was there all along.

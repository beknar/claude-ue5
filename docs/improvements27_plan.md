# The list of 2026-12-11: plan (`docs/improvements27.txt`)

The list has nineteen items in six areas:

- **The cost of the light:** Lumen's global illumination and reflections and the virtual shadow maps lowered from Epic to High in every city and in the wilds' worst places, the gain measured in `docs/performance.md`.
- **Things she walks through or is held by:** Graymourne's clutter and bodies by the docks; the Heaven towers' people (solid, but pushed aside by her); an NPC standing in a house's doorway (shoved away).
- **The quick bar and the HUD:** the right trigger takes an item off the quick bar (in the inventory, and on the main screen when the D-pad has chosen it); the time of day under the minimap in a dungeon level such as Heaven's towers.
- **Saves:** a loaded save keeps the doors as they were and the rooms explored on every tier (the big map and the minimap), and does not lay again what was taken from a table; every save on the load screen says the hero's tier.
- **Heaven:** the cars in many colours, junked cars and vehicles from the Fab cache, the drivers sized to their cars, the shops' products with labels and pictures, a toilet in every hotel bathroom, hotel rooms locked (broken open by the fighter or the Martial Artist, picked by the Rogue, opened by magic by a caster), the towers' doors opened only by a person passing or by her, the city's noise fading on upper floors whatever the front door.
- **The thatch:** the light through a thatched house at night, seen only from far away.

The plan follows the lists before it:

- **Work:** a PR a piece, each written in a worktree of its own (`E:\code\claude-ue5-l27<x>`), tested on an integration branch in the main tree (`l27-int`, one editor at a time), then merged by itself.
- **Code:** C++ goes in `RD/RDList27*.cpp`. The stage is `976_improvements27.py <part>` (the assets: the cars' paint, the junked vehicles, the products' labels, the bodies' and clutter's colliders if they are made as assets). Blender scripts, if any, are `pipeline/blender_numpy/*27*.py`.
- **Tests:** `884 ... -Light` and `868` steps, each listing its false conditions by name (`failed`). Every fix is first shown failing with its switch off (`rd.<Name>27 0` puts back the old rule).
- **Line 12 is cut off** ("scan the fab cache for"): it is read as "scan the Fab cache for junked cars or vehicles", the sentence before it.

## What the code does now (read before the plan was written)

1. **Quality:** `Config/DefaultEngine.ini` turns on Lumen (GI and reflections, hardware ray tracing), virtual shadow maps and MegaLights; nothing sets a scalability group, and the Options page has none (`RDMistward4.cpp:110-153`: window and resolution only). The packaged runs read every group at Epic (`gi3 refl3 shadow3`). One rule already changes an engine setting by place: `rd.HvPool23` (`RDList23e.cpp:107-149`) raises the texture pool while a town's section stands and puts it back when the section goes, play ends or the switch is turned off.
2. **The worst places** (`docs/performance.md`, "After list 26", Shipping, 4K): in the wilds the volcanoes (22.5 fps; their draw thread, 32 to 35 ms, is the limit), the glacial land (25.0; the GPU 38 ms) and the temperate autumn forests (33.7); every other biome reads 35 fps or more. The cities' squares read 24.6 to 36.0. In the Development package Lumen takes 8 to 10 ms of a 26 to 36 ms frame in every city, and the shadows 6 to 8 ms.
3. **Graymourne:** the bodies by the docks are the port's own scenery (`RDPort.cpp:227`, `Port.Body` / `Port.Body2`, PiratesAge's dead pirates), laid with no collision (`896_graymourne_city.py:83-84`). Also laid with none: the wreck, the pilings, two of the three fish racks and the nets (`RDPort.cpp:215-237`). List 26's dock clutter is non-solid for ropes, nets, planks, debris, stains, mud and rack bits, and for hung nets, fish, oars and rope coils (`SourceArt/list26/clutter26_docks.json`).
4. **The quick bar:** an entry comes off the bar only in the inventory, by Delete, Backspace or R3 (`RDCombat.cpp:2273`, `RemoveQuickEntry24`). On the main screen the D-pad's cursor chooses a slot (`CycleQuickCursor24`), and the attack press draws or uses it. The right trigger is an attack on the Warrior's layout (`RDCombat.cpp:881`), the Martial Artist's dash (`:2378`), unused by the other casters and unused in the inventory.
5. **The clock:** the town's and the wilds' minimaps write "day N · HH:MM" under them (`RDTownHUD.cpp:310-314`, `RDWildHUD.cpp:397`); a dungeon's tactical minimap writes only its rooms (`RDHUD.cpp:1397`). The hour is kept in the game instance while she is away (`URDGameInstance::TownHour`, "the castle is indoors: its clock stands still there"); the tower level has its own `TowerViewHour24`.
6. **Saves in a dungeon:** a save writes the dungeon's state (`FRDDungeonSave`, `RDList22.cpp:183-271`): containers looted, rooms seen, monsters killed, pickups taken... but no door. Rooms seen in a set other than the start set are given back to the map only when that set is built again (`RDSection.cpp:2535`), so the tier 2 rooms she explored are not on either map after a load until she walks there. Table pickups are kept by (set, index in its pickups), which breaks if anything changes the order they are laid in; table food is kept apart (`GI->FoodTaken`, by section seed and index). The load puts her at the start set.
7. **Save cards:** each card shows its name, place, date and hero (`RDMenuDraw20.cpp:68-88`, from `URDSaveGame::ReadHead`); the save holds no tier. A wilds place with a comma splits the card's line in the wrong place.
8. **Heaven's cars:** `908` merges each of the Vehicles_Vol1 blueprints into one mesh with the pack's own materials, and nothing gives a car a colour (`RDHeaven23.cpp:412`, `RDHeaven.cpp:337`): every car of a kind is alike. `954`'s `cars()` grows a car to at most x1.25 (and within the 580 cm bay), and makes up the rest by shrinking its seated people to 0.74 to 0.79 of their size (`SourceArt/heaven/cars21.json`'s `body_scale`): the drivers look small because they are.
9. **Junked vehicles:** none is laid. The vehicle gallery lists four already in the project (`SourceArt/vehicle_gallery/vehicles.json`, `"use": "wreck"`): Volstok_District's burnt hatchback and crushed saloon, MERIDIAN's stripped coupe and gutted estate; the asset survey lists Megascans' Junkyard.
10. **Heaven's products:** the shelves' goods are merged boxes of flat colours (`946`'s `gondola21()`, `MI_HV_Prod*` in `heaven_kit.py`): no label, text or picture.
11. **The hotel:** a bath enclosure takes a bathtub, a toilet and a sink (`RDList23g.cpp:396-411`), each only where it fits. The guest rooms' doors swing open whenever she is within 230 cm or a townsperson within 170 cm (`RDList25g.cpp:431-450`); nothing locks them. Locks exist in the wilds (`RDList14i.cpp`: `LockPickers` pick, `LockBreakers` break, others are refused); no spell opens a lock.
12. **The towers:** their doors open by themselves for her within 230 cm (`RDList25f.cpp:893-907`); their people are bare skeletal meshes with no collision, moved along their paths by setting their place (`:726-746`, `:885-891`). The townsfolk elsewhere have a blocking capsule; `rd.React24` steps them aside when she moves at them and `rd.Unstick25` moves a held walker, but nothing moves one that stands still in a doorway.
13. **The city's noise:** hushed to 0.15 inside a building whose outer door is shut, or in a Closed Structures building's level (`RDList22d.cpp:154-163`); the storey she is on is not read.
14. **The thatch:** a town torch casts a shadow only within 18 m of the camera (`RDList16d.cpp:97-108`, list 26's `rd.TorchShadow26`); its light is drawn to 45 m, fading from 35 m. Between about 20 and 45 m it is an unshadowed light inside a 72 cm thatch wall. List 26 measured the shadow cutting the leak from 8.65 to 0.8, at the distance it tested. The interior's other lights are shown only while she could see them (`rd.InteriorHide`, 45 m), and are unshadowed unless built with shadows. Read from the code only: no picture at 20 to 45 m has shown it yet.

## The plan's PRs

The PRs are ordered by what touches what. PRs that change the same files go one after the other.

### PR 1: the light lowered where it costs most (no stage; C++ `RDList27a.cpp`): merged, #245
**Done** (rounds d27b, d27c): inside every city's walls and in the biomes under 35 fps at 4K in "After list 26" (the volcanoes, the glacial land, the temperate autumn forests: `rd.QualityBiomes27`, and 75 m round them) the GI, Reflections and Shadows groups go to High, one group a frame (`rd.QualitySpread27` 1), and back on leaving; the Options page never saves the rule's High. Brokenspire lowered 6.05 s after she came in (the rule's 5 s gap) and put back when she walked out through the gate. The hitch is real: the GI group's call took 80 to 1580 ms in the editor, whose frames also stall by themselves for seconds, so the editor records it without judging it; the package's `q27change` lines measure it (PR 10).

Its tests are `884 quality27 -Light` and `888 quality27w -Light`.

- **What is lowered:** the scalability groups the user names, from Epic (3) to High (2): Global Illumination (Lumen's GI), Reflections (Lumen's reflections) and Shadows (the virtual shadow maps' resolution and filtering). Only a group at Epic is lowered; a lower setting is left alone. The other groups are untouched.
- **Where:** while she is in a city (a town's section stands and she is inside its walls, in either mode, and in a Closed Structures building's level), and in the wilds' worst biomes: the volcanoes, the glacial land and the temperate autumn forests (every biome under 35 fps at 4K in "After list 26"). The biome is read under her feet with a margin, so crossing a border does not switch it back and forth.
- **How:** on the `rd.HvPool23` pattern: the groups' old levels are saved and put back when she leaves, when play ends, when the switch is turned off and on world cleanup. A change is made at most once every 5 s, and a loading cover hides it if one is up. `rd.Quality27 0` turns it off, `1` cities and worst biomes, `2` everywhere (for measuring); `-RDQuality27=` sets it from the command line for the package's runs.
- **The test:** reads the groups and the engine's own Lumen and shadow settings in Brokenspire, in Heaven, in a volcano biome and in an ordinary biome, with the switch at 0 and 1, and walks her out of the town to see them put back. Pictures of each place both ways (judged by eye: what Lumen at High loses).
- **The measure:** in PR 10, the same package run with `-RDQuality27=0` and `1` at both resolutions (`perf_mistward.ps1`), written to `docs/performance.md` as "List 27: Lumen and shadows at High", each place's two runs side by side.

### PR 2: Graymourne's docks solid (C++ `RDList27b.cpp`; `976 port` if a collider is made as an asset): merged, #246
**Done** (round b27b): every dock clutter piece and body boxed at 1 m or more (137 of 415 pieces), she held at 60 of 60 targets; with the switch off she walked into all 12 bodies tried. Two bodies on a gangplank's landing are left without boxes (`TODO.md`).

Its test is `884 docks27 -Light`.

- **The bodies:** each `Port.Body` and `Port.Body2` gets a hidden box over its lying body (read from its mesh's bounds through its Adjust), blocking her and the monsters, not the camera.
- **The dock clutter and port scenery she would stand on or walk into:** every piece taller than her step (45 cm) by the docks gets a box over its bounds, unless it stands in the water or over her head (a hung net, a rack's top). Flat things (stains, mud, scattered planks, ropes on the ground) stay as they are. The wreck and fish racks get boxes where they stand on land. The list is written by kind in the code and checked against the json's pieces.
- **Nothing is blocked that a way needs:** a box that would block a pier's way, a doorway, a ramp or a mooring's walk is left out and logged; the harbour's edge push (`884 port`) is run again.
- **The test:** walks her into each body and into each tall piece within 30 m of the piers and wants her stopped within 40 cm of its box; walks every pier end to end and up every ramp and wants none of them blocked. `rd.DockSolid27 0` shows her walking through first.

### PR 3: the quick bar's trigger and the dungeons' clock (no stage; C++ `RDList27c.cpp`, `RDCombat.cpp`, `RDHUD.cpp`): merged, #247
**Done** (rounds d27a, e27b): held RT takes the hovered line off the bar in the inventory and the D-pad's chosen entry on the main screen (a tap still chooses); the hold is broken only by a pause or an open map (the test's own screenshot frame broke the first rule). The clock runs in every dungeon level and is drawn under the minimap, the tower level's plain one too; its dot was ANSI mojibake until written as `\u00B7` (older HUD lines still have the literal dot: `TODO.md`).

Its tests are `868 quickrt27,clock27`, `884 clock27 -Light` (the tower level).

- **In the inventory, the right trigger takes the chosen entry off the quick bar** (as R3 does now), on every hero's layout. The hints say "RT off the bar".
- **On the main screen, with a slot chosen by the D-pad, holding the right trigger 0.6 s takes it off the bar.** The trigger is the Warrior's attack and the Martial Artist's dash, so a press keeps its old meaning and only a hold removes: the chosen slot fills as it is held, and a short message says what came off. A hold with no slot chosen does what the trigger did before. Slot one's weapon stays (`rd.SlotOne22`).
- **The clock under every dungeon's minimap:** "day N · HH:MM" under the tactical minimap, from the same hour the town and wilds show. The hour runs in a dungeon at the town's rate, so the hour she comes back to is the one the clock showed (it stood still before). The tower level shows its own hour (`TowerViewHour24`), which the street's day follows. `rd.DungeonClock27 0` keeps the clock stopped and hidden.
- **The test:** removes an entry by RT in the inventory and by a held RT on the main screen; a short press still attacks (the Warrior) and dashes (the Martial Artist). The clock is read in the castle, a dungeon of each city and the tower level, and again after 60 s of play.

### PR 4: saves keep the dungeon as it was, and the cards say the tier (no stage; C++ `RDList27d.cpp`, `RDList22.cpp`, `RDSave.cpp`, `RDMenuDraw20.cpp`): merged, #248
**Done** (rounds b27a, a27a): a loaded save keeps the doors' states, the rooms seen of tier 2 and up and the table items taken; the load page's cards say the tier (`868 save27,cards27`). The taken items' fault was NOT SHOWN with the switch at 0 (`TODO.md`).

Its tests are `868 save27,cards27`.

- **Doors:** every door's state in each built set (open, shut, broken, its angle) is kept with the dungeon (`FRDDungeonSave`) and laid again as it was.
- **The rooms explored on every tier:** the sets she had built are listed in the save; on load, each one's map is made again from its seed (built behind the loading cover if planning alone cannot give the map), and every room she had seen is shown on both maps at once, as it was before the save.
- **What was taken stays taken:** first a test that takes from tables (potions, scrolls, food, tablets) in sets of tiers 1 and 2, saves, loads and counts; it is run before the fix to find which of them come back. The table pickups are then kept by what and where (the set, the piece's place rounded to 10 cm, the item), not by their index, so a change in the laying order cannot bring one back. Table food is checked the same way.
- **Her place:** a save in a dungeon puts her back where she saved (the load put her at the start set), once her set is built.
- **The cards:** each save keeps the hero's tier (her growth tier, `GrowthTier()`), and its card says "Tier 7" after the hero's name. A save made before this has its tier read from its own game data where it can be, or says none. The card's line is split by field, not at the first comma.
- `rd.KeepDoors27 0`, `rd.KeepMap27 0` and `rd.KeepTaken27 0` keep the old rules.

### PR 5: Heaven's cars: colours, junked vehicles, drivers to scale (stage `976 cars,junk`; C++ `RDList27e.cpp`, `RDHeaven23.cpp`): merged, #249
**Done** (rounds b27e, d27d, e27a, p27a): 97 civil cars painted from 12 colours (white the largest share, 24 %); the paint is the body's Base Color Multiplier (`rd.CarPaintParam27` 2): pictured red then blue on the same car, CustomColor read 0.8 apart (nothing seen), Base Color Multiplier 93 to 98. Ten junked vehicles from the packs already in the project (`Heaven.Junk27_<n>`, boxes added); no new pack was downloaded. The drivers grown or seated to their cars' roofs. `976` writes its measures to `cars27_measured.json`.

Its tests are `884 cars27,junk27,drivers27 -Light`.

- **Colours:** each car kind's paint is found on its merged mesh (the material slots of its body, by the pack's material names), and a dynamic paint is given to each car from a palette of twelve (white, silver, grey, black, red, dark red, blue, navy, green, yellow, beige, brown), drawn by the car's id, weighted as real streets are (white, black, grey and silver the most). The taxi, the police car and the bus keep their own. `976 cars` writes the paint slots and palette to `SourceArt/list27/cars27.json`. The test counts the colours of the moving and parked cars (at least eight, none above 30 %) and pictures a street.
- **Junked vehicles:** the four wrecks in the project (Volstok_District's burnt hatchback and saloon, MERIDIAN's stripped coupe and estate), and any more the Fab vault cache holds: its packs are listed read-only for wrecked, burnt, rusted, abandoned or junk vehicles, and the ones already imported are used. One that would need a download is listed in the report for the user to fetch; nothing is downloaded. They are laid as `Heaven.Junk27_<n>` in Heaven's back lots, yards and the ends of alleys (a few per district, by the town's seed), on their footprint, with collision, never on a road, a lane or a parking bay. The test counts them and checks every footprint against the roads and bays.
- **The drivers to scale:** the seated people are drawn at full size (1.0), and the car grows to fit them: up to x1.4, with the bays widened for the larger cars (the parked kinds filtered by their grown length). Where a car still cannot hold a full-size driver, its seat is lowered and the body reclined a little before it is shrunk, never below 0.92. `cars27.json` gives each kind's car and body scale. The test reads every driver's and passenger's head against the car's roof (the measure `954` made) and wants none through it, and compares the drivers' size with the pedestrians'.

### PR 6: Heaven's products that look like products (stage `976 products`; `heaven_kit.py`): merged, #250
**Done** (round d27d): 48 made-up goods with painted labels (each looked at for a maker's mark), the packs' goods by size, nine gondolas in 946's frame; every shop's gondola and list 18's stand parts (`RDGondolaSwap27`) take them. Their labels' grain against the flat colours' 0.104 / 0.0038, 0.038 / 0.0015, 0.070 / 0.0048. Not checked: the pack goods' label facing; the cost beyond the package's (`TODO.md`).

Its test is `884 products27 -Light`.

- **First the packs:** the project's and the Fab vault's packs are searched (read-only) for shop goods: boxes, bottles, cans, jars, bags, pharmacy packets, tools. The Gas_Station pack's shelf goods are already in the project. Goods with their own textures are used first, sorted by shop kind (grocery, pharmacy, hardware).
- **Where no pack has them:** label pictures are painted for the goods' boxes, bottles and packets (cereal, pasta, canned food, drinks, snacks; medicine, vitamins, bandages; paint, screws, tool boxes), each a made-up product (a made-up name, a picture of its contents, a price tag), on the LAN image server, then checked one by one: no real maker's name or mark (the rule of 2026-11-22). They go on the goods' boxes as an atlas, a product a face.
- **The shelves:** `gondola21()` lays them in rows by kind, facing the aisle, with the shop kinds' shares as now. The test pictures each shop's aisle and reads the goods' faces' detail (texture against flat colour) where they project.

### PR 7: Heaven's hotel and the city's noise (C++ `RDList27g.cpp`, `RDList25g.cpp`, `RDList23g.cpp`, `RDList22d.cpp`): merged, #251
**Done** (rounds b27f, b27h, d27e): the hotel's bathrooms take a toilet first; its guest rooms locked: the Warrior and Martial Artist kick the door open (heard and seen), the Rogue picks it (it slips if she leaves, measured in 3D), the casters open it for mana; the city's sound eased on upper storeys. The tested town already had all 16 toilets under the old rule; nobody walks an upper storey's hallway in play, so a guest opening an upper-storey door is not seen (the test measures the ground floor's; `TODO.md`).

Its tests are `884 hotel27,locks27,hush27 -Light`.

- **A toilet in every hotel bathroom:** the toilet is laid first; the sink and the bath only where they then fit. A bathroom too small for a toilet is made larger from its room before the room is furnished. The test counts every guest room's bathroom and its toilet.
- **The guest rooms are locked:** their doors stay shut for her. F on one says how this hero can open it:
  - the Warrior and the Martial Artist break it open (a kick, the door's lock broken, the door left open on its hinge);
  - the Rogue picks it (held, as in the wilds);
  - the Mage, the Warlock and the Summoner open it by magic (a held cast that costs mana, with a small glow at the lock);
  - the heroes are read from the same lists the wilds use (`LockBreakers`, `LockPickers`) and a new one, `LockCasters27`.
  Guests and staff still open them as they walk through. A door opened stays openable; the hotel's people who see a door broken or picked are alarmed as in the wilds. `rd.HotelLocks27 0` leaves them open.
- **The noise fades upstairs:** the city's sound is lowered by the storey she stands on, whatever the front door: 0.5 on the first floor up, 0.25 on the second, the full hush (0.15) from the third, and in the towers. The ground floor keeps the door rule. The test reads the sound's volume on each storey of a home, the hotel and a tower with the door open and shut.

### PR 8: people solid, and shoved out of her way (C++ `RDList27h.cpp`, `RDList25f.cpp`, `RDList25d.cpp`): merged, #253
**Done** (rounds b27g, e27b, f27): the tower's people solid and pushed aside, its doors opened only by a person walking through or her F, shut by themselves; a person in her way in a doorway or corridor shoved to a free spot (84 to 98 cm, she through 0.9 s after touching), or passed through where none is free (`TODO.md`).

Its tests are `884 towerfolk27,towerdoors27,shove27 -Light`.

- **The towers' people are solid:** each gets a capsule that blocks her (not the camera), moved with them; their walks sweep and step round what blocks them as the town's people do.
- **She can push them aside:** when she walks into a person (in a tower, a house or the street) for 0.3 s, they are pushed out of her way along her push, stepping to the nearest free spot off her path (a doorway's person steps out of it, into the room or the street). A person who cannot be moved (nowhere free) lets her pass through. The town's people and the crowd use the same rule.
- **The towers' doors:** they no longer open as she passes. They open when a tower person walks through, or when she opens them with F (her door then shuts by itself 3 s after she is through, as now). The doors' leaves block her when shut.
- **The test:** walks her into a standing tower person and a townsperson in a house's doorway and wants each moved off her line and her through within 2 s; walks her past a tower door without F and wants it shut; then F, and it opens; a tower person walks through it and it opens and shuts. `rd.Shove27 0` and `rd.TowerDoors27 0` show the old rules first.

### PR 9: the thatch's light seen from far away (C++ `RDList27i.cpp`, `RDList26c.cpp`, `RDList16d.cpp`): merged, #252
**Done** (rounds a27e, p27a): the leak through the thatch walls at 20, 30 and 40 m shown and cut by both rules, the near view kept; `rd.ThatchFar27` 1 (the lights' shadows as far as they are drawn) is the default. The editor could not tell the two rules' costs apart (74.4 to 74.9 ms at one quality; the other's readings swung 22 to 73 ms on one rule); the sparkle was not shown as a fault.

Its test is `884 thatch27 -Light`.

- **First, what is seen:** at night, with lights inside, a thatched house is pictured and panned from 10, 20, 30 and 40 m, with the torches' shadows near only (as now) and drawn to 45 m. The leak (the light on the wall's outside) and the shimmer (the slow pan's sparkle, list 23's measure) are read at each distance. With PR 1 the shadows are at High: the test runs with `rd.Quality27` on and off.
- **The likely fix, by the code:** in a thatched building, the torch and the lights inside cast their shadow as far as they are drawn (45 m), or their light is held inside: an interior light seen from outside past 18 m is drawn as the windows' glow only (`rd.InteriorHide`'s own rule). The cost is measured with and without. The fix is the one shown to work; NOT SHOWN is written if none is. `rd.ThatchFar27 0` keeps the old rule.

### PR 10: the package and the cost (no stage: `869`, the full cook, `package_mistward.ps1 -Test` into `builds\list27`): merged, #PRNUM
**Done:** `869`, the full cook (0 errors) and the Shipping package in `builds\list27` (37.8 GB): its 28 runs all ok with no crash report, the wilds' 45-minute walk at 12,086 MB at most; the Development package in `builds\list27_dev`. `perf_mistward.ps1` with list 24's crowd places, Shipping and Development, 4K and 1080p, `-Quality27 1` and `0` (eight runs, 116 to 125 minutes a pair): `docs/performance.md`'s "List 27: Lumen and shadows at High" (Shipping and Development, with Lumen's and the shadows' passes), "After list 27" and "What list 27 changed". At noon in a city Lumen takes 4.4 ms instead of 9.1 to 9.6 and the shadows 3.9 instead of 6.3 to 6.5; the squares at noon run 9 to 22 % faster, the glacial land and the autumn forests 18 to 24 %; the volcanoes do not gain (bound elsewhere). The raw lines are `SourceArt/perf16/perf_LIST27_*.txt`.
- `869` first (the new meshes' usages), then the full cook, the package's runs, and a Development package for the GPU's passes.
- `perf_mistward.ps1` with list 25's places in the same package with `-RDQuality27=0` and `1`, Shipping and Development, 4K and 1080p: `docs/performance.md`'s "List 27: Lumen and shadows at High" (each place's two runs side by side, its frame, Lumen's and the shadows' passes) and "After list 27" against "After list 26".
- The docs: the levels' documents (Heaven, Graymourne, the castle), `TODO.md`, `CLAUDE.md`'s stage line, `docs/capabilities.md`, the rules files' lessons.

## The order

- **First, in parallel:** PR 1 (quality), PR 2 (Graymourne), PR 3 (the quick bar and the clock), PR 4 (saves), PR 5 (cars), PR 6 (products). They share no file but `RDDungeonGenerator.h` (switches), `976_improvements27.py` (one part each, merged in order) and the test files.
- **Then, in parallel:** PR 7 (hotel and noise), PR 8 (people and tower doors) and PR 9 (thatch). PR 7's hotel doors and PR 8's tower doors are separate code (`RDList25g.cpp`, `RDList25f.cpp`); the hotel's shove is PR 8's rule, tested in PR 7's hotel once both are on the integration branch. PR 9 comes after PR 1, whose shadow setting it is measured with. They start once the first six's writers are done, so that one editor tests at most six PRs at a time.
- **Merged** in the order 1 to 9, then PR 10.
- **What the user said is not tested here:** nobody here hears or watches a video; the looks are judged in pictures, the sounds by their measured volume, and what could not be shown is written as NOT SHOWN.

## The review

Read against the list and the code:

- **Every item has a PR:** the light (1); the docks' clutter and bodies (2); the right trigger and the clock (3); the explored rooms, doors, taken items and the cards' tier (4); the cars' colours, junked vehicles and drivers (5); the products (6); the toilet, the locked rooms and the noise upstairs (7); the towers' people and doors and the NPC in a doorway (8); the thatch (9); the package and the measure (10).
- **"Lumen GI and reflections, and virtual shadow maps from Epic to High"** are the engine's own scalability groups (Global Illumination, Reflections, Shadows), whose High level is Epic's settings for those three at a lower cost; no hand-made value is invented. Changing a group in play can hitch for a frame or two (the renderer's settings are applied again): the change is made rarely, behind the loading cover where there is one, and the test reads the hitch.
- **"The worst performing areas of the wilderness"** are named from the measured table (under 35 fps at 4K), not guessed; the volcanoes' limit is their draw thread, which these groups may not help: the measure says.
- **The right trigger is already an attack and a dash:** a hold on the main screen, a press in the inventory, so nothing the user plays with now changes meaning.
- **The clock in a dungeon runs:** a shown clock that stood still would say a wrong hour; the town's day then follows her time below. `rd.DungeonClock27 0` keeps the old.
- **Junked vehicles from the Fab cache:** downloading or importing a new pack needs the user in the Epic launcher; PR 5 uses what is already in the project and lists the rest for the user.
- **The products' labels:** made-up products only, with no real maker's name or mark, each picture looked at before it is used.
- **The hotel's locks follow the wilds' rule** (who picks, who breaks, the people alarmed), with the casters' magic added, so a hero who can open a wild chest can open a guest room the same way.
- **Risk to old tests:** `heaven21_*`, `hotel25`, `tower25_doors`, `tower24_*`, `hush22`, `cars21`, `heaven23_*`, `884 port`, `quick24` and `keep22` read what these PRs change; each PR runs them again and changes a step only where the user asked for the change.

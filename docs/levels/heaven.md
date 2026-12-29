# Heaven

A modern city surrounded by a shimmering shield, with skyscrapers, office buildings, modern shops, modern streets and modern vehicles driving them; its dungeon is a mechanised fortress with modern and sci-fi defenders armed with firearms, entered through a foreboding research facility called "Kratos Aurorim Research, LLC" (the user's list of 2026-11-08b, [docs/improvements9.txt](../improvements9.txt), its fourth phase). The city is the wilderness's last town on the `brokenspire` level; the fortress is a level of its own, `heaven_fortress`, the last of the chain of dungeons ([the keys](wilderness.md#the-list-of-2026-11-08b-third-part-the-dungeons-keys-and-the-roads-tiers)): its Kratos Keycard is dropped by the Black Tower of Kethrys Spire's boss.

- **Maps:** the city on `/Game/RandomDungeon/Maps/brokenspire` (streamed in the wilds as she comes, like the other towns); the fortress `/Game/RandomDungeon/Maps/heaven_fortress` (a Save As copy of `mistward_castle`: the same heroes, balance, loot, traps, special rooms and bosses)
- **Played from:** the security door at the far wall of the facility's laboratory hall (walked into; without the Kratos Keycard it stays shut and says whose master holds it); the fortress's Escape menu's "Return to Heaven" brings her back before the facility's door. `heaven_fortress` has no menu of its own: played from the editor it starts the generator's `DefaultHero`.
- **C++:** `RD/RDTownPlan.cpp` (the modern plan, `TownPlan` 5, `bModern`: the facility at the middle, a grid of straight streets, the towers, office blocks, shops and apartments, the street furniture's spots, the posts; no earth roads, mill, stalls, tents, gardens, pens, grass or bushes; the buildings' modern style and flat roof), `RD/RDHeaven.cpp` (the facility's lobby and laboratory hall in glass and steel, its dark glass block, its name over its door, its security door; the buildings' flat roofs, parapets and roof plant, a tower's floors over its lobby; the streets' asphalt and the paving; street lights and furniture; the shield; the cars and their driving), `RD/RDSection.cpp` (the town section's theme "Heaven": every piece the town asks for is Heaven's own where it has one), `RD/RDTown7.cpp` (Heaven's ground flat), `RD/RDTown.h` and `RD/RDTownHUD.cpp` (the facility, the tower, the office block and the shop as buildings, the street light, traffic light and street prop as spots, on the town's map), `RD/RDWildWorld.cpp` (the city's place and its road to Kethrys Spire)
- **Scripts:** `heaven_kit.py` (the materials and the merge of boxes into meshes, shared by both stages), `908_heaven_city.py` (the materials, the merged pieces and cars, the packs' pieces, the furniture, the people and quests on `brokenspire`, the fortress's level for the town), `909_heaven_fortress.py` (the fortress level, its steel halls and its defenders); the list of 2026-12-03b's `959_improvements23.py` (the plans' pieces, the guards), `960_improvements23b.py` (the shimmer, the interior surfaces), `961_vendors23.py` (the square's keepers); tests `884 heaven,descendheaven` and `888 world,towns` (all with `-Light`)
- **Data:** `SourceArt/heaven/city.json` (the townsfolk and the quests), `SourceArt/heaven_fortress/monsters.json` (the defenders and their guns), `SourceArt/list23/vendors23.json` (the square's keepers), `SourceArt/list23/guards23.json` (the facility's guards)

## The city

- **Where:** past Kethrys Spire to the south-west, inland: placed 30 km south and 58 km west of it and walked inland until the land is solid (114.1 km north of Brokenspire and 110.9 km west in the test's game, 56 km from Kethrys Spire, measured). A road joins it to Kethrys Spire.
- **Its size and plan:** Brokenspire's size (168 tiles, 504 m a side), built from the town's rules with the modern plan (`FRDWildTown::Plan` 5): the research facility at the middle (16 m from it, measured); straight streets 3 tiles wide every 19 tiles each way (none through the facility's ground or the square); skyscrapers round the middle (9 in `test_hv10.json`; the kind "skyscraper", not "tower": the wall's watchtowers are "tower"), office blocks of three to five storeys (12), shops round the square (12), apartments (56, none burned or boarded), the trades (the smithy (its keeper an armorer), the store, the healer (a doctor), the storehouse, the tavern (a bar's owner), the barracks, a chapel, the temple: their signs the town's), the graveyard. Their signs are Heaven's own (phase 18 below). Every building has rooms, a door that opens and containers (312 containers, 104 doors in `test_hv10.json`).
- **Its buildings:** concrete, glass and steel, made by `908` from boxes merged into meshes in the house kit's frame (`Modern.*`: walls, windows with mullions, glass walls, doorways, glass doors, polished floors, pillars, flat roofs, parapets, roof plant), in three facings by the building's seed (pale concrete, dark stone, brick red: `Modern`, `Modern2`, `Modern3`). A tower is a lobby walked into with SpaceColony2086's tower floors stacked over it (4 to 10 floors, fitted to the lobby's footprint) and its rooftop: the tallest 101.1 m (measured). Their rooms have Heaven's own furniture (office desks and chairs, book and storage shelving, planters, lunch and cocktail tables, sofa benches, beds, shelving, a kitchen unit, a fridge as the oven), the town's furnishing asking for it by name.
- **The research facility:** a lobby (4 by 9 tiles, a guard room) before a laboratory hall (the rest, 15 wide), their walls dark glass in steel frames, white floors, ceilings of light panels, a tower of dark glass over the hall (161.8 m: phase 18 below), "KRATOS AURORIM RESEARCH, LLC" in white letters over the front door, security guards at the door. The security door (a steel vault door with a red light over it) stands at the hall's far wall. It reads on the town's map as "KRATOS AURORIM RESEARCH, LLC · the facility".
- **Its streets:** asphalt (3,787 tiles in `test_hv10.json`), the rest paved (6,591 tiles: the square, the pavements, the lane by the wall); street lights every 7 tiles along each side (164; lit at night: phase 18 below), and between them a bench, a bus stop, a hydrant or a bin (95); a traffic light at a corner of every crossing (36). The buildings' doors are lit by a white ceiling light, not a sconce. The square has a fountain and no market stalls; street trees, no grass or bushes; no vegetable gardens, animal pens or cooking fires.
- **Its traffic:** Vehicles_Vol1's civilian cars, taxi, police car and bus (each blueprint's 6 to 15 parts merged into one mesh), a car every 70 m or so in each lane of every grid street 14 tiles long or more (84 in `test_hv10.json`, all moving: 30 m in 3 s for the middle one; none on the main road or the cross road through the square: no car on the square or at the facility's door), keeping to the right and turning back into the other lane at the street's end once that lane's start is clear of her and its cars. They stand still while she is more than 300 m beyond the shield. A car waits while she (or another car) stands within 9 m ahead of it in its lane: one she stood 6 m ahead of did not move in 2.5 s and drove on 30 m once she stepped aside (measured).
- **Its wall and shield:** the town wall and its towers are glass and steel in the castle kit's boxes (`Heaven.Town.CityWall` and the rest), each tower's cone roof a flat steel roof and a mast with a red light. A dome of hexagon panels in a translucent, glowing, slowly breathing shield material covers the whole town: its radius 229.8 m, 33.5 m past the farthest building (measured); seen from outside by day and by night (`hv_skyline`, `hv_skyline_night`).
- **Its people** (23 kinds, `city.json`: the dystopian city's and the old gangsters' NPC packs, in modern clothes, with their own clips): Director Cassia Vael before the facility (the elder's part: talk, quests), Dr. Imre Solace (the scholar's), Security Chief Dana Roarke (the captain's), the trades' keepers (Chaplain Ruth Okonkwo, Teo Brask the armorer, Lydia Marsh's market, Dr. Abel Nwosu, Morris Haig's storage, Nina Sato's bar), a street preacher, office workers in the towers and office blocks and clerks in the shops (33 workers in one test), Kratos security guards, city officers and patrols, children, a widow, Jax the busker, citizens.
- **Its quests** (on its map and over its givers' heads): the director's "Past the Lobby" (go into the fortress, 60 gold), "Deeper Clearance" (its tier 2, 120), "The Core" (tier 4, 300), each offered once the one before is done; the security chief's "Security Sweep" (30 kills below, 80) and, after it, "The Fortress Commander" (a tier's boss, 150); the scientist's "Former Staff" (talk to an office worker, 20); the board's "Contract: Rogue Defenders" (12 kills, 40). They count the fortress's own counters (`heaven:enter`, `:tier`, `:kills`, `:boss`).
- **Its roads' tier:** 25 at the city, 23 half way from Kethrys Spire (`TierAt`).
- **Frame rate:** 13 to 26 a second in a play window of 1280 x 720 just after the city was built round her (not measured settled).

## The list of 2026-11-22: first fixes (phase 18)

`946_heaven16.py lamps,signs,symbols` (or `all`) on `brokenspire`; C++ `RD/RDHeaven16.cpp`, with hooks in `RDHeaven.cpp` (the lamps, the facility's tower), `RDTownPlan.cpp` (the signs), `RDTownHUD.cpp` (the map), `RDList10d.cpp` and `RDTownGame.cpp` (the sleepers).

- **The street lights give light**: every pole's lamp is lit (one in three had a 220 cd light 7.4 m up, from where the head was guessed, day and night). The lamp's head is measured on the mesh (`946 lamps`: the arm's last 45 cm over 3 m up: 3.61 m out along the arm, its underside 7.05 m up) into `HeavenLampHead16`; a 1000 cd light (18 m, no indirect light) under it, drawn within 35 m of her (`HeavenLampDraw16`), and a glowing lens (`Heaven.LampGlow`, the kit's lit panel) at it, seen from anywhere. They burn from 19:00 to 6:30 (`HeavenLampsOn16`, `HeavenLampsOff16`; switched twice a second with the town's clock; `rd.StreetLamps 0` keeps them off, for tests). Every lamp's light drawn to 90 m at 24 m had dropped the frame rate at midnight from 20.1 to 4.4 a second (PR #125's review).
- **Modern signs**: every trade's board in Heaven is a dark panel with a steel rim on an arm (`Heaven.Town.Sign`, boxes merged by `946 signs`), its faces lit pictures of a modern city's words (white letters in Bahnschrift on dark glass: `blender_numpy/bs_signs.py <dir> --modern` into `SourceArt/heaven/signs16`, an emissive material of our own): GEAR SHOP (the smithy, the workshop), GROCERY (the store), CLINIC (the healer), CHAPEL, STORAGE, BAR (the tavern), SECURITY (the barracks), TOWER, OFFICES, SHOP. The other towns keep their gold Almendra boards.
- **Modern map symbols**: the big map marks Heaven's buildings with its 19 pictograms (painted on the InvokeAI server on 2026-11-22: `SourceArt/heaven/art16/map`, imported by `946 symbols` into the UI art as `hvmap_*`), each on its own coloured tile and named in the map's key (the research lab "Kratos Aurorim Research: the way into the fortress", the skyscrapers, offices, shops, grocery, gear shop, clinic, chapel, storage, bar, security, apartments); the town's painted medieval building pictures and parchment badges are not drawn there.
- **The sleepers on their mattresses**: a bed's top is traced on its mesh (complex), not its simple collision (which stood over Heaven's mattresses), and a sleeper is laid 72 cm over it (`SleepLift16`: 92 put the hips 32.5 cm over every mattress, measured), in every town.
- **Kratos Aurorim Research's tower**: over the laboratory hall, three tiers stepping in (0.86, 0.68 and 0.48 of the hall's width, 45, 33 and 22 % of its height) and a spire, red air lights at each tier's corners and a beacon on the spire (lit boxes, `Heaven.AirLight`: the town's lights are cut at 45 m and these stand 70 to 160 m up); its top 1.6 times the tallest a skyscraper of the plan can stand (`HeavenSkyMaxZ16`, 101.1 m): 161.8 m.

### Measured (phase 18)

- `884 heaven16_lamps -Light` (`test_h18h.json`, after PR #125's review): all 154 poles' lamps lit at 23:30 and none at noon; at midnight the street read from 6 m over it under a lamp and half way between two 21 m apart: 133.3 and 66.7 with the lamps on (2.0 times), 18.8 and 18.6 with them off (1.01: the picture's exposure adapts, so the light is the contrast, not a level); the frame rate there 22.0 a second with them on, 21.6 off; a picture of the lit street.
- `884 sleep10,heaven16_signs,heaven16_map,heaven16_sleep,heaven16_tower -Light` (`test_h18g.json`): 41 modern boards, no shield board and no gold face; the big map's badges all Heaven's pictograms (11 kinds), no medieval picture drawn (the map drawn on the picture from above, where the painted buildings were not drawn before either; the homes keep theirs on the painted map); every sleeper's hips 12.5 cm over its mattress; the facility's top 161.8 m as its placed blocks stand, against the tallest skyscraper's 101.3 m, 13 air lights, its security door there; Brokenspire's `sleep10` passed (below); pictures of a sign, the map and the tower.
- **A keeper woken at night served from its bed** (found by Brokenspire's `sleep10`, which had passed since 2026-11-10 only because the trader it spoke to never had a bed): F only turned it to her, and it left the bed in its next tick, after the panel that pauses the game; while it faced her (8 s) its day's reset was skipped, so a morning that came then left it up but "asleep". It is out of bed as F turns it now, posed standing, and awake while it faces her. The test speaks to a keeper in bed and reads it out of bed as the panel opens, and reads the sleepers' poses from inside their buildings (a body behind a hidden interior's wall is not drawn, so not posed: counted apart as not drawn). `sleep10` passed in Brokenspire (`test_h18g.json`: the trader in bed before F, out of it with the store open, nobody asleep in the morning).

## The fortress

- **Its halls by tier:** tiers 1 to 4 the fortress's steel ("Facility": steel and concrete wall panels with a cyan light strip, warning walls with a red strip or hazard stripes, steel floor plates, concrete floors with a hazard edge, ceilings of light panels; boxes merged into meshes in Heaven's own materials), tier 5 the fortress and the castle mixed; by every room's walls its machines (`ThemeProps`: Data_Center's servers and chillers, the sci-fi racks, generators and power boxes, electrical cabinets). Its lights are drawn toward a cold white (`DungeonLightTint` (0.75, 0.88, 1.0) at 0.7). Only tier 1's first hall has been seen, and it keeps the castle's great-hall furniture (throne, carpet, banners, columns) in the saved start section, as the other dungeons' do.
- **Its defenders** (`monsters.json`, five kinds among the castle's 56, weighted so that about two in three monsters of a tier are these): tier 1 the Kratos security trooper (the Soldier pack's, its own clips), tier 2 the facility guard (slow), tier 3 the Kratos operative (weaken), tier 4 the Kratos field commander (poison, 1.1 times), all three on the UE4 rig playing the Sci-Fi pack's Defender clips; tier 5 the Kratos assault tank (slow; the Dystopia pack's, 0.55 times). Each shoots (the castle's monsters that shoot: 9 m or 15 m), with its own shot clip, a tracer for its round, a muzzle flash and a bullet's impact (the tank a blue tracer and an energy impact), then fights hand to hand. All five measured playing (their bones moving 2.4 to 71 cm in half a second); a trooper held 7 m from her fired twice in 12 s and both rounds reached her (`test_hv10.json`).
- **Its own record:** its tiers, its start set's loot, its bosses and prisoners and the quests' counters are kept under its key (`DungeonKey` "heaven"), apart from the other dungeons'. No final boss. The chain ends here: its last tier's boss drops no further key.
- **Her whole state** goes down and comes back with her.

## The test

- `884_brokenspire_test.ps1 "heaven" <tag> -Light` (`SourceArt/brokenspire/test_hv10.json`): the city past Kethrys Spire, its tier 25 and 23 half way; the modern plan; the facility near the middle, its two rooms, its name over its door; the towers (and the tallest's height), office blocks, shops, apartments (none burned or boarded) and trades, every building's rooms, door and containers; the asphalt, paving, windows, tower floors, the facility's glass walls and block, the glass wall, street lights; no castle wall, cone roof, House Forge wall or grass left; the three facings; the shield over every building; the cars (each moving, one waiting for her and driving on, none on the square or at the facility's door); the traffic lights; no shut gate's mesh in its gateway; its people's roles and titles; the director's panel with the first quest; the security door refused without the Kratos Keycard ("locked") and opened with every key (its dry run); pictures of a street with its cars, the facility's front, the skyline under the shield by day and at 22:00, a tower's lobby, a shop, an office block and the security door.
- `884_brokenspire_test.ps1 "descendheaven" <tag> -Light` (`test_hv10.json`): the Warrior made different in the city, through the security door into `heaven_fortress`: her state as she left and as she came in the same (57 lines both ways); its key, title and themes; the menu's "Return to Heaven"; the defender kinds, one of each spawned in a row, each one's clips playing, a picture of the row; a trooper's rounds at her from 7 m (fired, on her, a picture of a round leaving the barrel); the counter `heaven:enter` at 1. Changed again below and back by the menu: the city built round her again, she stands at `ReturnAt` (0.0 m), 2.5 m before the facility's door.
- `888_wilderness_test.ps1 "world,towns" <tag> -Light` (`SourceArt/wilderness/test_hv7.json`): Heaven past Kethrys Spire, south-west of it, inland, 56 km off; six roads; every town built.
- The other cities again after Heaven's changes to the shared town code and PR #33's review (its gate: no shut gate's mesh in a wild town's gateway, `spire` checks it): `884 spire,holy` (`test_hv11.json`) `forge` (`test_hv12.json`) and `port` (`test_hv13.json`), all with `-Light`, all passed.
- Packaged on 2026-11-14 (Shipping, `builds\todo13`, `package_mistward.ps1 -Test`): the city ran 150 s and `heaven_fortress` 90 s, no crash report.
- Not yet run: the deeper tiers; the defenders fought.

## Rebuild notes

1. `908_heaven_city.py` on `brokenspire`, after `882` / `886` / `890` / `892` / `894` / `896` / `906`: its materials, the merged pieces and cars (saved under `/Game/RandomDungeon/Heaven/Meshes`; `908 rebuild` makes them again), the packs' pieces, the furniture, `TownDungeons["Heaven"]`, its people and quests from `city.json`.
2. `909_heaven_fortress.py saveas`: saves `mistward_castle` as `heaven_fortress` and quits the editor; start the editor again and run `909` (no argument): the Facility theme's pieces (made from boxes in 908's materials: run 908 first), the machines, the tiers' themes, the cold light, its key, title and town, no final boss, no menu, the defenders; its start section built. The fortress is a copy of the castle as it was on 2026-11-09: a later stage that writes the castle's heroes, items, monsters or pieces must be run on `heaven_fortress` too. Then `905` (the chain's keys and maps on every map, `heaven_fortress` among them).
3. The C++ (`RDHeaven.cpp`, the modern plan in `RDTownPlan.cpp`, the theme in `RDSection.cpp`, the city's place in `RDWildWorld.cpp`): `pipeline\build_cpp.ps1` with the editor closed.
4. `946_heaven16.py all` (the list of 2026-11-22: the lamps' head, the modern signs, the map's pictograms), after `908`; its faces painted first by `blender_numpy/bs_signs.py SourceArt/heaven/signs16 --modern`.
5. The tests above; Brokenspire's (`884`) and the other cities' own (`884 holy,descend`, `forge,descendwar`, `port,descendsewer`, `spire,descendspire`) after anything shared.
5a. The list of 2026-12-03b ([below](#the-list-of-2026-12-03b-floor-plans-surfaces-shimmer-vendors-and-the-keepers-nights)): the C++ (`RD/RDList23e.cpp` to `RDList23k.cpp`, `RD/RDPlanBuilder23.h`, `RDTower24.cpp`) built first; then on the editor, play stopped: `960_improvements23b.py shimmer` (assets only), `959_improvements23.py guards` (after `910`), `959 pieces`, `960 surfaces`, `959 homes`, `959 pieces9`, `961_vendors23.py vendors` (its `lineup <dir>` and `looks <dir>` to judge the looks), then `869`. Every Heaven footprint changed with the plans: the town lays out anew from the same seed (`rd.Plans23 0` the town of before).
5. A game to play: `869_mistward_ism_usage.py` (the editor open; it reads `heaven_fortress`'s pieces too), then `pipeline\package_mistward.ps1 -Out <dir> -Test` (the editor closed; `heaven_fortress` is named to the cook).

## The list of 2026-11-22: the streets (phase 19)

`946 streets` (its pieces from boxes, `SourceArt/heaven/streets19.json`'s names and timings) and C++ `RD/RDHeaven19.cpp`, hooked into `HeavenStreets` (before the ground is laid: the crossings, runs and parking; after it: the markings, signs and cars) and `HeavenSpotBuild` (the signals). No random draw is taken: the plan's streams and everything placed from them are unchanged.

- **The streets' runs**: each street of the grid is cut into runs between its crossings (a tile under both kinds of road, the square, the facility's forecourt, or another road beyond the street's end).
- **Markings** (`Heaven.Mark`, a unit square of white paint stretched to each line):
  - a 3 m centre dash every other tile;
  - an edge line 40 cm in from each kerb;
  - at each end that meets a crossing, a zebra (50 cm bars a metre apart) in the last tile and a 40 cm stop line across the lane coming in;
  - a plaza (the square, the forecourt) gets its zebra and no stop line.
- **Traffic lights**: the pack's pole had no lamps, so each signalled crossing has our own four-way signal (`Heaven.Signal19`).
  - Its twelve lenses are instances of one mesh in one component per town. Each lens carries its colour and its light as per-instance data (`M_HV_SignalLens`), set five times a second by `TickSignals19`.
  - Each crossing's two roads take turns: green 14 s, amber 3 s, all red 2 s (`SignalGreen19`, `SignalAmber19`, `SignalAllRed19`). Each crossing has its own offset in the cycle.
  - The stop lines keep their lane, way and signal (`StopLines19`) for the traffic of phase 23.
- **Signs**:
  - a stop sign at the kerb of every approach to a crossing without lights (in this town only the four T-junctions; every grid crossing has lights);
  - a street-name sign at a corner of each crossing of two streets, its green blades naming the street each one lies along;
  - a district board at the crossing nearest the square in each quarter: Elysian, Meridian, Sanctum, Ascent.
- **Parking**: the pavement's row of tiles along each run, two tiles clear of the crossings, where it is free (no door's way, street furniture, tree or spot).
  - A stretch of three tiles or more whose next row is free too becomes a lot (bays nose in, two tiles deep; at most six a town). The rest becomes two-tile lay-bys along the street.
  - Asphalt is laid under both, with the bays' lines painted.
  - A car stands in three lay-bys of four and two lot bays of three, of the kinds 5.8 m long or less. The traffic's 12.4 m bus, parked nose in, stood half across the street in the first pictures.
- **No medieval leftovers**: Heaven's theme has a modern piece for each medieval one, and its fires are never lit (`AddEffect`).

  | Medieval piece | Heaven's piece |
  |---|---|
  | wall torch | wall lamp (its light white and steady) |
  | candles | desk lamp |
  | chandelier | ceiling light |
  | hearth | media wall (a screen's soft glow) |
  | kitchen tripod and cauldron | cooker and pot |
  | pot rack | wall shelf |
  | wall shield | picture |
  | cart | trailer |
  | wagon | parked car |
  | hay | dumpster |
  | logs | pallets |
  | sacks | bin |
  | fire basket | bollard light |

### Measured

- `884 heaven19_medieval,heaven19_markings,heaven19_signals,heaven19_signs,heaven19_parking,heaven19_fps,heaven19_restart -Light` (`test_h19d.json`, after PR #126's review):
- **Medieval leftovers**:
  - none of the 13 medieval meshes in Heaven and no torch, candle or hearth fire;
  - Brokenspire, counted first in the same run, keeps 158 torches, 256 candles, 38 hearths and its fires;
  - of Heaven's 646 lights, none flickering and none a flame's warm colour, and no desk lamp on a floor.
- **Markings**:
  - 85 runs on 18 streets and 36 crossings;
  - 452 dashes, 158 edge lines, 1026 zebra bars, 129 stop lines;
  - all 2294 marks laid, against the plan's count of instances.
  - Read apart from the plan: over 30 s, the moving cars were seen 394 times within 15 m before a stop line of their own way. Every one drove in that line's lane, 0 cm off its middle, and none in the other lane.
- **Signals**:
  - 36 signals, none of the pack's old poles;
  - over a full 38 s cycle (77 reads of every signal), the timing never let both roads go (green or amber) at once. The cars do not obey the lights yet: phase 23;
  - every read four lenses lit, the ones of the phase they were last set to (42 of 2772 reads a tick behind the clock);
  - every signal went green, amber, red in order on both roads.
  - In the pictures, each lens's own colour on the screen:
    - the +X face at the X road's green: its green lens 150 green pixels, its red lens 9;
    - the same face at its red: the red lens 91 red, the green lens 12 green;
    - the +Y face at the Y road's green: its green lens 224 green pixels.
  - After `RestartPlay`, whose replan builds nothing static, all 36 found their lenses again and kept changing, every read right.
- **Signs**:
  - 4 stop signs for the 4 approaches without lights;
  - 33 name signs at 36 crossings;
  - 4 district boards;
  - 144 text components, every sign's words, drawn within 60 m.
- **Parking**:
  - 246 cars in 324 bays (234 in lay-bys, 12 in 6 lots), the longest 5.67 m;
  - 5 yard things by the homes, set along their fronts off the streets, the whole footprint blocked (at a random turn they had stood half in the street);
  - no two footprints overlapping;
  - over 30 s, none of the 84 moving cars within 1.6 m of a parked car's or yard thing's footprint.
- **Frame rate** at a signalled crossing looking along a street, in the editor's play window (`rd.Streets19` hides the street things):
  - 9.3 frames a second shown (the first reading, as the view settled);
  - 11.9 hidden;
  - 11.6 shown again.
- **Pictures**: a crossing from its approach, a signal at green, at red and from its other side, each sign, a lay-by, a lot, the media wall, a trailer, a dumpster, a wall lamp.
- **Packaging**: the phase adds settings to the generator (`HeavenStreetNames19`...) and assets saved into `brokenspire`. A package needs a full cook (no `-SkipCook`) and `869` first (phase 28).

## The list of 2026-11-22: the storeys (phase 20)

`946 storeys` (the flight, rail, shaft wall, lift platform and ceiling panel from boxes; the roofs' slab and parapet made to collide; run it after `908`) and C++ `RD/RDHeaven20.cpp`, hooked into `TownShellBuilding` (before the roof), `ModernRoof` (the openings, the collision, no roof plant over a core), `Furnish` (the core and its way in kept free on the ground floor; no wall lamp, hung piece or kitchen fire in it) and `TownFurnish` (the upper storeys). Each building's own seed draws its furnishing: the plan's streams are unchanged (where a lamp is left out its draws are still taken). `rd.Storeys20 0` builds a town without them (for the frame-rate test).

- **Which buildings**: every home and office block, and every trade 8 tiles wide or more, of two storeys or more that is lived in. In this town that is 71 buildings: 56 homes, 12 office blocks, the temple, the tavern and the storehouse. The shops and the skyscrapers' lobbies are one storey.
- **The core**: three strips of four tiles along the back wall, in the back corner away from the door, never over the door or a doorway between rooms.
  - Its ground floor is kept free of furniture and of the townsfolk's ways.
  - The row before its lift strip is its way in and out: kept clear on the ground floor, bare upstairs.
- **The floors**: a slab between every two storeys, its top at 4 + 300 k cm, its underside 268 cm over the floor below. It is open over the flight that comes up through it and over the lift's shaft. The roof is open the same way, and its slabs and parapet collide on these buildings.
- **The stairs**: flight k rises from storey k to k + 1 (the last to the roof): 15 steps of 20 cm over two tiles, 2.5 m wide, a box each.
  - The even flights go up the back strip toward the far tile, the odd ones up the next strip back toward the corner, each with a landing tile at both ends.
  - Glass rails stand round every opening, along its open sides and across its low end.
- **The lift**: a steel platform 2.5 m square she rides (`LiftSpeed20` 220 cm a second) in a shaft at the core's corner, glass on its two inner sides, to every floor and the roof.
  - Well on it (within 85 cm of its middle, so she is clear of the floors' gates), F rides up a floor, and from the roof back to the street ("ride the lift to floor 2", "... the roof", "... the street").
  - At its door, F calls it to her floor ("the lift is here: step on" when it is there). A door or container nearer takes F first.
  - Each floor's door is an invisible gate, shut unless the platform stands there.
  - The platform is not one of the interactive pieces. `RestartPlay` keeps it and puts it back at the street.
- **The upper storeys**:
  - each furnished as its building's kind: an office's desks and chairs with shelves and planters along the walls; a flat's beds (town beds: its residents sleep in them), media wall, kitchen, sofa and table; a trade's shelves and tables;
  - a ceiling light panel on every other tile;
  - all of it the building's interior: hidden from the street, shown from inside (the seventh phase).
- **The ground floor's ceiling**: under Heaven's theme a room's hanging lights, its fill light and the hall's and chapel's chandelier lights are capped to the storey (272 and 230 cm). With the room's 6 m height they had hung in the storey above.
- **Packaging**: the phase adds a setting to the generator (`LiftSpeed20`) and pieces saved into `brokenspire`. A package needs a full cook (no `-SkipCook`) and `869` first (phase 28).

### Measured

- `884 heaven20_fps,heaven20_floors,heaven20_lift,heaven20_restart -Light` (`test_h20e.json`), and `heaven20_lift,heaven20_stairs,heaven16_sleep` again (`test_h20f.json`), after PR #127's review.
- **Floors**:
  - 71 cores (the 68 homes and office blocks all have one): 3 of two storeys, 62 of three, 3 of four, 3 of five;
  - a floor traced at every upper storey's height over each core's lift strip (148);
  - every slab and the roof probed: open over the flight coming up and over the shaft, closed over the lift strip's far tile and the tile before it, all 876 right;
  - 219 flights, 811 rails, 1103 pieces of furniture upstairs.
- **Roof**:
  - traced at its surface exactly, her height over it 84.6 cm (on the first run she stood on a wall's top 24 cm under it: the roof did not collide);
  - pushed out over its front edge for 2.5 s, she stopped 90 cm out from the edge tile's middle (at its parapet) and stayed on it.
- **The way in and out**: she walked from the street door to the row before the core and onto its lift strip (within 51 and 30 cm), and on the first storey out of it again (54 cm, her height over that floor 84.6).
- **Hidden interiors**: the tallest office's interior is hidden from the street and shown from its second storey ("inside").
- **Stairs**: in the five-storey office, she walked herself from the lift's strip round to the first flight and up all five flights and across every landing to the roof. All 12 points were reached, her height over each 84.5 to 84.7 cm.
- **Lift**:
  - she rode it a floor at a time to the roof and back to the street, its words each time the floor it goes to, her height over each floor 84.7 cm;
  - from floor 2's door with the lift at the street, pushed at the shaft for 2 s, she came no nearer than 1.92 m to its middle and stayed on her floor;
  - F there called it ("lift called"), it came to floor 2 with the other 5 gates shut, and she walked onto it;
  - on its edge (1.1 m from its middle) it said "the lift is here: step on", and in its middle "ride the lift to floor 3".
- **After `RestartPlay`**: all 71 lifts had their platform, back at the street, and one was ridden to floor 1.
- **Sleepers**: 66 in bed at night (57 before the storeys).
- **Frame rate** at phase 19's crossing view, the town built each time in the same session:
  - 11.5 frames a second with the storeys;
  - 9.8 without (`rd.Storeys20 0`);
  - 9.5 with them again.
  - No cost is seen. A reading of 4.8 in an earlier run (the editor long open) was not the storeys': the run that left them out read about the same.
- **Pictures**: the stairwell beside the lift's shaft; an office's upper storey.

## The list of 2026-11-22: shops, services and containers (phase 21)

`946 shops` (the shelves, the checkout and the services' and containers' pieces from boxes, the containers' words; after `908`), `946 signs` again (the new words from `blender_numpy/bs_signs.py <dir> --modern`), and C++ `RD/RDHeaven21.cpp`, hooked into the plan's posts and signs, `TownFurnish` (Heaven's shops furnished as shops), `AddContainer` (upright doors, words), the town's F and its panels (`RDTownGame.cpp`).

- **Shops as shops**: the market (the trader's store) and every shop: a checkout by the door, its clerk behind it, and rows of double-sided gondola shelves full of goods.
  - The rows run across the building 6.45 m in from the door's wall and every 2.7 m, with aisles of 1.5 m at the walls and a cross aisle in a long row.
  - There are three looks of goods: a grocery's, a pharmacy's and a hardware store's. The market mixes them.
  - Light panels hang under the ceiling.
  - F at the checkout, or at its clerk, opens the shop's store with its own stock only:
    - the grocery's food;
    - the pharmacy's healing, mana and speed potions;
    - the hardware store's repair kits and torches;
    - the market everything the trader sells.
  - Each shop's kind comes from its seed, and its sign says it: GROCERY, PHARMACY or HARDWARE.
  - The shops' own furnishing (a storeroom's barrels) is not laid. The furnishing's stream then moves on differently in Heaven only.
- **The services**: the trader's store is the market (its sign MARKET), the healer the clinic, the smith the gear shop, the storehouse the bank (BANK), the inn the hotel (HOTEL), the temple the chapel. Their panels' names and words are modern.
  - The clinic has a reception desk.
  - The bank keeps her things in a safe-deposit box, with its vault's door against the back wall.
  - The gear shop has a workbench with a pegboard, a vice on a stand (the anvil's piece, so its crafting stays) and a parts bin, in place of the forge, anvil and quench tub.
  - The hotel's keeper rents a room for the night: she sleeps until seven and wakes with all her hit points and mana, her afflictions gone (8 gold a tier, 10 at least). The hotel also sells food.
- **Modern containers**: Heaven's theme replaces each medieval container with a modern one, each a body and its moving part on its hinge (an upright door where the part is taller than it is deep, else a lid), and names it:

  | Medieval | Heaven | Opens by |
  |---|---|---|
  | barrel | fridge | door |
  | second barrel | filing cabinet | door |
  | crate | tool chest | lid |
  | second crate | bin | lid |
  | chest | safe | door |
  | wardrobe | double locker | two doors |
  | (a yard's hay) | dumpster | lid |

  - Their kinds (barrel, crate, chest, wardrobe) are kept, so what they hold is drawn as before.
  - Only her words change: "open the fridge".
- **Built from boxes**: the containers and the shops' pieces are built from boxes in Heaven's kit, as its other pieces are. No pack mesh's door is split in Blender: none of the packs' fridges, safes or lockers is used.

### Measured

- `884 heaven21_shops` (`test_h21b.json`), `heaven21_services,heaven16_signs` (`test_h21a.json`), `heaven21_containers` (`test_h21d.json`), all `-Light`.
- **Shops**:
  - 13 shops (the market and 12), each with its checkout;
  - every shop's gondolas counted inside its rectangle as laid: 12 to 22 each, the market 44.
  - At the market and at a grocery, a pharmacy and a hardware store, F at the checkout opened the store:
    - "The market": 27 lines;
    - "The grocery": 15, all food;
    - "The pharmacy": 6, all potions;
    - "The hardware store": 6, repair kits and torches.
  - None sold anything outside its trade. Each sold one thing: its price taken, the thing in her pack.
- **Services**:
  - lit faces MARKET, BANK, HOTEL, CLINIC, GEARSHOP, PHARMACY (2), HARDWARE (10), GROCERY (12), and none of the old STORAGE, BAR or SHOP;
  - the clinic's desk, the vault, the workbench, the vice and the parts bin there, and no forge, anvil or quench tub;
  - the keepers' panels: "The market", "The clinic", "The gear shop", "Your safe-deposit box", "The hotel", "The chapel";
  - a night at the hotel from 22:00 at 40 % health: woken at 7:00, whole, 10 gold.
- **Containers**:
  - none of the 13 medieval container meshes in Heaven (Brokenspire, counted first, keeps 1078);
  - 134 containers: 36 fridges, 31 safes, 44 locker doors, 16 tool chests, 3 filing cabinets, 3 bins, 1 dumpster.
  - One of each opened by F from 90 cm before it: its words "open fridge" and so on, only it opened (both doors of the locker), its door or lid turned 100 degrees from shut.
  - On the first runs F from 1.4 m took another container across a storeroom's aisle: nearer, as F should.
- **Pictures**: a shop's shelves and checkout, the clinic, the bank, the gear shop, an open fridge and locker.

### After PR #128's review

- **The hotel**:
  - It is open at night: the innkeeper wakes to serve, as the keepers do.
  - A night moves the day on: to seven next morning, and from before seven to that same day's seven. It is autosaved as the camp's rest is.
  - Its price is what the clinic would ask now for the same (hit points, mana, cures) plus a room priced by the tier as the town's prices are.
- **The shops**:
  - They have their lights: one steady light every two tiles under the ceiling.
  - Their shelves and checkout block their tiles for the tile paths.
  - The market's light panels hang under its roof (its hall is two storeys high).
- **Leaving Heaven**: its words and the shops' stock hold only while Heaven stands round her (`InHeaven21`), and a store forgets its shop when its panel shuts.
- **The map**: it names the market, the bank and the hotel, and a shop as a grocery, a pharmacy or a hardware store.
- **The bank's vault** stands against its back wall.
- **Old saves**: a save made in Heaven before this phase keeps its looted containers by their order. The shops' storeroom containers are gone and the yards' dumpsters come first, so it marks others as looted. No save version was raised for it.
- **Measured again** (`884 heaven21_containers,heaven21_services -Light`, `test_h21e.json`; `heaven21_shops -Light`, `test_h21f.json`):
  - **Shops**:
    - 2 to 4 rows of shelves a shop, every shelf 6 m and more in from its door's wall and turned across the room;
    - the three shelves' meshes 4104, 4266 and 4212 vertices (their frames and boards alone about 290: the goods are there);
    - the four kinds' stores as before, and F from beside a pharmacy's clerk opened "The pharmacy".
  - **Services**:
    - the clinic's desk, the vault, the bench and the vice each in its own building;
    - at 23:00 the innkeeper was asleep and served;
    - the night woke her at 7:00 the next day, whole, for 31 gold against the clinic's 21 for the same body.
  - **Containers**: each part's middle moved where it should: the doors 20 to 28 cm out in front of their bodies, the lids 16 to 28 cm up (a door turning into its body would have read inward).

## The list of 2026-11-22: goods and life (phase 22: `946 goods`, `946 life`, `RD/RDHeaven22.cpp`, `884 heaven22_*`)

The user's words: "food, items and other things bought in the city of heaven should be modern in looks", and "the city of heaven should have typical ..." (the plan: typical city ambience: people on the pavements, the city's sound, billboards, neon at night).

### Modern goods

- **Twins**:
  - Every everyday item (the foods, the healing, mana and speed potions, the five repair items, the torch) has a modern twin, 40 in all (`SourceArt/heaven/goods22.json`).
  - Each twin is copied from its item, so it has the same kind, numbers, tiers and buff. Only its name, words and picture are its own: a Sandwich for Bread, a First-Aid Kit for the Medium Healing Potion, Focus Pills, an Energy Drink, Duct Tape, a Road Flare...
  - `946 goods` writes them on every map of the game, so what she buys in Heaven goes with her. The map's `HeavenGoods22` pairs each item with its twin.
- **Where they come from**:
  - Heaven's stores sell the twin in its item's place (`TownStock` through `HeavenGood22`), each shop still by its trade.
  - Heaven's tables lay modern food: a sandwich in its wedge pack, a takeaway box, crackers, a fruit cup. Each gives the twin.
  - No container, shelf, prize or other store draws a twin: `CaveItemAllowed16` refuses them, and they have no weight in any draw.
- **Their pictures**:
  - 31 pictures were painted on the InvokeAI server (`art22/goods22_art.json`, two seeds each) and chosen on the contact sheets; the trail mix and the bandage were painted again on teal.
  - The trail mix and the bandage still carry a faint teal shadow at their feet.
  - `martial_arts` has no Cheese, so it has 39 twins.

### People on the pavements

- **Where they walk**:
  - The pavements are made from the streets' runs: the open ground beside the asphalt is a walk's goal, a zebra's tiles cross the street, and the square and second rows are walked between them.
  - A pedestrian (`ARDTownsfolk::bPave22`, one of the town's own townsfolk) walks a tile path over those tiles only, to a pavement 15 to 60 m off, more often ahead of it.
  - They come and go round her: 30 by day and 8 at night, within 90 m, made 25 m and more from her.
- **The cars**: a car waits for a pedestrian on the street as it waits for her (`CarYield22`).

### The city's sound

- **The bed**: The Sound Guild's city loops by day (`Heaven.City`) and its night loops by night (`Heaven.CityNight`), heard everywhere inside Heaven's walls.
- **The crowd**: `Heaven.Crowd` near the square by day: full within 25 m, none past 90 m.
- **Now and then**:
  - a horn from a car 15 to 80 m off, every 10 to 35 s (`Heaven.Horn`, SoundBits' horns);
  - a car passing within 10 m (`Heaven.PassBy`);
  - at night, the hum of the neon within 12 m (`Heaven.Neon`).
- **Source**: `SourceArt/heaven/city22.json`, converted by `rdc_sound_prep.py` into `audio_city` (ignored).

### Billboards and neon

- **Billboards**:
  - One low building in three that is wide enough has a billboard on its roof, its face 6.4 by 3.2 m toward the street.
  - Its picture is one of seven ads painted on the InvokeAI server: a burger, a car, a cola, an energy drink, a phone, a beach, a watch. All are without lettering. The running shoes were left out: a real maker's mark was painted on all three.
  - The face is in the sign faces' emissive material. Its glow is 0.9 by day and 3 at night.
- **Neon**:
  - Over the door of every shop, the market, the hotel, the clinic and the gear shop: a frame of four tubes in the trade's colour.
  - It stands 6 cm out from the wall piece's measured outer face.
  - Its light is 0.1 by day and 1 at night, through the signal lens's material.
- **The hotel's still**: the tavern's still and kegs outside the hotel are a condenser unit and recycling bins in Heaven.
- **Switches**: `rd.Neon22`, `rd.Peds22` and `rd.CitySound22` turn each of these off for the tests.

### Measured

- **Goods** (`884 heaven22_goods -Light`, `test_h22a.json`):
  - 40 twins, none missing, weighted, without a picture or of another kind, and none drawn.
  - Heaven's store had 27 lines, 15 of them twins and none of the items that have one; the market sold a Bandage Roll for 12 gold.
  - The tables held 57 modern food pieces and no bread or cheese meshes; one table's food gave a Sandwich.
- **Pedestrians** (`heaven22_peds`, `test_h22c.json`):
  - 30 walking round her for 40 s, 2190 readings, none on the asphalt.
  - One crossed at a zebra; 9 walked new ways; no car came within 3.8 m of one.
  - 8 at night.
  - The frame rate with them, without, then with again in one place: 13.2, 14.0, 14.9.
- **Sound** (`heaven22_sound`, `test_h22b.json`):
  - The day's bed at 0.85, the crowd 0.70 at the square and 0.27 at 65 m.
  - 9 horns in 30 s (with them made frequent); the night's set at night with no crowd.
  - Recorded in the square with every other set silent: -27.6 dB with the city's sound, -41.6 without (14.0 dB).
- **Neon and billboards** (`heaven22_neon`, `test_h22d.json`):
  - 16 fronts with 64 tubes and 30 billboards; dim by day (0.1, 0.9), lit at night (1, 3).
  - At midnight, read where each is on the screen with it on and off: the hotel's front 1.13 times as bright, a billboard 2.40 times.
  - The first neon stood inside Heaven's walls (13 cm out against walls 23 cm thick) and made no difference until it was measured on the wall piece.
- **The medieval things** (`heaven19_medieval`, `test_h22b.json`): none left in Heaven, the still's stand-ins included.

### After PR #129's review

- **Leaving Heaven**:
  - The city's sound and its walkers go when another town is loaded straight from Heaven (a fast travel, the map, a respawn), as when she walks out.
  - Outside the walls the walkers there are kept within her reach and none are made.
- **The goods**:
  - The twins are sold only inside Heaven's walls (a cleared camp's trader within 2 km had sold them).
  - A recipe that asks for an item with a twin takes the twin too: 26 recipe parts on each map, 7 on `martial_arts`.
- **Pedestrians**:
  - A walker's draws move with every failed search (six searches a call at most).
  - One that fails six times in a row is taken away, so none holds the traffic on a zebra.
  - The pavements are never read while the town is still being built.
  - At night, the walkers over the night's number more than 15 m from her go.
- **Neon**: it is lit again only when what it lights has changed.
- **Sound**:
  - The sounds draw on their own stream.
  - The loops follow the sound volume, and the hum follows the menu while it plays.
  - Nothing is written to a sound asset in play.
- **Measured again** (`884 heaven22_goods,heaven22_neon,heaven22_sound,heaven22_peds -Light`, `test_h22e.json`, all four pass):
  - **Goods**: 60 m out of the gate the store's list has no twin; no recipe part asks for an item without its twin.
  - **Neon**: the frame boxed where it is on the screen: the front 1.39 times as bright at midnight with the neon on, a billboard 2.51.
  - **Sound**:
    - with every other set silent, -22.9 dB with the city's sound against -43.6 without (20.7 dB);
    - 60 m out of the gate the bed, the crowd and the walkers are 0.
  - **Pedestrians**:
    - one crossed a zebra and none stood on one 15 s;
    - 20 walked new ways;
    - 13.0 frames a second with them against 13.7 without.
- **The test leaves no trace**: the goods' test gives back the gold and takes back what she bought and ate.

## The list of 2026-11-22: the traffic (phase 23: `946 traffic`, `RD/RDHeaven23.cpp`, `884 heaven23_*`)

The user's words: "the movement of vehicles in heaven is not natural, they follow each other instead of following a set route. none of the vehicles have anyone driving them and there are never any passengers on the buses ... have each driver with a goal tree ... follow typical traffic laws, traffic lights and signs. buses in particular should have a route, and passengers that get on and off of the bus."

### The road graph

- **Lanes**:
  - Each street's run between its crossings has a lane each way, on the right, 2.2 m from the street's middle.
  - A lane starts past the last crossing's zebra.
  - It ends at its stop line 4.2 m before the next zebra (the painted line is 1.9 m; at that line a bus's turn swept over cars waiting at the other lines), or turns back at a street's end.
  - The square's and the facility's streets are left to people.
  - Heaven has 142 lanes, every crossing with lights (as phase 19 laid them: 36 of 36).
- **Turns**: a car crosses a crossing on a curve from its lane's line to the next lane's start.
- **Routes**: the shortest by length, a turn back costing more.
- **Parking bays**: the free lay-bys and lot bays (those phase 19 left without a parked car): 68.
- **Bus stops and loops**: the bus stops are the street props of that kind, 16. The two loops each go from stop to nearest stop through one half of the town, east and west.

### The drivers

- **Who drives**: every car has a driver, a townsperson seated at the front left on the Drive clip.
  - The clip was made in Blender by `town_work_clips.py`: seated as at the table, both fists round a wheel's rim at ten to two, the wheel turning 4 degrees each way.
  - Measured on the clip: the fists on the rim to 0 cm, the wrists within their limits, no arm in the body, the largest step between frames 2.6 degrees.
  - It was given by `946 traffic` to the 177 townsfolk bodies on the NPC skeleton.
- **The goal tree by the hour** (each driver's times moved up to 45 minutes either way):
  - work 7:00 to 11:30 and 13:00 to 16:30;
  - lunch 11:30 to 13:00;
  - errands 16:30 to 18:30;
  - home in the evening and at night.
  - Each goal is a building (its home, its work, a place to eat, a shop), reached at the free bay nearest the lane by its door.
  - The driver parks there 20 to 60 s (at home at night until the morning), then drives to the next.
  - It looks at its goal again every 10 s as the hour moves on.

### The laws

- **Lights**:
  - A red light stops a car at its line.
  - On amber it goes on only when it reaches the line before the amber ends; otherwise it stops when it can stop at its usual braking.
- **Stop signs**: a car makes a full stop of a second at a stop sign. Heaven has no crossing without lights, so none applies there.
- **Left turns**: a left turn yields to an oncoming car that is moving, or that stands at its line to go straight or right.
- **Entering a crossing**: a car goes into a crossing only when its whole curve is clear: of cars waiting at the other lines by their footprints and 30 cm, and of every car crossing it now, along that car's whole remaining way.
- **On the curve**: its next few metres are checked against every car's footprint.
- **Distance and speed**: it keeps 2.6 m to the car ahead, and to her and to pedestrians. It eases its speed by the room ahead, down to the crossing's speed before the line.
- **Parking**: a car turning into or out of its bay is still in its lane.

### The buses

- **Loops**: the two buses drive their loops and stop at each stop for 6 s.
- **Getting off**: a third of their passengers get off, at least one, and walk away as pedestrians.
- **Getting on**: the people waiting there get on, up to six aboard.
- **Waiting and riding**:
  - Now and then someone comes to wait at a stop within 150 m of her, up to three a stop, none at night.
  - Those aboard sit in the bus's seats on the seated talk clip.

### By distance

- **Collision**: a car collides only within 30 m of her.
- **Drawing**: its driver and riders are drawn within 60 m and the car within 200 m.
- **Far cars**: a car beyond 150 m moves four times a second.
- **Switch**: `rd.Traffic23 0` holds them all still (tests).

### Measured

All five steps pass in one run: `884 heaven23_roads,heaven23_laws,heaven23_buses,heaven23_goals,heaven23_distance -Light`, `test_h23s.json`.

- **Roads**:
  - 142 lanes, 68 free bays, 16 bus stops, 2 loops.
  - 40 cars and 2 buses, each with its driver seated inside its footprint on its left.
  - Pictures of a driver at the wheel and of a street.
- **Laws** (120 s at 9:00):
  - Lights: no car crossed its line on red; 35 cars were read standing at a red line.
  - Gaps:
    - the least gap between two footprints anywhere was 55 cm (a bus passing a parked car);
    - between moving cars 1.17 m;
    - in a lane bumper to bumper 2.27 m.
  - Speed: one change over 16 m/s² in a quarter second (an amber stop); none from 10.7 to 6.5 m/s onto a curve, as there had been before the cars eased to the crossing's speed.
  - Routes: the median car drove six lanes; 21 parked at their goals.
- **Buses** (240 s):
  - Each stopped at the stops of its loop in turn: 12, 5, 11, 10, 1 and 8, 6, 2, 3.
  - 21 got on and 14 got off; up to three waited at a stop; 12 were seen seated.
- **Goals**:
  - At 9:00, 38 of 38 drove to work; at 12:00, 34 of 38 to lunch; at 21:00, 38 of 38 home.
  - 8 parked at lunch in the step's minutes.
- **Distance**:
  - Every car drawn and colliding as its distance from her says.
  - The frame rate driving, held still and driving again in one place: 22.7, 23.3, 22.4.
- **What could not be measured**: whether it looks natural. The rules were measured; the pictures are in the step's record.
- **How it got there**, the traffic failing its first runs:
  - The streets were not planned when the traffic was made (0 lanes): it is made once the town is built.
  - Lane by lane, 8 cars came of 142 lanes: one every 90 m over all of them now.
  - A gap measured along the line between two middles read a bus beside a parked car as 2.4 m "into" it: footprints by separating axes now.
  - Cars held each other in knots: a car going straight behind the car waiting across the crossing; two left turns waiting for each other; a bus's turn sweeping over cars at their lines; a car rolling into a turning bus; two cars turning across each other entering together.

### After PR #130's review

- **Lights**: a car on a green or amber that reaches its line before the red, at no more than the crossing's speed, is committed and goes. A car not committed stops 40 cm before its line. A car whose front is already past its line is never stopped there. A red run is counted at the line itself.
- **Crossings**: a car goes into a crossing only when all of it fits in the next lane beyond.
- **Goals**: a car whose way to its goal was lost, or that has no bay, looks again at its next look. At a lane's end it takes the next lane that leads to its goal.
- **Drivers and riders**: they are drawn by their own rule again when their car comes back into view (empty seats are never shown). They go with their car when it is made again.
- **Bays**: a car turning into or out of a bay waits for her and for pedestrians.
- **After a restart**: the streets' runs and parking are the static build's, kept.
- **Bus stops**: only the stops a bus calls at get people waiting. Those off the bus walk away only within her reach.
- **Far away**: the traffic stands still while she is far beyond the shield.
- **Measured again** (all five steps pass: `884 heaven23_roads,heaven23_laws,heaven23_buses,heaven23_goals,heaven23_distance -Light`, `test_h23x.json`):
  - **Laws**:
    - no red run, and no car stopped over its line by the light (one stood over it held by the queue ahead after going in on green);
    - the least gap between footprints anywhere was 66 cm, in a lane 2.12 m;
    - no change of speed over 16 m/s² in a quarter second;
    - every car drove three lanes or more.
  - **Buses**: their loops, 12 got on and 11 got off, and no rider was seen in a bus carrying nobody.
  - **Distance**: drivers drawn only within 60 m.
  - **Pictures**: a bus at its stop, from behind it along its lane.

## The list of 2026-11-22: the skyscrapers' level (phase 24: `948`, `RD/RDTower24.cpp`, `884 tower24_*`)

The user's words: "the skyscrapers and very tall office buildings can have the front door or entrances transport them to a new level that holds only the skyscraper's floors ... office furniture and rooms that look like an office, as well as typical rooms that are in a modern building, like bathrooms, offices, cubicles, datacenter rooms, equipment closets, a cafeteria ... if the player looks out the window, she should see the layout of the city, but not be able to interact with it ... procedurally generated."

### The way in and out

- **The door**: F at a tower's door in Heaven (a tower has 5 to 11 storeys; the offices three to five; only towers have the door) reads "enter <name> Tower (<n> floors)". The name comes from the tower's seed; its floors are the lobby and the floors drawn over it in the city (5 to 11).
- **The trip**: as into a dungeon (`DescendToCatacombs`): her state carried, the autosave, the way back kept 4.5 m before the door.
- **The level**: `heaven_tower` is a Save As copy of the castle with `bTower24`: no sets of rooms, no monsters, no map. The tower is built at play's start from the seed the game instance carries (`TowerSeed24`, `TowerFloors24`, `TowerName24`); played from the editor, from `TowerDefaultSeed24`.
- **The way back**: the lobby's glass doors. F reads "leave <name> for the street" and puts her back in Heaven before the tower's door.

### The tower

- **Its plan, every floor**: a grid of 14 x 14 cells of 1.5 m (the tower's 21 m square in the city), storeys of 3.5 m.
  - The core in the middle (6 m square): a stair and two lift shafts.
  - A corridor ring round the core.
  - Four bands of rooms along the windows, split by the floor's own stream; each room has a doorway onto the corridor.
- **Its floors**:
  - The lobby: a reception desk, two seating groups by the front windows, planters, palms, a water dispenser; a bathroom, a second bathroom and a closet in its east band.
  - A cafeteria floor and a data centre floor (by the seed, for towers of more than three and four floors).
  - The executive floor at the top: a boardroom across its north band, executive offices.
  - The other floors: offices, a cubicle farm (three floors in five), meeting rooms.
  - Every floor has a bathroom and an equipment closet.
- **Its rooms' furniture** (`SourceArt/heaven_tower/tower24.json`: the office, data centre and bathroom packs' meshes, each turned front to +X by a picture of it from +X and +Y):
  - offices: a desk and chair facing the door, a screen and keyboard, shelving and drawers against the walls, a cork board, a plant;
  - cubicle farms: pods of 3 m with partitions, a desk, a chair, a screen and a computer each, printers;
  - meeting rooms and the boardroom: a table along the room, chairs round it, a whiteboard on a solid wall; glass toward the corridor;
  - bathrooms: toilets in stalls, sinks, a towel dispenser, a bin, tiled walls and floor;
  - closets: storage shelving, a cleaning cart or a generator, a mop, a cabinet;
  - the cafeteria: kitchen units with a sink, a fridge, a water dispenser, tables with chairs;
  - the data centre: two rows of server racks facing a cold aisle, cooling units at the ends.
- **Walls, floors, glass**: the engine's cube stretched over each wall, slab and pane, in the office packs' materials, drawn through one instanced component per mesh and material (47 for 5 floors: 4,269 boxes and 784 pieces).
- **The stair**: a switchback of two flights of ten steps (17.5 cm by 30 cm) a storey, a half landing between them; the steps are thin treads, so the flight above leaves 3 m of head room.
- **The lifts**:
  - Two, at the core's east face: one stops at every floor, the express runs between the lobby and the top.
  - F on the platform rides to the next stop (the top's next is the lobby); F at a landing calls it; while it is elsewhere a gate keeps her out of the shaft.
- **Lights**: 28 point lights moved to the rooms and corridor of the floor she is on, and a ceiling light on every other cell of every floor.

### The city from the windows

- **The pictures**: as she goes in, the city is captured from the tower's middle at three heights (the level's own eye on the floors at 0.12, 0.5 and 0.88 of its floors), at the hour she enters, in cube pictures of 768 (HDR scene colour), the clouds hidden.
  - The tower's own pieces are moved out of the town's instanced components for the capture and put back; its other components and the people in it are hidden from it.
  - Each picture is taken twice: the first of a capture can draw instances where they stood a moment before.
  - The game instance keeps them.
- **In the level**: a sphere 80 m round her floor draws the picture of the nearest height, by the view's way. It is turned by the tower's turn, so the street before the lobby's doors is the street before the tower's door in Heaven.
  - The castle's height fog is turned off inside the tower, and so are bloom and lens flare: the picture's sky, as bright as a real sky, bloomed over the windows.
- **Not reached**: the city is a picture: nothing in it can be walked to or touched.

### Measured

On the tallest tower, Zenith Tower (11 floors): `884 tower24_enter,tower24_floors,tower24_stairs,tower24_lifts,tower24_window,tower24_exit -Light`, `test_t24i.json`; the lifts again in `test_t24j.json`, the windows in `test_t24k.json`.

- **Enter**:
  - F named "Zenith Tower (11 floors)".
  - The level opened with its seed, name and floors, no monsters, and none of the table's pieces missing: 9,258 boxes and 1,788 pieces in 47 instanced components.
  - She stood in the lobby.
  - The three pictures took 63 ms to capture together. Their 18 faces read back with light in each.
- **Floors**: 11 floors, 143 rooms:
  - 1 lobby, 12 bathrooms, 11 closets, 54 offices, 3 cubicle farms, 12 meeting rooms;
  - 1 cafeteria, 2 data centre rooms, 6 executive offices and 1 boardroom.

  Every floor has a bathroom and a closet, and no room is empty. There is a picture of each kind from its doorway.
- **Stairs**: she walked (her own movement) every flight from the lobby to the top floor: the landing, the half landing, across it, the next landing. On each point she stood within 45 cm, 84.6 cm over it (her capsule's half height).
- **Lifts**:
  - The local lift rode floor by floor to floor 10 and back to the lobby, her height 84.6 cm over each floor. The express rode from the lobby to floor 10 and back.
  - From floor 2's landing, the lift's gate held her 2.1 m from the shaft's middle while the lift was in the lobby. F called it, and she walked onto it.
  - Before the express's own door in the lobby, F named the express and called it down from the top (not the local lift, whose door is 1.5 m away).
- **Frame rate**: 62 frames a second in the lobby, 54 at the windows of floor 5 (the editor's play, 1280 x 720).
- **Way back**: F at the lobby's doors named the street. She stood in Heaven 4.5 m from the tower's door.
- **The windows against the city** (`blender_numpy/t24_view_check.py`, `test_t24k_views.json`):
  - What was compared: the city's picture in the tower, the tower hidden, from the floor's middle each way, against Heaven itself. Heaven was pictured from the capture's point with the tower taken out, at the pictures' hour.
  - Correlations of grey levels at 64 x 64: north 0.996, east 0.986, south 0.992, west 0.994, up 0.847, down 0.999. Two different ways: 0.21.
  - How it got there: the first pictures had a pale veil over near buildings in four ways (0.26 to 0.45). It was the volumetric clouds, drawn in their render-target mode without depth in a cube capture. They are hidden while the pictures are taken, so the windows' sky has no clouds.
- **What could not be measured**: whether the rooms read as an office to a person (pictures are in the record).

### After PR #131's review

- **F at a tower's door**: it yields to a nearer door, container or person, but not to the tower's own door leaf.
- **The lifts' doors**: F takes the nearest door's lift (the two doors are 1.5 m apart).
- **The pictures**:
  - They are taken at the level's own eye height for their floor.
  - The clouds are hidden while they are taken.
  - Their memory is let go once she leaves the tower; a new game or a load forgets the tower (a load in the tower builds it from its default seed).
- **The save**: one dungeon key for all towers ("tower").
- **The lights**: the corridor's first, none inside the core, 7.5 m reach.
- **The platform**: 2.6 m, so it fits the shaft.
- **The lobby**: the space under the stair is filled.
- **Music**: no castle music in the offices.
- **The tests**:
  - They take the tallest tower.
  - They read back the pictures' faces (a blank cube fails).
  - They call the express from its own door.
  - They compare the windows at the pictures' hour.

## The list of 2026-11-22: the fortress's defenders (phase 25: `947 monsters`, `RD/RDFortress25.cpp`, `868 fortress25 -lv heaven_fortress`)

The user's words: "vary the Heaven dungeon with soldier variants, medics, differently colored/designed drones and differently colored/designed mechs from the Dystopia and Sci-fi packs. also use aliens and monsters from the Aliens Warrior Pack."

### The kinds

Twenty-four kinds beside 909's five, from `SourceArt/heaven_fortress/defenders25.json` (29 in all, by the fortress's tiers):

| Tier | Kinds |
|---|---|
| 1 | Kratos Defender, Kratos Defender (grey), Kratos Sentry Drone, Kratos Medic |
| 2 | Facility Guard (red), Facility Guard (blue), Grenadier Drone, Grenadier Drone (olive), Kratos Field Medic |
| 3 | Kratos Operative (black), Kratos Flame Trooper, Kratos Medic (masked), Alien Warrior |
| 4 | Kratos Heavy Gunner, Kratos Combat Mech, Alien Brute, Alien Stalker, Bomber Drone, Kratos Chief Medic |
| 5 | Kratos Siege Mech (the mech's second colourway, 1.6 times), Alien Sniper, Alien Warlord, Alien Hunter, Alien Exterminator |

- **Where they come from**: the Sci-Fi Characters Pack Vol 2's defender, guard and operative on its 43 clips; the Dystopia pack's flame trooper, gunner and mech on the mech pack's clips; its four medics on Vol 2's; Military_Pack's gun drone and Military_Drone's quadcopters on their own clips; Aliens_Warrior_Pack's fifth warrior on its own clips and the brute, stalker and sniper on its clips (the skeletons made compatible); the Creatures_Pack's Alien and Exterminator.
- **Colours and designs**: a kind's variant is its pack's numbered colour set, slot by slot (`M_X_1` to `M_X_n`, `M_X` to `M_X_Set_0n`; `FRDMonsterDef::Materials`). None of the packs has material instances: their sets are whole materials. The mech's crimson set is its Set_02.
- **Medics heal their side** (`FRDMonsterDef::bHeals`): in a fight a medic stops for the most hurt of its side within 10 to 13 m (with a sight line, missing 15 % of its hit points or more), heals it 30 to 40 % of its hit points with a green glow, then waits 5 to 6 s. No pack has a healing clip: the medics' heal is the defenders' reload. The first medic fights with blows only, the others shoot too.
- **Drones fly**: the gun drone and the quadcopters (2.5 times the pack's size, 13 cm tall otherwise) fly 1.5 to 2 m up; the quadcopters' own clips carry them up, so they are lowered by their mesh and dropped onto the floor when they die (`FRDMonsterDef::DeathDrop`). The quadcopters have no hit or death clip: they shudder in their idle and fall.
- **On every map**: `910` copies them with the fortress's own kinds to every map (weight 0 there; made again from the fortress's at every run) and gives them their wild band, tiers 26 to 30; the castle's kinds' weights in the fortress are cut so the defenders are two in three of each tier. `947 monsters` runs after `909` (909 leaves them out of its weights).
- **909's kinds' feet** are corrected by their measured bottoms (the Operative stood 9 cm into the floor, the Commander 9 cm and the tank 19 cm over it).

### Measured

`868 fortress25 -lv heaven_fortress` (`test_f25l.json` in `SourceArt/mistward`):

- **All 29 kinds**: spawned in rows of six (pictured), each one's bones moving in its clip.
  - Each variant's colour set drawn on its mesh, slot by slot.
  - The walkers' drawn bottoms are within 8 cm of the floor (an idle's sway moves them some 6 cm from run to run).
  - The flyers fly 1.5 to 2 m up.
- **Each alone**: a shooter shot her at least once from 7 m, and a fighter struck her at least once from 1.2 m. Each one:
  - lost hit points to a blow of a fifth of them;
  - when killed, was dead, its death clip moving its body (all but the quadcopters, which have none);
  - if a drone, lay on the floor when dead.
- **Medics**: each of the four, in a fight with her, healed a trooper at half its hit points by exactly its share (the trooper's 30 to 40 %), 1.5 to 5.7 s into the fight.
- **What could not be measured**: how the kinds read to a player in a fight, and their voices.
  - The packs have no sound sets of the drones', aliens' or creatures' own on this map: they speak with the Horned set as 909's do.
  - Several soldiers' rifles are separate meshes on other skeletons and are not in their hands.

### After PR #132's review

- **A heal cut short** (a flinch, a stun, a curse) no longer turns the medic's next shot into a heal.
- **Curse of Silence** breaks off a heal under way.
- **Who is healed**:
  - A medic heals its side before anything else it would do in a fight (in reach of her it struck and never healed).
  - It heals no boss or elite, never another medic's patient, and faces its patient.
  - A heal is at most twice the medic's own share's worth.
- **A dead drone** reaches the floor before its body is frozen.
- **A kind's colour set** is looked for in its material's own folder first; each swap is printed.
- **On the other maps**: `910` makes the fortress's kinds again there at every run; `869` gives the colour sets' materials the skeletal-mesh usage (brokenspire's and the caves' too).

## The list of 2026-11-22: the fortress's tiers 1 and 2 an office building (phase 26: `947 building`, `868 fortress26 -lv heaven_fortress`)

The user's words: "the heaven dungeon's assets should be taken from any modern city building pack, looking like the inside of a modern building for the first two levels ... also use props and buildings from the sci-fi city packs for Tiers 1-2."

- **The theme**: tiers 1 and 2 are drawn in the `Office` theme (`TierThemes`); tiers 3 and 4 stay the steel facility and 5 the mixed until phase 27. A theme takes `<Theme>.<piece>` for any piece the castle names, so every wall, floor, ceiling, piece of furniture and prop of those tiers is the office's.
- **The shell** (boxes merged in Heaven's and Office_Environment's materials):
  - walls of white plaster over a wood or plaster dado, with a steel skirting and white pilasters and cornice;
  - terrazzo, wood and grey stone floors;
  - white ceilings with a light panel in each tile;
  - doorways of plaster with a steel frame, and glass doors in steel frames on the castle's hinges;
  - white columns, daises and grey carpets, each in the box the castle's piece took.
- **The furniture**: Heaven's modern pieces under the castle's names (brokenspire's, copied as text): desks, chairs, tables, beds, bookshelves, shelf racks, desk lamps for candles, ceiling lights for chandeliers, the media wall for the hearth, the cooker for the cauldron and tripod, the gear shop's bench, vice and bin for the forge, anvil and quench tub, the fridge, filing cabinet, tool chest, bin, safe and locker for the containers, with their words.
  - The castle's other pieces as an office's: the brazier and pedestal as planters, the altar a desk, the thrones executive chairs, the stool a chair, the tool board a cork board, the banner and painting a picture, the trunk Heaven's chest (its word Heaven's), the pew a bench, the shrine a water dispenser on a white plinth (its glow and prayer kept).
  - The cells, gratings and the tiers' seals: steel frames round glass in the castle pieces' boxes, the cell's door a glass leaf on the castle's hinge.
  - Left out: the gibbets, cages, chains, shackles, bones, hay, firewood, debris, tombs, crystals, loose books and wall weapons.
  - Not themed: the traps' plates and chains and the weapons she finds, the game's own things in every theme.
- **The things by the walls**: the fortress's machines' places hold office things from the tower's table: printers, water dispensers, shelving, planters, drawers and storage shelving.
- **Modern in the game's rules too**: the Office theme is modern as Heaven's is (`IsModernTheme26`): no fires in torches, candles, braziers or hearths, white lamps, upright locker doors, the containers' words.

### Measured

`868 fortress26 -lv heaven_fortress` (`test_f26e.json` in `SourceArt/mistward`):

- **Tier 1** (the first hall's set): 8102 instances of the office's own meshes, none of the facility's, 1237 of Heaven's furniture, 227 office things by the walls.
- **Tier 2** (a set generated once the first was cleared): 7839 office pieces, none of the facility's, 1380 of Heaven's furniture, 186 office things.
- **No castle mesh left**: every visible mesh component of both sets (doors and containers too) against the castle's own pieces' meshes (the traps' and weapons' left out): none.
- **Pictures**: the first hall, and three rooms of the tier-2 set.
- **What could not be measured**: whether it reads as a modern building to a player. The pictures show the white walls and ceilings with their panels, glass doors, desks and shelves, and the barracks' beds.

## The list of 2026-11-22: the fortress's tiers 3 to 5 an open alien world (phase 27: `947 study27,world`, `RD/RDAlien27.cpp`, `868 fortress27 -lv heaven_fortress`)

The user's words: "eventually opening up into a wider open world that uses the Alien Planet, using its procedural content generation graphs to generate areas that can be explored by the player for Tiers 3-5".

- **The pack's graphs and the game's sets**: the Alien Planet's PCG graphs (`PCG_Main` and its subgraphs) read a landscape (Get Landscape Data, the surface sampler, its projections) and splines; the game's sets are tiles of instanced floors with no landscape, and running PCG in a packaged game would need its plugin, its graphs cooked and a ground they can sample. The plan's spike chose the third of its ways: the pack's baked point data placed by the game. Those are the level instances its graphs copy (`LI_*`: flowers, ice crystals, moss, mushrooms, plants, roots, pebbles, spike formations, trees). `947 study27` reads each one's mesh instances into `SourceArt/heaven_fortress/alien27.json` (58 clusters, 709 parts), and the game lays them itself, as the caves lay the Hyper kit's dressing.
- **The sets are open**: tiers 3 to 5 are drawn in the `Alien` theme, which the generator's `OpenThemes27` names open. A set keeps its plan of rooms and hallways and its tiles (so monsters, maps, progress and saves are unchanged), but:
  - it has no walls, ceilings, doorways, columns, torches, hung things or room lights, and no doors but a vault's and an arena's (a force field on the castle's hinges: the vault's key and the arena's bars are the doors'); the other doorways' edges stay, with no door, so monsters and paths cross them;
  - every tile is the pack's ground (`MI_Ground01`, triplanar);
  - where the plan has no tile, a ridge of the pack's rocks stands, and next to a walked tile an invisible blocker two rooms high keeps her (and the monsters' sight) out;
  - the clearings and paths are dressed with the clusters: plants and pebbles to walk through, and spike formations and trees that block the tiles they stand on (a tree its trunk's), never a lane's;
  - the castle's furniture is the steel facility's where it has one, else the office's modern pieces (an outpost's camp); the crystals are the pack's ice crystals, the hall's pillars spike rocks of their height, and the tombs, bones, candles, cages and pews are left out.
- **Seals**: a shut tier is sealed across the path by a force wall (a see-through cyan sheet, brighter at its edges: `M_Alien27_Force`) and its blocker, not a grating.
- **The sky**: the sun, sky atmosphere and sky light (components of the generator) come up over 1.5 s as she walks into an open set, and the level's own height fog eases from the castle's haze to the alien air (0.035, violet); all go back as she walks into the office.
- **Seals' backs**: behind each force wall, past the border where the next set is not yet made, a few of the ridges' rocks (taken down with the seal).
- **The blockers** stop her and the monsters' sight, not the camera's boom.
- **No draw from the plan's stream**: each solid tile, clearing and path has a stream of its own (a hash of the set's seed and its place).

### Measured

`868 fortress27 -lv heaven_fortress` (`test_f27h.json` in `SourceArt/mistward`): with tier 3 open and tier 4 shut, the tier-3 set had 3 force walls, and pushed at two of them for 3 s from 3.5 m she stopped 78, 78 cm short of the border; then a set of each tier, generated:

| Tier | Ground tiles | Blockers | Ridge rocks | Pack instances | Blocking clusters' tiles blocked | Their parts placed | Walked | Frames a second |
|---|---|---|---|---|---|---|---|---|
| 3 | 4858 | 1734 | 5430 | 15353 | 64 of 64 | 100 % | 9.7 m | 26.5 |
| 4 | 4679 | 1804 | 5509 | 16481 | 68 of 68 | 100 % | 10.8 m | 26.1 |
| 5 | 4621 | 1815 | 5478 | 16070 | 70 of 70 | 100 % | 11.0 m | 25.0 |

- **No shell**: none of any theme's wall, ceiling, doorway or column meshes in the three sets, and no castle mesh left (traps' and weapons' aside).
- **The sky and the fog**: the sky 1.0 in each open set after 2.5 s, 0.0 back in the office's first hall; the level's fog 0.035 outside, 0.02 inside.
- **The walks**: from a clearing's middle each of four ways for 1.5 s (the farthest in the table), her feet never more than 2 cm under where she began; then each of four ways for 6 s, to the clearing's edge: every one ended on walked ground (or across the border into the next set), never on a ridge.
- **A monster across a doorway**: a Soldier in a tier-4 clearing came at her across its doorway into the path, from 16.6 m to 2.9 m.
- **Pictures**: one from each tier's first clearing.
- **The packaged game**: `package_mistward.ps1`'s `fortress_open` run goes down into the fortress and opens tier 3 round her on a free tile (`-RDOpen27`); its mark is written once the sky is up.
- **What could not be measured**: whether the world reads as alien to a player; the pictures show rock spires, white ice formations and dead trees under a violet sky over brown ground.

## The list of 2026-12-01, its first PR: the minimap's pictograms and the cemetery's gate

- "in heaven, the city mini-map still displays the archaic map symbols. use the more modern ones for the mini-map only in that city": the minimap's buildings take Heaven's pictograms (`HeavenMapSymbol16`, as the big map and the papyrus map do) and its quest board `hvmap_board`, in Heaven only (`RDTownHUD.cpp`'s `DrawTownMinimap`). Measured (`884 minimap21`, test_l21c): stood 12 m from four trades in Heaven, 3 to 5 buildings drawn with the pictograms and none with the old pictures; in Brokenspire 1 to 3 with the old ones, none with Heaven's. The teleport circle keeps its rune picture (Heaven has a circle too, and no modern picture for it).
- "there is no collision layer for the cemetary gates in heaven": the cemetery's gate is a gate on a hinge, shut and solid, opened with F, in every town (`docs/levels/brokenspire.md`).

## The list of 2026-12-01, its third PR: Heaven's looks and lifts (`954 heaven`, `RD/RDHeaven20.cpp`, `RD/RDTower24.cpp`, `RD/RDList21h.cpp`)

The user's items: "the lifts in heaven don't look like real elevators. there should be double doors that slide open and a way to go either up or down", "some of the surfaces in heaven shimmer", "the floor of the lift in the homes shimmers", "in heaven, some of the NPC body parts stick out of the vehicles (heads, feet, etc). scale the vehicles large enough so that the biggest NPCs can fit into them", "the express lift in the towers: if it isn't already at the floor you're on, there's no way to call it".

- **Doors**: every landing of a home's lift core and of the towers' lifts has two steel leaves (`Heaven.LiftDoor21`, the tower's own cube in its metal) and a header over them; they slide apart while the car stands at that floor and shut when it is sent elsewhere: the car leaves only once every door is shut (the first run's left with the street's at 65 %).
- **Up or down**: on the car F opens the lift's floor panel (the town's panel: keys, mouse and pad), its floors top to bottom, the one she is on marked; a floor chosen, the doors shut and the car goes there. The towers' local lift and express alike; the express stops at every floor now and comes to the floor it is called from (its call point at its doors on every floor).
- **Shimmer**: the faces that shared a plane are taken apart: the lift's platform drawn 1.5 cm over the street floor, the stair's nosing a piece of its own (`Heaven.Stair21`) on each step's front 5 cm only and 0.5 cm proud, the skyscrapers' odd middle storeys 2 cm wider each way, the tower level's tiled and glass wall boxes 0.6 cm thinner. Measured by `CaptureFlicker21` (two base-colour pictures 0.5 cm apart: a patch that changes between them is two faces fighting).
- **Cars that fit their people**: the seated drivers' and riders' head bones measured in play 151 to 164 cm over the road (884 cars21, test_h21a; the first guess, 146, left heads through four roofs); each car's roof over the seat measured on its own triangles; a fit by the car alone wanted x1.4 to x1.5 (6.5 m long, 3.1 m wide), so each car grows to x1.25 at most, and no longer than a bay (580 cm) where its people then keep 0.72 of their size or more, the seated bodies taking the rest of the fit (`CarBodyScale21`); a car longer than a bay takes none; the bus keeps its size and seat height; sizes read through the piece's Adjust (read in the mesh's axes the first run turned every car's size a quarter: the bus became a car and was laid in a bay). The scales and measures in `SourceArt/heaven/cars21.json`. Run `954 heaven` after `908`, which makes the cars again at their first size.

### Measured

- `884 shimmer21` (`test_h21k.json`): the two-picture probe's changed share where faces had fought: the lift's platform 0.00072, a stair 0.00037, a skyscraper's middle 0.00016, against a plain square's 0.00002 (the probe's own noise). PR #173's review asked the probe to show it sees the fault: the platform laid at its old height (`rd.Shimmer21 0`) read 0.00075, no different, for a fight that holds still swaps nothing between two pictures; one picture shows it, the street's white floor through the grey platform in sawtoothed wedges. That comb is counted (single pixels unlike both neighbours on a row or column, those two alike): 514 pixels at the old height, 0 fixed. The pictures show the nosing a strip on the step's front. (The pictures' alpha is 0: a viewer shows them white; read their colour.)
- `884 lift21`: a home's lift at the street, its doors there open (gap 258 cm), every other floor's shut; on its car F's prompt "choose a floor", F opens the panel (the roof, floors 4 to 1, the street marked); sent to the roof its doors stayed shut the whole way (the most open any landing's were while it moved: 0.0; the first run's 0.65), at the roof the street's shut, back down from there. `heaven20_lift`: every floor ridden by the panel, her height over each floor 86 cm.
- `884 tower21`: the express called from floor 2 ("call the express lift", F: "lift called") came to floor 2 and opened there (gap 116 cm); its panel the top, floor 2 marked and the lobby; sent to floor 10. `tower24_lifts`: the local lift ridden floor by floor to floor 10 and back by its panel (her height over each floor 84.5 to 84.6 cm), the express to its ends, called from the lobby.
- `884 cars21` (`test_h21k.json`): 40 seated drivers and riders, none with its head out of its car's roof or its feet under its floor; in the cars the highest head bone 162 cm over the road, the bus's 208 under its roof at 285. The cars x1.14 to x1.25 and no longer than a bay, their seated bodies x0.74 to x0.79, the bus x1 (`cars21.json`: each car's roof over the seat and its floor traced on the car alone, PR #173's review). `heaven19_parking` (`test_h21j.json`): 246 cars parked in 324 bays, none overlapping, the longest 5.29 m, no moving car into a parked one's footprint; `heaven23_buses`: two buses on their loops, 9 boarded, 6 got off, nobody seen in an empty bus; `heaven20_restart`: 71 lifts, each with its platform at the street after a restart, its gates shut, ridden to floor 1 by the panel.
- `884 heaven23_laws` (`test_h21i.json`): with the bigger cars it first counted 2 cars through a red in each of two runs (0 in its last run before them, `test_h23x`). Logged as they happened, both were cars 6.1 m long creeping in a queue at 1.7 m/s whose stop point was already 23 and 28 cm behind them when the light turned; the rule stopped a car dead only 30 cm past it, so they rolled over the line. Held for a red, a car past its stop point with its front short of the line stops there now: 0 red runs, 37 cars waited at reds, no one over the line, the least gap between two cars 117 cm. Run a second time in the same session it read 0 red runs again but failed its "half the cars drove through three lanes" (19 of 40): by then 21 had reached their goals and parked. After PR #173's review (`test_h21j.json`): 0 red runs, 32 cars waited at reds, none over the line, the least gap between two cars 109 cm, 31 of 40 cars through three lanes or more.

## The list of 2026-12-01: the windows with DLSS Ultra Performance (PR 5: `954 glass`, `RD/RDUpscaler31.cpp`, `RDTownPlan.cpp`, `884 glass21`)

The user's item: "when the DLSS Ultra Performance Upscaler (draws 33%) is active, change to Immersive Interiors, make the glass windows of heaven see-through, except for the towers and the building with the dungeon entrance, and remove all window coverings from all other cities"; their choice: all of it only while Ultra Performance is the upscaler.

- **Immersive while Ultra Performance draws**: `Closed17()` reads Immersive whatever the Structures line says while DLSS Ultra Performance is the upscaler (`UpWindows21`, `rd.UpWindows21 0` the rule off); the Options page's note under Structures says so. Choosing Ultra Performance, or leaving it, builds a town built the other way again where she stands, as the Structures line does.
- **Heaven's glass see-through**: a see-through copy of each of Heaven's six window pieces (`<piece>.See21`, `954 glass`: the same boxes as `908`'s, the pane 1 cm thin in `M_HV_GlassClear21`, a translucent glass lit per pixel as a surface, 14 % opaque, faintly tinted) laid in Heaven's homes, offices and shops while the rule holds; never on a skyscraper (they lead to the tower level) nor on Kratos Aurorim Research (over the fortress's door).
- **No window covered in the other cities**: the boarded homes' window planks and their colliders are not laid (their doors stay planked); Closed Structures' boards do not apply, the town being Immersive.

### Measured

- `884 glass21` (`test_g21b.json`): Closed Structures and TSR: Heaven closed, 2,239 opaque windows, none see-through. Ultra Performance chosen: Heaven built again Immersive, 2,129 see-through windows laid (2,132 instances), none on a skyscraper or the research facility, 111 opaque windows left (theirs); the rule switched off: closed again, none see-through. Brokenspire under Ultra Performance: its 33 boarded homes with no window plank (254 planks under TSR). The frame rate in Heaven's square in the editor's play window: 26.2 with the clear glass, 26.8 with the opaque glass in Closed Structures, 26.7 clear again (the package's measure is PR 10's). The picture from a home's street (`bs_g21b_glass21_home_clear`) shows its rooms, their ceiling lights and walls through the ground and upper windows. After PR #175's review (`test_g21c.json`): the rule holds only where DLSS draws (a card without it draws Ultra Performance's choice with TSR, and the towns are as with TSR); choosing the upscaler rebuilds the town without rewriting the Structures option, and an explicit `-RDStructures=` of the session wins over the rule; a boarded home's bare windows count as windows for the interiors; a saved town built without the rule is built again under it; through the clear glass a window seen shows its building's inside from 150 m in Heaven (`rd.UpSeeM21`; 45 m elsewhere): from the square 31 buildings' insides shown against 6 at 45 m, 13.8 frames a second against 14.6 read in the same moments (the town settling after its rebuild; 27.5 a minute later).

## The list of 2026-12-03b: floor plans, surfaces, shimmer, vendors and the keepers' nights

The user's list of 2026-12-03 (the second, `docs/improvements23.txt`, its plan `docs/improvements23_plan.md`), PRs 4 to 11 as they reach Heaven. The reference plans are drawings in `I:\game assets\3d unity samples\` (read only): a small hotel, two office floors, a house, a clinic, a bank, a small market, an apartment building and its unit, a repair shop and a barracks.

### Shimmer (PR 5: `960 shimmer`, `RD/RDList23e.cpp`)

"in heaven, the asphalt shines and shimmers", "many textures on the outside of buildings in heaven shimmer or move back and forth". Each suspect is behind a switch, so one session measures it on and off:
- **The textures' coordinate** (`rd.HvOrigin23`): `M_HV_Surface22` laid its textures by the absolute world position, and Heaven stands about 110 km out, where a float steps about 1 cm. The material now takes the position less `MPC_HV23`'s Origin, which the game sets from the modern section's place rounded to 156 m (a multiple of every tile size of `heaven_kit.py`'s surfaces: the pattern is the same with it or without it).
- **The asphalt** (`rd.HvAsphalt23`): its normal copied with plain mips (`T_HV_AsphaltN23`; the pack's is sharpened), its roughness floored at 0.75, its specular 0.25 and its normal's strength 0.5; `MI_HV_Asphalt23Old` is the asphalt as it was, put on at once with the switch at 0.
- **The ground under the streets** (`rd.HvGround23`, a town built after it changes): the town's drawn ground, with its cobbles' bumps up to 2.5 cm, ran on under the asphalt (2 cm) and paving (3 cm); it is sunk there as under a floor, and the road markings stand 0.5 cm clear of the asphalt.
- **The texture pool** (`rd.HvPool23`, `rd.HvPoolMB23`): Heaven asked 1347 MB of the 1000 MB streaming pool, up to 1993 (the engine's "pool exhausted" over the first run's pictures): mips dropped and loaded again as the view turns read as textures moving. While a town's section stands the pool is raised to 2400 MB (`rd.HvPoolMB23`; Heaven asked up to 2216, Ashenreach was 209 MB short and Brokenspire 84 in round e23), put back as it was when the section goes or play ends. It costs video memory in every town.
- **The measure** (`StartPan23`): a camera of its own turned 0.1 degree a frame (2 degrees a second at 20 frames: turned by real time, a slow frame swept further and the measure read the sweep), the game's own frames read back (TSR's output), each frame aligned on the next to a quarter pixel, and what changes in the fine detail read against how much fine detail there is ("sparkle"), its fast part (`sparkle_hf`: each frame's fine detail against its two neighbours'), and the pixels that blink ("blink").

### Floor plans (PR 6: `959 pieces`, `RD/RDList23f.cpp`, `RD/RDPlanBuilder23.h`, `RDTower24.cpp`)

"hotel layouts are unnatural ... office layouts ... suburban house layouts ... clinics ... banks ... markets ... apartment layouts ... the gear shop ... the barracks": every town building was one room the size of its footprint.
- **Rooms on the town's tiles**: a Heaven building of a kind with a plan is laid as several rooms on the town's 300 cm tiles with `AddRoomRect` and `AddEdge`, as the castle's and the cathedral's, so the town's paths, the doors F opens, the interiors' hide, Closed Structures, the far lift, the windows and the hush keep working. A plan is a list of rooms in its own frame (along the building's depth from its back wall, across from the side the stair core takes), the open room (the circulation) under the others; `FRDPlanBuilder23` lays them (2 x 2 tiles or more; one tile wide for the services), checks the open room is one piece reached from the door, gives each room a doorway onto it or onto the room it opens off, splits a room of two doorways on one side (the women's and men's restrooms) and keeps the doorways and the ways to them clear of furniture. A kind's fitter tries its variants from the fullest down; rooms that do not fit are left out.
- **Walls between rooms**: partition boxes (`Heaven.Wall23`, the engine's cube in plaster) along every tile edge where two rooms meet, merged into runs, a doorway 120 cm wide and 222 cm high with a lintel, laid as the building's interior. The ground floor's doorways take the town's door leaves; the upper storeys' stay open, their plan drawn the same way as partitions and furnished room by room.
- **Every footprint changes**: houses 6-7 x 4-5 tiles of one storey, apartment buildings 11-13 x 6-7 of 3 to 8, the hotel 7-9 x 6-8 of 3 to 5, the bank, the market and the gear shop 7 x 5, the clinic 7 x 4, the barracks 9 x 6, offices 8 x 6 and up of 3 to 5; the town lays out anew. `rd.Plans23 0`: one room and the footprints of before.
- **Offices**: the ground floor after the first office drawing (the reception and the cubicle area by the door with the lift's core, conference rooms A and B, private offices, the women's and men's restrooms, the break room, the electrical and server closet); the upper storeys the first drawing or the second (the datacentre with conference rooms and the break room). The pieces are the tower level's (`Tower.Desk`, `Tower.Reception`, `Tower.Toilet`, `Tower.ServerRack`...) copied by `959 pieces` as `Heaven.<name>23`.
- **The towers** (`heaven_tower`, `PlanTowerFloor23`): an office floor round the core after the first drawing (the reception and lift lobby before the lifts, the restrooms against the core, the electrical and server closet, the break room, the cubicle area with a private office at each corner opening off the cubicles too, private offices along the windows, conference rooms A and B at the north corners), the datacentre floor after the second (the datacentre, three conference rooms); a room that opens off another has a second doorway.

### Interior surfaces (PR 7: `960 surfaces`, `RD/RDList23i.cpp`)

"in heaven, all of the floors and walls are a single color with no texturing, and they are too reflective and somewhat blinding": every floor was `Modern.Floor` in `MI_HV_White` (0.82, roughness 0.45), a wall's inside its facing, the ceiling the slab's white underside, the ceiling panels glowing at 6.
- **Floors by room** (`Heaven.Floor23.<surface>`): off-white, grey and beige tiles in shops and the market; grey, beige or taupe carpet in offices (one look for a building's office rooms); wood in homes (the American Suburban House pack's varnished planks, since round h23: the first planks read flat), tiles in their kitchens and baths; terrazzo or tiles in the bank and the clinic; dark tiles in baths; concrete in garages. Instances of `M_HV_Surface22` on the packs' tileable sets (by the town's origin), every base colour 0.7 or less, a roughness floor of 0.6 to 0.9; a room's surface by a hash of the building's seed (no draw from any stream).
- **Walls**: a lining 1.3 cm thick inside every outer wall (`Heaven.Lining23.<paint>`: white, off-white, light grey or greige at a roughness of 0.85), round its windows and doorway; the partitions in the same paint, one paint a building.
- **Ceilings**: acoustic tiles (`Heaven.Ceil23`) under every slab and the roof, open over the core's flight and shaft; on a copy of the master with the face's own normal (`M_HV_Surface23Ceil`: on the master the boards drew black).
- **Not blinding**: the ceiling panels, ceiling lights and desk lamps laid as their `.Dim23` copies, their lit face glowing at 1.5 (`MI_HV_LightPanel23`); the street lamps keep 6. `rd.HvLight23` scales the lights inside the buildings (a lever for the tests: 1 as it ships). No exposure cap. `rd.Surfaces23 0`: as before.

### Houses, apartment buildings and the hotel (PR 8: `959 homes`, `RD/RDList23g.cpp`)

- **Houses** (the house drawing): the garage on the street side with a car in it and the laundry nook (a washer and a dryer), the kitchen with its island, the master bedroom with its bath and walk-in closet, two bedrooms (the second bath off one), the open room the entry, the living room and the dining. Every bed is a "Bed" piece of the town's beds; a grown-ups' double bed is two sleeping places.
- **Apartment buildings** (the eight-floor drawing and its unit): a corridor the building's length, the stair core and lift at its back end, units both sides mirrored, each the drawing's unit (the living room with the kitchen, the entry and dining; the bedroom off it with the bath and the closet), every storey alike. A household a ground-floor unit (up to `rd.AptHouseholds23`, 4), each in its unit's beds.
- **The hotel** (the hotel drawing; `TK_Tavern`): the lobby by the door with the reception desk (the innkeeper behind it; F at its front serves the hotel, as the bank's desk serves her storage), its seats and the bar; guest rooms each with a private bath off a central hallway on every floor, the storage closet at the hallway's end, the stair and lift. The hotel's drunk sleeps on a bedroll by the bar, and a sleeper on the drunk pack's lying clip lies 18 cm lower (its hips stood 29 to 32 cm over its bed). Not built from the drawings: the apartments' second stair, the garage's door.
- Finer things are enclosures inside a room: a bath (partitions round a tub, a toilet and a sink; the Motel pack's bathtub, washer and dryer as `Heaven.Bathtub23`, `Washer23`, `Dryer23`), a walk-in closet's shelving.

### The services (PR 9: `959 pieces9`, `RD/RDList23h.cpp`)

On PR 6's framework, the services' pieces from the packs as `Heaven.Svc23.<name>`:
- **The clinic**: a corridor and the waiting room by the door, four exam rooms, the procedure room and an office one side; the reception (the doctor behind the desk, F at its front heals), a restroom, the storage, the lab (the alchemist's table) and the staff break the other. No beds.
- **The bank**: the lobby, the ATM by the entry, the teller counter (the bank's reception desk, its keeper behind it; F at its front opens her storage), the teller line, the vault off the safe deposit, two offices, the manager's, the conference room, the break room, the restrooms.
- **The market and the shops**: the sales floor (the checkout by the entry, its clerk behind it; the gondolas and their stock by the shop's kind); along the back the receiving and stock room, the walk-in cooler, an office, a restroom and the utility room (the market), or the stock room alone (a shop); the dairy coolers, the produce along a side wall, a freezer and the deli counter in the market and the grocery.
- **The gear shop**: the service bays (the workbench, vice and parts bin, a car on a lift, tool chests, the tyre machine), the customer lobby by the entry with the service counter (the smith behind it), the parts room, the mechanical room, the break room with lockers, the office, the restrooms.
- **The barracks (SECURITY)**: a corridor its length, two-person rooms of two tiles or more (two single beds, a desk, two lockers), the latrine, the showers, the day room (sofas, a table, a vending machine; its other soldiers there), the laundry, the entry with the CQ desk and a soldier behind it; more rooms on its upper storeys.
- **Not built**: the bank's vestibule (the ATM stands by the entry), the barracks' second outer door (the town's shell lays one doorway a building), a pool table (no pack has one).
- **A keeper spoken to turns back**, in every town: `Turn` had taken the unit vector it was given as no direction, and the clerks and the bank's keeper stayed facing where she had stood.

### The square's vendors (PR 10: `961 vendors`, `RD/RDList23j.cpp`)

"in heaven, all of the vendors in the town square have the same name and model ... the names should match the gender of the model": Heaven had no "Heaven.Stalls" keepers, so the twelve kiosks and the market fell back to its one trader, Lydia Marsh. `961 vendors` makes twelve keepers (`Stall20_<trade>`) and the market's trader (`Market23`) from `SourceArt/list23/vendors23.json`: each a body of the two modern NPC packs Heaven's people use (NPC_Distopia, NPC_Old_gangster) with its clothes and hair dyed (`MI_V23_<look>_<n>`, as `953 peasants`), none alike, a name of its look's gender, a calling, lines and its trade's goods. A look's gender was judged by eye from `961 lineup`'s pictures; no test reads that half. `rd.Vendors23 0`: the market's trader the town's trader as before.

### The keepers' nights (PR 11: `RD/RDList23k.cpp`)

"in heaven, there are often shops with sleeping bags inside the shop ... the vendor should walk to a house, apartment, or hotel and sleep inside one of the rooms there": a keeper whose work is no home and not the hotel (the market's trader, the shops' clerks, the bank's keeper, the gear shop's smith, the clinic's doctor, the twelve kiosk keepers) is given a night home's bed: an apartment's upper unit first, then an empty ground-floor unit, an empty house, a lived-in house, a hotel room. No bed or bedroll is made at its work. At 19:00 it walks there by the town's path (put inside its door at the fourth try, as a resident), sleeps from 21:00 and walks back at half past six; an hour that jumps past the walk puts it where the walk would have. From 19:00 until it stands at its post again its shop, service or kiosk is shut: F at the counter says so, F at the keeper wakes it without serving. The innkeeper stays awake at the desk and serves. The medieval cities keep their keepers' beds; in every town nobody without a building (the watch, the elder, the preacher, the square's people, who never sleep) gets a bed or bedroll. `rd.KeeperHome23 0`: as before.

### The facility's guards (PR 4: `959 guards`, `RD/RDList23d.cpp`)

The laboratory hall before the security door is guarded as Brokenspire's Mistward Hall is: five to eight of the fortress's defenders (Kratos troopers, defenders, sentry drones and medics, "Kratos Security") at its first tier, between the facility's door and the security door, kept dead per town (`docs/levels/brokenspire.md`).

### Measured (the rounds of 2026-12-04 on `l23-int`: e23 13 failures, f23 4, g23 every step but one)

- **g23** (`l23-int` `28a0aa9`): every step the round ran passed (the list's steps; e23 had failed 13 and f23 4, among them older Heaven steps on the new town such as `heaven16_sleep`, `clerk22`, `bank22` and Brokenspire's `sleep10`) except `interior23`'s home floor grain (0.0063 against the 0.02 wanted).
- **`interior23` after PR 7's fixes** (h23, i23): the homes' wood the American Suburban House pack's varnished planks (WoodLight (0.38, 0.27, 0.16), WoodNatural (0.24, 0.15, 0.08)), its grain 0.0422; the office passes (grain 0.038). k23 (`l23-int` `6e512cf`): the pictures through a camera of the test's own (`SetTestView23`, 90 cm in from the door, 170 cm up, pitch -25, the door shut), the same view in every setting (her boom's camera had been stopped by a shop's checkout and gondolas and by a door's leaf); `interior23` passes: floor grain with the surfaces on against off, shop 0.034 / 0.001, office 0.038 / 0.001, home 0.042 / 0.001; the clipped share at or under the old; the floor darker (shop 199 / 231, office 211 / 239, home 117 / 230). The ceiling's brightness was measured in i23 (home 88 against 69, office 215 against 231): the final view at -25 does not hold it. The clipped pixels are the ceiling panels' lit faces, not glare from the floors (0.025 to 1.2 % of the room, the same with the surfaces on and off in d23c).
- **The shimmer** (`shimmer23`, f23 and g23): shown to help, the texture pool (Heaven 347 to 622 MB short in the runs, 0 short with `rd.HvPoolMB23` at 2400); not shown to help, the textures' origin (with the pool raised the origin's fault is not seen: 0.0468 against 0.0483) and the asphalt's mips, roughness, specular and normal strength (no measure ordered them against both off along the road), nor the ground sunk under the streets (0.046 against 0.044 in c23h): kept behind their switches, written NOT SHOWN by the step. Whether the user's shimmer is gone is not measured beyond that: nobody here has watched the city move.
- **`homes23`** (d23b, before the fixes): with the plans on 81 buildings, 69 planned (34 houses, 5 apartment buildings, the hotel), 379 recorded beds against 146, all 49 residents of the planned homes asleep in their own beds at 23:00.
- **`sleep23`** (d23d): 28 keepers (the store, the smithy, the clinic, the bank, twelve shops, twelve kiosks) in upper apartment beds at 23:00, none at its work or kiosk; counters and kiosks shut; the innkeeper awake, F opened the hotel; in the morning every one at its post and trading. Every one was put inside its night home's door and put back at its post: none walked the whole way.
- **`vendors23`** (d23c): twelve keepers, twelve names (Marcus Reyes, Owen Calloway, Grant Okafor, Leonard Fisk, Priya Desai, Frank Delgado, Hannah Lind, Arthur Pell, Maya Torres, Earl Hutchins, Kevin Zhao, Chloe Bennett), twelve dyed looks, twelve stocks; each name's gender its look's as the json writes it (judged by eye).
- **`guards23`** (d23a): Heaven's hall six guards of its line's kinds at tier 26, 54 m between the facility's door and the security door; one killed stayed dead after the other cities and back.

## The list of 2026-12-05: Heaven's surfaces, buildings and square

The user's list of 2026-12-05 (`docs/improvements24.txt`, its plan `docs/improvements24_plan.md`): PRs 4 and 5 are Heaven's own; PRs 6 to 11, the living squares, reach Heaven's square in its modern dress ([Brokenspire's](brokenspire.md#the-list-of-2026-12-05-the-living-squares)).

### Surfaces (PR 4: `965 paving,walls`, `RD/RDList24d.cpp`)

- **"the sidewalk textures look like they are moving, reflective, and shiny and do not look like concrete sidewalks"**: `MI_HV_Paving` is on LostAndFound's plain `T_Sidewalk` slabs, its normal copied with plain mips (as list 23's asphalt), roughness floor 0.8, specular 0.25, normal strength 0.4, a 150 cm tile and a new desaturation (`Desat` 0.85 on `M_HV_Surface22`). The first set found, MT00406, was tactile paving (rows of raised dots) and was dropped. `MI_HV_Paving23Old` is the sidewalk as it was.
- **"many of the wall textures look like they're moving"**: the nine wall sets' normals copied with plain mips (`T_HV_<key>N24`), specular 0.3, normal strength 0.5; the glass's roughness 0.06 to 0.15. The values before and after are in `SourceArt/list24/heaven24.json` (read by `heaven_kit.py`, so a later `908`, `957` or `960` keeps them); `965 old` / `new` swap them.
- **The faces indoors** (every town): a light inside a building at a specular of 0.4 (`rd.FaceSpec24`) and raised to 30 cm under its ceiling when it hung under 230 cm (`rd.Faces24`).
- Measured (`884 paving24`, `walls24`, `faces24`): the sidewalk grey (saturation 0.29 against the asphalt's 0.24 in the same light: the sky tints both), 2.8 times as bright as the asphalt, the slow pan's sparkle per grey level as before (0.0078 against 0.0074); the pans along a home's front 0.0036 before and 0.0041 after, along an office block's 0.0091 and 0.0070. **NOT SHOWN**: no measure we have shows the walls' movement either way; the new values are kept behind `965 old` / `new` and are for the eye. A clerk's face was measured with Brokenspire's keepers (a tavern keeper's clipped share 27.0 % to 21.0 %).

### Buildings (PR 5: `966 racks`, `RD/RDList24e.cpp`)

- **"a panel is going through the player"**: a ceiling panel hung in each core's shaft at every storey and the lift's roof went through it; none is laid over a core's shaft or stair openings now (the market's hall too; `rd.HvLift24`).
- **"office workers appear with sleeping bags"**: offices', skyscrapers' and the research facility's workers sleep in an apartment's, a house's or the hotel's bed, as the keepers of list 23; no bed or bedroll in their building; the barracks' soldiers keep their bunks (`rd.OfficeHome24`).
- **"in some of the towers, the player cannot leave the elevator"**: in the tower level nothing that collides stands within 2 m of a lift's doors and a cell-wide lane along the core's face is kept clear; the pack's reception counter (204 x 311 cm) fits no room left, so the reception takes the floors' office desk (`Tower.Desk`) at its size; the planter keeps off the doorways (`rd.TowerLift24`).
- **"the racks are facing the wrong way" and "some lights will blink"**: in the city's datacentres every other row of tiles is an aisle and the racks stand back to back, each front to its aisle (`rd.Racks24`; `rd.RackFront24 1` turns them all round); four copies of the Data_Center pack's one rack blink unit by unit by the material's time and a per-instance random, no tick (`M_RackBlink24`: their light patterns, tints and rates 1.6 to 2.6 a second differ, not their shape).
- **"no way to get from the datacenter floor to the stairs"**: on every even storey of every cored building the landings touched only the shaft's glass, the rails and the flight; the core now puts the lift's strip at the back and the two stair strips before it, so every landing opens onto the row before the core, kept clear (`rd.DcStairs24`; `CheckCoreReach24` logs a landing not reached).
- Measured (`884 lift24`, `office24`, `dcstairs24`, `datacenter24`, `towerlift24`): no ceiling panel over a core's open tile at any storey; at 23:00 every office or research worker in a home's or the hotel's bed; every landing of every storey reached (the old core rebuilt showed the fault first); 585 racks in 12 datacentres, none facing away from its aisle, no aisle blocked, three of the four variants seen blinking where the floor held still between pictures (1.1 to 1.9 % of their pixels; the fourth's pictures moved with the floor), the front 0.99 to 3.35 times as bright as the back (the mesh is lit on both faces); the tower's datacentre's 35 racks the same; 77 sweeps out of the city's lifts clear, and in the Terrace (9 floors) and Curtain (6 floors) towers she walks out onto every floor's landing; every reception has its desk.

### The square

Heaven's square takes the living squares in its own dress: the modern bodies and their dyes in the crowd; shoppers leaving with paper bags and a delivery trolley, no carts, porters or horses; a street musician with a guitar, a busker and a street preacher for the performers, a newspaper seller calling headlines for the crier, no stocks, pillory, gallows or procession; sweepers, a street cook at his grill, a courier with boxes, a fishmonger and a beggar at a shop's door; bins, cones, news boxes, a bicycle and puddles for the clutter, no hens or goat; its own hawkers' calls, its crowd loop off while the square's murmur plays. Measured: `884 crowd24h` (60 at noon, the 6 past 45 m instanced), `shoppers24h` (21 queued, 22 joined and 23 left in 40 s, the trolley 24.5 m), `events24h` (rings of 4 to 6, "4 good turns" called, the pickpocket, brawl and apples ended), `work24h` (6 workers at 13 places, no medieval role), `clutter24h` (25 modern pieces, no medieval one); the town's 49 containers the same with each part off and on.

## The list of 2026-12-07: the datacentres' racks made in Blender (PR 7: `blender_numpy/racks25.py`, `971 racks`, `RD/RDList25k.cpp`, `884 racks25`)

- **"create different meshes for the datacenter racks in blender, then texture them"**: six designs modelled and textured by script, each at the measured size of the Data_Center pack's rack it replaces (114.9 x 129.2 x 251.3 cm, drawn at 1.25 times a real 42U rack): **ServerA** (top-of-rack switches, a cable manager, thirty 1U servers of two kinds, 2U servers, blanking panels), **ServerB** (four 4U GPU servers, 2U servers of 24 and of 12 bays), **Storage** (two controllers with their screens and light bars, shelves of 24 and 12 drive trays, three dense 4U drawers), **Network** (patch panels, 48-port switches, horizontal and vertical cable managers with strapped, colour-coded patch-cord bundles, two chassis switches), **Power** (a modular UPS: its screen, power modules, bypass panel, battery drawers; a closed back) and **Cooling** (an in-row cooler: a perforated door with its fans seen through it, a screen). Their backs carry the power supplies, fans, ports, the zero-U PDUs and the cords to them. One atlas (4096 px) textures them all; every light is a quad of its own on the slot `Rack25_LED`, in `M_RackLed25`: list 24's blink by the material's time and the instance's random on each light's own UV cell, its colour and whether it blinks or stays lit (power lights, screens) in its UVs.
- **Placing**: the eight slots of `racks25.json` (the compute racks in three of them) are pieces of each level (`Heaven.ServerRack25_<n>`, `Tower.ServerRack25_<n>`); a rack takes the slot of its row's hash stepped one a rack along the row (in the tower along one row and on along the other), so a row shows the designs in turn. Faces and aisles are list 24's. `rd.Racks25 0` lays list 24's racks as before.
- What the pictures of real racks taught is in `racks25.py`'s docstring (rack units, widths and depths, the fronts' drive carriers and lights, blanking panels and air dams, switch and patch-panel ports, managers, PDUs, in-row coolers and UPS cabinets).
- Measured (`884 racks25`, round H25a): the designs, each rack's facing against its aisle and the aisles clear in the city (585 racks) and the tower (35). The blink is read on the lights' own pixels, four pictures lit and four with the lights put out on the drawn racks, TSR off for them (its history faded the 1-pixel lights): of the lights' pixels 0.66 changed between lit pictures for ServerA (0 dark), 0.54 for Storage (0), 0.23 for ServerB (0.005); Network's view moved and it was set aside. A design blinks at 5 % or more and three times the dark change; 3 of the 4 pictured must.

## The list of 2026-12-07: Heaven's towers, hotel, roofs and streets

The user's list of 2026-12-07 (`docs/improvements25.txt`, its plan `docs/improvements25_plan.md`), PRs 8 and 9; PRs 1 to 4, 10 and 11 reach Heaven's square and streets as every city's ([Brokenspire's](brokenspire.md#the-list-of-2026-12-07-the-towns-people-faster-the-squares-animals-the-wagon-and-the-wanderers): the wanderers on Heaven's pavements, `sig25h`, `anim25h`, `wander25h`). Both PRs' stages have numbers of their own (`972`, `973`: the plan's `968 tower` and `968 hotel`, which PR 12 took).

### The towers (PR 8: `972 tower,town`, `RD/RDList25f.cpp`)

- **"untextured upper floors ... the light is blinding"**: the tower's boxes are the engine's cube stretched over a cell or a wall, so one repeat of a pack's texture covered a whole cell; its floors, walls and ceilings take list 23's surfaces, laid by the world's position (`rd.TowerSurf25`). Its point lights are scaled to 0.15 (`rd.TowerLight25`: 90 cd, the town rooms' lights; at 0.45 an office read 9 % of its room clipped with the exposure held) and its ceiling lights' lit face dimmed (`Tower.CeilingLight25`, 1.5 against 948's 6).
- **"brick walls on the 5th floor"**: a walled facade's boxes stood through the wall, brick inside as out; the facade is lined inside in the rooms' paint (`rd.TowerLining25`).
- **"lights in mid-air"**: the ceiling lights hang under the ceiling's own face, in the towers and in Heaven's buildings (`rd.HangLights25`).
- **The rooms**: a meeting table keeps a doorway lane of 140 x 130 cm clear and is placed where the most chairs fit (`rd.TowerTable25`); every office has a desk, a chair and storage (`rd.TowerOffice25`), a cubicle room with no pod is furnished as an office, the 12-cell designs' rooms are furnished.
- **Doors and signs** (`rd.TowerDoors25`, `rd.TowerSigns25`): glass doors with a steel bar on the conference rooms' corridor walls; MEN, WOMEN or ALLGENDER on the bathrooms, the conference rooms' names, the lobby's EXIT, the tower's name in its lobby and over its door in the street (`Heaven.TowerName25_NAME_<tower>`); the signs' pictures from `blender_numpy/tower25_signs.py`.
- **The lobby and the people**: the lobby's window picture is taken at the street's level (`rd.TowerLobby25`); Heaven's townsfolk on her floor by day (`rd.TowerPeople25`, `rd.TowerPeopleMax25`); `rd.GoTo` out of a tower travels once the way back is done (`rd.GoTo25`).
- Measured (`884 tower25_look`, `tower25_rooms`, `tower25_doors`, `tower25_signs`, `tower25_lobby`, `tower25_people`, `tower25_goto`, with `towerplan23` and `tower24_*`: all 14 steps in round R25i).

### The hotel, the roofs, the stop signs and the kiosks (PR 9: `973 spiral,doors,stop,kiosk`, `RD/RDList25g.cpp`)

- **The sleeper in the lobby** (`rd.HotelSleep25`): the hotel's people sleep in a guest room's bed, no bedroll or made bed in the hotel; a keeper or vendor with no free bed, or no Sleep clip, fades away at 21:00 and back at 6:30.
- **Spiral stairs** (`rd.Spiral25`): the hotel's core is 2 x 2 tiles with a spiral stair a storey (`Heaven.Spiral25`: 16 treads, each a wedge of six boxes so each is stood on, a post and a glass balustrade); the stair's height is read one tread up; the plan's rooms take the freed tiles (`RDPlanBuilder23`'s `CoreA` / `CoreB`).
- **Doors** (`rd.HotelDoors25`): every guest room's and closet's doorway a leaf on every storey, the ground floor too, every bath enclosure a leaf, each guest room's number on a plate.
- **Roofs** (`rd.RoofHousing25`): every core that reaches a Heaven roof has a housing over it, with walls, a roof and a door.
- **Kiosks** (`rd.KioskSigns25`): each kiosk a board of its trade's words behind it (`Heaven.KioskSign25_<KEY>`), raised over the line from an eye 5 m before the stand across its top (a roofed kiosk's roof had hidden it).
- **Stop signs** (`rd.StopSign25`): red with STOP in white on both faces, the post ending at the sign's bottom (`Heaven.StopSign25`; phase 19's post ran through the face).
- Measured (`884 hotel25`, `stairs25`, `roof25`, `kiosk25`, `stop25`: round R25h): the spiral climbed, her height read against the tread under her own angle (that tread or the next one up: her capsule's foot rests on the next tread's edge); the BOOKS board 314 cm up, read over its stand.

Rebuild: C++ first; `python pipeline/blender_numpy/tower25_signs.py claude_ue5/SourceArt/heaven_tower/signs25` and `hotel25_signs.py claude_ue5/SourceArt/heaven/signs25` (the amv-maker venv); `960 surfaces`, then `972 tower,town`; `973 all`; `971 racks` (Blender first: `racks25.py`); then `869`.

## The list of 2026-12-09: the kiosks' clutter and the far walkers

The user's list of 2026-12-09 (`docs/improvements26.txt`, its plan `docs/improvements26_plan.md`): Heaven's part of PRs 4 and 7; the rest is [Brokenspire's](brokenspire.md#the-list-of-2026-12-09-the-thatch-far-walkers-and-the-cities-clutter). The streets' clutter and the wear (PRs 8 and 9) are the medieval cities' only.

- **The kiosks' clutter** (PR 7, `RD/RDClutter26Squares.cpp`, `rd.Vendors26`): round the square's twelve kiosks, cardboard boxes, a trolley, bins, bags, litter and a newspaper rack, behind and beside them, never in a kiosk's front, its queue or a shopper's way; no straw or mud. Measured (`884 vendors26h`, round z27b): 51 things, 9 of the 10 kiosks with room for two things or more cluttered, all six kinds laid; the layer laid in one go in 172 ms in the editor.
- **Far walkers** (PR 4, `RD/RDList26d.cpp`, `rd.FarWalk26`): Heaven's crowd and wanderers walk past 30 m as Brokenspire's do. **NOT FIXED** here: `884 faranim26h` (round z27d) read 901 gliders under the old rule and 2 under the new, and 2 more in the cap's check: wanderers and a child 38 to 40 m off, walking their clip at rate 0.93 to 1.1, driven by the budget at rate 1, ticking, unpaused and drawn; their clip's own time moved on 2.47 s in the window, but their tick function was on in 1 of their 5 frames and no bone moved. An earlier round (w26c) read 852 to 0. The cause is not found ([TODO.md](../../TODO.md)).

## The list of 2026-12-11: the tower's people solid, pushed aside, and its doors (PR 8: `RD/RDList27h.cpp`, `RD/RDList25f.cpp`, `884 towerfolk27,towerdoors27,shove27`)

The user's list of 2026-12-11 (its plan `docs/improvements27_plan.md`), PR 8. The shove itself is every town's ([Brokenspire's](brokenspire.md#the-list-of-2026-12-11-people-pushed-out-of-her-way)); this part is the skyscrapers' level's. No stage: C++ only.

- **The tower's people are solid** (`rd.TowerFolk27`, 1): each person of her floor (seated, standing at work, talking, walking) has a capsule of its own (34 x 90 cm) that blocks her and the walkers' sweeps, not the camera or the traces of F. It moves with its person. A walker's steps are swept with a smaller capsule from 40 cm over its feet; when a step is blocked, the walker turns 50 or 90 degrees round what blocks it. A way it is held on for 2.5 s is given up and a new one planned. One walk in three goes through a room's door, stays 3 to 6 s and comes out by the same door. `rd.TowerFolk27 0` lays them again without capsules or door walks (list 25's).
- **Pushed aside** (`rd.Shove27`, `rd.ShoveDelay27`): she walking into a tower person for 0.3 s moves it to the nearest free spot off her way: sideways first (its own side first), or on along her way and then sideways, out of a doorway into the room or the open floor. The spot is on any cell of the floor that is not a wall, a room's too, with both legs of the move swept clear. Before e27's fix a walker kept to the open floor's cells. A walker shoved into a room walks back to the open floor. The move is eased over its two legs at a quick step, the walk clip playing, and the person goes back to what it was doing. A seated person, or one with no free spot among the 30 tried (up to 2.3 m on along her way and 1.8 m to a side), is not moved: she passes through it until she is clear of it (1.5 to 6 s).
- **The doors open for people or for F** (`rd.TowerDoors27`): a room's door no longer opens as she comes near. It opens for a tower person going through it (from 2.6 m before its middle to 1.2 m past it) and for her F (a second F shuts it). The door she opened shuts by itself 3 s after she has gone 2 m from it. It never shuts on anyone in its doorway. The leaf blocks her while it is shut and lets her through once it moves. `rd.TowerDoors27 0` is list 25's rule (open while she or a walker is near, no collision).
- **Measured** (round c27f, the editor with `-Light`, on an office floor at 11:00): 23 people, every one with its capsule, each within 5 cm of where its person stands. With the capsules off she walked through a held walker (to 4 cm). With them on and the shove off she came no nearer than 220 cm: something held her before she reached it, likely another person on her way, which the step did not yet clear. Over 25 s, 5 walkers: the nearest came 67 cm to her, 4 moved, 2 door walks, 1 room visit, walkers opened doors twice. A held walker in her way was shoved 84 cm off her line in 0.35 s, and she was past where it stood 0.91 s after touching it. An office door: shut and solid with her 1.4 m before it (she was held 38 cm outside it); F opened it ("door opened") and she walked in; it began to shut 3.01 s after she left; F twice opened and shut it.
- **Round e27:**
  - **The walker sent through a door:** in c27f none was found. `SendTowerFolkThroughDoor27` now tries every walker of the floor and says why it refuses (`GetSendWhy27`). In e27 the first door refused (its outer cell not the open floor). The next office door opened for the walker, shut behind it and opened again as it came out.
  - **The closet in `tower25_doors`:** it read 215 cm in c27f, its stand's own distance, so she never moved from it. A person stood 35 cm from that stand. The step now runs with the people off, and in e27 she walked to 39 cm from the point inside.
  - **The tower shove failed:** 2 shoves, 3 passes, and the held person not moved. The step now holds the floor's other people off her way, and records each shove's target and why each spot was refused. A shoved walker may stand on a room's cell, as the others may ([TODO.md](../../TODO.md)).

## The list of 2026-12-11: the hotel and the city's noise (PR 7: `RD/RDList27g.cpp`)

The user's list of 2026-12-11 (`docs/improvements27.txt`, its plan `docs/improvements27_plan.md`), PR 7. No stage: C++ only.

- **A toilet in every hotel bathroom** (`rd.HotelToilet27`, laid when the town is built; RDList23g.cpp's `Enclose`):
  - A hotel's bath enclosure takes its toilet first. The sink and the tub go in only where they still fit.
  - If no corner of the room takes a toilet at the enclosure's size, it is tried again larger, taken from the room (the bath is laid before the bed and desk), then as a small bath of a toilet and a sink.
  - Each bath writes a `toilet27` line in `GetHomes23`: its pass and its layout.
- **Guest rooms locked for her** (`rd.HotelLocks27`): every guest room's door stays shut when she comes to it from the hallway. This covers the leaves made in play and the town's own doors on the ground floor. From inside the room it opens as before. F says how this hero opens it:
  - **Breakers:** the heroes of `LockBreakers` and `HotelBreakers27` (the Warrior, the Martial Artist) kick it in. The lock is broken and the door stays open.
  - **Pickers:** the heroes of `LockPickers` (the Rogue) pick it. She must stay within 120 cm of where she began, measured in 3D, for `WildPickSeconds14` (2 s).
  - **Casters:** the heroes of `LockCasters27` (the Mage, the Warlock, the Summoner) open it by a held cast. It costs `HotelCastMana27` (15) after `HotelCastSeconds27` (2 s), and a small glow shows at the lock while it lasts. With too little mana, F says so and the door stays locked.
  - Guests and staff still open the doors as they walk through.
  - **The alarm:** the hotel's people on her storey hear a lock broken (within 10 m) or see one broken or picked (a clear line within 20 m, not while she is in stealth). They turn to her and cry "Thief!". A town's people cannot turn on her as the wilds' do.
  - The doors opened stay open for the session (the game instance's `HotelLocks27`). The town's save keeps no door.
- **The city's noise on the upper floors** (`rd.HushUp27`, RDList22d.cpp's `CityHushTarget22`): the city's sound is lowered by the storey she stands on, whatever the front door.
  - 0.5 on the first floor up, 0.25 on the second, and `rd.CityHush22`'s 0.15 from the third floor and on any storey of a tower.
  - The ground floor keeps the door's rule.
  - In the tower level the city's loop does not play at all.
- **Measured:**
  - **Toilets** (`884 hotel27`, rounds b27f and d27e): the hotel's 16 guest rooms each a bath with a toilet and a sink.
    - The old rule had laid the same 16 toilets in this town.
    - With the switch on, every toilet went in at the enclosure's own size, in the corner. No tub fitted under either rule (0 of 16).
  - **Locks** (`884 locks27`, round d27e):
    - An upper storey's leaf stayed shut before her and opened under the old rule. Each of the six heroes opened it their way: broken, picked, or cast with the mana spent.
    - A pick abandoned by going a storey down slipped.
    - On a ground-floor guest room's door, a witness 4 m down the hallway was alarmed by the break (heard, and seen) and one 3 m off by the pick (seen). A guest walked through the locked door opened it after 3.2 s, and the lock stayed locked.
  - **Hush** (`884 hush27`, round b27h): a home of 7 storeys, the hotel of 3 and an office block of 5.
    - With the door open, the city's share read 1, 0.5, 0.25 and 0.15 by storey. With it shut, 0.15 on every storey.
    - The old rule read 1 on the first floor up. The tower level's city volume read 0.
- **Not seen in play:** by day the hotel's people all walk at the ground floor's height. A townsperson is held to the floor it was laid on, and the sleepers go to their beds without walking. A guest opening an upper storey's door is therefore never seen ([TODO.md](../../TODO.md)).

## The list of 2026-12-11: the cars' colours, junked vehicles and drivers to scale

The user's list of 2026-12-11 (`docs/improvements27.txt`, its plan `docs/improvements27_plan.md`), PR 5 (`RD/RDList27e.cpp`, `976 cars,junk`, `SourceArt/list27/cars27.json`):

- **Colours** (`rd.CarPaint27`): every moving and parked civilian car (`Heaven.Car_1` to `_3`) painted one of twelve weighted colours (white, silver, grey, black, red, dark red, blue, navy, green, yellow, beige, brown) by its own hash, on the body's paint slots `976 cars` found by the pack's material names, through a child of the pack's body material with its colour mask on; a parked car in an instanced component of its kind and colour. The taxi, the police car and the bus keep their colours. Which parameter the paint sets is `rd.CarPaintParam27` (0 the kind's own, `CustomColor`; 2 `Base Color Multiplier`; 3 both): `884 cars27` pictures one painted car red and blue each way and records which shows (`paint_shows`).
- **Junked vehicles** (`rd.Junk27`): the project's wrecks and junk cars (the vehicle gallery's four wrecks, Vehicles/VOL15_JunkCars, MERIDIAN VOL16's junk) as `Heaven.Junk27_<n>`, laid behind and beside the buildings and past the streets' ends, a few a quarter of the town by its seed, colliding, on open ground a tile clear of the streets and bays and off every door's front.
- **Drivers to scale** (`rd.Drivers27`): the cars grown to their people up to x1.4 (`Heaven.Car_<k>.D27`), the seat lowered and the driver leant back about the hip before the body is made smaller (never under 0.92); the lay-bys three tiles and a lot's bays along the street (880 cm the longest car), decided with the streets' plan.
- Not measured yet: `884 cars27,junk27,drivers27 -Light` were written without an editor; their numbers go here once run.

Rebuild: C++ first; after `908` and `954 heaven`: `976 cars,junk`; then `869`.

## The list of 2026-12-11: products that look like products

The user's list of 2026-12-11, PR 6 (`RD/RDList27f.cpp`, `976 products`, `SourceArt/list27/products27.json`): Heaven's shop gondolas held merged boxes of flat colours (`946`'s `gondola21`); now they hold rows of goods with labels and pictures.

- **The goods**: 48 made-up products, 16 a kind (grocery, pharmacy, hardware), each a box, a can or a bottle at its own size in cm, with a made-up brand. Their labels were painted by FLUX on the LAN's InvokeAI (`blender_numpy/products27_paint.py paint`) as flat printed sheets, two seeds each. Each picture was looked at on `products27_paint.py sheet`'s contact sheets for a real maker's name or mark (one refused: "Viagma"), and the seed taken is written in the json as `pick` / `reject`. `products27_paint.py atlas` crops each label off its backdrop into one 2048 atlas a kind (`T_HV_Prod27_<kind>`): a cell a product, its label over the cell's top 86 %, then a strip of its body colour and one of its cap colour. `blender_numpy/products27_meshes.py` models each product with its UVs on its cell, the label toward +X (`SourceArt/list27/products27_meshes.json` its measures): a box's front and back, a can's band, a bottle's body. One material a kind draws them all (`M_HV_Prod27`, `MI_HV_Prod27_<kind>`, under `/Game/RandomDungeon/Heaven/Products27`).
- **The packs' goods among them**: the json's `packs` name 75 textured goods already in the project: the Gas Station's groceries, the soda cans and bottles, the school's pill bottles, the hospital's pills and bottles, the oddities' drug bottles, the bicycle shop's cans, sprays and bottles, the spray cans and a toolbox. Those that fit a shelf and the vertex budget (`pack_rules`) are laid on a shelf of their own: 9 to 20 goods a gondola.
- **The gondolas**: three variants of each kind, `SM_HV_Gondola27_<kind>_<variant>_r<revision>` under Heaven's meshes. Each keeps `946`'s frame (90 x 120 x 170 cm, four shelves a side). A shelf is one of the kind's categories, its goods in groups of two to six facings with their labels at the shelf's edge facing its aisle, two rows deep where they fit, small boxes stacked two high, and a price tag under each group. 161 to 279 goods a gondola, 18,374 to 40,544 vertices, 6 or 7 sections, one box its collision; not Nanite. The pieces `Heaven.Gondola27_<kind>_<variant>` are `Heaven.Gondola21_<kind>`'s entry with the new mesh. `946`'s meshes and pieces are kept: a changed catalogue takes the json's next `revision`, never a mesh the level uses.
- **Laid** (`rd.Products27`, 1; 0 lays `946`'s gondolas): each shop gondola takes a variant by its building, row and place (`RDGondolaPiece27`, in `ShopFurnish21` and the planned shops' `FurnishService23`). The square's modern stands of list 18 have `946`'s gondolas among their parts (the sporting goods kiosk h08 and one more design in `SourceArt/list18/stalls18.json`). These parts are pieces of their own, `Stall18.<design>.<n>`, so any piece on one of `946`'s three gondola meshes is laid with a `Gondola27` of its kind's mesh in its place (`RDGondolaSwap27` in `AddPiece`).
- **Measured** (`884 products27`, round d27, `test_d27d.json`): Heaven built with the switch off and on where she stands. The same gondola of each kind was pictured from both aisles with the exposure held, and each good's front face read where it projects (20 % in from its edges). The grain (the step between pixels over the brightness) read 0.104 against 0.0038 for the grocery, 0.038 against 0.0015 for the pharmacy and 0.070 against 0.0048 for the hardware store, from 60 to 87 faces each. 101 gondolas in both builds, 98 of them in shops, and none of the other build's meshes in either.
- **Not checked**: which way the pack goods' labels face (`976 products_lineup <dir>` pictures them; `pack_yaw` in the json turns them), the gondolas' cost in frames, and a packaged game ([TODO.md](../../TODO.md)).

Rebuild: C++ first; the labels and meshes are ignored files, made again by `products27_paint.py paint`, `sheet` (look at it, `pick` / `reject` in the json), `atlas`, then `blender -b -P pipeline/blender_numpy/products27_meshes.py -- claude_ue5/SourceArt/list27/products27.json claude_ue5/SourceArt/list27/products27_meshes`; after `946 shops`: `976 products` (`check` lays out and measures without writing the level); then `869`.

## The list of 2026-12-11: the clock in the tower level

The user's list of 2026-12-11, PR 3 (`RD/RDList27c.cpp`, `RDHUD.cpp`; no stage): "inside a dungeon area, like the towers of heaven, the time of day should still be shown underneath the mini map". The rule is every dungeon's ([mistward_castle.md](mistward_castle.md#the-list-of-2026-12-11-the-quick-bars-trigger-the-dungeons-clock-and-the-saves)); this is the tower level's part.

- **The hour runs in the tower** (`rd.DungeonClock27`): the tower level's hour starts where the street's was at the door (`TowerViewHour24`) and runs on at the town's rate, so the street she walks out to follows it. The tower level has no tactical maps: its plain minimap writes "day N · HH:MM" under it on the right.
- Measured (`884 clock27 -Light`, round e27b, from Brokenspire into a Heaven tower): with the switch at 0 no clock and the hour still; with it at 1 "day 1 · 11:03", then "day 1 · 11:27" 60 s later (0.4 hours at a day of 3600 s), from the street's 11.02 at the door; out in the street the hour read 11.4649 against the tower's last 11.4648.

## The list of 2026-12-28: the cars' true size, more bodies, the bank's desk (PRs 3, 6 and 7)

- "instead of scaling the cars up to fit everyone, scale the cars down to their proper size, and scale the riders dynamically to fit the cars": list 21 grew each car by up to a quarter. `987 cars` lays the five cars and the bus at their packs' own size, finds each one's front seats on its own triangles, and the scale at which a body fits under the roof over them; in play each driver and passenger is scaled to that (0.7 at the least) and sits by clips of their own (`DriveCar`, `RideCar`). `rd.CarSize34` 0: list 27's cars (`RD/RDList34d.cpp`).
- "use as many different car bodies ... as possible": `987 bodies` (`SourceArt/list34/bodies34.json`: each a pack's blueprint merged into one mesh, or a pack's mesh; `pack_closure.py` brings the packs in) adds 22 bodies that drive or stand parked and 9 wrecks. Two of 33 are left out, each with its reason in the json. The pickup has no seat that could be found and the motorcycles no rider's clip: they are only parked.
- The bank's monitor, keyboard and computer stand on its desk and floor (PR 3; [Brokenspire](brokenspire.md)'s last section says the rule).
- Test: `884 cars34 -Light` (`cars34@12`: at least twelve bodies seen).

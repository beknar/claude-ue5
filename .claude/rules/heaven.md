# Heaven and its fortress (`908`, `909`, `RD/RDHeaven.cpp`, the modern plan in `RD/RDTownPlan.cpp`, the theme in `RD/RDSection.cpp`; the user's list of 2026-11-08b, `docs/improvements9.txt`, its fourth phase; `docs/levels/heaven.md`)

The city is a wilderness town on `brokenspire` with the modern plan (`FRDWildTown::Plan` 5 -> the generator's `TownPlan`, `bModern`; `bMid` as the other cities: a landmark at the middle over a dungeon of its own); the fortress is `heaven_fortress`, a Save As copy of `mistward_castle` with its own `DungeonKey` ("heaven"). Every rule is behind `TownPlan == 5`, the `Modern*.` / `Lab.` / `Heaven.` pieces or a level's own data: the other towns and dungeons are unchanged.

## The city

- **A theme reskins a town by piece name**: the town section's `Theme` is "Heaven" for plan 5 (it is `NAME_None` for every other town), so `Pc` / `AddPiece` take "Heaven.<name>" wherever `908` made one: the wall's courses and the towers' cone roofs (`Heaven.Town.CityWall`, `Heaven.Town.CWall`, `Heaven.Town.TowerRoof`), the furniture (`Heaven.Desk`, `Heaven.Bookshelf`...). A direct `Generator->Piece(...)` is not themed: sizes read that way are the original's, so a reskin fills the original's box (`908`'s `refit` reads the original's adjusted bounds). `Bookshelf` and `CandleStand` are blueprint pieces (`ActorClass`, no mesh): a themed mesh replaces them all the same.
- **Pieces from boxes**: `908` merges cubes into meshes (`StaticMeshEditorSubsystem.merge_static_mesh_actors`, the pivot the world's origin, the physics data merged so each box keeps its collision). The merge puts "SM_" before the name it is given, and makes the mesh in memory only: save it (`884 heaven`'s third run found none after a restart: the level's pieces pointed at nothing). Build each in the frame of the piece it stands for (the house kit's walls about their line, the door's leaf along +Y from its hinge, the dungeon's walls through `907`'s normalisation).
- **What the town grows besides its grass**: the gardens' wheat (`Town.Crop2`, `SM_WheatGrass01`) stood in Heaven's streets after the short grass and the bushes were turned off; the homes' gardens, pens and cooking fires are off in Heaven (`TownLife`). Count what the test forbids by mesh name over the whole section.
- **Which way a merged car faces**: read it from the blueprint's parts, not a picture (the front doors stand at +Y, the rear doors at -Y: the front is +Y).
- **Traffic**: a car per lane every 45 m was 160 cars; every 70 m on the grid's streets only (none on the main road or the cross road through the square), 84. A car waits for her within 9 m ahead in its lane (measured: 6 m away, it stayed still 2.5 s and drove 30 m once she stepped aside); it turns into the other lane only once that lane's start is clear; a car checks only its own street's cars; all stand still while she is far beyond the shield.
- **A line between an if and its else** (PR #33's review): `if (bWild) TownGateWorks(); <new line>; else ...` gave the else to the new line, and every other wild town a shut gate's mesh in its open gateway. `884 spire` and `heaven` count the static gate's instances (none).
- **A kind's name is also a place's name**: the skyscraper was "tower" at first, the wall's watchtower spots' name, and `GetTownPlace("tower")` finds spots first.
- **Shared assets, one table**: `908` and `909` wrote the same material instances with their own values; both take them from `heaven_kit.py` (and its merge of boxes).

## The fortress

- **A shot clip's "fastest bone" is late in a burst**: the trooper's and the commander's release came out 3.0 s; the release is held to 0.5 s.
- **A held shooter fires only within its range**: a trooper held 10 m from her (its range 9 m, `max_chase_speed` 1) fired nothing in 12 s; from 7 m it fired twice and both rounds reached her.
- **The start section keeps the castle's great-hall furniture**, as every dungeon copied from the castle.

## The list of 2026-11-22 (phase 18: `946`, `RD/RDHeaven16.cpp`, `884 heaven16_*`)

- **A light placed by a guess is not under the lamp**: the street light's head was taken as 2.6 m out and 7.4 m up; measured on the mesh it is 3.6 m out with its underside at 7.05 m. Measure a fixture's head on its vertices in the piece's frame (after `Adjust`).
- **A bed's simple collision is not its mattress**: Heaven's beds' boxes stood over the mattress and the sleepers floated; a trace of the mesh (complex) finds it. The body's lift over the top then had to come down (92 to 72 cm): measure the hips against the mattress, not the traced top.
- **A test that fails half way leaves what it opened**: the map step stopped on a wrong property name with the map open, and the next step's picture was the map. Close what a step opens in a `finally`.
- **A piece looked up by its plain name is not themed**: the sign faces were found by `Town.SignFace_<WORDS>` (`Generator->Piece`), so Heaven's own needed `<Theme>.Town.SignFace_<WORDS>` asked for first.
- **PR #125's review**: a light for every fixture must be measured in frames: every street lamp's light drawn to 90 m at 24 m took Heaven's midnight from 20.1 to 4.4 frames a second; their lights near her only (35 m) and the glowing heads beyond, 22.0 against 21.6 with them off. A brightness in a picture is no measure of light (the exposure adapts every picture): measure the contrast it makes, with and without it (`rd.StreetLamps`). A light high up is cut by the town's 45 m: a beacon that must be seen is a lit mesh. A stage never deletes what the level uses (a material its instances parent from, a mesh its pieces point at): keep it, or make the new shape under a new name. A test's limit in the wrong units (0 to 1 against a picture's 0 to 255) passes on a black frame.

## The list of 2026-11-22: the streets (phase 19: `946 streets`, `RD/RDHeaven19.cpp`, `884 heaven19_*`)

- **A light that switches on a tick is read against what it was set to**: the lenses change five times a second. Compared with the phase computed at the moment of reading, 34 of 2808 reads "disagreed". `GetSignals19` gives the phases last shown and the phases now; the test checks the lenses against the first and counts the lag on its own.
- **A colour in a picture is read where the thing is**: counted over the middle of the picture, the red signal's picture had 74 green pixels against 100 red, from the side faces' green lenses and their glow. Each lens is boxed where it projects on the screen (`project_world_to_screen`), and its own colour is read.
- **A car list is not all cars**: `Heaven.Car_6` is a 12.4 m bus. Parked nose in a 3 m bay, it stood half across the street. The test had checked parked cars by their middles, so it passed. Parked kinds are filtered by length (6 m bays), and the test checks each car's footprint (its length and width, turned by its yaw) against the moving cars over 30 s.
- **A picture's stand point needs room**: a stand 7 m beside a parked car put the camera inside a building, and one over a crossing put it inside a shelf. Stand in the street, from the stop lines' lanes.
- **Heaven's medieval things are replaced by name**: `PcName` takes `Heaven.<name>` wherever `946` made one (torch, candles, chandelier, fireplace, tripod, cauldron, pot rack, shield; `Town.Cart`, `Cart2`, `Hay`, `Logs`, `Sacks`, `Lamp`). Their fires are cut in `AddEffect` by the theme, along with the fires' sounds (`FirePoints`).
- **PR #126's review**:
  - **A rule old towns lived with can break under a new piece**: the yard rule set a cart at a random turn on any free tile, so in Heaven a trailer or car stood half in the street. Heaven's yard things stand along the building's front, off the streets and the kerb row, with the whole footprint blocked.
  - **A replan with static building off finds what the static build made**: `RestartPlay`'s replan cleared `SignalLenses19`, and every signal froze. The lenses are found again by their tag.
  - **A theme replaces the light as well as the mesh**: the desk lamps kept the candles' flickering orange light and the bollards the fire basket's. In Heaven a warm light is a steady white (`AddLight`).
  - **A count of instances the code made is checked against the code's own plan**: the side of a stop line is read apart from it, from the moving cars' own lanes.

## The list of 2026-11-22: the storeys (phase 20: `946 storeys`, `RD/RDHeaven20.cpp`, `884 heaven20_*`)

- **A roof that was only seen has no collision**: `ModernRoof` laid the slabs and parapet with none. Climbed to by the new stair, she stood on a wall's top 24 cm under the roof, and would have fallen through it elsewhere. Where a core reaches the roof, the slab and parapet collide (`946 storeys` makes the pieces collide; the section asks for it only there).
- **A room's height is not a storey's**: Heaven's rooms are 6 m high in the generator. The hanging lights and the fill light (`RoomHeight - 120`) hung in the storey above once there were floors. Under Heaven's theme they are capped to 272 cm.
- **What takes ground-floor room takes beds**: with the cores, 57 sleepers in bed fell to 49. The flats upstairs lay their beds under the town's name ("Bed", recorded in `TownBeds`), and a sleeper is laid in its bed from where it stands: 77, and 66 once the core's way out was kept bare.
- **A test's "reached" is the tile, not its middle**: walking to a landing tile's middle she stopped 55 cm off it, on the tile. Points that are tiles' middles are reached within 70 cm.
- **Sizes of a themed piece come from `Pc`, not `Generator->Piece`**: the plain name's piece is the medieval one.
- **PR #127's review**:
  - **A part made with `AddMesh` is an interactive piece**: `ClearInteractive` (`RestartPlay`) destroys it. The lift's platform is made apart, and a restart puts it back at the street.
  - **A platform's "on it" is its square less her body**: at 160 cm, past its 135 cm edge, F rode it from the landing and the gate shut in her.
  - **A new F target yields to a nearer door or container** (`Best ? BestD`), as every town target does.
  - **Measure the cost in the same session, with and without** (`rd.Storeys20`): one reading after a long session said 4.8 frames a second against 11.7 earlier; with and without the storeys in one session read 11.5 / 9.8 / 9.5.
  - **A test's placement keeps her speed**: put somewhere after a walk, she slid 57 cm on. Stop her movement after a `put` that a reading depends on.
  - **What a test says it pushed at must be the nearest**: the roof push went 10 to 20 m toward a far parapet. It now goes out over the edge tile and records where she stops.

## The list of 2026-11-22: shops, services and containers (phase 21: `946 shops`, `RD/RDHeaven21.cpp`, `884 heaven21_*`)

- **F reaches a spot, not always the person behind it**: the shops' clerks stood behind their checkouts out of F's reach from the aisle, and the market only worked through its counter's spot (`TS_Counter`). Every shop has that spot at its checkout, and the store opened there knows its building (`StoreBld21`) for its stock.
- **A test that picks a container must stand nearer to it than to any other**: from 1.4 m before a filing cabinet, F opened another one across the storeroom's aisle, the nearer. Stand 90 cm before it, and take one whose neighbours are 50 cm farther from that spot.
- **A container's kind is the loot's, its word her own**: Heaven's containers keep their kinds (barrel, crate, chest, wardrobe) and add a word (`FMover::Word`, `ContainerWords21`); the describe line uses the word.
- **An upright door is told by its part's shape**: under Heaven's theme a moving part taller than twice its depth turns on an upright hinge; the medieval rule (only "wardrobe") is unchanged elsewhere.
- **PR #128's review**:
  - **A keeper who sleeps shuts his service**: the innkeeper slept from 22:00 and was not among those woken to serve. The hotel was shut at night, and its test had opened the panel before setting the hour.
  - **Setting the hour back is not a night slept**: `SetTownHour(7)` at 22:00 went back 15 hours to the same day. Move the day on as the camp's rest does (`TownDay`).
  - **A service's price follows the town's prices** (`RDTierPrice`), and covers what a dearer service would charge for the same.
  - **Skipping a room's furnishing skips its lights and blocked tiles**: give a shop its own.
  - **`TownPlan` outlives the town**: it stays 5 after Heaven is unloaded. Words chosen by it alone came to the wilds' trader; ask whether Heaven's section stands there (`InHeaven21`).
  - **An editor call can read nothing in play**: `EditorStaticMeshLibrary.get_number_verts` gave 0. Read a mesh's vertices through its sections (`ProceduralMeshLibrary.get_section_from_static_mesh`).
  - **A container's open value is no measure of where its part went**: the test reads the part's middle before and after.

## The list of 2026-11-22: goods and life (phase 22: `946 goods,life`, `RD/RDHeaven22.cpp`, `884 heaven22_*`)

- **A twin is a copy with a new face**: Heaven's goods are copies of the everyday items (`import_text(export_text())`) with their own names, pictures and words and no weight. Every reader of the kind (stores by trade, the quick bar, buffs) takes them unchanged. Kept out of every draw in one place (`CaveItemAllowed16`), and swapped in by the store's list (`TownStock`), never by a store of its own.
- **A piece placed against a wall stands off the wall's measured face**: the neon 13 cm off the wall's line was inside Heaven's walls (their outer face at 23 cm), visible and lit in every number and nowhere in the pictures. Measure the wall piece's box through its `Adjust` (`TownPiece(B, "Wall")`) and look at the front in a picture.
- **A brightness is read where the thing is on the screen**: a box over the middle of the picture saw a billboard 26 m off change the picture by 7 %; boxed where it projects (`project_world_to_screen`), 2.4 times.
- **A stand point on another's spot puts the camera in her back**: the pedestrians' picture stood her where one of them walked. Stand where another stands, 5 to 25 m off, she hidden.
- **A frame rate on a loaded machine wanders**: one reading said 4.2 with the pedestrians against 7.5 without; read with, without and with again in one place (13.2, 14.0, 14.9).
- **A timer drawn from a range keeps its old draw when the range shrinks**: the test's shortened horn range waited out the long draw already made (1 horn in 30 s). A wait longer than the range allows is drawn again.
- **Pictures for a game are painted without words or makers**: FLUX painted a real sportswear maker's mark on every pair of running shoes; they were left out. Look at every ad's picture before using it.
- **PR #129's review**:
  - **A town loaded straight from another changes `TownPlan` in the same call that unloads it**: a rule gated on `TownPlan == 5` never ran its "Heaven is gone" branch, and the city's loop played on in Graymourne. Stop what Heaven started whenever the plan is not Heaven's.
  - **A retry that draws from the same seed fails the same way for ever**: mix the failures into the stream, and give up after a few.
  - **"Heaven's section loaded" reaches 2 km out**: a rule for what she meets in Heaven asks whether she is inside its walls.
  - **A twin is a new name to every rule that asks by name** (recipes): add it where the like is asked for.
  - **A refresh that resets the state it guards repeats the work**: compare what changed before writing again.

## The list of 2026-11-22: the traffic (phase 23: `946 traffic`, `RD/RDHeaven23.cpp`, `884 heaven23_*`)

- **What a town's plan makes later is not there when its works are made**: `HeavenWorks` runs before the streets' runs and signals are planned, and a replan with static building off never plans them. The traffic is made from the section's tick once the town is built, the runs planned again if a replan left them empty.
- **A count per piece of something short gives nothing**: a car per 90 m of each lane gave 8 cars on 142 lanes. Spread it over the whole.
- **A gap between two long things is measured on their footprints**: the projection of each half-length on the line between their middles read a bus beside a parked car as 2.4 m into it. Use separating axes (`RDH23Overlap`), the largest margin they keep apart.
- **Every rule that holds a car can hold another that holds it**: each of these stood cars for minutes:
  - a distance rule held a car going straight behind the car waiting across the crossing;
  - two left turns each yielded to the other standing at its line;
  - a bus's turn and the car at its line waited for each other;
  - a car in a crossing and the car that came in after it each held the other.

  Record why each car is held and for how long (`Why`, `StillSince`) and read the longest held, not the counts.
- **A decision made late is a hard stop**: checked at the line, a blocked curve stopped cars from 6 to 8 m/s in a quarter second. Check from the braking distance, and ease down to the crossing's speed before it.
- **Committing through a light runs reds**: a car committed while still held by the car ahead went through on red. Decide amber by the time to the line against the amber left.
- **Sample a long thing's way densely**: at six places along a bus's turn the overlap with a car at its line fell between two of them; at twelve it is found.
- **A crossing is reserved, not only checked at its entry**: two cars turning across each other from opposite sides went in together, each seeing the other at its line. Check the whole way against every crossing car's remaining way.
- **A test's picture stand point must be outside**: "across the street" from a bus at its stop stood in buildings twice. Stand behind it along its lane.
- **PR #130's review**:
  - **A decision kept from one frame must be kept**: a car that went on amber was stopped dead across its line at the red, because the light was asked again every frame. Commit when it reaches its line before the red, timed at no more than the speed it slows to. Never stop one already past its line.
  - **Count an offence where it happens**: a red run at the line, not where the curve starts. A car stopping aimed at its line slid over it and read as "already over"; stop 40 cm short.
  - **A fallback that fakes a route ends the re-routing**: a lost car's random next lane was written as its route, so it was never routed again, and its bay stayed reserved.
  - **Showing a parent shows its children**: drivers and empty seats came back with their car; apply the children's own rule at once.
  - **A replan must not re-plan what the static build placed**: keep it.

## The list of 2026-11-22: the skyscrapers' level (phase 24: `948`, `RD/RDTower24.cpp`, `884 tower24_*`)

- **A level with no sets waits for nothing**: the loading cover waits for the start set to be built (`TickCover16`); the tower level has none, and the cover held her input a whole minute (the stairs' test walked nowhere). It waits for the tower now (`bTowerPlaced24`).
- **A pack's mesh has its own front**: each candidate was pictured alone from +X and from +Y (base colour) and its front written in the table; a long ortho picture of all of them drew half black (Nanite meshes in an orthographic capture).
- **A walk from a landing cuts across a flight**: from the next floor's landing straight to the half landing she walked down the flight she had come up. A route goes through every landing.
- **A lift's door is not its shaft's middle**: walked at the shaft's middle she met the wall beside the door; approach along the door's row.
- **A tower's pieces stand in the town's shared instanced components**: for a capture from inside it, its instances in its footprint are moved down and back (`TowerOutOfCity24`), its other components hidden from the capture.
- **A picture of a real sky blooms**: the window's HDR sky washed every view; bloom and lens flare are off in the tower level.
- **Compare a capture with a capture of the same kind from the same point**: Heaven pictured 17 m beyond the tower's wall stood past a building 12 m north of it; the comparison now takes the cube's own point with the tower taken out (`CaptureCity24`).
- **A C++ file changed while a background build runs may be compiled half old**: build again after it, before trusting a run.
- **PR #131's review**:
  - **The volumetric clouds veil near things in a cube capture**: in their render-target mode they are drawn without depth. A building 12 m away showed as a pale haze, and the views matched Heaven at 0.26 to 0.45. Hidden for the capture, they match at 0.99.
  - **A new F target yields to what is nearer**, except to the thing it replaces (the tower's own door leaf).
  - **Two targets near each other: take the nearest, not the first in reach** (the lifts' doors 1.5 m apart).
  - **A capture for a level is taken where the level's eye will be**: the city tower's storeys are 9.6 m, the level's 3.5 m.
  - **Session state carried for one visit is let go after it, and forgotten by a load**: three cubes of 28 MB each.
  - **A test that reads a value after leaving the place that held it reads the reset**: the hour came back -1 and the comparison was taken at night.

## The list of 2026-11-22: the fortress's defenders (phase 25: `947 monsters`, `RD/RDFortress25.cpp`, `868 fortress25`)

- **A flyer's clip can carry it up**: Military_Drone's quadcopters fly in their own idle 1.3 m over their origin (at 2.5 times, 3.2 m); a hover on top put them at 3.3 m. Their mesh is lowered instead, and dropped onto the floor at death (`DeathDrop`); the gun drone's death clip falls 2.6 m by itself.
- **A capped chase speed holds a fighter of blows where it stands**: the test held every kind still (`max_chase_speed` 1) and the melee kinds never struck; only shooters are held.
- **Feet measured once are measured in an idle's sway**: a correction from one run left 5 to 6 cm in the next. Correct by the measure, test within 8 cm.
- **A pack's colours are whole materials, not instances**: a variant is found by name (the set's number), slot by slot, and each slot's swap is asserted.
- **A stage that adds kinds to the fortress is followed by `910`** (the kinds on every map, their wild bands) **and `935` and `945 level`** (the caves copy brokenspire's monsters as text); `947 monsters` follows `909`.
- **PR #132's review**:
  - **A swing's flag left set by a cut-short swing is taken by the next**: a medic's heal interrupted by a flinch turned its next shot into a heal. Every swing clears the others' flags.
  - **A monster's choice that comes after another branch that returns early never runs**: a medic in reach of her struck and never healed.
  - **"Elite" is against the set's mean**: a test that spawns a tier-3 kind (or a kind 1.2 times as strong) in the tier-1 first hall made it an elite, and the medics, rightly, would not heal it. Spawn at the hall's tier, of the kinds' own strength.
  - **Ask the thing why**: the heal's refusals recorded (`GetHealWhy25`) found the elite rule in one run, where guesses had taken four.
  - **A copy made once is a copy kept stale**: `910` skipped kinds a map already had.

## The list of 2026-11-22: the fortress's office tiers (phase 26: `947 building`, `868 fortress26`)

- **A theme takes every piece by name**: furniture, props and doors too, not only walls and floors. The first office tiers still showed the castle's arches, gibbets, braziers and tombs; each castle piece needs an office piece, or a hidden one to leave it out.
- **A replacement is built in the box the original takes**: the castle piece's mesh box through its Adjust, so a doorway fills the wall's gap and a door leaf hangs on the castle's hinge.
- **What is special about Heaven's theme is special about a modern one**: the fires cut, white lamps, upright locker doors and the containers' words (`IsModernTheme26`).
- **PR #133's review**:
  - **A stage never deletes a mesh the open level uses**: `947 building` made its boxes with `rebuild` on, deleting every office wall and floor under the open fortress on a second run. Made once; a changed shape takes a new name.
  - **A piece gameplay is anchored to is replaced, never hidden**: the shrine's glow and prayer pointed at nothing; it is a water dispenser now.
  - **A rule kept to Heaven by name misses the Office**: the desk lamp's "never on the floor" asked for Heaven; it asks `IsModernTheme26` now.
  - **Count what is left, not only what is there**: the test counted office pieces and passed with cells, seals, books and chains of the castle standing. It lists every visible mesh of the sets against the castle's pieces' (traps' and weapons' aside) and wants none.

## The list of 2026-11-22: the open alien tiers (phase 27: `947 study27,world`, `RD/RDAlien27.cpp`, `868 fortress27`)

- **A pack's PCG graphs need what they sample**: the Alien Planet's read a landscape and splines; the game's sets have neither. Its baked clusters (the `LI_*` level instances the graphs copy) are read once and laid by the game.
- **The editor's actor list leaves out instanced placement partition actors**: the plant clusters' holders. `get_all_level_actors` found no parts in 29 of the maps; `GameplayStatics.get_all_actors_of_class(world, Actor)` found them all.
- **A tree's footprint is its trunk, not its crown**: measured by its mesh it covered 7 to 10 m and fitted in no clearing.
- **A pack's numbered materials are not variants of one look**: `MI_Ground02` is snow, and its tiles drew white squares on the brown ground.
- **An open theme leaves the theme's furniture standing in the sun**: every castle piece needs an open-air piece, or one left out. Count what is left after each change.
- **A walk test pushes her every frame**: an input given once per 0.2 s moved her 0.3 m in 4 s.
- **PR #134's review**:
  - **A map of edges to doors outlives the doors**: with no doors laid, the plan's door numbers stayed in `DoorEdges`, and monsters waited at every doorway for a door that was not there (or opened a cell's). An edge with no door keeps its key (the paths cross it) with no door, and `DoorBetween` asks that the door exists.
  - **A footprint added before its parts refuses them**: the cluster's own footprint, added first, refused every part near the floor (the trees' trunks, the spikes' bases). Parts are placed outside the room's footprint rule.
  - **The renderer draws one height fog**: a second fog fought the level's haze. The level's own is eased between its values and the alien ones; the test reads its density.
  - **A blocker for her is not a blocker for the camera**: the ridges' blockers ignore the camera channel.
  - **A test that reads back what the code just wrote proves nothing**: the blocked tiles were asked where `MarkBlocked` had marked them. Walk her to the edges, push her at the force wall, and have a monster chase her across a doorway.
  - **A rule that leaves a piece out must win over a copy that brings it in**: the office's cork board was copied in before the "left out" list ran, and stood on no wall.
- **PR #135's review**: a test that excuses a thing by its mesh's name excuses every piece made from that mesh. The armoury's swords to take were left out of "castle left" as `SM_Sword_*`, and the castle's wall swords are `SM_Sword_1` too: one come back would have passed. The pickups are told by their component's tag (`RDPickup`). A test's limit is loosened only by a measure that needed it: the chase's 3.5 m had no run behind it (1.4 m measured).

## The list of 2026-12-03: the walls' surfaces and facings (PR 4: `957 surfaces,facings`, `RD/RDList22b.cpp`, `884 looks22`)

- **A draw by a seed times a constant keeps the seed's own pattern**: `Seed * 2654435761 >> 7` modulo six gave Heaven's 56 homes only the
  even places of six (brick, stucco, a facade's plaster). A CRC of the seed draws every facing (all nine in the town, five for the homes).
- **A texture's grain is read against its brightness**: a brick wall plainly bricks in its picture read a step of 2.0 grey levels at 9 m
  and a shaded wall 0.9; against the wall's brightness every facing read 0.04 or more, a flat colour 0. Set the hour and the weather
  before a picture that is compared with another (a cloud between two builds moved a wall from 3 to 17).

## The list of 2026-12-01: looks and lifts (`954 heaven`, `RD/RDHeaven20.cpp`, `RD/RDTower24.cpp`, `884 shimmer21,cars21,lift21,tower21`)

- **A size read from a mesh is in the mesh's axes**: the cars face +Y in their meshes and their Adjust turns them; a size written from the mesh's bounds turned every car a quarter, the 12.4 m bus read 288 cm long, and the traffic laid no bus and parked it in a car's bay. Read a piece's size through its Adjust.
- **Measure a body before sizing what holds it**: the drivers' crown was guessed 146 cm over the seat; seated in play their head bones stood 151 to 164 cm. A trace up from the head met nothing: the cars have no collision. Read the head against the roof the stage measured on the car's own triangles.
- **A panel pauses the game**: F on a lift's car now opens its floor panel; an old step that pressed F there and waited on the game's clock never ended (two runs hung for 20 minutes, the editor at 21 to 26 GB). Ride by the panel (`ride_panel21`).
- **A car leaves when its doors are shut**: the lift went with the street's doors 65 % open (the doors and the car's start were each right alone). Hold the start until every landing's door is shut.
- **A step that ends in another level**: `tower21` leaves her in the tower level and the next Heaven step found no section; run the tower's steps last.
- **A rule tuned at one size slips at another**: with the cars at x1.25 (6.1 to 7.1 m), two cars a run crept over the line on red: queued at 1.7 m/s, their stop point was already 23 and 28 cm behind them when the light turned, and the rule stopped a car dead only 30 cm past it. Logging each red run with what the car knew (RDH23 red run) named it in one run; held for a red, a car past its stop point with its front short of the line stops there.
- **PR #173's review**:
  - **A probe must be shown to see the fault**: the two-picture probe read the platform at its old height (`rd.Shimmer21 0`) as the fixed one (0.00075 against 0.00072): a fight that holds still swaps nothing between two pictures. One picture shows it as a comb along the line the depths cross; counted, 514 pixels against 0. Picture the unfixed case before trusting a measure of the fix.
  - **Read what a picture holds, not what a viewer shows**: the capture's PNGs have alpha 0 and look white; their colour is there.
  - **A bool UFUNCTION with out parameters gives Python its outs, or None**: `line_trace_component` read as (bool, location, ...) put the hit's normal (-1, 1) as the roof's and floor's heights and every car took the fallback size. Unpack (location, normal, bone, hit).
  - **A lift's doors open only for the floor it was sent to**: chosen a floor while standing, the gates opened at the floor it left (`Target == At` in the doors' rule).

## The list of 2026-12-03: the lifts' cars (PR 5: `957 lifts`, `RD/RDList22c.cpp`, `884 lift22,towerlift22`)

- **What follows a moving thing is placed after it moves**: the car was placed before the platform moved in the same tick and trailed it
  by a frame (14 cm at the editor's 18 frames a second); placed after (`ON_SCOPE_EXIT` at the loop's end), 0 cm over the ride.
- **A floor with no landing doors still has the car's doors**: the roof has no landing; read from the landings, the car's doors stood shut
  there and she would have been shut in. The car's leaves ease on their own there, and it leaves once they are shut.
- **A door that shuts by itself must know she is behind it**: she stood in the car more than 1.3 m from the landing's doorway and the doors
  shut on her, and the panel's own floor was disabled. Nobody in the car or its doorway keeps it open; the panel's own floor reads OPEN.
- **A car centred on its shaft is not on its landing**: the tower's landings are 67 cm off the shaft's middle; the car's doorway is the
  landing's (the car's leaves 32 to 134 cm across against the landing's 17 to 133).
- **Shrinking every box apart opens seams**: inset by a step, the lobby's boxes laid edge to edge had 1 to 2 mm gaps; grown by a step none
  of the boxes they touch has, no face lies on another's plane (0 pairs drawn, 1363 as laid) and no two that met are apart.
- **A test of "it shuts by itself" starts from open**, and times the shut from her stepping away (3.0 s for 3 s set).

## The list of 2026-12-03: clerks, the bank and the city's sound (PR 6: `957 bank`, `RD/RDList22d.cpp`, `884 clerk22,bank22,hush22`)

- **A desk 2 m deep stands between her and its keeper**: F from before the bank's desk named nothing (the keeper 2.5 m off, the stash in
  the vault). The desk's front is a storage spot of its own, as a shop's checkout serves its store; the keeper stands behind the desk's
  measured depth (posted at a fixed 1.1 m he stood in it), and the desk is laid through the room's furnishing, off the door's line.
- **Closed Structures takes her out of the building's footprint**: the hush asked whether she stood in a building with its doors shut,
  and in a building's own level she stands far from it. Its level is indoors too (`InBuilding17`). Only the building's own door counts:
  an inner door opened by a resident is no way out to the city.
- **A rate on a slow tick**: the city's sound ticks every 0.5 s of play, which came every 3 s in Heaven under load; a real-time step
  clamped to 0.6 s eased the hush at a fifth of its rate.
- **`rebuild_town` builds Brokenspire's town**: in Heaven it took the city away under the test. A wild town's mode is switched where she
  stands by the game's own save and load (`set_structures17(mode, True)`).
- **A list read the moment a town is entered can be the old town's**: straight after a step that ended in Brokenspire the clerks' step read
  none; it refreshes its handles while it waits.

## The list of 2026-12-03: the towers' designs (PR 7: `957 towers`, `RD/RDList22e.cpp`, `884 towers22`)

- **A plan's fixed parts take a small floor's rooms**: the tower's core (4 cells) and corridor ring (2) left a 10-cell floor 1.5 m deep
  rooms, desks in the facade: every design has 12 cells or more (3 m bands), and the test asserts every room's depth.
- **What is "tallest" follows what can be built**: the research tower was raised over ten storeys; a Spire stacks up to 24. Its height
  follows the tallest design's.
- **An exterior is what is seen from the street**: the designs differed only inside their level and every city tower was the same glass;
  four now stack their facing's walls and windows, one carries fins, and the test reads the instances drawn and a picture of each.
- **A level's eye heights come from its design**: the window pictures were taken at the old 3.5 m storey in brokenspire, where the design
  was not applied.

## The list of 2026-12-01: the windows with DLSS Ultra Performance (PR 5: `954 glass`, `RDUpscaler31.cpp`, `884 glass21`)

- **Python sees only what is a UPROPERTY or a UFUNCTION**: the test read the section's `BldClosed17` (a plain member) and stopped; what a town was built with is read through `GetTownBuilt21`.
- **An enum's name in Python is the engine's spelled out**: `TLM_SurfacePerPixelLighting` is `TLM_SURFACE_PER_PIXEL_LIGHTING`; the guessed `TLM_SURFACE_FORWARD_SHADING` failed and the glass kept the default volumetric lighting until the stage set it on the existing material.
- **A rule on the upscaler changes what the town is built with**: choosing or leaving Ultra Performance builds a town built the other way again where she stands (`SetUpscaler31` calls the Structures line's own rebuild); the town remembers what it was built with (`BldUp21`).

## The list of 2026-12-03b (list 23: `959`, `960`, `961`, `RD/RDList23e.cpp` to `RDList23k.cpp`, `884 shimmer23,plans23,towerplan23,interior23,homes23,services23,vendors23,sleep23`)

- **Rooms the town can read** (the plan's review): a planner of its own on 150 cm cells would have been invisible to the town's paths, doors, interior hide, Closed Structures and windows. Heaven's plans are rooms and edges on the town's 300 cm tiles (`AddRoomRect`, `AddEdge`) as the castle's; the finer things (a bath, a closet, stalls, cubicles) are furniture with partitions inside a room; the upper storeys partition pieces with open doorways.
- **Change every footprint in one PR** (the review): a PR tested on a town that a later PR lays out anew has tested nothing. PRs that edit `PlanTown` go one after the other.
- **A piece placed against a wall is checked by its own box**: grown by 12 cm, every piece laid against a wall was refused (24 cm off an outer wall's line its grown box crossed the wall).
- **Shimmer is measured by a slow pan, not two stills** (the review): TSR settles on a still camera. Each suspect is taken away in turn in one session, and the unfixed case must be seen failing. In Heaven the blinking pixels saw nothing in any configuration (0 to 5e-5); the sparkle did, and then read the pan's own sweep: turned by real time, a slow frame swept 10 px against 2.8 and the sparkle followed (0.233 against 0.041). The pan turns 0.1 degree a frame, and the sparkle's fast part (`sparkle_hf`) is read. With the pool raised the origin's fault is not seen (0.0468 against 0.0483): what is not shown to help stays behind its switch and the step says NOT SHOWN. Turn the engine's on-screen messages off for a pan: the streaming pool's warning stood over the first run's pictures and held a dark view's alignment at 0.
- **A texture's coordinate 110 km out steps about 1 cm**: `M_HV_Surface22` takes the position less a town origin (`MPC_HV23`), rounded to a multiple of every tile size so the pattern is the same either way; set by the game from the section's place, not by `Frac` on the large-world position.
- **A streaming pool over budget is textures moving**: Heaven asked 1347 MB of the 1000 MB pool (347 over, up to 1993), and mips dropped and came back as the view turned. The pool is raised to 2400 MB while any town's section stands (`rd.HvPool23`: Ashenreach was 209 MB short, Brokenspire 84, Heaven asked up to 2216), put back when it goes or play ends; it costs video memory in every town. Of the suspects it was the one shown to help (347 to 622 MB short, then 0).
- **No exposure cap** (the review): the levers are the lights, the glows and the albedos (the panels' glow 6 to 1.5, base colours 0.7 or less, roughness 0.6 or more), measured with the exposure held (`r.EyeAdaptationQuality 0`).
- **A clipped share is read in the room, not the whole picture**: the HUD's panels (the controls' panel, the minimap, the hero's panel, the quick bar) are white; counted with the room, the share was the same with the surfaces on and off. The test's box leaves them out (`ROOM23`). What clips in the room is the ceiling panels' lit faces, not glare from the floors.
- **A box for the floor must lie on the floor**: the home's box 2 m before her lay on a white table (its grain 0.005 both ways). The floor is found by traces: a spot whose trace down meets the floor's mesh at the floor's top, as do four points round it, each seen from the camera.
- **A desk 2 m deep needs a spot at its front** (the bank's rule, again for the hotel): from the hotel's desk she stood 2.8 m from the innkeeper, out of F's 160 cm. Its front serves the hotel.
- **A lying clip is not a bed's**: the hotel's drunk's clip lay 30 cm over a mattress and half off it; he sleeps on a bedroll by the bar (`NoBed23`), and a sleeper on that clip lies 18 cm lower (29 to 32 cm against 7.5 to 12.5 for every other).
- **A turn given a unit vector**: `Turn` takes any direction under 1 cm as none, and the keeper's turn back passed a unit vector: in every town a person spoken to stayed facing where she had stood.
- **A test's "or 999" reads 0 as missing**: a keeper exactly at his post (0 cm) failed `homes23` and `services23`.
- **A material on world-aligned faces can draw black on a face it was not made for**: the acoustic ceiling boards on `M_HV_Surface22` drew black; the ceiling is on a copy with the face's own normal (`M_HV_Surface23Ceil`).
- **A camera's boom meets a door's leaf**: the picture moved with her building's door; it is shut before the pictures, and the pitch is searched twice (at -35 the camera stood over the building and pictured its roof).
- **A keeper who leaves at night shuts its work** (PR 11): steps written before it (`heaven21_shops`, `heaven21_services`, `clerk22`, `bank22`) read late in a run found the grocery's, pharmacy's and hardware store's F saying "closed23". A step that trades sets the hour to noon first.
- **An hour moved past a walk puts the walker where the walk would have**: the night at the hotel ended at 7, the keepers set out, the hour was set to noon, and three shops were still shut with their clerks in the street.
- **A rebuild that refuses says why**: the second rebuild of a step came back false with nothing said, and the counts were the first town's (`plans23`, d23b). `RebuildHere23` logs every refusal (`RDREBUILD23`: a dry run, not a town, she dead, the save not written); the step retries up to four times (reviving her first) and reads the town only once it is the one the switch asks for.
- **A handle held across a load is gone**: `SystemLibrary.is_valid` on the old generator after `load_game_from` raised "Cannot nativize" instead of returning False (d23a). Wrap it, and read every world, generator and pawn anew after a load.
- **`unreal.Rotator`'s places are roll, pitch, yaw**: `Rotator(0, yaw, 0)` pitched every turned piece onto its side (the clinic's medical cabinets stood in the exam rooms' doorways). Name them: `Rotator(roll=0, pitch=0, yaw=y)`. `Rotator` has no `rotate_vector` in Python: turn a point by its cosine and sine.
- **`TextureExporterTGA` asserts on a texture whose source format it does not take** and takes the editor down (`T_FloorTile_v1_BaseColor`): `960 surfaces` assumes the mean colour unless `RD_TEX_EXPORT23` is set, and the tints are judged in the pictures.
- **Twelve keepers are data, the market's trader is code**: the kiosks take any city's "<City>.Stalls" defs; the market's trader was the town's one trader def, the one they all fell back to (`MarketKeeper23`). A look's gender is judged by eye in `961 lineup`'s pictures and written in the json; no test reads it.

## The list of 2026-12-05 (list 24: `965`, `966`, `RD/RDList24d.cpp`, `RD/RDList24e.cpp`, `884 faces24,paving24,walls24,lift24,office24,towerlift24,datacenter24,dcstairs24`; the square's: `brokenspire.md`)

- **A texture set found by its name is looked at before it is used**: the first "concrete sidewalk" the stage ranked first, MT00406, was tactile paving (rows of raised dots). The plain `T_Sidewalk` slabs were taken, judged in the street-level picture.
- **A sparkle is read per grey level of its brightness**: the grey slabs are 2.8 times as bright as the asphalt and their raw sparkle rose with it; per grey level it was the same as before (0.0078 against 0.0074). A colour read in the street is tinted by the sky: the sidewalk's saturation (0.29) is read against the asphalt's in the same light (0.24), not against 0.
- **NOT SHOWN stays NOT SHOWN**: the walls' pans read 0.0036 / 0.0041 (a home) and 0.0091 / 0.0070 (an office block) before and after: no measure shows the walls' movement either way. The values are kept behind `965 old` / `new`, said so in the report.
- **A piece's room is measured before it is required**: the tower's reception counter (204 x 311 cm) fitted no placement on any design once 2 m before the lifts and a cell-wide lane were kept (g24c, i24: the room before the core is one 150 cm cell deep). Squashed in plan alone it looked wrong; a scale is uniform, and the floors' own desk takes the counter's place.
- **A mesh lit on both faces is judged by its geometry**: the rack's front read 0.99 to 3.35 times as bright as its back; the facing is checked on the instances' turn against their aisle (`facing_bad`), the picture asked only that the front be no darker.
- **A blink is read where nothing else moved**: the fourth variant's pictures moved with the floor (the camera's settle); three blinked where the floor held still (1.1 to 1.9 % of their pixels). A blink meant to be seen changes many pixels: units 16 x 3 bands, Low 0, emission x4, tints of luma 1.2 or more.
- **A sweep out of a lift starts past the landing gate's box**: started inside it, every sweep met the gate (the city's 210 cm out of the shaft, the tower's door plus 70 cm across the landing cell).
- **A floor reached on odd storeys only**: the even storeys' landings touched only the shaft's glass, the rails and the flight, in every cored building, not only datacentres. `CheckCoreReach24` walks each storey's plan and logs a landing not reached; the rebuild with the old core showed the fault before the fix was trusted.

## The list of 2026-12-07 (list 25: `971`, `972`, `973`, `RD/RDList25f.cpp`, `RDList25g.cpp`, `RDList25k.cpp`, `884 racks25,tower25_*,hotel25,stairs25,roof25,kiosk25,stop25`)

- **TSR's history fades a 1-pixel light over the pictures after it**: with the racks' lights truly out the dark pictures still changed nearly as much as the lit ones at the lights' own pixels, each dimmer than the one before, and a blink of up to 9 a second was blended at 5 frames a second (G25a). The blink's pictures are taken with `r.AntiAliasingMethod 0` (put back after and in the `finally`), four lit and four dark, read on the lights' own pixels only.
- **A material's parameter set from the editor does not reach what play draws**: `MI_RackLed25`'s Strength 0 left the drawn racks blinking (F25a). The dark control gives the drawn components dynamic instances, and must be seen to work (the rack's mean lower) or the step fails saying so.
- **A blink is read against the same thing dark, from one place**: the floor beside a rack changed 7 % of its pixels (reflections, passers-by) and ServerB's 0.50 % failed against it (R25a); each set her down anew and the view settled again (up to 42 %). She is set down once, and the change is compared with the same rack's lights out.
- **A datacentre's storeys stack their racks at the same x and y**: matched in plan only, 5 of 18 racks read another storey's (r25a); matched in z too.
- **A tower's textures are laid by the cube's UVs**: the boxes are the engine's cube stretched over a cell or a wall, so one repeat of a pack's texture covered a whole cell ("untextured"); list 23's surfaces, laid by the world's position, take them.
- **A light's strength is set by its clipped share, the exposure held**: at 0.45 (270 cd) an office read 9 % of its room clipped, its walls at 250 of 255 (t25e); `rd.TowerLight25` is 0.15 (90 cd, the town rooms' lights).
- **A doorway keeps a lane, not its cell**: kept clear with its whole cell and 10 cm round it, the 12-cell designs' 3 m deep offices took no desk and the meeting rooms no table (r25f). A lane 140 x 130 cm; a meeting table placed where the most chairs fit (22 rooms had fewer than two, t25e).
- **A tread a box from post to rail reaches into its neighbours' sectors**: as wide at the post as at the rail, the spiral's treads met each other and she did not climb (r25e). Each tread is six boxes, each the wedge's width at its own outer end; her height is read against the tread under her own angle or the next one up (her capsule's foot rests on its edge, t25d).
- **A sign over a roofed stand is hidden by the roof**: the kiosk board stood 12 cm over a roof's top behind it and the roof hid it from 6 m (r25e); its foot is raised over the line from an eye 5 m before the stand across its front top. Pictured from her place, a passer-by of the crowd filled the frame (t25d): the boards are pictured by the test's own camera.
- **A stage number in a plan can be taken by another PR**: the plan's `968 tower` and `968 hotel` became `972` and `973`, because PR 12 made `968_improvements25.py` on another branch first.

## The list of 2026-12-11 (list 27, PR 8: `RD/RDList27h.cpp`, `884 towerfolk27,towerdoors27,shove27`)

- **A send that gives up on its first choice fails silently**: `SendTowerFolkThroughDoor27` took only the nearest walker and returned -1 when its way was empty, and the record said only `walker -1` (c27f). A test hook tries every candidate and records why it refused each (`GetSendWhy27`); the step tries the floor's other doors and keeps each reason.
- **A distance a step names "walked in" can be its nearest approach**: `tower25_doors`' `walked_in_cm` is her nearest to a point 75 cm inside the door. The closet's 215 was the stand's own distance (140 + 75): she never moved, not 215 cm into the room. Read a field's definition in the step before judging its limit.
- **A new collision blocks an old step**: the tower people's capsules (`rd.TowerFolk27`) stood where list 25's steps had walked her through people, and the closet's walk did not move. An old step that measures something else runs with the new rule off (`tower25_doors` sets `rd.TowerDoors27 0` and `rd.TowerFolk27 0`), and records who stood near her.

## The list of 2026-12-11 (list 27, PR 7: `RD/RDList27g.cpp`, `884 hotel27,locks27,hush27`)

- **A townsperson is held to the floor it was laid on**: every tick its height is set to `FloorZ0` plus the town's lift (`RDTownGame.cpp`). A guest and a witness set at an upper storey's height dropped back to their own floor, and neither opened the door nor heard the lock (b27f). By day all the hotel's people stand on the ground floor (c27e), so nobody walks an upper storey's hallway in play.
- **A slip measured in plan misses a storey**: the pick's "she walked away" rule used `Dist2D`. The Rogue went a storey down, 0 cm off the lock in plan, and her pick went on and opened the door (b27f). Measure such a distance in 3D.
- **A test places people where the rule ticks them**: move a person only in plan at its own height, or walk it by the town's path (`WalkPerson27`, through `ForceWalk25`). Choose the door where the people are (the ground floor's), and record each person's height against the door's (`dz`) beside the conditions.

## The list of 2026-12-11 (list 27, PR 6: `976 products`, `RD/RDList27f.cpp`, `884 products27`)

- **A container's name makes FLUX paint the container**: with "tin", "jar" or "bottle" before "label" it painted the whole can or bottle standing on a backdrop. With the container's word taken out and a "flat printed sheet" asked for, it painted the label, still often on a backdrop with a shadow; the atlas crops each label to its rows and columns of detail.
- **Every picture is looked at for a maker's mark**: one of 96 labels read "Viagma"; it is refused in the json (`reject`), with the seed taken (`pick`).
- **A stand's parts are pieces of their own, outside every shop path**: after both shop paths laid 976's gondolas, three of `946`'s still stood in the square (b27). They were the modern stands' parts (`Stall18.<design>.<n>` on `SM_HV_Gondola21_<k>`). A swap by the mesh, known through `Heaven.Gondola21_<k>`'s pieces, in `AddPiece` reaches every piece built on it.
- **A test names where a stray mesh comes from**: "the old meshes are still there" gave nothing to fix. The step lists each instance of the other build's meshes: its component, its tags, whether it is shown, the shop and building it stands in, its height and place. The next round (c27) named three one-instance components outside every building, one of each kind 1.2 m apart: a stand.
- **A new mesh is built in the old one's frame**: 976's gondolas are the same boxes about the same origin as 946's, so a part placed by another table's transform (the stands' `PartXf`, scaled 0.804) stands where it stood with the mesh swapped.

## The list of 2026-12-28 (list 34: `987 cars,bodies,worktop`, `RD/RDList34b.cpp`, `RD/RDList34d.cpp`, `884 cars34,rest34`)

- **A box's top is not a table's top**: twenty places laid a thing at `Size.Z` of the piece under it. Ask the piece's faces (its complex collision's triangles).
- **A cupboard may have no top**: the kitchen unit is open, and its food hung in it; no place on it is an answer, and the caller must take it (`Set` said 2 and the food was laid all the same).
- **The roof over a seat, asked from below, was the seat's own back**: leave out what is lower than a head's height over the cushion.
- **A check with a list of what may be wrong finds thousands**: `GetRests34`'s first run read barrel lids (they rest on the rim), the land's strewn branches and the wall's stones as floating. Leave out by kind, say which, and read the gaps before believing the count.
- **A body that is not drawn is not posed**: its bones read as standing up. A driver's head was "through the roof" in 28 cars of 38 that nobody saw. Pose it for the reading, or read only what is drawn.
- **A long time step goes past a line**: a car far from her steps seldom, a slow frame is half a second: at 4 m/s it went 2 m on, over its stop line on red, though it was braking rightly. Move it by no more than the room it has.
- **A new thing under an old tag is counted as the old one**: passengers beside car drivers wear the bus riders' tag, and a car passing an empty bus was "riders in an empty bus". Ask whose it is by the nearest vehicle.
- **A mirror is part of a car's box**: a limit of 215 cm for a car's width was a body's, and every car measured with its mirrors failed it.

- **A camera of the test's own can stand in a house**: pictures of the passing cars showed a wall. Trace from the thing to the camera's place first and come nearer if something is met.

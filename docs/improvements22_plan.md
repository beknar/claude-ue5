# The list of 2026-12-03: the plan (`docs/improvements22.txt`)

> "when player steps through a teleporter, she should keep her entire state ... trying to put any equipment into slot one (always the
> dagger here) should result in an error ... when zooming the overhead map with the right joystick, the main view should not change ...
> the map keys will disappear ... when picking up weapons, they should not automatically be put into a quickslot ... the zoom size of the
> overhead map should remain the same ... when the player teleports away from the dungeon back to brokenspire, the dungeon loses its state
> ... in the small towns, the towns folk do not have roles or jobs ... a palisade and gate ... a few militia men in leather armor ... in
> the spires like The Broken Tower, their location isn't indicated on the map ... in the caves, the large rocks on the ground should have
> a collision layer ... when choosing an option in the game with a, the character should not jump afterwards ... in heaven, the elevators
> don't have ceilings, panels with buttons on them or sliding doors ... when the door is closed, it should shut out the sounds of the
> city ambience ... thatch or straw houses have doors that are difficult to tell from the walls ... in heaven, the building walls are very
> flat ... use asphalt for the streets ... the vendor should be standing behind the cash register table ... the storage clerk should be
> standing behind a receptionist desk with a computer on it ... both regular and express lifts should be able to have both of their doors
> closed at the same time ... close their doors once sufficient time has passed ... some of the panels twitch and shimmer ... several
> different designs for the towers ... break up these changes into appropriate pieces, formulate a plan ... create a PR for reasonably
> sized portions ... once the PR is merged, build the shipping binary."

My readings, stated here (the list asks for no choices):
- **"Small towns" are the wilderness villages** (8 to 15 houses on terraces round a square, `P.Kind == "village"`). The six towns of the
  map are all cities now (`FRDWildTown::Style` 1, "small town", is an old term no town has).
- **"The spires like The Broken Tower"** are the wilds' landmark towers (one a 6 km square, a cave under each): reaching one marks it.
- **Slot one** stays her first weapon (the dagger for most heroes): putting anything else there is refused with a message; moving that
  weapon to another slot is still allowed.
- **"Keep her entire state" through a teleporter** covers every teleporter that changes level (the Mistgate, the circles, the boss's
  teleporter's town choice, the way back): the pads inside a dungeon already keep her (they only move her).
- **"The dungeon should keep its state and saved"**: a dungeon left by any way back comes back as it was (its layout, the monsters slain,
  the containers looted, the rings taken, the traps sprung, the corpses), in play and through a save and a load.

## What the code does now (from reading it; each PR measures before it changes)

1. **Teleporters** (`RDTownGame.cpp:646-807`, `RDList10b.cpp:92-114`, `RDMistward.cpp:684-703`): the pads inside a dungeon only move her.
   The level-changing ones call `OpenLevel`; a new pawn and combat component take only what `SaveCarry` / `GatherState` / `RestoreState`
   (`RDCarry.cpp:32-197`, `FRDCarry` in `RDGameInstance.h`) copy: the drawn weapon, torch, quick bar, stealth, effects and cooldowns. Not
   carried: run mode (`bRunMode`, the Blueprint's `RunMode`), the helmet hidden (`bHelmetHidden`, reset at `RDCombat.cpp:1021`), the
   readied ability, the block, the inventory's tab.
2. **Slot one**: `AssignQuickEntry` (`RDMistward2.cpp:258-300`) has no reserved slot; it swaps and always reports "<item> in quick slot
   <n>". The dagger is in slot one because `FillQuickSlots` (:140-163) fills weapons in list order, and it puts a weapon off the bar back
   into the first empty slot whenever `Weapons` changes (`RDCombat.cpp:844`): what the message claims and what the bar shows part.
3. **Picked-up weapons** join `Weapons`, and `FillQuickSlots` puts every weapon not on the bar into the first empty slot.
4. **A and the jump**: Jump is the Blueprint's `IA_Jump` in `IMC_Default`; menus and panels read A raw
   (`WasInputKeyJustPressed(Gamepad_FaceButton_Bottom)`: the Escape menu `RDDungeonGenerator.cpp:1312-1336`, the town's panels
   `RDTownGame.cpp:2542`, the inventory `RDCombat.cpp:2142`, the wilds' map `RDWildMap.cpp:377`) and consume nothing, so the press also
   reaches `IA_Jump`.
5. **The map's right stick**: the map zooms from the raw key state (`ReadMapZoomInput15`, `RDList15c.cpp:94-103`; the wilds'
   `TickWildMapInput`, `RDWildMap.cpp:347`). `UpdateMapScrollInput` (`RDDungeonGenerator.cpp:1377-1406`) adds a consuming context at
   priority 1000 but maps the right stick only `if (bTown)`, and builds it once: on the castle's, the caves' and the tower's maps
   (`bMapZoom15`) the stick also turns the view. Whether it also leaks in the towns and the wilds is measured first.
6. **The town map's key**: `DrawTownLegend15` (`RDTownHUD.cpp:1151-1186`) is drawn at :833, then, when the map is zoomed or panned
   (`bZoomed`, :537), :845-855 paint the margins round the sheet dark over it. The key also lists only the symbols drawn this frame.
7. **The map's zoom**: `SetMapOpen` (`RDDungeonGenerator.h:3697`) sets `MapPan = 0`, `MapZoom = 1` on every open; the wilds' `OpenWildMap`
   (`RDWildMap.cpp:332-336`) sets `WildMapMpp = WildMapOpenMpp`.
8. **The landmark towers on the map**: a tower is scenery (`WildTowerSite13`, `TickWildLandmark13`, `RDWildScenery13.cpp:1213-1269`), not a
   place: `TickWildPlaces` finds only places, farmsteads and sites; the big map draws a tower's cave only once a painting or a waystone
   fragment has marked it (`KnownCaves16`). Reaching, entering or climbing it records nothing the map draws; the minimap draws no caves.
9. **A dungeon left for the town** (`ReturnToTown`, `RDTownGame.cpp:676-702`, every way back goes through it): only `TiersOpened` and the
   start section's looted containers are kept per `DungeonKey` (`FRDDungeonSave`); `SessionSeed` is drawn from the clock at every play
   start (`RDDungeonGenerator.cpp:1860`), so every section past the first comes back with a new layout, monsters and loot.
10. **Cave rocks**: `CaveDressStep16`'s `Put` (`RDCave16.cpp:941-957`) makes one instanced component a mesh with `NoCollision`, rocks and
    shrubs alike (`hyper16.json`'s dressing).
11. **Villages**: households of 2 to 5 (`RDList15g.cpp:30-129`) spawned with no section, each at a post (the square or their door) playing
    one clip, home at 20:30, asleep 21:00-05:30 (`TickWildFarmDay`). The cities' job rounds (`SpawnTownLife`, `NextJob`,
    `RDTownLife.cpp`) need a section's tiles and paths. No wall or gate; the wilds' openables are `ARDWildChunk::FDoor`. The guards'
    fight needs a section (`FindGuardFoe`, `RDList11.cpp`). Palisade pieces exist (`s12_palisade` = Hive_Sherwood `SM_bigwall`,
    `s12_woodgate` = `SM_maingate`, the bandit palisade's ring layout; the gate design g12 "Palisade gate" in `gates18.json`).
12. **Thatch doors**: `Town.Thatch_Door` is `SM_Primitive_Door` in exactly the wall's materials (`MI_PrimitiveWood`, `MI_Rope`,
    `MI_Thatch`, `882_brokenspire_town.py:89-110`); the timber and burnt houses' doors share their walls' materials too.
13. **Heaven's lifts**: the homes' car is a 2.5 m plate (`Heaven.LiftPlatform20`), no walls or ceiling; two door leaves at each landing
    (`LiftDoors20`, `RDHeaven20.cpp:455-511`). The tower's car is a cube scaled to a plate, two cube leaves a landing (`RDTower24.cpp`).
    No button panel mesh: F opens a HUD panel. A car parked at a floor keeps its doors open for ever (no timer): both lifts start in the
    lobby open, so both can be shut only when both have been sent away.
14. **The city's sound** (`TickCitySound22`, `RDHeaven22.cpp:272-334`) plays 2D loops whose volume knows only "inside Heaven's walls";
    nothing reads "indoors with the door shut" (the interiors' rectangles and doors are `TownInt16`, `RDList16e.cpp`).
15. **Heaven's walls and streets** are flat colours (`M_HV_Surface`: colour, metallic, roughness, glow), chosen by seed among concrete,
    "stone" and a flat red "brick" (`B.Style = 7 + Seed%3`); pieces are scaled cubes merged, each face keeping 0-1 UVs (a texture would
    stretch): a world-aligned material is needed.
16. **Heaven's clerks** stand at `Inside + Across*Side*230` facing the door (`RDTownPlan.cpp:1234-1264`), the checkout at 130 with a
    blocked box to 150; the bank's keeper stands at the door's line, no desk.
17. **The tower's lobby**: the bathrooms' and closet's walls facing the lifts: a lintel in the plain material on the tiled walls' plane,
    wall ends overlapping 6 cm flush with the through wall, the core's boxes sharing faces.
18. **Tower designs**: one design (14 cells of 150 cm, storeys of 350 cm, 5 to 11 floors, the same core, corridor, bands and glass
    facade); the city's skyscrapers are a 7 x 7 plot stacking `Heaven.TowerMid` pieces, only their height varies.

## The pieces, as PRs, in this order

The small fixes first (each touches several files a little), then the dungeon's state, then the art-heavy Heaven and village PRs. The
editor and the builds are one machine's: the PRs that need them run one after another. **In parallel**: while one PR's build and tests
run, the next PR's measuring probes and stage scripts are written, and the pack meshes a later PR needs (the leather-armoured militia,
the desk and computer, the textures' maps) are surveyed by a read-only helper.

### PR 1: her state and input (items 1, 2, 5, 11) — merged, #182 (test_a22, test_a22b, test_b22, test_e22a)

- **What it found**: through the Mistgate and back her run mode, hidden helmet, ready potion and inventory tab were lost (the travel opens
  the level anew; `FRDCarry` had none of them): kept now (`884 state22`). Slot one: assigning a potion there swapped the dagger to another
  slot and said "in quick slot 1"; refused now with "Quick slot 1 always holds your dagger" (the Warrior, the Rogue, the Mage: `868 slot22`).
  A found weapon went to the first empty slot whenever her weapons changed (`FillQuickSlots`): with `rd.FoundAuto22 1` it still does, by
  default not (a tome's spell still joins the bar). A chosen in the Escape menu jumped her 103 cm (the press reached the Blueprint's
  `IA_Jump` once the game took the keys again); with the guard 0 cm, the inventory's A too (`868 ajump22`).
- **PR #182's review**: a found weapon she had placed lost its slot at every death (the drop took it out of her weapons, the take-back no
  longer filled the bar): it remembers its slot (`QuickHome22`). The pad's Y started on slot one and was refused at its first press: it
  starts on slot two and passes slot one by, as a learned ability's first free slot does. The A test asserted nothing of the old rule: with
  the guard off the menu's A jumps her 103 cm and the inventory's (A held while B shuts it) 95 cm; with it 0 and 0.

- **Teleporters keep her**: `FRDCarry` gains run mode, the helmet hidden, the readied ability and the inventory's tab; `RestoreState`
  sets them after the armour is worn again (`SetRunMode`, the helmet's sections). Every other bool of her combat component and character
  is listed and either carried or said why not.
- **Slot one**: `AssignQuickEntry` refuses anything but her first weapon in slot one ("Slot 1 holds <weapon>"), before any swap or message;
  `FillQuickSlots` keeps slot one hers.
- **No found weapon on the bar by itself**: `FillQuickSlots` places only the hero's own weapons and learned spells; a found weapon goes
  there only when she puts it there. The rule in `.claude/rules/mistward.md` and `868 quickbar` change with it.
- **A chooses, nothing jumps**: a consuming context at priority 1000 takes A and Space while any menu or panel is open and until A is let
  go after it shuts; `StopJumping` on close.
- Tests: `868 state22,slot22,pickup22,ajump22` (through the Mistgate and back: run mode and helmet kept; slot one refused, the bar read
  back; a found weapon not on the bar; a panel chosen with A: her height unchanged for 1 s after).

### PR 2: the maps (items 3, 4, 6, 9) — merged, #183 (test_f22a, test_f22b, test_g22c)

- **What it found**: the castle's map turned her view under the stick (its context mapped the stick only in the towns): with the look ignored
  while a map is open and the stick in every zooming map's context, 0 degrees in the castle, the town and the wilds against 67, 26 and 5
  with the map shut (the stick zooms: the castle 1.0 to 0.5, the town 1.0 to 2.0, the wilds 5 to 58 m a pixel). The town's key lay under the
  dark margins of a moved map (a picture's step 0.0 inside it; drawn after them 12.3). The zoom is kept on opening again; the wilds' first
  opening of a play took the variable's start (25) until it was fixed. A landmark tower within 300 m is found in 2 to 6 s, said, and drawn on
  the big map and the minimap (none with `rd.TowersFound22 0`).
- **PR #183's review**: ignoring her look under every open map took the castle's mouse look away under its map, an overlay she fights
  under: the look is ignored only where the map takes the controls (the towns', the wilds', a map with its pointer); under the castle's map
  the stick zooms (1.0 to 0.5) and turns nothing, the mouse turns her 25 degrees. A town map opened again at a kept zoom is centred on her;
  `RestartPlay` starts the maps at their first zoom; the key is drawn last only where it stands beside the sheet (inside it on a narrow
  screen it would cover her arrow); a possession lets go of the look flag; a found tower is saved at once. The wilds' steps found the loading
  cover up past its minute under `rd.LoadingCover 0`: the switch now lifts a cover already up.

- **The stick zooms, the view stays**: the right stick mapped in the consuming context on every map that zooms by it, and the look input
  ignored while a map is open. Measured first on each kind of map (town, wilds, castle, cave): her control rotation before and after 2 s
  of the stick.
- **The key stays**: the key drawn after the dark margins, listing every kind of symbol the town has (not only those in view).
- **The zoom kept**: opening a map keeps its zoom (`MapZoom`, `WildMapMpp`) and recentres on her; C / R3 still resets.
- **The towers marked**: coming within 500 m of a landmark tower (or entering its cave) adds it to the towers found (saved), with a
  "Discovered" line; the big map and the minimap draw it (the tower's symbol, its name).
- Tests: `884 map22 -Light` (the stick, the key while panning, the zoom kept), `888 map22,tower22 -Light`, `868 map22`.

### PR 3: the dungeons kept, the caves' rocks (items 7, 10) — merged, #184 (test_l22r, test_k22c)

- **What it found**: into the castle by the Mistgate, the start set cleared but three and the next set east cleared whole; back to
  Brokenspire and in again: the same session seed, 148 containers looted, 239 rooms seen, 24 monsters killed, each set's whole progress as
  she left it (46 rooms seen of 46, 71 chests looted of 71, 11 killed of 14; the east set cleared), the 3 she left alive standing and none of
  the dead, a looted chest's lid open (41 cm from its shut place), and no "SET CLEARED" or "TIER 2 IS OPEN" again; saved in the castle and
  loaded, the same; with `rd.KeepDungeon22 0` a new seed (the old rule). The caves' rocks: the start set's 6 tall rocks in its rooms are solid
  (blocking her, the camera passing), each against its wall, laid after the furnishing over tiles that leave the room's floor whole: walked at
  from the room's middle she stops 1.1 to 1.4 m from its middle and a trace down meets it; with `rd.CaveRocks22 0` she walks through to it.
  The tunnels' 653 boulders inside the walkable band are no longer laid. The start room's way out (`cave21exit`) and `cave16` pass; the
  tunnel walks are held 1 to 4 times a run, as in list 21, never within 49 m of a solid rock (TODO.md).
- **PR #184's review**: only the kills of a kept set had been laid back, so a cleared set counted as all to do and was cleared again (its
  notice and sound on every return): each set's whole progress is kept. `RestartPlay` forgot the kept rooms. The rocks had been laid before
  the furnishing, a chest could go into one, and a one-tile neck's walls cancelled to no way at all: laid after the furnishing over the tiles
  their box covers, straight walls only, the room left in one piece. A rock passed for the start room's wall for its way out. The keep test
  read back what the restore wrote: it counts the living monsters, reads a lid where it stands and the notice. The run after it found the
  tiers opened afresh on her return ("TIER 2 IS OPEN" again, and their bosses laid alive): the tiers open and each encounter's dead are
  kept, and the kept tiers open quietly.

### PR 4: the towns' looks (items 14, 15) — merged, #185 (test_q22, test_q22f)

- **What it found**: Heaven's buildings in all nine facings (homes in five: brick, plaster, stucco, painted, a facade's plaster; shops and blocks in theirs),
  every wall piece of the nine textured (`M_HV_Surface22`), the roads' asphalt grained (a step of 8.2); each home's wall in its picture at
  9 m grained at 3 % of its brightness or more. The draw first gave the homes only three facings (the seed times a constant kept its
  pattern: a CRC draws them all), and a facing the level has no pieces for falls back to the three of before. The doors: darker stains
  read the same as plain on the houses' dark walls in shade, and the thatch house's door is a curtain of thatch whose frame alone is wood
  (a capture of the three side by side): the doors are painted (timber green, stone blue) and the thatch house's is the timber door's
  planks painted red in its own box; told by hue from their walls at noon in clear weather, the thatch houses' 0.12 against 0.05 plain
  (0.16 to 0.24 against 0.01 in the run before), the timber's 0.07 against 0.02, the stone's 0.11 against 0.06. The wilds' farmsteads
  and villages lay the same doors.

- **Heaven's surfaces**: a world-aligned master (`M_HV_Surface22`: base colour, normal and ORM sampled in world space by the face's
  normal, a tint and a tile size) and its instances from the packs' textures: plaster facades and white and red plaster (BalkanStreet),
  stucco and the wall with a trim (Checkpoint), concrete and brick (Mod_Building_01, BalkanStreet), painted and tiled walls
  (SilentZonePack), asphalt and pavement (Scene_RoadsideConstruction, Mod_Building_01). The buildings' styles by kind: brick houses,
  concrete offices and towers, plaster, stucco and painted shops and flats; the streets asphalt, the pavements tiled. `908 rebuild` keeps
  the pieces' names, only their materials change (the merged boxes' material slots).
- **Doors that read as doors**: the thatch, timber and burnt houses' doors take a darker stained wood and iron bands (copies of their
  materials with a tint, or the reinforced door's leaf), measured in pictures of each style's door against its wall by contrast.
- Tests: `884 looks22 -Light` (pictures of Heaven's streets by day, each style, the material on each piece read back; the doors'
  contrast in each style), `884 heaven,heaven19_fps -Light` (the frame rate in the same place before and after).
- **Its review (before the PR)**: a level without the new facings' pieces would have laid Heaven's buildings with no walls (they fall back
  now); `957 facings` deleted and remade meshes the open level used (made once now); the wilds' houses laid their doors from the piece
  directly and kept the old ones (they take the painted ones); the doors' test averaged the three kinds and could pass with the thatch door
  unpainted (it reads each kind, the thatch house's above all); a door the stage painted nothing on is an error. `hk.materials()` is shared:
  the fortress's office tiers wear the same concrete and brick, textured now (`868 fortress26` run with this list's changes).

### PR 5: the lifts (items 12, 18, 19) — merged, #186 (test_q22)

- **What it found**: a Heaven home's lift: its car of 18 parts round the platform (2.5 m to its lit ceiling), the street's doors open
  202 cm, kept open while she stands in the doorway or in the car, shut 3.0 s after she steps away (3 s set, the gate at the car's floor
  shut too); F at the landing ("open the lift's doors") or the panel's own floor (OPEN) opens them; ridden to the roof the car stays on the
  platform (0 cm off over 30 samples; 14 cm before), the roof's button alone lit, its leaves easing shut over 6 to 16 frames before it
  leaves; hidden 40 m off. The tower's two lifts both shut by themselves (3.1 s), their cars' doorways on the landings', the express opened
  by F; the lobby's faces on one plane: 0 of 1288 boxes drawn (1363 pairs as laid), no seams.
- **Its review (before the PR)**: she could be shut in at her own floor with no way to reopen from the panel; the tower car's doorway was
  centred on the shaft, 67 cm off the landing's; the car's leaves snapped shut in a frame and at the roof it left at once; the inset opened
  seams; the cars cost and drew at any distance; several tests read what could not fail (all fixed, the tests measuring each).

- **A car that is a car**: the homes' and the tower's lift cars get walls on three sides, a ceiling with a light, a handrail and a panel
  of buttons (made from boxes as the platform, with a lit button a floor), moved with the platform; sliding doors on the car as well as
  at the landings, opening together.
- **Doors that close**: a car standing at a floor shuts its doors after 6 s with no one in the doorway, and opens them when called or used;
  each lift's doors are its own, so both of the tower's lifts can stand shut at once.
- **The panel**: F on the car's panel opens the floor panel (as now), the buttons on the mesh lit for the floor chosen.
- **The lobby's shimmer**: the probe of list 21 (coplanar faces of different materials) run on the tower's lobby first; the lintels in the
  tiled walls' material and thickness, the wall ends stopped at the through wall's face, the core's boxes without shared faces. Pictures
  with and without.
- Tests: `884 lift22 -Light` (the car's parts move with it, the doors shut by themselves, both lifts shut), `884 tower22,tower24_lifts
  -Light`, `884 shimmer22 -Light` (the probe on the lobby, 0 pairs).

### PR 6: Heaven inside (items 13, 16, 17) — merged, #187 (test_r22, test_s22)

- **What it found**: 13 clerks in Heaven's shops, stores and bank, each at its post behind its counter after a minute at noon (0 cm off, facing
  it); the bank's reception desk (2.0 by 3.1 m) with its monitor, keyboard and computer laid 1.6 m off the door's line, its keeper 16 cm
  clear behind it facing the door, F before the desk opens her storage ("open your storage"), her capsule swept from the door to the
  vault's chest losing nothing on the way; in the street the city's sound at 1, inside a home with its door shut 0.15 (its loop 1.275 ->
  0.191), easing through 0.4 on the way down and 0.75 on the way up; the door open 1; the old rule (`rd.CityHush22 1`) 1; in Closed Structures inside a home's level
  0.15, out again 1.
- **Its review (before the PR)**: the bank's desk had been laid over whatever stood there and could reach the door's line, its keeper
  stood inside it (a fixed 1.1 m behind a desk 2 m deep), an inner door opened brought the city back, the hush jumped instead of easing and
  a horn sounded the moment a door opened, and the tests read back their own constants (all fixed, measured on the world).

- **Behind the counter**: each shop's clerk stands behind the checkout's register, facing the shop, the tile behind it kept walkable;
  measured where they stand first.
- **The bank's desk**: the bank's keeper behind a reception desk (`Office_Environment`'s reception table) with a computer (monitor,
  keyboard, PC) on it, facing the door; F reaches the keeper over the desk.
- **The city shut out**: the city's loops ducked (to 15 %) while she is inside a building whose doors are all shut, eased over half a
  second; open a door and they come back.
- Tests: `884 clerk22,bank22,hush22 -Light`.

### PR 7: tower designs (item 20) — merged, #188 (test_q22)

- **What it found**: Heaven's nine towers in five designs, 4 to 18 floors (12 m to 167 m); one of each entered by its door: each level's
  design, floor cells (12 to 16), floors and storey (340 to 380 cm) as its table says, every room 3 m deep or more, its facade's boxes laid
  (Curtain's glass none, Spire's 4602), both lifts serving every floor; in the street every pair of designs drawn with different meshes or
  materials (10 pairs), each tower's footprint, storeys and top as its design's, all under the research tower (378 m against the plan's
  236 m at most); the first 40 seeds draw all six designs.
- **Its review (before the PR)**: the Loft's 10 cells left 1.5 m rooms; a Spire could stand over the research tower; the window pictures
  were taken at the old storey; the test compared values from the same functions; and every design was the same glass tower from the
  street (all fixed, measured against the table and the instances drawn).

- Six designs, chosen by the tower's seed: the floor's size (10 to 18 cells), the height (5 to 30 floors), the storey height, the floor's
  plan (the ring corridor, an open plan round the core, a central atrium, offices along a spine), and the exterior (the glass curtain,
  ribbon windows in concrete bands, brick with punched windows, a stepped top with setbacks). The city's skyscraper takes the same design
  from the same seed: its stack and materials match its tower level. The lifts, stairs and way out are laid by each design.
- Tests: `884 towers22 -Light` (one tower of each design entered, its floors walked by stairs and lift, a picture outside and in).

### PR 8: the villages' palisades and militia (item 8, part 1) — merged, #189 (test_x22w)

- **What it found**: Windholt (the terraced village nearest Brokenspire): a ring of 219 logs 33 m past its terraces' pads and walls, every log 3.5 m
  or more over the ground beside it and none floating, three gates of timber (g12) where its three roads cross, no road's bed under a
  log; rays across the ring at 1 m and 3 m meet the wall all round (312 of 312) but at the gates, its band and gates' ways bare of plants
  in every chunk however they are laid; the gate shut by F from 1.5 m outside and inside (its leaf 0 degrees in 0.7 s of the game's time,
  spanning 4.2 m), a ray and her walk stopped by it (49 cm short), opened again by F both ways, the gate laid again shut after every
  chunk is laid again (no log, gate or militiaman doubled). Two militia at each gate on the Viking bodies, their tunics dyed leather brown:
  swords by day, the first of each pair a lantern by night; a monster 15 m out killed in 13 s by the nearest gate's two, who go back to
  their posts; one killed in the fight drops his sword, stays dead and is not laid again.
- **Its review (before the PR)**: a militiaman killed in a fight stayed fighting, crossings merged into one gate left logs across a road,
  the wall stood low on slopes, the militia slid along a shut palisade, plants grew in the gate's way from chunks laid later, the shut
  state was not saved and travellers walked through a shut leaf, and the tests could not fail on these (all fixed, measured).

- **A palisade round each village**: a ring of the bandit palisade's logs at the terraces' edge (about 90 m), turned along the ring,
  set on the ground, with a gate (the palisade gate's frame and leaf) where each road crosses it; the gate opens and shuts with F as a
  wild door. The roads, the ramps and the farms round it are measured clear.
- **Militia at the gates**: two militiamen a gate in leather armour (a body chosen from the packs in a lineup), with a spear or a sword,
  standing guard by day, with a lantern at night, and fighting what attacks the village (the guards' fight without a section).
- Tests: `888 palisade22,militia22 -Light` (the ring closed but at the gates, she walks in by a gate, the gate opened and shut, the
  militia at their posts and fighting a monster brought to them).

### PR 9: the villages' work (item 8, part 2) — merged, #190 (test_x22w)

- **What it found**: Windholt (the terraced village nearest Brokenspire): its places of work (well 4, cart 3, talk 10, benches 2,
  woodpile 2, oven 3, anvil 1, fields 8, pen 3), none on a house's pad or within 2 m of another; its 50 people (31 grown-ups in 7 trades and
  the elder, 19 children); over 12 minutes of the game's time (3 real at x4) every grown-up worked three kinds or more (a farmer cart, field,
  pen and well; the smith anvil, cart, woodpile and well), 2281 places reached and 2 puts, no villager standing on its walk clip, none
  walked through a piece or water, the children at play; at 21:30 all 50 indoors and asleep; with `rd.VillageWork22 0` all 50 back at their
  old posts on their old clips in 4 s. The grid built over 2 frames, 4 ms in all (2.5 ms the most in a frame).
- **Its review (before the PR)**: villagers walked in place after a glide, the grid's rebuild was a hitch, a path had no reachability test,
  water and doorways were not in the grid or the places' rules, the switch-off and the obstacles were not measured; its runs found the puts
  (the capsule's sweep) and the places always taken (all fixed, measured).

- **A round of work for each villager**: a role by household (farmer, woodcutter, smith, baker, herder, fisher where water is near, the
  elder, children), work spots laid in the village (the well, a woodpile, an anvil, an oven, the fields beyond the houses, the pens), a
  day of jobs from the city's round at a smaller scale (each job a spot, a clip and a time), walked over the wilds' ground; asleep at
  night as now.
- Tests: `888 villagework22 -Light` (every villager has a role and at least three kinds of work in a day; each reaches its spots; none
  stands still more than its job's time).

### PR 10: the Shipping package — merged, #191 (builds\list22)

- `869`, the full cook and `package_mistward.ps1 -Test` into `builds\list22`, with this list's runs where they reach the package.

## Review of the plan (2026-12-03)

- **Order**: PR 1 and PR 2 both change the consuming input context (`UpdateMapScrollInput`): one after the other, PR 1's context for A
  built so PR 2 adds the stick to it. PR 5 and PR 7 both change the tower level's lifts and walls (`RDTower24.cpp`): PR 7 after PR 5, its
  designs laying PR 5's cars. PR 7 also takes PR 4's materials for its exteriors: after PR 4. PR 8 and PR 9 both lay things in the
  villages: PR 9 after PR 8, its work spots kept inside the palisade.
- **The towers' sizes**: the city's skyscraper is a 7 x 7 plot of 3 m tiles (21 m) and the tower level is captured round it: a design's
  floor is 10 to 14 cells of 150 cm (15 to 21 m) so it fits its plot; the plot is not changed (the town plan's other buildings are
  unchanged).
- **The dungeon's state is the largest risk**: whether a section is made from the seed alone (its tier, the hero, the time) is measured
  first: two plays with one seed, the sections compared. What is not made from the seed (the random draws of loot in play, a monster's
  wander) is saved as it is, not regenerated.
- **What the A fix must not break**: the menus read A from the key state, which a consuming context does not change (the map's stick
  zoom already relies on it): the context takes only the action, and the jump.
- **The cost of the new surfaces**: a world-aligned material samples its textures three times (one per axis); measured in Heaven's
  street and in a home before and after, with and without (`rd.Surface22`), as the earlier lists measured their looks.
- **The lift car's walls and her capsule**: the car's walls are moved with it and must not push her or catch the shaft's glass: no
  collision on the walls (the gates hold her as now), collision on the floor only.
- **The village work without a section**: the villagers walk straight over `WildGroundZ` as the farm folk do; their spots are laid where a
  straight walk from the door or the square is clear of the houses' and the palisade's boxes (measured: each spot walked to in a test).
- **The leather militia** are chosen from the packs in a lineup picture (the Vikings' lighter bodies, the medieval packs' leather
  armours) before PR 8's code: a read-only survey of the packs' bodies starts while PR 1 runs.
- **Saved maps**: PRs that add a UPROPERTY to the generator need a full cook in the final package, as before; `-SkipCook` only for fixes
  without one.

- **What it found**: from main after PR 9 (`d76d777`): `869` gave this list's new materials their usages (the Viking cloth's
  `used_with_clothing`, the textured surfaces, the painted doors, the lift cars', the militia's dye), then the full cook and the Shipping
  package (30.9 GB) and its 29 runs, every one with no crash report: the menu, the town, the castle and its five dungeons, the open
  fortress, the caves and the cave tower, the horse, a village (Windholt, its 50 people at work), the cities (Vel Morrath, Ashenreach,
  Graymourne with and without its fog, Kethrys Spire, Heaven), the tower level, Closed Structures, the console, the hero menu both ways,
  the windowed and borderless displays, and the 45-minute wilderness walk (3.85 km in 20 minutes, 86 to 91 frames a second, in use
  7,434 -> 7,286 MB, committed 11,236 -> 10,735 MB, no hit points taken). `display20f` (Fullscreen at 2560 x 1440) failed once in the
  sequence (the monitor stayed at 3840 x 2160, after the hero menu's runs) and passed run alone (the monitor switched to 2560 x 1440); list
  21's package had passed it in sequence (TODO.md).

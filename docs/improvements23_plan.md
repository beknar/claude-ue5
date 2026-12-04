# The list of 2026-12-03 (the second): the plan (`docs/improvements23.txt`)

> "in the wilderness, there is no way to get inside the waystations ... in heaven, all of the floors and walls are a single color with no
> texturing, and they are too reflective and somewhat blinding ... the asphalt shines and shimmers ... many textures on the outside of
> buildings in heaven shimmer or move back and forth ... some outside of building textures in ashenreach shimmer with particle effects ...
> all of the vendors in the town square have the same name and model ... shops with sleeping bags inside the shop ... hotel layouts are
> unnatural ... office layouts ... suburban house layouts ... clinics ... banks ... markets ... apartment layouts ... the gear shop ... the
> barracks ... the exit of the cave should appear on both the large map and the mini map ... a depression that goes a few feet and then has
> darkness at the end ... columns of light in the distance that can be seen at night ... what are they ... there should be monsters that
> guard every dungeon entrance ... the chapel before the dungeon entrance has pews that are far larger than any pews ... flat black slabs
> with a shimmering exterior that the player can walk through ... break up these changes into appropriate pieces, formulate a plan ...
> create a PR for reasonably sized portions ... once the PR is merged, build the shipping binary."

The reference plans (read only, `I:\game assets\3d unity samples\`): `architectural-floor-plan-drawing.jpg` (a very small hotel: four
guest rooms with private baths off a central hallway, reception and lobby seating, a storage closet at the hallway's end, the stair and
lift at the front corner), `office-floor1.jpg` and `offoce-floor2.jpg` (72 x 52 ft: conference rooms A and B, a cubicle area of twelve
desks, two private offices, a break room, women's and men's restrooms, an electrical closet, the reception and lobby with the lift, a
stairwell and a storage / server closet; the second floor a datacentre with three conference rooms), `house-plan1.jpg` (a garage, an entry
from a porch, the living room, the kitchen with an island, the dining area, a master bedroom with its bath and walk-in closet, two more
bedrooms, a second bath, a laundry), `clinic-floorplan1.png` (60 x 36 ft: a corridor the whole length, four exam rooms, a procedure room and
an office on one side; the waiting room, reception, a restroom, storage, a lab and the staff break on the other), `bank-floorplan1.png` (64 x
40 ft: the lobby with a queue, a vestibule with the ATM, the teller line behind a counter, the vault and safe deposit, two offices, the
manager's, a conference room, the break room, two restrooms), `small-market1.png` (64 x 40 ft: the sales floor with produce along a wall,
four aisles of gondolas, a freezer, dairy coolers along the back, two checkouts by the automatic entry, a deli counter; behind, receiving and
stock with its overhead door, a walk-in cooler, an office, a restroom, the utility room), `apart-building-8floors.png` and
`apart-building-1unit.png` (120 x 64 ft: a corridor the length of the building with a stair at each end, four units each side mirrored; a
unit 30 x 28 ft: the living room, the bedroom, the kitchen, the entry and dining, the bath, a closet), `small-repair-shop1.png` (64 x 40 ft:
three service bays with lifts and overhead doors, the workbench, parts, the mechanical room, the customer lobby with its service counter,
the office, two restrooms, the break room with lockers), `barracks1.png` (84 x 48 ft: a corridor the length with exits at both ends, eight
two-person rooms of two beds, a desk and two lockers, the latrine, the showers, the day room with a pool table, the entry with the CQ desk,
the laundry).

My readings, stated here (the list asks for no choices):
- **The waystations** are the wilds' structure site `waystation` (`sites12.json`): an inn by a road with its sign, well, trough and cart.
- **"Suburban houses" and "apartments"** are both Heaven's homes (`TK_Home`, today one kind: 3 storeys on 4-6 x 4-5 tiles). The smaller
  homes become houses (one storey, the house plan, a garage on the street side), the larger apartment buildings (the eight-unit plan:
  a corridor down the middle, a stair at each end, units both sides; 3 to 8 storeys by the building's draw). Their footprints grow to the
  plans' sizes (a house 6-7 x 4-5 tiles, an apartment building 11-13 x 6-7), so Heaven lays out anew.
- **The towers "should follow" the office plans**: the tower level's floors become office floors after the two drawings (reception and
  lift lobby by the core, conference rooms, a cubicle area, private offices along the windows, restrooms, a break room, a closet; the
  data floor as the second drawing), their size by the tower's design as now (12 to 16 cells). Heaven's office blocks (3 to 5 storeys,
  `TK_Office`) take the same plans at their size.
- **"Markets, grocery stores, etc."**: the market (`TK_Store`) and the nine shop kinds (`TK_Shop`) take the small market's plan (sales
  floor, aisles, checkouts by the entry, a back of house); the grocery keeps its coolers and deli, the other shops their own goods on the
  gondolas.
- **The gear shop** (`TK_Smithy` in Heaven, "GEAR SHOP") takes the repair shop's plan: the bays are the workshop (the bench, vice and
  bin of today stand in it), the customer lobby holds the service counter she trades at.
- **The barracks** is Heaven's SECURITY (`TK_Barracks`).
- **"Columns of light"** is a question: answered from the code (below) and the screenshot, nothing changed unless the answer shows a
  fault. They are the beacon stones' beams (`landmarks15.json`'s `beacon` landmark, a 700 m cylinder 5 m wide, additive, glow 6, shown
  only at night, never culled): one stands on every beacon stone of a mountain, peak, glacial, arctic, hill, canyon or mesa region within
  22 km. Working as designed; the report says so and offers a change.
- **"Monsters that guard every dungeon entrance"**: the six cities' dungeon halls (Brokenspire's Mistward Hall has them already) and the
  wilds' cave mouths under the landmark towers. The tower level's lobby is no dungeon and gets none.
- **The black slabs** are found by looking at them first (the survey's reading: the dungeon's `Debris`, `SM_Debris_01`, laid with no
  collision in the burned houses and the dungeon's rooms); whatever piece the pictures show is given collision everywhere it is laid.

## What the code does now (from reading it; each PR measures before it changes)

1. **Waystations** (`sites12.json:154-156`): the house part is `p=house;wild=1;s=0.8`, and the village house meshes carry 0.8 already
   (`WildPieceScale`, `916`'s `WILD_HOUSE_SCALE`): the house is laid at 0.64, and `FitWildHouse` (`RDWild10.cpp:62`) gives a house under
   0.75 no inside (`bInside`: no door to F, no floor, furniture or Closed Structures room). The trapper's cabin (`:150`), the abandoned
   village (`:171`) and the witch's hut (`s=0.7`, `:168`) are shut the same way.
2. **Heaven's interiors**: every building's floor and storey slab is `<facing>.Floor`, one box in `MI_HV_White` (flat colour 0.82, roughness
   0.45, no texture); the inside of a wall is the outer facing's material (concrete, brick, plaster, tiles...); the ceiling the slab's white
   underside. Lights are steady white; `MI_HV_LightPanel` glows at 6 (ceiling panels, lamps); nothing caps the exposure indoors.
3. **Shimmer**: `M_HV_Surface22` (`heaven_kit.py:145-199`) lays its textures by the absolute world position (`WorldAlignedTexture`);
   Heaven stands 110 km out (x, y about 1.1e7 cm): the texture coordinate's float steps about 1 cm, the mips flip and TSR's jitter makes
   it swim. The asphalt's normal has sharpened mips (`TMGS_Sharpen4`) and an unscaled roughness. Under the streets the drawn ground
   (`TownGround`) still runs with its cobble bumps up to +2.5 cm against the asphalt's top at +2 cm: they fight in depth. Wall boxes 302
   cm on a 300 grid overlap 2 cm on one plane.
4. **Ashenreach**: no material moves; four open forges stand 2 m inside the square's corners beside the buildings with sparks, smoke and
   a shadow-casting light flickering at 0.25, fire baskets with shadow-casting lights flickering at 0.18 by the barricade and the square.
   Which effect the user saw is found in pictures first (a flickering shadowed light on a wall, sparks landing on walls, smoke).
5. **Heaven's square vendors**: no `Heaven.Stalls` keepers exist (`953 vendors21` makes the medieval cities' only), so all twelve kiosk
   keepers and the market's trader fall back to Heaven's one trader, "Lydia Marsh" on `Old_gangster_Full_04`. Nothing records a gender.
6. **Sleeping bags in shops**: only townsfolk and children are residents; a keeper's home is its workplace, and `AssignTownBeds`
   (`RDList10d.cpp:141-192`) gives it a bed there or a bedroll at its post.
7. **Layouts**: every ordinary town building is one room the size of its footprint, no inner walls or doors (`RDTownPlan.cpp:885-915`);
   Heaven's upper storeys are furnished tile by tile (`FurnishStoreys20`); the hotel has no beds at all; the clinic is a Barracks room
   (beds). The tower level (`RDTower24.cpp`) already plans each floor on 150 cm cells with walls wherever two spaces meet, a door per room
   to the corridor, and furnishes offices, cubicles, meeting rooms, baths (`Tower.Toilet`, `Sink`, `Partition`...), closets, a café and a
   data floor: the town's buildings will be planned the same way.
8. **The cave's exit** (`RDCave21.cpp:205-275`): a dark cylinder 4 cm thick on the cap's face or 10 cm before a wall, no collision; neither
   map draws it.
9. **Guards**: `SpawnTownGuards` (`RDTownGame.cpp:947-975`) returns unless `bTownHome`: only Brokenspire's hall is guarded. Ashenreach's
   furnace hall holds its gate, a light and two furnaces.
10. **The cathedral's pews**: the nave is a `Chapel` room, so `Furnish`'s generic chapel lays its altar and pews (`RDSection.cpp:1765-1802`),
    and the cathedral's own pass lays `Cathedral.Pew` rows over them (`RDTownPlan.cpp:1896-1931`; each room's footprints reset in between).
    `892` scales the pew mesh uniformly to 4.5 m long (`scale=450/max(lx,ly)`): 2.2 times its height and depth.
11. **The slabs**: `Debris` (`SM_Debris_01`, `770`, `collision=False`) is laid in burned houses (`RDTownPlan.cpp:1587-1596`, `AddPieceAt(...,
    true)`) and along the dungeon's walls and floors (`RDSection.cpp:2030, 2097-2109`).

## The PRs (in this order)

One editor and `build_cpp.ps1` with the editor closed: the worktrees let the code of several PRs be written and compiled at once, their
tests then run one after another in the main tree's editor.

### PR 1: waystations, the cathedral's pews, the beams (stages `924 sites`, `892 pews`) — merged, #192 (test_a23, test_a23w, test_c23a, test_d23a, e23, f23, g23)
- **Waystations and their like enterable**: the house part's own scale taken out (`s=1`) for the waystation, the trapper's cabin, the
  abandoned village and the witch's hut; the parts round each house (the sign, the chest, the well) moved out where the grown house
  would stand on them (measured on the laid site's boxes). `924 sites`. Test `888 waystation23 -Light`: at a waystation she walks to the
  house's door, F opens it, she walks in (her capsule inside the house's floor), Closed Structures takes her into its level and back; one
  of each other kind the same; no part's box inside the house's.
- **The cathedral's pews**: the nave furnished once. The generic chapel's draws are still made (run dry, as `TentDry18`), so every later
  container keeps its place; its `Chapels15` record (the pews' behaviour, `RDList15c.cpp:111`) is made from the cathedral's own pews. One
  set in rows facing the altar, the altar at the nave's front (the choir's end); the pew a real pew's size (`892`: the mesh at its own scale,
  about 2 m long, two or three to a row a side). Test `884 pews23 -Light`: one set (no two pews' boxes overlap), every pew 1.5 to 2.6 m
  long and 0.8 to 1.2 m high, all facing the altar, the altar before them; the town's containers in the same places as before (their
  list against the old build's).
- **The beams**: no change; the report names them from the screenshot (thin, white, night only, several km off, on high ground) against a
  picture of a beacon stone's beam at night from 3 km, and the other candidates ruled out (the lookouts' lamps, the lighthouse lamp, the
  Kethrys windows).
- **What it found**: the waystation's house part at `s=0.8` on the wild houses' own 0.8 was laid at 0.64, under `FitWildHouse`'s 0.75, so it had
  no door, floor or inside; the trapper's cabin, the abandoned village and the witch's hut likewise. Grown back to 0.8, the parts round each
  house stood in it: they were moved out (the sign, trough, chest, firewood, the witch's charms and dead trees on an arc, the village's ring
  16 to 18 m), the cabin's fur rug (14 cm under the eaves), and a structure's spike traps, drawn 6 to 12 m round its middle, stood 1 m and
  5.5 m inside the cabin's and the witch's hut's houses (moved on along their way out until 1.5 m clear: `OffHouses23`, the draws
  unchanged). The editor crashed in `888 waystation23` (c23g) in Lumen's mesh cards after bursts of "InverseFast ... non-invertible", each
  about 20 ms after a palisaded village's palisade was laid: no wild mesh is laid with a zero or NaN scale or place now (`RDLaySane23` in
  the palisade, `LayRuinPiece`, `LayWildPiece`, `FitWildHouse`, its colliders 5 cm at least on every axis), each refusal logged. The nave
  (e23a): 186 pews, one altar, no two overlapping, all facing it, the town's 468 containers in the same places both ways. With `892 pews`
  the pew is at its own size in both builds, so the old nave (`rd.Pews23 0`) no longer shows 4.5 m pews overlapping (38 pews, 215 cm,
  none overlapping); the step reads the old fault as pews not facing an altar before them (`not_facing`, `altar_not_before`: 59 and 24).
  The beams: no change (the plan's reading). Passed in g23.
- **Its review**: the pews' skipped draws are made dry (the plan's review), or every container of the town moves; the chapel's record
  is made from the cathedral's own pews. The test held the old generator's handle across the game's load: `SystemLibrary.is_valid` on it
  raised "Cannot nativize" instead of returning False (d23a) and the step measured nothing; every world, generator and pawn is read anew
  after a load.

### PR 2: the black slabs collide (no stage) — merged, #193 (test_a23, test_a23m, test_c23a, test_c23f, test_d23a, test_d23f, e23, f23, g23)
- **Found first**: `884 slabs23` pictures the burned houses' laid `Debris` and `Town.CharredBeam` close, lit, named, and the user's
  "flat black slab with a shimmering exterior" is matched to one (or both); `868 slabs23` pictures the dungeon's (`RDSection.cpp:2030,
  2097-2109`, `FurnishWalls`' lists at `:1841`, `:1956`).
- The piece found gets a hidden box over its bounds where it is laid (`AddMeshBoundsCollider`, as the windows), in the town and the
  dungeon, its tiles not marked blocked (no later placement refused, the layout unchanged); none laid across a lane or a doorway (such a
  one keeps no box: counted and reported). Tests `884 slabs23 -Light` (a swept capsule at every such piece in five burned houses stops),
  `868 slabs23` (the same in the start set and a generated set).
- **What it found**: both suspects are laid with no collision: `Debris` (`SM_Debris_01`, a slab 1.4 by 1.2 m and 28 cm thick) in the
  burned houses and the dungeons, `Town.CharredBeam` in the burned houses. Which one the user meant is judged from the close pictures
  (`slabs23_<kind>_<n>`) and is not settled: both collide (a hidden box over each laid piece's bounds, `rd.Slabs23`, no tile blocked).
  A lane exception at first left the beams lying on the burned houses' lanes without a box; there is none by default now
  (`rd.Slabs23Lane` 0: a piece 27 cm high is stepped up onto), only a doorway's tile or a stair keeps none. The burned houses are the
  plan's draw (4 in e23's town, 1 in f23's): the step builds the town on up to six seeds until three burned houses hold pieces. d23a:
  242 laid, 225 boxed, 17 on doorways; the castle's start set 70, all boxed. Passed in g23.
- **Its review**: a PR of its own, both suspects pictured, a bounds box with no tiles blocked (the plan's review). A sweep that met only
  other things is no verdict (`868 slabs23`).

### PR 3: the cave's exit a recess, on both maps — merged, #194 (test_a23c, test_c23e, g23)
- `TickCaveExit21` builds an alcove: a floor, two side walls and a roof of the cave's rock, colliding, 1.5 m deep, the dark plane at its
  back and a black card before it so its end reads as darkness. At a capped opening the alcove goes into the opening (the cap pushed back
  1.5 m, after a trace shows the opening's tunnel is free that far; else the alcove's depth is what is free, 0.9 m at least); at a wall
  (no opening) the alcove is framed by rock standing out 1 m round a 1.5 m hollow, so from the room it reads as a depression in a rock face.
  The planner is not touched. F at its mouth leaves as now.
- A mark on the minimap, the tactical map and the painted map (`GatherPois`, a new kind, a mark number of 7 or more by `MistMark`, a
  branch in each drawing), once its room is discovered. Test `868 caveexit23 -lv caves`: the depth traced (1.2 m or more), the walls stop
  her, F from the mouth leaves; a picture from the room's middle: the alcove's end darker than its mouth's rock; the mark's place on each map
  against `GetCaveExit21`, absent before the room is discovered.
- **What it found**: the cave level's start room has every opening a tunnel's, so the way out is the wall's recess: traced 150 cm deep
  at three heights, she stays inside when pushed at its walls and back, F at its mouth and 90 cm in leaves, its end 7.3 bright against
  35.8 for the rock beside it; its mark (an arch, `MistMark` 24) on the minimap, the tactical map and the painted map at the mouth while
  the room is discovered, gone while it is forgotten (c23e). A restart lays the way out again as its switch says. The capped opening's
  path has still never run. `cave21walk` failed in the same session (four tunnels stuck, no fall): not this PR's.
- **Its review**: the planner is not touched (it would move the start set); the recess is laid after the set.

### PR 4: guards at every dungeon entrance (stage `959_improvements23.py guards`) — merged, #195 (test_a23, test_a23w, test_d23a, e23, g23)
- `SpawnTownGuards` for every city with a dungeon (`HasTownDungeon()`), its kinds from a list per city (`SourceArt/list23/guards23.json`:
  the city's dungeon's own monsters by name, checked by the stage against brokenspire's table: the catacombs' undead, the War Engine's
  machines, the sewers' drowned, the spire's casters, the fortress's defenders), their strength at the dungeon's first tier; kept dead per
  town as now. The quest goal "guards" (`RDTownGame.cpp:1777`) reads Brokenspire's dead only. Graymourne's guards stand off the gate's
  4.5 m in its one room.
- Each wild cave mouth gets two or three of its region's cave kinds round its mouth, kept dead through `WildKilled` (a range of its own by
  the tower's square). Tests `884 guards23 -Light` (each of the five cities: guards in the hall of the list's kinds between the door and
  the gate; one killed stays dead after travel and back; Brokenspire's quest count unchanged by them) and `888 caveguards23 -Light`.
- **What it found**: five cities' halls guarded (Vel Morrath 5 at tier 6, Ashenreach 8 at 11, Graymourne 6 at 16, Kethrys Spire 6 at 21,
  Heaven 6 at 26: d23a), each between the landmark's door and the gate, one killed still dead after a round of the five; Brokenspire's
  quest count unchanged; the cave mouth's two or three guards of the cave's kinds kept dead across a move away and a load (a23w). e23:
  `caveguards23` read the mouth 1.5 km away with its guards still laid: the landmark looks every 2 s of game time, and while chunks were
  built a frame took a second or more; the step waits 5 s of game time. `palisade22`'s shut leaf read 3.05 m along the way: Windholt's
  gate stood at 202.9 degrees (107.6 when it passed) and its world boxes turned 23 degrees swell; the leaf is measured on its pieces' own
  boxes. Windholt now draws 1 gate where it drew 3: the world's gate set has moved between builds before. Passed in g23.
- **Its review**: the kinds come from a list per city (brokenspire has no dungeon tier to read); Brokenspire's quest counts its own
  dead; the cave mouths' dead go through `WildKilled` (the plan's review).

### PR 5: shimmer (Heaven's walls and asphalt, Ashenreach; stage `960_improvements23b.py shimmer`) — merged, #196 (test_a23s, test_c23h, e23, f23, g23)
- **The cause measured first**: a slow pan (the camera turned 2 degrees a second) over a Heaven wall, the asphalt and an Ashenreach wall,
  the variance of each pixel over 30 frames against the same pan over a Brokenspire wall; then each suspect taken away one at a time in
  the same session (the textures' world position by an origin of Heaven's own, the asphalt's mips plain and its roughness raised, the
  drawn ground sunk under the streets, TSR off as a reference only). The unfixed case is shown failing before a fix is kept.
- The fixes whose removal measured a change: likely `M_HV_Surface22` sampled at a position less a town origin (a material parameter set
  by the town, not `Frac` on the LWC position), the asphalt normal's mips plain, its roughness floored, `TownGround` sunk under Heaven's
  road and paving, the markings 0.5 cm clear of the asphalt; the walls' boxes grown by a step where they meet (`TowerInset22`'s rule).
- **Ashenreach**: pictures of the walls by the forges and fire baskets at night and by day first; then what moves on them is stopped
  (the forges' and baskets' flickering shadowed lights, sparks landing on walls, the forges pulled in from the square's corners).
  Test `884 shimmer23 -Light`: the pans' variance with the fixes against without (the switches), each under a limit set by the
  Brokenspire wall.
- **What it found**: the first run's pictures said "pool exhausted": Heaven asked 1347 MB of the 1000 MB texture pool (347 to 622 MB
  short in the runs); mips dropped and loaded again as the view turned. The second run's blinking pixels saw nothing in Heaven (0 to 5e-5
  in every configuration) and the forge's sparks streaking over Ashenreach's walls and roofs (`NS_sparks` has no collision). e23: with
  the sparks hidden within 6 m of a wall only the casting hall's ten indoor forges lost theirs, the square's four streaked the whole
  side view: every forge's within `rd.ForgeSparkNear23` (25 m); the pool short in Ashenreach (209 MB) and Brokenspire (84) too, Heaven
  asking up to 2216: `rd.HvPool23` raises it for any town's section, `rd.HvPoolMB23` 2400 (it costs video memory in every town). f23: a
  pan turned by real time swept 10 px a frame at 3.9 fps against 2.8 at 14.4 and the sparkle read the sweep; the pan turns 0.1 degree a
  frame (2 degrees a second at 20), and a fast part of the sparkle was added (`sparkle_hf`: each frame's fine detail against its two
  neighbours'). Shown to help: the pool (short 0 with it) and the sparks hidden. Not shown to help, kept behind their switches: the
  texture origin (`rd.HvOrigin23`), the asphalt's mips, roughness, specular and normal strength (`rd.HvAsphalt23`), the ground sunk under
  the streets (`rd.HvGround23`), the forges' lights (`rd.ForgeLights23`); the step writes these NOT SHOWN. Passed in g23.
- **Its review**: measured by a slow pan's variance, not two still frames, each suspect taken away in turn; the world position's
  precision one suspect, not the answer (the plan's review). The engine's screen messages are off in a pan (the pool's warning held a
  dark view's alignment at 0).

### PR 6: Heaven's floor plans, the framework and every footprint (C++ `RDList23*.cpp`; stage `959 pieces`) — merged, #197 (test_c23b, test_c23d, test_d23b, test_d23d, e23, f23, g23)
- **Rooms on the town's tiles, as the castle's and the cathedral's**: a plan per building kind laid with `AddRoomRect` and `AddEdge` on
  300 cm tiles (pathing, doors F opens, the interior hide, Closed Structures, the lift up there, the windows and the hush all read rooms
  and edges), each room its kind for the furnishing; walls between two rooms of one building built as the castle's (`TownShellBuilding`'s
  room-to-room loop, in the lining's material); finer things (a bath's enclosure, a closet, toilet stalls, cubicles) are furniture with
  their own partitions inside a room, their tiles blocked. **Upper storeys** have no rooms of their own (one tile grid): their plan is the
  same plan drawn as partition pieces with open doorways (colliding), furnished per room, beds recorded (`TownBeds`), the sleepers put in
  as now.
- **Every footprint changes here** (so the later PRs test on the final town): houses 6-7 x 4-5 tiles (one storey), apartment buildings
  11-13 x 6-7 (3 to 8 storeys), the hotel 7-9 x 6-8 (3 to 5 storeys), the bank 7 x 5, the market 7 x 5, the clinic 7 x 4, the gear shop 7
  x 5, the barracks 9 x 6, offices 8 x 6 and up; the town laid out anew. Counted before and after: buildings, homes, residents, beds,
  frames (in one session, with and without the apartments' storeys), and the traffic's, parking's and towers' tests run again
  (`heaven19_*`, `heaven21_*`, `heaven23_*`, `towers22`).
- **Offices** (`TK_Office`): the first drawing on the ground floor (reception and lobby with the lift, conference rooms, the cubicle area,
  private offices, restrooms, a break room, closets), the first or the second (datacentre) above, scaled to the footprint. **The towers**
  (`heaven_tower`): `PlanTower24`'s bands become the same plan round its core (reception and lift lobby, conference rooms at corners,
  private offices along the windows, the cubicle area, restrooms and the break room against the core, the server closet); a room that
  opens off another gets a second door (`FRoom24`'s second door). The pieces: the tower level's office and bath pieces copied to
  brokenspire as `Heaven.*` (`959 pieces`, as `957`'s bank pieces), bathroom fixtures from the packs where the tower has none.
- Tests `884 plans23 -Light` (an office block: she walks from the entry through every room's door into it, sweeps at each wall between
  two rooms and is stopped, no furniture in a doorway) and `884 towerplan23 -Light` (each design's floor: she walks from the lift to every
  room of the drawing).
- **What it found**: c23b: a planned doorway's leaf swung into a one-tile hall left 40 cm beside it (leaves swing into their rooms now,
  `Swing23`), and furniture laid before the plan had blocked its kept ways (freed). d23b: the step's second rebuild was refused with
  nothing said and read the first town twice: `RebuildHere23` logs why (`RDREBUILD23`), the step retries up to four times. d23d:
  `heaven20_floors` counted cores against every home, and the houses are of one storey: against the storeyed homes and offices now. e23:
  conference B unreachable, a bed made in play on the hall's last tile before its doorway: the planned ground floors' kept tiles
  (`KeptLocal23`) are refused by `AddTownBed` and passed by `MarkBlocked`; the restrooms' walk went through their partition: a split
  restroom is two rooms of the section. `FurnishPlan23`'s Inside tested a box grown by 12 cm and refused every piece against a wall: the
  piece's own box. The plans' records are reset in `PlanTown`. `towerplan23` passed (c23d, six designs); all passed in g23.
- **Its review**: rooms and edges on the town's 300 cm tiles, not a 150 cm planner the town could not read; every footprint in this PR,
  PRs 8 and 9 one after the other (the plan's review).

### PR 7: Heaven's interior surfaces (stage `960_improvements23b.py surfaces`) — merged, #201 (test_c23c, test_d23c, e23, f23, g23, h23, i23)
- Floors by room kind: shops and the market off-white, grey or beige tiles; offices carpet tiles in grey, beige or taupe (some light wood
  planks or off-white tiles); homes wood, tiles in kitchens and baths; the bank and clinic terrazzo or tiles; baths dark tiles; garages
  concrete. Walls inside lined with their own surface (white, off-white, light grey, beige / greige paint at a roughness of 0.85 and a
  base colour no brighter than 0.7), not the outer facing; ceilings acoustic tiles. `M_HV_Surface22` instances (by PR 5's coordinate).
- **Not blinding**: the levers that light it, not the exposure: the ceiling panels' glow from 6 to 1.5, the rooms' lights by measure,
  the floors' albedo and roughness. Measured with the exposure fixed (`r.EyeAdaptationQuality 0`, as `indoors19`): the share of clipped
  pixels and the floor's brightness in a shop, an office and a home, before and after, against their own spread over three readings.
- Test `884 interior23 -Light`: each room kind's laid materials, the floor's grain read in a picture against its brightness (as
  `looks22`), the clipped share and the floor's brightness under their limits.
- **What it found**: floors by room, painted linings, acoustic ceilings, the panels' glow 1.5 (`rd.Surfaces23`). The TGA exporter asserted
  on a texture it does not take and took the editor down: no export, a texture's mean assumed (`RD_TEX_EXPORT23` to read it). d23c: the
  office and shop floors textured (grain 0.042 and 0.048 against 0.0011 plain); the clipped pixels are the ceiling panels' lit faces,
  not glare from the floors (0.025 to 1.2 % of the room, the same with the surfaces on and off). The test had counted the HUD's panels
  with the room, measured a box that lay on a white table, and at a pitch of -35 stood the camera over the building: the room's box
  without the HUD, bare floor found by traces, the camera kept under the ceiling. The light planks washed out at 214: both woods a step
  darker. g23: every step passed but the home's floor grain (0.0063 against 0.02). h23, i23: the homes' wood the American Suburban
  House pack's varnished planks (WoodLight (0.38, 0.27, 0.16), WoodNatural (0.24, 0.15, 0.08)), grain 0.0422; the acoustic boards
  drew black, so the ceiling is on a copy of the master with the face's own normal (`M_HV_Surface23Ceil`); the test shuts her
  building's door before the pictures (its leaf moved the camera's boom) and searches the pitch twice. The office passes (grain
  0.038). k23 (`l23-int` `6e512cf`): the pictures through a camera of the test's own (`SetTestView23`, 90 cm in from the door, 170 cm up, pitch -25, the door shut), the same view in every setting (her boom's camera had been stopped by a shop's checkout and gondolas and by a door's leaf); `interior23` passes: floor grain with the surfaces on against off, shop 0.034 / 0.001, office 0.038 / 0.001, home 0.042 / 0.001; the clipped share at or under the old; the floor darker (shop 199 / 231, office 211 / 239, home 117 / 230). The ceiling's brightness was measured in i23 (home 88 against 69, office 215 against 231): the final view at -25 does not hold it.
- **Its review**: no exposure cap; the lights, glows and albedos are the levers, measured with the exposure fixed (the plan's review).

### PR 8: Heaven's homes, apartments and hotel (after PR 6; stage `959 homes`) — merged, #198 (test_c23b, test_d23b, e23, f23, g23)
- **Houses**: garage (a car in it), entry, living room, kitchen with its island, dining, the master bedroom with its bath and walk-in
  closet, two bedrooms, a second bath, the laundry; the household's beds its bedrooms'.
- **Apartment buildings**: the corridor its length with a stair at each end and the lift, units both sides mirrored, each the drawing's
  (living, kitchen, entry and dining, bedroom, bath, closet); every storey alike (the upper ones as partitions); each unit a household.
- **The hotel**: reception and lobby seating with the bar kept, guest rooms with a private bath off a central hallway on every floor
  (two rows on a larger hotel), the storage closet at the hallway's end, the stair and lift; guests in its beds.
- Test `884 homes23 -Light`: a house's, an apartment building's and the hotel's rooms walked from the door; beds where the plan puts them,
  slept in at night.
- **What it found**: the first integrated run: the apartment buildings placed in a pass of their own before the houses, the kitchens'
  fridge, a garage's car scaled down to fit, a tub too long laid along its wall, the hotel's desk, the households posted in their units.
  d23: the hotel's reception desk is 2 m deep and put her 2.8 m from the innkeeper, out of F's 160 cm: a spot at its front opens the
  hotel, as the bank's desk; the hotel's drunk's lying clip lay 30 cm over a mattress and half off it: he sleeps on a bedroll by the bar.
  e23: the step read an innkeeper standing at his post (0 cm) as missing; a sleeper on the drunk pack's lying clip lies 18 cm lower
  (his hips 28.9 to 32.0 cm over the bed against 7.5 to 12.5 for every other sleeper). Not built from the drawings: the apartments'
  second stair (one core at the back end) and the garage's door. Passed in g23.
- **Its review**: PRs 8 and 9 one after the other, both editing `PlanTown` (the plan's review).

### PR 9: Heaven's services (after PR 8; the same files; stage `959 pieces9`) — merged, #199 (test_c23b, test_c23c, test_d23b, test_d23c, e23, f23, g23)
- **Clinic** (corridor, four exam rooms, procedure, office; waiting, reception where F serves, restroom, storage, lab, staff break; no
  beds), **bank** (lobby and queue, vestibule with an ATM, the teller counter with the keeper behind it serving her storage, the vault and
  safe deposit, two offices, the manager's, conference, break, restrooms), **market and shops** (sales floor, produce, aisles, freezer,
  dairy coolers, checkouts by the entry with the clerk behind one, the deli; receiving and stock, walk-in cooler, office, restroom,
  utility; a small shop the sales floor and a stock room), **gear shop** (the bays with the bench, vice and bin, a car on a lift; parts,
  mechanical room, customer lobby with the service counter and the keeper, office, restrooms, break room), **barracks / SECURITY**
  (corridor with exits at both ends, two-person rooms, latrine, showers, day room with a pool table, entry with the CQ desk and the
  keeper, laundry). The gear shop's and the barracks' readings are mine (the list's "gear shop" and "barracks" in Heaven).
- Test `884 services23 -Light` (each kind's rooms walked to; F at each counter serves) and `heaven21_services`, `clerk22`, `bank22`
  again.
- **What it found**: the clinic 7 deep and 4 wide had no plan (its corner rooms shut in: the side bands leave the open room's first and
  last rows free); the bank's 311 cm teller desk cut the lobby's row (a counter blocks only its own tiles); the barracks' double bed
  held one soldier (two singles a room). d23: `unreal.Rotator(0, yaw, 0)` pitched every turned pack piece onto its side (the medical
  cabinets in the exam rooms' doorways): by name; Python's `Rotator` has no `rotate_vector`. e23: in every town a keeper spoken to
  never turned back (`Turn` took the unit vector it was given as none): the clerks and the bank's keeper stayed turned for good; the
  barracks' rooms two tiles at least (a one-tile room held one bed and no desk); its other soldiers in the day room, not the corridor;
  the step read a keeper at 0 cm as missing. Not built: the bank's vestibule (the ATM stands by the entry), the barracks' second outer door (the town's
  shell lays one doorway a building), a pool table (no pack has one). Passed in g23.
- **Its review**: the gear shop's and the barracks' readings are the plan's own (the list's "gear shop" and "barracks" in Heaven).

### PR 10: Heaven's square vendors differ (stage `961_vendors23.py vendors`, then `869`; parallel with PRs 6-9: data and a stage) — merged, #200 (test_c23c, test_d23c, g23)
- Twelve modern looks from the NPC packs' modern bodies, pictured in a lineup (`959 lineup23 <dir>`); each look's gender judged by eye
  from its picture (said so in the json and the report: no test can check that half), a name of that gender, a calling and lines, a trade
  each, in `SourceArt/list23/vendors23.json`; `Heaven.Stalls` defs made by the stage; the market's trader a look and name of its own.
  Test `884 vendors23 -Light`: twelve keepers, twelve names, twelve looks (body and swaps), each keeper's goods its trade's.
- **What it found**: Heaven had no "Heaven.Stalls" keepers, so the twelve kiosks and the market fell back to Lydia Marsh. Twelve keepers
  and the market's trader of the two modern NPC packs, dyed (`MI_V23_*`), twelve names, twelve looks, twelve stocks (d23c). A look's
  gender is judged by eye from `961 lineup`'s pictures and written in `vendors23.json`; the test checks a name against that, not the
  look. Passed in g23.
- **Its review**: written beside PRs 6 to 9, data and a stage (the plan).

### PR 11: Heaven's keepers sleep at home (after PR 8; no stage) — merged, #202 (test_d23d, e23, f23, g23)
- A keeper whose workplace is no home (shops, the market, the bank, the gear shop, the clinic, the kiosks) is given a night home: a free
  bed in an apartment or a house, else a hotel room; it walks there at closing (19:00) and back at 6:30; no bed or bedroll is made at a
  shop or a kiosk post (`AssignTownBeds`, `AddTownBedroll21` skipped for them in Heaven). The innkeeper stays at the hotel and serves at
  night. **What changes**: in Heaven a shop is shut at night (F says so) instead of its keeper waking to serve (`sleep10`'s keeper and PR
  #128's "a keeper who sleeps shuts his service" now read Heaven's night shops as shut; the medieval cities unchanged).
  Test `884 sleep23 -Light`: at 23:00 no bedroll or bed in any shop or at a kiosk, every such keeper in a home's or the hotel's bed, the
  shops' F says shut, the hotel serves; at 8:00 every keeper at its post.
- **What it found**: Heaven's keepers sleep in an apartment's, a house's or the hotel's bed; their shops, services and kiosks are shut
  at night (F says so), the innkeeper awake. d23c: the hotel's night ended at 7, the hour was set to noon and three shops stayed shut
  with their clerks in the street: a keeper is put where its walk would have taken it whenever the hour passes the walk. d23d: all 28
  keepers in upper apartment beds at 23:00, each put inside its door and put back at its post (none walked the whole way). e23: list
  21's pass laid a bedroll at the post of everyone without a building, who never sleeps (the watch, the elder, the preacher): 30 of
  Brokenspire's 139 stood awake by their beds; in every town nobody without a building gets a bed or bedroll now, so the watch has no
  bedrolls. f23: `sleep10` read 114 of 116 sleepers on a clip named "Sleep": the drunks and the Dwarf smith lie on 956's clip from the
  Drunk Man pack; it reads each def's own Sleep clip. Passed in g23.
- **Its review**: the keepers' night changes tested behaviour (`sleep10`, PR #128's "a keeper who sleeps shuts his service"): said, and
  the tests named (the plan's review). The older steps that trade (`heaven21_shops`, `heaven21_services`, `clerk22`, `bank22`) set the
  hour to noon.

### PR 12: the Shipping package (no stage: `869`, the full cook and `package_mistward.ps1 -Test` into `builds\list23`) — done, from `main` `9b9c866`
- `869`, then the full cook and the Shipping package in `builds\list23\Windows\claude_ue5.exe` (2026-12-04). Its test's runs, each in
  the packaged game: the menu, the town, the castle, the catacombs, the city, The War Engine, the sewers, Kethrys Spire's tower, the
  fortress and its open tiers, the caves, the horse, the village, the cave tower, Ashenreach, Graymourne (with and without its fog,
  330 s each), Kethrys Spire, Heaven, the tower level, Closed Structures, the windowed and borderless displays, the hero menu both
  ways, the console, and the 45-minute wilderness walk (3.87 km in 20 minutes, 79 to 118 frames a second, in use 7,750 -> 7,627 MB,
  committed 11,443 -> 10,821 MB, 21 hit points taken): all passed, no crash report, the most memory 8,953 MB (Closed Structures).
- `display20f` (Fullscreen at 2560 x 1440) failed in the sequence again (the monitor stayed at 3840 x 2160, after the hero menu's runs,
  as in list 22's package) and passed run alone (`-TestOnly -Only display20f`: the monitor switched to 2560 x 1440 and back). It stays
  in `TODO.md`.

## The test rounds

On `l23-int`, every step of the eleven PRs in one round each: e23 13 failures, f23 4, g23 (`28a0aa9`) every step passed but
`interior23`'s home floor grain (0.0063 against 0.02); h23, i23 and k23 `interior23` again after PR 7's fixes (above): k23 passes.

## The order and what runs at once

PRs 1 to 5 touch different files and are written and compiled in five worktrees at once, then tested one after another. PR 6 (the
framework and the footprints) follows PR 5; PR 7 (surfaces) follows it, PR 8 and PR 9 one after the other (both edit the town's plan);
PR 10 is written beside them; PR 11 needs PR 8's homes and hotel. PR 12 last.

## The review

An agent read the plan against the code (every claim on the waystations, the guards, the pews, the debris, the cave's exit, the keepers'
beds and the beams held). What it changed:
- **The floor plans on the town's tiles**: a 150 cm cell planner would be invisible to the town's paths, doors, interior hide and Closed
  Structures; rooms are `AddRoomRect` / `AddEdge` on 300 cm tiles as the castle's, the finer things furniture, the upper storeys
  partition pieces.
- **Every footprint change in PR 6**, so no PR is tested on a town that later moves; PRs 8 and 9 one after the other (both edit
  `PlanTown`).
- **The pews' skipped draws are made dry**, or every container moves; the chapel's record kept.
- **The guards' kinds come from a list per city** (brokenspire has no dungeon's tier to read), Brokenspire's quest counts its own dead,
  the cave mouths' dead go through `WildKilled`.
- **Shimmer measured by a slow pan's variance**, not two still frames (TSR settles on a still camera), each suspect taken away in turn;
  the world-position precision is one suspect, not the answer (the wilds' ground uses world position out to 75 km).
- **No exposure cap**: the lights, glows and albedos are the levers, measured with the exposure fixed.
- **The slabs a PR of their own**, both suspects pictured, a bounds box with no tiles blocked.
- **The keepers' night changes tested behaviour**: said, and the tests named.

# The list of 2026-12-01: the plan (`docs/improvements21.txt`)

> "The cave inside the Broken Tower has holes in the floor mesh inside the tunnels ... Inside the first room of caves, there should be a
> door or a dark cave opening that leads to the outside ... in the console, make an option to give much faster run speed in cities ... in
> kethrys, the dancing fire VFX are causing the frame rate to drop below 30 ... there should be 60 different newly available peasants for
> use for the city vendors ... when enabling closed structures, all of the town maps have a black background ... enable ability to put
> armor into the quick slots ... the lifts in heaven don't look like real elevators ... shimmering aberrations ... vendors selling slashes
> don't provide custom icons ... NPC body parts stick out of the vehicles ... no way to call [the express lift] ... no collision layer for
> the cemetary gates in heaven ... when the DLSS Ultra Performance Upscaler is active, change to Immersive Interiors, make the glass
> windows of heaven see-through ... the city mini-map still displays the archaic map symbols ... sleeping citizens that are still
> standing ... large models of medieval ships ... vendors selling fish ... no way to get inside the mill ... bushes that float in the air
> ... test performance with the DLSS Ultra Performance Upscaler in immersive interiors ... break up these changes into appropriate
> pieces, formulate a plan ... create a PR for reasonably sized portions ... once the PR is merged, build the shipping binary."

The user's choices (asked once, 2026-12-01):
- **DLSS Ultra Performance (item 32): everything only while it is the upscaler.** While `rd.Upscaler` is 5 the Structures option is
  Immersive Interiors, Heaven's glass is see-through (not the skyscrapers that lead to the tower level, nor the research facility over the
  dungeon), and no window in the other cities is covered. With any other upscaler the glass stays opaque, as now.
- **The boarded-up homes lose their window planks too** while Ultra Performance is on (their planked doors stay: she still pries them).
- **The ships are boarded and walked, made by script in Blender** (a knarr, a cog, a hulk, a caravel and a carrack): moored at
  Graymourne's five piers, a gangplank aboard, their decks and holds walkable. They do not sail.
- My reading of item 10, stated here: **60 new peasants = 12 stand keepers x 5 medieval cities** (Brokenspire, Vel Morrath, Ashenreach,
  Graymourne, Kethrys Spire), each a body made anew from the packs' parts and colours, with a name and a trade. Heaven's kiosks keep their
  modern keepers.

## What the code does now (from reading it; each PR measures before it changes)

1. **Cave tunnels** (`RDCave16.cpp:1047-1117`): each tunnel piece is a spline mesh of `945 collide`'s `_C` copy (its collision a 10 %
   reduction of LOD1), with the kit's floor strip 10 cm under it. A spline mesh bends only convex hulls; a box is dropped. The test
   (`868 cave16`) traces complex collision (triangles) along each tunnel's middle, skipping its last 8 m at each end: it sees floors her
   capsule may not stand on. She falls 4 m and is put back (`FallResetDepth`).
2. **A cave's way out** is the Escape menu's "Return to the Broken Tower", the boss pads and the way-back circle laid on a tile at the
   set's z 0 (a cave room's floor is elsewhere: possibly buried). The first room's unused openings get the kit's caps.
3. **Run speed**: `rd.WildRunSpeed` already reaches towns on the wilds' map (`IsWildReady`), but not the castle and the other dungeon
   levels (`TickWild` only with `bWild`), and its message says "in the wilderness".
4. **Kethrys's effects**: the square's rune circle (`NS_ParticleRing_01` at x2), the tower storeys' light orbs (`NS_LightOrbs`, two a
   storey at x2 on turning pivots), the pylons' orbs, the meditation chambers' rings and eight candles each. Which one is the "dancing
   fire" is measured, not guessed.
5. **Stand keepers**: only Brokenspire has `Stall20_<trade>` defs (`953 vendors`, town "Brokenspire.Stalls", swapped in only when
   `bTownHome`). The other cities have one Trader def each: twelve keepers with one body and name. Townsfolk defs have no material
   override; bodies are a leader mesh plus parts (head, hair, beard). The Sailor pack is fully modular with three colourways per garment;
   the Characters, Beggars and Servant packs have separate parts too.
6. **Town maps in Closed Structures**: the big map is one orthographic capture straight down, its height from the section's bounds; since
   2026-11-30 the insides stand 20 km up in the same section, so the camera stands 20 km over the town. The minimap is drawn from tiles.
7. **Graymourne's frame rate after travel**: volumetric fog is off on the wilds' fog; the port fog eases in in 6 s. A slowdown over
   minutes points elsewhere (streaming, shader pipelines, Lumen's cache, chunk regrids): measured over five minutes in a package.
8. **Quick slots** whitelist torch, shield, potions, food and scrolls; armour lines never become `#<item>` entries. `UseItem` already
   wears armour (`WearArmour` swaps sets, `ArmourRefusal` refuses).
9. **Heaven's lifts**: a platform eased between floors, hidden gate boxes, no doors; F on the platform always goes up and wraps to the
   street. The tower's express stops at the lobby and the top only, and can be called only at those two.
10. **Shimmer**: Heaven's surfaces are flat colours, so it is faces on one plane: the lift platform's top on the street floor (+4 cm), each
    stair tread's nosing on its step, the skyscrapers' stacked middles overlapping 22 cm, the tower level's wall boxes overlapping 12 cm at
    joints. Glass at metallic 1 / roughness 0.06 may also boil under a low upscale: compared with TSR.
11. **Slash items** were made with no icon (`870`, copied by `918 slashes3`).
12. **Cars**: the drivers sit at 2 cm over the road in a chair pose; their crowns reach about 143 cm in a 148 cm car, their feet under the
    floor. The bus's passengers likewise.
13. **The cemetery gate** (`Town.FenceGate`) was made without collision; Heaven has no themed one.
14. **Heaven's minimap** draws `RDTIconOf` symbols; the big map and the papyrus map already take `HeavenMapSymbol16`.
15. **Heaven's glass**: window pieces go into one shared instanced component per mesh for all buildings; `MI_HV_Glass` is opaque and also
    the rails', lift walls' and city wall's material.
16. **Sleepers**: a sleeper without a "Sleep" clip (`914 sleep` gave it only to defs on the clip's skeleton) or without a bed stands idle
    in the night. F has no wake.
17. **Graymourne's harbour** has five piers, one ship each (a Viking boat at 1.5x), boats and two wrecks.
18. **The mill** is a spot (Old Windmill's packed level actor with sails), no building: no door, room or inside in any town.
19. **Floating bushes round Vel Morrath**: the wild plants are skipped within the town's square plus 6 m but take their height from the
    2 m grid with the town hole's sink; the town's own outdoor bushes go to the section's edge lifted by `TownLiftAt`. The floating-scrub
    probe (`GetWildFoliageGaps18`) filters by slope and never looked at the flat ground round a town.

## Item 1's question: is there an algorithmic way to find holes in the generated ground?

Yes, and PR 2 makes it a test. A hole is a place she should stand where her capsule finds nothing. For every walkable tile of a cave (its
rooms' tiles and every tunnel's walk width every 50 cm, ends included), trace down twice, once against simple collision (what her capsule
meets) and once against the triangles, and sweep her capsule down: a point where the triangles are hit but the simple trace or the capsule
falls through is a hole. Run it over many sets and every cave key without playing (as `RDWildProbe` measures the wilds' ground offline),
and count the game's own "fell out at" lines. The wilds already have the same kind of check for their ground (`RDWildProbe`,
`wild_seams.py`); the caves get theirs.

## The pieces, as PRs, in this order

The order puts the small, independent fixes first (they touch many files a little and unblock nothing else), the art-heavy PRs later.
The ships' models (Blender, no editor) and the new pictures (the LAN image server) are made **in parallel** in the background while the
editor works on the earlier PRs. One editor only: the editor's PRs run one after another.

### PR 1: small fixes (items 6, 12, 16, 30, 34) — merged, #171 (test_l21a, test_l21b, test_l21c)

- **Run speed everywhere**: `rd.RunSpeed` (and `rd.WildRunSpeed`, kept) applies in every level: the speed part of `TickWildRunSpeed`
  moves to the main tick; the hold on the wilds' height stays under `bWild`. Its message says "Run speed". Measured in play in Brokenspire,
  Heaven and the castle (her top speed and a timed run).
- **Armour on the quick bar**: armour lines become `#<item>` entries; `IsQuickableItem` takes a set she can wear (`ArmourRefusal` empty).
  Using it wears the set (the worn one taken off), using it while worn takes it off (as the inventory). The bar shows the set's picture
  and marks it held while worn, no count.
- **Closed Structures' town maps**: the satellite capture's height and view leave out the lifted insides (components above half of
  `Far30Up`) and the far floors are hidden from it. Test: the big map's picture in Closed and Immersive, both with colour (not black).
- **Heaven's cemetery gate collides** (a bounds collider beside it, all towns: the medieval gate was without collision too).
- **Heaven's minimap** takes `HeavenMapSymbol16` and the modern board/circle pictures, as the big map does.
- Tests: `884 run21,map21,gate21,minimap21 -Light`, `868 quick21,run21`.
- **What it found**: `rd.WildRunSpeed` already reached the wilds' towns; the castle and the dungeons had no run speed (now `rd.RunSpeed`).
  The black town maps were the map's camera 20 km over the town (the section's box with Closed's insides lifted in it): 3.9 bright
  against 124 now. The cemetery's gate had no collision by design (so she could walk in): a gate on a hinge now, opened with F.

### PR 2: the caves (items 1, 2, 4) — merged, #172

- **Measure first**: the hole probe (above) on the Broken Tower's cave and every other tower's cave key, over many sets, counting holes by
  piece and kind. Then the fix it points to: `945 collide` gives the tunnels' and floor strips' copies complex-as-simple collision (or
  convex pieces that bend), and anything else the probe names. The probe runs again after: 0 holes.
- **A way out in the first room**: one of room 0's capped openings gets the mouth's dark opening (`CaveDarkMesh15`), and F there takes her
  out to the tower (`ReturnToTown`), with its prompt. If room 0 has no free opening the planner keeps one.
- Tests: `868 cave21holes,cave21exit -lv caves` (the probe in play on several keys; the exit walked to and used), `cave16`, `cave15`.
- **What it found**: in the editor the probe (17 sets, 354,459 points: collision against collision) found every floor solid, 48 tunnel walks and 16 runs across
  the borders no fall. The holes are the packaged game's: list 20's Development package, played into the cave, logged 258 times that
  the tunnels' and floor strips' triangles "cannot be accessed at runtime on a mesh that isn't flagged as Allow CPU Access": a bent
  spline mesh's collision is cooked in play from its triangles, which a cooked game keeps only with that flag, so every tunnel piece
  and floor strip had no collision there. `945 cpu21` sets it; the package's Development runs fail on any such line. The start room has no
  free opening (tunnels take them all): a planner that kept one free changed the start set's layout, and each of four such layouts had
  a sloping tunnel the walk test stuck in, so the way out stands on the room's flattest stretch of wall (a capped opening where a room
  has one), the layout unchanged.

### PR 3: Heaven's looks and lifts — merged, #173 (items 18, 20, 22, 26, 28; the plan's PR 4 joined to it at the review: both change Heaven's lift core and a stage part, and each would take a build and a run of Heaven's tests alone)

- **Shimmer**: the lift platform's top 2 cm over the floor; the stair's nosing a new mesh on the step's front only, standing proud; the
  skyscrapers' middles stacked by their measured height (no 22 cm overlap) or the overlap's faces taken out; the tower level's wall boxes
  meeting without overlap where materials differ. Each found by a probe that lists coplanar faces of different materials in a built town
  (two pieces' faces within 0.5 mm and overlapping), before and after. The glass's reflection compared under TSR and DLSS.
- **Cars that fit their people**: each car kind scaled so the largest townsfolk body seated in it (measured: its crown, knees and feet in
  the Drive pose) fits under the roof and above the floor, the drivers' seats raised to the floor pan; the bus likewise. The lanes, bays
  and gaps take the scaled sizes (they read the piece's size). Test: every seated body's bones inside its car's box, crown under the roof.
- Tests: `884 shimmer21,cars21,heaven23_* -Light`.

### PR 3, continued: Heaven's lifts (items 18, 28)

- **Real elevator doors**: a two-leaf door at every landing of the homes' lift core and the towers' lifts (made from boxes, as the
  platform), sliding apart while the car stands at that floor, shut while it moves; the hidden gates stay until the leaves are shut.
- **Up or down**: inside the car F opens the lift's floor panel (the town's panel: keys, mouse and pad as every panel), its floors
  listed top to bottom, the one she is on marked; a floor chosen, the doors shut and the car goes there. (A second key was the first
  idea; the pad's Y switches weapons and the D-pad holds the quick bar, so a panel serves every device.)
- **The express called from any floor**: a call point at the express's doors on every floor. Called, it comes to her floor and opens
  there (otherwise it still runs straight between the lobby and the top), and the prompt says so.
- Tests: `884 heaven20_lift,lift21 -Light` (doors' leaves measured open and shut, up and down), `884 tower24_lifts,tower21_call -Light`.
- **What it found**: the drivers' crown was guessed 146 cm over the seat; seated in play their head bones stood 151 to 164 cm, and measured
  at the seat the cars' roofs were 137 to 142 cm over 22 to 26 cm floors: a fit by the car alone wanted x1.4 to x1.5 (6.5 m long, out of
  the bays and over the lanes), so the cars grow to x1.25 at most and no longer than a bay where that leaves their people 0.72 of their
  size, and the seated bodies take the rest. A size read from a car's mesh
  was a quarter turned (the bus became a car and was parked in a bay). The lift left with its doors 65 % open: it waits for them now.
  An old tower step pressed F on the express's car, which opens the panel now and pauses the game: it hung two runs.

### PR 5: DLSS Ultra Performance's windows (item 32) — merged, #175

- While `rd.Upscaler` is 5: Structures reads Immersive (`Closed17()` false; the Options page shows it and says why); choosing Ultra
  Performance in a town in Closed rebuilds the town as the Structures line does (a save and a load).
- **Heaven's glass see-through**: the window pieces of Heaven's buildings (not the skyscrapers' (`TK_SkyTower`) nor the research
  facility) go into instanced components of their own; while Ultra Performance is on their glass slot takes `MI_HV_GlassClear`
  (translucent, thin, a faint reflection), otherwise `MI_HV_Glass`. The interiors already show through windows in sight (list 16's rule).
- **No window coverings elsewhere**: the boarded-up homes' window planks and their colliders are not laid (the doors' planks stay);
  Closed Structures' boards do not apply in Immersive.
- Tests: `884 glass21,planks21 -Light` (a ray through a Heaven window reaches a lit room; a picture inside and out; a tower's and the
  facility's glass unchanged; no plank on any window of six cities), with UP and without. The frame rate in Heaven's street and a home
  with and without the clear glass (`rd.Glass21`).
- **What it found**: one step does it (`884 glass21`): 2,129 see-through windows in Heaven under Ultra Performance, none on the towers or
  the research facility, none under TSR; Brokenspire's 33 boarded homes without window planks; the frame rate unchanged by the clear glass
  in the editor (26.2 against 26.8). The switch is `rd.UpWindows21`.

### PR 6: the towns' life and ground (items 8, 14, 36, 42, 44) — merged, #174

- **Sleepers in bed**: every night sleeper's def gets the Sleep clip on its skeleton (`914 sleep` extended to every skeleton, retargeted
  where needed) and a bed (a bed made on a free tile, or the sleeper sleeps in the nearest bed of its building); the test counts sleepers
  standing (0). **F wakes a sleeper**: up from the bed, a line, awake for a while (`WokenUntil`), back to bed after.
- **Kethrys's dancing fire**: each of its effects turned off in turn on the square at night and the frame rate read; the costly one
  replaced by a lighter effect of the same look (a ring of fewer particles, or a lit mesh), measured again over 30.
- **Graymourne after travel**: frame rate logged every 5 s for 5 minutes after the travel in a package, one cause toggled a run (fog,
  streaming, Lumen, regrids); the cause fixed (e.g. the port fog's start, a warmed cache), or reported with the measure if it is the
  engine's warm-up.
- **The mill enterable**: the mill made a plot of its own: a building with a door and a room (the miller's: grain sacks, a millstone)
  under the sails; in every town that has one (Brokenspire, Ashenreach, Graymourne).
- **Floating bushes round Vel Morrath**: the gaps probe without its slope filter round every town's edge, the town's own outdoor plants
  in it; fixed where it points (plants' heights from the drawn triangle, the band past the town's square widened to the coarsest draw
  step, the town's bushes off its edge strip). 0 floating after.
- Tests: `884 sleep21,mill21,edge21 -Light`, `884 kethrys21 -Light` (frame rates), the package's `graymourne21` run.
- **What it found**: the standing sleepers had no bed (the square's traders, the drunks, the taverns' customers made after the beds were
  given, homes with no room for another): a bedroll where each sleeps, and the Dwarf smith the drunks' lying clip. Kethrys's costly effect
  was the tower's `NS_LightOrbs` (hidden: 23.1 to 30.3 in the editor's play); lit meshes now. Graymourne's frame rate did not move with the
  fog in the editor's play (6 a second either way): its measure is the package's (PR 10, `-RDFpsLog21`, `-RDNoVolFog21`). The mill is
  entered by a stair to its doorway, 143 cm up (a plot of its own was not needed: the pack's house has a room). The floating bushes round
  Vel Morrath were the town's own plants outside its wall, over the wilds' ground; inside the towns the probe found every town's walked
  ground one shape: UE 5.9 keys a procedural mesh's cooked collision by a mesh id the engine's component does not give, and the editor's
  cache served the first one's triangles to all (40 to 45 % of the points 20 cm to 3.9 m off). `URDProcMesh21` names its triangles; 0 off.

### PR 7: pictures and the sea's goods (items 24, 40) — merged, #176

- **Slash icons**: a picture for each slash (painted by the LAN image server in level 4's style, cut like the others), imported and set
  on every slash item and `FRDSlashDef::Icon` on every map; the store, inventory and quick bar show them.
- **Fish and the sea's goods in Graymourne**: a fishmonger's stand (Graymourne's food stand turned fishmonger, its keeper a fisher), new
  foods (smoked herring, salted cod, eel, crab, oysters, mussels, a lobster, fish stew and the like; raw ones cooked at the oven) with
  pictures, their meshes from the packs already in the project (the docks' fish, crabs, lobster cages) on the stand's table.
- Tests: `868 slashicons21`, `884 fish21 -Light`.
- **What it found**: the sea foods, weight 0 so never in a chest, were still in every food stall's and store's stock by their kind (Brokenspire's food stall sold
  fresh mackerel): they are the fishmonger's alone now (`SeaFoods21`). "Headsman's Slash" keyed its picture `slash_headsman's`: the keys are letters only.

### PR 8: sixty new peasants for the squares (item 10) — merged, #177

- `953 peasants`: 60 bodies made from the Sailor, Characters, Beggars and Servant packs' parts (heads, hair, beards, garments, hats,
  belts, tools) and new colourways (material instances of the packs' clothes with tints), each a townsfolk def of its own; its clips and
  skeleton as its pack's. A lineup picture of all 60 to judge them by (no two alike).
- `953 vendors`: each medieval city's twelve stand keepers (`<City>.Stalls`), each a body of the 60, a name and a calling matching what
  its stand sells; the stand's store title names its keeper (as Brokenspire's).
- Tests: `884 vendors21 -Light` (in each of five cities: twelve keepers, twelve names, twelve bodies, none shared with another city's).
- **What it found**: the packs' materials have no colour parameter, so the dye is a copy of each garment's material with a tint on its base colour;
  the NPC Characters pack's clothes are `M_NPC_Character_<n>` (no "cloth" in the name) and two bodies hold skin and clothes in one material
  (left out: only their hair could change). The lineup's pictures are base-colour captures with alpha 0 (read their colour, not their alpha).
  Sixty looks over 35 bodies, every one with dyed clothes.

### PR 9: Graymourne's ships (item 38) — merged, #178

- `blender_numpy/ships21.py`: five ships made by script (knarr, cog, hulk, caravel, carrack: hulls lofted from sections, planking, decks,
  castles, masts, yards, furled sails, rigging, a hold under a hatch and its stair), each with collision for its decks, rails and hold;
  their sizes from history (knarr about 16 m, cog 24 m, hulk 28 m, caravel 22 m, carrack 35 m).
- `955 ships` imports them as `Ship21.<Kind>.Hull` / `.Rig` and `Ship21.Gangplank`; each pier's ship a different kind; a gangplank from
  the pier's edge to the gangway. She walks aboard, the decks and the hold; each ship raised so its hold's floor rides 10 cm over the
  harbour's water (one sheet at the waterline: under it the water would show inside the hold), in an open harbour only.
- Tests: `884 ships21 -Light` (each ship boarded by the gangplank, its decks and hold walked, no fall; a picture of each).
- **What it found**: the ships were laid with `AddPiece`'s last argument true, which forces no collision: she reached each gangway
  3.5 m under the deck, in the water, and fell through the holds. The hulls and the gangplank collide now; the rig does not.

### PR 10: the Shipping package and the frame rate with DLSS Ultra Performance (item 46)

- `869`, then the full cook and `package_mistward.ps1 -Test` (every run, with this list's new ones).
- `perf_mistward.ps1 -Upscaler 5 -Structures immersive`: the most crowded places (each city's square at noon, each city's busiest
  street, the busiest village and the busiest biome site), compared with the earlier runs without DLSS (the same places replayed), written
  into `docs/performance.md` under "DLSS Ultra Performance".
- **What it found**:
  - **The package** (`builds\list21`, Shipping, a full cook after `869`, which set one base material's usage: the docks' fish): every
    run of `package_mistward.ps1 -Test` passed, 0 crash reports. The menu, the town, the castle and the five dungeons, the open fortress,
    the caves, the horse, the village, the cave tower, the six cities, the tower, Closed Structures, the display's three, the hero menu's
    two, the console and the wilds' 20-minute walk.
  - **The walk** first died 936 s in, in the mountains: "The cold bites" every 15 s, and no monster or lightning near. The walk's quiet
    (no monster notices her, lightning spares her) did not cover the cold and the heat. The climate meter's bite now waits while the walk
    is quiet (`RDList15p.cpp`). Run again (`-SkipCook -Only wild`): 3.86 km walked in 20 minutes, 0 hit points lost. Memory: in use
    7,000 MB at the start and 6,890 MB at the end; committed 10,833 MB and 10,456 MB.
  - **Graymourne after travel** (the package's `graymourne_fps` and `graymourne_novolfog`, the frame rate every 5 s for 5.5 minutes at
    the desktop's 3840 x 2160, TSR; kept in `SourceArt/perf16/fps21_graymourne_*.txt`). With the fog: 13.4 at 9 s, 24.0 at 14 s, then 73.7 to 81.5 (78.6 on average) to the end. With the
    volumetric fog off: 11.6, 22.1, then 72.8 to 81.1 (78.3). So the dip is the first 15 s after arrival, while the city is built and
    streamed in round her. It is not the volumetric fog. In the package it is under 30 for 15 s, not minutes: the editor's play read 5 to
    6 a second, fog on or off.
  - **DLSS Ultra Performance** (`perf_mistward.ps1 -Upscaler 5 -Structures immersive -WildsOnly -PlacesFrom` the list of 2026-11-30's
    Immersive run, at 3840 x 2160 and 1920 x 1080). Each run's info line now reads the upscaler from the engine's variables: choice 5,
    DLSS supported, `r.NGX.DLSS.Enable` 1, screen percentage 33.3. At the same 87 places at 4K: 27.9 FPS on average with TSR, 37.6 with
    DLSS Ultra Performance (+35 %). The cities' squares and streets: 27.8 against 36.2 (+30 %). Inside a home: 26.4 against 37.6 (+42 %).
    At 1080p: 28.2 against 36.7 (+31 %). Every city place is at 30.7 or more with it.
  - **Still under 30 with DLSS**: the volcano site (61.6, -55.5 km): 18.9 standing and 18.2 running, the same as with TSR (19.0). Its
    53 ms frame is longer than any one thread (game 21 ms, draw 8, RHI 12, GPU 21), so neither the GPU nor one thread explains it (in
    TODO). At 1080p, the temperate autumn forest standing: 29.8.

## Review of the plan (2026-12-01)

- **Order**: PR 1 and PR 5 both touch the Options page (`SetUpscaler31`, `SetStructures17`): PR 5 after PR 1, not in parallel. PR 3 and
  PR 4 both touch `RDHeaven20.cpp` (the platform's height and its doors): one after the other. PR 7 and PR 8 both write townsfolk defs
  and stands for Graymourne: the fishmonger's keeper in PR 7 is replaced by a body of the 60 in PR 8, which comes after.
- **Saved maps**: PRs that add a UPROPERTY to the generator (most) need a full cook in the final package; `-SkipCook` only for fixes
  without one.
- **Risk**: the ships (PR 9) and the peasants (PR 8) are the biggest; their art is started in the background early (the Blender script
  by a helper while PRs 1-4 run; the lineup's part survey once the editor is free between PRs).
- **The PR 4 express rule** was first written as "comes to the nearest of its stops"; the user's words ("if the express lift isn't
  already at the floor you're on, there's no way to call it") ask for it to come to her floor: it stops where called.
- **Measured, not assumed**: every cause above is the code's reading; each PR starts by measuring (holes, the dancing fire, the
  Graymourne warm-up, the shimmering faces, the cars' seated bodies) and states what it found in its section of this file.

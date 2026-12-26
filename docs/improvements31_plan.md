# The list of 2026-12-24: plan (`docs/improvements31.txt`)

The list has ten items in four areas, done in sixteen PRs:

- **Four cities' looks**, each after the user's pictures: Vel Morrath white and gold, Ashenreach industrial and steampunk with
  giant steam forges, factories and walking clankers, Graymourne a port city whose vendors sell a port's goods, Kethrys Spire a
  magical city with spires, laboratories, rune-marked buildings and ethereal creatures.
- **The cities at night** are too dark: some light even at midnight, only if the sparkle and shimmer stay away.
- **Faults in the cities:** invisible beggars in Ashenreach at 02:00; structures floating over Graymourne's docks.
- **The volcanoes:** places seen through from one side; floating, moving bushes; dead trees moving in step (at least 30 different
  combinations of speed, timing, direction and when they move); lava that must look like the pictures.

This file is the resume point: each PR's section says its state.

- **Work:** a PR a piece, reviewed and merged by itself; one editor at a time, in the main tree (`l31-int`). Blender, the image
  server and the three.js page run beside the editor. PRs 2 to 5 are written side by side in worktrees (their shared declarations in the
  headers kept to a line block each), built once and tested in one round, then merged in order: 3 before 4 (both change the scatter).
- **Code:** C++ `RD/RDList31<letter>.cpp`; the stages `983_improvements31.py <part>` (faults, volcanoes, night) and
  `984_cities31.py <part>` (the cities); Blender scripts `pipeline/blender_numpy/*31.py`; data in `SourceArt/list31/`.
- **Tests:** `884 ... -Light`, `888 ... -Light`, `868` steps, each naming its false conditions in `failed`. Every fix is first shown
  failing with its switch at 0 (`rd.<Name>31 0` is the old rule); a fix of data or assets is first shown failing on the old data. Taken names: `rd.NpcRT31`, `rd.ClutterFast31`,
  `rd.ClutterSliceMs31`, `rd.SunLow31`, `rd.FxEnd31`, `rd.WaterFxEnd31`, `rd.QualityQuiet31`.
- **New assets:** textures painted on InvokeAI (`tex31_paint.py`, `SourceArt/list31/textures31.json`), meshes made in Blender,
  each pictured beside the user's picture in a three.js page (`asset_viewer31.py`) before it goes into the game. Images and meshes
  are never committed. Packs in the user's library on `I:` are copied into `Content` only (ignored), as `980 packs` does.

## What the user's pictures show

The pictures stay on the user's machine; this is what they are matched against.

- **Vel Morrath:** white marble throughout, gold capitals, cornices and finials; crimson domes ribbed with gold; long white drapes
  and crimson banners with gold emblems; crimson awnings; a broad stair to a white cathedral with a gold-tipped spire; pale paving.
- **Ashenreach:** black iron and copper; domed boiler houses with rows of glowing orange windows; tall stacks, thick smoke; a
  colossal riveted steam forge pouring molten metal; pipes, wheels, gantries, a crane's hook; rails and a small locomotive;
  round-bodied two-legged walkers with glowing eyes; brown haze and embers.
- **Graymourne:** grey cobbles; stone ground floors under jettied timber-framed storeys; orange clay roofs among dark slate; a tall
  square watchtower with a cupola; a timber wharf; lanterns and signs on iron brackets; canvas awnings; flower boxes; barrels.
- **Kethrys Spire:** dark gothic stone, tall crocketed spires, green copper domes with finials, slim needles; amber and cyan
  leaded windows; long blue and copper banners with sigils; ornate lamps; beams of violet and blue light and a great faint circle
  in the sky; arched bridges; mist.
- **Lava:** a dark crust of drifting plates and ropes on a molten core, brightest at its banks and in its cracks; black ropy rock
  for tens of metres round it; braided channels; thin smoke. No stripes, no straight edges, no plants.

## What the code does now

1. **The dock's floating net** (`884 piles26`, `RDClutter26.cpp:1489-1734`): some pieces never simulated in the Chaos settle and
   were saved at the height they were dropped from. Checked against `piles26_spec.json` / `piles26.json`: `nets_b`'s net on poles
   353 cm, `crates_d` and `crates_f`'s crate 241, `sacks_b`'s sacks 131, 252 and 312, `logs_d`'s log 130. The settle counts "did
   not move" as "at rest". The designs lie in every medieval city. Piles are also laid by their centre's tile only (`:675`), so a
   3 m pile 2.35 m from the quay's edge hangs over the water. `GetSupports30` lists such pieces; its test fails only roof kinds.
2. **The invisible beggars:** a homeless townsperson fades and hides for the night (`RDList24i.cpp:206-211`, away state 3).
   `SetHidden16` (`RDList16d.cpp:34`) hides anyone past 110 m and shows them again when she nears, without asking that state: the
   person is back, every slot faded to 0. By reading; to be shown in play. Two others are read in the same census: the interior
   rule hiding a person outside a building (`RDList16e.cpp:174`), and a fade left part way.
3. **The see-through shelter** is `SM_Ind_Min_Cave`, a mine cave's inner walls with single-sided faces: `cave_hide` in the tents
   (`tents18.json`, all volcanic biomes), `cave` in the lairs, `catacombs` in the ruins. An old test picture shows the same fault.
   `SM_N13_LavaTube` (one single-sided plane) and `SM_Rock_Wall_Bend_A` are to be pictured from both sides too.
4. **Bushes:** `rd.Float29Masters` and `rd.Float30Masters` name the masters whose base bobs. SnowTown's `M_Shrubs02`
   (`SM_DeadWeed01/02`, tundra and caldera) is in neither. Flat grass clumps are seated at one point with the nearest vertex's
   normal and 3 cm of sink; only an upright `bush` is sunk by its footprint (`RDList18.cpp:52-61`).
5. **Dead trees:** `MF_TreeSway` (PureNature_Volcano), no phase of its own per tree. `981 sway` gave a phase to 977's copies and
   Wildlands' trees only: the volcanic biomes are in neither.
6. **Lava** (`RDList29l.cpp`): rivers are ribbons 5 vertices across, a row every 2 m, laid 12 cm over the ground; pools are whole
   2 m quads wherever a corner's share is 0.45 or more: the saw teeth. `MI_SimpleLavaFlow` repeats each V unit (6 m): the bands.
   Pools' UVs run from the continent's corner: the stretching. The ground's glow is spread over neighbouring 2 m vertices. The
   scatter has no lava test in any of its three ways (`RDWildChunk.cpp:437-543`, `FRDWScatter28` at `RDList28a.cpp:1036`, PCG at
   `RDList28m.cpp:286`); only the groups have (`RDList28h.cpp:371`). The ground round it is the biome's pale colour. **Three kinds:**
   rivers, pools, and the cones' gullies (`RDWildWorld.cpp:992`), which are drawn by the pools' sheet on a steep slope: the user's
   first picture. `FindLava29` knows only the first two. Past 300 m the ribbons stop and the ground's glow is all there is: the pale
   orange lenses on the hills in the user's plant picture.
7. **Night** (`RDTownDay.cpp:128-175`; the level's values are `890`'s): at midnight the moon is 2.4 lux, already raised once from 1.0,
   without shadows (so it lights a room's floor through the roof too), the sky light 1.6 x 0.17, the exposure bias 0.6 - 0.6. The sky
   light captures the dark sky and is scaled as well. One set of values for every city. PR 5 logs the four live values first.
8. **Building styles** (`RDTownPlan.cpp:1359-1371, 1476-1493`): a town's buildings take `<Style>.<Part>` pieces: Holy for every
   Vel Morrath building, Forge for Ashenreach, Mage for Kethrys, the default Timber / Thatch / Stone for Graymourne. Style 7 and up
   is read as a flat modern building in eight places, and `RDClutter26Streets.cpp:172` has a second table of the names. A piece's
   `Material` replaces every slot of its mesh. Closed Structures finds a window's glass or boards by its piece's name
   (`WindowHoles18`, measured by `951 windows`), its panes by the style (`RDList17e.cpp:29`); the town map's symbols go by the style.
9. **The plan draws from one seeded stream:** a new draw or plot before the homes moves every later home and container. New things
   are spots placed after the plan from a hashed stream of their own (tested as `PylonFits`), marked with `MarkBlocked`.
10. **Frame rate** (RTX 3060, 4K, DLSS Ultra Performance, noon): the squares are GPU-bound at about 30 (Ashenreach 31.5, Kethrys
    29.5 to 31.5), streets 36 to 41. What costs: skinned bodies in the ray tracing scene, particle effects, lights with shadows.
11. **Assets** in `Content`: SteampunkTrainStation (locomotive, rails, gears, pipes, valves), AugeObservatory (domes, columns,
    entablatures, telescope), Hivemind's Medieval Docks (tiles, beams, lanterns), Eternal Mist's bridges; the stag, raven and small
    dragon with walk and flight clips; VolcanoLand's and PureNature_Volcano's dry lava rocks. On `I:`: Steampunk Zeppelin Station
    (gear machines, metal bridges), 1900s Industrial (brick factories). Not found: a riveted automaton, a giant forge, an alembic
    or orrery, a red and gold dome.

## PR 1: the plan and its tools

This file, the list, `asset_viewer31.py`, `tex31_paint.py`, `textures31.json`, and `TODO.md`'s three entries the user closed.

## PR 2: the docks' floating things, the invisible beggars, the see-through shelter

**Delivered.** What was built and measured: [Graymourne](levels/graymourne.md#the-list-of-2026-12-24-nothing-hanging-over-the-docks-pr-2), [Ashenreach](levels/ashenreach.md#the-list-of-2026-12-24-the-beggars-nobody-could-see-pr-2), [the wilderness](levels/wilderness.md#the-list-of-2026-12-24-the-shelters-seen-through-pr-2).

`RD/RDList31a.cpp`, `983 scan,shell`; `884 piles26` and `975 level` run again.

- **Piles:** why those bodies never simulate is found first (the suspect: a mesh whose complex collision stands for its simple one); a
  body that will not simulate is carried by a box of its bounds, and is named in the log. The settle writes each design's hung pieces:
  those not resting, by contact, on the floor or on a piece that does. `blender_numpy/piles31_check.py` judges the file without the editor.
- **Over the water:** a pile is laid only where its whole circle is on land, else its kind's single piece; a single piece of the docks'
  and the squares' kinds asks its own circle the same (`rd.PileFoot31`).
- **Beggars:** whoever has gone for the night stays hidden whatever the distance and interior rules say (`rd.NightGone31`).
- **Shelter:** every mesh the wilds' pieces lay is scanned for faces seen through from outside (`983 scan`, `shell31_scan.py`: eight
  bearings, two heights), not the cave alone; those judged walls by their pictures are drawn from both sides on copies of our own; or, where
  the outside still reads as a stage flat, a closed rock shelter made in Blender takes the place.
- **Tests:** `884 float31` (the five medieval cities: the support graph's groups resting on nothing among the clutter: none; no pile's or
  piece's circle over Graymourne's water), `884 night31` (Ashenreach from 19:20, she over 110 m off, then beside each at 02:00: nobody shown
  with a faded slot, nobody hidden with collision, seen in a picture), `888 shell31` (the shelter designs, a lair and a ruin with the
  piece, one outside the volcanoes: pictures from eight sides).
- **Done** when each fails on the old rule or data and passes on the new, and the pictures agree.

## PR 3: the volcanoes' plants

**Delivered.** What was built and measured: [the wilderness](levels/wilderness.md#the-list-of-2026-12-24-the-volcanoes-plants-pr-3).

`RD/RDList31b.cpp`, `983 plants` (after `978 burned`, `977 wind`, `977 blend` and `981 sway`; before `944 nanite_wild` and `869`).

- **Bobbing:** every material of the three volcanic biomes' plants has its base's movement judged by its own graph and by pictures, not by
  its master's name alone; those that bob join the rule.
- **Floating:** low clumps are sunk by their footprint against the drawn triangle, as `rd.Scrub18` does for bushes; one that would be buried
  by more than half its height is not laid (`rd.Clump31`).
- **Dead trees:** a project copy of `MF_TreeSway` for the burned and dead trees: from each tree's own random value and place, a speed (0.4 to
  1.8 times), a phase, a direction (any bearing), a strength, and rests: a tree moves for 3 to 12 s and is still for 2 to 15 s, on its own
  clock (`rd.DeadTrees31`, a parameter of the wind's collection). The copies keep the 80 m cut-off and the rigid shadows.
- **Tests:** `888 plants31` (each volcanic biome: the gap of every plant's lowest edge to the drawn ground; the base's drift between frames)
  and `888 trees31`: 12 or more trees' branch tips followed over real frames for 40 s, each pair of tracks compared; no pair in step (and
  with the switch at 0 they are). The count of different combinations (at least 30, by bins of speed, timing, direction and moving time) is
  a second number, worked out from the material's own rule for the trees round her.

## PR 4: lava

**Delivered.** What was built and measured: [the wilderness](levels/wilderness.md#the-list-of-2026-12-24-lava-that-looks-like-lava-pr-4).

`RD/RDList31c.cpp`, `983 lava`. All three kinds: rivers, pools and the cones' gullies.

- **Shape:** the surface is cut from the ground's triangles along a smooth line of the lava's share, with a noisy outline and a ridge of ropy
  rock at the bank; UVs from a local origin, along the flow. The world's height, the walked ground and the saves are unchanged: only the
  drawn mesh and the bank's rock.
- **Material** `M_L31_Lava`: a dark crust of plates and ropes over a molten core, moving at two speeds along the flow, blended so no pattern
  repeats within 60 m; brightest in the cracks and along the banks; the middle faster than the edges. A scrolling surface has no motion of
  its own for DLSS: it is judged in the game's own frames at 4K with Ultra Performance, still and moving.
- **Round it:** black ropy and broken rock on the ground out to 12 to 25 m, easing into the biome's colour; the glow kept to the last metre;
  dry lava rocks along the banks; thin smoke from a few places near her.
- **From far:** beyond the ribbons' reach a thin line of light where the lava runs, not a wide pale lens.
- **Nothing grows on it:** one shared test (the lava's share and the bank's distance) asked by the C++ scatter, `FRDWScatter28`, PCG and
  the groups alike, so no chunk's edge shows; decals, tracks and trails too.
- `rd.GoToLava [river|pool|gully]` puts her on the nearest one's bank; `FindLava29` learns the gullies.
- `rd.LavaLook31 0` is the look before.
- **Tests:** `888 lava31`, one place of each kind: the outline's sharpest turn, the strongest repeat along the flow (autocorrelation), plants
  and decals on the lava (none), the glow's width, a look from 500 m to 1 km; frames against `rd.LavaLook31 0`; pictures beside the user's.

## PR 5: the cities' night

**Delivered.** What was built and measured: [Brokenspire's document](levels/brokenspire.md#the-list-of-2026-12-24-the-cities-night-pr-5).

`RD/RDList31d.cpp`.

- The four live values are logged at midnight first. Then in this order, each at midnight and 02:00 in every city: a smaller cut of the
  exposure (one number, no light added), an even ambient light by the post process, a stronger moon. The sky light's share last: it goes
  through Lumen's gather.
- Inside a town's walls only, easing over 100 m; not in dungeons. The ambient light and the moon cannot tell a room from the street: they
  are eased off as the camera goes under a roof, and a dark room, a lit room and a doorway from both sides are compared at one exposure, in
  Immersive and Closed Structures.
- **Kept only if** list 30's burst of 60 still frames shows no more sparkle and no more noise than before, at 22:00, midnight and 03:00, in
  **all six cities**, over all pixels as well as the dark ones (a wall made lighter leaves the dark set).
- **Aim:** open ground at midnight 1.6 to 2.2 times its brightness now, a person seen at 15 m away from any lamp; noon still well over 1.8
  times midnight (`884 daynight`). `rd.NightLight31 0` is the night before.
- **Test:** `884 nightlight31` with the bursts. The bursts are run again in each city's PR after its new glows, and in the package.

## PR 6: the cities' dressing, and Vel Morrath's temples

**Delivered.** What was built and measured: [Vel Morrath](levels/vel_morrath.md#the-list-of-2026-12-24-the-city-dressed-its-temples-in-white-marble-and-gold-pr-6).

`RD/RDCity31.cpp`: one mechanism, by data, for the four cities, first used here.

- **Set pieces** (`CitySets31` on the generator): a piece, its town, how many, where (beside the square, a main street, the wall, behind the
  landmark, over a street), its footprint. Placed after the plan and before the clutter, crowd, wagon and wanderers are planned, from a
  hashed stream, clear of roads, doors' ways and spots, marked blocked. **No home, resident or container moves** (their lists compared with
  `rd.City31` 0 and 1); the clutter, crowd and carts go round the new things.
- **Building dress** (`CityDress31`): by kind of building, pieces on its roof (dome, finial, spire, stack), its front (banner, drape, rune,
  lantern bracket, awning) and its corners, on measured walls and roofs, never over a door or window.
- **Facings** (`CityFacing31`): the building's style and its draws stay as they are; only the piece's **name** is exchanged, by a hash of its
  seed, through one function that every reader of the style's name uses (the plan, the streets' clutter), falling back to the old piece
  where a facing has none.
- **Names:** `Holy31.`, `Forge31.`, `Port31.`, `Arcane31.`, cleared only by their own part of `984` (`892`, `894`, `896` and `906` each
  delete their own prefix's pieces).
- **Both modes:** after a kit, `951 windows` (its glass and boards) and `957 doors`; every city's test in Immersive and Closed Structures,
  and a picture of the town map (spires and bridges must not hide its streets).
- **Ground:** each town's paving by plan. `rd.City31` is a mask of towns, 0 the cities before.
- **Vel Morrath's temples** (`984 holy`, `blender_numpy/holy31.py`): the temples, chapels and monastery in white marble with gold trim,
  capitals and finials, crimson and gold domes, drapes and banners; crimson awnings on the square.
- **Tests:** `884 city31` (the mechanism: the lists compared, no piece floating by PR 2's measure or in a doorway, every way walked) and
  `884 holy31` (the temples' fronts bright and near white, gold on each), with `holy`, `crowd24`, `wagon25`, `wander25`, `streets26`; `869`
  and a short cook, so that a missing material flag shows now.

## PR 7: Vel Morrath's cathedral, homes and paving

**Delivered.** What was built and measured: [Vel Morrath](levels/vel_morrath.md#the-list-of-2026-12-24-the-cathedral-pr-7).

- **The cathedral** in the same marble and gold: buttresses, rose window, crimson domes, a white spire with a gold star. Its floor lies at the
  street's height with the catacombs' way inside, and stays so: the stair is a broad flight of low steps up to a raised porch and down
  again inside it, no higher than she steps, the full width of the front.
- The homes a plainer cream stone, so the temples stand out; pale paving on the square and the processional way.
- **Tests:** `884 holy31b`: the steps walked up and down by her and by the townsfolk, the catacombs' way, `descend`; pictures by day and
  midnight beside the user's.

## PR 8: Ashenreach's forges and factories

**Delivered.** What was built and measured: [Ashenreach](levels/ashenreach.md#the-list-of-2026-12-24-forges-factories-and-streets-prs-8-and-9).

`984 forge`, `blender_numpy/forge31.py`; the Zeppelin Station and 1900s Industrial packs copied from `I:`, then `952`. The free ground is
measured first (the largest free rectangles of its plan, printed), and the forges sized to it.

- **Three giant steam forges**, up to 18 to 28 m, on both flanks and behind the foundry: riveted boiler towers, furnace doors, a ladle that
  tips and pours a glowing stream into a trough on a cycle, wheels and pistons turning, pipes, gantries, stacks.
- **Four to six factories:** the workshops refaced in sooty brick and iron with glowing window rows, saw-tooth or domed boiler roofs, stacks,
  turning gears on the walls. The homes in soot brick with iron roofs.
- The smiths, the foundry and their services stay. Moving parts are static meshes turned by code, asleep far off; smoke from a few stacks
  near her, the rest a cheap card; new lights without shadows; small glowing parts are no light source for Lumen.
- **Tests:** `884 forge31` (set pieces standing, parts moving, the pour seen, ways clear) with `forge`, `forge10`, `wagon25`.

## PR 9: Ashenreach's streets

**Delivered.** What was built and measured: [Ashenreach](levels/ashenreach.md#the-list-of-2026-12-24-forges-factories-and-streets-prs-8-and-9), with PR 8's.

- A rail siding with a small locomotive standing on it, on a flank or a dead street the wagon, carts and crowd do not use; pipes over the
  streets, a crane with a glowing hook, iron lamps; brown haze and embers.
- **Tests:** `884 rail31` with `wagon25`, `crowd24`, `wander25`.

## PR 10: the clankers

**Delivered.** What was built and measured: [Ashenreach](levels/ashenreach.md#the-list-of-2026-12-24-the-clankers-pr-10).

`blender_numpy/clanker31.py`, `984 clankers`, `RD/RDWalkers31.cpp`.

- Three riveted boiler automatons made and animated in Blender (idle, walk, turn, vent): a 2.2 m porter, a 3 m round-bodied walker with a
  glowing grate and eyes, a 4.5 m hauler. Parts rigid on their bones; steam at the vent.
- **Street walkers**, shared with PR 15: six to eight on the main streets' lanes re-tested at their own radius; they give way to her, the
  wagon and people, are solid to her, are made and taken out of her sight, sleep far off, and are left out of the ray tracing scene past 12 m.
- **Tests:** `884 clankers31`: feet on the ground and not sliding, none through a wall, none stuck over 10 s, she is stopped by one and never
  pinned; frames with and without.

## PR 11: Graymourne's look

**Delivered.** What was built and measured: [Graymourne](levels/graymourne.md#the-list-of-2026-12-24-the-ports-look-pr-11).

`984 port`, `blender_numpy/port31.py`.

- Facings by house: stone ground floors with timber-framed upper storeys, jettied on brackets towards the street where there is room; clay
  roofs for about two thirds, slate for the rest; grey cobbles.
- Lanterns and signs on iron brackets, awnings, flower boxes, barrels by the doors; a timber wharf along the quay; a square watchtower with a
  cupola by the harbour; a stone arch bridge where the plan has room.
- The fog stays the port's own, but thinner on clear days, so the roofs are seen (`rd.PortFog31`).
- **Tests:** `884 port31` with `port`, `port11`, `docks26`, `docks27`, `ships21`, `swim12`.

## PR 12: a port's goods

**Delivered.** What was built and measured: [Graymourne](levels/graymourne.md#the-list-of-2026-12-24-a-ports-goods-the-fog-cough-and-the-ships-logs-prs-12-and-13).

`RD/RDList31e.cpp`, `984 goods` on **every map of the game** (after `910`, `905`, `945 items`, `954 sea` and `978 placeloot`),
`SourceArt/list31/port_goods31.json`.

- A town and trade's own stock, by data, as the fishmonger has: Mairen Pearl pearl rings, amber and coral charms (the charm slot); Old Morgen
  kelp, samphire and sea-holly; Finn Rigger ship's rope (list 29's own), tar and sailcloth; Tamsin Gull the fog-cough tonic and the breath
  draught; Elias Driftwood ships' logs (PR 13); Captain Vey salvaged and cursed finds, drawn anew each game day.
- The herbs are reagents of new recipes; tar and sailcloth mend gear and are materials; the breath draught triples her breath under water,
  which counts in the caves' flooded tunnels, the one place she dives; cursed finds are the relics' kind, lifted at a temple.
- New things have no weight in any dungeon's or wild chest's draw. Their pictures painted as `954`'s.
- **Tests:** `884 goods31` (each stand's lines read and bought, each thing used, one carried into the sewers and through a save, the stock
  changed next day and after a load the same), `868 breath31 -lv caves`.

## PR 13: the fog-cough and the ships' logs

**Delivered.** What was built and measured: [Graymourne](levels/graymourne.md#the-list-of-2026-12-24-a-ports-goods-the-fog-cough-and-the-ships-logs-prs-12-and-13), with PR 12's.

- **The fog-cough:** a mild ailment caught by a long stay in the port's thick fog: a badge, now and then a cough that monsters near her hear,
  her speed 5 % lower; ended by the tonic, by a rest, or by an hour of clear air. Never in a fight, never below that. `rd.FogCough31`.
- **A ship's log** marks one wreck on the wilds' coast, on the maps, with its chest, dug as a treasure map's.
- **Tests:** `884 cough31`, `888 log31` (the place marked, reached and dug).

## PR 14: Kethrys Spire's spires, buildings and sky

**Delivered.** What was built and measured: [Kethrys Spire](levels/kethrys_spire.md#the-list-of-2026-12-24-spires-buildings-and-sky-pr-14).

`984 mage`, `blender_numpy/mage31.py`; pieces under `Arcane31.`.

- **Spires:** gothic spires, round towers with green copper domes, slim needles, 25 to 55 m, as set pieces off the streets; arched bridges
  between towers over the streets where there is room.
- **Buildings:** copper caps and finials, rune bands and circles, amber and cyan leaded windows, long sigil banners; the laboratories known from
  the street (a glass dome, a great alembic with coloured liquid, an orrery turning, coloured smoke).
- **The sky:** beams over the black tower and a slow faint circle of light, unlit meshes, stronger at night.
- **Tests:** `884 mage31` with `spire`, `kethrys21`. This square has the least to spare: what costs there goes to the streets.

## PR 15: Kethrys Spire's creatures

**Delivered.** What was built and measured: [Kethrys Spire](levels/kethrys_spire.md#the-list-of-2026-12-24-the-creatures-of-light-pr-15).

- On PR 10's walkers: a stag of light, a small dragon, ravens of light, and a drifting jellyfish made in Blender, in a masked glowing material
  of our own; six to ten; she passes through them; they cannot be struck.
- **Tests:** `884 creatures31`, as `clankers31`.

## PR 16: the Shipping package

`869`, a full cook, `package_mistward.ps1 -Test` into `builds\list31`, with runs for a lava bank and the four cities by night; the night's
sparkle judged again with every new glow; the frame rates of the squares and streets against `builds\perf31` by `perf_mistward.ps1`; pictures
from the package (a material missing a usage flag is grey only there); `docs/improvements31_report.md`, the guide, `CLAUDE.md`, the levels'
documents, the rules files, `TODO.md`.

**Delivered.** What was measured, what it found (the old cobbles through the paving at midnight, the new looks' own sparkle) and what is left: [the report](improvements31_report.md).

## Order

1. PR 1.
2. PRs 2 to 5 written side by side, one build, one round, merged 2, 3, 4, 5. Meanwhile the Blender kits of PRs 6 to 15 are made and compared
   in the three.js page.
3. PR 6 first of the cities (its mechanism), then 7 to 15 in order: they share `RDTownPlan.cpp`, `RDCity31.cpp` and brokenspire's map. The
   goods of PR 12 and their pictures are made beside 8 to 10. `869` runs after every PR that adds materials.
4. PR 16.

**Frame budget:** each city's square and main street at noon and midnight, `rd.City31` on against off in one session; **5 % for the whole
list in each city**, not for each PR, decided in the package (PR 16); in the editor each PR says what of it it has used. Over it, pieces go
before the PR is merged.

## Review

An independent reviewer read the plan against the list, the pictures and the code (2026-12-24): 24 findings, all taken. The largest: the
night's values were another stage's (the moon is 2.4 lux, not 1.0); the lava of the user's first picture is a third kind, the cones'
gullies, which no finder or test visited; Closed Structures and the town map were not mentioned; a facing must not be a new style number;
kits need prefixes no stage deletes; only three meshes were looked at for the see-through places; "in step" must be measured on the
drawn trees, not worked out from the rule that moves them; a pile's piece must be judged by contact, not by its height alone; there is no
stamina for the fog-cough to slow; the cathedral's floor leaves its stair nothing to climb to; PRs 6 and 7 were too big and are split.

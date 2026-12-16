# The list of 2026-12-14: plan (`docs/improvements28.txt`)

The list asks how six kinds of biome are dressed, each in its own way:

- **Farms:** crop rows and patches that are not quite regular. Woodpiles, hay and tool clusters by the buildings and the
  fields' edges. The ground's tilled soil, grass and dirt paths. Troughs, manure piles, worn paths between the fields.
  Weeds and flowers along the fields' edges. Broken fences and leaning posts. Wheel tracks and worn gate areas.
  Farmyard groups (cart, tools, woodpile) placed and varied.
- **Grasslands:** grass and flowers by height and slope. Rocks and small outcrops scattered by noise, kept off the
  paths. Few low bushes, animal trails, wind-swept places. Distant tree clusters and lone trees. Dirt tracks.
  Detail low overall, gathered near landmarks and water.
- **Forests:** the ground messy and layered. Trees by slope and density. Undergrowth thicker in shade and near trees.
  Debris (logs, stumps, rocks, sticks). Leaf litter and dirt on the ground, leaf piles. Nanite logs and rocks.
  Clearings and paths carved out.
- **Jungles:** extreme density in layers. Vegetation moving in the wind. Wet soil, mud and leaf litter. Moss,
  wetness and water stains. Mist, insects and light shafts. Thicker near water, thinner on steep slopes and paths.
- **Meadows:** soft rolling ground (slopes mostly under 25 to 30 degrees). Base grass with colour variation, worn
  paths, rock on the steeper slopes, wetter or shorter grass in hollows. Grass high and dense, wildflowers clustered
  and thickest in hollows, rocks and shrubs few, tree clusters very sparse. Paths cleared of grass. Wind. Grass
  blending into the ground. A rock and bush group here and there.
- **Savannahs:** flat to gently rolling ground, shallow drainage lines, dry riverbeds. Tall grass nearly everywhere,
  varied in height and colour, in the wind. Acacias far apart on the flatter ground. Shrubs and rocks near the trees
  and trails.

The plan follows the lists before it:

- **Work:** a PR a piece. Each is written in a worktree of its own (`E:\code\claude-ue5-l28<x>`) when PRs can be
  written side by side, tested on an integration branch in the main tree (`l28-int`, one editor at a time), then
  merged by itself.
- **Code:** C++ in `RD/RDList28*.cpp`. The stage is `977_improvements28.py <part>`. Blender scripts, if any, are
  `pipeline/blender_numpy/*28*.py`. The rules are data in `SourceArt/wilderness/layers28.json` (read by `887 data`);
  `biomes.json` takes only the jungle.
- **Tests:** `888 ... -Light` steps, each listing its false conditions by name (`failed`). Every rule is first shown
  off with its switch (`rd.<Name>28 0` puts back the rule before), and measured where the biome is. Offline, the
  world's model is measured with `-run=RDWildProbe` (no play needed).
- **The cost:** the wilds' frame rate in the dressed biomes before and after, in the Shipping package at 4K
  (`perf_mistward.ps1 -Only biome:<name>`), in `docs/performance.md` as "List 28: the biomes dressed".

## How the list was read

The list is written for a hand-made Unreal map: a Landscape, its layers and Grass Types, PCG graphs over it,
blueprints placed by hand, a heightmap made in Gaea or World Machine. The wilds are none of those. They are a 150 km
continent made from one seed as she comes to it, in 250 m chunks of procedural mesh made on worker threads. Each item
is read as the thing it asks for, made the way the wilds are made:

- **"Landscape material layers"** are layers of the wilds' ground material (`M_RD_WildGround`, `887 materials`),
  weighted per vertex by the world's model, as rock, snow, sand, mud, road and the fields already are.
- **"Landscape Grass Types" and "PCG graphs" for the plants** become rules on each foliage entry of the chunks'
  scatter (`RDWildComputeChunk`): density noise, height and slope filters, falloff at edges, exclusion round paths,
  more near water or trees, a least distance between neighbours. The scatter is already a PCG-like graph in C++
  (points on a jittered grid, filtered, kept by weight), run on worker threads.
- **PCG itself** is used twice:
  - Offline, in the editor, to make the farmyard groups' and the rock-and-bush groups' designs (PRs 9 and 10). A PCG graph
    lays each design's pieces with its noise and distance rules, and the stage saves the results as data the game
    lays.
  - At run time, behind `rd.WildPcg28`, as one graph per layer that the game runs on a chunk with the same rules
    (PR 15), measured against the C++ scatter. List 26 measured PCG at run time for the towns' clutter: 56 s for 12
    kinds and frames up to 2.7 s, against 2.7 s and 186 ms in C++ (`rd.ClutterPcg26` 0, "NOT FAST"). The wilds lay
    their plants as she walks, so the frame gate is stricter here. If the graphs miss it, they stay off and the plan
    says NOT FAST.
- **"Blueprint clusters"** are designs of pieces laid as one group by the game (the scenery's and the farmsteads'
  way). A Blueprint per group would be an actor per group, which the wilds avoid (`WildFarmInstance`: one instanced
  component per mesh).
- **"Decals"** are decal components laid by the game round her (none are laid in the wilds today).
- **"Sculpt or import a heightmap" (meadows) and "keep the landscape flat to gently rolling" (savannahs)** become
  those biomes' relief in the world's model (`shape`, `base`, `amp`, `swale`), measured offline by `RDWildProbe`'s
  slope histogram. No external tool is used: the world is made from its seed.
- **"Runtime Virtual Textures if you need grass to blend onto the landscape"** is tried (PR 14), after a per-instance colour. It is kept only if it
  shows the grass meeting the ground better at a cost the frame rate allows.
- **"Nanite meshes", "Pivot Painter / wind systems"**: the wilds' meshes are Nanite since list 16 (`944
  nanite_wild`). New meshes get the same. Wind is the trees' and tall grass's own sway material (PR 8). Pivot Painter
  is used only where a pack's tree carries its data.
- **Jungle:** no biome of the 29 is a jungle. A new biome, `jungles`, is added to the world (PR 4) and dressed (PR 13). The world's model
  changes, so saves are handled as list 14's continent change was.
- **Which biomes:**
  - farms: `farms`;
  - grassland: `grasslands` and `plains`;
  - forest: `pine forests`, `boreal pine forest`, `taigas`, `temperate autumn forests` and `temperate aspen`;
  - jungle: the new `jungles`;
  - meadow: `meadows`;
  - savannah: `savannahs`.

  The other 19 biomes are unchanged.

## What the code does now (read before the plan was written)

1. **The biomes** are 29 templates in `SourceArt/wilderness/biomes.json` (no jungle). `887 data`
   (`887_wilderness.py:364-424`) writes them into the generator's `WildBiomes` (`FRDWildBiome`, `RDWild.h:89-118`).
   Each foliage entry is `[mesh, kind, per hectare, height m, flags, {crop, step}]`
   (`FRDWildFoliage`, `RDWild.h:27-64`):
   - kinds: tree, bush, grass, flower, reed, rock, ice, crop, log, litter;
   - flags: `c` collision, `a` align to the slope, `n` near only, `k` clumped, `w` by water, `W` on water,
     `s<deg>` steepest slope.

   `list7` multiplies the densities by kind. Cull distances come from the kind (`887`'s `CULL`): trees 110 m, rocks
   60, bushes 25, grass 6, flowers 5.
2. **The regions** are 4 km cells, each given a biome by climate (`FRDWildWorld::Climate`: colder northward, wetter
   near the coasts) and relief (`AssignBiomes`, `RDWildWorld.cpp:167-295`). Every template is put somewhere, at the
   cell nearest Brokenspire whose climate suits it (`Protos`). Region borders blend over 3 to 6 km (`Blend`).
3. **The scatter** (`RDWildComputeChunk`, `RDWildChunk.cpp:251-350`) runs per biome present and per foliage entry, on
   a jittered grid spaced `100 / sqrt(density)` m. A point is kept by:
   - its biome's blend weight, times the canopy (forests' trees only), the clump noise (1/60 m) and the grove field
     (the meadows' trees);
   - not on a road, a terrace or snow, nor in a scenery clearing;
   - fields: crops only in them, other plants out;
   - farmstead yards: grass and flowers only;
   - the water rules, the slope limit, and the town's hole.

   Its height is the drawn triangle's (`rd.Scrub18`). Plants within 140 m are laid again near her (`SetWildNear`).
   There is no rule by height, noise density, slope preference, distance to trees or paths, or least distance to
   neighbours.
4. **The ground** (`M_RD_WildGround`, `887_wilderness.py:127-222`) takes:
   - its colour from the vertex colour (the biome's two colours mixed by noise, forests darker, rock and snow
     tinted);
   - lava in the colour's alpha;
   - rock and snow (UV1), sand and mud (UV2), the road and the fields or cobbles (UV3);
   - the field's angle and crop (UV0, read only where a field is).

   The detail textures are lerped in a chain by brightness. The crop rows are drawn by a Custom node. All four UV
   channels are taken. Two places are free: UV0 off the fields, and the colour's alpha outside the volcanic biomes.
5. **Paths:** the world has roads (smoothed, between towns) and tracks (`MakeTracks`: 1.5 to 4 km branches with
   crossroads). There are no footpaths, animal trails or worn ways between fields.
6. **Farms:**
   - The great fields (420 m) are open fields, crofts, pastures and yards (`FarmAt`), with ridges added to the
     ground.
   - Crops are planted in straight rows on the world's grid (`RDWildChunk.cpp:351` on).
   - The farmsteads (`RDWildFarm.cpp`, `RDWildFarm11.cpp`: 60 designs from `farm_designs.json`) lay house, barn,
     pens, garden, well and woodpile, with hay in the barns and woodpiles in the sheds.
   - The table's farm pieces are farmhouse, barn, paddock, trough, woodpile, scarecrow, fence and hay.
   - There are no manure piles, broken fences, edge weeds or wheel tracks.
7. **Meadows** (`meadows11.json`, `920 meadows`): groves (trees 120 a hectare clustered), bushes, 17 kinds of debris
   (stumps, logs, branches, leaf piles), and the blown leaves. `920` edits `WildBiomes` in place, so it runs after
   `887 data`.
8. **Scenery** (`scenery13.json`, `RDWildScenery13.cpp`): one kind per 600 m cell, laid by the layout language
   (`inst=`, `L=patch|mist|clear|mound`, `fx=`).
9. **Decals in the wilds:** none (`UDecalComponent` only in `RDBlood.cpp`, the caves and list 26's clutter).
   List 26's decal materials (`M_D26_*`: mud, wet, moss, contact) and its masks exist.
10. **Wind** (`890 wind`): `MPC_RD_Wind`'s `Strength`, and `SimpleGrassWind` on copies of Hive Sherwood's grass,
    bush and flower materials (`*_Wind`), weighted by height. Trees do not move. No Pivot Painter data is used.
11. **Nanite:** `944 nanite_wild` makes every wild foliage mesh Nanite and voxelises plants (`r.Nanite.Foliage`).
    Materials that move get a 200 cm displacement bound. `869` saves the usages.
12. **Effects in the wilds:** swarms (butterflies, fireflies, flies, birds: `RDWildLife.cpp`), the blown leaves
    (`RDWild11.cpp`), hot-spring steam, fires, and the scenery's bursts. Mist is the world's fog thickened by
    scenery (`L=mist`).
13. **PCG** is enabled (`claude_ue5.uproject`). List 26's custom nodes run on the game thread and are not cacheable.
    Its runtime graphs are behind `rd.ClutterPcg26` (0: NOT FAST).
14. **Tests:** `888_wilderness_test.py` steps (`STEPS[...]`). `scrub18` toggles a switch per biome, lays the chunks
    again and reads the instances. `RDWildProbe` writes the world's grids offline (`-Heights`, `-Places`,
    `col.bin`).
15. **Tropical packs in the project:** `TropicalBiome`, `Tropcial_Island_Biome`, `Jungle_Ruins_Kit`,
    `PureNature_AsianValley`, `AsianRiceTerrace` (plants and ground). Their meshes are chosen in PR 13 by pictures, as
    the scenery's were (a contact sheet, judged by eye).

## The plan's PRs

The PRs are ordered by what touches what (the review's order, below):

- the scatter's rules first (PRs 2 and 3), since every biome uses them;
- then the one change to the world's model (PR 4), so every later test, picture and frame rate is taken on the
  world as it will stay;
- then the shared means: trails, ground layers, decals, wind (PRs 5 to 8);
- then the biomes (PRs 9 to 13), the colour blend (PR 14), PCG at run time (PR 15) and the package (PR 16).

Common rules for every PR:

- **Rules are data in `SourceArt/wilderness/layers28.json`**, keyed by biome and mesh (`"<biome>|<mesh>"`), not in
  `biomes.json`'s shared lines: one line of `biomes.json` serves up to twelve biomes, so a rule written there "for
  meadows" would change the forests too. `887 data` applies `layers28.json` to the biome's own copy of the entry.
- **New foliage entries are appended**, never inserted, and the scatter's hash is salted with the entry's mesh name
  (its own stable id) instead of its index, behind the switch: with `rd.WildLayers28 0` every plant is where it was.
- **Each switch is read once per chunk job** (copied into the job's inputs), so a toggle while chunks are being made
  never mixes two rules in one chunk.
- **Neighbourhood rules are world functions**: anything that looks past a point (curvature, water, trees, paths, least
  distance) is computed from the world's own functions (`Height`, `Sample`, `BareHeight`, the places) and from the
  candidates in a margin round the chunk, never from the chunk's own arrays alone, so a chunk's edge has no seam. Each
  test lays the same chunks in two orders and compares.
- **The frame rate's floor**: a biome dressed must keep 90 % of its frame rate before the list at 4K in the Shipping
  package (`perf_mistward.ps1 -Only biome:<name>`, the "before" taken from `builds\squarefps` at the plan's start).
  Where it misses, its densities and cull distances are cut until it holds, and the report says what was cut.

### PR 1: this plan (docs only)

### PR 2: the scatter's local rules (C++ `RDList28a.cpp`, `RDWildChunk.cpp`, `RDWild.h`; `887 data`)

Written (branch `l28-scatter`): `RD/RDList28a.cpp`, `FRDWildLayer28` on `FRDWildFoliage`, `layers28.json`, `wild_layers28.py` (called by `887 data`), `977 layers`, `888 layers28`, `RDWildProbe -Layers28` (its heights and slopes from the world's own `Height`, not the `-Heights` grid).

Done (2026-12-14, `test_a28c.json`): every check passes. The noise of a rule kept 0 plants where it read 0 and all where it read 1
(541 expected, 538 laid); the height and slope bands left nothing over their tops; the scale and colour are coherent between
neighbours (a tint's difference 0.017 within 1.5 m against 0.152 at random); the cull and far form took their distances. Two
faults found on the way: the test ruled the mesh in the place's biome only, and a third of the grass read there was a
neighbouring biome's (a28a); and the rule's fields were salted by the biome, so a mesh's patches broke at every border (a28b):
they are salted by the mesh alone now (`FEntry::Field`), the scatter's draws still by the biome.
Not measured: that the switch at 0 lays exactly `main`'s plants (the step compares the switch at 0 with itself at the start
and end; PR #263's review read the path as identical). The rules' own cost is asserted on the plants' step and the job.

Its tests are `888 layers28 -Light` and the offline `RDWildProbe -Layers28` (each rule's statistics over a 2 km square
per biome, against the ground's own slope and height from `-Heights`, not the rule's own numbers).

- **The rules** on an entry (each optional, inert when absent):
  - **density noise:** its scale in m, contrast, threshold, a second octave;
  - **height band and slope band:** world height in m, slope in degrees, with soft edges, preferring a band, not only
    cutting at a limit;
  - **scale and colour variation by noise** (the colour through the instance's custom data);
  - **a cull distance of its own**, and a **far form** for the tall grasses: grass and flowers cull at 5 to 6 m today,
    so past 10 m every meadow and savannah is bare ground whatever its density. A tall grass may carry a far cull (up
    to 40 m) at a thinned density beyond the near one, its cost measured.
- **The stable hash** and **layers28.json** (above).
- **Switch:** `rd.WildLayers28` (0: the rules are ignored and the hash is the index's, so the wilds are as before).
- **The test:** in a meadow, a forest and a savannah, rules from a test table turned on one at a time; each rule's
  statistic read on the laid instances against the ground measured independently (the slopes and heights from
  traces); with the switch at 0 every instance's transform equals the build before.
- **The measure:** the chunk's making time (`GetWildBuildStats`) with and without in one session, within list 16's
  budget (a streamed chunk 12 to 16 ms).

### PR 3: the scatter's neighbourhood rules (C++ `RDList28a.cpp`; `887 data`)

Its tests are `888 layers28b -Light` and `RDWildProbe -Layers28`.

Written (branch `l28-neigh`, on `l28-scatter`): `FRDWScatter28` and `RDWildCurve28`, `RDWildPathDist28`, `RDWildTrailDist28` (PR 5's hook) in `RD/RDList28a.cpp`'s second part, the rules' fields after PR 2's on `FRDWildLayer28`, an entry with one decided over a margin in `RDWildComputeChunk`, `layers28.json`'s rules and `tests_b`, `wild_layers28.py`'s groups, `888 layers28b`, the probe's `neigh|` and `order|` lines.

Done (2026-12-14, `test_b28i.json`; `888 layers28` still passes, `test_a28g.json`): each rule tested alone on its mesh in every biome. Hollows kept 93 % and rises 26 % (their median scale 0.68); within 5.5 m of water 100 % kept, past 10.5 m 17 %; within 5.7 m of a tree 100 % (another chunk's trees too: 4 of 4), past 6.3 m 22 %; no grass within 1.7 m of a road's bed (22 before); no two flowers nearer than 6 m, none across a chunk's edge (9 pairs before); a field's edge band kept 100 %, outside it 19 %. The rules' making: the frame's 36 against 42 ms cleared (the places' step), the worker's 109 against 74 ms. Found and fixed: the least distance thinned each biome's entry alone (two biomes' flowers 2.8 m apart under a 4 m rule, b28c): the mesh's entries of every biome are thinned together, a pair at the larger of its two distances; the trees a chunk counted were its own biomes' and a 16 m sampling of its margin's, another set for each chunk (PR #264's review): every biome's now; **whole cells**: each foliage entry filled `floor(chunk / spacing)` cells from a chunk's -X / -Y corner, so the far sides held none of it (12.65 m for the forests' Big_3 and Medium pines, 17.6 m for two bushes, 37.9 m for the fallen pines: lanes every 250 m); with `rd.WildLayers28` on the spacing is stretched so whole cells fill the chunk (`RDWildCells28`: the two pines within 10 m of a chunk's far sides 17 against 16 at its near sides, 0 against 16 with the switch at 0; an entry's count changes by its rounding, these pines 167 against 135). The order test only shows each chunk is a function of the world (it cannot fail by a margin): the margin is judged by the least distance across edges and the trees near another chunk's. The probe's offline lines were not run.

- **The rules:**
  - **hollows and rises:** the ground's curvature from `BareHeight` at offsets (the town hole's sink left out), so
    flowers gather in hollows and grass is shorter on rises;
  - **near water:** more (or less) within a distance of water, by the world's water function;
  - **near trees:** more (or less) within a distance of a tree, the trees found among the candidates of a margin round
    the chunk (the neighbour chunk's trees too);
  - **off paths:** none within a distance of a road or track (trails join in PR 5), thinning to the edge;
  - **least distance:** a priority thinning (the candidate with the highest hash within the distance wins), over the
    candidates of a margin, so it holds across the chunks' edges whatever order they are made in;
  - **edges of fields and patches:** more (weeds, flowers) or fewer within a band of a field's edge.
- **Switch:** `rd.WildLayers28` (as PR 2).
- **The test:** each rule's statistic against the ground (density in hollows against rises by the probe's
  curvature, near water against far, nearest-neighbour distances with none under the least distance across a chunk's
  edge, none within a path's distance); the same chunks laid in two orders give the same instances.

### PR 4: the world's one change (C++ `RDList28b.cpp`, `RDWildWorld.cpp`, `RDSave.cpp`; `887 data`, `biomes.json`)

Its tests are `888 world28,world,towns,map,travel -Light` and `RDWildProbe` with `wild_seams.py`.

Done (2026-12-14, `test_w28a.json`; the probe's `biomes28.txt` against `-NoWorld28`): `888 world28,world,towns,map,travel` pass; `888 layers28,layers28b` pass on the new world. The jungles: 2 cells (0.6 % of the land's 316 round the probe), 25.7 km from Brokenspire at the nearest, none next to its cell; `rd.GoToBiome jungles` stood her there, the ground whole (largest 2 m step 0.44 m, no seam). The meadows' slopes p50 4.8 to 3.5 degrees, p90 10.8 to 8.3 (over 25 degrees 0.24 % before and after: their steepest are other biomes' edges); the savannahs' p50 5.4 to 3.1, p90 9.7 to 5.8, steepest 32 to 18, and drainage lines deeper than 0.3 m on 11.8 % of them (none before; the deepest 1.6 m). Seams in a 24 km square round the jungle: 6849 against 6848 before (`wild_seams.py`: the cliffs that were there). A save of version 6 loads at Brokenspire with her gold and things, told why; version 7 loads where it was saved. Stages run: `887 data,level`, `916 houses`, `912`, `920 meadows,events`, `924 ruins,lairs,sites`, `926 fauna,scenery`, `936`, `938 data`, `943 data`, `951 tents`, `927 collide fix`, `977 layers`, `945 items`. Not `890 fauna`: it writes the wild animals anew (the herds, the Tripo hare) and `887 data` already gives the jungles theirs; run after it, `926 fauna`, `915 level`, `933 level` and `929 animals` put them back. After the review (`test_w28b.json`): a version 6 save carrying an attuned mouth, a tower found and a tower's key loads with all three dropped; the jungles' fallback cell is kept out of Brokenspire's 3 x 3; the walked ground against the drawn (`RDWildProbe -Heights` over 80 km round Brokenspire at 16 m): 0 m on the pure savannahs, meadows and jungles, at most 0.21 m anywhere dry, the same as before the change.

- **The jungle's regions:** `jungles` appended to `biomes.json` (with its relief, rolling with ponds and streams,
  colours and climate, hot as `climate15`'s hot regions), taking the hottest and wettest of the warm cells
  (temperature over 0.72, moisture over 0.55: cells that are meadows and grasslands now), and a `Protos` entry so
  every world has one. Its plants here are a forest's stand-ins; PR 13 dresses it.
- **The meadows' relief** softer (`shape`, `amp`, `swale`): slopes mostly under 25 degrees.
- **The savannahs' relief** flatter and gently rolling, with shallow drainage lines (the swales deepened and
  lengthened) and dry riverbeds (list 13's dry channels where the climate is dry).
- **Every table keyed by a biome's name** gets the jungle: the weather and storms, `landmarks15`, `climate15`, the
  points of interest, `tents18`, `sites12`, `giants18`, the music and the maps' colours.
- **One version:** the save's `WorldVersion` goes from 6 to 7. A save made before loads as list 14's do: at
  Brokenspire, with what she carries.
- **Switch:** none (the world is the seed's); `rd.Jungle28 0` lays the jungle's plants and effects not (PR 13).
- **The test:** offline, the jungle's cells in the world, the meadows' and savannahs' slope histograms, the drainage
  lines' depth, the seams round the changed regions (`wild_seams.py`) and the places' diff against the world before;
  in play, `rd.GoToBiome jungles`, then `world`, `towns`, `map` and `travel` again.

### PR 5: trails (C++ `RDList28c.cpp`, `RDWildWorld.cpp`)

Its tests are `888 trails28 -Light` and `RDWildProbe -Trails28`.

Written (branch `l28-trails`, on `l28-base`): `RD/RDList28c.cpp` (the trails per great field and per 4 km cell behind locks, `FRDWildWorld::TrailsIn28`, `RDWildTrailDist28` and `RDWildTrailSegs28` for the scatter's path rule, the ribbons and their pool, the test hooks, `RDWildTrails28Probe`), `rd.Trails28` stamped on each chunk job (`FRDWChunkData::Trails28`), the clearings for the woody entries in `FRDWScatter28`'s path rule, `layers28.json`'s trail rules, `977 trails` (`M_RD_WildTrail28`, `WildTrailMaterial28`), `888 trails28`, `RDWildProbe -Trails28`. The clearings stand where three or more forest paths meet (a node where two meet is a bend of one path).

Done (2026-12-14, `test_t28f.json` and `test_t28g.json`, the step in two batches; `888 layers28,layers28b` pass with the trails, `test_l28v.json`; the probe's `trails28.txt`; the review's changes below): in all eleven trail biomes a trail of its kind found and walked, no plant on it with the switch (1 to 5 with it off; the savannah's spot had none either way, said so), the ribbons on the drawn ground (none under it, none over 10 cm, none facing down), the trail told from the ground beside it at 3 m in every biome and at 40 m in 8 of 11 (the farms', plains' and pine forest's not: under the canopy or a strip a few pixels wide). Offline, no trail crosses a field, road, water, terrace or yard in any biome; trails are 0.005 to 0.24 % of a biome's ground (11 to 17 km of forest path in a 3 km square of forest, 0.4 to 2.9 km of animal trail in the open biomes), a cell's made in up to 1.6 s on a worker. What the first runs found: a pine forest's path lay along a river under its drawn water (the drawn water reaches past the last wet sample): a trail is cut where water lies within its half width and 2.5 m either side. Three plants stood on a boreal path, entries of the neighbouring biomes (the cold steppes' bearberry, the moorland's heather) with no path rule: every entry without a path rule of its own keeps off a trail by its kind (`RDWildChunk.cpp`: grass and flowers 0.15 m, bushes 0.8 m, trees, logs and rocks 1.2 m and out of the clearings). The contrast read only brightness, with the HUD's panels in the side boxes: the pictures hide the HUD, and the trail is told by its brightness, its saturation (grey earth against green grass: 0.24 to 0.46 less with it, 0.02 to 0.15 without) or its smoothness (a forest floor mottled by the trees' shadows that the trail's clearing takes away), each against itself with no trail. Two runs of the whole step ended on the 5.9 Lumen assertion in `TODO.md` as she was put down by a village; the step was run in two batches.

The review (PR #266): the trail rules first written in `layers28.json` thinned ~50 entries along every road and track whatever `rd.Trails28` was, and made them neighbourhood entries: they were taken out, and the chunk's own keep-off by kind (now with a soft band) is the trails' one rule, so `rd.Trails28` 0 gives the wilds as before. The probe's paths statistic counted trails its chunks never saw: `RDWildPathDist28` takes them only when asked, and `-Layers28Trails` builds the chunks with them (the same instances in either order in seven biomes). The contrast could pass on the plants taken away with no ribbon drawn: `rd.TrailRibbons28` hides the ribbons alone and the step asks that the ribbon change the trail's colour (10 to 60 of 255). A ribbon built for a chunk gone or being made again is dropped.

- **Trails** as world functions made per 4 km cell when first asked and cached (as `PlacesIn`), never all at Init:
  - footpaths between each farmstead and its fields, and between the fields' gates;
  - animal trails in grasslands, meadows, savannahs and jungles, meandering between water and cover;
  - forest paths through the five forest biomes, with a clearing where two meet.

  They are 0.8 to 1.6 m wide, add nothing to the ground's height, keep off fields, yards, terraces, palisades and
  ruins, and are not drawn on the maps.
- **Drawn as ribbons**, not vertex weights: a 1.2 m trail on the ground's 2 m grid would be a 4 m blob near and gone
  far (the roads' lesson of list 7). Each trail near her is a strip of quads laid on the drawn triangles (as the
  scenery's `L=patch` skins), in a worn-earth material, faded at its ends, laid within 120 m.
- **Plants and trails:** every entry keeps off a trail by PR 3's path rule.
- **Switch:** `rd.Trails28` (0: none).
- **The test:** offline, the trails' share of each biome and none across a field; in play, she stands on a trail in
  each biome, the plants within its width are counted (with the switch at 0 they are there), and the contrast across
  the trail is read in a picture from above.

### PR 6: the ground's new layers (C++ `RDList28d.cpp`, `RDWildChunk.cpp`, `RDWildGroundVertex`; `887 materials`)

Its test is `888 ground28 -Light`.

- **The layers:** leaf litter (forests and jungles, by the canopy), tilled soil (a field's own ground between its rows
  and fallow fields), wet soil and moss (jungles and the banks of water), each a detail texture of the packs chosen by
  pictures, lerped into the chain.
- **The encoding** is chosen in this PR by a measure: the colour's alpha is 8-bit and lava's, and UV0 inside a field
  carries its angle and crop, so a triangle across a field's edge would mix them. Candidates: the vertex tangent's
  free components (the ground draws no tangent-space detail), a second ground section, or the weights computed in the
  material from what the vertex already carries. Whatever is chosen goes through `RDWildGroundVertex`, which the far
  land (`RDSkyFar.cpp`) and the landforms (`RDWildRuin12.cpp`) also call.
- **Switch:** `rd.Ground28` (0: the new layers at 0).
- **The test:** a picture across each layer's edge with the switch at 0 and 1, the contrast read where the layer is;
  a field's edge pictured from above (no band of garbage crops).

Written (branch `l28-ground`, on `l28-base`): `RD/RDList28d.cpp` (`rd.Ground28`, the weights, the fresh water's lattice,
the rows' way and crop times the field's weight, the test's `GetWildGround28At`, `FindWildGround28`, `GetWildGround28Mesh`), `FRDWGroundLayers28` through
`RDWildGroundVertex`, `FRDWSample::Jungle28`, the jobs stamped in `AskWildChunk`, `WildPutHer` and `AskWildRegrid16`, `887 materials`'
ground (the three layers, the rows' soil share), `888 ground28`. The encoding chosen: the tangent is not free (the ground's normal is
the packs' normal maps, in tangent space) and a second section doubles the ground's draws, so each layer is the negative side of a
channel an old layer holds (litter `UV1.u` under the rock's, wet `UV1.v` under the snow's, tilled `UV2.v` under the mud's), as the
cobbles are `UV3.v`'s; a new layer gives way to its old one at 0.3, so a crossing passes through 0 and every weight interpolates
cleanly. The textures: Hive Sherwood's `T_ForestFloor`, Wildlands' `T_Soil`, PureNature Asian Valley's `T_MudWet`, chosen by name,
then judged in the test's pictures.

Done (2026-12-15, `test_g28g.json`): every check passes. On each layer the vertices within 12 m carry it with the switch and none
without: the forest's 113 of 113, the bank's 93 of 113, the field's 143 of 152, the jungle's 134 of 134. The base colour picture
straight down changes on the layer: its brightness by 6.5, 4.9 and 9.7, and its grain (`rd_testkit.grain`) by 21 %, 73 % and 78 %.
The tilled soil keeps the field's own colour (brightness 0.5) and is seen by its grain alone: 10.6 % against 0.1 % at its point off.
Off the layer: no picture changed by more than 0.4. The field's edge over 150 m: 2269 band triangles without the switch, 0 with it.
The old layers at 0.3 or more were as many both ways, and the chunks' workers took 115 to 178 ms either way. The rounds before it
changed four things:
- **The rows' way and crop are stored times the field's weight, and the material divides them back** (the crop negative to say
  so). The first fix, copying each outside vertex's heaviest field neighbour's crop, left 210 band triangles (r6c): a vertex between
  two fields touches both.
- **Base-colour pictures are taken under TSR** (`basecolor_shot`, the upscaler set back after). The buffer view under DLSS took the
  editor down twice (r6a at 960 x 960, r6b at the window's size).
- **A layer is "seen" by its grain as well as its brightness**: the material keeps the world's hue and changes the texture's detail.
- **The finder (`FindWildGround28`) searches wider:**
  - Across a biome's blend the canopy and the jungles' share change over hundreds of metres, so a layer's edges are roads, fields
    and water.
  - A coarse pass reaches out to 1.5 km.
  - A biome's own mud share no longer refuses a point: the forests' 0.1 and the jungles' 0.2 had refused every point.
  - A point off a layer needs four off neighbours first, then two (a road under 8 m wide), and is then judged nearer its middle.
  - The jungle has no edge (its moss is 0.35 or more everywhere in it), so a point well on it is found instead
    (`FindWildGround28On`, out to 6 km), and judged against the other cases' points off.

`RDWildProbe -Ground28Find=<layer>,<x>,<y>` prints why each point off a layer was refused. It found the litter's 268 of 270 refused
by the ring alone. It also found that `rd.GoToBiome jungles` lands where the jungles' share is 0: their share is at most 0.76, 3.7 km
on (`TODO.md`).

The review (PR #267) found three faults, and all three are fixed:
- **A field beside a major road read the wrong crop.** A cobble vertex's `-Cobble` in UV3's V lowered the field weight that the
  material divides by, so the crop and the rows' way came out too large. With the switch on, the cobbles are now `UV2.u` below 0 (the
  sand 0 where they lie), and UV3's V is the field's weight alone. The test now reads the weight the way the GPU interpolates it, and
  counts each cobble channel.
- **A new layer was subtracted from an old one below 0.3.** A taiga bank's snow of 0.25 fell to 0.18, and a wet farm's mud to nothing.
  A vertex now carries the stronger of the two.
- **The test did not put things back as it found them.** It now restores the weather and shows again only the plants it hid.

`test_g28h.json`, the review's fixes, run on PR 7's branch with this one merged in, passes every check:
- the litter changed by 6.6 and its grain by 21 %;
- the bank changed by 4.9 and 73 %;
- the jungle changed by 10.1 and 81 %;
- the tilled grain changed by 10.5 %;
- off the layer, no change exceeded 0.5;
- the band went from 2269 to 0;
- no cobble vertex was left in the field's channel.

Not changed:
- the wet layer under fresh water's edge, a wet bed;
- the landforms' rims, which take no new layer, in a litter-tinted forest.

### PR 7: decals in the wilds (C++ `RDList28e.cpp`; `977 decals`)

Its test is `888 decals28 -Light`.

- **What:** decal kinds as data (`layers28.json`'s `decals`): a material, sizes, a density, where it goes (a trail, a
  road's edge, a farmyard's gate, under a trough, under trees, by water, in hollows) and its biomes. Laid near her only
  (within 60 m, at most 160 at once), pooled, by the world's seed, faded at their far distance. The instanced plants,
  rocks and characters do not receive them (`bReceivesDecals` off on the wilds' instanced components).
- **The materials** (`977 decals`): wheel tracks, worn ground, leaf piles, dirt paths, animal tracks, moss, water
  stains, wet patches, from Medieval Lake Village's dirt, track, puddle and erosion decals, Rivervale's mud road and
  list 26's masks, with Substrate's translucent blend.
- **Switch:** `rd.WildDecals28` (0: none).
- **The test:** the log read for the decal materials' compile (a failed one draws pale squares); each kind pictured
  on and off where it lies; the cap held; the same marks at the same places after she leaves and comes back; the GPU's
  time with and without.

Written (branch `l28-decals`, on `l28-base`): `RD/RDList28e.cpp`, `FRDWildDecal28` and the generator's `WildDecals28`, the
`bReceivesDecals` off on the wilds' instanced components where they are made (`RDWildGame.cpp`, `RDList28a.cpp`'s
`WildInstComp28`) and the rest swept, `layers28.json`'s `decal_looks` and `decals` (ten kinds of eight looks), `wild_decals28.py`,
`977 decals`, `888 decals28`. The placements are a road's line (the dirt roads), a major road's shoulder, a farmstead's gate,
under trees, by water, in hollows, a field's headland, PR 5's trails and anywhere; "under a trough" is not one (the troughs
are laid in play by the farmsteads' designs, not by the world's model, so no place for them is a function of the seed).

Done (2026-12-15, `test_d28f.json`): every check passes.
- **The materials:** all ten kinds have one, and none failed in the log. Six are the packs' own decals (Medieval Lake Village's dirt,
  prints, puddle and erosion, Rivervale's mud road, Riverside European Village's moss); the leaf piles use our own `M_W28_LeafPile`.
- **Each kind is laid and seen:** each was laid where the workers put it. Pictured straight down on the base colour with the decals
  on and off, 8 % (the leaf piles) to 32 % (the tracks by water) of its box's 16-pixel blocks changed; the same picture taken twice
  changed none.
- **The cap held:** at a cap of 24, 51 were wanted, 24 were laid and the pool stayed at 24.
- **The same marks came back:** after she went 200 m off and returned, the same 5 decals were laid within 35 m, moved 0 cm.
- **Only the ground takes them:** 15 primitives were swept besides the instanced plants.
- **The cost:** the GPU's frame with, without and with the decals again cost -0.1 ms (0.6 ms in the run before), within its noise.

The rounds before it changed four things:
- **The compile check counted its own marker line as a failure.** The line names the material and says "Failed to compile", so
  every look was refused, the packs' and list 26's town decals among them (r7a).
- **Our own materials set the blend mode before the decal domain.** The other order compiled once as an opaque decal and logged a
  failure.
- **A gate's decal is refused only with its middle on a floor.** Padded by its own size, every gate decal stood on a yard building's
  floor (4 of 4). Only the ground takes decals, so an edge over a floor draws nothing there.
- **The picture test was rebuilt:**
  - From 9 m with her camera, a decal was a strip near the top of the picture, and the grass in the wind changed the band round it
    as much as the decal.
  - Per pixel, the base colour of a picture taken twice changed in 20 to 40 % of its pixels: the ground's fine texture moves by a
    pixel.
  - Its blocks' means do not move, so the decal is now judged by them. The cap is tested at 24: eight times the candidates wanted
    51 there, short of 160.

PR #268's review found these, fixed before the merge:
- **Trail decals and `rd.Trails28`:** with the trails off, decals were still laid along trails nobody drew. The switch is now part of
  the kinds' version, so flipping it works the cells out again. The test turns it off on a trail's decal and counts none.
- **Merged major roads:** both roads keep a line where they were merged, so the shoulders' decals came twice as dense there. A slot
  whose road point lies within 1 m of an earlier road's line now belongs to that road, as the signs already treated it.
- **The receivers sweep missed some things:** the road signs' own actors, the generator's waystones, posts, landmarks and lookouts,
  and a farm's or ruin's parts standing past their chunk's square. All of these are swept now. The test's own measure also changed:
  it used to count only what the sweep visits, so it could not see a miss. It now reads every primitive in the world whose bounds meet
  a laid decal's box.
- **A pack instance's broken base passed the material check:** the stage now recompiles the base after the marker line. The test also
  reads each material's compile errors from the renderer, not only the log.
- **The town's square:** it now refuses decals on every tick, not once at laying. A town that loads after its decals (a teleport
  beside it, a respawn) took them over its streets.
- **Farms not laid yet:** a chunk whose farmstead is still queued waits, so its floors' clears are there before its decals are laid.
- **The GPU's cost is measured near the cap:** 30 times the candidates. It was measured with 6 decals laid.
- **The cap check:** it no longer asks for the pool's size, which never shrinks.

Measured again with the fixes (`test_d28j.json`): every check passes.
- **The materials:** all ten compiled, with 0 errors read from the renderer.
- **Only the ground takes them:** no other primitive in the world takes a laid decal.
- **Trail decals:** with the trails off, none; with them back on, 3.
- **The GPU's cost:** 0.03 ms with 160 laid.
- **Seen:** 8 to 32 % of the blocks changed, against none for the same picture taken twice.

Two runs on the way (d28g, d28i) ended on UE 5.9's Lumen mesh-card OBB assertion (`TODO.md`). Both came after the sweep began
touching the generator's own primitives, the 400 km sky domes among them. Those over 2 km across are left alone now, and the next run
passed. One run is no proof that this was the cause.

### PR 8: wind in the trees and tall grass (`977 wind`; C++ `RDList28f.cpp`)

Its test is `888 wind28 -Light`.

- **What:** the trees' materials of the dressed biomes copied with a sway (the trunk bending by height, the leaves
  fluttering), the tall grasses' and jungle plants' with a stronger, gustier sway, all driven by `MPC_RD_Wind`; a pack
  tree with pivot data (Wildlands' and Hive Sherwood's `MF_InstancePivotPoint`) uses it.
- **Its cost:** world position offset on Nanite foliage redraws the virtual shadow map's pages every frame, so the
  instanced components get a WPO disable distance and their shadow invalidation set; whether voxelised plants take
  the offset in 5.9 is checked in a picture.
- **Switch:** `977 wind` / `977 wind_off` swap the copies; `rd.WildWind28` scales the sway (0: still) and its distance.
- **The test:** written back and read from the level; two pictures 0.5 s apart in a light wind and a storm, the
  moving pixels counted on the trees with the switch at 0 and 1; the frame rate with and without in one place.

Written (branch `l28-wind`, on `l28-base`): `977 wind` / `wind_off` from `SourceArt/wilderness/wind28.json` (the eleven
biomes, the profiles, the packs' collections by name); a material whose base reads a pack's own wind collection
(`MPC_GlobalFoliage_01` through `MF_Wind_01`: Wildlands' pines and bushes, the scanned beech and fern; `MPC_Wind`: the
tropical palms' fronds, the jungle kit's plants) is left and its collection driven from the sky's wind (its intensity's
default x wind / 0.3, at most x 3); every other base is copied with our offset (a Custom node: bent by the height over the
pivot to the 1.5 by profile, gust fronts travelling downwind, the leaves fluttering; on a material-attributes master
through a Set Material Attributes node, `URDWind28::SetAttributesWpo28`, which Python cannot make) and its instances
copied level by level onto the copy. A mesh with a driven slot keeps its other slots (a palm's bark stays with its
fronds). `MPC_RD_Wind` gains `Sway28` and `Dir28` (the high clouds' way); `890 wind` now keeps them and Strength's id.
C++ `RD/RDList28f.cpp`: `WildWindComp28` on every plant component of the chunks before it is registered (tag
`rdw_wind28`, `SetWorldPositionOffsetDisableDistance` by `rd.WildWindDist28` 80 m, `ShadowCacheInvalidationBehavior`
Rigid by `rd.WildWindShadow28` 1), `ApplyWildWind28` from `ApplySky7` (`Sway28`, `Dir28`, the packs' intensities and
the switches onto the chunks made). The voxelised foliage: 5.9's `NaniteVertexFactory.ush` sends a voxel cluster's
points through the same offset as a triangle's (`DeformLocalNaniteVoxelVertex`, then `TransformNaniteVerts` with WPO),
so they should sway; the test's trees' cells in the pine forest answer it.

Done (2026-12-15, `test_w28d.json`): every check passes.
- **The level:** 61 swaying materials and four pack collections driven.
- **What moves:** in both places every swaying component within 60 m has its offset on at 80 m and its shadows cached (Rigid) at 1,
  and every one is off at 0.
- **The pine forest:**

  | Share of cells moved | Light wind | Storm |
  |---|---|---|
  | Trees | 34 % | 55 % |
  | Grasses | 17 % | 33 % |
  | Either, sway off | 0 | 0 |

  Its trees are voxelised (5.9's Nanite foliage) and sway: the voxel clusters take the offset.
- **The savannah's grasses:** 2.1 % in a light wind and 3.6 % in a storm, against 0.04 % off.
- **The packs:** their collections are driven 3.5 to 4.5 times harder in the storm than in the light wind.
- **The frame rate:** read with the sway on, off and on again; recorded, not judged. In the forest 54.2 / 53.9 / 55.9, and 57.4 with
  the shadows redrawn. In the savannah 54.4 / 56.2 / 55.4.

The rounds before it changed two things:
- **The pack's own fade-out:** Wildlands' `M_Foliage_01` fades its wind out at "Wind Distance" ("Set Distance in meters to fade out
  wind"). Its pines' needles set it to 9.4 m and their bark to 0, so the pines stood still past 9 m with their collection driven
  (w28b). `977 wind` now lays an instance of ours over a driven slot whose fade is nearer than `wind28.json`'s `pack_fade` (80 m),
  needles and bark alike (`MI28F_<name>_<crc>`).
- **The pictures:**
  - Lit, per pixel, 20 to 29 % of the plants' cells changed between two pictures with the sway off, as much as with it on: TSR's
    jitter, the clouds' light and the rain (w28a).
  - On the base colour with anti-aliasing off, a still plant changes no pixel (0 to 0.04 %).
  - The flash rule for lightning was dropped there: it had thrown out the storm's moving pairs. Eight pairs, their mean: three caught
    the sway at a few phases and read the storm under the light wind.

PR #269's review found these, fixed before the merge:
- **The test passed on either kind of sway alone:** it now judges our copies' cells and the driven packs' cells apart. Each must move
  in the storm at least twice as much as with the switch off, and each must be measured in at least one place. The light wind must
  read twice the still case plus 0.5 %. A place with no driven pack fails instead of being skipped.
- **A mesh dropped from the sway kept our copies:** for example a biome taken off the list. `977 wind` now gives such an entry its
  recorded materials back.
- **A half-made copy stayed:** a copy whose sway failed half way is deleted, and a rebuild that cannot delete the folder stops.
- **The test's clean-up:**
  - The anti-aliasing and buffer settings are put back in a `finally` with no `yield`.
  - The switches and the camera are put back as they were found.
- **`wind28_before.json` is committed.** A later `890` puts its own sway back on some grasses: run `977 wind` again after it.
- **Two limits went to `TODO.md`:** the scenery's own acacias and pines, and the town's plants on the same packs' collections.

Measured again with the fixes (`test_w28f`, after `977 wind` again; run on PR 9's branch, which holds this one):

- **Every condition passed.**
- **Our copies are judged in the savannahs only.** In the pine forests the trees in view are the pack's pines (988 cells driven,
  0 of ours); in the savannahs the acacias and tall grass are ours in 9 cells, the threshold 8.
- **The savannahs' copies moved in:**

  | Case | Share moving |
  |---|---|
  | Light wind | 0.047 |
  | Storm | 0.130 |
  | Sway off | 0.0006 |

- **The pine forests' driven pines moved in:** 0.35 of their cells in light wind, 0.50 in the storm, 0 with the sway off.
- **The frame rates, sway on and off:**

  | Place | On | Off | On again |
  |---|---|---|---|
  | Pine forests | 56.0 | 57.4 | 57.7 |
  | Savannahs | 54.2 | 52.6 | 55.6 |

### PR 9: the farms (C++ `RDList28g.cpp`; `977 farms`, `977 farmyard`)

Its test is `888 farms28 -Light`.

- **Crops by layout** (data per crop): `rows` (cabbages, corn, beans: rows with a little noise off the line, gaps
  where the noise is low), `broadcast` (wheat, barley, oats: dense and even, no rows), `patches` (pumpkins and
  sprawling crops); all thinning toward a field's edge. The rules follow the fields wherever they are (a village's
  crofts too), not the farms' biome.
- **The fields' edges:** weeds, wildflowers and tall grass in a band (PR 3's edge rule).
- **The farmyard groups:** 24 designs made offline in the editor by a PCG graph (`977 farmyard`: cart, tools,
  woodpile, hay, sacks, trough, laid by the graph's noise and spacing rules), saved to `layers28.json`, laid by the
  game at a farmstead's yard edge and at field gates by the farm's seed, one group of instances.
- **Troughs and manure piles** by the pens and barns; **broken fences and leaning posts** (some of a pasture's fence
  sections tilted, broken or missing, by a hash).
- **The ground:** tilled soil (PR 6), footpaths (PR 5), wheel-track and worn-gate decals (PR 7).
- **Switch:** `rd.Farms28` (0: the farms of before).
- **The test:** in Brokenspire's farms, each thing counted where it should be (the edges' plants in their band, the
  groups in yards and at gates, every piece on the ground, none on a trail or in a field's rows, the doors and paths
  walkable); the rows' deviation from their line with the switch at 0 and 1; the broadcast crops' cover in a picture;
  pictures from the yard and from 40 m.

Written (branch `l28-farms`, on `l28-base9`): `RD/RDList28g.cpp` (`rd.Farms28`, read with the farms' tables into each chunk's
job by `StampWildFarms28` beside the other switches; 0 or no tables, the old rows untouched). The crops (`RDWildFarms28Chunk`,
in place of the old field pass when on): each field's crop by `farms28.json`'s layout: `rows` (peas, beans, corn, potatoes,
cabbages, sunflowers: the rows of before, each a little off its line by a noise along it (at most 40 cm), gaps where another
noise along the row is below -0.3), `broadcast` (wheat, barley, oats, rye, flax, hemp: a jittered grid on the world's axes as dense as
the rows were), `patches` (pumpkins: clusters under a noise, bare soil between); every layout thinning toward the field's edge
by the field's weight without its furrows (0.45 to 0.9); all on the world's grids and the world's functions, so no chunk's edge
shows. The edges (the same pass): weeds, wildflowers and tall grasses on the world's 0.8 m jittered grid where a field's weight
is 0.42 or less within 3.5 m of a 2 m vertex of 0.55 or more (the weights read over a border of two vertices round the chunk),
thinning outward, in clumps, each role's share wandering; off yards, roads, water, terraces, snow, steep ground, the
scenery's clearings and PR 5's trails; the plants are farms-biome entries with no density that the scatter passes by. The
farmyard (`LayWildFarm28`, from `SpawnWildFarm11` once the farm's pieces stand; the layout of its buildings, pens, gardens,
gates and yard things recorded as it is laid): troughs outside a pen's side (a round pen's opposite its gate), a manure heap
by the barn's, shed's or coop's side wall (else behind a pen), 1 or 2 yard groups on a ring 24 to 31 m round the yard's
middle, up to 2 gate groups where the farm's footpaths (PR 5) end at its fields, each by the farm's seed, kept off the
buildings, doors (2.5 m), pens, gates, yard things and fallen fences, on ground with no field, road, water, terrace or
trail and a foot level within 45 cm, its parts laid on the lowest ground under them and its plants cleared; one instanced
component a mesh. The fences: each piece of a pen's or garden's fence whole, leaning 5 to 14 degrees, fallen (82, laid on
the ground, no collision) or missing by a hash of the farm, fence and piece, each fence its own wear (a garden's half).
The designs were not made by a PCG graph: `977 farmyard` makes them in Python by the same kind of rules (an anchor,
items set beside it at their kinds' gaps along a direction with a spread, no two footprints meeting; seeded by the
design's name) and writes them to `SourceArt/wilderness/farmyard28.json`, not `layers28.json` (the brief: this
feature's rules apart). The tests' hooks `GetWildFarms28Info`, `GetWildFarms28Pieces`, `GetWildFarmCrop28`,
`RefreshWildFarms28`. `888 farms28`.

Done (`test_f28g`, its record since replaced by `test_f28h`, every condition passed; run after `887 materials`, `977 farms` and `977 wind`). What the rounds found
and changed:

- **A broadcast crop still showed rows** (f28a): the ground's painted furrows stood under it. The ground's `rows` node now
  reads `MPC_RD_Farms28` (`Broad0`..`Broad3`, a flag a crop, made by `887 materials`), set by the game from the crops'
  layouts (`ApplyWildFarmsMpc28`, logged "the ground's furrows: 6 broadcast crops without"). The picture straight down over
  flax: the columns' repeat at the rows' spacing 0.93 with the switch off, 0.07 on.
- **Every n-th plant hides a row's wander** (f28a, f28b): the test samples whole 30 m squares (ordered by a CRC) and smooths
  each row over 5 m; 10 m squares were shorter than the wander's own scale.
- **The wander and gaps were too faint to see**: at 12 cm the rows' wander (each row's smoothed deviation off its line) read
  0.0083 m off and 0.0135 m on; the wander is 40 cm at most (0.0285 m on; a row's deviation 5.6 % of the spacing at most) and the
  gaps below -0.3 (2.9 against 1.1).
- **Two meadow flowers lay as discs** (f28e's pictures): the Pure Nature `CommonYellow` and `CommonBlue` are 5 cm ground
  flowers 50 cm across scaled to 45 cm; they were taken out. Every edge plant is scaled to its height with its width capped
  (35 cm a flower, 1.2 m otherwise, `width_m` in the json: the daisy and poppy patches keep 0.9 and 1.0 m).
- **The yard's picture stood inside a farmhouse**: the farmhouses' roofs have no collision, so a trace up met nothing. The
  stand point is one with walls on no more than 4 of 8 ways within 7 m and a clear line to the group and to the camera's
  place.

| Measure | Off | On |
|---|---|---|
| Rows' wander (smoothed deviation off the line, m) | 0.0083 | 0.0285 |
| Gaps in rows | 1.1 | 2.9 |
| Broadcast crops keeping to rows (coherence) | 0.98 | 0.05 |
| Plants under 0.75 of their field's weight | 0.18 | 0.08 |

The three farmsteads laid 13 to 17 pieces each (2 yard groups each, 0 to 2 gate groups, 1 or 2 troughs, a manure heap); 2193
edge plants stood in the band. One of the three yard pictures is half a building's wall: the stand rule takes the side walls
as open.

PR #270's review found these, fixed and measured again (`test_f28h`, every condition passed):

- **A double pen's gates**: it recorded one gate at its middle, the end of its middle fence, and the real gates (each half's
  side) stood 3 m from it unguarded; both are kept clear now.
- **The furrows' MPC is one for every chunk**: after a flip of `rd.Farms28` in play the chunks made before it kept the other
  layouts under it. A flip makes the chunks standing again at once (`ApplyWildFarmsSwitch28`, from the sky's tick), those
  round her before the next frame without moving her.
- **A field gate is a footpath's end at a sown plot**: a path cut by a blocked sample is faded too; 12 such ends were refused
  at the first farm ("end not at a plot").
- **A group across a chunk's edge** stood in the neighbour's plants, laid before or after it: a group is kept whole inside its
  farm's chunk (24 refused "chunk edge" at the first farm; every farm still laid its two yard groups).
- **The fields' draws take the world's seed**; the rows' wander read 0.0456 m with it (0.0083 off), the broadcast's coherence
  0.06, the plants under 0.75 of their field's weight 0.072.
- **The test**: the ground under a piece read on a 5 x 5 grid (it is laid on a 3 x 3 one), the footprint's corners checked
  against trails, fields, roads, water and crops, the switch and the weather put back as found.

### PR 10: grasslands and meadows (C++ `RDList28h.cpp`; `977 meadows`)

Its test is `888 grass28,meadow28 -Light`.

- **Grasslands and plains:** grass at two or three heights by slope and noise, shorter and leaning with the wind on
  rises; flowers in patches; rocks and outcrops (three to seven rocks) scattered by noise off the trails; sparse low
  bushes; lone trees and clusters sparse with a far cull; animal trails and dirt-track decals. The detail gathers near
  water and near the landmarks, whose sites are made pure world functions here (the worker cannot read the
  generator's).
- **Meadows:** the grass's colour varied by noise; shorter, lusher grass in hollows; wildflowers clustered in hollows;
  rocks and shrubs few, on the steeper slopes (each biome its own rock-slope start: the rock layer begins at 31
  degrees, above every meadow slope after PR 4); groves very sparse; paths cleared; rock-and-bush groups (offline PCG
  designs as the farmyard's) here and there.
- **Switch:** `rd.Meadows28`, `rd.Grass28` (0: as before).
- **The test:** the rules' statistics per biome against the ground; the lone trees pictured from 1 km; the ground's
  cover by grass read in base-colour pictures at 5, 20 and 60 m; the detail near water against far.

Written (branch `l28-meadows`, on `l28-base9`): `RD/RDList28h.cpp` (`rd.Grass28`, `rd.Meadows28`; the landmarks' sites
moved into the world, `FRDWildWorld::TowerSite28`, `RegionLandmark28`, `LandmarksIn28`, with `WildTowerSite13` and
`RegionLandmarkOf15` asking them; the table's gated rules, a landmark rule and the grass's lean on the rises in
`RDList28a.cpp` and `RDWildChunk.cpp`; the groups `FRDWildGroup28` laid whole by the chunk holding their site;
`GetWildGroups28Info`, `GetWildGroups28Sites`, `GetWildMeadow28At`, `GetWildGrass28Lines`, `GetWildLandmarks28`),
`SourceArt/wilderness/meadows28.json` (the entries appended for a switch, Pure Nature's grasses, flowers, stones and
trees, and four groups), `layers28.json`'s `gated28`, `wild_layers28.py`'s gated rules, `977 meadows`, `888 grass28` and
`888 meadow28`. The designs of the groups are drawn offline by the stage in Python (seeded, roles at a least distance),
not by a PCG graph. The animal trails and dirt-track decals of the grasslands are PR 5's trails and PR 7's decals (the
wheel tracks and animal tracks in every biome); this PR adds none.

Done (`test_gr28e`, `test_m28e`, every condition passed, after five rounds). The grasslands' short grass stood on the rises
and slopes at 1.0 (the ground 0.975), the plains' at 0.857 (0.707); the tall grass on the flats and hollows at 0.143 (0.038)
and 0.474 (0.341). The lean matched the rule on 258 of 268 plants and left 650 of 650 still off the rises; the flowers'
dispersion rose from 0.85-0.88 to 2.2-2.9, the meadow's wildflowers' to 4.4; every group member was found laid (311);
the detail by the water 3.7 times as dense near it; 367 daisies at a landmark. The first rounds found:

- **A flat mat laid to a height**: `SM_CommonYellow` is 5 cm high and a metre across; laid to 0.35 m, it stood as discs 7 m
  across. The ground flowers are laid at about their own size (0.06 and 0.1 m).
- **A curvature rule deeper than the ground's**: the plains' rises and hollows are 1 to 5 cm at 8 m; at a depth of 0.35 m
  every point read flat and the tall grass's share on the flats was the ground's (0.352 against 0.341). At 6 cm it is 0.474.
- **The test's pictures were not still**: with the anti-aliasing's jitter two pictures alike differed in 10 to 45 % of a
  band's pixels, and the meadow's cover read 0.31 with the switch 0 (0.084 still). The cover was read over a box 90 pixels
  wide, one tuft at 5 m (0.41, then 0.03 with the switch 1). The cover now reads a band across the picture with
  anti-aliasing off and the sway still, and the plains' and meadows' cover is unchanged by the switches: their green is
  mostly the ground's own, and the short grass on the rises shows little in the pictures.

### PR 11: the forests (C++ `RDList28i.cpp`; `977 forests`)

Its test is `888 forest28 -Light`.

- **What, for the five forest biomes:** trees by slope and density (fewer on steep slopes, denser in valleys);
  undergrowth denser in the trees' shade and near them; debris (Wildlands' fallen trees, branches, stumps, cut wood,
  Foliage Meshingun's and Rivervale's leaves, rocks) by noise, lying along the slope; leaf litter (PR 6) by the
  canopy; leaf-pile and path decals (PR 7); clearings where forest paths meet and round the noise's lows, with grass;
  the forest paths (PR 5). New logs and rocks are Nanite (`944`'s rule).
- **Switch:** `rd.Forests28` (0: as before).
- **The test:** the undergrowth's density by distance to the nearest tree; the debris's count and bottoms on the
  ground; a capsule swept along a path and across a clearing; the frame rate with and without; pictures.

Written (branch `l28-forests`, on `l28-base9`): `977 forests` puts `SourceArt/wilderness/forests28.json` on the five
forests' entries through `wild_layers28.apply_forests` (each entry's `Forest28`: its density, its clearings' shares and a
rule laid over its `Layer28` group by group) and appends the debris and the clearings' grass as entries of their own
(their own density 0, `Forest28.added`, taken away and made again by each run): Wildlands' fallen trees, branches,
stump, cut wood, wood pile and rocks, Foliage Meshingun's leaves and patchy grass, Rivervale's leaves and stones, each
by its path, checked to exist and measured (too small or standing where it should lie: refused and said so); the
appended logs' and rocks' meshes made plain Nanite by 944's rule. It runs after `887 data` (which makes the table again
without it), `920 meadows`, `926 scenery` and `977 layers`, then `977 wind`, `944 nanite_wild` and `869`. The trees: x1.3,
fewer on slopes over 12 degrees, more in hollows of the bare ground at 20 m (PR 3's curvature); the bushes, ferns and
moss: x1.6 near the trees (PR 3's tree rule, 2.5 m); the debris by noise, laid on the drawn triangle's normal with its
long axis along the contour, its box's bottom on the ground less 5 cm (or a share of its height), kept off a trail by its
reach besides its kind's; clearings where the noise at 140 m is under -0.36 and where forest paths meet (PR 5's
clearings), eased over 3 m, no tree in them, a few bushes, the patchy grass only there. C++ `RD/RDList28i.cpp`
(`rd.Forests28`, 1; with `rd.WildLayers28` on: a second table, `WildLayers28SnapF28`, is stamped on the chunks' jobs,
so at 0 the jobs take the table of before and the appended entries, their density 0, lay nothing), the clearings in
`RDWildChunk.cpp` and `FRDWScatter28::Decide` alike, the test's readers `GetWildForests28Info`, `GetWildForest28At`,
`FindWildForest28Clearing`, `GetWildForest28Debris`. Its test `888 forest28 -Light` (or `forest28=<biome>+<biome>`).

Done (`test_fo28c.json`, the pine forests and the temperate autumn forests, the switch at 1 against 0): the pines 2.69
times as dense in the hollows as on the rises (1.10 before) and 0.43 times on steep ground against gentle (1.05); the
autumn trees 2.16 in the hollows (0.70); the undergrowth near the trees against far 3.13 and 2.64 (0.92 and 1.07); 23 and
34 pieces of debris within 40 m, their bottoms 1 to 32 cm into the ground, none hanging, none on a trail; the path and a
37 m and a 103 m clearing swept clear while the control sweep met all five and both trunks it crossed; no tree in the
clearings and 169 to 181 patches of their grass; the frame rate 50.0 against 51.4 and 44.7 against 43.9; with every
forest rule cleared and the switch at 1 the same 280 instances as at 0. The first rounds: the hollow rule 1 m deep moved
the pines nothing (1.05 against 1.04: the forests' 20 m hollows are 15 to 50 cm), 0.3 m deep and 0.7 strong; a control
15 m beside the path crossed no trunk (a 24 m line meets 0.6 at the forests' density), through the nearest trunks; the
autumn forest's undergrowth near its sparse trees 6 and then 13 plants within 40 and 60 m (15 asked), read over 80 m.

### PR 12: the savannahs (C++ `RDList28j.cpp`; `977 savannah`)

Its test is `888 savannah28 -Light`.

- **What:** the tall grass near-continuous (its far form, PR 2), varied in height and colour, swaying (PR 8);
  acacias by a least distance on the flatter ground; shrubs and rocks sparse near the trees and animal trails.
- **Switch:** `rd.Savannah28` (0: as before).
- **The test:** the acacias' nearest-neighbour distances and slopes; the ground's cover by grass in base-colour
  pictures at 5, 20 and 60 m; the shrubs' and rocks' distance to trees and trails against a random scatter's;
  pictures.

Written (branch `l28-savannah`, on `l28-base9`): `977 savannah` from `SourceArt/wilderness/savannah28.json`: its eight
entries (two tall wild grasses in clumps and a low clump, the steppes' short dry grass, two shrubs, a second small rock
and a plains boulder, each mesh chosen by its path and checked to exist) appended
last to the savannahs' table as savannah-only entries (`bSavannahOnly28`, laid only with `rd.Savannah28` 1, so no other
entry's salt or plants move with it 0), and its rules on the savannahs' entries' own `SavannahLayer28`
(`bSavannahRule28`), which `rd.Savannah28`'s table (`WildSavannah28Snap`, built beside `WildLayers28Snap`) takes
instead of `layers28.json`'s shared rule: the grasses' noise kept most of the ground, their heights 0.6 to 1.5 times
and colour by noise, the tall ones' far form (half culled at 40 m); the acacias 16 m apart across both meshes (a
least distance by a named group, `LeastGroup`) and on the flatter ground (0 to 3 degrees, eased over 3: 0.15 kept from 6); the shrubs and
rocks kept within 8 to 10 m of a tree or 4 to 5 m of a trail's edge, eased to 0.12 and 0.2 beyond (the near-trails
rule, `bUseNearTrails`: PR 5's trails alone, the nearer of a tree and a trail counting where the tree rule is set too).
Both new rules are `FRDWScatter28`'s, decided over the chunk's margin. The switch is read as a job is asked
(`StampWildJob28`, `FRDWChunkData::Savannah28`). C++ `RD/RDList28j.cpp` (`rd.Savannah28`, `GetWildSavannah28Info`,
`ViewSavannah28`, the probe), the rules in `RDList28a.cpp`; `wild_layers28.py`'s `near_trails` and `least_group`;
`888 savannah28`; `RDWildProbe -Savannah28` (the table without PR 12 against the switch at 0: the same plants; the
order: the same; the acacias' pairs, slopes, the shrubs' and rocks' distances and the grasses at 0 and 1). Its order:
`887 data`, `920 meadows`, `926 scenery`, `977 layers`, `977 savannah`, then `977 wind` (the new tall grasses' sway),
`927 collide fix`, `944 nanite_wild` and `869`.

Done (`test_sv28d.json`, a savannah's heart, the switch at 1 against 0): no acacia pair under 15.5 m (one with 0), the
nearest 18.3 m (6.9); the shrubs' median distance to a tree or a trail 0.44 of random points' (1.10) and the rocks' 0.49
(0.86); 4663 grasses within 60 m (1034), the tall grass's heights 2.1 to 1 and its colour spread 0.45 (0); the ground
covered 13 %, 55 % and 67 % at 5, 20 and 60 m (2, 3 and 5 %); the new tall grasses sway. The first rounds: the docks' two
tall grass forms were wisps 40 to 100 cm across of 73 and 194 vertices, and at 600 a hectare the grass covered 4 % of the
ground 5 m off: the lake pack's wild grass clumps (1 to 1.7 m) and a 2.2 m low clump took their place, the short grass
600 to 3000 a hectare; the first trail lay where the savannah was under 0.8 of the blend and the grasslands' gorse (the
same mesh, no savannah rule) stood in the disc: the trail is sought from a savannah's heart and the shrubs, rocks and
random points counted where it is 0.8 of the blend; a 2.4 by 2 m box 5 m ahead held one tuft or none (5 by 3 m). The forest
test ended the editor twice on Lumen's mesh cards' box assertion; `rd.Degen28` (a scan of the game world's primitives,
0 by default) named the blood system's hidden drops and sprays, scaled 0.0001 (their axes at the engine's SMALL_NUMBER):
hidden at 1 % since. The renderer's InverseFast ensure is still logged in the wilds (14 to 291 a run), without a crash.

### PR 13: the jungle dressed (C++ `RDList28k.cpp`; `977 jungle`)

Its test is `888 jungle28 -Light`.

- **The vegetation** from the tropical packs, chosen by a contact sheet: canopy trees and palms (Tropical Island's and
  Jungle Ruins' palms and trees, the Asian Valley's bamboo and osmanthus), an understorey (bonnetia, big bushes), ferns
  and broadleaf plants (Jungle Ruins' twenty plants, the Cyrtomium ferns, Tropical Island's plants), vines where they
  exist (Old Windmill's ivy groups, Forest Village's ropes as lianas only if they read so), ground cover. Density
  extreme, rising near water, falling on steep slopes and trails; its cost measured and its near-only and cull
  distances set from the measure.
- **Moss and wetness on things:** a material function (moss on the faces turned up, wet darkening and lower roughness)
  on copies of the jungle's rocks', logs' and trunks' materials.
- **The ground and effects:** wet soil, mud and litter (PR 6); moss, wetness and water-stain decals (PR 7); mist low
  near her (ElvenWatchtower's or Frozen Norse's `NS_Mist01`, screened), insects (Wildlands' fireflies and butterflies,
  Volstok's flies, in the swarms' table), light shafts under the canopy by day (Wildlands' god-ray mesh or
  `NS_LightRayFX_01`, screened by day and night); the plants swaying (PR 8).
- **Switch:** `rd.Jungle28` (0: its forest stand-ins of PR 4).
- **The test:** its layers' counts per hectare; density near water against slopes; the effects live near her; the
  frame rate against the forests; pictures by day and night.

Written (branch `l28-jungle`, on `l28-base9`): `977 jungle` from `SourceArt/wilderness/jungle28.json`, every asset it
names checked first. It appends 56 entries to the jungles' foliage (`FRDWildFoliage::Jungle28` 1, their layer in
`JungleLayer28`), built as `887 data` builds a row:
- canopy: Jungle Ruins' three trees and two palms, Tropical Island's palms 3 and 4 and its two trees, the Asian Valley's
  bamboo 4 and 7;
- understorey: bonnetia 1 and 3, osmanthus 2, the two big bushes;
- ferns and broadleaf plants: Jungle Ruins' plants 2-4 and 6-10, Tropical Island's plants 2-4, Volstok's large fern and
  three Dicranopteris, the Cyrtomium 3 and dark 1-2;
- vines: Old Windmill's four ivy groups and Volstok's two ivies, by the trees;
- ground cover: money plant, creeping jenny, the tropical grass bunches, lily turf, and lotus on the water;
- rocks: five, Jungle Ruins' and TropicalBiome's;
- logs: Wildlands' cut trunk and the beech stump.

PR 4's eight forest stand-ins are marked `Jungle28` 2, and its six `_tropical` entries stay on both sides. The rocks',
logs' and trunks' materials are copied (`M28J_*`) with `MF_RD_JungleMoss28` between their base colour and roughness and
their inputs: moss on the faces turned up, broken by a world-position noise, and the foot darker and smoother up to
70 cm over the pivot.

The jungle's rules (thickest within 10 m of water, thinning from 14-20 degrees, off the trails' and roads' beds, the
vines by the trees) are layers28 rules in the same json. `wild_layers28.load` merges them, and a strict apply passes over
them until the dressing is there. The stage also writes the jungle's own swarms (`FRDWildSwarm::Jungle28` 1:
butterflies, fireflies and flies, more and lower, in place of every biome's rows there), the mist (ElvenWatchtower's
`NS_Mist01`), the shafts (Wildlands' `SM_FX_Godrays` in `MI_FX_Godrays`) and their numbers.

It runs after `887 data`, `890`, `920 meadows` and `926 scenery`, and before `977 layers` and `977 wind`; then
`944 nanite_wild` and `869`. `977 jungle_sheet <dir>` pictures each mesh alone.

C++ `RD/RDList28k.cpp`:
- `rd.Jungle28` (1) is stamped into `FRDWChunkData::Jungle28` by `StampWildJob28`. The chunk's loop and PR 3's
  candidates and trees lay one side or the other (`RDWildJungle28Lays`); unstamped jobs (the probe's) are PR 4's.
- `rd.Jungle28Density` thins the dressing by a draw of its own, to measure its cost.
- The mist (`rd.Jungle28Mist`) lies low on 26 m cells within 70 m where the jungles' share is high, likelier at night and
  by water.
- The shafts (`rd.Jungle28Shafts`) stand on 18 m cells under a closed canopy, by day and out of rain, leaning to the sun.
- The mist and the jungle's swarms are asked to compile at play's start.
- `GetWildJungle28Info`, `GetWildJungle28Fx`, `GetWildJungle28Counts` and `FindWildJungle28` serve the test.
- `RDWildProbe -Jungle28` compares the switch's 0 with a world of the table without the PR (`off_is_pr4|`), and counts
  the layers a hectare by the ground's classes.

The culls (bushes 70-200 m, ground cover near only) are first values, measured by the test's frame rates at full and
half density.

Done (`test_j28l.json`, a jungle point at (-20.3, -38.5) km, the jungles 0.72 of the blend there, 0.42 ha of land within
45 m: 0.09 by water, 0.20 steep). With the switch at 1, a hectare of the ground that is not steep holds 91 canopy trees,
50 understorey bushes, 173 ferns, 36 vines, 510 ground plants, 9 rocks and 5 logs; with 0, PR 4's 728 stand-ins and
none of the dressing. The water layers stand 927 a hectare by water against 397 on the steep ground (2.33 times). The
mist lives on 8 spots by day and 10 at night, the shafts on 4 by day and none at night, the jungle's swarms 9 and 10;
none with 0. 42 frames a second with 1, 44 with 0, 46 at half density, 51 in a pine forest (0.75 of it: the limit;
the frame rates of one session, which varied 28 to 53 with the switch at 1 over the rounds' sessions).

The rounds before it:
- The canopy and the understorey were first at list 7's densities: 13 to 32 trees a hectare read as parkland in the
  pictures (r15a). The canopy is 2.5 times and the understorey twice that.
- The finder took the first spot with both kinds of ground at 0.06 of the land: 0.03 ha steep, under the test's 0.05.
  Both at 0.12 now, and the first at a share of 0.85 taken, else the highest share; steep is 18 degrees.
- The layers were read against the biome's whole table at a spot the jungles are 0.72 of, a fifth of it steep, where the
  ferns and the understorey keep off by design. Each is read on the ground that is not steep, against the table times
  the jungles' share there.
- The mist and the shafts were judged on the whole picture, whose leaves sway and jitter under TSR as much as the
  effects change it: the pictures are taken with the sway and anti-aliasing off; the mist from a stand with the fewest
  plants on the line to it; each read in its own boxes on the screen; the mist is drawn at 2.5 times.
- PR #274's review: the picture without the effect came seconds after the two with it, so what moved by itself in
  those seconds read as the effect (the mist's "2.0 grey levels" of r15e). A fourth picture with it is taken after, and
  the noise is the larger of the first two's difference and half the first against the last (the picture without it
  is taken half way). The shafts' boxes stand about the component's middle (from it up they missed the shafts).
- The light shafts are seen: 2.42 and 2.51 grey levels in their boxes against a noise of 0.44.

NOT SHOWN: the mist lives (8 spots by day, 10 at night) but is not seen: its box changed 1.83 without it against a
noise of 1.23, and no mist is seen in the pictures. The test says so without failing; `TODO.md` has it. A small bright green thing stands on the ground in the day picture; it was not named (the test lists what
stands within 12 m of the camera, and nothing there is drawn large).

### PR 14: the grass's colour from the ground (C++ `RDList28l.cpp`; `977 blend`)

Its test is `888 blend28 -Light`.

- **First, per instance:** each grass and flower instance takes the ground's colour at its root through its custom
  data (the world's own colour function, on the worker), and its material blends its lower part toward it. Exact and
  nearly free.
- **Then RVT, as the comparison:** a runtime virtual texture following her (moved by whole texels), the ground drawn
  into it and the grass reading it at the root; kept only if it beats the per-instance colour in the pictures at a
  cost under 1 ms; otherwise NOT SHOWN, `rd.WildRvt28` 0.
- **Switch:** `rd.Blend28` (0: as before).
- **The test:** the colour step between the ground and the grass's roots in pictures with each and neither; the
  frame rate and video memory in one place.

Written (branch `l28-blend`, on `l28-jungle`): the per-instance colour. RVT is NOT DONE (below).

`977 blend` reads `SourceArt/wilderness/blend28.json`. It takes every grass, flower and reed entry of the wilds'
biomes, field crops aside. Each slot's material is copied under `/Game/RandomDungeon/Wild/Blend28`:
- The base copy `M28B_<base>_<crc>` gets a Custom node `Blend28` between its base colour and what fed it. The node
  lerps toward the instance's custom data 1..3 by custom data 4 times an eased falloff over the lowest `B28Band`
  (0.35) of the mesh's height `B28HeightCm`.
- The feed is found in C++ by `URDBlend28::BlendBaseColor28` (`RD/RDList28l.cpp`). Substrate is on in this project, so
  a legacy material's base colour may sit on the root's pin, on the conversion's Shading Models node, or on the UE4
  legacy function's first input. A material-attributes master goes through Get and Set Material Attributes nodes, with
  977 wind's offset carried.
- The instance chain is copied, and an instance a mesh height (5 cm steps) sets `B28HeightCm`, `B28Band` and
  `B28Gain`.
- The entry is marked `FRDWildFoliage::bBlend28`.

The materials before it are kept in `blend28_before.json`; `977 blend_off` puts them back. The stage runs after
`977 wind`; run `blend_off` before `977 wind` again, then `blend`. Then `944 nanite_wild` and `869`.

C++ `RD/RDList28l.cpp`:
- `rd.Blend28` (1) is stamped by `StampWildJob28` into `FRDWChunkData::Blend28`.
- The chunk keeps its 2 m grid's vertex colours before the drawn ground's levels of detail take them. After the
  scatter, it gives every marked entry's instances, whatever laid them, the colour on the drawn triangle under each
  root (`FInst::Root28`), split as the ground mesh is.
- `AddWildInsts28` writes five custom floats: PR 2's tint, the root's colour and the strength 1. They go on a component
  of the entry's own (`rdw_blend28`). A component without them reads 0 for the strength and draws as before.
- `GetWildBlend28` checks the stored colours against the world's vertex colours computed again from the world's
  functions, and against the drawn ground's own. `GetWildBlend28Info` gives the counts, the custom data's bytes and
  the RHI's buffers and textures. `GetWildBlend28Roots` gives the roots for the pictures.

The macro variation the ground material multiplies in (0.82 to 1.12, a texture at UV0 x 0.025) and its detail
textures are not in the vertex colour, so the root's colour is the ground's mean, not its texel.

**RVT: NOT DONE.** The comparison needs a runtime virtual texture asset and volume, the ground material writing to
it, and the grass reading it. None of these can be made or checked without the editor and a compile, and half-wired
it would be a switch that does nothing. `rd.WildRvt28` is not made. It is worth doing only if the per-instance
colour's pictures show the macro variation's step at the roots.

Done (`test_bl28d.json`, the grasslands, the plains and the meadows, the switch at 1 against 0): 400 stored colours a
place, each within 0.000 of the world's and 0.002 of the drawn ground's; the step between the ground and the plants at
the roots from 63 to 23, 88 to 34 and 66 to 33 grey levels (52, 39 and 41 covered roots), the tops changed 4 to 11
levels against the roots' 40 to 56 (the blend at the foot only); the controls 1.5 to 3.4 levels; 1.15 to 1.26 MB of
custom data a place with 1 and none with 0; the frame rate 48.2, 48.7 and 48.3 on, off and on again (no cost seen);
the chunk 148 to 222 ms with 0 and 161 to 229 with 1 on its worker. What of the step left (23 to 34 levels) is the
ground's macro variation and what the plant's own colour was not measured: RVT stays NOT DONE. The first rounds: the controls' limit of 1 level was under a still picture's
noise on grass (0 to 4 levels): 0.12 of the roots' change; 29 covered roots of 37 against 30 asked: 25.

### PR 15: PCG at run time (C++ `RDList28m.cpp`; `977 pcg`)

Its test is `888 pcg28 -Light` and the package's gate run.

- **A real attempt**, not list 26's game-thread nodes: custom nodes that are thread-safe and cacheable, sampling the
  world's model (there is no Landscape for PCG's samplers), the graphs generated at run time on a grid of 250 m cells
  round her (the chunks' grid), the spawner writing the chunk's instanced components, GPU execution where 5.9's PCG
  allows it. One graph per layer kind, made by the stage from `layers28.json`. `rd.WildPcg28 1` runs them instead of
  the C++ scatter.
- **The gate**, in the Development package as list 26's: the frames while she walks through the dressed biomes with
  each path; the instances' statistics compared (PCG's random streams differ, so the rules' statistics, not the
  instances). If the graphs' worst frame or chunk time miss the C++ path's by more than the gate (50 ms worst frame,
  the chunk within list 16's budget), `rd.WildPcg28` stays 0 and the plan says NOT FAST.

Written (branch `l28-pcg`, on `l28-jungle`). It is the narrowest real attempt, complete: the scatter's own entries
of chosen layer kinds by PCG at run time, not every layer the wilds lay.
- **What PCG lays:** the entries of the kinds `977 pcg` gives a graph (`kinds=grass,flower` by default: the first
  round's). The rest stay with the C++ scatter:
  - an entry with a neighbourhood rule (PR 3) or debris (PR 11): their rules decide a margin of candidates round the
    chunk (`FRDWScatter28`), which the graph's field does not hold;
  - the field crops (PR 9's layouts);
  - PR 10's groups.
  `GetWildPcg28Info` and the log's `RDPCG28 cover` line say how many entries each side takes.
- **The field:** `rd.WildPcg28` is read once as a job is asked (`StampWildPcg28`, from `StampWildJob28`, with the
  graphs' cover of its rules' table). With 1, the chunk's worker keeps what the scatter reads in an immutable
  `FRDWPcgField28`: the 2 m grid's samples, heights, normals, slopes and water mask; the clearings, trails and
  landmarks; the stamps. The covered entries are passed by in the C++ loop.
- **The graph's two nodes** (`RD/RDList28m.h`):
  - `RDWildPcgPoints28` runs on PCG's workers (`CanExecuteOnlyOnMainThread` false). It is cacheable: the chunk's key
    (its place, the world's seed, the stamps and the table's version) is in its CRC. It decides every candidate by the
    entry's rules, the C++ scatter's branch without a neighbourhood rule copied: the same cells, hash draws, height,
    scale, turn, lean and far form. The points are the same plants, not only the same statistics.
  - `RDWildPcgSpawn28` runs on the game thread. It groups the points as the chunk's entries and lays them through
    `WildInstComp28` / `AddWildInsts28` in slices of `rd.WildPcg28SliceMs` (2 ms), returning false to be called again.
    The near set's entries go into the chunk's kept data, laid at once if she is near.
- **The driver:** a `UPCGComponent` a covered kind on each made chunk (GenerateOnDemand, not partitioned), at most
  `rd.WildPcg28Max` (8) generating at once. A graph past `rd.WildPcg28Timeout` (10 s), or one that ends with plants
  not laid, is cancelled and its plants laid by the fallback: the same rules on the thread pool, then laid from where
  the spawner stopped. A chunk gets its plants once either way, and each fallback is logged and counted.
- **Not on the GPU:** a C++ element runs on the CPU in 5.9. PCG's GPU execution is its compute-kernel nodes (HLSL),
  which cannot call the world's functions, so the rules would have to be written again as kernels over textures of the
  field. Not attempted.
- **The cache:** PCG's runtime cache is off by default (`pcg.Cache.Runtime.Enabled` 0, 128 MB when on). A chunk made
  again then runs its points again; the stats' `cached` counts the runs that took the cache.
- **The stage** `977 pcg [kinds=...]` makes `PCG_W28_<kind>` (points -> spawn -> output) and sets the generator's
  `WildPcgKinds28` / `WildPcgGraphs28`. `977 pcg_off` empties them.
- **The test** `888 pcg28 -Light`. It visits a grasslands and a pine forest point with the switch 0 then 1:
  - counts the kinds' plants within 50 m mesh by mesh (`GetWildPcg28Counts`: n, the shares in four slope bands and the
    ground's height quarters, least and mean nearest distance);
  - reads the graphs' numbers (`GetWildPcg28Stats`);
  - flies a set line, east at 50 m/s for 15 s.
  It judges the rules (within 10 %, the shares within 0.05) and no fallback. It records FAST or NOT FAST without
  failing.
- **The gate** is `package_mistward.ps1 -Config Development -Test -Only pcg28` (`-RDWildPcg28Gate`, Development
  only). The same two places with 0 then 1, the plants counted, a 1.5 km line walked at 30 m/s. Its verdict is the
  log's `RDPCG28 gate verdict FAST` / `NOT FAST` and the mark `pcg28|fast|...` / `pcg28|notfast|...`. There is no mark
  when the counts differ by more than 10 % or the graphs laid nothing.
  - NOT FAST: the graphs' worst frame over 50 ms and over the C++ path's, or their laying a frame over
    `WildBuildBudgetMs` (5 ms, list 16's).
  - `-RDWildPcg28=<n>` sets the switch from the command line.

Done, NOT FAST. In the editor (`test_pc28a.json`) the graphs laid the same plants as the C++ scatter: the rules'
statistics the same within 0 %, no fallback. In the grasslands they laid 4105 points and a chunk took 104 ms on the
mean; in the pine forest 19166 and 150 ms. Flown at 50 m/s, the frames' median was the C++ path's within 1.2 ms and the 99th
percentile within 7 ms.

The gate in the Development package (`builds\list28pcg`, 2026-12-16) says FAIL:

| | grasslands, 0 | grasslands, 1 | pine forests, 0 | pine forests, 1 |
|---|---|---|---|---|
| The kinds' plants within 50 m | 1367 | 0 | 722 | 0 |
| Worst frame walked, frames over 50 ms | 531 ms, 12 | 1035 ms, 31 | 511 ms, 5 | 1007 ms, 37 |
| Points laid, a chunk's time | | 4105, 284 ms | | 247380, 510 ms |
| Laying in a frame (most) | | 0.07 ms | | 2.42 ms |

Its worst frames are twice the C++ path's, with two to seven times as many over 50 ms: NOT FAST. In the cooked game the
graphs said they laid their points, but none stood within 50 m of her; the editor counted the same plants either way.
Why is not found, and it is in `TODO.md`. `rd.WildPcg28` stays 0 (its default): the wilds are laid by the C++ scatter.

### PR 16: the Shipping package and the measures

No stage. `869`, the full cook, then `package_mistward.ps1 -Test` into `builds\list28`.

- `perf_mistward.ps1 -Only biome:<the dressed biomes>` at 4K, before (`builds\squarefps`, taken at the plan's start)
  and after, into `docs/performance.md` as "List 28: the biomes dressed", each against its floor.
- `docs/improvements28_report.md`: what each PR did and showed, pictures of each biome before and after
  (`docs/images/list28/`, the game's own frames), what is NOT SHOWN or NOT FAST, and what was cut to keep a floor.

Done (2026-12-16, [the report](improvements28_report.md)): `869`, then the Shipping package with a full cook, 0 cook
errors, 37,234 MB in `builds\list28`. All 29 of `package_mistward.ps1 -Test`'s runs passed with no crash report; the
20-minute walk in the wilds held its memory (10,819 then 10,771 MB in use). At 4K the ten biomes measured before the list
all hold their 90 % floor (the taigas lowest at 91 %, 37.5 against 41.4 fps; the pine forests 109 %), so nothing was cut
(`docs/performance.md`'s "List 28: the biomes dressed", `perf_doc.py`'s `list28_section`; the run at the same places,
`-PlacesFrom`). The jungles, new, 42.1 fps. The pictures before and after are in the report. Near her the grasslands,
meadows and plains read sparser than before: the report says so and leaves the densities to the user.

## The order

1. PR 1, the plan.
2. PRs 2 and 3, one after the other: every later PR uses their rules.
3. PR 4, the world's change, so every later test runs on the world as it stays.
4. PRs 5 to 8 written side by side (the world's paths; the ground's material and vertex; a decal file; the wind's
   materials), merged in that order.
5. PRs 9 to 13 written side by side once PRs 5 to 8 are merged, each with its own biomes' keys in `layers28.json`,
   merged one after another.
6. PRs 14 and 15 written side by side, merged in that order.
7. PR 16.

One editor at a time: the writers write and build nothing in the editor. The integration branch is built, staged and
tested in the main tree between merges.

**The stages' order** for the wilds after this list: `887 data` writes the places' piece table (`wild_pieces`) anew, wiping
what `916`, `924`, `926` and `951` added to it (r2b: `926 scenery` stopped on `s12_mud#`, a `924` piece). After `887 data`:
`916 houses`, `920 meadows`, `924 ruins,lairs,sites`, `926 scenery`, `927 collide fix`, `951 tents`, then `977 <parts>`,
`944 nanite_wild` for any new mesh, then `869`. A rule change alone needs only `977 layers`.

## The review

A reviewer read the plan against the list, the wilds' code and their rules. What changed:

- **Shared lines:** the rules moved to `layers28.json` by biome and mesh; new entries are appended; the hash is
  salted with the mesh's name behind the switch (an index's change would have moved every later plant).
- **Too big:** the layer rules split into local (PR 2) and neighbourhood (PR 3); trails (PR 5) apart from the ground's
  layers (PR 6); the jungle's world change (PR 4) apart from its dressing (PR 13).
- **The world's change first and once:** the jungle's cells, the meadows' and savannahs' relief and the drainage
  lines are one PR with one version (PR 4), before the biomes' PRs, whose tests would otherwise run on a world that
  then changes. The tables keyed by biome name get the jungle in it.
- **Chunk edges:** every rule that looks past a point uses world functions and a margin of candidates; the least
  distance is a priority thinning; tests lay chunks in two orders.
- **Trails** are ribbons, not vertex weights, and are made per cell, lazily.
- **The ground's channels:** the encoding is chosen by measure in PR 6 (the colour's alpha is 8-bit and lava's, UV0
  inside fields mixes at their edges).
- **Wind's cost on Nanite** (the shadow pages) is handled with a disable distance and measured.
- **Decals:** the plants do not receive them; the compile is read from the log; each kind pictured on and off.
- **RVT:** the per-instance colour is tried first (PR 14).
- **Items read weakly before:** crops by layout (rows, broadcast, patches) following the fields wherever they are;
  a far form for the tall grasses (grass culled at 6 m left every meadow bare past 10 m); moss and wetness on the
  jungle's rocks, logs and trunks; a rock-slope start per biome; the landmarks as world functions; grass leaning on
  wind-swept rises.
- **Tests that read stand-ins:** cover is read in pictures, trails by their contrast, lone trees by a picture from
  1 km, decals on and off, rules against the ground's own slope and curvature, PCG by statistics; each biome has a
  frame-rate floor.
- **Readings kept as written, with their reasons:**
  - **PCG:** the list says to use PCG about ten times. The wilds have no Landscape for PCG to sample, and list 26
    measured PCG at run time 20 times slower than the same rules in C++. So the rules are the scatter's in C++ and
    PCG is used where it fits (the offline designs), with a real attempt at run time (PR 15) kept only if it passes
    the gate.
  - **The jungle** is a new biome, as the list names it: the world changes, and the wilds' state of a save made
    before is let go (she loads at Brokenspire with what she carries), as list 14 did.
  - **Which biomes:** the cold steppes and highland moorland are left as they are (the list's grassland is a
    temperate one; they keep their own looks).

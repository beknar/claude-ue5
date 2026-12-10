# The list of 2026-12-09: plan (`docs/improvements26.txt`)

The list has eleven items in four areas:

- **Two looks in the cities:** the shimmer where a torch's light goes through a thatch wall, and far townsfolk who glide without walking.
- **Four fixes in the dungeon:** the healing fountain that is sometimes missing, the treasury's lanterns floating in the air, the crusher's block with no collision, and a weapon with a slash broken down at the anvil.
- **The sets of rooms made plain:** the tier panel's rows labelled, and the sets' borders drawn on both maps with hers highlighted.
- **Organic clutter:** Graymourne's docks, every city's square round its vendors, and the medieval cities' storage and trade buildings, houses, wear and ambience. The user names the engine features to use: PCG, instanced meshes, Chaos physics, decals and vertex painting, Niagara.

The plan follows the lists before it:

- **Work:** a PR a piece, each written in a worktree of its own (`E:\code\claude-ue5-l26<x>`), tested on an integration branch in the main tree (`l26-int`, one editor at a time), then merged by itself.
- **Code:** C++ goes in `RD/RDList26*.cpp`, the clutter in `RD/RDClutter26.*`. Stages are `974_improvements26.py <part>` (the fixes' assets) and `975_clutter26.py <part>` (the clutter's assets). Blender scripts, if any, are `pipeline/blender_numpy/*26*.py`.
- **Tests:** `884 ... -Light` and `868` steps, each listing its false conditions by name (`failed`), as lists 24 and 25's do. Every fix is first shown failing with its switch off (`rd.<Name>26 0` puts back the old rule).

## What the code does now (read before the plan was written)

1. **The torches' light passes every wall.** A town torch is `ARDSection::AddTorch` (`RDSection.cpp:796-808`): its light is made with `bShadows = false` and a flicker of 0.18, so no wall stops it. The door torch of every lived-in building stands 24 cm in from the wall's line (`RDTownPlan.cpp:1639`, `TownBldPoint(B, Hx - 24, ..., 235)`). The thatch kit's walls are 72 cm thick (`RDWildFarm11.cpp:548-551`), so that light sits inside the wall itself, 12 cm under its outer face; a timber wall is 35 cm and the light clears it. The project has MegaLights on (`r.MegaLights.EnableForProject`), which samples a few lights a pixel and draws a light shadowed by ray tracing only if it casts shadows. Heaven's torches are steady white lamps (flicker 0), which fits "not Heaven". Read from the code only: no picture has shown it yet.
2. **Far people stop walking while they move.** The square crowd's bands (`RDCrowd24.cpp:41`, 15 / 30 / 45 m) switch a body's tick off and pause its animation from band 2 (30 to 45 m, `ApplyBand` `:630-646`), but `Step` places every member every frame (`:478-496`). Past 45 m a crowd member is a pre-posed instanced copy placed four times a second (`:748-761`): it slides and jumps. The wanderers (`RDList25h.cpp`), shoppers, passers, porters and led horses (`RDList24g.cpp:1042`) are never instanced, so past 30 m they are drawn skinned, frozen, and still moved every frame. Two tests assert the freeze as right (`884 crowd24`'s `far_frozen`, `anim25`'s `bands_budget.far_frozen`); none checks that a frozen body stands still.
3. **The fountain:** `Furnish`'s fountain room tries `Center("Fountain")` in each of the room's quadrants (`RDSection.cpp:1908-1933`) and stops at the first that fits. A quadrant exists only if it is 280 cm square or more, and `AddPiece` refuses a footprint that is not free or off a shaped room's floor. If none fits, the room keeps its kind and has no fountain.
4. **The treasury:** each quadrant gets `Center("Pedestal")`, whose result is not checked (`RDSection.cpp:1858-1868`); the crystal and its blue light are then laid at the pedestal's height anyway. A refused pedestal leaves them floating about 1 m up.
5. **The crusher:** its block is made with no collision (`RDTraps.cpp:265`), and nothing gives it any once it lands (`:300-308`). A set built again lays only the plate.
6. **The anvil:** `BreakDownWeapon` (`RDCombat.cpp:1683-1707`) refuses her own weapons, the one in her hand and the quick bar's copy (`QuickBreakRefusal24`), and gives a slash back when it breaks a weapon down (`:1695`). A slash is the weapon's `FRDWeaponDef::Slash`.
7. **The sets:** a set is 84 x 84 tiles of 3 m (`SectionTiles`); its tier is its ring round the start (`TierOf`), tier 2 being 8 sets. The tier panel (`RDHUD.cpp:1401`, `DrawTiers`) shows the set she stands in and the tier's tally toward the next, unlabelled and in two column orders. The maps draw a set's border only for 4 s after it is built (`RDHUD.cpp:184-189`, `:787-797`).
8. **Clutter now:** list 24's square clutter (`ARDSquareLife24::LayClutter`, `RDList24j.cpp:388-916`) lays barrels, crates, sacks, baskets, straw, dung, signs, awnings, bunting and laundry from hashes of the town's seed, against `SquareWalls24`'s wall points, each spot checked against roads, doors, stands, wells and work places (`Clutter24Why`), into its own HISMs, thinned by the Crowd line's share. Graymourne's docks have one row of props a pier (`TS_DockProps`: fish rack, net, cages, barrel). No town lays a decal; the ground is one procedural mesh blending by vertex colour (`M_IV_Ground`: R trodden, G cobbles, A earth; B unused). Chimney smoke is the foundry's and forges' only; flies are the wilds' swarms round her, tied to nothing.
9. **The engine features asked for:** PCG is not enabled and nothing uses it (the Hearthvale pack carries PCG graphs no one loads). Nor are Chaos caching or decals in towns. The towns are built at run time from a seed, so the editor's Foliage mode (painting into a saved level) has no level to paint into.

## The plan's PRs

The PRs are ordered by what touches what. PRs that change the same files go one after the other.

### PR 1: the dungeon's four fixes (no stage; C++ `RDList26a.cpp`)
Its tests are `868 fountain26,treasury26,crusher26,anvil26`.

- **The fountain is always there.** If no quadrant takes it, the fountain room tries every free tile of the room, nearest the middle first, then at 0.85 and 0.7 of its size. A room that still takes none is given back its old kind and logged (`RDFOUNTAIN26`). `rd.Fountain26 0` keeps the old rule. The test builds tier 2 sets on several seeds until 20 fountain rooms are seen, counts the fixtures, and shows the old rule missing one first.
- **No crystal without its pedestal.** The crystal and its light are laid only on a pedestal that was laid, at the pedestal's own top read from its piece. A treasury is searched for any other furnishing laid on a refused base the same way (`Center` results unchecked), and those are fixed alike. The test lists every light and crystal in treasuries over 20 rooms and wants each within 5 cm over a laid piece.
- **The crusher's block is solid once it lands.** It takes collision (blocking her and monsters, not the camera) when it lands; if she stands under it, she is pushed out to the nearest free side first. A spent crusher is laid again with its block down when its set is built again. The test fires a crusher, then walks her into the block and wants her stopped.
- **A weapon with a slash is not broken down.** `BreakDownWeapon` refuses it ("Take the slash off first"), the break-all loops pass it by, and the anvil's list marks it. The slash comes off as it does now (`RemoveSlash`), after which the weapon can be broken down. `rd.SlashKeep26 0` breaks it down as before.

### PR 2: the sets made plain (no stage; C++ `RDList26b.cpp`, `RDHUD.cpp`)
Its tests are `868 sets26` with pictures of the panel, the minimap and the big map.

- **Each set has a number.** Within its tier, the sets are numbered clockwise from the north-west corner (tier 2: 1 to 8; tier 3: 1 to 16; tier 1's start set is set 1). The number is the set's own, the same every visit.
- **The panel's rows are labelled** in the user's words: "TIER 2 · SETS CLEARED 3 / 8", then "Set 5 · Tier 2: rooms 4/9 · chests 2/6 · monsters 7/12", then "tier 3 opens at 50 % of tier 2", then "Total Tier 2: rooms 21/40 · chests 15/30 · monsters 33/64". Both rows list rooms, chests, monsters in that order. A cleared set says "Set 5 · Tier 2: cleared".
- **Borders on both maps.** Every set she has found a room of is outlined faintly (a thin line, 25 % white) on the minimap and the big map, with its number and tier at its corner on the big map. Hers is drawn brighter, with a faint fill. A set of another tier is outlined in that tier's ink, so the rings read as rings. The flash of a set just built stays.

### PR 3: no torchlight through the thatch (stage `974 thatch` if a piece changes; C++ `RDList26c.cpp`)
Its tests are `884 thatch26 -Light`: pictures and a slow pan beside a thatch home at night, read the way list 23 read the shimmer (`sparkle_hf` on a 0.1 degree-a-frame pan), with the old rule and the new.

- **First, what lets the light through.** The test pictures the thatch wall from outside with the door torch as it is, moved out past the wall's face, shadowed, and with its flicker held, and says which one stops the light and the shimmer. The fix is the one shown to work; NOT SHOWN is written if none is.
- **The likely fix, by the code:**
  - A torch's light stands out of every wall's measured face: the door torch's place is read from the wall piece's box through its `Adjust` (the rule of 2026-11-22: "a piece placed against a wall stands off the wall's measured face"), so a 72 cm thatch wall puts it 10 cm past its outer face. The torch mesh moves with it.
  - Town torch lights within 18 m cast shadows (MegaLights draws them by ray tracing). They join `rd.TownLod`'s shadow rule, which already gives shadows near her only. `rd.TorchShadow26 0` keeps them unshadowed.
  - Round g26f: the shadows cut the leak to a third, but the slow pan's sparkle rose by a third (0.0045 to 0.006 at dusk), and holding the flicker changed nothing. A casting torch is now taken out of MegaLights' ray-traced shadow (`rd.TorchMega26 1`, the renderer's own light and shadow map; `2` MegaLights with virtual shadow maps; `0` as before). The test also reads each pan with the building's lights off, to see whether the torch makes the sparkle at all, and reads old's and the defaults' pans with TSR off. It says NOT SHOWN when the torch's part is not shown.
  - Round i26a: the leak was cut (8.65 to 0.8 at dusk, at no measurable cost), but the sparkle is the thatch's own. It reads 0.0029 to 0.0033 with the building's lights dark, and the torch adds only 0.0004 to 0.0008. With TSR off it reads 0.0093. `974 thatch` makes `MI_Thatch26` from House Forge's `MI_Thatch`:
    - the roughness map takes the normal map as its composite, so the roughness rises where the normal's mips vary;
    - both maps have plain mips;
    - it is opaque if `MI_Thatch` was masked (it was measured opaque, so this changes nothing).

    `rd.Thatch26` swaps it onto the town's meshes. Its default is 0, the pack's material, until the candidate is shown to help. `thatch26` compares the dark sparkle of the two materials in one session, four readings each, and runs the same judge on the old material against itself as a control.
  - Round n26e: the swap never reached the meshes, because C++ looked in `List26` instead of `Thatch26`. Even so, the "new" readings sparkled 1.4 to 2.1 times as much as the old. Nothing differed between them except the failed search for the missing material every 2 s, which now runs once a session. Two readings of the same material differed by a ratio of 0.64. A candidate that is not shown stays NOT SHOWN without failing the step.
- **Its cost** is read in the editor (with and without, in one session) and in the package (PR 10).

### PR 4: far people walk (no stage; C++ `RDList26d.cpp`, `RDCrowd24.cpp`, `RDList25h.cpp`, `RDList24g.cpp`)
Its tests are `884 faranim26,faranim26h -Light`, and `crowd24`'s and `anim25`'s `far_frozen` checks are replaced.

- **Nobody moves frozen.** A member who is walking keeps its animation in every band it is drawn in, at a rate the budget allocator sets by distance (its significance falls to 0.02 at 80 m), with interpolation forced on for the walkers. A member standing, sitting or talking may still freeze past 30 m.
- **Past 45 m:**
  - a crowd member who walks stays a skinned body at the lowest rate, up to `rd.FarWalkers26` (24) at once, the nearest first;
  - beyond those, a walker on an instanced copy stops where it is until it is nearer (it holds still rather than slides), and its copies are placed every frame while it moves, not four times a second;
  - wanderers, shoppers, passers, porters and led horses take the same rule.
- **The test** samples every drawn member for 10 s at Brokenspire's and Heaven's squares: a member whose place moved more than 30 cm in a second while its bones moved less than 2 cm is a "glider", and the test wants none. It shows the old rule's gliders first.
- **Its cost** is the allocator's: measured as list 25 did (skinning and game thread), in the editor and in the package.

### PR 5: the clutter's foundations (stage `975_clutter26.py pcg,piles,decals,fx,kit`; C++ `RDClutter26.*`; plugins PCG)
Its tests are `884 clutter26 -Light`. This PR builds the tools the next four use; its own test lays a sample in Brokenspire's square.

- **PCG, at run time.** The PCG plugin is enabled. The town writes its rules' inputs as PCG point data on a `URDClutterPcg26` component: zones (a dock's edge, a wall's foot, a stall's front, a doorway), each point with attributes (distance to water, to a walked path, to the nearest stall, the building's kind, the surface's normal). `975 pcg` writes one PCG graph a kind of clutter: sample the zone, filter by density with falloff (near water, away from paths), cluster round stalls and doors, prune points too close, randomise turn and scale within a kind's range, and spawn into instanced meshes. The town generates each graph once its section is built, seeded from the town's seed, so a town is the same every visit.
  - **A gate first:** PCG's run-time generation is tried in a cooked Development package before anything is built on it (the plan's first step of this PR). If it fails there, or costs more than 50 ms in a frame, the same graphs' rules run in C++ (`RDClutter26`'s own sampler and filters, the same attributes and numbers) and the report says why.
- **Instanced meshes with variation.** Every clutter mesh is drawn through HISMs, a component per mesh per town, with per-instance custom data: a tint, a wear amount and a wetness. The clutter's materials read them (`975 kit`'s material function `MF_Clutter26`), so one barrel mesh shows a hundred barrels. Foliage mode is not used: the towns are built at run time, so the rules place what painting would.
- **Piles settled by Chaos.** `975 piles` drops crates, barrels, sacks, baskets, logs and nets into piles in a scratch level with physics simulated (Chaos), lets each settle, and writes the settled pieces' transforms (24 pile designs of 3 to 12 pieces) to `SourceArt/list26/piles26.json`. The game lays a pile as one group of instances, static (no simulation in play).
- **Decals and vertex paint.**
  - **Decal materials** (`975 decals`): dirt paths, mud, wet patches, puddles, moss, water stains, wear on wood, soot, footprints and cart ruts. Each is a deferred decal in a Substrate blend mode (`BLEND_TRANSLUCENT_GREY_TRANSMITTANCE`), with base colour, normal and roughness. Their textures are painted by the LAN image server (InvokeAI, FLUX) where no pack has one: tileable, judged in contact sheets before use, prompts in positive terms (FLUX paints what a prompt names, "no" or not).
  - **The ground's fourth channel:** `M_IV_Ground`'s unused B channel becomes mud and wetness (a layer of its own), written per vertex by the town where the clutter rules say (round wells, troughs, the docks, stable fronts, under eaves).
- **Niagara:** a chimney's smoke (the Meridian pack's `NS_Smoke_Chimney_01a`, already in the game), dust in the air at a doorway or a cart, flies over dung, fish and refuse (the flies' system tied to the thing, not round her), and a gull or two over the docks if a pack has one. Each effect stops past 40 m and counts against a cap a town (`rd.ClutterFx26`).
- **Cloth and rope movement:** a material's wind sway (world position offset by the town's wind, as the wilds' plants do) on laundry, nets, awnings and ropes. Niagara does not move a mesh's cloth, so this one item is a material, not Niagara; the report says so.
- **The cost and the setting.** The clutter follows the Crowd line's share (Low, Medium, High, as list 24's), culls small pieces at 25 m and the rest at 60 m, casts no shadow from small pieces, and logs its counts a town (`RDCLUTTER26`). `rd.Clutter26 0` lays none.

### PR 6: Graymourne's docks (no stage beyond `975 kit`'s pieces; C++ `RDClutter26Docks.cpp`)
Its tests are `884 docks26 -Light`: pictures from the quay, a pier and a ship's deck, counts by kind, walks along every pier and the quay.

- Along the quay and the piers' roots: crates, barrels, sacks and baskets in Chaos piles against the warehouses' walls and near their doors; coiled ropes, nets hung to dry on frames, fish crates and buckets, mooring posts, broken planks and debris; denser near the water, thinning away from it, never on the walked lanes (each pier's middle and the quay's way), never in a ramp's or a gangplank's way.
- Wet planks and water stains (decals) at the water's edge, fish guts and scales near the fish racks, mud where the quay meets the street.
- Flies over the fish racks and guts, gulls if found, smoke from the warehouses' chimneys, nets and ropes swaying.
- The walk test pushes her along every pier and the quay: no clutter blocks a lane.

### PR 7: the squares' vendors (no stage beyond `975 kit`; C++ `RDClutter26Squares.cpp`)
Its tests are `884 vendors26,vendors26h -Light`: every city's square, pictures round three stands each, counts by kind, the queue and the shoppers' ways walked.

- Round each of the twelve stands: its goods' crates and baskets, a sack or two, a stool, a barrow or handcart, spilled leaves or straw, a tarp; the stand's trade decides its goods (fish crates at the fishmonger, sacks and baskets at the grocer, bolts of cloth at the draper, the blacksmith's tools). Clustered behind and beside the stand, never in its front, its queue or a shopper's way.
- Wear round the stands: trodden mud and straw (the ground's B channel and decals), dropped produce.
- Heaven's kiosks get their own kind: boxes, a trolley, a bin and litter, a newspaper rack; no straw or mud.
- List 24's square clutter stays, and PR 7's spots keep clear of it (its footprints are read).

### PR 8: the medieval cities' streets (no stage beyond `975 kit`; C++ `RDClutter26Streets.cpp`)
Its tests are `884 streets26 -Light` in every medieval city (not Heaven): pictures down three streets each, counts by kind and building, walks along the main roads and every door.

- **Storage and trade buildings** (storehouse, store, warehouse, smithy, workshop, foundry, stable spots, the tavern's yard): barrels, crates, sacks, baskets, woodpiles, hay bales and handcarts against the walls and near the doors, stacked (Chaos piles) or leaning, by the building's kind.
- **Houses:** laundry lines between houses, window and flower boxes under windows (`TownWindows16`'s points), hanging signs over shops' doors, buckets, tools leaning by the door, benches against façades, a barrel at a corner.
- **Work, by the building:** forge tools and quench barrels at the smithies, pottery at a workshop, ropes and nets at Graymourne's houses, firewood stacks at every house with a hearth.
- **Placement:** against walls (their measured faces), near doors but never on the door's lane, between buildings where an alley is too narrow to walk (the town's footprints), never on a road, a door's tile or a walked path; each building's share by its kind and the town's wealth (a poor quarter more debris, a rich one more flower boxes).
- **Every city's theme:** Vel Morrath's pilgrims' clutter (candles, offerings), Ashenreach's ore and coal, Kethrys Spire's crates of reagents and books; read from each city's `city.json` like its other themes.

### PR 9: wear and ambience in the medieval cities (no stage beyond `975 decals,fx`; C++ `RDClutter26Wear.cpp`)
Its tests are `884 wear26 -Light`: pictures at street level by day and night, the decals counted and checked on their surfaces, the effects counted and their cap.

- **Ground:** dirt paths along the most walked ways (the townsfolk's routes), mud and puddles round wells, troughs and stables, footprints and cart ruts on the earth roads, broken planks, moss in the shade of walls.
- **Lower walls:** damp and dirt stains along a wall's foot, moss and ivy on old stone (decals projected on the wall's face), soot over forges and chimneys.
- **Ambience:** chimney smoke from every lived-in house with a hearth (by day more, at night less), dust in the air at doorways and round carts, flies over dung heaps and refuse.
- **The cap:** decals and effects stop past 40 m and count against `rd.ClutterFx26`; the report reads the cost in the package.

### PR 10: the Shipping package and the cost (no stage: `869`, the full cook, `package_mistward.ps1 -Test` into `builds\list26`)
- `869` first (the clutter's meshes' and decals' usages), then the full cook, the package's runs, and a Development package for the profile.
- `perf_mistward.ps1` with list 25's places, before (main before PR 3) and after, written to `docs/performance.md`'s "Before list 26" and "After list 26": the clutter's, the torches' shadows' and the walkers' cost in frame time, game thread and GPU passes.
- The docs: the levels' documents, `TODO.md`, `CLAUDE.md`'s stage line, `docs/capabilities.md`, the rules files' lessons.

## The order

- **First, in parallel:** PR 1 (dungeon), PR 2 (sets), PR 3 (thatch), PR 4 (walkers) and PR 5 (the clutter's foundations). PRs 1 and 2 touch the dungeon and its HUD; 3 and 4 the towns' lights and people; 5 new files and plugins. They share no file but `RDDungeonGenerator.h` (switches) and the test files, which are merged in order.
- **Then, from PR 5:** PRs 6, 7 and 8 in parallel (each its own file and test step), PR 9 after 8 (it reads 8's spots). They are tested together on `l26-int`; one editor runs every test.
- **Merged** in the order 1, 2, 3, 4, 5, 6, 7, 8, 9, then PR 10.
- **What the user said is not tested here:** nobody here hears or watches a video; the looks are judged in pictures, and what the pictures could not show is written as NOT SHOWN.

## The review (2026-12-09)

Read against the list and the code:

- **Every item has a PR:** the thatch (3), far townsfolk (4), the fountain, lanterns and crusher (1), the sets' labels and borders (2), the anvil and slashes (1), the docks (6), the squares (7), the storage, trade and houses' clutter, work (8), wear and ambience (9), the five engine features (5, used by 6 to 9), the package (10).
- **"Labelled with a number and the Tier number":** the set's number within its tier (PR 2), shown as "Set 5 · Tier 2"; the total row "Total Tier 2", in the user's words.
- **Foliage mode** has no level to paint into (the towns are built at run time): the rules that would have been painted are PCG's, and the "thousands of instances with variation" are HISMs with per-instance data. Said in PR 5 so the user is not surprised.
- **Niagara for cloth and rope:** Niagara moves particles, not a mesh's cloth; the sway is a material. Said in PR 5.
- **PCG at run time in a cooked game is not yet known to work here:** PR 5 tries it first in a Development package and falls back to the same rules in C++ if it fails; the report says which.
- **The thatch's cause is read from code, not seen:** PR 3 pictures each candidate first and fixes what is shown.
- **Risk to old tests:** `crowd24` and `anim25` assert the far freeze; PR 4 replaces those checks. List 24's square clutter stays; PR 7 reads its footprints. Every new rule is behind its own `rd.*26` switch.
- **The town's streams:** all clutter draws from hashes of the town's seed, never the plan's or the section's streams, so containers, doors and people stay where they were (list 24's rule).

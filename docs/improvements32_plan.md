# The list of 2026-12-25: plan (`docs/improvements32.txt`)

Two new biomes and three new kinds of village, in eighteen PRs:

- **The dinosaur steppes:** Mesozoic plants and animals, giants among them, every model made, rigged, textured and animated in Blender.
- **The wasteland** (post-apocalyptic, a desert): mutants, zombies, survivors with rusty firearms and weapons, abandoned cars, and junk
  vehicles that cross the desert and can be fought and destroyed.
- **Three village kinds**, each the size of the wilds' villages (8 to 15 houses): a steampunk forge village after Ashenreach with clankers
  walking, a holy village of white marble and gold with a temple, an arcane village of runic houses and spires with creatures of light.

This file is the resume point: each PR's section says its state.

- **Work:** a PR a piece, reviewed and merged by itself; one editor at a time, in the main tree (`l32-int`). Models are made in worktrees side by
  side (Blender and the image server need no editor); C++ is written in worktrees and built once a round.
- **Code:** C++ `RD/RDList32<letter>.cpp`; stage `985_improvements32.py <part>`; Blender scripts `pipeline/blender_numpy/*32.py`; data in
  `SourceArt/list32/`. Meshes, pictures and clips are ignored by git, as list 31's are.
- **Tests:** `888 <step>32 -Light` steps, each naming its false conditions in `failed`; `RDWildProbe -Biomes32` offline. Each feature has a switch
  `rd.<Name>32` whose 0 is the game before it, and its test is seen failing (or empty) with the switch at 0.
- **How the list is read:** "replace some existing biomes so that their number is on par" = the new biomes take regions (cells of 7 km) from
  biomes that have many, until each has about as many as the mean (10.5 of 316 land cells). No biome disappears. "Holy/pure" is one kind.
- **The dinosaurs** are of the whole Mesozoic together, as the list asks ("the prehistoric past"), not of one age.

## What the code does now

1. **Cells** (`RDWildWorld.cpp:167-312`): 23 x 23 of 7 km, 316 of land; each takes a biome by climate, the towns' cells overwritten, a missing
   biome given a fallback cell. Counted by a port of the code (to be confirmed by the probe): hills 47, rocky coastal 42, **plains 29**, mountains 24,
   highland moorland 20, glacial 20, pine 14, aspen 14, savannahs 13, tundras 12, peaks 10, the rest 1 to 9.
2. **A biome is keyed by its name** in some 25 places of C++ and data (list below, PR 2). `887 data` rewrites `wild_biomes`, so every later stage
   that appends to it is run again after it.
3. **The save's world version** is 8 (`RDSave.h:22-29`: 7, 9 and 10 for its switches): a new world takes 11 and up.
4. **Ground:** rock, snow, sand and mud by a weight, the hue from the vertex colour: a desert needs no new material. Shape `dunes` exists, unused.
   There is no cracked earth.
5. **Villages** have no kind (`FRDWildPlace`, `RDWild.h:377`). Their houses are whole open meshes registered by `916` (`FitWildHouse` adds door,
   floor, furniture, lamp, beds, closed room). List 31's city looks are tied to a town section's tiles and cannot run in the wilds; their meshes can.
6. **Walkers** (`RDWalkers31.cpp`) need a town section and its streets.
7. **Animals:** `farm_animals.py` and `animals25.py` make skinned, textured animals with idle and walk; none has a blow, a hit or a death.
8. **Monsters** (`FRDMonsterDef`, `980`): one upright capsule at most 160 x 90 cm before scale; the giants grow it. A long body's head and tail are
   passed through. A peaceful giant (`bPassive18`) turns on her when struck: the herds' way.
9. **Firearms** exist for the fortress's defenders (`947`, tracers and muzzle flashes); one sound for all; the muzzle is the chest.
10. **Nothing drives in the wilds.** `ARDMonster` gives targeting, damage types, the bar and the kill's credit; it bleeds, flinches and turns on the spot.
11. **Assets:** no dinosaur in the project or the library. For the wasteland the library has `Wasteland` (378 meshes: plywood houses, pipes, poles),
    `SurvivorBase` (551), `PostApocalypticHouse`, `PosApocSignsVOL1/2`, `PostSovietWorld`; the project has `Post_Apocalypse_Pack` (zombie, mutants),
    `Cartoon_Zombies_Pack`, `Scene_Junkyard`, `Vehicles`, `ClassicVehicleSet_V2` (damaged cars), `NPC_Distopia`, `Prisoners`, `Desert_Outpost`.

## PR 1: this plan

## PR 2: the world (C++ `RDList32a.cpp`, `985 biomes`, `887 data,level`) - done

The one change of the world and the save, so nothing later moves a place.

- **Two templates appended** to `biomes.json` after the jungles: `dinosaur steppes` (shape `steppe`, long swells, shallow streams, warm haze) and
  `wasteland` (sand 0.6 to 0.8, low dunes and hard flats, tan and rust ground, dry river beds).
- **Their cells are taken after the fallback loop** (which gives every missing biome a cell), so the climate chain and the fallback run as before:
  the wasteland from dry cells (plains, dry hills, savannahs, cold steppes), the steppes from hot open ones (plains, hills, grasslands, savannahs), grown from
  the best cell outward so that each is one or two connected regions of **8 to 12 cells**. Never a town's cell or the second cell of a town's own region,
  Brokenspire's 3 x 3, a coast, or a cell whose biome would keep fewer than 4 (or its last one).
- **Village kinds:** `FRDWildPlace::Style32` (0 plain, 1 forge, 2 holy, 3 arcane) by a hash of the village's id with a salt of its own, 12 % each, more within
  25 km of the city it takes after; the nearest three villages to Brokenspire that can hold one are one of each kind, chosen once as the world is made.
  Known before `VillageSlots`: a styled village keeps **one or two landmark pads** (about 26 x 26 m) of its slots for its forges, temple or spire and still
  8 houses or more. Kind stays "village". No village moves by its style.
- **What moves:** changed cells change the blended height, and with it rivers, lakes, roads' beds and villages near them. The probe lists what moved by
  its distance from the changed cells, and Brokenspire's surroundings (10 km) unchanged.
- **Every rule by a biome's name** gets the two: `MakeLakes`, the places' weights, the sky's dust land, the animal trails, the probe; and every table: climate,
  poi, events, meadows' leaves, landmarks, rewards, ruins, lairs, sites, scenery, tents, layers, wind, cave regions, potions' terrain, wild foes, fauna
  and swarms (at first shared with savannahs and mesas, their own in PR 17).
- **Switch:** `rd.Biomes32`, read as the world is made and kept with it (as `WildMarsh29Made29`): 0 the world before, its version too. **The save:** version 11
  to 14 for the four combinations of the older switches with it on; an older save loads at Brokenspire, said on the screen.
- **Console:** `rd.GoToBiome dinosaur`, `rd.GoToBiome wasteland`; new `rd.GoToVillage [forge|holy|arcane]`.
- **Tests:** `RDWildProbe -Biomes32` and `-NoWorld32` (cells of every biome, places and roads moved); `888 world32` (both entered; their ground's hue and
  grain read in the rendered picture, not from the data; the version; an old save); `888 gotobiome,travel,save14` again.

## PR 3: Mesozoic plants (`plants32.py`, `985 plants`) - done

Made in Blender: two cycads, two tree ferns, a monkey-puzzle araucaria (18 to 25 m), a ginkgo, a bald conifer (Cheirolepidiaceae), giant horsetails in
clumps, a bennettite with its flower, seed ferns, ground ferns and club moss, fallen araucaria logs; each with a far form. Leaf and bark pictures from
InvokeAI with cut masks. Nanite, wind by `977 wind`'s way, the scatter's local and neighbour rules (`layers28.json`): open steppe with galleries of trees
at the streams. **No grass**: ferns and club moss cover the ground, as before the grasses came. **Test:** `888 plants32`: counts by kind, none floating,
none of the savannahs' grass, pictures; the frame rate against the savannahs' at one hour.

## PR 4: the plant eaters (`dino32.py`, `985 dinos`) - done

A shared builder on `farm_animals.py`'s metaball skin and rig and `animals25.py`'s painted, baked textures (scales, folds, stripes; 2048 for the giants).
**Brachiosaurus** (22 m long, 12 m high), **Triceratops** (8 m), **Stegosaurus** (7 m, its plates), **Ankylosaurus** (6 m, its club), **Parasaurolophus** (9 m),
**Gallimimus** (4 m). Clips each: Idle, Graze, Walk, Run (not the sauropod), Attack (two where it has two weapons), Hit, Death, Call. Measured on the skinned
mesh: planted feet's slide, the stride's speed, the lowest point, no limb through the body, the loop's seam. Two colourings each.

## PR 5: the hunters and flyers (the same scripts) - done

**Tyrannosaurus** (12 m), **Allosaurus** (8.5 m), **Velociraptor** (feathered, 2 m), **Dilophosaurus** (6 m), **Spinosaurus** (14 m, by water), **Pteranodon** (6 m across,
Glide and Flap), **Compsognathus** (1 m, in swarms). Clips: Idle, Walk, Run, Attack1 to 3 (bite, tail, claw), Roar, Hit, Death.

## PR 6: what a monster can do (C++ `RDList32b.cpp`, `RDMonster.cpp`; no stage) - done

What the dinosaurs, zombies and vehicles need and `ARDMonster` lacks. The other kinds are unchanged: each is a field that is off by default.

- **Run:** a Run clip and a run speed of the kind's own (chase was capped at 290 cm/s times its scale), the walk below it.
- **A blow's arc:** each attack its own arc and side (a tail strikes behind and beside); before, a blow landed only in front.
- **Big bodies** (`rd.BodyBones32`): spheres on the spine's bones, found by her weapon, her spells and shots (`RDCombat.cpp`, `RDSecondary.cpp`), so a tail or a
  neck can be struck; she is pushed softly out of them, never shoved through a rock or trapped.
- **Sides:** kinds that fight each other (hunters and herds, zombies and survivors), within a cap on such fights.
- **Alarm by herd:** one struck wakes its herd; a leash of the kind's own (60 m before).
- **Far mode:** past a distance a body's pose ticks slower and at last stands, as the towns' crowds.
- **Test:** `888 bodies32`: her real walk pushed at a tail and a neck, her real weapon striking them; a tail blow landing behind; a pin against a rock.

## PR 7: herds and hunters (C++ `RDList32c.cpp`, `985 dinofoes`; `rd.Herds32`) - done

- **Kinds** on brokenspire's monster table, written by `985` with their own sizes (980's clamps are for men), typed, with resistances, health and blows by tier;
  loot (hide, horn, claw, tooth, meat, egg) on every map of the game.
- **Herds** of 3 to 12 plant eaters that graze and walk together, their young within; peaceful until one is struck, then the horned and armoured defend and the
  others run. Their own cap on bodies near her (24) and by the frame's time. Kept dead, as the giants are.
- **Hunters:** raptors in packs, the tyrannosaur alone, its steps shaking her view, its roar heard far; they take the herds' weak ones. Pteranodons over the cliffs.
- **Tests:** `888 dinos32` (each kind laid: its size, feet and blow measured), `herds32` (peaceful, defending, fleeing, kept dead; the frame's time by herd).

## PR 8: the steppes' places (`985 steppes`) - done

Nests with eggs and a parent near, tar pits that hold and slow, a boneyard of giant skeletons, watering places where the herds drink, footprints, fern hollows, petrified logs.
**Test:** `888 steppes32`; the biome's look beside pictures of the savannahs.

## PR 9: the wasteland's look (`985 waste`, `wasteart32.py`) - done

Packs copied from the library as `980 packs` does. Cracked earth and dust decals (InvokeAI), dead trees, tumbleweed that rolls, dry scrub, broken roads with
faded lines, leaning poles, **abandoned cars** in ones and queues, junk heaps, tyres, signs, ruined houses with an inside, a petrol station, a bunker's
door, a crashed aircraft, a survivors' fort of scrap. Cars and wrecks can be searched. Dust storms and heat haze. **Test:** `888 waste32`.

## PR 10: mutants and zombies (`mutants32.py`, `985 wastefoes`; `rd.WasteFoes32`) - done

**New in Blender:** three mutants (a hulking brute, a many-armed crawler, a spitting bloater) and a wasteland dog, with all their clips. **From packs:** zombies (shambling,
a few that run, thicker by night). They fight the survivors too. **Test:** `888 wastefoes32`.

## PR 11: survivors in arms (`rustarms32.py`, `985 survivors`) - done

- **Rusty arms in Blender:** a pipe rifle, a sawn-off shotgun, a bolt pistol, a scoped rifle, and a rebar club, a saw-blade axe, a machete, a pipe wrench, a stop-sign shield.
- **Survivors** (bodies of `NPC_Distopia`, `Prisoners`): some hostile in bands, some who trade by a fire. Shot from the barrel's end, each gun its own sound, spread and
  reload; they keep their distance and take cover behind wrecks; no blinking.
- **Hers to find:** the rusty melee weapons, for the heroes who use their kinds. No firearm for her: it is not asked for.
- **Test:** `888 survivors32`.

## PR 12: junk vehicles (`junkcars32.py`, C++ `RDList32d.cpp`, `985 junkcars`; `rd.JunkCars32`) - done

- **Four made in Blender** as rigs: a spiked buggy, an armoured pickup with a gun on its bed, a war rig (a lorry with plates, 11 m), a sidecar motorcycle; wheels
  that turn and steer, springs, a driver and gunner seated, flames at the exhaust, a wreck of each.
- **`ARDMonster` as a machine:** no blood or flinch, sparks and smoke as it is hurt; it cannot turn on the spot (a turning circle), tilts to the ground, has boxes for a
  body, crosses the desert on a long line in ones and convoys, and comes for her when it sees her: it rams, its gunner shoots, it drives past and turns. Weak to
  lightning and blunt, resists pierce.
- **Destroyed:** it burns, blows up (hurting what is near), and leaves a wreck to loot; its crew may climb out and fight. Kept dead.
- **Test:** `888 junkcars32`: driven distance, wheels' turn against the way, the turning circle, a slope, a rock and a village wall in its way, a ram, a shot, its end, the loot.

## PR 13: the village kinds' hooks and walkers in the wilds (C++ `RDList32e.cpp`, `RDList32f.cpp`, `985 villages`; `rd.Village32`, `rd.Walkers32`) - done

- **By `Style32`:** the houses' meshes, the landmark pads, the square's middle, yard things, lamps' colour, palisade, militia, folk, names, map symbol. The landmarks, pipes and
  lamps are laid over frames, not in the one call that lays the houses. `rd.Village32 0` hides the looks; the pads stay (they are the world's).
- **Walkers:** `ARDWalkers31`'s kinds on a village's own loop, clear of houses, folk, work places and the wall, asleep past 90 m. The city code leans on the square and the town's
  streets, so this is a port.
- **Test:** `888 village32=0` (a plain village unchanged), `walkers32`; the worst frame on arriving.

## PR 14: the steampunk village (`village32.py forge`) - done

Five open houses in brick, black iron and copper, registered as `916`'s are; **two giant forges** in the village (list 31's `GiantS` and its like, on
the landmark pads), stacks with smoke, a water tower, pipes over the lanes, tall lamps, an iron wall. **Clankers** walk its square and ways.
**Tests:** `888 village32=forge`; its pictures beside Ashenreach's; the older village steps with it (`houses10,villages15,villagework22,palisade22,closed17w`).

## PR 15: the holy village (`village32.py holy`) - done

Five open houses of white marble with gold trim, a **temple** with an inside (dome, altar, pews, a priest who heals as the towns' temples do), a bell tower, a rotunda,
banners, a pale paved square, a white wall, pilgrims and guards in white. **Test:** `888 village32=holy`. The towns' services refuse outside a town, so
the priest needs a service of the wilds' own; the test measures her health before and after, not the panel.

## PR 16: the arcane village (`village32.py arcane`) - done

Five open houses of dark stone with glowing runes, **spires**, a rune circle, floating crystals, an orrery, an obelisk, violet and cyan lamps, a warded wall, mages for folk.
**Creatures of light** walk and drift there. **Test:** `888 village32=arcane`.

## PR 17: the regions' own things (`985 regions`) - done

What PR 2 shared is made the biomes' own: herbs, potions' terrain, contracts' beasts, landmarks, camps, ruins and caves' finds of the steppes and the wasteland, music and
ambient sounds from the library, road travellers and encounters (a hunter with a cart of bones; a scavengers' convoy), the maps' symbols for the village kinds, the game
guide. **Test:** `888 regions32`.

## PR 18: the package - done

`869`, the full cook, `package_mistward.ps1 -Test` into `builds\list32` with the runs `steppes`, `wasteland`, `village_forge`, `village_holy`, `village_arcane`; the frame rates of the new biomes
and villages at 4K, and of the old places against `builds\list31`; `docs/improvements32_report.md`. The Shipping build is made once, here, after the last merge.

## The order

1. PR 1, then PR 2 alone (the world and the save).
2. **Side by side in worktrees:** the plants (3), the dinosaurs (4, 5), the wasteland's models (9 to 12), the villages' kits (14 to 16): Blender only.
3. C++ beside them, one writer at a time in `RDMonster.cpp/.h` and `RDDungeonGenerator.h`: 6, then 7, 12; 13 in its own files.
4. Merged in the order 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18; one that is ready early goes first where nothing before it is needed.
5. **A Development package after 8 and after 14** for the frame rate at 4K: the tests' window is 1280 x 720 and says nothing about it.
6. **The stages again after `887 data`** (it writes the biomes anew): `920 meadows`, `926 scenery`, `978 burned`, `977 layers,farms,farmyard,meadows,forests,savannah,jungle`, `985 plants`, `977 wind,blend`,
   `981 sway`, `983 plants`, `944 nanite_wild`, `927 collide fix`, `869`. After `951 giants` or `980 monsters` (they write the giants and the wild foes anew): `985 dinofoes,wastefoes`.

## Rules the work keeps to

- A biome's name must not contain "mountain", "volcan", "canyon", "forest", "pine" or "caldera" (rules by substring).
- After a new monster kind: `979 types,resist`, `980 behave`, `910`, `935`, `945 level`, `869`.
- A village measured 26 to 30 frames a second before: each kind's village is at 0.9 of a plain one's or better, measured at the same place with `rd.Village32` 0 and 1.
- Clips are judged by measures and by strips of pictures; none is watched in motion, and the report says so.
- Images must hold no maker's mark and no real brand (cars, signs): every one is looked at.

## The review of this plan (2026-12-25)

Read by an agent against the code; taken: the landmarks' ground moved into PR 2, the cells taken after the fallback, more sources than the plains, what moves in the world said and
measured, a PR for what `ARDMonster` lacks, 985's own sizes for big beasts, the priest's own service, the rerun order, the caps and slices, 4K measured on the way, PRs 6 and 8 split,
the villages' hooks before their kits, tests that read the picture and use her real walk and weapon, a switch for each.

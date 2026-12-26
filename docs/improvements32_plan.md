# The list of 2026-12-25: plan (`docs/improvements32.txt`)

Two new biomes and three new kinds of village, in fifteen PRs:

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

## PR 2: the world (C++ `RDList32a.cpp`, `985 biomes`, `887 data,level`)

The one change of the world and the save, so nothing later moves a place.

- **Two templates appended** to `biomes.json` after the jungles: `dinosaur steppes` (shape `steppe`, long swells, shallow streams, warm haze) and
  `wasteland` (shape `dunes` at a low height with flats between: sand 0.6 to 0.8, tan and rust ground, dry river beds).
- **Their cells:** the wasteland from the dry temperate plains (T 0.50 to 0.72, M up to about 0.34) and the steppes from the hot plains (T over 0.72,
  M 0.38 to 0.55), never in Brokenspire's 3 x 3, thresholds set by the probe so each has **8 to 12 cells** and plains keep 8 or more. No biome that
  had cells before loses its last; towns' cells unchanged.
- **Village kinds:** `FRDWildPlace::Style32` (0 plain, 1 forge, 2 holy, 3 arcane) by a hash of the village's id with a salt of its own, 12 % each and 35 %
  within 25 km of the city it takes after; the nearest four villages to Brokenspire hold one of each kind. Kind stays "village"; no village moves.
- **Every table keyed by biome** gets a row for both (at first shared with savannahs and mesas, their own in PRs 6, 7 and 14): climate, poi, events,
  meadows' leaves, landmarks, rewards, ruins, lairs, sites, scenery, tents, layers, wind, cave regions, potions' terrain, wild foes, fauna and swarms;
  `RDSky.cpp`'s dust land for the wasteland; `RDList28c`'s animal trails for the steppes; `RDWildProbe`; the tests' lists.
- **The save:** version 11 to 14 for the four combinations; an older save loads at Brokenspire, as lists 14, 28 and 29 did, said on the screen.
- **Console:** `rd.GoToBiome dinosaur`, `rd.GoToBiome wasteland`; new `rd.GoToVillage [forge|holy|arcane]`.
- **Tests:** `RDWildProbe -Biomes32` (cells of every biome before and after); `888 world32` (both biomes entered, their ground's hue and height read,
  the version, an old save); `888 gotobiome,travel,save14` again.

## PR 3: Mesozoic plants (`plants32.py`, `985 plants`)

Made in Blender: two cycads, two tree ferns, a monkey-puzzle araucaria (18 to 25 m), a ginkgo, a bald conifer (Cheirolepidiaceae), giant horsetails in
clumps, a bennettite with its flower, seed ferns, ground ferns and club moss, fallen araucaria logs; each with a far form. Leaf and bark pictures from
InvokeAI with cut masks. Nanite, wind by `977 wind`'s way, the scatter's local and neighbour rules (`layers28.json`): open steppe with galleries of trees
at the streams. **No grass**: ferns and club moss cover the ground, as before the grasses came. **Test:** `888 plants32`: counts by kind, none floating,
none of the savannahs' grass, pictures; the frame rate against the savannahs' at one hour.

## PR 4: the plant eaters (`dino32.py`, `985 dinos`)

A shared builder on `farm_animals.py`'s metaball skin and rig and `animals25.py`'s painted, baked textures (scales, folds, stripes; 2048 for the giants).
**Brachiosaurus** (22 m long, 12 m high), **Triceratops** (8 m), **Stegosaurus** (7 m, its plates), **Ankylosaurus** (6 m, its club), **Parasaurolophus** (9 m),
**Gallimimus** (4 m). Clips each: Idle, Graze, Walk, Run (not the sauropod), Attack (two where it has two weapons), Hit, Death, Call. Measured on the skinned
mesh: planted feet's slide, the stride's speed, the lowest point, no limb through the body, the loop's seam. Two colourings each.

## PR 5: the hunters and flyers (the same scripts)

**Tyrannosaurus** (12 m), **Allosaurus** (8.5 m), **Velociraptor** (feathered, 2 m), **Dilophosaurus** (6 m), **Spinosaurus** (14 m, by water), **Pteranodon** (6 m across,
Glide and Flap), **Compsognathus** (1 m, in swarms). Clips: Idle, Walk, Run, Attack1 to 3 (bite, tail, claw), Roar, Hit, Death.

## PR 6: life on the steppes (C++ `RDList32b.cpp`, `985 steppes`)

- **Kinds** on brokenspire's monster table (wild band only), typed, with resistances, health and blows by tier; loot (hide, horn, claw, tooth, meat, egg).
- **Herds** of 3 to 12 plant eaters that graze, walk together and keep their young within; peaceful until one is struck, then the horned and armoured
  defend and the others run. Kept dead, as the giants are.
- **Big bodies:** a long body is hit and blocks along its length (spheres on its spine's bones, `BodyBones32`), so she cannot walk through a tail or a neck.
- **Hunters:** raptors in packs (list 29's pack), the tyrannosaur alone, its steps shaking her view, its roar heard far; hunters take the herds' weak ones.
- **Places:** nests with eggs, tar pits (they slow and burn no one), a boneyard, a watering place, footprints. Pteranodons over the cliffs.
- **Tests:** `888 dinos32` (each kind laid, its size, feet and blow measured), `herds32` (peaceful, defending, fleeing, kept dead), `bodies32` (pushed at a tail and
  a neck, struck there), `steppes32` (places, frame rate).

## PR 7: the wasteland's look (`985 waste`, `wasteart32.py`)

Packs copied from the library as `980 packs` does. Cracked earth and dust decals (InvokeAI), dead trees, tumbleweed that rolls, dry scrub, broken roads with
faded lines, leaning poles, **abandoned cars** in ones and queues, junk heaps, tyres, signs, ruined houses with an inside, a petrol station, a bunker's
door, a crashed aircraft, a survivors' fort of scrap. Cars and wrecks can be searched. Dust storms and heat haze. **Test:** `888 waste32`.

## PR 8: the wasteland's foes (`mutants32.py`, `rustarms32.py`, `985 wastefoes`)

- **New in Blender:** three mutants (a hulking brute, a many-armed crawler, a spitting bloater) and a wasteland dog, with all their clips; **rusty arms**: a pipe
  rifle, a sawn-off shotgun, a bolt pistol, a scoped rifle, and a rebar club, a saw-blade axe, a machete, a pipe wrench, a stop-sign shield.
- **From packs:** zombies (shambling, a few that run, thicker by night) and survivors (bodies of `NPC_Distopia`, `Prisoners`) in the new arms. Zombies and
  mutants also fight survivors.
- **Firearms:** shot from the barrel's end, each gun its own sound, spread and reload; they keep their distance and take cover behind wrecks, no blinking.
- **Hers to find:** the rusty melee weapons as items for the heroes who can use their kinds. No firearm for her: it is not asked for.
- **Test:** `888 wastefoes32`.

## PR 9: junk vehicles (`junkcars32.py`, C++ `RDList32c.cpp`, `985 junkcars`)

- **Four made in Blender** as rigs: a spiked buggy, an armoured pickup with a gun on its bed, a war rig (a lorry with plates, 11 m), a sidecar motorcycle; wheels
  that turn and steer, springs, a driver and gunner seated, flames at the exhaust, a wreck of each.
- **`ARDMonster` as a machine** (`bMachine32`): no blood or flinch, sparks and smoke as it is hurt; it cannot turn on the spot (a turning circle), tilts to the
  ground, has a box for a body, crosses the desert on a long line in ones and convoys, and comes for her when it sees her: it rams, its gunner shoots, it
  drives past and turns. Weak to lightning and blunt, resists pierce.
- **Destroyed:** it burns, blows up (hurting what is near), and leaves a wreck to loot; its crew may climb out and fight. Kept dead.
- **Test:** `888 junkcars32`: driven distance, wheel turn against way, the turning circle, a ram, a shot, its end, the wreck's loot.

## PR 10: the steampunk village (`village32.py forge`, C++ `RDList32d.cpp`, `985 villages`)

First the kinds' hooks for all three: the houses' meshes, the square's middle, yard things, lamps' colour, palisade, militia, folk, names, map symbol, by
`Style32`. Five open houses in brick, black iron and copper, registered as `916`'s are; **two giant forges** in the village (list 31's `GiantS` and its like, on
pads kept free), stacks with smoke, a water tower, pipes over the lanes, tall lamps, an iron wall. **Clankers** walk its square and ways.
**Tests:** `888 village32=forge`; the older village steps with it (`houses10,villages15,villagework22,palisade22,closed17w`).

## PR 11: the holy village (`village32.py holy`)

Five open houses of white marble with gold trim, a **temple** with an inside (dome, altar, pews, a priest who heals as the towns' temples do), a bell tower, a rotunda,
banners, a pale paved square, a white wall, pilgrims and guards in white. **Test:** `888 village32=holy`.

## PR 12: the arcane village (`village32.py arcane`)

Five open houses of dark stone with glowing runes, **spires**, a rune circle, floating crystals, an orrery, an obelisk, violet and cyan lamps, a warded wall, mages for folk.
**Creatures of light** walk and drift there. **Test:** `888 village32=arcane`.

## PR 13: walkers in the wilds (C++ `RDList32e.cpp`)

`ARDWalkers31`'s kinds on a village's own loop (the square's edge and between the rings of houses), clear of houses, folk, work places and the wall, asleep past 90 m. Written
beside PR 10, tested with 10 and 12. **Test:** `888 walkers32`.

## PR 14: the regions' own things (`985 regions`)

What PR 2 shared is made the biomes' own: herbs, potions' terrain, contracts' beasts, landmarks, camps, ruins and caves' finds of the steppes and the wasteland, music and
ambient sounds from the library, road travellers and encounters (a hunter with a cart of bones; a scavengers' convoy), the maps' symbols for the village kinds, the game
guide. **Test:** `888 regions32`.

## PR 15: the package

`869`, the full cook, `package_mistward.ps1 -Test` into `builds\list32` with the runs `steppes`, `wasteland`, `village_forge`, `village_holy`, `village_arcane`; the frame rates of the new biomes
and villages, and of the old places against `builds\list31`; `docs/improvements32_report.md`.

## The order

1. PR 1, then PR 2 alone (the world and the save).
2. **Side by side in worktrees:** the plants (3), the dinosaurs (4, 5), the wasteland's models (7, 8, 9), the villages' kits (10, 11, 12): Blender only.
3. C++ beside them: RDList32b (6), 32c (9), 32d and 32e (10, 13), each its own file, their declarations in the headers kept to a block each.
4. Tested and merged 3, 4, 5, 6, 7, 8, 9, 10 with 13, 11, 12, 14, 15. A stage that rewrites `wild_biomes` or the monsters runs once a round for all of them.

## Rules the work keeps to

- A biome's name must not contain "mountain", "volcan", "canyon", "forest", "pine" or "caldera" (rules by substring).
- After a new monster kind: `979 types,resist`, `980 behave`, `910`, `935`, `945 level`, `869`.
- A village measured 26 to 30 frames a second before: each kind's village is at 0.9 of a plain one's or better, measured at the same place with `rd.Village32` 0 and 1.
- Clips are judged by measures and by strips of pictures; none is watched in motion, and the report says so.
- Images must hold no maker's mark and no real brand (cars, signs): every one is looked at.
# Graymourne and its sewers (`896`, `897`, `RD/RDPort.cpp`, the port plan in `RD/RDTownPlan.cpp`, the fog in `RD/RDSky.cpp`; the user's spec of 2026-11-07, `docs/graymourne.txt`, `docs/levels/graymourne.md`)

The city is a wilderness town on `brokenspire` with the port plan (`FRDWildTown::Plan` 3 -> the generator's `TownPlan`, `bPort`; `bMid` the rules it shares with the holy and forge cities: a landmark at the middle over a dungeon of its own); the sewers are `sewers`, a Save As copy of `mistward_castle` with `bTierFloors` and its own `DungeonKey`. Every rule is behind `TownPlan == 3`, a non-empty `TownHarbour`, `PortFog` or a level's own data: the other towns and dungeons are unchanged.

## The harbour

- **The sea is out of reach**: every town's ground is at Brokenspire's height, 12 m or more over the sea, and the wilds level and dry the land round a town. The harbour is an inner basin of the town's own along the sea wall (`TownHarbour`, `TownPiers`): water at -110 cm, the walked floor at -170 behind blockers, the drawn bed at -260. The town wall still stands between it and the sea.
- **Pier tiles are walkable ground to every other rule**: the grass, flowers and bushes grew on them and the drawn ground stood at the quay's height between the planks (884 gm1's picture). The drawn ground sinks under the whole harbour rectangle, the walked ground on a pier is flat at 0 (not `TownLiftAt`), and neither plant pass places anything in the harbour. The test counts every instance on a pier that is not the port's own.
- **Push her at every way of the edge, from the land** (PR #25's review, 2026-11-08): the walk mesh's vertices on a tile's edge take the tile on their +X / +Y side, so where the water lies +X or +Y of the quay the walked ground drops 1.4 m in its last 1.5 m before the blocker and she slid down it; the pier push alone never saw it (the decks' own collision holds her up there). `884 port` traces every edge both sides and pushes her on each way (`harbour_edges`, `edge_push`).
- **Draw the harbour's drop behind the quay's face** (PR #26's review, 2026-11-08): on the drawn ground's regular grid the bed's drop was a 1 m ramp out of the water in front of the face (and under the piers' roots); moved to 5 cm in front of the line it was a cliff of stretched grass over the stone (gm8's pictures). The vertex on the rectangle's edge stands 10 cm back into the land and the sunk vertex next to it 5 cm back, under the wall: the stone shows (gm9). Only where a quay stands beyond the edge (`QuayAt`: the town's ground, where `HarbourBuild` puts the face): lifted on the section's border too it would have stood as a 1.5 m grass bank with no stone (the second review). Look at an edge from above, not only from the quay. The test tells a pier's edge (the trace hits its planks) from the quay's and pushes only on the quay's: the deck's collision holds her on a pier whatever the ground does.
- **The blockers are measured by pushing**: she walks a pier, is pushed across it 2.5 s each way, and must stay on its deck (2.55 m off its middle: the 3 m edge less her capsule).
- **A pier's way out** comes from the ship moored beside it (the longer axis of ship minus pier): the spot lines carry no yaw.

## Open to the sea (the list of 2026-11-11, `920 port`, `bPortWaterOpen`, `884 port11`)

- **The sea is lifted to the harbour, not the harbour lowered to the sea**: every town code assumes its ground at z 0, so the land, the sea floor and the sea round the port are lifted after the features (`PortLift`, added in `Height`, `BareHeight` and `Sample`); every target that eases toward a town's height near the port takes the lift off first (`T.H - PortLift`): the ground's in `Feature` and the roads' beds in `MakeRoads`. The roads' were left at `T.H` and a road stood 8 m over the ground 1 km out (`wild_seams.py` found it, a 6.5 m step).
- **A loaded town's hole in the wilds' ground must not stand over the land's own**: the chunks sink their ground under a loaded town from z 0 at its edge; at the harbour's mouth that was a 1.7 m ridge of land between the harbour and the sea (`Min(land, sink)` now), and the wilds' water there doubled the harbour's own at the same height (none inside a loaded town's square).
- **The harbour is swum** (2026-11-12): its walked floor 2.5 m under the quay with the harbour open (`HarbourFloorZ`, 140 cm of water), the ramps 8 m down to it, the wilds' bed out of the mouth 1.5 m under the sea at the section's edge so its swimming floor (145 cm under the face) meets the harbour's: change one, change the others.
- **A harbour's ramps go where nothing is moored**: half way between the piers (the ships lie 4.6 tiles off a pier, the gap is 22), not by the piers.
- **Screen an effect on the water it will play on, by day**: of nine water effects in the project only ArtemisTemple's single splash (at three times) showed on the harbour's water at noon; the MERIDIAN ripple at four times was invisible, and in the first test's picture a faint dark stain. The rings are a material of our own on a plane. In the editor a pack's effect showed nothing for its first 9.4 s (compiling): the generator asks for the water's effects at play's start.
- **A test that wades must wade away from the way out**: toward the ramp she walked up it and out of the water in a second, before the next ring was due (0 rings, a "failure" of the wake). It checks she stayed in the water while it counted.
- **Measure the world round a change with and without it** (`RDWildProbe -NoPortSea`): the 24 km square round the port had 161 seams without the open sea (the town's raised ground a cliff over the sea) and 1 with it; a seam test by ratio is unchanged by scaling the ground, so that one was there before.

## The fog

- **A density alone did nothing near**: the wilds' fog starts 250 m out (887's `WILD_FOG` start 25000 cm), so nine times its density left the whole town clear (the wall 80 m off sharp, gm1). `PortFogStart` draws the start in to 5 m as `PortFog` rises. The test reads the world's fog component, not the generator's number.
- **It eases in over seconds** as the town comes (`PortFog` 0.04 a call): read it after it settles (gm3 read it at 0.88 and failed).

## The sewer gate

- **Look at a piece where it stands**: the Sewer pack's barred outfall (`SM_Sewer_Bars_01a`) is pale concrete and read as a glowing white ring in the Sluice House under its light; dimming the light did not help (gm2). The round iron gate (`SM_Sewer_Tube_Gate_01a`) in Junkyard's rusted iron reads as a grating (gm5). The pack's gateway (`SM_Gateway_01`) is a plain metal door frame.
- **The pale disc before a dungeon's gate** is the walk-in mark the other towns' gates have; it is not the Sewer pack's mud (taken out, the disc stayed).

## The sewers

- **A kit's clean stone reads as a hall**: the Sewer pack's cream brick and pale concrete under the castle's torches looked like a lit hall (gd1). `897` makes damp copies of their instances (`Albedo tint` toward green-grey, `Roughness Strength` lower) as `894` made the soot stone.
- **A vault took its mesh's material, not its piece's** (`RDCeilings.cpp`): the damp concrete reached the floors and walls but not the vaults over them (gd2). A piece's `Material` comes first now; only rooms built by the dungeon's shell have vaults, so the towns are unchanged.
- **The saved start section keeps the castle's great-hall furniture** (throne, carpet, banners) whatever the theme: as The War Engine's.
- **The drowned**: none of the castle's 56 kinds comes from the sea. Underwater Odyssey's crew have every clip on their own skeletons; the Monsters Underwater Pack's fish-men are on the UE4 mannequin rig with only rifle locomotion: they play the Fantasy Pack's idle, walk, warrior swings, hits and deaths (`compat`, as The War Engine's robots). The deepman's shell is a part (`FRDMonsterDef::Parts`).

## The ships (the list of 2026-12-01, PR 9: `955 ships`, `RD/RDPort21.cpp`, `884 ships21`)

- **`AddPiece`'s last argument forces no collision**: true laid the hulls and gangplanks with none (she walked the gangplank into the water and through the holds); the mill's stair had the same slip in PR 6. Check what a piece is laid with, not only its mesh's collision.
- **A ship rides at its hold's floor**: the harbour's water is one sheet at the waterline and would show inside a hold below it; each ship is raised so its hold's floor is 10 cm over the water (moored empty, riding light).
- **A branch's untracked copies block its checkout**: a file made in the main tree before its branch committed it stops `git checkout` (quietly with `-q`); compare its hash with the branch's before removing it.

## The docks cluttered (the list of 2026-12-09, PR 6: `RD/RDClutter26Docks.cpp`, `clutter26_docks.json`, `884 docks26`)

- **A kind's radius is its longest piece, measured**: the packs' fishing fence (20.8 m), a row of mooring posts (16.2 m), the tarp and stacked planks were laid as small things at the quay's edge and stood across the piers' roots; the sweeps met them at every pier's first 3 m (n26g). Every dock kind's radius is half its longest piece's side in `kit26.json`, and those long pieces are left out.
- **A lane rule that asks a pile's point lets the pile spill**: piles chosen at the piers' sides lay over the piers' middles; the walks stopped on three and put her in the water on one (g26b). Each way (a pier's middle, a ramp's head, a gangplank's landing, a pier's root, the quay's way) is laid as a record with the way's half width plus 25 cm as its footprint, and the apart rule keeps every piece and pile off it.
- **A pile's records carry its zone**: recorded as plain ground, a dock's pile was asked the rules again without the dock's flag and refused by "a pier" (13 of 13 "rule bad").

## The docks solid (the list of 2026-12-11, PR 2: `RD/RDList27b.cpp`, `884 docks27`)

- **A box at its own height under 1 m is stepped over**: a 45 cm sack boxed at its own 46 cm was climbed: her step and the floor's tolerance took her over it (a27b). Every box reaches at least 1 m over the ground, a lying body's too; the test fails a box under 99 cm.
- **A hidden box is for her, not for the traces**: the boxes block the Pawn channel only. The ground probes, the decals' surface, F's reach and `884 port`'s ground traces go on Visibility and must not meet them.
- **Boxes over a layer laid over frames wait for it**: the docks' clutter is laid in slices; the boxes are taken away when it is laid again and made once its records have stood still 1.5 s. A box that would reach a way (a pier's middle, a doorway's way out, a ramp's head, a gangplank's landing) is left out and logged: two bodies on a gangplank's landing stay passable.

## Nothing hanging over the docks (the list of 2026-12-24, PR 2: `RD/RDList31a.cpp`, `884 float31`)

- **A settled pile is only as good as what simulated**: a mesh with complex collision as simple never falls, and the settle wrote it down where it was dropped. Ask each body whether it simulates, carry the others by a box, and name what rests on nothing.
- **A thing dropped from as high as it is tall spreads**: racks of 4 m dropped one over another fell 8 m and made the pile 4.6 m wide, past the width its rules allow. A tall thing stands; the rest goes at its foot.
- **Ask the water of a pile's whole circle**, not of its middle.

## The port's look (the list of 2026-12-24, PR 11: `984 port`, `blender_numpy/port31.py`, `884 port31look`)

- **A piece's draw is kept when the piece is not laid**: the grass left off the paved quay still makes its draws, so every other tuft and flower of the town stays where it was.
- **A material's inputs are all looked at when one is blended**: the paving was blended over the cobbles' colour, normal and roughness; their occlusion came
  through. The sun hides an occlusion, the sky's light is all of it: every paved square was cobbles again at midnight, and only the package's midnight
  pictures showed it. List the inputs a copied material still takes from its source, and picture a ground at noon and at midnight.
- **A thing made for one ground is looked at on the new one**: list 24's gutter, a channel among cobbles, was a row of bare grey slabs on the paving.
- **A paved band is laid by rows that overlap by 60 cm**: rectangles laid edge to edge each fade over their own edge and show a seam.

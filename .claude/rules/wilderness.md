---
paths:
  - "claude_ue5/Source/claude_ue5/RD/RDWild*"
  - "claude_ue5/Source/claude_ue5/RD/RDSave*"
  - "pipeline/unreal/887_*"
  - "pipeline/unreal/888_*"
  - "pipeline/blender_numpy/wild_*.py"
  - "claude_ue5/SourceArt/wilderness/**"
  - "claude_ue5/Source/claude_ue5/RD/RDSky*"
  - "pipeline/unreal/890_*"
---

# The wilderness (`887`, `888`, `RD/RDWild*.cpp`, `RD/RDSave.cpp`, `docs/wilderness.txt`, `docs/levels/wilderness.md`)

A continent of 150 x 150 km round Brokenspire (300 x 300 km until the list of 2026-11-16), on the `brokenspire` level (the generator's `bWild`), made from one seed as she comes to it: `FRDWildWorld` (`RDWildWorld.cpp`) is pure functions of the seed, called from worker threads; the chunks (`RDWildChunk.cpp`, `RDWildGame.cpp`), the towns (`RDWildTown.cpp`), the places (`RDWildPlaces.cpp`), the map (`RDWildMap.cpp`, `RDWildHUD.cpp`) and the save (`RDSave.cpp`) use it.

## Building it

- **The procedural mesh keeps its UVs at half precision** (`FStaticMeshVertexBuffer` on PC): the ground's detail coordinates counted from the continent's corner (up to 75000 repeats) came out as one texel everywhere, a flat colour. The ground, water and lava materials take their coordinates from the world position (full precision in the shader). Its vertex colours are stored linear (`CreateMeshSection_LinearColor`'s `bSRGBConversion` defaults to false).
- **A detail texture's brightness is measured against its own average** (its coarsest mip, `TMVM_MIP_LEVEL`): a constant for the average clamped every pixel to the floor (no detail at all).
- **FrozenNorseEnvironment's masters do not compile here** (`MatLayerBlend_Simple: arithmetic between float3 and float4`, its cliffs, ice and runestones): its meshes drew the default material. `887 fixmats` gives them materials of our own from each broken instance's textures; the runestones' instance has none (Relics' rune stones stand in). Probe a pack's meshes' base materials for 0 pixel instructions before using them.
- **No pack has an aspen, a birch or an acacia**: `blender_numpy/wild_trees.py` builds them (trunk and branches as tubes, leaf cards with a painted spray), `887 trees` imports them.
- **A plant's size comes from its mesh's bounds** (the table gives a height in metres): the packs' meshes are of every scale.
- **The level's kill height came from the castle's**: the marshes lie 45 m and the sea floor 117 m below Brokenspire's ground, and a pawn below the kill height is destroyed (her too: the wilderness's tick then waited for a pawn for ever, and the test went on "passing"). `887 level` sets it at -50 km.
- **The town's height fog thickened sharply below its own height**: the coasts and valleys came out washed out. The wilderness's fog is nearly even with height, from 250 m on. The pale look that stayed was the morning light (08:00, a low sun, the sky light's blue): the base colour buffer (`r.BufferVisualizationTarget BaseColor`, `ShowFlag.VisualizeBuffer 1`) showed the ground's own colours right. Look at the albedo before changing a material for a lighting problem.
- **Every town's ground is at Brokenspire's height above the sea** (the game's z 0), each town's region eased to it over 1.7 km: the town code needs no height of its own. The flattening does not lift the sea or a beach beyond a town's core (it raised Graymourne's coast 3.5 km out to sea).

## The world's model

- **Look at the whole of it before the chunks**: `WildDebugMap` writes the continent from above; the first pictures showed flat blobs (the regions' colours alone): relief over every region but the flattest and colours varied at three scales made it read.
- **A factor meant for forests took every tree of the open biomes**: a tree's chance was multiplied by the sample's canopy over its biome's, and the 14 open biomes whose tables list a few trees (the savannah's acacias, the plains', the marshes' dead beeches) have canopy 0: none stood anywhere, while the test's count of all plants passed on their bushes and rocks. The factor applies to forest biomes only, and the look step counts trees (a chunk's `Trees`) for every biome whose table has them. Count each kind a table promises, not a total.
- **A lookup at every sample costs**: the ponds of the nine 4 km cells round each sample, each testing its rim, made a chunk take a second; all ponds are made at Init and hashed like the lakes (50-120 ms a chunk now).
- **A river traced downhill stops in the first hollow** (one river of 60): it cuts through rises of up to 45 m (its surface still only falls) and leans toward the coast. **An element added from its own array** (`R.W.Add(R.W.Last())`) can be read after the array moved: copy it first (it crashed the world's making).
- **A town on the coast is placed by walking out to the sea**, then a few hundred metres back; a loop that walked it inland "until the land was solid" put Graymourne 2.6 km from the sea.

## Playing it

- **The chunks' collision cooks on worker threads**: a chunk she is put on is made with its collision cooked at once (`WildPutHer`, `bSyncCollision`).
- **A steep slope slides her down as a fall**: put on a volcano's upper flank she slid 465 m and died. The test puts her only where the ground is walkable; out there a death brings her back in the square of the nearest town she has found (`WildRespawnAt`, loaded at once).
- **A town loaded as she comes must not put her in its square** (`AfterTownBuilt` sets `bTownPlaced` false; `FinishWildTownLoad` sets it back).
- **The town code assumes section (0, 0) at the world's origin**: a town elsewhere moves the grid (`GridOrigin`: `WorldToTile`, `TileCenter`, `SpawnSection`); everything else goes through the section's own location.
- **The wilderness's monsters have no tile grid** (`ARDMonster::bOpenGround`): they live in a section of no tiles (`WildSection`, not in `Sections`) that `GetMonsters` adds.

## PR #16's review (2026-11-03)

- **Two id ranges must not meet**: a place's id packs its cell (`x << 14`), and the 75 cells across reach 1,228,800: the towns' ids started at 1,000,000, so the northern places were taken for towns (no travel there, not on the map) and one cell's were exactly towns 0 to 7. The towns' are `FRDWildWorld::TownIdBase` (2^30) now; the world step checks the northern ids.
- **A load's flags must be read where the save was made**: a castle save set the town's "put her back" flag, which nothing in the castle reads; back in the wilds it moved her to the castle's coordinates. The save says whether it was made in a town (`bInTown`).
- **A level that always comes back as Brokenspire must leave Brokenspire's state in the game instance**: the castle from another town's circle carried that town's looted chests and dead guards back as Brokenspire's (`EnterCastle` swaps them as the save does).
- **A leash that drops the foe must also stop the notice**: past its leash a monster took her and dropped her each tick, frozen at the edge. It walks home and notices her again within 0.8 of the leash.
- **Made again from the seed means made again in full**: a lair's monsters came back every time its chunk was made again (gold, counters). Kills are kept (`WildKilled`: place id x 16 + n, saved), their draws still made so the others keep their places.
- **A cache keyed by the view is rebuilt as the view moves**: the fog was made for the view's middle and scale, so every frame of a drag made it again (65k texels of noise). It covers twice the view and is kept while the view stays in it.
- **A menu's cursor by index breaks when lines are added**: Back from Options put the cursor on 1, now Save the game (Enter then overwrote her save). `BackToMainMenu` finds the line that opened the page; the castle's test finds Options by its line.
- The hero menu read both saves every 2 s (`Latest` and `Info`): each slot's head is read once per change of its file's time. A load of an empty or unreadable slot says so and keeps the menu open. A town's square, not a circle round its middle, says whether a save was made in it.

## The test (`888`)

- Steps that move her far leave the town unloaded: a step that needs a town loads it first.
- A step whose pawn is gone keeps "passing" on what it no longer measures: the look step checks her pawn and the chunks round her at every visit.
- **The whole test in one play session ran the machine short of memory** (the editor's committed memory 32 to 34 GB; two background runs were killed). Trimming after drops held eight long teleports flat at about 30.3 GB, but the 28 template visits still ran out: run the test in batches with the editor restarted between them (`world`; `look=<seven templates>` four times; `stream,towns,gate,map`; `places,travel,save`). Don't restart a run that was killed for memory without asking.
- **A walk that measures memory must walk** (the packaged game's `wild` run, 2026-11-14): started in Vel Morrath's streets, a heading turned 75 degrees whenever held up went 0.16 km in 20 minutes (181 turns), and the memory line read flat for a pawn standing still. It starts on dry ground 3 km out of the town (the map's teleport), is stepped 200 m on after 15 s of getting nowhere, and fails under 1 km walked (4.17 km). Its start is read after a garbage collection (the town let go was still held: 800 MB of growth hidden), and the commit is held to the limit beside the working set.
- **A step round an obstacle that is not swept walks through what a player cannot** (the same run): the gate stage's 2 m nudges put her through Brokenspire's lowered portcullis, and the stage passed as "out of the gate" three times. Swept, she stood at it 180 s: a test raises the portcullis by its lever as `888 gate` does. **F takes the nearest thing**: at the lever a guard took it ("bark"); the test reads the prompt (`DescribeNearest`) and presses F only when it names the lever, stepping nearer and waiting.
- **A memory walk that dies measures a town** (the package of 2026-11-16): the roaming ambushers killed the self-test's Warrior (it walks, it never fights), the respawn built Vel Morrath, and the walk's commit rose 1.1 GB in one step. A heal after the blows does not save her from a burst (PR #75's review): the walk is quiet (the generator's `AggroDistance` and `LoseDistance` 0 from her put 3 km out to its end, put back after), and a death ends it as a failure with a `death|` line (the HUD's lines by their time, the combat's own `DamageTaken`): a failure that names no cause is not read. **Quiet covers the weather too** (builds\list20, 2026-12-01): a mountain storm's lightning struck the walking Warrior three times (49 each) and she died 503 s in; while the walk is quiet (`WildTest.AggroWas` set) lightning spares her. **And the climate** (builds\list21, 2026-12-02): walked into the mountains, "The cold bites" every 15 s killed her 936 s in; the climate meter's bite (`StepClimateMeter15`: the cold's and the heat's) waits while the walk is quiet. A new harm to her is one more thing the walk's quiet must cover.
- What is built but not yet tested, and the known limits, are in `TODO.md`: keep it current when a step is added or a limit removed.

## The list of 2026-11-04 (`890`, `RD/RDSky.cpp`, `RD/RDWildLife.cpp`, `docs/improvements7.txt`)

- **The fog covered the sky**: the height fog's own colour hid the clouds and stars at every hour; `FogSkyCutoff` (6 km) leaves the sky to the sky.
- **Screen a pack's effect before using it by name**: Wildlands' wind effect drew huge green blobs and the rain effect showed nothing: the rain and snow are our own drops (instanced planes round the camera with `M_RD_Drops`). The first stars (a fine tiling) read as snow: they are tiled coarser and come out only after dusk.
- **A filter written as "the same" drops one side**: the swarms' town check was `bInTown != Biomes.Contains("town")`, so out in the wilds every swarm that also lives in towns (the fireflies) was dropped and the night had none. In a town only the town's swarms; outside, all.
- **The towns' level ground reaches 1.15 km**: a relief measured on a region's nearest cell to Brokenspire measured the town's flattening; the test's lines are moved 1.4 km clear of every town.
- **The roads doubled back**: the path finder starts from the 1 km grid's node nearest the gate (the town's middle), so a road left the gate and ran back along the wall; from the gate none was seen ahead. Each road now runs 600 m straight out of its town before joining the grid. Measure a road where it leaves (rings round the gate), not along the line from the square through the gate.
- **A pilot moved far drops the town**: 17 km out the home section is gone (`GetSection(0, 0)` is null), and a pilot that required it stopped without a word. Read what the town gives before moving her.

## The chunks made in steps, the captain's quests (2026-11-07: `RD/RDWildGame.cpp`'s `StepWildBuild`, `RD/RDWildQuest.cpp`, `893`)

- **A maximum that mixes two paths names neither**: `WildBuildMsMax` (the record's `build_ms_max`, 45 to 72 ms) took the chunks she is put on (made at once, their collision cooked on the game thread) with the streamed ones; TODO called it the stutter of walking. Streamed chunks took 12 to 16 ms in one go. The making's measures now count streamed chunks only (`GetWildBuildStats`).
- **A frame's cost is not the function's**: split into steps, the game thread's making fell to 9.3 ms a frame at most (6 ms the longest step), yet frames with making stayed 12 to 16 ms longer than those without, both ways. Stat unit's threads per frame (`GGameThreadTime`, `GRenderThreadTime`, `GRHIThreadTime`, `RHIGetGPUFrameCycles`; RHI is in the module's dependencies for it) put it in the render thread and the GPU: the new ground drawn. Read the threads before splitting code further.
- **Count long frames against their base rate**: most frames over 50 ms in the flight had no chunk work in them (the editor's own, the GPU near its 12 GB); a count of long frames went 63 -> 14 in one run and 60 -> 50 in the next. Compare frames with and without the thing measured, in the same run, at both tick lags (the test's tick is Slate's; the frame's drawing comes after it).
- **Run a memory check first in a fresh editor**: `stream` after `build7`'s flights held 1.6 GB more at its end than at its start (failed); alone after a restart, 191 MB less.
- **A chunk being made is not whole**: it is in `WildChunks` from its first step (so it is not asked again) with `bMaking` set; its grass waits (`SetWildNear` passes it by), the state's "in flight" counts it, and one she is put on while it is made is made again at once (`WildPutHer`). The ground's collision is a hidden mesh of its own (`GroundCollision`, BlockAll), made the step after the drawn ground.
- **A quest's place is the world's, not the town's**: the den and the tower follow the roads out of Brokenspire's gate, which differs every game: a quest's hint names the road, never a compass way (the first hint's "the road north" was west in the test's game). Their ids are `FRDWildWorld::QuestIdBase` (2^29) + index, between the places' and the towns'.
- **A quest done in the world is read from the world**: the den's pack from the kills kept (`WildKilled`, its id x 16 + 0..3), not a counter taken when the quest was accepted (killed first, it could never have finished).

## The list of 2026-11-07 (`898`, `RD/RDWild8.cpp`, `docs/improvements8.txt`)

- **Measure what she stands on, not only the ground's mesh**: the walked ground was the drawn ground's own mesh, yet she ran 2 m over the farms round Brokenspire. The character's floor (`current_floor`'s hit component) named `BS_FarGround`, `881`'s plane, which `887` had hidden with its collision set off from Python: the collision call did not keep in the saved level. A plane no longer wanted is taken out, not hidden.
- **The height fog's cutoff draws an edge on the clouds**: clouds nearer than the cutoff are fogged, farther ones not; with the clouds 1.6 km up and the cutoff at 6 km the edge ran round the sky at 15 degrees (a white disc overhead, sharpest in rain). Stronger fall-off with height (up to 0.2) left it in rain. The cutoff is past every cloud (1000 km): the sky's own pixels are still clear. Judge it on pictures of the horizon, not straight up: the camera looking up is under her (hide her body and the HUD).
- **The engine's sky texture does not tile** (`T_Sky_Clouds_M`): laid flat from the view's way it showed its seams as straight lines to the horizon. A dome's own mapping pinches at the top: thin the layer out there.
- **A bolt flies at her hand's height**: it passed over a wolf's back (hares and squirrels are lower). With no monster to fly at it flies at the nearest animal ahead of her.
- **A body lying holds a place it should not**: the animals' cap counted the dead, and no deer came back. Count the living.
- **A frame rate read just after arriving is the making's**: the farms read 5.5 a second at first and 38 settled (39 to 42 with the crops hidden). Compare the thing on and off in the same place, after the chunks are made.
- **A fringe round everything against the sky is the clouds' render target** (2026-11-08b): traced at a quarter of the view and put back at half (`r.VolumetricRenderTarget.Mode 0`), the clouds bled the sky's colour 2 to 4 px round every roof (blue under a blue sky, grey and shimmering under an overcast one). Compare one setting at a time in pictures of the same view: anti-aliasing off kept it, mode 2 and 1 cured it; mode 2 cannot meet opaque ground (the wilds' peaks reach into the cloud layer), so mode 1, set with the clouds (`BeginSky7`). Measure the fringe in the pictures (bluish pixels within 4 px of a dark edge, per edge pixel: 6 to 13 before, under 1 after).
- **A mix that keeps the heaviest few must fade the rest out, not drop them** (the user's sheer wall, 2026-11-08): `Blend` kept four regions at their whole weight and dropped any under 0.03, so a mountain region came in at 2 to 9 % at once and the ground stepped up to 125 m between two samples, in walls 22 and 32 km long round Brokenspire. Weigh each by how much it is over the cut (the fifth's weight). The same for any feature that holds the ground and stops at a radius (a lake's bank cut off at 120 m, a road's bed eased over 9 m whatever its height): ease it out. `888 ground7`'s lines (300 m in six regions, 1.4 km clear of the towns) had never crossed one.
- **Measure the ground without the game** when play cannot run (GPU memory): `-run=RDWildProbe -nullrhi` makes the world from a seed and writes its grid; `blender_numpy/wild_seams.py` finds the seams (a step over 6 m and 4 times its neighbours'; a steep face rises over many samples alike). The seed of a player's world is the save's `WildSeed` (`URDGameInstance`, serialized in the save's `Game` bytes as an IntProperty), her place its `At`.
- **GPU memory climbs with every play session** (6 GB fresh, 10.5 to 11.4 after four or five): a play at 1 frame a second, a castle test's pose measured late, and two out-of-memory crashes at play's start. Restart the editor every few sessions and before a final run.
## The medieval farms (2026-11-08b, phase 2: `RDWildWorld.cpp` `FarmAt` / `FarmsteadsIn`, `RD/RDWildFarm.cpp`, `899 farms`)

- **Look at a layout from above before walking it**: `RDWildProbe` writes the drawn ground's colour (`col.bin`) and the farms' kind and crop; a first picture showed crofts of every crop over a whole 420 m field (confetti) and yards with no farmstead in them. Count what should match (yards against farmsteads: 24 of 29, the others on a slope or a road).
- **What she walks on and what is drawn must be one function**: the ridges are added in `Sample` and in `Height` from the same `FarmAt` under the same conditions; `-Heights` writes their difference (0.000 m over a 5 km square).
- **A pieces' height can be a mesh's wrong part**: the docks' well is a 1.6 m ring with no roof, and "well: 3.5" made it 6.7 m across in every village. Measure a piece's bounds before giving it a height; one mesh shared by two kinds keeps one scale (`WildPieceScale` is by mesh name).
- **A body by its def's name, not its scale**: a townswoman's def is 0.93 (the first farm's "child" pool took her, its farmwife was a man). Women are named "Townswoman", children have their own role (`Child`).
- **A mesh's origin is not its foot or its middle**: the Lake Village fence's origin is its middle (half of it under the ground); farm pieces are put by their box's middle and bottom.
- **PR #30's review (2026-11-08)**: a place that spreads (a farmstead 40 m round) is checked over its whole ground (rings of samples), not at its point, and against the other places' points; a ridge in what she walks on is measured against the same ground with no farm (`BareHeight`), not against a line through the land (the land's own swell passed the first test); an animal that walks reads a height grid taken once over its pen, not the world's height each frame; something that lays 30 pieces and 14 actors waits its turn, one a frame (`WildFarmQueue`).

## Something every 40 seconds (2026-11-08b, phase 7: `FRDWildWorld::PoisIn`, `RD/RDWildPoi.cpp`, `912`, `888 poi7`)

- **Count what a run meets, not what a rule allows**: a 160 m grid at 80 % gave a median gap of 77 s along the lines, and near Brokenspire nothing at all (every farm ground refused, `FarmKind != 0`). Measure along lines of the world's model per region before playing: the mountains' slopes and the farms took most of it. Refuse only the fields and the yards, try a few spots in a cell, allow a slope.
- **A world's spacing alone leaves gaps** (exponential-like: the 90th percentile twice the median): the 40 s is kept in play by the director, which meets her when 25 s pass with nothing near.
- **An event log said once per change reads long gaps**: "near" said only when what was near changed made a 49.5 s gap of a run that was never 30 s without something. Say it again every 3 s while it lasts.
- **PR #36's review (2026-11-09)**: an id's bits must hold the grid's whole span (11 bits a 120 m cell left a third of the continent empty: 2500 cells across), and a test must reach every part (its lines lay near Brokenspire); a check near a cell's edge takes the next cell's places too; what a director makes it takes away (its satchels); "something near" is something to do (an emptied spot, a cleared nest stopped the director); a pile of found things is not a harvest ("take the bread"); one helper per rule (the pieces' laying, the things' rolls, the tier's kinds).
- **A memory reading of one run is not a measure**: `stream` read +1078 MB, then +119 MB in the same build (and +666, -191, +1638 before). Read it twice before blaming a change.

## The list of 2026-11-10's first phase

- **The encounter director sends nothing while anything is near her** (a point of interest, an animal, a monster within 45 m): on the plains something nearly always is, and a test waited 40 s for an ambush in vain. `ForceWildEncounter(<kind>)` sends one now.
- **An ambush hunts** (`ARDMonster::bHunting`, a minute): from beyond its noticing distance and past its leash; it comes at its kind's own chase speed (a slow one at 1.5 m/s).
- **A box that stops her must not be set on her**: the horse called or left where no spot beside her was found stood on her; its box waits until she is 2 m clear.
- **A speed's run-up**: at 5.5 times her speed the gallop needs a couple of seconds to reach it; measured over a whole 4 s run it read 5.04. Measure after it is up to speed.

## The list of 2026-11-10's sixth phase (`916`, `RD/RDWild10.cpp`, `888 houses10,tower10,farms10,travellers10`)

- **A pack's house scaled to its height shrinks its doors**: the village houses stand 13.6 m in their own units; laid at 9 m their 2.3 m doors would be 1.5 m. Enterable, they are laid at 0.8 (1.85 m doors) and the village's ring widened for them.
- **Python takes an `In` off a struct's names** (`InMin`, `InMax` are `min`, `max`), and **a bool and an array of one name are one Python name** (`bWildHouses` and `WildHouses` both `wild_houses`: the bool is `bWildHouseInsides`).
- **interactive.json holds Blender's y** for the hinges and the leaves' ways (the dungeon rules' note): a leaf's way goes into its width's sign.
- **A door that swings out at her shuts her out**: opened from 1.1 m, the leaf (1.5 m) swung into her place; it swings away from whoever opens it.
- **A mesh with no simple collision under the default trace flag is walked through**: the Lake Village barn and farmhouse (CTF_USE_DEFAULT, 0 simple shapes). Their mesh is their collision now.
- **A road a few metres wide is missed by samples 100 m apart**: a test that needs a road starts from a place that is beside one by design (the den).
- **A camp beside the road lay in a bean field**: a thing put off a road looks at its ground (field, water) first.
- **Picture a kit's pieces before trusting their letters**: the tower quarters' doorway is B (882's note put it at D, a small window); the wild tower's "doorway" was a window and she walked through its wall between the hidden colliders, while the test passed. A test that walks through a doorway must also look at it.
- **A floor on the highest ground under a ring stands over its doorway's sill on a slope**: the tower stands on that ground, a stone footing down to the lowest, steps from its doorway.
- **PR #43's review (2026-11-10)**: what replaces a mesh's collision must cover the whole of it (the third storey's kept walls had none); a prop that holds a light hands the light over to whatever takes its place (`SetProp` ends the lantern); a nearer door wins over a person; the draws of one call keep their order when split (MSVC: right to left); a search over a world's cells is kept for the cell she is in.

## The farmsteads' designs (the list of 2026-11-11's fourth phase: `RD/RDWildFarm11.cpp`, `919`, `blender_numpy/farm_designs.py`, `888 farms11`)

- **A layout made as data is checked before it is built**: `farm_designs.py` refuses a design whose footprints come within 2 m, that leaves the yard's 31 m, or that blocks a door's 4 m; look at its contact sheet from above (a scratch picture of the 60) before the stage.
- **A wild container is a chunk door with `bBox`**: its find, prompt, F and tick are the doors' (`WildDoorNear` passes an opened one by, the houses' `door|` lines leave them out). Its key goes into `WildKilled` (saved) above every other range: `(1 << 40)` + farm id x 64 + n for a farm's, `(2 << 40)` for a house's; the kills are place x 16 + n, the points' negative.
- **Build a test's thing so it can be taken away**: a farm built by `SpawnFarmDesignAt` keeps every component it made and its ranges of the chunk's doors, houses and clears (`FRDWildFarmRec::Comps`, `Door0`..`Clear1`); `RemoveWildFarm` takes them out, so all 60 designs are measured in one play without piling up.
- **A small room's middle must stay free**: the test walks her to a building's middle; a coop's hay and its hens stood her 44 cm up. A low box an animal carries is never stepped up on (`CanCharacterStepUpOn`).
- **A prop scaled for the yard is too big indoors**: the cart filled a barn.
- **A picture from a raised point is a fall**: falls hurt (886); put her on the ground for a view and step back far enough (42 m for a yard).
- **PR #49's review (2026-11-12)**: a thing of many pieces made in one frame is instances, one component a mesh, material, collision and visibility (`WildFarmInstance`), not a component a piece; a rule kept in two places says the same (the door's place across its wall in `farm_designs.py`'s `door_y` and `RDWF11DoorY`; the containers' hinge sign `RDContainerSign`, the dungeon's too); keys counted per thing made, never by a part's index times a slot count; a part turned its own way records its turn for whatever reads it back (the animals' pens); one rule's old copy goes when the new one covers it (the fixed layout is the default design); taking a range out of a shared list moves the ranges after it.

## The meadows, the leaves and the director's new kinds (the list of 2026-11-11's fifth phase: `920`, `RD/RDWild11.cpp`, `888 meadows11,events11`)

- **A struct read out of a list from Python is a copy**: `890`'s wind set the swaying materials on copies of the biomes' foliage and wrote nothing back; for nine days no grass in the wilds swayed, and nothing measured it. Write the element back into its list and the list back into its owner (`fol[i] = F`, `bios[i] = B`), then read the result from the level (the test reads the grass instances' material).
- **A pattern's strength is a spread, not a count**: 43 trees round a spot with 95 % of cells bare "had groves" by eye, but the counts per cell were spread 1.4 times a random one's (barely clustered): density raised to 120 a hectare, 3.1.
- **Measure a debris mesh before naming it**: a "branch" 6 m standing, "logs" that were stacks, branch cards 2 cm thick flat on the ground.
- **Screen an effect against the base**: the base leaves (`WildLeavesFx` already on) showed in every candidate's picture; `SetWildLeavesFx` swaps the one system for the screening. Of six leaf systems only one read as leaves blowing at play's distance (the first choice was a few dark specks): look at the full-size crops, not a contact sheet.
- **A test's log read by count misses lines**: the encounter lines are kept to 400; take the lines newer than the step's start by their time.
- **A pile in reach takes F before a person**: a test that speaks to someone where an earlier event left things takes them up first (`events11`'s refugee).
- **The port's coast** is in `graymourne.md`'s rules (the sea lifted to the harbour, every target that eases to a town's height less the lift).

## Swimming (the user's of 2026-11-12: `RD/RDSwim.cpp`, `921`, `887 materials`, `884 swim12`)

- **Read a claimed rule in the geometry before keeping it**: the "invisible wall that keeps her out of the deep sea" was a flat sheet 3 m over the water past 8 m deep; nothing stopped her there (she would have walked off the floor's edge to the sea bed). The swimming floor follows each corner's depth (to 145 cm under the face), so there is no step between wading and swimming either.
- **A body held under an opaque face is gone**: by her pelvis 22 cm down, a flat swim loop's whole body lay under the water (the first pictures showed only the wake); by her head over the face, some rigs' flat bodies lay on top of it. Swimming along, by the pelvis just under (6 cm); treading, by the head over (18 cm). Ease the mesh slowly: chasing each stroke's bob moved the body against it. Read the medians over the strokes, not one moment.
- **Python names drop "Kismet"**: `UKismetMaterialLibrary` is `unreal.MaterialLibrary` (as `KismetSystemLibrary` is `SystemLibrary`); the step stopped half way on `unreal.KismetMaterialLibrary`.
- **A batch retarget takes the registry's records** (`eal.find_asset_data(path)`), not loaded clips: "Cannot nativize 'AnimSequence' as 'AssetData'".
- **Measure a sound against its own moments, the game's others silent, its set on and off**: the town's own bed (people, fires, wind) sat at -27 dB, and bursts round -23 dB came from no sound set (they stayed with every set at 0), so a whole recording's level showed a splash as +0.3 dB. A recording's loudest 30 % of tenth-second windows, the set on against off, showed it (+12.5 dB); a before / after window round each event fails for strokes 0.75 s apart (each "before" is the last stroke's sound). Wait until the recording can be opened: it was still being written after the stop.
- **A long session runs the machine short of memory for brokenspire's play**: a test was stopped with 1.2 GB of 32 free (the editor 20.7 GB, its map's load 115 s). Restart the editor before the swim test, and after a stage that loads brokenspire.

## The big map and the mouse (the list of 2026-11-12's first phase: `RD/RDList12.cpp`, `RDWildHUD.cpp`, `888 list12`)

- **An overlay cannot hide what is under it on a see-through backdrop**: a cut in the backdrop's colour drawn over the map past the scroll's torn edge stood as a black square round the scroll (the backdrop lets the world show through). Draw the map only where it may show: inside the scroll, at insets measured on the edge's picture (`bs_scroll.py` prints them). Measure it with two pictures of one screen, the map moved between them: past the edge nothing may change.
- **The pointer is not up by itself**: the map's drag and wheel code was there, but the game's own input mode keeps the mouse captured and hidden. Raise it while the map wants it (`WantsMapPointer`) and again if a menu put it down; the combat code reads the mouse buttons as raw keys, so an input context consuming them does not stop a strike: gate the combat input itself.
- **A click is a press let go near where it began**: a drag moves the map; the click acts on the press's point.
- **A teleport puts her where she can stand**: (PR #54's review) the wilds' ground dry and not too steep (the nearest such within 200 m), a town's or a dungeon's floor where her capsule fits, within 2.5 m of her own height (traced down floor after floor: the first hit was taken for the floor unless 4 m over her, and a vault's top put her on the dungeon's roof).
- **The real mouse over the play window pulls the game's pointer**: a Slate press became a drag when the pointer jumped to the resting real mouse (the same spot every time in `RDMAPPOINTER`'s log); a retry at the same pixel then hit a map the drag had moved (8 km off). Test a click's outcome by calling it at its screen point; test the pointer's path through Slate, and say when it was spoiled.
- **Only `save_*` slots are listed** (`URDSaveGame::AllSlots`, with `save` and `autosave`): a test's save under another slot name is written but never shown.

## The twenty ruins (the list of 2026-11-12's third phase: `RD/RDWildRuin12.cpp`, `924 ruins`, `888 ruins12`)

- **Lay a pack's piece by its box, not its origin**: the packs' origins are anywhere (a pillar's 1.4 m under it, a dome's 15 m to one side). Its box's middle goes on the point, its lowest corner on the lowest ground under its corners; the test reads every piece's bottom against the ground under it.
- **Survey the meshes in pictures before choosing them**: a contact sheet of every candidate from one camera (`show_only_actor_components`: `show_only_actors` cannot be set from Python) named them better than their file names; the mossy "mound" read as a green blob and was changed for a sand pile, the barrow for a stone cairn.
- **A part whose piece nothing matches lays nothing, silently**: `924` asserts every part's prefix is in the places' table before it saves.
- **No place is laid on water, nor near it**: of 340 ruins round Brokenspire none had water within 30 m, nor within 80. A kind that wants water looks within 300 m and moves its middle 12 m into it; its chest is laid on the shore (`land=1`: the first chest lay under the water 18 m out).
- **Picture a set piece from its front**: the rock-cut temple was pictured from behind its rock. A ruin's front is its place's yaw; the test stands her 45 m out along it (at 32 m the castle's keep stood round the camera), and aims the camera at its middle (a fixed pitch looked into the hill below the amphitheatre).
- **A message given within 30 m is never seen from where the picture is taken**: the test's first version read the HUD's line where she stood for the picture (empty every time, and its record said nothing). It moves her to 20 m and checks the line names the kind.
- **Two messages for one arrival hide each other**: the place's "Discovered: <name>" and the ruin's own line fired as she came, and the HUD kept whichever came later (the industrial ruins' line was lost in one run of two). The discovery of a ruin says its kind in the same line (`RDWildTown.cpp`). The HUD keeps only its latest line, so a test keeps every line shown while it waits (`watching`): put on a dune she fell 9 m, and the fall's line came after the ruin's.
- **A test's spot must be gentle as well as dry**: put on the canyons' terraces 45 m from the sand-buried city she fell 12 m and died, and its picture was the death screen while the step passed. Look at every picture, not only the record.
- **A pack's solid mesh can have no simple collision** (the damaged stone wall, the broken wall part, the cave, the boulders): under the default trace flag she walks through it. `924` gives each such ruin mesh its own shape as its collision (the plants are laid without), and the test fails on any piece laid to collide that stops nothing.
- **PR #56's review (2026-11-13)**: two scans for one thing must be one (the kind's water scan and the middle's were on different grids: a stream the kind found the middle could miss, and the submerged town would have stood on dry land): a place's kind, middle and shore are worked out once (`WildRuinPickOf`), the shore walked back to ground with no water at all. A sink given with a height is the laid piece's centimetres (scaled by each mesh's own size, one part's pillars sank 75 to 300 cm). Guards drawn round a point inside a keep are moved off the pieces after the draws. A ruin moved into the water is told where it stands, not at the place 300 m off. A test reads the guards that stand, not the table's number, and every piece's bottom against its part's lift.
- **Run a twenty-kind visit in two batches of ten**, the editor restarted between: one batch was stopped for the machine's memory while the session waited.

## The lairs hidden (the list of 2026-11-12's fourth phase: `RD/RDWildLair12.cpp`, `924 lairs`, `888 lairs12`)

- **A power of a sine is NaN at its end**: the earth bank's profile `Pow(Sin(PI * T), 1.4)` at its outer foot took sin(pi), a hair under 0 in floats: one NaN vertex made the bank's bounds NaN, the renderer never drew it (an ensure in the log), while its collision stood and the sight test said 81 % hidden. Clamp before a fractional power; a mesh made from numbers is checked for NaN before it is made; look at the picture as well as the measure.
- **How hidden is measured by sight lines against the cover's own pieces, with their complex collision** (`WildLairSight`): a beech's collision is its trunk (simple as complex), so the first groves hid a third of the lines through their bare trunks; rings of thick bushes (query only: seen, walked through) did it.
- **PR #57's review (2026-11-13)**: an arc is centred on its `a` (0 by default), so a ring of arcs opened behind its exit: every cover opens at its frame's 0 degrees, its arcs centred on 180, and the test woke the monsters from in front of the opening and from its side and reads one past the walls' reach, not "3 m nearer" (they had stalled 6.5 m out against a ruin's wall and passed). A cover keeps a monster to its opening inside its walls' reach (`CoverOutR`), not its own circle, and the way round the cover outside it (`CoverRound`) both going out to her and coming home. A home that moves (a hunt's end) drops the cover. A plant laid to be seen through ignores every channel (her bolts trace the visibility channel and burst on a bush); the sight test traces the piece itself, which takes no channel. A pack's mesh the wilds grow as instanced rocks is never changed in place (per-triangle collision across whole regions): the ruins and lairs lay solid copies (`/Game/RandomDungeon/Wild/Solid`), and `924` put back the five it had changed. One pick by biome (`PickWildKind`) and one nearest search (`FindNearestWildPlace`, past the first ring that holds one until nothing nearer can be left) for the ruins and the lairs.
- **Keep a stream's draws in their order when a statement is split**: the monsters' `A, D, Yaw` in one declaration are drawn in that order; split into two lines as `A, Yaw` then `D`, every place's monsters would have moved.

## The structures and their quests (the list of 2026-11-12's fifth phase: `RD/RDWildSite12.cpp`, `RD/RDWildQuest12.cpp`, `924 sites,quests`, `888 sites12,quests12`)

- **A kind that needs water looks for it beyond its own cell**: by the places' 30 m and 80 m checks a site's spot is never by water; the river crossing, the weir and the lake island were missing within 150 km until the search went out on 16 rays to 600 m, then along the rivers' and lakes' own lines to 1.25 km. A site then moved to its shore can leave its cell: a chunk asks the cells round its own (one ring), and the cells' sites are kept (`FSiteCache`), or a bridge discovered was never laid.
- **A pack's "build" mesh can be one part**: the fantasy elephant's `_Build_` mesh is its war platform alone, and laid as the beast it walked its round as a platform in the air. The body is the plain mesh, the platform a second component on it by `SetLeaderPoseComponent`.
- **Which way a creature faces is measured by its head**: the elephant's head is along its mesh's +Y; turned by the round's tangent it walked sideways while "moving" passed. The test reads the head bone's place against its way (3 degrees off now).
- **A point of (0, 0) is a place**: Brokenspire's site is the world's origin, so a quest's town goal is (0, 0); the test took it for "no point yet" and waited out its time (delivery and stranded failed). A stage's state is a field of its own (the run line's last: begun).
- **A stage begun when the giver is left behind has no point**: the bounty's first stage was begun only by the tick, after the test had read the point (0, 0) and gone 6 km the wrong way. A stage begins at the take (`BeginWildQuestStage`).
- **A search's limit in whole cells is not its distance**: `FindNearestWildPlace` walks 4 km place cells, so "within 1.5 km" found a shelter 4.9 km off. It keeps only matches within its kilometres now; a caller that relied on the loose limit (the lost ruin's 12 km, its ruin 12.2 km off) gets its own.
- **A timer's stage counts while its condition holds**: "weather the storm in the shelter" ended when she reached the shelter and failed when the time ran out (backwards); with the shelter the structure itself the whole quest was over in a tick, and the test saw no stage at all. Read a quest that passes with no stage recorded as one that did nothing.
- **A thing someone must be brought from must not start at the end**: with the shelter where she stood, the family spawned beside her were already safe. They wait 320 m out when the end is within 60 m.
- **PR #58's review (2026-11-14)**:
  - Never call what lays chunks while holding a reference into a map that laying adds to. `WildPutHer` lays a structure's chunk, which adds its run to `WildQuestRuns`, so the strand writing into its run afterwards wrote into freed memory. She is put on her shore at the next tick, holding nothing.
  - A stage is begun again whenever it is laid again (she went 4 km off and back, the chunk was laid again, the game was loaded). What it lays is cleared first and laid again: a choice had two pairs, and a tame left its first horse. Its one-time start happens once a stage, recorded in the counters (`wq12:<site>:s`): the delivery's medicine was given at every pass, and its time set again.
  - Exempt from the leash what goes far by design. A delivery's town is 8 km off and more: it was cleared on the way and given again.
  - A stage that needs her somewhere starts when she is there. A defence begun from 2 km off failed at once, "more than 60 m away".
  - What a stage holds over the world (the storm) is let go when its actors are cleared, not only when it ends.
  - A pause counts the time that passed since the last look, not the look's period: at 30 fps the 0.2 s look came every 0.233 s.
  - What a waiting stage needs (its point, its parsed spec) is found once a stage. A water search five times a second was 2,400 samples.
  - The difficulty reaches every spawner, through one helper (`SpawnWildMonsterAt`).

## The dungeons' keys (2026-11-08b, phase 3: `RD/RDKeys.cpp`, `905`)

- **PR #31's review (2026-11-08)**: something given once a game (a key from a boss who never comes back) is the player's when it is given, not when its pile is taken (a death or a door taken at once lost the chain); a new rule needs a way in for the saves made before it (the keys from the counters of what she has done); a test's switch must never be a saved counter (it went into the autosaves); a table read every tick is parsed once (the chain, the tiers' towns at Init); a reveal that found nothing to reveal is not marked done; a tier past a table's last needs the table's last (the harvest's parts).

## The high clouds that turned (2026-11-10, the shipping game: `RD/RDSky.cpp`, `890 sky`, `884 skyspin`)

- **A sky layer turned about the zenith reads as a disc spinning overhead** against layers that drift in a straight line (the volumetric clouds); a texture panned along a sphere's U is a turn about the zenith too. Every layer moves the way the others do: the high clouds are a flat layer drifting along the clouds' wind, and their dome never turns.
- **`connect_material_expressions` fails silently on a wrong pin name**: the noise node's position pin is "World Position" (`get_material_expression_input_names`). Joined as "Position" nothing was joined and the noise read the world's centimetres: a grain over the whole sky, unchanged when the layer's tile was made 10,000 times wider. Assert the connections a material depends on.
- **`TextureExporterPNG` on an HDR texture asserts and takes the editor down** (`SupportsTexture`, the engine's `T_CloudPattern`): don't export a texture to look at it without knowing its format.
- **Motion in two pictures is measured part by part** (`blender_numpy/sky_shift.py`): phase correlation of the whole on soft cloud shapes gave weak, disagreeing peaks; a least-squares search per part gave one shift for all within 1.6 px.

## The far land as the ground, and its haze (2026-11-10, later: `RD/RDSkyFar.cpp`, `RD/RDSky.cpp`, `RD/RDTownDay.cpp`, `884 horizon`)

- **A strip at the horizon is told apart by measuring down a column** (`blender_numpy/sky_horizon.py`): the sky darkened smoothly to (126, 181, 204) and jumped in one row to a flat (183, 194, 208) with hill-shaped tops: land, not sky. Measure each change as the land against the sky just over it, at several hours: the fog's fixed daylight grey made it +22 at noon and +110 at 17:30.
- **What a far quad holds, it holds over kilometres**: one lava sample spread a glow over a whole hill, as a lava quad and again as the ground material's own glow from the colour's alpha; a lake's level held at a dry corner would float a sheet over the lowland. The far land has no lava, and its water goes down under a dry corner's ground.
- **The sky atmosphere's aerial perspective follows the hour; a fog colour does not**: the fog lit by the atmosphere (`HeightFogContribution` up to 8, its own colour off) turned the near town blue and stayed blue at dusk. The clear air's haze is the atmosphere's; the height fog is capped low there and rises with the weather's and the port's fog, and dims and warms with the sun low.
- **PR #45's review (2026-11-11)**: the far land's water lay under the chunks too, sunk only its ring's few metres: under a
  chunk's lake deeper than that it was a second surface between the chunk's water and its bed. No far water where the chunks
  lie or may come before the ring is made again (`WildDropM`, half a chunk, `FarLandRebuildM`: 81 quads left of 83). The far
  land and the chunks take a ground vertex from one function (`RDWildGroundVertex`, RDWild.h), or a change to the rock, snow
  or crops' encoding would have to be made twice. A material's parameters that a tick's arithmetic depends on are set in the
  same tick (the drift wrapped at the live tile, the material repeated at the one set at start). A table's count is one
  constant (`ARDDungeonGenerator::NumWeathers`, `WeatherCloudless`), not literals in each file. A test step that sets an
  engine console variable or hides her puts it back in a `finally`.
- **A probe's setting the game resets four times a second is set every frame, or made the game's own**: the fog's density and colour are written by `ApplySky7` and `ApplyDayNight`; the probe's later rounds set generator properties the game applies.

## The far land (2026-11-10, `RD/RDSkyFar.cpp`)

- **Past the chunks' 2 km nothing was drawn**: a ring of coarse land (0.85 to 80 km, 17 rings of 192 points from `Wild->Sample`, under the ground so the chunks draw over it) closes the horizon; made again once she has gone 150 m (12 ms). PR #39's review: a ring that starts where the chunks end leaves a gap behind her until it is made again (its inner edge must be the chunks' reach less the distance it is made again at), and one that lies under the chunks shows over a valley between two of its points unless it is sunk by its spacing (4 m and 6 % of the way to the next ring). Its components are `Transient` without Blueprint flags: a test finds them by name (`RDFarLand`, `RDSkyHigh`, ...).

## The biomes' scenery (the list of 2026-11-14, `docs/improvements13.txt`: `RD/RDWildScenery13.cpp`, `926`, `888 scenery13,land13`)

- **A Blender FBX at `global_scale` 100 with the unit scale applied comes in 100 times its size**: `wild_trees.py`'s trees always had (an aspen 1.9 km tall), unseen because the biomes lay a tree by its height; the scenery's kit, laid by scale, was a burrow mouth 250 m across darkening a whole picture. `scenery13_kit.py` exports at 1. Measure a new kit piece's bounds after its import.
- **An instanced patch's fade starts at its start distance**: `SetCullDistances(0, 9000)` faded a whole patch of tall grass away at any distance (the test passed on its count of components); the chunks' own plants fade over their last 15 %. Look at a patch from 15 m, not only from 40.
- **The test's quiet ends every hunt**: with the noticing distance 0 a monster drops its hunt in its next tick (`bHunt` needs it), so an ambush read under quiet "hunted" nobody. The step puts the game's noticing back for the spring and measures the monsters closing on her.
- **Two messages in one tick hide the first** (as the ruins'): a herd's stampede, set off as she came within 16 m, hid its scenery's line in the same frame. A stampede waits 3 s after the line (`WildSceneryToldAt`).
- **The nearer of two things takes F**: a wayshrine point of interest beside a notice post took F from it (the points of interest were asked first, whatever the distance): `WildSceneryFirst`.
- **A use's point inside its piece stands her on the piece**: the test puts her on whatever stands there (a trace from above), and on a gibbet's beam or a scaled boulder she was 3 to 6 m over the use's ground. A climb's foot is found from its piece's bounds (`edge=1`), every other use stands clear of its pieces.
- **The roads met nowhere**: six roads, each between two towns, smoothed, never crossing and parting only at the towns: `MakeCrossroads` found none. Tracks branch off the roads (`MakeTracks`: 152 in a world, 1.5 to 4 km each, a third with one of their own), and where a track leaves a road or another track is a crossroads (155). A track is a road with `bTrack` (no towns: the world's lines name it `track`, the map draws it thinner).
- **A scenery kind that stands at a crossroads is chosen where there is one**: drawn among all of a region's kinds, few crossroads held one; a cell holding a crossroads takes a crossroads kind four times in five, one a road crosses a roadside kind two in five.
- **A module imported by a script run through `ue_exec` stays loaded**: `wild_tables.py`'s `REPORT` carried the last run's lines into the next, and a change to it would not be seen. `924` and `926` reload it.
- **An effect at 6 km is not seen**: AbstractFX's tornado scaled 40 times showed nothing in the storm's picture; the far storm is a mesh of our own (the kit's storm cell, its rain translucent in `M_N13_Translucent`), never culled. Its rain's picture wrapped once round a 6 km curtain drew 25 m slabs: repeat a picture round a big lathe.
- **PR #65's review (2026-11-15)**:
  - What Init makes from samples needs what those samples read made first: the channels were cut before the rivers and lakes were hashed, so `Sample` saw no river or lake and an arroyo ran across a river and cut a lake's shore under its level, dry. They are cut after the first `HashSegments`.
  - A list cleared before something is laid again is cleared by the key its entries carry: a hazard's id is its scenery's x 8 + n, and compared with the scenery's own the old ones stayed (each sting would have hurt twice).
  - What a kind lays after a rise of the land stands on it (`WildPartsGroundZ`, the rises its parts laid so far): a standing stone on a cairn's middle stood 1.1 m inside it, and the floating test, reading bottoms against the land alone, passed it.
  - The nearest of everything F reaches takes it: a scenery's use in reach of its own chest took F from the chest (`WildSceneryFirst` weighs the points of interest, the wild doors and containers and the farm folk too).
  - A herd laid again from the seed comes back without the beasts she killed (`(9 << 40)` + its id x 32 + n in `WildKilled`), and their deaths hold no place against the loose animals' cap; a herd past 250 m rests (`SetDormant`).
  - Two placements from neighbouring cells can meet when either may leave its cell: a scenery stays 50 m inside its own, 40 m from the points of interest and 70 m from the farmsteads.
  - A new kind of road must be left out by everything that walks the old kind: the travellers walked the tracks to their dead ends.
  - What the prompt asks every frame is read once, when the thing is laid (a use's reuse), not parsed from its text each time.
  - A component shared between parts carries the first part's settings: a patch's component is the part's own.
- **Phase 2 (farms, savannahs, cold steppes, the burned plain)**:
  - **A water's edge is shallow**: the shore search gave up a ray at its first sample under less than 30 cm of water, which is every edge, and no waterhole stood within 150 km. It steps on to the deep water, and a pond's or lake's middle in the cell is walked out from first; such a cell takes a water kind three times in five.
  - **A flat piece laid by its lowest corner lies under the ground wherever the land rises over that corner**: the 30 m salt pan and the hot spring's 0.5 m rim were laid, counted and passed while nothing of them showed in the pictures. The pan is a skin over the ground (`L=patch`, the ground's own material in its colour: the kit's masked crust on that mesh drew black), a hollow's kind wants level ground (1.5 m over its 10 m ring), and every picture is looked at.
  - **A hazard's reach is less than the distance she is told from**: the carcasses' wyrm (22 m) woke while she came within the line's 35 m, before the test stood her there, and its count read nothing new. A monster that rises with nothing hidden rises 8 m from her, not on her.
  - **Count a line's fields before indexing it**: the farm line has 14; the test read the 16th and counted no field anywhere.
  - **PR #66's review (2026-11-15)**:
    - A death that goes through the player's path is hers: a predator's kill by `TakeHit` counted, was kept dead with the game and dropped meat. `bWildPredatorKill` marks it.
    - A "pick another" step must pick from what may come: from fog the step to the whiteout was sent back to fog where there is none. Step to the next weight over 0.
    - A piece a hazard moves is found among all its kind laid, by the piece's middle (`Bounds.Origin`), and the falling one is the nearest her as it springs. "Within 5 m of the point by its origin" left half the snags' hazards with none.
    - A search over a cell walks every hash cell the cell covers, not the one under its middle.
    - A trade reads what it gives before it takes anything.
    - A told time another rule waits on is moved, never removed. Removed, the stampede's 3 s wait was gone.
    - A field that grows nothing is still a field to every other rule. Fallow and burned keep their share and report no crop.
    - A skin's rim eases to the ground.
    - A console command's help follows its table.
    - A scenery's monsters come from one helper. A name part is matched with case kept ("Rat" is not "Pirate").
- **Phase 3 (the forests)**:
  - **A trace from far above lands in the crowns**: `ground_put`'s trace from 30 m stood her on trees 10 to 12 m up. She fell to her death, and her own pile then took F from a charcoal burner. A hunt was dropped as soon as she stood more than 9 m over its monster (`Dz < 900`). The scenery step traces from 4 m over the ground (`G["put_from_m"]`).
  - **A hazard that is a use's neighbour springs at the use**: the uses are tried before the hazards. A use inside a wake's reach woke the bear first, and the hazard step counted nothing new. Keep each use outside its hazards' reach.
  - **Python cannot set every UPROPERTY**: `bHunting` is read-only there. A test's spawn takes the setting as a parameter (`SpawnTestAmbusher(..., bHunt)`).
  - **Rivers are rare in the forest cells**: no river kind was found within 150 km. A kind that needs water takes "any" unless only a river will do.
  - **A dome built round its middle reaches under its foot**: the beaver lodge's sphere was 3.9 m tall with half of it below 0, and a piece is laid by its lowest point. `scenery13_kit.py`'s `floor()` flattens what is under 0.
  - **A tinted landform under the sky is lighter than its tint**: the dunes' sand at (0.62, 0.55, 0.40) read as snow, at (0.40, 0.34, 0.24) as sand. Judge a tint in the pictures.
  - **The forests' scenery hides at 40 m**: trunks stand between the camera and the kind. Look at the 15 m pictures too.
  - **PR #67's review (2026-11-15)**:
    - What takes plants out must do it where they are made. A clearing removed its own chunk's trees at its laying, and a neighbouring chunk kept its trees inside the square. The chunk's plant pass now skips every scenery's clearing round it.
    - A slow is renewed only through `SlowBy`, which lets an ended one go first. A max with an expired bog's 0.6 slowed a later sting's 0.15 to 0.6.
    - Two hazards of one kind must not overlap. The muskeg's two bogs dragged at her twice.
    - Stepping back into a hazard starts it again: the last drag's wait held the slow off.
    - A measure taken and never asserted is no test. The bog's slow is checked against her speed out of it.
    - A count that finds nothing anywhere proves nothing. The clearing's check also needs the forest's trees within 60 m.
    - A pass on hit points lost must tie them to the cause. The ambush's monsters must be seen striking (`CombatBranch`).
    - A world sample a frame for what changes over hundreds of metres is waste: the quiet floor looks twice a second.
    - A piece's parts are laid for its own shape. The tapped pine's scar floated off its leaning foot, and the flume's -Y wall faced out.
- **Phase 4 (hills and moorland)**:
  - **A skin of the land under 25 cm lies under the drawn ground**: the chalk horse at 8 cm was laid (one piece) and never seen from 15 or 40 m. The drawn mesh is straight between its vertices; the skin follows the true height. The salt pan needed 25 cm too.
  - **Anything flat and wide is a skin, not a piece**: the dew pond's 0.4 m rim was buried on its hilltop as the hot spring's was. It is two tinted patches now (clay, and its water over it).
  - **A profile sampled every metre misses a channel under 2 m wide**: the sheep track's bed span (0.2 of its width) held no sample, and the step crashed. The bed and bank spans are a metre at least.
  - **A kind of effects alone lays no pieces**, and the visit wants one. Give it something to stand among.
  - **FrozenNorse's fog draws a dark smoke** (its broken masters again): screen a pack's effect in the pictures before it stands for mist.
  - **PR #68's review (2026-11-15)**:
    - A cut through a skin is a rim too: the outline's edge stood as a 25 cm lip until its vertices went to the foot.
    - A rule made for one case reaches the next. Every skin the phase laid was under 25 cm, the earlier phases' lichen and muskeg too.
    - A mist is the world's fog thickened round her (`L=mist`, the port's way: `PortFog`'s want, the greater of the two). An effect for it showed nothing.
    - A test of how often something comes runs the game's own pick (`CountWeatherPicksHere`), not its weights. The moors' fog is 3 times as heavy and comes about 2.7 times as often: a repeat is turned away.
    - What a rise records for the parts after it is what it lays: an outline's disc is left out.
    - Read the ground only under the points that are laid.
    - A ridge's outline takes its length along it.
    - A piece left unused goes, from the script, its files and the table.
    - Two variants seeded by `len(v)` are one.
    - Fix a sampling step where it is taken (`GetWildChannelProfile`'s step for a narrow channel), not in each caller.
- **Phase 5 (mountains, peaks and glaciers)**:
  - **A use beside a tall piece puts her on top of it**: the trace from 30 m stands her on whatever is not a tree. The scree's boulder and the tarn's boulders sat on their uses' points, and the prompt named nothing. Keep a use 3 m clear of every tall piece's footprint, and boulders' scatters off the middle (`r0=`).
  - **A biome without ponds has no water kinds**: the glaciers hold none, and the meltwater lake was found nowhere. A lake there is a skin in its colour, in a hollow.
  - **Ice in flat-shaded pieces reads as dark stone in their own shadow**: the seracs at (0.72, 0.84, 0.92) were navy monoliths. Make them lighter than the ice of a piece seen lit.
  - **Every landform was drawn inside out from phase 1 to 5**: `LayWildLandform` wound its triangles with cross(V1 - V0, V2 - V0) up, while UE's procedural mesh faces up when it points down (the chunks' ground and the berm say so). A mound seen from outside showed its far side's inner face and passed for a mound; a flat skin's middle was culled from above, and the meltwater lake and the dew pond showed only a far rim round the ground. The pixels inside and outside the rim were the same; a trace down hit the skin 70 cm up. A trace hits either face, so the test reads the winding itself: the share of each landform's and bank's triangles whose front is up (`skins`' `up_share`, from the piece lines), and traces down at a disc's middle for a buried one (not a bank's: a ring has no middle). Look at a flat thing in a picture too, against what is round it.
  - **PR #69's review (2026-11-15)**:
    - A slow renewed on a timer keeps any stronger one going: `SlowBy` holds the greater share while the old one runs. Thin air renews only when nothing stronger holds her.
    - A pack's effect that loops never ends by itself. A hazard's burst of the scenery's smoke is put out and taken away (`WildSceneryBursts`).
    - Every move of her goes where she can stand: the cornice's fall checks the ground, what is there, and her capsule's room.
    - What springs a hazard is checked again when it lands (the rockfall's height).
    - A hazard counts its springing once each time she steps in, never each push.
  - **A test's pipe can kill the program it reads**: `Select-Object -First 3` on a commandlet's output stopped it after three lines, half its files written.
  - **The editor can stop at "Wait for ZenServer?"** with the server already up (its health answered 200): Yes brings it back every minute, No lets the editor go on. The session's launcher answers it.
- **Phase 6 (canyons, canyon networks, mesas)**:
  - **A kind that stands in one place of a few takes its share of them**: the slot canyons cross few cells, and five channel kinds drew among them. One random try per cell with the places checked after left two channel kinds within 30 km. Every segment is tried, each checked where it is, and a rare kind gets weight.
  - **A climb traces at its tx, ty**: with the rock face 8 m out the trace at the middle found no top ("There is no way up from here"). A climb's piece away from the middle names its place.
  - **A trace from far above stands her on any piece**: on the canyons' terraces the test put her on boulders and rock faces and she fell 5 to 19 m, once to her death. `ground_put` steps aside where what it would stand her on is 1.5 m or more over the ground, the 20 m spot is gentle ground, and each kind starts from whole health.
  - **`is_valid` on a destroyed actor can raise**: "Cannot nativize RDMonster as Object" stopped a batch. `alive()` catches it.
  - **A pack's rock is not every land's rock**: the packs' grey boulders read as blue-black lumps on red sand. The canyons' rubble is sandstone of the kit's own (`SandRock_A`-`C`, the strata picture).
  - **An effect called light is not light**: MysticDungeon's light rays read as blue specks in a slot canyon. Screen it where it plays.
  - **Picture a long piece across its span**: the arch laid along its place's yaw was seen end on from the test's front, a narrow box.
  - **This machine is at its limit at play's start**: the editor rebuilds skeletal meshes and textures as play begins, and once it left 0.7 GB free (`LogAsyncCompilation: BEWARE`). Two background runs were stopped for memory, both in their third batch. Batches of five in the foreground ran through.
  - **PR #70's review (2026-11-16)**:
    - A hazard with a warning checks she is still there when it strikes: the flood came down round her 5 km off. Its look is laid where it is, not round her.
    - A channel's points are a wander, not downhill: the flood's way is read from the bed's slope, and her push follows the lowest ground ahead (no wall, no bank).
    - Layers counted from a block's foot in their own thicknesses run over the block: five layers a block, their thicknesses summing to it.
    - One list for one question: the channel segments found once for a cell, for its choice and its spot, and only where the region has a channel kind. A special place still keeps the general rules (roads, fields, yards, lava, the shore).
    - A word a rule does not know says so (`hours=`); a rule kept in code and in data is kept in one (the fairy ring's night is its data now).
    - A test of "it said when" looks for those words, not the HUD's last line.
    - A test's local name can shadow the step's: `want` for a phrase overwrote the list of kinds, and the step failed on its count with every kind passing.
- **Phase 7 (volcanoes, volcanic tundra, geothermal caldera)**:
  - **A landform is ground to stand on, not a piece to step off**: the sixth phase's `ground_put` stepped her aside from anything 1.5 m over the bare ground, and on the cinder cone's flank that moved her out of the scree. It steps aside from pieces (static meshes) only.
  - **A kind of effects alone lays no pieces** (again): the hot river and the steam field were laid with nothing to visit. Give each something to stand among.
  - **A hazard's line can hide a use's**: the geyser erupted as she watched it and its line replaced the use's before the test read it. Read every line shown after a press.
  - **A one-sided face wound inward is not drawn**: the sod hut's +Y roof slope faced in and down, and only the roof's outline showed. Picture a hand-wound face from outside.
  - **A rim that needs level ground is not on a volcano**: no spot on its steep upper flanks was level within 10 m. The crater's view is a shoulder (`place=rise`).
  - **Black reads as a hole**: the basalt at 0.17 and the lava tube's boxed arch read as black stepped heaps; lighter (0.26) and a rounded arch read as rock.
  - **PR #71's review (2026-11-16)**:
    - A hand-wound face is checked by its winding, not its colour: black obsidian hid shards wound inward, and the sod hut had no back gable. Look at a piece from every side it can be seen from.
    - A hazard covers what its look covers: a 60 m glowing lava ridge burned only 3 m round its middle; its heat is laid along it.
    - Fix a game's fault in the game, not in its test: the geyser's roar hid the clock's line. The test read every line, but a player still lost the clock. A use's line moves its scenery's told time, and the roar waits 3 s after it.
    - A hazard counts a springing when it catches her, once each time (the geyser once an eruption she is in, the gas once each entry), never by time spent near it.
    - A field another rule fills is no home for a new value: the geyser's period in `Length` would be a hidden piece's height. One helper for one cycle (`RDS13GeyserPhase`), read by the eruptions and the clock.
    - A bar lowered for one case stays the other cases' bar: the fissure's 1 m flood check is the fissure's alone. A check of what a step said reads the lines from that step on.
- **Phase 8 (tundras and arctic regions)**:
  - **Check a data file's names before the stage reads it**: two runs went on testing after `926 scenery` had stopped at a part named `tallgrass`, then `burrow` (the tables' names are `n13_<piece>#`), and tested the old data: every kind "not found". The run scripts stop when the stage does not finish (`926 kinds:`), and a phase's part names are checked offline against the tables first.
  - **Where a region lies decides a test's reach**: the arctic's nearest was 162 km north of Brokenspire on the 300 km world (the probe's map of the regions, `RDWildProbe -Half=300000 -Step=2000`), beyond the 150 km search; the scenery step searches 220 km, and `find_biome_point`'s rings take a point every 3 km (at 160 km, 10 degrees left 28 km gaps).
  - **A hazard's reach is where it starts**: the hunt begins only while she is within its reach, and the test watches from 40 m so as not to scare the herd; a reach of 12 m never started it.
  - **PR #72's review (2026-11-16)**:
    - Every renewed slow is renewed only while nothing stronger holds her: the drift repeated thin air's fault (PR #69). An entry flickering at a hazard's edge is one entry (out 2 s before it counts again), its line at most every 10 s.
    - A picture's row 0 is its top, V 1: the aurora's gradient was written with V 0 at row 0 and came out upside down. Write V from the bottom row up.
    - A shared master's defaults are another piece's look: the see-through master's grey tint (the storm's rain) dimmed the aurora. A kit slot carries its own parameters (`params`, set by `926 kit`).
    - A component made again under a fixed name can meet the destroyed one not yet collected: make it nameless.
    - Read what changes over hundreds of metres in the look, not every frame (the aurora's foot), and over water the water's face, not the sea floor.
    - One helper for a hazard's line (`RDS13Msg`, "warn|strike" for two), so every hazard takes `msg=` and a borrowed hazard does not say the wrong thing (the ice shelf's blow said "Falling stones").
    - `a ** 2` squares what is in the brackets: `(0.35 * x) ** 2` was meant as `0.35 * x ** 2`.
- **Phase 9 (marshes, wetlands, coastal regions, rocky coasts)**:
  - **Measure the part that moves, not the kind's highest**: the tidal flat's mud skin under its tidal water set the "top" at low tide and the rise read 0.59 m for a 1.4 m tide. The landforms' lines come in their parts' order; the test reads the tidal part's own.
  - **Water she wades in is no floor**: a tidal skin has no collision, or at high water she would stand on top of the sea.
  - **A region's shape decides its places**: the rocky coasts never gave level ground at a 10 m drop (`rim`, `foot`), so a clifftop kind takes the coast's high ground (`rise`) and the stairs bring their own rock face.
  - **A section inserted after a picture goes after its section's last picture**: phase 9's table first landed between phase 8's aurora picture and its sheet. Insert after a section's closing picture, and check what follows it.
  - **PR #73's review (2026-11-16)**:
    - Swapping two axes mirrors a mesh and turns its faces inward; a turn is a swap with a sign (the eel trap). Measure a hand-built piece's winding: `scratch i13/wind_check.py` gives the share of faces whose normal points toward the mesh's middle (the eel trap 0.91 before, 0.13 after). A lathed ring faces up when its radius falls, down when it rises; an open overhang needs its underside, an open mouth its inside.
    - A move by a wave is a move of her: onto ground she can stand on, never off a drop, or she clings where she is.
    - Every hazard counts once each entry, out 2 s before it counts again (the tide each time she comes onto the flat, the surge however many waves), in a field of its own (`LastIn`), not a field another rule fills.
    - A gate's word it does not know says so (the tide as the hours). A skin that moves with the tide moves only when it has risen or fallen a centimetre.
    - A test that holds a world's clock puts it back in the step's `finally`, and a check that traces for a buried skin leaves out the skins with no collision (the tidal ones are measured by their rise).
- **Phase 10 (the lists' tips)**:
  - **A threshold is a measure, not a guess**: the mud's footing first asked for mud over 0.3; a marsh's dry ground measured 0.25 (the marshes' layer 0.4 blended down), and the rule never fired. The test's sample reports the mud now (`GetWildSampleAt`'s last field), and the threshold is 0.18.
  - **A landmark is a fixed place, not a passing sight** (PR #74's review): as a far sight it came by chance, at a random bearing, left after 15 minutes, stood in lakes with no collision and took the storms' one slot. It stands at a fixed place in each 6 km square now (the region cells' sites, 14 km apart, left most points with none within 8 km), dry, off the roads, 1.5 km from a town, and is kept while she is within reach (else it vanished as she walked up to it), solid, read with `GetWildLandmark`.
  - **A hazard's hurt stops when its cause does** (PR #74's review): the cold bit on by a fire while its count ran down; the bite asks whether she is cold now, the count is capped a minute past its limit, and the thaw is told once.
  - **A test point in a region can be its water**: the marshes' first point lay in a pool, where the footing's rule stands aside; the test steps to dry ground first.
- **The list of 2026-11-16 (improvements14)**:
  - **An import over an existing mesh keeps its old collision** (phase 1, the user's save game3b): the landmark tower made 1.7 times bigger kept its first build's convex hull, 5.5 m inside its walls and 75 m short of its top, and she walked into it; the test of the tenth phase never walked into it. `926 kit` makes a piece's shape again when its size changes. Measure a mesh's collision against its own faces (`927 collide`: rays traced complex and simple), and walk into anything tall once.
  - **A trace of what has no collision checks only what she can reach**: the farmhouses' gables and roofs (3 m up, no collision by design) read as walk-through pieces until a piece's foot was compared with the ground under it.
  - **PR #77's review (2026-11-17)**: a check that counts solid pieces measures none (trace each against itself, `line_trace_component` complex and simple); a word list matched by fragments catches solid pieces ("far" in Farm, "corn" in Corner): match whole parts of a name, one list for every script (`wild_tables.SOFT_PARTS`); a walk into a thing walks until she stops, not for a fixed time; a filter on a mesh's own height misses one scaled up; an import can change a mesh's shape in the same box (its vertex count too, `mesh_sig`); a fix that copies a pack's mesh points every table that lays it at the copy, and a fix that does not hold stops the stage; a mesh that traces its shapes as its faces cannot be measured by a complex trace, and what the measure could not reach is named, never passed; a script that loads another map lets the last one's generator go first (a function, `gc.collect`, `obj gc`).
  - **The tables and the farms' ovens (the fifth phase, `RD/RDList14d.cpp`, `888 tables14`)**: what a place gets besides its layout comes from a hash of its own id and is laid after its pieces, by a box overlap test against what is solid (no draw of the place's streams: every village keeps its layout). A farm's oven is a station of its chunk with the farm's id as its owner, so a farm taken away takes its oven (`RemoveWildFarm`). Screen a piece by its size against the room it goes in: the towns' bread oven at full size took a third of a small farmhouse; the packs' smaller stoves were modern cookers or untextured.
  - **PR #82's review (2026-11-17)**: a chunk's trees and rocks have no collision until she is near (`SetWildNear`): a spot test at the laying reads its own chunk's plants by their instances' bounds (`WildSpotFree14`), and only its own chunk's pieces (a neighbour's counted only when that chunk happened to be made: the result moved with the order the chunks came in); a box over a footprint starts just over the lowest ground, the ground left out of the test (from over the highest it missed a slab or a fallen stone); a sight check accepts only the thing's own component, never "a hit near it" (an oven against a wall answered through it); a new thing F reaches is weighed against every other wild thing F reaches, the scenery's uses and the points of interest that are asked first included; a list of places for a test takes the structures too (`SitesIn`: `PlacesIn` holds none), and a test visits each kind it claims; what is laid outside a cleared rectangle clears its own ground (`WildClearRect`).
  - **The farm folk's night (the seventh phase, `RD/RDList14f.cpp`, `888 sleep14`)**: a townsperson with no section skipped the town's whole day (`TickDay` returned at its first line): the wilds' farm folk need a day of their own (`TickWildFarmDay`), walking straight over the ground (no tiles out here: their height at each step) and put in at the door when stopped. A box for a free spot inside a building starts 30 cm over its floor's line: a stone floor stands thicker than the timber one, and from 15 cm every box met it (six designs had one bed). A test of a prompt beside a bed stands where the sleeper is the nearest thing (at the foot the chest was).
  - **PR #84's review (2026-11-17)**: a PowerShell find / replace pair built with `+` inside an array literal (`@(@('a', 'b' + "`r`n" + 'c'))`, the comma binding first) replaced the beds' overlap test with its comment alone: four beds were laid in one another in every farmhouse and the test, counting beds, passed. Patch with a Python script that asserts each match, and measure things laid against each other by their places. A free spot by a wall is measured from the wall's inner face (its piece's thickness: the thatch kit's 72 cm, the timber's 35), not a fixed margin. A sleeper who only talks is passed over by F for anything else in reach; a morning that moves a sleeper out takes it out of bed first (the tick's way out of bed put it back inside).
  - **The farms' animals killed (the seventh phase's second part, `929`, `RD/RDList14g.cpp`, `888 farmanimals14`)**: a picture's element name is its seeds and its texture: a new `eggs` element took the Bird's Eggs' seeds (FLUX painted speckled blue eggs for "brown hen's eggs") and `929 icons` imported over `T_RDM4_eggs` on every map. Check a new element's name against `ui_art.json`'s before painting; the old picture is made again from its own prompt and pick. A test that holds an animal before her drags it out of its pen: picture it from a side with a clear line to it (a barn's wall stood between).
  - **PR #85's review (2026-11-17)**: a key kept in the save comes from the thing's own place (its pen's place in the farm and its index in the pen), never a running count of what was spawned (a kind with no mesh or a cap changed would move every later key, and an old save would hide another animal); a game-long list (`WildKilled`) is read once for each farm laid into a set of its own range, not searched for each animal; two things a bolt can strike take it by the nearer; a body lying is not counted with the living; one roll of things for every animal (`RollDropLines`); a statement added under a braceless `if` gets braces; a test puts back the hero and the hour it found.
  - **People hurt and killed (the eighth phase, `930`, `RD/RDList14h.cpp`, `888 npc14`)**: a person who runs at every sight of a monster is never caught: travellers who walked on and ran again kept a monster chasing for a minute with no blow landed. A person stands and cowers while a monster is after it near, and runs a short way only when struck, slower than a monster chases. A pose set as an actor is spawned does not hold (its body's animation is made after): a body laid dead with its chunk stood until its death pose was set on its first tick, and a body out of view keeps its last pose (tick its animation and refresh its bones when posing it, and look at it before measuring it). One that cannot die is no monster's prey (a structure's guards would chase its quest's giver for ever). A test of a fight seen from 45 m sees the crop: picture it from 8 m.
  - **PR #86's review (2026-11-17)**: a group led by its first member needs a living first member (the dead leader's empty way was topped up and the group stood on the road for good: the living go first, the dead lie where they fell and are passed over); a test's quiet holds for every new kind of noticing, as for a hunt (the prey rule replaced a noticing of 0); a monster's prey is out in the open, in its sight, and near her (what happens 2 km off is not played out: a lair would have emptied a farm before she came, for good); a list gathered for every monster, bolt and shot is gathered once a frame; a body lying is not counted with the living, people as animals; a pile is dropped from the body's own height (a farmhouse's floor stands over the ground) and never through a wall; a death is no flight; a shot and a bolt take one hit test; a stage that remakes assets other maps point at makes them over the old ones, after checking what it needs.
  - **Locks and who notices (the ninth phase, `931`, `RD/RDList14i.cpp`, `888 locks14`)**: a new rule on a thing older steps use (a lock on the wild containers) changes those steps' prompts: the harness runs every step but its own with the switch off, and says so. A test of "seen" and "not seen" needs places that are measured, not assumed: on rings round a box in an open yard no spot hid her, so the test also looks in the shadow of the farm's buildings from her, and traces the line from each spot as the game does (static pieces only, the person's eyes to her chest). A camera for a fight turns to the one coming at her: facing a fixed way it pressed into her hair. **The wilds' pieces made in play are dynamic objects**: a farmstead's walls, roofs and boxes (46 of 46 round one) are `WorldDynamic`, so a line by the static objects alone (the first sight rule, the people's flight, a monster's sight of its prey) met none of them: from inside a farmhouse she was seen from all 84 spots round it. `WildWayBlocked14` takes static and dynamic pieces and passes over people, animals, pawns and piles (they are dynamic too). Measure a sight rule by spots it hides, not only by those it sees.
  - **PR #87's review (2026-11-17)**: a step for someone who may go indoors finds the floor under it, not the ground's height (a farmhouse's floor stands over it); one turned on her loses her when she hides, as the monsters do; a blow is counted (and heard) only when her hit points fell (a roll, stealth or a shield takes it whole); an alert counts and tells only those who turned; what a turn takes from someone (a traveller's seat and way) is given back when it calms; a sight or step test stops at its first hit, with what it passes over in an ignore list made once a frame (not a multi trace sorting every hit); a test places by the game's own rule and records its own trace beside it; who may do a hero's thing is data (`LockPickers`, `LockBreakers`), never a hero's name in code.
  - **Storms and lightning (the tenth phase, `932`, `RD/RDList14j.cpp`, `888 storm14`)**: a sound's delay is measured where it starts, and a file's start is where its sound starts: the strike-and-thunder file cut at the strikes' onsets had 1.6 s of rumble before one crack, and the recorded delay read 1.9 s late while the game was right (the crack heard 0.1 s after its time). Look at a recording's envelope at 20-50 ms before blaming the game's clock (it ran at 0.99 of real time). Wait for silence before recording a sound that lasts 8 s: the last strikes' thunder sat 12 dB over the quiet under the first recordings. A bolt seen for 0.08 s is not seen by a picture taken a frame later: a test switch holds it lit (`LightningHoldSeconds14`).
  - **PR #88's review (2026-11-17)**: an animal is struck from one list (every herd's beast is also in `WildAnimals`: the herds' lists struck it again); a weather set directly draws its strength as the turn does (it kept the last one's); a near and a far set are both reachable and both measured (the near reach equalled the farthest strike: the rumbles never played); a scale over the look's own is lost to the clamps downstream (violent rain looked as strong): a test reads what is drawn and heard (the drops' amount, the rain loop's volume), not the raw number; a harm that is no doing of hers (lightning) wakes no monster and pays her nothing (`bNotHerKill14`, `bWildPredatorKill` for the farm animals too); a strength set alone is not a new weather (no change counted, no hash moved); a console word it does not know says so; a rule ("a storm is moderate or stronger") lives in the one place its value is picked. A rumble's swell under the game's other sounds is heard late: cut a sound where it is heard, and find an arrival by its sharp rise (a level alone caught a slow rise of other sounds 0.3 s early).
  - **The continent at 150 km (the eleventh phase)**: a size is one place (the frame) and one scale for everything of the continent's own (`WorldK()`): the coast, climate and relief noise, the regions' cells, the cities' starts and walks, the port's easing. A local scale (a hill, a town's ground) is not scaled. A tile level counts halvings of the frame: the same detail is one level lower at half the size. Ids counted from the frame's corner all change with it: the save carries the world's version, and an older one drops what the wilds held. A test order can fail a step that passes alone (`quests` after `travel`, which ends in another town): run it alone before chasing it. A path that only runs on an old save is measured by doing what the load does, here and now (`DebugOldWorld14`): the user's old save held none of the captain's quests.
  - **PR #89's review (2026-11-17)**: a flag a load sets for later is cleared by every other load and by a new game (an old save's give-back reached the next game); a migration undoes only what can be redone (quests taken, never quests turned in and paid); a save written while a migration waits does it first, or it stores half of it; a value with a second meaning gets a field of its own (the world's version beside the save format's `Version`); a size given in one place is derived everywhere else (`CellM` from `WorldK()`); a scatter round a cell's site scales with the cell (the water's offsets); a test reads a message from the log of messages, not the HUD's last line; a test that copies a file in takes it out.
  - **The cities' regions (the twelfth phase, `888 cities14`)**: a town eased into its region over a fixed 1.15 km is a cliff below mountains (1.4 km of rise within 3 km); a city among mountains, ice or a volcano eases over 5 km (`EaseM`). A volcano's cone is its region's site: a city's named region's site is set off by the cone's reach (`BiomeSiteM`), or the city stands under the cone. Measure an edge offline first (`RDWildProbe -Half=7000 -Step=50`, slopes by distance band), then in play along lines out.
  - **PR #90's review (2026-11-17)**: what is laid against a town's ground keeps clear of the town's own easing (rivers, lakes, ponds: inside a 5 km easing their water would stand over or under the eased banks); a value taken out is taken out before what it colours is mixed; a clearing is no wider than what it protects (out to 5.8 km it took the lava off the cone the city was placed beside); a rule copied from a flat region is checked for a shaped one (a volcano's neighbour cell would be a second cone); a changed world raises the world's version; a test's clearance from towns reads each town's easing (the town lines carry it). **A review's fix is measured before it is kept**: easing the road beds over the town's 5 km (the review's second finding) made a 168 m wall 1.6 km long by Vel Morrath (the bed is eased, then the town's easing pulls everything again): reverted, the steepest step there 18 m.
  - **Density (the thirteenth phase, `888 density14,stream`)**: a rule copied in two places drifts (the farmsteads' finder kept the old croft share while FarmAt took the new one: 1.06 times as many until both read the same). A memory walk that grows is told by where it grows: an actors' census at the start, the far end and back, and the way back over the same ground (first loads of new kinds' assets come on the way out once; a leak grows on the way back too). A test that picks "the nearest of a kind" can pick one whose chance gave nothing (a lost body's empty roll): try the next.
  - **PR #91's review (2026-11-17)**: a constant shared by two grids changes both (the ponds took the places' cells and came four times as many: they have their own now); a place that spreads is cleared over its ring, not its middle, and checked again after it steps; a search for "within R" covers R in whole cells; a ratio that adds a new kind to the count proves nothing of the old ones (the villages left out); a rule a feature adds (more by the roads) is measured, or it can break unseen; a memory bound kept alongside the leak check; what the denser layers ask for at every try is made once and cached.
  - **Roads and signs (the fourteenth phase, `888 roads14`)**: two roads out of one gate find one way: Brokenspire's to Ashenreach and to Vel Morrath ran side by side 7 m apart for 30 km, two dirt roads before this phase and two cobbled ones in its first run (the test's "no cobbles 7 m off" found them); a later road takes an earlier one's line where they meet (`MergeMajorRoads`). The ground takes the nearest road's bed: a minor road joining a major one took its cobbles away; the nearest major and minor are found apart and the major laid last. A network that runs downhill to the roads leaves whole chains cut off when one link fails (half the villages round Brokenspire): find what reaches and join the rest to it. A world's counts change with every game (Brokenspire's gate, and the roads from it, are new each game): compare shares, not counts. A text on both faces of a thin board turned half round showed the far face's words through it, mirrored: put an opaque core between them and look at both sides. Dark letters on dark wood read as nothing: judge lettering in a crop of the picture. What a way must not disturb (the places it leads to) is placed before any way and never placed again (`MakeMinorRoads` makes every place, structure and farmstead first; a way keeps 60 m from every other's middle).
  - **PR #92's review (2026-11-18)**: a world whose roads move raises its version (5); a way excuses only its own places from its clearance (an end's 50 m excused a farmstead a lane then crossed, and play would refuse it); a crossroads is where major roads meet or a village's way joins one (the lanes made one every 250 m); a tick that lays world things runs from the world's tick, not the sky's; a mesh loaded for every thing laid is loaded once and, missing, never asked again; a leak check keeps the start's reading, read once its chunks have settled; a step that quiets and opens the map puts both back in a `finally`; the HUD draws the roads in view through the hash, never all of them. **A rule against posts beside another road must know merged roads are one**: the first fix took both Brokenspire roads' posts (each 7 m off the other's line) and left 32 km gaps; a road on this one's line is no other road, the 60 m between posts keeps one, and a post beside a road tries the other side and 12 m out. Measure a fix of a review with the same test before keeping it.


## The caves (the list of 2026-11-20's ninth phase: `935`, `RD/RDList15h.cpp`, `docs/levels/caves.md`, `888 caves15`, `868 cave15 -lv caves`)

- **A pack's rock walls and ground slabs are blobs**: one a wall segment or a floor tile, they left the void showing between them (black between round floor slabs in the first pictures). A tiled level takes boxes of the tiles' sizes in the pack's materials, and the blobs stand along the walls as props.
- **A world-aligned material projects from above**: on a wall's face it was flat grey. Walls take a material laid by UV.
- **A kit piece's angles in Blender are its angles in Unreal**: the landmark tower's buttresses stand at 0, 72, ... degrees in both (no flip of y here): placed at +36 degrees by a flip assumed, the first mouths stood inside a buttress, and the test stood her on its top 28 m up and read an empty prompt. Record her place against the thing when a prompt is empty.
- **Picture a pack's piece alone before using it**: the Cave pack's arch A is a quarter of a round arch (its foot at its own X -624, its top at X 35); placed as a whole arch it was half of one, mirrored the wrong way two horns. The mouth is the piece and its mirror (`bCaveMouthMirror15`).
- **One level for many places**: its key and tier from the game instance at BeginPlay, before anything reads them (`ApplyCave15`), and `MapTier`'s cap makes every tier of the level one game tier (base tier - 1, cap tier).
- **A wall test runs her at walls, not at what a trace meets first**: a trace from a hall's middle met a column, and she slid round it 5 m past the "wall". The test keeps the walls' own mesh (the boxes' `Cube`).
## Landmarks and lookouts (the list of 2026-11-20's tenth phase: `936`, `RD/RDList15i.cpp`, `888 lookout15,landmarks15,night15`)

- **A new layer of places stands clear of every other, not the other way round**: the lookouts are worked out per region's cell after everything else (places, structures, points of interest, scenery, farmsteads, 150 m from each), so no village or ruin moves; their ids sit in a range of their own (`LookoutIdBase`) that `FindPlace` reads first.
- **A hilltop is the high ground round about**: the highest point within 1.2 km of a spot was a mountainside 220 m under a peak, and a climbed local summit could be a knoll in a basin (1 thing in view). The test climbs, then moves to any higher ground within 1.5 km and climbs again.
- **A light inside a shut house is not seen**: the rooms' lights were on (measured) and the dusk picture showed dark houses; a lamp over the door reads as a lived-in house.
- **Two of a kind per region**: one landmark a region's cell was hidden by ridges from mountain hilltops; two, each in its half of the cell, gave 9 or more in view from every summit tried.
- **A tower that shows the land needs an open top**: the Old Watchtower's broken third storey held the camera against her (the top's picture was black); a lookout is whole with a parapet.- **PR #102's review**: a far silhouette must not stand where she can walk up to a tower with no cave (the nearest is switched once another is 500 m nearer); a new layer stands clear of every other layer, the points of interest's 76 m cells searched for the whole radius, the quest places too; what is a pure function of the seed (each cell's landmark, each square's tower site) is worked out once and kept, and a table's lines parsed once; a thing laid once is not laid again when one of its parts failed (its other part piled up); a discovery autosaves, as every other; a light that belongs to a house is laid with the house, not with something optional beside it; one helper for one rule of hours.
## Roamers and the roads by tier (the list of 2026-11-20's eleventh phase: `937`, `RD/RDList15j.cpp`, `888 roamers15`)

- **A wild monster drifts to its home, it does not walk to it**: its trips are 3 to 15 m round its home with waits between, so a home moved by the clock along a round ran away from it (past 0.8 of its leash it noticed nobody), and a home moved 10 degrees ahead left it standing. A roamer is walked to the next point of its round (`ARDMonster::WalkTo15`), its home 10 degrees ahead of where it is.
- **Lay a monster only on ground that stands**: the chunks with collision reach about 1 km; a roamer laid 2.5 km out fell through the land not made yet. Its reach is 900 m.
- **A struct read from Python is a view of the live value**: `get_editor_property("home_at")` read before and after 40 s gave the same numbers (0 m moved) while the log showed it walking; copy the numbers before waiting.
- **Measure what the map draws, not the function it calls**: the roads' colours are read back from the HUD's own drawing (`ARDHUD::GetRoadsDrawn15`), each against the tier where it was drawn.
- **PR #103's review**: a weight-0 item is never drawn at random, but every "best of its kind" picker must leave it out too (Aurorim's reward, the final show's kit); a death that is no doing of hers gives no unique reward; a feature's switch is its own (`bRoadTiers15`), not another feature's data; one clipper for every line on the map; every map of the game includes `martial_arts`.
## Rewards that last (the list of 2026-11-20's twelfth phase: `938`, `RD/RDList15k.cpp`, `888 rewards15`)

- **A place's kind is not its whole meaning**: the captain's quest places (the den and the old watchtower, ids from `QuestIdBase`) are listed by `PlacesIn` as ruins, and both runs' treasure maps came from the watchtower, whose place moves with each game's roads. A rule for ordinary ruins leaves the quest ids out.
- **A container piece is its body and its lid**: the Chest piece's mesh is the body alone; laid alone it read as an empty frame in the grass. Lay the `Moving` part on its `Hinge` with the piece's `Adjust`.
- **A capture aimed at a tall thing's middle from near is the sky**: from 60 to 120 m half way up a 182 m tower the map's picture held nothing else. The pitch is capped (12 degrees).
- **A picture taken before the map's tiles are made shows the world**: the first run's map picture had no map while the HUD's flag said the picture was drawn. Wait as `map` does (`map_state()["asked"]`) and look at the picture.
- **Every structure holds one chest**: "a second chest of the kind" is a second structure of the kind (found from 20 km off).
- **PR #104's review**: what is kept only in the generator is gone after a load or a trip to another level (the map's picture: she held the map, its picture never came back); make it again from what is saved. A picture of a far place needs its subject standing: lay it for the capture. A trade a hero cannot use is not offered (mana to the Warrior). A bonus promised as "+10" is added after the multipliers. A place's reward goes by the container's own key range, not by distance (a farm's box 90 m from a cabin gave the cabin's ring). One helper for one rule (which ruins hold a map, in play and in the test's lines). A flag a drawing sets is cleared each frame. A weighted pick in floats falls back to the last. A loaded level's generator is new: a test's switch on it (the locks off) is set again after a load.
## Monster contracts (the list of 2026-11-20's thirteenth phase: `939`, `RD/RDList15l.cpp`, `888 contracts15`)

- **M in a town opens the town's own map**, which draws nothing far off: a check of a mark on the wilds' map is made out of the town (the contract's first mark read nothing in Brokenspire).
- **A weakness is measured by one blow twice**: the same test blow before and after the signs (20, then 35: 1.75), not the beast's death or a count.
- **PR #105's review**: what reads the world's towns or samples waits for the world to be made (`IsWildReady`: its Init runs on a worker), and caches nothing before; a board that posts something says nothing of "nothing here"; taking, reading and claiming autosave as every find; a world made anew keeps what its ids do not tie to places (a contract is its town's and slot's); never more slots than kinds to fill them; one helper for a glow, a drop and a named mark; a test step puts back the contract and the gold it took, and runs twice in one play to show it.
## Camps cleared (the list of 2026-11-20's fourteenth phase: `940`, `RD/RDList15m.cpp`, `888 reclaim15`)

- **A place's monster count is its stream's second draw**: `WildPlaceMonsterCount15` repeats `SpawnWildMonsters`' draws (the kind, one draw whatever its range, then the number) without laying anything.
- **A ruin's middle can be inside its keep**: the settlers' fire is laid off its pieces (`WildRuinInPiece`), as its guards are; and a picture from outside the walls shows none of them (look from where she spoke to one).
- **A label at a region's middle is off the map's first view** (a 7 km cell): draw it at the thing it is about.
- **A test that kills a camp's monsters puts their kills back**, or the camp is cleared again at the next look after the put-back.
- **PR #106's review**: a check of "all its monsters dead" counts as the spawner counts, through one function (`WildPlaceDraws15`: a hand copy had left out hell's extra ones); a place handed to others clears what already stands there (a resettled ruin's living guardians); a pick among ruins leaves out the water kinds and measures by the ruin's middle; people laid by a new layer join the wilds' people (`WildPeople14`), and a rule that gives F to a nearer person must then pass over its own (the trader barked instead of trading); keys added to a game-long list are added once and recorded, so a put-back takes out only its own; what a map draws every frame from ids is kept until they change; a test that fights at several camps puts back every one's kills, and kills only a camp's own monsters (their `GetWildKey`); a clear looked for once a second is waited for, not read once (one run read it too soon: not cleared, then cleared in the next run).
## Story encounters (the list of 2026-11-20's fifteenth phase: `941`, `RD/RDList15n.cpp`, `888 stories15`)

- **F at someone walking misses**: a test aims at where the person stands now (its story's line read again), and a story's person stops once it has come to her or is safe.
- **What stands between her and the thing takes F**: the carter between her and the cart was talked to (he barked); he stands beside it.
- **The HUD's last line is the last message**: a gift's gold line came after the courier's words and replaced them. Read the log of messages (`GetMessageLog`), all of it.
- **F at someone with a gift returns "gift"**, not "talk": a condition written for "talk" failed a run whose every story had played to its end.
- **Picture a thing in the wilds from near it**: from where she stood (45 to 70 m) a story's pictures were grass. The test stands 8 m off, facing it.
- **PR #107's review**: a place used for good takes away what already lies there (its pile, by its `WildKey`); a thing just laid is found by its id, never by its index in a list that is pruned on the way; a story ends (gone, failed) whenever its person goes, in every state; something taken away for distance is no kill (a pursuer gone unkilled saves nobody); her hero is named by its shown title, never its key; the difficulty's count reaches every spawner, the stories' too; a piece is laid by its box, and a stage asserts the pieces its kinds need; a test reads only the messages after its press, and puts back what it changed (the gold, the people met, the counts). **The nearest takes F**: the courier came up to her where the pedlar still stood, and F talked to the pedlar (two runs had passed by chance): a test steps away from one person before the next comes. **A name takes no article** ("talk to the Varka the Swift").
## Waystones and crossroads posts (the list of 2026-11-20's sixteenth phase: `942`, `RD/RDList15o.cpp`, `888 waystones15`)

- **A major road's bed reaches past 12 m**: a waystone 12 m off a road's middle was refused (`Road > 0.05`) in every cell within 25 km; it tries 12, 18 and 26 m, and logs why a cell has none (the first had every spot within 1.5 km of Brokenspire).
- **`887 symbols` run alone saved nothing**: it set the UI art and left the level unsaved (the `level` part saved it), and `942`'s check found no `wmap_waystone`. It saves now; it needs brokenspire open.
- **A patch that finds its end by a line that also stands earlier duplicates code**: the first `FScopeLock` in the function was the cache's read, and half the function came out twice (a build error about shadowed globals). Find the end after the start.
- **PR #108's review**: a minor road's arm at its join points across the major road (its last segment): its way on is named only where it goes on past; a post or stone stands clear of every other thing laid there (the join's own sign, the crossroads' scenery, the road signs, the generator's region landmarks through the world's `WaystoneVeto`, set before any waystone is worked out and kept); a sound plays at the thing's own height; no slack over a nearer thing for F; what a layer laid goes with `WildDropAll` and when its switch goes off; a search over a continent's points goes through a hash; a test forgets only the things it touched.
## Preparing for regions (the list of 2026-11-20's seventeenth phase: `943`, `RD/RDList15p.cpp`, `888 climate15`)

- **A stage that stops half way leaves a test measuring half the data**: `943 items` stopped on martial_arts (no berries for the cooler) after brokenspire's items and before its data; the test then read no gear and no hot regions and measured nothing of either. A map without a part's items gets no such recipe (said in the report), and the stage goes on.
- **A new buff kind reaches every reader of the effects**: the HUD's chips, the inventory's lines, the item's own description and the message on eating (`ERDItemKind::Warmth`, `Cooling`, appended to the enum so no saved value moves).
- **A drain is measured by the world's clock over a stretch**, from a reset, against the bare rate (0.37 and 0.38 of it for the table's 0.4).
- **PR #109's review**: water is water over the ground (`Water > H`), never a dry bank's sample of the river under it, nor a hot spring; a meter's told state ends only after 2 s out of it and its lines come at most every 10 s (an arch's shade every half second said both and put the bite off for good); the cold and the heat are one meter (`StepClimateMeter15`) on one sample; a buff of a meal shows its meal's picture, and its words come from one helper for every reader (`BuffWords15`, `EffectWords15`); a copied item gets its own picture and words; a table read every look is parsed once; a buff measured under a floor measures nothing: measure it alone; a test takes off the effects it put on and puts back the armour she wore.
## The Shipping package's runs of the wilds (the list of 2026-11-20's eighteenth phase: `RD/RDList15q.cpp`, `package_mistward.ps1`'s horse, village, cavetower)

- **A list of plain pointers made once a frame outlives a garbage collection in that frame**: the collection at the end of the world's tick freed people a travel had destroyed, and the HUD's prompt, drawn after it, read one from the frame's people list (`WildFolkForF`: the Development game's "Assertion failed: Index >= 0"; the Shipping game's an access violation with no stack). The people list and the sight lines' pass list are gathered again after each collection (`WildGCCycle14`). A Shipping crash with no stack: run the same run in a Development package from the same cook (`-Config Development -SkipCook`), whose log has the stack.
- **PR #110's review**: a run's mark is checked for what it measures (a ride of 0 m mounted passed: `minM`); mounted is `IsMounted`, not riding or swimming; a run calls the player's way (`CallHorseByKey`, the map's discovery before its travel), not the function under it; every put-down is the map's (`WildPutDownNear`) and its result checked; a thing laid is checked by its own component (`CaveMouth15`), not its last place; one scan of the landmark squares (`NearestTowerSite15`); a run that autosaves has its saves put back.

## The floating scrub (the list of 2026-11-27's second phase: `RD/RDList18.cpp`, `888 scrub18`)

- **Name a colour by the texture, not the name**: of eight bushes on the hills and mountains, the base colour textures' share of red pixels named the "red scrub" at once: the bearberry (56 %, every other under 10 %). The pictures from her place showed nothing of it.
- **Measure a plant against the ground that is drawn, under its footprint**: its middle on the 2 m height said nothing of its downhill edge (a bush upright on 30 degrees hung 30 to 60 cm clear), nor of a far chunk drawn on 4 m or 8 m (its chord under a convex slope: up to 2 m). `GetWildFoliageGaps18` reads every instance's footprint corners against the drawn surface, by step.
- **A mat lies along its slope**: sinking an upright bearberry was capped by its 35 cm height; laid along the slope it meets the ground everywhere.
- **A coarse ground lifted per chunk opens its seams** (PR #147's review): each chunk lifting its own border vertices by its own triangles' chords gave two chunks of the same step two heights for one vertex (the seam test compared only chunks of different steps), and sank everything else laid on the 2 m ground (monsters, ruins, signs) up to 2.6 m. It was taken out; a slope cap of 25 degrees taken out too (it thinned the bearberry by up to 60 %). Count what a rule removes, not only how the rest stands.
- **A plan given unquoted to the test's window is an array**: `888_wilderness_test.ps1 scrub18,lod16` from a `-Command` string came in as "scrub18 lod16" (one step, not found). Quote it.

## The list of 2026-11-22's second and third phases (the loading cover, the ground in levels of detail)

- **An array's own element added to it is read after the reallocation that moved it**: the skirt's `N.Add(N[G])` asserted (`Addr < GetData() || ...`) and took the editor down; copy the values out first, and reserve what will really be added (the skirt adds M vertices on each of four edges, not 4 x (M - 1)).
- **A want kept for one tick flip-flops**: the monsters' chunks needing collision were found once a second and forgotten the next tick, so their collision was asked for and let go every second (782 ground swaps in a 315 m run). Keep such a set until the next look.
- **Measure what a saving saves before keeping it**: collision only near her looked like a saving, but the wild monsters stand on 52 to 58 of the 64 chunks; it saved six and cost a swap at every change. It is off.
- **A swap a frame**: a 2 m chunk's ground swap took up to 9.6 ms; queued and made one a frame, 1 ms at most.
- **A cover that lifts when the world is built still shows a dark town**: the first frames after a city is built took 400 ms and its lights and global illumination were still coming in. It waits for ten steady frames and a second more.
- **A test that compares two pictures holds the view between them**: the camera's boom swung and the first comparison measured the camera; one view set before the cover lifts and held, her body hidden, the hour held, and where she stands read at both (a trip where she was moved is reported, not compared).


## Nanite foliage (the list of 2026-11-22's fourth and fifth phases: `944 nanite_wild`, `nanite_town`, `888 nanite16`, `884 nanite16`)

- **A mesh's voxel shape preservation does nothing until the project allows it**: `r.Nanite.Foliage` (the renderer's "Nanite Foliage (Experimental)", `DefaultEngine.ini`, an editor restart) was off, and the engine dropped voxels for all 106 plants ("voxels aren't enabled for the project", in the cook's log, not the editor's). The first measures and pictures were of plain Nanite. Read the cook's or the editor's log after a setting the engine may refuse.
- **Voxels need their own material usage**: with the foliage on, the editor set `bUsedWithVoxels` in memory as brokenspire loaded ("needed to set usage flag Voxels") and drew the autumn trees in the grey checker until the usage was saved. `869` saves it for every voxelised mesh's bases; `888 nanite16` reads the saved flags (a picture difference is not judged, and the grey trees passed it). A pack mesh's slot with no material (the farms' pumpkin's "wood", the engine's grid) can take no usage: `944`'s `SLOT_FIXES`.
- **`r.Nanite 0` is not the scene before Nanite**: it draws each mesh's fallback, and in the cities it ran at 0.5 to 1.6 frames a second; each switch slowed the turns after it. Measure Nanite's frames before any switch, and before against after in the packaged game (BEFORE and MID at the same places).
- **A rerun changes nothing that is right**: a plain kind's mesh already Nanite keeps its own shape preservation (the second run set a pack stump's PRESERVE_AREA to NONE; put back from its siblings'), a bound already set is kept, and the counts say what was really taken (read back).
- **The editor took one play session into the town, then no more** (2026-11-23, after Nanite foliage was turned on): the second `-Light` session's `OpenLevel brokenspire` was never browsed (no `UEngine::Browse` line), with no error, in four runs; a freshly started editor took it each time. The tests restart the editor before each run until the cause is found (`TODO.md`).
- **A test's pictures and frames need its play window drawn**: with the machine in use the window was covered, five of six `HighResShot`s were dropped or saved late (one was the editor's empty viewport) and the frames read 58 to 65 a second against 31 to 34. A run whose pictures are missing measured nothing: run it again.

## The wilds' closed buildings their own space (the user's of 2026-11-29: `RD/RDList19b.cpp`, `888 interior19w`)

- **A farm building's walls are its farm's**: every piece of a farmstead is an instance of the farm's shared batches, so hiding what stands outside a building hides its own walls with the yard. Its shell is recorded as laid (the batches' counts as the building begins, up to its furniture; the hidden colliders left out) and laid as a copy in its level. A village house is one mesh whose middle is inside its own walls: kept by the same rule, no copy.
- **Judge "inside" flat in the building's frame**: a component's middle is often metres over the floor (the house's 11 m mesh), and a farm building stands at a turn.
- **A walk to a building's middle can stop at its door**: furniture and folk held her at the doorway, inside the walls' 50 cm margin, and the barn "never isolated" (w19a's reasons line: `within` 0). The test places her at the middle; the reasons line (`GetWildIsolation19`: within, each door's place, alpha and target) told it in one run.
- **A farm hand nearer than the door takes F**: from inside the barn F talked to its farm hand and she never got out. The test tries F from 60, 40 and 90 cm, a second apart.
- **The doorway is behind her in a picture looking out of it**: hide her body for a picture of what is seen through a door.

## The tent spots (the list of 2026-11-27's sixth phase: `951 tents`, `RD/RDList18e.cpp`, `888 tents18`)

- **Picture a pack's pieces alone before a design uses them**: of BoneTemple's seven "fabric tents" six are drapes and awning cloths, Hive_Sherwood's `SM_Tent_C` is a canopy and `SM_Tent` the bell tent (the draft had them the other way), the shacks' "tarp" hangs straight down, and two WarCamp "tents" are whole camps 15 m across (`951 tents_survey`: each mesh from four sides in its base colour, its box and collision printed).
- **A table of placed things must be named as one**: `wild_tables.foliage_paths` reads every table of `SourceArt/wilderness` but `PLACED_TABLES` as the plants the wilds grow, so the first run took the tents' own pieces for plants and made 28 solid copies of them. `tents18.json` is a placed table now; the copies nothing points at were taken out.
- **Keep a stream's draws when what they laid is replaced**: the spot's old props loop draws a mesh per piece (`LayWildPiece`'s `RandRange`) before its loot is rolled from the same stream; the design is laid from a stream of its own and the old loop still makes each draw against the same mesh count (`TentDry18`). The test reads each camp's pile with the designs and with `rd.Tents18 0`: the same things, by spot.
- **A canopy is met from above**: a complex trace up from under a one-sided canopy passes through its faces' backs (the marquee's canopy over its pile read "not covered"); the cover check traces down onto the pile first, up only where nothing is met (a cave's roof is met from inside).
- **A pile at a tent's middle can be inside its collision**: the striped stall's counter boxes and the frozen tent's box held their piles (the ground trace met the tent 2 to 10 cm over the pile); those piles lie at the open front.
- **PR #151's review**: a spot laid by the encounter director or a story (ids from 2^29) is checked for water, lava and walls only, 45 to 70 m before her: it keeps the old small tent, the designs are the world's own spots'. A design is tested where the world's spots stand (2 to 6 m of rise, turned), and on a guarded cache as well as a camp. A test that counts a message ("Bread" in the last found) passes on the last trial's: count the thing itself (her pack's Bread, one more). A comparison of the pile's place with the code's own record of it proves only that nothing moved it: work it out from the design's numbers. A frame rate from one high reading of four is no measure: three pairs, their medians. What a test lays it takes away: its "used" keys out of `WildKilled` (they went into the autosaves), its Bread out of her pack.
## The giants (the list of 2026-11-27's seventh phase: `951 giants`, `RD/RDList18f.cpp`, `888 giants18,giants18p`)

- **A giant is a kind of the map made bigger, not a new kind**: `Empower`'s scale (capsule, mesh, reach, and now the step height) on a kind by name, so no wild pick, lair, camp or roamer changes and `910` need not run; only the peaceful elephant needed a kind of its own (appended, weight 0, band 99).
- **A kind's name on the map is not its gallery name**: "Orc 04" is `Orc_04`. The stage names every missing kind at once.
- **Her reach is to a monster's middle by height, and to its capsule across**: a 7 m giant's middle stood out of every "height within 260 cm" rule (`SpanZ18`: its capsule's span counts), and its body spreads past its capsule (`ReachRadius18`: its mesh's box as laid).
- **A test's giant is on no cell**: the giants' tick took away every giant not wanted by a cell near her, the test's too, a second after it was laid (its id past the cells' is kept).
- **A quiet monster still wanders**: put beside a giant she found it 7 to 12 m off when her blow fell; it walked its trips at a giant's pace. A test that measures her reach holds it still (`disable_movement`) and walks her up to it.
- **A test that picks kinds by place in a list picks what was added last**: the peaceful elephant came last and the hostile test asked it to hunt.
- **A character's capsule and mesh are not found by class from Python** (`get_component_by_class` gave None): `capsule_component`, the actor's bounds.
## The maps (the list of 2026-12-03, PR 2: `RD/RDList22.cpp`, `888 map22,tower22`)

- **The loading cover holds her input and hides the HUD while it is up**: after a put in the editor's `-Light` play it stayed up 40 s and
  more, and a test's stick, M and minimap read nothing (`cover_up` true). The map steps turn it off (`rd.LoadingCover 0`) and put it back.
- **A value kept between openings needs a first opening**: the wilds' map kept its metres a pixel from the last opening, and its first opening
  of a play took the variable's start (25) instead of the map's own (5): `bWildMapZoomSet22`.
- **A landmark tower is scenery, not a place**: reaching it marked nothing; it is found (`TowersFound22`, saved, by its 6 km square) within
  300 m of the tower laid (`NoteTowerReached22`, from `TickWildLandmark13`). The minimap's mark needs the HUD drawn: read it with the cover down.

## The villages' palisades and militia (the list of 2026-12-03, PR 8: `RD/RDList22f.cpp`, `958`, `888 palisade22,militia22`)

- **A road's bed is wider than a gate**: crossings merged into one gate left logs across a road's bed beside it; each road crossing is an
  opening as wide as its bed, a major road's a row of gates that move together.
- **A log laid by its lowest ground is low on a slope**: on a 25 to 30 degree slope 1.1 m stood over its uphill end; logs are stretched
  (and shortened) until 3.5 m stands over the highest ground beside them, their hidden boxes with them.
- **A thing found only in the chunks near her misses one placed between chunks**: F found no gate until the gates were searched wherever
  their chunk stands, along the passage's line.
- **A test's stand point and its timing are part of the measure**: the loading cover held her for 133 s (`rd.LoadingCover 0` lifts it);
  the editor stalled 11 s of real time over 0.7 s of the game's while compiling the gate frame's meshes, so the gate is judged in game time.
- **A militiaman killed in a fight stays in it** unless his death ends it: monsters went on striking his body and the others answered his
  call to arms. His death ends the fight and drops his sword; his kill is kept by key.

## The villages at work (the list of 2026-12-03, PR 9: `RD/RDList22g.cpp`, `888 villagework22`)

- **A body moved by a sweep stops on everything**: the villagers on their rounds were moved with their capsule swept (`BlockAllDynamic`,
  4 cm over the computed ground) and stopped on each other and on the drawn ground at a terrace ramp's foot: 437 of 2515 arrivals were puts.
  Moved without the sweep, a ball at chest height checking the way and a wait for a villager standing in it: 2 of 2281.
- **A place always taken is a kind never worked**: one oven for 17 people with it in their round, three carts for 17, three pens for 21:
  in 12 minutes some never caught a free turn. A villager books the next turn at a place of a kind it has not worked yet.
- **A grid rebuilt in one frame is a hitch**: every piece's ground height read anew every 30 s for every loaded village; built over frames
  (2.5 ms at most), only when the chunks round it change and only for a village with someone awake.
- **A record keyed by a title keeps one of many**: "the rounds" by title kept one villager's of each trade; a check reads each villager's.

## The wilds' closed buildings emptied (the user's of 2026-11-30: `RD/RDList30.cpp`, `888 far30w`)

- **A farm building's shared batches are hidden whole while she is isolated** (their middle is the farm's): its floor, oven and fireplace lifted up there in those batches were not seen, and she stood over the clouds (w30b's barn). Up there the shell's whole copy (floor too) is laid, solid.
- **The wild folk never walk indoors**: they are put at a place inside (`WildIn`) and in beds, so lifting those places (`ARDTownsfolk::Lift30`) is all their part; a lift waits for the village's households (0.6 s) and goes again at 4 s for the farm's folk.
- **Through a door up there she is judged at her place on the ground** (`WildRoomAt17` with her height less the lift, `WildDoorNear` for the doors in its walls); out of its walls she is put down where she steps, before the void under her can drop her.

## The list of 2026-12-03b (list 23: `924 sites`, `959 guards`, `RD/RDList23d.cpp`, `888 waystation23,caveguards23`)

- **A part's scale multiplies the piece's own**: the waystation's house part at `s=0.8` on the wild houses' own 0.8 was 0.64, under `FitWildHouse`'s 0.75, so it had no door, floor or inside. Grown back to 0.8, the parts round it stood in it: measure each part's box against the house's on the laid site.
- **Never lay a zero or NaN scale or place** (`RDLaySane23` in `LayWildPiece`, `LayRuinPiece`, `LayWildParts`, `FitWildHouse`, the palisades): Lumen asserts on it.
- **A wild kill needs a key of its own range**: the cave mouths' guards are `(14 << 40)` + the tower's square x 4 + n in `WildKilled`, so a save keeps them dead.

## The list of 2026-12-14 (list 28: `977`, `RD/RDList28*.cpp`, `888 layers28`)

- **`887 data` writes the places' piece table anew**: `wild_pieces` loses every piece `916`, `924`, `926` and `951` added, and the next
  of them stops (`926 scenery` on `s12_mud#`). Run them again after it in their order (the plan's "stages' order"); a change of the
  scatter's rules alone is `977 layers`.
- **A rule on a mesh in one biome reads the next biome's plants as its failures**: the biomes blend, and a third of the meadows'
  grass at the test's place was laid by the neighbouring biome's entry. A test rules the mesh in every biome.
- **A pattern salted by the biome breaks at the biome's border**: a noise that thins a mesh in patches follows the mesh alone
  (`FEntry::Field`); only the scatter's own draws are salted by the biome.
- **A rule between plants is a rule between the mesh's entries**: the least distance thinned each biome's entry alone, and where two
  biomes blend both laid the flower 2.8 m apart under a 4 m rule. A rule that compares plants with each other gathers the mesh's
  entries of every biome (by `Field`), whatever the chunk holds.
- **A scatter of whole cells from a corner leaves the far sides bare**: `floor(chunk / spacing)` cells from a chunk's -X / -Y corner
  left up to a spacing on its +X / +Y sides empty of that entry (the forests' pines, 12.65 m every 250 m). It hid as a test's
  "too few near another chunk"; read each entry's spacing against the chunk (`RDWildCells28` stretches it with the rules on).
- **A drawn water reaches past its last wet sample**: a pine forest's path walked along a river's bank with every point dry by the
  world's sample, and lay under the river's drawn water in the picture. A thing that must stay dry keeps clear of the water by its
  width and a margin (a trail: 2.5 m either side), sampled across it.
- **A rule given only to some entries misses the plants of the others**: the trails' path rule was on the trail biomes' entries, and a
  boreal path still had the cold steppes' bearberry and the moorland's heather on it, blended in from next door. What a new feature
  keeps clear, it keeps clear of every entry (a default by kind in the chunk for the entries with no rule of their own).
- **A rule written in shared data runs whatever the feature's switch**: the trails' keep-off as `layers28.json` path rules also
  thinned those entries along every road and track with `rd.Trails28` 0, and made them neighbourhood entries. A feature's own rule
  sits behind its own switch (the chunk's keep-off by kind), so the switch off is the world as before.
- **An A/B of a switch that changes two things measures neither**: the trail's contrast with `rd.Trails28` 1 against 0 could pass on
  the plants taken away with the ribbon drawn invisible. The ribbon is pictured hidden alone (`rd.TrailRibbons28` 0) as well.
- **A picture's measure reads the HUD too, and one measure misses a look**: the side boxes of the trail's pictures took in the HUD's
  panels and read darker than the middle with no trail at all; with the HUD hidden, brightness alone read 0.05 across a trail plain in
  the picture and up to 0.45 across grass with none. The trail is grey where grass is green and smooth where a forest floor is mottled:
  measure each way it differs, each against itself with no trail.
- **A test of agreement between chunks must be able to fail**: two orders of making gave the same instances even with the margin's
  code taken out (each chunk is a function of the world). Judge the margin by pairs across an edge, measured.

## The list of 2026-12-14 (PR 4: the jungles, the relief, `RD/RDList28b.cpp`, `888 world28`)

- **A biome is appended, never inserted**: `887 data` lays the biomes in the json's order and every cell, river and place keeps a biome's index; a biome put among the others would renumber every one after it. `FRDWildWorld::Biome(Name)` returns 0 (the first biome) for a name the table lacks: a rule for a new biome asks `BiomeIndex.Find` and keeps the old choice when it is missing.
- **A new feature added after the old ones keeps the old ones' draws**: the jungles' streams are sources appended after every other river's and their hashes salted apart (`Seed + 2801u`...), so the rivers of before keep their sources and numbers; the lakes take the jungles where they took the meadows. Their courses do not all stay: `MakeRivers` traces them over `LandHeight`, and the meadows', savannahs' and jungles' new relief turns a river through them (PR #265's review); the save's version is why that is no fault. **A version bump clears every list kept by the old world's ids**: `DropOldWorld` had not been told of lists 16 and 22 (the attuned mouths, the towers' keys and climbs, the caves' maps, contracts and rescued, the towers found): a mouth attuned in the old world was found again every tick.
- **Relief by region goes in both heights**: the swales and drainage lines are one function (`SwaleDrain28`) called by `LandHeight` and `Sample`; one of them alone is a seam between her feet and the drawn ground.
- **Measure the world before against the world after in one probe**: `RDWildProbe -NoWorld28` takes the jungles out and puts the meadows' and savannahs' relief and the savannahs' channel rule back as they were (the jungles must be the table's last biome).
- **`890 fauna` writes the wild animals anew**: the herds' farm animals (`926 fauna`) and the Tripo hare (`915 level`) went with it,
  and `926 scenery` stopped on a herd that was no wild animal. A biome's animals come from `887 data` too; after `890 fauna` run
  `926 fauna`, `915 level`, `933 level` (the horse `915` sets) and `929 animals` (the pens `915` sets).

## The list of 2026-12-14 (PR 6: the ground's new layers, `RD/RDList28d.cpp`, `888 ground28`)

- **Pictures under DLSS take the editor down**: a `HighResShot` at another size than the window's and the base colour buffer's view
  (`ShowFlag.VisualizeBuffer 1`) each failed the DLSS plugin's assertion (its screen percentage method not `TemporalUpscale`). The
  user's choice is DLSS Performance (`Upscaler=4`): take such pictures under TSR by `rd.Upscaler 0` (for the session, never kept;
  `SetUpscaler31` writes the user's setting) and set the found mode back (`888`'s `basecolor_shot`).
- **A layer that keeps the world's hue is seen in its grain, not its brightness**: the ground material takes a texture's detail
  against its own average and the colour from the vertex; the tilled soil moved a field's base colour 0.5 and its grain 10.6 %.
- **Weights carried by the vertices are interpolated by the triangle**: a value meant per field (its crop) read between two
  vertices is a third value. Write it times its weight and divide by the weight the pixel reads: a vertex off the field adds
  nothing. Copying a neighbour's value fails at a vertex that touches two fields.
- **A layer following a biome's blend has no edge**: the canopy and the jungles' share change over hundreds of metres, so a
  layer's edges near her are roads, fields and water, under 8 m wide in a forest. A finder of edges says why it refused
  (`RDWildProbe -Ground28Find`): the offline probe answered in two minutes what three rounds in play had not.
- **A biome's own layer share is not a layer over a point**: the forests' mud is 0.1 and the jungles' 0.2; a picture spot refused
  at mud over 0.1 refused every forest and jungle. Refuse where the new layer gives way (0.3).
- **`rd.GoToBiome <biome>` is not the biome alone**: for the jungles it lands where their share of the blend is 0 (at most 0.76
  within 6 km). A test of a biome's look finds its point by the share.

## The list of 2026-12-14 (PR 7: decals in the wilds, `RD/RDList28e.cpp`, `wild_decals28.py`, `888 decals28`)

- **A marker line is no log entry of the thing it names**: "RDDECALS28 final compile of <name> (a 'Failed to compile' after this
  line is real)" names the material and holds "Failed to compile": a reader of failures by name took every look's own marker as its
  failure and refused all of them. Leave the marker out of what is read.
- **A material's blend mode before its domain**: set to the deferred decal domain while still opaque, a new material compiles once
  and logs "Failed to compile" (the domain takes only the translucent blends) though its final compile passes.
- **Judge a decal on the base colour straight down over it, by blocks**: from her camera 9 m off, a decal is a strip near the top
  of the picture and the grass in the wind changes the band round it as much. On the base colour per pixel, the same picture taken
  twice changed in 20 to 40 % of the pixels (the ground's fine texture moves by a pixel); the means of 16-pixel blocks changed in
  none, and every decal in 8 to 32 % of them.
- **A keep-off padded by a decal's size refuses what stands beside it**: a farmstead's gate is by its yard buildings, and every gate
  decal padded by its own size stood on a floor. Pad by what the decal would draw on: only the ground takes them.
- **A cap test must reach the cap**: eight times the candidates wanted 51 against 160; the test lowers the cap instead.
- **A test that counts what the code visits cannot see what it missed**: the receivers' count read the chunks and characters the
  sweep visits, and passed while the road signs and the generator's posts took the shoulders' decals (PR #268's review). Read the thing
  in the world: every primitive whose bounds meet a laid decal's box.
- **A feature that reads another's output sits behind that one's switch too**: the trails' decals were laid with `rd.Trails28` 0.
- **Merged roads keep both lines**: anything laid per road (signs, decals) takes a point on an earlier road's line as that road's.
- **Leave a primitive the size of the world alone**: the sweep that turned decals off on the generator's own primitives near her
  took in the sky domes (400 km), and two of four runs then ended on Lumen's mesh-card OBB assertion. With anything over 2 km across
  left out, the next run passed. A test's world scan skips them too (no thing on the ground).
- **`UMaterialInterface::GetMaterialResource(ERHIFeatureLevel)` is final and returns NULL**: ask by the shader platform
  (`GMaxRHIShaderPlatform`), which the material and the instance override.

## The list of 2026-12-14 (PR 8: wind in the trees and tall grasses, `RD/RDList28f.cpp`, `977 wind`, `888 wind28`)

- **A pack that is driven can still be still**: Wildlands' foliage master fades its own wind out at "Wind Distance" (meters), and the
  pack's pines set it to 9.4 m, their bark to 0. Driving its collection moved nothing past 9 m. Read a driven material's own limits (a
  parameter's description in the function says what it does: `AssetExportTask` writes a material function as text).
- **Motion is measured where nothing else moves**: lit, per pixel, TSR's jitter, the clouds' light and the rain changed 20 to 29 % of
  the plants' cells with the sway off. On the base colour with `r.AntiAliasingMethod 0` (and `rd.Upscaler 0` for the session) a still
  plant changes no pixel. Put both back in a `finally` with no `yield`.
- **A filter written for one kind of picture throws out the signal in another**: the lightning rule (the rest over 30 %) dropped the
  storm's moving pairs on the base colour, where there is no lightning and the swaying crowns spill past their mask.
- **A sway is sampled at many phases**: three pairs 0.5 s apart read the storm under the light wind in both places; eight pairs'
  mean read it 1.6 times over.

## The list of 2026-12-14 (PR 9: the farms, `RD/RDList28g.cpp`, `977 farms,farmyard`, `888 farms28`)

- **The ground draws rows of its own**: a broadcast crop sown on a jittered grid still read as rows from above, because the ground
  material paints furrows along the field's way under every crop. The game tells the material which crops have none
  (`MPC_RD_Farms28`); a picture straight down over the field is the measure (its columns' repeat at the rows' spacing).
- **A sample of every n-th plant cannot see a row's wander**: the neighbours along a row were never both sampled. Sample whole
  squares larger than the wander's scale (30 m against about 9 m) and smooth each row before measuring it.
- **A plant scaled to a height takes its width with it**: a 5 cm ground flower 50 cm across scaled to 45 cm lay as a flat disc
  1 m across, read as a puddle in the pictures. Cap the width, and look at the edge plants in a picture, not their counts.
- **A farmhouse's roof has no collision**: a trace up from inside one meets nothing. A stand point in the open is judged by the
  walls round it at chest height and a clear line to what it pictures.

## The list of 2026-12-14 (PR 10: grasslands and meadows, `RD/RDList28h.cpp`, `977 meadows`, `888 grass28,meadow28`)

- **Read a mesh's three sizes before laying it to a height**: `SM_CommonYellow` is 5 cm high and a metre across; laid to
  0.35 m (a scale of 7) it stood as yellow discs 7 m across. A ground flower is laid at about its own size.
- **A curvature rule's depth is the ground's**: the plains' rises and hollows are 1 to 5 cm at 8 m. At a depth of 0.35 m
  every point read as flat, and the tall grass's share on the flats was the ground's (0.352 against 0.341). A rule meant to
  tell a rise from a hollow takes a depth about the ground's own (6 cm).
- **Every base-colour picture compared with another is taken still** (`w28_still`: TSR, anti-aliasing off, the sway off):
  with the jitter two pictures alike differed in 10 to 45 % of a band's pixels, and a meadow's cover read 0.31 that was
  0.084. Take the first picture again until two agree, and count only what they agree on.
- **A box 90 pixels wide at 5 m is one tuft**: the cover read 0.41, then 0.03, from one plant moved by its lean. Read a band
  across the picture.
- **A dispersion index needs plants enough in a square**: on 8 m squares with 0.3 plants each, patchy flowers read 1.0 to
  1.3, as if random. On squares the size of the patches (16 m against the noise's 20 to 24 m), and with the patches dense,
  2.2 to 4.4.
- **A picture's control is the same box twice**: a box beside the tree moved with the grass and the clouds (4.6 against the
  tree's 9.0). Picture it shown, hidden and shown again, and judge the change against the two shown.

## The map's teleport to any mark (the list of 2026-12-17's PR 5: `RD/RDList29d.cpp`, `888 maptp29`)

- **A mark's place is not always ground she can stand on**: a lookout and a landmark stand on hilltops and crags; within the rings round them (and 200 m out) no point was dry ground she can stand on, and both were refused ("nothing to stand on"). The search goes out to 1000 m and says how far it went; the test's limit follows that distance, so a far landing is reported, not hidden: read the `searched_m` beside a pass.

## The forests (the list of 2026-12-14's PR 11: `977 forests`, `RD/RDList28i.cpp`, `888 forest28`)

- **A control must meet what it controls for**: a capsule swept 15 m beside the forest path, to show the sweep meets
  trees, crossed none in two forests (a 24 m line 70 cm wide meets 0.6 trunks at their density). Swept through the
  nearest trunks, it met every one.
- **The curvature rule's depth is the forests' too**: at 1 m deep the hollow rule moved the pines nothing (1.05 against
  1.04), the forests' 20 m hollows being 15 to 50 cm; at 0.3 m and 0.7 strong, 2.7 against 1.1.
- **A band near the trees is a small share of a circle**: within 2.5 m of a sparse autumn forest's trees, a 40 m circle
  held 6 undergrowth plants and a 60 m one 13; read over 80 m (and the trees with it), 20.

## The savannahs (the list of 2026-12-14's PR 12: `977 savannah`, `RD/RDList28j.cpp`, `888 savannah28`)

- **Look at a mesh's size before raising its density**: the docks' two tall dry grass forms were wisps 40 to 100 cm
  across of 73 and 194 vertices; five times their density covered 4 % of the ground 5 m off. List the candidates by
  their bounds and vertices (`probe_drygrass`'s way) and take clumps.
- **A place at a biome's edge measures the next biome**: the first trail lay where the savannah was under 0.8 of the
  blend; not one of 900 random points was savannah alone and the grasslands' gorse (the same mesh, no savannah rule)
  stood in the disc. Seek the place from a biome's heart and count a mesh another biome lays only on the biome's ground.
- **A hidden instance at scale 0.0001 is not invertible**: its axes' squared length is the engine's SMALL_NUMBER. The
  blood's hidden drops made the renderer's InverseFast ensure and Lumen's mesh cards' box assertion ended the editor
  twice; `rd.Degen28` (a scan of the game world's primitives, `RDDEGEN28`) named them. Hide at 1 % or by visibility.

## The jungle (the list of 2026-12-14's PR 13: `977 jungle`, `RD/RDList28k.cpp`, `888 jungle28`)

- **A table's density is the biome whole**: at a point chosen for its water and steep ground the jungles were 0.72 of the blend and a fifth of the land steep, where the ferns and the understorey keep off by their own rules. Read a layer on the ground its rules allow, against the table times the biome's share there.
- **List 7's densities read as a park for a jungle**: 13 to 32 trees a hectare. Judge a biome's density in its picture, not by the table's first values.
- **A whole picture's change hides a small effect among leaves**: two pictures with the mist differed 0.3 to 1.2 grey levels (the leaves' own sway, TSR's jitter), as much as the mist. Take the pictures with the sway and anti-aliasing off, and read the effect in its own boxes on the screen (`j28_fx_boxes`). A box's change is not the effect seen: look at the crop.
- **A picture without the effect taken after the two with it reads what moved meanwhile** (PR #274's review): the mist's "2.0 levels" were clouds and leaves moving in those seconds. Take a fourth picture with it after, and count half the first against the last as noise (the one without it is half way): the mist then read 1.83 against 1.23, NOT SHOWN, and the shafts plainly seen 2.4 against 0.4.
- **Where an effect's component stands is not where it is drawn**: the shafts' component is at their middle; a box from it up missed them.

## The list of 2026-12-17, PR 4: locks, witnesses and the villagers' steps (`RD/RDList29c.cpp`, `888 lockwarn29,witness29,steps29`)

- **A distance is not hearing**: `AlertWildFolk14` gave every person within 30 m of a lock the sound by a plain 3D distance, asleep in bed behind two walls. Hearing is traced from the lock to the ear on the wild pieces' collision. A multi trace on object types takes a block as a touch and gives every shape it enters, and a line that starts inside a piece misses it: trace both ways, merge hits nearer than a wall's thickness into one wall, take the more of the two.
- **A test's listener stands where the game says he notices**: the warning step puts the farmer where `get_wild_hear29` or `wild_sees_her14` say he would hear or see her, not at a bare 10 m. An older step whose listener the new rule silences runs with it off: `locks14` puts a listener 15 to 27 m off with no line to her, who hears a pick only by the rule before.
- **An open case looks out through the doorway** (d29d, g29b): on 10-degree rings no spot heard the box through its building's doorway, and at 18 to 22 m none heard a box in a back room whose clear lines stay in the house. The step tries the doorway's own line in 1-degree steps first, takes the farthest spot 4 to 28 m off with no wall, and puts an ear inside a house over its floor, traced down, not the ground's height (h29a).
- **Choose a place where the fault can happen** (d29d, g29b): the nearest farmstead's one-step flight was never walked into; the abandoned villages' flights had one person each with no home, who never came near them; the six villages nearest Brokenspire recorded no flight. A lived-in place with the most steps first.
- **A swept walk is not where the fault is** (h29a, i29a): the walk home is swept against the cubes, so with `rd.Steps29 0` a walker stopped at the flight and was put in after three tries; the evening showed nothing. The morning's door point (unswept) was watched too, and showed nothing (the household out 86 cm from the foot). Not reproduced is NOT SHOWN, recorded, not a failure of the fix.

## Resistances in the wilds (the list of 2026-12-17's PR 15: `979 resist`, `RD/RDList29n.cpp`, `888 resist29`)

- **A hit that kills measures nothing after it**: round h29b hit each monster with 100; the named kinds, laid at 60 times their health, matched, but the wild ambusher (a tier-1 Rat, 40 hit points) died on the first hit, every later one read 0, and the contract's check (0 x 1.75 = 0) passed on the dead Rat. The step heals the monster to full before each hit and hits with at most 0.3 of its health (1.5 weak x 1.75 a contract's stays under it); a hit counts only with the monster alive and the hit taken off whole, the contract's only with hits over 0.

## Lava (the list of 2026-12-17's PR 13a: `978 volcano`, `RD/RDList29l.cpp`, `888 lava29`)

- **A pool's radius is not its edge**: a lava pool's edge wanders 0.82 to 1.12 times its radius (`LavaPoolR29`). Round h29 stood her at the found radius (7.39 m) plus 1.3 m for the heat; on her side the lava ended between 5.7 and 7.4 m (the off run's monster in it at 5.67 m, out at 7.37 m), the heat's ring 2 m in met no lava, and `edge_heat` failed (`test_h29b.json`). The test walks out from the middle in 10 cm steps to where the game's own share under her falls under 0.5 (6.7 m in i29) and stands 0.65 times the heat's reach past it, recording the edge, the ring's inner point and her feet over the ground. Find an edge by the rule that decides it, not by the number that made it.
- **A check that passes when there is nothing to check measures nothing**: the ribbons' condition passes when no river lies within 500 m, and i29's place was a pool: no ribbon was counted. A pass on such a check is reported as not measured.
- **A switch set live is not the world before**: `rd.Lava29` 0 in play turns off the ribbons, lights, harm and steering, but the pools stay dug in the ground (made with the world at Init); the world as before is one made with the switch at 0.
- **PR #290's review**: a pool's bank eased back to the ground within a fixed 12 m was a wall round a pool on a slope; it is the ground cut to a line no steeper than 19 degrees as far as the ground stands over it, and a pool is made only where that line meets the ground within its reach (`888 lava29`'s `pool_banks` reads the ground's steepest step round the nearest pools). A monster standing in lava saw every way ahead as lava and walked backwards: it walks out the nearest way (`RDL29lWayOut`), and the wilds' monsters are laid out of it (`LavaClearCm29` in `SpawnWildMonsterAt` and `SpawnWildMonsters`). The harm reads the rivers' and pools' shares alone, as the monsters are kept out of those alone (the gullies as before). A place that spreads keeps its footprint off the lava by the distance to the rivers' segments and the pools' circles (`LavaNear29`), not one sample's share. A layer's ribbons and lights go with `WildDropAll`, with no pawn and inside a town's walls.
- **A harm whose path takes no type names it round the call**: `HurtByTrap` takes no damage type, so the burn notes Fire in a scope (`FRDHitTypeScope29`) round it; a resistance must read the noted type there. The quiet walk covers the new harm too (`WildTest.AggroWas`: spared), as every harm to her.

## The wilds' floats (the list of 2026-12-17's PR 3: `RD/RDList29b.cpp`, `888 float29,logs29,croft29`)

- **A branch's own simple collision is a few hulls round its thickest limbs**: d29c walked through `SM_Branch_medium2` "solid by its shape" 11 cm from its middle. A branch takes a hidden box over it (0.85 of its mesh across, its whole height); a log or a trunk its own shape.
- **A piece is laid by more than one path**: the abandoned camps' tent designs (list 18) lay their branches through `LayRuinPiece`, which never asked the logs' rule that `LayWildPiece` asked, and she walked through them (d29c). Hook every path that lays the kind.
- **Plants laid on the 2 m ground stand over a coarser chunk's chord**: on chunks drawn every 4th vertex the grasslands' bushes stood up to 58 cm over the drawn ground; seated on the surface as drawn (and back when it is drawn whole), none over 15 cm. Measure a plant against the ground drawn under it, at every level of detail.
- **A log under her step height shows nothing with its switch off**: a 25 cm branch is stepped over either way (d29c). The off walk takes the tallest walked.
- **A mesh's origin is not its body**: `SM_Hay`'s origin lay outside the barn while its box lay on the barn's floor; asked "in a building" by its origin it was judged against the slope under the raised floor, "hanging" 71 to 103 cm (h29a). Ask by the box's middle, and count where the two disagree.
- **A barn's things stand on its floor, not the ground outside**: g29a read a barn's hay and trough 60 to 100 cm "hanging" over the slope the floor stands over. Judge what is inside a building by what holds it up.
- **A parser that asks a field more than the line has reads nothing**: croft29 asked 13 fields of a 12-field piece line and read no pieces (d29c). Count what was read before judging it.
- **A child component does not die with its parent** (PR #289's review): `USceneComponent::DestroyComponent` hands a component's children to its parent (or detaches them), so a hidden box attached to a branch stood on, solid, where the branch was destroyed. Whatever is hung on a piece is destroyed by the one helper every path calls (`RDDestroyPiece29`), and a copy of instances' places (the plants' boxes) is made again by whatever removes or moves the instances.
- **A fault not reproduced is NOT SHOWN, not a failure** (round i29): neither Tobin's Croft found floated with `rd.Croft29` 0, both on flat ground. The step says NOT SHOWN and the fixed case's checks stand on their own; the report says the user's fault was not reproduced.

## The marshes wet (the list of 2026-12-17's PR 11: `978 water`, `RD/RDList29j.cpp`, `888 marsh29,waterfx29`)

- **Water dug into the drawn ground alone is under the walked ground**: list 28's marsh pools dipped `Sample`'s height only; round the test's marsh its walked ground stood 0.10 m over the drawn and no pool showed within 120 m. A water's bed goes into `LandHeight` too (the roads, rivers and collision follow it); the test reads the walked ground against the drawn (0.0 m now).
- **A switch read when the world is made changes nothing in play until it is made again**: `rd.Marsh29` is stamped into `FRDWildWorld`; the test makes the world and its chunks again each way (`SetMarsh29World`), and every cache built from the world keeps what it was built with (the decals' kinds are made again when `bMarsh29` changes).
- **Alive is not seen**: the river's stream (2 alive) and the hot spring's steam (1 alive) stood at their places and did not show in their pictures, where the fall did (3.07 grey levels in its box against 0.4 of noise). Count an effect alive where its rule puts it, then read it in its own box on the screen.
- **PR #283's review**:
  - **An effect let go plays out**: a pool that hid a component at once and gave it the next want cut every rain ring off (their keys were the 0.35 s slot, so each look let all go) and popped falls in and out as the nearest-N cap moved. Deactivate and let its particles die (`IsActive` holds until they have: a component is free only then), spawn short ones from Niagara's own pool, and keep a playing one until a newcomer is clearly nearer (15 %).
  - **A switch read as the world is made is part of the save's world**: the pools move the rivers, lakes and roads, so a world made without them is another version (7), written as such and dropped on a load where the world will be made the other way.
  - **A flag workers read is flipped with no job in flight**: the test's flip waits (`TryFlipMarsh29`: no chunk, regrid or far ring asked meanwhile, the jobs out marked stale), then drops the chunks and makes those round her again; what Init made keeps the world's own setting.
  - **`put(z=)` places her middle 100 cm over z**: "dropped 2 m over the face" at `facez + 100` had her feet about 1 m over it. Put her feet where the step says (her half height read from `capsule_component`) and record their height.

## The volcanoes' ash and burned land (the list of 2026-12-17's PR 13b: `978 ash,burned`, `RD/RDList29x.cpp`, `888 ash29,burned29`)

- **A biome's nearest ground is its edge**: `rd.GoToBiome volcanoes` put her where the volcanic share was 0.484 (round i29c); the ash fell there (8 components, 2000 particles) and the step's "in a volcano" failed. A step that needs a biome's middle walks in from the command's point (`a29_inside`: rings to 2 km, a share of 0.75 wanted, dry, out of the lava, clear of the towns) and reads the game's own share where it stands.
- **A village's square is a terrace's pad**: `BurnWildPlace29` refused every beam on a terrace (`Terrace > 0`), and a village's beams fall 3 to 14 m from its middle, on its square's pad (24 m across, `Terrace` 1): Grayholt laid none (i29c). Refuse only on the ramps and wall bands (0 < `Terrace` < 1), and record the draws and refusals by reason (`beam_tries`, `beam_ramp`, `beam_other`).
- **A crash that names nothing is given the means to name it**: round h29c ended on the renderer's DoubleFloat origin and InverseFast ensures (a primitive's place not finite or a scale near 0) 1.7 s after the loading cover lifted in Brokenspire, before the step had moved her and before any of the new code had laid anything. Every effect spot, fire spot, light and lava ribbon is refused when `RDLaySane23` refuses it (logged once), and the steps run with `rd.Degen28` 0.5, so a recurrence names its primitive.

## Loot tied to each place (the list of 2026-12-17's PR 19: `978 placeloot`, `RD/RDList29o.cpp`, `888 placeloot29`)

- **A chest's things come from more than its place's part**: round h29d read a Rune Blank in the cave's old-string chest and the aerie's own-list chest as off their lists; it was PR 23's ward find, added after the place's part on a stream of its own, and the place's line read back (`GetLastPlaceLoot29`) was right both ways. Judge the part alone: the step turns the later finds' switches off while it runs (`rd.Potions29`, `rd.Wards29`, `rd.Rewards29`) and puts them back after.
- **A stand beside a chest is not F's reach**: the ice cave's chest named nothing to F from 1.1 m on its +X side, and her place was not recorded. The step tries eight stands round a chest, stops her, reads her place back and presses F only within F's reach (180 cm in plan, 210 in height), recording every try.
- **FLUX paints a floor under a pale thing on a dark ground**: on charcoal every seed of the sea salt, the holy water and the carved stone had a floor shadow joined to it; on white the cut took the pale grey stone with the ground. The pale ones are painted on white, the stone made dark slate, and the prompts name what is wanted, never a word, a letter, a coin's legend or a maker's mark (`art29.json`).
## The peaks (the list of 2026-12-17's PR 12: `978 peaks`, `RD/RDList29k.cpp`, `888 peaks29`)

- **A thing in her view's cone is not in the picture**: the cone is in plan. Of the three things boxed in round i29c the boxes of the plume 313 m off and of a flock 177 m off held only the slopes before her in all four pictures (the plume's under the near crest, the flock's the picture's bottom-left corner, its projection clamped), and that bare ground, averaged with the flock plainly seen, failed it. A box is screened only when the thing's middle is on the screen and the world's height along the line from the camera stands under it (`p29_targets`, `p29_sight`); the rest are NOT SHOWN with why.
- **Birds are specks, not light**: a flock 73 m off is 2 to 4 pixels a bird. Its box's cells' mean luma moved 2.06 without it, and the clouds drifting and the flock laid anew at the switch moved it as much (a "noise" of 1.89). Its dark specks (pixels 25 levels under their 9 x 9 neighbourhood) were 24, 20 and 20 with it and 0 without, the sky beside them 12 to 14 in all four (`p29_specks`). Read each box by its kind's own measure, never averaged with another.
- **A NOT SHOWN line belongs to its own check**: round i29c recorded "soaring bird: no mesh" with the eagle there and in her view: the line was the wingbeats' check's else. Write each NOT SHOWN under the condition it names.
- **A gust in a library is a loop**: measured in 0.25 s windows, its gust files were steady wind (The Sound Guild's mountain wind 33.8 s within 2.2 dB, no swell 3 dB over its 8 s round; Stormwave's icy mountain wind 18.6 s within 2.5 dB; Quest Game's forest gusts 79 s within 4.4 dB, 9 % of its power over 2 kHz from its trees' rustle). The peaks' gusts are 5 s cut from the treeless mountain wind, faded in over 1.6 s and out over 2.4 s. Measure a sound's envelope before taking it by its name.

## The wilds-only enemies (the list of 2026-12-17's PR 21a: `980`, `RD/RDList29r.cpp`, `888 wildfoes29`)

- **`str()` of an engine enum is not its name**: `979 resist`'s `tname` took the part after the last dot of `"<RDDamageType.FIRE: 4>"`, "Fire: 4>", so no kind on any map was given the Tier resistance of the blow, shot or beam magic it deals (0 of 146 in `monster_resist29.json`). Read the value's `name`.
- **A helper that mutes and restores must not store its own muted values**: a second `quiet(True)` before its `quiet(False)` kept the muted 0 and 1 as the values to put back; `wildfoes29` and every step after it ran with the noticing at 0 (no blow from any of the 33 kinds; `giants18`'s giants never hunted). The values are kept only while they are not the muted ones.
- **A `VisibleAnywhere` property is read-only to Python**: setting `bHunting` failed, and the kinds never turned on her. The step uses the game's own noticing from 12 m and strikes a kind lightly (any blow from her sets its aggro) only when it has not turned on her in 2 s, and records that it did.
- **A test that lets her die measures the next thing somewhere else**: the tier-25 demons' first blows (291 to 335) killed her 140 hit points; she came back to life in Brokenspire 79 km off and the next kind was laid by her body, pictured at 1 frame a second and hunted nobody (round i29f). Her top is raised for the step (`LastingHealth15`, put back), a death is waited out and fails its kind ("her alive"), and nothing is measured where she does not stand at the biome's point.
- **Another PR's switch on the test branch changes what this one measures**: with PR 21b's behaviours on, the insect men were buried and the Infernal Archmage (15 m) stood 12 m off and shot without a step. `rd.WildBehave29` is 0 while the kinds are measured (its own step is `behave29`), a shooter starts 5 m past its range, and the wild folk are no monster's prey (`wild_folk_hurt14` off: the risen insects walked off after a passer-by). Each kind's branch and foe are traced for the next round.
- **An actor's bounds are not its body's height**: the Fire Dragon read 3251 cm by its bounds against its 1100 cm target and about 11 m in its picture. `giants18` reads the body's skinned vertices as drawn (`GetDrawnBottom`, the 99.8th percentile): 1240 cm.
- **A fixed way in meets what the dressing laid**: a tree of list 28's dressing stood on `giants18`'s -X approach (she stopped 417 cm from the giant's middle and her blow fell on nothing, before PR 21a too). The step takes the side whose way in is clear by traces at two heights and two widths.
- **A new kind takes its draws from streams of its own**: the swap reads salts 2901 to 2904 and 2911 by the place's id, the roamer's cell or the ambush's spot, so with `rd.WildFoes29` on every draw it does not take keeps its numbers, and with it off the wilds are as before.

## The bobbing bushes and the trees in step (the list of 2026-12-19's PR 4: `981 sway`, `RD/RDList30b.cpp`, `888 float30,sway30`)

- **Name the plant before changing its rule**: the boreal forest's violet bushes were taken for lupins (their biomes' tables); in play they were the highland moorland's heather blended in (`SM_HeatherFlower_01`, TheMessenger's `M_HeatherFlower_Master`: a noise added to x, y and z alike). The test lists the meshes near her (`bk_meshes_400m`) and finds a blend point of the biome with the plant's biomes when the biome's own table holds none.
- **A plant taken off its offset by one rule can be given it back by the next**: list 28's wind rule (`WildWindComp28`) runs after list 29's and turned the offset on for every plant whose material is in its set: the heather (54 of the volcanoes' 87 bobbing plants, all 26 of the boreal blend's in f30d). Read the component's own flag after every rule has run.
- **A pack's wind can sway every tree by time alone**: Wildlands' `MF_Wind_01` uses its per-instance random only to scale the sway and offset the branches by under a turn; its trunk's sines take time times the speed. `981 sway` adds the random to its time reroute ("Wind Global Speed"), so `Phase30` 0 is the pack's own sway again.
- **A correlation over less than a period is no phase**: 16 pictures 0.35 s apart spanned 5.6 s against the trees' 7 s period (`wind28.json`'s 0.9 rad/s), and two pieces of a slow sine shorter than their period correlate whatever their phase (ours read 0.39 with and without). 32 pictures 1 s apart now.
- **A storm's rain lies in the base colour**: its streaks cross every crown's box, a signal they all share (|r| about 0.3 at both phases against 0.14 by chance for 32 samples). A strip of sky over the crowns is the reference, regressed out of each series first.

## Every wild house with a way in (the list of 2026-12-19's PR 5: `RD/RDList30c.cpp`, `888 houses30`)

- **A house's inside hangs on its scale**: `FitWildHouse` gives doors, floor and furniture only at 0.75 of the mesh or more. A place that lays a house smaller (the hermit's hut's 0.6 of the table's 0.8) gets a shut facade. Check every json that lays `house` (POIs' props, ruins' and scenery's `p=house` parts) against that rule, not only the places' table.
- **A part laid by height is never fitted**: `h=<m>` scales the mesh to a height and lays it as a plain piece; only `wild=1` goes through `LayWildPiece` and the house's fitting.
- **The small points of interest are listed by a search of 1.5 km or less** (`GetWildPlacesNear`): a 30 km search found no hermit's hut. Search cells of 1.5 km round the kind's biomes.
- **A house on a slope stands on a plinth whose flight may come up beside its door**: a walk straight in from 3.5 m out met the plinth's wall.
- **A piece grown in place grows into what was measured round it** (PR #313's review): at its table's scale a scenery's house is 11 m high, not 4 to 6.5; the parts laid round the small one stood in it, and `FitWildHouse` deletes what was laid before it inside its room. Lay it after the place's other parts, on a spot searched clear of their boxes (each instance's), its uses, people and hazards; the census measures the overlap on the laid pieces, not on the search's own answer.
- **A piece laid by another path must not draw from the place's stream**: `LayWildPiece` drew its mesh again and moved every later part of the place. It takes the mesh already drawn (`Only`); the test compares the place's other pieces with the switch on and off.

## Effects that never end, and places that were not the ones asked for (the TODO's performance work, 2026-12-23: `rd.WaterFxEnd31`, `888 splash31`)

- **A pack's splash can loop**: Nature Water FX's systems play until they are told to stop. Her own splash still played 20 s after she had come into the wetlands' water and stood still, 5.1 ms of a 30 ms frame at 4K. Every effect fired once is told to end (`rd.WaterFxEnd31` for the water's, `rd.FxEnd31` for the rest). Spawned with auto destroy is not enough: a looping system never finishes.
- **A frame rate in a biome measures what she did on the way there**: she is put down in the water, so the splash was in the wetlands' reading. Wait for what the arrival fires, or look at the effects alive before calling a biome slow.
- **PowerShell's variables ignore case**: `perf_mistward.ps1`'s own `$placesFrom` was its parameter `$PlacesFrom`, so for every key also in list 16's first run, that run's place was used instead of the file named. The reports of lists 29 and 30 that say "over list 28's places" stood there on both sides; their comparisons hold, their named places do not. Name a script's own variables unlike its parameters.

## The shelters seen through (the list of 2026-12-24, PR 2: `983 shell`)

- **Outward normals are not a mesh's to be assumed**: 47 of 84 meshes of our own kit had closed parts inside out, unseen because each was looked at from the side that was right. `face_out.py` in every kit's `done()`; the scan (`shell31_scan.py`) from eight bearings before the import.
- **A copy of a mesh of a million triangles is not made in passing**: its Nanite build asked for 3.2 GB and waited for ever beside brokenspire. Look at the triangle count first.

## The volcanoes' plants (the list of 2026-12-24, PR 3: `983 plants`, `RD/RDList31b.cpp`, `888 plants31,trees31,plantlook31`)

- **Two rules that set the same thing must know each other**: list 29 drew the bearberry without its offset, list 28's wind set it again 80 m round her (138 of 138 mats). `RDFloat30Keep` is asked by both: a plant that may never have its offset is listed there.
- **Look at what is near the place, not only at its own table**: the floating bushes of the volcanoes' picture were a neighbouring biome's, blended in over the border.
- **`ObjectPositionWS` can be the component's for an instance** (`MaterialTemplate.ush`'s `bEnableObjectWorldPositionFix`): the trees of one mesh on a chunk swayed together, by none of the numbers of their places. An instance's own origin is `TransformPosition` of (0, 0, 0) from Instance to World.
- **Follow the thing in the pictures as well as its numbers**: 317 different combinations were counted by the rule while the trees drew others; the step's tracks of the branch tips against the rule's own sway found it.
- **`PerInstanceRandom` is drawn anew each time a component is made**: a tree's own numbers come from its place.

## The lava's look (the list of 2026-12-24, PR 4: `983 lava`, `RD/RDList31c.cpp`, `888 lava31`)

- **A circling flow draws rays**: a pool whose flow turned about its middle showed spokes from it. A pool drifts one way (a direction by its place).
- **A light over a glowing surface draws a star on it**: the lava's lights' `SpecularScale` is 0.
- **A flow's pointed end is a sharp turn**: the outline's sharpest turn alone failed a river on its tip (129.7 degrees); the step counts the turns over 45 degrees and allows two.
- **A repeat is measured along the flow**, from straight above, as the strongest autocorrelation at 1.5 to 25 m; the eye finds tiles on a slope's picture that are not there.

## Two lands and three kinds of village (the list of 2026-12-25, PR 2: `985 biomes`, `RD/RDList32a.cpp`, `888 world32`)

- **A biome added by a rule after the others changes only what asks for cells after it**: the rivers' sources and lakes drew from the cells and changed number across the continent; they ask `CellBiomeOld32` (the cells as they were).
- **A biome's name is a rule**: names containing mountain, volcan, canyon, forest, pine or caldera are caught by rules that look for the word.
- **A table's rows are given, not the table**: `985 biomes` adds the two names to the rows the json gives them and leaves the rest of the level's table; an earlier stage run again afterwards writes the names itself, and `985 biomes` says "0 rows given".
- **`985 biomes` needs the plants' first run**: the steppes' foliage names meshes that `985 plants` makes; run alone on a level without them it fails.
- **What a village is, is decided before its houses**: a kind that asks for a landmark must be known when the house slots are cut, or the landmark stands on a house.

## What a monster can do (the list of 2026-12-25, PR 6: `RD/RDList32b.cpp`, `888 bodies32`)

- **A long beast is not its capsule**: aimed at its middle, a blow at its head missed and its tail passed through her. Distances are asked of balls on its bones; the capsule stays its only collision.
- **A rule for a few kinds is a field, off by default**: 80 kinds share the monster's code; the test asks an old kind the same questions as before.

## The Mesozoic plants (the list of 2026-12-25, PR 3: `985 plants`, `blender_numpy/plants32.py`, `888 plants32`)

- **`985 plants` runs before `985 biomes` on a level that has neither**: the biome's rows name its meshes. After it `944 nanite_wild`, `927 collide fix`, `869`.

## Vehicles that fight (the list of 2026-12-25, PR 12: `RD/RDList32d.cpp`, `888 junkcars32`)

- **A vehicle's numbers come from its model**: its turning circle from the wheelbase and the widest steering, its muzzle, its seats and its hit boxes, all measured by the kit's script and read from its json.
- **`unreal.Box` takes the corners alone**: `is_valid` is no argument of its constructor in 5.9; build one with `import_text`.

## The wasteland's creatures (the list of 2026-12-25, PR 10: `985 wastefoes`, `888 wastefoes32`)

- **A look's name ends in its letter**: the second coat of a kind is a kind of its own (`<name>_B`); a table by a kind's name (`979 types`) must find it under the first's.

## Gunmen (the list of 2026-12-25, PR 11: `RD/RDList32f.cpp`, `888 survivors32`)

- **Cover is asked, not placed**: 24 ways round it are traced to what stands within 12 m, and the ground behind each thing asked; a place that hides its chest and has a step to a side that sees her is cover. Twenty points at fixed distances missed a wall 5 m off; a hill far off is no cover. At most 500 questions a look.

## Villages of a kind (the list of 2026-12-25, PRs 13 to 16: `985 villages`, `RD/RDList32e.cpp`, `888 village32,walkers32`)

- **Run `985 villages` after `916`** (which writes the houses' tables), then `951 windows`, `887 symbols` (`blender_numpy/wild_symbols.py` first), `869`.
- **The cities' walkers walk lanes, not a town's tiles, in a village**: `ARDWalkers31::InitVillage32` takes the lanes; one village's at a time.

## The two lands' places (the list of 2026-12-25, PRs 8, 9, 17: `985 steppes,waste,things,regions`, `888 steppes32,waste32,regions32`)

- **Run `985 steppes,waste` again after `926 scenery`** (it writes the scenery's kinds and pieces anew), `985 regions` after `920 events` and `939`, `985 things` after `985 survivors`.
- **A place's box takes its lines apart at ";", a use's things at ","**: a loot line written with commas is one unknown item.
- **A kind appended for one biome alone moves no other biome's place**: each place's kind is drawn among its own biome's.

## Herds, packs and hordes (the list of 2026-12-25, PRs 7 to 12: `RD/RDList32c.cpp`, `HerdKinds32`)

- **A group is a function of the world's seed and the clock**: where it stands is asked, never stored, so it can be drawn on nothing, tested offline and left behind. Its bodies are laid one at a time, never on the frame she arrives.
- **`985 dinofoes`, `wastefoes`, `survivors` and `junkcars` after `951 giants` or `980 monsters`**: those write the monsters' tables anew. The kinds have tier 0 and the wild band 99, so no dungeon and no other draw takes them.

## The two lands' places, forts and villages (the list of 2026-12-26: `986`, `RD/RDList33b.cpp` to `RDList33f.cpp`, `888 places33,windows33,forts33,village33`)

- **The wilds' pieces are WorldDynamic objects** (their components are movable): a trace that asked for WorldStatic alone went through the fort's walk and towers to the ground, and its riflemen stood in the yard. Ask for both kinds, and test a post by its height.
- **A switch is asked wherever a found thing is listed**: with `rd.Places33 0` the marks were not made, but a place found before stayed in the list of known places and was drawn from there.
- **Numbers from a hash of the place collide**: two houses of one village had 0.900 and 0.883 and the same fire. Things that must differ from their neighbours are numbered in order, a golden step apart.
- **Count how many of a kind took the new form**: the big fort passed its own checks while 5 of 25 cells had taken it. `RDWildProbe -Forts33` counts them offline with the reason for each refusal.
- **Several shares multiplied together go lower than any of them**: a forge's window drawn from its own brightness, its own dimming and its own contrast came out nearly black where all three fell low together, and the seven pictured burned at 0.56 of the old. Look at the lowest of many, not at one that came out well (0.89 now).
- **The same moving thing is pictured twice at once**: the window looked at again after seven others, 40 s later, was not like itself (its smoke drifts 4 cm a second).
- **A far thing's stand-in is not for close by**: the camps' column of smoke, made to be seen from kilometres, was a pale cylinder over a chimney. Look at each effect from where she stands.

## Lava and gait (the list of 2026-12-28: `RD/RDList34a.cpp`, `RD/RDList34e.cpp`, `888 lava34,gait34`)

- **The engine's "last input" is zero once its movement has been asked for one**: a monster that thinks every third or fourth frame was given its last input again between (list 25), read
  from `GetLastMovementInputVector`. Where its movement component came before the generator in the frame, that was the zero just consumed: it started and braked to a stand each time and
  crept at 4 cm/s, or walked, by the order of the frame. Two runs of one test read 48 s and 1.2 s of walking. Keep what a thought asked for on the monster (`Repeat34`), and its movement after
  the one who gives it. When a measure differs tenfold between two runs of the same build, look frame by frame (speed and step) before blaming the test.
- **A look given an outline of its own leaves the rules behind**: list 31 redrew the lava, and the harm went on reading the old middle lines. When what is drawn moves, look for everything that asked the old place.
- **A body off the screen is not posed**: seven triceratops behind her were "a quarter of the frames without a new pose", and the ones in view had 0 to 7 %. Record whether a body was drawn, and count those.
- **"Gone" is for the dead**: a herd member whose place was in the water the moment it was to be laid was struck off for good, and a herd met drinking was one body of five. What cannot be laid now is asked again later.
- **A slope's feet are not at its middle's height**: a tyrannosaur's foot was "99 cm over the ground" against the ground under its body, metres away. Trace under each foot.
- **A stutter can have three causes at once**: the pose's rate, a clip's one threshold, and steering that gives the same way again. Record place, pose and clip by frame before choosing.

## The steppes' 138 kinds more (the list of 2026-12-28, PR 16: `987 dinos`, `RD/RDList34g.cpp`, `888 dinos34,herds34`)

- **Their rows are not in the generator's `Monsters`**: they stand in `DinoKinds34` with soft references, because a hard reference to each would load every mesh and clip with the map. Look a monster's row up by its name with `MonsterDef34`, never in `Monsters` alone: found there alone, a kind's hit points, blow and harvest would be the average monster's.
- **A row out of the table has no mesh and no clips** (they are null until the kind is loaded): `RDL34gRow` makes the whole one. Nothing outside `RDList34g.cpp` may spawn from `DinoKinds34[i].Row`.
- **A herd's kind is an index into the table, drawn from the world's seed**: the table keeps the json's order. A kind added in the middle changes who stands where, and a body she killed would be another's; add at the end.
- **Id ranges**: list 32's herds are under `0x1FFFFFF`, its tests from `0x3000000`; these from `0x4000000` (two bits for the part of the company), their tests from `0x8000000`. The save's keys are `18 << 40`.
- **What flies and swims is a component, not a monster**: it has no hit points and no collision, and is kept out of the ray tracing scene.
- **The water is asked through one function** (`RDL34gSample`), which puts PR 15's pools on the world's sample when `RDList34h.h` is there. A new question about the steppes' water goes through it.
- **A slip is read between two frames that follow each other, on a foot that stands**: the first run failed eight kinds of 28 for sliding. The frames in which a beast struck were left out of the rows, so two rows lay seconds apart, and a foot coming down counted as one on the ground. Read right, the same frames gave 0.10 to 0.33, and 1.0 for a body made to glide: try a measure on a fault made on purpose.
- **A dead beast's height is judged against its built height**: against its pose of a moment before, a bird that was grazing "did not lie down".
- **A body 15 m long laid level on a slope hangs at one end** (`TickLean34`): the dead lie along the ground, those on four feet stand along it. The living one's slope is asked at its feet: asked over a Brachiosaurus's whole length, neck and tail, it put a foot 36 cm into the ground.
- **An instanced group is registered when it is full** (`rd.PlantsFull34`, `RDDegen28.cpp`, `888 matrix34`): a chunk's plant groups were registered empty and filled in parts over frames, and the renderer's distance fields read places in them that were not there yet ("InverseFast ... non-invertible", 95 in one walk); now and then the editor stopped in `LumenMeshCards.cpp`. Three earlier lists scanned the game's own components and found nothing, because nothing of the game's was wrong. It was found by leaving kinds of thing out of the distance fields one at a time; the remedy by a step of a minute that tried ten, one after another, with the old way first and last. The first remedy thought of (sorting a group once) had seemed right and did nothing over the walk.
- **A beast's test place is asked what stands there**: the gentlest ground was a camp's (a dead sauropod lay on its awning, 2.4 m up), then a tree stood between a duckbill and her (205 frames
  walked, 1.5 m gained, no blow). The step looks for ground with no wild place on it, and traces the way from the beast to her. Look at the picture before blaming the beast.
- **Import from an editor started on the empty level**: brokenspire open holds some 40 GB and keeps it after another level is loaded; the import stopped before its first kind.
- **`987 dinos` is run in pieces**: it saves each kind before the next, skips those whose files have not changed, and stops by itself under 5 GB of free memory.

## The lush steppes (the list of 2026-12-28, PR 15: `987 steppes`, `RD/RDList34h.cpp`, `blender_numpy/plants34.py`, `888 steppes34`)

- **Water added to a world that remembers is a late layer**: `Sample` places the places and a save remembers them, so the pools are not in it. Whoever must see them calls `RDPool34Apply` (a sample) or `RDPool34Height` (a height) after the world's own; a new reader of the wilds' ground or water does the same, or its thing stands in a pool. What places places, roads and towns must NOT call it.
- **A plant's nearest grid point is not the plant**: the scatter asks the 2 m grid's point nearest a plant whether it is wet, and a fern stood a metre into a stream or a pool. The steppes' plants ask all four corners of their quad, and a pool at the plant's own spot.
- **A distance in a stretched frame is not metres**: "10 m from the pool" in an oval pool's own frame was 7 m along its narrow way, and a hidden cache stood in the water. Ask points of the land round the thing.
- **Two grids that ask each other divide exactly**: a pool gives way to the lake whose cell holds its own. At 270 m, which does not divide 1280, a pool would have been laid by one chunk and left out by the next; found by reading, no test saw it.
- **A lush land changes the old tests' ground**: beasts set 9 m before her stood behind trees, a biome's nearest point from the last test's place was its edge. Ask for a clear way, and run a step that measures a land's look from the town.
- **The editor at 2 frames a second was the card's memory** (11.6 of 12.3 GB, "geometry 'Ground' is evicted"), with the switch on and off alike: read the frame rate from the game itself (`-game -RenderOffscreen -RDPerf`), not after half an hour of tests.
- **The wilds' `compute_ms` is no measure of a rule's cost**: a running average of the workers' clock time over every chunk so far; one setting read 220 to 399 ms. `rd.WildTime34` makes the same chunks one after another on one thread, each setting in turn (`RDList34h.cpp`).
- **A job reads the switch once** (`StampSteppes34`): the chunk's ground, water, plants and decals are all made with the pools or all without. The probe's jobs are not stamped and have none.
- **A pool's face is one level, under its lowest rim**: the rim is asked all round before the pool is given; a hollow that has none is refused.
- **`985 biomes=foliage` and `887 data` write the steppes' row anew and drop the new entries**: `987 steppes` again after either, then `977 blend_off`, `977 wind`, `977 blend`, `981 sway`, `983 plants`, `944 nanite_wild`, `927 collide fix`, `869`.
- **The blend tints the foot of a grass, flower or reed with the ground's colour**: over water that is the bed's, so the lily pads are of the kind "bush".
- **The far forms of the plants are not imported**: Nanite has them. `plants34.py --nofar`.
- **Look at a rock from the far side of the lake, not only at its face**: near by the first outcrop was good stone; from 60 m its beds were level tiers of 3 m with a moss line on each, under a dome. The beds dip and the skyline is broken now, and a ledge takes its picture from above (from the wall's side it was drawn out in bands).
- **A mesh without its material is drawn flat grey, and nothing says so**: the pack `TropicalIslandBiome` lies one folder too deep in `Content`, so its meshes' materials point nowhere, and a stage that saved the meshes dropped them. The log is silent; the picture showed it (a grey banana plant in the wood). `987 steppes` refuses a mesh whose first slot is empty; ask it of every pack's mesh a stage takes.
- **A pack's tree made for the distance is a pole beside her**: two palms of 567 and 1,139 triangles passed every count and the material check, and at 4K by the lake one was a bare black pole across the picture. Read a tree's triangles before taking it, and look at a 4K picture from her own height where it stands closest.
- **A pack's light shafts are white sheets**: translucent and lit, in a dark wood they are hard bars. The steppes' are additive, unlit, faded at both ends, where they meet a thing and near the eye (`M_ST34_Shaft`).
- **The uncooked game can fall over while it compiles meshes** (the renderer's own shader bindings, on the 19th frame of brokenspire, seen once): run it again before looking for a fault of the change's.
- **A long hanging vine is several lengths of its picture**: one length stretched over 8 m had leaves as long as her arm. `hang()` in `plants34.py` lays a length every 1.5 m.

- **A test's open ground is asked for what stands on it** (the list of 2026-12-28, `888 junkcars32`): picked by its slope alone, the flattest spot had rocks on it: a war rig ran into them and two vehicles never saw her, and it read as a fault of the vehicles. The step traces the ground's lanes, names what it meets and takes the flattest free one.

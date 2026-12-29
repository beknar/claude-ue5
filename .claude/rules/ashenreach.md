---
paths:
  - "claude_ue5/Source/claude_ue5/RD/RDForge*"
  - "pipeline/unreal/894_*"
  - "pipeline/unreal/895_*"
  - "claude_ue5/SourceArt/ashenreach/**"
  - "claude_ue5/SourceArt/war_engine/**"
---

# Ashenreach and The War Engine (`894`, `895`, `RD/RDForge.cpp`, the forge plan in `RD/RDTownPlan.cpp`; the user's spec of 2026-11-07, `docs/ashenreach.txt`, `docs/levels/ashenreach.md`)

The city is a wilderness town on `brokenspire` with the forge plan (`FRDWildTown::Plan` 2 -> the generator's `TownPlan`, `bForge`; `bMid` the rules it shares with the holy city: a landmark at the town's middle over a dungeon of its own); The War Engine is `war_engine`, a Save As copy of `mistward_castle` with its own `DungeonKey`. Every rule is behind `TownPlan == 2`, `TownDungeons` or a level's own data: Brokenspire, Vel Morrath, the other towns and the castle are unchanged.

## A town's own dungeon (2026-11-07, generalised from Vel Morrath's)

- **One level property was one city's**: `CatacombsLevel` (and `TownPlan == 1` at four places) made a dungeon Vel Morrath's alone. The generator's `TownDungeons` (town name -> level, each city's script sets its own) and `CurrentDungeonLevel()` (Vel Morrath's `CatacombsLevel` when it is not there) say whether the town she is in has one (`HasTownDungeon`); the gate's walk-in, the teleporter's glow and `EnterCatacombs` ask that. `-RDTownGo=dungeon:<town>` goes down into a town's dungeon from where she stands (the packaged game's test).
- **The landmark is the castle's part**: the foundry is the town's `CastleBld` and its gate the `MistgateAt` / `MistgateNormal`, so `GetTownPlace("mistgate" / "castle door")`, `ReturnAt` and the town's map's mark work unchanged.

## Building it

- **An editor capture of a line-up comes out white** (SceneCapture2D from Python, orthographic or not, base colour or not): the editor viewport's own `HighResShot` with `viewmode unlit`, the camera set by `set_level_viewport_camera_info`, a segment of the row a picture, shows them (the scratch probe `lineup.py`).
- **A kit's stone has several slots** (House Forge's walls: grout, rocks, wood): a piece's `Material` replaces them all, so a tint is a copy of one slot's instance (`MI_Forge_SootStone`, MI_Rocks' child) made by the script; another pack's material on the mesh (three Dwarven Citadel instances tried) hardly changed it. 0.34 of the base colour read black against the morning sky; 0.5 now (still dark where the walls are in the low sun's shadow: the light, as Vel Morrath's morning blue-grey).
- **A piece placed against a wall at the wall's line is inside the wall**: the cathedral's arch stands 30 cm behind the edge; the foundry's brick (its face 25 cm into the room) hid the gate there (ar1's picture). The gate stands 45 cm into the furnace hall.
- **A fire at a fraction of a kiln's height can sit over its mouth**: at 0.35 it was unseen; 0.15 and further out shows a small fire at the mouth.
- **A hall furnished only by its room kind reads bare at 14 m**: the casting hall's own forge lines (`OpenForgeBuild(..., false)`: no work there for the guild, the foundry is lost to them) and a rail with carts.

## The War Engine's machines

- **None of the game's 56 monsters is mechanical** (the survey of 2026-11-07); the machines are other packs' characters (`monsters.json`). The Stone Golem and Dystopia's mech have every clip on their own skeleton; the robots, cyborgs, mutants and the mechanic only idle and walk: their pack's UE4 mannequin skeleton is made compatible with the Fantasy Pack's (`add_compatible_skeleton`, saved) and they play its warrior's attacks, hits and deaths.
- **Python reaches no single node instance** (`get_single_node_instance` is not exposed): that a clip plays is measured by the bones moving against the actor over half a second (all eleven 1.9 to 55 cm in ad4); a kind whose skeleton cannot play its clips stands still in its rig's pose.
- **A kind's own look**: `FRDMonsterDef::Material` (every slot); the iron golem and colossus wear Junkyard's rusted gear metal (reads very dark in the hall's light).
- **Weights, not lists**: the castle's 56 kinds stay (other stages name them: ranged set-ups, the balance's kits); their weight in each tier is cut so the machines' weight is twice theirs together. `895` keeps itself idempotent: it drops the machines by name and works the castle's weights out from the machines' again.
- **Tier 1 in the plain pieces read as Mistward Castle's great hall** (banners, throne): tiers 1 and 2 are the Foundry theme; the saved start section still has the castle's furniture.

## The list of 2026-12-03b (list 23: `RD/RDList23e.cpp`, `RD/RDList23d.cpp`, `959 guards`, `884 shimmer23,guards23`)

- **A particle system with no collision module flies through walls**: the square's forges' sparks (`NS_sparks`) streaked over the walls and roofs round them; that was the "shimmer with particle effects". Within 6 m of a wall only the casting hall's ten indoor forges lost theirs and the square's four streaked the whole side view: every forge within `rd.ForgeSparkNear23` (25 m) of a wall (`rd.ForgeFx23`).
- **A map of the blinking pixels shows what moves**: the lights' 7 and 19 Hz flicker was the first suspect, and turning it down changed nothing; the map showed the flame and the sparks' streaks. A measure of the wall must keep the flame out of its picture (the camera 35 degrees off the forge).
- **A dungeon's guards are its own kinds by name** (`guards23.json`, `959 guards` asserting each is a monster with a mesh), at its first game tier; the hall's quest goal "guards" is Brokenspire's and counts Brokenspire's dead only.

## The giant forges and the streets (the list of 2026-12-24, PRs 8 and 9: `984 forge`, `blender_numpy/forge31.py`, `884 forge31,rail31`)

- **An effect made for a cottage's chimney is not seen over a 28 m stack**: at twice its size, live, it did not show in any picture from 40 m (f31a). A plume is a mesh with moving billows (`Forge31.Plume`, `M_T31_Smoke`), seen from anywhere and one draw a stack.
- **A haze's colour is judged beside the reference, not by a ratio**: red over blue rose from 0.84 to 1.86 and the picture still read grey.

## The clankers (the list of 2026-12-24, PR 10: `984 clankers`, `RD/RDWalkers31.cpp`, `884 clankers31`)

- **A walk is planted by its numbers**: the speed of the clip and the shares of it each foot stands are measured in Blender and written beside the kit; the game plays the clip at the speed the body really moves.
- **The engine holds a far body's pose for frames while the body goes on**: its feet slid 72 cm. The update-rate optimisation is off within 30 m of her.
- **A rule read again each frame must not undo itself**: "too near to stop, take the next step" was asked again as it slowed, and at 8 frames a second a walker passed every place it could have stopped at. It is asked at full walk only.
- **What moves a body and what poses it must run in that order**: the bodies ticked before the generator that steps them, so at every change of speed the clip was a frame behind and a planted foot slid 5 to 12 cm. `AddTickPrerequisiteActor`; and it stands until its walk has blended in.

## The foundry's brick (the list of 2026-12-28, PR 4: `987 foundry`, `RD/RDList34f.cpp`, `884 brick34`)

- **A light line thinner than a pixel sparkles**: softer maps, the lost normal in the roughness, less shine, and a wall far off lit as its flat face. All of it together took three dots in four away; what each does alone was not measured.
- **Find a sparkle's cause in the user's own build, from the user's own place**: the packaged game off screen, one thing switched off at a time. Three guesses (lamps, the noon sun, bolts beside windows) were told as causes and were wrong; the bolts belonged to another building in the test's view.
- **`-Light` is not the user's game**: it switches the virtual shadows off and draws a small window; a sparkle seen by the user may not be there at all.
- **A stand point may be a door**: a view 25 m off stood in the Mistgate and the game travelled to The War Engine under the test. Keep test stands off a level's ways out.

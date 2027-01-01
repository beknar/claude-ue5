---
paths:
  - "claude_ue5/Source/claude_ue5/RD/RDHoly*"
  - "claude_ue5/Source/claude_ue5/RD/RDTownPlan*"
  - "claude_ue5/Source/claude_ue5/RD/RDSection*"
  - "pipeline/unreal/891_*"
  - "pipeline/unreal/892_*"
  - "claude_ue5/SourceArt/vel_morrath/**"
  - "docs/levels/vel_morrath.md"
---

# Vel Morrath and its catacombs (`891`, `892`, `RD/RDHoly.cpp`, the holy plan in `RD/RDTownPlan.cpp`, the floors in `RD/RDSection.cpp`; the user's spec of 2026-11-06, `docs/vel_morrath.txt`, `docs/levels/vel_morrath.md`)

The city is a wilderness town on `brokenspire` with the holy plan (`FRDWildTown::Plan` 1 -> the generator's `TownPlan`, its size `Tiles` 168); the catacombs are `vel_morrath`, a Save As copy of `mistward_castle` with `bTierFloors` and its own `DungeonKey`. Every rule is behind `TownPlan == 1`, `bTierFloors` or a non-empty `DungeonKey`: Brokenspire, the other towns, the castle and the older dungeons are unchanged.

## The city

- **One level, several towns' data**: townsfolk and quests carry a `Town` (`FRDTownsfolkDef::Town`, `FRDQuestDef::Town`): a town uses its own defs for the roles it has and the shared ones for the rest; a quest is offered only in its town. `882` keeps the entries that have a town and the pieces outside "Town." (the city's are "Holy.*" and "Cathedral.*"), so `882` / `886` / `890` leave the city as it was: `892` needs running again only when its own pieces or `city.json` change.
- **A pack's piece by name is not what it shows**: the cathedral's rose window (Crownfall's) drew a black 7 m slab; it is out of `892`. Look at the cathedral in a picture in play after changing a piece.
- **A dry run that ends with her on the stair goes down for real**: `884 holy` moves her off the stair before it clears `travel_dry_run` (the next tick opened a level that did not exist yet: "ObjectInstance is null").
- **Measure the frame rate after the city has settled**: just after it was built round her the plaza read 5 a second, settled 24 (Brokenspire's square 15 to 30 in the same session); nothing hidden (lights, packs, people, effects) moved it by more than 4.

## The catacombs' floors

- **A set's floor is its actor's height** (`SpawnSection` at `SectionFloorZ`): everything placed in a set must go through the set (`TileWorld`, `GetRoomCenter`, `ShellCorners`, the vaults, `AddTrapAt`, the census' root, `PortalNeighbour`) or the generator's `TileCenter`, never a literal z 0. A position made from a room's 2D box (`RoomBox`: its centre, quadrants, wall slots, the corners and the wall anchors of `Furnish` and `LightRoom`) takes the set's height (`GetActorLocation().Z`): PR #23's review found them at z 0, 4.5 m a tier over the floor, and the first test had passed (it cleared the sets by script and traced floors only). `868 catacombs` measures every container, light and monster of a deeper set against its floor. The furniture test in `AddPiece` is relative to the set (`Z - actor Z < 30`).
- **The stairs keep the plan's draws**: the edge rooms are pushed in after their size and place are drawn (a portal block's room on a stair side keeps `StairTiles` of hallway before the border), and a stair tile draws its floor's and ceiling's turns as a flat tile does.
- **A stair is a ramp, not steps**: floor and ceiling tiles pitched toward the border (21 degrees at 4.5 m over 4 tiles of 3 m) and stretched by 1 / cos; the side walls stacked from the ramp's low edge to its high edge's ceiling. The walk test (`868 catacombs`) walks her up and down with `add_movement_input`: 5.3 s each way, never off the ground.
- **Trace a deeper set from just over its floor**: a trace from 6 m up stops on the ceiling of a set below the city's level (the first test read every tier-2 floor at +50, its ceiling). `floor_z(..., top=want + 150)`.
- **A test that walks a hallway opens its doors first** (`PushDoor`): the room's door between the hallway and the room stopped the first walk dead.
- **The dungeon's reveal is cyan over the whole picture** (a post-process wave from where she stands over a new set, `StartReveal`): a set generated round her in a test tints her, the bars, the minimap and every seam (the void behind them black). Not the depth, not the fog: picture a set after the wave.
- **The safety net's floor is her set's** (`FloorZAt`: the set's height, the ramp's on a stair), or a fall on a deep tier would never be caught and a walk on a stair could be.

## Between the city and the catacombs

- **The way down** (`EnterCatacombs`): the autosave, her state carried (`SaveCarry`), the way back kept (`ReturnAt` 7 m before the cathedral's door, `ReturnYaw`, `ReturnTown`), the store swapped to Brokenspire's state (the level always comes back as Brokenspire), then `OpenLevel(CatacombsLevel)` with her hero.
- **The way back** is a load into the wilds: `Arrive` "save" with `LoadAt` = `ReturnAt` and `bLoadPending`, so `TickWildLoad` builds the city round her (it measured 0.0 m from `ReturnAt`, 2.5 m from the cathedral's door). The labels name `WayBackName()` (the game instance's `ReturnTown`), not the generator's `TownName` (Brokenspire's on every copy of the castle).
- **Each dungeon's state under its key**: `URDGameInstance::Dungeons` (tiers, start loot), the counters through `DungeonCounterName` (the game instance's `DungeonCounter`: one format; "vel_morrath:tier", ":kills", ":boss", ":enter"); `GetGameTier` (prices) takes the deepest over every dungeon, but a quest's tier goal reads its own dungeon's tiers (`DungeonTierReached`: "tier" the castle's, "<key>:tier" that dungeon's).
- **One level, several towns' quests**: a giver's mark (the map's seals, the minimap, over their heads) goes by role, so it reads only the quests of the town she is in (`GetQuestLinesHere`, `IsQuestHere`).
- **One trip down** (`TravelToDungeon`: the forced autosave, her state, the town's state put away, the level): the Mistgate and the stair both call it.
- **The packaged game** (`package_mistward.ps1`, 2026-11-06): `vel_morrath` is named to the cook; its test goes down from Brokenspire with `-RDTownGo=catacombs` (`DescendToCatacombs`, the stair's own way; back to where she stood) and out to the city with `-RDTownGo=town:velmorrath` (the map's fast travel). The city's church, cemetery, relics and statue materials lacked the instanced-mesh usage (`869` now reads `vel_morrath`'s pieces and sets it): play in the editor drew them, a package would have drawn them grey.
- **The editor ran out of GPU memory** loading brokenspire after a long session (D3D12 `E_OUTOFMEMORY`, the editor then deaf to remote Python): restart it on the level the next test plays. On 2026-11-07 it did so twice in a row from a fresh start, at the first seconds of play on `brokenspire` (the editor itself holds about 5 GB of the 12 before play; the NVIDIA overlay and another program held 2.7); the third start ran `holy` and `descend` after the user closed programs using the GPU. Ask before a third try.

## The cathedral's pews (the list of 2026-12-03b, PR 1: `RD/RDList23a.cpp`, `892 pews`, `884 pews23`)

- **A room furnished twice**: the nave is a `Chapel` room, so `Furnish`'s chapel laid its pews and the cathedral's own pass laid its own over them (each room's footprints are reset between, so nothing refused the second set). The chapel's furnishing of the nave now runs dry: its draws are still made (as `TentDry18`), or every later container of the town moves.
- **A piece scaled uniformly to a length is scaled in every axis**: `892` scaled the pew to 4.5 m long, 2.2 times its height and depth. The pew is at its mesh's own size now (`892 pews` writes it alone).

## The street at dawn (the list of 2026-12-17, PR 7: `884 shimmer29v`)

- **A clock left running moves a dawn picture**: at 05:16 the street brightened through g29g's rounds, and two pictures of one setting drifted apart; the step holds the day's clock (`rd.TimeSpeed 0`) and puts it back after.

## Pieces on nothing (the list of 2026-12-19, PR 6: `RD/RDList30d.cpp`, `884 float30s,float30cg`)

- **A rule that guesses a roof must take the roof builder's own axis**: list 26's chimney took the longer side as the ridge, ties to X; the
  roof builder ties to its door's way. Every square house with its door on an X side had its stack 3.7 m over the eave. Read the builder's
  rule, and test on a tie.
- **A trace cannot find a roof without collision**: the town's roofs are laid with none, so the stack's trace fell to its guess, and a
  test's trace down from a floating piece meets the ground. Measure a gap against the pieces' own boxes (the support graph).
- **A support graph is fed by every actor that lays pieces**: the clutter (list 26) is an actor of its own; a graph of the section alone
  never saw the stacks.
- **A picture of a gap is taken from under the gap's side**: from the door's side, from above and from 25 m at the stack's height, the roof
  hid it or it read as a chimney (five rounds); from the ground on the eave's side, looking up past the eave, it floated as in the user's.

## The city dressed (the list of 2026-12-24, PRs 6 and 7: `984 holy`, `RD/RDCity31.cpp`, `884 city31,holy31,holy31b`)

- **A facing is a name, never a style**: the building's style number feeds draws all over the plan; a new number moved residents. Only the pieces' names are exchanged, through one function.
- **What a later layer puts on the ground covers what the city laid**: the clutter's mud exchanged the paving for its own ground material (c31b). The city's paving is made from that ground, so both keep their channel.
- **A white wall in its own shade is not white in a picture**: at 11:00 every temple's front lay in shade and read 45 to 94 of 255. The step reads each at three hours and takes the brightest.
- **A walk at a flight's middle meets its columns**: read the kit's numbers before choosing the line.

## The dressed cities' code (the list of 2026-12-24: `RD/RDCity31.cpp`; its review)

- **A place that changes its kind changes its id**: the wrecks put on the port's shores kept the id of the structure they replaced; in an older save such a wreck would have stood looted, or its quest half done. `WreckIdBit31` gives them ids of their own.
- **A guard that cannot be asked is not passed**: "would this cut a way" compares with a count made first; with no open tile by the square that count is -1 and everything passed. It lays nothing then.
- **`AddPiece` takes a piece the table lacks in silence**: ask `Piece()` first when something else (a lift, a light, a count) follows from the piece.

## The crypt's floor with holes (the list of 2026-12-31, PR 8: `989 floors`, `868 floor35 -lv vel_morrath`)

- **A mesh's stated bounds are not its size**: Hallowed Depths' second crypt slab is 4 x 4 m and its saved bounds said 6 x 6, so `891` scaled it to cover 2 x 2 m of a 3 x 3 m tile. One crypt tile in eight was short by half a metre all round, and two side by side a hole
  she fell through, from 2026-11-06 to 2027-01-01. Read a piece's size from its vertices (`ProceduralMeshLibrary.get_section_from_static_mesh`).
- **A walk test walks where it is sent**: `868 catacombs` walked one stair and traced six tiles a set. The servers' hero, who goes everywhere, fell 1,941 times in one run. `868 floor35` sweeps a ball a little slimmer than she is over every walkable tile and its seams, 50,000 points a set.
- **A safety net hides its own cause**: she was put back each time, and the log was the only place that said so. Count `RDGEN fell out` in every run's log.
- **Monsters can fall too**: nothing brought them back, and a tier opens at a share of its monsters slain. They are set down in their set now (`RDMonsterFell35`), measured against the floor of the set they stand in:
  each tier lies 4.5 m under the last, and one that came down a stair after her has not fallen. (No run was seen stopped by a fallen monster.)

---
paths:
  - "claude_ue5/Source/claude_ue5/RD/RDBunker34.cpp"
  - "claude_ue5/Source/claude_ue5/RD/RDGuns34.cpp"
  - "pipeline/unreal/988_bunkers34.py"
  - "pipeline/unreal/loot34_ue.py"
  - "pipeline/blender_numpy/rustarms34.py"
  - "claude_ue5/SourceArt/list34/bunker_loot34.json"
  - "claude_ue5/SourceArt/list34/bunker34.json"
  - "claude_ue5/Source/claude_ue5/RD/RDBunkerCar34.cpp"
  - "claude_ue5/Source/claude_ue5/RD/RDBunkerFoes34.cpp"
  - "pipeline/unreal/bunkercars34_ue.py"
  - "pipeline/unreal/bunkerfoes34_ue.py"
  - "pipeline/blender_numpy/bunkerfoes34.py"
  - "claude_ue5/SourceArt/list34/bunker_cars34.json"
  - "claude_ue5/SourceArt/list34/bunker_foes34.json"
---
# The bunkers under the wasteland (`988`, `RD/RDBunker34.cpp`; the list of 2026-12-28, `docs/improvements34.txt`, PR 11; `docs/levels/bunkers.md`)

One level, `bunkers`, for every bunker: a Save As copy of the castle with `bBunker34`. Its key and tier come from the game instance (`BunkerKey34`, `BunkerTier34`, beside the caves' own), read by `ApplyBunker34` as play begins. Every rule is behind `bBunker34`, the `Bunker` / `BunkerDeep` themes, or `rd.Bunkers34` at the door.

- **What the castle does by default a copy does too**: each of its systems is turned off by name (`NoCastle34`, `bCave15 || bBunker34`). A new system of the castle's asks it too.
- **`RestartPlay` does not read the bunker's tier again**: only `BeginPlay` calls `ApplyBunker34`. A test at another depth calls `DebugBunkerTier34(T)` before its restart.
- **The boss belongs to the tier that opens**: `OnTierOpened(2)` sets the one boss of a bunker, in a room of tier 1, and counts it as `bossdone:2`. There is no `bossdone:1`.
- **The ranges of `WildKilled`**: a bunker's guards are 17 << 40; the next feature takes 18.
- **A guard gone by no blow of hers is not waited for**, or the door could never open; the whole band gone so is laid again.
- **What a dead guard leaves can lie nearer than the door** and takes F first: the test clears it away.
- **The look is laid over a full set**: a name of the castle's with no piece in a theme shows the castle's piece, so the bunkers start from the fortress's `Office` pieces and lay their own over them. A piece added to the castle needs one there too.

### From its tests (2026-12-30)

- **A piece allowed on a lane can shut a room, and with it the set**: a hearth, altar, forge or dais lies on the lane at a wall without a door; where the lane runs along that wall it lay on the lane's crossing. Up to 47 of a set's 49 rooms had no path from the first, in the castle as in the bunkers. `CutsRoom34` asks the lanes alone (a way round an altar is closed by the pews laid after it) and `Center` moves the piece a tile or two along its wall. `868 ways34` counts over 45 sets; one layout says nothing.
- **Name the tile that shuts the way, not the furniture of the room behind it**: the first report listed what stood in each cut-off room; the block was three rooms away. `GetUnreachable34` takes the way that crosses the fewest blocked tiles.
- **A trace for a ceiling goes as high as the vault's crown**: 700 cm over the floor it ended below the high rooms' vaults, and 607 "gaps" were the test's.
- **A lamp that is drawn needs its light**: the deep halls read 8 of 255 under lit strips.
- **Furniture fitted into the castle's boxes shrinks to toys**: give the box a mesh needs; a mesh chosen by its name alone was a plank, and a table 4 m long. Look at every piece from four sides.
- **A pack's first pictures are black** until its shaders are in: take them again.

## Her guns and the treasure (PR 13: `988 loot`, `loot34_ue.py`, `RD/RDGuns34.cpp`, `rd.Guns34`)

- **A gun is a crossbow with `Gun34.Magazine` over 0**: `bSpell` and a `BoltMesh` make it a ranged weapon to every other rule (rings, balance, who wields it), so the bolt's mesh stays set even where it is not drawn (`bDrawBolt` false). `BoltRange` stays 0: over 0 it is a chi attack.
- **The club stands in the live def**: `SetGunMode34` swaps clips, blow, hold, sound and type between the item's fit and its `Club*` values, never while an attack runs or a shot flies (both read the live def).
- **Wear, slash and ambush once a shot**, not once a pellet (`FBolt::Shot34`).
- **What a pellet does is drawn from the item's name and the shot's number** (`RDNameHash`), so a headless fight repeats.
- **Out of every other draw** by `bBunker34` in `CaveItemAllowed16` and weight 0; the wasteland's rusty weapons have only a `BunkerWeight34`. A new draw of items asks both.
- **`945 items` replaces `Charms16` and `WeaponLooks16`**, `910` and `905` the items: `988 loot` merges its own and runs after them, then `979 types,resist`.
- **A name can say the wrong type**: `979 types` reads "fire" in Fire Axe and "bolt" in Bolt-Cutter Glaive; the bunkers' own types are the json's `types`, asked first (`OWN34`).
- **Read where a thing in her hand points, in its own axes**: the crossbow's hold carries its bolt 7 to 24 degrees off the aim, unseen on a crossbow and plain on a long barrel. The test gives the aim in the gun's axes, and the json's `aim_turn` a hero turns the hold by it: 2.5 to 11 degrees, no limit loosened.
- **Picture a held thing from the side at the moment of the shot**: from behind her back hides it, and slain targets' drops fill the view (put them under the floor first; destroyed, they stay in the generator's list).
- **A noise is told before what it goes with**: asked after the flame, the flame thrower's noise found the monster already burning and hunting.
- **A start room is laid from a list of its own** (`StartRoomItems`): a copy of the castle laid the castle's five armours there.
- **A test that turns a rule off turns off what its stage laid too**: under "the castle's rules" the start room's list was still the bunkers'.
- **The arms' records are Blender's**: a muzzle's y is turned for Unreal. A gun's frame has +Y across and +Z up, a blade's its edge along +Z: two different frames for one hold.

## The vehicle hall (PR 14: `988 vehicles`, `RD/RDBunkerCar34.cpp`, `rd.BunkerCars34`)

- **A bunker's vehicle is a wasteland's vehicle with the hall for its ground** (`ARDBunkerCar34 : ARDJunkCar32`): what differs is virtual or data. Change list 32's class only so that the wasteland's cars do what they did.
- **Ask the whole footprint, not the middle**: a step is taken only if the rectangle at its end is clear of walls, pillars and low walls. `868 bunkercars34` reads it again by points of its own, apart from the game's rule.
- **A blow's point is the nearest ball of the body, not what she struck at**: at a truck's wheel it was the bonnet, and no weak place ever counted; and the attack has turned her to that ball, so her own facing is not the player's either. Within her reach the camera's way decides.
- **What is seen is held against its footprint both ways**: the tank was drawn at half its size inside a footprint that held it, with every number of the test good; the side picture showed it. `988 vehicles` refuses one far smaller too.
- **`988 level` lays the monsters' table anew**: `988 vehicles` and `988 foes` after it.

## The bunkers' own monsters (PR 12: `bunkerfoes34.py`, `988 foes`, `RD/RDBunkerFoes34.cpp`)

- **A lathe whose profile turns back into itself is twisted shut by a tube's turning frame** (`foekit32.lathe` through `tube`): a lens' rim and a barrel's mouth came out as rusty discs. Lay the rings in one frame.
- **A thing hidden in another is seen by nobody**: the drone's eyes stood 2 cm inside its head and its shins ended 9 cm above its feet, with every number good. Look at the close picture of each kind.
- **On its side, a limb's elbow goes through the floor and lifts the whole body** (the death's `fall` puts the lowest point on the floor): give the lower limbs a pole along the floor, and what the body carries on its back (an aerial) lies flat.
- **A shot's release is a share of its clip**, the record's `release_s` over its `seconds`.
- **Clear what the slain left before the next picture** (`sweep` in `868 bunkerfoes34`): bottles and pots filled half the first run's pictures. Loot piles are actors (`RDLootPile`); a slain monster is put under the floor, not destroyed.
- **A counter of a burst's rounds says nothing of a single shot**: the spore carrier's one throw hit her and read 0 rounds.
- **A muzzle and a turned bone's axis are measured on the imported skeleton**: Blender's bones have other axes than the import's.
- **A new body is looked at bent and enlarged, at its full detail**: every number passed and the small sheets looked right while a knee plate held by the shin alone hung clear of a bent knee, and the skin left under torn trousers stood up through the cloth as black shards. A hard piece by a joint follows the skin under it; under cloth with a torn hem nothing of the body is taken away.
- **A draft's numbers are not the kit's**: the brute's soles passed at half detail (2.9 cm under the floor) and failed at full (3.3). Correct the stance, not the limit.

## An empty gun out of her hand (the list of 2026-12-31: `GunReady34`, `868 guns34`'s `undrawn`)

- **"Not ready" must have a way to become ready**: an empty gun with shells was reloaded only while it was the drawn weapon, and autoplay drew only a weapon that was ready. Counted as her best far weapon all the same, it kept her at a distance from foes she never struck. When a rule refuses a thing, ask what in the game will ever make it true.
- **What is drawn for a moment is put back**: loaded, the gun stayed in her hand, the pilot went on striking with her other weapons undrawn, and a shield goes with no gun that can still shoot (beside one with no shells left, a club, it does): for as long as she had shells, blows took their whole share. The weapon she held is in her hand again once the gun is loaded (`ReloadBack34`; the review of PR #382).
- **The tests passed because they drew the gun first.** Try a weapon from the state autoplay meets it in: in her pack, empty, another one in her hand.

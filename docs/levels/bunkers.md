# The bunkers (`bunkers`)

The dungeon under every bunker of the wasteland: the user's list of 2026-12-28 ([improvements34.txt](../improvements34.txt)), its plan's PR 11 ([improvements34_plan.md](../improvements34_plan.md)). A bunker of the wilds (the scenery kind `w32_bunker`: a round steel door in a bank of earth) was a door she could only knock at, and three of the dead came up. It leads down now.

**The door, the guards, the level and its rooms are built and tested (2026-12-30; "Measured" below).** So are the treasure and her guns (PR 13), the vehicles (PR 14) and the eight kinds of its own (PR 12).

## What it is

- **The guards**: four to six stand in two rows before the door, 2.5 to 7 m out, looking away from it. How many, their kinds and their places are a draw of the place, the same each time. Their kinds go by the land's tier (`SourceArt/list34/bunker34.json`'s `guards`): raiders at tiers 1 to 8, raiders and Kratos's troopers at 9 to 16, soldiers, sentry drones and gunners at 17 to 24, the elite, grenadier drones and mechs at 25 to 30. They are laid as she comes within 60 m and taken away past 400 m. One killed stays dead for good (the kept wild kills, a range of keys of its own).
- **The door**: while a guard stands it reads "the bunker's door is held: N guards left" and F does not open it. With none left it reads "go down into the bunker" and F takes her in.
- **One level, every bunker**: `bunkers` is a Save As copy of `mistward_castle` (its heroes, balance, loot, traps, special rooms). The place's number is the bunker's key (`bunker:<id>`: its state is kept under it, as each city's dungeon keeps its own), and its land's tier T is the level's first tier.
- **Two tiers**: T and T + 1 of the game (30 and 30 at 30), the second 4.5 m lower. It opens by the castle's own rule, a share of the first's rooms, monsters and chests; the bunker's one boss is set then, in a room of the first she has seen. A bunker whose boss is dead has a green light on its mark on the maps and "(cleared)" after its name.
- **Its monsters** (PR 12): the first tier is mostly the lost (raiders, hounds, the dead, mutants, the dwellers), the second soldiers, machines and, from 14 up, the aliens; eight kinds are the bunkers' own. See "Who lives there" below. If none of the names is on the map, the wilds' kinds of the tier.
- **The vehicle hall** (PR 14): one in every bunker's second tier, 30 x 30 m under a raised ceiling, with a gate, pillars and low walls, and one vehicle in it. See "The vehicle hall" below.
- **Its look**: the theme `Bunker`: grimy concrete with a green dado and hazard stripes, ribs, pipes and cable trays, steel leaves in the doorways, caged lamps, a warm low light; bunk beds, steel shelves, desks with devices, stoves, lockers, ammunition cases, drums, generators and machines. The second tier, `BunkerDeep`, is colder and darker, with strips that glow, tanks and pods, and spikes of rock through the floor.
- **The castle's own systems are off, by name**: the key chain, the final boss, the arena, the throne room with its usurper, the prisoners' cells, the bosses' unique rewards.
- **Its treasure** (PR 13): the gear in a bunker's containers, on its armories' tables and among its prizes is the bunkers' own, and so are seven in ten of the other things; tomes, tokens, keys, recipes and rings stay the castle's draw. No other dungeon, store or place of the wilds draws any of it. See "What is found there" below.
- **The way back**: the Escape menu's "Return to the bunker's door" puts her 3 m before the door, facing out.
- **Console**: `rd.GoToBunker [tier]` goes into the nearest bunker from the wilds or a town, its guards or not (it finds it as `rd.GoToPoi bunker` does, so `rd.Places33` must be 1); `rd.Bunkers34 0` is the door as it was. A packaged game starts in one with `-RDTownGo=bunker[:<tier>]`.

## Who lives there

Eight kinds modelled, painted, rigged and animated by code (`pipeline/blender_numpy/bunkerfoes34.py`), beside the ones the game had (`SourceArt/list34/bunker_foes34.json` says which at which tier):

| Kind | What it does |
|---|---|
| Masked Dweller | a gas mask, green overalls, a length of pipe swung over or across |
| Dweller with a Nail Gun | three nails a shot from up to 17 m; the gun's butt up close |
| Warden of the Shelter | plate and a riot shield that stops four fifths of a blow from before him; open behind, at his sides, stunned, and while his baton falls |
| Chained Brute | 2.6 m tall; two chains with weights, 2 m beyond him; the overhead blow knocks her down; he flinches once in 3 s at most |
| Blind Crawler | on all fours, fast; rakes with both hands or springs at her |
| Spore Carrier | rakes, or throws a cloud of spores; 0.9 s after it dies it bursts, and hurts whoever stands within 4 m, its own side too |
| Sentry Gun | on a tripod, never moves; its barrels turn after her at 150 degrees a second, seven rounds a burst, up to 24 m |
| Spider Drone | six legs, two blades; quick and weak; a small blast when it is done |

A bunker's **boss** is one of them, larger and with a name, by the second tier's level (T + 1): The Foreman (tiers 1-3), The Last Warden (4-6), The Carpenter (7-13), The Chained One (14-20), The Gardener (21-25), The Vent Mother (26 and up).

Machines give sparks, not blood. The strength is `910`'s for the tier; the damage types and resistances are list 29's (`979`), with a few of each kind's own written in the json.

## The vehicle hall

- **The hall** is a room kind of its own (`VehicleHall`): a flat floor, pillars, low walls at the corners she can stand behind and a vehicle cannot reach, a gate the vehicle stands before, a chest.
- **One vehicle by the tier**: the wasteland's buggy and war rig, which ram; an armoured car, a gun truck and a tank with a turning turret, which shoot and keep their distance (`SourceArt/list34/bunker_cars34.json`).
- **It keeps to the hall**: each step is asked against the walls, the pillars and the low walls with its whole footprint. A ram is told by its horn and its engine first, a shot by the gun held still.
- **Weak places**: its wheels or tracks (one lost slows it), its engine, its driver. Done for, it burns, then blows up; the wreck stays, also when the bunker is laid again.
- `rd.BunkerCars34 0`: no hall.

## What is found there

Every thing is a copy of one the game had (`SourceArt/list34/bunker_loot34.json` names which) and comes in the six qualities where its like does.

| Kind | Things |
|---|---|
| Guns (Warrior, Warlock, Rogue: the heroes who wield a crossbow) | Bolt Pistol and Pipe Rifle (tiers 1-2), Sawn-Off Shotgun (2-3), Nail Gun (3-4), Scoped Rifle (4-5), Flame Thrower (5) |
| Blades and a shield | Rusty Machete, Saw-Blade Axe, Rebar Club, Pipe Wrench, Spiked Bat (the wasteland's), Bolt-Cutter Glaive, Trench Spike, Fire Axe, Road-Sign Shield |
| Armour | Riot Plate |
| For those who hold no gun | Cracked Reactor Focus (a charm: spells 12 % stronger), Drone's Control Box (a charm: summons 25 % stronger), Shock Wraps (the Martial Artist's fists, lightning) |
| Things | Gas Mask (a charm: gas, spores and poison 60 % weaker), Stimulant, Ration Tin, Dog Tags, Pre-War Coin, Circuit Board, Fuel Cell, scrap |
| Shells | Pistol Bolts, Rifle Rounds, Shot Shells, Gun Nails, Fuel Canisters |
| Blueprints (read once, then made at the anvil) | Fuel Canisters, Gas Mask, Cracked Reactor Focus, Drone's Control Box, Pipe Rifle |
| The Warden's six | machete, shotgun, riot plate, shield, mask, signet: 2 worn guard 5 %, 4 strike 8 % harder, 6 guard 10 % more. A bunker's boss leaves a piece she has not got and can use |

**A gun** is shot as the crossbow is: she turns to the nearest monster before her that she can see. New are:

- **The magazine and the reload**: X, or the left stick pressed in; by itself once it is empty. The slot on the quick bar reads "6 / 24" (in it / carried). What is in it is kept by a save and between levels.
- **The shells**: found in the bunkers and made at the anvil, several at a time, from scrap metal and spent cartridges; fuel from a fuel cell, once its blueprint is read.
- **None left**: it is a club, held by its barrel, until she has shells again.
- **The sawn-off** throws six pellets in a cone; **the flame thrower** burns everyone in a cone 6.5 m long.
- **The noise**: 15 m (nail gun) to 60 m (scoped rifle). A monster within it that is not after her hunts her for 12 s; a wall halves the reach, two stop it. People of the wilds turn on her as at a lock broken, though not for a shot fired in a fight.
- **The damage**: over a magazine and its reload, what the same tier's bow or crossbow does a second (the flame thrower 0.7 of it to each one it burns).
- `rd.Guns34 0`: no gun, shell or gun's blueprint in any draw; what she carries stays and works.

The clips are the crossbow's: `AS_<hero>_W5_Shoot` for the Warrior and the Warlock, the Rogue's own crossbow shot for her. There is no clip of a reload (her arms stay as they are; the sound and the slot say it) and none of a blow with a gun's butt (she swings it with her rusty club's clips).

## How it is built

1. The packs, with the editor shut: `pack_closure.py SourceArt/list34/bunker_packs34.json` (1.06 GB by its dry run).
2. `988 lineup <dir>`: every mesh the json names from two sides, with its size and the scale it would take. A mesh's `front` is `auto` (its longer side along the castle piece's longer side) until someone has looked: write what the picture shows into `bunker34.json`.
3. `988 saveas` (the copy; the editor quits), then `988 level`, then `988 lineup <dir> theme` (every piece as the level lays it), then `988 wild` on `brokenspire`.
4. The treasure: `rustarms34.py` in Blender (five arms), the pictures of `art34_bunker.json` (`rdm4_ui_gen.py`, `rdm4_ui_cut.py --export`), then `988 loot=<pictures>` on every map of the game, after `985 survivors`, `985 things`, `910`, `905`, `945 items` and the other stages that write items; then `979 types,resist`. What each gun's fit came to is written to `SourceArt/list34/guns34_measured.json`.
5. The vehicles: `988 vehicles` (after `985 junkcars` and the packs).
6. The monsters: `bunkerfoes34.py -- <dir>` in Blender (the kits and textures go to `<dir>`, outside the repository; its record is `SourceArt/list34/bunkerfoes34.json`), `rdc_sound_prep.py SourceArt/list34/bunker_foes34_sounds.json SourceArt/list34/audio_bunkerfoes34`, then `988 foes=<dir>`, then `979 types,resist`.
7. `988 level` (then `vehicles` and `foes`) again after any stage that writes brokenspire's monsters or the castle's heroes, items or pieces, then `869`.

`988 level` starts from the fortress's `Office` pieces, which cover every name of the castle's, and lays the bunkers' own over them. A pack's mesh is measured and scaled alike in its three sizes to fit the box of the castle's piece it stands for (between 0.3 and 1.25 times); what was measured is written to `SourceArt/list34/bunker34_measured.json`. A mesh the project has not got leaves the office's piece in its place and is named in the log ("988 LEFT OUT").

C++: `RD/RDGuns34.cpp` the guns and the treasure's draws (its hooks: the attack in `RDCombat.cpp`, the slot in `RDHUD.cpp`, `FRDCarry`); `RD/RDBunker34.cpp`, its hooks in the scenery's tick, words and F (`RDWildScenery13.cpp`), the maps (`RDWildHUD.cpp`), the level's rooms (`RDMistward2.cpp`, `RDSection.cpp`), its kinds and rewards (`RDDungeonGenerator.cpp`), the package's switch (`RDTownGame.cpp`).

## Tests

- `888 bunkerdoor34 -Light`: the door before (`rd.Bunkers34 0`) and now, the guards counted, killed and kept dead, in and out where she came from, the mark once cleared.
- `868 bunker34` on the level `bunkers`: three depths (T of 1, 12 and 30), the rooms of one set of each tier traced for gaps, walked, and counted against the castle's pieces, a save made and loaded in the second tier.
- `868 guns34 -lv bunkers`: three heroes with each gun: held, aimed, its shot's damage and type, the reload both ways, the club, heard, against its tier's bow or crossbow, a save.
- `868 bunkerloot34 -lv bunkers`: the containers and draws at three depths and with the castle's rules, the set, the charms, the wraps, the anvil.
- `868 bunkercars34 -lv bunkers`: the hall at three depths, each vehicle 40 s against her on foot with its footprint read at every frame, her refuge and way out, the weak places, every hero, its end and its wreck kept.
- `868 bunkerfoes34 -lv bunkers`: every tier's kinds and boss, each of the eight seen, walking, striking or shooting, hurt and dead with its lowest point read; the shield, the burst, the gun's turn, the brute.
- The headless fights: `fight_jobs.py bunkers <jobs.json> <build>`, packs drawn from each floor's kinds and each of the eight one, two and three at a time ([headless.md](../headless.md)).
- `package_mistward.ps1`'s run `bunker`.

## Measured

2026-12-30, the editor's game:

| What | Read | Record |
|---|---|---|
| The door | a bunker of tier 1 with five raiders, 2.8 to 5.3 m out, feet within 2.3 cm of the ground; the door counts them down and opens at none; dead after a walk away and after a save and a load; in at tiers 1 and 2; back 3.0 m before the door, facing out | `wilderness/test_k34fw.json` |
| Its two tiers | for a land of 1, 12 and 30: game tiers 1 and 2, 12 and 13, 30 and 30; every monster of a kind its tier allows | `mistward/test_k34e.json` |
| Its rooms | no gap in walls, floors or ceilings; 8 of 8 rooms walked to in each tier; nothing of the castle's left; a save made and loaded in the second tier | the same |
| A way to every room | 2,205 rooms of 45 sets, all reached (142 were not before: a hearth, altar, forge or dais shut a room, in the castle too: 60, now none) | the same, `test_k34ec.json` |
| Its doorways | 929 in nine sets, none blocked | `test_k34e.json` |

| Her guns | the Warrior, the Warlock and the Rogue with each of the six guns and the Warden's shotgun: held, the barrel 2.5 to 11.3 degrees off the shot (the shot goes to the monster, the barrel lies level), the damage and type the item says, a reload by itself and by X, a club once the shells are gone and a gun again with new ones, heard, kept by a save | `mistward/test_k13c.json` |
| Their strength | 0.99 to 1.20 of the same tier's bow or crossbow a second, the reload counted | the same |
| The treasure | at depths 1, 12 and 30: every piece of gear in the containers the bunkers' own, 79 % of the things too; none of them drawn by the castle's rules; the boss leaves a piece of the Warden's; the set's guard and blow, the charms, the wraps' lightning, the shells by the batch and a blueprint read | the same |

| The vehicle hall | at depths 2, 12 and 29: 30 x 30 m, four doorways, a way to it, a floor flat within 3 mm, one vehicle of the tier and nobody else | `mistward/test_k14d.json` |
| Its vehicles | each 40 s against her on foot: 70 to 119 m driven, never in a wall, pillar or low wall, never past her refuge's corner, she never held in one for a second; a ram told 1.2 s before, a shot 0.7 to 1.3 s; a blade's blow at a wheel, engine or cab counts for it on all five (not the war rig's engine and cab, nor the buggy's engine); every hero's first weapon hurts one; burnt, blown up, its wreck there after the bunker is laid again | the same |
| Its own kinds | at all 30 tiers every name is on the level, the boss of depths 1, 12 and 30 stands in its room; each of the eight: feet within 4 cm of the floor standing and 8 cm walking, comes to her, strikes or shoots with its rounds counted, dies on the floor; the shield lets 20 of 100 through from before and 100 from behind; the burst 0.9 s after the death hurts within 4 m only; the gun turns to within 2.4 degrees and never moves | the same |

**Not checked**: the package (its run `bunker` comes with the list's last PR); the green light on a cleared bunker's mark in a picture (her own arrow lies over it; its state is right); the frame rate in a packaged game.

In Blender, over every frame of every clip of the eight kinds: `SourceArt/list34/bunkerfoes34.json`.

## Its fights

2,448 fights without a picture on the servers (2026-12-30, build `wild34b`; the Martial Artist's and the Summoner's 816 played again as `wild34d`): each hero at the game's tiers 3, 12 and 25, in the gear of that tier's quality, played by autoplay in the bunker's first hall, 75 seconds at most. Won, of 20 packs of three drawn at random from the floor's own kinds, and the hit points she had left on average:

| Floor, tier | Warrior | Mage | Warlock | Rogue | Martial Artist | Summoner |
|---|---|---|---|---|---|---|
| Upper, 3 | 17, 68 % | 19, 74 % | 19, 80 % | 19, 77 % | 19, 73 % | 20, 78 % |
| Upper, 12 | 19, 69 % | 19, 74 % | 19, 69 % | 17, 80 % | 19, 75 % | 20, 86 % |
| Upper, 25 | 20, 78 % | 20, 85 % | 20, 84 % | 20, 99 % | 20, 88 % | 20, 95 % |
| Lower, 3 | 18, 73 % | 17, 68 % | 18, 64 % | 16, 78 % | 18, 76 % | 20, 84 % |
| Lower, 12 | 17, 72 % | 15, 60 % | 19, 83 % | 17, 73 % | 19, 77 % | 19, 81 % |
| Lower, 25 | 20, 78 % | 19, 75 % | 20, 82 % | 20, 76 % | 20, 84 % | 20, 78 % |

- **678 of 720 packs won (94 %)**: a bunker is harder than the castle's halls (every pack of three there was won) and no hero is shut out of it. Of the 42 others she fell in 11; in 31 the 75 seconds were over before the last foe was. The lower floor is harder than the upper at tiers 3 and 12; at 25 nearly every pack is won.
- **Alone, each of the eight is beaten every time**, by every hero at every tier.
- **The Warden is the hardest**: of 102 packs with one in it 21 were not won, about half of all that were not. Two at a time cost the Warrior and the Rogue a fight now and then; three at tier 12 beat the Warrior every time and the Martial Artist in three fights of four (at tier 3 too), and time ran out on the Rogue. A blow from before him loses four fifths, and autoplay does not walk round him: a player who does will fare better.
- **Three sentry guns at once** are the Summoner's end at every tier, the Mage's at 3 and 12, the Warrior's at 12: they shoot from 24 m, and autoplay stands in the open. One gun is no danger; two beat the Mage in three fights of four at tier 12.
- **With what the castle's bosses teach them**: in the first set the Martial Artist and the Summoner had none of it at tier 3 (at 12 and 25 they had all of it). Played again with it, they won as many packs (77 of 80), the Martial Artist with more hit points left, and the Summoner called 346 summons where she had called 55.
- An earlier set of 1,224 fights the same day is not used: its packs were the castle's first tier at every depth, and past tier 5 the gear was plain.

## Known

- Two of the same gun share one magazine, and a gun sold or broken forgets what was in it.
- The left stick pressed in is also the run's button on a pad: whether the two get in each other's way has not been looked at.
- A short blade does not reach the war rig's engine past its plough, nor its cab; on the buggy, the driver sits before the engine. Its wheels it reaches; a shot reaches the others by the point it hits (not tried here).
- Three sentry guns at once, or three wardens at tier 12, beat half the heroes or more ("Its fights"). The strength of its vehicles has been set by the tiers' rule, not by fights played.
- The voices of its kinds were chosen by name and measure: nobody has listened to them.
- The Shock Wraps have no mesh of their own: they are seen in the inventory only.
- The maps and the notices name the rooms as a bunker's ("Mess hall", "Interrogation room", "Morgue"; `RoomName34`); not looked at in a picture.
- `heaven_tower`, the `caves` and `martial_arts` hold fewer of the guns' copies: they lack the crossbows or bands those copy. Nothing is drawn there; a gun carried into the caves of a band they lack has not been tried.

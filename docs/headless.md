# Fights without a picture (headless simulations)

The dungeon's fights played by the game itself with nothing drawn, on this machine or on Linux servers: how strong is each hero, a kind of monster, a kit, over hundreds of fights. The user's of 2026-12-28.

## What there is

| Part | What it does |
|---|---|
| `claude_ue5/Source/claude_ue5/RD/RDFightSim.cpp` | the fight mode: a game started with `-RDSim=<json>` (or `-RDSimB64=`) on a dungeon's map plays the list and writes a line of json a fight to `-RDSimOut=<file>`; its head says the list's fields |
| `pipeline/headless/fight_jobs.py` | writes the lists (kits from `SourceArt/mistward/balance6.json`) and the servers' jobs; reads the results: `table`, `same`, `compare` |
| `pipeline/headless/package_fights.ps1` | the Linux game: Development, the castle alone, no shaders (it can never show a picture) |
| `pipeline/headless/ue_headless.py`, `uejob.sh` | the servers: set up, copy a build, share the jobs out, bring the results back. The servers are named in the ignored `claude_ue5/Saved/headless/hosts.json` |
| `claude_ue5/Source/claude_ue5/RD/RDRunSim.cpp` | the dungeon mode: a game started with `-RDRun=<json>` (or `-RDRunB64=`) plays the whole dungeon, or tries every recipe, and writes a line of json an event to `-RDRunOut=<file>` |
| `claude_ue5/Source/claude_ue5/RD/RDRunCampaign35.cpp` | the long run: the same mode through several levels of one game ([below](#the-long-run)) |
| `pipeline/headless/run_jobs.py` | the dungeon mode's jobs (a hero and a seed each) and its results: `one`, `make`, `collect`, `tail` |
| `pipeline/headless/recipes_doc.py` | writes [recipe_sources.md](recipe_sources.md) from a folder of `mode=craft` results: every recipe, its parts, where each is found, who can use what it makes |
| `pipeline/headless/dashboard.py`, `dashboard.html` | a live page, `python pipeline\headless\dashboard.py` then http://127.0.0.1:8923/: the runs on each server against its slots, load, memory, disk and network, and each hero's tier, her way to the next and what she does. Answered to this machine only, or with `lan=<network>` (as `lan=10.0.0.0/24`) to that network's machines too, at this machine's address: no password, and it can only be read. Nothing is left on a server. A results folder named `round<N>` gives the round its name there. Under the runs a map a hero: the dungeon's rooms and hallways, those she has been in, the way she went, where she is and where she is going. The dot glides along her way; of a run that writes no way (a build before 2026-12-28 22:00) it takes the shortest walk to each new room, through hallways and rooms she had been in, and the hallways of that walk are the ones shaded. The rooms are the same for every hero of one seed; `run_jobs.py make maps.json <build> heroes=Warrior seeds=<n> mode=map` writes a seed's whole dungeon in one short job (nobody plays), and without it the map grows as she comes to each set. A gathering run (`mode=wild`) has a map too, north up: the land within 25 m of her way, each thing found (point at it: what, from where, when), where she died, the names of the lands she came into. The lie of the land, its water and roads are not on it: no run writes them. A long run (`mode=campaign`) has a strip under its row, a piece a leg: over (how it ended, the game's tier, minutes, deaths), the one she is in, to come; its map begins anew at each leg, rooms or land. Of trials, recipes and single fights the page shows what is being tried and how many are done, of how many where that is known |

A fight is `868 balance`'s trial: the hero with the kit she typically carries at a tier, a pack of three of the tier's kinds (or its strongest kind as a boss) 9 m off in the great hall, under autoplay.

## Running it

```powershell
powershell -File pipeline\headless\package_fights.ps1                       # 8 minutes; -SkipCook after a change of code alone; -Symbols for call stacks with names
python pipeline\headless\ue_headless.py deploy builds\headless_linux\Linux <name>
python pipeline\headless\ue_headless.py program <folder of Binaries\Linux> <from> <name>      # the C++ alone changed: <from>'s cooked files by links, the new program over them
python pipeline\headless\fight_jobs.py jobs jobs.json <name> heroes=Warrior+Mage tiers=1+3+5 reps=10
python pipeline\headless\ue_headless.py run jobs.json <results folder>
python pipeline\headless\fight_jobs.py table <results folder>
```

`kinds=A+B` lays a fight against each named kind alone (`pack` of them). `map=bunkers` starts each game at its fights' own depth (`-RDBunkerTier34=<tier>`): one tier a list. Without `kinds` it lays the castle's own first tier at any depth, which is no bunker: use `bunkers`.

`gear=quality` gives her the gear of the tier in its quality (Masterwork at tiers 11 to 15, and so on). Without it she carries plain tier 5 things past tier 5, which is less than a player would.

    powershell -File pipeline\headless\package_fights.ps1 -Out builds\<folder> -Maps "mistward_castle,brokenspire,bunkers"
    python pipeline\headless\fight_jobs.py bunkers bunkers.json <build>      # tiers=3+12+25 reps=20: packs drawn from each floor's kinds, and each of the bunkers' own kinds one, two and three at a time

**The maps in quotes** (without them PowerShell hands over the first alone). With the wilds and the bunkers the game is 36 GB in one file and took 55 minutes to cook; the castle alone is some 14 GB. `deploy` asks each server for the room first and keeps 3 GB free. A game drops the end of a command line that is too long without a word: `ue_headless.py run` refuses a list with one over 10,000 letters, and `bunkers` puts six fights in a job.

On this machine, with the editor closed: `fight_jobs.py list fights.json ...`, then `UnrealEditor.exe claude_ue5.uproject /Game/RandomDungeon/Maps/mistward_castle?Hero=Warrior -game -nullrhi -nosound -unattended -RDNoCover -RDSim=<fights.json> -RDSimOut=<file>` (full paths). It uses the project's own `Saved`.

The cross compiler is Epic's `v26_clang-20.1.8-rockylinux8`, unpacked (not installed) in `E:\UnrealToolchains`; `LINUX_MULTIARCH_ROOT` is set for the build only.

## Measured (2026-12-28)

180 fights: six heroes, tiers 1, 3 and 5, ten seeds each, steps of 1/30 s.

| | This machine, uncooked | Five Linux servers |
|---|---|---|
| Fought | 180 of 180 | 180 of 180, 18 jobs, none tried twice |
| Time | 10 minutes, one game | 5.7 minutes, a job a server |
| Memory | 11.5 GB (the editor's program) | 1.1 to 1.9 GB a job |
| Speed while fighting | about 12 times real time | about 4 times |

- **The same seed is the same fight**: 35 of 36 alike to the last number in two games on this machine (the other: a kill counted to the Summoner or to her ally). On the servers, 519 of 544 bunker fights played twice (2026-12-30) were alike; most of the 25 others had two or three wardens or chained brutes in them, and two of them ended with the other side winning. Why is not known: compare many fights, not one.
- **Linux is the same game**: 115 of the 180 alike to the last number; the others part on the last digits of a number and go their own way, their means at most 1.2 standard errors apart over 54 measures.
- **Nothing drawn is the same game**: 14 of 14 of the Warrior's fights alike to the last number drawn (offscreen, 1280 x 720) and not; over 36 fights of all six heroes (a third against packs of eight) 25 alike, 34 with the same end (won 30 drawn, 32 not), the seconds 0.03 +- 0.18 apart and the damage she took 2.1 +- 2.8 of 213.
- **Where heroes lose** (72 fights, packs of eight at tiers 4 and 5): won 41 here and 40 on the servers, 63 with the same end, from none of the Mage's six at tier 5 to all of the Warrior's at tier 4. Six fights a hero and tier say little of one hero: a share of wins from 6 is good to about 40 points, from 100 to about 10.
- A pack of three, and a tier's boss alone (120 fights on the servers), are won every time with these kits: ask for a bigger pack to tell heroes apart.
- Drawn, the uncooked game took 31 GB and played 1.8 times real time: draw a few fights to check, never a batch.
- Tiers past 5 were fought in the bunkers (2026-12-30): [levels/bunkers.md](levels/bunkers.md). Whole dungeons to their end: [dungeon_runs.md](dungeon_runs.md).

## Whole dungeons

**Played on the servers since 2026-12-28 (build `runs34a`): one hero's first tier takes 2 to 3.5 minutes there, 4.5 to 6 times real time and 1.6 GB; from tier 2 on 0.7 to 2.6 times, and 4 to 10 times once the prisoners' cloth was switched off (the game does it by itself now).** Two runs side by side at `mem=3` fit a server of 16 GB; `swap_gb` in hosts.json lets a server's runs use that much swap (0: none). What the runs found, hero by hero, is in [dungeon_runs.md](dungeon_runs.md).

```powershell
python pipeline\headless\run_jobs.py make jobs.json <build> heroes=Warrior+Mage seeds=1+2      # mode=craft: every recipe instead; mode=trial: each thing's worth
python pipeline\headless\ue_headless.py run jobs.json <results folder>
python pipeline\headless\run_jobs.py collect <results folder>
python pipeline\headless\run_jobs.py tail <results folder>\<id>\run.jsonl 40                    # what she was last doing
```

On this machine: `run_jobs.py one run.json heroes=Warrior`, then the game as above with `-RDRun=<run.json> -RDRunOut=<file>` in place of the fights' two switches. To try the end alone: `open_tiers=5 final_boss=1`.

**The pilot.** Autoplay (`RDMistward5.cpp`) fights, walks and drinks as it does in the game; the pilot tells it where to go. It takes the lowest tier that still lacks rooms, monsters or chests to its share, the set of rooms nearest her that holds some, and in it the nearest goal by the way she must walk; a tier's boss as soon as he stands; her pile first after a death. A goal has a time limit; one she cannot reach is set aside and tried later (`aside`), and once everything left is set aside all of it is tried again (`round`). By the way it takes armouries' tables, shrines, the fountains when she needs them, shelves, tier rings, the vault with its key, and disarms traps she sees. It wears her best armour, shield, rings and charms without a price; sets socket stones, slashes and wards; spends Angel Tokens; reads scrolls; uses her secondary abilities or the Rogue's arts; blocks about half the blows she may; mends gear; and at a station it crafts what she has never made, refills her stocks and breaks down what she cannot use.

**What is not a player's**: she is put on a free tile when she has not moved for a minute, on one that leads out of its room, or beside a foe that nothing has hurt for 45 seconds (the third time that foe is taken away), and a chest whose F something nearer keeps taking is opened by its index. Each is in the log (`rescue`, `forced`) and `collect` counts the rescues: a run with many of them says little of the hero.

**How it ends**: `won` (the final boss slain), `not reached: deaths` (40 in a tier), `not reached: tier time` (240 minutes of game time in a tier; the final boss has as many of his own), `not reached: wall time`. All of these are finished jobs. `the level was left` is an error: the castle's way back is shut in a run, and should another level open all the same, the run ends there and its lines are kept. Only a game that could not be played is an error and tried again.

**The log**: `start` (settings, seed, commit), `room`, `fight` (foes, seconds, blows, damage by type and by weapon, hit points before and after), `item`, `gear`, `craft`, `feature` (the first use of each), `death`, `pile`, `rescue`, `aside`, `forced`, `round`, `tier` (opened, with its minutes and deaths), `boss`, `pocket` (a part of a room furniture cuts off, and the way out of it: `walk`, `jump`, `none`), `nan` (who holds a number that is none), `at` (every minute of game time, with the pilot's own seconds and the actors, sets and monsters standing), `end` (totals by weapon and type, crafts, and the features the game has for this hero that the run never used), `done`.

- Damage by weapon is counted to the weapon last swung: a bolt still in the air, an ally's blow or a burn is counted to it too.
- An item's use is counted when one leaves her pack as the game's count of things used rises.

**Every recipe** (`mode=craft`): each recipe is tried at its station's own panel twice, as she begins and with everything granted (parts, recipe learned, its item looted, all tiers open); the refusal is written in the game's own words, and what comes out is worn, wielded, drunk or read to see whether she can. The panel is opened for the recipe's station wherever she stands; `station` says apart which stations of the first set of rooms open with F (on `runs34a` always no: the check stood too far off).

**What each thing is worth** (`mode=trial`): for every weapon, spell, scroll, ability, slash, socket stone, ring, armour, shield and used item the hero can have, `trial_seconds` (8) against `trial_pack` (3) foes that do not die, beside the same with nothing given. `only=weapon+ring` some kinds (`summon`: the Summoner's ten summonings; `earned`: what bosses teach the others; `plain`: nothing given), `foe=<kind>`, `open_tiers=<n>` the tier. Its limits are in [dungeon_runs.md](dungeon_runs.md#what-each-thing-is-worth).

**Where a step's time goes**: `args=-csvCaptureFrames=9000` hands the engine's own profiler to a run; its .csv is meant to land in the job's folder (*not tried*).

**What is pinned** besides the fights' list below: the sets of rooms are built whole in the step they are asked for (6 ms a frame of building was another number of frames on each machine), and the Rogue's slowed time is counted in the run's steps. Whether the same seed is the same run has not been measured.

## Gathering in the wilds

`mode=wild` (C++ `RD/RDRunWild.cpp`) plays a hero out of doors on `brokenspire`, to learn which crafting materials each class finds there. Played on the servers on 2026-12-30 and 31: 234 runs of half an hour of game, none failed; 1.0 to 5.6 times real time (2.8 on average), 4.8 to 8.3 GB each, so `mem=10` and one run a server of 16 GB. What they found: [dungeon_runs.md](dungeon_runs.md#gathering-in-the-wilds).

    python pipeline\headless\run_jobs.py make <jobs.json> <build> mode=wild heroes=Warrior+Mage seeds=1+2+3 land=1+2+3+4+5 minutes=60 wall_minutes=240
    python pipeline\headless\run_jobs.py make <jobs.json> <build> mode=wild land=0 biomes=marshes+arctic_regions+volcanoes

A job is a hero, a seed, a tier's land and, if asked, a biome. The continent is the game's own, one for every game (`WildSeedFixed`, `887`); the seed draws what is laid and met there. The game's package must hold `brokenspire`.

**What the pilot does.** She is put down in the land asked for (the `start` line says where), then walks, by a way found over the world's own ground: no deep water, no lava, no steep slope, no town. She goes to what the world's lists hold near her (herbs, veins, wood, caches, scenery with something to gather, structures, farmsteads, ruins, camps, houses, villages) and takes what the game laid there with F, when F names it. She hunts animals, fights by autoplay, opens containers, picks or breaks locks as her class may (not where someone would notice, unless `steal=1`), and makes recipes at the tables and ovens she passes. Half way and at the end, if a town's station would make something, she goes there by the map (`towns=0`: never).

**What is not walked is written:** `travel` (the map: a town and back; another place of the same land when nothing is left near her or ten minutes gave nothing) and `rescue` (stuck for a minute, under the ground, back from the town after her death). After four such places in a row without a find the run ends.

**What she does not do:** go into caves, use the structures' levers, climbs and wards (their chests are counted as `held by a mechanism`), trade, talk, ride or swim.

**Its log** has the dungeon's lines and these (places in metres):

| Line | What it says |
|---|---|
| `start` | also `land`, `asked_biome`, `biome`, `x`, `y`, `minutes`, `world` (the continent's seed), the nearest town |
| `item` | `got`, `kinds` (the game's kind of each), `from` (`poi:<kind>`, `scenery:<kind>`, `box:<kind>`, `animal:<kind>`, `kill`, `pile`, `a body`, `collectible`, `her own`, `not known`), `place`, `biome`, `x`, `y`; `tier` is the land's |
| `learned`, `could` | a recipe learned; a recipe whose parts she has for the first time, with its station |
| `aside` | a place or thing given up: `goal`, `src`, `why` (`time`, `no way over the land`, `stuck`, `does not answer`, `rescued`) |
| `town` | the stations found in the town she came to |
| `wild` | before `end`: every thing found by source, places come to and given up, containers and locks, every F, seconds by biome and tier, metres walked, the climate's bites |

`run_jobs.py collect` writes the wild runs as markdown tables: the runs, the materials by hero and land, the recipes that could be made and when, and the parts of [recipe_sources.md](recipe_sources.md) no run found.

The land is made on other threads by the real clock, so two runs of one seed walk the same world but need not walk it alike.

## The long run

`mode=campaign` (C++ `RD/RDRunCampaign35.cpp`) takes one hero through several levels of one game, with what she wins on the way: can she do Vel Morrath's tiers 6 to 10 with what Brokenspire's dungeon, the wilds, a cave and a bunker gave her? What the heroes' runs came to is in [dungeon_runs.md](dungeon_runs.md#after-the-list-of-2026-12-31). A leg on `brokenspire` needs 10 GB, and `morrath` too, for the way into it leads through that map; a castle leg needs 3, a long one 4 (one of ten ran out of 3 after 18 hours of play).

    python pipeline\headless\run_jobs.py make <jobs.json> <build> mode=campaign heroes=Warrior+Mage seeds=1+2
    python pipeline\headless\run_jobs.py make <jobs.json> <build> mode=campaign heroes=Warrior seeds=1 from=castle@<results folder>        # on from where her castle leg ended
    python pipeline\headless\run_jobs.py make <jobs.json> <build> mode=campaign legs=wild+cave+walk+morrath kit=<kit.json> open_tiers=5    # without the castle, with a kit

The package must hold `mistward_castle`, `brokenspire`, `caves`, `bunkers` and `vel_morrath`. Every run begins on the castle's map.

| Leg | What she does | It ends |
|---|---|---|
| `castle` | the dungeon's pilot, as `mode=run` | the final boss slain (and 90 s), `castle_hours` (30), 40 deaths in a tier, or `tier_minutes` in one |
| `wild` | the gathering pilot in the land asked for (`land=5`, `biomes=`), a town's stations half way and at the end | `wild_minutes` (90), 40 deaths, or nothing more found |
| `cave` | put down by the map 70 m from a Broken Tower in the land of the tier nearest `cave_tier`, walks to its mouth, goes in | its last boss slain and that tier's share done (or `after_minutes` (20) after only one of the two: its outcome says which), `cave_minutes` (60) inside, deaths |
| `bunker` | put down 90 m before a bunker's door, fights its guards, goes in | the same, `bunker_minutes` (60) |
| `walk` | from outside Brokenspire's gate along the road toward Vel Morrath, what lies within 200 m taken on the way | `walk_minutes` (45) or the city reached; the map takes her the rest |
| `morrath` | the city's stations, then down with her key | as the cave, without a limit in minutes but `tier_minutes`, and that only until its last boss is slain or its share done: then `after_minutes` |

`legs=` picks some of them, in any order, the castle only first. Each dungeon is left by the game's own way back, which is shut until its leg is over.

**What is not walked or won is written.** The `way` line says `walked` or `not walked` and why (the mouth not reached in seven minutes or not laid, no way to it, guards still standing after a quarter of an hour, or five deaths at its guards' hands, or guards more than three tiers over what was asked for, whom she does not fight: she is let in all the same, and `at_tier` is the tier she is let in at); from Vel Morrath's square to its stair she never walks. A `travel` line gives the kilometres by the map, the walk's end line those on foot. A key she did not win is given, and `given` says so.

**Its lines** are the other modes', each with `leg` and `gtier`, the game's tier (Vel Morrath's first is 6; `tier` stays the level's own). Its own:

| Line | What it says |
|---|---|
| `world` | another map, or another leg on the same: `map`, `kind` (`rooms`, `land`), `seed`, `title`, `gfirst` and `gtop` (the game's tiers of it) |
| `leg` | `what` (`start`, `end`), `name`, `n`; at the end `outcome`, `minutes`, `deaths`, `rescues`, `crafts`, `km_walked`, `km_map`, `file`; at both what she has: health, mana, armour, shield, rings, every weapon and spell and the best of each by its damage, materials, recipes known, gold |
| `way` | how she went down: `to`, `place`, `level`, `how`, `why`, `guards_left`, `km_walked`, `km_map` |
| `cavefloor` | a cave's first rooms as she comes in: the points of its ground asked and those without a floor (`probe`), its `rooms` and those its tiles lead to (`rooms_by_tiles`) |
| `end` | `legs`: a line a leg |

**A leg's file.** At the end of each leg her game is written beside the output as `leg_<name>.sav` and comes back with the job: everything a save of the game holds, and the place where she comes out. `from=` begins a run with the leg after it, or goes on with the file's own leg when that is the only one asked for (`legs=morrath from=morrath@<results folder> after_minutes=600`: the last tier played to its share after its boss) (`ue_headless.py` lays the file on the server with the job, under `inputs/`). It must be the same hero's. With another seed she wakes in Brokenspire with her things, what the wilds knew of her gone. It is no save for the Load page.

`run_jobs.py collect` writes the long runs as markdown tables: a line a run with each leg's end, what she had after each, Vel Morrath's tiers, crafts by leg, how she got to each place.

**What the first tries of it found** (2027-01-01), in the game and in the servers' way of playing it:

- **The caves had no floor on the servers.** Their tunnels are bent in play, and a game started with `-nullrhi` never loads the meshes' drawing data the bent collision is made from: she walked on nothing and was put back 78 times. Without a renderer the collision is bent from the mesh's own cooked one (`RD35BentBody`): 9202 points of a cave's ground asked, none without a floor. A played package bends its own: its run through the caves now says how many points have a floor.
- **Rooms of a cave that no path led to.** Where a tunnel ran slantwise its tiles met only at their corners, and a path goes from side to side: for monsters, allies and the autoplay one cave was nine pieces. The game's own fault, on every machine; the tunnel's line is laid as tiles side by side now.
- **A search for a place that never ended**: with fewer places in the world than were asked for, its rings went on for ever. It stops at the world's far side.
- Put down 30 m before a bunker's guards, a Mage was shot dead before her second spell; it is 90 m now. She still loses to them (five gunmen, 112 hit points, no armour).
- Every game has one continent, so a seed's cave, bunker and road are the same places: what differs by the seed is what lies inside, past a cave's first rooms. List 34's "three continents" were one.

## What made the same seed another fight

Found by a trace of every fighter each frame (`-RDSimTrace=<file>`), the first frame two games part at:

- **Her idle clip**: it stood somewhere else at each fight's start, her weapon's hand 0.05 mm aside, and the first blow fell 12 frames apart. She is made anew for each fight.
- **`GetTypeHash(FName)`** is the name's place in the process's table, another number each start: the monsters' first shot was drawn from it. `RDNameHash` hashes the letters.
- **`GetUniqueID()`** is the engine's object number: a side step, a stun's wait. A simulated fight numbers its monsters itself (`ARDMonster::SimId`).
- **The level's clock**: its times are compared as floats, so each fight begins at a whole 1024 s.
- Animation on several cores was suspected and is not a cause: with it off as many fights parted.

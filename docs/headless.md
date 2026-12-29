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
| `pipeline/headless/run_jobs.py` | the dungeon mode's jobs (a hero and a seed each) and its results: `one`, `make`, `collect`, `tail` |
| `pipeline/headless/recipes_doc.py` | writes [recipe_sources.md](recipe_sources.md) from a folder of `mode=craft` results: every recipe, its parts, where each is found, who can use what it makes |
| `pipeline/headless/dashboard.py`, `dashboard.html` | a live page, `python pipeline\headless\dashboard.py` then http://127.0.0.1:8923/: the runs on each server against its slots, load, memory, disk and network, and each hero's tier, her way to the next and what she does. Answered to this machine only, or with `lan=<network>` (as `lan=10.0.0.0/24`) to that network's machines too, at this machine's address: no password, and it can only be read. Nothing is left on a server. A results folder named `round<N>` gives the round its name there. Under the runs a map a hero: the dungeon's rooms and hallways, those she has been in, the way she went, where she is and where she is going. The dot glides along her way; of a run that writes no way (a build before 2026-12-28 22:00) it takes the shortest walk to each new room, through hallways and rooms she had been in, and the hallways of that walk are the ones shaded. The rooms are the same for every hero of one seed; `run_jobs.py make maps.json <build> heroes=Warrior seeds=<n> mode=map` writes a seed's whole dungeon in one short job (nobody plays), and without it the map grows as she comes to each set |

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

- **The same seed is the same fight**: 35 of 36 alike to the last number in two games on this machine (the other: a kill counted to the Summoner or to her ally).
- **Linux is the same game**: 115 of the 180 alike to the last number; the others part on the last digits of a number and go their own way, their means at most 1.2 standard errors apart over 54 measures.
- **Nothing drawn is the same game**: 14 of 14 of the Warrior's fights alike to the last number drawn (offscreen, 1280 x 720) and not; over 36 fights of all six heroes (a third against packs of eight) 25 alike, 34 with the same end (won 30 drawn, 32 not), the seconds 0.03 +- 0.18 apart and the damage she took 2.1 +- 2.8 of 213.
- **Where heroes lose** (72 fights, packs of eight at tiers 4 and 5): won 41 here and 40 on the servers, 63 with the same end, from none of the Mage's six at tier 5 to all of the Warrior's at tier 4. Six fights a hero and tier say little of one hero: a share of wins from 6 is good to about 40 points, from 100 to about 10.
- A pack of three, and a tier's boss alone (120 fights on the servers), are won every time with these kits: ask for a bigger pack to tell heroes apart.
- Drawn, the uncooked game took 31 GB and played 1.8 times real time: draw a few fights to check, never a batch.
- **Not measured**: tiers past 5; whole dungeons to their end ([dungeon_runs.md](dungeon_runs.md)).

## Whole dungeons

**Played on the servers since 2026-12-28 (build `runs34a`): one hero's first tier takes 2 to 3.5 minutes there, 4.5 to 6 times real time and 1.6 GB; from tier 2 on 0.7 to 2.6 times, and 4 to 10 times with the prisoners' cloth switched off (`args=-dpcvars=p.ClothPhysics=0`; the next build does it by itself).** Two runs side by side at `mem=3` fit a server of 16 GB; `swap_gb` in hosts.json lets a server's runs use that much swap (0: none). What the runs found, hero by hero, is in [dungeon_runs.md](dungeon_runs.md). The parts marked *next build* below are written and compile, and have not been linked or played.

```powershell
python pipeline\headless\run_jobs.py make jobs.json <build> heroes=Warrior+Mage seeds=1+2      # mode=craft: every recipe instead; mode=trial: each thing's worth
python pipeline\headless\ue_headless.py run jobs.json <results folder>
python pipeline\headless\run_jobs.py collect <results folder>
python pipeline\headless\run_jobs.py tail <results folder>\<id>\run.jsonl 40                    # what she was last doing
```

On this machine: `run_jobs.py one run.json heroes=Warrior`, then the game as above with `-RDRun=<run.json> -RDRunOut=<file>` in place of the fights' two switches. To try the end alone: `open_tiers=5 final_boss=1`.

**The pilot.** Autoplay (`RDMistward5.cpp`) fights, walks and drinks as it does in the game; the pilot tells it where to go. It takes the lowest tier that still lacks rooms, monsters or chests to its share, the set of rooms nearest her that holds some, and in it the nearest goal by the way she must walk; a tier's boss as soon as he stands; her pile first after a death. A goal has a time limit; one she cannot reach is set aside and tried later (`aside`), and once everything left is set aside all of it is tried again (`round`). By the way it takes armouries' tables, shrines, the fountains when she needs them, shelves, tier rings, the vault with its key, and disarms traps she sees. It wears her best armour, shield, rings and charms without a price; sets socket stones, slashes and wards; spends Angel Tokens; reads scrolls; uses her secondary abilities or the Rogue's arts; blocks about half the blows she may; mends gear; and at a station it crafts what she has never made, refills her stocks and breaks down what she cannot use.

**What is not a player's**: she is put on a free tile when she has not moved for a minute, on one that leads out of its room (*next build*), or beside a foe that nothing has hurt for 45 seconds (the third time that foe is taken away), and a chest whose F something nearer keeps taking is opened by its index. Each is in the log (`rescue`, `forced`) and `collect` counts the rescues: a run with many of them says little of the hero.

**How it ends**: `won` (the final boss slain), `not reached: deaths` (40 in a tier), `not reached: tier time` (240 minutes of game time in a tier; the final boss has as many of his own), `not reached: wall time`. All of these are finished jobs. `the level was left` is an error (*next build*): the castle's way back is shut in a run, and should another level open all the same, the run ends there and its lines are kept. Only a game that could not be played is an error and tried again.

**The log**: `start` (settings, seed, commit), `room`, `fight` (foes, seconds, blows, damage by type and by weapon, hit points before and after), `item`, `gear`, `craft`, `feature` (the first use of each), `death`, `pile`, `rescue`, `aside`, `forced`, `round`, `tier` (opened, with its minutes and deaths), `boss`, `pocket` (a part of a room furniture cuts off, and the way out of it: `walk`, `jump`, `none`; *next build*), `nan` (who holds a number that is none; *next build*), `at` (every minute of game time; from the *next build* with the pilot's own seconds and the actors, sets and monsters standing), `end` (totals by weapon and type, crafts, and the features the game has for this hero that the run never used), `done`.

- Damage by weapon is counted to the weapon last swung: a bolt still in the air, an ally's blow or a burn is counted to it too.
- An item's use is counted when one leaves her pack as the game's count of things used rises.

**Every recipe** (`mode=craft`): each recipe is tried at its station's own panel twice, as she begins and with everything granted (parts, recipe learned, its item looted, all tiers open); the refusal is written in the game's own words, and what comes out is worn, wielded, drunk or read to see whether she can. The panel is opened for the recipe's station wherever she stands; `station` says apart which stations of the first set of rooms open with F (on `runs34a` always no: the check stood too far off).

**What each thing is worth** (`mode=trial`, *next build*): for every weapon, spell, scroll, ability, slash, socket stone, ring, armour, shield and used item the hero can have, `trial_seconds` (8) against `trial_pack` (3) foes that do not die, beside the same with nothing given. `only=weapon+ring` some kinds, `foe=<kind>`, `open_tiers=<n>` the tier. Its limits are in [dungeon_runs.md](dungeon_runs.md#what-each-thing-is-worth).

**Where a step's time goes**: `args=-csvCaptureFrames=9000` hands the engine's own profiler to a run; its .csv is meant to land in the job's folder (*not tried*).

**What is pinned** besides the fights' list below: the sets of rooms are built whole in the step they are asked for (6 ms a frame of building was another number of frames on each machine), and the Rogue's slowed time is counted in the run's steps. Whether the same seed is the same run has not been measured.

## What made the same seed another fight

Found by a trace of every fighter each frame (`-RDSimTrace=<file>`), the first frame two games part at:

- **Her idle clip**: it stood somewhere else at each fight's start, her weapon's hand 0.05 mm aside, and the first blow fell 12 frames apart. She is made anew for each fight.
- **`GetTypeHash(FName)`** is the name's place in the process's table, another number each start: the monsters' first shot was drawn from it. `RDNameHash` hashes the letters.
- **`GetUniqueID()`** is the engine's object number: a side step, a stun's wait. A simulated fight numbers its monsters itself (`ARDMonster::SimId`).
- **The level's clock**: its times are compared as floats, so each fight begins at a whole 1024 s.
- Animation on several cores was suspected and is not a cause: with it off as many fights parted.

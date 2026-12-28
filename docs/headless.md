# Fights without a picture (headless simulations)

The dungeon's fights played by the game itself with nothing drawn, on this machine or on Linux servers: how strong is each hero, a kind of monster, a kit, over hundreds of fights. The user's of 2026-12-28.

## What there is

| Part | What it does |
|---|---|
| `claude_ue5/Source/claude_ue5/RD/RDFightSim.cpp` | the fight mode: a game started with `-RDSim=<json>` (or `-RDSimB64=`) on a dungeon's map plays the list and writes a line of json a fight to `-RDSimOut=<file>`; its head says the list's fields |
| `pipeline/headless/fight_jobs.py` | writes the lists (kits from `SourceArt/mistward/balance6.json`) and the servers' jobs; reads the results: `table`, `same`, `compare` |
| `pipeline/headless/package_fights.ps1` | the Linux game: Development, the castle alone, no shaders (it can never show a picture) |
| `pipeline/headless/ue_headless.py`, `uejob.sh` | the servers: set up, copy a build, share the jobs out, bring the results back. The servers are named in the ignored `claude_ue5/Saved/headless/hosts.json` |

A fight is `868 balance`'s trial: the hero with the kit she typically carries at a tier, a pack of three of the tier's kinds (or its strongest kind as a boss) 9 m off in the great hall, under autoplay.

## Running it

```powershell
powershell -File pipeline\headless\package_fights.ps1                       # 8 minutes; -SkipCook after a change of code alone
python pipeline\headless\ue_headless.py deploy builds\headless_linux\Linux <name>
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
- **Not measured**: tiers past 5; whole dungeons; more than one job a server at a time.

## What made the same seed another fight

Found by a trace of every fighter each frame (`-RDSimTrace=<file>`), the first frame two games part at:

- **Her idle clip**: it stood somewhere else at each fight's start, her weapon's hand 0.05 mm aside, and the first blow fell 12 frames apart. She is made anew for each fight.
- **`GetTypeHash(FName)`** is the name's place in the process's table, another number each start: the monsters' first shot was drawn from it. `RDNameHash` hashes the letters.
- **`GetUniqueID()`** is the engine's object number: a side step, a stun's wait. A simulated fight numbers its monsters itself (`ARDMonster::SimId`).
- **The level's clock**: its times are compared as floats, so each fight begins at a whole 1024 s.
- Animation on several cores was suspected and is not a cause: with it off as many fights parted.

# Whole dungeons played without a picture: what the runs say

The castle played from its first room by each hero, on servers, with nothing drawn: who gets how far, what each can craft, what each thing of the game is worth. The user's of 2026-12-28 (list 34, PR 9 and 10: [improvements34_plan.md](improvements34_plan.md)). How the headless game works is in [headless.md](headless.md); what to take from it all in [combat_simulation_lessons.md](combat_simulation_lessons.md).

**Every number says its build and settings. "To fill" marks what no run has measured yet.** The game's balance is not changed by any of this.

| Build | Code | What it has |
|---|---|---|
| `runs34a` | commit `5ba42973` and PR 9's files | rounds 1 to 3 |
| `runs34b` | and PR 10's changes ([below](#changed-since-runs34a)) | round 4 (seed 1), the crafts, the first trials |
| `runs34c` | and the ways round locked vaults, the pilot's own cures | round 5 (seeds 2 and 3) |
| `runs34d` | and the crusher's block, a floor under the usurper | the places of the stopped runs again |
| `runs34e` | the same and what those replays found | round 6, the trials again |
| `l35l` to `l35p` | and tier 10 played on after its boss; `l35m` the weapon taken up again once the gun is loaded; `l35n` to `l35p` each foe a name of its own for the computer player | [tier 10 itself](#tier-10-itself) |
| `l35i`, `l35j` | and Vel Morrath's floors without holes, the caves' tunnels without an unseen wall, Shadow Lash's share; `l35j` an empty gun that is loaded though another weapon is in her hand | [after that list](#after-the-list-of-2026-12-31): the way on from the castle |
| `l35f` | the list of 2026-12-31: poisons, traps, the forge to tier 5, the wraps, later spells, armour without a slower step, the long run | [after that list](#after-the-list-of-2026-12-31): crafts, kits, trials, castles |

**Everything from here to [the last part but one](#changed-since-runs34a) is from before the list of 2026-12-31**, which changed what the Rogue, the Warrior, the Martial Artist and the three casters have because of it. What is so now is in [the last part](#after-the-list-of-2026-12-31).

Unless said otherwise: `mistward_castle`, difficulty Fair, seed 1, things dropped on death, half of a tier's rooms, monsters and chests to open the next (the game's own rule, `TierOpenShare`), Aurorim's band 6 to 10 (the game's), steps of 1/30 s.

## The answers so far

| Asked | Answer |
|---|---|
| Can they go on and beat Vel Morrath, tiers 6 to 10? (since the list of 2026-12-31) | **Yes, all six**, each from a castle she had won, with two deaths in the catacombs, both the Mage's; five hold in [tier 10 itself](#tier-10-itself), the Mage does not (25 deaths in twelve hours of it). She is the weak one in the castle too: [two of six won](#whole-castles) |
| Who reaches tier 5 and beats Aurorim? | **All six heroes have beaten him in a whole dungeon**: the Warrior in 5 of 5 dungeons, the Summoner in 4 of 4, the Warlock and the Rogue in 3 of 3, the Mage in 3 of 4 (those a fault or the wall clock ended were played again). The Martial Artist did in one of five, and in the other four once she kept her things when she fell ([why](#why-the-martial-artist-does-not-get-through-tier-5)); [set before him with tier 5 things](#aurorim-alone) she beat him in 3 of 3, as every hero did |
| The heroes' strength against each other | At the hardest difficulty, against Aurorim: Mage 3 of 3, Warlock 2, Warrior 1, Rogue, Martial Artist and Summoner none ([below](#aurorim-alone)). In whole dungeons the Mage dies the most among those who win (up to 29 times, nearly all in tier 5), the Warlock not at all, the Rogue once in three dungeons, the Summoner twice in four; the Martial Artist takes nearly twice the damage of the others in the same fight |
| Can each craft what she should? | Yes, by the documented rules, all six |
| Are the heroes' crafts equal? | **No**: 107 usable things for the Mage, 86 for the Warlock and the Summoner, 82 for the Warrior, 77 for the Martial Artist, 56 for the Rogue ([below](#crafts)) |
| What is each feature worth? | [Measured one by one](#what-each-thing-is-worth) at tiers 1 and 5: Dark Fire is the best spell of the three who cast; the Summoner's ten summonings deal 32 to 85 a second by themselves beside her Fire's 62 ([what a boss teaches](combat_simulation_lessons.md#what-a-boss-teaches-measured-2026-12-30)); Dexterity Rings do nothing for the Rogue |
| What was never met? | In whole dungeons too: every socket stone, the wards set, the librarian's table, most secondary abilities, slashes and high spells ([below](#what-no-run-has-used)) |
| Can each class find her crafts' parts in the wilds? | They find alike: some 50 things in half an hour, whoever goes, but hardly any herbs, wood or hides beside the ingots and the rope ([below](#gathering-in-the-wilds)) |
| How far is the pilot to blame? | It was put on another tile 2 to 8 times a run, at least twice at the same places for every hero ([below](#the-pilot-itself)) |

## How to run it

```powershell
# the game (editor closed); -Symbols: call stacks in its logs name their functions
powershell -File pipeline\headless\package_fights.ps1 -Symbols
python pipeline\headless\ue_headless.py deploy builds\headless_linux\Linux <build>
# 1. every recipe by every hero: seconds of play a hero
python pipeline\headless\run_jobs.py make craft.json <build> mode=craft
# 2. each thing beside nothing given
python pipeline\headless\run_jobs.py make trial1.json <build> mode=trial open_tiers=1 seeds=1+2+3
python pipeline\headless\run_jobs.py make trial5.json <build> mode=trial open_tiers=5 seeds=1+2+3 trial_pack=8
# 3. whole dungeons
python pipeline\headless\run_jobs.py make runs.json <build> seeds=1+2+3
# 4. the end alone: Aurorim as he is, then at the hardest difficulty
python pipeline\headless\run_jobs.py make end.json <build> open_tiers=5 final_boss=1 kit=<kits.json> seeds=1+2+3
python pipeline\headless\run_jobs.py make end3.json <build> open_tiers=5 final_boss=1 kit=<kits.json> difficulty=3 deaths=12 seeds=1+2+3
# each list: played, then read
python pipeline\headless\ue_headless.py run <list.json> <results folder>
python pipeline\headless\run_jobs.py collect <results folder>
```

`run_jobs.py` alone lists every option. For the end alone she needs what she would carry at tier 5: without `kit` she meets him with her starting things. Two lists for one hero and seed have the same job names: give each its own results folder.

## Tier 1 (round 1: `runs34a`, `max_tier=1`)

| Hero | Minutes of game | Wall | Times real | Memory | Deaths | Put elsewhere | Fights | Crafts (kinds) | Rooms | Monsters | Chests |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Warrior | 15.0 | 200 s | 4.5 | 1.5 GB | 0 | 2 | 9 | 18 (18) | 24 of 46 | 9 of 14 | 37 of 74 |
| Mage | 11.3 | 109 s | 6.2 | 1.6 GB | 0 | 2 | 10 | 4 (3) | 25 of 46 | 8 of 14 | 37 of 74 |

(Tier 2 opens at half of the start set, as `docs/hero-balance.md` and the code say.)

| Hero | Damage by weapon or spell (a blow) |
|---|---|
| Warrior | Primitive Shaman's Staff 74 % (38), Arming Sword 21 % (34), Longbow 5 % (15) |
| Mage | Fire 47 % (27), Dark Fire 27 % (20), Frost Shard 26 % (25) |

## Whole dungeons (round 2: `runs34a`, 240 minutes of wall at most)

All six have ended. Nobody died; nobody opened tier 4.

| Hero | Ended by | Game played | Wall | Times real | Tier reached | Tier 2: rooms of 343 | Monsters of 104 | Chests of some 702 | Bosses slain | Put elsewhere | Kinds crafted |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Warrior | wall time | 370 min | 240 min | 1.5 | 3 | 181 | 58 | 366 | 5 | 12 | 25 |
| Mage | tier time | 345 min | 180 min | 1.9 | 3 | 213 | 69 | 411 | 4 | 12 | 11 |
| Warlock | tier time | 252 min | 191 min | 1.3 | 2 | 126 | 38 | 231 | 1 | 18 | 4 |
| Rogue | wall time | 170 min | 240 min | 0.7 | 3 | 215 | 69 | 400 | 4 | 14 | 8 |
| Martial Artist | tier time | 255 min | 147 min | 1.7 | 2 | 46 | 17 | 62 | 1 | 41 | 7 |
| Summoner | tier time | 252 min | 137 min | 1.8 | 2 | 53 | 16 | 94 | 1 | 5 | 3 |

**This ranks the pilot, not the heroes**: autoplay counted itself stuck 414 (the Rogue) to 6233 times (the Mage) in a run, and at least one hero spent hours before ways she could not get through ([below](#the-pilot-itself)). One seed.

### The time it takes

| Hero | Times real time in tier 1 | As tier 2 begins | After some 20 to 40 minutes in it |
|---|---|---|---|
| Warrior | 4.4 to 5.1 | 2.4 | 1.4 |
| Mage | 5.8 to 6.8 | 2.6 | 2.0 |
| Rogue | 2.4 to 2.9 | 1.0 | 0.7 |

- The servers differ, so only one hero's own column to column can be compared.
- **A step cost two to three times as much once tier 2 opened, because of the prisoners' cloth.** The cloth of the prisoners in the cells was worked out every step for nobody to see: half of each step. With `p.ClothPhysics` 0 the Warrior with three tiers open played 8.9 to 9.0 times real time, with it 1.8 to 2.4 (two runs each, on two servers whose processors differ). The next build switches it off when nothing is drawn; on `runs34a` give `args=-dpcvars=p.ClothPhysics=0`.
- An estimate, not a measure: at these rates the Mage opens tier 3 after about 110 minutes of game, the Warrior after about 160, the Rogue after 170 or more; the Rogue at 0.7 times real time may meet the 240 minutes of wall still in tier 2. Tier 3 has twice tier 2's new sets of rooms, so the cap of 240 game minutes a tier may be met there too. **As it stands no hero is likely to reach tier 5 within round 2's four hours**; that will say nothing of the hero.

### To the end (rounds 4 to 8)

Round 4 is `runs34b` with seed 1, round 5 `runs34c` with seeds 2 and 3, round 6 `runs34e`: the runs that faults had cut short, played again from the start; the limits are set past what tier 5 needs. A run ends when Aurorim falls, at 40 deaths in a tier, or after two hours of game without any gain.

| Hero, seed | Ended | Hours of game | Tiers 2 / 3 / 4 / 5 opened at (hours) | Deaths | Put elsewhere | Fights | Aurorim: tries, the last one |
|---|---|---|---|---|---|---|---|
| Summoner 1 | **won** | 16.7 | 0.2 / 1.7 / 4.7 / 9.6 | 0 | 36 | 911 | 1, 38.8 s |
| Mage 2 | **won** | 20.7 | 0.2 / 1.7 / 4.8 / 10.2 | 29, all in tier 5 | 72 | 936 | 8 |
| Warlock 1 | **won** | 21.3 | 0.2 / 2.0 / 5.6 / 12.1 | 0 | 34 | 1000 | 1, 55.6 s |
| Summoner 2 | **won** | 22.0 | 0.2 / 1.7 / 5.1 / 12.0 | 0 | 79 | 991 | 1, 42.8 s |
| Rogue 2 | **won** | 25.8 | 0.2 / 1.8 / 5.2 / 11.5 | 0 | 99 | 863 | 1, 31.3 s |
| Warrior 1 | **won** | 28.5 | 0.2 / 2.3 / 6.9 / 15.9 | 0 | 46 | 1016 | 1, 35.7 s |
| Mage 3 again (round 6) | **won** | 16.5 | 0.1 / 1.6 / 4.4 / 9.3 | 4, all in tier 5 | 5 | 916 | 1, 73.5 s |
| Rogue 1 again (round 6) | **won** | 18.5 | 0.2 / 2.2 / 5.6 / 11.3 | 0 | 15 | 766 | 1, 31.4 s |
| Warlock 2 again (round 6) | **won** | 20.6 | 0.2 / 1.9 / 6.0 / 11.9 | 0 | 17 | 968 | 1, 45.2 s |
| Mage 1 (round 6) | **won** | 20.7 | 0.1 / 1.5 / 4.4 / 10.0 | 29: 4 in tier 4, 25 in tier 5 | 22 | 1050 | 10, the last 68.6 s |
| Martial Artist 1 (round 6) | **40 deaths in tier 5** | 19.3 | 0.2 / 2.1 / 5.7 / 12.1 | 40, all in tier 5 (9 of them to one usurper, a Broodmother) | 7 | 797 | not met |
| Warlock 3 again (round 6) | **won** | 21.0 | 0.2 / 1.9 / 5.7 / 11.9 | 0 | 10 | 1011 | 1, 40.4 s |
| Warrior 3 again (round 6) | **won** | 28.8 | 0.2 / 2.4 / 6.4 / 15.8 | 2: 1 in tier 2, 1 in tier 4 | 9 | 1045 | 1, 24.5 s |
| Summoner 3 again (round 8) | **won** | 17.2 | 0.2 / 1.7 / 5.2 / 9.7 | 1, in tier 5 | 9 | 979 | 1 |
| Warrior 2 again (round 8) | **won** | 27.9 | 0.2 / 2.0 / 6.8 / 16.5 | 0 | 17 | 1004 | 1, 24.5 s |
| Warrior 4 again (round 10; in round 7 ten hours of wall ended it in tier 5, unbeaten) | **won** | 28.9 | 0.2 / 2.2 / 6.7 / 15.7 | 0 | 13 | 1005 | 1, 30.8 s |
| Warrior 5 (round 7) | **won** | 29.1 | 0.2 / 2.6 / 7.6 / 16.2 | 0 | 12 | 998 | 1 |
| Rogue 3 again (round 11; in round 8 ten hours of wall ended it in tier 5, unbeaten) | **won** | 18.7 | 0.2 / 1.8 / 5.2 / 10.6 | 1, to Aurorim | 13 | 854 | 2, the last 34.1 s |
| Martial Artist 2 again (round 8) | **won** | 21.1 | 0.2 / 1.9 / 6.1 / 12.6 | 5: 3 in tier 3, 2 in tier 5 | 7 | 941 | 1, 33.9 s |
| Martial Artist 3 again (round 8) | stopped in tier 5: two hours without any gain | 20.2 | 0.2 / 1.8 / 5.4 / 11.3 | 38: 1 in tier 4, 37 in tier 5 (29 in one set of rooms) | 11 | 871 | not met |
| Martial Artist 4 (round 7) | stopped in tier 5: two hours without any gain | 22.1 | 0.2 / 1.8 / 5.1 / 11.2 | 33, all in tier 5 (28 in one set) | 8 | 950 | not met |
| Martial Artist 5 (round 7) | stopped in tier 5: two hours without any gain | 23.6 | 0.2 / 2.1 / 5.7 / 12.6 | 32, all in tier 5 (26 in one set) | 8 | 951 | not met |
| Summoner 1 once more (2026-12-30, commit `805227e1`) | **won** | 15.6 | 0.2 / 1.6 / 4.4 / 8.9 | 1, in tier 5 | 6 | 819 | 1 |
| Mage 1 once more (2026-12-30, the same) | stopped in tier 5: two hours without any gain | 21.4 | 0.2 / 1.6 / 5.1 / 9.9 | 42: 1 in tier 4, 41 in tier 5 (27 in one set, 10 in the next) | 18 | 984 | 9, none won |
| Warrior 2 | the run's limit of ten hours of wall, in tier 5 | 18.7 | 0.2 / 2.2 / 7.4 / 17.3 | 0 | 39 | 658 | not met |
| Summoner 3 | stopped in tier 5: two hours without any gain | 13.8 | 0.2 / 1.8 / 5.4 / 10.2 | 0 | 36 | 633 | not met |
| Warlock 2 | stopped in tier 5: a fault (a great wall, set 0,2 room 31) | 30.3 | 0.2 / 2.0 / 6.6 / 16.0 | 0 | 65 | 1027 | not met |
| Martial Artist 3 | stopped in tier 5: a fault (a usurper with no floor, set 4,0 room 22) | 22.2 | 0.2 / 2.1 / 6.0 / 11.9 | 0 | 43 | 832 | not met |
| Warlock 3, Rogue 3, Mage 3 | stopped in tier 5: the same fault, set -3,4 room 42 | 19.1, 14.9, 14.4 | tier 5 at 12.7, 10.6, 9.8 | 0, 0, 7 | 43, 47, 31 | 774, 548, 656 | not met |
| Rogue 1 | stopped in tier 4: a foe she struck at for two hours and never reached | 11.1 | 0.2 / 2.0 / 5.2 / - | 1 | 18 | 413 | not met |
| Warrior 3 | stopped in tier 2: 40 deaths to one band, going back for her things with a dagger | 1.3 | 0.2 / - | 40 | 2 | 65 | not met |

What it says and does not say:

- **Every hero who came to Aurorim beat him, but for the Mage once**; most at the first try, in 24 to 74 seconds. The Mage needed eight and ten tries in two of her runs and lost all nine in a third, the Rogue two in one of hers.
- **The Mage's lost dungeon (seed 1, which she had won before with 29 deaths)**: in tier 5's first eight hours she fell four times; then a band of five in the last set (Mountain Titan, Broodmother, Daemon Hunter, Stone Golem, Scythe Alpha) killed her about every seven minutes, and Aurorim nine times in 4 to 41 seconds, 46 to 907 damage into him. It is not the Martial Artist's fault over again: her most hit points stayed at 112, so no ring was lost. She has the fewest hit points of the six and falls the most often of those who win; three wins in four say that she can, not how surely.
- **On `runs34e` the faults are gone**: of the runs played again there that have ended none was stopped by the game, and she is put elsewhere 5 to 22 times instead of 31 to 99.
- **The Martial Artist won one of her five dungeons** (the second, with 5 deaths); the four others ended in tier 5, after 32 to 40 deaths there, and were won, all four, once she kept her things when she fell ([why](#why-the-martial-artist-does-not-get-through-tier-5)). The Warrior, the Warlock, the Rogue and the Summoner won each dungeon that was played to its end; the Mage lost one of four.
- **The hours are the pilot's**: it opens every chest it can reach and walks back to what it left. The tiers opened are the fairer measure: tier 5 opens after 9.6 to 16.0 hours, the Summoner and the Mage first, the Warrior and the Warlock last.
- One dungeon a seed: two runs of different seeds differ by the dungeon as much as by the hero (the Summoner's two by a third).
- The runs of one seed cut short when the servers ran out of memory or a build was changed are left out.

| Hero | What did her damage (share, a blow) |
|---|---|
| Warrior 1 | Alien Mace 58 % (137), Dwarf Crossbow 18 % (38), Knight's Flail 15 % (100), Crossbow 7 % (31) |
| Mage 2 and 3 | Fire 32 % (34), Dark Fire 22 % (34), Bone Spear 14 % (53), Frost Shard 12 % (43), Gale 8 % (31), Ash Ward 6 % (29) |
| Warlock 1 | Fire 34 % (37), Frost Shard 19 % (38), Bone Spear 10 % (60), Dwarf Crossbow 8 % (56), Curse of Rot 5 % (22) |
| Warlock 2 and 3 | Fire 36 % (31), Frost Shard 23 % (38), Bone Spear 9 % (58), Dwarf Crossbow 9 % (52), Curse of Rot 7 % (26) |
| Rogue 2 and 3 | Dwarf Crossbow 86 % (68), Crossbow 14 % (48) |
| Martial Artist 3 | Fists 45 % (117), Straight Punch 13 % (32), Roundhouse Kick 11 % (108), Smashing Strike 11 % (85), Side Kick 10 % (59) |
| Summoner 1 | Fire 50 % (46), Dark Fire 48 % (44); **her summons' blows are not counted here** |

- **The Rogue never needed a dagger or a trap**: a crossbow did it all. **What the Summoner's summons did is not known**: this count leaves out an ally's blows (corrected 2026-12-30: it said "next to nothing"). The pilot summoned some 60 times a dungeon, against 5,500 casts of Fire and Dark Fire.
- Crafted by kinds: Martial Artist 37, Warrior 32, Mage 19, the others 15. The pilot makes what it can use at once, so this is less than each could have made (Mage 73 kinds, Warlock 40, Martial Artist 37, Rogue 16).

### Why the Martial Artist does not get through tier 5

Tier 5 alone, each run's fights there added up:

| Hero, seed | Deals a minute of fight | Takes a minute | Hits taken | Her most hit points | Falls |
|---|---|---|---|---|---|
| Martial Artist 1, 3, 4, 5 | 2821, 2909, 2938, 3003 | 869, 616, 701, 684 | 666 to 1372 | 504 | 40, 36, 33, 32 |
| Martial Artist 2 (won) | 2806 | 516 | 860 | 504 | 2 |
| Warrior 3, 5 | 3162, 2838 | 294, 317 | 1430, 1385 | 482 | 0, 0 |
| Warlock 2, 3 | 2875, 3186 | 188, 179 | 554, 650 | 400 | 0, 0 |
| Mage 1, 3 | 2726, 3097 | 122, 97 | 543, 361 | 112 | 25, 4 |
| Summoner 3 | 2914 | 81 | 283 | 170 | 1 |
| Rogue 1 | 4759 | 71 | 145 | 180 | 0 |

- **It is not her blows**: she deals what the others deal. **She takes two to three times the Warrior's damage** with as many hit points: she fights at arm's length as the Warrior does, without a shield and in armour that takes off 24 % where the Warrior's takes off 49 %.
- **Then her first deaths make the next ones**: her things lie where she fell, her rings among them, and she comes back with 252 hit points or less where she had 474 to 504. In the last three runs nearly all the deaths after the first five to nine began so, in the same room, every five to seven minutes, until two hours had passed without a gain. The pilot shares the blame: it goes back at once, and into a fight with a tenth of her hit points left; a player would rest, or make another ring first.
- **Told apart (round 9, 2026-12-29):** the same four dungeons again with the game's own option "When you die: keep your items" and nothing else changed. **She won all four**, with 13 deaths in all where the lost runs had 143:

| Dungeon | Dropping her things | Keeping them | Hours of game | Takes a minute in tier 5 | Aurorim |
|---|---|---|---|---|---|
| 1 | lost, 40 deaths in tier 5 | **won**, 1 death | 20.0 | 604 | 131.9 s |
| 3 | lost, 37 | **won**, 1 | 20.7 | 568 | 50.9 s |
| 4 | lost, 33 | **won**, 9 | 20.6 | 633 | 55.9 s |
| 5 | lost, 32 | **won**, 2 | 20.3 | 555 | 50.3 s |

- So what stops her is the loss of her rings where she falls, not her strength: she still takes about twice the Warrior's damage a minute, and wins. Her numbers were left as they are.

## Crafts

`mode=craft` on `runs34b` (2026-12-28, all six; `runs34a` gave the same numbers for five): each of the castle's 157 recipes tried through its station's own panel, with everything granted (parts, the recipe learned, its item looted, all five tiers open), then worn, wielded, drunk or read. On `runs34a` the Warrior's job reloaded the level without end ([below](#changed-since-runs34a)); a list takes 12 to 13 seconds of wall a hero now.

| What she can make and use | Mage | Warlock | Rogue | Martial Artist | Summoner | Warrior | Of |
|---|---|---|---|---|---|---|---|
| **All** | **107** | **86** | **56** | **77** | **86** | **82** | 157 |
| Potions (healing, mana, speed, elixirs) | 24 | 3 | 3 | 24 | 3 | 3 | 24 |
| Draughts and resistance wards | 8 | 8 | 8 | 8 | 8 | 8 | 8 |
| Scrolls | 36 | 24 | 0 | 0 | 36 | 0 | 36 |
| Food | 19 | 19 | 19 | 19 | 19 | 19 | 19 |
| Materials (ingots, inks) | 7 | 7 | 7 | 7 | 7 | 7 | 7 |
| Repair | 7 | 7 | 7 | 7 | 7 | 7 | 7 |
| Socket stones | 0 | 6 | 6 | 6 | 0 | 6 | 6 |
| Runes (weapon, armour) | 0 | 3 | 3 | 3 | 0 | 3 | 3 |
| Glyphs (a spell) | 3 | 3 | 0 | 0 | 3 | 0 | 3 |
| Armour | 0 | 3 | 1 | 1 | 0 | 12 | 27 |
| Shields | 0 | 0 | 0 | 0 | 0 | 5 | 5 |
| Weapons | 0 | 0 | 0 | 0 | 0 | 9 | 9 |
| Ring | 1 | 1 | 1 | 1 | 1 | 1 | 1 |
| Angel Token | 1 | 1 | 0 | 1 | 1 | 1 | 1 |
| Torch | 1 | 1 | 1 | 0 | 1 | 1 | 1 |

| By the tier a recipe asks for | Mage | Warlock | Rogue | Martial Artist | Summoner | Warrior | Of |
|---|---|---|---|---|---|---|---|
| any | 46 | 55 | 51 | 51 | 46 | 52 | 55 |
| 1 | 8 | 4 | 0 | 4 | 4 | 23 | 31 |
| 2 | 15 | 10 | 4 | 9 | 10 | 5 | 17 |
| 3 | 15 | 5 | 1 | 7 | 9 | 1 | 15 |
| 4 | 10 | 6 | 0 | 2 | 8 | 1 | 11 |
| 5 | 13 | 6 | 0 | 4 | 9 | 0 | 13 |
| 7 to 29 (the deepiron grades) | 0 | 0 | 0 | 0 | 0 | 0 | 15 |

- **"As she begins, 0 come out" is as it should be**: she starts with no material at all, so every recipe is refused for its parts. It says nothing else.
- Nobody makes the 15 deepiron grades: the castle has five tiers.
- **What each run could make with what it had found**, by tier, is written from `runs34b` on (`collect`: "could have made with what she found"): in whole dungeons the Mage 73 kinds, the Warlock 40, the Martial Artist 37, the Rogue 16.
- The best of each kind by tier: the brewers' best healing or mana potion gives back 95 % at tier 5, everyone else's stays at 35 % from tier 2 on; the Warrior's best craft armour takes off 49 % of a blow (from tier 4), the Warlock's 29 %, the Rogue's and the Martial Artist's 24 %, the Mage's and the Summoner's none.

**Where each part is found** is in [recipe_sources.md](recipe_sources.md): every recipe, its parts, who can use what comes out, and each part's place (dungeons, towns, caves, wilds, farms). The dungeons alone give the parts of 109 of the 157 recipes, with the towns 125, with the caves 146, with the wilds and farms all.

### Against the rules as written

`docs/game-guide.md` and `CLAUDE.md` give each class her own craft. The game does what they say:

| Hero | Her own craft, as documented | Measured |
|---|---|---|
| Warrior | the forge: a tier-1 copy of a weapon, shield or armour she has looted | the forge's 22 are refused to the other five ("Only the Warrior works the forge"); she makes and can use all 22: 9 weapons, 5 shields, 8 sets of armour. In round 1 she forged 16 of them |
| Mage | healing and mana potions; scrolls of every type | yes: 24 and 36 |
| Warlock | scrolls of offense and curses | yes: 24 |
| Rogue | none | none. The guide also lists Angel Tokens for her: she makes one but has no use for it (her arts rise by manuals) |
| Martial Artist | healing and mana potions | yes: 24 |
| Summoner | scrolls of every type | yes: 36 |

### Are they equal?

No. What sets them apart is each class's own craft; food, repairs, draughts and materials are everyone's.

- **The Rogue has no craft of her own**, and from tier 3 up exactly one thing to make (a meal). She falls behind by tier: 4 things at tier 2, 1 at tier 3, none at 4 and 5.
- **The Mage has two** (potions and scrolls) where every other class has one or none: 61 of the 87 things of tiers 1 to 5, against 40 (Summoner), 31 (Warlock), 30 (Warrior), 26 (Martial Artist), 5 (Rogue).
- **The Warrior's stops at tier 1** by its rule: from tier 2 up nothing of the forge grows with her. Her list says so: 23 things at tier 1, 5 at tier 2, one each at tiers 3 and 4, none at 5.
- **Things made that the maker cannot use**: socket stones and runes for the Mage and the Summoner ("Nothing to set it in": no weapon in hand, no armour), deepiron armour for both, the torch for the Martial Artist, the Angel Token for the Rogue.

What I would change, for the user to decide: a craft of the Rogue's own that grows by tier (poisons and traps, by her arts); the forge's copies at the open tier instead of tier 1; the recipes a hero can never use hidden or marked on the panel.

## Aurorim alone

`runs34e`, 2026-12-29: all five tiers open and Aurorim set from the start, his band 6 to 10, three seeds a hero, twelve deaths at most. She carries what `SourceArt/mistward/balance6.json` calls a hero's kit of tier 5 (a weapon or tomes, armour, one ring) and six each of the Legendary healing, mana and speed potions.

| Hero | Fair: won | Minutes of game | Deaths | Hell (the hardest): won | Minutes | Deaths |
|---|---|---|---|---|---|---|
| Mage | 3 of 3 | 7 to 15 | 1, 1, 0 | **3 of 3** | 21, 5, 4 | 6, 5, 7 |
| Warlock | 3 of 3 | 4 to 6 | 0 | 2 of 3 | 12, 6 | 8, 3 (lost: 12) |
| Warrior | 3 of 3 | 2 to 6 | 0 | 1 of 3 | 19 | 4 (lost: 12, 12) |
| Rogue | 3 of 3 | 1 to 5 | 0 | 0 of 3 | | 12 each |
| Martial Artist | 3 of 3 | 4 to 17 | 0 | 0 of 3 | | 12 each |
| Summoner | 3 of 3 | 3 to 7 | 0 | 0 of 3 | | 12 each |

- **Properly equipped, every hero beats him at the game's own difficulty.** What stopped a hero before him was the way there: the Martial Artist's 40 deaths were in tier 5's rooms, none of them his.
- **At the hardest difficulty the heroes come apart**: the Mage wins every time, after five to seven deaths; the Rogue, the Martial Artist and the Summoner never.
- Three seeds each: 3 of 3 against 0 of 3 says something, 1 of 3 against 2 of 3 does not. The pilot is no expert: of the secondary abilities it used one (the Rogue's caltrops, at the hardest).

## What each thing is worth

`mode=trial` on `runs34e` (2026-12-29, three seeds a hero and tier). For one hero, one thing at a time: every weapon, spell, scroll, ability, slash, socket stone, ring, armour, shield and used item she can have is given, used on a pack for eight seconds, and set beside the same seconds with nothing given. Tier 1: three foes. Tier 5: eight Bear Warriors (tier 4: the castle has no common kind of tier 5). Times the plain:

| Hero (what she has with nothing given) | Tier 1: what adds most damage | Tier 5: what adds most damage | What keeps her best (damage taken; tier 5 unless said) |
|---|---|---|---|
| Warrior (Dagger) | Alien Mace 3.1, Wrist Blade 2.7, Orc Warhammer 2.6, Ursag's Horn Blade 2.5 | Wrist Blade 2.7, Troll's Maul 2.5, Ursag's Horn Blade 2.4, Kukri 2.3 | Epic Plate 0.37, White Socket Stone 0.39, Sweeping Push 0.5, Broddi's Shield 0.6 |
| Mage (Fire) | Dark Fire 2.0, Bone Spear 1.7, Spell Boost 2 1.2 | Dark Fire 1.75, Spell Boost 1.2 | Recharge Shield 0.0, Black Candle 0.74 |
| Warlock (Sword) | Bone Spear 2.8, Dark Fire 2.5, Alien Mace 2.4, Orc Warhammer 2.0 | Dark Fire 1.6, Bleeding Shield 1.3, Mana Blade 1.25; **no weapon beats her Sword** | Blinding Shield 0.0, Mana Shield 0.33, Dardan's Armour 0.49 |
| Rogue (Daggers) | Dwarf Crossbow 2.3, Wrist Blade 2.0, Shadowstep 2.0, Thousand Cuts 1.8 | Acid Flask 1.6, Wrist Blade 1.5, Death Lotus 1.3 | Smoke Bomb 0.0, Shadowstep 0.08, Thousand Cuts 0.42 |
| Martial Artist (Fists) | Wrist Blade 2.5, Side Kick 2.05, Dexterity Ring 10 2.0 | Dexterity Ring 10 2.0, Wrist Blade 1.7, Side Kick 1.4 | Flash Step 0.2, Deepiron Mail 0.6 |
| Summoner (Fire) | Dark Fire 2.2, Wrist Blade 2.1 | Dark Fire 1.75, Wrist Blade 1.3 | Elixir of Iron Hide 0.75 |
| Everyone | Elixir of Might 1.25, Bleeding Idol 1.25, Feast Pie 1.15, Black Candle 1.15 | the same | Thorned Crown 0.85, Elixir of Iron Hide 0.75 |

What stands out:

- **Dark Fire beats every later spell by hand**: against eight foes the Mage's Bone Spear dealt 0.41 of her Fire, Shadow Lash 0.56, and nothing but Dark Fire and Fire Bolt reached it.
- **Her first summoning costs the Summoner more than it brings** (the nine later ones were not tried, and no summon stood at the end of the eight seconds): Summon Tier 1 gave 0.2 of what her Fire alone deals (tier 1) and 0.17 (tier 5), and she took 2.5 times the damage. Her four minion abilities made no difference here: with nothing summoned they have nothing to act on.
- **Tried again on 2026-12-30** (40 seconds, an ally's blows counted, all ten): her first summoning gives half of what her Fire deals, on top of it, the eighth 1.4 times as much. The eight seconds above were too short for a summon to earn its cast.
- **The Martial Artist takes the most** with nothing given (719 at tier 5 against 392 for the Warrior, the Warlock and the Rogue, 196 for the Summoner, 176 for the Mage): the one hero who died her way out of a whole dungeon.
- **Dexterity Rings do nothing for the Rogue's blows** (all ten alike) and double the Martial Artist's.
- **The Wrist Blade is among the best weapons of everybody**, the Mage excepted.
- No difference seen by anybody: Ring of the Echo, Miner's Lucky Stone, Glow-worm Amulet, Gilded Skull and the draughts against poison, cold, heat, fog and dark. They act outside a fight or on something this trial has not got.

What it can and cannot say:

- The foes have 2000 times their health so that they last: whatever takes a **share** of their health counts far too much, and they may be counted as elites. Compare things of one kind.
- She stands and strikes; she does not walk, dodge or run out of mana. A thing that helps by moving shows nothing here.
- One seed is one trial: use three or more. A pack of three is always won with a kit; a pack of eight presses her.
- This is not the plan's wording (pairs of whole fights to the end); it was chosen because it gives each thing the same time and needs no winner. `fight_jobs.py` still plays whole fights with a kit.

## What no run has used

**In whole dungeons (rounds 4 and 5), by nobody:** any socket stone, a ward set, the boss's teleporter, an Angel Token, a tome, the Charm, Echo and Lucky rings, the librarian's table. Only the Rogue drank a Speed potion, only the Warrior used a Shield item. **By kind:**

| Kind | Used |
|---|---|
| Secondary abilities | the Rogue's 2 or 3 of 16; none by the other five |
| Slashes | the Warrior 2 of some 30 |
| Spells | Mage 8, Warlock 8; never Blizzard, Fireball, Meteor Storm, Soul Rend, Starfall, Void Rift, Apocalypse |
| Scrolls | Mage 20, Warlock 30, Summoner 24; the highest never |
| Stations | the anvil and the oven; the alchemist's by the Mage and the Martial Artist |

Not used is not the same as not found: the pilot readies the spells it began with and spends no Angel Token. What these things are worth comes from the trials, which give each by hand.

From round 1 (tier 1 only, one seed: most of these need a deeper tier to be found at all).

| Kind | Warrior | Mage |
|---|---|---|
| Secondary abilities | none of 6 | none of 6 |
| Slashes | none | not hers |
| Scrolls | reads none | none |
| Rings and charms | none | none |
| Socket stones, wards | none | none |
| Stations | not the alchemist's, librarian's, oven | not the librarian's, oven |
| Weapons, spells | 3 families of weapon | 3 spells (Fire Bolt, Dark Fire, Frost Shard) |
| Places | bookshelf, vault, prisoner, teleporter, usurper | the same |

Round 2 has met a usurper. The full lists: `collect`. After the whole dungeons, what is still unused is given by hand (`kit=`) or measured by the trials.

## Gathering in the wilds

Three rounds (2026-12-30 and 31, build `wild34b`, `mode=wild`): the six heroes, half an hour of game each, in the land of tiers 1 to 5 and in eight regions of any tier (arctic, canyons, jungles, marshes, volcanoes, mountains, dinosaur steppes, wasteland), by three seeds on the game's one continent. 234 runs, 39 a hero, all ended by their time. How it is played: [headless.md](headless.md#gathering-in-the-wilds).

| Hero, on average of 39 runs | Finds | Deaths | Damage taken | Places given up |
|---|---|---|---|---|
| Warrior | 56 | 0.8 | 233 | 5.8 |
| Mage | 55 | 0.4 | 93 | 5.6 |
| Warlock | 56 | 0.6 | 119 | 6.1 |
| Rogue | 52 | 0.7 | 126 | 6.9 |
| Martial Artist | 53 | 1.6 | 351 | 7.3 |
| Summoner | 53 | 0.5 | 109 | 5.9 |

- **The wilds favour no class**: every hero finds as much, and what one lacked another found is five or six things of a rare kind each. They differ in what it costs them, as in the dungeon: the Martial Artist is hurt the most, the Mage the least.
- **Four things come most**: Iron Ingots (4,109), Copper Ingots (3,853), Straw Rope (3,079) and Seraph Feathers (2,241, in the land of every tier, though only the Angel Token and four recipes of tier 5 ask for them). Herbs and essences come by ones and twos: a potion a class can brew needs a hunt of its own.
- **What a region gives is its own**: Sandroot and Sunpetal in the canyons, Bog Lily in the marshes, Ash Root and Sulfur Bloom by the volcanoes, Shadecap in the jungles, Frost Lichen and Coarse Hide in the arctic, as the game's tables say. The steppes and the wasteland give the most kinds (52 and 49 over their runs), the mountains the fewest (28).
- **Little could be made on the way**: the brewers their small and medium potions, the scroll classes the first scrolls, wards whose recipe was found, bread and travel cake, and shells for the bunkers' guns. No run had all the parts of a repair kit at once.
- **Twenty-five of the 87 parts the recipes take from the wilds or the farms were found by no run** (35 after the first round; the later ones found wood, timber and hardwood, light leather, raw meat, scrap metal, honey, plums, dinosaur eggs and Stormglass Essence). Twenty-one of the 25 lie in structures and ruins, which the pilot gave up far more often than it reached (great ruins 39 reached, 219 given up): fur, frost quartz, the sea's food, the caves' mushrooms. So most of this is a limit of the pilot, **not a fault shown in the game**.
- **Frostleaf is one of them for a reason in the game**: a region's herb lies only at its ore veins, herb patches and woodcutters' clearings, and `poi.json` puts none of the three in the arctic regions, the glaciers, the tundras or the cold steppes. The herb that keeps the cold off is left to the high peaks, the taigas and the chest of one kind of structure, not the lands she needs it in. Not changed.
- Of the wilds' boxes 702 were locked and not hers to open; the runs left alone those someone would notice.

## The pilot itself

- **Rooms with a pocket.** She was held at the same places in every hero's run of seed 1: set 0,0 rooms 34 and 0, set 0,-1 room 38, set -1,-1 room 41. Furniture cuts a few free tiles off from the rest of the room; no door, arena or cell had to do with it. She got in on the last straight steps to a chest, or by autoplay's jump, and no path over the tiles leads out. Each cost about two minutes of standing and two moves by hand.
- **Ways she could not get through.** In rounds 2 and 3 every hero stood before some place for hours of game (the Mage in set 0,-1 from minute 21 to 170; all four who reached tier 3 in round 3 found next to nothing there). The places were played again on this machine with what stood in the way written down (`snag`: the mesh and where). Four causes, the first three faults of the game that hold a player too:

  | What | Where | Cure |
  |---|---|---|
  | **A wall's collision 5 m longer than its stone.** `SM_ST_MainHall_LargeWall_02` (Dwarven Citadel; `Wall_Block` of the dwarven halls on every dungeon map) is drawn 3 m wide; its collision ran 5 m past it on one side, over the open doorways there. Of the castle's 90 meshes the only one whose collision reaches 15 cm or more past what is drawn | tier 3's dwarven sets | `987 walls`: a box of the drawn wall |
  | **A teleport trap into a locked vault**, its key in another room: no way out | set 1,1, the Martial Artist | the trap chooses no locked room, and a vault opens from the inside (`rd.WayOut34`) |
  | **A crusher's block across a hallway**: 90 cm high, 38 cm free beside it; it could only be jumped | set 0,-1, the Mage and the Martial Artist | in a hallway the block stands 40 cm high, under her step; in a room as before (`rd.WayOut34`) |
  | **The pilot's own**: near a tile's middle it left that point out and cut the corner into the door's jamb; within 2.5 m of a goal it went straight on, through a wall too | all tiers | the straight way only where a body of her size has room; only within one room |
  | **Weapons behind the wall.** In a round armory a table's place can lie outside the room: the table was refused, its four weapons were laid there all the same, 3 m behind the wall. A player never sees them; the pilot walked at the wall | sets -1,0 (seed 1), 2,-1, -2,-1, -3,0 (seed 2), 2,0 (seed 3) | the table nearer the room's middle, off its lanes; no table, no weapons (`rd.WayOut34`) |
  | **A usurper with no floor under him.** In a round throne room the place before the throne can lie outside the floor: he was set there, fell out of the dungeon and was never seen | set -3,4 (seed 3) | such a monster is set on the room's nearest free tile (`rd.WayOut34`). The Mage of round 5, put down there by the pilot, fell for two hours and her run ended; the pilot puts her only on a floor now |
  | **A crusher's landed block still a way.** Every hidden box that held her was one, 90 cm high: the paths went through it | rooms of every tier | its tile is no way any more; where that would cut a room, or before a door, it is sunk to 40 cm |
  | **Ways through locked vaults.** 79 of 99 stops at a door were a vault's; F says "vault locked", as it should | all tiers | the paths go round a locked vault, the monsters' too; the pilot leaves what is behind one until it has the key |

  Played again with the cures, 19 minutes of game at each place: all four went on (no move by hand at the three walls and doors; one in the Mage's, a foe not reached). `868 wayout34` measures every doorway of nine sets with a body of her size, and opens a vault from the inside.
- **Would a player be held there too? Not known.** The next build finds out: it looks for a way out on foot in steps of 50 cm, then with a jump, and writes which it was (`walk`, `jump`, `none`). `none` would be a fault of the game's furniture.
- **`TVector::Rotation(): ... contains NaN`** came once in the runs of the Warrior, Mage, Rogue and Martial Artist (the engine says it once a process). No harm was seen. The call stack was written by the next build: a monster's own step in a chase is no number. **Why is not known**; such a step is not taken any more, and is written down (`RDNAN34`).

## Changed since `runs34a`

In `runs34b` and later:

- A pocket is walked or jumped out of; when she must be put elsewhere, only on a tile that leads on.
- **The level can no longer be left.** The Warrior's recipe job stood beside the forge, which is near the castle's way back to the town. Her F took that way; the town is not in the package, the engine opened the castle again with no hero, and so 746 times in 35 minutes, each time deleting the lines written before. The way back is shut in a run, the file is never deleted by a later level, and a run whose level is left ends as an error. *Runs on `runs34a` can still meet this.*
- **The stations' own F is tried again.** `runs34a` says no station opens with F: the check stood on the middles of the four nearest free tiles, out of F's reach. It proves nothing about the game; both heroes used the anvil in their runs. It stands close round each station now.
- `doing` no longer keeps an old word when she has no goal.
- `mode=trial`; the amounts, the slots and "could have made"; what a step costs.
- `map` and `trail` lines: each set of rooms as she comes to it, and her way, a point a second of the game's clock with the place she is going to (the dashboard's maps); `mode=map` the whole dungeon of a seed.
- F at a shut door autoplay left shut (three of round 4's first twenty rescues), and no more tries at an arena's or a throne room's marker, which has nothing to press F at (51 times in its first two hours of play).
- `at=<x>,<y>` begins a run at a place of an earlier one (with `open_tiers`): a fault is tried again in minutes.
- A foe her blows do not reach is given up after 150 seconds, being hurt by it or not (the Rogue of round 4 struck at one for over two hours, 6,686 blows, none landed); a set she has died in three times is left for half an hour (the Warrior of round 5 died 40 times to one band, going back for her things with a dagger).
- A run ends itself after two hours of game without any gain ("not reached: two hours without any gain"); its other limits are set past what tier 5 needs.

## After the list of 2026-12-31

Build `l35f` (2027-01-01): the five crafts of [crafts35.md](crafts35.md), later spells stronger for every further foe they reach, no armour slows her, medium and heavy armour costs her 10 % and 20 % more fire, cold and lightning and is heard from farther.

### What she can make now

`mode=craft`, as [above](#crafts): each of now 405 recipes through its station's own panel, everything granted, the castle's five tiers open.

| By the tier a recipe asks for | Mage | Warlock | Rogue | Martial Artist | Summoner | Warrior | Of |
|---|---|---|---|---|---|---|---|
| any | 54 | 64 | 60 | 59 | 54 | 61 | 64 |
| 1 | 8 | 4 | 7 | 5 | 4 | **23** | 39 |
| 2 | 15 | 10 | **16** | 10 | 10 | **15** | 40 |
| 3 | 15 | 5 | **15** | 8 | 9 | **11** | 40 |
| 4 | 10 | 6 | **17** | 3 | 8 | **11** | 39 |
| 5 | 13 | 6 | **19** | 5 | 9 | **10** | 43 |
| 6 to 30 (the forge's, the wraps' and the deepiron's grades) | 0 | 0 | 0 | 0 | 0 | 0 | 140 |
| **All** | **115** | **95** | **134** | **90** | **94** | **131** | 405 |
| Before the list | 107 | 86 | 56 | 77 | 86 | 82 | 157 |

- **The Rogue has gone from the fewest to the most**: 36 poisons and 33 traps. At tiers 2 to 5 she has 16, 15, 17 and 19 things to make where she had 4, 1, 0 and 0.
- **The Warrior's forge now gives her something at every tier**: 30 weapons, 13 shields and 24 sets of armour, where tier 5 had nothing.
- **The Martial Artist has one set of wraps a tier and no more**: at tiers 4 and 5 she still has the fewest things to make (3 and 5). The sets are hers alone and from tier 3 on better than anything else she can wear; it is the number that is small.
- 29 of the Rogue's traps answered "not in the middle of a move" or "4 traps of yours are waiting already": the count lays one straight after another. They are counted as usable, for each was laid and worked in the trials below.

### Each thing's worth now

`mode=trial`, 33 jobs: eight seconds at a pack of eight, three to nine seeds, times what she deals with nothing given. What changed:

| Hero | Before | Now |
|---|---|---|
| Warrior: best by the forge | tier 1's: under what she finds | Master-Forged Troll's Maul 3.4 times her Dagger, Master-Forged Ursag's Horn Blade 3.2; the best thing found at tier 5 is the Wrist Blade with 2.7 |
| Rogue: her daggers poisoned | no poisons | 1.1 to 1.35 times at grades I and II, 1.4 to 1.7 at III to V (Adder Venom, Last Breath, Creeping Nightshade, Widow's Kiss). Cold Sap, Madcap Spore and Basilisk Bile add no damage: they slow, confuse and hold |
| Rogue: one trap laid | no traps | Widow's Web V 8.3, Fire Pot 3.2 to 4.9, Hunter's Pit 3.3 to 3.7, Deadfall 2.8 to 3.6, Venom Mist 2.6 to 3.8, Spike Trap 1.9 to 2.5, Jaw Snare 1.2 to 1.3; the Ram Plate and the Displacer take foes off her instead (38 % less damage taken) |
| Martial Artist: her armour, damage taken | the best she could wear: Orc Bruiser's Armour 0.63, Deepiron Mail 0.60 | wraps of tiers 1 to 5: 0.76, 0.63, 0.57, 0.51, 0.45 |


What a spell deals to eight foes, times the free Fire Bolt, tier 5 gear, three seeds, with `rd.Group35` off (as it was) and on:

| Spell (its tier) | Mage: before | now | Warlock: before | now |
|---|---|---|---|---|
| Dark Fire (any; not changed) | 1.7 | 1.7 | 1.6 | 1.6 |
| Frost Shard (1) | 0.3 | 1.5 | 0.4 | 1.3 |
| Shadow Lash (3) | 0.6 | 0.8, then **1.2** | 0.7 | 1.0, then **1.5** |
| Bone Spear (4) | 0.4 | 3.6 | 0.6 | 4.3 |
| Gale (4) | 0.3 | 2.5 | 0.4 | 2.4 |
| Life Drain (6) | 0.1 | 0.6 | 0.1 | 1.0 |
| Blood Nova (8) | 0.6 | 1.5 | 0.7 | 1.6 |
| Chain Lightning (9) | 2.7 | 5.2 | 3.5 | 5.7 |
| Mind Spike (9) | 0.4 | 4.7 | 0.6 | 5.4 |
| Plague Cloud (11) | 0.5 | 0.9 | 0.9 | 1.8 |
| Fireball (14) | 1.3 | 1.6 | 1.6 | 2.2 |
| Soul Rend (17) | 0.3 | 2.0 | 0.3 | 1.9 |
| Corpse Explosion (19) | 7.6 | 10.3 | 11.7 | 16.8 |
| Blizzard (20) | 0.7 | 1.6 | 1.4 | 3.4 |
| Hellfire Pillar (22) | 2.5 | 3.5 | 3.0 | 4.3 |
| Void Rift (23) | 1.8 | 2.6 | 2.0 | 2.9 |
| Meteor Storm (26) | 3.6 | 4.7 | 4.3 | 5.9 |
| Apocalypse (28) | 3.7 | 5.8 | 4.1 | 6.3 |
| Starfall (29) | 0 | 0 (see below) | 6.5 | 9.3 |
| Singularity (30) | 0 | 0 (see below) | 3.2 | 4.8 |

- **"Nothing beats Dark Fire" is over**: ten later spells now do so for the Mage and sixteen for the Warlock (before, six and eight, all of them from tier 9 on).
- **Shadow Lash was still no better than the free bolt** with the share it was given first (25 % for each further foe): its whip reaches three foes, not eight. It has 60 % since, for three foes at most, and deals 1.2 and 1.5 times the bolt (build `l35i`, the same seeds). Counted for eight foes it had dealt them five times its blow, more than spells of tier 20.
- Life Drain gives her the health back and Frost Shard slows, which these seconds do not count.
- **The Mage dies before her greatest spells come down.** Starfall and Singularity did nothing in eight of her nine tries: with 91 to 112 hit points and no armour she fell to eight foes during the cast. In the ninth, at tier 3, she lived, and Starfall dealt the Warlock's 12,857 to the digit. The spells are right; she cannot stand and cast them in the middle of a pack.
- The long casts' own numbers are for one cast in eight seconds and a full pool: Starfall costs 240 mana, Apocalypse 300.

### Fights with a kit, before and after

The same 60 fights (a hero, a tier 1 to 10, her kit of that tier, twelve fights each) on the game before the list and on `l35f`; the Warrior's and eight of the Rogue's also with what they can craft now.

- **Every hero wins at every tier, 1 to 10**, as before. Two are not certain: the Warlock at tier 6 (83 % both times) and the Rogue at tier 6 (92 %, now 96 %).
- **The Rogue's fights are 20 to 30 % shorter at tiers 2 to 5** and cost her half the health; the Warrior's are about a tenth shorter at tiers 2 to 5. The others' are the same within what twelve fights can tell.

### Whole castles

Build `l35f`, from the first room with nothing, Fair, things dropped on death, at most 900 minutes of game a tier and 45 hours in all.

| Hero, seed | Ended | Hours of game | Tiers 2 / 3 / 4 / 5 opened at (hours) | Deaths | Put elsewhere | Takes a minute of fight in tier 5 | Aurorim, at the first try |
|---|---|---|---|---|---|---|---|
| Warrior 1 | **won** | 22.0 | 0.2 / 2.1 / 6.1 / 12.5 | 0 | 6 | 304 | 35.7 s |
| Warrior 2 | **won** | 21.5 | 0.2 / 1.9 / 5.7 / 12.5 | 0 | 7 | 315 | 31.5 s |
| Mage 1 | the server's memory ran out (3 GB), in tier 5 | 18.3 | 0.2 / 1.6 / 4.6 / 9.3 | 34, all to one band | 12 | 191 | not met |
| Mage 2 | **won** | 16.2 | 0.2 / 1.7 / 4.5 / 9.7 | 0 | 20 | 80 | 68.4 s |
| Warlock 1 | **won** | 18.4 | 0.2 / 1.7 / 5.1 / 10.2 | 0 | 10 | 185 | 57.1 s |
| Rogue 1 | **won** | 15.5 | 0.2 / 1.8 / 4.5 / 9.6 | 0 | 23 | 68 | 27.4 s |
| Rogue 2 | **won** | 15.2 | 0.2 / 1.7 / 4.6 / 9.1 | 0 | 15 | 78 | 10.9 s |
| Summoner 1 | **won** | 16.2 | 0.2 / 1.8 / 4.7 / 9.9 | 0 | 5 | 82 | 62.3 s |
| Martial Artist 1 | **won** | 16.7 | 0.2 / 1.8 / 4.6 / 9.3 | **0** | 2 | 381 | 39.8 s |
| Martial Artist 2 | **won** | 17.0 | 0.2 / 1.7 / 4.9 / 9.9 | **1** | 5 | 368 | 39.0 s |
| Martial Artist 3 (`l35i`) | **won** | 18.4 | 0.2 / 1.7 / 5.1 / 10.7 | 0 | 6 | 347 | 46.6 s |
| Summoner 2 (`l35i`) | **won** | 17.0 | 0.1 / 1.8 / 5.1 / 9.8 | 0 | 23 | 77 | 47.8 s |
| Warlock 2 (`l35i`) | **won** | 17.7 | 0.2 / 1.8 / 5.3 / 10.5 | 0 | 13 | 180 | 60.4 s |
| Mage 3 (`l35i`) | two hours without any gain, in tier 5 | 13.3 | 0.2 / 1.5 / 4.4 / 8.9 | 29, 27 of them in one set of rooms | 15 | 213 | not met |
| Mage 4 (`l35i`) | two hours without any gain, before Aurorim | 24.4 | 0.2 / 1.6 / 4.5 / 9.8 | 58, all in tier 5: 20 to Aurorim, 27 to one band | 19 | 183 | lost, 20 of 21 tries ended with her fall |
| Mage 5 (`l35i`) | **won** | 17.6 | 0.2 / 1.6 / 5.0 / 9.6 | 11, all in tier 5: 6 to Aurorim | 8 | 127 | lost; 84.6 s at the one she won |
| Mage 6 (`l35i`) | two hours without any gain, before Aurorim | 23.3 | 0.2 / 1.7 / 4.5 / 9.3 | 42, all in tier 5: 8 to Aurorim, 17 to one band | 21 | 159 | lost, 8 of 9 tries ended with her fall |

- **Thirteen of the seventeen are won, and every hero has won at least one.** The four lost are the Mage's.
- **The Martial Artist gets through now.** Dungeon 1, which she had lost with 40 deaths, she won without one. She takes 368 to 381 a minute in tier 5 where she took 516 to 869, and wears the Dragonscale Gi she made herself (42 % off every blow).
- **Nobody who won fell more than once**, where before the winners fell up to 29 times.
- **Armour that does not slow**: the Warrior opens tier 5 after 12.5 hours instead of 15.7 to 17.3, and ends after 22 instead of 28 to 29.
- **The Warrior fights with what she forged**: more than half of her damage in the first dungeon and about half in the second came from forged weapons, the Master-Forged Knight's Flail first. The Rogue deals 5,481 and 6,150 a minute in tier 5 (4,759 before) with the same crossbow and a Dexterity Ring of rank 10.
- **The Mage in dungeon 1 falls to the same band as on the old game** (Mountain Titan, Broodmother, Daemon Hunter, Stone Golem, Scythe Alpha), 34 times, going back every few minutes with 102 hit points. It is that room, and that the computer player does not learn: in the second dungeon she was never killed.
- **In dungeon 3 the Mage falls the same way**, to the same kinds (Mountain Titan, Scythe Alpha, Giant Spider, Broodmother, Daemon Hunter): she came in with 81 of 112 hit points, slew 12 of them in 98 seconds and fell; then she went back for her things 26 times, at best with all 112, and each time lasted 9 to 48 seconds, under 4 to 10 blows.
- **The Mage wins two castles of six.** In dungeons 4 and 6 she opened the way to Aurorim with 37 and 15 deaths behind her, and he killed her 20 and 8 times. His heavier blow takes 132 from her, and she has 112: it kills her at full health, and 9 of the 20 tries she lost in dungeon 4 ended with a single blow. In dungeon 5 he killed her 6 times, 4 of them with that one blow, before she beat him; in dungeon 2, which she won at the first try, three weaker blows took 130 in all.
- **She was no better before the list**: in four castles then she won three, with 4, 29 and 29 deaths, and lost one with 42; in these six, 0, 11, 29, 34, 42 and 58. That is 26 and 29 deaths a castle, with the same 112 hit points and about the same damage dealt. Three of four against two of six says nothing by itself.
- **What the Mage lacks is hit points, and that is a rule, not luck**: in tier 5 she has 112, the Warlock 400, the Martial Artist 504. She wears no armour, and the HP Potency Rings go on the Warrior, the Warlock and the Martial Artist alone (she found rank 10 twenty times in this castle and broke them down). The Rogue and the Summoner may not wear them either, but had 180 and 170 in tier 5 and were struck 4.6 times a minute of fight, the Mage 10.6 times.
- **No caster leaves the castle with a later spell**: its tomes end with Bone Spear and Iron Skin. The spells made stronger against groups are learned in Vel Morrath.
- Before, each hero's games ran on the builds `runs34b` to `runs34e`, with other faults cured since. So the hours are not the list's doing alone; the Martial Artist's damage taken and her deaths are.

### On from the castle, to Vel Morrath

Builds `l35i` and `l35j`. Each hero goes on from the save of a castle she won, with what she carried out of it: 90 minutes in a tier 5 land, an hour at most in a cave, a bunker, 45 minutes on the road, then Vel Morrath's catacombs, whose tiers are the game's 6 to 10. Half of a tier's rooms, monsters and chests open the next; the leg ends when the boss of the last tier falls.

| Hero, castle | Ended | Hours in the catacombs | Tiers 7 / 8 / 9 / 10 opened at (hours) | Deaths: wilds, cave, bunker, road, catacombs | Put elsewhere in the catacombs |
|---|---|---|---|---|---|
| Warlock 1 | **won** | 11.4 | 0.3 / 2.2 / 6.2 / 11.0 | 0, 0, 0, 0, **0** | 7 |
| Martial Artist 2 | **won** | 11.7 | 0.2 / 1.8 / 5.7 / 11.4 | 4, 4, 1, 0, **0** | 8 |
| Rogue 1 (`l35j`) | **won** | 9.9 | 0.2 / 1.7 / 4.8 / 9.3 | 0, 0, 0, 0, **0** | 12 |
| Warrior 1 (`l35j`) | **won** | 14.1 | 0.3 / 2.8 / 7.6 / 13.6 | 0, 0, 0, 0, **0** | 14 |
| Summoner 1 | **won** | 9.9 | 0.2 / 1.9 / 5.2 / 9.5 | 0, 0, 0, 0, **0** | 9 |
| Summoner 2 (`l35m`) | **won** | 15.9, half of tier 10 with them | 0.2 / 1.8 / 4.9 / 9.5 | 0, 0, 0, 0, **0** | 10 |
| Warlock 2 (`l35m`) | **won** | 19.4, half of tier 10 with them | 0.2 / 2.0 / 5.9 / 11.5 | 0, 0, 0, 0, **0** | 15 |
| Mage 2 | **won** | 13.0 | 0.2 / 2.5 / 6.2 / 12.5 | 0, 0, 3, 0, **2** | 44, 33 of them in one arena |

Damage a minute of fight in the catacombs, dealt / taken:

| Hero | Tier 6 | Tier 7 | Tier 8 | Tier 9 | Tier 10 |
|---|---|---|---|---|---|
| Warlock 1 | 2,727 / 69 | 4,119 / 70 | 4,293 / 432 | 4,989 / 356 | 5,406 / 350 |
| Martial Artist 2 | 4,459 / 88 | 5,129 / 234 | 5,399 / 414 | 6,219 / 437 | 7,075 / 225 |
| Rogue 1 | 3,610 / 49 | 6,534 / 16 | 9,900 / 50 | 13,510 / 100 | 14,740 / 154 |
| Warrior 1 | 3,086 / 197 | 3,816 / 266 | 4,368 / 356 | 4,616 / 304 | 5,846 / 532 |
| Summoner 1 | 4,208 / 0 | 4,294 / 52 | 4,558 / 248 | 5,115 / 87 | 5,108 / 23 |
| Summoner 2 | 3,465 / 87 | 4,161 / 134 | 5,091 / 293 | 5,308 / 109 | 5,936 / 136 |
| Warlock 2 | 3,782 / 59 | 4,282 / 110 | 4,077 / 353 | 5,020 / 310 | 6,397 / 532 |
| Mage 2 | 3,937 / 23 | 4,020 / 60 | 5,581 / 152 | 6,422 / 138 | 7,513 / 127 |

- **Every hero has beaten Vel Morrath's last boss**, each from a castle she won herself. The Mage and the Summoner did it with 172 and 262 hit points at the end, no armour, and the same staff (a Shaman's Totem Staff, the Fine one in there).
- **The Mage's 33 times in one arena are the computer player's fault, not the game's**: an arena's foes have no number of their own and all bore one name, so one she gave up was all of them given up, and she stood some 36 minutes behind the barred doors. A player has nothing of the kind. Each foe goes by its own number now (`l35p`): played again from the same save to 247 minutes, she cleared all seven arenas she entered, the one where she had stood among them, in two and a half minutes. The same fault in a smaller way, every foe of a set under one number in a run gone on from a save, is mended too.
- **The same Mage, the same save, another way through: six deaths in tier 8.** In the 278 minutes played again on `l35o` she fell four times to one kind of boss, the usurper Zombie Tank, whose flames took all her 145 hit points in 4 to 14 seconds, once to an ordinary one of his kind and once to a band. On `l35n`, 240 minutes, she fell never, on `l35p`, 247 minutes, twice, and in the run of the table twice in the whole dungeon. How often she falls is chance, then; what kills her is the same each time: seven of the eight deaths of these replays were to the Zombie Tanks' flames, which empty her few hit points in seconds.

- **Tier 10 itself was hardly met**: its boss fell 2 to 6 minutes after the tier opened, met by her one floor above his own, and the leg ended 20 minutes later. In those minutes the run itself carried her back to the start hall each time she set foot in the tier (3 times the Warlock, 2 the Martial Artist, 5 the Rogue, 13 the Warrior, 5 each the Summoner and the Mage): it took whoever stood 15 m under the start hall for fallen out of the dungeon, and the fifth ring lies 18 m down. The player has no such rule. Of its ordinary monsters the Martial Artist had killed 0 of 403, the Warlock 1 of 393, the Rogue 1 of 393, the Warrior none. The figures under tier 10 are fights on the floors above, once she had grown to it. So these four runs say that they beat the dungeon, not yet that they hold in its last tier: for that they go on from their saves, with the rule mended (`after_minutes`).
- **The Martial Artist's own blows keep up, what she finds does not**: the Shock Wraps of a bunker were her strongest weapon to tier 7; from tier 8 on it was her fists, which grow with her (65 a blow without her things, 264 at the end). She wore the Dragonscale Gi she had made in the castle (42 %) to the last room.
- **She died nine times before the catacombs and never in them.** After her deaths in the wilds she went into the cave with no armour and half her hit points (252 of 504), and died four times there.
- **The Warlock** won with Fire, Frost Shard and Bone Spear, the spells she had from the castle; of the high ones she cast Chain Lightning, Soul Rend and Blizzard a little.
- **The Rogue** deals the most by far, and nearly all of it with one weapon, the crossbow of the tier; **the Warrior** the least at the upper tiers, and takes the most, behind 852 hit points and armour that takes off 54 %.

### Tier 10 itself

Build `l35l`, without the rule that carried her out of the fifth ring. Each goes on in Vel Morrath from the save of the run above, the last boss slain, until half of tier 10's rooms, monsters and chests are done.

| Hero | Ended | Hours | Monsters of the tier (half is needed) | Deaths | Put elsewhere | Dealt / taken a minute of fight | Hit points |
|---|---|---|---|---|---|---|---|
| Martial Artist 2 | **won** | 6.3 | 212 of 403 | **0** | 0 | 7,975 / 531 | 892 |
| Warlock 1 | **won** | 6.4 | 207 of 393 | **0** | 1 | 6,489 / 541 | 708 |
| Rogue 1 | **won** | 5.7 | 201 of 393 | **0** | 2 | 13,228 / 103 | 277 |
| Summoner 1 (`l35n`) | **won** | 6.3 | 199 of 393 | 1 | 2 | 6,593 / 142 | 262 |
| Summoner 2 (`l35m`, in one go with the floors above) | **won** | 6.4 | 207 of 403 | **0** | 5 | 5,936 / 136 | 262 |
| Warlock 2 (`l35m`, in one go) | **won** | 7.9 | 206 of 403 | **0** | 7 | 6,397 / 532 | 708 |
| Mage 2 (`l35m`) | **stopped by the clock, twelve chests short of the half** | 12.0 | 251 of 403 | **25** | 20 | 6,568 / 266 | 172 |
| Warrior 1 | **won** | 9.0 | 206 of 393 | **0** | 1 | 4,919 / 419 | 852 |

- **Five hold in it, the Mage does not.** The five did it in seven runs with one death in all, the Summoner's. The Mage deals as much as the Warlock and has a quarter of her hit points (172 against 708): the tier's bands (Mountain Titan, Stone Golem, Broodmother, Giant Spider, Scythe Alpha, Daemon Hunter) took them in 5 to 90 seconds, 25 times, often from full health. She got on all the same, at about twice the hours of most.
- The second Summoner did 98 % of her damage with two spells from the castle, Fire and Dark Fire, and lost a quarter of the hit points a minute that the Martial Artist did. The Warrior is the slowest: she deals a little over a third of the Rogue's damage, 83 % of it with one found mace, in the armour and behind the shield she forged herself. The Rogue did 68 % of her damage with Barbed Bolt, the shot she earns there, and the rest with a crossbow. The Martial Artist's own fists did 41 % of her damage and Crashing Wave 14 %. The Warlock used many things, the first of them for 17 %: Frost Shard, Fire, Bone Spear and Corpse Explosion first.
- **Tiers 6 to 10 take as long as tiers 1 to 5**: 15.6, 17.8, 18.0 and 23.1 hours for the Rogue, the Warlock, the Martial Artist and the Warrior, against 15.5, 18.4, 17.0 and 22.0 in the castles they came from. By the tier of the dungeon, the castle (12 won) against the catacombs (the first three of these): 0.2 / 1.6 / 3.2 / 5.3 / 7.3 hours against 0.2 / 1.7 / 3.7 / 5.0 / 6.6. Half of each tier is done, not all of it, and the way between the two dungeons (the wilds, a cave, a bunker, the road) takes some 4 hours more.

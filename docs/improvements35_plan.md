# The list of 2026-12-31: the plan

The user's words: [improvements35.txt](improvements35.txt). What the last list measured and this one answers: [dungeon_runs.md](dungeon_runs.md), [combat_simulation_lessons.md](combat_simulation_lessons.md).

Names: C++ `RD/RDList35<letter>.cpp` and `RD/RDRunCampaign35.cpp`, switches `rd.<Name>35` (0: as before), stage `pipeline/unreal/989_improvements35.py <part>`, data `SourceArt/list35/`, tests in `868` and `888`, the package `builds\list35`.

## Where things stand (measured)

| The user's point | Measured in list 34 |
|---|---|
| Rogue's poisons and traps | None exist. She can use 56 of 157 recipes, and of what she can make 0 / 4 / 1 / 0 / 0 are her own at tiers 1 to 5. Her crossbow dealt 86 % of her damage in whole dungeons |
| The Warrior's forge | 22 recipes, all of tier 1. What she can make and use by tier: 23 / 5 / 1 / 1 / 0 (the Mage 8 / 15 / 15 / 10 / 13) |
| The Martial Artist's armour | Best she can make keeps off 24 % (the Warrior's 49 %); she takes two to three times the Warrior's damage |
| Later spells against eight | Times her Fire: Dark Fire 1.75, Shadow Lash 0.56, Bone Spear 0.41. No later spell reached Fire |
| Dexterity Rings | Ten rings; double the Martial Artist's damage, nothing for the Rogue's blows |
| Past the castle | Nobody has been played past tier 5 in a whole dungeon |

## Rules for every piece

- **Nothing that is there moves.** New items weigh 0 in every old draw and are drawn, if at all, on a stream of their own; a new number is behind its switch. The same seed lays the same castle.
- **One strength rule for what she makes.** A thing of grade 1 to 5 is as strong as its tier asks; past tier 5 a grade 5 thing grows with the tiers as her spells do (1.12 a tier), so it does not go dull in Vel Morrath.
- **Held foes.** Confusion, paralysis, sleep and a snare hold a boss for a third of the time, and each hold on the same foe within 20 seconds is half as long as the one before. No foe is held for good.
- **Before and after on the same seeds**, at least three, packs of eight; what no measure shows is said to be not shown.

## PR 1: this plan

**As built (2026-12-31):** pieces 2 to 6 go in as one PR. Their C++ shares the same files (`RDTypes.h`, `RDCombat`, `RDMonster`, `RDSpells`) and was written and built together. What they came to, number by number: [crafts35.md](crafts35.md).

## PR 2: the Rogue's poisons (`989 poisons`, `RDList35a.cpp`, `rd.Poisons35`)

A vial is used from the pack or the quick bar and coats the weapon in her hand: so many blows or bolts that land carry it. Only the Rogue uses and brews them, at the alchemist's table.

| Poison | Does | Grades |
|---|---|---|
| Adder Venom | at once: a part of a blow more | 1 to 5 |
| Creeping Nightshade | hurt over time, stacking to three | 1 to 5 |
| Witherroot | the foe strikes weaker and takes more | 1 to 5 |
| Cold Sap | slows its step and its blows | 1 to 5 |
| Madcap Spore | confused: it goes for the nearest of its own, or staggers about | 2 to 5 |
| Drowsing Poppy | asleep until hurt or the time is out; the blow that wakes it lands twice as hard | 2 to 5 |
| Basilisk Bile | paralysed | 3 to 5 |
| Widow's Kiss | combined: at once, over time and slow | 4, 5 |
| Nightmare's Breath | combined: over time, weaker, confused | 4, 5 |
| Last Breath | combined: at once, over time, paralysed | 5 |

Recipes from parts the runs did find at each tier. Autoplay coats her weapon before a fight when she carries a vial. The coat shows on the HUD with its blows left; on the foe its state is written on the name line (POISONED, PARALYSED, ASLEEP, CONFUSED).

Test `868 poison35`: each of them on a live foe, the effect read on the foe (health over time, speed, whom it strikes), a boss's third, the halving, another hero refused, the save and the way between levels keep the coat.

## PR 3: the Rogue's traps (`989 traps`, `RDList35b.cpp`, `rd.Traps35`)

Laid before her feet from the pack or the quick bar, armed after 0.8 s, sprung by the first foe on it; four at a time. If her weapon is coated when she lays it, three of the coat's blows go into the trap and everybody it catches is poisoned too. Made at the anvil, three a making; only the Rogue.

| Trap | Does | Grades |
|---|---|---|
| Spike Trap | at once, round it | 1 to 5 |
| Jaw Snare | holds who steps in it | 1 to 5 |
| Fire Pot | burns over time, the ground too | 1 to 5 |
| Venom Mist | a cloud of her coat's poison; without a coat its own | 2 to 5 |
| Ram Plate | throws them back; against a wall it hurts and stuns | 2 to 5 |
| Deadfall | stones fall on them: hurt and stunned | 2 to 5 |
| Displacer | sets them down in another part of the rooms; they have lost her | 3 to 5 |
| Hunter's Pit | combined: snare, then deadfall | 4, 5 |
| Widow's Web | combined: snare, fire, mist | 5 |

Autoplay lays one when three or more come at her and she has room. Meshes and effects are the dungeon's own traps'. Test `868 traps35`: each of them sprung by a live foe, what it did read on the foes (where it stood before and after for Ram Plate and Displacer, its health, who was poisoned).

## PR 4: the Warrior's forge to tier 5 (`989 forge`, `rd.Forge35`)

- Ten or so works a tier for tiers 2 to 5: weapons, shields and armour she wields, each of a tier open to her. They need not have been found before (that rule stays for the tier 1 things she has).
- A forged piece is better than the found one it is made after: its blows and armour a little, its wear more. It is a thing of its own ("Forged ..."), never found.
- From tier 6 on the same works in the quality of the tier (Fine and on), so the forge at Vel Morrath is worth a visit.
- How much better is set by what the other classes' best crafts give them (the trials), not guessed.

Test `868 forge35`: the works counted tier by tier, a tier 2 one made from its parts at the forge without one having been found, one of each kind at tiers 2, 3, 4, 5 and 8 read against the found piece, none in any draw, another hero refused.

## PR 5: the Martial Artist's own armour (`989 wraps`, `rd.Wraps35`)

- Five sets, one a tier, hers alone: Pilgrim's Wraps, Tiger Gi, Crane Silks, Iron Lotus, Dragonscale Gi; they keep off what the Warrior's light to medium pieces do (aim: 12 to 42 %), slow her by nothing, and each gives her something of her own (chi, evasion). On meshes already fitted to her, in cloth and metal of their own.
- Materials: five of their own, one a tier, found in the dungeons' containers by a draw of its own when she is the hero, in the wilds' chests, and dear in the towns. The sets themselves are found too, rarely.
- From tier 6 on in the tier's quality.

Test `868 wraps35`: each worn (a picture of each), its armour, the blows that miss and her chi read in play, refused to the Warrior, the Rogue and the Mage, the materials' share of 3000 draws at five tiers, and the other draws unchanged.

## PR 6: later spells against groups, and the Dexterity Rings (`989 spells`, `RDList35c.cpp`, `rd.Group35`, `rd.DexRings35`; the rings' uses are code alone)

- **Group strength**: a spell of an area, a piercing or a leaping one deals more for every further foe it reaches, up to eight. Against one foe nothing changes, so what was balanced stays so. Each later damage spell gets its own share (`SourceArt/list35/spells35.json`), so that against eight foes standing still a later spell beats an earlier one. Aim, per second of casting against eight: none of the damage spells from place 5 on below her Fire, and the order rising with the place.
- **Dexterity Rings**: beside ranged damage, each ring gives by its rank 1 to 10 (two ranks a tier): blows and shots faster, evasion, the Rogue's energy back sooner, her poisons and traps stronger, and her daggers' damage. The ring's words say all of it.

Tests `868 group35`, `868 dexring35`; trials before and after on the servers.

## PR 6b: armour costs her no speed (`RDList35d.cpp`, `rd.ArmourCost35`; the user's of 2027-01-01)

Added while the list was being done. The user: medium and heavy armour "can feel like they slow down the characters too much and make the gameplay feel too slow", and of the other price offered: "replace the speed
penalty with that and add it to the list for the new Shipping build. Apply this for all characters that can wear medium+ armor."

- **No armour slows her**, light armour neither (or a Rogue in leather would be slower than a Warrior in plate). A shield on her arm still does, as its card says.
- **Medium and heavy armour carry magic to her**: fire, cold and lightning do 10 % more in medium and 20 % more in heavy. It is one of her vulnerabilities, so a potion's or a ward's resistance does its whole work against it.
- **They are heard**: a monster notices her from 15 % farther in medium and 35 % in heavy.
- **The same for every hero who wears them**, by the armour's weight and not by her name: in the game the Warrior (all weights) and the Warlock (light and medium). The Rogue and the Martial Artist wear light armour only, the Mage and the Summoner none. The inventory, the line as she puts it on and her status panel say it.
- **Test** `868 armour35`: her top speed in the slowest set of each weight against none; each type's damage with the rule and without it; how far she is heard from, a foe set down just inside and just outside each distance. Level 5's old
  table step (`853 armourtable`) reads the old rule with the switch off.
- **The numbers are checked by fights** on the servers, in PR 8.

## PR 7: the long run (`RDRunSim.cpp`, `RDRunCampaign35.cpp`, `run_jobs.py mode=campaign`, `dashboard.py`)

One hero, one game, across levels: **the castle** (to its final boss and Vel Morrath's key), **the wilds** (gathering, a town's stations), **a cave**, **a bunker**, **the way to Vel Morrath**, **its dungeon, tiers 6 to 10**.

- The run keeps its state over the change of level, and its log is one file with a `leg` line at each change.
- Each leg can be begun from a file the leg before wrote (her things as the game's own save keeps them), so that one castle serves many tries, and a lost leg is not a lost run.
- `legs=castle+wild+cave+bunker+walk+morrath`; each leg has limits of its own; with a given kit the later legs can be tried without the castle.
- She walks part of the way to Vel Morrath, gathering; the rest by the map, and the log says how much of each.
- **The status page** shows the leg she is in, those done and how each ended, and the map of the place she is in: rooms for the castle, cave, bunker and catacombs, land for the wilds.

## PR 8: the runs, and what they change

On the five servers, all shown on the status page:

1. Trials: spells, rings, poisons, traps, the forge's and the gi's pieces, tiers 1 to 5, packs of eight, three seeds (before: started 2026-12-31 on list 34's build).
2. Fights with a kit at tiers 1 to 10, before and after.
3. Long runs, six heroes, at least one whole one each from the castle's first room; more of the later legs from the files.
4. The numbers that come out wrong are changed, one at a time, and measured again on the same seeds.

**The first thing the runs found** was the game's fault: Vel Morrath's crypts had holes in their floor, 1,941 falls in one run ([vel_morrath.md](levels/vel_morrath.md)). Mended first, in a PR of its own (`989 floors`, `868 floor35`), for a run through a floor with holes says nothing about the hero.

**The second** was in the caves: the Mage spent an hour of play in one and was set free eleven times. An unseen wall stood across every tight bend of the tunnels: the collision's own simplified mesh, whose 15 m long triangles did not bend with the rock. The player met it too. Split, they bend (`945 bend35`, `868 cavepath35`: 25 places where she was held, now none in a tunnel).

**The third** was in autoplay and its guns: a gun that was empty, with shells for it in her pack, but not in her hand, was neither ready nor loaded, ever. The Warrior kept the distance her best far weapon asked for and stood some 100 minutes of play beside foes without striking. She draws and loads it now (`GunReady34`; `868 guns34`).

**What the first two whole runs left open**: a leg ended 20 minutes after Vel Morrath's last boss, and he falls within minutes of his tier opening, so "won" said nothing of tier 10 itself. The runs go on from their saves until half of that tier is done (`after_minutes`). The first to go on did nothing for two hours of play: the run's own rule for a fall measured from the start hall's floor, and carried her out of the fifth ring, 18 m under it, 29 times. It measures from the floor of the set she is in now (`RDRunSim.cpp`).

**The last** was the computer player's too: all the foes of an arena bore one name in its list of goals, and when the Mage gave up one of them she had given up all, and stood 36 minutes behind the barred doors. Each has a name of its own now.

**The answer**: all six beat Vel Morrath's last boss ([improvements35_report.md](improvements35_report.md)). What one of them lacks is hit points: the Mage, 112 in the castle's tier 5 and 172 in tier 10, where she alone does not hold.

Written to `dungeon_runs.md`, `combat_simulation_lessons.md`, `recipe_sources.md`. The question to answer for every hero: does she beat Vel Morrath, and if not, what does she lack?

## PR 9: the Shipping build

`869`, the full cook, `package_mistward.ps1 -Test` into `builds\list35`, the guide, capabilities, levels' documents, CLAUDE.md, the rules, TODO, and `improvements35_report.md`.

## Order and what runs beside what

- PRs 2, 3 and 6 change the same files (`RDTypes.h`, `RDCombat`, `RDMonster`), so their code is written one after the other and built together where that saves a build; PRs 4 and 5 are mostly data and go on the same editor session.
- PR 7 touches only the run's own files: it is written beside 2 to 6, in a work tree of its own.
- The servers work all the while: the "before" trials while the code is written, the after trials and the long runs while the next piece is made.
- One editor, one build, one cook at a time on this machine. The Linux game must hold `vel_morrath` and `caves` too: one cook after PR 6, programs alone after that.

## Review of the plan (2026-12-31)

What a second reading changed:

- **A rank by 1 to 5 would have left the ring's ten ranks without meaning**: the uses go by the ring's own rank.
- **More damage for all later spells would have undone the balance against one foe** (`balance6.json`'s trials, the bosses). Hence strength by the number reached.
- **Bosses held for good** by a Rogue with twenty vials: the third and the halving are part of PR 2, not a later remedy.
- **Poisons as a share of a blow favour the slow crossbow over daggers**: the share is of her weapon's damage a second, the same for both.
- **Foes that are machines or dead**: a poison is necrotic harm, and their resistances already say what it does to them. Sleep and confusion take no machine; the test says so for one.
- **A whole run takes 16 to 29 hours of game in the castle alone** (5 to 10 hours of a server). All six in parallel is a day: so the castle legs start as soon as the new game is on the servers, and the later legs are tried from a given kit meanwhile.
- **A wild leg needs 10 GB**, a castle leg 3: a long run is given 10 from the start, one a server, and .59 (4 GB) takes trials and castle legs only.
- **The old tests**: `868 recipes14,tables14,list10c_forge,rogue12,spells11,tier25`, `884 recipes14`, `853`'s crafts read the recipe and item tables this list adds to; they are run again after PR 6.

# Poisons, traps, the forge, the wraps, later spells and the Dexterity Rings

[README](../README.md) · [The tiers](tiers.md) · [Mistward Castle](levels/mistward_castle.md) · [Lessons from the combat simulations](combat_simulation_lessons.md) · [The plan](improvements35_plan.md)

The user's list of 2026-12-31 ([improvements35.txt](improvements35.txt)), its second to sixth pieces. This page is written by `pipeline/blender_numpy/crafts35_doc.py` from `claude_ue5/SourceArt/list35/`: change the data, not the page.

- **Where:** on every map of the game and on `martial_arts`, by stage `989`.
- **Nothing that was there moves:** every new thing weighs 0 in the old draws of containers, stores and armories.
- **Strength follows the weapon:** a poison's and a trap's numbers are shares of her own weapon's damage, so they grow with her weapons past tier 5 too.

## The Rogue's poisons

36 vials in 10 families, a vial a grade. Grades I to V are made in tiers 1 to 5. Only the Rogue brews and uses them.

- **Made** at the alchemist's table, 2 vials a making.
- **Used** from the inventory or the quick bar. A vial coats the weapon in her hand: so many of its blows or bolts that land carry the poison. It takes a blade or a bolt, no gun and no bare hands.
- **One blow through several foes** takes one of the coat's blows and poisons them all.
- **The coat** stays on its weapon through a save and the way between levels, and is gone with a broken weapon. The badge by her panel names it with the blows left; a new vial takes the old one's place.
- **On the foe** its name line says POISONED, PARALYSED, ASLEEP or CONFUSED.
- **Confused:** it goes for the nearest of its own, or wanders. What it kills so is her kill.
- **Holds** (confusion, sleep, paralysis, a trap's hold or stun): a boss is held for a third of the time, and each hold within 20 s of the one before lasts half as long. One under 0.35 s does not take.
- **Machines** neither sleep nor are confused.
- **Autoplay** coats her weapon when a foe is within 12 m: of each family the highest grade she has, the family used least so far first; against a boss those that hurt or weaken.

| Poison | Grades | Blows | What it does, by grade | Parts |
|---|---|---|---|---|
| Adder Venom | I to V | 10 / 11 / 12 / 13 / 14 | 35 / 45 / 55 / 65 / 80 % of the blow more, at once | 1 the grade's essence, 1 Venom Sac |
| Creeping Nightshade | I to V | 8 / 9 / 10 / 11 / 12 | each second 10 / 13 / 16 / 20 / 24 % of her weapon's damage a second, for 8 s, up to 3 doses | 1 the grade's essence, 1 Mutant Ichor or Nightshade or Bog Lily |
| Witherroot | I to V | 8 / 9 / 10 / 11 / 12 | its blows 15 / 20 / 25 / 30 / 35 % weaker for 8 s; it takes 10 / 13 / 16 / 20 / 25 % more from everyone | 1 the grade's essence, 1 Horn Shard or Ash Root or Grave-moss |
| Cold Sap | I to V | 8 / 9 / 10 / 11 / 12 | its step and blows 20 / 27 / 34 / 42 / 50 % slower for 6 s | 1 the grade's essence, 1 Glue or Frost Lichen or Frostleaf, 1 Oils |
| Madcap Spore | II to V | 3 / 3 / 4 / 4 | confused for 4 / 5 / 6 / 7 s | 1 the grade's essence, 1 Morels or Glowcap or Shadecap or Ironcap, 1 Mutant Ichor |
| Drowsing Poppy | II to V | 3 / 3 / 4 / 4 | asleep for 4 / 5 / 6 / 7 s or until struck; the blow that wakes it lands 2 / 2.2 / 2.5 / 3 times as hard | 1 the grade's essence, 2 Herbs or Wild Honey or Dreamroot |
| Basilisk Bile | III to V | 3 / 3 / 4 | paralysed for 2 / 2.6 / 3.2 s | 1 the grade's essence, 1 Venom Sac, 1 Troll Heart |
| Widow's Kiss | IV to V | 9 / 10 | 40 / 50 % of the blow more, at once; each second 14 / 18 % of her weapon's damage a second, for 7 s, up to 2 doses; its step and blows 30 / 36 % slower | 2 the grade's essence, 2 Venom Sac, 1 Horn Shard |
| Nightmare's Breath | IV to V | 5 / 6 | each second 18 / 22 % of her weapon's damage a second, for 7 s, up to 2 doses; its blows 25 / 30 % weaker; confused for 3.5 / 4.5 s | 2 the grade's essence, 2 Mutant Ichor, 1 Morels or Glowcap or Shadecap or Ironcap |
| Last Breath | V | 6 | 60 % of the blow more, at once; each second 25 % of her weapon's damage a second, for 8 s, up to 2 doses; paralysed for 2.5 s | 2 the grade's essence, 2 Venom Sac, 1 Troll Heart, 1 Daemon Ash |

The essences by grade: Faint Essence, Dim Essence, Bright Essence, Brilliant Essence, Radiant Essence.

## The Rogue's traps

33 traps in 9 families. Only the Rogue makes and lays them.

- **Made** at the anvil, 3 a making.
- **Laid** from the inventory or the quick bar, 1.3 m before her feet (at her feet with something in the way), not in the middle of a blow, a roll or a ride.
- **Set** after 0.8 s and sprung by the first foe on it. Up to 4 wait at a time; one not sprung is gone after 4 minutes.
- **Her damage** in the table is that of her best weapon, as she laid the trap.
- **A coated weapon** in her hand puts 3 of the coat's blows into the trap: everyone it catches is poisoned with it.
- **Bosses** are not moved by a Displacer and are thrown a third as far. In an arena or a guarded room a displaced foe stays in that room.
- **Autoplay** lays one when three foes or more, or a boss, come at her from 1.2 to 10 m and no trap of hers waits within 5 m.

| Trap | Grades | Reach (m) | What it does, by grade | Parts |
|---|---|---|---|---|
| Spike Trap | I to V | 1.9 | 3 / 3.5 / 4 / 4.6 / 5.2 s of her damage to everyone on it | 1 the grade's metal, 1 Horn Shard or Hardwood or Timber |
| Jaw Snare | I to V | 1.2 | holds the one that steps in it for 5 / 6 / 7 / 8 / 9 s; 1.2 / 1.4 / 1.6 / 1.8 / 2 s of her damage to everyone on it | 1 the grade's metal, 1 Straw Rope or Ship's Rope, 1 Oils |
| Fire Pot | I to V | 2.4 | burning at 0.8 / 0.95 / 1.1 / 1.25 / 1.4 times her damage a second, the ground for 6 / 6 / 7 / 7 / 8 s | 1 the grade's essence, 2 Oils or Tar |
| Venom Mist | II to V | 2.7 | a cloud for 5 / 6 / 7 / 8 s of her coat's poison; without a coat its own (each second 22 / 27 / 32 / 38 % of her weapon's damage a second, for 5 s, up to 3 doses; its step and blows 15 / 20 / 25 / 30 % slower) | 1 the grade's essence, 1 Venom Sac, 1 Glue or Wood Glue |
| Ram Plate | II to V | 2.1 | 0.8 / 0.9 / 1 / 1.1 s of her damage to everyone on it; throws them 5 / 5.8 / 6.6 / 7.5 m the way she faced; a wall on the way: 3 / 3.5 / 4 / 4.6 s of her damage more and stunned for 1.5 / 1.8 / 2.1 / 2.4 s | 2 the grade's metal, 1 Hardwood or Timber or Wood Log |
| Deadfall | II to V | 2.5 | 4.5 / 5.1 / 5.8 / 6.5 s of her damage to everyone on it, 0.8 s later; stunned for 1 / 1.3 / 1.6 / 1.9 s | 1 the grade's essence, 2 Straw Rope or Ship's Rope, 1 Hardwood or Timber or Wood Log |
| Displacer | III to V | 2.1 | sets everyone on it down in another room (out of doors 25 to 40 m off); they have lost her for 6 / 8 / 10 s | 2 the grade's essence, 1 Daemon Ash |
| Hunter's Pit | IV to V | 2.5 | holds everyone on it for 4 / 5 s; 6 / 7 s of her damage to everyone on it, 1 s later | 1 the grade's essence, 2 the grade's metal, 2 Straw Rope or Ship's Rope |
| Widow's Web | V | 2.8 | holds everyone on it for 5 s; burning at 1.3 times her damage a second, the ground for 7 s; a cloud for 7 s of her coat's poison; without a coat its own (each second 35 % of her weapon's damage a second, for 5 s, up to 3 doses; its step and blows 30 % slower) | 2 the grade's essence, 3 Straw Rope or Ship's Rope, 2 Oils or Tar, 2 Venom Sac |

The metals by grade: I Iron Ingot or Copper Ingot or Bronze Ingot or Scrap Metal; II Iron Ingot or Bronze Ingot or Scrap Metal; III Steel Ingot or Deepiron Ingot or Iron Ingot; IV Steel Ingot or Deepiron Ingot; V Steel Ingot or Deepiron Ingot.

## The Warrior's forge

Works of her own ("Forged ...") for tiers 2 to 5. They are made at the forge, and none needs to have been found first. Tier 1's are the things she could already make there.

- **Each is made after a found thing** she can wield or wear: blows x 1.12, 4 points more off a blow (at most 85 %), and it lasts 1.6 times as long.
- **Master-Forged:** tier 5 has one found weapon of hers, so the best of each other kind of tier 4 weapon is forged again there, at tier 5's strength.
- **Never found or sold.** No other hero makes them.
- **Broken down** at the anvil a work gives back half of what it took, and not its essence.
- **Parts:** what breaking its like down gives at tier 1, times 1.5 / 2 / 2.5 / 3 / 3.5 for tiers 1 to 5, and the tier's essence (1 Dim Essence, 2 Bright Essence, 2 Brilliant Essence, 3 Radiant Essence).
- **From tier 6 on** the best works of each tier come again in the tier's quality (Fine, Masterwork, Exalted, Celestial, Divine): up to 2 weapons, 1 shield and 1 armour a tier.
- **The forge's list** leaves out the works more than four tiers under the tier she has reached.

| Tier | Weapons | Shields | Armour |
|---|---|---|---|
| 2 | Forged Paladin's Sword (51), Forged Templar Sword (47), Forged Footman's Flail (42), Forged Spiked Mace (42), Forged Toothed Bone Sword (38) | Forged Dock Shield (16 %), Forged Heraldic Shield (16 %) | Forged Crocodile Warrior’s Armour (34 %), Forged Bedvar’s Armour (29 %), Forged Orc Raider’s Armour (29 %) |
| 3 | Forged Dark Knight's Sword (70), Forged Bedvar's Warhammer (59), Forged Scrap Club (48), Forged Wakizashi (48), Forged Crossbow (43) | Forged Eastern Shield (24 %), Forged Rider's Shield (20 %) | Forged Bear Warrior’s Armour (39 %), Forged Executioner’s Armour (34 %), Forged Gnur’s Armour (34 %) |
| 4 | Forged Troll's Maul (87), Forged Ursag's Horn Blade (87), Forged Knight's Flail (80), Forged Orc Warhammer (73), Forged Dwarf Crossbow (60) | Forged Lady Knight's Shield (32 %), Forged Plate Knight's Shield (32 %) | Forged Broddi’s Dwarf Armour (49 %), Forged Dardan’s Armour (39 %), Forged Dark Knight’s Armour (49 %) |
| 5 | Master-Forged Troll's Maul (106), Master-Forged Ursag's Horn Blade (106), Master-Forged Knight's Flail (98), Forged Alien Mace (90), Master-Forged Orc Warhammer (90) | Forged Broddi's Shield (44 %), Forged Scutum (40 %) | Forged Epic Plate (Female) (54 %), Forged Costalmed’s Armour (44 %), Forged Epic Plate (Male) (54 %) |

In brackets a weapon's damage, and what a shield or armour takes off a blow.

## The Martial Artist's own armour

Five sets, one a tier, that only she can wear. They slow her by nothing. Each also makes some blows miss her and brings her chi back sooner.

| Tier | Set | Off each blow | Blows that miss | Chi back sooner | Lasts (blows) | Made of |
|---|---|---|---|---|---|---|
| 1 | Pilgrim's Wraps | 12 % | 3 % | 10 % | 220 | 3 Pilgrim's Linen, 1 Faint Essence, 1 Cured Leather Strip or Leather Strips |
| 2 | Tiger Gi | 20 % | 4 % | 14 % | 300 | 4 Tiger Hide, 1 Dim Essence, 2 Light Leather |
| 3 | Crane Silks | 27 % | 6 % | 18 % | 380 | 5 Crane Silk, 1 Bright Essence, 2 Light Leather |
| 4 | Iron Lotus | 35 % | 7 % | 22 % | 480 | 6 Lotus Iron, 1 Brilliant Essence, 2 Steel Ingot |
| 5 | Dragonscale Gi | 42 % | 8 % | 26 % | 600 | 7 Dragon Scale, 1 Radiant Essence, 3 Steel Ingot |

- **Made** at the anvil.
- **The materials** (Pilgrim's Linen, Tiger Hide, Crane Silk, Lotus Iron, Dragon Scale, one a tier) are found by her alone: 16 % of the containers of the dungeons, caves and bunkers and of the wilds' chests hold one of the place's tier besides their own things. Her towns' stores sell them, at a high price.
- **A whole set** lies in 1.2 % of them.
- **From tier 6 on** the same five come again in the tiers' qualities. Each quality takes 4 points more off a blow (at most 85 %), lasts 25 % longer, makes 1 point more of the blows miss and brings chi back 5 points sooner; it costs one more of the material and of the essence. The materials are the same five.
- **The fit:** the sets are on meshes already fitted to her (the light sets Orme’s Armour, Desert Hero’s Armour, Tiefling’s Armour, Orc Skirmisher’s Armour, Orc Bruiser’s Armour) in cloths of their own.

## The later spells against groups

A spell with a group strength deals more for every further foe it reaches, up to 8. Against one foe nothing changes.

- **A burst, a cloud, a ring:** everyone it reaches is hurt by the number reached.
- **One after the other** (a spell that pierces or leaps): each is hurt by its place in the row, twice the share a place, so the sum over the row is the same.
- **A piercing bolt** with a burst of its own also gives half its damage to those close round the first foe it goes through.
- **A bolt that struck one foe alone** (Frost Shard 1.5 m; Gale 2.5 m; Bone Spear 2 m; Mind Spike 2.6 m; Soul Rend 3.2 m) also gives half its damage to those within that distance of the first foe it strikes.
- **A leaping spell** leaps further: Chain Lightning 3 times more.
- **Life Drain** instead draws its share of the drain from each other foe close to the one it drains.
- **Shadow Lash**'s whip reaches about three of eight foes round her, so its share is the greatest of all (three foes: x 2.2 each); more than three count as three.

| Spell | More for each further foe | Each of eight is hurt, on average |
|---|---|---|
| Frost Shard | 5 % | x 1.35 |
| Gale | 6 % | x 1.42 |
| Shadow Lash | 60 %, for three foes at most | x 2.20 |
| Bone Spear | 8 % | x 1.56 |
| Life Drain | 100 % of the drain from each other foe | (see above) |
| Chain Lightning | 5 % | x 1.35 |
| Mind Spike | 10 % | x 1.70 |
| Plague Cloud | 15 % | x 2.05 |
| Fireball | 6 % | x 1.42 |
| Blood Nova | 20 % | x 2.40 |
| Soul Rend | 12 % | x 1.84 |
| Blizzard | 20 % | x 2.40 |
| Corpse Explosion | 7 % | x 1.49 |
| Hellfire Pillar | 7 % | x 1.49 |
| Void Rift | 6 % | x 1.42 |
| Meteor Storm | 6 % | x 1.42 |
| Singularity | 7 % | x 1.49 |
| Starfall | 7 % | x 1.49 |
| Apocalypse | 8 % | x 1.56 |

## The Dexterity Rings

Beside the damage with ranged weapons that each ring had, by its rank. A ring in a quality counts for more, up to rank 16.

| Rank | Blows and shots faster | Blows on her that miss | The Rogue: energy back sooner | The Rogue: poisons and traps stronger | The Rogue: damage with daggers |
|---|---|---|---|---|---|
| 1 | 1.5 % | 1 % | 5 % | 3 % | +5 % |
| 2 | 3 % | 2 % | 10 % | 6 % | +10 % |
| 3 | 4.5 % | 3 % | 15 % | 9 % | +15 % |
| 4 | 6 % | 4 % | 20 % | 12 % | +20 % |
| 5 | 7.5 % | 5 % | 25 % | 15 % | +25 % |
| 6 | 9 % | 6 % | 30 % | 18 % | +30 % |
| 7 | 10.5 % | 7 % | 35 % | 21 % | +35 % |
| 8 | 12 % | 8 % | 40 % | 24 % | +40 % |
| 9 | 13.5 % | 9 % | 45 % | 27 % | +45 % |
| 10 | 15 % | 10 % | 50 % | 30 % | +50 % |

- A ring and the wraps together make at most 35 % of the blows miss.
- The Martial Artist's fists and knives already had the whole of a ring's damage.

## Switches, stage and tests

| Piece | Switch (0: as before) | Stage | Code | Test |
|---|---|---|---|---|
| Poisons | `rd.Poisons35` | `989 poisons` | `RD/RDList35a.cpp` | `868 poison35` |
| Traps | `rd.Traps35` | `989 traps` | `RD/RDList35b.cpp`, `RDTrap35.h` | `868 traps35` |
| The forge | `rd.Forge35` | `989 forge` | `RD/RDList35c.cpp` | `868 forge35` |
| The wraps | `rd.Wraps35` | `989 wraps` | `RD/RDList35c.cpp` | `868 wraps35` |
| Group strength | `rd.Group35` | `989 spells` | `RD/RDList35c.cpp`, `RDSpells.cpp` | `868 group35` |
| Dexterity Rings | `rd.DexRings35` | none | `RD/RDList35c.cpp` | `868 dexring35` |

- **Order:** run `989` last, after `910`, `905`, `918`, `979`, `935`, `945` and `988`: those write the items, recipes or spells anew, and `910` would copy the forge's works.
- **The pictures:** `989 icons icons=<dir>` from `art35.json`.
- **What the tests read:** the foe's health, place, state and blows, and her own damage, health and bag, against the numbers above, each with its switch on and off. How these pieces change whole fights and dungeons is measured apart, by the headless runs ([dungeon_runs.md](dungeon_runs.md)).

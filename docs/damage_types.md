# Damage types and resistances

The list of 2026-12-17 (`docs/improvements29_plan.md`, PR 16). Written by `pipeline/blender_numpy/damage29_doc.py` from the data and
from `979_damage29.py`'s rules; run it again after changing either. A table here is what 979's rule gives the data; what a map holds
after `979 types` and `979 resist` is read in play by `868 types29` and `868 resist29`.

Twelve types: Slash, Pierce, Blunt, Fire, Cold, Lightning, Wind, Shadow, Necrotic, Radiant, Force, Psychic. `rd.Types29 0` makes every hit untyped, `rd.Resist29 0` takes every resistance away (the game as
before PR 15), `rd.Potions29 0` and `rd.Wards29 0` the ward potions and runes.

## The formula

What the code does (the plan's review, 17: one formula), on her (`URDCombatComponent::ApplyDamage`, `RDCombat.cpp`):

1. a rune zone's share first (as before);
2. times (1 - the flat share): her armour's rating, iron skin, a blessing, a resistance elixir or meal, a guard socket stone and a
   guard charm, summed and clamped to 0..0.95 (`GetFlatShare29`);
3. times the type's multiplier `(1 - min(R, 0.75)) x (1 + min(V, 0.75))`, where R sums the worn armour's resistance by
   its kind at its tier (half while it is worn out), the timed terms, the potions drunk and the wards on her (`ResistSum29`) and V
   their vulnerabilities (a Volatile potion's or rune's), the vulnerability after the cap so the cap never eats it;
4. then the shield's share of what is left (a block).

A trap's typed hurt is her maximum hit points times its share times the same multiplier; a fall is untyped.

On a monster (`ARDMonster::ApplyDamageEx`, `RDMonster.cpp`): the type's multiplier first,
`(1 - min(R, 0.75)) x (1 + min(V, 0.5))` from its kind's entries at its game tier, then the curse's share, the exposed share, her
mark, a contract beast's weakness (only of its words' type while types and resistances are on) and the curse's damage taken.

A monster's entries: **Tier** `share x lerp(0.1, 0.75, (t - 1) / 29)`, **HighTier** the same from the game's tier 25
(0 before), **Fixed** its share at every tier. A type's resistances are summed and capped, its weaknesses (negative shares) summed
and capped apart. A monster's game tier is its level's tier mapped through the dungeon's base (`GlobalTier`).

The C++ defaults read from `RDDungeonGenerator.h`: `Resist29Cap` 0.75, `Resist29WeakCap` 0.5, `Resist29HerWeakCap` 0.75, `Resist29TierLo` 0.1, `Resist29TierHi` 0.75, `Resist29HighFrom` 25; tiers 1 to 30.

| What the code is checked to do |  |
|---|---|
| her side (RDCombat.cpp): the flat share (GetFlatShare29) is taken before the type's multiplier (ResistMul29) | CHECKED |
| her flat share: armour + iron skin + blessing + resistance buff + guard socket + guard charm, clamped 0 to 0.95 (RDList29n.cpp) | CHECKED |
| her resistance: worn armour's kind at its tier (half when worn out) + timed terms + potions drunk + wards (ResistSum29) | CHECKED |
| the multiplier: (1 - min(resist, cap)) x (1 + min(weakness, weak cap)) (RDResistMul29) | CHECKED |
| a monster's tier rules: Tier lerps TierLo..TierHi by (tier - 1) / 29; HighTier the same from HighFrom; Fixed as written | CHECKED |
| the armour's table: lerp tier 1 .. tier 30 along ((t - 1) / 29) ^ curve; an item's tier the lowest of its Tiers | CHECKED |
| a monster's side (RDMonster.cpp ApplyDamageEx): the type's multiplier is taken | CHECKED |

## Weapons

Each row of `weapons_table.json` (854's table and PR 17's blunt weapons) by 979's rule: an element's word in its name, then a
blunt, piercing or cutting word, then the table's type (`TYPE_RULES`). The written type (`damage_type`, `979 types`) is shown when the
table has it. Every quality copy (Fine to Divine, 910) keeps its weapon's type.

| Weapon | Table type | Damage rating | Tiers | Written | Rule | By |
|---|---|---|---|---|---|---|
| Viking Shortsword | short sword | 4 | 1 | Slash | Slash | name |
| Sherwood Sword | short sword | 4 | 1 | Slash | Slash | name |
| Orc Cleaver | short sword | 5 | 2 | Slash | Slash | name |
| Toothed Bone Sword | short sword | 6 | 2 | Slash | Slash | name |
| Arming Sword | one handed sword | 6 | 1 | Slash | Slash | name |
| Longsword | one handed sword | 7 | 1 | Slash | Slash | name |
| Viking Sword | one handed sword | 7 | 1 | Slash | Slash | name |
| Veteran's Sword | one handed sword | 8 | 2 | Slash | Slash | name |
| Templar Sword | one handed sword | 8 | 2 | Slash | Slash | name |
| Plate Knight's Sword | two handed sword | 9 | 1 | Slash | Slash | name |
| Paladin's Sword | two handed sword | 9 | 2 | Slash | Slash | name |
| Dark Knight's Sword | two handed sword | 10 | 3 | Slash | Slash | name |
| Ursag's Horn Blade | two handed sword | 10 | 4+5 | Slash | Slash | table type |
| Eastern Sabre | curved and eastern sword | 4 | 1 | Slash | Slash | name |
| Katana | curved and eastern sword | 5 | 2 | Slash | Slash | name |
| Wakizashi | curved and eastern sword | 6 | 3 | Slash | Slash | name |
| Dagger | short blades | 1 | 1 | Pierce | Pierce | name |
| Leaf-Blade Knife | short blades | 1 | 1 | Pierce | Pierce | name |
| Obsidian Knife | short blades | 1 | 2 | Pierce | Pierce | name |
| Bone Blade | short blades | 2 | 2 | Pierce | Pierce | table type |
| Combat Knife | short blades | 2 | 3 | Pierce | Pierce | name |
| Survival Knife | short blades | 2 | 3 | Pierce | Pierce | name |
| Kukri | short blades | 3 | 4 | Pierce | Pierce | table type |
| Sniper's Knife | short blades | 3 | 4 | Pierce | Pierce | name |
| Wrist Blade | short blades | 3 | 5 | Pierce | Pierce | table type |
| Longbow | ranged | 4 | 1 | Pierce | Pierce | name |
| Viking Bow | ranged | 4 | 2 | Pierce | Pierce | name |
| Crossbow | ranged | 5 | 3 | Pierce | Pierce | name |
| Dwarf Crossbow | ranged | 6 | 4+5 | Pierce | Pierce | name |
| Mace | mace | 6 | 1 | Blunt | Blunt | name |
| Viking Club | mace | 5 | 1 | Blunt | Blunt | name |
| Bone Club | mace | 5 | 2 | Blunt | Blunt | name |
| Spiked Mace | mace | 7 | 2 | Blunt | Blunt | name |
| Scrap Club | mace | 6 | 3 | Blunt | Blunt | name |
| Alien Mace | mace | 8 | 5 | Blunt | Blunt | name |
| Bedvar's Warhammer | hammer | 8 | 3 | Blunt | Blunt | name |
| Orc Warhammer | hammer | 8 | 4 | Blunt | Blunt | name |
| Troll's Maul | maul | 10 | 4+5 | Blunt | Blunt | name |
| Primitive Shaman's Staff | staff | 6 | 1 | Blunt | Blunt | name |
| Wizard's Staff | staff | 6 | 2 | Blunt | Blunt | name |
| Shaman's Totem Staff | staff | 7 | 3 | Blunt | Blunt | name |
| Footman's Flail | flail | 7 | 2 | Blunt | Blunt | name |
| Knight's Flail | flail | 9 | 4 | Blunt | Blunt | name |

By type: Blunt 14, Pierce 13, Slash 16.

The heroes' own: a weapon fit by its name and type as above, a spell weapon by its spell; the Martial Artist's chi Force; the Rogue's
arts: Caltrops Pierce, SmokeBomb Blunt, Hamstring Slash, MarkedForDeath Pierce, GrapplingHook Pierce, AcidFlask Necrotic, RicochetBolt Pierce, ShadowDouble Force, NetShot Pierce, FanOfKnives Pierce, Flashbang Blunt, Shadowstep Pierce, GildedLure Blunt, VanishingAct Pierce, DeathLotus Slash, ThousandCuts Slash.

## Spells

Every spell that hurts has a type (979's `spell_type`): the plan's table first, a curse by what it does (else Shadow), else an
element's word in its name. Protections and summonings hurt nothing.

| # | Spell | Kind | Effect | Damage | Type | By |
|---|---|---|---|---|---|---|
| 1 | Fire Bolt | Offense | Bolt | 23 | Fire | the plan |
| 2 | Dark Fire | Offense | Bolt | 34 | Shadow | the plan |
| 3 | Ash Ward | Protection | Ward | - | - | hurts nothing |
| 4 | Frost Shard | Offense | Bolt | 31 | Cold | the plan |
| 5 | Shadow Lash | Offense | Lash | 46 | Shadow | the plan |
| 6 | Iron Skin | Protection | Skin | - | - | hurts nothing |
| 7 | Bone Spear | Offense | Bolt | 50 | Necrotic | the plan |
| 8 | Dispel Hex | Protection | Dispel | - | - | hurts nothing |
| 9 | Life Drain | Offense | Drain | 57 | Necrotic | the plan |
| 10 | Chain Lightning | Offense | Bolt | 68 | Lightning | the plan |
| 11 | Bone Armor | Protection | Ward | - | - | hurts nothing |
| 12 | Plague Cloud | Offense | Cloud | 81 | Necrotic | the plan |
| 13 | Shadow Veil | Protection | Veil | - | - | hurts nothing |
| 14 | Curse of Frailty | Curse | Curse | - | Shadow | curse |
| 15 | Fireball | Offense | Bolt | 91 | Fire | the plan |
| 16 | Raise Dead | Summon | Raise | - | - | hurts nothing |
| 17 | Rune of Warding | Protection | Rune | - | - | hurts nothing |
| 18 | Blood Nova | Offense | Nova | 64 | Necrotic | the plan |
| 19 | Mirror of Retribution | Protection | Mirror | - | - | hurts nothing |
| 20 | Soul Rend | Offense | Bolt | 121 | Necrotic | the plan |
| 21 | Blizzard | Offense | Cloud | 141 | Cold | the plan |
| 22 | Corpse Explosion | Offense | Corpse | 134 | Necrotic | the plan |
| 23 | Spectral Bulwark | Protection | Ward | - | - | hurts nothing |
| 24 | Hellfire Pillar | Offense | Pillar | 179 | Fire | the plan |
| 25 | Void Rift | Offense | Rift | 190 | Shadow | the plan |
| 26 | Undying Pact | Protection | Pact | - | - | hurts nothing |
| 27 | Summon Abyssal Knight | Summon | Knight | - | - | hurts nothing |
| 28 | Meteor Storm | Offense | Meteors | 98 | Fire | the plan |
| 29 | Null Sanctum | Protection | Sanctum | - | - | hurts nothing |
| 30 | Apocalypse | Offense | Apocalypse | 380 | Fire | the plan |
| 910 | Starfall | Offense | from Meteor Storm | x1.5 | Radiant | the plan |
| 910 | Singularity | Offense | from Void Rift | x1.6 | Force | the plan |
| 918 | Curse of Rot | Curse | Rot | - | Necrotic | curse |
| 918 | Hex of Lethargy | Curse | Lethargy | - | Psychic | curse |
| 918 | Mark of the Hunted | Curse | Hunted | - | Shadow | curse |
| 918 | Withering Brand | Curse | Withering | - | Necrotic | curse |
| 918 | Curse of Silence | Curse | Silence | - | Psychic | curse |
| 918 | Curse of Brittle Bones | Curse | Brittle | - | Shadow | curse |
| 918 | Curse of Greed | Curse | Greed | - | Shadow | curse |
| 918 | Leech Hex | Curse | Leech | - | Necrotic | curse |
| 918 | Curse of Dread | Curse | Dread | - | Psychic | curse |
| 918 | Contagion | Curse | Contagion | - | Necrotic | curse |
| 918 | Elemental Ruin | Curse | Ruin | - | Shadow | curse |
| 918 | Chains of Kinship | Curse | Kinship | - | Shadow | curse |
| 918 | Doom | Curse | Doom | - | Shadow | curse |
| 918 | Fire Bolt (cantrip) | Offense | cantrip | - | Fire | the plan |
| 872 | Straight Punch | Chi |  | 22 | Force | chi |
| 872 | Side Kick | Chi |  | 23 | Force | chi |
| 872 | Smashing Strike | Chi |  | 24 | Force | chi |
| 872 | Roundhouse Kick | Chi |  | 25 | Force | chi |
| 872 | Chain Punch | Chi |  | 26 | Force | chi |
| 872 | Rear Kick | Chi |  | 27 | Force | chi |
| 872 | Piercing Palm | Chi |  | 28 | Force | chi |
| 872 | Axe Kick | Chi |  | 29 | Force | chi |
| 872 | Meteor Fist | Chi |  | 30 | Force | chi |
| 872 | Spinning Kick | Chi |  | 31 | Force | chi |

## Monsters

Each kind of `monster_types29.json` with its blow, shot and beam types (PR 14), its home and band of the game's tiers (910: the
castle's tier t at 2t-1 to 2t, another dungeon's base + t), and its resistances by 979's `monster_resists` (PR 15): the magic it
uses (Tier), a fire or ice name (Tier), its nature's second magic (HighTier: demons Fire and Shadow, the undead Necrotic and Cold,
machines Lightning and Force), its body (Fixed) and the light's weakness of the dead and demons (Fixed). Shown at the ends of its band
(a kind with no band: at tiers 1, 15 and 30). A negative share is a weakness.

| Kind | Home | Band | Blow | Shot | Beam | Nature | Body | Entries | At its band |
|---|---|---|---|---|---|---|---|---|---|
| Chicken | castle 1 | 1-2 | Blunt | - | - | undead | - | Necrotic +1 HighTier; Cold +1 HighTier; Radiant -0.25 Fixed | t1: Radiant -25%; t2: Radiant -25% |
| Drinker | castle 1 | 1-2 | Blunt | - | - | undead | - | Necrotic +1 HighTier; Cold +1 HighTier; Radiant -0.25 Fixed | t1: Radiant -25%; t2: Radiant -25% |
| Medic | castle 1 | 1-2 | Slash | Pierce | - | - | - | - | t1: -; t2: - |
| Rat | castle 1 | 1-2 | Pierce | - | - | - | - | - | t1: -; t2: - |
| Soldier | castle 1 | 1-2 | Blunt | Pierce | - | - | - | - | t1: -; t2: - |
| Fat | castle 2 | 3-4 | Blunt | - | - | - | - | - | t3: -; t4: - |
| Gunner | castle 2 | 3-4 | Blunt | Fire | - | - | - | Fire +1 Tier | t3: Fire 14%; t4: Fire 17% |
| Mask | castle 2 | 3-4 | Slash | - | - | - | - | - | t3: -; t4: - |
| Monster | castle 2 | 3-4 | Blunt | - | - | - | - | - | t3: -; t4: - |
| Parasit | castle 2 | 3-4 | Slash | - | - | - | - | - | t3: -; t4: - |
| Sufferer | castle 2 | 3-4 | Blunt | - | - | - | - | - | t3: -; t4: - |
| Alien | castle 3 | 5-6 | Slash | Necrotic | - | - | - | Necrotic +1 Tier | t5: Necrotic 19%; t6: Necrotic 21% |
| Azrak | castle 3 | 5-6 | Blunt | - | - | - | - | - | t5: -; t6: - |
| Costalmed | castle 3 | 5-6 | Blunt | - | - | - | - | - | t5: -; t6: - |
| Dardan | castle 3 | 5-6 | Slash | Slash | - | - | - | - | t5: -; t6: - |
| Devourer | castle 3 | 5-6 | Slash | Necrotic | - | - | - | Necrotic +1 Tier | t5: Necrotic 19%; t6: Necrotic 21% |
| Gnur | castle 3 | 5-6 | Blunt | Shadow | - | - | - | Shadow +1 Tier | t5: Shadow 19%; t6: Shadow 21% |
| Insect | castle 3 | 5-6 | Pierce | Necrotic | - | - | shell | Necrotic +1 Tier; Slash +0.2 Fixed; Blunt -0.2 Fixed | t5: Slash 20%, Blunt -20%, Necrotic 19%; t6: Slash 20%, Blunt -20%, Necrotic 21% |
| Kanit | castle 3 | 5-6 | Blunt | Shadow | - | - | - | Shadow +1 Tier | t5: Shadow 19%; t6: Shadow 21% |
| Magur | castle 3 | 5-6 | Blunt | - | - | - | - | - | t5: -; t6: - |
| Pangolin | castle 3 | 5-6 | Pierce | Pierce | - | - | shell | Slash +0.2 Fixed; Blunt -0.2 Fixed | t5: Slash 20%, Blunt -20%; t6: Slash 20%, Blunt -20% |
| Tank | castle 3 | 5-6 | Blunt | Fire | - | machine | metal | Fire +1 Tier; Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t5: Slash 20%, Pierce 20%, Fire 19%; t6: Slash 20%, Pierce 20%, Fire 21% |
| Bug | castle 4 | 7-8 | Pierce | - | - | - | shell | Slash +0.2 Fixed; Blunt -0.2 Fixed | t7: Slash 20%, Blunt -20%; t8: Slash 20%, Blunt -20% |
| Daemon | castle 4 | 7-8 | Slash | Fire | - | demon | - | Fire +1 Tier; Shadow +1 HighTier; Radiant -0.25 Fixed | t7: Fire 23%, Radiant -25%; t8: Fire 26%, Radiant -25% |
| Exterminator | castle 4 | 7-8 | Blunt | - | - | - | - | - | t7: -; t8: - |
| Horned | castle 4 | 7-8 | Slash | - | - | demon | - | Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t7: Radiant -25%; t8: Radiant -25% |
| Mutant | castle 4 | 7-8 | Blunt | Necrotic | - | - | - | Necrotic +1 Tier | t7: Necrotic 23%; t8: Necrotic 26% |
| Shell | castle 4 | 7-8 | Slash | Necrotic | - | - | shell | Necrotic +1 Tier; Slash +0.2 Fixed; Blunt -0.2 Fixed | t7: Slash 20%, Blunt -20%, Necrotic 23%; t8: Slash 20%, Blunt -20%, Necrotic 26% |
| Troll | castle 4 | 7-8 | Blunt | Blunt | - | - | - | - | t7: -; t8: - |
| Ursag | castle 4 | 7-8 | Slash | - | - | - | - | - | t7: -; t8: - |
| Alfa | castle 5 | 9-10 | Slash | Fire | - | - | - | Fire +1 Tier | t9: Fire 28%; t10: Fire 30% |
| Hunter | castle 5 | 9-10 | Blunt | Fire | - | demon | - | Fire +1 Tier; Shadow +1 HighTier; Radiant -0.25 Fixed | t9: Fire 28%, Radiant -25%; t10: Fire 30%, Radiant -25% |
| Nasty | castle 5 | 9-10 | Pierce | Shadow | - | - | - | Shadow +1 Tier | t9: Shadow 28%; t10: Shadow 30% |
| Rock | castle 5 | 9-10 | Slash | Blunt | - | - | - | - | t9: -; t10: - |
| Spider | castle 5 | 9-10 | Pierce | Necrotic | - | - | - | Necrotic +1 Tier | t9: Necrotic 28%; t10: Necrotic 30% |
| Titan | castle 5 | 9-10 | Slash | Blunt | - | - | - | - | t9: -; t10: - |
| Kratos_Defender | heaven_fortress 1 | 26 | Blunt | Pierce | - | - | - | - | t26: - |
| Kratos_Defender_Grey | heaven_fortress 1 | 26 | Blunt | Pierce | - | - | - | - | t26: - |
| Kratos_Medic | heaven_fortress 1 | 26 | Blunt | Pierce | - | - | - | - | t26: - |
| Kratos_Sentry_Drone | heaven_fortress 1 | 26 | Pierce | Pierce | - | machine | metal | Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t26: Slash 20%, Pierce 20%, Lightning 66%, Force 66% |
| Kratos_Trooper | heaven_fortress 1 | 26 | Blunt | Pierce | - | - | - | - | t26: - |
| Kratos_Field_Medic | heaven_fortress 2 | 27 | Blunt | Pierce | - | - | - | - | t27: - |
| Kratos_Grenadier_Drone | heaven_fortress 2 | 27 | Fire | Fire | - | machine | metal | Fire +1 Tier; Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t27: Slash 20%, Pierce 20%, Fire 68%, Lightning 68%, Force 68% |
| Kratos_Grenadier_Drone_Olive | heaven_fortress 2 | 27 | Fire | Fire | - | machine | metal | Fire +1 Tier; Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t27: Slash 20%, Pierce 20%, Fire 68%, Lightning 68%, Force 68% |
| Kratos_Guard | heaven_fortress 2 | 27 | Blunt | Pierce | - | - | - | - | t27: - |
| Kratos_Guard_Blue | heaven_fortress 2 | 27 | Blunt | Pierce | - | - | - | - | t27: - |
| Kratos_Guard_Red | heaven_fortress 2 | 27 | Blunt | Pierce | - | - | - | - | t27: - |
| Alien_Warrior | heaven_fortress 3 | 28 | Blunt | Lightning | - | - | - | Lightning +1 Tier | t28: Lightning 71% |
| Kratos_Flamer | heaven_fortress 3 | 28 | Blunt | Fire | - | machine | metal | Fire +1 Tier; Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t28: Slash 20%, Pierce 20%, Fire 71%, Lightning 71%, Force 71% |
| Kratos_Medic_Masked | heaven_fortress 3 | 28 | Blunt | Pierce | - | - | - | - | t28: - |
| Kratos_Operative | heaven_fortress 3 | 28 | Blunt | Pierce | - | - | - | - | t28: - |
| Kratos_Operative_Black | heaven_fortress 3 | 28 | Blunt | Pierce | - | - | - | - | t28: - |
| Alien_Brute | heaven_fortress 4 | 29 | Blunt | - | - | - | - | - | t29: - |
| Alien_Stalker | heaven_fortress 4 | 29 | Blunt | Lightning | - | - | - | Lightning +1 Tier | t29: Lightning 73% |
| Kratos_Bomber_Drone | heaven_fortress 4 | 29 | Fire | Fire | - | machine | metal | Fire +1 Tier; Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t29: Slash 20%, Pierce 20%, Fire 73%, Lightning 73%, Force 73% |
| Kratos_Chief_Medic | heaven_fortress 4 | 29 | Blunt | Pierce | - | - | - | - | t29: - |
| Kratos_Commander | heaven_fortress 4 | 29 | Blunt | Pierce | - | - | - | - | t29: - |
| Kratos_Gunner | heaven_fortress 4 | 29 | Blunt | Pierce | - | machine | metal | Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t29: Slash 20%, Pierce 20%, Lightning 73%, Force 73% |
| Kratos_Mech | heaven_fortress 4 | 29 | Blunt | Pierce | - | machine | metal | Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t29: Slash 20%, Pierce 20%, Lightning 73%, Force 73% |
| Alien_Exterminator | heaven_fortress 5 | 30 | Slash | - | - | - | - | - | t30: - |
| Alien_Hunter | heaven_fortress 5 | 30 | Slash | - | - | - | - | - | t30: - |
| Alien_Sniper | heaven_fortress 5 | 30 | Blunt | Lightning | - | - | - | Lightning +1 Tier | t30: Lightning 75% |
| Alien_Warlord | heaven_fortress 5 | 30 | Blunt | Lightning | - | - | - | Lightning +1 Tier | t30: Lightning 75% |
| Kratos_Mech_Crimson | heaven_fortress 5 | 30 | Blunt | Pierce | - | machine | metal | Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t30: Slash 20%, Pierce 20%, Lightning 75%, Force 75% |
| Kratos_Tank | heaven_fortress 5 | 30 | Pierce | Pierce | - | machine | metal | Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t30: Slash 20%, Pierce 20%, Lightning 75%, Force 75% |
| Skeleton_Mage | kethrys_spire 1 | 21 | Blunt | Shadow | - | undead | skeleton | Shadow +1 Tier; Necrotic +1 HighTier; Cold +1 HighTier; Pierce +0.3 Fixed; Blunt -0.3 Fixed; Radiant -0.25 Fixed | t21: Pierce 30%, Blunt -30%, Shadow 55%, Radiant -25% |
| Skeleton_Witch | kethrys_spire 2 | 22 | Blunt | Shadow | - | undead | skeleton | Shadow +1 Tier; Necrotic +1 HighTier; Cold +1 HighTier; Pierce +0.3 Fixed; Blunt -0.3 Fixed; Radiant -0.25 Fixed | t22: Pierce 30%, Blunt -30%, Shadow 57%, Radiant -25% |
| Spire_Witch | kethrys_spire 3 | 23 | Blunt | Lightning | - | - | - | Lightning +1 Tier | t23: Lightning 59% |
| Skeleton_Archmage | kethrys_spire 4 | 24 | Blunt | Force | - | undead | skeleton | Force +1 Tier; Necrotic +1 HighTier; Cold +1 HighTier; Pierce +0.3 Fixed; Blunt -0.3 Fixed; Radiant -0.25 Fixed | t24: Pierce 30%, Blunt -30%, Radiant -25%, Force 62% |
| Spire_Witch_Elder | kethrys_spire 5 | 25 | Blunt | Fire | - | - | - | Fire +1 Tier | t25: Fire 64% |
| Drowned_Deckhand | sewers 1 | 16 | Blunt | - | - | undead | - | Necrotic +1 HighTier; Cold +1 HighTier; Radiant -0.25 Fixed | t16: Radiant -25% |
| Drowned_Sailor | sewers 1 | 16 | Slash | - | - | undead | - | Necrotic +1 HighTier; Cold +1 HighTier; Radiant -0.25 Fixed | t16: Radiant -25% |
| Drowned_Diver | sewers 2 | 17 | Blunt | - | - | undead | - | Necrotic +1 HighTier; Cold +1 HighTier; Radiant -0.25 Fixed | t17: Radiant -25% |
| Finned_Lurker | sewers 2 | 17 | Slash | - | - | - | - | - | t17: - |
| Drowned_Captain | sewers 3 | 18 | Slash | - | - | undead | - | Necrotic +1 HighTier; Cold +1 HighTier; Radiant -0.25 Fixed | t18: Radiant -25% |
| Gaping_Deepman | sewers 3 | 18 | Pierce | - | - | - | - | - | t18: - |
| Hammerhead_Brute | sewers 3 | 18 | Blunt | - | - | - | - | - | t18: - |
| Shellclaw | sewers 4 | 19 | Slash | - | - | - | shell | Slash +0.2 Fixed; Blunt -0.2 Fixed | t19: Slash 20%, Blunt -20% |
| Spearsnout | sewers 4 | 19 | Pierce | - | - | - | - | - | t19: - |
| Abyssal_Shellclaw | sewers 5 | 20 | Slash | - | - | - | shell | Slash +0.2 Fixed; Blunt -0.2 Fixed | t20: Slash 20%, Blunt -20% |
| Tide_Captain | sewers 5 | 20 | Slash | - | - | - | - | - | t20: - |
| Flayed_Mechanic | war_engine 1 | 11 | Slash | - | - | - | - | - | t11: - |
| Scrap_Hound | war_engine 1 | 11 | Blunt | - | - | machine | metal | Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t11: Slash 20%, Pierce 20% |
| Cyber_Convict | war_engine 2 | 12 | Blunt | - | - | - | - | - | t12: - |
| Rusted_Robot | war_engine 2 | 12 | Blunt | - | - | machine | metal | Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t12: Slash 20%, Pierce 20% |
| Scrap_Mutant | war_engine 2 | 12 | Blunt | - | - | - | - | - | t12: - |
| Cyber_Soldier | war_engine 3 | 13 | Blunt | - | - | - | - | - | t13: - |
| Iron_Golem | war_engine 3 | 13 | Blunt | - | - | machine | metal | Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t13: Slash 20%, Pierce 20% |
| Mutant_Trooper | war_engine 3 | 13 | Blunt | - | - | - | - | - | t13: - |
| War_Mech | war_engine 4 | 14 | Blunt | - | - | machine | metal | Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t14: Slash 20%, Pierce 20% |
| Engine_Mech | war_engine 5 | 15 | Blunt | - | - | machine | metal | Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t15: Slash 20%, Pierce 20% |
| Iron_Colossus | war_engine 5 | 15 | Blunt | - | - | machine | metal | Lightning +1 HighTier; Force +1 HighTier; Slash +0.2 Fixed; Pierce +0.2 Fixed | t15: Slash 20%, Pierce 20% |
| Alien_Warrior_05 | - | - | Blunt | Lightning | - | - | - | Lightning +1 Tier | t1: Lightning 10%; t15: Lightning 41%; t30: Lightning 75% |
| Aurorim | - | - | Wind | Pierce | Radiant | - | - | Wind +1 Tier; Radiant +1 Tier | t1: Wind 10%, Radiant 10%; t15: Wind 41%, Radiant 41%; t30: Wind 75%, Radiant 75% |
| Bear_Warrior | - | - | Slash | - | - | - | - | - | t1: -; t15: -; t30: - |
| Bull_Warrior | - | - | Slash | Blunt | - | - | - | - | t1: -; t15: -; t30: - |
| Crocodile_Warrior | - | - | Pierce | - | - | - | - | - | t1: -; t15: -; t30: - |
| Elephant18 | - | - | Blunt | - | - | - | - | - | t1: -; t15: -; t30: - |
| Elephant_Warrior | - | - | Pierce | - | - | - | - | - | t1: -; t15: -; t30: - |
| Fantasy_Animal_raptor_mount | - | - | Slash | Pierce | - | - | - | - | t1: -; t15: -; t30: - |
| Half_Creature_04 | - | - | Blunt | - | - | undead | - | Necrotic +1 HighTier; Cold +1 HighTier; Radiant -0.25 Fixed | t1: Radiant -25%; t15: Radiant -25%; t30: Cold 75%, Necrotic 75%, Radiant -25% |
| Half_Creature_05 | - | - | Slash | - | - | undead | - | Necrotic +1 HighTier; Cold +1 HighTier; Radiant -0.25 Fixed | t1: Radiant -25%; t15: Radiant -25%; t30: Cold 75%, Necrotic 75%, Radiant -25% |
| Orc_01 | - | - | Slash | - | - | - | - | - | t1: -; t15: -; t30: - |
| Orc_02 | - | - | Blunt | Pierce | - | - | - | - | t1: -; t15: -; t30: - |
| Orc_03 | - | - | Slash | Slash | - | - | - | - | t1: -; t15: -; t30: - |
| Orc_04 | - | - | Blunt | - | - | - | - | - | t1: -; t15: -; t30: - |
| Orc_05 | - | - | Blunt | Slash | - | - | - | - | t1: -; t15: -; t30: - |
| Orc_06 | - | - | Blunt | - | - | - | - | - | t1: -; t15: -; t30: - |
| Parasite_Slider | - | - | Blunt | - | - | - | - | - | t1: -; t15: -; t30: - |
| Parasite_Spider | - | - | Pierce | Necrotic | - | - | - | Necrotic +1 Tier | t1: Necrotic 10%; t15: Necrotic 41%; t30: Necrotic 75% |
| Parasites_Fat | - | - | Blunt | - | - | - | - | - | t1: -; t15: -; t30: - |
| Ripper_dog | - | - | Pierce | - | - | - | - | - | t1: -; t15: -; t30: - |
| Warrior_02_the_leopard | - | - | Slash | - | - | - | - | - | t1: -; t15: -; t30: - |

113 kinds, 54 with an entry. The contracts' beasts' weaknesses (75 % of the type their words name, 979's table first, else
the keywords the C++ shares):

| Beast | Kind | Its weakness | Type | By |
|---|---|---|---|---|
| The Gloamhound | Devourer | it guards its left flank, where an old spear wound never closed | Pierce | an old spear wound never closed: a point finds it |
| Old Quillmaw | Pangolin | its belly is soft under the scales, bared when it rears | Pierce | its belly is soft under the scales: a point between them |
| The Bog Troll of the Mere | Troll | fresh cuts do not close on it while its hide is dry | Slash | fresh cuts do not close on it |
| Silkwidow | Spider | its joints are thin where the legs meet the body | Slash | its joints are thin: a blade takes the legs |
| Redclaw | Fantasy_Animal_raptor_mount | it overreaches when it leaps, and its neck is open | Slash | its neck is open when it leaps: a blade across it |
| The Carrion King | Bug | its shell is cracked across the back from an old fall | Blunt | its shell is cracked: a blow breaks it open |

## The wild foes

PR 18's foes of the regions (`wildfoes29.json`): their own entries as the json writes them, at the ends of their band.

| Foe | Kind | Group | Band | Biomes | Blow | Shot | Entries | At its band |
|---|---|---|---|---|---|---|---|---|
| Horned Fiend | Demon_Horned_Fiend29 | demon | 6-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Slash | - | Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t6: Radiant -25%; t30: Fire 75%, Shadow 75%, Radiant -25% |
| Ram Fiend | Demon_Ram_Fiend29 | demon | 6-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Blunt | - | Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t6: Radiant -25%; t30: Fire 75%, Shadow 75%, Radiant -25% |
| Tendril Fiend | Demon_Tendril_Fiend29 | demon | 8-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Blunt | - | Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t8: Radiant -25%; t30: Fire 75%, Shadow 75%, Radiant -25% |
| Scythe Fiend | Demon_Scythe_Fiend29 | demon | 10-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Slash | - | Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t10: Radiant -25%; t30: Fire 75%, Shadow 75%, Radiant -25% |
| Blade Fiend | Demon_Blade_Fiend29 | demon | 10-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Slash | - | Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t10: Radiant -25%; t30: Fire 75%, Shadow 75%, Radiant -25% |
| Bloated Fiend | Demon_Bloated_Fiend29 | demon | 6-28 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Blunt | - | Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t6: Radiant -25%; t28: Fire 71%, Shadow 71%, Radiant -25% |
| Imp | Demon_Imp29 | demon | 4-24 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Slash | Fire | Fire +1 Tier; Shadow +1 HighTier; Radiant -0.25 Fixed | t4: Fire 17%, Radiant -25%; t24: Fire 62%, Radiant -25% |
| Crowned Fiend | Demon_Crowned_Fiend29 | demon | 14-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Slash | - | Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t14: Radiant -25%; t30: Fire 75%, Shadow 75%, Radiant -25% |
| Medusa Fiend | Demon_Medusa_Fiend29 | demon | 10-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Pierce | Necrotic | Necrotic +1 Tier; Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t10: Necrotic 30%, Radiant -25%; t30: Fire 75%, Shadow 75%, Necrotic 75%, Radiant -25% |
| Skull Fiend | Demon_Skull_Fiend29 | demon | 8-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Slash | - | Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t8: Radiant -25%; t30: Fire 75%, Shadow 75%, Radiant -25% |
| Demon Lord | Demon_Lord29 | demon | 14-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Slash | - | Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t14: Radiant -25%; t30: Fire 75%, Shadow 75%, Radiant -25% |
| Lava Devil | Demon_Lava_Devil29 | demon | 10-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Slash | Fire | Fire +1 Tier; Shadow +1 HighTier; Radiant -0.25 Fixed | t10: Fire 30%, Radiant -25%; t30: Fire 75%, Shadow 75%, Radiant -25% |
| Befouler | Demon_Befouler29 | demon | 8-28 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Blunt | Necrotic | Necrotic +1 Tier; Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t8: Necrotic 26%, Radiant -25%; t28: Fire 71%, Shadow 71%, Necrotic 71%, Radiant -25% |
| Hell Executioner | Hell_Executioner29 | demon | 8-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Slash | - | Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t8: Radiant -25%; t30: Fire 75%, Shadow 75%, Radiant -25% |
| Hellborn Warlord | Hellborn_Warlord29 | demon | 16-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Slash | - | Fire +1 HighTier; Shadow +1 HighTier; Radiant -0.25 Fixed | t16: Radiant -25%; t30: Fire 75%, Shadow 75%, Radiant -25% |
| Infernal King | Infernal_Skeleton_King29 | demon | 18-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Blunt | - | Fire +1 Tier; Shadow +1 HighTier; Pierce +0.3 Fixed; Blunt -0.3 Fixed; Radiant -0.25 Fixed | t18: Pierce 30%, Blunt -30%, Fire 48%, Radiant -25%; t30: Pierce 30%, Blunt -30%, Fire 75%, Shadow 75%, Radiant -25% |
| Infernal Archmage | Infernal_Skeleton_Archmage29 | demon | 14-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Blunt | Fire | Fire +1 Tier; Shadow +1 HighTier; Pierce +0.3 Fixed; Blunt -0.3 Fixed; Radiant -0.25 Fixed | t14: Pierce 30%, Blunt -30%, Fire 39%, Radiant -25%; t30: Pierce 30%, Blunt -30%, Fire 75%, Shadow 75%, Radiant -25% |
| Infernal Destroyer | Infernal_Skeleton_Destroyer29 | demon | 16-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Slash | - | Fire +1 Tier; Shadow +1 HighTier; Pierce +0.3 Fixed; Blunt -0.3 Fixed; Radiant -0.25 Fixed | t16: Pierce 30%, Blunt -30%, Fire 44%, Radiant -25%; t30: Pierce 30%, Blunt -30%, Fire 75%, Shadow 75%, Radiant -25% |
| Infernal Voidheart | Infernal_Skeleton_Voidheart29 | demon | 18-30 | volcanoes, volcanic tundra, geothermal caldera, burned plain | Slash | Shadow | Shadow +1 Tier; Fire +1 Tier; Pierce +0.3 Fixed; Blunt -0.3 Fixed; Radiant -0.25 Fixed | t18: Pierce 30%, Blunt -30%, Fire 48%, Shadow 48%, Radiant -25%; t30: Pierce 30%, Blunt -30%, Fire 75%, Shadow 75%, Radiant -25% |
| Beetle Warrior | Insect_Beetle_Warrior29 | insect | 3-22 | jungles, savannahs | Pierce | - | Slash +0.2 Fixed; Blunt -0.2 Fixed | t3: Slash 20%, Blunt -20%; t22: Slash 20%, Blunt -20% |
| Locust Man | Insect_Locust29 | insect | 2-18 | jungles, savannahs | Slash | - | Slash +0.2 Fixed; Blunt -0.2 Fixed | t2: Slash 20%, Blunt -20%; t18: Slash 20%, Blunt -20% |
| Carapace Reaper | Insect_Carapace_Reaper29 | insect | 8-26 | jungles, savannahs | Slash | - | Slash +0.2 Fixed; Blunt -0.2 Fixed | t8: Slash 20%, Blunt -20%; t26: Slash 20%, Blunt -20% |
| Antlered Spitter | Insect_Antlered_Caster29 | insect | 6-24 | jungles, savannahs | Pierce | Necrotic | Necrotic +1 Tier; Slash +0.2 Fixed; Blunt -0.2 Fixed | t6: Slash 20%, Blunt -20%, Necrotic 21%; t24: Slash 20%, Blunt -20%, Necrotic 62% |
| Mantis Man | Insect_Mantis29 | insect | 5-24 | jungles, savannahs | Slash | - | Slash +0.2 Fixed; Blunt -0.2 Fixed | t5: Slash 20%, Blunt -20%; t24: Slash 20%, Blunt -20% |
| Horn-Growth Mutant | Mutant_Horn_Growth29 | mutant | 3-20 | marshes, wetlands | Blunt | - | - | t3: -; t20: - |
| Tentacle-Head | Mutant_Tentacle_Head29 | mutant | 5-22 | marshes, wetlands | Slash | - | - | t5: -; t22: - |
| Pustule Mutant | Mutant_Pustule29 | mutant | 4-20 | marshes, wetlands | Blunt | Necrotic | Necrotic +1 Tier | t4: Necrotic 17%; t20: Necrotic 53% |
| Tumour Mutant | Mutant_Tumour29 | mutant | 3-20 | marshes, wetlands | Blunt | - | - | t3: -; t20: - |
| Lurker | Mutant_Lurker29 | mutant | 6-24 | marshes, wetlands | Slash | - | - | t6: -; t24: - |
| Werewolf | Werewolf29 | beast | 3-30 | pine forests, temperate autumn forests, boreal pine forest, temperate aspen, taigas | Slash | - | - | t3: -; t30: - |
| Possessed Nun | Possessed_Nun29 | spirit | 5-30 | * | Slash | Shadow | Shadow +1 Tier | t5: Shadow 19%; t30: Shadow 75% |
| Death Knight | Skeleton_Death_Knight29 | undead | 10-30 | * | Slash | - | Necrotic +1 HighTier; Cold +1 HighTier; Pierce +0.3 Fixed; Blunt -0.3 Fixed; Radiant -0.25 Fixed | t10: Pierce 30%, Blunt -30%, Radiant -25%; t30: Pierce 30%, Blunt -30%, Cold 75%, Necrotic 75%, Radiant -25% |
| Fire Dragon | Fire_Dragon29 | dragon | 12-30 | mountains and peaks | Slash | Fire | Fire +1 Tier | t12: Fire 35%; t30: Fire 75% |

## Armour

Each armour item has a kind (`armour_resist29.json`: a set's own, a cave armour's, else by its type's words), each kind its slash,
pierce and blunt share at the game's tier 1 and tier 30, between them along `((t - 1) / 29) ^ curve`. Of what the flat share leaves.

| Kind (slash / pierce / blunt %) | Tier 1 | Tier 5 | Tier 10 | Tier 15 | Tier 20 | Tier 25 | Tier 30 |
|---|---|---|---|---|---|---|---|
| plate | 20 / 10 / 5 | 27 / 15 / 7 | 36 / 21 / 10 | 44 / 27 / 12 | 53 / 33 / 15 | 61 / 39 / 17 | 70 / 45 / 20 |
| chain | 20 / 25 / 3 | 26 / 30 / 4 | 32 / 36 / 6 | 39 / 42 / 7 | 46 / 48 / 9 | 53 / 54 / 10 | 60 / 60 / 12 |
| scale | 20 / 15 / 5 | 26 / 21 / 7 | 32 / 27 / 10 | 39 / 34 / 12 | 46 / 41 / 15 | 53 / 48 / 17 | 60 / 55 / 20 |
| leather | 5 / 5 / 10 | 8 / 8 / 14 | 13 / 11 / 19 | 17 / 15 / 24 | 21 / 18 / 30 | 26 / 22 / 35 | 30 / 25 / 40 |
| padded | 5 / 10 / 15 | 8 / 13 / 20 | 11 / 16 / 26 | 15 / 20 / 32 | 18 / 23 / 38 | 22 / 27 / 44 | 25 / 30 / 50 |

| Set | Type | Kind | Tier | At its tier % | Last quality | At that tier % |
|---|---|---|---|---|---|---|
| Plate Armour | full plate | plate | 4 | 25 / 14 / 7 | Divine (t29) | 68 / 44 / 19 |
| Lady Knight’s Armour | full plate | plate | 4 | 25 / 14 / 7 | Divine (t29) | 68 / 44 / 19 |
| Paladin’s Armour | full plate | plate | 4 | 25 / 14 / 7 | Divine (t29) | 68 / 44 / 19 |
| Dark Knight’s Armour | full plate | plate | 4 | 25 / 14 / 7 | Divine (t29) | 68 / 44 / 19 |
| Broddi’s Dwarf Armour | full plate | plate | 4 | 25 / 14 / 7 | Divine (t29) | 68 / 44 / 19 |
| Epic Plate (Male) | full plate | plate | 5 | 27 / 15 / 7 | Divine (t30) | 70 / 45 / 20 |
| Epic Plate (Female) | full plate | plate | 5 | 27 / 15 / 7 | Divine (t30) | 70 / 45 / 20 |
| Bear Warrior’s Armour | heavy | leather | 3 | 7 / 6 / 12 | Divine (t28) | 28 / 24 / 38 |
| Elephant Warrior’s Armour | heavy | plate | 3 | 23 / 12 / 6 | Divine (t28) | 67 / 43 / 19 |
| Crocodile Warrior’s Armour | medium | leather | 2 | 6 / 6 / 11 | Divine (t27) | 27 / 23 / 37 |
| Split Armour | medium | padded | 2 | 6 / 11 / 16 | Divine (t27) | 23 / 28 / 46 |
| Desert Hero’s Armour | light | leather | 1 | 5 / 5 / 10 | Divine (t26) | 27 / 22 / 36 |
| Tiefling’s Armour | light | leather | 1 | 5 / 5 / 10 | Divine (t26) | 27 / 22 / 36 |
| Orme’s Armour | light | plate | 1 | 20 / 10 / 5 | Divine (t26) | 63 / 40 / 18 |
| Templar’s Armour | partial | chain | 1 | 20 / 25 / 3 | Divine (t26) | 54 / 55 / 11 |
| Eastern Knight’s Armour | partial | scale | 1 | 20 / 15 / 5 | Divine (t26) | 54 / 49 / 18 |
| Demonic Armour | partial | plate | 2 | 22 / 11 / 6 | Divine (t27) | 65 / 41 / 18 |
| Bedvar’s Armour | partial | plate | 2 | 22 / 11 / 6 | Divine (t27) | 65 / 41 / 18 |
| Executioner’s Armour | partial | plate | 3 | 23 / 12 / 6 | Divine (t28) | 67 / 43 / 19 |
| Orc Warrior’s Armour | orc | leather | 1 | 5 / 5 / 10 | Divine (t26) | 27 / 22 / 36 |
| Orc Veteran’s Armour | orc | scale | 1 | 20 / 15 / 5 | Divine (t26) | 54 / 49 / 18 |
| Orc Skirmisher’s Armour | orc | leather | 1 | 5 / 5 / 10 | Divine (t26) | 27 / 22 / 36 |
| Orc Bruiser’s Armour | orc | plate | 2 | 22 / 11 / 6 | Divine (t27) | 65 / 41 / 18 |
| Orc Raider’s Armour | orc | scale | 2 | 21 / 16 / 6 | Divine (t27) | 56 / 51 / 18 |
| Gnur’s Armour | orc | leather | 3 | 7 / 6 / 12 | Divine (t28) | 28 / 24 / 38 |
| Dardan’s Armour | orc | plate | 4 | 25 / 14 / 7 | Divine (t29) | 68 / 44 / 19 |
| Costalmed’s Armour | orc | plate | 5 | 27 / 15 / 7 | Divine (t30) | 70 / 45 / 20 |
| Spelunker's Armour | cave armour | leather | its band | - | - | - |
| Chitin Plate | cave armour | scale | its band | - | - | - |
| Drowned Knight's Armour | cave armour | chain | its band | - | - | - |
| Deepiron Mail | cave armour | chain | its band | - | - | - |
| Deepiron Scale | cave armour | scale | its band | - | - | - |
| Deepiron Plate | cave armour | plate | its band | - | - | - |
| Blackstone Plate | cave armour | plate | its band | - | - | - |

## Ward potions and runes

Each potion or rune is a family and its terms: a type and a whole percent drawn from the tier's range (its low end lerped from tier 1
to tier 30, its high end too); a Twin has two types, the second not the first; a Volatile its type raised x1.25 (capped 0.75) and the opposite type's vulnerability drawn from the same range. A found one draws its
type from the biome's types 0.6 of the time (else any). The names carry the terms (`Twin Ward#fire+12,cold-15`).
Brewed from components or cut from essences, it takes their types (two of one type: the larger plus half the smaller).

| Tier | Potion range | Potions (permutations) | Ward range | Runes and glyphs (permutations) |
|---|---|---|---|---|
| 1 | 5-15 % | Ward Draught 132; Twin Ward 15,972; Volatile Ward 1,452 | 3-10 % | Ward Rune 96; Twin Rune 8,448; Volatile Rune 768; Ward Glyph 96; Twin Glyph 8,448; Volatile Glyph 768 |
| 10 | 16-34 % | Ward Draught 228; Twin Ward 47,652; Volatile Ward 4,332 | 11-26 % | Ward Rune 192; Twin Rune 33,792; Volatile Rune 3,072; Ward Glyph 192; Twin Glyph 33,792; Volatile Glyph 3,072 |
| 20 | 28-54 % | Ward Draught 324; Twin Ward 96,228; Volatile Ward 8,748 | 21-43 % | Ward Rune 276; Twin Rune 69,828; Volatile Rune 6,348; Ward Glyph 276; Twin Glyph 69,828; Volatile Glyph 6,348 |
| 30 | 40-75 % | Ward Draught 432; Twin Ward 171,072; Volatile Ward 9,072 | 30-60 % | Ward Rune 372; Twin Rune 126,852; Volatile Rune 11,532; Ward Glyph 372; Twin Glyph 126,852; Volatile Glyph 11,532 |

By terrain (`potions29.json`, the wards the same):

| Type | Biomes | Opposite |
|---|---|---|
| Slash | anywhere | Blunt |
| Pierce | anywhere | Slash |
| Blunt | anywhere | Pierce |
| Fire | volcanoes, burned plain, geothermal caldera, volcanic tundra | Cold |
| Cold | arctic regions, tundras, glacial, cold steppes, volcanic tundra, taigas | Fire |
| Lightning | mountains and peaks, highland moorland | Wind |
| Wind | mountains and peaks, highland moorland | Lightning |
| Shadow | jungles, pine forests, temperate autumn forests, boreal pine forest, temperate aspen | Radiant |
| Necrotic | marshes, wetlands | Radiant |
| Radiant | canyons, mesas, canyon networks | Shadow |
| Force | anywhere | Psychic |
| Psychic | anywhere | Force |

| Component | Type |
|---|---|
| Razor Grass | Slash |
| Thornwood Bark | Pierce |
| Ironcap | Blunt |
| Ash Root | Fire |
| Frost Lichen | Cold |
| Storm Moss | Lightning |
| Windbell | Wind |
| Shadecap | Shadow |
| Bog Lily | Necrotic |
| Sunpetal | Radiant |
| Lodestone Dust | Force |
| Dreamroot | Psychic |
| Sulfur Bloom | volatile |
| Nightshade | volatile |

| Essence | Type |
|---|---|
| Edgesteel Essence | Slash |
| Thornpoint Essence | Pierce |
| Anvilstone Essence | Blunt |
| Cinder Essence | Fire |
| Rime Essence | Cold |
| Stormglass Essence | Lightning |
| Galeheart Essence | Wind |
| Umbral Essence | Shadow |
| Gravemist Essence | Necrotic |
| Dawnlight Essence | Radiant |
| Lodestar Essence | Force |
| Dreamglass Essence | Psychic |

A wild chest: a potion find 30% (a potion 50% of those, else a component) and a potion recipe 8%; a ward find 20% (a finished ward 25% of those, a glyph 35% of the wards; else a blank 40%, else an essence) and a ward recipe 6%, each on its own stream: **52% of wild chests give at least one of them**. A herb spot a component 50%, a resource spot an essence 30%.

## The wilds' rewards

PR 25's sources (`rewards29.json`): a source's share times x1.25 in a biome with a ward type, times x0.8
at tier 1 to x1.2 at tier 30 (lerped), capped at 1. Its worth: its count times its mix's worths (potion 15, ward 22, component 4, essence 5, blank 6, recipe 30).

| Source | What | Share | Replaces | Count | Mix | Worth | Share t1 / t30 | In terrain t1 / t30 | Expected worth t30 terrain |
|---|---|---|---|---|---|---|---|---|---|
| quest | a wild quest's things and gold (quests12.json, FinishWildQuest) | 0.40 | gold | 1 | potions 0.45, wards 0.35, recipes 0.2 | 20.4 | 0.32 / 0.48 | 0.40 / 0.60 | 12.3 |
| traveller | the director's people met on the way, their gift (events11.json, GiveWildGift) | 0.30 | thing | 1 | potions 0.6, wards 0.3, recipes 0.1 | 18.6 | 0.24 / 0.36 | 0.30 / 0.45 | 8.4 |
| story | a story's person, their gift (stories15.json: the courier, the chased, the carter) | 0.35 | thing | 1 | potions 0.5, wards 0.35, recipes 0.15 | 19.7 | 0.28 / 0.42 | 0.35 / 0.53 | 10.3 |
| encounter | the director's lost things laid ahead of her (events11.json's satchels) | 0.25 | thing | 1 | potions 0.5, wards 0.4, recipes 0.1 | 19.3 | 0.20 / 0.30 | 0.25 / 0.38 | 7.2 |
| poi | a point of interest's loot (poi.json: loot, guarded, resource) | 0.20 | thing | 1 | potions 0.55, wards 0.4, recipes 0.05 | 18.6 | 0.16 / 0.24 | 0.20 / 0.30 | 5.6 |
| place | a structure's, ruin's, lair's or tent cache's chest, after its place's own list (place_loot29.json) | 0.30 | thing | 1 | potions 0.4, wards 0.45, recipes 0.15 | 20.4 | 0.24 / 0.36 | 0.30 / 0.45 | 9.2 |
| contract | a contract's bounty (contracts15.json): the new things on the beast as she kills it, their worth off the board's gold | 0.50 | gold | 2 | potions 0.45, wards 0.4, recipes 0.15 | 40.1 | 0.40 / 0.60 | 0.50 / 0.75 | 30.1 |

## The balance check

`868 balance29` (j29m, 34.6 min, heroes Warrior, Mage, Warlock, Rogue, MartialArtist, Summoner, 1 fight(s) each way): a
tier's ratio is its fights' summed length with rd.Types29, rd.Resist29, rd.Potions29, rd.Wards29 on over off; over x1.25 it is named.

| Tier | Length on / off | Damage taken on / off | Wins off / on | By hero | Hits resisted |  |
|---|---|---|---|---|---|---|
| 1 | 1.007 | 1.0 | 6/6 | Warrior 1.018, Mage 1.0, Warlock 1.0, Rogue 1.0, MartialArtist 1.0, Summoner 1.014 | 0 | - |
| 5 | 1.049 | 1.12 | 6/6 | Warrior 0.991, Mage 1.128, Warlock 0.745, Rogue 1.288, MartialArtist 1.325, Summoner 1.055 | 14 | - |
| 10 | 1.011 | 1.147 | 6/6 | Warrior 0.934, Mage 1.109, Warlock 1.1, Rogue 0.974, MartialArtist 1.017, Summoner 1.105 | 27 | - |
| 15 | 1.09 | 1.063 | 6/6 | Warrior 1.244, Mage 1.002, Warlock 1.3, Rogue 0.99, MartialArtist 1.0, Summoner 0.994 | 128 | - |
| 20 | 0.861 | 0.705 | 5/6 | Warrior 0.942, Mage 0.36, Warlock 1.273, Rogue 1.505, MartialArtist 1.12, Summoner 1.086 | 42 | - |
| 25 | 0.876 | 0.875 | 6/6 | Warrior 1.015, Mage 0.446, Warlock 0.848, Rogue 1.0, MartialArtist 1.179, Summoner 1.176 | 51 | - |
| 30 | 1.038 | 0.882 | 6/6 | Warrior 0.997, Mage 1.002, Warlock 0.949, Rogue 1.605, MartialArtist 1.026, Summoner 1.067 | 22 | - |

No tier named.


# The list of 2026-12-31: the Rogue's poisons and traps, the forge to tier 5, and runs through to tier 10 (report)

The list ([improvements35.txt](improvements35.txt)) asked for poisons and traps for the Rogue, a forge for the Warrior and armour for the Martial Artist that grow with the tiers, later spells worth casting at a group, more uses for the Dexterity Rings, and whole games played on the servers from the castle to Vel Morrath's last tier. While it was being done the user added that armour should slow nobody. The plan ([improvements35_plan.md](improvements35_plan.md)) broke it into pieces. This page gathers what was shown, what was not, and the package.

## Can the heroes beat Vel Morrath?

**Yes, all six.** Each went on from a castle she had won, through the wilds, a cave, a bunker and the road, into the catacombs (the game's tiers 6 to 10), at difficulty Fair, opening each tier by half of the one before. All six beat the last boss.

- **Deaths in the catacombs** up to the last boss: two, both the Mage's. Played again three times from the same save, for a shorter while, she fell 0, 2 and 6 times, all in tier 8, mostly to one boss's flames.
- **Time:** tiers 6 to 10 take about as long as tiers 1 to 5, some 16 to 23 hours of play by the hero.
- **Enough that grows to tier 10:** yes for five of the six: seven runs, all won, one death in all. **Not for the Mage**: she fell 25 times in twelve hours of it and did not finish its half, with the damage of the Warlock and a quarter of her hit points. The numbers: [dungeon_runs.md](dungeon_runs.md#tier-10-itself).
- **The weakest point is the Mage's hit points** (112 in tier 5, against 400 and 504 for the Warlock and the Martial Artist; 172 against 708 and 892 in tier 10): see [below](#for-the-user-to-decide).

## The pieces

| Piece (pull request) | What it did | Switch (0: as before) | Shown by |
|---|---|---|---|
| 1 (#377) | The plan | | |
| 2 (#378) | The Rogue's ten poisons, 36 vials of up to five grades | `rd.Poisons35` | `868 poison35` |
| 3 (#378) | Her nine traps, 33 of up to five grades | `rd.Traps35` | `868 traps35` |
| 4 (#378) | The Warrior's forge: works of her own at tiers 2 to 5, and on in the tier's quality | `rd.Forge35` | `868 forge35` |
| 5 (#378) | The Martial Artist's five sets of wraps and their materials | `rd.Wraps35` | `868 wraps35` |
| 6 (#378) | Later spells stronger for every further foe they reach; the Dexterity Rings' other uses | `rd.Group35`, `rd.DexRings35` | `868 group35,dexring35` |
| 6b (#379) | No armour slows her; medium and heavy armour carry 10 % and 20 % more fire, cold and lightning and are heard from 15 % and 35 % farther | `rd.ArmourCost35` | `868 armour35` |
| 7 (#380) | The long run through the levels of one game, and its map on the status page | | [headless.md](headless.md) |
| 8 (#381, #382) | The runs, and the faults they found | | [dungeon_runs.md](dungeon_runs.md#after-the-list-of-2026-12-31) |

Every number of what she can make: [crafts35.md](crafts35.md).

## What it changed, before and after

| Asked for | Before | Now |
|---|---|---|
| The Rogue's own things to make | 56 usable, none at tier 5 | 134, the most of the six |
| Her fights with a kit, tiers 2 to 5 | | 20 to 30 % shorter, at half the health lost |
| The Warrior's forge | tier 1 only | 10 to 15 things a tier to tier 5; about half of her damage in two castles came from what she forged |
| The Martial Artist in the castle | one won of five | three won of three, with one death in all |
| Spells that beat Dark Fire against eight foes | six for the Mage, eight for the Warlock | ten and sixteen |
| Hours until the Warrior opens tier 5 | 15.7 to 17.3 | 12.5 (no armour slows her) |

## Faults of the game the runs found

| Fault | Cure |
|---|---|
| Vel Morrath's crypts had holes in their floor: 1,941 falls in one run | floors laid without gaps (`989 floors`; `868 floor35`) |
| An unseen wall across every tight bend of the caves' tunnels, for the player too | the collision bends with the rock (`945 bend35`; `868 cavepath35`) |
| A monster that fell out of a dungeon was gone, and with it what its death was needed for | it is set down in its rooms again |
| Autoplay never loaded an empty gun that was not in her hand | she draws it, loads it and takes her weapon up again (`868 guns34`) |
| Shadow Lash, made stronger against groups, was still no better than the free bolt | a larger share, for the three foes it reaches |

Two more were the computer player's alone: it was carried out of Vel Morrath's fifth ring as if it had fallen, and it gave up a whole arena when it gave up one of its foes.

## The package

`builds\list35\Windows\claude_ue5.exe`: Shipping, Unreal Engine 5.9 (build 61469031), 41.8 GB in 86 files, cooked on 2027-01-01, its program built once more that evening without a new cook.

| Runs with the final program | Result |
|---|---|
| `bunker` | passed on the second try; on the first, minutes after the build was written, the place was not reached within 90 seconds |
| `steppes`, `wasteland` | passed |
| `pause`: Heaven before and after the Escape menu | passed, 68.9 frames a second before and 72.6 after. Three tries before it failed while another program filled the processor; the last list's build was as slow beside it |
| `display20b`, `console` | passed |
| The other 42 runs, off screen (2027-01-02): the cities by day and night, every dungeon, the wilds' lands, forts and villages, the horse, the recorder, the towers, Closed Structures, the hero menu, the long walk | all passed the first time, no crash. The walk: 20 minutes, 3.86 km, memory in use 13,583 MB at its start and 13,580 at its end, 13,684 at most |
| `display`, `display20f` | failed first, passed when repeated with the game's window in front. Windows changes the monitor's resolution only for a window in front; the first test read the window before it had taken its new size |

## For the user to decide

- **The Mage and the HP Potency Rings.** She won two of six castles, and lost the four in tier 5, at 112 hit points: to bands she went back to again and again, and in two of them to Aurorim, whose heavier blow takes 132 and so kills her at full health. The rings go on the Warrior, the Warlock and the Martial Artist alone. On her they would give about 180 in tier 5 (reckoned, not played).
- **The Rogue deals about three times the Warrior's damage** in the last tier (13,228 a minute of fight against 4,919).
- **The Martial Artist still has the fewest things to make at tiers 4 and 5** (3 and 5), though what she has is good.

## Failed or not checked

- **Starfall and Singularity in the Mage's hands**: with eight foes round her she fell during the cast in eight tries of nine.
- **The Rogue's flame thrower** points 11 to 16 degrees over a near foe in four runs (the limit is 15). The flames go where she aims.
- **Two places in the caves' large room** still hold her: the room's own rock.
- **Half of each tier was played, not all of it**, and by a computer player: it says the dungeon can be won, not how it feels.
- **Nobody has listened** to the new sounds or judged the new effects by eye in play.

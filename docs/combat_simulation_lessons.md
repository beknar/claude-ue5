# Lessons from the combat simulations

What the fights and dungeons played without a picture taught, for the next balance change and the next round of runs. The user's of 2026-12-30. The numbers behind it are in [dungeon_runs.md](dungeon_runs.md) (whole dungeons, crafts, each thing's worth) and [headless.md](headless.md) (single fights, how to run them); how the heroes were balanced is in [hero-balance.md](hero-balance.md).

**What was played** (2026-12-28 to 30, Mistward Castle, its five tiers): single fights on this machine and on five Linux servers; whole dungeons by all six heroes at difficulty Fair, three to five dungeons each; Aurorim alone at Fair and at the hardest difficulty; every recipe by every hero; every weapon, spell, item and ability for eight seconds each. **No balance number was changed because of any of it.**

## What it says about the game

| Lesson | From |
|---|---|
| **Every hero can finish the castle.** Warrior 5 of 5 dungeons, Mage, Warlock, Rogue and Summoner 3 of 3, Martial Artist 1 of 5 | whole dungeons |
| **What stops the Martial Artist is losing her things, not her strength.** With "keep your items" on and nothing else changed she won the four she had lost, with 13 deaths where there had been 143 | the same four dungeons twice |
| **She takes the most damage**: about twice the Warrior's a minute, with as many hit points. She fights at arm's length without a shield, and her armour takes off 24 % where the Warrior's takes off 49 % | tier 5's fights |
| **A first death makes the next ones.** Her rings lie where she fell; she comes back with half her hit points or less, into the same room | the lost runs' logs |
| **At Fair the heroes look alike; at the hardest they come apart.** Aurorim alone with tier 5 things: all six won 3 of 3 at Fair. At the hardest: Mage 3, Warlock 2, Warrior 1, the others none of 3 | Aurorim alone |
| **Later spells are not better spells.** Against eight foes Dark Fire dealt 1.75 times her Fire; Bone Spear 0.41, Shadow Lash 0.56 | each thing's worth |
| **A bonus can be worth nothing to one hero and double another's blows**: Dexterity Rings did nothing for the Rogue and doubled the Martial Artist | each thing's worth |
| **The crafts are not equal**: of 157 recipes the Mage makes and can use 107, the Warlock and the Summoner 86, the Warrior 82, the Martial Artist 77, the Rogue 56 | every recipe |
| **A craft that does not grow is soon worth nothing**: the Warrior's forge makes tier 1 things only; the Rogue has no craft of her own and nothing to make at tiers 4 and 5 | every recipe |

### Not known, though it was reported

- **What the Summoner's summons are worth.** The first reports said her summons did 0 % of her damage. The count of damage dealt leaves an ally's blows out, so that number says nothing. The trial that does count them (by what the foes lost) gave only the first of her ten summoning spells: 0.2 of her Fire's damage at tier 1, 0.17 at tier 5, with none of her summons standing at the end of the eight seconds. The fights of 2026-11 with her best summons called had her the strongest of the six ([hero-balance.md](hero-balance.md)). In whole dungeons she summoned some 60 times against 5,500 casts of Fire and Dark Fire. **Her summons are not to be changed on these runs.**
- **What sets, combinations and habits are worth.** The computer player used 2 or 3 of the Rogue's 16 arts and no secondary ability of the others, no socket stone, no ward, no high spell.
- **How a person would fare.** The computer player goes back for her things at once and into a fight with a tenth of her hit points. It ranks the heroes under one way of playing.

## Faults of the game the runs found

A player meets these too. All but the last were cured in PR 9 ([dungeon_runs.md](dungeon_runs.md#the-pilot-itself)).

- **Ways shut**: a wall's collision 5 m longer than its stone, a teleport trap into a locked vault, a crusher's block across a hallway, desks inside a doorway.
- **Things out of reach**: weapons laid behind the wall of a round armory, a usurper set where there was no floor.
- **Rooms with no path to them** (found 2026-12-30, after these runs, by a test of 45 sets of rooms): a hearth, an altar or a forge laid on the one way through a room cut off 60 of the castle's 2,205 rooms for whoever walks by the paths: the monsters, the allies and autoplay. Whether a player could squeeze by was not measured. Cured in PR 11; the runs here were played with it.

**Being stuck is a finding, not noise.** Every place that held the computer player for hours was looked into, and most were the game's fault.

## How to simulate, and how not to

1. **Ask what a number counts before believing it.** The summons' 0 % is the example: the counter did not count allies. A mark, a curse or acid is missed in the same way. Count what the foes lost.
2. **Print what was laid.** A tier 5 trial laid no foe at all (a name written another way) and reported "dealt 0" for every thing. A trial with no foe must fail.
3. **An easy fight tells nobody apart.** Packs of three are won every time. Use packs of eight, or the hardest difficulty.
4. **Count wins only with enough fights.** A share of wins from 6 fights is good to about 40 points, from 100 to about 10. Three of three against none of three says something; one of three against two of three does not.
5. **A seed is a dungeon, not only a throw of the dice.** Two dungeons differ as much as two heroes. Compare heroes on the same seeds, and use at least three. In the short trials three seeds often gave the same number to the digit: that is one measurement.
6. **Change one thing.** The Martial Artist's question was answered by the same four dungeons with one option changed.
7. **A trial that stands still misses what helps by moving.** Speed, reach, a dash and being left alone count for nothing in eight seconds on the spot.
8. **Compare things of one kind.** The trials' foes have 2000 times their health, so anything that takes a share of health looks far too strong.
9. **Rank by tiers opened and deaths, not by hours.** The hours are the computer player's: it opens every chest and walks back for each.
10. **Count how often she was put elsewhere.** A run with many rescues says little about the hero. They fell from 31 to 99 a run to 5 to 22 once the faults were cured.
11. **Give a run an end of its own**: two hours without a gain, 40 deaths in a tier. A cap on real time cut good runs short and had to be raised.
12. **Try one run before queuing thirty**, and keep its build and settings with every number.

How the same seed was made the same fight, and the speeds and memory a run takes, is in [headless.md](headless.md).

## What I would do next, for the user to decide

| Change | Why | Sure? |
|---|---|---|
| A craft of the Rogue's own that grows by tier (poisons, traps) | 56 recipes of 157, none new at tiers 4 and 5 | yes |
| The Warrior's forge at the highest tier open | 23 things at tier 1, none at 5 | yes |
| Something less lost at a death, or better armour for the Martial Artist | 143 deaths against 13 | the cause is; which cure is not tried |
| Later spells stronger against groups, or Dark Fire weaker | nothing found later beats it by hand | against eight foes, standing still |
| Dexterity Rings that do something for the Rogue, or that she is not offered | no difference in ten rings | yes, for her blows; other uses were not looked for |

**To run first**, before anything of the Summoner's is changed: each of her ten summoning spells by what the foes lose, over a longer fight; and allies' damage counted in whole dungeons.

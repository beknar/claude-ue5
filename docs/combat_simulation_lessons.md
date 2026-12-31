# Lessons from the combat simulations

What the fights and dungeons played without a picture taught, for the next balance change and the next round of runs. The user's of 2026-12-30. The numbers behind it are in [dungeon_runs.md](dungeon_runs.md) (whole dungeons, crafts, each thing's worth) and [headless.md](headless.md) (single fights, how to run them); how the heroes were balanced is in [hero-balance.md](hero-balance.md).

**What was played** (2026-12-28 to 30, Mistward Castle, its five tiers): single fights on this machine and on five Linux servers; whole dungeons by all six heroes at difficulty Fair, three to five dungeons each; Aurorim alone at Fair and at the hardest difficulty; every recipe by every hero; every weapon, spell, item and ability for eight seconds each. On 2026-12-30 also the bunkers' fights ([bunkers.md](levels/bunkers.md#its-fights)) and gathering in the wilds ([dungeon_runs.md](dungeon_runs.md#gathering-in-the-wilds)). **No balance number was changed because of any of it.**

## What it says about the game

| Lesson | From |
|---|---|
| **Every hero can finish the castle.** Warrior 5 of 5 dungeons, Summoner 4 of 4, Warlock and Rogue 3 of 3, Mage 3 of 4, Martial Artist 1 of 5 | whole dungeons |
| **What stops the Martial Artist is losing her things, not her strength.** With "keep your items" on and nothing else changed she won the four she had lost, with 13 deaths where there had been 143 | the same four dungeons twice |
| **She takes the most damage**: about twice the Warrior's a minute, with as many hit points. She fights at arm's length without a shield, and her armour takes off 24 % where the Warrior's takes off 49 % | tier 5's fights |
| **A first death makes the next ones.** Her rings lie where she fell; she comes back with half her hit points or less, into the same room | the lost runs' logs |
| **At Fair the heroes look alike; at the hardest they come apart.** Aurorim alone with tier 5 things: all six won 3 of 3 at Fair. At the hardest: Mage 3, Warlock 2, Warrior 1, the others none of 3 | Aurorim alone |
| **Later spells are not better spells.** Against eight foes Dark Fire dealt 1.75 times her Fire; Bone Spear 0.41, Shadow Lash 0.56 | each thing's worth |
| **A bonus can be worth nothing to one hero and double another's blows**: Dexterity Rings did nothing for the Rogue and doubled the Martial Artist | each thing's worth |
| **The crafts are not equal**: of 157 recipes the Mage makes and can use 107, the Warlock and the Summoner 86, the Warrior 82, the Martial Artist 77, the Rogue 56 | every recipe |
| **The bunkers shut nobody out**: 678 of 720 packs won, but at tier 12 three Wardens at once beat four of the six heroes in half their fights or more, and three sentry guns beat three of them every time | the bunkers' fights |
| **The wilds favour no class**: about 50 finds in half an hour for each; they differ in what it costs them | the first gathering round |
| **A craft that does not grow is soon worth nothing**: the Warrior's forge makes tier 1 things only; the Rogue has no craft of her own and nothing to make at tiers 4 and 5 | every recipe |

### What a boss teaches (measured 2026-12-30)

The Summoner's ten summonings, the Martial Artist's thirteen chi attacks and the Rogue's five bolts and blades come from bosses. Each was tried alone for 40 seconds against three Bear Warriors that do not fall, with tier 5 open, her mana filled up all the time and no armour, three seeds each. The number is what the foes lost a second.

| Hero | By hand, nothing learned | What bosses teach, in the order she gets it |
|---|---|---|
| Summoner (her Fire) | 62 | summons 1 to 5: 32, 47, 50, 67, 51; the later dungeons': 48, 68, 85, 79, 60 |
| Martial Artist (her fists) | 41 | Smashing Strike 89, Roundhouse Kick 142; Chain Punch 171, Rear Kick 253; Piercing Palm 393, Axe Kick 399; Meteor Fist 277, Spinning Kick 385; the later dungeons': Crashing Wave 341, Thunder Step 879, Dragon Palm 983, Comet Fist 721, Heaven's Gale 1115 |
| Rogue (her blades) | 35 | the later dungeons' alone: Barbed Bolt 66, Incendiary Bolt 117, Shadow Fangs 70, Storm Bolt 209, Death's Kiss 97 |

- **The Summoner's summons are worth about as much as her own Fire, and come on top of it.** They strike by themselves: she cast three to twelve times in the 40 seconds and spent 3 to 13 mana a second. The first reports called them 0 % of her damage because the count left an ally's blows out.
- **A later summon is not always a better one**: the fourth (67) beats the fifth (51) and the sixth (48); the eighth (85) is the best, and the tenth (60) is weaker than the seventh, the eighth and the ninth.
- **The Martial Artist's chi is two to ten times her fists with what the castle teaches, eight to twenty-seven times with the later dungeons', while the mana lasts.** At 26 to 77 mana a second it does not last: these figures are for a pool that never empties.
- In the first whole dungeons the computer player summoned some 60 times against 5,500 casts of Fire and Dark Fire, so her place in the ranking above says what her bolts do, not what she could do. The fights of 2026-11 with her best summons called had her the strongest of the six ([hero-balance.md](hero-balance.md)).

### Not known, though it was reported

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
2. **Print what was laid.** A tier 5 trial laid no foe at all (a name written another way) and reported "dealt 0" for every thing. A trial with no foe must fail. The bunkers' first 1,224 fights had foes, but the castle's of tier 1: the count was right and the names were not.
3. **An easy fight tells nobody apart.** Packs of three are won every time. Use packs of eight, or the hardest difficulty.
4. **Count wins only with enough fights.** A share of wins from 6 fights is good to about 40 points, from 100 to about 10. Three of three against none of three says something; one of three against two of three does not.
5. **A seed is a dungeon, not only a throw of the dice.** Two dungeons differ as much as two heroes. Compare heroes on the same seeds, and use at least three. In the short trials three seeds often gave the same number to the digit: that is one measurement.
6. **Change one thing.** The Martial Artist's question was answered by the same four dungeons with one option changed.
7. **A trial that stands still misses what helps by moving.** Speed, reach, a dash and being left alone count for nothing in eight seconds on the spot.
8. **Compare things of one kind.** The trials' foes have 2000 times their health, so anything that takes a share of health looks far too strong.
9. **Rank by tiers opened and deaths, not by hours.** The hours are the computer player's: it opens every chest and walks back for each.
10. **Count how often she was put elsewhere.** A run with many rescues says little about the hero. They fell from 31 to 99 a run to 5 to 22 once the faults were cured.
11. **Give a run an end of its own**: two hours without a gain, 40 deaths in a tier. A cap on real time cut good runs short and had to be raised.
12. **Try one short run of every kind before queuing thirty**, read what it wrote, and keep its build and settings with every number. A game whose map was missing from its package ended after two seconds and called itself done: a job without a result is a failed job (`ue_headless.py` says `no_result`).
13. **Ask for the room before copying a build.** A copy that did not fit filled three servers' disks, and another program on one of them lost six minutes of its log (`ue_headless.py deploy` asks first now).
14. **Give her the gear a player has there.** Past tier 5 the first bunker fights gave plain gear where a player wears Masterwork and better, and the heroes looked too weak (`gear=quality`).
15. **A thing not found is not a thing missing.** Of 35 parts nobody found in the wilds most lie where the computer player gave up the way. Read what it gave up before calling the game short of anything.

How the same seed was made the same fight, and the speeds and memory a run takes, is in [headless.md](headless.md).

## What I would do next, for the user to decide

| Change | Why | Sure? |
|---|---|---|
| A craft of the Rogue's own that grows by tier (poisons, traps) | 56 recipes of 157, none new at tiers 4 and 5 | yes |
| The Warrior's forge at the highest tier open | 23 things at tier 1, none at 5 | yes |
| Something less lost at a death, or better armour for the Martial Artist | 143 deaths against 13 | the cause is; which cure is not tried |
| Later spells stronger against groups, or Dark Fire weaker | nothing found later beats it by hand | against eight foes, standing still |
| Dexterity Rings that do something for the Rogue, or that she is not offered | no difference in ten rings | yes, for her blows; other uses were not looked for |

**Still to run** before anything of the Summoner's is changed: whole dungeons in which the computer player keeps her summons standing.

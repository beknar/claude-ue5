# Lessons from the combat simulations

What the fights and dungeons played without a picture taught, for the next balance change and the next round of runs. The user's of 2026-12-30. The numbers behind it are in [dungeon_runs.md](dungeon_runs.md) (whole dungeons, crafts, each thing's worth) and [headless.md](headless.md) (single fights, how to run them); how the heroes were balanced is in [hero-balance.md](hero-balance.md).

**What was played** (2026-12-28 to 30, Mistward Castle, its five tiers): single fights on this machine and on five Linux servers; whole dungeons by all six heroes at difficulty Fair, three to five dungeons each; Aurorim alone at Fair and at the hardest difficulty; every recipe by every hero; every weapon, spell, item and ability for eight seconds each. On 2026-12-30 also the bunkers' fights ([bunkers.md](levels/bunkers.md#its-fights)) and gathering in the wilds ([dungeon_runs.md](dungeon_runs.md#gathering-in-the-wilds)). **No balance number was changed then.** The list of 2026-12-31 changed them because of it ([what came of it](#what-came-of-it-the-list-of-2026-12-31)); the tables from here to there say how the game was before.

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
16. **Keep the controls apart.** A folder that held the tries with a switch off beside those with it on gave averages of both. Name them apart and ask the table which files it read.
17. **A hero held in place is usually the game's fault, or the pilot's; look before tuning.** The long runs found holes in Vel Morrath's crypts (1,941 falls in one run), an unseen wall across every tight bend of the caves' tunnels, and a pilot that stood off from a leech for 29 minutes with an empty pistol as her best shot. Each time the numbers had looked like weakness.
18. **Cure the cause, not the symptom.** The rules first written for walking round the unseen wall were taken out again once the collision's own 15 m long triangles were split and bent with the rock.
19. **Ask how many a spell can reach before giving it a share for each.** Shadow Lash, reckoned for eight foes, was five times too strong with a whip that reaches three.
20. **A run from a saved leg answers in hours what a whole run answers in days**, and a program alone can be changed on the servers without a new cook: a fault found in the afternoon is played again the same hour.
21. **Hold the strongest single blow against her hit points.** A hero who falls to one blow from full health loses whatever she deals; "damage taken a minute" does not show it. The Mage's four lost castles looked like bad luck until Aurorim's heavier blow (132) was set beside her 112 hit points.
22. **"Won" says what the rule for winning says.** The last boss of Vel Morrath fell minutes after his tier opened, so the first wins said nothing of tier 10; it took a second rule (half of that tier) to ask.
23. **Two things with one name are one thing to whoever keeps a list.** All the foes of an arena bore the same name, and the computer player that gave up one gave up all of them, for 36 minutes.

How the same seed was made the same fight, and the speeds and memory a run takes, is in [headless.md](headless.md).

## What came of it: the list of 2026-12-31

| What the runs asked for | What was done | What the runs say now |
|---|---|---|
| A craft of the Rogue's own that grows by tier | 36 poisons and 33 traps, tiers 1 to 5 | she can make 134 of 405 things, the most of the six (56 of 157 before); her fights at tiers 2 to 5 are 20 to 30 % shorter |
| The Warrior's forge at the highest tier open | works of her own for tiers 2 to 5, and on in the quality of the tier | 10 to 15 things a tier where there had been 5, 1, 1 and 0; about half or more of her damage in two castles came from what she had forged |
| Better armour for the Martial Artist, or less lost at a death | five sets of wraps, hers alone (12 to 42 % off a blow) | **three castles of three won, with one death in all**; she had won one of five |
| Later spells stronger against groups | a share more for every further foe reached | ten spells now beat Dark Fire against eight foes for the Mage and sixteen for the Warlock, where six and eight did; of those the castle gives, Bone Spear and Gale do and none did |
| Dexterity Rings that do something for the Rogue | speed, evasion, energy, poisons, traps, daggers | ([crafts35.md](crafts35.md)) |
| Armour that does not slow (the user's, 2027-01-01) | medium and heavy carry 10 % and 20 % more fire, cold and lightning to her and are heard farther | the Warrior opens tier 5 after 12.5 hours of play instead of 15.7 to 17.3 and died in neither castle |

**Every hero has beaten Vel Morrath's last boss** (the game's tiers 6 to 10) since, going on from a castle she had won: two deaths in the catacombs, both the Mage's. Five of them hold in tier 10 itself. What is left is **the Mage: two castles of six won, and 25 deaths in twelve hours of tier 10**. She has 112 hit points in tier 5, no armour, and may not wear the rings that raise them.

The numbers: [dungeon_runs.md](dungeon_runs.md#after-the-list-of-2026-12-31), [crafts35.md](crafts35.md).

**Still to run** before anything of the Summoner's is changed: whole dungeons in which the computer player keeps her summons standing.

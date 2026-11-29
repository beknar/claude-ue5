# The list of 2026-11-27: the report

The list (`docs/improvements18.txt`), its plan (`docs/improvements18_plan.md`), and what came of each phase: what was built, how it was measured, and what was not checked. Every phase was a PR, reviewed by an agent that had not written it, fixed, tested again and merged.

| Phase | What | PR | Its test (record) |
|---|---|---|---|
| 1 | the plan | #146 | |
| 2 | the floating red scrub | #147 | `888 scrub18` (test_s18e) |
| 3 | Closed Structures' windows: glass in Heaven, boarded elsewhere | #148 | `884 windows18` (test_w18h), `888 closed17w` (test_w18i) |
| 4 | the squares' stands: 20 medieval and 20 modern designs | #149 | `884 stalls18` (test_st18b) |
| 5 | the towns' gates: 20 medieval and 4 modern designs | #150 | `884 gates18` (test_g18l), `884 gateprobe18` (test_gp18b) |
| 6 | the wilds' tent spots: 22 designs | #151 | `888 tents18` (test_t18d) |
| 7 | giant beasts, hostile and peaceful | #152 | `888 giants18` (test_gi18l), `888 giants18p` (test_pg18d) |
| 8 | the Shipping package with every run, this report | | `package_mistward.ps1 -Test` (23 runs passed) |

## 2. The floating scrub

"On hills and mountain sides, there is red scrub that appears to be floating in the air."

- **What it was:** the red scrub is the bearberry (`SM_Bearberry_02`, named by its texture's red share), a low mat that stood upright on slopes.
- **Planting:**
  - A bush lower than half its width now lies along its slope.
  - An upright bush is sunk by its footprint's radius times the slope.
  - Every plant takes its height from the drawn triangle under it.
- **Measured** (`888 scrub18`): every bush within 300 m on ground over 10 degrees, against the drawn ground under its footprint.
  - The 95th-percentile gaps went from 2–59 cm to under 3 cm.
  - The largest gap is now 10 cm (the old maximum was not recorded; the old 95th percentile reached 59 cm).
  - As many bushes grow as before.
- **Not done:** plants on far chunks (past 250 m, drawn on 4 m or 8 m) still stand over the coarse chord of a convex slope (TODO).

## 3. Closed Structures' windows

- **Heaven's windows:** glass, left as they were.
- **Every other window:** boarded outside and inside, laid over the openings measured on each window piece's own faces (`951 windows`).
- **Measured** (`884 windows18`):
  - 255,500 rays through the openings from outside all meet a board.
  - From inside, every ray meets a board or the furniture.
  - The square's frame rate with the boards was 22.5 and 25.6, without 25.1.
- **Not done:** the wild village houses' ground-floor windows are painted on their meshes, so only their dormers are boarded (TODO).

## 4. The squares' stands

Each square's twelve stands are now twelve different designs of twenty in its style, each suiting its stand's trade, matched from the town's seed.

**Measured** (`884 stalls18`):
- in all six cities, twelve different designs on each square, each within its 2.6 m square;
- F opens every stand;
- all twenty medieval designs were seen across the five medieval cities of one seed.

## 5. The towns' gates

**What was built:**
- **The designs:** 24, each a frame and a leaf that rises.
- **The choice:** a game's towns take their gates from one shuffle drawn from the world's seed: six cities, six designs, Heaven's a modern one, the same after every load.

**What was fixed on the way:**
- **The town wall's stretch:** its pieces had been stretched through their thickness, not along the wall. That left 17 cm open between pieces along every wild town's wall and 22 cm beside the gate. The stretch and the pieces' offset are now laid in the piece's own frame.
- **A saved wall of another design:** the town is built again when its saved wall was laid for a design other than the game's.

**Measured** (`884 gates18`, one run, all passing):
- each design laid as Brokenspire's gate;
- shut, she is stopped; F names both levers, each from its own side of the wall;
- pulled, the leaf rises and she walks out;
- the wall beside the gap is traced every 5 cm from its edge to the wall walk, both as she meets it and as it is seen;
- each city's wall and leaf were laid for the design the game chose.

**Not checked:** inside a frame, a pack's mesh with no collision of its own cannot be told from a gap by a trace. It was judged from the pictures (TODO).

## 6. The tent spots

The abandoned camps and guarded caches are laid in 22 designs: tents, shelters, a covered wagon, a yurt, a cave's mouth, a wrecked house, a burned cottage and a shepherd's hut. Each takes the spot's kind and biome into account, and the spot's loot is unchanged.

**Measured** (`888 tents18`):
- every design appears in the census of five 30 km squares (some 113,000 spots);
- at four camps and a guarded cache, the same things with and without the designs, each pile within 6 cm of where its design's numbers put it, the cache's guards off its walls;
- every design laid on a slope and turned: covered where it says, its pile on the ground and taken by F (walked to in 18 of 22: the framed tent, marquee, pavilion and wrecked house were reached within 1.6 to 2.2 m, not walked onto);
- the frame rate the same with the largest design as with the old tent.

**Not checked:** the designs were pictured at one spot, not in their own biomes.

## 7. The giants

**What was built:**
- **Where:** in about one region cell in thirteen a giant walks a round of its own.
- **Hostile:** thirteen hostile kinds of the map made bigger, to 5–8 m.
- **Peaceful:** the War Elephant (35 % of giants). It notices no one, and her aim and her allies pass it by until it's struck.
- **Strength:** between the strongest kind laid at the area's tier (as a lair lays it) and the weakest at the next.
- **What stays:** slain, it stays dead for the game. It is marked on her map, and its steps shake her view.
- **Her reach:** her blows, aim and abilities now reach a big monster by its whole height and its body's width, and its blows reach her the same way.

**Measured** (`888 giants18`, `giants18p`):
- the census: 8 giants in 131 cells;
- three hostile kinds laid on a 16-degree slope:
  - their heights 5.5–6.8 m, their feet 6–7 cm over the ground;
  - their strength factors between the tier's strongest and the next tier's weakest, spawned at the same place (in hit points the giant's 81 stood a point over the next tier's weakest, 80; its blow, 18, between 14 and 20);
  - struck by her blade and the Mage's bolt;
  - each hunts her and hurts her, its steps shaking her view;
- a giant of the world laid, seen, slain, and not laid again;
- the elephant grazes beside her, leaving her hit points as they were, her aim passes it by, and struck, it fights back.

**Not done:**
- **The towered elephant:** it never fought back when struck, so it was taken out.
- **The Rock's height:** it stands 5.5 m against its 8 m target in its idle.
- **Their feet:** a giant's feet slide at its pace.
- **Area spells:** a spell or burst aimed elsewhere still turns a peaceful giant.
- **Rounds:** they are not kept out of villages.
- **Other maps:** `910`, `935` and `945 level` were not run, so the elephant's kind is on brokenspire only (TODO).

## 8. The Shipping package

Built from `main` after PR #152 (111e8b7): `869` first (four materials newly flagged for instanced meshes, from the stands' and gates' packs), then `package_mistward.ps1 -Test -Out builds\list18final`.

- **The cook:** 0 errors, 111 warnings; the Shipping game 30.7 GB in 95 files.
- **Its runs:** all 23 passed, with no crash reports:
  - the menu, Brokenspire, the castle and the six dungeons (`catacombs`, `war_engine`, `sewers`, `kethrys_spire`, `heaven_fortress`, `caves`), the fortress's open alien tiers;
  - the five wild cities, the skyscraper, Closed Structures' store, the horse, a village and the cave under a tower;
  - the window's size and scaling, and the game's own console;
  - the wilds' long run: out of Brokenspire's gate by its lever (which gate design was laid the run did not record), the journey to Vel Morrath, a save and a load (0.0 m from where she saved), then 20 minutes' walk (3.9 km) at 62 to 89 frames a second, its memory in use 6.1 GB at the start and 5.9 GB at the end.
- **Peak memory:** 3.0 GB in the menu, 5.8 to 7.1 GB in every other run.

**Not checked in the package:** the runs visit the towns and wilds, but none stands at a giant, a tent design or a market's stands; those were measured in the editor's play (sections 4, 6 and 7).

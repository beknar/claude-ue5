# The list of 2026-12-28: plan (`docs/improvements34.txt`)

Eighteen PRs (PR 10b added by the user on 2026-12-28): the cities' faults, the frame rates of Kethrys Spire and Heaven, Heaven's cars, lava that burns, the headless runs of the castle, the bunker dungeons, the
dinosaur steppes made lush with about 130 kinds of animal, the package. This file is the resume point: each PR's section says its state.

- **Work:** a PR a piece, reviewed and merged by itself; one editor at a time, in the main tree. Blender, picture and server work goes beside the C++.
- **Code:** C++ `RD/RDList34<letter>.cpp` (the runs `RD/RDRunSim.cpp`); stage `987_improvements34.py <part>`; Blender `pipeline/blender_numpy/*34.py`; data in `SourceArt/list34/`
  (its FBX, pictures and sounds ignored by git, as list 33's).
- **Tests:** steps ending in `34` of `868`, `884` and `888`, each naming its false conditions in `failed`. Each feature has a switch `rd.<Name>34` whose 0 is the game before it, and
  its test is seen failing with the switch at 0.

## How the list is read

- **"In every town square, grey discs":** every city's, and Heaven's. The disc is list 24's puddle.
- **"Slowed by 15 %":** a fault only inside a town's walls. Out on the peaks and the ice the thin air stays.
- **"Remediate it for all cases":** everything the code puts on top of a piece of furniture, in every city, the towers, the villages and the dungeons; not the bank alone.
- **"Scale the riders dynamically":** the car is its real size and the body in it is made to fit the seat and the roof, each by its own height.
- **"As many different car bodies as possible":** every civilian body that can stand in a modern city. Military vehicles go to the bunkers, wrecks stay wrecks.
- **"The lava should do some damage":** river, pool and gully the same, on foot. On the horse too: the horse is not immune to lava, and she would otherwise ride over it unhurt.
- **"The same level of the surrounding biome, plus one more":** the land's tier T, and T + 1 behind the tier's door (at most 30).
- **"About 10x more":** 13 kinds today, about 130 after it. One hundred and thirty models by hand is not possible; they are made as families whose proportions, crests, horns, plates and
  coats are data, each with its own mesh, coat and clips. Flyers, water birds and small animals come beside them.
- **"All of the Broken Spire dungeon":** `mistward_castle`, Brokenspire's dungeon, tiers 1 to 5 and Aurorim, with all six heroes.
- **"The 6 Linux servers":** five of the six can run the game. The sixth (the storage one) has a processor without SSE4.2, which this engine needs. It keeps the archive.

## What the code does now

1. **The discs:** `RDList24j.cpp:587-632` lays up to eight `Town.Clutter24.Puddle` a square: a 24-sided cylinder 4 mm thick in one flat colour.
2. **The thin air:** `RDWildScenery13.cpp:268-276` slows her wherever the ground's biome is the peaks or the ice. Kethrys stands on ice. `bInTown` is worked out ten lines later.
3. **The arch:** `mage31.py:772` cuts the bridge's block along an arch and lays a moulding whose inner face is on that same line: two brick faces in one plane, 2.3 m wide under the
   arch, each with a pattern of its own. Which one is drawn changes from frame to frame. A scan of the kits' meshes found the same fault, as large, in Vel Morrath's street arch, porch and bell tower,
   Kethrys' spires and Ashenreach's giant forges, and small in most of the 246 meshes.
4. **Ashenreach's foundry** is a pack's brick with bright mortar in its own material. At a distance a mortar line is thinner than a pixel and comes and goes.
5. **Things on furniture** are put at the top of the furniture's box. The bank's desk has a raised ledge for visitors, so the box's top is 40 cm over the work top.
6. **Heaven's cars** came life-size from their pack (4.2 to 5.7 m). List 21 grew them by up to 1.25 (`954`) and list 27 to 1.4 (`976`: 5.9 to 7.9 m long, 3 m wide), so that a seated driver fits. The driver does not fit
   because the Drive clip sits on a 45 cm chair, and the chair stands on the car's floor: the crown comes to 1.64 m in a car 1.45 m high. All cars come from one pack: five bodies and a bus.
7. **Lava** (`RDList29l.cpp:829-890`) burns in rivers and pools once the land's own share is over half, not in gullies, not mounted; the drawn lava of list 31 has another edge than the rule. Only a pool
   was ever tested.
8. **A bunker** is a scenery place of the wasteland: a mound with a steel door, three barrels, a note and three dead. The door opens nothing.
9. **Dinosaurs:** past 35 m a body's bones are posed at 20, 8 or 3 frames a second while it is moved every frame, so its feet drag and jump. A herd's steering and the animal's own
   wandering also both give it a way.
10. **The steppes** have 19 plants, under two tall ones a hectare against the jungle's 190; 13 kinds of dinosaur in 12 herds, a herd in every other cell of 420 m.
11. **Autoplay** (`RDMistward5.cpp:628-1105`) fights, opens doors and containers, drinks and eats when hurt, wears armour it finds, frees prisoners, summons and rolls. It wears no rings, shields or charms, crafts nothing, reads no
    scroll, uses no art or secondary ability, and shuts the crafting panel each tick. It can stand for ever before a room whose middle is blocked. The headless fights of 2026-12-28 play single fights, not a dungeon.
## PR 1: this plan (and the headless fights' last numbers in `docs/headless.md`)

## PR 2: four faults (C++ `RDList34a.cpp`; the four city kits and the villages exported and imported again)

- **Discs:** the puddles are drawn no more, in any square; their draws and their places are still made, so all else in the square stays where it is. List 26's flat puddle decals stay. `rd.Puddles34` (1: as before).
- **Thin air and mud:** not inside a town's walls (nor their words). Outside the gate the air is thin as before. `rd.TownAir34`.
- **The arch, and its like:** the kits' export (`kit31.lift`) finds every pair of faces of two parts that lie in one plane and overlap, and stands the smaller 6 mm out. `blender_numpy/coplanar34.py` scans the written meshes, before and
  after. All that share the export are written again: `984 holy,forge,mage,port` and `985 villages`, then `951 windows`, `957 doors`, `869`.
- **Lava:** the harm reads the drawn lava's own edge (`RDWildLavaEdgeAt31`, a road's bed left out as in the drawing): river, pool and gully. In it 8 to 13 % of her health a second, on its bank (2 m) 1.5 to 2.5 %, as now for pools; on the
  horse the same. The rule of 60 cm over the ground stays (a bridge, a jump), and so does the quiet walk of the package's memory run. The monsters keep off rivers and pools as now; gullies are not added for them, since that moves
  where kept monsters stand. `rd.LavaHurt34`.
- **Tests:** `884 discs34 -Light` (each city's square: no puddle; everything else where it was), `884 clutter24` and `clutter24h` changed to match; `884 thinair34 -Light` (Kethrys' square: slowness 0; out of its gate
  0.15); `884 arch34 -Light` (sixty still frames of the arch's underside: no patch changes; the old mesh does); `888 lava34 -Light` (stood in a river, a pool and a gully, ridden into one, and on a road across one if the
  world has it).
## PR 3: nothing floats on a desk (C++ `RDList34b.cpp`)

- **One helper**, `RestOn34(piece, its place, x, y)`: the height of the furniture's own faces under that point (a complex trace of the mesh once a mesh and point, kept). Every place that puts a
  thing on a piece asks it: the survey found 21 places (`RDList23f/g/h`, `RDList22d`, `RDList25f`, `RDTower24`, `RDSection`, `RDTownPlan`, `RDMage`, `RDForge`), and the wild houses' and the fortress'
  offices are gone through too. Where the thing would hang over the edge it moves in, and with no room it is left out.
- **The computer's tower** stands on the floor beside the desk, as the towers' offices have it.
- **The check that missed it** (`GetSupports30`: boxes, and only what stands on the ground's level) gets a sister that measures each thing's lowest face against the face under it.
- `rd.Rest34`. **Tests:** `884 rest34 -Light` over the six cities' every building with things on furniture and Heaven's towers, `888 rest34 -Light` the village houses, `868 rest34` the castle and the
  fortress: no gap over 3 cm, nothing sunk over 3 cm; pictures of the bank.

## PR 4: Ashenreach's brick (`987 foundry`)

- Copies of the foundry's materials: textures with plain mips, the normal's loss put into the roughness, the mortar brought toward the brick as it shrinks under a pixel, less shine. The other towers and works of the
  city are read by the same measure and take the same where they blink.
- **Measured** as list 30's shimmer: bursts of 60 still frames and a slow walk toward it, at 25, 45, 80 and 150 m, by day in the city's haze, before and after, in the game's own DLSS setting. `987 foundry_off`.
- **Test:** `884 brick34 -Light`.
- **As written (2026-12-29):** besides softer maps and less shine the wall is lit as its flat face from 25 to 60 m on (what each does alone was not measured). In the packaged game at the user's own place the light dots fell from 75 to 20 a frame, the bright ones from 28 to 8, at the same frame rate; near by the bricks look as before. The editor does not show the sparkle: `884 brick34` fails there with "the fault was not shown" and its street version reads no gain, so the packaged game is the only measure (once more in PR 17).

## PR 5: the frame rates of Kethrys Spire and Heaven (C++ `RDList34c.cpp`)

Measured first, in a Shipping and a Development package, because three causes were looked for in the code and only guesses came of it.

- **Kethrys' square (20 fps):** `-RDPerf` at 10, 12, 15 and 18 o'clock with the square's life running, the GPU's passes, and one thing taken away at a time: the performers, the director, the walkers, the dressing's lights,
  the moving set pieces (they are moved every frame within 90 m and redraw their shadows), list 31's looks.
- **On arriving (11 to 14 fps for the first seconds):** what is still being built and compiled as the cover lifts. The cover's rule of ten steady frames is not enough where the frames are steady and slow: it
  waits for the city's own work to end, with a limit.
- **Heaven after the Escape menu (12 fps):** five minutes in the menu with and without the recorder, every ten seconds the threads', the GPU's milliseconds, the video memory against its budget, the streaming pool, the effects alive. The
  fountains are looked at first: the picture shows far more water than they should throw, as if minutes of it came at once.
- **Aim:** the square within 10 % of what list 31 measured there; Heaven after ten minutes in the menu within 5 % of before it. A cause not found is said so.
- **Found (2026-12-29):** the graphics card's memory. In Kethrys Spire the game fills 9 to 10 GB of the card's 12, and 36 frames a second fell to 10 to 22 once another program held 3 GB of it; Windows then
  moves what the game has no room for into the computer's memory. No feature of the square, nor the menu left open for five minutes, nor three rounds of the cities cost it anything like that
  ([performance.md](performance.md#list-34-kethrys-spire-heaven-and-the-graphics-cards-memory-4k-dlss-ultra-performance-2026-12-29)).
- **Cured:** `rd.Vram34` (C++ `RDVram34.cpp`): once a second what Windows gives the game is read, and while it is over that the textures' pool shrinks until it fits (900 MB at the least), and grows back when there is
  room. `987 texsize`: 252 textures of the townsfolk held to 2048 pixels (some were 8192, 85 MB each). `rd.Cover34`: the loading cover waits until the frame time has stopped falling.
- **Changed in PR 17 (2026-12-31):** the guard saw no shortage where there was one. Seven of eight long games of the package fell to 10 to 25 frames in one city, with the guard on or off. It keeps 2400 MB free now (`rd.Vram34HeadMB`), out of
  textures nothing asks for: none of four games fell ([performance.md](performance.md#the-squares-in-long-games-and-the-room-kept-on-the-card-2026-12-31)).
- **Not proven:** that this is what the user saw. The numbers fit Kethrys' square (20.5 in the user's recording, 19 to 22 measured with the memory held); Heaven's 12 was not reached (42 with the memory held).
- **Tests:** the package's runs `pause` (Heaven before and after two minutes of the menu) and `vram34` (`rd.Vram34Less`: the card counted as 6 GB smaller for a while; 4 GB until PR 17). `884 pause34` and `kethrys_square` were left out: the editor
  holds its own memory, and a frame rate alone does not say whether the guard worked.

## PR 6: Heaven's cars their true size (`987 cars`, C++ `RDList34d.cpp`)

- **The car:** every body at its pack's own size again, checked against a table of real cars (`SourceArt/list34/cars34.json`). The 1.25 and the 1.4 go; the garages', the yard's and the lay-bys' copies too. `954` and `976` write the
  grown sizes, so the order is `908`, `954 heaven`, `976 cars,junk`, `987 cars`, `987 bodies`, `869`; `rd.Drivers27` then only chooses the leaned pose.
- **The seat:** a new Drive clip made for a car (`town_work_clips.py`: hips 20 to 25 cm over the floor, legs forward, back leaned, hands on the wheel), and one for passengers; the old one stays for the bus and the carts.
- **The riders:** seat, roof and steering wheel measured on each car's own faces, the driver on the wheel's side; each body scaled by itself so that its head is 5 cm under the roof and its hands reach the wheel, never over its own
  size. With the old pose it would be 0.61 to 0.73; the new one is meant to give 0.85 or more. What it gives is measured and said. Some cars carry a passenger.
- **What follows the size:** the lay-bys and bays (all five fit the small bay again), the gaps, the stop lines, the garages, the junk cars beside them (`RDHeaven19`, `RDHeaven23`, `RDList23g`, `RDList27e`).
- `rd.CarSize34`. **Tests:** `884 cars34 -Light` (each kind's length and width beside a 1.8 m figure, every rider's head, hands and feet inside), `drivers27` told that its cars are no longer grown, `cars21`, `cars27`,
  `heaven19_parking`, `heaven23_*` again.

## PR 7: more car bodies (`987 bodies`)

- **From five bodies to about thirty.** Here already (about 17): the abandoned cars' five (hatchback, pickup, station wagon, ambulance, post van), AmericanDrive's three, MERIDIAN's four and its school bus. From the library, copied
  into the ignored `Content` (about 14): a sedan, a hatchback, four SUVs and sedans, a sedan and an SUV with taxi, police and fire looks, a cargo van and a pickup, the South Asian set where it suits, scooters and motorcycles (their
  riders need a pose of their own: made if time allows, else parked).
- **Refused, each with its reason in `SourceArt/list34/bodies34.json`:** wrecks, period cars, toys, hover cars, snow vehicles. Each candidate is pictured alone first: "abandoned" may be rust.
- **The numbers 1 to 6 written into the code** (six places) become a table. A body says its size, its front, its paint slot, its seats, its kind.
- **Spread:** each kind of street has its share (taxis and buses on the main ones, vans by the shops, sports cars by the towers); no two alike side by side.
- **Cost:** 3 to 87 thousand triangles: Nanite, or levels of detail where a body has none; the streets' frame rate against before.
- **Test:** `884 bodies34 -Light`: the bodies seen in one city counted, each on its wheels, facing its way.

## PR 8: dinosaurs that walk evenly (C++ `RDList34e.cpp`)

- **Measured first** by a recorder of each animal's place, turn, foot, clip and pose at every frame at 20, 40 and 100 m, with the far poses on and off.
- **The pose keeps up:** out to the distance where a foot's step is smaller than two pixels, the bones are posed every frame (the nearest eight) or posed between two poses (the engine's interpolation), never held. Past it the
  body is moved at its pose's own pace, so a foot and its body step together.
- **One hand on the reins:** a herd member takes its way from the herd or from itself, not from both; its turn has a rate; walk and stand change over with a margin and a fade.
- `rd.Gait34`. **Tests:** `888 gait34 -Light`: planted feet slip under 6 cm a step, no turn over its rate, no clip begun again within half a second; the frame rate no worse than 5 %.
- **As written (2026-12-28):** four causes. The far poses (20, 8 or 3 a second under a body moved every frame): a walking body takes one every frame to 90 m, 30 a second to 200 m. The walk's one threshold: 25 cm/s to begin, 10 to end. The
  herd's steering, a new way five times a second at full walk: the herd's own pace. And the input a far body's last thought gave, repeated from the engine's "last input", zero by then: kept on the body (`Repeat34`). A fifth fault beside them:
  a herd met at its water had lost every member whose place lay in it for good; they come closer in now, or later. The test counts the bodies on the screen alone (behind her the engine poses none).

## PR 9: a whole dungeon played with nothing drawn (C++ `RD/RDRunSim.cpp`, `pipeline/headless/run_jobs.py`)

- `-RDRun=<json> -RDRunOut=<file>`: a hero, a seed, a difficulty; the castle from its first room to Aurorim in fixed steps, as the fights are. One process a run. **First of all one hero's first tier is timed on a server;** the caps below and
  the number of seeds follow from it.
- **The pilot** stands over autoplay and gives it its goals: rooms by nearness, monsters, chests; it wears the best ring, shield and charm, uses scrolls, slashes, her arts and secondary abilities by simple rules a player would
  follow, mends her gear, opens the tiers' doors, and fetches the pile she drops when she dies (the game's own setting). Crafting is a state of its own: at a station autoplay is held, the panel opened, worked and shut, the clock let go. A goal
  not reached in its time is set aside and tried again later; a pilot that has not moved for a minute is put on the nearest free tile and **that is counted and reported**.
- **What it writes,** a line a thing: start, each room, each fight (blows, damage by type, lost health), each item, each craft, each feature used, each death, each rescue, each tier's time, the end. Features the game has and the run never met are listed at the end.
- **Everything tied to the wall's clock or to chance** follows the run: the session's seed, a section built whole in one step (not in 6 ms slices), an art's slow motion, the time-outs, the monsters' ids for elites and critical hits
  (`NextSimId`, set before the first section), the two places that draw from the engine's global stream.
- **An end for every run:** after 40 deaths in a tier, or past a tier's cap of game time, or past the run's cap of the wall's, it ends as "not reached", with which of the three.
- **Tests:** two runs of one seed on this machine, and where they first part, if they do; this machine against a server by means and spread, not by lines (single fights already part there: 115 of 180 alike); `868 autoplay` as before;
  one hero's first tier drawn, to see the pilot play.
- **As written (2026-12-29):** the pilot, its live map on a dashboard and the runs' own faults were done in five rounds on the servers. The runs also found faults of the game that hold a player: a wall's collision 5 m too long over the
  doorways, a vault with no way out from inside, an armory's weapons laid behind its wall, desks in doorways, a crusher's landed block on the paths, paths through locked vaults (`rd.WayOut34`, `987 walls`, `868 wayout34`). Dungeons of tier 4
  on have about a thousand rooms a tier: a whole run takes many hours on a server, so the caps were raised.
## PR 10: crafting and every feature, then the servers' run (`run_jobs.py`, `docs/dungeon_runs.md`)

- **`craft`:** for each hero every recipe of the game, tried through the crafting panel's own lines, two ways. **All granted** (parts, the recipe learned, its item looted, the tiers open, the station in reach): may she ever make it, does it
  come out, is it of use to her (can she wear, wield, drink or read it). **As found:** what each run could make at each tier. A table of hero by craft and tier, the counts compared, each gap named. The castle's anvil room has the
  alchemist's and the librarian's tables, so scrolls are tried there.
- **`feature`:** pairs of fights with one thing changed, on the headless fights' own list, which gets fields and a rule of use for what it lacks today (arts, secondary abilities, charms, scrolls, runes, wards, socket stones, block): each
  weapon, spell, ability, art, ring, charm, scroll, potion, slash, summon against the plain kit, against packs of eight (packs of three were always won), by time and health lost with their spread and the number of repeats. "Never used" is kept
  apart from "used, no effect".
- **`run`:** six heroes, three seeds each or more, on five servers.
- **Aurorim:** in list 5's balance no hero beat him with his full band. The runs meet him as he is; beside that, he is tried with fewer of his band, so the report can say how far off each hero is. The
  balance is not changed by this list: it was asked to be tested. The report ends with what I would change.
- **`docs/dungeon_runs.md`:** the answers one by one: who reaches tier 5 and beats him, the heroes' strength against each other, whether each can craft what she should, whether their crafts are
  equal, what every feature is worth, what was never met, how far the pilot itself is to blame.
- **Every recipe's parts and where they come from:** a table from the game's own data, no run needed; it says what the castle alone cannot give (see PR 10b).

## PR 10b: gathering in the wilds, played with nothing drawn (added by the user on 2026-12-28; C++ `RD/RDRunWild.cpp`, `run_jobs.py mode=wild`)

**Begun only once the dungeon runs work:** heroes go from the first room to tier 5 without being held anywhere, and PR 10's table stands. Before PR 17's package; the bunkers and the steppes do not wait for it.

- **Why:** the castle's runs find only what the castle gives, and `mode=craft` is given every part by hand. The ward potions', runes' and glyphs' herbs, essences and recipes come from the wilds alone, the regions' herbs, meat and eggs too.
- **First, without a run: every recipe's parts and where each comes from** (PR 10, from the game's own data: castle, caves, wilds by biome, farms, towns, which heroes may make it and use it). A part that comes from nowhere is a fault. This table is the runs' list of what to look for.
- **The pilot out of doors** (`mode=wild`): a hero, a seed, a tier's land and a time of game. It goes to the nearest places the world itself lists (herb patches, veins, wood, caches, structures, farms, animals), gathers, opens the chests, breaks or picks a lock
  as her class may, fights what comes, sleeps or eats by simple rules, and goes to a town's stations to craft. It walks the drawn ground round water, lava and steep slopes; a place not reached in its time is given up and counted, as in the dungeon.
- **The map may be used to travel** between regions as a player may; every other way is walked, or the time a thing costs means nothing.
- **What it writes:** each thing gathered, where and at what minute; each recipe found; what she could make by then and what she made; what no run found.
- **The servers' game** gets `brokenspire` in its package (it holds only the castle now). To be measured first: its size against the servers' free disk, the memory of one run (the castle's is about 3 GB) and how much faster than the clock it plays, with the land made
  but not drawn. If a run does not fit a server's place, it has the server to itself or plays on this machine.
- **Runs:** six heroes, land of tiers 1 to 5 first (the castle's own), then one region of each climate; three seeds.
- **Answers, in `docs/dungeon_runs.md`:** can each class find what her own crafts and her gear need, in how long, and does any class gain or lose by the wilds.
- **Tests:** one hero's first hour on this machine beside the same hour drawn; two runs of a seed; the table's parts against what the runs found.
- **As written (2026-12-29; checked by the compiler for types only, not built or run):** `RDRunWild.cpp` are methods of the dungeon's pilot class, which shares its fights, deaths, potions, gear and crafting. She is put in the land asked for at the start, then walks by A* over the world's own ground.
  She takes what the world lists and the game lays near her, and makes recipes at the wilds' tables and, by the map, at a town's stations half way and at the end. Another place of the land by the map comes when nothing is left or ten minutes gave nothing.
  Left out: caves, the structures' levers, climbs and wards, trade, riding, swimming, and locks where someone would notice (`steal=1` takes them). She does not sleep. A run's continent comes from its seed. No property was added, so the servers' program can be built without a new cook once a package holds `brokenspire`. How to ask for it: `docs/headless.md`, "Gathering in the wilds".
- **As built (2026-12-30):** the package with `mistward_castle`, `brokenspire` and `bunkers` is 36 GB in one file and plays on all five servers. First round, one seed: 60 runs of half an hour, six heroes in the land of tiers 1 to 5 and in five regions, none failed ([dungeon_runs.md](dungeon_runs.md#gathering-in-the-wilds)): every class finds alike, 52 of the 87 parts were found.
  Rounds 2 and 3 with the steppes, the wasteland and the mountains (174 runs, none failed) ended on 2026-12-31: 62 of the 87 parts found over all. An hour a run became half an hour (6 to 24 minutes of a server each). Not done: the drawn hour beside it, two runs of one seed.
- **With it:** the bunkers' fights ([bunkers](levels/bunkers.md#its-fights): 2,448; `fight_jobs.py bunkers`, `gear=quality`), what the bosses teach the heroes (`trial` groups `summon`, `earned`), the servers' tools (a program alone, the room asked for first, the length of a command line), the status page's map of the wilds, and
  [the lessons of all the simulations](combat_simulation_lessons.md).

## PR 11: the bunker dungeons (`988_bunkers34.py`, level `bunkers`; C++ `RDBunker34.cpp`)

- **The way in:** four to six guards stand at the bunker's door (raiders in the wasteland; soldiers and drones at the richer ones) and stay dead, under a range of keys of their own in the kept kills. While one lives the door says how many are
  left. Then F goes down; the old knock that called three dead goes.
- **The level:** one level for all of them, a Save As copy of the castle: its key, tier and land from the door she came by, in fields of their own beside the caves'. **Two tiers:** the caves' rule gives one, so the bunkers' cap is T + 1 and the
  level is two rings; the second opens by the castle's own rule (half the rooms, monsters and chests) and its door; monsters and loot are chosen for each tier. At T = 30 both are 30. No arena, key chain, prisoners or final boss: each
  switched off by name. Its state is kept as every dungeon's (list 22). `988` runs again after any stage that writes the castle's monsters, items or heroes.
- **The look:** the theme `Bunker`: concrete halls, blast doors, pipes and cable trays, bunk rooms, a mess, a generator hall, a control room, stores, a clinic, an armoury, labs with things in tanks; rust, water on the floor, lamps that fail. The pieces from
  the Cold War bunker, the Bunker Kit and the packs already here, chosen by picture. The second tier is deeper and stranger: the alien rooms.
- **On the maps:** the bunkers are marked already; one she has cleared is marked so. `rd.GoToPoi bunker` as now, `rd.GoToBunker` puts her inside.
- **Every list of maps** a stage or the package goes by takes `bunkers`: the survey found twelve.
- `rd.Bunkers34`. **Tests:** `888 bunkerdoor34 -Light` (guards, the door shut and open, in and out where she came from), `868 bunker34 -lv bunkers` (two tiers of the right number at three depths, every room reached,
  nothing of the castle left, no gap in the walls, saved and loaded), the package's run `bunker`.
- **As built (2026-12-30):** as planned, and measured in [bunkers](levels/bunkers.md#measured). The code of PRs 12 to 14 came with it (one interlocking piece); their stages, data on the maps and tests follow in their own PRs. Found on the way: in every dungeon a hearth, altar, forge or dais
  laid on a lane could shut a room off (60 of the castle's 2,205 rooms in 45 sets had no path); it stands along its wall now (`CutsRoom34`, `868 ways34`). The package's run `bunker` waits for PR 17's cook.

## PR 12: who lives in the bunkers (Blender `bunkerfoes34.py`; `988 foes`)

- **From what is here:** list 32's mutants, dead and raiders; the fortress' troopers, medics, drones, mechs and aliens, by tier: the first tier mostly the lost, the second soldiers and aliens.
- **New, in Blender,** because the mutants are four bodies seen all over the wasteland: eight kinds, rigged and animated by code as `mutants32.py`'s: a gas-masked dweller with a pipe, a dweller with a nail gun, a warden in
  plate with a riot shield, a chained brute, a blind crawler of the vents, a spore carrier that bursts, a sentry gun on a tripod, a spider drone. Each a close or a far attack of its own, a boss made of one of them for each tier.
- **Strength** by `910`'s rule for the tier, types and resistances by list 29's.
- **Tests:** `868 bunkerfoes34 -lv bunkers`: each seen, walks, strikes, shoots, dies, its clips on its feet; the headless fights against each at three tiers.

## PR 13: the bunkers' treasure and her guns (`988 loot`; C++ `RDGuns34.cpp`)

- **Rusted blades** by tier: machete, saw-blade axe, rebar club, pipe wrench, spiked bat, and new ones (a fire axe, a trench spike, a bolt-cutter glaive, a road-sign shield).
- **Rusted guns she can use:** bolt pistol, sawn-off, pipe rifle, scoped rifle, nail gun, flame thrower. The shot itself goes the crossbow's way; the magazine, the reload, the shells, the spread and the flame are new. By the game's own rule of who
  wields ranged weapons they are the Warrior's, the Warlock's and the Rogue's, each with a pose and hold of hers; pierce damage at the tier's strength, their noise heard. Shells are found and made at the anvil: a gun with none is a club.
- **Bunker things:** gas masks (against gas and spores), dog tags, ration tins, pre-war coins, stimulants, circuit boards, fuel cells, blueprints for the anvil, plate from riot gear, a set of six named pieces. Pictures as the
  other items'. The Mage, the Summoner and the Martial Artist, who hold no gun, get finds of their own: a cracked reactor focus, a drone's control box, shock wraps.
- **Out of every other dungeon's draw.** `rd.Guns34`. **Tests:** `868 guns34` (each hero, each gun: held right, its shots where she aims, the reload, the damage), `868 bunkerloot34 -lv bunkers`.
- **As built (2026-12-30):** as planned; both tests pass ([bunkers](levels/bunkers.md#measured)). Added on the way: each hero's hold of a gun turned onto her aim (it lay 7 to 30 degrees off), the start room's own list (the castle's armours stood
  there), the noise told before the flame. The rooms' names on the maps are a bunker's. The allies' damage is counted in the headless runs (PR 10b's, in the same build).

## PR 14: vehicles in the bunkers (C++ `RDBunkerCar34.cpp`; `988 vehicles`)

- **The vehicle hall:** a room kind of its own, 30 x 30 m (the largest room the planner's blocks hold), its ceiling raised, with pillars and low walls for cover on a flat floor, a gate, and one in every bunker's second tier.
- **What drives in it:** list 32's buggy and war rig, and three from the military packs made hostile: an armoured car, a tank that turns its turret, a truck with a gun on its bed. List 32's cars read the wilds' ground and are made for open land
  (16 m/s, rings of 19 m): here the ground is traced, and the speeds, distances and turns are the hall's own, as data. They ram, shoot, and keep to the hall; each has weak places (wheels, engine, driver) and burns out when done.
- **Tests:** `868 bunkercars34 -lv bunkers`: each fought by each hero's kit, none leaves the hall or drives through a pillar, she can always get out of the way.
- **As built (2026-12-30), with PR 12 in one pull request:** as planned; `868 bunkercars34`, `bunkerfoes34` and `888 junkcars32` pass ([bunkers](levels/bunkers.md#measured)). The tests found: her blows never counted for a vehicle's weak place (what the camera looks at decides now), and the tank drawn at half its
  size. The fights of the farm against each kind come with PR 10b.

## PR 15: the lush steppes (Blender `plants34.py`; `987 steppes`; C++ `RDList34h.cpp`)

- **Read off the four pictures:** groves and gallery woods of araucaria, redwood and ginkgo, tree ferns and cycads under them, a floor of ferns and horsetails, red spikes and white flowers, mossy logs, hanging moss; lakes with
  reeds and lilies on every other view; mist, falls off the cliffs.
- **Plants:** from 19 entries to about 60: list 32's eighteen more often, the jungle's that fit (palms, big leaves, lotus, mossed rock), the packs' reeds, lilies and cattails, about fifteen new ones.
- **Water without moving the world:** where the world puts its places it asks for water, so a pool put into its sample would move places and what a save remembers of them. The pools are a layer of their own that the placing never sees: the
  steppes' hollows filled to a level that does not run over, only where no place, road or farm is, worked out once a cell. Every reader that must see them is told: the drawn water, the wading and swimming floor, the plants, the herds'
  drinking, the monsters' and the horse's ground. The probe counts the hollows first; if they are too few, the report says how much water the steppes got.
- **Kept open enough** for herds to be seen: woods along water and in hollows, meadows between.
- **Cost:** the steppes run at 43 fps at 4K with the user's settings. The GPU's passes are read first. Not under 35 at any measured place, or it is thinned until it is.
- `rd.Steppes34`. **Tests:** `888 steppes34 -Light` (plants a hectare by kind, water in view from 20 random places, nothing hanging or drowned, pictures beside the four), the frame rate at list 32's places.
- **As written (2026-12-30):** C++ `RDList34h.cpp`, `987 steppes`, 52 entries more (71 in all, 47 meshes, twenty-one of them new). The pools are the late layer: 927 pools and 48 lakes in 97.8 km2 of steppes, 4.69 % of it water, water within 150 m of
  69.3 % of it (`RDWildProbe -Pools34`: 0 run over, 0 on a road or a place); a chunk of another land costs the same with and without them (107.5 against 106.9 ms). The frame rate at 4K with the user's settings, the uncooked game off screen: the wood 38.7 fps (44.3 with `rd.Steppes34 0`), the lake 38.5 and 36.6, list 32's place 40.3 and 40.4 (43.6 before the list), the wood's and one of the lake's read before the new palm. A first run at list 32's place read 10.6, single frames over a second: the uncooked game loading that place's things for the first time (37 ms a frame in the town's tick against 0.2 in the two runs after it). PR 17 reads them again in the package.
  Two of a pack's plants were flat grey (their materials pointed nowhere) and gave way to our own, as did two packs' palms (567 and 1,139 triangles: a bare black pole beside the lake at 4K); the pack's light shafts were hard white bars and have a material of their own.

## PR 16: a hundred and thirty kinds of animal (Blender `dino34.py`; `987 dinos`; C++ `RDList34g.cpp`)

- **Families,** each a body plan with numbers for its proportions: long-necks, horned, plated, armoured, duckbills, bone-heads, bird-mimics, egg-thieves, scythe-claws, raptors, great hunters, sail-backs, small runners. About 117
  real genera in `SourceArt/list34/dinos34.json` with their real length, build, crest, horns, plates, sail, feathers, coat and habits.
- **Each has** its own mesh (6 to 15 thousand triangles with levels of detail), coat (1024) and clips made for its own legs by `dino32`'s gaits, so its feet stand; a contact sheet of all is looked at, family by family.
- **Beside them:** eight flyers, four water birds, crocodiles, turtles, lizards, dragonflies.
- **Memory:** today every kind of a level is loaded with it. The new kinds are a table of their own whose meshes and clips are loaded as their herd is about to be laid and let go after; the caves and bunkers, which copy the level's
  monsters, do not take them. This is built before the models, and what a kind costs sets their textures.
- **Found more often:** about three times the herds, some mixed, some by the water, hunters after them. Today's herds keep their draw (a new kind in it would turn a saved herd into another animal); the new ones come from a second grid and
  stream with a range of keys of their own. The cap of 24 bodies is raised as far as the frame rate allows, the far ones cheaper.
- `rd.Dinos34`. **Tests:** `888 dinos34 -Light` in batches (each kind stands, walks, runs, strikes or flees, dies; feet and heads where they belong), `888 herds34 -Light` (a 3 km walk: herds met, kinds met, against
  before), the frame rate.

- **As written (2026-12-29):** 138 kinds (117 of them ground animals, the rest flyers, water birds, reptiles and dragonflies), 151 with list 32's thirteen, in 24 companies laid from a second grid of 250 m cells, eight in ten of them filled where the land suits. On the test's 3 km walk
  8 herds of 9 kinds were met against 1 of 2 with `rd.Dinos34 0`, the median frame 21.3 ms against 21.1 (the editor's; before PR 15's pools). Found on the way: a long body laid level on a slope hung at one end (`rd.Lean34`, the living one's slope asked at its feet); an animal held up in the open lurched
  (it rests now); and the engine's "InverseFast ... non-invertible" lines and the now and then stop in `LumenMeshCards.cpp`, open since 2026-11-29: the wilds' plant groups were registered empty and filled in parts (`rd.PlantsFull34`: registered when full; `888 matrix34` 12 lines to 0 over three far places).
  Its tests: `888 dinos34,herds34,lean34,matrix34`. Not run: `dinos34=all`.

## PR 17: the package and the report

`869`, the full cook, `package_mistward.ps1 -Test` into `builds\list34` (Shipping) with the new runs `bunker`, `pause`, `vram34` (the three others first named here are not made: `kethrys`, `lavabank` and `steppes` stand her on the same ground); frame rates against list 33's;
`docs/improvements34_report.md`, `docs/capabilities.md`, the game guide, CLAUDE.md, `TODO.md`, the level documents.

- **As built (2026-12-31):** as planned; the results are in the [report](improvements34_report.md). Two faults of the package were found by its own runs and mended in its program, without a new cook:
  - **A city at 10 to 25 frames a second in a long game** (7 games of 8 that went through six cities, never in a fresh one): the graphics card nearly full as one city went and the next came. Room is kept on it now (`rd.Vram34HeadMB`): 0 of 4.
  - **A crash as a level opened** (one run of 46): the engine frees a texture's data while its streaming thread may still be reading it. The thread is waited for before another level opens (`rd.LoadWait34`). Read off the crash's stack and the engine's source; three repeats without the cure passed as well, so it is reasoned, not shown.

## The order, and what goes side by side

The C++ is built, and a package made, only while the editor is shut, and a package's frame rates want the machine to itself. So the work goes in turns:

| Turn | The editor | Shut: builds and packages | Beside either |
|---|---|---|---|
| 1 | 2, 3, 4 | their C++ | 9's code in a worktree of its own; 16's families in Blender |
| 2 | | 5's measures; 9's Linux package, one tier timed | 12's bodies in Blender |
| 3 | 5's cure, 6, 7, 8 | their C++ | 9's runs on the servers; 10's code |
| 4 | 11, 12, 13, 14 | their C++; 10's Linux package | 10's runs on the servers; 15's plants, 16's coats and clips |
| 5 | 15, 16 | their C++ | 10's report |
| 6 | | 17 | |

The runs come early on purpose: they need none of the rest, and hours of the servers. The wilds' runs (PR 10b) come after them, and only once they work. They play the castle as it is on `main` the day they start, and the report names the commit.

## Rules kept

- `987` and `988` are the next free numbers. **After a stage that writes:** monsters: `979 types,resist`, `910`, `905`, `918 cantrip,spells3,slashes3,casts3`, `935`, `945 level`, `988 level`; items, weapons or spells: `910`, `905`, `918` as before,
  `945 items`, `979 types` last; the steppes' plants: `977 wind,blend`, `981 sway`, `983 plants`, `944 nanite_wild`, `927 collide fix`. Each then `869`.
- `SourceArt/list34/` holds only what is small and ours; the packs stay in `Content`, the library is only read.
- The upscaler's setting is left as it is; `obj gc` before each new piece of editor work; no desktop screenshots.
- On the servers only the runs' own folder is touched, one job at a time each.
- What was not checked is said so.

## The review (2026-12-28)

An agent read the plan against the code; what it found was looked up again before it was taken.

- **Would have broken something:** the steppes' water in the world's sample (places move, a save's kills with them); new kinds in today's herd draw; 130 kinds loaded with the level; a 45 m hall, ramps and list 32's cars as they are in a
  room; one tier where two were asked. Each is written anew above.
- **Would not have worked:** a server's run alike line by line with this machine's; crafting while autoplay shuts the panel; parts alone granted for a recipe; features the fights cannot use; runs with no end but deaths.
- **Wrong about the code:** what autoplay does; scrolls in the castle (its anvil room has the table).
- **PR 2:** a road across lava; a town's walls and not its loaded land; Vel Morrath's bridge; Heaven's own test of the puddles. The scan went further: all five kits, not two bridges.
- **Left out by choice:** monsters kept off gullies (it moves kept monsters); the horse shying at lava (it flinches as at any blow); guns for the three heroes who hold no ranged weapon.
- **Order:** the C++ and the packages have turns of their own; the runs' code has a worktree.

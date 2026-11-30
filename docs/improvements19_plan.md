# The two modes compared: the plan (the user's of 2026-11-29)

> "re-test open versus closed modes in all the major cities and in the portions of the wilds that have structures that players can enter
> ... compare the performance for Immersive vs Closed ... break up these changes into appropriate pieces, formulate a plan to implement it
> ... create a PR for reasonably sized portion of the plan and execute each PR in order ... once the PR is merged, build the shipping binary."

Immersive Interiors and Closed Structures are described in `docs/game-modes.md`. Closed's inside became a space of its own in PR #156. This plan was reviewed by an agent that did not write it; its points are taken in (the review's own words are not kept here).

## What the first comparison found (`884 modes30`, `888 modes30w`, records `test_m30a`, `test_m30b`)

Each city was built on one seed in both modes, Immersive first: the counts, the frame rate in its square, then a home and the temple, 2 m inside the door facing in. The wilds: a village house (Windholt) and a farmstead's farmhouse (Odric's Croft). All at the editor's 1280 x 720 play window.

| City | Square fps, Immersive / Closed | Home fps, Immersive / Closed | Temple fps, Immersive / Closed |
|---|---|---|---|
| Brokenspire | 0.6 (warm-up) / 28.1 | 14.8 / 30.5 | 21.4 / 31.2 |
| Vel Morrath | 26.0 / 23.3 | 29.8 / 28.8 | 29.5 / 30.9 |
| Ashenreach | 25.1 / 25.1 | 30.4 / 27.8 | 25.8 / 29.9 |
| Graymourne | 5.0 / 4.6 | 5.7 / 33.7 | 29.5 / 36.6 |
| Kethrys Spire | 21.9 / 9.5 | 26.4 / 28.1 | 27.6 / 29.8 |
| Heaven | 12.6 / 6.4 | 10.5 / 21.8 | 9.4 / 24.8 |

**As designed:**
- **Every city is the same in both modes:** the same buildings, containers, beds and spots.
- **Closed draws nothing inside its enterable buildings:** 80 to 99 a city. Immersive draws 1,428 to 1,688 pieces there, and 7,772 in Heaven.
- **Every Closed visit entered by F and left by F.**

**Found:**
1. **The camera is pressed against her in a small closed room.** The level's shell copy stops the camera, while the see-through rule's grid (`SeeGridOf`, made per section from its instanced meshes) never sees the copy on the building level's actor. In a Vel Morrath home the screen was her back.
2. **A home with no one awake in it is dark in both modes,** black in Closed in Heaven. Its lights burn only while someone awake is inside (`TownBldLit`), and she does not count.
3. **Fog fills the rooms in both modes.** In Graymourne it is the port's fog. The fog weather (`SkyFog`) and the scenery's mist (`WildMistWant`) would fill any room the same way.
4. **The wilds' buildings are not their own space in Closed.**
   - Nothing outside is hidden for her inside.
   - A village house is the pack's one mesh, so its floor cannot be left out of the chunk as a town building's is.
5. **The readings are not yet measures.**
   - **One reading each:** the square frame rates were read once, and Immersive went first every time, so it took each session's warm-up (Brokenspire's square at 0.6).
   - **Readings that disagree with themselves:**
     - Ashenreach's square read identical numbers in both modes (25.1 fps, p95 46.6 ms), which looks stale.
     - The Windholt house read 119.5 fps 12 m outside its door.
     - Inside, 29.1 fps came with a p95 of 9.5 ms, and both cannot be true.
   - **Two different houses:** Windholt's record counted 4 pieces in one mode and 8 in the other.
6. **Why both steps reported "failed":**
   - **The cities:** the Vel Morrath home's door stood open when it was read (a resident), so she was not isolated.
   - **The wilds:**
     - the Immersive village house was never entered, so she stood on the grass;
     - the modes picked different houses.

**The modes also differ, more or less, in:**
- **Places that are never Closed:**
  - **In the cities:** the castle, the cathedral, the foundry, the sluice house, the spire, the research tower and Heaven's skyscrapers.
  - **In the wilds:** the Old Watchtower and lookout towers, the ruins and keeps, the tent designs (the wrecked house, the shepherd's hut), the cave mouths.
- **Buildings that are Closed:**
  - **In the cities:** the homes, the trades and the services. The keeper picked was the temple (index 0) in every city.
  - **In the wilds,** built by `FitWildHouse` and `WildKitBuilding`:
    - the village houses, in two designs, two of them with open dormers;
    - the lone houses, the abandoned village and the cabins, laid by sites;
    - the farmhouse, barn, shed, coop and granary.

## The BEFORE readings (piece 1: `884 modes30`, records `test_m30f` and `test_m30d`; `888 modes30w`)

Each city built on one seed three times, Immersive, Closed, Immersive again (the town built again each time, read once settled). Every frame rate is the median of three 4 s readings, at the editor's 1280 x 720 play window. The visits stand 2 m in from the door facing in, the door shut; in Closed entered by F and isolated (her view hidden from the outside).

| City | Square I / C / I | Street I / C / I | Home I / C / I | Temple I / C / I | Tavern I / C / I |
|---|---|---|---|---|---|
| Brokenspire | 7.0 / 8.8 / 7.8 | 15.7 / 14.8 / 15.1 | 23.4 / 28.0 / 29.6 | 27.7 / 27.5 / 27.3 | 16.1 / 27.1 / 22.2 |
| Vel Morrath | 26.9 / 26.3 / 26.9 | 28.6 / 22.5 / 26.4 | 18.6 / 28.8 / 26.3 | 20.7 / 28.3 / 23.7 | 12.9 / 24.3 / 19.6 |
| Ashenreach | 24.6 / **10.0** / 24.7 | 27.6 / 25.2 / 25.3 | 22.7 / 27.7 / 28.8 | 30.1 / 27.9 / 27.8 | 25.2 / 26.7 / 26.5 |
| Graymourne | 2.7 / 4.3 / 3.8 | 15.2 / 6.7 / 7.5 | 26.0 / 34.4 / 6.8 | 5.5 / 20.8 / 14.5 | 9.8 / 31.3 / 12.6 |
| Kethrys Spire | 9.5 / 7.6 / 9.3 | 12.2 / 19.9 / 24.7 | 22.7 / 31.1 / 26.8 | 28.6 / 29.0 / 27.1 | 22.7 / 24.6 / 22.7 |
| Heaven | 8.0 / 11.5 / 13.1 | 7.2 / 9.3 / 11.5 | 26.0 / 23.1 / 26.6 | 19.4 / 24.2 / 25.5 | 19.6 / 23.6 / 16.0 |

Heaven's upper storey (a home's first floor): 27.4 / 29.5 / 29.1.

**What they say:**
- **Inside, Closed reads above both of its Immersive readings in 12 of 18 visits, above at least one in 17** (Heaven's home, 23.1 against 26.0 and 26.6, below both); the gap is greatest where Immersive draws the most round her: Graymourne's tavern 31.3 against 9.8 and 12.6, Vel Morrath's tavern 24.3 against 12.9 and 19.6. Its p95 frame is steadier too (Vel Morrath's tavern 47.5 ms against 94.9 and 66.1).
- **Outside, the modes draw the same town but for the interiors**, and the squares and streets mostly read alike within the session's drift. **Ashenreach's square is the exception**: slower in Closed in both runs (10.0 against 24.6 and 24.7 here, 14.2 against 24.8 and 19.9 in `test_m30c`). Piece 5 finds its cause.
- **Graymourne's Immersive readings drift between the first and the third** (its home 26.0, then 6.8): the port's square is at 3 to 4 frames a second in both modes, and its readings move with it.
- **Every count the same in all three readings** (buildings, containers, spots, the never-closed halls' pieces; the record's "beds" is the spots' count again, not a count of beds); nothing of an enterable building drawn inside it in Closed (Immersive 1,405 to 1,820 pieces, Heaven 7,109).
**The wilds** (`888 modes30w`, record `test_m30h` in `SourceArt/wilderness`): each building laid three times (the chunks dropped and laid again each time), the same building each time (its place and size); outside 12 m before its door facing it, inside at its middle facing the door.

| Building | Outside I / C / I | Inside I / C / I | Its record (pieces) |
|---|---|---|---|
| Windholt, a village house | 7.9 / 10.3 / 8.2 | 34.0 / 34.5 / 33.6 | 8 |
| Redmere, a village house | 14.5 / 34.8 / 38.6 | 35.7 / 36.1 / 35.6 | 7 |
| Elsa's Holding, the farmhouse | 20.0 / 20.7 / 30.9 | 32.1 / 19.0 / 31.1 | 7 |
| Elsa's Holding, the barn | 32.6 / 34.2 / 29.9 | 33.1 / 32.2 / 33.3 | 3 |
| Elsa's Holding, the shed | 32.2 / 32.1 / 32.7 | 31.2 / 32.2 / 31.7 | 2 |
| Elsa's Holding, the granary | 32.6 / 33.1 / 32.8 | 18.6 / 32.9 / 33.3 | 1 |
| Ilse's Farm, the coop | 32.4 / 32.4 / 30.6 | 31.3 / 31.2 / 31.1 | 1 |

The never-closed places drew the same in both modes: the Old Watchtower 44 pieces, the Ruins of Hollowmere 70.

- **In the wilds the modes read alike** (Closed isolates nothing there yet: piece 3), most readings at the play window's 31 to 36. The single low readings (the farmhouse's Closed inside, the granary's first) are one of three each, not a mode's. Redmere's outside read 14 in Immersive in three readings of four over two runs (`test_m30e` too) against 35 to 38 in Closed: a lead for piece 5, not yet a measure.
- **Every Closed visit laid the building's level by F and let it go outside**; the cabin site's house is not a building either mode records (piece 3).
- **A resident can shut her out of isolation**: in `test_m30c` the tavern's door was opened again between the test's push and its reading. The reading shuts it and reads again (Brokenspire's home took three tries in `test_m30f`).

**How far these readings go** (PR #157's review):
- **They were taken before the step's review fixes**: `test_m30d` (Graymourne, Kethrys Spire, Heaven) before the isolation was read again after a resident reopened the door (all nine of its Closed visits were isolated at the first reading, so it would not have acted); none of the three records with the isolation read again after the frame rate, or the street's point checked to be open ground. Piece 5 therefore does not compare its AFTER against these records: every later piece has a switch (`rd.LitWhenIn`, `rd.ClearIndoors`, and pieces 3 and 4's), and piece 5 reads the reviewed steps with the pieces off and on in the same session.
- **What they leave out**: the never-closed walk-ins measured are the cities' halls (the castle, the cathedral, the foundry, the sluice house, the spire, the research tower, the skyscrapers) and in the wilds the Old Watchtower and one ruin. The lookouts, keeps, tent designs and cave mouths are laid by code that never reads the mode (only `BeginWildRoom17`'s buildings do), and are not measured. The two village houses are the two nearest villages', their designs not told apart.

## The AFTER readings (piece 5: `884 modes30`, records `test_a19a` and `test_a19b`; `888 modes30w`, `test_a19c`)

The same steps as the BEFORE readings, reviewed, with pieces 2 to 4 in (the rooms lit and clear, the wilds' buildings isolated). Immersive, Closed, Immersive again on one seed, each the median of three 4 s readings at the editor's 1280 x 720 play window.

| City | Square I / C / I | Street I / C / I | Home I / C / I | Temple I / C / I | Tavern I / C / I |
|---|---|---|---|---|---|
| Brokenspire | 8.9 / 9.8 / 27.8 | 18.7 / 17.9 / 30.4 | 27.5 / 33.7 / 29.7 | 29.7 / 33.0 / 32.4 | 25.6 / 31.0 / 24.2 |
| Vel Morrath | 24.8 / 28.3 / 9.4 | 29.8 / 29.2 / 12.7 | 23.7 / 29.8 / 30.8 | 32.2 / 32.3 / 29.6 | 10.7 / 29.5 / 29.3 |
| Ashenreach | 26.4 / 27.9 / 27.2 | 20.0 / 21.4 / 27.9 | 28.7 / 30.7 / 27.4 | 29.0 / 30.7 / 29.2 | 29.2 / 29.7 / 16.1 |
| Graymourne | 4.6 / 6.2 / 7.8 | 4.4 / 8.0 / 16.8 | 29.1 / 37.2 / 21.9 | 20.6 / 36.3 / 29.6 | 11.9 / 35.1 / 12.5 |
| Kethrys Spire | 13.2 / 22.0 / 13.7 | 18.8 / 13.0 / 13.0 | 29.4 / 30.0 / 17.5 | 14.3 / 30.2 / 23.9 | 19.6 / 29.9 / 14.0 |
| Heaven | 25.3 / 24.3 / 5.2 | 27.0 / 26.2 / 6.2 | 26.4 / 27.7 / 8.5 | 28.0 / 26.8 / 18.4 | 26.7 / 26.6 / 9.5 |

Heaven's upper storey: 23.8 / 27.8 / 15.9. Every Closed visit entered by F and isolated at its first reading (525 to 786 actors and 712 to 1,806 components hidden for her, the shell's copy shown); nothing of an enterable building drawn inside it in Closed (Immersive 1,331 to 1,910 pieces, Heaven 8,298); every count and the never-closed halls' pieces the same in all three readings.

**The wilds** (`test_a19c`):

| Building | Outside I / C / I | Inside I / C / I | Its record (pieces) |
|---|---|---|---|
| Windholt, a village house | 7.9 / **36.6** / 8.6 | 34.4 / 34.9 / 34.0 | 8 |
| Redmere, a village house | 13.9 / **37.2** / 14.6 | 36.6 / 36.4 / 35.0 | 7 |
| Elsa's Holding, the farmhouse | 21.7 / 32.7 / 31.7 | 33.0 / 33.2 / 32.5 | 7 |
| Elsa's Holding, the barn | 33.7 / 33.5 / 33.5 | 34.8 / 31.6 / 34.6 | 3 |
| Elsa's Holding, the shed | 26.5 / 32.1 / 32.1 | 31.3 / 30.2 / 30.4 | 2 |
| Elsa's Holding, the granary | 33.9 / 34.6 / 32.8 | 33.5 / 34.6 / 34.0 | 1 |
| Ilse's Farm, the coop | 22.9 / 32.4 / 30.3 | 31.2 / 30.2 / 32.5 | 1 |

The never-closed places the same in both modes: the Old Watchtower 47 pieces, the Ruins of Hollowmere 70. The cabin site's house is still a building neither mode records.

**What they say:**
- **Inside a city's building, Closed reads above both of its Immersive readings in 15 of 18 visits (12 BEFORE), above at least one in all 18.** The three that are not above both are within a frame of the higher (Vel Morrath's home 29.8 against 30.8; Heaven's temple 26.8 against 28.0, its tavern 26.6 against 26.7). Its slow frames are fewer: the tavern's p95 in Graymourne 31.6 ms in Closed against 103.3 and 98.2 in Immersive.
- **Outside the cities the modes read alike within the session's drift.** The squares and streets move by as much between the two Immersive readings as between Immersive and Closed (Brokenspire's square 8.9, then 27.8; Heaven's 25.3, then 5.2), and the third reading's fall in Vel Morrath, Graymourne's tavern and all of Heaven is the session's, not a mode's.
- **Ashenreach's square was not slower in Closed this time** (27.9 against 26.4 and 27.2), where it read 10.0 and 14.2 in two BEFORE runs. With the slowdown not reproduced there was nothing to switch off part by part; its cause is not found, and `TODO.md` keeps it.
- **Outside the village houses, Closed is four times as fast**: 36.6 and 37.2 against 7.9 to 14.6 in Immersive, every Immersive reading of both villages (p95 245 ms against 31 at Windholt), and the pictures the same. Redmere read so in both BEFORE runs too; Windholt's BEFORE Closed reading (10.3) did not. What differs there is that Immersive lays every village house's furniture and lamp and Closed records them; which of them costs it was not measured (`TODO.md`).
- **Inside the wilds' buildings the modes read alike** (30 to 37, the play window's), the barn's isolation from piece 3 included.
- **What these readings are not:** the editor's play window, not the packaged game; one session each, with the pieces all on (their own tests read each switch on and off).

## The pieces, one PR each, in order

**1. The comparison made a measure, and the BEFORE readings** (`884 modes30`, `888 modes30w`; tests only)
- **Where, in the cities:** every city's square and a street; inside a home, the temple, the tavern (its people inside), and in Heaven an upper storey (the roof's exception).
- **Where, in the wilds:**
  - both village-house designs, one with open dormers;
  - a house laid by a site;
  - each of the five farm buildings.
- **The never-Closed walk-ins:** the Old Watchtower, a lookout, a ruin's keep, the wrecked house and shepherd's hut tents, a cave mouth, the castle and a skyscraper. Each is checked to be the same in both modes (its pieces drawn, her way in and out), or the reason it is left out is stated.
- **Frame rates:**
  - **Order:** Immersive, Closed, Immersive again (the town or chunk built again each time), after it has settled.
  - **Reading:** the median of three readings.
  - **Checking the measure:** the frame rate is checked against the p95 (one reading whose p95 is shorter than its mean frame is thrown out and read again).
  - **Batches:** the cities in two batches of three, the wilds in two, with the editor restarted between them (memory, and the second `OpenLevel`).
- **The building is the same in both modes:** checked by its place and size.
- **The door:** set shut and read back before an inside reading.
- **The wilds' Immersive entry:** walked in through the door the step opens, with her place checked.
- **Pictures:** at each place, in both modes.
- **The record:** these are the BEFORE readings. Piece 5 reads AFTER with the same steps.
- **Docs:** `TODO.md` names the steps.

**2. Rooms lit and clear while she is in them** (both modes; lights and fog together: small, different files, measured by the same pictures)
- **The lights:**
  - A building's lights burn while she stands in it, as for a resident: the towns' torches and lamps, Heaven's lights, and the wild houses' lamps.
  - **Measured:** the lights' state, and the picture's contrast in the same spot and hour with the rule on and off (`rd.LitWhenIn`). A brightness alone is no measure: exposure adapts.
- **The fog:**
  - Inside a building, closed or not, every fog the world thickens round her eases out within a second: the port's (`PortFog`), the fog weather's (`SkyFog`), the scenery's mist (`WildMistWant`).
  - With the door open, the street keeps its fog (the world's, round the building).
  - **Measured:** the picture's contrast inside, the rule on and off, in Graymourne and in fog weather in Brokenspire.
- **Docs:** `docs/game-modes.md` (both modes); the rules files' Closed sections; the level docs' rebuild notes.

**3. The wilds' buildings their own space in Closed** (`RD/RDList17f.cpp`)
- **Isolation:** while she is in a wild building with its door shut, nothing outside is drawn for her (the towns' rule, through the player controller's hidden lists).
- **The building's outline** is its turned footprint, not an axis-aligned box: farm buildings stand at a turn, and a box would take in the yard.
- **The houses laid by sites** (a cabin site's) are not recorded as a building of either mode (`BeginWildRoom17` is the village houses' and the farmsteads' alone): found by `888 modes30w`, which leaves them out of its comparison and says so. They are recorded here too, or the reason they are not is said.
- **What the level lays:** a copy of the house mesh (village houses) or of its kit pieces (farm buildings) to close her in. It is shown while isolated, hidden with the door open, and stops the camera only while shown.
- **Measured** as `884 interior29` does: isolated with the door shut, not with it open, the doorway's box in two pictures, and what is drawn of the outside.
- **Docs:** `docs/game-modes.md`'s "In the wilds"; `wilderness.md`'s Closed lessons.

**4. The camera in a closed room** (every copy, towns and wilds). *As done (`884 camera19`, `RD/RDList19c.cpp`): the first test turned the camera toward the door and toward walls out of its reach, and the door's leaf (0.86 to 1.05 m in both modes, `test_c19e`) or the town's colliders held it in both; the pass read "no change" there and was taken out. PR #160's review found the test could not see the cause: it now stands her 1.2 m from a real side wall and traces the boom's own path. In one home of three (`test_c19f`) the copy's wall held the camera 1.18 m from her head in Closed against 3.25 m in Immersive, where the town's wall is seen through. The pass, put back, sees the copy through as the town's pieces are (`rd.SeeCopy19`), the copy laid movable so the first shrink makes no hitch: that home then read 3.25 m in both (`test_c19g`), and `test_c19i`'s three homes the same in both modes every way (1.18 to 3.25 m); `interior29` and `888 interior19w` still pass. The door's leaf holding the camera, in both modes, is in `TODO.md`.*
- **The see-through rule takes a building level's copy too:** a grid of the copy's wall instances is made when the level is laid (the section's grid never sees it). The copy's instances between her and the camera are shrunk as the town's walls are. No camera-ignoring proxy is needed: the copy blocks only the camera, and her walls are the town's hidden collision.
- **Measured:** the boom's length and her body's share of the picture in a small home, Closed against Immersive, from the same spot.
- **Docs:** `docs/game-modes.md`'s camera line; the rules files.

**5. Performance of the two modes, and the AFTER readings**
- **In the editor:** piece 1's steps again, every city and the wilds, AFTER pieces 2 to 4. *As done: once, with every piece on; each step already reads Immersive, Closed and Immersive again in one session. The pieces were not read off and on one by one (their own tests read each switch: `indoors19`, `indoors19w`, `interior19w`).*
- **In the Shipping game:**
  - `-RDPerf` gains inside legs (game code): F at a home's door in each city and at a wild house's, measured inside, as `RDList17g`'s `closed` run enters the store. *As done (`RD/RDList19d.cpp`): a "home" place in each city at noon, the enterable home nearest the square, entered by its door in Closed and stood 2 m in facing in, its door shut, with a line saying which home and whether she was entered and isolated. No wild house leg: the editor's readings found the wilds' insides alike in both modes (30 to 37, the play window's).*
  - `perf_mistward.ps1 -Structures closed|immersive -WildsOnly -PlacesFrom`, at 1080p and 4K, on the final package (piece 6's, built once).
- **Only measured causes:** if Closed is slower anywhere, its cause is found by switching its parts off one at a time (`rd.Windows18`, `rd.Isolate17`, the outside boards) and fixed here if small. Ashenreach's square is the first (piece 1's readings). *As done: Ashenreach's square was not slower in Closed in the AFTER readings, so there was nothing to switch off. Where Closed read below both Immersive readings it was by 1 to 3 frames a second (the barn's inside 31.6 against 34.8 and 34.6, Brokenspire's street 17.9 against 18.7 and 30.4), within one place's spread between its own two Immersive readings. The one large difference, outside a wild village, is Immersive's, and is in `TODO.md`.*
- **Docs:** `docs/performance.md`'s "Closed Structures" section written again (`perf_doc.py`), with inside and outside readings and a paragraph on what differs and why.

**6. The Shipping package**
- **The build:** `869`, then `package_mistward.ps1 -Test` into `builds\list19final`, with every run. The package is built once, after piece 4 is merged and piece 5's game code is in, and piece 5's Shipping perf runs on it.
- **The report:** `docs/improvements19_report.md`, what each piece did and what was not checked, in a docs-only PR.

*As done: `869` was not run (no piece made a mesh or material; every piece is game code). `package_mistward.ps1 -Test` built `builds\list19final` (a full cook, 0 cook errors) and its 23 runs passed with no crash report. The four perf runs, Closed and Immersive alternating at 1080p then 4K, took 3 h 49 m. Every Closed home stand was entered and isolated throughout but Brokenspire's at 4K, whose door stood open (left out of the tables). Inside a home Closed reads +22 % (1080p) and +23 % (4K); outside, the modes read alike. The tables are in `docs/performance.md`, what they say in the report.*

## Order and what runs side by side

- **One game PR at a time:** 1, 2, 3, 4, then 5's game code. Then the package, then 5's Shipping readings and the report.
- **The editor runs one thing at a time, and builds need it closed:** a build and a test run never overlap.
- **Side by side, while the editor works:**
  - the next piece is written;
  - the last PR's review agent reads its diff;
  - the records and pictures are analysed offline;
  - `perf_doc.py` writes its tables.
- `RDWildProbe` (an editor commandlet) is not run beside the editor.
- **While a package cooks, or the Shipping game runs its perf:** only offline work.

## Not in this plan

- **Graymourne's square at about 5 frames a second:** the same in both modes, so not a difference between them. It belongs to a frame-rate list of its own. `TODO.md` names it.
- **The castle's 12 stale `868` steps:** stale on 5.8 too.
- **The Niagara systems that still compile once a session.**
- **A move of the interiors far from the town:** the user chose isolation in place, 2026-11-29.

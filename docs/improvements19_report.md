# The two modes compared: the report (the user's of 2026-11-29)

The plan is [improvements19_plan.md](improvements19_plan.md), with its BEFORE and AFTER tables. What the two modes are is in [game-modes.md](game-modes.md). Five game PRs and this report, in order: #157, #158, #159, #160, #161. The Shipping package is `builds\list19final` (ignored by git).

## What was asked, and what came of it

- **Open against closed, in every city and in the wilds' buildings she can enter:** `884 modes30` (the six cities: the square, a street, a home, the temple, the tavern, Heaven's upper storey) and `888 modes30w` (two village houses, the five farm buildings, two never-closed places), each read Immersive, Closed, Immersive again in one session. Read BEFORE the changes (piece 1) and AFTER them (piece 5).
- **What the first comparison found, fixed:**
  - the rooms dark and full of fog (piece 2);
  - the wilds' buildings not their own space in Closed (piece 3);
  - the camera pressed against her in a closed room (piece 4).
- **The performance of Immersive against Closed:** in the editor (BEFORE and AFTER) and in the Shipping game at 1080p and 4K with a home in each city (piece 5's stand, piece 6's runs).

## The pieces

**1. The comparison made a measure (PR #157).** The first steps read once, Immersive first, and recorded readings that disagreed with themselves. Now each mode is read three times (the median), Immersive, Closed, Immersive again, each frame rate checked against its p95, the building proved the same by its place and size, the door shut and read back, and Closed's isolation read again after the frame rate (a resident can reopen the door). The BEFORE tables are in the plan.

**2. Rooms lit and clear while she is in them (PR #158).** A building's lights burn while she stands in it (`rd.LitWhenIn`): Brokenspire's home lit 37 to 39 against 12 to 13 in the picture's contrast, Heaven's 174 to 184 against 114 to 117, the exposure held. Every fog the world thickens round her eases out indoors within a second (`rd.ClearIndoors`): 0.02 inside against 0.18 and 0.09 outside. Both modes.

**3. The wilds' closed buildings their own space (PR #159).** In Closed, inside a wild building with its door shut, nothing outside is drawn for her (judged in the building's turned frame): the village house hides 550 actors and 4,056 components, the barn 608 and 4,653, with an 83-piece copy of its shell. A barn's stall fence, laid after its furniture, is recorded into the copy (the review found it vanished).

**4. The camera in a closed room (PR #160).** The first test turned the camera where the door's leaf or the town's colliders held it in both modes, and read "no change"; the review found it could not see the cause. Stood 1.2 m from a real wall with the boom's path traced, one home of three held the camera 1.18 m from her head in Closed against 3.25 m in Immersive, on the shell copy's wall. The copy is now seen through between her and the camera as the town's pieces are (`rd.SeeCopy19`), each piece judged in its own frame, and laid movable (no hitch on the first shrink): three homes read the same in both modes every way.

**5. The AFTER readings and the home stand (PR #161).** See below. `-RDPerf` stands in a home of each city at noon, entered by its door and isolated in Closed; `perf_doc.py` files a Closed home only if she was isolated throughout.

**6. The Shipping package.** `builds\list19final\Windows\claude_ue5.exe` (30,760 MB in 83 files), a full cook in 756 s with no cook errors. Its 23 runs with `-Test` all passed with no crash report: the menu, the town, the six dungeons and the open fortress, the caves and the tower's cave, the five cities, Heaven's tower, the `closed` run (in by the store's door, its level laid), the display, the console, the horse, a village, and the wilds' 45-minute run (a 20-minute walk of 3.85 km, the most memory 7,451 MB). Then the frame rates of both modes at 1080p and 4K, below.

## Immersive against Closed

**In the editor (AFTER, 1280 x 720 play window):**
- **Inside a city's building, Closed is faster:** above both of its Immersive readings in 15 of 18 visits, above at least one in all 18; its slow frames fewer (Graymourne's tavern p95 31.6 ms against 103.3 and 98.2).
- **Outside in the cities, the modes read alike** within the session's drift. Ashenreach's square, slower in Closed in both BEFORE runs, was not this time; its cause is not found.
- **Outside a wild village, Closed is four times as fast** (36.6 and 37.2 against 7.9 to 14.6); not measured part by part.
- **Inside the wilds' buildings, alike.**

**In the Shipping game** (`docs/performance.md`'s "Closed Structures", full screen, one run of each mode at each resolution; raw lines `SourceArt/perf16/perf_LIST19_*.txt`):

| | 1080p Immersive | 1080p Closed | 4K Immersive | 4K Closed |
|---|---|---|---|---|
| Inside a home, each city's (mean FPS) | 28.4 | 34.8 (+22 %) | 27.1 | 33.4 (+23 %) |
| The cities' squares and streets | 28.5 | 29.0 (+2 %) | 27.8 | 29.0 (+4 %) |
| Every place measured in both modes | 28.2 | 29.3 (+4 %) | 28.0 | 29.0 (+4 %) |

- **Inside a home, Closed is faster in every city at both resolutions:** +16 to +27 % at 1080p, +16 to +38 % at 4K, its slow frames fewer (Heaven's home p95 42.8 ms against 86.7 at 4K). She was in the home's level and isolated for all of its frames in 11 of the 12 Closed stands. In the twelfth (Brokenspire, 4K) the home's door stood open in the picture and she was isolated for none of its frames: `perf_doc.py` left it out, and the 4K homes' mean is over five cities.
- **Outside, the cities read alike** within a few frames either way (from -7 % at Ashenreach's midnight to +15 % at Graymourne's); the larger single differences (Brokenspire's street at midnight +29 %, Ashenreach's square at noon +40 % at 4K) are Immersive readings with a p95 of 95 to 108 ms, one run each, not seen at 1080p.
- **The wilds read alike**, but for three single readings with a p95 over 95 ms, each at one resolution only: the tundras at 4K in Closed (9.7 against 26.6; at 1080p 27.7 against 28.1), the plains' p95 at 4K in Closed, and the volcanoes' run at 1080p in Immersive (8.3 against 18.6; at 4K 18.3 against 18.8). One run each cannot tell a hitch from a cost.
- **The two resolutions read alike** (28 to 29 frames a second on the whole), as in list 17's runs.
- **Against list 17's package** (no rooms lit, no isolation): the cities' squares and streets read 29.3 against 28.4 at 4K (Closed 3 % slower) and 27.8 against 29.2 at 1080p (Closed 5 % faster); now +4 % and +2 %. Both are within one run's spread: outside, the modes were alike then and are alike now. Inside a home was not measured then.
- **The canyon networks' run** was skipped in all four runs as in list 17's ("moved 13,323 m in a frame"): it is not a difference between the modes.

## What was not checked

- **Which part of a village costs Immersive its frames** (furniture, lamps, or the houses' people): not switched off one by one.
- **Ashenreach's square:** the BEFORE slowdown did not come back, so its cause is unknown.
- **The camera in a village house** (the pack's one mesh, which the see-through rule does not know) and in the wilds' granary, shed, coop, lone houses and abandoned village (piece 3 tested a village house and a barn).
- **A wild house's inside in the Shipping game:** no wild leg was added; the editor read the wilds' insides alike.
- **The Shipping game's readings are one run per mode and resolution:** a single slow reading (the tundras at 4K in Closed) cannot be told from a hitch. Why Brokenspire's home door stood open at 4K (a resident, or the door not shut) was not found; the stand's check left it out.
- **The editor's readings are one session each,** all pieces on; each piece's switch was read on and off only by its own test.
- **The 5.9 matrix ensures and one Lumen crash** (in `TODO.md`): not found.

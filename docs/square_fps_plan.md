# Where the squares fall under 30 fps: plan (the user's of 2026-12-13)

The request: in every city's town square, find where the frame rate falls below 30 fps, how large that area is, and how dense the NPCs are
in it. Then (the user's follow-up): **at 4K only, with the game's default upscaler and quality**, and a way to read the NPCs' density
wherever she stands, over an area of a chosen size.

## What was measured before (read before the plan was written)

1. **One point a square:** `-RDPerf` (`RD/RDList16.cpp`, `pipeline/perf_mistward.ps1`) stands her on the square's middle tile at noon and
   at midnight, facing the longest clear line of 16 directions, measured for 15 s. It cannot say where in the square the rate falls, nor
   how large that part is, and it counts no NPCs.
2. **The last Shipping readings** (`docs/performance.md`, 4K): every square at noon reads 23.9 to 25.6 fps (the GPU 37 to 41 ms of the
   frame, the game thread 11 to 21, the draw thread 6 to 9). At that one point the whole square is under 30 at noon: the map must reach past
   the square's edge to find where it rises again.
3. **The square's people:** `rd.SquareCount` (`RD/RDSquareNpcs.cpp`) counts the square as a whole, by kind, not by place.
4. **Six cities:** Brokenspire, Ashenreach, Graymourne, Vel Morrath, Kethrys Spire and Heaven, each reached by the map's travel.

## Part 1: the density where she stands (`RD/RDSquareFps.cpp`, the console; any map with a town)

- `rd.NpcDensity [radius m]`: the NPCs within the radius of her (in plan, within 30 m up or down), their kinds, the circle's area, the
  density a 100 sq m and the frame rate, in the console, the log (`LogRDSquareFps`) and her message line. A number given sets the radius.
- `rd.NpcDensityRadius` (10 m, 1 to 200): the radius, kept for the HUD's line too.
- `rd.NpcDensityShow 1`: a plate beside the frame-rate plate (the frame rate shown with it), "N NPCs within r m · d per 100 sq m",
  refreshed twice a second.
- Who counts: the crowd, shoppers, passers, children, wanderers, the square's figures (performers and the rest), keepers, workers,
  townsfolk, guards, and every other townsperson actor shown (Heaven's pedestrians, village and farm folk, travellers, the tower's people).
  Python reads the same through `GetNpcsNear(at, radius cm)` (`total|11 kinds|radius m|area sq m|per 100 sq m`).
- Its test: `884 density27 -Light` (the kinds add up, the area is the circle's, a larger radius never counts fewer, 200 m round the
  square holds the square's count, the command keeps its radius, the plate on and off, a picture).

## Part 2: the square mapped by points (`-RDSquareMap=<file>`, the packaged game)

- **Places:** for each city a grid over the square every 2 tiles (6 m) and 12 m beyond its edge, on open walkable ground (no room, no
  blocked tile) with room for her capsule. A point that has none takes the nearest of its 8 neighbours that has, or is skipped and its
  reason written. Rows are walked back and forth, so each point is beside the last.
- **Ways:** at each point she faces north, east, south and west with the camera behind her as in play. A point's rate is its worst way
  (what a player turning round meets); the mean of the four is written beside it.
- **Timing:** 20 s on arriving in a city; at each way 1 s to settle, then at least 2.5 s and 60 frames (at most 8 s). About 15 to 20 s a
  point, 35 to 50 minutes a city.
- **Held:** the hour (noon, `-RDSquareMapHours`), clear weather, no encounters, the HUD hidden, her health filled.
- **Lines:** `sqmap|info` (resolution, GPU, quality, screen percentage, scalability groups, settings), `square`, `count` (the
  `rd.SquareCount` line), `tile` (every tile round it: open, room, blocked, off the section), `pt` (a point a way: frame rate, 95th
  percentile, game / draw / GPU ms, frames, NPCs within 10 and 20 m, on screen and drawn), `near` (the density line at 10 m), `npc` (every
  NPC within 80 m of the square's middle, once a point), `skip`, `jobdone`, `done`.
- **Settings:** the game's own: no upscaler, crowd or quality switch is given, so the player's defaults apply (TSR; list 27's High in the
  cities on), the run's `info` line says which.
- `-RDSquareMapCities=` some cities only; `-RDSquareMapRecheck=<file>` only the points listed (`city|hour|x m|y m`).

## Part 3: the numbers and maps (`pipeline/blender_numpy/square_fps_doc.py`)

- **The area under 30:** each point stands for its 6 x 6 m cell (36 sq m); the area is the cells under 30 at their worst way, also as a
  share of the square's points; under 25 and under 20 beside it.
- **Slow regions:** the slow cells joined (4-connected), each with its area, slowest and mean rate, its middle from the square's middle,
  and its NPCs: the snapshot NPCs standing inside its own cells while its points were measured, averaged, over its area (a 100 sq m), and
  their kinds.
- **Density:** a 100 sq m round each point (10 m), slow points against the rest; NPCs on screen, slow against the rest.
- **What limits:** each slow way's longest part of the frame (GPU, game thread, draw thread); r squared of the rate against the NPCs
  within 10 and 20 m, on screen and drawn, and against each thread's ms.
- **Pictures:** each city and hour from above, each cell coloured by its worst rate (under 20, 20 to 25, 25 to 30, 30 to 35, over 35) with
  its number, the square outlined, the regions named.
- `--recheck <file>` writes the points within 3 fps of 30 for the second pass. (As run: within 1 fps of 30, 25 and 20, every point at 4K
  being under 30; the stalled; those under 20 measured once.)

## Part 4: the runs (`pipeline/square_fps.ps1`)

- A Shipping package with a full cook (`869` first) into `builds\squarefps`.
- The six cities at noon at 4K (the desktop's own size), full screen, the game's defaults.
- A second pass of the points within 3 fps of 30 (`-Recheck`): the later reading replaces the first, and both are kept. (As run: two
  readings within 5 fps are averaged, further apart the faster is kept, every pair listed: the GPU had slow spells of seconds to
  minutes, and the fast reading is the one another game repeats.)
- The player's saves and settings set aside and put back. Nothing else runs on the machine meanwhile.
- **The check:** each square's middle point against the `-RDPerf` square reading at noon (within 2 fps).

## Output

- `docs/square_fps.md`: the numbers and the pictures; a section in `docs/performance.md`.
- The raw lines in `SourceArt/perf16/squarefps_*.txt`.
- Measures only: nothing is optimised.

## As run (2026-12-13)

- **A game maps three cities at most**: the first run's fifth city, four hours in, read 9 fps against 26 in a fresh game; its lines were
  left out (`--drop`) and the city mapped again.
- **Brokenspire's town takes `-RDPerf`'s seed** in a map's run: drawn anew each game, the first pass and its recheck had measured two towns.
- The runs: `squarefps_noon_4k` (five cities; Kethrys Spire's and Brokenspire's lines dropped), `_fresh` (Kethrys Spire, Heaven),
  `_brokenspire`, and the rechecks `_recheck_a`, `_recheck_b`, `_brokenspire_recheck`, `_recheck_u20`.

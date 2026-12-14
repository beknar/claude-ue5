# Dynamic resolution in the town squares only: the plan

The user's of 2026-12-13, after `docs/square_fps.md`: "yes, build it and measure it", the answer to "Should I build and measure it?" about dynamic resolution
on near a city's square and off everywhere else (the rest of the city, the wilds, every dungeon), with TSR at 4K.

## What is known before starting

- **The squares at 4K, TSR, noon** (`docs/square_fps.md`): 4356 to 4644 m² of every square under 30 fps, medians 22.2 to 26.7, the slowest
  points 16.4 to 24.6. The frame is the GPU's: r² 0.96 to 0.98 between the frame and the GPU's time, 0.12 at most with the NPCs near her.
- **What TSR draws at 4K now**: the project sets no screen percentage, so the engine's static rule picks it (`r.ScreenPercentage 0` ->
  `r.ScreenPercentage.Default`, mode `BasedOnDisplayResolution`, `BaseEngine.ini`'s `[Rendering.AutoScreenPercentage]`): 1080 lines at a
  2160 display, 50 % exactly (1920 x 1080 into 3840 x 2160); about 73 % at 1080p; 100 % at 720p.
- **The engine's dynamic resolution** (UE 5.9's `DynamicResolution.cpp`, `UnrealEngine.cpp`, `GameViewportClient.cpp`, read):
  `r.DynamicRes.OperationMode` 0 off (the default), 1 by the user setting, 2 forced on; `r.DynamicRes.MinScreenPercentage`,
  `MaxScreenPercentage` (also the memory set aside for the largest size), `FrameTimeBudget` (33.3 ms), `TargetedGPUHeadRoomPercentage` (10),
  `MinResolutionChangePeriod` (8 frames), `HistorySize` (16); `r.DynamicRes.AllowInPIE` 1. Its state is read with
  `GEngine->GetDynamicResolutionCurrentStateInfos` (status Enabled / Disabled / Paused / ..., the primary fraction now and its upper bound).
  While it is Enabled the game viewport takes the view's size from it and `r.ScreenPercentage` is not read.
- **So nothing changes where the rule is off**: with `OperationMode` 0 the static rule draws exactly as today. Where it is on, its upper
  bound is the static share (50 % at 4K): it can only lower the resolution, never raise it above what the player sees today.
- **The machine drifts** (the A/B of PR #257: 25.6, 23.4, 22.5 fps over three games in one afternoon, the GPU 25 to 40 % busy with no
  game): no reading is compared with one from another game. Every measure here is A/B in the same game, the same point and way, a few
  seconds apart, the order alternated.

## The rule (PR 1)

A new file `RD/RDSquareDynRes.cpp` on `RD/RDList27a.cpp`'s pattern (an engine setting changed by place, ticked from
`FWorldDelegates::OnWorldPostActorTick`, put back when she leaves, on world cleanup and before exit, logged with the frames round each change).

- **Switches**:
  - `rd.SquareDynRes` 0 off, 1 near the squares, 2 everywhere (for measuring); `-RDSquareDynRes=<n>` on the command line. Off by
    default until PR 3's measures decide.
  - `rd.SquareDynResBand` (12 m): how far round the square's rectangle the rule holds (the square map's ring).
  - `rd.SquareDynResMargin` (6 m): once on, it stays on until she is this much past the band (no flicker on the line).
  - `rd.SquareDynResMin` (35 %): the least screen percentage (1344 x 756 at 4K).
  - `rd.SquareDynResBudget` (33.3 ms): the frame time it aims under (30 fps, less the engine's 10 % head room).
- **Where**: a town's section stands and is placed (`bTown`, `bTownPlaced`, section (0, 0) not building, its `TownSquare` not empty), she
  is within the band of the square's rectangle in plan (and within 30 m of the town's floor in height: the Closed Structures insides are
  20 km up), not inside a Closed Structures building's level (`InBuilding17`), not the menu's dry run. While the loading cover is up the
  town's section is still building, so the rule waits for it.
- **Only with TSR**: the upscaler choice (`ARDDungeonGenerator::Upscaler31()`) must be 0. DLSS's own share is set by the plugin's modes
  (`RDUpscaler31.cpp`); with DLSS chosen the rule does nothing and says so once in the log.
- **What it sets** (saved first, put back after; only a value still as the rule set it is put back, as list 27's rule does):
  `r.DynamicRes.OperationMode` 2, `MinScreenPercentage` the switch's, `MaxScreenPercentage` the static share worked out as the engine
  works it out for the view's size (`r.ScreenPercentage.Default` and the `AutoScreenPercentage` table at the window's pixels; a fixed
  `r.ScreenPercentage` the player set is taken as the share instead), `FrameTimeBudget` the switch's.
- **Lines**: `RDSQUAREDYNRES on|off (<why>)` with the frames' times 2 s before and 3 s after each change; a test library
  `URDSquareDynResLib::GetSquareDynRes()` giving the mode, whether it holds, why, the engine's status, the fraction now and its bound, the
  values it set and saved, the changes counted.
- **Its test**: `884 dynres27 -Light` (one step, in Brokenspire, at noon):
  1. off by default: in the square, the engine's status Disabled and `OperationMode` 0;
  2. `rd.SquareDynRes 1` in the square: Enabled, its bound the static share at the play window's size (a 1280 x 720 window: 100 %);
  3. the rule off and on in turn at one spot (`r.ScreenPercentage 100`, a 5 ms budget): the GPU's time lower with it on in every pair,
     what is drawn under the bound when on and the static share when off, and not below the least;
  4. the band's edge: on 1 m inside the band, still on 3 m past it (the margin), off 10 m past it;
  5. a street 40 m beyond the band: Disabled and every value put back as it was;
  6. DLSS chosen (`rd.Upscaler 4`, where DLSS is supported; NOT RUN said where it is not): off in the square, said in the log;
  7. a Closed Structures building's level entered from the square: off;
  8. `rd.SquareDynRes 0` in the square: off at once, values put back.
  And `888 dynres27w -Light`: in the wilds with `rd.SquareDynRes 1` (the plains and a pine forest, far from every town), never held,
  Disabled, its variables untouched and the static share drawn; `rd.SquareDynRes 2` turns it on there (so the rule can act in that place)
  and 1 lets go. A dungeon cannot meet the rule (no `bTown`); `868 dynres27d` reads the same in the castle's great hall.

## The measuring tools (PR 2)

- **The square map's A/B** (`RD/RDSquareFps.cpp`): `-RDSquareMapAB` measures each way twice, the rule off and on (`rd.SquareDynRes` 0 / 1),
  in alternating order (way 0 off first, way 1 on first, ...), each after its own settle (`-RDSquareMapABSettle`, 2.5 s: 16 frames of the
  rule's history and a change period at 20 fps). Lines `sqmap|ab|<city>|<hour>|<point>|<x m>|<y m>|<yaw>|<off|on>|<fps>|<p95 ms>|
  <game ms>|<draw ms>|<gpu ms>|<frames>|<status>|<fraction mean>|<fraction min>|<npc 10 m>|<in the square>|<order>` (the old parser reads
  `pt` lines only and passes them by). `-RDSquareMapStep=12` gives 144 m² a point (about 35 a city).
- **Outside the band**: after each city's points she is put on open ground 40 m beyond the band, settled, and `sqmap|dynout|<city>|<hour>|
  <x m>|<y m>|<status>|<fraction>` is written: the rule must read Disabled there in the packaged game.
- **Pictures**: `-RDSquareMapShots=<dir>`: at the square's middle point, each of the four ways, one picture off and one on (after the on
  settle, the fraction at its mean), `FScreenshotRequest` into `<dir>/<city>_<yaw>_<off|on>.png`; a Shipping game takes them.
- **Drivers**: `pipeline/square_fps.ps1 -AB [-Shots <dir>] [-DynRes <n>]` (and its `-Step`), its lines kept as before in
  `SourceArt/perf16/squarefps_<label>.txt`.
- **The report**: `pipeline/blender_numpy/square_dynres_doc.py` reads the A/B lines (with `square_fps_doc.py`'s `parse` for the rest)
  and writes `docs/square_dynres.md`: per city the fps off and on (mean, median, slowest), the area under 30 off and on (144 m² a point),
  the gain per point against its "off" fps, the fractions reached, the GPU's time off and on; the pictures: crops at 100 % side by side
  (`docs/images/square_dynres/*.jpg`: a stall's goods, a face, a far roof) and a sharpness figure per picture (the mean gradient
  magnitude of the luminance; the same crop off and on).

## The measures and the decision (PR 3)

- The A/B run on the Shipping package (`builds\squarefps`, its exe built after PR 2's merge), 4K, the game's defaults (TSR, quality Epic,
  list 27's lowering on), noon, all six cities, three a game (as the square maps), with pictures.
- The rule's other places in the package: the `dynout` lines (Disabled outside every square); a short `-RDPerf` run of the wilds and a
  dungeon with `-RDSquareDynRes=1` whose log (a Development copy) has no `RDSQUAREDYNRES on`.
- The decision, by the measures: `rd.SquareDynRes` 1 by default if the squares gain (the share of points reaching 30, the median's
  rise) and the pictures show the softness as acceptable; else 0, kept as a switch, and said so with the numbers. The user's question
  ("how much softer the square looks") is answered with the crops and the sharpness figures in the report either way.
- Docs: `docs/square_dynres.md` (the report), a section in `docs/performance.md`, the switch in `CLAUDE.md`'s stage list,
  `docs/levels/brokenspire.md`, a note in `.claude/rules/brokenspire.md` for what the work taught, `TODO.md` for what is left.
- Then the Shipping binary built from main into `builds\squarefps`.

## The plan's review (an agent that had not seen my reasoning, against UE 5.9's source) and what changed

- **The mode is set two frames after the bound** (taken): the engine's upper bound starts at 1.0 and is read from `MaxScreenPercentage`
  a frame behind (`DynamicResolution.cpp`), so a mode set together with the bound could size its first frame at 100 % (at 4K a memory
  spike and a hitch). The rule arms (the least, the bound, the budget), then sets the mode; it logs the engine's bound for the first five
  frames after, none of which may be over the static share.
- **The engine's history is forgotten at each turn on** (taken): `SetEnabled` keeps the last visit's frame times, drawn at another share;
  the rule calls the state's `ResetHistory()`.
- **The bound is the engine's own rule** (taken): `FStaticResolutionFractionHeuristic` with the game viewport's size, its secondary
  fraction (`r.SecondaryScreenPercentage.GameViewport`, which the project's Windowed Fullscreen sets) and DPI scale, exactly as
  `UGameViewportClient::Draw` does; a bound equal to the static share means no render target is resized at the switch.
- **TSR itself** (taken): the rule also wants `r.AntiAliasingMethod` 4 (with TAA's upsampling the least share is 50 % and it would do
  nothing).
- **The way out eased** (taken): leaving the band, the budget is raised for `rd.SquareDynResEase` (1.5 s) so the engine climbs back
  toward the static share before the switch, instead of one jump from about 35 % to 50 %.
- **Measure the fixed shares first** (taken, PR 2): TSR, the post-processing and much of Lumen's and the shadows' cost run at the 4K
  output, so 35 % may give far less than the 1.8 times the slowest points need. The square map also measures fixed shares
  (`-RDSquareMapShares=50,42,35`: `r.ScreenPercentage` set with the rule off), and the first package run is that, at the slowest
  points (`-Recheck`), before the full A/B.
- **The A/B per way** (taken): after a turn the first costly frames can drop the controller to its floor, from which it climbs; each way
  is settled once, then measured off, on, off (the two offs averaged, the order kept), each reading after its own settle, and the
  controller's fraction recorded over its reading (mean, least, and whether it still moved). The report gives paired differences per
  point and way with their spread, not only city means; list 27's quality rule's state is written with each reading.
- **The pictures** (taken in part): taken with the game paused once TSR has settled, the HUD off; the "on" picture at the fraction the
  controller reached there (the least and the bound both set to it). A slow pan's shimmer is NOT in this plan (list 23's measure), said so.
- **The tests** (taken): a bound that is not 100 % (`r.ScreenPercentage 60` set at the console's priority: the bound must read 60);
  values put back from non-default ones set at the console's priority; the player changing `OperationMode` while the rule holds it (set
  again while she stays, left as the player set it once she leaves); DLSS chosen while it holds; leaving by `rd.GoTo` while it holds.
  The engine's fraction is its own estimate: the "it lowers" step also reads the GPU's time at the same spot (lower with a 5 ms budget).
- **Not taken at first, then taken**: reading the drawn view size through a view extension. The first run logged the engine's fraction
  and bound at 1.0 in the first frame after the mode was set, then 0.35 / 0.998: that is the game thread's estimate, a frame behind, and
  the engine's source suggests the drawn frame was already bounded (`PrepareViewRectsForRendering` refreshes the bound from the variables
  before reading it). Only a measure of what is drawn settles it: a scene view extension reads the main game view's scene colour
  rectangle before depth of field (at render resolution) against the view's output rectangle, for every frame while `rd.SquareDynRes`
  is not 0 (`drawn` in the test's line: the last, the most and least since it took hold, the first after it, and while off). The tests
  judge on it: none over the static share (the first frame included), below the bound with a 5 ms budget, the static share when off.
- **The GPU's time** the controller reads includes other programs' work on this machine, which can only make it lower the resolution more
  than the game alone needs (said in the report).

## Found in PR 1's first run

- **DLSS chosen while the rule held crashed the editor**: the upscaler's setter switched `r.NGX.DLSS.Enable` on, the rule let go only at
  its next evaluation (0.25 s) and the mode only at the next frame's start, and DLSS evaluated a 35 % input in DLAA
  (`NVSDK_NGX_Result_FAIL_InvalidParameter`, an assertion on the RHI thread). The setter (`ApplyUpscaler31`) now lets go first
  (`RDSquareDynResStopNow`: the values put back, then the engine's dynamic resolution paused and resumed, which disables it in that frame),
  the rule checks every frame (not every 0.25 s) that TSR still draws, and it wants `r.NGX.DLSS.Enable` 0 besides the Options page's choice.
- **A 5 ms budget changed nothing in the editor**: its frames are 100 to 250 ms, so with the 33.3 ms budget the controller sat at its 35 %
  floor from the moment it took hold, and "lower with a 5 ms budget" compared 35 % with 35 % (the GPU read 128.7 / 126.9 / 103.2 ms over
  three readings). The step compares the rule off and on at one spot instead, four readings in turn (off, on, off, on), each after its own
  settle: the GPU read 218 / 251 ms off against 177 / 174 ms on at 35 % (`test_sdr3.json`).
- **What is drawn while off was not read**: the view extension ran only while `rd.SquareDynRes` was not 0, so the off readings showed the
  last "on" value (0.35). `rd.SquareDynResProbe 1` reads what is drawn with the rule off too (the test sets it and puts it back).
- **A change of town while it held** (the code review): leaving the square by `rd.GoTo` to another city kept the rule holding with the old
  town's square until the new section was found; it lets go when the generator's town is no longer the one it took hold in
  (`town changed`), and the test asks for that line or `left` among the changes after the jump.
- **The editor's saved upscaler is DLSS** (`GameUserSettings.ini`'s `Upscaler=4`): the wilds' first run read `tsr` 0 everywhere and the
  rule rightly never took hold, even set to everywhere. Every step of the rule chooses TSR for itself and puts the saved choice back
  after, as `884 dynres27` already did.
- **PR #258's review**:
  - **A paused game ticks no actors**, and the rule's evaluation ran on the world's post actor tick, which a paused world never broadcasts
    (the Escape menu, the inventory and the panels pause). `rd.SquareDynRes 0` or DLSS switched on at the console while paused waited for
    the game to go on. The world's tick start is broadcast while paused: there the rule lets go at once if TSR stops or the switch goes
    to 0 (`884`'s `paused_off_at_once`).
  - **A value the player set while it held was lost**: the rule set its own back every 0.25 s and, letting go, put back the value from
    before it took hold. A value found changed while it holds is now the one put back (`player_budget_put_back`).
  - **The default was read after the step set it**, and the first dynamic frame was read in the frame the mode was set (the engine reads
    the mode at the next frame's start, so that frame is always at the static share): the default is read before anything is set, and
    the first frame counted is the one after.
  - **The upscaler was put back only if it had not been TSR**: a raise between the DLSS check and TSR would have left DLSS saved. It is
    put back always.
  - **The editor's GPU time drifts more than the rule saves**: in one run the two "off" readings were 63 and 153 ms, the "on" ones 53
    and 77 ms. Each "on" against every "off" failed on the drift; `gpu_lower` compares each "on" with the "off" read just before it
    (all three runs pass). The editor's numbers show the share falls and what it buys roughly; the package's A/B (PR 3) measures it.
  - **The fix's own test set the wrong value back**: the player's-budget sub-step put back the budget from before the step (33.3), not
    the console's 40 the step had set, and the rule (rightly) kept 33.3 as the player's: three later checks read it.

## Order and what runs side by side

1. This plan, reviewed by an agent that has not seen my reasoning; its findings folded in.
2. PR 1: the C++ while the review runs (the rule's shape does not depend on the measuring); build the editor module (editor closed),
   `884 dynres27 -Light`, `888 dynres27w -Light`, `868 dynres27`; a code review (`code-review` medium) in the background while the
   Shipping exe builds; merge; the Shipping exe into `builds\squarefps`.
3. PR 2: the A/B mode, the fixed shares and pictures (C++), the drivers and the report script; on the package, the fixed shares at the
   slowest points of each city (`-Recheck`, about 15 points) and a short A/B run of one city to check the lines and pictures, the report
   drawn from them; review; merge; the exe.
4. PR 3: the full A/B run (about two hours; nothing else on the GPU meanwhile), the report, the default, the docs; review; merge; the exe.

The GPU is shared by the editor's tests and the package's measures: never both at once. Code reviews, docs and the report script run
while the GPU works.

## What it does not do

- No dynamic resolution with DLSS (the plugin's own modes; a DLSS dynamic range is another piece of work).
- No Options page line in this plan (a console switch and a command line switch); one can follow if the user wants it.
- No change outside the squares' bands: the rest of the city, the wilds, the villages' squares and every dungeon draw as today.

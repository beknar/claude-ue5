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

- **The square map's A/B** (`RD/RDSquareFps.cpp`): `-RDSquareMapAB` measures each way in each of `-RDSquareMapModes` (off, on, off by
  default: `rd.SquareDynRes` 0 / 1 / 0; the two offs averaged, so a drift over the way falls on both sides), each once the rule holds (or
  has let go) and its own settle after (`-RDSquareMapABSettle`, 3 s: 16 frames of the rule's history and a change period at 20 fps). Lines `sqmap|ab|<city>|<hour>|<point>|<x m>|<y m>|<yaw>|<off|on>|<fps>|<p95 ms>|
  <game ms>|<draw ms>|<gpu ms>|<frames>|<status>|<fraction mean>|<fraction min>|<npc 10 m>|<in the square>|<order>` (the mode's place in
  the way's list) (the old parser reads
  `pt` lines only and passes them by). `-RDSquareMapStep=12` gives 144 m² a point (about 35 a city).
- **Outside the band**: after each city's points she is put on open ground 40 m beyond the band, settled, and `sqmap|dynout|<city>|<hour>|
  <x m>|<y m>|<status>|<fraction>|<holds>|<parked>` is written: the rule must read parked there in the packaged game (Disabled before
  PR 2's fix: see below), drawn at the static share.
- **Pictures**: `-RDSquareMapShots=<dir>`: at the square's middle point, each of the four ways, one picture off and one on (after the on
  settle, the fraction at its mean), `FScreenshotRequest` into `<dir>/<city>_<hour>_<yaw>_<mode>.png` (every mode once, the fixed shares
  too); a Shipping game takes them.
- **Drivers**: `pipeline/square_fps.ps1 -AB [-Modes off,on,off] [-Shares 50,42,35] [-Shots] [-ABSettle 3] [-DynRes <n>]` (and its
  `-Step`; the pictures go to `claude_ue5\Saved\squaredynres\<label>`, ignored), its lines kept as before in
  `SourceArt/perf16/squarefps_<label>.txt`.
- **The report**: `pipeline/blender_numpy/square_dynres_doc.py` reads the A/B lines (with `square_fps_doc.py`'s `parse` for the rest)
  and writes `docs/square_dynres.md`: per city the fps off and on (mean, median, slowest), the area under 30 off and on (144 m² a point),
  the gain per point against its "off" fps, the fractions reached, the GPU's time off and on; the pictures: crops at 100 % side by side
  (`docs/images/square_dynres/*.jpg`: a stall's goods, a face, a far roof) and a sharpness figure per picture (the mean gradient
  magnitude of the luminance; the same crop off and on).

## The measures and the decision (PR 3)

- The A/B run on the Shipping package (`builds\squarefps`, its exe built after PR 2's merge), 4K, the game's defaults (TSR, quality Epic,
  list 27's lowering on), noon, all six cities, three a game (as the square maps), with pictures.
- The rule's other places in the package: the `dynout` lines (parked outside every square, drawn at the static share); a short `-RDPerf`
  run of the wilds and a dungeon with `-RDSquareDynRes=1` whose log (a Development copy) has no `RDSQUAREDYNRES on`.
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
  (`-RDSquareMapShares=50,42,35`; built as `rd.SquareDynResFix` <n> with `rd.SquareDynRes` 2, the rule's least and most pinned to n %,
  so the render targets are the rule's own and `r.ScreenPercentage`, the player's, is not touched), and the first package run is that, at the slowest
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

## Found in PR 2's first package runs: switching it off is a slow spell

- **Run 1** (`dynres_slow_a`, the 15 slowest points with off, on, off, s50, s42, s35) read Ashenreach off 10.8, on 27.8, s50 24.4 fps and
  Graymourne off 5.7, on 9.7, s50 14.2: the fixed 50 % (the static share itself, drawn exactly as off) was more than twice as fast as off.
  The "off" readings were wrong, not the rule.
- **Two diagnostic runs at Ashenreach's two slowest points** (`dynres_diag_offs`: off seven times with one on among them; `dynres_diag_s50`:
  off, off, on, s50, s50, s50, off, off): the offs before any on agree (about 25 fps); the off read right after the rule had held was the
  slowest of its way in 8 ways of 8 (5.1 to 19.4 fps, the GPU at up to 172 ms a frame); s50 after on read as off did; and the off after
  s50 was as slow, the next off recovered. **Switching the engine's dynamic resolution from Enabled to Disabled makes the GPU's next 3 to
  10 s slow**, even from a share already back at the static one; going back to the static share with it still Enabled costs nothing.
- **`dynres_hitch_before`** (the rule as PR 1 left it, off, on, off, on, off with no settle): every off after an on read 6 to 22 fps
  against 24 to 30 before (p95 to 320 ms). PR 1's rule switches it off 1.5 s after she leaves the band: **in play that is a hitch of
  several seconds at every walk out of a square**.
- **The fix, parked** (`rd.SquareDynResPark` 1, the default): leaving the band, the rule eases back as before and then stays Enabled with
  its least and most both the static share and its budget out of reach (1000 ms, so nothing the engine drives with it scales): drawn
  exactly as off. It lets go for real only where the slow seconds are not seen: under the loading cover (another town, the wilds' travel,
  a dungeon's way in, a respawn), at world cleanup and exit; and at once, seen or not, when `rd.SquareDynRes` goes to 0, DLSS is chosen or
  TSR stops (DLSS asserts on a dynamic share). A change of town without a cover parks too. Paused is not a cover (the Escape menu would
  show the slow frames). Back in a band from parked it is on again at once (no arming: the mode is already 2 and the bound the static
  share). `rd.SquareDynResPark 0` is PR 1's rule.
- **Measured by the switches themselves** (`dynres_hitch_after2`, every change's frames 2 s before and 8 s after: `sqmap|chg` lines;
  Ashenreach's two slowest points, four ways each): leaving parked (the ease's start and the park) 0 to 1 frames over 80 ms in the 8 s
  after; leaving switched off (PR 1's) 3 to 77, the worst frame 645 ms; **coming back on from parked 2 to 81** (the worst 828 ms), while
  coming on after a full switch off had none. What differed: the engine's history of frames forgotten (`ResetHistory`, the plan's
  review's) while dynamic resolution was already Enabled. Three variants in the package (`dynres_unpark_*`, 24 returns each): the
  history kept, 0 to 3 slow frames a return; the park held as the ease leaves it (its least the rule's) with the history forgotten, 2
  to 69 (the stall again); both, 0 to 1. **Coming back from parked keeps the history** (`rd.SquareDynResUnparkReset 0`, the default;
  from off it is still forgotten, as the review asked), and the park stays pinned at the static share (`rd.SquareDynResParkHow 0`: drawn
  exactly as off). `-RDSquareDynResVars=<name>=<value>,...` (`square_fps.ps1 -SdrVars`) sets the rule's variables in a package.
- **The A/B's "off" waits** `-RDSquareMapOffWait` (12 s) after the rule last had values, so an off reading is the game without the rule,
  not the switch's slow seconds. New modes measure the leaving in place: "away" (`rd.SquareDynResAway 1`: the rule takes her as out of
  every band, eases and parks) and "awayoff" (the same with `rd.SquareDynResPark 0`: PR 1's switch off); the `dynout` line says parked.
- **The 15 slowest points, first pass** (`dynres_slow15a`, `_b`, modes off, on, away, off and the shares 50, 42, 35): the A/B's own
  "off" (`rd.SquareDynRes 0`) is the switch that slows the GPU, and its spell can outlast the 12 s wait by 20 s: at Graymourne facing 270
  "off" read 8.3 fps, s50 3.0, s42 4.7, s35 22.2; each way began with that switch (s35 to off: 17 to 66 frames over 80 ms). Its readings
  measured the switch, not the rule. The A/B's modes are "on,away" now (the shares after them): the rule is never Disabled between
  readings (only by the cover of a city's travel, before its first way), and the baseline is the parked rule, which draws the static
  share as off does (0.50 in every reading). Brokenspire's two points were from a town measured before its seed was fixed (`noon_4k`'s
  square at 45, -27; the fixed town's at -9, -102): the fixed town's two slowest are taken instead (19.5, -61.5 and 16.5, -94.5).
- **The 15 slowest points, second pass** (`dynres_slow15c`, `_d`, 2026-12-14: the 15 points, four ways each, the modes on, away and
  the shares 50, 42, 35; 60 readings a mode):

  | mode | mean fps | mean p95 | least | drawn |
  |---|---|---|---|---|
  | parked (as off) | 28.3 | 41 ms | 15.2 | 0.50 |
  | the rule on | 30.6 | 38 ms | 12.7 | 0.36 to 0.45 |
  | s50 | 28.1 | 41 ms | 12.5 | 0.50 |
  | s42 | 27.5 | 49 ms | 7.2 | 0.42 |
  | s35 | 33.4 | 36 ms | 23.8 | 0.35 |

  The parked rule reads as the fixed static share (28.3 against 28.1): the baseline draws as off. The rule lowers the share only as far
  as its 33.3 ms budget asks and holds about 30 fps (30.6; each city 26.3 to 32.2, +1.5 to +3.3 over parked); the fixed 35 % gives
  more (+5.1) at the softest picture everywhere. The fixed 42 % read slower than 50 % in every city but Brokenspire's equal (its least
  7.2 in Heaven): not explained by these lines (read straight after s50, from the same rule held at another share), left for PR 3's
  run to show again or not. The switches themselves: easing 0.8 frames over 80 ms in the 8 s after (64), parking 0.5, a share changed
  in place 2.9; a city's first on, straight after the loading cover's switch off, 1 to 26.
- **The pictures** (`dynres_shots_bs`, `_bs2`, Brokenspire's square, four ways, each mode): the first run's strips compared other
  places: she was pushed about 10 m by the square's people while a mode settled (its frame rates were of other views too), and bodies
  walked through the crop (0.18 of off at 42 %, 0.74 at 35 %). Now she is put back before a reading or a picture when more than 50 cm
  off her point (`sqmap|moved|...`, up to 3 times; 26 in the second run; the `ab` line's last field the cm she moved during the reading),
  and the report's crop is the busiest square of the whole picture that stayed the same in the most modes (each mode's picture
  against off's at 1/16 size, under 4 grey levels), a mode whose crop did not (a body before the camera, the boom against a stall's
  tarp: 3 of 16) marked and left out. The second run's still crops: on 0.92 of off (0.86 to 0.96), s42 0.99, s35 0.87 (0.69 to 1.09),
  and s50, which draws what off draws, 1.00 to 1.23: one crop moves by up to a fifth with nothing changed, so the full run's many
  ways are read as means. In the strips a slate roof reads the same at 42 % and softer, with streaks, at 35 %.
- **`884 dynres27`**: 10 m past the band and in the street 40 m beyond it reads parked (Enabled, the static share's least and most, the
  budget 1000, drawn at the static share); `rd.SquareDynResPark 0` there lets go and puts every value back; parked again, back in the
  square it is on; `rd.GoTo` lets go under the cover with the values put back. Run `sdr9` (2026-12-13) passed every check but one, and
  that one is a record now: the GPU's time with the rule against without (`gpu_lower_editor`), which the editor read at 40 to 290 ms for
  the same view from one reading to the next (four runs, `sdr6` to `sdr9`; a pair failed either way); the saving is the package's to
  measure (`square_fps.ps1 -AB`). Two checks of the frames drawn read the reading taken as the rule came on, before a slow editor had
  drawn one (`sdr8`: none drawn, the second after 10, all at 35 %): they read `on_later`, whose counts run from the same start.

## Found in PR 3: the full A/B and the decision

- **The full A/B** (`dynres_full1`: Ashenreach, Brokenspire, Graymourne; `dynres_full2`: Heaven, Kethrys Spire, Vel Morrath; 2026-12-14,
  the Shipping package of PR 2's merge, 4K, the game's defaults, noon, every 12 m, four ways, "on" then parked at each way; 1.6 hours a
  game): 831 ways, the rule faster in 727 (mean +1.5 to +3.5 fps a city, the GPU 1.7 to 4.6 ms a frame less). The points at 30 fps or
  more: Ashenreach 0 -> 56 %, Brokenspire 8 -> 69, Graymourne 0 -> 23, Heaven 12 -> 100, Kethrys Spire 6 -> 18, Vel Morrath 3 -> 74; the
  medians 3.7 to 5.1 fps higher; the area under 30 over the six from 28512 to 12960 sq m. 40 m beyond each band: parked, drawn at 50 %
  (6 of 6, and 6 of 6 in the share runs).
- **The fixed shares at each city's slowest point** (`dynres_shots_a`, `_b`, with `_bs2`): the share runs' first re-check file had
  points from a 6 m map; on the run's 12 m grid Graymourne's matched nothing, and the run skipped the city (`jobskip`). The second file
  took each city's slowest parked point from the full maps and passed `-Step 12`.
- **A change of the most share is a slow spell**: in those runs 4 of 28 readings after s50 -> s42 and 4 of 25 after a way's s35 -> the next
  way's on read the GPU at 1.3 to 2.9 times parked at a smaller share (Graymourne facing 270: on at 35 % 101 ms against parked 35 ms); after
  every other switch none (parked -> on: 0 of 829). The fixed shares move the most share the engine keeps its targets at; play never does
  (on and parked keep the static share). This is also PR 2's "s42 slower than s50": s42 always came straight after s50. The report counts
  every reading by the switch before it ("Slow spells after a switch").
- **How much softer** (`docs/square_dynres.md`, 47 strips): the still crops at 0.85 of parked (0.66 to 1.14, 45 crops); s50 against
  parked, the same share twice, 1.03 (0.97 to 1.23). Roofs, cobbles and the ground's needles lose their finest edges. At Kethrys Spire's
  slow point the rule at 35 % pictured softer than the fixed 35 %: the controller's moving share is not measured apart (`TODO.md`).
  Heaven's middle facing 180 pictured black (the camera in a piece): left out and said so.
- **The decision: `rd.SquareDynRes` 1 by default.** Every city's squares gain (the plan's measure: the share of points at 30 and the
  median), and the softness is the 15 % above with no artefact beyond it in the strips. `884 dynres27`'s first check is the default on
  (`default_on`) and the switch at 0 off (`off_at_0`); its `finally` puts the switch back as it found it.
- **The wilds and the dungeons in the package** (a Development package from the same cook, `builds\squaredev`, `perf_mistward.ps1
  -Only ... -Halls`, the default rule): the log says armed and on (1344 x 756 drawn) in Brokenspire's square, eased and parked on the way
  to the street, parked through the street, the home, the plains, the pine forests and the volcanoes, let go at the world's cleanup; the
  castle's and the fortress's halls have no `RDSQUAREDYNRES` line at all. The first on came 11 s after the town loaded, among its own first
  frames (the 3 s after it 175 ms a frame on average, one of 1.87 s): not told apart from the load.
- **The tests on the new default** (the editor built with it): `884 dynres27 -Light` (`sdr10`) every check, among them `default_on`;
  `888 dynres27w -Light` (`sdrw10`) and `868 dynres27d` (`sdrd10`) passed.
- **PR #260's review**: the default on reaches every older editor step in a square (the shimmer and thatch pans, the crowd's pictures, the density counts), measured at the static share: 884 and 888 run every step but the dynres ones with the switch at 0, those with the value the run found, and put it back after (884 clock27,dynres27, sdr11: found 1, default_on after clock27's 0). square_fps.ps1's help said the rule was off by default: a plain map run takes the game's default now, -DynRes 0 the earlier maps' setting.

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

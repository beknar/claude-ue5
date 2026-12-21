# The list of 2026-12-19: the heroes' animations, the world's looks and the squares (report)

The list ([improvements30.txt](improvements30.txt)) asked for the heroes' clips to be checked and fixed tick by tick in the
three.js viewer (the Warrior's blunt clips, her bow and crossbow, the Rogue's and the Martial Artist's rolls, the Rogue's
stabs, and the Warlock swinging the Warrior's own slashes), the shimmer on dark walls lit inside, the bobbing bushes and the
trees swaying in step, every wild house with a way in, Vel Morrath's floating block, `help rd.GoToBiome` naming the biomes,
and the squares' frame rates explained. The plan ([improvements30_plan.md](improvements30_plan.md)) split it into 14 PRs
(PRs 9 to 12 went in as one). Each one's own record, lessons and limits are under its "Done" in the plan. This page gathers
what was shown, what was not, and the package.

## The PRs

| PR | What it did | Switch (0: as before) | Shown by |
|---|---|---|---|
| 1 (#309) | The plan | | |
| 2 (#311) | The clips' audit: every clip of every hero measured on her skinned body at 30 a second (arms in her body, elbows and knees bent back, wrists, the upper arm pinched, a blunt weapon's grip, the bow's string) against her own idle, walk and run, the failing moments pictured in the three.js viewer | none | `hero_viewer_audit30.py`, `audit30_before.json` |
| 3 (#310) | `help rd.GoToBiome` names every biome the world has land of, wrapped at the console's width | `rd.Help30` | `888 help30` |
| 4 (#312) | The volcanoes' dead bushes and the boreal forest's heather no longer bob; the trees sway each in its own phase | `rd.Float30`, `rd.SwayPhase30` | `888 float30,sway30` |
| 5 (#313) | Every house the wilds lay has a way in and an inside (the hermit's hut at its full size, the scenery's five kinds of house laid as the places' houses) | `rd.Houses30` | `888 houses30` |
| 6 (#314) | Vel Morrath's floating block (list 26's chimney stack on the wrong ridge) seated on its roof; the wall towers' cone roofs and the bell towers' and forge stacks' tops on their walls | `rd.Supports30` | `884 float30s,float30cg` |
| 7 (#315) | The sparkle on dark walls lit inside was DLSS Ultra Performance's own preset L: preset M while it draws | `rd.Shimmer30` | `884 shimmer30,shimmer30v` |
| 8 (#316) | The squares' frame rates measured again, build against build; `-RDCvars`, `-ExecCmds`, `-GpuLog` | none | `docs/performance.md`'s "List 30" |
| 9-12 (#317) | The blunt weapons held by their haft with the head beyond the thumb; every hero's blunt clips, the bow and crossbow, the rolls and the stabs solved on her body frame by frame | none | `868 grip30,bluntclips29,bow30,roll30` |
| 13 (#318) | The Warlock swings the Warrior's own sword attacks (Attack_01, 03, 08 and the two-handed slash retargeted onto her) | none | `868 warlock30` |
| 14 | The Shipping package, the viewer exported again, the audit after; the Warlock's swords on the tower level and the hero menu too; the console's 2000 lines | none | `package_mistward.ps1 -Test`, `audit30_after.json` |

The test rounds play in the editor in a 1280 x 720 window of its own (`-Light`); the package's runs at the game's own settings.

## The package

The Shipping package with a full cook (`869` first) built: 39,831 MB in `builds\list30`. All 32 of
`package_mistward.ps1 -Test`'s runs passed, with no crash report, peak memory 7.6 to 15.3 GB:
- the menu, the town, the castle, every city and dungeon, the open fortress, the caves and the cave tower;
- the horse ride, the village, the tower level and Closed Structures;
- the display modes, the hero menu's textures and the console;
- list 29's biome runs, in the test's window: the volcanoes 99.6 frames a second, the marshes 124.3, the mountains and peaks
  148.4 (list 29's package: 95.4, 118.3, 144.1);
- Graymourne's frame rate over 5.5 minutes after the travel: 87.4 at its end, 90.2 with the volumetric fog off (list 29: 89.9
  and 88.4);
- the 20-minute walk in the wilds: 3.91 km, memory in use 11,722 then 11,591 MB, no hit points taken.

**The console run failed the first time**: `help`'s list of the `rd.` names pushed its own "> help" off the top. The game's
console kept 400 lines, and list 30 brought the `rd.` names to 400 (388 at list 29's end). It keeps 2000 now
(`RDConsole.cpp`; the lines are wrapped again only when they change), and the console run passed.

**The Warlock's old slashes were still cooked**: the viewer's export (from the cook's referenced set) still had her three
`AS_DarkCaster_Slash`. PR 13's stage had missed two maps the game ships: the tower level (`heaven_tower`: her start sword and
216 item fits, 30 of them two-handed) and the hero menu (its `RDHeroSelect`'s heroes, not a generator's). `981 warlock` takes
both now; read back on both maps, none left. The game was cooked again with them, and the runs those maps play were run again:
the cook again had 0 errors (39,830 MB), and the menu, the tower level ("Zenith Tower"), both hero-menu runs and the console passed, no crash report, peak memory 7.7 to 12.5 GB. `martial_arts` keeps 36 Warlock fits on her old slashes: no Warlock plays there, so the old clips are still cooked.

## The heroes' clips, before and after

The audit (PR 2) on every clip of every hero, the game's own export: list 29's cook before (`audit30_before.json`), list 30's
Shipping cook after (`audit30_after.json`, `922 --cooked` from the package's referenced set). A clip fails past her own idle,
walk and run plus a margin. The after audit has one measure the before did not (`wrist_comfort`, added by PRs 9 to 12); left
out of the counts below, so they compare.

| Hero | Clips failing, before -> after | The list's clips failing, before -> after | Still failing after |
|---|---|---|---|
| Warrior | 16 -> 14 | 7 -> 5 | B29 Smash2H, Swing2H, Thrust2H (the Troll's Maul's haft 10.7 cm; Swing2H also its elbow), W5 Bow, W5 Shoot |
| Warlock | 21 -> 21 | 7 -> 6 | B29 Smash2H, Swing2H, Thrust2H (the maul's haft), W5 Bow (the string 2.3 cm in, 1 frame), W5 Shoot, the Warrior's Attack_01 |
| Rogue | 21 -> 15 | 8 -> 2 | Shoot (arms in 2.4 cm, 2 frames), W5 Bow (3.3 cm, 1 frame) |
| Martial Artist | 16 -> 11 | 5 -> 0 | |
| Mage | 10 -> 10 | 0 -> 0 | |
| Summoner | 10 -> 10 | 1 -> 1 | Stab3 (a wrist twisted 100 degrees, 7 frames, as before: not on the list) |

- **Fixed by the measure**: the Rogue's and the Martial Artist's rolls (the knees bent back 135 to 138 degrees, 44 frames
  each: none now), the Rogue's stabs, the Martial Artist's stabs, the Warrior's B29 Smash, Swing, Thrust and the arms in her
  two-handed ones, the Warlock's B29 Smash and Thrust, every blunt weapon's grip but the maul's (43 cm across at her palm
  before: the head held), the Warrior's bow's string (6.4 cm in her) and her crossbow's twisted wrist.
- **The Warrior's B29 Swing2H** fails a measure it passed before: her elbow off its hinge 56 degrees past her idle's, 8 frames, and a wrist
  twisted 88 degrees in one. At its worst frame (0.867 s) both her hands are on the haft and her arms reach forward nearly
  straight (`audit30_list_shots`'s pictures from the front and three-quarters); an elbow that straight has no hinge to be off.
  Not judged a fault in the pictures; the measure's limit was not changed.
- **The crossbows (W5 Shoot)**: the Warrior's arm in her 5.2 cm (7 frames; 5.8 cm, 8 before), the Warlock's 7.6 cm (9; 7.2,
  11 before). In the Warlock's picture her left hand comes in against her chest as she raises it. **NOT FIXED**: PR #317's
  review linked the hands only where the clip holds the crossbow in both, and the raise and lowering keep the clip's own arms.
- **The Warlock's sword clips** are the Warrior's retargeted, and fail as the Warrior's do: the two-handed slash's wrist
  twisted 131 degrees (66 frames; the Warrior's own 127, 52 frames), Attack_01's elbow 50 degrees off (3 frames; the
  Warrior's 46, 1 frame). Attack_03 and 08 pass for both. Attack_01's reach 13 % past the Warrior's (`868 warlock30`) is
  **NOT FIXED** ([TODO.md](../TODO.md)).
- **The Troll's Maul's haft** is 10 to 13 cm across its whole run: the audit's 7.5 cm handle fails it at every frame of every
  two-handed blunt clip that holds it. `868 grip30` holds it to its run's least width by the profile's override (PR 9).

The viewer at http://127.0.0.1:8922/ (this machine only) is built from the same export: the six heroes, 216 clips, 72 weapon
meshes; its own check (`window.__heroview.check()`) holds every weapon within 0.12 cm of the game's pose in 28 checks.

## The frame rates

PR 8 measured the squares again in packages of lists 27, 28 and 29 at the user's settings (4K, DLSS Ultra Performance):
[performance.md's "List 30: the squares measured again"](performance.md). Graymourne's under 10 was list 27's (9.7) and is
gone (26.6 in list 29); Vel Morrath's 17:00 and Brokenspire's and Heaven's noon read 28 to 35 when first in a game. List 30's
own package was not measured at 4K: PR 7's preset M read no different in the editor's frames past their spread, its cost at 4K
NOT MEASURED. The package's frame rates above are its tests' own, in their window.

## Not shown, not done, not fixed

- **The long game's GPU slow spells (PR 8): NOT REPRODUCED.** An hour's game of every city and biome kept its power, clocks
  and memory; `perf_mistward.ps1 -GpuLog` records the next one.
- **The sparkle under preset M (PR 7)**: shown in Brokenspire (0.11 to 0.26 of preset L's), **NOT SHOWN** reliably in Vel
  Morrath (0.58 and 0.82). Not judged by the user's eye in play.
- **The bob itself (PR 4)**: measured by the plants' offset flag; not seen in pictures (noon's calm).
- **The support graph (PR 6)** still lists 127 to 168 groups a medieval city (mostly wall-hung torches, racks and nets), not
  looked at one by one.
- **The clips** still past a limit, above; the audit cannot see an arm inside the Mage's robe or the Summoner's coat, and its
  skinning is not checked against the game's (`GetSkinnedVertexPosition`): **NOT DONE**.
- **The Warlock's old slashes** stay in the project and the cook (`martial_arts`' fits): unused in play.
- Every open item is in [TODO.md](../TODO.md).

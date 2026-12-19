---
name: level-test
description: Run claude-ue5's scripted level tests (868 mistward_castle / caves / the hero menu, 884 Brokenspire and its cities, 888 the wilderness) by step names, in batches with the editor restarted between them, and read their records (test_<tag>.json's `failed` lists and pictures). Use to test a feature, check a fix, or write a new test step.
when_to_use: After a C++ build or a stage, to show a feature working (or failing with its switch off); when adding a step to 868/884/888; when a test's result must be read.
---

# Level tests

## The drivers

| Test | Driver | Typical call |
|---|---|---|
| mistward_castle and its copies | `pipeline\unreal\868_mistward_test.ps1 <steps> <tag> [max s] [level]` | `868 fountain26,anvil26 m1 3600 mistward_castle`; `... caves`; `... mistward_castle_select` |
| Brokenspire and its cities | `pipeline\unreal\884_brokenspire_test.ps1 <steps> <tag> [max s] -Light` | `884 town,dynres27 b1 9000 -Light` |
| the wilds | `pipeline\unreal\888_wilderness_test.ps1 <steps> <tag> [max s] -Light` | `888 scrub18,lod16 w1 7200 -Light` |

- `-Light` (884, 888) puts the editor on an empty level and plays in a 1280 x 720 window of its own. Without it the
  12 GB GPU ran out of memory.
- Quote a plan given through `-Command`: unquoted it arrives as an array ("scrub18 lod16", one unknown step).
- `step@arg+arg` passes arguments to one step (for example `gates18@3+7`).
- The record is `claude_ue5\SourceArt\<area>\test_<tag>.json` (brokenspire, wilderness, mistward). Read each
  step's `ok` and its `failed` list. A step names every false condition.

## A round

`${CLAUDE_SKILL_DIR}/scripts/run_round.ps1 -Tag a28 -Out <scratch dir> [-NoBuild] -Stages "script|args;..." -Runs
"888|steps|tag;884|steps|tag;868|steps|tag"` builds (editor closed), relaunches, runs the stages, then each run in a
freshly restarted editor. Its summary is `<Out>\<Tag>_summary.txt`, and `<Out>\<Tag>_done.txt` is written at the end.
Start it in the background and wait for the notification. A round of several runs takes hours. A run whose editor
went away (its last line "EDITOR GONE", or no editor left after it: a crash while play starts ends "PIE did not
start" or "arm failed"; UE 5.9 Preview's Lumen mesh-card assertion stopped 15 runs of the wilds) is run once more in a
restarted editor as `<tag>r` (`-Retry 0` runs none again). The crash folders are no sign: every play's handled ensures
write one. A crash that repeats is the run's own: read
`claude_ue5\Saved\Crashes\UECC-*\CrashContext.runtime-xml`'s call stack before calling it the engine's.

## Rules for running

- **Batches with restarts.** The whole wilds test in one session ran the machine out of memory. Restart the editor
  between batches. Run twenty-kind visits as two batches of ten. Tower steps end in the tower level, so run them
  last.
- **Never restart a run that was killed for memory without asking the user.**
- **Pictures need the play window drawn.** With the machine in use, `HighResShot`s were dropped. A run whose
  pictures are missing measured nothing: run it again. Look at every picture, not only the record.
- **New rules switched off for old steps.** A new collision or default changes older steps that measure something
  else. The harness runs them with the new switch at 0, as it does for the locks and the squares' dynamic
  resolution.
- The untracked `test_*.json` records from earlier rounds are left alone. A record committed with a PR replaces the one
  before it.

## Rules for writing a step

- **Measure the thing itself, not a number that stands for it.** A container's open value said nothing about where
  its lid was. Read the part's middle before and after.
- **Show the fault first.** Run the step with the rule's switch off and see it fail, then with it on. A probe that
  reads the unfixed case as fixed proves nothing.
- **Name every false condition** in `failed`, and record why a thing refused (a `Get...Why` hook), not only that it
  refused.
- **Restore in `finally`** every console variable, hidden actor, opened map or menu the step set.
- **Compare like with like.** Compare frame rates with and without in one session, in one place, after the chunks or
  town are made. Read memory twice before blaming a change.
- **Put her where she can stand**: dry, gentle ground, her movement stopped after a `put`. A picture point needs
  room: stand in the street, not inside a building.
- **Python sees only UPROPERTYs and UFUNCTIONs.** It drops the `b` prefix (and `In`). Names drop "Kismet"
  (`unreal.MaterialLibrary`). `unreal.Rotator`'s order is roll, pitch, yaw: name them.
- Add the step to the test's `STEPS` dict and to the level's document, and record what is still untested in `TODO.md`.

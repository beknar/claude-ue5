---
name: improvement-list-to-prs
description: Turn one of the user's improvement lists (docs/improvementsNN.txt, or a pasted list) into a plan MD in docs/, review the plan, then deliver it as a PR a piece in an efficient order, with a test step for every feature, a code review per PR, a merge, and the Shipping package at the end. Use when the user hands over a list with "break up these changes ... create a PR for reasonably sized portions ... build the shipping binary".
when_to_use: The user pastes or names an improvement list and asks for a plan, PRs and a Shipping build; or a session resumes such a plan from its plan MD.
---

# An improvement list to merged PRs

The user's standing process (lists 9 to 28). The plan MD is the resume point: a session that is cut resumes from it, so
every state change is written there.

## 1. Read before planning

- Read the list whole. A line cut off or ambiguous is read as the sentence before it implies, and the plan says how it
  was read. Ask once, together, only for real forks (a user choice, not an implementation detail).
- Read `CLAUDE.md` and the area's `.claude/rules/<area>.md` for every area the list touches. Running a script from the
  shell does not load a rules file: read it.
- Survey the code the list changes before writing the plan. Delegate broad surveys to an Explore agent with exact
  questions (files, functions, switches, test steps); keep the conclusions, not the file dumps.
- Write the plan's "What the code does now" section from that survey, numbered, with `file:line` references.

## 2. The plan MD (`docs/improvementsNN_plan.md`)

Follow `reference/plan_template.md`. It has:

- a one-paragraph summary of the list's areas;
- the work's frame: a PR a piece, each written in a worktree of its own (`E:\code\claude-ue5-lNN<x>`) when PRs can be
  written in parallel, tested on an integration branch in the main tree (one editor at a time), merged by itself;
- code locations (`RD/RDListNN*.cpp`, the stage `9xx_improvementsNN.py <part>`, Blender scripts
  `pipeline/blender_numpy/*NN*.py`);
- the tests: `884 ... -Light`, `888 ... -Light`, `868` steps, each listing its false conditions by name in `failed`;
  every fix first shown failing with its switch off (`rd.<Name>NN 0` puts the old rule back);
- "What the code does now";
- one section per PR: what it does, its switch, its stage, its test, its measure, and what "done" means;
- the order, and which PRs run side by side (PRs that edit the same files, for example `PlanTown`, go one after the
  other);
- the review.

## 3. Review the plan

Spawn a reviewer agent with the plan and the list (not your conclusions about it). Ask it to find: items of the list
not covered, PRs too big or too small, order conflicts (shared files), tests that measure a stand-in instead of the
thing, switches missing, risky assumptions about the engine. Fold its findings into the plan and record them in its
"review" section. Commit the plan as the first PR (docs only) and merge it.

## 4. Each PR

1. Branch from `main` (or the integration branch) in a worktree for parallel writing: writer agents get the plan's PR
   section, the rules files to read, and "no editor: I build and test". You alone run the editor.
2. Build with the editor closed (`pipeline\build_cpp.ps1`), run the stage, run the test steps (the `level-test`
   skill). Read every `failed` list and every picture a step takes.
3. A claim is only what a test, recording or frame showed. What could not be shown is written NOT SHOWN / NOT FAST /
   NOT FIXED in the plan, the report and `TODO.md`, and kept behind its switch.
4. Update the docs in the same PR: `CLAUDE.md`'s stage ranges, the level's `docs/levels/<level>.md`, the area's rules
   file (new lessons, short, in the file's voice), `TODO.md`, and the plan's PR section ("**Done** (round x): ...").
5. Commit specific files only (never `Content/`, `.uasset`, media; never the local `claude_ue5.uproject` workaround),
   with a message ending in the session's attribution lines; write the message to a file and `git commit -F`.
6. Open the PR (`gh pr create`), its body ending with the attribution lines. Review it with the `code-review` skill
   (medium) or a review agent given the diff, fix what is real, push, merge when `MERGEABLE CLEAN`.
7. Pull `main` into the next branches; resolve test-file conflicts by keeping both sides' steps.

## 5. The end

- The last PR builds the Shipping package (the `package-and-measure` skill): `869`, the full cook,
  `package_mistward.ps1 -Test` into `builds\listNN`, and the measures the list asked for.
- Report to the user: what each PR did and showed, what is NOT SHOWN, where the Shipping exe is, what is left
  uncommitted, and any open question.
- Save a project memory for the plan (delivered date, PR numbers, build folder, the user's choices).

## Don't

- Don't stop between PRs to ask "continue?": the user's instruction is to finish the plan's last PR.
- Don't commit or push anything outside the plan's PRs unless asked.
- Don't run two editors; don't take full-desktop screenshots.

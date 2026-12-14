# The list of YYYY-MM-DD: plan (`docs/improvementsNN.txt`)

The list has N items in M areas:

- **Area:** what the user asked, in a sentence.

The plan follows the lists before it:

- **Work:** a PR a piece, each written in a worktree of its own (`E:\code\claude-ue5-lNN<x>`), tested on an integration
  branch in the main tree (`lNN-int`, one editor at a time), then merged by itself.
- **Code:** C++ in `RD/RDListNN*.cpp`; the stage `9xx_improvementsNN.py <part>`; Blender scripts
  `pipeline/blender_numpy/*NN*.py`.
- **Tests:** `884 ... -Light`, `888 ... -Light` and `868` steps, each listing its false conditions by name (`failed`).
  Every fix is first shown failing with its switch off (`rd.<Name>NN 0` puts back the old rule).
- **How the list was read:** any line read one way of several, and why.

## What the code does now (read before the plan was written)

1. **Topic:** what exists, with `file:line`.

## The plan's PRs

The PRs are ordered by what touches what. PRs that change the same files go one after the other.

### PR 1: title (stage; C++ file)

Its test is `888 stepNN -Light`.

- **What:** ...
- **Switch:** `rd.NameNN` (0: the rule before).
- **The test:** what it measures (the thing itself, not a stand-in) and its pictures.
- **The measure:** frames or memory with and without, if the PR can cost.

### PR last: the Shipping package and the measures

## The order

1. PR 1 (alone: it changes X).
2. PRs 2 and 3 side by side (no shared files).

## The review

- Finding, and what the plan changed for it.

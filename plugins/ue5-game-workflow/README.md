# ue5-game-workflow

A Claude Code plugin with this repository's workflows as skills, and hooks that enforce the rules `CLAUDE.md` writes
down. It is made for claude-ue5. Its scripts and paths assume this repository's layout (`pipeline/`,
`claude_ue5/`) and a Windows machine with UE 5.9.

## Skills

| Skill | What it does |
|---|---|
| `improvement-list-to-prs` | An improvement list to a plan MD in `docs/`, a review, a PR a piece, a test step for each feature, a code review, a merge, and the Shipping package at the end (with `reference/plan_template.md`). |
| `editor-session` | One editor only: launch past the "Wait for ZenServer?" dialog, ping the Python node with `-cmatch "^NODE"`, quit, restart, build the C++ module with the editor closed, `obj gc` (`scripts/editor.ps1`). |
| `level-test` | The `868` / `884` / `888` tests by step names, batched with restarts (`scripts/run_round.ps1`), their records' `failed` lists, and the rules for writing a step. |
| `package-and-measure` | `869`, the full cook and `package_mistward.ps1 -Test`, the Shipping exe alone after a code-only change, `perf_mistward.ps1` / `square_fps.ps1` and their docs. |
| `ui-art` | Interface art with FLUX on the LAN InvokeAI server (`rdm4_ui_gen.py`, `rdm4_ui_cut.py`), every contact sheet checked for marks and backdrops. |
| `sound-by-measurement` | Sounds chosen by name and measurement (`rdc_sound_prep.py`), verified by the game's own recordings (`799`, `rdc_sound_check.py`, submix on / off). |

## Hooks (`hooks/guard.py`)

- **PreToolUse, Bash and PowerShell:**
  - refuses to launch `UnrealEditor.exe` while an editor runs;
  - refuses full-desktop screenshot commands;
  - refuses `git add` of `Content/`, `.uasset` / `.umap`, media, models, archives, `Saved/`, `Intermediate/`,
    `builds/`, `renders/` or the DLSS plugin, and refuses `git add -A` / `.`. The `docs/images/` pictures and
    `ai models/*.glb` are allowed.
- **PostToolUse, Write, Edit, Bash and PowerShell:** warns when a `.py` file written (or named by the command) starts with a UTF-8 BOM.

Each command is cut into its simple commands outside quotes (at `;`, `&&`, `|`, newlines, with line continuations
joined), and each one is judged on its own. A `git add` inside a commit message, or a word in a search pattern, is not
refused. The known limit: a launch through a variable (`$e = '...UnrealEditor.exe'; Start-Process $e`) is not seen.
A guard that fails for any reason lets the call through. The hooks rely on Claude Code substituting
`${CLAUDE_PLUGIN_ROOT}` (Git Bash runs them on this machine). With a missing script, Python exits 2, and a PreToolUse
exit 2 would refuse every command.

## Install

From the repository's root, in the shell:

```
claude plugin marketplace add .
claude plugin install ue5-game-workflow@beknar-ue5
```

Or in a session: `/plugin marketplace add E:\code\claude-ue5`, then `/plugin install ue5-game-workflow@beknar-ue5`.
Use `/reload-plugins` after editing the plugin.

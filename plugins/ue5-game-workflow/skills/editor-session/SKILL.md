---
name: editor-session
description: Start, stop, restart or rebuild the Unreal editor for claude-ue5 safely (one editor only, past the "Wait for ZenServer?" dialog, its Python node pinged), build the C++ module with the editor closed, run `obj gc`, and leave the editor usable. Use before any editor work, stage, test or C++ build in this repository.
when_to_use: Any task that needs the editor running, closed (C++ builds, packaging), restarted between test batches, or checked; also when ue_exec says no remote node.
---

# The editor's session

Every editor task in this repository starts here. Each rule below cost hours once.

## The script

`${CLAUDE_SKILL_DIR}/scripts/editor.ps1 <status|launch|quit|restart|build|gc>` (PowerShell):

- `status`: the process, its window title and whether ue_exec's node answers.
- `launch`: refuses while any `UnrealEditor` process runs, starts the editor on `claude_ue5.uproject`, answers the
  "Wait for ZenServer?" dialog No, and waits for the node.
- `quit`: `unreal.SystemLibrary.quit_editor()` through ue_exec, retried while the editor is busy, until no process is
  left. It never kills the editor by force.
- `restart`: quit then launch, for example between test batches.
- `build`: quit, stop the crash reporter, `pipeline\build_cpp.ps1`, launch.
- `gc`: `obj gc` in the editor.

Run long launches and builds in the background and wait for the notification. Don't poll them.

## Rules

- **One editor only.** Check `Get-Process UnrealEditor` before launching. Ping with ue_exec's `--ping` and match
  `-cmatch "^NODE"`. A case-insensitive "NODE" matched "no remote nodes found", a second editor was started, and
  remote commands went to either editor. The plugin's hook refuses a launch while one runs.
- **Never a bare `Start-Process UnrealEditor.exe`.** It can sit at the ZenServer dialog for 45 minutes. If a launch
  seems slow, read the window title (`(Get-Process UnrealEditor).MainWindowTitle`). Don't take a screenshot.
- **C++ builds need the editor closed.** `pipeline\build_cpp.ps1` points UnrealBuildTool at a stand-in NETFXSDK
  (no .NET Framework SDK is installed). Unity builds merge .cpp files, so file-local helpers need a module prefix.
  A C++ file changed while a background build runs may be compiled half old: build again before trusting a run.
- **`obj gc` before new work and after closing a level** (`collectgarbage` does nothing).
- **Python in the editor:** `python pipeline\blender_numpy\ue_exec.py <script.py> [args]`, or `-c "code"`. Scripts
  run in a fresh namespace. Scripts that leave a tick callback set `__keep__ = True`. Write .py files UTF-8 without
  a BOM. The plugin's hook warns on a BOM.
- **Memory:** GPU and committed memory climb with every play session. Restart the editor every few sessions, before
  a final run and after a stage that loads `brokenspire`. Don't restart a run that was killed for memory without
  asking the user.
- **A launcher update can stop the editor.** A Fab plugin BuildId mismatch makes it exit at every launch
  ("Incompatible or missing module: Fab"). The local workaround is Fab disabled in `claude_ue5.uproject`. Never
  commit that change.
- **Leave it usable.** End on a playable level (not a `*_Cine` copy) with play stopped, started without
  `-deterministicaudio`.
- **Stop only what you started.** Never kill the user's editor or other programs. If the editor hangs, say so.

## Reading results

- The editor's own errors are in `claude_ue5/Saved/Logs/claude_ue5.log`. Read it after a crash or a refused
  setting.
- A crash leaves `CrashReportClientEditor` running. Stop it only if this session started the editor that crashed.

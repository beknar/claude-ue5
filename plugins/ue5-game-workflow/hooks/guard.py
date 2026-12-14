"""The plugin's hooks: rules of this repository that were only written down, enforced.

    python guard.py pre    PreToolUse on Bash / PowerShell: stdin is the hook's JSON.
        - refuses to launch UnrealEditor.exe while an UnrealEditor process runs (two editors on one project sent
          remote commands to either one: CLAUDE.md, "Never run two editors on the project");
        - refuses full-desktop screenshots (one exposed private windows: CLAUDE.md's Safety);
        - refuses `git add` of Content/, .uasset / .umap, media, archives, Saved/ Intermediate/ builds/ renders/,
          the DLSS plugin, and `git add -A` / `.` / `--all` (the public repository is source only; the gallery
          pictures under docs/images/ are allowed).
    python guard.py post   PostToolUse on Write / Edit: warns when a .py file starts with a UTF-8 BOM (the editor's
        Python rejects it).

Any error inside the guard lets the call through (exit 0): a broken guard must not stop the work.
"""
import json
import os
import re
import shlex
import subprocess
import sys

MEDIA = {".png", ".jpg", ".jpeg", ".tga", ".exr", ".hdr", ".psd", ".webp", ".bmp", ".tif", ".tiff", ".dds",
         ".mp4", ".mov", ".mkv", ".avi", ".webm", ".gif", ".wav", ".ogg", ".mp3", ".flac", ".m4a",
         ".fbx", ".obj", ".blend", ".glb", ".gltf", ".abc", ".usd", ".usdz",
         ".zip", ".7z", ".rar", ".tar", ".gz", ".pak", ".utoc", ".ucas"}
NEVER_DIRS = ("content/", "saved/", "intermediate/", "deriveddatacache/", "builds/", "renders/", "binaries/",
              "plugins/dlss/", "plugins/streamlinengxcommon/", "old models/")
ALLOWED_MEDIA_PREFIX = ("docs/images/",)
ALLOWED_GLB_PREFIX = ("ai models/",)


def deny(reason):
    print(json.dumps({"hookSpecificOutput": {"hookEventName": "PreToolUse", "permissionDecision": "deny",
                                             "permissionDecisionReason": reason}}))
    sys.exit(0)


def editor_running():
    try:
        out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq UnrealEditor.exe", "/NH"], capture_output=True,
                             text=True, timeout=10).stdout
        return "UnrealEditor.exe" in out
    except Exception:
        return False


LAUNCH = re.compile(r"(start-process|\bstart\b|invoke-item|&)\s*[^;\n|]*unrealeditor\.exe"
                    r"|unrealeditor\.exe[\"']?\s+[\"']?[^\s;|]*\.uproject", re.I)
SCREENSHOT = re.compile(r"copyfromscreen|primaryscreen|virtualscreen|imagegrab\.grab|pyautogui\.screenshot"
                        r"|\bmss\s*\(|savescreenshot|screencapture|snippingtool|screensketch|printwindow", re.I)
GIT_ADD = re.compile(r"\bgit(?:\s+-C\s+(?:\"[^\"]*\"|'[^']*'|\S+))?\s+add\b([^;&|\n]*)", re.I)


def bad_path(p):
    q = p.strip().strip("\"'").replace("\\", "/")
    while q.startswith("./"):
        q = q[2:]
    low = q.lower()
    # paths may be given from the repository root or from inside claude_ue5/
    rel = low[len("claude_ue5/"):] if low.startswith("claude_ue5/") else low
    for d in NEVER_DIRS:
        if rel.startswith(d) or ("/" + d) in ("/" + rel):
            return f"{q}: {d.rstrip('/')} is never committed (the public repository is source only)"
    if rel.endswith(".uasset") or rel.endswith(".umap"):
        return f"{q}: .uasset / .umap are never committed"
    ext = os.path.splitext(rel)[1]
    if ext in MEDIA:
        if ext in (".jpg", ".jpeg", ".png") and low.startswith(ALLOWED_MEDIA_PREFIX):
            return None
        if ext == ".glb" and low.startswith(ALLOWED_GLB_PREFIX):
            return None
        return f"{q}: media, models and archives are never committed (allowed: docs/images/ pictures, ai models/*.glb)"
    return None


def check_git_add(cmd):
    for m in GIT_ADD.finditer(cmd):
        args = m.group(1)
        try:
            toks = shlex.split(args, posix=False)
        except ValueError:
            toks = args.split()
        paths = []
        for t in toks:
            if t in ("-A", "--all", "--no-ignore-removal"):
                return "git add -A / --all stages everything: add specific files"
            if t.startswith("-"):
                continue
            if t.strip("\"'") in (".", "*", ":/", "./"):
                return "git add . stages everything: add specific files"
            paths.append(t)
        for p in paths:
            why = bad_path(p)
            if why:
                return why
    return None


def pre(data):
    cmd = (data.get("tool_input") or {}).get("command") or ""
    if not cmd:
        return
    if SCREENSHOT.search(cmd):
        deny("Full-desktop screenshots are refused (one exposed private windows). Use the editor viewport's "
             "HighResShot, Movie Render Queue frames or a SceneCapture2D (pipeline/unreal/capture.py).")
    if LAUNCH.search(cmd) and "unrealeditor-cmd" not in cmd.lower() and editor_running():
        deny("An UnrealEditor process is already running: never run two editors on the project. Check "
             "`Get-Process UnrealEditor`, quit it through ue_exec (quit_editor) or use the editor-session skill's "
             "restart script.")
    why = check_git_add(cmd)
    if why:
        deny("Refused by the source-only rule: " + why + ". See CLAUDE.md's Git section.")


def post(data):
    ti = data.get("tool_input") or {}
    path = ti.get("file_path") or ti.get("path") or ""
    if not path.lower().endswith(".py") or not os.path.isfile(path):
        return
    with open(path, "rb") as f:
        head = f.read(3)
    if head == b"\xef\xbb\xbf":
        sys.stderr.write(f"{path} starts with a UTF-8 BOM: the editor's Python rejects it. Write it again without "
                         "the BOM (UTF-8 without BOM).\n")
        sys.exit(2)


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "pre"
    try:
        data = json.loads(sys.stdin.read() or "{}")
    except Exception:
        return
    try:
        (pre if mode == "pre" else post)(data)
    except SystemExit:
        raise
    except Exception:
        return


if __name__ == "__main__":
    main()

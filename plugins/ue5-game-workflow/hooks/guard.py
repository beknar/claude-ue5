"""The plugin's hooks: rules of this repository that were only written down, enforced.

    python guard.py pre    PreToolUse on Bash / PowerShell: stdin is the hook's JSON.
        - refuses to launch UnrealEditor.exe while an UnrealEditor process runs (two editors on one project sent
          remote commands to either one: CLAUDE.md, "Never run two editors on the project");
        - refuses full-desktop screenshots (one exposed private windows: CLAUDE.md's Safety);
        - refuses `git add` / `git stage` of Content/, .uasset / .umap, media, archives, Saved/ Intermediate/ builds/
          renders/, the DLSS plugin, and `git add -A` / `.` / `--all` (the public repository is source only; the
          pictures under docs/images/ and `ai models/*.glb` are allowed).
    python guard.py post   PostToolUse on Write / Edit (the file written) and on Bash / PowerShell (every .py the
        command names): warns when a .py file starts with a UTF-8 BOM (the editor's Python rejects it; Windows
        PowerShell's `Set-Content -Encoding utf8` writes one).

The command is cut into its simple commands (outside quotes, at ; & | and newlines, line continuations joined) and each
is judged on its own: a `git add` inside a commit message or a word inside a search pattern is not an action.
Known limit: a launch through a variable (`$e = '...UnrealEditor.exe'; Start-Process $e`) is not seen.
Any error inside the guard lets the call through (exit 0): a broken guard must not stop the work.
"""
import json
import os
import re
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
EVERYTHING = {".", "./", ".\\", "*", ":/", ":", "-A", "--all", "--no-ignore-removal"}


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


def segments(cmd):
    """The simple commands of a shell line: split at ; & | and newlines outside quotes; here-strings dropped."""
    cmd = re.sub(r"@'.*?\n'@", "''", cmd, flags=re.S)
    cmd = re.sub(r'@".*?\n"@', '""', cmd, flags=re.S)
    cmd = re.sub(r"`\r?\n", " ", cmd)
    cmd = re.sub(r"\\\r?\n", " ", cmd)
    out, cur, q, i = [], [], None, 0
    while i < len(cmd):
        c = cmd[i]
        if q:
            cur.append(c)
            if c == q:
                q = None
        elif c in "'\"":
            q = c
            cur.append(c)
        elif c in ";|\n\r":
            out.append("".join(cur)); cur = []
        elif c == "&" and i + 1 < len(cmd) and cmd[i + 1] == "&":
            out.append("".join(cur)); cur = []; i += 1
        else:
            cur.append(c)
        i += 1
    out.append("".join(cur))
    return [s.strip() for s in out if s.strip()]


def tokens(s):
    return [m.group(0) for m in re.finditer(r"\"[^\"]*\"|'[^']*'|\S+", s)]


def unq(t):
    return t[1:-1] if len(t) >= 2 and t[0] == t[-1] and t[0] in "'\"" else t


GIT = re.compile(r"^git(?:\s+(?:-[Cc]\s+(?:\"[^\"]*\"|'[^']*'|\S+)|--\S+))*\s+(add|stage)\b(.*)$", re.I | re.S)


def repo_rel(p, base, root):
    """The path as the repository sees it (forward slashes, from its root) when it lies inside it."""
    q = unq(p).replace("\\", "/")
    try:
        a = os.path.normpath(os.path.join(base, q))
        if root and os.path.normcase(a).startswith(os.path.normcase(os.path.normpath(root)) + os.sep):
            return os.path.relpath(a, root).replace("\\", "/")
    except Exception:
        pass
    while q.startswith("./"):
        q = q[2:]
    return q


def bad_path(q):
    low = q.lower()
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


def check_git_add(seg, cwd):
    m = GIT.match(seg)
    if not m:
        return None
    pre = seg[:m.start(1)]
    base = cwd
    c = re.search(r"\s-C\s+(\"[^\"]*\"|'[^']*'|\S+)", pre)
    if c:
        base = os.path.join(cwd, unq(c.group(1)))
    try:
        root = subprocess.run(["git", "-C", base, "rev-parse", "--show-toplevel"], capture_output=True, text=True,
                              timeout=10).stdout.strip()
    except Exception:
        root = ""
    after_dd = False
    for t in tokens(m.group(2)):
        u = unq(t)
        if not after_dd:
            if u == "--":
                after_dd = True
                continue
            if u in EVERYTHING or (re.match(r"^-[A-Za-z]+$", u) and "A" in u):
                return "`git add -A` / `.` / `--all` stages everything: add specific files"
            if u.startswith("-"):
                continue
        elif u in EVERYTHING:
            return "`git add -- .` stages everything: add specific files"
        why = bad_path(repo_rel(u, base, root))
        if why:
            return why
    return None


LAUNCH = re.compile(r"^(?:start-process(?:\s+-filepath)?|start|invoke-item|&|\.)?\s*[\"']?[^\"'\s]*unrealeditor\.exe[\"']?(?:\s|$)",
                    re.I)
SCREENSHOT = re.compile(r"\.copyfromscreen\s*\(|imagegrab\.grab\s*\(|pyautogui\.screenshot\s*\(|\bmss\s*\(\s*\)\s*\.\s*(?:grab|shot)"
                        r"|^(?:nircmd(?:\.exe)?\s+savescreenshot|screencapture\b|snippingtool\b)", re.I)


def pre(data):
    cmd = (data.get("tool_input") or {}).get("command") or ""
    if not cmd:
        return
    cwd = data.get("cwd") or os.getcwd()
    for seg in segments(cmd):
        if SCREENSHOT.search(seg):
            deny("Full-desktop screenshots are refused (one exposed private windows). Use the editor viewport's "
                 "HighResShot, Movie Render Queue frames or a SceneCapture2D (pipeline/unreal/capture.py).")
        if LAUNCH.search(seg) and editor_running():
            deny("An UnrealEditor process is already running: never run two editors on the project. Check "
                 "`Get-Process UnrealEditor`, quit it through ue_exec (quit_editor), or use the editor-session "
                 "skill's editor.ps1 restart.")
        why = check_git_add(seg, cwd)
        if why:
            deny("Refused by the source-only rule: " + why + ". See CLAUDE.md's Git section.")


def bom_paths(data):
    ti = data.get("tool_input") or {}
    if data.get("tool_name") in ("Write", "Edit", "MultiEdit", "NotebookEdit"):
        p = ti.get("file_path") or ti.get("path") or ""
        return [p] if p else []
    cmd = ti.get("command") or ""
    cwd = data.get("cwd") or os.getcwd()
    found = []
    for m in re.finditer(r"\"([^\"]+\.py)\"|'([^']+\.py)'|([^\s\"'(),;=]+\.py)\b", cmd):
        p = next(g for g in m.groups() if g)
        found.append(p if os.path.isabs(p) else os.path.join(cwd, p))
    return found


def post(data):
    bad = []
    for p in bom_paths(data):
        if not p.lower().endswith(".py") or not os.path.isfile(p):
            continue
        with open(p, "rb") as f:
            if f.read(3) == b"\xef\xbb\xbf":
                bad.append(p)
    if bad:
        sys.stderr.write("These .py files start with a UTF-8 BOM, which the editor's Python rejects: " + ", ".join(bad) +
                         ". Write them again as UTF-8 without a BOM ([IO.File]::WriteAllText(path, text, "
                         "(New-Object Text.UTF8Encoding $false)) in PowerShell).\n")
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
    try:
        main()
    except SystemExit as e:
        sys.exit(e.code if e.code in (0, 2) else 0)
    except BaseException:
        sys.exit(0)

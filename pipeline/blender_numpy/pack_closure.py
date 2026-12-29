"""Bring only what is named of a downloaded pack into the project's Content (ignored, never committed): each seed asset and everything it names, asset by asset.

    python pack_closure.py <json> [dry]      the json's "packs": [{"cache": "<folder of the launcher's vault cache>", "seeds": ["/Game/...", ...], "leave": "<regex of assets left out>"}]

An asset names what it needs in its name table as /Game/... paths: those are read from the file, no editor needed. A file already in Content is never written over. Run it
with the editor closed, or restart it after. The cache's root is RD_VAULT, or the asset library's vault cache."""
import json, os, re, shutil, sys

HERE = os.path.dirname(os.path.abspath(__file__)); CONTENT = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "Content"))
VAULT = os.environ.get("RD_VAULT", r"I:\game assets\3d fab library data cache\VaultCache")
NAME = re.compile(rb"/Game/[A-Za-z0-9_/\-]+")


def file_of(root, path):
    p = os.path.join(root, *path[len("/Game/"):].split("/"))
    for e in (".uasset", ".umap"):
        if os.path.isfile(p + e): return p + e
    return None


def main():
    d = json.load(open(sys.argv[1], encoding="utf-8")); dry = "dry" in sys.argv[2:]; total = 0
    for pk in d["packs"]:
        root = os.path.join(VAULT, pk["cache"], "data", "Content"); assert os.path.isdir(root), root
        leave = re.compile(pk.get("leave") or r"(?!)"); todo = list(pk["seeds"]); seen = set(); copied = kept = size = 0; missing = []; lost = set()
        while todo:
            a = todo.pop()
            if a in seen: continue
            seen.add(a); f = file_of(root, a)
            if not f:
                if a in pk["seeds"]: missing.append(a)
                elif not file_of(CONTENT, a): lost.add(a)          # (named by an asset, in the pack nowhere and in the project neither: a name of its own table, or a thing it needs)
                continue
            if f.endswith(".umap") or (leave.search(a) and a not in pk["seeds"]): continue
            todo += [m.decode() for m in set(NAME.findall(open(f, "rb").read()))]
            for g in (f, os.path.splitext(f)[0] + ".uexp", os.path.splitext(f)[0] + ".ubulk"):
                if not os.path.isfile(g): continue
                to = os.path.join(CONTENT, os.path.relpath(g, root))
                if os.path.exists(to): kept += 1; continue
                size += os.path.getsize(g); copied += 1
                if not dry: os.makedirs(os.path.dirname(to), exist_ok=True); shutil.copyfile(g, to)
        assert not missing, (pk["cache"], "seeds not in the pack", missing); total += size
        print(f"{pk['cache']}: {copied} files {'to copy' if dry else 'copied'} ({size / 1e9:.2f} GB), {kept} already there" + (f"; {len(lost)} names found nowhere: {sorted(lost)[:12]}" if lost else ""))
    print(f"all: {total / 1e9:.2f} GB")


main()

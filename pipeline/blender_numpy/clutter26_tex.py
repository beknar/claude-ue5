"""The list of 2026-12-09, PR 5: the clutter's decal masks no pack has, painted by FLUX on the LAN's InvokeAI and made masks.

    python clutter26_tex.py [<tex26_art.json> [<out_dir>]] [--seeds N] [--pick name=seed,...] [--post-only]

Defaults: claude_ue5/SourceArt/list26/tex26_art.json and claude_ue5/SourceArt/list26/tex26 (ignored by git: no picture is committed).
  1. rdm4_ui_gen.py (its queue and download code, run as it is) paints `seeds` pictures of each element into <out>/raw/.
  2. Each element's pick (the seed asked with --pick, else the picture whose mask has the most soft middle and the least at its edges) is
     made a grey mask: luminance, a blur, a gamma, its border faded to black over `edge` of its size (a decal's box must never show),
     its levels stretched to 0..1, written as <out>/<name>.png (8-bit grey), and a contact sheet <out>/contact26.png of every candidate.
  3. <out>/tex26.json records the picks, their seeds and their measures (975 decals imports <name>.png).
Needs numpy and Pillow (the amv-maker venv on this machine). --post-only skips the server.
"""
import json, os, subprocess, sys
import numpy as np
from PIL import Image, ImageFilter, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
args = sys.argv[1:]


def opt(name, default=None, flag=False):
    if name in args:
        i = args.index(name)
        if flag:
            del args[i]; return True
        v = args[i + 1]; del args[i:i + 2]; return v
    return default


SEEDS = opt("--seeds"); PICK = opt("--pick", ""); POST_ONLY = opt("--post-only", False, True)
SPEC = os.path.abspath(args[0]) if len(args) > 0 else os.path.join(ROOT, "claude_ue5", "SourceArt", "list26", "tex26_art.json")
OUT = os.path.abspath(args[1]) if len(args) > 1 else os.path.join(ROOT, "claude_ue5", "SourceArt", "list26", "tex26")
D = json.load(open(SPEC, encoding="utf-8"))
os.makedirs(OUT, exist_ok=True)

if not POST_ONLY:
    cmd = [sys.executable, os.path.join(HERE, "rdm4_ui_gen.py"), SPEC, OUT]
    if SEEDS: cmd += ["--seeds", SEEDS]
    print("clutter26_tex:", " ".join(cmd), flush=True)
    r = subprocess.run(cmd)
    if r.returncode != 0: sys.exit("clutter26_tex: rdm4_ui_gen.py failed (%d)" % r.returncode)

RAW = os.path.join(OUT, "raw")
picks = dict(kv.split("=", 1) for kv in PICK.split(",") if "=" in kv)


def to_mask(path, post):
    """a grey mask from a picture: luminance, blurred, a gamma, the border faded to black, the levels stretched"""
    im = Image.open(path).convert("L")
    if post.get("blur", 0) > 0: im = im.filter(ImageFilter.GaussianBlur(post["blur"]))
    a = np.asarray(im, dtype=np.float32) / 255.0
    lo, hi = np.percentile(a, 2), np.percentile(a, 99.5)
    a = np.clip((a - lo) / max(hi - lo, 1e-3), 0.0, 1.0) ** float(post.get("gamma", 1.0))
    h, w = a.shape
    e = max(float(post.get("edge", 0.15)), 0.02)
    yy, xx = np.mgrid[0:h, 0:w]
    d = np.minimum(np.minimum(xx, w - 1 - xx) / w, np.minimum(yy, h - 1 - yy) / h)
    fade = np.clip(d / e, 0.0, 1.0)
    fade = fade * fade * (3 - 2 * fade)
    return a * fade


def score(m):
    """the middle's mean over the border's (a shape that sits in the box), and its coverage between 15 and 60 %"""
    h, w = m.shape
    mid = m[h // 4:3 * h // 4, w // 4:3 * w // 4].mean()
    rim = np.concatenate([m[:h // 8].ravel(), m[-h // 8:].ravel(), m[:, :w // 8].ravel(), m[:, -w // 8:].ravel()]).mean()
    cov = (m > 0.35).mean()
    return float(mid - 2.0 * rim - (0.0 if 0.15 <= cov <= 0.6 else abs(cov - 0.35))), float(mid), float(rim), float(cov)


rec = {"spec": os.path.relpath(SPEC, ROOT), "elements": {}}
sheet = []
files = sorted(os.listdir(RAW)) if os.path.isdir(RAW) else []
for e in D["elements"]:
    name = e["name"]; post = D.get("post", {}).get(name, {})
    cands = [f for f in files if f.startswith(name + "_") and f.endswith(".png")]
    if not cands:
        print("clutter26_tex: no pictures of", name); continue
    scored = []
    for f in cands:
        m = to_mask(os.path.join(RAW, f), post)
        s = score(m)
        seed = f.rsplit("_", 1)[-1][:-4]
        scored.append((s, f, seed, m))
        sheet.append((name, seed, m, s[0]))
    if name in picks:
        best = next((x for x in scored if x[2] == picks[name]), None) or max(scored, key=lambda x: x[0][0])
    else:
        best = max(scored, key=lambda x: x[0][0])
    (sc, mid, rim, cov), f, seed, m = best
    Image.fromarray((m * 255.0 + 0.5).astype(np.uint8), "L").save(os.path.join(OUT, name + ".png"))
    rec["elements"][name] = {"picture": f, "seed": seed, "score": round(sc, 4), "middle": round(mid, 4), "rim": round(rim, 4), "coverage": round(cov, 4), "candidates": len(cands)}
    print("clutter26_tex: %s <- %s (score %.3f, middle %.2f, rim %.3f, coverage %.2f)" % (name, f, sc, mid, rim, cov))

if sheet:
    tw = 256; cols = 4; rows = (len(sheet) + cols - 1) // cols
    cs = Image.new("L", (cols * tw, rows * (tw + 20)), 40)
    dr = ImageDraw.Draw(cs)
    for i, (name, seed, m, s) in enumerate(sheet):
        x, y = (i % cols) * tw, (i // cols) * (tw + 20)
        cs.paste(Image.fromarray((m * 255).astype(np.uint8), "L").resize((tw, tw)), (x, y + 20))
        dr.text((x + 4, y + 4), "%s %s %.2f" % (name, seed, s), fill=255)
    cs.save(os.path.join(OUT, "contact26.png"))
json.dump(rec, open(os.path.join(OUT, "tex26.json"), "w", encoding="utf-8"), indent=1)
print("clutter26_tex: wrote", len(rec["elements"]), "masks to", OUT)

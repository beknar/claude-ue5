"""plants32_tex.py: the pictures of the Mesozoic plants (the list of 2026-12-25, PR 3; the shapes: plants32.py): one leaf atlas a plant
family, cut out of specimens painted on the LAN image server, and the barks that tile.

    python plants32_tex.py paint <plants32_tex.json> <out_dir> [--only id,id] [--seeds N]     tex31_paint.py's own painting: <out_dir>/raw
    python plants32_tex.py sheet <plants32_tex.json> <out_dir>                                tex31_paint.py's contact sheets: LOOK at them
    python plants32_tex.py barks <plants32_tex.json> <out_dir> [--only id,id]                 <out_dir>/P32_<id>_D/_N/_ORM.png, tiling
    python plants32_tex.py leaves <plants32_tex.json> <out_dir> [--only family,family]        <out_dir>/P32_<family>_D/_N/_ORM.png, 2048 square,
                                                                                              and plants32_atlas.json beside the json
The json's "atlas" lists each family's elements: {"name", "src": "<texture id>_<seed's place>" (a raw picture), "h": its height in the atlas
(px), "cut": how far from the paper's white a pixel must be to be leaf (0..1), "thin": its translucency, "luma", "tint"...}. An element with
"draw" is drawn by number here (the horsetails' whorls, the stems' swatches): no picture needed.
  _D    base colour (sRGB) with the cut mask in its alpha; the colour runs on past the mask, so no white edge shows
  _N    normal, OpenGL's green (up): flip it for Unreal
  _ORM  R occlusion, G roughness, B metal (0), A TRANSLUCENCY (how much light a leaf lets through; 0 on stems)
plants32_atlas.json: each element's rectangle (u0, v0, u1, v1; v up, its foot at v0), its true width over height, and "rows": at 17 heights
from foot to tip the leftmost and rightmost u of its leaf, which plants32.py cuts its strips by.
Needs numpy, scipy, Pillow (the amv-maker venv). Images are never committed."""
import json, math, os, shutil, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
if len(sys.argv) < 4: raise SystemExit(__doc__)
CMD, DATA, OUT = sys.argv[1:4]; REST = sys.argv[4:]
ONLY = REST[REST.index("--only") + 1].split(",") if "--only" in REST else []
D = json.load(open(DATA, encoding="utf-8")); PRE = D.get("prefix", "P32"); ATLAS_FILE = D.get("atlas_file", "plants32_atlas.json")      # (list 34's plants: names of their own)
RAW = os.path.join(OUT, "raw"); N_ = 2048

if CMD in ("paint", "sheet"): raise SystemExit(subprocess.call([sys.executable, os.path.join(HERE, "tex31_paint.py"), CMD, DATA, OUT, *REST]))
if CMD == "barks":
    ids = [t["id"] for t in D["textures"] if t["set"] == "bark" and (not ONLY or t["id"] in ONLY)]
    r = subprocess.call([sys.executable, os.path.join(HERE, "tex31_paint.py"), "maps", DATA, OUT, "--only", ",".join(ids)])
    for i in ids:
        for s in ("D", "N", "ORM"):
            p = os.path.join(OUT, "maps", f"T31_{i}_{s}.png")
            if os.path.exists(p): shutil.move(p, os.path.join(OUT, f"{PRE}_{i}_{s}.png"))
    raise SystemExit(r)

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as ndi
LUM = np.array([0.299, 0.587, 0.114], np.float32)


def smooth(a, lo, hi): t = np.clip((a - lo) / (hi - lo), 0, 1); return t * t * (3 - 2 * t)


def noise(h, w, seed, cells=(4, 8, 16, 32)):
    r = np.random.default_rng(seed); a = np.zeros((h, w), np.float32)
    for k, c in enumerate(cells): a += ndi.zoom(r.random((c + 1, max(2, int(c * w / h)) + 1)), (h / (c + 1), w / (max(2, int(c * w / h)) + 1)), order=1)[:h, :w] * 0.55 ** k
    return (a - a.min()) / (a.max() - a.min())


def cut_out(e):
    """the specimen off its paper: rgb, mask, upright, cropped to its box, at its atlas height"""
    im = Image.open(os.path.join(RAW, e["src"] + ".png")).convert("RGB")
    if e.get("turn"): im = im.rotate(e["turn"], expand=True, fillcolor=(255, 255, 255), resample=Image.BICUBIC)
    if e.get("mirror"): im = im.transpose(Image.FLIP_LEFT_RIGHT)
    if e.get("flip"): im = im.transpose(Image.FLIP_TOP_BOTTOM)
    a = np.asarray(im, np.float32) / 255
    if e.get("crop"): x0, y0, x1, y1 = e["crop"]; H, W = a.shape[:2]; a = a[int(y0 * H):int(y1 * H), int(x0 * W):int(x1 * W)]
    paper = np.median(np.concatenate([a[:12].reshape(-1, 3), a[-12:].reshape(-1, 3), a[:, :12].reshape(-1, 3), a[:, -12:].reshape(-1, 3)]), 0)
    d = np.abs(a - paper).max(2) if e.get("any") else (paper - a).max(2); c = e.get("cut", 0.3); sf = e.get("soft", 0.08); m = smooth(d, c - sf, c + sf)          # ("any": a pale flower on a coloured paper)
    if e.get("sat"): m = np.maximum(m, smooth(a.max(2) - a.min(2), e["sat"] - 0.03, e["sat"] + 0.03))
    lab, n = ndi.label(m > 0.4)                                   # (specks of the paper left out: only pieces of some size stay)
    if n > 1:
        size = ndi.sum(m > 0.4, lab, range(1, n + 1)); big = np.isin(lab, 1 + np.nonzero(size >= e.get("speck", 0.02) * size.max())[0])
        m = m * ndi.binary_dilation(big, iterations=2)
    if e.get("solid"): m = np.maximum(m, ndi.binary_fill_holes(m > 0.5).astype(np.float32))
    ys, xs = np.nonzero(m > 0.5); y0, y1, x0, x1 = max(0, ys.min() - 2), ys.max() + 3, max(0, xs.min() - 2), xs.max() + 3
    y1 -= int((y1 - y0) * e.get("trim", 0)); a, m = a[y0:y1, x0:x1], m[y0:y1, x0:x1]
    inner = ndi.binary_erosion(m > 0.85, iterations=e.get("rim", 2)); i = ndi.distance_transform_edt(~inner, return_distances=False, return_indices=True)
    a = a[i[0], i[1]]                                             # (the paper's white at the leaf's edge replaced by the leaf's own colour)
    h = e["h"]; w = max(8, round(a.shape[1] * h / a.shape[0] * e.get("wide", 1.0)))
    a = np.asarray(Image.fromarray((a * 255).astype(np.uint8)).resize((w, h), Image.LANCZOS), np.float32) / 255
    m = np.asarray(Image.fromarray((m * 255).astype(np.uint8)).resize((w, h), Image.LANCZOS), np.float32) / 255
    return a, m


def drawn(e):
    """what is drawn by number: a stem's swatch, a horsetail's whorl, its node's sheath"""
    h, w = e["h"], e["w"]; r = np.random.default_rng(e.get("seed", 1)); S = 3; c = np.array(e["colour"], np.float32)
    if e["draw"] == "stem":
        n = noise(h, w, e.get("seed", 1), (6, 24, 64)); f = noise(h, w, 9 + e.get("seed", 1), (3, 5)); x = np.linspace(-1, 1, w)[None, :]
        fib = np.interp((np.arange(w) * 0.37) % 64, np.arange(64), r.random(64))[None, :]
        a = c[None, None, :] * (0.65 + 0.35 * n + 0.25 * f + 0.25 * fib)[..., None]
        if e.get("to"): t = np.linspace(1, 0, h)[:, None, None]; a = a * (1 - t) + np.array(e["to"], np.float32) * (0.65 + 0.35 * n + 0.25 * f + 0.25 * fib)[..., None] * t
        return a, np.ones((h, w), np.float32)
    if e["draw"] == "blade":                                      # a rush's or lily's long leaf: ribs along it, a keel, its tip drawn out and yellowing
        t = np.linspace(1, 0, h)[:, None]; x = np.linspace(-1, 1, w)[None, :]; W_ = np.clip(0.62 + 1.6 * t, 0, 1) * np.clip(1 - t ** 3.2, 0, 1) ** 0.75; q = x / np.maximum(W_, 0.02); n = noise(h, w, e.get("seed", 1), (5, 20, 60)); rib = 0.10 * np.cos(q * 26) + 0.05 * np.cos(q * 61 + 1)
        g = (0.80 + 0.28 * n + rib - 0.30 * np.exp(-(q / 0.10) ** 2) + 0.10 * np.exp(-((np.abs(q) - 0.17) / 0.07) ** 2))[..., None]; k = (smooth(t, 0.72, 1.0) * (0.6 + 0.8 * n))[..., None]
        a = (c * (1 - np.clip(k, 0, 1)) + np.array(e.get("to", e["colour"]), np.float32) * np.clip(k, 0, 1)) * g; return np.clip(a, 0, 1).astype(np.float32), smooth((W_ - np.abs(x)) * w / 2, -0.7, 0.9).astype(np.float32)
    im = Image.new("L", (w * S, h * S), 0); sh = Image.new("L", (w * S, h * S), 128); dm, ds = ImageDraw.Draw(im), ImageDraw.Draw(sh)
    if e["draw"] == "whorl":                                      # a fan of thin jointed branchlets from the foot's middle, each arching up and out
        k = e["count"]; order = list(range(k)); r.shuffle(order)
        for j in order:
            q = (j + 0.5 + r.uniform(-0.3, 0.3)) / k * 2 - 1; L = h * r.uniform(0.72, 0.99) * (1 - 0.22 * abs(q)); a0 = q * 1.12; x, y = w / 2 + q * w * 0.015, h * 0.995
            sg = 22; shade = int(r.uniform(85, 200)); pts = []
            for i in range(sg + 1):
                pts.append((x * S, y * S)); a_ = a0 * (1 - 0.35 * (i / sg)); x += math.sin(a_) * L / sg; y -= math.cos(a_) * L / sg * (1 - 0.12 * abs(q))
            for i in range(sg):
                t = i / sg; wd = max(2, int(S * e["thick"] * (1 - 0.6 * t))); dm.line(pts[i:i + 2], fill=255, width=wd); ds.line(pts[i:i + 2], fill=shade, width=wd)
                if i % 4 == 3:                                     # (a joint: darker, a hair wider)
                    x_, y_ = pts[i]; q_ = wd * 0.72; dm.ellipse((x_ - q_, y_ - q_, x_ + q_, y_ + q_), fill=255); ds.ellipse((x_ - q_, y_ - q_, x_ + q_, y_ + q_), fill=max(20, shade - 70))
    if e["draw"] == "sheath":                                     # a node's collar: pale green below, a dark band, black teeth above
        k = e["count"]; dm.rectangle((0, h * S * 0.45, w * S, h * S), fill=255)
        for j in range(k): x = (j + 0.5) * w * S / k; q = w * S / k * 0.55; dm.polygon([(x - q, h * S * 0.47), (x + q, h * S * 0.47), (x + r.uniform(-0.3, 0.3) * q, h * S * r.uniform(0.0, 0.12))], fill=255)
        ys = np.linspace(0, 1, h * S)[:, None]; g = 25 + 150 * smooth(ys, 0.5, 0.75) - 110 * np.exp(-((ys - 0.93) / 0.04) ** 2); rib = 14 * np.sin(np.arange(w * S) / (w * S) * k * 2 * math.pi)[None, :]
        sh = Image.fromarray(np.clip(g + rib, 0, 255).astype(np.uint8))
    m = np.asarray(im.resize((w, h), Image.LANCZOS), np.float32) / 255; s = np.asarray(sh.resize((w, h), Image.LANCZOS), np.float32) / 255
    i = ndi.distance_transform_edt(m < 0.6, return_distances=False, return_indices=True); s = s[i[0], i[1]]
    return np.clip(c[None, None, :] * (0.35 + 1.15 * s)[..., None], 0, 1), m


def colour(a, m, e):
    g = a @ LUM; k = m > 0.5; mean = float(g[k].mean())
    if e.get("tint"): t = np.array(e["tint"], np.float32); s = e.get("tint_share", 0.6); a = a * (1 - s) + s * g[..., None] * t / float(t @ LUM)
    if e.get("contrast"): a = mean + (a - mean) * e["contrast"]
    if e.get("luma"): a = np.clip(a, 0, 1) * (e["luma"] / mean)
    return np.clip(a, 0, 1)


def surface(a, m, e):
    """normal, occlusion, roughness, translucency of one element"""
    g = a @ LUM; det = ndi.gaussian_filter(g, 0.8) - ndi.gaussian_filter(g, 9); det /= max(1e-3, float(np.abs(det[m > 0.5]).mean()) * 4)
    dist = np.minimum(ndi.distance_transform_edt(m > 0.5), 10) if e.get("draw") != "stem" else np.zeros_like(m)
    hgt = ndi.gaussian_filter(np.sqrt(dist / 10), 1.0) * 2.2 * e.get("round", 1.0) + det * e.get("bump", 0.8)
    nx = -ndi.sobel(hgt, 1) / 4; ny = ndi.sobel(hgt, 0) / 4; l = np.sqrt(nx * nx + ny * ny + 1); nrm = np.stack([nx / l, ny / l, 1 / l], 2) * 0.5 + 0.5
    thin = np.zeros_like(m) if e.get("draw") == "stem" else e.get("thin", 0.7) * np.clip(0.55 + 0.45 * g / max(1e-3, float(g[m > 0.5].mean())), 0, 1.2)
    occ = np.clip(1 + 0.4 * np.minimum(det, 0), 0.4, 1); rough = np.clip(e.get("rough", 0.6) - 0.1 * det, 0.2, 1)
    return nrm, occ, rough, np.clip(thin, 0, 1)


def leaves():
    p_at = os.path.join(os.path.dirname(os.path.abspath(DATA)), ATLAS_FILE); at = json.load(open(p_at)) if os.path.exists(p_at) else {}
    for fam, els in D["atlas"].items():
        if ONLY and fam not in ONLY: continue
        C = np.zeros((N_, N_, 3), np.float32); M = np.zeros((N_, N_), np.float32); NR = np.tile(np.array([0.5, 0.5, 1.0], np.float32), (N_, N_, 1)); O = np.ones((N_, N_)); R = np.full((N_, N_), 0.7); T = np.zeros((N_, N_))
        own = np.zeros((N_, N_), bool); x = y = 8; row = 0; rec = {}
        for e in els:
            a, m = drawn(e) if e.get("draw") else cut_out(e)
            a = colour(a, m, e) if not e.get("draw") else a; n, o, r, t = surface(a, m, e); h, w = m.shape
            if x + w + 8 > N_: x = 8; y += row + 12; row = 0
            if y + h + 8 > N_ or x + w + 8 > N_: raise SystemExit(f"{fam}: no room for {e['name']} ({w} x {h} at {x}, {y})")
            s = (slice(y, y + h), slice(x, x + w)); C[s], M[s], NR[s], O[s], R[s], T[s] = a, m, n, o, r, t; own[s] = True
            K = 17; L_, R_ = [], []; solid = m > 0.4; run = max(3, h // 40)
            for k in range(K):
                c_ = round((1 - k / (K - 1)) * (h - 1)); b = solid[max(0, c_ - h // (K - 1)):min(h, c_ + h // (K - 1) + 1)].any(0); q = np.nonzero(b)[0]
                if len(q): L_.append((x + q[0] - 1) / N_); R_.append((x + q[-1] + 2) / N_)
                else: L_.append((x + w / 2 - 2) / N_); R_.append((x + w / 2 + 2) / N_)
            rec[e["name"]] = {"rect": [round(v, 5) for v in (x / N_, 1 - (y + h) / N_, (x + w) / N_, 1 - y / N_)], "aspect": round(w / h, 4), "cover": round(float((m > 0.5).mean()), 3),
                              "rows": [[round(a_, 5), round(b_, 5)] for a_, b_ in zip(L_, R_)]}
            x += w + 12; row = max(row, h)
        i = ndi.distance_transform_edt(~(own & ((M > 0.5))), return_distances=False, return_indices=True); far = M < 0.02; C[far] = C[i[0], i[1]][far]
        far3 = ndi.gaussian_filter(C, (6, 6, 0)); C[~own] = far3[~own]
        q = lambda v: (np.clip(v, 0, 1) * 255 + 0.5).astype(np.uint8); base = os.path.join(OUT, f"{PRE}_{fam}_")
        Image.fromarray(np.dstack([q(C), q(M)])).save(base + "D.png"); Image.fromarray(q(NR)).save(base + "N.png"); Image.fromarray(np.dstack([q(O), q(R), q(np.zeros_like(O)), q(T * (M > 0.3))])).save(base + "ORM.png")
        chk = np.where((np.indices((N_, N_)).sum(0) // 32 % 2)[..., None] > 0, 0.55, 0.75) * np.array([1, 0.9, 1]); Image.fromarray(q(C * M[..., None] + chk * (1 - M[..., None]))).resize((1024, 1024), Image.LANCZOS).save(os.path.join(OUT, "sheets", f"atlas_{fam}.png"))
        at[fam] = rec; print(f"ATLAS {fam}: {len(rec)} elements, luma " + ", ".join(f"{k} {float((C[int((1 - v['rect'][3]) * N_):int((1 - v['rect'][1]) * N_), int(v['rect'][0] * N_):int(v['rect'][2] * N_)] @ LUM).mean()):.2f}/{v['cover']}" for k, v in rec.items()), flush=True)
    json.dump(at, open(p_at, "w", encoding="utf-8", newline="\n"), indent=1)


os.makedirs(os.path.join(OUT, "sheets"), exist_ok=True)
if CMD == "leaves": leaves()
else: raise SystemExit(__doc__)

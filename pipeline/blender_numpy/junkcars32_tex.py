"""junkcars32_tex.py: the junk vehicles' textures and picture sheets (the list of 2026-12-25, PR 9; SourceArt/list32/junkcars32_tex.json).

    python tex31_paint.py paint <junkcars32_tex.json> <out> [--only id,id] [--seeds N]        the raw pictures (InvokeAI, FLUX), as list 31's
    python junkcars32_tex.py maps <junkcars32_tex.json> <out> [--only id,id]
        tex31_paint.py's maps (each cut at its own period, levelled, its normal, roughness and metal), named <out>/maps/J32_<id>_D/_N/_ORM.png;
        a paint ("chips": how much is chipped off) is made here from its colour and the rust and steel pictures: chips in three sizes with a
        pale rim of primer, stains running from them, scratches, so that it tiles and no picture's frame shows; "hazard" is the yellow paint
        with worn black bands; "lens" ribbed glass
    python junkcars32_tex.py sheet <dir of one vehicle's pictures>
        <dir>/../<Name>_views.png, _seats.png, _clips.png, _wreck.png, to be looked at one by one

out: claude_ue5/SourceArt/list32/tex/cars (ignored: images are never committed). Needs numpy and Pillow."""
import glob, json, os, subprocess, sys
import numpy as np
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__)); L = np.array([0.299, 0.587, 0.114], np.float32)


def fbm(n, c, oct_, rng, fall=0.55, sx=1, sy=1):
    """noise that tiles over n x n, c cells across, sx and sy: how much finer along each way"""
    a = np.zeros((n, n), np.float32); w = 0.0
    for o in range(oct_):
        cx, cy = (c * sx) << o, (c * sy) << o; g = rng.random((cy, cx)).astype(np.float32); x, y = np.arange(n) * cx / n, np.arange(n) * cy / n; i, j = x.astype(int), y.astype(int); f, h = x - i, y - j; f, h = f * f * (3 - 2 * f), h * h * (3 - 2 * h); i1, j1 = (i + 1) % cx, (j + 1) % cy; i, j = i % cx, j % cy
        a += fall ** o * ((g[np.ix_(j, i)] * (1 - f) + g[np.ix_(j, i1)] * f) * (1 - h)[:, None] + (g[np.ix_(j1, i)] * (1 - f) + g[np.ix_(j1, i1)] * f) * h[:, None]); w += fall ** o
    a /= w; lo, hi = np.percentile(a, (1, 99)); return np.clip((a - lo) / (hi - lo), 0, 1)


def step(x, a, b): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def load(p): return np.asarray(Image.open(p).convert("RGB"), np.float32) / 255
def save(a, p): Image.fromarray((np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8)).save(p)


def write(out, mid, a, height, rough, metal, bump):
    """the three maps from a colour, a height and the surface's numbers"""
    s = bump * 2.2; nx = -(np.roll(height, -1, 1) - np.roll(height, 1, 1)) * s; ny = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * s; l = np.sqrt(nx * nx + ny * ny + 1); p = os.path.join(out, "maps", f"J32_{mid}_")
    save(a, p + "D.png"); save(np.stack([nx / l, ny / l, 1 / l], 2) * 0.5 + 0.5, p + "N.png"); save(np.stack([np.ones_like(rough), rough, metal], 2), p + "ORM.png"); print(mid, "luma", round(float((a @ L).mean()), 3), "wrap", round(float(np.abs(a[:, 0] - a[:, -1]).mean() / np.abs(np.diff(a, axis=1)).mean()), 2))


def paint(t, out, bands=False):
    """old paint over primer over rust"""
    n = 1024; rng = np.random.default_rng(sum(map(ord, t["id"]))); rust = load(os.path.join(out, "maps", "J32_rust_plate_D.png")); steel = load(os.path.join(out, "maps", "J32_steel_raw_D.png")); ch = t["chips"]; col = np.array(t["colour"], np.float32)
    big, mid, fine, grain = fbm(n, 3, 5, rng, 0.6), fbm(n, 9, 5, rng, 0.62), fbm(n, 40, 4, rng, 0.6), fbm(n, 128, 3, rng, 0.7); q = big * 0.50 + mid * 0.34 + fine * 0.16; th = np.quantile(q, 1 - ch); chip = step(q, th - 0.004, th + 0.004); rim = step(q, th - 0.022, th - 0.014) * (1 - chip)
    sp = fine * 0.6 + grain * 0.4; ts = np.quantile(sp, 0.985); speck = step(sp, ts - 0.01, ts + 0.01); chip = np.maximum(chip, speck)
    run = np.zeros((n, n), np.float32); s = chip.copy()                                     # (rust washed down from the chips; v goes up the wall, the picture's rows down it)
    for k in range(150): s = np.roll(s, 1, 0); run += s * 0.965 ** k
    run = np.clip(run / 9, 0, 1) * (0.35 + 0.65 * fbm(n, 3, 3, rng, 0.6, sx=24)); fade = 0.80 + 0.34 * fbm(n, 2, 4, rng) + 0.10 * (grain - 0.5); body = col[None, None] * fade[..., None]; body = body + (fbm(n, 5, 5, rng)[..., None] ** 2) * 0.10 * (1 - body)
    lines = np.zeros((n, n), np.float32); im = Image.new("L", (n * 2, n * 2)); d = ImageDraw.Draw(im)
    for _ in range(70):
        x, y, a, l = rng.random() * n * 2, rng.random() * n * 2, rng.normal(0, 0.5), rng.random() ** 2 * 420 + 40
        for ox in (-2 * n, 0, 2 * n):
            for oy in (-2 * n, 0, 2 * n): d.line([(x + ox, y + oy), (x + ox + l * np.cos(a), y + oy + l * np.sin(a))], fill=int(rng.random() * 160 + 60), width=int(rng.integers(1, 4)))
    lines = np.asarray(im.resize((n, n), Image.LANCZOS), np.float32) / 255 * (0.3 + 0.7 * mid)
    if bands:
        yy, xx = np.mgrid[0:n, 0:n] / n; b = ((xx + yy) * 4) % 1.0; b = step(b, 0.02, 0.03) * (1 - step(b, 0.50, 0.51)); wear = fbm(n, 12, 5, rng, 0.65); b = b * (1 - 0.9 * step(wear, 0.66, 0.70)); body = body * (1 - b[..., None]) + np.array([0.055, 0.052, 0.05]) * (0.8 + 0.5 * grain[..., None]) * b[..., None]
    a = body * (1 - 0.55 * run[..., None] * (1 - np.array([0.95, 0.60, 0.36], np.float32))); prim = np.array([0.52, 0.48, 0.43], np.float32) * (0.8 + 0.3 * grain[..., None]); a = a * (1 - rim[..., None] * 0.75) + prim * rim[..., None] * 0.75; a = a * (1 - 0.6 * lines[..., None]) + np.array([0.55, 0.52, 0.47]) * 0.6 * lines[..., None]
    under = rust * 1.15; bare = step(mid, 0.80, 0.90)[..., None] * 0.6; under = under * (1 - bare) + steel * bare; a = a * (1 - chip[..., None]) + under * chip[..., None]
    a = a * (t["luma"] / float((a @ L).mean())) if t.get("luma") else a; h = (1 - chip) * 0.55 - 0.10 * lines + 0.10 * grain + chip * (rust @ L) * 0.6
    write(out, "hazard" if bands else t["id"], a, h, np.clip(0.60 + 0.12 * fine + 0.22 * chip - 0.10 * lines, 0, 1), 0.05 + 0.40 * chip + 0.3 * lines, t.get("bump", 1.0))


def lozenges(t, out):
    """tread plate: raised lozenges leaning by turns, worn bright on top, rust and dirt between them"""
    n = 1024; c = t["lozenges"]; rng = np.random.default_rng(7); rust = load(os.path.join(out, "maps", "J32_rust_plate_D.png")); steel = load(os.path.join(out, "maps", "J32_steel_raw_D.png")); yy, xx = (np.mgrid[0:n, 0:n] + 0.5) / n * c; h = np.zeros((n, n), np.float32)
    for k in (0, 1):
        i = np.floor(xx); j = np.floor(yy); own = ((i + j) % 2) == k; u, v = xx - i - 0.5, yy - j - 0.5; s = 1 if k else -1; a, b = (u + s * v) * 0.7071, (v - s * u) * 0.7071; e = np.sqrt((a / 0.56) ** 2 + (b / (0.13 * np.clip(1.15 - np.abs(a) * 1.1, 0.2, 1))) ** 2); h = np.where(own, 1 - step(e, 0.72, 1.0), h)
    wear, dirt = fbm(n, 5, 5, rng, 0.6), fbm(n, 6, 5, rng, 0.62); top = h * step(wear, 0.25, 0.65); a = rust * (0.55 + 0.75 * dirt[..., None]); a = a * (1 - top[..., None] * 0.85) + steel * 1.35 * top[..., None] * 0.85; ring = np.clip(np.roll(h, 3, 0) - h, 0, 1); a = a * (1 - 0.45 * ring[..., None]); a = a * (t["luma"] / float((a @ L).mean()))
    write(out, t["id"], a, h * 1.0 + 0.06 * fbm(n, 90, 3, rng), np.clip(0.80 - 0.35 * top, 0, 1), 0.3 + 0.55 * top, t.get("bump", 1.0))


def grime(t, out):
    """black iron under oil and dust, rust coming through at its worn places"""
    n = 1024; rng = np.random.default_rng(19); rust = load(os.path.join(out, "maps", "J32_rust_plate_D.png")); a0, b0, c0, g = fbm(n, 4, 5, rng, 0.6), fbm(n, 11, 5, rng, 0.62), fbm(n, 45, 4, rng, 0.6), fbm(n, 150, 2, rng); q = a0 * 0.4 + b0 * 0.4 + c0 * 0.2; r_ = step(q, np.quantile(q, 0.84), np.quantile(q, 0.93)); rub = step(b0 * 0.5 + c0 * 0.5, 0.60, 0.80) * (1 - r_)
    a = np.array([0.115, 0.112, 0.110])[None, None] * (0.65 + 0.7 * a0[..., None]) + np.array([0.05, 0.036, 0.022]) * b0[..., None]; a = a * (1 - 0.35 * rub[..., None]) + np.array([0.30, 0.29, 0.28]) * 0.35 * rub[..., None]; a = a * (1 - 0.8 * r_[..., None]) + rust * 0.8 * r_[..., None]; a = a * (t["luma"] / float((a @ L).mean()))
    write(out, t["id"], a.astype(np.float32), 0.35 * c0 + 0.12 * g + 0.35 * r_ * c0, np.clip(0.52 + 0.25 * b0 + 0.25 * r_ - 0.12 * rub, 0, 1), np.clip(0.55 - 0.35 * r_ + 0.2 * rub, 0, 1), t.get("bump", 1.0) * 0.8)


def char(t, out):
    """sheet metal the fire has been through: soot, pale ash where it burnt longest, heat rust round it, blistered scale"""
    n = 1024; rng = np.random.default_rng(41); rust = load(os.path.join(out, "maps", "J32_rust_plate_D.png")); a0, b0, c0, g = fbm(n, 3, 6, rng, 0.6), fbm(n, 8, 5, rng, 0.62), fbm(n, 36, 4, rng, 0.6), fbm(n, 140, 2, rng); q = a0 * 0.55 + b0 * 0.33 + c0 * 0.12
    ash = step(q, np.quantile(q, 0.70), np.quantile(q, 0.86)); heat = step(q, np.quantile(q, 0.36), np.quantile(q, 0.62)) * (1 - ash); soot = np.array([0.075, 0.070, 0.066])[None, None] * (0.6 + 0.8 * c0[..., None]); a = soot * (1 - heat[..., None] * 0.85) + (rust * np.array([1.25, 0.95, 0.80])) * heat[..., None] * 0.85
    a = a * (1 - 0.75 * ash[..., None]) + np.array([0.46, 0.43, 0.40]) * (0.65 + 0.5 * c0[..., None]) * 0.75 * ash[..., None]; e = np.quantile(c0 * 0.6 + b0 * 0.4, 0.90); bl = step(c0 * 0.6 + b0 * 0.4, e - 0.02, e + 0.02); a = a * (1 - 0.45 * bl[..., None]); a = a * (t["luma"] / float((a @ L).mean()))
    write(out, t["id"], a.astype(np.float32), 0.5 * c0 + 0.5 * bl + 0.15 * g, np.clip(0.88 + 0.1 * c0, 0, 1), 0.12 + 0 * g, t.get("bump", 1.0) * 0.6)


def maps(data, out, only):
    D = json.load(open(data, encoding="utf-8")); T = [t for t in D["textures"] if not only or t["id"] in only]; os.makedirs(os.path.join(out, "maps"), exist_ok=True); pic = [t["id"] for t in T if "chips" not in t and "lozenges" not in t and "grime" not in t and "char" not in t and os.path.exists(os.path.join(out, "raw", f"{t['id']}_{t.get('pick', 0)}.png"))]
    if pic: subprocess.run([sys.executable, os.path.join(HERE, "tex31_paint.py"), "maps", data, out, "--only", ",".join(pic)], check=True)
    for i in pic:
        for s in ("D", "N", "ORM"): os.replace(os.path.join(out, "maps", f"T31_{i}_{s}.png"), os.path.join(out, "maps", f"J32_{i}_{s}.png"))
    for t in T:
        if "lozenges" in t: lozenges(t, out)
        if "grime" in t: grime(t, out)
        if "char" in t: char(t, out)
        if "chips" in t:
            paint(t, out)
            if t["id"] == "paint_yellow": paint(dict(t, luma=0.21), out, True)
    n = 256; x = np.arange(n) / n; h = np.tile(0.5 + 0.5 * np.cos(2 * np.pi * x * 10), (n, 1)).astype(np.float32); g = fbm(n, 3, 5, np.random.default_rng(3)); write(out, "lens", (np.array([0.62, 0.60, 0.52])[None, None] * (0.72 + 0.28 * h[..., None]) * (1 - 0.35 * g[..., None])).astype(np.float32), h * 2, 0.10 + 0.3 * g, 0 * g, 0.6)


def sheet(folder):
    name = os.path.basename(os.path.normpath(folder)); up = os.path.dirname(os.path.normpath(folder))
    for tag, pats, cols, w in (("views", ("0*",), 3, 760), ("seats", ("1*", "2*"), 2, 960), ("clips", ("3_*", "4_*"), 4, 620), ("wreck", ("5_*",), 3, 760)):
        F = [f for p in pats for f in sorted(glob.glob(os.path.join(folder, p + ".png")))]
        if not F: continue
        I = [Image.open(f).convert("RGB") for f in F]; I = [i.resize((int(i.width * w * 0.625 / i.height), int(w * 0.625))) for i in I]; rows = [I[k:k + cols] for k in range(0, len(I), cols)]; h = int(w * 0.625); S = Image.new("RGB", (w * cols, (h + 18) * len(rows)), (25, 25, 25)); d = ImageDraw.Draw(S)
        for r, row in enumerate(rows):
            for c, i in enumerate(row): S.paste(i, (c * w + (w - i.width) // 2, r * (h + 18))); d.text((c * w + 6, r * (h + 18) + h + 3), os.path.basename(F[r * cols + c])[:-4], fill=(255, 255, 255))
        p = os.path.join(up, f"{name}_{tag}.png"); S.save(p); print(p, S.size)


if __name__ == "__main__":
    A = sys.argv[1:]; only = A[A.index("--only") + 1].split(",") if "--only" in A else None
    if A[:1] == ["maps"]: maps(A[1], A[2], only)
    elif A[:1] == ["sheet"]: [sheet(a) for a in A[1:]]
    else: raise SystemExit(__doc__)
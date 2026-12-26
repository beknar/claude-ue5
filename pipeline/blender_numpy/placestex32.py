"""placestex32.py: the atlases of the steppes' and the wasteland's pieces (the list of 2026-12-25, PR 8 and 9; SourceArt/list32/places32_tex.json).

    python tex31_paint.py paint <places32_tex.json> <out> [--only id,id,id,id] [--seeds N]      the raw pictures (InvokeAI, FLUX), four at a time
    python tex31_paint.py maps <places32_tex.json> <out>                                       their tiles, <out>/maps/T31_<id>_D/_N/_ORM.png
    python placestex32.py atlas <places32_tex.json> <out> --cars <dir of J32_*_D.png ...> [--only W32_Cars,...]
        the tiles made by number (paints, eggs, tar, hull, signs...) and the atlases <out>/T_<atlas>_D/_N/_ORM.png, 2048 square, each tile in its
        rectangle ("rect" [x, y, w, h]) with a gutter of 16 pixels that repeats it; base colours held between 0.04 and 0.7 (linear); the normal's
        green is OpenGL's; ORM: R 1 (the light is in the meshes' vertex colours), G roughness, B metal
    python placestex32.py single <places32_tex.json> <out>
        the maps that are no atlas: the tar's surface (9 m, laid once) and the footprints' decals (D with alpha, N, ORM)
    python placestex32.py sheet <dir of pictures> <out.png> [columns] [name,name...]           the pictures laid together, to be looked at

--cars: junkcars32_tex.py's maps (SourceArt/list32/tex/cars/maps). out: SourceArt/list32/tex/places (ignored). Needs numpy and Pillow."""
import glob, json, os, sys, zlib
import numpy as np
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import junkcars32_tex as T
from junkcars32_tex import fbm, step, load, save, L

SIZE = 2048
A = sys.argv[1:]
def opt(n, d=None): return A[A.index(n) + 1] if n in A else d


CARS = opt("--cars", ""); ONLY = opt("--only")
rng_of = lambda s: np.random.default_rng(zlib.crc32(s.encode()))
lin = lambda c: np.where(c <= 0.04045, c / 12.92, ((np.clip(c, 0, 1) + 0.055) / 1.055) ** 2.4)
srgb = lambda c: np.where(c <= 0.0031308, c * 12.92, 1.055 * np.clip(c, 0, 1) ** (1 / 2.4) - 0.055)


def hold(a):
    """base colours held between 0.04 and 0.7, the darks eased up to their floor"""
    c = lin(a); c = c + 0.04 * np.exp(-c / 0.04); return srgb(np.minimum(c, 0.70))


def normal(h, bump):
    s = bump * 2.2; nx = -(np.roll(h, -1, 1) - np.roll(h, 1, 1)) * s; ny = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * s; l = np.sqrt(nx * nx + ny * ny + 1); return np.stack([nx / l, ny / l, 1 / l], 2) * 0.5 + 0.5


def full(n, c): return np.ones((n, n, 1), np.float32) * np.array(c, np.float32)
def mixin(a, b, m): m = m[..., None] if m.ndim == 2 else m; return a * (1 - m) + np.asarray(b, np.float32) * m
def orm(r, m): return np.stack([np.ones_like(r), np.clip(r, 0.03, 1), np.clip(m, 0, 1)], 2)
def luma(a, v): return a * (v / float((a @ L).mean()))


class Tiles:
    """every tile by its id: (colour, normal, orm), square, tiling (but the pictures laid once)"""
    def __init__(s, D, out, cars): s.D, s.out, s.cars = D, out, cars; s.src = {}; [s.src.update({i: r.get("from", i) for i, r in a["regions"].items()}) for a in D["atlases"].values()]; s.keep = {}

    def get(s, i):
        if i in s.keep: return s.keep[i]
        if i not in ("rust_plate", "steel_raw") and hasattr(s, "t_" + i): r = getattr(s, "t_" + i)(rng_of(i))
        else: r = s.file(i)
        s.keep[i] = r; return r

    def file(s, i):
        for d, pre in ((os.path.join(s.out, "maps"), "T31_"), (s.cars, "J32_")):
            p = os.path.join(d, pre + i)
            if d and os.path.exists(p + "_D.png"): return tuple(load(p + q) for q in ("_D.png", "_N.png", "_ORM.png"))
        raise SystemExit(f"no picture for the tile {i}: {s.out}/maps/T31_{i}_D.png or {s.cars}/J32_{i}_D.png")

    # ---------------------------------------------------------------- the steppes
    def t_bone(s, r):
        """a long bone's side: its fibres and the splits along them, few across, pores, brown from the earth it lay in; the grain goes up the tile"""
        n = 1024; g, g2 = fbm(n, 3, 4, r, 0.6, sx=18), fbm(n, 4, 3, r, 0.6, sx=60); f, q, p = fbm(n, 3, 6, r, 0.6), fbm(n, 9, 5, r, 0.62), fbm(n, 150, 2, r); yy, xx = np.mgrid[0:n, 0:n].astype(np.float32) / n; c = np.zeros((n, n), np.float32)
        for N_, wd, lo in ((4, 3.2, 0.50), (7, 2.0, 0.58), (13, 1.3, 0.62)): t = (xx * N_ + 1.1 * fbm(n, 2, 6, r, 0.45)) % 1.0; d = np.abs(t - 0.5) / N_ * n; on = fbm(n, 3, 4, r); c = np.maximum(c, (1 - step(d, 0.25 * wd, wd * (0.3 + 1.1 * np.clip((on - lo) / 0.2, 0, 1)))) * step(on, lo, lo + 0.06))
        a = full(n, (0.80, 0.76, 0.67)) * (0.80 + 0.16 * g[..., None] + 0.10 * g2[..., None]); a = mixin(a, (0.58, 0.48, 0.35), step(f, 0.50, 0.98) * 0.6); a = mixin(a, (0.80, 0.78, 0.72), step(q, 0.60, 0.95) * 0.5); pore = step(p, 0.72, 0.9) * step(q, 0.3, 0.6); a = mixin(a, (0.36, 0.26, 0.17), pore * 0.45); near = np.zeros_like(c)
        for k in (2, 4, 7): near = np.maximum(near, (np.roll(c, k, 1) + np.roll(c, -k, 1)) * 0.3)
        a = mixin(a, (0.42, 0.30, 0.19), np.clip(near, 0, 0.6)); a = mixin(a, (0.17, 0.115, 0.075), c); return a.astype(np.float32), normal(0.45 * g + 0.25 * g2 - 1.1 * c - 0.3 * pore, 0.9), orm(0.72 + 0.16 * f + 0.1 * c, 0 * f)

    def t_bone_dirty(s, r):
        a, n, o = s.get("bone_cracked"); e, _, _ = s.get("nest_earth"); m = step(fbm(1024, 4, 6, r, 0.62), 0.25, 0.75) * 0.75; return mixin(a, e * 1.05, m), n, orm(o[..., 1] + 0.05, 0 * m)

    def t_tooth(s, r):
        n = 512; g, st, bl = fbm(n, 4, 3, r, sx=16), fbm(n, 3, 5, r), fbm(n, 5, 4, r); a = full(n, (0.66, 0.58, 0.42)) * (0.82 + 0.3 * g[..., None]); a = mixin(a, (0.34, 0.22, 0.12), step(st, 0.55, 0.95) * 0.7); cr = 1 - step(np.abs(fbm(n, 2, 4, r, sx=8) - 0.5), 0.004, 0.02); a = mixin(a, (0.16, 0.10, 0.06), cr * 0.6)
        return a, normal(g * 0.5 - cr * 0.6, 0.7), orm(0.34 + 0.25 * bl, 0 * g)

    def t_marrow(s, r):
        n = 512; h = 0 * fbm(n, 4, 2, r)
        for c in (14, 26, 48): v = fbm(n, c, 2, r, 0.4); h = np.maximum(h, step(v, 0.60, 0.78) * (0.5 + 14 / c * 0.5))
        a = full(n, (0.52, 0.41, 0.28)) * (0.8 + 0.35 * fbm(n, 5, 5, r)[..., None]); a = mixin(a, (0.15, 0.09, 0.05), h * 0.85); return a, normal(-h, 1.4), orm(0.92 - 0.1 * h, 0 * h)

    def t_hollow(s, r): n = 512; f = fbm(n, 6, 5, r); a = full(n, (0.17, 0.115, 0.075)) * (0.7 + 0.6 * f[..., None]); return a, normal(f, 1.0), orm(0.9 + 0 * f, 0 * f)

    def egg(s, r, base, sp1, sp2, dens):
        """a shell's skin, once round the egg"""
        n = 1024; f = fbm(n, 6, 6, r, 0.6, sx=2); a = full(n, base) * (0.84 + 0.26 * f[..., None]); big, mid, sm = fbm(n, 6, 4, r, 0.5, sx=2), fbm(n, 18, 3, r, 0.45, sx=2), fbm(n, 50, 2, r, 0.5, sx=2); v = np.arange(n) / n; pole = step(np.minimum(v, 1 - v), 0.03, 0.16)[:, None]
        for m, c, d, w in ((big, sp2, dens * 1.2, 0.40), (mid, sp1, dens * 0.55, 0.75), (sm, sp1, dens * 0.6, 0.7)): t = np.quantile(m, 1 - d); a = mixin(a, c, step(m, t - 0.05, t + 0.05) * w * pole)
        pit = step(fbm(n, 200, 2, r), 0.55, 0.9); return a * (1 - 0.10 * pit[..., None]), normal(0.25 * f - 0.35 * pit, 0.5), orm(0.55 + 0.12 * f, 0 * f)

    def t_egg_a(s, r): return s.egg(r, (0.70, 0.60, 0.44), (0.28, 0.16, 0.09), (0.50, 0.34, 0.20), 0.20)
    def t_egg_b(s, r): return s.egg(r, (0.55, 0.60, 0.54), (0.20, 0.20, 0.16), (0.36, 0.40, 0.33), 0.16)
    def t_shell_in(s, r): n = 512; f = fbm(n, 5, 5, r); a = full(n, (0.74, 0.68, 0.56)) * (0.82 + 0.24 * f[..., None]); a = mixin(a, (0.42, 0.28, 0.17), step(f, 0.05, 0.5)[..., None] * 0 + step(fbm(n, 3, 5, r), 0.6, 0.95)[..., None] * 0.5); return a, normal(f, 0.4), orm(0.6 + 0 * f, 0 * f)

    def t_fern(s, r):
        n = 512; f, g, q = fbm(n, 5, 5, r), fbm(n, 3, 3, r, sx=26), fbm(n, 2, 4, r); a = mixin(full(n, (0.40, 0.30, 0.13)), (0.27, 0.30, 0.12), step(q, 0.35, 0.8)) * (0.65 + 0.4 * g[..., None] + 0.25 * f[..., None]); a = mixin(a, (0.24, 0.13, 0.07), step(f, 0.70, 0.95) * 0.7); return a, normal(g, 0.9), orm(0.85 + 0 * f, 0 * f)

    def t_straw(s, r): n = 512; g, f = fbm(n, 3, 3, r, sx=30), fbm(n, 4, 4, r); a = full(n, (0.50, 0.38, 0.20)) * (0.45 + 0.75 * g[..., None]) * (0.75 + 0.4 * f[..., None]); return a, normal(g, 1.2), orm(0.9 + 0 * f, 0 * f)

    def t_tar_crust(s, r):                     # (the wet lights painted into it taken down)
        a, n, o = s.file("tar_crust"); l = (a @ L)[..., None]; return a * np.minimum(1, 0.30 / np.maximum(l, 1e-3)) ** 0.85, n, orm(np.maximum(o[..., 1], 0.6), 0 * o[..., 1])

    def t_tar(s, r):
        n = 1024; f, g, w = fbm(n, 3, 6, r, 0.6), fbm(n, 9, 5, r), fbm(n, 5, 3, r); a = full(n, (0.075, 0.062, 0.052)) * (0.7 + 0.5 * f[..., None]); d = step(g, 0.72, 0.95); a = mixin(a, (0.24, 0.18, 0.12), d * 0.35); return a, normal(w * 1.2 + 0.1 * g, 1.4), orm(0.10 + 0.10 * f + 0.55 * d, 0 * f)

    # ---------------------------------------------------------------- the wasteland's metals and paints
    def car_paint(s, i, colour, chips, lum, bands=False):
        d = os.path.join(s.out, "maps"); [os.path.exists(os.path.join(d, f"J32_{q}_D.png")) or save(load(os.path.join(s.cars, f"J32_{q}_D.png")), os.path.join(d, f"J32_{q}_D.png")) for q in ("rust_plate", "steel_raw")]
        T.paint(dict(id=i, chips=chips, colour=colour, luma=lum, bump=0.7), s.out); return tuple(load(os.path.join(d, f"J32_{i}_{q}.png")) for q in ("D", "N", "ORM"))

    def t_paint_cream(s, r): return s.car_paint("paint_cream", [0.72, 0.66, 0.52], 0.16, 0.52)
    def t_paint_door(s, r): return s.car_paint("paint_door", [0.33, 0.24, 0.17], 0.12, 0.27)
    def t_paint_white(s, r): return s.car_paint("paint_white", [0.72, 0.72, 0.68], 0.10, 0.58)

    def t_glass(s, r):
        n = 512; f, d, st = fbm(n, 3, 5, r), fbm(n, 6, 5, r, 0.62), fbm(n, 2, 4, r, sx=14); a = full(n, (0.20, 0.25, 0.235)) * (0.8 + 0.3 * f[..., None]); m = np.clip(0.25 + 0.55 * d + 0.3 * st - 0.25, 0, 0.85); a = mixin(a, (0.46, 0.38, 0.27), m); return a, normal(0.2 * d, 0.3), orm(0.10 + 0.62 * m, 0 * f)

    def t_galv(s, r):
        a, n, o = s.get("steel_raw"); q, _, oq = s.get("rust_plate"); f = fbm(1024, 5, 6, r, 0.62) * 0.7 + fbm(1024, 2, 4, r, sx=18) * 0.3; m = step(f, np.quantile(f, 0.66), np.quantile(f, 0.86)); return mixin(luma(a, 0.44), q * 1.1, m), n, orm(0.55 + 0.3 * m, 0.7 - 0.5 * m)

    def lines(s, r, colour, i):
        a, n, o = s.get("asphalt"); k = 512; a, n, o = a[:k, :k], n[:k, :k], o[:k, :k]; w = np.minimum(1, np.arange(k) / 24); w = np.minimum(w, w[::-1]); f, g = fbm(k, 6, 6, r, 0.66), fbm(k, 40, 4, r, 0.7); q = 0.6 * f + 0.4 * g; m = 1 - step(q, np.quantile(q, 0.58), np.quantile(q, 0.66)); m = m * (0.62 + 0.3 * g)
        b = np.asarray(Image.fromarray((a * 255).astype(np.uint8)).resize((k, k)), np.float32) / 255; e = s.wrap(b); en = s.wrap(n); return mixin(e, np.array(colour) * (0.85 + 0.2 * f[..., None]), m), en, orm(0.9 - 0.12 * m, 0 * m)

    @staticmethod
    def wrap(a):
        """a crop made to tile: its far band blended into its near one"""
        for ax in (0, 1):
            a = np.moveaxis(a, ax, 0); k = a.shape[0]; b = k // 8; w = (np.arange(b) + 0.5)[:, None, None] / b; q = a[: k - b].copy(); q[:b] = a[k - b:] * (1 - w) + a[:b] * w; q = np.asarray([np.interp(np.arange(k) * (k - b) / k, np.arange(k - b), q[:, j, c]) for j in range(q.shape[1]) for c in range(q.shape[2])], np.float32).reshape(q.shape[1], q.shape[2], k).transpose(2, 0, 1); a = np.moveaxis(q, 0, ax)
        return a

    def t_asphalt_white(s, r): return s.lines(r, (0.66, 0.65, 0.60), 0)
    def t_asphalt_yellow(s, r): return s.lines(r, (0.66, 0.50, 0.17), 1)

    def t_asphalt_edge(s, r):
        a, n, o = s.get("dirt"); q, nq, _ = s.get("asphalt"); f = fbm(1024, 14, 5, r, 0.6); m = step(f, 0.42, 0.52); h = m * 0.8 + 0.2 * f; return mixin(a * 0.9, q * 0.72, m), normal(h, 1.5), orm(0.95 + 0 * f, 0 * f)

    def t_asphalt(s, r):
        """the painted road and the cracks of its age: a net of plates, some sealed with bitumen"""
        a, n, o = s.file("asphalt"); k = a.shape[0]; P = r.random((26, 2)) * k; yy, xx = np.mgrid[0:k, 0:k].astype(np.float32); w = (fbm(k, 5, 5, r, 0.6) - 0.5) * 90; v = (fbm(k, 5, 5, r, 0.6) - 0.5) * 90; d1 = np.full((k, k), 1e9, np.float32); d2 = d1.copy()
        for x, y in P: dx = np.abs((xx + w - x) % k); dx = np.minimum(dx, k - dx); dy = np.abs((yy + v - y) % k); dy = np.minimum(dy, k - dy); d = np.hypot(dx, dy); d2 = np.minimum(d2, np.maximum(d, d1)); d1 = np.minimum(d1, d)
        e = d2 - d1; on = fbm(k, 3, 4, r); m = (1 - step(e, 1.5, 6.0)) * step(on, 0.35, 0.5); tar = (1 - step(e, 9, 13)) * step(on, 0.0, 0.2) * (1 - step(on, 0.2, 0.33)); f = fbm(k, 4, 5, r); a = a * (0.86 + 0.28 * f[..., None]); a = mixin(a, (0.15, 0.145, 0.14), tar * 0.8); a = mixin(a, (0.40, 0.33, 0.25), (1 - step(e, 4, 22)) * step(on, 0.35, 0.5) * 0.25); a = mixin(a, (0.11, 0.09, 0.075), m); N = normal(-m - 0.2 * tar, 1.1) - np.array([0.5, 0.5, 1], np.float32); return a.astype(np.float32), n + N, orm(o[..., 1] - 0.25 * tar, 0 * m)

    def t_shingles(s, r):
        """strips of roofing felt: eight courses, tabs with their joints moved on, their lower edges lifted, some gone"""
        k = 1024; yy, xx = np.mgrid[0:k, 0:k].astype(np.float32) / k; R = yy * 8; j = np.floor(R).astype(int) % 8; v = R - np.floor(R); X = xx * 5 + 0.5 * (j % 2) + 0.13 * np.sin(j * 5.0); i = np.floor(X).astype(int) % 5; u = X - np.floor(X); T_ = r.random((8, 5)); tone = T_[j, i]; gone = tone > 0.93; f, g, b = fbm(k, 5, 6, r, 0.6), fbm(k, 60, 3, r, 0.7), fbm(k, 14, 5, r); gap = 1 - step(np.minimum(u, 1 - u), 0.010, 0.022); low = step(v + 0.10 * (b - 0.5), 0.90, 0.95); a = np.array([0.33, 0.29, 0.26], np.float32) * (0.62 + 0.45 * tone + 0.35 * f + 0.30 * (g - 0.5))[..., None]; a = mixin(a, (0.42, 0.36, 0.28), step(b, 0.6, 1.0) * 0.35); a = a * (1 - 0.55 * np.clip(1 - v / 0.10, 0, 1) - 0.2 * low)[..., None]; a = mixin(a, (0.09, 0.08, 0.075), gap * 0.85); a = mixin(a, np.array([0.17, 0.14, 0.12]) * (0.7 + 0.6 * b[..., None]), gone * 0.85); H = v * 1.6 * (1 - gone) - gap * 0.9 + 0.12 * g; return luma(np.clip(a, 0, 1).astype(np.float32), 0.24), normal(H, 1.6), orm(0.93 + 0 * f, 0 * f)

    def t_boards(s, r): a, n, o = s.get("planks"); return luma(a * np.array([1.12, 0.95, 0.76], np.float32), 0.27), n, o
    def t_pole_wood(s, r): a, n, o = s.get("planks"); return luma(a * np.array([1.08, 0.94, 0.80], np.float32), 0.27), n, o
    def t_twig(s, r): a, n, o = s.get("deadwood"); f = fbm(1024, 5, 4, r); return luma(a * np.array([1.14, 0.94, 0.68], np.float32) * (0.75 + 0.5 * f[..., None]), 0.36), n, o
    def t_ceramic(s, r): n = 512; f = fbm(n, 5, 5, r); a = mixin(full(n, (0.55, 0.62, 0.56)), (0.36, 0.28, 0.19), step(f, 0.55, 0.9) * 0.7); return a, normal(f, 0.2), orm(0.22 + 0.5 * step(f, 0.55, 0.9), 0 * f)
    def t_coal(s, r): a, n, o = s.get("burnt_rubber"); f = fbm(1024, 9, 5, r); return mixin(a, (0.40, 0.38, 0.36), step(f, 0.6, 0.9) * 0.6), n, o

    # ---------------------------------------------------------------- the aircraft
    def hull(s, r, colour=None, chips=0.0, inner=False):
        """riveted sheet: the seams of its panels, rows of rivets, streaks down from them; colour: old paint over it"""
        n = 1024; a, _, _ = s.get("steel_raw"); yy, xx = np.mgrid[0:n, 0:n].astype(np.float32) / n; f, g, st = fbm(n, 3, 5, r), fbm(n, 24, 4, r), fbm(n, 2, 3, r, sx=40); a = luma(a, 0.47) * (0.86 + 0.24 * f[..., None]); tone = np.zeros((n, n), np.float32); seam = np.ones((n, n), np.float32); riv = np.zeros((n, n), np.float32)
        cols, rows = 3, 4                                                               # (panels of 1 m by 0.75 m on the 3 m tile, each row's joints moved on)
        for j in range(rows):
            band = (yy * rows >= j) & (yy * rows < j + 1); o = 0.5 / cols * (j % 2); x = (xx + o) % 1.0; k = np.floor(x * cols); tone = np.where(band, np.sin(k * 12.9 + j * 7.7) * 0.5 + 0.5, tone); dx = np.abs(((x * cols) + 0.5) % 1.0 - 0.5) / cols; dy = np.abs(((yy * rows) + 0.5) % 1.0 - 0.5) / rows; d = np.minimum(dx, dy); seam = np.where(band, d, seam)
            for off in (0.0085, -0.0085):
                for u, v, on in ((x * 72 % 1 - 0.5, ((yy * rows) % 1 / rows - off) * 72 if off > 0 else (((yy * rows) % 1 - 1) / rows - off) * 72, True), (((x * cols) % 1 / cols - off) * 72 if off > 0 else (((x * cols) % 1 - 1) / cols - off) * 72, yy * 72 % 1 - 0.5, True)): riv = np.maximum(riv, np.where(band, 1 - step(np.sqrt(u * u + v * v), 0.16, 0.24), 0))
        line = 1 - step(seam, 0.0011, 0.0022); a = a * (0.90 + 0.18 * tone[..., None]); m0 = 0.72
        if colour is not None:
            q = 0.5 * f + 0.3 * g + 0.2 * fbm(n, 7, 5, r, 0.62); q = q + 0.10 * (1 - step(seam, 0.0, 0.02)); t = np.quantile(q, 1 - chips); c = step(q, t - 0.006, t + 0.006); a = mixin(np.array(colour, np.float32) * (0.80 + 0.25 * f[..., None] + 0.10 * tone[..., None]), a, c); m0 = 0.1 + 0.62 * c
        run = riv.copy() * 0.6 + line * 0.35; acc = np.zeros_like(run)
        for k in range(90): run = np.roll(run, 1, 0); acc += run * 0.955 ** k
        a = mixin(a, (0.20, 0.14, 0.09), np.clip(acc * 0.045 * (0.4 + st), 0, 0.55)); a = mixin(a, (0.10, 0.09, 0.08), line * 0.8); h = riv * 0.5 - line * 0.9 + 0.05 * g; return a.astype(np.float32), normal(h, 1.1), orm(0.48 + 0.18 * f + 0.25 * line, m0 * np.ones((n, n), np.float32) * (1 - line))

    def t_hull(s, r): return s.hull(r)
    def t_hull_grey(s, r): return s.hull(r, (0.50, 0.53, 0.49), 0.22)
    def t_hull_band(s, r): return s.hull(r, (0.62, 0.30, 0.13), 0.24)

    def t_plane_in(s, r):
        """the hold's lining: green primer, stringers along, frames across, rivets"""
        n = 1024; yy, xx = np.mgrid[0:n, 0:n].astype(np.float32) / n; f, g = fbm(n, 4, 6, r, 0.6), fbm(n, 30, 4, r); fr = np.abs((xx * 4) % 1 - 0.5) * 2; sr = np.abs((yy * 8) % 1 - 0.5) * 2; F = 1 - step(fr, 0.13, 0.17); S = 1 - step(sr, 0.16, 0.22); h = np.maximum(F * 1.0, S * 0.55); a = full(n, (0.41, 0.43, 0.33)) * (0.72 + 0.32 * f[..., None]); a = a * (0.72 + 0.36 * h[..., None]); sh = np.clip(np.roll(h, 7, 0) - h, 0, 1) + np.clip(np.roll(h, 7, 1) - h, 0, 1); a = a * (1 - 0.45 * np.clip(sh, 0, 1)[..., None]); q = 0.5 * f + 0.5 * fbm(n, 9, 5, r, 0.62); m = step(q, np.quantile(q, 0.84), np.quantile(q, 0.93)); a = mixin(a, s.get("rust_plate")[0] * 1.1, m * 0.8)
        return a.astype(np.float32), normal(h * 2.4 + 0.1 * g, 1.6), orm(0.66 + 0.15 * m, 0.25 * np.ones_like(f))

    def t_plane_floor(s, r): a, n, o = s.get("chequer"); return luma(a, 0.25), n, o

    # ---------------------------------------------------------------- the pictures laid once
    def worn(s, im, r, chips=0.14, holes=5, fade=0.25, size=(512, 512), rust=True):
        """a painted sheet gone old: faded, chipped to rust round its edge and its bolts, shot at, streaked"""
        w, h = size; a = np.asarray(im.convert("RGB").resize((w, h), Image.LANCZOS), np.float32) / 255; n = max(w, h); k = 1024 if n > 512 else 512; f, g, st = [np.asarray(Image.fromarray((q * 255).astype(np.uint8)).resize((n, n)))[:h, :w].astype(np.float32) / 255 for q in (fbm(k, 4, 6, r, 0.62), fbm(k, 14, 5, r, 0.66), fbm(k, 2, 4, r, sx=20))]
        yy, xx = np.mgrid[0:h, 0:w].astype(np.float32); e = np.minimum(np.minimum(xx, w - 1 - xx), np.minimum(yy, h - 1 - yy)) / min(w, h); a = mixin(a, (0.62, 0.58, 0.50), fade * (0.5 + 0.8 * f)); q = 0.5 * f + 0.5 * g + 0.30 * (1 - step(e, 0.0, 0.10)); H = np.zeros((h, w), np.float32); ring = np.zeros((h, w), np.float32)
        for _ in range(holes): x, y, c = r.random() * w * 0.8 + w * 0.1, r.random() * h * 0.8 + h * 0.1, (0.012 + 0.01 * r.random()) * min(w, h); d = np.hypot(xx - x, yy - y) / c; H = np.maximum(H, 1 - step(d, 0.9, 1.1)); ring = np.maximum(ring, 1 - step(d + 1.5 * (g - 0.5), 1.4, 3.4))
        t = np.quantile(q, 1 - chips); c = np.clip(np.maximum(step(q, t - 0.008, t + 0.008), ring), 0, 1); R_ = np.asarray(Image.fromarray((s.get("rust_plate")[0] * 255).astype(np.uint8)).resize((n, n)), np.float32)[:h, :w] / 255; run = c.copy(); acc = np.zeros_like(c)
        for k_ in range(70): run = np.roll(run, 1, 0); run[0] = 0; acc += run * 0.95 ** k_
        a = a * (1 - 0.5 * np.clip(acc / 14, 0, 1)[..., None] * (1 - np.array([0.92, 0.58, 0.34], np.float32))); a = mixin(a, R_ * 1.25 if rust else np.array([0.50, 0.44, 0.35]) * (0.7 + 0.5 * g[..., None]), c); a = mixin(a, (0.05, 0.04, 0.035), H); a = mixin(a, (0.45, 0.35, 0.23), 0.35 * (1 - step(e, 0.0, 0.25)) * st)
        return a.astype(np.float32), normal(-0.5 * c - 1.5 * H + 0.1 * g, 0.7), orm(0.62 + 0.22 * c, 0.35 * c if rust else 0 * c)

    @staticmethod
    def font(px, face="arialbd.ttf"): return ImageFont.truetype(os.path.join(os.environ.get("WINDIR", r"C:\Windows"), "Fonts", face), px)

    def words(s, d, box, text, colour, face="arialbd.ttf", px=None):
        x0, y0, x1, y1 = box; px = px or int((y1 - y0)); f = s.font(px, face); b = d.textbbox((0, 0), text, font=f)
        if b[2] - b[0] > x1 - x0: px = int(px * (x1 - x0) / (b[2] - b[0])); f = s.font(px, face); b = d.textbbox((0, 0), text, font=f)
        d.text(((x0 + x1) / 2 - (b[0] + b[2]) / 2, (y0 + y1) / 2 - (b[1] + b[3]) / 2), text, font=f, fill=colour)

    def t_sign_a(s, r):                        # (the way and the distances, invented places)
        im = Image.new("RGB", (1024, 512), (38, 84, 62)); d = ImageDraw.Draw(im); d.rounded_rectangle((16, 16, 1008, 496), 34, outline=(208, 204, 188), width=10)
        for k, (n, m) in enumerate((("SALT END", "14"), ("DRYMOOR", "52"), ("LOW ASHING", "118"))): y = 48 + 146 * k; f = s.font(104); d.text((60, y), n, font=f, fill=(214, 210, 194)); w = d.textlength(m, font=f); d.text((964 - w, y), m, font=f, fill=(214, 210, 194))
        return s.worn(im, r, 0.15, 6, 0.24, (1024, 512))

    def t_sign_b(s, r):                        # (a bend's warning: a yellow square stood on its corner; the piece is cut to it)
        im = Image.new("RGB", (512, 512), (196, 142, 34)); d = ImageDraw.Draw(im); d.rectangle((14, 14, 498, 498), outline=(26, 24, 22), width=12); d.line([(330, 420), (330, 300), (190, 220), (190, 150)], fill=(26, 24, 22), width=44, joint="curve"); [d.ellipse((x - 22, y - 22, x + 22, y + 22), fill=(26, 24, 22)) for x, y in ((330, 300), (190, 220), (330, 420))]; d.polygon([(190, 66), (122, 164), (258, 164)], fill=(26, 24, 22)); return s.worn(im.rotate(45, resample=Image.BICUBIC, fillcolor=(196, 142, 34)) if False else im, r, 0.17, 5, 0.18)

    def t_sign_c(s, r):                        # (an eight-sided stop; the piece is cut to it)
        im = Image.new("RGB", (512, 512), (150, 30, 24)); d = ImageDraw.Draw(im); c = 512 * 0.2929; P = [(c, 14), (512 - c, 14), (498, c), (498, 512 - c), (512 - c, 498), (c, 498), (14, 512 - c), (14, c)]; d.line(P + P[:2], fill=(214, 208, 194), width=16, joint="curve"); s.words(d, (60, 176, 452, 336), "STOP", (214, 208, 194)); return s.worn(im, r, 0.16, 8, 0.2)

    def t_sign_d(s, r):                        # (a petrol price board)
        im = Image.new("RGB", (512, 1024), (188, 178, 150)); d = ImageDraw.Draw(im); d.rectangle((0, 0, 512, 250), fill=(158, 52, 30)); s.words(d, (40, 40, 472, 150), "LAST DROP", (222, 212, 186)); s.words(d, (40, 160, 472, 226), "FUEL & WATER", (222, 212, 186))
        for k, (n, p) in enumerate((("PETROL", "9.87"), ("DIESEL", "8.42"), ("WATER", "12.50"))): y = 280 + 240 * k; d.rectangle((30, y, 482, y + 215), fill=(44, 40, 36), outline=(120, 104, 80), width=6); s.words(d, (50, y + 14, 462, y + 62), n, (206, 190, 150)); s.words(d, (60, y + 74, 452, y + 200), p, (214, 150, 48), "consolab.ttf")
        return s.worn(im, r, 0.13, 7, 0.2, (512, 1024))

    def t_billboard(s, r):
        im = Image.open(os.path.join(s.out, "maps", "T31_billboard_D.png")).convert("RGB").resize((2048, 1024)); d = ImageDraw.Draw(im); s.words(d, (80, 60, 960, 190), "THE LOW SUN", (140, 42, 26)); s.words(d, (80, 200, 960, 315), "MOTOR INN", (140, 42, 26)); s.words(d, (80, 330, 960, 385), "POOL  -  COLD WATER  -  20 MILES", (60, 48, 40)); a, n, o = s.worn(im, r, 0.10, 0, 0.16, (2048, 1024), rust=False)
        # (sheets of paper come off: their edges ragged, the boards behind)
        k = fbm(1024, 3, 6, r, 0.62); k = np.asarray(Image.fromarray((k * 255).astype(np.uint8)).resize((2048, 2048), Image.BICUBIC), np.float32)[:1024] / 255; yy, xx = np.mgrid[0:1024, 0:2048].astype(np.float32); q = k + 0.22 * step(xx / 2048, 0.62, 1.0) + 0.16 * step(yy / 1024, 0.55, 1.0); t = np.quantile(q, 0.86); m = step(q, t - 0.003, t + 0.003); lip = step(q, t - 0.022, t - 0.012) * (1 - m); B = np.tile(np.asarray(Image.fromarray((s.get("planks")[0] * 255).astype(np.uint8)).resize((512, 512)), np.float32) / 255, (2, 4, 1)); a = mixin(a, (0.62, 0.58, 0.50), lip * 0.8); a = mixin(a, B * 0.9, m)
        for x in range(1, 4): e = np.abs(xx - x * 512); a = a * (1 - 0.35 * (1 - step(e, 1.0, 3.0)))[..., None]
        return a, normal(-1.0 * m, 0.8), orm(0.85 + 0 * m, 0 * m)

    def t_kiosk_sign(s, r): im = Image.new("RGB", (1024, 256), (150, 48, 30)); d = ImageDraw.Draw(im); d.rectangle((10, 10, 1014, 246), outline=(222, 206, 170), width=8); s.words(d, (50, 48, 974, 208), "LAST DROP STORES", (226, 210, 174)); return s.worn(im, r, 0.17, 4, 0.2, (1024, 256))
    def t_blank_board(s, r): return s.worn(Image.new("RGB", (1024, 256), (176, 166, 140)), r, 0.2, 5, 0.15, (1024, 256))

    def t_emblem(s, r):                        # (an invented carrier's mark: a half sun over two wings)
        im = Image.new("RGB", (512, 512), (128, 136, 126)); d = ImageDraw.Draw(im); c = (156, 60, 28); d.pieslice((146, 90, 366, 310), 180, 360, fill=c)
        for k in range(7): q = np.pi * (k + 0.5) / 7; d.line([(256 - 128 * np.cos(q), 200 - 128 * np.sin(q)), (256 - 168 * np.cos(q), 200 - 168 * np.sin(q))], fill=c, width=12)
        for m in (1, -1): [d.polygon([(256 + m * 8, 222 + 30 * k), (256 + m * (236 - 44 * k), 222 + 30 * k), (256 + m * (196 - 44 * k), 244 + 30 * k), (256 + m * 8, 244 + 30 * k)], fill=(44, 52, 58)) for k in range(3)]
        s.words(d, (90, 350, 422, 450), "K 417", (44, 52, 58)); return s.worn(im, r, 0.15, 0, 0.12)


def atlas(D, out, only):
    X = Tiles(D, out, CARS)
    for name, at in D["atlases"].items():
        if at.get("made") == "single" or (only and name not in only): continue
        M = [np.zeros((SIZE, SIZE, 3), np.float32) for _ in range(3)]; M[1][:] = (0.5, 0.5, 1); M[2][:] = (1, 0.9, 0); used = np.zeros((SIZE, SIZE), bool)
        for i, r in at["regions"].items():
            x, y, w, h = r["rect"]; g = r.get("gutter", 16); assert not used[y:y + h, x:x + w].any() and x + w <= SIZE and y + h <= SIZE, (name, i); used[y:y + h, x:x + w] = True; src = X.get(r.get("from", i))
            for k in range(3):
                a = src[k]; W, H = w - 2 * g, h - 2 * g
                if not r.get("once"): p = max(8, a.shape[0] // 8); q = np.pad(a, ((p, p), (p, p), (0, 0)), mode="wrap"); sx, sy = W / a.shape[1], H / a.shape[0]; im = [Image.fromarray(q[..., c]).resize((round(q.shape[1] * sx), round(q.shape[0] * sy)), Image.LANCZOS) for c in range(3)]; q = np.stack([np.asarray(c) for c in im], 2); px, py = round(p * sx), round(p * sy); b = q[py:py + H, px:px + W]; b = np.pad(b, ((g, g), (g, g), (0, 0)), mode="wrap")
                else: b = np.stack([np.asarray(Image.fromarray(a[..., c]).resize((W, H), Image.LANCZOS)) for c in range(3)], 2); b = np.pad(b, ((g, g), (g, g), (0, 0)), mode="edge")
                if k == 0:
                    b = np.clip(b, 0, 1) * np.array(r.get("tint", [1, 1, 1]), np.float32)
                    if r.get("luma"): b = luma(b, r["luma"])
                    b = hold(np.clip(b, 0, 1))
                if k == 1: v = b * 2 - 1; b = v / np.maximum(np.linalg.norm(v, axis=2, keepdims=True), 1e-6) * 0.5 + 0.5
                M[k][y:y + h, x:x + w] = b
        for k, q in enumerate(("D", "N", "ORM")): save(M[k], os.path.join(out, f"T_{name}_{q}.png"))
        c = lin(M[0][used]); print("ATLAS32", name, "filled", round(float(used.mean()), 3), "linear base colour", round(float(c.min()), 3), "to", round(float(c.max()), 3), flush=True)


# ================================================================================================ the maps that are no atlas
def tar_surface(D, out):
    """9 m of tar laid once: smooth black, skins that drag into folds, a film of dust toward its shore, leaves and drowned twigs, slow rings"""
    n = 2048; r = rng_of("tar_surface"); up = lambda a: np.asarray(Image.fromarray(a).resize((n, n), Image.BICUBIC), np.float32); f, g, h, w = [up(fbm(1024, c, o, r, q)) for c, o, q in ((3, 6, 0.6), (8, 6, 0.62), (26, 4, 0.6), (4, 3, 0.5))]; yy, xx = np.mgrid[0:n, 0:n].astype(np.float32) / n * 9 - 4.5; R = np.hypot(xx, yy) + 0.9 * (f - 0.5)
    fold = 1 - np.abs(np.sin((xx * 0.7 + yy * 0.5 + 3.4 * w + 1.1 * g) * 5.0)); fold = np.clip(fold, 0, 1) ** 2 * step(f, 0.45, 0.85); H = 1.6 * w + 0.10 * fold + 0.25 * g; shore = step(R, 2.7, 4.2); dust = np.clip(shore * (0.35 + 0.9 * step(g, 0.4, 0.7)), 0, 1) * 0.85 + 0.18 * step(h * 0.5 + g * 0.5, 0.62, 0.8)
    for _ in range(14):
        x, y, c = r.normal(0, 1.8, 2).tolist() + [0.07 + 0.20 * r.random() ** 2]; d = np.hypot(xx - x, yy - y) / c; H += 0.10 * np.exp(-((d - 1) / 0.22) ** 2) + 0.12 * np.exp(-(d / 0.7) ** 2)
    a = np.array([0.070, 0.058, 0.050], np.float32) * (0.75 + 0.5 * f[..., None]); a = mixin(a, (0.13, 0.095, 0.06), fold * 0.4); a = mixin(a, np.array([0.36, 0.28, 0.18]) * (0.75 + 0.5 * h[..., None]), np.clip(dust, 0, 0.9)); im = Image.new("L", (n, n)); d = ImageDraw.Draw(im)
    for _ in range(170):
        q, ang, l = 1.2 + 2.9 * r.random() ** 0.6, r.random() * 6.283, 0.05 + 0.2 * r.random() ** 2; t = r.random() * 6.283; x, y = q * np.cos(t), q * np.sin(t); d.line([((x + 4.5) / 9 * n, (y + 4.5) / 9 * n), ((x + l * np.cos(ang) + 4.5) / 9 * n, (y + l * np.sin(ang) + 4.5) / 9 * n)], fill=int(120 + 130 * r.random()), width=int(r.integers(2, 6)))
    tw = np.asarray(im, np.float32) / 255; a = mixin(a, (0.30, 0.21, 0.12), tw * 0.8); rough = 0.07 + 0.08 * f + 0.10 * fold + 0.72 * np.clip(dust, 0, 1); rough = np.maximum(rough, tw * 0.7); p = os.path.join(out, "T_S32_TarSurface_"); save(hold(np.clip(a, 0, 1)), p + "D.png"); save(normal(H * 2.6 + 0.25 * tw + 0.05 * h * dust, 1.0), p + "N.png"); save(orm(rough, 0 * rough), p + "ORM.png"); print("TAR32 mean roughness", round(float(rough.mean()), 2))


def rod2(X, Y, a, b, ra, rb): d = (b[0] - a[0], b[1] - a[1]); t = np.clip(((X - a[0]) * d[0] + (Y - a[1]) * d[1]) / (d[0] ** 2 + d[1] ** 2), 0, 1); return np.hypot(X - a[0] - t * d[0], Y - a[1] - t * d[1]) - (ra + (rb - ra) * t)


def footprint(D, out, name, size_m, dist, claws):
    """a print pressed into earth: a floor, a wall, a rim squeezed up round it that crumbles away; the picture's up is the way it walks"""
    n = 1024; X_ = Tiles(D, out, CARS); r = rng_of(name); half = size_m / 2; yy, xx = np.mgrid[0:n, 0:n].astype(np.float32); X, Y = (xx + 0.5) / n * size_m - half, half - (yy + 0.5) / n * size_m; f, g, h = fbm(n, 5, 5, r, 0.6), fbm(n, 18, 5, r, 0.62), fbm(n, 70, 3, r); w = 0.035 * (f - 0.5) + 0.018 * (g - 0.5); d = dist(X, Y) + w; cl = claws(X, Y) + w * 0.6 if claws else 9 + 0 * d
    deep = np.minimum(np.clip(-d / 0.055, 0, 1), 1); deep = deep * deep * (3 - 2 * deep); toes = np.clip(-cl / 0.02, 0, 1); rim = np.exp(-((d - 0.045) / 0.042) ** 2) * (0.55 + 0.7 * g); crack = (1 - step(np.abs(fbm(n, 6, 4, r) - 0.5), 0.004, 0.016)) * np.exp(-np.clip(d, 0, 9) / 0.09) * (d > -0.02); H = -deep * 1.0 - toes * 0.6 + rim * 0.55 + 0.07 * g + 0.03 * h - 0.25 * crack
    e = X_.get("nest_earth")[0]; col = luma(np.asarray(Image.fromarray((e * 255).astype(np.uint8)).resize((n, n)), np.float32) / 255, 0.33); col = col * (1 - 0.42 * deep - 0.2 * toes)[..., None]; col = col * (1 + 0.28 * rim)[..., None]; wall = np.exp(-((d + 0.02) / 0.022) ** 2); up = np.clip(np.gradient(H, axis=0) * 40, -1, 1); col = col * (1 - 0.30 * wall)[..., None]; col = mixin(col, (0.10, 0.07, 0.05), crack * 0.7); edge = np.minimum(np.minimum(X + half, half - X), np.minimum(Y + half, half - Y)); al = (1 - step(d + 0.05 * (g - 0.5), 0.05, 0.15)) * step(edge, 0.0, 0.03)
    N = normal(H * 22, 0.35); N = mixin(N, (0.5, 0.5, 1), 1 - step(al, 0, 0.6)); p = os.path.join(out, f"T_S32_Footprint_{name}_"); c = hold(np.clip(col, 0, 1)); Image.fromarray((np.concatenate([c, al[..., None]], 2) * 255 + 0.5).astype(np.uint8), "RGBA").save(p + "D.png"); save(N, p + "N.png"); save(np.stack([1 - 0.45 * wall - 0.2 * deep, 0.94 - 0.06 * deep, 0 * d], 2), p + "ORM.png"); print("DECAL32", name, size_m, "m, alpha over half", round(float((al > 0.5).mean()), 3))


def smin(a, b, k): q = np.clip(0.5 + 0.5 * (b - a) / k, 0, 1); return b * (1 - q) + a * q - k * q * (1 - q)


def single(D, out):
    tar_surface(D, out)
    def three(X, Y):                                                                    # (0.9 m from heel to claw: the middle toe the longest)
        d = rod2(X, Y, (0, -0.24), (0, -0.10), 0.115, 0.15)
        for tip, ra, rb in (((0.02, 0.33), 0.115, 0.055), ((-0.27, 0.17), 0.105, 0.05), ((0.27, 0.15), 0.105, 0.05)): d = smin(d, rod2(X, Y, (tip[0] * 0.22, -0.06), tip, ra, rb), 0.045)
        return d
    footprint(D, out, "Three", 1.3, three, lambda X, Y: np.minimum(np.minimum(rod2(X, Y, (0.02, 0.36), (0.03, 0.44), 0.035, 0.008), rod2(X, Y, (-0.29, 0.19), (-0.355, 0.245), 0.032, 0.008)), rod2(X, Y, (0.29, 0.17), (0.355, 0.225), 0.032, 0.008)))
    def round_(X, Y):                                                                   # (1.1 m across, five blunt nails before it)
        d = np.sqrt((X / 0.47) ** 2 + ((Y + 0.03) / 0.50) ** 2) - 1; d = d * 0.48
        for q in (-62, -31, 0, 31, 62): t = np.radians(90 + q); d = smin(d, np.hypot(X - 0.46 * np.cos(t), Y + 0.03 - 0.49 * np.sin(t)) - 0.075, 0.03)
        return d
    footprint(D, out, "Round", 1.6, round_, None)


def sheet(folder, to, cols=4, names=None):
    F = sorted(glob.glob(os.path.join(folder, "*.png"))); F = [f for f in F if not names or any(os.path.basename(f).startswith(n + "_") for n in names)]
    if not F: raise SystemExit("no pictures");
    I = [Image.open(f).convert("RGB") for f in F]; w, h = I[0].size; k = min(1.0, 1960 / (w * cols)); w, h = int(w * k), int(h * k); S = Image.new("RGB", (w * cols, (h + 16) * ((len(I) + cols - 1) // cols)), (24, 24, 24)); d = ImageDraw.Draw(S)
    for i, (f, im) in enumerate(zip(F, I)): x, y = i % cols * w, i // cols * (h + 16); S.paste(im.resize((w, h), Image.LANCZOS), (x, y)); d.text((x + 4, y + h + 2), os.path.basename(f)[:-4], fill=(255, 255, 255))
    S.save(to); print(to, S.size)


if __name__ == "__main__":
    if A[:1] == ["sheet"]: sheet(A[1], A[2], int(A[3]) if len(A) > 3 else 4, A[4].split(",") if len(A) > 4 else None); raise SystemExit
    if len(A) < 3: raise SystemExit(__doc__)
    D_ = json.load(open(A[1], encoding="utf-8")); os.makedirs(os.path.join(A[2], "maps"), exist_ok=True)
    if A[0] == "atlas": atlas(D_, A[2], ONLY.split(",") if ONLY else None)
    elif A[0] == "single": single(D_, A[2])
    else: raise SystemExit(__doc__)

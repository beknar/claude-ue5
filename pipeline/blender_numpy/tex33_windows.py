"""tex33_windows.py: the forge windows taken apart (the list of 2026-12-26, docs/improvements33_plan.md, PR 5): list 31's one picture (bars, fire and
smoke together, the same in every window) becomes a mask of its bars and, behind them, furnaces that differ by building.

    python tex33_windows.py <list31's art31 dir> <list33's art33 dir>
        maps/T33_window_glass.png   white where the window is glass, black on its iron (from T31_window_forge_D: the iron is under a tenth of the
                                    glass's darkest smoke; specks closed, the edge a pixel soft)
        maps/T33_window_iron_D.png  the iron alone: the picture with its glass filled by dark soot (what is seen where a furnace is low)
        maps/T33_furnace_A.png      sheets 1 to 3 in its red, green and blue: each a painted sheet's light (textures33.json's pick), made to tile
        maps/T33_furnace_B.png      sheets 4 to 6. Each sheet levelled to the old window's own share of dark and light (its 10th, 50th and 90th
                                    percentile), so no building burns brighter or darker than a forge's window did
    prints each sheet's levels, its seam (the step across the wrap over its own mean step) and how alike each two are (their correlation)."""
import json, os, sys
import numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as nd

A31, A33 = sys.argv[1:3]; HERE = os.path.dirname(os.path.abspath(__file__)); D = json.load(open(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list33", "textures33.json"), encoding="utf-8")); OUT = os.path.join(A33, "maps"); os.makedirs(OUT, exist_ok=True)
lum = lambda a: a[..., 0] * 0.299 + a[..., 1] * 0.587 + a[..., 2] * 0.114

pic = np.asarray(Image.open(os.path.join(A31, "maps", "T31_window_forge_D.png")).convert("RGB")).astype(float); L = lum(pic); H, W = L.shape
# (the iron: its lines across and down found by their rows' and columns' middle value against what is round them (the glow behind the lower panes lights the iron, so no
# one level tells it), drawn through; the arch's bars and the wall's dark corners, over dark glass, by their level)
dark = L <= 16.0; dark = nd.binary_dilation(nd.binary_erosion(dark, iterations=2), iterations=2) & dark; lab, n = nd.label(dark); size = nd.sum(dark, lab, range(1, n + 1)); iron = np.isin(lab, [i + 1 for i, s in enumerate(size) if s > 0.004 * H * W]); Y0 = int(H * 0.21)
def lines(v, w): s = nd.median_filter(v, size=w, mode="nearest"); return v < 0.62 * s
cols = lines(np.median(L[Y0:], axis=0), 41); rows = lines(np.median(L[Y0:], axis=1), 61); iron[Y0:, cols] = True; iron[Y0:][rows] = True; iron[Y0:, :5] = True; iron[Y0:, -5:] = True
glass = nd.binary_opening(~iron, iterations=2); lab, n = nd.label(glass); size = nd.sum(glass, lab, range(1, n + 1)); glass = np.isin(lab, [i + 1 for i, s in enumerate(size) if s > 0.0015 * H * W])
soft = nd.gaussian_filter(glass.astype(float), 1.0); Image.fromarray((soft * 255).astype("uint8")).save(os.path.join(OUT, "T33_window_glass.png"))
iron = (pic * np.minimum(1.0, 38.0 / np.maximum(L, 1.0))[..., None]) * (1 - soft)[..., None] + np.array([14.0, 9.0, 7.0]) * soft[..., None]; Image.fromarray(iron.clip(0, 255).astype("uint8")).save(os.path.join(OUT, "T33_window_iron_D.png")); print("T33 glass share", round(float(glass.mean()), 3), "panes", int(nd.label(glass)[1]))
E = lum(np.asarray(Image.open(os.path.join(A31, "maps", "T31_window_forge_D.png")).convert("RGB")).astype(float))[glass]; want = [float(np.percentile(E, q)) for q in (10, 50, 90)]; print("T33 the old window's light, 10 / 50 / 90 %:", [round(w) for w in want])


def tiled(a, band=0.22):
    """its edges met: along one way, then the other, the sheet shifted by half that way blended over the band at its old edges (glow and smoke have no lines to break)"""
    n = a.shape[0]; x = np.minimum(np.arange(n), np.arange(n)[::-1]) / (band * n); w = np.clip(x, 0, 1); w = w * w * (3 - 2 * w)
    for ax in (0, 1): m = w[:, None] if ax == 0 else w[None, :]; a = a * m + np.roll(a, n // 2, ax) * (1 - m)
    return a


S = []
for k in range(1, 7):
    t = next(q for q in D["textures"] if q["id"] == f"furnace_{k}"); im = Image.open(os.path.join(A33, "raw", t.get("file", f"furnace_{k}_{t.get('pick', 0)}") + ".png")).convert("RGB"); w, h = im.size; q = min(w, h); im = im.crop(((w - q) // 2, (h - q) // 2, (w + q) // 2, (h + q) // 2)).resize((512, 512), Image.LANCZOS)
    a = lum(np.asarray(im).astype(float)); a = a - nd.gaussian_filter(a, 170, mode="reflect") + a.mean(); a = tiled(a); p = [float(np.percentile(a, x)) for x in (2, 10, 50, 90, 98)]; a = np.interp(a, [p[0], p[1], p[2], p[3], max(p[4], p[3] + 1)], [want[0] * 0.55, want[0], want[1], want[2], min(255.0, want[2] * 1.12)]); S.append(a)
    step = lambda v: float(np.abs(v).mean()); print(f"T33 sheet {k}: 10/50/90 {[round(float(np.percentile(a, x))) for x in (10, 50, 90)]} seam {step(a[0] - a[-1]) / max(step(np.diff(a, axis=0)), 1e-6):.2f} {step(a[:, 0] - a[:, -1]) / max(step(np.diff(a, axis=1)), 1e-6):.2f}")
C = np.corrcoef([s.ravel() for s in S]); print("T33 alike, the most of any two:", round(float(np.max(C - np.eye(6) * 2)), 2))
for nm, q in (("A", S[:3]), ("B", S[3:])): Image.fromarray(np.stack(q, -1).clip(0, 255).astype("uint8")).save(os.path.join(OUT, f"T33_furnace_{nm}.png"))

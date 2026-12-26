"""cracks32_tex.py <out dir>: the wasteland's dried mud (the list of 2026-12-25, PR 9): T_W32_Cracks_{D,N}.png, a decal's pictures drawn, not painted:
polygons of mud (a jittered Voronoi, two sizes: the small ones inside some of the large), their edges curled up, the cracks between them dark and as wide
as they are deep; the alpha fades at a wandering rim. Read by 985 waste (places32_ue.py). OpenGL's green (flipped on import)."""
import os, sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
from scipy.spatial import cKDTree
N = 1024
R = np.random.default_rng(3209)
def noise(s): a = gaussian_filter(R.standard_normal((N, N)), s, mode="wrap"); return a / a.std()
def cells(n, jit):
    """(distance from each picture's point to the nearest border between two cells, 0 on it; the cell's number)"""
    g = (np.stack(np.meshgrid(np.arange(-1, n + 1), np.arange(-1, n + 1)), -1).reshape(-1, 2) + 0.5 + jit * (R.random(((n + 2) ** 2, 2)) - 0.5)) * N / n
    y, x = np.mgrid[0:N, 0:N].astype(float); x += 7 * noise(18); y += 7 * noise(18)
    d, i = cKDTree(g).query(np.stack([x, y], -1).reshape(-1, 2), k=2); a, b = g[i[:, 0]], g[i[:, 1]]; e = b - a
    p = np.stack([x, y], -1).reshape(-1, 2); q = np.abs(((a + b) / 2 - p) * e).sum(1) * 0 + (((a + b) / 2 - p) * e).sum(1) / np.linalg.norm(e, axis=1)
    return np.abs(q).reshape(N, N), i[:, 0].reshape(N, N)
def main(out):
    d1, i1 = cells(7, 0.85); d2, i2 = cells(17, 0.85); split = (R.random(200)[i1] < 0.65)
    w1 = 4.2 + 1.3 * noise(40); w2 = 1.9 + 0.7 * noise(30)
    c1 = np.clip(1 - (d1 - w1) / 2.5, 0, 1); c2 = np.where(split, np.clip(1 - (d2 - w2) / 2.0, 0, 1), 0) * (noise(60) > -0.6); crack = np.maximum(c1, c2 * 0.85)
    d = np.where(split, np.minimum(d1 - w1, (d2 - w2) * 1.6), d1 - w1); curl = np.exp(-np.clip(d, 0, None) / 9.0)                 # (the plates' edges stand up)
    h = gaussian_filter((1 - crack) * (5.0 + 3.2 * curl) + 0.35 * noise(2.2) + 0.5 * noise(7), 0.8)
    gy, gx = np.gradient(h); n = np.stack([-gx * 0.75, gy * 0.75, np.ones_like(h)], -1); n /= np.linalg.norm(n, axis=-1, keepdims=True)
    tone = 0.92 + 0.10 * R.standard_normal(200)[i1] * 0.6 + 0.05 * noise(9) + 0.10 * curl
    col = np.array([0.66, 0.53, 0.41]) * np.clip(tone, 0.6, 1.25)[..., None]; dark = np.array([0.17, 0.115, 0.08]); col = col * (1 - crack[..., None]) + dark * crack[..., None]
    y, x = np.mgrid[0:N, 0:N] / (N / 2) - 1; r = np.hypot(x, y) + 0.09 * noise(45); rim = np.clip((0.86 - r) / 0.30, 0, 1)
    a = rim * np.clip(0.35 + 0.75 * crack + 0.3 * curl, 0, 1); a = np.where(crack > 0.4, np.maximum(a, rim ** 0.6 * crack), a)
    Image.fromarray((np.clip(np.dstack([col, a]), 0, 1) * 255).astype(np.uint8), "RGBA").save(os.path.join(out, "T_W32_Cracks_D.png")); Image.fromarray(((n * 0.5 + 0.5) * 255).astype(np.uint8)).save(os.path.join(out, "T_W32_Cracks_N.png"))
    print("cracks", round(float((crack > 0.5).mean()), 3), "of it crack; alpha mean", round(float(a.mean()), 3))
main(sys.argv[1])
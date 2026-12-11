"""clutter26_masks.py <tex26 dir>: the list of 2026-12-09's wood wear masks made by numbers, not by the image server (FLUX drew a
wooden block with a hole for "wood wear" and a splat for "scuffs": a decal of either stamps a square or a blot). Writes
wood_wear26.png (worn streaks along the grain, +X, fading to a soft oval edge) and wood_scuff26.png (short scratches and scuffs in
a soft patch), 1024 x 1024 greyscale-in-RGB with an opaque alpha, as clutter26_tex.py's masks are. Needs numpy and Pillow."""
import os, sys
import numpy as np
from PIL import Image

N = 1024


def soft_oval(rx, ry, feather, rng):
    y, x = np.mgrid[0:N, 0:N].astype(np.float32)
    u = (x - N / 2) / (N / 2 * rx); v = (y - N / 2) / (N / 2 * ry)
    # (a ragged edge: the radius wobbles with the angle)
    a = np.arctan2(v, u); wob = np.zeros_like(a)
    for k in range(3, 9):
        wob += rng.uniform(0.01, 0.04) * np.sin(k * a + rng.uniform(0, 6.28))
    r = np.sqrt(u * u + v * v) - wob
    return np.clip((1.0 - r) / feather, 0.0, 1.0) ** 1.5


def blur1d(img, n, axis):
    k = np.ones(n, np.float32) / n
    return np.apply_along_axis(lambda m: np.convolve(m, k, mode="same"), axis, img)


def wood_wear(rng):
    # (streaks along +X: noise stretched along the grain, a few long scuffs, inside a soft oval)
    g = rng.random((N, N)).astype(np.float32)
    g = blur1d(g, 161, 1); g = blur1d(g, 5, 0)
    lo, hi = np.percentile(g, 55), np.percentile(g, 97)   # (by percentiles: the blurred noise sits in a narrow band, a fixed cut whitened it all)
    streak = np.clip((g - lo) / (hi - lo), 0, 1) ** 1.3 * 0.85
    for _ in range(40):
        y0 = rng.integers(80, N - 80); x0 = rng.integers(0, N // 2); L = rng.integers(N // 6, N // 2); w = rng.integers(2, 7)
        streak[y0:y0 + w, x0:x0 + L] = np.maximum(streak[y0:y0 + w, x0:x0 + L], rng.uniform(0.35, 0.8))
    streak = blur1d(blur1d(streak, 9, 1), 3, 0)
    return np.clip(streak * soft_oval(0.92, 0.62, 0.35, rng), 0, 1)


def wood_scuff(rng):
    # (short scratches at many angles and rubbed patches in a soft round patch)
    img = np.zeros((N, N), np.float32)
    for _ in range(260):
        cx, cy = rng.uniform(N * 0.15, N * 0.85, 2); ang = rng.uniform(0, np.pi); L = rng.uniform(20, 140)
        t = np.linspace(-0.5, 0.5, int(L))
        xs = np.clip((cx + np.cos(ang) * t * L).astype(int), 0, N - 1); ys = np.clip((cy + np.sin(ang) * t * L).astype(int), 0, N - 1)
        img[ys, xs] = np.maximum(img[ys, xs], rng.uniform(0.4, 1.0))
    img = blur1d(blur1d(img, 3, 0), 3, 1) * 3.0
    rub = blur1d(blur1d(rng.random((N, N)).astype(np.float32), 61, 0), 61, 1)
    rub = np.clip((rub - rub.mean()) * 12.0 + 0.25, 0, 0.6)
    return np.clip((img + rub) * soft_oval(0.8, 0.8, 0.4, rng), 0, 1)


def save(arr, path):
    a = (np.clip(arr, 0, 1) * 255).astype(np.uint8)
    rgba = np.dstack([a, a, a, np.full_like(a, 255)])
    Image.fromarray(rgba).save(path)
    print("CLUTTER26 MASK", os.path.basename(path), "mean", round(float(a.mean()) / 255, 3), "edge", round(float(np.concatenate([a[0], a[-1], a[:, 0], a[:, -1]]).max()) / 255, 3))


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "..", "claude_ue5", "SourceArt", "list26", "tex26")
    os.makedirs(out, exist_ok=True)
    save(wood_wear(np.random.default_rng(2609)), os.path.join(out, "wood_wear26.png"))
    save(wood_scuff(np.random.default_rng(2610)), os.path.join(out, "wood_scuff26.png"))

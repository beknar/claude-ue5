"""dino32_sdf.py: the shapes under the dinosaurs of dino32.py (the list of 2026-12-25, docs/improvements32_plan.md, PRs 4 and 5).
A body is a distance field: lofts (a curved axis with a width, a rise and a fall at each station, the cross-section's squareness
beside them), tapered limbs, ellipsoids, thin plates, cuts and creases, joined with a soft minimum whose width each shape gives. Metaballs
(farm_animals.py) make balloons: every shape there is round and every joint is as soft as the next; here a skull keeps its
edges, a thigh its muscles and a frill its rim. The field is asked again at every texel of the bake, so the normal map holds what the
triangles lost.
Everything is symmetric: a shape with side=True is given on the left (+Y) and is there on the right too (the field reads |y|).
numpy only; the arrays are cut into pieces for a few threads (numpy lets go of Python's lock)."""
import math, os
from concurrent.futures import ThreadPoolExecutor
import numpy as np

F = np.float32
THREADS = int(os.environ.get("DINO_THREADS", "4"))
POOL = ThreadPoolExecutor(THREADS)


# ---------------------------------------------------------------- curves
def catmull(P, u):
    """a curve through the rows of P (centripetal-ish Catmull-Rom on chord length), read at u in 0..1 of the length"""
    P = np.asarray(P, float); m = len(P)
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P[:, :3], axis=0), axis=1))]); s /= s[-1]
    T = np.zeros_like(P)
    for i in range(m):
        a, b = max(i - 1, 0), min(i + 1, m - 1); T[i] = (P[b] - P[a]) / max(s[b] - s[a], 1e-9)
    k = np.clip(np.searchsorted(s, u, side="right") - 1, 0, m - 2); h = s[k + 1] - s[k]; x = (u - s[k]) / h
    x = x[:, None]; h = h[:, None]
    return ((2 * x ** 3 - 3 * x ** 2 + 1) * P[k] + (x ** 3 - 2 * x ** 2 + x) * h * T[k] + (-2 * x ** 3 + 3 * x ** 2) * P[k + 1]
            + (x ** 3 - x ** 2) * h * T[k + 1])


def pchip(s, y, u):
    """monotone cubic: no swelling between two stations"""
    s = np.asarray(s, float); y = np.asarray(y, float); m = len(s)
    if m == 2: return np.interp(u, s, y)
    h = np.diff(s); d = np.diff(y) / h; t = np.zeros(m)
    for i in range(1, m - 1):
        if d[i - 1] * d[i] > 0:
            w1, w2 = 2 * h[i] + h[i - 1], h[i] + 2 * h[i - 1]; t[i] = (w1 + w2) / (w1 / d[i - 1] + w2 / d[i])
    t[0], t[-1] = d[0], d[-1]
    k = np.clip(np.searchsorted(s, u, side="right") - 1, 0, m - 2); x = (u - s[k]) / h[k]
    return ((2 * x ** 3 - 3 * x ** 2 + 1) * y[k] + (x ** 3 - 2 * x ** 2 + x) * h[k] * t[k] + (-2 * x ** 3 + 3 * x ** 2) * y[k + 1]
            + (x ** 3 - x ** 2) * h[k] * t[k + 1])


# ---------------------------------------------------------------- noise
_RT = {}


def _table(seed, n=64):
    if (seed, n) not in _RT: _RT[(seed, n)] = np.random.default_rng(1000 + seed).random((n, n, n)).astype(F)
    return _RT[(seed, n)]


def vnoise(P, seed=0):
    """smooth value noise, -1..1, one lattice cell a unit"""
    T = _table(seed); n = 64
    i = np.floor(P).astype(np.int32); f = (P - i).astype(F); f = f * f * f * (f * (f * 6 - 15) + 10)
    i &= n - 1; j = (i + 1) & (n - 1)
    x0, y0, z0 = i[:, 0], i[:, 1], i[:, 2]; x1, y1, z1 = j[:, 0], j[:, 1], j[:, 2]; fx, fy, fz = f[:, 0], f[:, 1], f[:, 2]
    a = T[x0, y0, z0] * (1 - fx) + T[x1, y0, z0] * fx; b = T[x0, y1, z0] * (1 - fx) + T[x1, y1, z0] * fx
    c = T[x0, y0, z1] * (1 - fx) + T[x1, y0, z1] * fx; d = T[x0, y1, z1] * (1 - fx) + T[x1, y1, z1] * fx
    return ((a * (1 - fy) + b * fy) * (1 - fz) + (c * (1 - fy) + d * fy) * fz) * 2 - 1


def fbm(P, oct=4, seed=0, gain=0.5):
    s, a, w = 0.0, 1.0, 0.0
    for o in range(oct): s = s + a * vnoise(P * (2.03 ** o) + 7.3 * o, seed + o); w += a; a *= gain
    return s / w


def ridged(P, oct=3, seed=0):
    s, a, w = 0.0, 1.0, 0.0
    for o in range(oct): s = s + a * (1 - np.abs(vnoise(P * (2.03 ** o) + 3.1 * o, seed + o))); w += a; a *= 0.5
    return s / w


def worley(P, seed=0, jitter=0.9):
    """scales: the distance to the nearest and to the second nearest of a jittered lattice's points (one a unit cell) and the
    nearest's own number 0..1"""
    n = 32; rng = np.random.default_rng(500 + seed)
    key = ("w", seed)
    if key not in _RT: _RT[key] = (rng.random((n, n, n, 3)).astype(F), rng.random((n, n, n)).astype(F))
    J, R = _RT[key]
    P = P.astype(F); i = np.floor(P).astype(np.int32); f = P - i
    f1 = np.full(len(P), 9.0, F); f2 = f1.copy(); idn = np.zeros(len(P), F)
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            for dz in (-1, 0, 1):
                a, b, c = (i[:, 0] + dx) & (n - 1), (i[:, 1] + dy) & (n - 1), (i[:, 2] + dz) & (n - 1)
                q = J[a, b, c] * jitter + (0.5 - 0.5 * jitter)
                d = (q[:, 0] + dx - f[:, 0]) ** 2 + (q[:, 1] + dy - f[:, 1]) ** 2 + (q[:, 2] + dz - f[:, 2]) ** 2
                m = d < f1
                f2 = np.where(m, f1, np.minimum(f2, d)); idn = np.where(m, R[a, b, c], idn); f1 = np.where(m, d, f1)
    return np.sqrt(f1), np.sqrt(f2), idn


def threaded(fn, n, chunk=200_000):
    """fn(slice) over 0..n in pieces, the results joined"""
    cuts = [slice(a, min(a + chunk, n)) for a in range(0, n, chunk)]
    if len(cuts) <= 1: return fn(slice(0, n))
    out = list(POOL.map(fn, cuts))
    if isinstance(out[0], tuple): return tuple(np.concatenate([o[k] for o in out]) for k in range(len(out[0])))
    return np.concatenate(out)


# ---------------------------------------------------------------- the shapes
def smin(a, b, k):
    h = np.maximum(k - np.abs(a - b), 0) / k; return np.minimum(a, b) - h * h * k * 0.25


def unit3(v): return v / max(float(np.linalg.norm(v)), 1e-9)


class Prim:
    """kind loft: S (stations sampled densely); ell: c, R (rows: its axes), r; plate: a loft with thin sections is a loft; crease: a
    curve that pushes the skin in (depth > 0) or out"""

    def __init__(self, name, kind, k, side, zone, bones, op="+"):
        self.name, self.kind, self.k, self.side, self.zone, self.bones, self.op = name, kind, k, side, zone, bones, op

    # -- the loft
    def set_loft(self, st, n=2.0, cap=None, up=(0, 0, 1), samples=None):
        """st: rows x, y, z, half width, rise, fall (+ squareness)"""
        st = np.asarray([list(r) + [n] * (7 - len(r)) for r in st], float)
        s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(st[:, :3], axis=0), axis=1))]); L = s[-1]
        rmin = max(np.median(st[:, 3:6]), 1e-3); m = int(np.clip(samples or 4 * L / rmin, 12, 220))
        u = np.linspace(0, 1, m)
        C = catmull(st[:, :3], u) if len(st) > 2 else st[0, :3] + (st[-1, :3] - st[0, :3]) * u[:, None]
        T = np.gradient(C, axis=0); T /= np.linalg.norm(T, axis=1)[:, None]
        up = np.asarray(up, float); U = (up if up.ndim == 2 else np.tile(up, (m, 1)))
        if up.ndim == 2 and len(up) != m: U = np.stack([np.interp(u, s / L, up[:, i]) for i in range(3)], 1)
        U = U - T * (U * T).sum(1)[:, None]; U /= np.linalg.norm(U, axis=1)[:, None]
        self.C, self.T, self.U = C.astype(F), T.astype(F), U.astype(F); self.Sd = np.cross(T, U).astype(F)
        self.R = np.stack([pchip(s / L, st[:, i], u) for i in range(3, 7)], 1).astype(F)      # w, up, down, n
        self.R[:, :3] = np.maximum(self.R[:, :3], 1e-3)
        self.L = L; self.m = m; self.ds = L / (m - 1)
        cap = cap if cap is not None else (None, None)
        self.cap = tuple(float(c if c is not None else min(self.R[e, 0], max(self.R[e, 1], self.R[e, 2]))) for c, e in zip(cap, (0, -1)))
        sg = np.maximum(0.30 * self.R[:, :3].max(1), 1.2 * self.ds); k0, k1 = int(math.ceil(3 * sg[0] / self.ds)), int(math.ceil(3 * sg[-1] / self.ds))
        self.Cx = np.concatenate([C[0] - T[0] * self.ds * np.arange(k0, 0, -1)[:, None], C, C[-1] + T[-1] * self.ds * np.arange(1, k1 + 1)[:, None]]).astype(F)
        self.tx = np.arange(-k0, m + k1).astype(F); self.beta = (0.5 / np.concatenate([np.full(k0, sg[0]), sg, np.full(k1, sg[-1])]) ** 2).astype(F)
        r = self.R[:, :3].max(1) + max(self.cap); lo, hi = (C - r[:, None]).min(0), (C + r[:, None]).max(0); self.box = (lo, hi)
        return self

    def loft_uv(self, P):
        """for points: t (0..m-1 along the axis), a (to its left... +S), b (+U), e (past the ends)"""
        C, T = self.C, self.T
        # (where the axis bends more tightly than the body is thick, the nearest place on it jumps from step to step: rings in the skin.
        # The place is read as a soft average over about a third of the body's thickness, the axis drawn on past its ends for it)
        d2 = (self.Cx * self.Cx).sum(1)[None] - 2 * (P @ self.Cx.T); d2 -= d2.min(1)[:, None]; w = np.exp(-np.minimum(d2 * self.beta[None], 40)); tx = (w @ self.tx) / w.sum(1)
        i = np.clip(np.rint(tx), 0, self.m - 1).astype(np.int32); x = np.where((tx <= 0) | (tx >= self.m - 1), ((P - C[i]) * T[i]).sum(1) / self.ds, 0)
        t = np.clip(tx, 0, self.m - 1).astype(F); j = np.minimum(t.astype(np.int32), self.m - 2); f = (t - j)[:, None]
        c = C[j] * (1 - f) + C[j + 1] * f; TT = T[j] * (1 - f) + T[j + 1] * f; UU = self.U[j] * (1 - f) + self.U[j + 1] * f
        SS = self.Sd[j] * (1 - f) + self.Sd[j + 1] * f; R = self.R[j] * (1 - f) + self.R[j + 1] * f
        r = P - c; a = (r * SS).sum(1); b = (r * UU).sum(1); e = (r * TT).sum(1)
        e = np.where((t <= 0) | (t >= self.m - 1), e, 0)
        return t, a, b, e, R

    def dist(self, P):
        if self.kind == "loft":
            t, a, b, e, R = self.loft_uv(P); w = R[:, 0]; h = np.where(b > 0, R[:, 1], R[:, 2]); n = R[:, 3]
            cap = np.where(t <= 0, self.cap[0], self.cap[1])
            x, y, z = np.abs(a) / w, np.abs(b) / h, np.abs(e) / cap
            if float(n.max()) <= 2.001 and float(n.min()) >= 1.999:
                q = np.sqrt(x * x + y * y + z * z) + 1e-6; g = np.sqrt((x / w) ** 2 + (y / h) ** 2 + (z / cap) ** 2) / q
            else:
                q2 = (x ** n + y ** n + 1e-12) ** (1 / n)
                gx, gy = (x / q2) ** (n - 1) / w, (y / q2) ** (n - 1) / h
                q = np.sqrt(q2 * q2 + z * z) + 1e-6; g = np.sqrt((q2 / q) ** 2 * (gx * gx + gy * gy) + (z / cap / q) ** 2)
            return np.maximum((q - 1) / np.maximum(g, 1e-5), -np.minimum(w, h))      # (in a thin plate no place is deeper than the plate)
        if self.kind == "cones": return self.cones(P)[0]
        if self.kind == "ell":
            p = (P - self.c) @ self.Rm.T; x = p / self.r; q = np.sqrt((x * x).sum(1)) + 1e-6
            g = np.sqrt(((x / self.r) ** 2).sum(1)) / q
            return np.maximum((q - 1) / np.maximum(g, 1e-6), -float(self.r.min()))
        raise ValueError(self.kind)

    def set_cones(self, rows, soft=0.45):
        """a limb: round cones end to end (x, y, z, r), softly joined, so a bent knee has a front and a hollow behind it"""
        # (two cones in one line swell where they overlap if they are joined softly: the joint is as soft as it is bent)
        Q = np.asarray(rows, F); self.Q = Q; r = Q[:, 3]; w = [unit3(b[:3] - a[:3]) for a, b in zip(Q[:-1], Q[1:])]
        self.soft = [0] + [soft * (0.12 + 0.88 * min(1.0, math.acos(float(np.clip(w[i - 1] @ w[i], -1, 1))) / 0.9)) for i in range(1, len(w))]; self.box = ((Q[:, :3] - r[:, None]).min(0), (Q[:, :3] + r[:, None]).max(0)); return self

    def cones(self, P):
        """the distance, and the nearest place on the limb's middle line with its radius"""
        d = None; best = None; at = None; rad = None
        for so, a, b in zip(self.soft, self.Q[:-1], self.Q[1:]):
            ab = b[:3] - a[:3]; q = P - a[:3]; t = np.clip((q @ ab) / float(ab @ ab), 0, 1); c = a[:3] + ab * t[:, None]; r = a[3] + (b[3] - a[3]) * t; e = np.linalg.norm(P - c, axis=1) - r
            if d is None: d, best, at, rad = e, e.copy(), c, r
            else:
                m = e < best; best = np.where(m, e, best); at = np.where(m[:, None], c, at); rad = np.where(m, r, rad); d = smin(d, e, so * float(a[3]) + 1e-3)
        return d, at, rad

    def near(self, P):
        """the distance to a crease's curve"""
        d = np.full(len(P), 1e9, F)
        A, B = self.C[:-1], self.C[1:]
        d2 = np.maximum((P * P).sum(1)[:, None] + (self.C * self.C).sum(1)[None] - 2 * (P @ self.C.T), 0); i = d2.argmin(1)
        for off in (-1, 0):
            j = np.clip(i + off, 0, len(A) - 1); ab = B[j] - A[j]; t = np.clip(((P - A[j]) * ab).sum(1) / np.maximum((ab * ab).sum(1), 1e-9), 0, 1)
            d = np.minimum(d, np.linalg.norm(P - A[j] - ab * t[:, None], axis=1))
        return d, np.clip((i + 0.5) / len(self.C), 0, 1)


class Field:
    def __init__(self): self.prims = []; self.jaw = None

    def set_jaw(self, hinge, tip, k):
        """the shapes named jaw.. are joined among themselves first and to the rest by a soft joint (k) only by the hinge: lips that nearly
        touch do not grow together"""
        self.jaw = (np.asarray(hinge, F), np.asarray(tip, F), float(k))

    # ---- building (cm; side=True: on both sides, given on the left)
    def loft(self, name, st, bones, k=4.0, side=False, zone="skin", n=2.0, cap=None, up=(0, 0, 1), samples=None, op="+"):
        p = Prim(name, "loft", k, side, zone, bones, op).set_loft(st, n, cap, up, samples); self.prims.append(p); return p

    def limb(self, name, pts, bones, k=4.0, side=True, zone="skin", up=(1, 0, 0), flat=1.0, samples=None):
        """a round limb: rows x, y, z, r (flat: its side-to-side share)"""
        p = Prim(name, "cones", k, side, zone, bones, "+").set_cones(pts); self.prims.append(p); return p

    def ell(self, name, c, r, bones, k=4.0, side=False, zone="skin", rot=(0, 0, 0), op="+", frame=None):
        """rot: pitch (nose down +), yaw (to its left +), roll, in degrees"""
        p = Prim(name, "ell", k, side, zone, bones, op); py, yw, rl = [math.radians(a) for a in rot]
        Ry = np.array([[math.cos(py), 0, math.sin(py)], [0, 1, 0], [-math.sin(py), 0, math.cos(py)]])
        Rz = np.array([[math.cos(yw), -math.sin(yw), 0], [math.sin(yw), math.cos(yw), 0], [0, 0, 1]])
        Rx = np.array([[1, 0, 0], [0, math.cos(rl), -math.sin(rl)], [0, math.sin(rl), math.cos(rl)]])
        p.M = (np.eye(3) if frame is None else frame) @ Rz @ Ry @ Rx; p.Rm = p.M.T.astype(F); p.c = np.asarray(c, F); p.r = np.asarray(r, F)
        e = np.sqrt(((p.M * np.asarray(r)[None]) ** 2).sum(1)); p.box = (np.asarray(c) - e, np.asarray(c) + e)
        self.prims.append(p); return p

    def crease(self, name, pts, depth, width, side=False, ends=True):
        """pts: rows x, y, z; the skin pushed in by depth (out: negative) within about `width` of the curve, easing out at its ends"""
        p = Prim(name, "crease", 0, side, None, None, "~"); P = np.asarray(pts, float)
        m = max(12, len(P) * 6); p.C = (catmull(P, np.linspace(0, 1, m)) if len(P) > 2 else P[0] + (P[-1] - P[0]) * np.linspace(0, 1, m)[:, None]).astype(F)
        p.depth, p.width, p.ends = depth, width, ends; r = width * 2.6
        p.box = (p.C.min(0) - r, p.C.max(0) + r); self.prims.append(p); return p

    # ---- asking
    def eval(self, P, margin=None):
        """the distance (about) from the skin at each point: below 0 inside"""
        P = np.asarray(P, F).copy(); P[:, 1] = np.abs(P[:, 1]); lo, hi = P.min(0), P.max(0)
        d = np.full(len(P), 1e6, F); dj = d.copy(); late = []
        for p in self.prims:
            m = 0 if p.op == "~" else (p.k + (margin if margin is not None else 1e9))
            if (p.box[0] - m > hi).any() or (p.box[1] + m < lo).any(): continue
            if p.op != "+" and self.jaw is not None: late.append(p); continue
            # (only the points near a shape are asked of it)
            ix = np.nonzero(((P >= (p.box[0] - m).astype(F)) & (P <= (p.box[1] + m).astype(F))).all(1))[0]
            if len(ix) == 0: continue
            part = len(ix) < 0.8 * len(P); Pq = P[ix] if part else P
            if p.op == "~":
                g, u = p.near(Pq); a = np.exp(-(g / p.width) ** 2)
                if p.ends: a = a * np.clip(np.minimum(u, 1 - u) * 5, 0, 1)
                if part: d[ix] += p.depth * a
                else: d = d + p.depth * a
                continue
            dp = p.dist(Pq)
            if part: dq = np.full(len(P), 1e6, F); dq[ix] = dp; dp = dq
            if p.op == "+":
                if self.jaw is not None and p.name.startswith("jaw"): dj = smin(dj, dp, p.k)
                else: d = smin(d, dp, p.k)
            else: d = -smin(-d, dp, p.k)
        if self.jaw is not None:
            h, t, k = self.jaw; ax = t - h; u = np.clip(((P - h) @ ax) / float(ax @ ax), 0, 1); x = np.clip((u - 0.02) / 0.30, 0, 1); d = smin(d, dj, k * (1 - x * x * (3 - 2 * x)) + 0.02 * k)
            for p in late:
                m = 0 if p.op == "~" else p.k + (margin if margin is not None else 1e9); ix = np.nonzero(((P >= (p.box[0] - m).astype(F)) & (P <= (p.box[1] + m).astype(F))).all(1))[0]
                if len(ix) == 0: continue
                if p.op == "~":
                    g, u = p.near(P[ix]); a = np.exp(-(g / p.width) ** 2)
                    if p.ends: a = a * np.clip(np.minimum(u, 1 - u) * 5, 0, 1)
                    d[ix] += p.depth * a
                else: d[ix] = -smin(-d[ix], p.dist(P[ix]), p.k)
        return np.maximum(d, -P[:, 2])                     # (flat soles: nothing under the ground)

    def grad(self, P, e, margin=None):
        """the field's outward way (unit) by four asks round each point"""
        K = np.array([[1, -1, -1], [-1, -1, 1], [-1, 1, -1], [1, 1, 1]], F); g = np.zeros((len(P), 3), F)
        for k in K: g += k[None] * self.eval(P + e * k, margin)[:, None]
        n = np.linalg.norm(g, axis=1); return g / np.maximum(n, 1e-9)[:, None]

    def shares(self, P, tau):
        """each shape's part in the skin at P: (n, prims), from how near each shape is to it"""
        P = np.asarray(P, F).copy(); P[:, 1] = np.abs(P[:, 1]); adds = [p for p in self.prims if p.op == "+"]
        D = np.stack([np.minimum(p.dist(P), 1e5) for p in adds], 1); m = D.min(1)[:, None]
        t = np.array([max(tau, 0.35 * p.k) for p in adds], F)[None]
        S = np.exp(-np.minimum((D - m) / t, 60)); return adds, S / S.sum(1)[:, None]


# ---------------------------------------------------------------- the mesh
def mesh_half(field, h, box, block=8):
    """the left half's skin as quads (surface nets) on a lattice of step h: the lattice straddles y = 0 by half a step, so the
    vertices of its first row lie on the middle plane exactly. Only blocks near the skin are asked."""
    lo = np.array(box[0], float); hi = np.array(box[1], float)
    lo = np.array([math.floor(lo[0] / h) * h - 2 * h, -0.5 * h, -1.5 * h]); hi = hi + 3 * h
    nb = np.ceil((hi - lo) / (h * block)).astype(int); n = nb * block + 1
    G = np.full(n, 9.0, F) * h
    cen = np.stack(np.meshgrid(*[np.arange(b) for b in nb], indexing="ij"), -1).reshape(-1, 3)
    cp = lo + (cen + 0.5) * h * block; half = h * block * 0.5 * math.sqrt(3)
    dc = threaded(lambda s: field.eval(cp[s], margin=6 * half), len(cp), 4096)
    keep = np.abs(dc) < half * 1.9; far_in = dc <= -half * 1.9
    for c in cen[far_in]:                                                   # (blocks wholly inside)
        G[c[0] * block:(c[0] + 1) * block + 1, c[1] * block:(c[1] + 1) * block + 1, c[2] * block:(c[2] + 1) * block + 1] = -9 * h
    r = np.arange(block + 1); off = np.stack(np.meshgrid(r, r, r, indexing="ij"), -1).reshape(-1, 3)
    ks = cen[keep]

    def run(cs):
        for c in cs:
            P = lo + (c * block + off) * h; d = field.eval(P, margin=3 * h)
            a, b, e = c * block
            G[a:a + block + 1, b:b + block + 1, e:e + block + 1] = d.reshape(block + 1, block + 1, block + 1)
        return 0
    list(POOL.map(run, [ks[i::THREADS * 4] for i in range(THREADS * 4)]))
    np.clip(G, -9 * h, 9 * h, out=G)
    s = G < 0
    # cells with a sign change
    c0 = s[:-1, :-1, :-1]; cnt = np.zeros(c0.shape, np.int8)
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1): cnt += s[a:n[0] - 1 + a, b:n[1] - 1 + b, c:n[2] - 1 + c]
    cell = np.argwhere((cnt > 0) & (cnt < 8)); idx = -np.ones(c0.shape, np.int32); idx[tuple(cell.T)] = np.arange(len(cell))
    acc = np.zeros((len(cell), 3)); w = np.zeros(len(cell))
    corners = [(a, b, c) for a in (0, 1) for b in (0, 1) for c in (0, 1)]
    val = {q: G[cell[:, 0] + q[0], cell[:, 1] + q[1], cell[:, 2] + q[2]].astype(float) for q in corners}
    for q in corners:
        for ax in range(3):
            if q[ax]: continue
            r2 = list(q); r2[ax] = 1; r2 = tuple(r2); a, b = val[q], val[r2]; m = (a < 0) != (b < 0)
            t = np.where(m, a / np.where(m, a - b, 1), 0); p = np.tile(np.array(q, float), (len(cell), 1)); p[:, ax] += t
            acc += np.where(m[:, None], p, 0); w += m
    V = lo + (cell + acc / w[:, None]) * h
    quads = []
    for ax in range(3):
        b, c = [(1, 2), (2, 0), (0, 1)][ax]
        A = np.moveaxis(s, (ax, b, c), (0, 1, 2)); I = np.moveaxis(idx, (ax, b, c), (0, 1, 2))
        e0, e1 = A[:-1, 1:-1, 1:-1], A[1:, 1:-1, 1:-1]; m = e0 != e1; k = np.argwhere(m)
        if len(k) == 0: continue
        x, y, z = k[:, 0], k[:, 1], k[:, 2]
        q = np.stack([I[x, y, z], I[x, y + 1, z], I[x, y + 1, z + 1], I[x, y, z + 1]], 1)
        flip = ~e0[x, y, z]; q[flip] = q[flip][:, ::-1]; quads.append(q)
    Q = np.concatenate(quads); Q = Q[(Q >= 0).all(1)]
    # the first row's vertices onto the middle plane
    row0 = cell[:, 1] == 0; V[row0, 1] = 0.0
    return V, Q

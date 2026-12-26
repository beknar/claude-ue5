"""dino32_parts.py: the pieces the kinds share: a head's own frame, toes with pads and claws, rows of teeth, a hand."""
import math
import numpy as np
from dino32_body import V3, unit


class Frame:
    """a place of its own: x forward, y left, z up, turned nose down by `pitch` about `o` (in the parent frame, or the world)"""

    def __init__(self, o=(0, 0, 0), pitch=0.0, parent=None, scale=1.0):
        a = math.radians(pitch); R = np.array([[math.cos(a), 0, math.sin(a)], [0, 1, 0], [-math.sin(a), 0, math.cos(a)]])
        if parent is None: self.M, self.o, self.k = R, np.asarray(o, float), scale
        else: self.M = parent.M @ R; self.o = parent.p(*o); self.k = parent.k * scale

    def p(self, x, y=0.0, z=0.0): return self.o + self.M @ (np.array([x, y, z], float) * self.k)

    def v(self, x, y=0.0, z=0.0): return self.M @ unit([x, y, z])

    def rows(self, st):
        """a loft's stations: places put in the world, sizes scaled"""
        return [tuple(self.p(*r[:3])) + tuple(v * self.k for v in r[3:6]) + tuple(r[6:]) for r in st]

    def pts(self, P): return [self.p(*q) for q in P]


def sub(parent, pivot, pitch):
    """the parent's own frame turned by pitch about a pivot in it (a jaw about its hinge): the same numbers as in the parent"""
    f = Frame((0, 0, 0), pitch, parent); f.o = parent.p(*pivot) - f.M @ (np.asarray(pivot, float) * parent.k); return f


def claw(A, bone, base, way, length, r, curve=0.35, tag="claw", flat=0.75, side=True, n=8, down=None):
    """a curved, pointed claw from base along way, bending down"""
    way = unit(way); dn = V3(0, 0, -1) if down is None else unit(down); pts = []
    for t in (-0.18, 0.0, 0.3, 0.6, 0.85, 1.0): pts.append(np.asarray(base, float) + way * length * t + dn * length * curve * max(t, 0) ** 2)
    rr = np.array([0.8, 1.0, 0.86, 0.58, 0.27, 0.0]) * r; 
    if getattr(A, "small", False): pts, rr, n = [pts[i] for i in (0, 1, 3, 5)], rr[[0, 1, 3, 5]], min(n, 6)      # (a small animal's: fewer triangles)
    A.tube(tag, pts, rr * flat, rr, bone, up=-dn if abs(way @ dn) < 0.9 else V3(1, 0, 0), n=n, side=side)


def toes(A, bone, ball, tips, r, claws, tag="claw", k=None, pads=3, zone="foot"):
    """toes from the ball of the foot to each tip (x, y, z), knuckled with pads; claws: (length, radius, curve) a toe or one for all"""
    ball = np.asarray(ball, float)
    for i, tp in enumerate(tips):
        tp = np.asarray(tp, float); d = tp - ball; L = np.linalg.norm(d); rows = []; m = pads * 2 + 1
        for j in range(m):
            t = j / (m - 1); rad = r * (1.0 - 0.28 * t) * (1.08 if j % 2 else 0.9); q = ball + d * t; q = q + V3(0, 0, r * 0.45 * math.sin(math.pi * min(t * 1.2, 1)))
            rows.append((q[0], q[1], max(q[2], rad * 0.72), rad * 0.95, rad, rad))
        A.field.loft(f"toe{i}", rows, bone, k or r * 0.6, True, zone, up=(0, 0, 1))
        if claws is not None:
            c = claws[i] if isinstance(claws, list) else claws
            if c: claw(A, bone, V3(tp[0], tp[1], max(tp[2], r * 0.55)) + unit(d) * r * 0.35, unit(d) + V3(0, 0, 0.10), c[0], c[1], c[2], tag)


def nails(A, bone, places, size, tag="nail"):
    """blunt hoof nails, domes capping the toes' ends: (place, way) each"""
    for p, w in places:
        p = np.asarray(p, float); w = unit(V3(*w)); s = size; p = p - w * s * 0.35
        A.tube(tag, [p - w * s * 0.45, p - w * s * 0.05 + V3(0, 0, 0.02 * s), p + w * s * 0.26, p + w * s * 0.44 - V3(0, 0, 0.05 * s), p + w * s * 0.52 - V3(0, 0, 0.12 * s)], np.array([0.50, 0.60, 0.56, 0.40, 0.0]) * s, np.array([0.40, 0.46, 0.36, 0.20, 0.0]) * s, bone, up=(0.45 * w[0], 0.45 * w[1], 1), n=10, side=True, sharp=0.85)


def teeth(A, bone, curve, n, size, way, lean=(0, 0, 0), tag="tooth", jitter=0.25, seed=3, r=0.24, back=0.35, side=True, k=5):
    """a row of n teeth along a curve (x, y, z rows, back to front); size: a number or rows (share of the row, length); each points `way`, its
    tip bent back"""
    from dino32_sdf import catmull
    rng = np.random.default_rng(seed); u = (np.arange(n) + 0.5) / n; P = catmull(np.asarray(curve, float), u); way = unit(way)
    for i in range(n):
        s = size if np.isscalar(size) else float(np.interp(u[i], [q[0] for q in size], [q[1] for q in size])); s *= 1 + jitter * (rng.random() * 2 - 1)
        w = unit(way + np.asarray(lean)); T = unit(P[min(i + 1, n - 1)] - P[max(i - 1, 0)]); base = P[i] - w * s * 0.35
        pts = [base, P[i], P[i] + w * s * 0.45 - T * s * 0.03, P[i] + w * s * 0.8 - T * s * 0.5 * back * 0.64, P[i] + w * s - T * s * back * 0.62]
        rr = np.array([0.9, 1.0, 0.82, 0.42, 0.0]) * r * s; 
        if getattr(A, "small", False): pts, rr, k = [pts[i] for i in (0, 2, 4)], rr[[0, 1, 4]], 4
        A.tube(tag, pts, rr * 0.72, rr, bone, up=T, n=k, side=side, dens=1.6)


def horn(A, bone, pts, r0, tag="horn", n=12, side=False, taper=0.75, flat=1.0, dens=None, w=None, m=12):
    """a horn along a curve, thick at its root"""
    from dino32_sdf import catmull
    u = np.linspace(0, 1, m); P = catmull(np.asarray(pts, float), u) if len(pts) > 2 else np.asarray(pts[0], float) + (np.asarray(pts[1], float) - np.asarray(pts[0], float)) * u[:, None]
    rr = r0 * (1 - u) ** taper; rr[-1] = 0; d = unit(P[1] - P[0]); P = np.concatenate([[P[0] - d * r0 * 0.75], P]); rr = np.concatenate([[r0 * 0.96], rr])
    if tag == "ossicle": P = np.concatenate([[P[0] - d * r0 * 0.3], P]); rr = np.concatenate([[0.0], rr])      # (its root shows behind the frill: closed)
    d = unit(P[-1] - P[0]); up = V3(1, 0, 0) if abs(d[0]) < 0.8 else V3(0, 0, 1); A.tube(tag, P, rr * flat, rr, w or bone, up=up, n=n, side=side, dens=dens)


def trunk(A, st, spine_x, neck_x, tail_x, k=6, n=2.0, samples=170, drop=0.0, name="spine"):
    """the body's one long loft, given head end first (rows x, y, z, half width, rise, fall), and its bones on its axis at the xs given:
    pelvis from spine_x[0] forward, spine_01.. between the rest, neck_01.. to neck_x's last, tail_01.. from tail_x[0] back"""
    from dino32_sdf import catmull
    P = np.array([r[:3] for r in st], float); C_ = catmull(P, np.linspace(0, 1, 400)); o = np.argsort(C_[:, 0]); at = lambda x: (float(x), 0.0, float(np.interp(x, C_[o, 0], C_[o, 2])) + drop)
    A.bone("root", None, (0, 0, 0), (0, 0, max(10.0, 0.25 * at(0)[2]))); A.bone("pelvis", "root", at(spine_x[0]), at(spine_x[1]))
    sp = [f"spine_{i:02d}" for i in range(1, len(spine_x) - 1)]; A.chain(sp, "pelvis", [at(x) for x in spine_x[1:]])
    nk = [f"neck_{i:02d}" for i in range(1, len(neck_x))]; A.chain(nk, sp[-1], [at(x) for x in neck_x])
    tl = [f"tail_{i:02d}" for i in range(1, len(tail_x))]; A.chain(tl, "pelvis", [at(x) for x in tail_x])
    A.spine = name; A.names = dict(spine=sp, neck=nk, tail=tl); A.back = lambda x: float(np.interp(x, C_[o, 0], C_[o, 2] + D_up(st, C_[o, 0])))
    A.axis_at = at
    return A.field.loft(name, st, tl[::-1] + ["pelvis"] + sp + nk, k, n=n, samples=samples)


def D_up(st, x):
    from dino32_sdf import pchip
    r = sorted((q[0], q[4]) for q in st); return pchip([a for a, _ in r], [b for _, b in r], np.clip(x, r[0][0], r[-1][0]))


def surface(A, x, ang, reach=400.0):
    """the skin's point and its outward way from the spine's axis at x, `ang` degrees from straight up toward the left"""
    c = np.array(A.axis_at(x)); a = math.radians(ang); d = V3(0, math.sin(a), math.cos(a)); r = np.linspace(0, reach, 800); P = (c + d * r[:, None]).astype(np.float32); v = A.field.eval(P)
    i = int(np.argmax(v > 0)); t = r[i - 1] + (r[i] - r[i - 1]) * (-v[i - 1]) / max(v[i] - v[i - 1], 1e-6); p = c + d * t; return p, A.field.grad(p[None].astype(np.float32), 1.0)[0].astype(float)


def scute(A, bone, p, nrm, along, size, height, tag="scute", side=True, w=None, wide=0.8, n=10):
    """an oval bony plate set in the skin with a keel along `along`"""
    p, nrm = np.asarray(p, float), unit(nrm); al = unit(np.asarray(along, float) - nrm * (np.asarray(along, float) @ nrm)); pts = [p - nrm * size * 0.25, p + nrm * height * 0.18, p + nrm * height * 0.62 - al * size * 0.05, p + nrm * height - al * size * 0.16]
    pts = [p - nrm * size * 0.22, p + nrm * height * 0.10, p + nrm * height * 0.34 - al * size * 0.02, p + nrm * height * 0.72 - al * size * 0.07, p + nrm * height - al * size * 0.18]
    rl = np.array([1.0, 0.98, 0.86, 0.52, 0.0]) * size; A.tube(tag, pts, rl * wide * np.array([1, 0.98, 0.80, 0.42, 0]), rl, w or bone, up=al, n=n, side=side)


def plate(A, w, base, way, along, height, length, thick, tag="plate", side=False, n=12, prof=None):
    """a flat upright plate: a kite on edge"""
    way = unit(way); al = unit(np.asarray(along, float) - way * (np.asarray(along, float) @ way)); th = np.cross(way, al); prof = prof or [(-0.12, 0.50, 1.6), (0.06, 0.62, 1.5), (0.22, 0.86, 1.1), (0.40, 1.0, 0.9), (0.58, 0.86, 0.7), (0.78, 0.54, 0.5), (0.92, 0.26, 0.4), (1.0, 0.0, 0.0)]
    from dino32_sdf import pchip
    q = np.array(prof); u = np.concatenate([np.linspace(-0.12, 0.9, 12), [0.95, 0.985, 1.0]]); prof = np.stack([u, pchip(q[:, 0], q[:, 1], u), pchip(q[:, 0], q[:, 2], u)], 1); prof[-1, 1:] = 0
    pts = [np.asarray(base, float) + way * height * t - al * length * 0.10 * max(t, 0) ** 1.5 for t, _, _ in prof]
    A.tube(tag, pts, np.array([q[1] for q in prof]) * length * 0.5, np.array([q[2] for q in prof]) * thick * 0.5, w, up=th, n=n, side=side, sharp=1.0)


def bone_at(A, x):
    """the trunk's bones' shares at x, for a piece set on it"""
    from dino32_body import chain_shares
    nm = A.names["tail"][::-1]; full = nm + ["pelvis"] + A.names["spine"] + A.names["neck"]; p = np.array([A.axis_at(x)]); w = chain_shares(A, full, p, 6.0)[0]; i = np.argsort(-w)[:2]; return {full[j]: float(w[j] / w[i].sum()) for j in i if w[j] > 0.02}


def nape(A, st, hf, up, xe, k, at=0.16, fill=0.92):
    """the neck's muscles into the back of the skull: a loft from the neck's second station through its first into the head, so the skull does not
    sit on the neck like a ball. st: the trunk's rows; up: the skull's rows x, z, half width, rise, fall"""
    r = np.array(up, float); x = at * xe; q = [float(np.interp(x, r[:, 0], r[:, i])) for i in range(1, 5)]; a, b = st[1], st[0]; nk = A.names["neck"]
    e = tuple(hf.p(x, 0, q[0])) + tuple(v * fill * hf.k for v in q[1:]); m = tuple((np.array(b[:3]) + np.array(e[:3])) / 2) + tuple((np.array(a[3:6]) * 0.35 + np.array(e[3:6]) * 0.65)); A.field.loft("nape", [tuple(a[:3]) + tuple(np.array(a[3:6]) * 0.97), m, e], nk[-2:] + ["head"], k)

"""dino34_body.py: an animal's body from its row of SourceArt/list34/dinos34.json (docs/improvements34_plan.md, PR 16): the numbers of a build into
dino32's shapes (dino32_sdf.py, dino32_body.py, dino32_parts.py). Everything is made with the hip joint 100 high; `real` then grows it to its length.
  build: body (hips to shoulders), neck, tail (lengths along them), pitch (the back, nose up +), neck_a [root, middle, top], tail_a [root, middle, tip] in
  degrees over the level, hip / belly / chest [half width, rise, fall], neck_r the same at the neck's top, neck_p / tail_p how fast they thin,
  legs {c: 0 a heavy walker .. 1 a runner, r: thickness, toe}, arms {L, r, fingers, claw, spread, fold} or fore {h: the shoulder's height, r, crouch}"""
import math
import numpy as np
import dino32_sdf as D
from dino32_body import Animal, V3, unit
from dino32_parts import toes, nails, claw, trunk, surface, bone_at
from dino32_kinds import HIND, FORE, common, axis_of
import dino32_hunters as H32

TRI = {"big": {"head": 4600, "foot": 1700, "body": 5000}, "mid": {"head": 3900, "foot": 1500, "body": 4100}, "small": {"head": 2700, "foot": 1100, "body": 3400}, "tiny": {"head": 2100, "foot": 900, "body": 3000}}
lp = lambda a, b, t: np.asarray(a, float) + (np.asarray(b, float) - np.asarray(a, float)) * t


class Line:
    """the middle line of the body, by the way along it: s from -tail over 0 (the hips) and body (the shoulders) to body + neck"""

    def __init__(self, b):
        bl, nk, tl = b["body"], b["neck"], b["tail"]; na, ta, pit = b["neck_a"], b["tail_a"], b["pitch"]; self.bl, self.nk, self.tl = bl, nk, tl
        ks = [(-tl, -ta[2]), (-0.5 * tl, -ta[1]), (-0.10 * tl, -ta[0]), (0, pit), (0.70 * bl, pit), (bl + 0.10 * nk, na[0]), (bl + 0.50 * nk, na[1]), (bl + 0.97 * nk, na[2])]
        self.s = np.arange(-tl, bl + nk + 0.25, 0.5); th = np.radians(np.clip(np.interp(self.s, [k[0] for k in ks], [k[1] for k in ks]), -60, 82)); x = np.concatenate([[0], np.cumsum(np.cos(th[1:]) * 0.5)]); z = np.concatenate([[0], np.cumsum(np.sin(th[1:]) * 0.5)])
        i = int(np.argmin(abs(self.s))); self.x, self.z, self.th = x - x[i], z - z[i] + b.get("axis", 103.0), np.degrees(th)

    def X(self, s): return float(np.interp(s, self.s, self.x))
    def Z(self, s): return float(np.interp(s, self.s, self.z))
    def A(self, s): return float(np.interp(s, self.s, self.th))


def stations(b, ln):
    """the trunk's loft, the head's end first: rows x, y, z, half width, rise, fall"""
    bl, nk, tl = ln.bl, ln.nk, ln.tl; hip, bel, ch, top = [np.array(b[k], float) for k in ("hip", "belly", "chest", "neck_r")]; tip = np.array([0.7, 0.8, 0.8]) * b.get("tip", 1.0); n = int(np.clip(round(nk / 17), 4, 11)); q = b.get("belly_at", 0.45); rows = []
    for t in np.linspace(1, 1 / n, n): rows.append((bl + t * nk, top + (ch - top) * (1 - t) ** b["neck_p"]))
    for u in (1.0, 0.74, 0.45, 0.20, 0.0): rows.append((u * bl, np.array([float(D.pchip([0, q, 1], [hip[i], bel[i], ch[i]], np.array([u]))[0]) for i in range(3)])))
    for t in (0.07, 0.16, 0.28, 0.42, 0.58, 0.76, 0.91, 1.0): r = tip + (hip * [b.get("tail_w", 1.0), 1, 1] - tip) * (1 - t) ** b["tail_p"]; r[1:] *= 1 + (b.get("tail_deep", 1.0) - 1) * math.sin(math.pi * min(1, t * 1.15)); r[0] = r[0] if t > 0.1 else hip[0] * 0.9 + 0.1 * r[0]; rows.append((-t * tl, r))
    return [(ln.X(s), 0.0, ln.Z(s), *[float(v) for v in r]) for s, r in rows]


def shell(p, spines, necks, tails, h):
    """the animal with its trunk and the bones along it"""
    b = p["build"]; A = Animal(p["name"], h, dict(TRI[p.get("detail", "mid")]), int(p.get("texels", 1024))); A.p = p; ln = A.line = Line(b); st = A.st = stations(b, ln); bl, nk, tl = ln.bl, ln.nk, ln.tl; A.small = True
    sx = [ln.X(bl * v) for v in [0.0] + list(np.linspace(0.42 if spines == 2 else 0.34, 1, spines + 1))]; nx = [ln.X(bl + nk * v) for v in np.linspace(0, 0.97, necks + 1)]; tx = [ln.X(-tl * v) for v in np.linspace(0.07, 0.995, tails + 1) ** 1.12]
    trunk(A, st, sx, nx, tx, k=b.get("k", 3.0), n=b.get("square", 2.0), samples=b.get("samples")); A.hipw = b["hip"][0]; return A, ln


def ribs34(A, n, depth, width, rows=(52, 76, 100, 120)):
    bl = A.line.bl
    for i in range(n):
        x0 = A.line.X(bl * (0.24 + 0.52 * i / max(n - 1, 1))); A.field.crease(f"rib{i}", [surface(A, x0 - 4 * (a - 90) / 60.0, a, 160)[0] for a in rows], depth * (0.45 + 0.12 * ((i * 7) % 4)), width, True)


def hindleg(A, L, hipz=100.0):
    """a leg on its toes: L: c, r, y, toe, claw, sickle"""
    b = A.p["build"]; c = L.get("c", 0.5); r = L.get("r", 1.0); w = A.hipw; y0, y1 = 0.60 * w + 0.5, L.get("y", 0.87) * w + 1.2; mix = lambda a, d: a + (d - a) * c; k = hipz / 100.0
    P = [(0, y0, 100), (26, y1 * 0.98, mix(66.5, 72)), (mix(-7.5, -14.5), y1, mix(31, 38)), (mix(3.7, 1.5), y1, 6.4), (mix(21, 20), y1 + 0.3, 1.2)]; P = [(q[0] * k, q[1], q[2] * k) for q in P]
    heavy, light = np.array([18, 18, 11.2, 10.6, 6.0, 5.5, 4.8, 5.3]), np.array([14.5, 14, 8.6, 7.4, 3.9, 3.2, 2.8, 3.1]); rr = (heavy + (light - heavy) * c) * r * k; P[3] = (P[3][0], P[3][1], min(6.4 * k, 0.2 * k + 2.0 * float(rr[-1]))); H32.leg(A, P, [float(v) for v in rr], 5.0, L.get("thigh", 1.0), 0.8 - 0.1 * c)
    TL = L.get("toe", 18.5) * k; tr = float(rr[-1]) * 0.70; cl = L.get("claw", 1.0) * 5.6 * k
    if L.get("hoof"):
        toes(A, "foot*", (P[3][0] + 1, y1, 5.6), [(P[3][0] + 0.60 * TL, y1 - 0.38 * TL, 3), (P[3][0] + 0.80 * TL, y1 + 0.3, 3), (P[3][0] + 0.62 * TL, y1 + 0.40 * TL, 3)], tr * 1.15, None, k=2.8, pads=1)
        nails(A, "foot*", [((P[3][0] + 0.78 * TL, y1 - 0.48 * TL, 2.7), (1, -0.45, 0)), ((P[3][0] + 1.02 * TL, y1 + 0.3, 2.7), (1, 0, 0)), ((P[3][0] + 0.80 * TL, y1 + 0.50 * TL, 2.7), (1, 0.45, 0))], 5.4 * r)
    else: H32.foot(A, P, TL, tr, cl, L.get("spread", 0.5), L.get("hallux", True), L.get("sickle", False))
    x = [A.line.X(v * A.line.tl) for v in (0.0, -0.09, -0.20, -0.32)]; b_ = b["hip"]; hz = [A.line.Z(v * A.line.tl) - 3 for v in (0.0, -0.09, -0.20, -0.32)]
    A.field.loft("hip", [(x[0] + 6.5, 0.39 * w, hz[0], 0.36 * w, 0.68 * b_[1], 0.52 * b_[2]), (x[1], 0.42 * w, hz[1], 0.40 * w, 0.74 * b_[1], 0.52 * b_[2]), (x[2], 0.27 * w, hz[2], 0.26 * w, 0.50 * b_[1], 0.36 * b_[2]), (x[3], 0.09 * w, hz[3], 0.10 * w, 0.22 * b_[1], 0.16 * b_[2])], ["tail_03", "tail_02", "tail_01", "pelvis"], 6.5, True); return P


def armof(A, a, parent):
    """arms: L (shoulder to knuckles), r, fingers, claw, spread, fold (0 reaching .. 1 folded like a bird's), at (the shoulder's place)"""
    ln = A.line; b = A.p["build"]; L = a["L"]; ch = b["chest"]; s = ln.bl * a.get("at", 1.0); fo = a.get("fold", 0.0); S = V3(ln.X(s) + 0.5, 0.70 * ch[0], ln.Z(s) - a.get("low", 0.58) * ch[2]); d1 = unit(V3(-0.42 - 0.35 * fo, 0.38, -0.84 + 0.2 * fo)); d2 = unit(V3(0.80, 0.06 + 0.10 * fo, -0.58 + 0.33 * fo)); d3 = unit(V3(0.90 - 0.35 * fo, -0.05, -0.42 - 0.1 * fo))
    E = S + d1 * 0.42 * L; W = E + d2 * 0.36 * L; K = W + d3 * 0.20 * L; m = a.get("r", 1.0); r = [v * L * m for v in (0.145, 0.117, 0.082, 0.053)]; A.arm = [S, E, W, K]
    H32.arm(A, [S, E, W, K], r, 0.066 * L + 0.4, int(a.get("fingers", 3)), 0.115 * L * a.get("claw", 1.0), 0.031 * L * a.get("finger", 1.0), parent, a.get("spread", 0.35)); return [tuple(v) for v in (S, E, W, K)]


def pillar(A, kind, P, r, k, digits, dl, nail, muscle=True):
    """a leg like a pillar: P hip or shoulder, knee or elbow, ankle or wrist, ball, toe tip; r: at the top, half way, joint, calf, low, ankle, ball"""
    f = A.field; bones = HIND if kind == "rear" else FORE; A.leg(kind, "pelvis" if kind == "rear" else A.names["spine"][-1], bones, P, -1 if kind == "rear" else 1); back = -1 if kind == "rear" else 1; P = [np.array(q, float) for q in P]
    q = [P[0], lp(P[0], P[1], 0.5) + V3(-0.05 * r[1], 0, 0), P[1], lp(P[1], P[2], 0.45) + V3(-0.10 * r[3], 0, 0), lp(P[1], P[2], 0.92), lp(P[2], P[3], 0.5), P[3]]; f.limb("leg" if kind == "rear" else "arm", [tuple(a) + (float(v),) for a, v in zip(q, r)], bones, k)
    if muscle:
        d = P[0] - P[1]; L = np.linalg.norm(d); rot = (math.degrees(math.atan2(d[0], d[2])), 0, 0); f.ell("thighm" if kind == "rear" else "tricep", lp(P[0], P[1], 0.42) + V3(-0.12 * r[1], 0.10 * r[1], 0), (r[1] * 1.08, r[1] * 0.56, L * 0.60), bones[0], k * 1.1, True, rot=rot)
        d = P[1] - P[2]; L2 = np.linalg.norm(d); f.ell("calf" if kind == "rear" else "forearmm", lp(P[1], P[2], 0.30) + V3(-0.22 * r[3], 0.05 * r[3], 0), (r[3] * 0.92, r[3] * 0.84, L2 * 0.40), bones[1], k * 0.8, True, rot=(math.degrees(math.atan2(d[0], d[2])), 0, 0))
        if kind == "front": f.ell("shoulder", P[0] + V3(-2, 1.0, 6), (r[0] * 0.92, r[0] * 0.52, r[0] * 1.35), A.names["spine"][-1], k * 1.2, True, rot=(-14, 0, 0))
    y = P[3][1]; x = P[3][0]; n = len(digits); tr = r[-1] * 0.52; z = tr * 0.9; tips, nl = [], []
    for a in digits: g = math.radians(a); w = V3(math.cos(g), math.sin(g), 0); tips.append((x + 1 + w[0] * dl, y + w[1] * dl, z * 0.62)); nl.append((V3(x + 1, y, z * 0.6) + w * (dl + 0.42 * tr), (w[0], w[1], 0)))
    toes(A, bones[3], (x + 1, y, z), tips, tr, None, k=tr * 0.62, pads=1)
    if nail == "claw": [claw(A, bones[3], V3(*c) + V3(0, 0, 0.6), w, 0.95 * tr, 0.50 * tr, 0.35, flat=0.6) for c, w in nl[:3]]
    elif nail: nails(A, bones[3], nl, tr * float(nail))


def hindpillar(A, L):
    w = A.hipw; r = L.get("r", 1.0); y0, y1 = 0.60 * w, L.get("y", 0.80) * w; R = [v * r for v in (17, 16, 11.4, 9.4, 7.4, 7.2, 8.3)]; cr = L.get("crouch", 0.3); P = [(1.5, y0, 100), (12 + 14 * cr, y1, 58), (-1, y1, 25), (4.5, y1, 7.5), (13 + 3 * r, y1 + 0.3, 1.2)]
    pillar(A, "rear", P, R, 6.0 * min(r, 1.4), L.get("digits", (-32, -4, 24, 58)), 5.6 * r + 1.5, L.get("nail", 1.05)); b = A.p["build"]["hip"]; x = -0.13 * A.line.tl; A.field.ell("hip", (A.line.X(x), 0.45 * w, A.line.Z(x) - 3), (0.11 * A.line.tl + 8, 0.34 * w, 0.55 * (b[1] + b[2]) * 0.80), ["tail_01", "pelvis"], 8.0, True); return P


def foreleg(A, F):
    ln = A.line; ch = A.p["build"]["chest"]; h = F["h"]; r = F.get("r", 1.0) * h / 100; cr = F.get("crouch", 0.5); s = ln.bl * F.get("at", 0.94); x = ln.X(s); y0, y1 = 0.66 * ch[0], F.get("y", 0.94) * ch[0] + 0.6; k = h / 100.0
    P = [(x, y0, h), (x - (8 + 20 * cr) * k, y1, (61 + 8 * (F.get("light", 0))) * k), (x - (2.5 + 7 * cr) * k, y1 - 0.5, 27 * k + 1), (x - (1 + 3.5 * cr) * k, y1 - 0.5, 8.0 * k), (x + 8 * k, y1, 1.2)]
    R = [v * r for v in (13.4, 12.3, 9.4, 7.6, 6.2, 6.1, 7.0)]; pillar(A, "front", P, R, 5.0 * min(max(r, 0.5), 1.6), F.get("digits", (-42, -12, 18, 50)), 5.0 * r + 1.0, F.get("nail", 1.0)); return P


def regions(A, legs, hands, HL, back=0.0):
    """the regions, the charts, the texels' shares: the head's skin has more of them"""
    ln = A.line; hf = A.hf; o = np.asarray(hf.o, float); M = np.asarray(hf.M, float); feet = 17.0 if A.legs and len(A.legs) == 4 else 15.0

    def head(c):
        q = (np.asarray(c, float) - o) @ M; return (q[:, 0] > -0.05 * HL) & (np.linalg.norm(q, axis=1) < 1.7 * HL) | ((q[:, 0] > -back * HL) & (q[:, 2] > 0.10 * HL) & (np.abs(q[:, 0]) < 2 * HL) & (back > 0))
    ls = []; ax = lambda P: sorted(axis_of(P), key=lambda r: -r[1])
    for n, P in legs: ls.append((n, tuple(x[:-1] for x in (HIND if n == "R" else FORE)), ax(P)))
    if hands: ls.append(("F", ("upperarm", "forearm", "hand"), ax(hands[:3] + [tuple(V3(*hands[3]) + V3(6, 0, -6))])))
    cuts = [ln.X(-0.45 * ln.tl), ln.X(-0.14 * ln.tl), ln.X(0.45 * ln.bl), ln.X(ln.bl)] + [ln.X(ln.bl + ln.nk * t) for t in ((0.5,) if ln.nk < 90 else (0.33, 0.66))]
    common(A, ls, cuts, head, feet, 2.2); A.HL = HL; A.skin_density = lambda cen, isl: 1.0 + A.p.get("head_texels", 0.8) * head(cen)


def biped(p):
    b = p["build"]; A, ln = shell(p, 2, 3, 6, p.get("step", 0.52)); return A, ln


def finish_biped(A):
    b = A.p["build"]; P = hindleg(A, b["legs"]); hd = armof(A, b["arms"], "spine_02") if b.get("arms") else None; return P, hd


def real(A, G, s):
    """the animal grown from the builder's lengths to its own: s cm a unit"""
    from mathutils import Vector
    A.bones = [(n, q, Vector(h) * s, Vector(t) * s) for n, q, h, t in A.bones]; G["V"] = G["V"] * s; A.leg_len *= s; A.sole_h *= s; A.h *= s; A.grown = s
    for q in A.field.prims:
        if q.name == A.spine: q.C = q.C * s; q.R = q.R * np.array([s, s, s, 1], np.float32); q.ds *= s; q.L *= s


def along34(A):
    """tail tip to snout along the middle line, in the builder's lengths"""
    sp = next(q for q in A.field.prims if q.name == A.spine); a, b = (np.array(x) for x in A.seg("head")); return float(np.linalg.norm(np.diff(sp.C.astype(float), axis=0), axis=1).sum() + np.linalg.norm(b - a))

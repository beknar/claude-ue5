"""plants34.py: the lush steppes' new plants (the list of 2026-12-28, PR 15, item 13's four pictures), on plants32.py's own model: an old redwood,
an umbrella araucaria, a swamp giant hung with moss and vines, a fan palm in its skirt of dead leaves, a feather palm of the shores, a leaning tree fern, a palmetto,
elephant ears, paddle leaves, an agave, a silver shrub, torch lilies, yellow spikes, orange lilies, white umbels, star flowers, reeds,
cattails, lily pads with their blossoms, a mossed log, and the rock outcrop a lake's spring falls from.

    blender -b -P plants34.py -- <out dir> --tex <dir of P34_*.png> [--tex32 <dir of P32_*.png>] [--only Name,Name] [--render <dir>]
        [--grove] [--nofar] [--nopics] [--samples N]
        <out dir>   SM_P34_<Name>.fbx, SM_P34_<Name>_Far.fbx for the trees of 8 m and more
        --tex       plants32_tex.py's pictures from SourceArt/list34/plants34_tex.json (leaves, barks); the far forms' own are written there
        --tex32     list 32's pictures (their leaves are used again: fern, conifer, araucaria, clubmoss...), copied beside when missing
        --grove     them together by a lake, for the eye beside the user's pictures
Measures: claude_ue5/SourceArt/list34/plants34.json. The files, the slots and the vertex colours are plants32.py's (its docstring); a slot of
this list's own pictures is P34_<id>, one of list 32's keeps its P32_<id> (the game's own material of that name). The lily pads' origin is the
water's face; the outcrop's front is +X, its foot (z 0) at a lake's face, 4 m of it under."""
import json, math, os, random, shutil, sys, time

import bpy
import numpy as np

HERE34 = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE34)
import plants32 as K
from plants32 import V, U, UP, GOLD, polar, lerp, step, arg, Plant, flare_of, grown, twigs, cone, treefern, TILE

ART34 = os.path.normpath(os.path.join(HERE34, "..", "..", "claude_ue5", "SourceArt", "list34"))
OLD = set(K.ATLAS) | set(K.TILE)
K.ATLAS.update(json.load(open(os.path.join(ART34, "plants34_atlas.json"), encoding="utf-8")))
K.TILE.update({t["id"]: float(t["tile_m"]) for t in json.load(open(os.path.join(ART34, "plants34_tex.json"), encoding="utf-8"))["textures"] if "tile_m" in t})


def pictures_ready():
    """plants32.py reads every picture as P32_<id>: list 32's copied beside, this list's under that name too"""
    old = arg("--tex32", os.path.join(K.ART, "tex", "plants")); os.makedirs(K.TEX, exist_ok=True)
    if os.path.isdir(old):
        for f in os.listdir(old):
            if f.startswith("P32_") and f.endswith(".png") and "_Far_" not in f and not os.path.exists(os.path.join(K.TEX, f)): shutil.copy2(os.path.join(old, f), K.TEX)
    for f in os.listdir(K.TEX):
        if f.startswith("P34_") and f.endswith(".png"):
            q = os.path.join(K.TEX, "P32_" + f[4:])
            if not os.path.exists(q) or os.path.getmtime(q) < os.path.getmtime(os.path.join(K.TEX, f)): shutil.copy2(os.path.join(K.TEX, f), q)


def name34(ob):
    """the object, its mesh and its own slots under this list's names (plants32.py builds them under its own)"""
    ob.name = ob.name.replace("SM_P32_", "SM_P34_"); ob.data.name = ob.name
    for m in ob.data.materials:
        i = m.name[4:]
        if m.name.startswith("P32_") and (i.startswith("Far_") or i not in OLD): m["mid"] = i; m.name = "P34_" + i
    return ob


# ==================================================================================================== parts
def blade(p, fam, el, at, az, elev, L, droop, n=5, fold=0.2, sway0=0.0, tip=0.8, ph=0.5, wide=1.0, roll=0.0, wander=0.3):
    P = p.curve(at, az, elev, L, droop, n, wander); p.leaf(fam, el, P, p.side(P, roll), (sway0, tip), ph, fold, wide=wide, mirror=p.rng.random() < 0.5); return P


def fan(p, at, az, elev, stalk, R, droop, sway0, ph, el="fan1", r=0.014, stem="stem", fold=0.22, roll=0.0, wide=1.0):
    """a fan palm's leaf: its stalk, then the round blade a little folded down its middle and nodding"""
    n = 9; k = max(2, min(n - 3, round(n * stalk / (stalk + R)))); P = p.curve(at, az, elev, stalk + R, droop, n, 0.25, 1.8); S = p.side(P, roll); sw = lambda i: sway0 + (0.75 - sway0) * (i / n) ** 1.4
    p.tube(P[:k + 1], np.linspace(r, r * 0.6, k + 1), "palmfan", 4, [sw(i) for i in range(k + 1)], ph, el=stem); p.leaf("palmfan", el, P[k:], S[k:], (sw(k), 0.85), ph, fold, wide=wide, mirror=p.rng.random() < 0.5)


def hang(p, at, L, el, sway0, ph, n=4, wide=1.0, turn=None, cross=True):
    """a strand hanging from a branch: two strips crossed, wandering a little as it falls"""
    g = p.rng; a = g.uniform(0, 6.28) if turn is None else turn; P = np.array([np.array(at, float) + V(0.05 * L * math.sin(2.2 * t + a), 0.05 * L * math.sin(1.7 * t + 2 * a), -L * t) for t in np.linspace(0, 1, n + 1)]); s = V(math.cos(a), math.sin(a), 0)
    if el[:4] == "vine" and L > 2.1:                              # (a long vine is several lengths of the picture: its leaves keep their size)
        m = max(2, round(L / 1.5)); k = max(2, round(n / m)); Q = lambda t: np.array([np.interp(t, np.linspace(0, 1, n + 1), P[:, c]) for c in range(3)])
        for j in range(m):
            sj, f = lerp(sway0, min(1.0, sway0 + 0.35), j / m), (s, V(-s[1], s[0], 0))[j % 2]
            for d in ((f, V(-f[1], f[0], 0)) if cross else (f,)): p.leaf("hangmoss", g.choice(["vine1", "vine2"]), np.array([Q((j + i / k) / m) for i in range(k + 1)]), d, (sj, min(1.0, sj + 0.35 / m)), ph, 0.0, across=1, wide=1.0, mirror=g.random() < 0.5)
        return
    for d in ((s, V(-s[1], s[0], 0)) if cross else (s,)): p.leaf("hangmoss", el, P, d, (sway0, min(1.0, sway0 + 0.35)), ph, 0.0, across=1, wide=wide, mirror=g.random() < 0.5)


def tuft(p, at, h, sway=0.0, n_=None, w=1.0):
    """a cushion of moss: two crossed cards on the wood's skin"""
    g = p.rng; s_ = g.uniform(0, 3.14); d = U((np.array(n_) if n_ is not None else UP) + UP * 0.6)
    for q in (0, 1.57): p.leaf("hangmoss", g.choice(["tuft1", "tuft2"]), np.array([np.array(at) - d * h * 0.18, np.array(at) + d * h * 0.82]), V(math.cos(s_ + q), math.sin(s_ + q), 0), (sway, sway), 0.5, across=1, wide=w, mirror=g.random() < 0.5)


def stalk34(p, at, az, H, lean, r, sway, ph, fam="bloom", el="stem", n=4):
    P = np.array([np.array(at, float) + V(math.cos(az), math.sin(az), 0) * lean * H * t ** 1.8 + V(0, 0, H * t) for t in np.linspace(0, 1, n + 1)]); p.tube(P, np.linspace(r, r * 0.6, n + 1), fam, 3, [sway * t ** 1.5 for t in np.linspace(0, 1, n + 1)], ph, el=el); return P


# ==================================================================================================== the trees
def RedwoodOld():
    H = 41.0; p = Plant("RedwoodOld", 211, ((0, 0, 28.0), (4.6, 4.6, 13.0))); g = p.rng; z = np.concatenate([[-0.2, 0, 0.35, 0.8, 1.5, 2.6], np.linspace(4.2, H, 24)]); P = np.array([(0.22 * math.sin(q * 0.11) * min(1, max(q, 0) / 6), 0.18 * math.sin(q * 0.09 + 1.2) * min(1, max(q, 0) / 6) - 0.18 * math.sin(1.2) * 0, q) for q in z])
    R = np.array([1.02 * (1 - 0.95 * (max(q, 0) / H) ** 1.05) + 0.02 for q in z]); sway = [0.18 * (max(0, q) / H) ** 2 for q in z]; at = lambda q: V(np.interp(q, z, P[:, 0]), np.interp(q, z, P[:, 1]), q); f0 = flare_of(g, 1.5, 0.55, 8, 0.03)
    p.tube(P, R, "redwood_bark", 28, sway, 0.5, shape=lambda i, q, c: (f0(i, q, c)[0] + 0.045 * math.cos(14 * q + 0.6 * math.sin(c[2] * 0.6)) * max(0.0, 1 - c[2] / 30), 0.0), trunk=True, cap="point")
    for i in range(9): q = g.uniform(9, 16.5); az = g.uniform(0, 6.28); o = at(q); d = polar(az, g.uniform(-0.4, 0.0)); L = g.uniform(0.6, 1.9); s0 = float(np.interp(q, z, sway)); p.tube(np.array([o, o + d * L * 0.6, o + d * L - UP * 0.1]), [0.09, 0.055, 0.025], "redwood_bark", 5, s0, 0.5, cap="point")
    q = 15.5; j = 0
    while q < H - 0.4:
        x = (q - 15.5) / (H - 15.5); full = lerp(3.4, 5.0, step(x, 0.0, 0.22)) * (1 - 0.86 * max(0, (x - 0.2) / 0.8) ** 1.05); az = j * GOLD + g.uniform(-0.3, 0.3); j += 1; L = full * g.uniform(0.7, 1.15); o = at(q); s0 = float(np.interp(q, z, sway)); e0 = lerp(0.05, 0.75, x ** 1.6) + g.uniform(-0.15, 0.15); ph = g.random(); k = 6; B = p.curve(o, az, e0, L, lerp(0.75, 0.35, x), k, 0.4); rb = 0.018 + 0.017 * L; sw = lambda t: s0 + (0.7 - s0) * t ** 1.5
        p.tube(B, np.linspace(rb, rb * 0.22, k + 1), "redwood_bark", 5 if L > 2.5 else 3, [sw(i / k) for i in range(k + 1)], ph); T = np.gradient(B, axis=0); S = p.side(B); t_ = np.linspace(0, 1, k + 1); pt = lambda A, t: np.array([np.interp(t, t_, A[:, c]) for c in range(3)]); m = int(5 + L * 4.6)
        for i in range(m):
            for sd in (-1, 1):
                t = lerp(0.22, 0.98, (i + g.uniform(0.1, 0.9)) / m); ln = lerp(1.25, 0.7, t) * g.uniform(0.75, 1.2) * min(1.0, 0.45 + L / 5); Ti = U(pt(T, t)); d = U(Ti * g.uniform(0.5, 1.0) + pt(S, t) * sd + UP * g.uniform(-0.35, 0.12)); b = pt(B, t); Q = np.array([b, b + d * ln * 0.5, b + U(d - UP * 0.35) * ln * 1.0]); p.leaf("conifer", g.choice(["spray1", "spray2", "spray3", "spray4"]), Q, p.side(Q, g.uniform(-0.5, 0.5)), (sw(t), min(1, sw(t) + 0.2)), ph + g.uniform(-0.04, 0.04), g.uniform(-0.35, 0.05), mirror=g.random() < 0.5)
        Q = np.array([B[-2], B[-1], B[-1] + U(B[-1] - B[-2]) * 0.6]); p.leaf("conifer", "spray1", Q, p.side(Q), (sw(0.8), 0.85), ph, -0.2); q += lerp(0.27, 0.16, x) * g.uniform(0.7, 1.3)
    o = at(H)
    for i in range(5): Q = np.array([o - V(0, 0, 0.4), o + polar(i * 1.26, 1.1) * 0.3, o + polar(i * 1.26, 1.25) * 0.8]); p.leaf("conifer", "spray3", Q, p.side(Q), (0.2, 0.4), 0.5, -0.2)
    for i in range(16): az = g.uniform(0, 6.28); q = g.uniform(0.1, 3.4) ** 1.0; r = float(np.interp(q, z, R)) * f0(0, az, V(0, 0, q))[0]; n_ = V(math.cos(az), math.sin(az), 0); tuft(p, at(q) + n_ * r * 0.97, g.uniform(0.16, 0.34), 0.0, n_, 1.1)
    return p, dict(k=0.42, bend=0.3)


def AraucariaUmbrella():
    H = 27.5; p = Plant("AraucariaUmbrella", 223, ((0, 0, 27.0), (7.0, 7.0, 3.0))); g = p.rng; z = np.concatenate([[-0.2, 0, 0.3, 0.7, 1.3], np.linspace(2.4, H, 22)]); P = np.array([(0.45 * math.sin(q * 0.16 + 0.4) * min(1, max(q, 0) / 5), 0.35 * math.sin(q * 0.12 + 1.0) * min(1, max(q, 0) / 5), q) for q in z]); R = np.array([0.46 * (1 - 0.72 * (max(q, 0) / H) ** 1.3) for q in z])
    sway = [0.22 * (max(0, q) / H) ** 2 for q in z]; at = lambda q: V(np.interp(q, z, P[:, 0]), np.interp(q, z, P[:, 1]), q); p.tube(P, R, "araucaria_bark", 18, sway, 0.5, shape=flare_of(g, 0.6, 0.6, 7, 0.045), trunk=True, cap="point")
    for i in range(8): q = g.uniform(12, 21.5); az = g.uniform(0, 6.28); o = at(q); L = g.uniform(0.3, 1.6); d = polar(az, g.uniform(-0.2, 0.3)); s0 = float(np.interp(q, z, sway)); p.tube(np.array([o, o + d * L * 0.6, o + d * L]), [0.07, 0.045, 0.02], "araucaria_bark", 5, s0, 0.5, cap="point")
    N = 38
    for i in range(N):                                            # (its limbs curve up from the bare trunk to one flat table)
        x = (i + 0.5) / N; q = lerp(22.6, H - 0.15, x ** 0.8); az = i * GOLD + g.uniform(-0.25, 0.25); o = at(q); s0 = float(np.interp(q, z, sway)); ph = g.random(); reach = lerp(7.6, 1.6, x ** 1.25) * g.uniform(0.78, 1.1); topz = 28.6 - 1.5 * (reach / 7.6) ** 2 + g.uniform(-0.35, 0.35); rise = max(0.5, topz - q); k = 7; d = V(math.cos(az), math.sin(az), 0); sd = V(-d[1], d[0], 0); w = g.uniform(-0.6, 0.6); t_ = np.linspace(0, 1, k + 1)
        B = np.array([o + d * reach * t + sd * w * math.sin(t * 2.6) + UP * rise * (1 - (1 - t) ** 1.7) for t in t_]); rb = 0.04 + 0.019 * reach; sw = lambda t: s0 + (0.8 - s0) * t ** 1.5; p.tube(B, rb * (1 - 0.72 * t_), "araucaria_bark", 6, [sw(t) for t in t_], ph); pt = lambda A, t: np.array([np.interp(t, t_, A[:, c]) for c in range(3)]); T = np.gradient(B, axis=0); subs = 3 + int(reach * 1.5)
        for j in range(subs + 1):
            last = j == subs; t = 1.0 if last else lerp(0.48, 0.97, (j + g.uniform(0.2, 0.8)) / subs); b = pt(B, t); Ti = U(pt(T, t)); side = (1 if j % 2 else -1) * U(np.cross(Ti, UP)); ln = 0.35 if last else lerp(1.7, 0.7, t) * g.uniform(0.7, 1.2) * min(1, reach / 4 + 0.3); d1 = U(Ti * g.uniform(0.4, 0.9) + side * (0 if last else 0.95) + UP * g.uniform(0.0, 0.25)); C = np.array([b, b + d1 * ln * 0.55, b + d1 * ln + UP * 0.15 * ln]); s1 = sw(t); ph1 = ph + g.uniform(-0.05, 0.05)
            if not last: p.tube(C, [0.03, 0.022, 0.015], "araucaria_bark", 3, [s1, s1 + 0.03, s1 + 0.06], ph1)
            m = g.randint(8, 10)
            for h in range(m): u = (h + 0.5) / m; e = C[1] * (1 - u) + C[2] * u if h > 2 else C[2]; a = h * GOLD + g.uniform(-0.3, 0.3); l2 = g.uniform(0.6, 1.0); f1 = U(d1 * 0.5 + V(math.cos(a), math.sin(a), 0) * 0.95 + UP * g.uniform(0.0, 0.4)); m1 = e + f1 * l2 * 0.5; f2 = U(f1 + UP * g.uniform(0.4, 1.0)); p.rope("araucaria", g.choice(["rope1", "rope2", "rope1"]), np.array([e, m1, m1 + f2 * l2 * 0.5]), (s1 + 0.05, min(1, s1 + 0.2)), ph1 + g.uniform(-0.02, 0.02), wide=0.85 / l2, turn=g.uniform(0, 1.5))
    return p, dict(k=0.4, bend=0.3)


def MossTree():
    """the swamp's giant: a buttressed trunk in moss, wide limbs, and long beards of moss and vines from them"""
    p = Plant("MossTree", 227, ((0.4, 0, 12.5), (8.2, 8.0, 5.4))); g = p.rng; att = []
    lobes = [((0.8, 0.4, 16.0), (4.2, 4.0, 2.2)), ((-4.6, 2.2, 12.6), (3.6, 3.2, 1.7)), ((5.0, -2.0, 13.0), (3.7, 3.4, 1.8)), ((0.6, -5.2, 11.4), (3.4, 3.2, 1.6)), ((-1.2, 5.6, 11.6), (3.4, 3.0, 1.6)), ((5.6, 3.6, 10.2), (2.9, 2.8, 1.3)), ((-5.6, -3.0, 10.4), (3.1, 3.0, 1.4))]
    for c, s_ in lobes:
        for _ in range(int(16 * s_[0] * s_[1] * s_[2])): d = U(np.array([g.gauss(0, 1) for _ in range(3)])); att.append(np.array(c) + d * np.array(s_) * g.random() ** 0.36)
    zs = [-0.2, 0, 0.3, 0.7, 1.2, 1.8, 2.4, 3.0, 3.6, 4.2, 4.8, 5.4, 6.0]; root = [(0.25 * math.sin(max(q, 0) * 0.35), 0.2 * math.sin(max(q, 0) * 0.28), q) for q in zs]
    r = grown(p, att, root, 0.55, 4.2, 0.9, "moss_bark", 0.82, 0.013, 18.0, flare_of(g, 1.0, 0.85, 6, 0.06), 2.3, (0, 0, 0.06), min_r=0.016, sides=(18, 9, 5, 3)); N, par, rad, ch, sway, phase = r
    p.notes["twigs"] = twigs(p, "conifer", ["spray1", "spray2", "spray3", "spray4"], N, par, rad, ch, sway, phase, 0.05, (0.48, 0.82), 6, 0.85, 0.12, 0.6, 2, (-0.4, 0.1), V(0.4, 0, 10.5), 5200)
    limb = [i for i in range(len(root), len(N)) if 0.018 < rad[i] < 0.16 and N[i][2] > 6.0]; g.shuffle(limb); n = 0
    for i in limb:
        if n >= 210: break
        n += 1; L = min(N[i][2] - 2.6, g.uniform(1.2, 4.2) * (0.7 + 0.6 * g.random())); hang(p, N[i] - V(0, 0, rad[i] * 0.6), L, g.choice(["moss1", "moss2", "moss1", "moss2", "vine1"]), float(sway[i]), float(phase[i]), 4, g.uniform(0.75, 1.15))
    for i in range(10): az = i * GOLD; b = V(math.cos(az), math.sin(az), 0) * g.uniform(1.2, 4.5) + V(0, 0, g.uniform(8.5, 10.0)); j = int(np.argmin(np.linalg.norm(N - b, axis=1))); hang(p, N[j], N[j][2] - 0.7, g.choice(["vine1", "vine2"]), float(sway[j]) * 0.7, float(phase[j]), 7, 0.5, cross=True)
    for i in range(46): az = g.uniform(0, 6.28); q = g.uniform(0.15, 6.0); c = V(np.interp(q, zs, [w[0] for w in root]), np.interp(q, zs, [w[1] for w in root]), q); n_ = V(math.cos(az), math.sin(az), 0); rr = float(np.interp(q, zs, [rad[k] for k in range(len(zs))])) * (1 + 0.45 * math.exp(-q)); tuft(p, c + n_ * rr * 0.96, g.uniform(0.14, 0.32), 0.0, n_, 1.2)
    return p, dict(k=0.4, bend=0.3)


def FanPalm():
    H = 9.2; p = Plant("FanPalm", 229, ((0, 0, H + 0.2), (2.4, 2.4, 2.4))); g = p.rng; z = np.concatenate([[-0.2, 0, 0.2, 0.5], np.linspace(1.0, H, 16)]); P = np.array([(0.55 * (max(q, 0) / H) ** 1.8, 0.12 * math.sin(q * 0.5) * min(1, max(q, 0)), q) for q in z]); R = np.array([0.23 * (1 - 0.35 * max(q, 0) / H) for q in z]); sway = [0.26 * (max(0, q) / H) ** 1.8 for q in z]; f0 = flare_of(g, 0.25, 0.45, 6, 0.03)
    p.tube(P, R, "palm_trunk", 14, sway, 0.5, shape=lambda i, q, c: (f0(i, q, c)[0] * (1 + 0.035 * (i % 2)), 0.0), trunk=True, cap="point"); top = P[-1]; s0 = sway[-1]; at = lambda q: np.array([np.interp(q, z, P[:, k]) for k in range(3)])
    for i in range(46): t = (i + 0.5) / 46; az = i * GOLD + g.uniform(-0.2, 0.2); fan(p, top + V(math.cos(az), math.sin(az), 0) * 0.08 + V(0, 0, 0.1 - 0.25 * t), az, lerp(1.4, -0.25, t ** 0.85) + g.uniform(-0.1, 0.1), g.uniform(0.95, 1.35), g.uniform(0.95, 1.2), lerp(0.35, 0.8, t), s0, g.random(), g.choice(["fan1", "fan2"]), 0.017, roll=g.uniform(-0.3, 0.3))
    for i in range(58):                                           # (its skirt: old leaves folded down against the trunk)
        t = (i + 0.5) / 58; az = i * GOLD + g.uniform(-0.3, 0.3); q = H - 0.25 - 2.9 * t; r_ = float(np.interp(q, z, R)); d = V(math.cos(az), math.sin(az), 0); b = at(q) + d * r_ * 0.9; o_ = lerp(0.5, 0.2, t) * g.uniform(0.7, 1.3); Q = np.array([b, b + d * o_ * 0.8 - UP * 0.25, b + d * o_ - UP * g.uniform(0.7, 0.9), b + d * o_ * 0.95 - UP * g.uniform(1.25, 1.6)]); p.leaf("palmfan", g.choice(["dead1", "dead2"]), Q, V(-d[1], d[0], 0), (s0 * 0.9, s0 + 0.15), g.random(), 0.25, wide=1.15, mirror=g.random() < 0.5)
    return p, dict(k=0.45, bend=0.15)


def WaterPalm():
    """the shores' feather palm: a slim ringed trunk that leans out and rises again, its leaves arching, every leaflet a strip of its own"""
    H = 11.0; p = Plant("WaterPalm", 331, ((2.6, 0, H + 0.1), (3.6, 3.6, 2.6))); g = p.rng; z = np.concatenate([[-0.25, 0, 0.12, 0.3, 0.6], np.linspace(1.0, H, 26)]); lean = lambda q: 2.7 * (1 - (1 - max(q, 0) / H) ** 1.75); P = np.array([(lean(q), 0.16 * math.sin(q * 0.42) * min(1, max(q, 0)), q) for q in z]); R = np.array([0.105 + 0.075 * (1 - max(q, 0) / H) ** 1.5 for q in z]); sway = [0.28 * (max(0, q) / H) ** 1.8 for q in z]; f0 = flare_of(g, 0.28, 0.6, 7, 0.03)
    p.tube(P, R, "palm_trunk", 16, sway, 0.5, shape=lambda i, q, c: (f0(i, q, c)[0] * (1 + 0.05 * (i % 2)), 0.0), trunk=True, cap="point"); top = P[-1]; s0 = sway[-1]; n = 27
    for i in range(n):
        t = (i + 0.5) / n; az = i * GOLD + g.uniform(-0.2, 0.2); L = lerp(2.7, 3.7, step(t, 0, 0.4)) * g.uniform(0.9, 1.08); ph = g.random(); old = t > 0.9; m = 9; B = p.curve(top + V(math.cos(az), math.sin(az), 0) * 0.07 + V(0, 0, 0.12 - 0.3 * t), az, lerp(1.38, -0.2, t ** 0.9) + g.uniform(-0.1, 0.1), L, lerp(0.75, 1.5, t) * g.uniform(0.85, 1.15), m, 0.3); S = p.side(B, g.uniform(-0.35, 0.35)); T = np.gradient(B, axis=0); t_ = np.linspace(0, 1, m + 1); sw = lambda x: s0 + (0.9 - s0) * x ** 1.4; at = lambda A, x: np.array([np.interp(x, t_, A[:, c]) for c in range(3)])
        p.tube(B, np.linspace(0.030, 0.005, m + 1), "palmfan", 4, [sw(x) for x in t_], ph, el="stem_dead" if old else "stem"); k = 34
        for j in range(k):
            for sd in (-1, 1):
                if old and g.random() < 0.3: continue
                x = lerp(0.17, 0.985, (j + g.uniform(0.2, 0.8)) / k); u = (x - 0.17) / 0.83; ln = L * 0.215 * (0.5 + 0.5 * step(u, 0, 0.25)) * (1 - 0.62 * step(u, 0.5, 1.05)) * g.uniform(0.88, 1.1); a = math.radians(lerp(66, 28, u) + g.uniform(-5, 5)); Ti, Si = U(at(T, x)), U(at(S, x)); N = np.cross(Si, Ti); d = U(Ti * math.cos(a) + Si * sd * math.sin(a) + N * g.uniform(0.12, 0.38)); b = at(B, x); Q = [b]
                for e in (0.16, 0.55): d = U(d - UP * e * g.uniform(0.7, 1.3)); Q.append(Q[-1] + d * ln / 2)
                Q = np.array(Q); p.leaf("palmfan" if old else "waterleaf", "stem_dead" if old else g.choice(["blade1", "blade2"]), Q, np.cross(d, N), (sw(x), min(1.0, sw(x) + 0.18)), ph + g.uniform(-0.04, 0.04), 0.3, across=1, wide=0.6 if old else 1.55, mirror=g.random() < 0.5)
    for i in range(9): az = i * GOLD; b = top + V(math.cos(az), math.sin(az), 0) * 0.17 - UP * g.uniform(0.18, 0.42); r = g.uniform(0.07, 0.10); p.tube(np.array([b + UP * r * q for q in (1.0, 0.8, 0.3, -0.3, -0.8, -1.0)]), [r * q for q in (0.1, 0.6, 0.95, 0.95, 0.6, 0.1)], "cattail_head", 8, s0, 0.5, cap="point")          # (its fruit under the leaves)
    return p, dict(k=0.45, bend=0.2)


def LeaningFern():
    p, kw = treefern("LeaningFern", 233, 6.4, 0.24, 0.15, 28, 2.9, 17, 3, 3.1, 14, 5); g = p.rng; T = [np.mean([q for i, q in p.trunk[k * 12:(k + 1) * 12]], axis=0) for k in range(len(p.trunk) // 12)]      # (bent over the water; vines and moss on it)
    for i in range(24): c = T[min(len(T) - 2, 2 + int(g.random() ** 0.8 * (len(T) - 3)))]; n_ = V(math.cos(g.uniform(0, 6.28)), math.sin(g.uniform(0, 6.28)), 0); tuft(p, c + n_ * 0.14, g.uniform(0.12, 0.24), 0.05, n_)
    for k in range(5, len(T) - 1, 2): hang(p, T[k] - V(0, 0, 0.12), min(T[k][2] - 0.4, g.uniform(0.7, 1.9)), g.choice(["vine1", "vine2", "moss1"]), 0.08, g.random(), 4, 0.8)
    return p, kw


# ==================================================================================================== under them
def FanPalmetto():
    p = Plant("FanPalmetto", 239); g = p.rng; p.tube(np.array([(0, 0, -0.2), (0, 0, 0), (0, 0, 0.18)]), [0.12, 0.12, 0.07], "palm_trunk", 8, 0, 0.5, trunk=True, cap="point")
    for i in range(24): t = (i + 0.5) / 24; az = i * GOLD + g.uniform(-0.2, 0.2); fan(p, V(math.cos(az), math.sin(az), 0) * 0.05 + V(0, 0, 0.12), az, lerp(1.45, 0.35, t ** 0.8) + g.uniform(-0.1, 0.1), lerp(0.8, 0.45, t) * g.uniform(0.85, 1.15), g.uniform(0.55, 0.78), lerp(0.3, 0.75, t), 0.03, g.random(), g.choice(["fan1", "fan2"]), 0.011, roll=g.uniform(-0.3, 0.3))
    for i in range(6): az = g.uniform(0, 6.28); fan(p, V(0, 0, 0.1), az, g.uniform(0.0, 0.25), 0.4, 0.6, 0.5, 0.02, g.random(), g.choice(["dead1", "dead2"]), 0.01, "stem_dead", wide=1.2)
    return p, dict(k=0.5)


def BigLeaf():
    p = Plant("BigLeaf", 241); g = p.rng
    for i in range(19):
        t = (i + 0.5) / 19; az = i * GOLD + g.uniform(-0.25, 0.25); o = V(math.cos(az), math.sin(az), 0) * g.uniform(0.04, 0.22); hgt = lerp(1.55, 0.55, t) * g.uniform(0.85, 1.12); ph = g.random(); A = np.vstack([[o - V(0, 0, 0.1)], p.curve(o, az, lerp(1.45, 0.95, t), hgt, 0.55, 5, 0.2)]); sw = np.array([0, 0, 0.05, 0.12, 0.22, 0.32, 0.4]); p.tube(A, np.linspace(0.024, 0.011, 7), "bigleaf", 5, sw, ph, el="stem")
        L = g.uniform(0.62, 0.95) * lerp(1.0, 0.75, t); d = V(math.cos(az), math.sin(az), 0); b = A[-1] - (d * math.cos(0.4) - UP * math.sin(0.4)) * L * 0.29 + UP * 0.006; Q = np.array([b + (d * math.cos(e) - UP * math.sin(e)) * L * s_ for s_, e in ((0.0, 0.3), (0.35, 0.42), (0.7, 0.6), (1.0, 0.78))]); p.leaf("bigleaf", g.choice(["ear1", "ear2"]), Q, p.side(Q, g.uniform(-0.3, 0.3)), (0.4, 0.75), ph, g.uniform(0.12, 0.3), mirror=g.random() < 0.5)
    return p, dict(k=0.5)


def PaddleLeaf():
    p = Plant("PaddleLeaf", 251); g = p.rng
    for s in range(3):
        a0 = s * 2.2 + 0.5; o = V(math.cos(a0), math.sin(a0), 0) * 0.28; Hs = (1.5, 1.1, 0.75)[s]; T = np.array([o - V(0, 0, 0.2), o, o + V(0.03, 0.02, Hs * 0.5), o + V(0.07, 0.03, Hs)]); p.tube(T, [0.13 - 0.02 * s, 0.12 - 0.02 * s, 0.09, 0.055], "bigleaf", 9, [0, 0, 0.04, 0.12], 0.2 + 0.3 * s, el="stem", trunk=s == 0); m = 9 - s
        for i in range(m): t = (i + 0.5) / m; az = i * GOLD + s; p.frond("bigleaf", g.choice(["paddle1", "paddle2"]), T[-1] - V(0, 0, 0.12 * t), az, lerp(1.4, 0.5, t) + g.uniform(-0.1, 0.1), lerp(2.0, 2.5, t) * (1 - 0.14 * s) * g.uniform(0.85, 1.1), lerp(0.7, 1.5, t), 8, g.uniform(0.15, 0.4), g.uniform(-0.3, 0.3), 0.12, g.random(), 0.17, 0.021, wander=0.3)
        for i in range(2): p.frond("bigleaf", "paddle_dead", T[-1] - V(0, 0, 0.2), g.uniform(0, 6.28), -0.3, 1.4, 0.9, 5, 0.3, 0.2, 0.1, g.random(), 0.15, 0.015, "stem_dead")
    return p, dict(k=0.5)


def Agave():
    p = Plant("Agave", 257); g = p.rng; n = 38
    for i in range(n): t = (i + 0.5) / n; az = i * GOLD + g.uniform(-0.08, 0.08); blade(p, "agave", g.choice(["blade1", "blade2"]), V(math.cos(az), math.sin(az), 0) * lerp(0.03, 0.09, t) + V(0, 0, lerp(0.10, -0.05, t)), az, lerp(1.45, 0.16, t ** 0.85), lerp(0.62, 0.86, step(t, 0, 0.5)) * g.uniform(0.9, 1.08), lerp(-0.1, -0.35, t), 5, 0.42, 0.0, 0.12, g.random(), 1.0, wander=0.1)
    return p, dict(k=0.55)


def SilverShrub():
    p = Plant("SilverShrub", 263); g = p.rng
    for j in range(17):
        a = j * GOLD; ph = g.random(); A = p.curve(V(math.cos(a), math.sin(a), 0) * 0.06, a, lerp(1.45, 0.55, j / 16) + g.uniform(-0.1, 0.1), g.uniform(0.75, 1.1), 0.25, 4, 0.5); sw = np.linspace(0, 0.5, 5) ** 1.3; p.tube(np.vstack([[A[0] - V(0, 0, 0.12)], A]), np.linspace(0.013, 0.004, 6), "agave", 3, [0, *sw], ph, el="stem"); t_ = np.linspace(0, 1, 5); m = 12
        for i in range(m): t = lerp(0.22, 1.0, (i + 0.5) / m); b = np.array([np.interp(t, t_, A[:, c]) for c in range(3)]); az = i * GOLD + a; Q = p.curve(b, az, g.uniform(0.35, 1.1), g.uniform(0.26, 0.40), 0.35, 2, 0.3); p.leaf("agave", g.choice(["twig1", "twig2"]), Q, p.side(Q, g.uniform(-0.6, 0.6)), (0.5 * t, min(1, 0.5 * t + 0.3)), ph, g.uniform(-0.2, 0.3), mirror=g.random() < 0.5)
    return p, dict(k=0.5)


def leaves_round(p, n, L, el0=1.35, el1=0.5, droop=(0.5, 1.2), r=0.05, wide=0.42):
    g = p.rng
    for i in range(n): t = (i + 0.5) / n; az = i * GOLD + g.uniform(-0.3, 0.3); blade(p, "waterleaf", g.choice(["blade1", "blade2"]), V(math.cos(az), math.sin(az), -0.02) * r * math.sqrt(t), az, lerp(el0, el1, t), g.uniform(*L), g.uniform(*droop), 5, 0.35, 0.0, 0.75, g.random(), wide)


def TorchLily():
    p = Plant("TorchLily", 269); g = p.rng; leaves_round(p, 34, (0.5, 0.85), droop=(0.7, 1.5), r=0.10)
    for i in range(7): az = i * GOLD; H = g.uniform(0.75, 1.12); ph = g.random(); P = stalk34(p, V(math.cos(az), math.sin(az), 0) * 0.07 * math.sqrt(i), az, H, g.uniform(0.05, 0.28), 0.008, 0.55, ph); d = U(P[-1] - P[-2]); q = P[-1] - d * 0.05; p.rope("bloom", g.choice(["torch1", "torch2"]), np.array([q, q + d * 0.15, q + d * 0.29]), (0.5, 0.65), ph, wide=1.15, turn=g.uniform(0, 1.5)); p.rope("bloom", g.choice(["torch1", "torch2"]), np.array([q, q + d * 0.15, q + d * 0.29]), (0.5, 0.65), ph, wide=1.1, turn=g.uniform(0, 1.5) + 0.78)
    return p, dict(k=0.45)


def YellowSpike():
    p = Plant("YellowSpike", 271); g = p.rng; leaves_round(p, 16, (0.25, 0.45), r=0.09)
    for i in range(8): az = i * GOLD; H = g.uniform(0.35, 0.6); ph = g.random(); P = stalk34(p, V(math.cos(az), math.sin(az), 0) * 0.08 * math.sqrt(i), az, H, g.uniform(0.04, 0.22), 0.007, 0.4, ph); d = U(P[-1] - P[-2]); q = P[-1] - d * 0.03; L = g.uniform(0.32, 0.48); [p.rope("bloom", g.choice(["yellow1", "yellow2"]), np.array([q, q + d * L * 0.5, q + d * L]), (0.4, 0.65), ph, wide=0.95, turn=tn) for tn in (0.2, 0.98)]
    return p, dict(k=0.45)


def OrangeLily():
    p = Plant("OrangeLily", 277); g = p.rng; leaves_round(p, 20, (0.35, 0.6), r=0.10)
    for i in range(6):
        az = i * GOLD; H = g.uniform(0.5, 0.78); ph = g.random(); P = stalk34(p, V(math.cos(az), math.sin(az), 0) * 0.08 * math.sqrt(i), az, H, g.uniform(0.05, 0.3), 0.007, 0.5, ph)
        for h in range(g.randint(1, 2)): lily(p, P[-1 - h], az + h * 2.4, g.uniform(0.115, 0.145), 0.5, ph)
    return p, dict(k=0.4)


def lily(p, at, az, R, sway, ph, el=("olily1", "olily2"), tilt=0.75):
    """six petals curling back round the flower's way out"""
    g = p.rng; d = polar(az, tilt); a = U(np.cross(d, UP)); b = np.cross(d, a)
    for k in range(6):
        q = k * math.pi / 3 + g.uniform(-0.08, 0.08); o = a * math.cos(q) + b * math.sin(q); P = [np.array(at, float)]
        for t in (1.15, 0.75, 0.15, -0.35): P.append(P[-1] + (o * math.cos(t) + d * math.sin(t)) * R / 3.4)
        p.leaf("bloom", g.choice(el), np.array(P), np.cross(o, d) * -1, (sway, sway + 0.08), ph, 0.2, wide=1.15, mirror=g.random() < 0.5)


def Umbel():
    p = Plant("Umbel", 281); g = p.rng; leaves_round(p, 9, (0.25, 0.4), r=0.07, wide=0.5)
    for i in range(9): az = i * GOLD; q = V(math.cos(az), math.sin(az), 0) * 0.11 * math.sqrt(i); H = g.uniform(0.30, 0.68); ph = g.random(); S = stalk34(p, q - V(0, 0, 0.03), az, H, 0.10, 0.006, 0.3, ph); d = U(S[-1] - S[-2]); p.rope("bloom", g.choice(["umbel1", "umbel2"]), np.array([S[-1] - d * 0.02, S[-1] + d * 0.18, S[-1] + d * 0.38]), (0.3, 0.6), ph, wide=0.85, turn=g.uniform(0, 1.5))          # (the picture: a head on the upper part of its stalk)
    for i in range(3):
        az = 1 + i * 2.1; Q = p.curve(V(0, 0, 0.02), az, 0.9, 0.4, 0.7, 5, 0.3); p.leaf("fern", "broad1", Q, p.side(Q), (0.0, 0.5), g.random(), 0.1, wide=0.8)
    return p, dict(k=0.4)


def StarFlower():
    p = Plant("StarFlower", 283); g = p.rng; leaves_round(p, 22, (0.12, 0.24), 1.1, 0.25, r=0.16, wide=0.6)
    for i in range(17):
        az = i * GOLD; o = V(math.cos(az), math.sin(az), 0) * 0.085 * math.sqrt(i); H = g.uniform(0.17, 0.33); ph = g.random(); P = stalk34(p, o, az, H, g.uniform(0.0, 0.25), 0.003, 0.4, ph, n=2); R = g.uniform(0.032, 0.048); d = polar(g.uniform(0, 6.28), g.uniform(0.9, 1.5)); a = U(np.cross(d, V(1, 0.2, 0))); b = np.cross(d, a); c = P[-1]
        p.leaf("bloom", g.choice(["star1", "star2"]), np.array([c - b * R + d * 0.008, c, c + b * R + d * 0.008]), a, (0.4, 0.4), ph, 0.18)
    return p, dict(k=0.35)


# ==================================================================================================== by and on the water
def Reed():
    p = Plant("Reed", 293); g = p.rng
    for i in range(19): az = i * GOLD; o = V(math.cos(az), math.sin(az), 0) * 0.42 * math.sqrt(i / 19); H = g.uniform(1.6, 2.5); a = g.uniform(0, 6.28); P = np.array([o + V(0, 0, -0.15), o + V(0, 0, H * 0.33), o + V(math.cos(az), math.sin(az), 0) * 0.04 * H + V(0, 0, H * 0.67), o + V(math.cos(az), math.sin(az), 0) * 0.15 * H + V(0, 0, H * 0.97)]); p.leaf("waterleaf", g.choice(["reed1", "reed2"]), P, V(math.cos(a), math.sin(a), 0), (0.0, 0.85), g.random(), 0.15, wide=0.85, mirror=g.random() < 0.5)
    return p, dict(k=0.35)


def Cattail():
    p = Plant("Cattail", 307); g = p.rng
    for i in range(30): az = i * GOLD; o = V(math.cos(az), math.sin(az), 0) * 0.32 * math.sqrt(i / 30); blade(p, "waterleaf", g.choice(["blade1", "blade2"]), o - V(0, 0, 0.12), az + g.uniform(-0.6, 0.6), g.uniform(1.32, 1.52), g.uniform(1.3, 2.1), g.uniform(0.1, 0.55), 6, 0.3, 0.0, 0.8, g.random(), 0.30)
    for i in range(9):
        az = i * GOLD + 1; o = V(math.cos(az), math.sin(az), 0) * 0.26 * math.sqrt(i / 9); H = g.uniform(1.45, 2.05); ph = g.random(); P = stalk34(p, o - V(0, 0, 0.12), az, H, g.uniform(0.02, 0.09), 0.007, 0.65, ph, "waterleaf"); d = U(P[-1] - P[-2]); L = g.uniform(0.16, 0.24); r = g.uniform(0.014, 0.019)
        p.tube(np.array([P[-1] - d * 0.005, P[-1] + d * 0.012, P[-1] + d * L * 0.5, P[-1] + d * L * 0.95, P[-1] + d * L]), [r * 0.5, r, r, r * 0.95, r * 0.5], "cattail_head", 8, 0.65, ph, cap="point"); p.tube(np.array([P[-1] + d * L, P[-1] + d * (L + 0.09)]), [0.004, 0.001], "waterleaf", 3, 0.66, ph, el="stem")
    return p, dict(k=0.35)


def LilyPads():
    """a raft of pads on the water's face (z 0), their blossoms over them"""
    p = Plant("LilyPads", 311); g = p.rng; got = []
    for i in range(400):
        if len(got) >= 34: break
        r = g.uniform(0.13, 0.34) * (1.0 if len(got) > 10 else 1.15); d = 1.55 * math.sqrt(g.random()); a = g.uniform(0, 6.28); c = V(math.cos(a) * d, math.sin(a) * d * 0.8, 0)
        if any(np.linalg.norm(c - q) < (r + s) * 0.86 for q, s in got): continue
        got.append((c, r))
    for i, (c, r) in enumerate(got):
        a = g.uniform(0, 6.28); d = V(math.cos(a), math.sin(a), 0); s = V(-d[1], d[0], 0); zz = 0.004 + 0.003 * (i % 4); lift = g.uniform(0.0, 0.012); P = np.array([c + d * r * t + V(0, 0, zz + lift * abs(t) ** 3) for t in (-1, -0.5, 0, 0.5, 1)]); p.leaf("waterleaf", g.choice(["pad1", "pad2"]), P, -s, (0, 0), 0.5, 0.02, wide=1.0)
    for i in range(6):
        c, r = got[i * 5 % len(got)]; a = g.uniform(0, 6.28); at = c + V(math.cos(a), math.sin(a), 0) * r * 0.9 + V(0, 0, 0.018); R = g.uniform(0.07, 0.10)
        for lay, m in ((0, 9), (1, 7), (2, 5)):
            for k in range(m): q = 2 * math.pi * k / m + lay * 0.35 + g.uniform(-0.1, 0.1); o = V(math.cos(q), math.sin(q), 0); e = lerp(0.25, 1.15, lay / 2) + g.uniform(-0.08, 0.08); P = [at + o * 0.01]; [P.append(P[-1] + (o * math.cos(e + j * 0.22) + UP * math.sin(e + j * 0.22)) * R * (1 - 0.12 * lay) / 3) for j in range(3)]; p.leaf("waterleaf", g.choice(["petal1", "petal2"]), np.array(P), np.cross(UP, o) * -1, (0.02, 0.05), 0.5, 0.3, wide=1.2)
        p.tube(np.array([at, at + V(0, 0, 0.03)]), [0.012, 0.016], "waterleaf", 6, 0.02, 0.5, el="yolk", cap="point")
    p.v = [(x, y, max(z, 0.002)) for x, y, z in p.v]; return p, dict(k=0.25)


# ==================================================================================================== wood and rock
def MossLog():
    p = Plant("MossLog", 313); g = p.rng; n = 20; X = np.linspace(-2.7, 2.6, n); R = np.array([lerp(0.44, 0.30, i / (n - 1)) * (0.8 if i in (0, n - 1) else 1) for i in range(n)]); P = np.array([(x, 0.18 * math.sin(x * 0.6), r * 0.72 + 0.03 * math.sin(x * 1.7)) for x, r in zip(X, R)]); a = [g.uniform(0, 6.28) for _ in range(4)]
    f = lambda i, q, c: (1 + 0.07 * math.cos(3 * q + a[0] + c[0]) + 0.05 * math.cos(5 * q + a[1] - c[0] * 1.3), 0.10 * math.sin(5 * q + a[2]) if i in (0, n - 1) else 0.0); O = p.tube(P, R, "moss_bark", 18, 0, 0.5, shape=f)
    for ring, sgn in ((O[0], 1), (O[-1], -1)):
        c = np.mean([p.v[i] for i in ring], 0) + V(sgn * 0.12, 0, 0); m = p.vert(c, 0, 0.5); e = [p.vert(p.v[i], 0, 0.5) for i in ring]
        for k in range(18): k1 = (k + 1) % 18; q = [e[k], e[k1], m]; uv = [(p.v[i][1] / 0.8, p.v[i][2] / 0.8) for i in q]; p.face(q[::-1] if sgn > 0 else q, uv[::-1] if sgn > 0 else uv, "log_rot")
    top = lambda x: (np.array([np.interp(x, X, P[:, k]) for k in range(3)]), float(np.interp(x, X, R)))
    for (x, q, L) in ((-1.3, 1.1, 1.0), (0.4, 2.2, 0.6), (1.5, 0.8, 0.8)): c, r = top(x); d = U(V(0.35, math.cos(q), math.sin(q))); p.tube(np.array([c + d * r * 0.8, c + d * (r + L * 0.5), c + d * (r + L) + UP * 0.08]), [0.09, 0.06, 0.035], "moss_bark", 7, 0, 0.5, cap="point")
    for i in range(80): x = g.uniform(-2.5, 2.45); q = math.pi / 2 + g.gauss(0, 0.62); c, r = top(x); n_ = V(0, math.cos(q), math.sin(q)); tuft(p, c + n_ * r * 0.97, g.uniform(0.08, 0.2), 0.0, n_, 1.25)
    for i in range(7): x = g.uniform(-2.2, 2.2); c, r = top(x); sd = g.choice((-1, 1)); b = V(x, c[1] + sd * (r + 0.05), 0.0); [blade(p, "fern", g.choice(["narrow1", "narrow2"]), b, az, g.uniform(0.6, 1.2), g.uniform(0.3, 0.5), 0.9, 4, 0.15, 0.0, 0.7, g.random()) for az in (sd * 1.57 + g.uniform(-1.4, 1.4) for _ in range(7))]
    for i in range(14): x = g.uniform(-2.3, 2.3); c, r = top(x); sd = g.choice((-1, 1)); hang(p, c + V(0, sd * r * 0.93, r * 0.25), g.uniform(0.18, 0.42), "moss1", 0.0, g.random(), 2, 0.9, cross=False, turn=0.0)
    p.notes["radius_m"] = [0.44, 0.30]; p.notes["length_m"] = 5.3; return p, dict(k=0.5)


def Outcrop():
    """a lake's rock: a broken crag 11 m over the water, its beds dipping to one side, a tower on each side of the spring, its front (+X) a broken face with a notch at the top where the spring comes over"""
    p = Plant("Outcrop", 317); g = p.rng; rnd = np.random.default_rng(317); Na, Hh = 176, 9.0
    lat = rnd.random((64, 64, 3))
    def ns(x, y, k=0):
        i, j = int(math.floor(x)), int(math.floor(y)); u, v = x - i, y - j; u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v); q = lambda a, b: lat[a % 64, b % 64, k]; return (q(i, j) * (1 - u) + q(i + 1, j) * u) * (1 - v) + (q(i, j + 1) * (1 - u) + q(i + 1, j + 1) * u) * v
    wall = [*np.linspace(-4.0, -0.3, 6), *np.linspace(0.0, Hh, 46)]; cap = np.linspace(0.93, 0.0, 14); C0 = V(-7.4, 0, 0)
    beds = [0.0]
    while beds[-1] < Hh + 9: beds.append(beds[-1] + g.uniform(0.8, 2.3))
    shelf = [g.uniform(0.0, 0.55) for _ in beds]
    def plan(q):                                                  # (its outline seen from above: wide and shallow, broken)
        rx, ry = 7.2, 13.2; r = 1 / math.sqrt((math.cos(q) / rx) ** 2 + (math.sin(q) / ry) ** 2); return r * (0.9 + 0.22 * ns(q * 3.1 + 5, 0.3) + 0.05 * ns(q * 11, 4.0))
    def height(q):
        w = (q + math.pi) % (2 * math.pi) - math.pi; top = 0.52 + 0.30 * ns(w * 1.9 + 9, 7.7) + 0.10 * (ns(w * 9 + 3, 2.2) - 0.5)
        for at, h, wd in ((0.0, 0.26, 0.30), (0.62, 0.44, 0.36), (-0.74, 0.30, 0.27), (1.3, 0.16, 0.2), (2.5, 0.22, 0.4)): top += h * math.exp(-((w - at) / wd) ** 2)
        return Hh * top
    dip = lambda y, z: z + 0.17 * y + 1.5 * (ns(y * 0.16 + 30, z * 0.10 + 3, 1) - 0.5)          # (the beds' own height: they dip along the face)
    rows = []; notch = lambda y: math.exp(-(y / 1.15) ** 4)
    for zt in wall:
        row = []; t = max(0.0, zt) / Hh
        for a_ in range(Na):
            q = 2 * math.pi * a_ / Na; hq = height(q); z = zt if zt <= 0 else t * hq; r = plan(q); bi = max(0, int(np.searchsorted(beds, dip(math.sin(q) * r, z) + 2.4, "right")) - 1); step_in = max(0.0, z) * 0.20 + (shelf[bi] - 0.25) * 0.8; blk = (math.floor(4 * ns(q * 7 + bi * 3.7, bi * 1.9 + 0.5, 1)) / 4 - 0.4) * 1.5 + (ns(q * 2.6 + 11, z * 0.16) - 0.5) * 2.2 * (1 - math.exp(-(q if q < 3.14 else q - 6.283) ** 2 / 0.02)); fine = (ns(q * 30, z * 2.2, 2) - 0.5) * 0.38; r = r + 0.5 * max(0.0, -z) - step_in + blk + fine
            v = C0 + V(math.cos(q) * r, math.sin(q) * r, z)
            if v[0] > -3 and z > 0:                               # (the water's way: a groove worn down the face, its lip lower than the rock beside it)
                w_ = notch(v[1]); v[0] -= 0.75 * w_ * (0.35 + 0.65 * t); v[2] -= 1.15 * w_ * t ** 2
            row.append(v)
        rows.append(row)
    for c in cap:
        row = []
        for a_ in range(Na): e = rows[len(wall) - 1][a_]; m = V(-8.2, 0, 0); x, y = lerp(m[0], e[0], c), lerp(m[1], e[1], c); w_ = notch(y) if x > -8 else 0.0; zc = lerp(Hh * 0.80, e[2], c ** 0.8) + (ns(x * 0.9 + 20, y * 0.9 + 20, 2) - 0.5) * 0.9; row.append(V(x, y, lerp(zc, 7.0 + 0.12 * (-x - 2), w_)))
        rows.append(row)
    ids = [[p.vert(v, 0, 0.5) for v in row] for row in rows]; tl = K.TILE["cliff_moss"]; per = np.concatenate([[0], np.cumsum([np.linalg.norm(np.array(rows[8][(k + 1) % Na]) - rows[8][k]) for k in range(Na)])]); per = per / per[-1] * round(per[-1] / tl) * tl
    for i in range(len(rows) - 1):
        for k in range(Na):
            k1 = (k + 1) % Na; q = [ids[i][k], ids[i][k1], ids[i + 1][k1], ids[i + 1][k]]
            if i < len(wall) - 1: vv = lambda v: (dip(v[1], v[2]) + 1.3 * (ns(v[1] * 0.35 + 7, 9.1, 2) - 0.5)) / tl; uv = [(per[k] / tl, vv(rows[i][k])), (per[k + 1] / tl, vv(rows[i][k1])), (per[k + 1] / tl, vv(rows[i + 1][k1])), (per[k] / tl, vv(rows[i + 1][k]))]
            c_ = [np.array(p.v[j]) for j in q]; m_ = np.abs(np.cross(c_[2] - c_[0], c_[3] - c_[1])); m_ = m_ / (m_.max() + 1e-9)          # (a flat ledge, or the back of a tower, takes the picture from its own side: from the wall's it was drawn out in bands)
            if m_[2] > 0.75: uv = [(v[1] / tl, v[0] / tl) for v in c_]
            elif i >= len(wall) - 1: uv = [(v[1 if m_[0] > m_[1] else 0] / tl, v[2] / tl) for v in c_]
            p.face(q, uv, "cliff_moss")
    F = [np.array(rows[len(wall) - 1][k]) for k in range(Na)]; lip = min(F, key=lambda v: abs(v[1]) + (100 if v[0] < C0[0] else 0)); p.notes["lip_cm"] = [round(float(lip[0]) * 100 + 12, 1), 0.0, round(float(lip[2]) * 100 + 4, 1)]
    W = [(rows[i][k], rows[i][(k + 1) % Na], rows[min(i + 1, len(rows) - 1)][k]) for i in range(8, len(rows) - 3) for k in range(Na)]; g.shuffle(W); n = 0      # (moss, ferns and hanging strands where a ledge holds them)
    for a, b, c in W:
        if n > 520: break
        N = np.cross(np.array(b) - a, np.array(c) - a); N = N / (np.linalg.norm(N) + 1e-9)
        if abs(a[1]) < 1.5 and a[0] > -4 and a[2] < 7.4: continue
        if N[2] > 0.55: n += 1; tuft(p, a, g.uniform(0.18, 0.42), 0.0, N, 1.2) if g.random() < 0.62 else [blade(p, "fern", g.choice(["narrow1", "narrow2"]), a, g.uniform(0, 6.28), g.uniform(0.4, 1.1), g.uniform(0.35, 0.6), 0.9, 4, 0.15, 0.0, 0.6, g.random()) for _ in range(6)]
        elif N[2] < 0.35 and a[2] > 2.5 and g.random() < 0.10: n += 1; hang(p, np.array(a) + N * 0.06, min(a[2] - 0.5, g.uniform(0.9, 2.8)), g.choice(["vine1", "vine2"]), 0.0, g.random(), 4, 0.9)
    return p, dict(k=0.5)


PLANTS34 = [RedwoodOld, AraucariaUmbrella, MossTree, FanPalm, WaterPalm, LeaningFern, FanPalmetto, BigLeaf, PaddleLeaf, Agave, SilverShrub, TorchLily, YellowSpike, OrangeLily, Umbel, StarFlower, Reed, Cattail, LilyPads, MossLog, Outcrop]
FAR34 = {"RedwoodOld", "AraucariaUmbrella", "MossTree", "FanPalm"}


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True); pictures_ready(); K.studio(); rec_p = os.path.join(ART34, "plants34.json"); rec = json.load(open(rec_p, encoding="utf-8")) if os.path.exists(rec_p) else {}; obs = {}; fig = K.figure(); K.show(fig, False); fig.data.materials[0] = K.material("figure")
    for fn in PLANTS34:
        name = fn.__name__
        if K.ONLY and name not in K.ONLY: continue
        t = time.time(); p, kw = fn(); ob = p.build(**kw); r = None; fo = None
        if name in FAR34 and "--nofar" not in K.ARGS:
            fo = K.far(ob, name); r = K.measure(fo)
            for s in ("D", "N", "ORM"): shutil.copy2(os.path.join(K.TEX, f"P32_Far_{name}_{s}.png"), os.path.join(K.TEX, f"P34_Far_{name}_{s}.png"))
        if K.SHOTS and "--nopics" not in K.ARGS:
            K.show(ob, True)
            if fo: K.show(fo, False)
            K.pictures(ob, name, fig)
            if fo: K.show(ob, False); K.show(fo, True); K.pictures(fo, name + "_Far", fig); K.show(fo, False)
        name34(ob); K.show(ob, True); K.export(ob); m = K.measure(ob, p)
        if fo: name34(fo); K.show(fo, True); K.export(fo); K.show(fo, False); m["far"] = K.measure(fo)
        elif name in FAR34 and "far" in rec.get(name, {}): m["far"] = rec[name]["far"]
        for q in list(ob.data.materials) + (list(fo.data.materials) if fo else []):      # (back under the name plants32.py finds them by)
            if q.name.startswith("P34_"): q.name = "P32_" + q.name[4:]
        rec[name] = m; print("PLANT34", name, json.dumps(m), f"{time.time() - t:.0f}s", flush=True); K.show(ob, False); obs[name] = ob
        json.dump({f.__name__: rec[f.__name__] for f in PLANTS34 if f.__name__ in rec}, open(rec_p, "w", encoding="utf-8", newline="\n"), indent=1)
    if K.SHOTS and "--grove" in K.ARGS: lakeside(fig)


def lakeside(fig):
    """a lake's shore of the steppes as the game's rules would lay it: the pictures to hold beside the user's"""
    B = {}
    def get(n):
        if n not in B:
            p, kw = next(f for f in PLANTS34 + K.PLANTS if f.__name__ == n)(); B[n] = p.build(**kw); K.show(B[n], False)
        return B[n].data
    g = random.Random(34); sc = bpy.context.scene
    def put(n, x, y, z=0.0, s=(0.85, 1.15), yaw=None): o = bpy.data.objects.new(n + "_g", get(n)); sc.collection.objects.link(o); k = g.uniform(*s); o.location = (x * 100, y * 100, z * 100); o.rotation_euler = (0, 0, g.uniform(0, 6.28) if yaw is None else yaw); o.scale = (k, k, k)
    # the lake: x 9 to 60, its near shore wavy; land round it
    sh = lambda y: 9 + 1.8 * math.sin(y * 0.21) + 0.8 * math.sin(y * 0.6 + 1); far_ = lambda y: 62 + 5 * math.sin(y * 0.07); me = bpy.data.meshes.new("water"); me.from_pydata([(-500, -20000, -30), (20000, -20000, -30), (20000, 20000, -30), (-500, 20000, -30)], [], [(0, 1, 2, 3)]); w = bpy.data.objects.new("water", me); sc.collection.objects.link(w); m = bpy.data.materials.new("water"); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (0.02, 0.05, 0.045, 1); b.inputs["Roughness"].default_value = 0.04; b.inputs["Specular IOR Level"].default_value = 0.6; me.materials.append(m)
    nt = m.node_tree; nz = nt.nodes.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 0.05; bm = nt.nodes.new("ShaderNodeBump"); bm.inputs["Strength"].default_value = 0.05; tc = nt.nodes.new("ShaderNodeTexCoord"); nt.links.new(tc.outputs["Object"], nz.inputs[0]); nt.links.new(nz.outputs[0], bm.inputs["Height"]); nt.links.new(bm.outputs[0], b.inputs["Normal"])
    gr = bpy.data.objects["ground"]; mat = gr.data.materials[0]; vs, fs = [], []; xs = np.concatenate([np.arange(-60, 0, 6.0), np.arange(0, 80, 1.0), np.arange(80, 300, 10.0)]); ys = np.arange(-160, 161, 2.0)
    def hz(x, y): e = max(sh(y) - x, x - far_(y)); return 0.0 + max(-2.5, min(0, e * 0.25)) + (0.10 * max(0, x - far_(y)) if x > 62 else 0) + 0.12 * math.sin(x * 0.5) * math.sin(y * 0.4)
    for x in xs:
        for y in ys: vs.append((x * 100, y * 100, hz(x, y) * 100))
    ny = len(ys)
    for i in range(len(xs) - 1):
        for j in range(ny - 1): fs.append((i * ny + j, (i + 1) * ny + j, (i + 1) * ny + j + 1, i * ny + j + 1))
    m2 = bpy.data.meshes.new("land"); m2.from_pydata(vs, [], fs); m2.materials.append(mat); lo = bpy.data.objects.new("land", m2); sc.collection.objects.link(lo); gr.hide_render = True
    for cr in [q for q in mat.node_tree.nodes if q.type == "VALTORGB"]: cr.color_ramp.elements[0].color = (0.05, 0.06, 0.02, 1); cr.color_ramp.elements[1].color = (0.10, 0.14, 0.04, 1)
    put("Outcrop", 63.5, 14, -0.3, (1, 1), math.pi)
    trees = [("MossTree", 14, 18), ("MossTree", 80, -28), ("AraucariaUmbrella", 70, 34), ("AraucariaUmbrella", 78, 26), ("AraucariaUmbrella", 72, -14), ("AraucariaUmbrella", 88, 4), ("AraucariaUmbrella", 95, 40), ("RedwoodOld", 74, -42), ("RedwoodOld", 84, -50), ("RedwoodOld", 98, -20), ("RedwoodOld", 110, 20), ("RedwoodOld", 105, 60), ("AraucariaOld", 76, 52), ("AraucariaYoung", 72, 6), ("AraucariaYoung", 82, 16), ("Cheirolepis", 70, -28), ("Ginkgo", 74, 44), ("FanPalm", 9, -13), ("FanPalm", 66, -6), ("FanPalm", 69, 24), ("LeaningFern", 10.5, 11), ("TreeFernTall", 6, -9), ("TreeFernTall", 68, -20), ("TreeFern", 5, 7), ("TreeFern", 67, 38), ("TreeFern", 8, 13)]
    for n, x, y in trees: put(n, x, y, hz(x, y))
    for _ in range(46): x = g.uniform(66, 130); y = g.uniform(-90, 90); put(g.choice(["RedwoodOld", "AraucariaUmbrella", "Cheirolepis", "AraucariaYoung", "TreeFernTall", "FanPalm", "Ginkgo"]), x, y, hz(x, y))
    low = [("FanPalmetto", 7), ("BigLeaf", 8), ("PaddleLeaf", 5), ("Agave", 5), ("SilverShrub", 7), ("TorchLily", 15), ("YellowSpike", 10), ("OrangeLily", 9), ("Umbel", 14), ("StarFlower", 34), ("FernLarge", 26), ("FernMid", 70), ("FernLow", 90), ("ClubMoss", 40), ("CycadRosette", 3), ("Williamsonia", 3), ("HorsetailSmall", 16)]
    for n, c in low:
        for _ in range(c): y = g.uniform(-15, 15); x = g.uniform(1.8, sh(y) - 0.4); put(n, x, y, hz(x, y)) if abs(y) < 0.75 * (x + 3) and not (x < 4 and n in ("PaddleLeaf", "FanPalmetto", "BigLeaf", "FernLarge")) else None
        for _ in range(c): y = g.uniform(-45, 45); x = far_(y) + g.uniform(1, 9); put(n, x, y, hz(x, y))
    for _ in range(46): y = g.uniform(-18, 18); x = sh(y) + g.uniform(-0.3, 2.2); put(g.choice(["Reed", "Cattail", "Cattail", "HorsetailGiant"]), x, y, hz(x, y)) if abs(y) > 4.5 else None
    for _ in range(60): y = g.uniform(-45, 45); x = far_(y) - g.uniform(-0.5, 2.5); put(g.choice(["Reed", "Cattail", "HorsetailGiant"]), x, y, hz(x, y)) if abs(y - 14) > 9 else None
    for _ in range(44): y = g.uniform(-24, 24); x = sh(y) + g.uniform(2.2, 14); put("LilyPads", x, y, -0.27)
    put("MossLog", 5.2, -2.6, hz(5, -2.6), (1, 1), 0.6); put("MossLog", 8.6, 5.5, -0.35, (1, 1), 2.4)
    fig.location = (460, 130, 0); K.show(fig, True); sc.world.node_tree.nodes["Background"].inputs[1].default_value = 0.13
    K.shoot(os.path.join(K.SHOTS, "lake_eye.jpg"), (0, 0, 175), (3000, 60, 500), 24, 1920, 1080); K.shoot(os.path.join(K.SHOTS, "lake_floor.jpg"), (100, -330, 150), (1100, 380, 40), 28, 1920, 1080); K.shoot(os.path.join(K.SHOTS, "lake_fall.jpg"), (4300, 900, 180), (6300, 1400, 480), 30, 1920, 1080)


if __name__ == "__main__": main()

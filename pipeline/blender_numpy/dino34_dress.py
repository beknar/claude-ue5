"""dino34_dress.py: what stands on an animal's body besides its head (dino34.py): plates, spikes, armour, a club, sails and humps, spines, feathers. A kind's
`dress` in dinos34.json is a list of {is: plates|tailspikes|shoulder|armour|flank|club|sail|spines|crest_row|feathers|quills, ...}. A place along the body is u:
0 the hips, 1 the shoulders, 2 the neck's top, -1 the tail's tip; lengths in the builder's units (the hips 100 high)."""
import math
import numpy as np
import dino32_sdf as D
from dino32_body import V3, unit
from dino32_parts import horn, plate, surface, bone_at
from dino32_hunters import feather_row


def X(A, u): ln = A.line; return ln.X(u * ln.tl if u < 0 else u * ln.bl if u <= 1 else ln.bl + (u - 1) * ln.nk)


def up_at(A, x):
    """the back's own way back and the way up from it at x"""
    al = unit([-1, 0, (A.back(x - 4) - A.back(x + 4)) / 8]); nn = np.cross(V3(0, 1, 0), al); return al, (nn if nn[2] > 0 else -nn)


def hill(t, peak): return math.sin(math.pi / 2 * (t / peak if t < peak else (1 - t) / (1 - peak))) if 0 < t < 1 else 0.0


PROF = {"kite": None, "tall": [(-0.12, 0.62, 1.6), (0.06, 0.74, 1.5), (0.22, 0.86, 1.1), (0.40, 0.84, 0.9), (0.58, 0.68, 0.7), (0.78, 0.44, 0.5), (0.92, 0.22, 0.4), (1.0, 0.0, 0.0)], "round": [(-0.12, 0.72, 1.6), (0.06, 0.86, 1.5), (0.22, 0.98, 1.1), (0.45, 1.0, 0.9), (0.68, 0.88, 0.7), (0.86, 0.58, 0.5), (0.95, 0.34, 0.4), (1.0, 0.0, 0.0)], "blade": [(-0.12, 0.8, 1.6), (0.06, 0.8, 1.5), (0.25, 0.62, 1.2), (0.5, 0.42, 1.0), (0.75, 0.24, 0.8), (0.9, 0.12, 0.5), (0.96, 0.06, 0.4), (1.0, 0.0, 0.0)]}


def plates(A, o):
    """upright plates in two rows (by turns, or in pairs): from u0 (the neck's) to u1 (the tail's), the tallest at `peak`; past `spikes` they are spikes"""
    n = o["n"]; h, u0, u1 = o["h"], o["from"], o["to"]; sp = o.get("spikes"); pk = o.get("peak", 0.5)
    for i in range(n):
        t = (i + 0.5) / n; u = u0 + (u1 - u0) * t; x = X(A, u); v = o.get("least", 0.22) + (1 - o.get("least", 0.22)) * hill(t, pk); H = h * v; al, nn = up_at(A, x); z = A.back(x)
        for y in ((1, -1) if o.get("pairs") else ((1,) if i % 2 == 0 else (-1,))):
            off = min(o.get("apart", 5.0), 2 + 0.1 * H); base = V3(x, y * off, z - 1.6)
            if sp is not None and u < sp: horn(A, bone_at(A, x), [base, base + nn * H * 0.5 + V3(-0.08 * H, y * 0.10 * H, 0), base + nn * H * 0.92 + V3(-0.42 * H, y * 0.22 * H, 0)], 0.105 * H + 1.3, "spike", 7, False, 0.7, 0.8, m=6)
            else: plate(A, bone_at(A, x), base, nn + V3(0, y * o.get("splay", 0.17), 0), al, H, H * o.get("wide", 0.9), 1.9 + 0.04 * H, n=8, prof=PROF[o.get("shape", "kite")])


def tailspikes(A, o):
    """pairs of long spikes at the tail's end"""
    for i in range(o.get("pairs", 2)):
        x = X(A, -0.985 + 0.10 * i + o.get("at", 0.0)); L = o["L"] * (1 - 0.08 * i); z = A.axis_at(x)[2] + 1; b = V3(x, 1.5, z); e = V3(-0.55, 0.80, o.get("up", 0.18)); e = unit(e); horn(A, bone_at(A, x), [b, b + e * L * 0.5 + V3(0.06 * L, 0.06 * L, 0), b + e * L], o.get("r", 0.10) * L, "spike", 9, True, 0.6, m=7)


def shoulder(A, o):
    """a great spike from each shoulder (or hip)"""
    for q in o["at"]:
        u, ang, L, r = q[:4]; way = unit(q[4]) if len(q) > 4 else unit((-0.35, 1, 0.05)); p, nn = surface(A, X(A, u), ang, 160); bend = V3(*(q[5] if len(q) > 5 else (0, 0, 0))); horn(A, bone_at(A, X(A, u)), [p - way * L * 0.10, p + way * L * 0.45 + bend * L * 0.12, p + way * L + bend * L * 0.5], r, "spike", 9, True, 0.68, o.get("flat", 0.75), m=7)


def scute34(A, bone, p, nrm, al, size, h, wide=0.8, tag="scute", side=True, n=6):
    """a keeled bony plate of few triangles"""
    nrm = unit(nrm); al = unit(al - nrm * (al @ nrm)); pts = [p - nrm * size * 0.2, p + nrm * h * 0.16, p + nrm * h * 0.62 - al * size * 0.06, p + nrm * h - al * size * 0.20]; r = np.array([1.0, 0.95, 0.60, 0.0]) * size; A.tube(tag, pts, r * wide * np.array([1, 0.96, 0.7, 0]), r, bone, up=al, n=n, side=side)


def armour(A, o):
    """rows of bony plates: [degrees round from the back, how many, size, height (a share of the size), from u, to u]"""
    for ang, n, size, h, u0, u1 in o["rows"]:
        for i in range(n):
            u = u0 + (u1 - u0) * (i + 0.5) / n; x = X(A, u); s = size * (1 - 0.45 * max(0, -u) ** 0.8) * (1 - 0.35 * max(0, u - 1)); p, nn = surface(A, x, max(ang, 0.01), 160); nn = nn if ang else up_at(A, x)[1]; scute34(A, bone_at(A, x), p, nn, V3(-1, 0, 0), s, h * s, o.get("wide", 0.8), side=ang > 0)


def flank(A, o):
    """a fringe of spikes along each side"""
    n = o["n"]; u0, u1 = o["from"], o["to"]
    for i in range(n):
        t = (i + 0.5) / n; u = u0 + (u1 - u0) * t; x = X(A, u); L = o["L"] * (1 - (1 - o.get("least", 0.35)) * t); p, nn = surface(A, x, o.get("ang", 88), 160); w = unit(nn * 1.0 + V3(o.get("back", -0.45), 0, o.get("up", 0.12))); horn(A, bone_at(A, x), [p - w * L * 0.25, p + w * L * 0.45, p + w * L * 0.95 + V3(-0.12 * L, 0, 0)], L * o.get("r", 0.38), "spike", 6, True, 0.75, o.get("flat", 0.55), m=5)


def club(A, o):
    r = o["r"]; x = X(A, -1.0); z = A.axis_at(X(A, -0.97))[2]; tl = A.names["tail"][-1]
    for dx, y, q in ((0.0, 0.52 * r, (1.0 * r, 0.70 * r, 0.52 * r)), (-0.85 * r, 0.34 * r, (0.56 * r, 0.42 * r, 0.40 * r))): A.field.ell("club", (x + 0.2 * r + dx, y, z), q, tl, 0.26 * r, True, "club")


def sail(A, o):
    """a sail or a hump along the back: from u0 (front) to u1, h high at `peak` (a share from the front), w half as thick; flat: how long it stays high"""
    u0, u1, h, w = o["from"], o["to"], o["h"], o.get("w", 2.2); pk, fl = o.get("peak", 0.5), o.get("flat", 0.75); rows = []; N = 11
    for i in range(N): t = i / (N - 1); x = X(A, u0 + (u1 - u0) * t); v = max(hill(0.02 + 0.96 * t, pk), 0.02) ** (1.6 - 1.2 * fl); rows.append((x, 0, A.back(x) - 0.28 * h ** 0.5 * 4, w * (0.55 + 0.45 * v), max(h * v, 1.2) + 1.2 * h ** 0.5, 5 + 0.05 * h))
    nm = A.names["tail"][:4][::-1] + ["pelvis"] + A.names["spine"] + A.names["neck"]; lo, hi = X(A, u1), X(A, u0); nm = [b for b in nm if min(A.seg(b)[0][0], A.seg(b)[1][0]) < hi and max(A.seg(b)[0][0], A.seg(b)[1][0]) > lo]; A.field.loft("sail", rows, nm, o.get("k", 5.0), zone="sail", samples=110, cap=(4, 4)); q = sorted((r[0], r[2] + r[4], A.back(r[0])) for r in rows); A.sail_x = np.array(sorted(q + [tuple(r) for r in getattr(A, 'sail_x', [])]))  # two humps: both, or the coat reads the first as all rim
    if o.get("rays", True) and w < 5:
        for i in range(int(abs(hi - lo) / o.get("ray", 9.0))):
            x = lo + (i + 0.7) * o.get("ray", 9.0); top = float(np.interp(x, A.sail_x[:, 0], A.sail_x[:, 1])); b = A.back(x)
            if top - b > 9: A.field.crease(f"ray{i}", [(x, w, b + 1), (x + 0.5, w * 0.9, b + (top - b) * 0.5), (x + 1, w * 0.7, b + (top - b) * 0.92)], -0.8, 1.6, True)


def spines(A, o):
    """long bony spines in pairs along the neck and back: from u0 to u1, L the longest at `peak`, way: back - or forward +"""
    n = o["n"]
    for i in range(n):
        t = (i + 0.5) / n; x = X(A, o["from"] + (o["to"] - o["from"]) * t); L = o["L"] * (0.25 + 0.75 * hill(t, o.get("peak", 0.5))); al, nn = up_at(A, x); b = V3(x, 1.4, A.back(x) - 1); w = unit(nn - al * o.get("way", -0.5) * 1.0 + V3(0, o.get("splay", 0.16), 0)); horn(A, bone_at(A, x), [b, b + w * L * 0.5, b + w * L * 0.98 - al * L * 0.12 * np.sign(o.get("way", -0.5))], o.get("r", 1.5), "spike", 6, True, 0.45, m=6)


def crest_row(A, o):
    """a single row of small spines or knobs down the middle of the back"""
    n = o["n"]
    for i in range(n):
        t = (i + 0.5) / n; x = X(A, o["from"] + (o["to"] - o["from"]) * t); L = o["L"] * (0.45 + 0.55 * hill(t, o.get("peak", 0.5))); al, nn = up_at(A, x); b = V3(x, 0, A.back(x) - 0.8)
        if o.get("blunt"): scute34(A, bone_at(A, x), b + nn * 0.8, nn, V3(-1, 0, 0), L * 0.7, L * 0.7, 0.55, side=False)
        else: horn(A, bone_at(A, x), [b, b + nn * L * 0.5 + al * L * 0.12, b + nn * L * 0.9 + al * L * 0.45], L * o.get("r", 0.20) + 0.5, "spike", 5, False, 0.7, 0.7, m=5)


def feathers(A, o):
    """vanes: arm (the wings), tail (a fan, or `frond` all along), head (a crest), leg (breeches), back (a shaggy ruff): each its length"""
    few = dict(few=True); rng = np.random.default_rng(4); hf, k = A.hf, A.k_head
    if o.get("arm"):
        S, E, W, K = [np.array(q, float) for q in A.arm]; L = o["arm"]; ro, wy, bn, ln = [], [], [], []
        for i in range(8): t = i / 7; ro.append(E + (W - E) * t + V3(0, 0.8, -0.5)); wy.append((-0.80 + 0.30 * t, 0.26, -0.55 + 0.15 * o.get("lift", 0))); bn.append({"forearm*": 1.0}); ln.append(L * (0.62 + 0.38 * t))
        for i in range(4): t = i / 3; ro.append(W + (K - W) * t + V3(0, 0.8, -0.3)); wy.append((-0.50 + 0.25 * t, 0.30, -0.60)); bn.append({"hand*": 1.0}); ln.append(L * (1.05 - 0.16 * t))
        feather_row(A, bn, ro, wy, ln, 0.115 * L, (0.2, 1, 0.3), "featherW", **few); feather_row(A, bn[:8:2], [r + V3(0, 1.0, 0.8) for r in ro[:8:2]], wy[:8:2], [v * 0.55 for v in ln[:8:2]], 0.14 * L, (0.2, 1, 0.3), "featherC", **few)
    if o.get("tail"):
        L = o["tail"]; n = 9; u0 = o.get("tail_from", -0.45)
        for i in range(n): t = i / (n - 1); u = u0 - (0.97 + u0) * t; x = X(A, u); z = A.axis_at(x)[2]; feather_row(A, [bone_at(A, x)], [(x, 0.6, z + 0.5)], [(-0.80 - 0.2 * t, o.get("fan", 0.62) * (1 - 0.45 * t), 0.02)], [L * (0.65 + 0.35 * t)], 0.12 * L, (0, 0, 1), "featherT", bend=0.03, **few)
        x = X(A, -0.985); feather_row(A, [bone_at(A, x)], [(x, 0.0, A.axis_at(x)[2] + 0.2)], [(-1, 0.05, 0.02)], [L], 0.12 * L, (0, 0, 1), "featherT", bend=0.03, **few)
    if o.get("head"):
        L = o["head"]; m = o.get("head_n", 6)
        for i in range(m): feather_row(A, "head", [hf.p(20 - 8 * i * 6 / m, 2.5 + 0.9 * i, 21 - 0.5 * i ** 1.6)], [hf.v(-0.9 + 0.5 * o.get("rise", 0) * (1 - i / m), 0.14, 0.55 - 0.05 * i + 0.6 * o.get("rise", 0))], [L * (0.8 + 0.05 * i)], 0.14 * L + 0.3, hf.v(0.3, 0.2, 1), "featherH", bend=0.10, **few)
    if o.get("back"):
        L = o["back"]; ln = A.line; st = max(L * 0.62, 6.0)
        for x in np.arange(X(A, 1.75), X(A, -0.25), -st):
            for a in ((10, 44) if x > X(A, 1.0) else (12,)): p, nn = surface(A, x + rng.uniform(-1, 1), a + rng.uniform(-5, 5), 120); d = unit(V3(-1, 0, 0) + nn * nn[0] + V3(0, 0, -0.06) + nn * 0.22); feather_row(A, [bone_at(A, x)], [p], [d], [L * rng.uniform(0.85, 1.2)], 0.17 * L, nn, "featherB", bend=0.12, n=3, **few)
    if o.get("leg"):
        L = o["leg"]; l = A.legs[0]["bones"]; kn, an = A.seg(l[1]); bl = A.seg(l[2])[1]
        for i in range(6): t = i / 5; q = an + (bl - an) * t * 0.8; feather_row(A, [{"meta*": 1.0}], [q + V3(-1.0, 0.8, 0)], [(-0.85, 0.42, -0.2 - 0.3 * t)], [L * (0.75 + 0.25 * math.sin(math.pi * t))], 0.12 * L, (0.2, 1, 0.3), "featherW", **few)


def quills(A, o):
    """bristles standing in a row over the tail or the back"""
    n = o["n"]; rng = np.random.default_rng(6)
    for i in range(n): t = i / (n - 1); x = X(A, o["from"] + (o["to"] - o["from"]) * t); al, nn = up_at(A, x); L = o["L"] * (0.55 + 0.45 * hill(0.05 + 0.9 * t, 0.45)) * rng.uniform(0.85, 1.1); d = unit(nn + al * (o.get("lay", 0.8) + 0.3 * t) + V3(0, rng.uniform(-0.22, 0.22), 0)); feather_row(A, [bone_at(A, x)], [(x, 0, A.back(x) - 0.4)], [d], [L], 0.7 + 0.012 * L, V3(0, 1, 0), "featherQ", side=False, bend=0.10, n=3, few=True)


DO = dict(plates=plates, tailspikes=tailspikes, shoulder=shoulder, armour=armour, flank=flank, club=club, sail=sail, spines=spines, crest_row=crest_row, feathers=feathers, quills=quills)


def dress(A, last=False):
    """the soft shapes first (they are the skin's), the pieces after the whole skin stands"""
    for o in A.p.get("dress", []):
        if (o["is"] in ("sail", "club")) != last: DO[o["is"]](A, o)

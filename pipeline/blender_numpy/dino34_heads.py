"""dino34_heads.py: the heads of dino34.py's animals: a skull and a jaw by type, in hundredths of the head's length (x forward from the neck's joint,
z up), then what stands on it. A kind's `head` in dinos34.json: {type, len (hips 100 high), pitch (nose down), w, d (width, depth, as shares of the type's),
eye (its size, a share), on: [things]}; the things: fin (a thin crest in the middle, or a pair with y), horn, tube, dome, nodes, boss, bump, frill, dewlap"""
import math
import numpy as np
import dino32_sdf as D
from dino32_body import V3, unit
from dino32_parts import horn
import dino32_hunters as H32

# type: the skull's rows x, z, half width, rise, fall; the jaw's; the jaw's hinge x, z; its rest gape; the eye's x, z, r; the nostril's x, z, r; the teeth
# (above, below, longest, from) or None; where the horny beak begins above and below (or None); the cheeks x0, x1 or None; the section's squareness
T = {
    "hunter": dict(up=[(-10.8, 4.3, 19.4, 22.6, 22.6), (12.9, 5.4, 23.7, 24.7, 26.9), (32, 4.3, 20.4, 24.7, 23.7), (51.6, 1, 15, 21.5, 18.3), (71, -3.2, 12.4, 18.3, 15), (88, -6.5, 10.3, 15.6, 11.8), (100, -8.6, 6.5, 10.8, 8.1)], jaw=[(2, -20.4, 20.4, 9.7, 11.8), (26, -24.7, 17.7, 7.5, 11.8), (51.6, -24.7, 11.8, 7, 10.8), (77, -22.6, 9.2, 6.5, 9.7), (94.6, -21.5, 5.4, 4.8, 6.5)], pivot=(8.6, -14), gape=13, eye=(32, 13, 4.9), nostril=(91, 0, 3), tooth=(12, 11, 9.4)),
    "rex": dict(up=[(-11.8, 3.9, 24.8, 20.9, 22.2), (9.2, 4.6, 32, 24.2, 26.1), (26, 3.9, 29.4, 23.5, 23.5), (43, 1.3, 22.9, 21.6, 19.6), (62.7, -2, 19.6, 20.3, 16.3), (79.7, -4.6, 18, 18.6, 14.4), (92.8, -7.2, 14, 15, 11.4), (100, -9.2, 8.2, 9.2, 7.5)], jaw=[(2.6, -19, 26.8, 9.2, 13.7), (23.5, -22.9, 24.2, 7.2, 15.7), (45.8, -24.2, 19, 6.5, 15.7), (65.4, -23.5, 16, 6.5, 15), (82.4, -21.6, 13.7, 6.5, 13.4), (94, -20.3, 7.8, 4.6, 8.5)], pivot=(7.8, -13), gape=13, eye=(30, 12.4, 4.5), nostril=(90, 0.7, 3), tooth=(11, 11, 9.8)),
    "croc": dict(up=[(-8.6, 2.5, 15.4, 15.4, 16.7), (8.6, 3.1, 18.5, 16, 18.5), (24.7, 1.2, 16, 14.8, 14.8), (40.7, -2.5, 10.5, 11, 9.9), (56.8, -5.6, 7.7, 8.6, 6.8), (72.8, -8, 6.5, 7.1, 5.6), (85.2, -9.3, 7.4, 6.8, 6.2), (93.8, -10.5, 7.1, 5.6, 5.9), (100, -12.3, 4.3, 3.4, 3.7)], jaw=[(1.2, -13, 15.4, 6.2, 8.6), (21, -16, 13, 4.9, 8.6), (43, -16.7, 8.3, 4.3, 6.8), (66.7, -16.7, 5.9, 4, 5.9), (84, -17, 7.7, 4, 5.9), (95.7, -17.3, 4.9, 2.8, 4)], pivot=(6.2, -8.6), gape=13, eye=(26.5, 7.7, 3.4), nostril=(60, -1, 1.9), tooth=(16, 14, 7, 0.3)),
    "raptor": dict(up=[(-9.8, 2.4, 16.5, 18.1, 18.1), (11.8, 3.9, 19.3, 19.3, 19.7), (31.5, 2.4, 16.1, 17.7, 15.7), (53, -1.2, 10.6, 13, 11), (75, -3.5, 8.7, 11, 8.7), (90.6, -4.7, 7.5, 9.8, 7.5), (100, -6.3, 4.3, 5.9, 4.7)], jaw=[(3.9, -15.7, 16.5, 7.9, 9.4), (27.6, -19.7, 13.8, 5.9, 8.7), (55, -19.3, 9, 5.1, 7.5), (80.7, -17.7, 7.1, 4.7, 6.3), (96, -17.3, 3.9, 3.1, 3.9)], pivot=(7.9, -10.2), gape=13, eye=(32, 8, 6), nostril=(86.6, 1.2, 2.2), tooth=(11, 10, 6.4)),
    "slim": dict(up=[(-15, -3, 14, 13, 14.5), (10, 2.5, 19, 18, 19.6), (35, 3, 17.6, 18.6, 16.6), (59, -1, 11.7, 13.7, 11.7), (82, -4, 8.8, 10.8, 8.8), (100, -6, 4.9, 6.4, 5.4)], jaw=[(4, -16.6, 17.6, 8.3, 9.8), (29, -20.6, 14.7, 6.4, 9.3), (59, -20, 9.8, 5.4, 7.8), (94, -18.6, 4.9, 3.4, 4.4)], pivot=(8.8, -10.8), gape=13, eye=(36, 8.3, 7.6), nostril=(87, 0, 2.3), tooth=(10, 9, 5.6)),
    "bird": dict(up=[(-1.9, 2.2, 12.6, 11.9, 14.1), (14.8, 5.2, 18.5, 17, 17.8), (37, 3.7, 17, 16.3, 14.8), (59, 0, 11.5, 11, 8.9), (74, -3, 8.5, 8.1, 6.3), (100, -6.7, 5.2, 4.8, 4.1)], jaw=[(3.7, -12.6, 13.3, 6.7, 8.1), (44, -14.8, 9.6, 4.8, 6.7), (92.6, -14.4, 4.8, 3.3, 4.1)], pivot=(11, -9), gape=4, eye=(28, 8, 7.4), nostril=(67, 2.2, 2.2), beak=(50, 46)),
    "parrot": dict(up=[(-10, 3, 16, 17, 20), (14, 9, 20, 21, 25), (38, 10, 18, 22, 23), (62, 5, 13, 20, 18), (82, -4, 9, 16, 14), (95, -14, 5, 11, 10), (100, -22, 2.4, 5, 7)], jaw=[(4, -20, 16, 8, 10), (34, -27, 14, 7, 13), (62, -28, 10.5, 9, 12), (88, -25, 5.5, 8, 8)], pivot=(10, -14), gape=4, eye=(33, 12, 7.6), nostril=(74, 8, 2.6), beak=(56, 48)),
    "leaf": dict(up=[(-9, 1, 13, 13, 15), (13, 4, 17, 16.5, 18), (36, 3, 15, 15.5, 15), (60, -2, 10.5, 12, 11), (82, -6, 8, 9.5, 8), (100, -11, 4.8, 5, 5)], jaw=[(4, -14, 14, 7, 8), (34, -18, 11.5, 5.5, 8.5), (66, -18.5, 8, 5, 7.5), (93, -18, 4.6, 3.6, 4.6)], pivot=(10, -10), gape=4, eye=(30, 7, 5.4), nostril=(80, -0.5, 2.4), beak=(72, 70), cheek=(14, 46)),
    "browser": dict(up=[(-10, 1, 15, 16, 19), (14, 3, 19, 18.5, 22), (38, 1, 17, 17, 19.5), (60, -4, 13, 13.5, 14.5), (80, -9.5, 9.4, 10, 10), (100, -17, 4.6, 5, 6)], jaw=[(5, -20, 15, 7.5, 9.5), (32, -24.5, 13, 6, 9.5), (60, -23.5, 9.6, 5.4, 8), (90, -23, 5, 4, 5.4)], pivot=(11, -13.5), gape=3.5, eye=(33, 8, 7.6), nostril=(82, -3, 2.6), beak=(76, 70), cheek=(15, 52)),
    "duck": dict(up=[(-7.7, 1.9, 13.5, 14.4, 16.3), (13.5, 3.8, 14.9, 16.3, 20.2), (34.6, 1.9, 13, 16.3, 18.3), (55.8, -2.9, 11, 13.5, 13.5), (73, -7.7, 11.5, 10.6, 9.1), (86.5, -11.5, 13.9, 8.2, 6.7), (100, -17, 12, 5, 5.6)], jaw=[(5.8, -19.2, 12, 6.7, 9.6), (28.8, -23, 11.5, 5.8, 10.6), (53.8, -22, 9.6, 4.8, 9.6), (75, -22.6, 10.6, 3.8, 6.7), (92, -25, 10.6, 2.9, 4.8)], pivot=(11.5, -13.5), gape=3, eye=(25, 7.7, 4.6), nostril=(81, -5, 3.2), beak=(82, 80), cheek=(11, 38)),
    "horse": dict(up=[(-9, 1.5, 14, 15, 18), (13, 3, 16.5, 17, 22), (36, 0.5, 14.5, 16.5, 20), (59, -4.5, 11.5, 14, 15.5), (79, -9, 10, 12, 11), (92, -13, 9, 9.5, 8.5), (100, -18, 6, 5.5, 6.5)], jaw=[(5.5, -20, 13.5, 7, 10), (30, -25, 12.5, 6, 11), (57, -24, 10, 5, 9.5), (78, -24, 8.6, 4, 7), (93, -25.5, 6, 3, 5)], pivot=(11, -14), gape=3, eye=(27, 8.5, 4.9), nostril=(84, -4, 3.2), beak=(85, 82), cheek=(12, 44)),
    "horned": dict(up=[(-9, 2.6, 19.9, 18, 19.2), (14, 5, 24.4, 19.9, 26.9), (33, 2.6, 21.8, 19.9, 26.9), (51, -1.3, 16, 19.2, 21.8), (68, -3.8, 10.9, 17.3, 16.7), (82, -8, 7, 14, 12), (94, -13.5, 3.8, 9.4, 9.8), (100, -21, 1.6, 4.5, 7)], jaw=[(3.8, -24.4, 16.7, 7.7, 10.3), (28.8, -30, 13.5, 5.8, 11.5), (54.5, -28.8, 9.3, 6.4, 10.9), (73, -25, 6.1, 7, 9.6), (92, -23, 2.6, 3.6, 6)], pivot=(14, -16.7), gape=3, eye=(36.5, 6, 4.9), nostril=(74, 0.6, 4.2), beak=(76, 70), cheek=(13, 56)),
    "low": dict(up=[(-7.5, 1.9, 22, 20, 22), (19, 1.9, 22, 20, 20), (45, 0, 17.6, 17.6, 15), (71, -5, 12.6, 13, 11), (89, -8, 9.2, 9.6, 9.4), (100, -13, 5, 5, 7.5)], jaw=[(7.5, -15, 18, 9.4, 13), (38, -20.8, 15, 7.5, 10.4), (68, -21.7, 11, 6.6, 8.5), (89, -20.8, 6.8, 4.9, 6.4)], pivot=(15, -11.3), gape=3.5, eye=(32, 7.5, 6.4), nostril=(85, 0, 3), beak=(74, 72), cheek=(15, 42)),
    "wide": dict(up=[(-8.5, 2.8, 39, 20, 24), (22.5, 4.2, 42, 21, 24), (51, 1.4, 35, 20, 18.3), (76, -3, 26.8, 17, 12.7), (93, -9, 19, 10, 9.6), (100, -13, 13, 5.6, 7)], jaw=[(11, -19.7, 32, 8.5, 12.7), (42, -24, 26, 7, 11.3), (73, -25.4, 18, 5.6, 8.5), (93, -25.4, 12, 4.2, 5.6)], pivot=(17, -14), gape=3.5, eye=(46.5, 6.3, 6.4), nostril=(91.5, 0, 4), beak=(82, 80), cheek=(14, 45), n=2.7),
    "box": dict(up=[(-9, 0, 16, 16, 22), (16, 5, 22.5, 23, 24), (42, 6, 21, 24, 20.5), (66, -2, 18.5, 17.5, 14), (87, -8, 16, 11.5, 10), (100, -12, 11.4, 7.6, 7.4)], jaw=[(7, -24, 19, 9, 12.5), (39, -27, 17.6, 7.4, 11.4), (70, -26, 15, 6.8, 9), (93, -25, 10, 5, 6.2)], pivot=(16, -16), gape=5, eye=(29, 7.5, 6.6), nostril=(64, 8, 4), tooth=(9, 8, 5.6, 0.56), cheek=(14, 38)),
    "spoon": dict(up=[(-9, 0, 14, 13.5, 16), (14, 3, 18, 16.5, 18.5), (40, 1.5, 15.5, 14.5, 14), (62, -3.5, 13, 11.5, 10), (82, -8, 13.6, 8.8, 8), (95, -11.5, 12.8, 6, 6.4), (100, -14, 9, 4, 4.2)], jaw=[(7, -18, 15, 7, 8.6), (38, -20.5, 12.8, 5.5, 7.6), (68, -20.5, 11.4, 4.6, 6.2), (93, -21, 9.6, 3.4, 4.4)], pivot=(15, -12), gape=5, eye=(27, 6, 5.4), nostril=(46, 11, 2.6), tooth=(10, 9, 4.4, 0.7), cheek=(14, 34)),
    "goose": dict(up=[(-10, 1, 15, 16, 17), (10, 4, 18, 18, 19), (27, 4, 16, 17, 16), (42, -1, 11.5, 11.5, 10), (62, -7, 9, 7, 6), (84, -11, 9.4, 4.6, 4), (100, -14, 6.4, 2.6, 2.6)], jaw=[(5, -13, 13, 5, 7), (34, -15.5, 10.5, 4, 6), (64, -16.5, 8.4, 3, 4), (96, -18.4, 6, 1.8, 2)], pivot=(18, -9), gape=2, eye=(24, 8, 5), nostril=(62, -2.6, 2.4), beak=(41, 36)),
    "wader": dict(up=[(-10, 1, 13, 14, 15), (8, 4, 15.5, 16, 16.5), (24, 3, 13, 15, 14), (40, 0, 9.4, 11.5, 10), (60, -4, 7.4, 8.6, 7), (76, -12, 6, 7, 6), (92, -27, 3.6, 5, 5), (100, -38, 1.6, 2.6, 2.6)], jaw=[(5, -11, 11, 4.4, 6), (34, -14, 8.4, 4, 6.4), (58, -18, 6.8, 5, 6.4), (76, -26, 5, 5, 5), (91, -39, 2.2, 2.6, 2.4)], pivot=(17, -8), gape=2, eye=(20, 6.5, 4.4), nostril=(50, 0, 2.2), beak=(38, 32)),
    "diver": dict(up=[(-10, 1, 12, 13, 14), (8, 3, 14.5, 14.5, 15), (24, 2.4, 12, 13, 12), (38, 0, 7.6, 8.4, 7), (60, -1.6, 4.8, 5, 4), (84, -3, 2.8, 3, 2.4), (100, -4.4, 1, 1.2, 1)], jaw=[(5, -10, 10.4, 4, 5), (32, -11, 7, 3, 4.6), (62, -9.6, 4, 2.2, 3.4), (97, -7.4, 1, 0.9, 1)], pivot=(16, -7), gape=2, eye=(20, 5, 4.6), nostril=(48, 0.6, 2.0), beak=(37, 32)),
    "lizard": dict(up=[(-12, 2, 21, 12, 15), (10, 4, 26, 15, 17), (32, 4, 23, 16, 16), (56, 0, 17, 13, 12), (78, -4, 12.6, 9.6, 8), (93, -6.6, 8.6, 6.6, 5.6), (100, -8, 4.6, 3.6, 3.4)], jaw=[(3, -14, 23, 5, 8), (30, -17, 21, 4, 8), (60, -16.4, 14, 4, 6.4), (92, -14.4, 7, 3, 4)], pivot=(9, -9.6), gape=3, eye=(37, 9.4, 6.4), nostril=(88, -1, 2.0), tooth=(12, 11, 3.0)),
}


def fin(A, hf, k, o):
    """a thin crest: at rows (x, the base's z, its height, half as thick), y: the pair's distance from the middle, lean: how far they part above"""
    y = o.get("y", 0.0); rows = [(x, y, z, w, h, o.get("root", 6)) for x, z, h, w in o["at"]]; A.field.loft("crest", hf.rows(rows), "head", o.get("k", 4.5) * k, y > 0, "crest", up=hf.v(0, o.get("lean", 0.0), 1), samples=60)


def tube(A, hf, k, o):
    """a hollow crest or a soft horn grown from the skull: rows x, z, half width, half height"""
    A.field.loft("crest", hf.rows([(x, o.get("y", 0.0), z, w, h, h) for x, z, w, h in o["at"]]), "head", o.get("k", 6) * k, o.get("y", 0) > 0, "crest", up=hf.v(0.3, 0, 1), samples=70)


def spikehorn(A, hf, k, o):
    """a horn of its own: at (x, y, z), going the way (a direction), L long, r at its root, bent toward `bend` (another direction) by its tip"""
    p = V3(*o["at"]); w = unit(o["way"]); b = V3(*o.get("bend", (0, 0, 0))); L = o["L"]; pts = [p - w * L * 0.06, p + w * L * 0.36 + b * L * 0.10, p + w * L * 0.70 + b * L * 0.42, p + w * L * 0.94 + b * L * 0.90]
    horn(A, "head", hf.pts(pts), o["r"] * k, o.get("tag", "horn"), 10 if o["r"] > 3 else 7, p[1] > 0.5, o.get("taper", 0.68), o.get("flat", 1.0), m=9 if L > 25 else 6)


def frill(A, hf, k, o):
    """the shield behind a horned head: L long, W its half width, up (degrees over the level, against the head), shape: (t, width) shares; rim: how many points
    and how long; spikes: [t (0 its root, 1 its end's middle), length, r, the way's turn, the bend's]"""
    a = math.radians(o.get("up", 15)); d = hf.v(-math.cos(a), 0, math.sin(a)); n = np.cross(V3(0, 1, 0), d); n = n if n[2] > 0 else -n; L, Wd = o["L"] * 1.24 * k, o["W"] * 1.10 * k; c0 = hf.p(14, 0, 19); th = o.get("thick", 6.5) * k; sh = {"round": [(0, 0.44), (0.17, 0.69), (0.38, 0.9), (0.58, 1.0), (0.77, 0.93), (0.91, 0.71), (1, 0.40)], "long": [(0, 0.44), (0.18, 0.62), (0.40, 0.78), (0.62, 0.92), (0.82, 1.0), (0.94, 0.93), (1, 0.72)], "short": [(0, 0.5), (0.25, 0.78), (0.5, 1.0), (0.72, 0.98), (0.9, 0.78), (1, 0.48)], "fan": [(0, 0.42), (0.2, 0.7), (0.45, 0.97), (0.65, 1.0), (0.85, 0.86), (1, 0.55)]}[o.get("shape", "round")]
    bend = lambda t: o.get("bend", 0.10) * L * t * t; f = A.field; p_ = lambda t, y=0.0: c0 + d * t * L + n * bend(t) + V3(0, y, 0); w_at = lambda t: float(D.pchip([s[0] for s in sh], [s[1] for s in sh], np.array([np.clip(t, 0, 1)]))[0]) * Wd
    f.loft("frill", [tuple(p_(t)) + (w * Wd, th * (1.6 - 0.9 * t), th * (1.6 - 0.9 * t)) for t, w in sh], "head", 7 * k, zone="frill", n=2.25, up=n, cap=(6 * k, 2.6 * k)); A.frill = dict(o=c0, d=d, n=n, L=L, W=Wd); f.crease("frillmid", [p_(t) + n * th * 0.8 for t in (0.08, 0.3, 0.55, 0.8, 0.95)], -1.9 * k, 4 * k)

    def out(t):
        """the rim's place at t and the way out of it in the shield's own plane: 1 is the end's middle"""
        if t > 0.86: u = (t - 0.86) / 0.14; y = w_at(0.93) * 0.80 * (1 - u); g = math.radians(48 + 42 * u); q = p_(0.975 - 0.03 * (1 - u) * 1.4, y)
        else: y = w_at(t); s = (w_at(t + 0.04) - w_at(t - 0.04)) / (0.08 * L); g = -math.atan(s) if t > 0.03 else 0; q = p_(t, y * 0.965)
        return q, V3(0, math.cos(g), 0) + d * math.sin(g)
    m = int(o.get("rim", 0)); r = o.get("rim_r", 5.6) * k
    for i in range(m):
        t = 0.24 + 0.72 * (i + 0.5) / m
        if any(abs(t - s[0]) < 0.42 / max(m, 1) + 0.03 for s in o.get("spikes", [])): continue
        q, w = out(t); horn(A, "head", [q - w * r * 0.6, q + w * r * 0.5, q + w * r * o.get("rim_L", 1.2) - n * r * 0.2], r, "ossicle", 7, True, 0.62, 0.62, m=5)
    for s in o.get("spikes", []):
        t, SL, sr = s[:3]; turn = math.radians(s[3] if len(s) > 3 else 0); bn = s[4] if len(s) > 4 else 0.0; q, w = out(min(t, 0.995)); c, sn = math.cos(turn), math.sin(turn); w = unit(w * c + d * sn if t < 0.86 else w * c + V3(0, 1, 0) * -sn); SL *= k; side = q[1] > 0.6 * k or t < 0.99
        horn(A, "head", [q - w * SL * 0.08, q + w * SL * 0.35 + n * bn * SL * 0.08, q + w * SL * 0.7 + n * bn * SL * 0.38, q + w * SL * (0.98 - 0.3 * abs(bn)) + n * bn * SL * 0.9], sr * k, "horn", 9, side, 0.66, 0.8, m=8)


def head34(A):
    """the head on the neck's end; gives its frame"""
    p = A.p["head"]; t = T[p["type"]]; ln = A.line; HL = p["len"]; k = HL / 100.0; w, d = p.get("w", 1.0), p.get("d", 1.0); E = ln.bl + ln.nk; f = A.field; S = lambda R, dd=1.0: [(x * k, z * k * d, a * k * w, b * k * d, c * k * d) for x, z, a, b, c in R]; pit = p.get("pitch", 10); q = V3(ln.X(E), 0, ln.Z(E)); q = q + V3(-0.05 * HL, 0, 0.05 * HL)
    up, jw = S(t["up"]), S(t["jaw"]); px, pz = t["pivot"]; ex, ez, er = t["eye"]; er = er * p.get("eye", 1.0); nx, nz, nr = t["nostril"]; ey = H32.edge_w(up, ex * k) * 0.79; tooth = t.get("tooth"); tooth = p.get("tooth", tooth); tooth = tooth and (tooth[0], tooth[1], tooth[2] * k * p.get("fang", 1.0)) + tuple(tooth[3:]); n = t.get("n", 2.3); A.gape = t["gape"]; nk = A.names["neck"][-1]
    hf, jf = H32.head(A, A.st, q, pit, up, jw, (px * k, pz * k * d), t["gape"], (ex * k, ez * k * d, er * k, ey), (nx * k, nz * k * d, nr * k), tooth or None, k=5 * k, n=n, brow=[((ex - 9) * k, (ez + er * 1.7) * k * d, (ex + 12) * k, (ez + er * 1.1) * k * d, 1.4 * k * p.get("brow", 1.0), 4.2 * k)], jk=(17 if t["gape"] > 6 else 9) * k, neck=nk, slit=t["gape"] > 6); A.k_head = k; hk = type(hf)(hf.o, pit, None, k); jk = type(jf)((0, 0, 0), 0); jk.M, jk.o, jk.k = jf.M, jf.o, k
    if p["type"] in ("hunter", "rex", "croc"):                             # the neck's muscle up to the skull's back: without it the skull sat on the neck as a knob
        s1 = ln.bl + 0.22 * ln.nk; tp = hf.p(1, 0, 0.95 * float(np.interp(1, [r[0] for r in up], [r[1] + r[3] for r in up]))); hw = 0.62 * float(H32.edge_w(up, 4 * k)); xs = [r[0] for r in A.st][::-1]; rise = lambda x: float(np.interp(x, xs, [r[2] + r[4] for r in A.st][::-1])); x1 = ln.X(s1); rows = []
        for i in range(6): v = i / 5; x = tp[0] + (x1 - tp[0]) * v; e = v * v * (3 - 2 * v); r = hw * (1 - 0.25 * v); rows.append((x, 0, max(tp[2] * (1 - e) + (rise(x1) - 0.8) * e, rise(x) - 0.8 if v > 0.2 else -1e9) - r, r, r, r * 1.3))
        f.loft("nape", rows, [*A.names["neck"], "head"], 7 * k, samples=50)
    if t.get("beak"):                                                      # the horn over the bone's end
        cut = lambda R, x0: [(x0,) + tuple(float(np.interp(x0, [r[0] for r in R], [r[i] for r in R])) for i in range(1, 5))] + [r for r in R if r[0] > x0 + 3]
        g = 1.05; row = lambda R, dd: [(x, 0, z * d, a * w * g, b * d * g, c * d * g) for x, z, a, b, c in cut(R, dd)]; f.loft("beak", hk.rows(row(t["up"], t["beak"][0])), "head", 1.2 * k, zone="beak", n=n, up=hf.v(0, 0, 1)); f.loft("jawbeak", jk.rows(row(t["jaw"], t["beak"][1])), "jaw", 1.0 * k, zone="beak", n=n, up=jf.v(0, 0, 1))
    if t.get("cheek"): x0, x1 = t["cheek"]; a, b = H32.edge_w(t["up"], x0), H32.edge_w(t["up"], x1); f.loft("cheek", hk.rows([(x0, 0.72 * a * w, -14 * d, 5 * w, 9 * d, 9 * d), ((x0 + x1) / 2, 0.36 * (a + b) * w, -14.5 * d, 4.6 * w, 8.6 * d, 8.5 * d), (x1, 0.70 * b * w, -14 * d, 3.8 * w, 7 * d, 6 * d)]), "head", 5 * k, True, up=hf.v(0, 0, 1))
    for o in p.get("on", []):
        c = o["is"]
        if c == "fin": fin(A, hk, k, o)
        elif c == "tube": tube(A, hk, k, o)
        elif c == "horn": spikehorn(A, hk, k, o)
        elif c == "frill": frill(A, hk, k, o)
        elif c == "dome": f.ell("crest", hk.p(o.get("x", 18), 0, o.get("z", 17)), (o.get("lx", 27) * k, o.get("ly", 17) * k, o["h"] * k), "head", 3 * k, zone="crest", rot=(o.get("tilt", -8), 0, 0), frame=hf.M)
        elif c == "bump": f.ell("bump", hk.p(o["x"], o.get("y", 0), o["z"]), tuple(v * k for v in o["r"]), "head", o.get("k", 8) * k, o.get("y", 0) > 0, o.get("zone", "skin"), rot=(o.get("tilt", 0), 0, 0), frame=hf.M)
        elif c == "nodes":                                                  # bony knobs round the back of the skull, and on the nose
            m = o.get("n", 5); r = o.get("r", 3.0)
            for i in range(m): g = math.radians(8 + 112 * i / max(m - 1, 1)); x = 12 - 27 * math.cos(g) * o.get("lx", 1.0); y = 19 * w * math.sin(g) + 0.8; L = r * o.get("L", 1.0); spikehorn(A, hk, k, dict(at=(x, y, o.get("z", 9) - 3 * math.sin(g)), way=(-math.cos(g), math.sin(g), 0.25), L=2.4 * L, r=r, tag="ossicle", taper=0.55))
            for x, z in o.get("nose", []): spikehorn(A, hk, k, dict(at=(x, 4.5 * w, z), way=(0.2, 0.3, 1), L=6 * r / 3, r=2.4, tag="ossicle", taper=0.55))
        elif c == "dewlap": q0, q1 = ln.bl + ln.nk * 0.45, ln.bl + ln.nk * 0.9; zf = lambda s: float(np.interp(ln.X(s), [r[0] for r in A.st][::-1], [r[2] - r[5] for r in A.st][::-1])); f.loft("dewlap", [(ln.X(q0), 0, zf(q0) + 1.5 * k, 2.2 * k, 5 * k, 5 * k), (ln.X((q0 + q1) / 2), 0, zf((q0 + q1) / 2) + 1.5 * k, 2.6 * k, 5 * k, o["h"] * k), tuple(hk.p(12, 0, -28 * d)) + (2.4 * k, 6 * k, o["h"] * 0.7 * k), tuple(hk.p(48, 0, -30 * d)) + (2.0 * k, 5 * k, 5 * k)], [*A.names["neck"], "head"], 5 * k, zone="crest", samples=50)
    A.hf, A.jf = hk, jk; return hk

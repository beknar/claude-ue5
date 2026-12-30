"""dino34_small.py: dino34.py's animals that are no dinosaurs: the flyers (dino32's Pteranodon with another neck, head, crest and tail; `m` is the span),
the water birds (the two-legged builder with a boat's body and folded wings; m along the body), a lizard (four legs held out to the sides) and a dragonfly
(`m` its length). `shape(p)` gives the animal as dino34_body's do; `A.maker` (where there is one) how its clips are made."""
import math
import numpy as np
import dino32_sdf as D
import dino32_hunters as H32
import dino32_wings as WG
import dino32_move as M
from dino32_body import Animal, V3, unit
from dino32_parts import Frame, sub, claw, toes, teeth, horn, trunk, nape, plate, bone_at
from dino32_kinds import HIND, common, axis_of
import dino34_body as Y, dino34_heads as HD, dino34_dress as DR

# the flyers' skulls, in hundredths of the length: x, z, half width, rise, fall; the jaw's; the eye's x, z, r
SK = {
    "long": dict(up=[(-5, 1, 5.7, 6.2, 6.2), (6, 1.4, 6.4, 7, 6.8), (16, 1, 5.1, 6.6, 5.1), (30, -0.4, 3.8, 5.3, 3.6), (52, -1.5, 2.8, 3.8, 2.5), (76, -2.5, 1.9, 2.5, 1.7), (100, -3.6, 0.7, 0.9, 0.7)], jaw=[(1, -5.6, 5.1, 2.4, 2.8), (21, -7, 4, 1.8, 2.8), (47, -6.6, 2.6, 1.4, 2.5), (74, -6.6, 1.7, 1, 1.7), (93, -6.6, 0.7, 0.6, 0.7)], eye=(11, 2.8, 2.1), beak=26),
    "deep": dict(up=[(-10, 0, 11, 13, 14), (10, 3, 13.5, 18, 17), (30, 3, 11, 22, 16), (52, 0, 7.6, 21, 13), (74, -6, 4.8, 14, 9), (92, -15, 2.6, 7, 6), (100, -23, 1.2, 2.6, 3)], jaw=[(2, -16, 11, 5, 7), (28, -20, 8, 4, 9), (56, -21, 5, 4, 10), (80, -24, 2.8, 3, 5), (92, -27, 1.2, 1.4, 2)], eye=(20, 6, 5), beak=36),
    "puffin": dict(up=[(-9, 0, 11, 13, 14), (10, 3, 14, 18, 17), (32, 4, 12.6, 21, 17), (56, 2, 9.4, 18, 14), (78, -4, 6.4, 12.5, 10), (94, -11, 3.6, 7, 6), (100, -14, 1.8, 3, 3)], jaw=[(3, -17, 11.5, 5, 7), (32, -21, 9.4, 4.4, 7), (62, -21, 6.6, 4, 6), (92, -21, 2.4, 2, 2.6)], eye=(27, 8, 6), tooth=(9, 10, 7, 0.3)),
    "needle": dict(up=[(-8, 1, 8.5, 9, 9.5), (9, 2, 10, 11, 11), (26, 1.5, 8, 9.6, 8.6), (50, -1, 5.2, 6.4, 5), (76, -3, 3.6, 4.2, 3.2), (100, -4.6, 1.4, 1.6, 1.4)], jaw=[(2, -10, 8.6, 3.8, 4.8), (26, -12, 6.4, 3, 4.6), (56, -11, 4, 2.4, 3.6), (84, -9.5, 2.4, 1.8, 2.4), (99, -7.5, 0.9, 0.8, 0.9)], eye=(20, 4.6, 4.4), tooth=(9, 9, 10, 0.42)),
    "upturned": dict(up=[(-7, 1, 7.4, 8.6, 8.6), (8, 2, 8.6, 10, 10), (24, 1, 7, 10, 8), (46, -3, 4.6, 8, 5), (70, -4.5, 3, 4.6, 3.2), (88, 0, 1.9, 2.6, 2.2), (100, 6, 0.8, 0.9, 0.9)], jaw=[(2, -9, 7.6, 3.2, 4), (24, -11.5, 6, 2.6, 4.4), (52, -12, 3.8, 2, 3.6), (76, -9, 2.4, 1.6, 2.4), (97, -0.6, 0.9, 0.7, 0.9)], eye=(17, 4.4, 3.4), beak=56),
    "comb": dict(up=[(-7, 1, 7, 8, 8.4), (7, 2, 8, 9, 9), (20, 1, 6, 7.6, 6.6), (40, -2, 3.4, 4.4, 3.4), (64, -1, 2.2, 2.6, 2.2), (84, 5, 1.6, 1.8, 1.6), (100, 14, 0.8, 0.8, 0.8)], jaw=[(2, -8.6, 7, 2.8, 3.6), (22, -9.6, 4.6, 2.2, 3.4), (46, -9, 2.8, 1.6, 2.8), (72, -5, 2, 1.4, 2), (98, 7, 0.8, 0.7, 0.9)], eye=(14, 3.6, 3.2), beak=200, comb=1),
    "keel": dict(up=[(-6, 1, 6.4, 7, 7.4), (7, 1.6, 7.4, 8, 8), (20, 1, 5.8, 7.4, 6.2), (42, -1, 3.8, 5, 3.8), (66, -2.6, 2.9, 3.6, 2.6), (90, -3.8, 3.3, 3.2, 2.4), (100, -4.8, 1.6, 1.6, 1.4)], jaw=[(2, -7.6, 6.4, 2.8, 3.6), (24, -9.6, 4.4, 2, 3.2), (52, -9.4, 2.9, 1.6, 2.6), (80, -9.6, 2.8, 1.6, 2.4), (97, -9.4, 1.2, 0.9, 1.1)], eye=(14, 3.4, 2.8), tooth=(12, 11, 6, 0.4)),
}


def flyer(p):
    q = p["fly"]; fat = q.get("fat", 1.0); A = Animal(p["name"], q.get("step", 0.55), {"head": 3400, "foot": 1000, "body": 3300}, 1024); A.p = p; A.small = True; f = A.field; nl = 38.0 * q.get("neck", 1.0); nt = q.get("neck_r", 1.0); na = q.get("neck_a", (40, 52, 38)); T = q.get("tail", 24.0)
    body = [(20, 0, 92, 11 * fat, 11 * fat, 14.5 * fat), (6, 0, 87, 12.4 * fat, 11.6 * fat, 15.6 * fat), (-10, 0, 82, 10 * fat, 9.8, 12 * fat), (-24, 0, 78, 6, 6.6, 7.4)]; tl = [(-24 - 0.5 * T, 0, 75, 2.6, 3, 3.2), (-24 - T, 0, 73, 0.9, 1, 1)] if T < 40 else [(-34, 0, 76, 3.0, 3.2, 3.4), (-24 - 0.4 * T, 0, 74.5, 1.5, 1.6, 1.6), (-24 - T, 0, 75, 0.6, 0.6, 0.6)]
    m = max(4, int(round(nl / 14))); s = np.linspace(0, 1, m + 1); an = np.radians(np.interp((s[1:] + s[:-1]) / 2, [0, 0.5, 1], na)); X = np.concatenate([[26], 26 + np.cumsum(np.cos(an)) * nl / m]); Z = np.concatenate([[95], 95 + np.cumsum(np.sin(an)) * nl / m]); neck = [(X[i], 0, Z[i], *(v * nt for v in (8.6 - 3.4 * t ** 0.7, 9.4 - 3.3 * t ** 0.7, 11.6 - 5.1 * t ** 0.6))) for i, t in enumerate(s)][::-1]; st = neck + body[0:] + tl; xe_, ze = X[-1], Z[-1]
    nn = 3 if nl < 60 else 4; trunk(A, st, [-14, -2, 10, 22], [float(np.interp(v, s, X)) if v else 22.0 for v in np.linspace(0, 0.96, nn + 1)], [-22, -24 - 0.5 * T, -23.6 - T] if T < 40 else [-22, -24 - 0.3 * T, -24 - 0.62 * T, -23.5 - T], k=3)
    h = SK[q["skull"]]; HL = q["len"]; k = HL / 100.0; hf = Frame((xe_ - 1, 0, ze + 2.5), q.get("pitch", 24)); piv = (4 * k, 0, -4 * k); jf = sub(hf, piv, 7); u = hf.v(0, 0, 1); S = lambda R: [(x * k, 0, z * k, a * k, b * k, c * k) for x, z, a, b, c in R]; up, jw = S(h["up"]), S(h["jaw"]); xe = up[-1][0]
    A.bone("head", A.names["neck"][-1], hf.p(0), hf.p(xe, 0, up[-1][2])); A.bone("jaw", "head", jf.p(*piv), jf.p(jw[-1][0], 0, jw[-1][2])); f.set_jaw(jf.p(*piv), jf.p(jw[-1][0], 0, jw[-1][2]), 5 * k)
    f.loft("skull", hf.rows(up), "head", 2.2 * k, up=u); f.loft("jaw", jf.rows(jw), "jaw", 1.5 * k, zone="beak" if h.get("beak") else "skin", up=jf.v(0, 0, 1)); nape(A, st, hf, [(r[0], r[2], *r[3:]) for r in up[:3]], xe, 5 * k, 0.05)
    if h.get("beak", 200) < 100: b0 = h["beak"] * k; cut = [(b0,) + tuple(float(np.interp(b0, [r[0] for r in up], [r[i] for r in up])) * (1.05 if i > 2 else 1) for i in range(1, 6))] + [(r[0], 0, r[2], *(v * 1.05 for v in r[3:])) for r in up if r[0] > b0 + 3 * k]; f.loft("beaku", hf.rows(cut), "head", 0.8 * k, zone="beak", up=u)
    ex, ez, er = (v * k for v in h["eye"]); A.eye(hf.p(ex, H32.edge_w([(r[0], r[2], r[3]) for r in up], ex) * 0.72, ez), er, hf.v(0.3, 1, 0.05)); A.hf, A.jf = hf, jf; hk = Frame(hf.o, q.get("pitch", 24), None, k); A.k_head = k
    if h.get("tooth"): nu, no, L, a0 = h["tooth"]; r2 = lambda R: [(r[0], r[2], r[3], r[4], r[5]) for r in R]; ru, rj = r2(up), r2(jw); xs = np.linspace(a0 * xe, xe * 0.97, 8); teeth(A, "head", hf.pts([(x,) + H32.edge_at(ru, x, 0.8) for x in xs]), nu, L * k, hf.v(0.5, 0.12, -1), r=0.12); xj = rj[-1][0]; xs = np.linspace(a0 * xj, xj * 0.97, 8); teeth(A, "jaw", jf.pts([(x,) + H32.edge_at(rj, x, 0.8, low=False) for x in xs]), no, L * 0.9 * k, jf.v(0.55, 0.12, 1), r=0.12, seed=8)
    if h.get("comb"):                                                      # a sieve of bristles along the lower beak
        rj = [(r[0], r[2], r[3], r[4], r[5]) for r in jw]; xj = rj[-1][0]; xs = np.linspace(0.24 * xj, xj * 0.97, 9); teeth(A, "jaw", jf.pts([(x,) + H32.edge_at(rj, x, 0.8, low=False) for x in xs]), 26, 8.5 * k, jf.v(0.15, 0.25, 1), r=0.07, back=0.1)
    for o in p["head"].get("on", []): {"fin": HD.fin, "tube": HD.tube, "horn": HD.spikehorn}[o["is"]](A, hk, k, o)
    P = [(-14, 7, 74), (2, 12, 50), (-14, 13, 22), (-10, 13, 4), (6, 13, 1)]; A.leg("rear", "pelvis", HIND, P, -1, 0.5); f.limb("leg", [(-14, 6, 74, 5.6), (-5, 10, 61, 4.8), (2, 12, 50, 3.1), (-5, 12.4, 38, 2.7), (-14, 13, 22, 1.7), (-12, 13, 11, 1.6), (-10, 13, 4, 1.9)], HIND, 2.4); toes(A, "foot*", (-10, 13, 3), [(2, 8.5, 1.3), (5, 11.5, 1.3), (5, 14.5, 1.3), (2, 17.5, 1.3)], 1.7, (3, 0.7, 0.35), k=1.0, pads=2)
    W = [(18, 11, 92), (-2, 40, 97), (30, 76, 101), (38, 96, 101), (24, 160, 100), (-8, 224, 98), (-44, 282, 96), (-66, 303, 95)]; A.wing = W
    for b, par, i, e in (("upperarm*", "spine_02", 0, W[1]), ("forearm*", "upperarm*", 1, W[2]), ("hand*", "forearm*", 2, W[3]), ("sheet_01*", "upperarm*", 1, (-34, 50, 88)), ("sheet_02*", "forearm*", 2, (-42, 104, 93)), ("wing_01*", "hand*", 3, W[4]), ("wing_02*", "wing_01*", 4, W[5]), ("wing_03*", "wing_02*", 5, W[7]), ("sheet_03*", "wing_01*", 4, (-52, 184, 95.5)), ("sheet_04*", "wing_02*", 5, (-62, 244, 96))): A.bone(b, par, W[i], e)
    f.limb("arm", [W[0] + (6.4,), (8, 26, 95, 5.4), W[1] + (3.8,), (10, 55, 99, 4), W[2] + (2.7,)], ["upperarm*", "forearm*"], 2.4); f.limb("finger", [W[2] + (2.7,), W[3] + (2.6,), W[4] + (1.7,), W[5] + (1.2,), W[6] + (0.8,), W[7] + (0.45,)], ["hand*", "wing_01*", "wing_02*", "wing_03*"], 1.2); f.ell("chest", (16, 5, 85), (17, 8.5 * fat, 13 * fat), "spine_02", 7, True); f.ell("shoulderm", (13, 13, 93), (10, 7, 7), "spine_02", 4, True)
    for i in range(3): b = V3(38.5, 93 + 2.2 * i, 100.5); e = b + V3(7.5, -1.0 + i, -2.5); f.limb(f"fing{i}", [tuple(b) + (1.0,), tuple(e) + (0.7,)], "hand*", 0.6); claw(A, "hand*", e, (0.8, 0, -0.6), 4.2, 0.75, 0.5, n=6)
    if q.get("vane"): x = -24 - T; v = q["vane"]; plate(A, A.names["tail"][-1], (x + 0.85 * v, 0, 75), (-1, 0, 0), (0, 0, 1), v, 0.9 * v, 0.9, "vane")
    H32.membrane(A); hx, hz = xe_ - 2, ze + 6; common(A, [("R", ("thigh", "shin", "meta", "foot"), axis_of(P))], [-20, 10, 34], lambda c: (c[:, 0] > hx) | (c[:, 2] > hz) & (np.abs(c[:, 1]) < 20), 12, 1.2); ch = A.chart
    A.chart = lambda d, c, n, s: "W" + s + ("t" if n[2] > 0 else "b") + str(int(np.searchsorted([60, 130], abs(c[1])))) if d.startswith(("upperarm", "forearm", "hand", "wing")) else ch(d, c, n, s); A.sheet_tags = ("membrane",); A.span = 606.0; A.HL = HL; A.limp = dict(np=-22, nc=0, hp=-12, hr=78, hw=20) if q["skull"] in ("deep", "puffin") else dict(tp=4)      # (a deep head lies on its cheek)

    def maker(A, G):
        A.anim = WG.anim(A); mk = M.Maker(M.Rig(A, G)); mk.soft = 1.0; clips = WG.clips(mk); return mk, list(clips), lambda _, n: clips[n]
    A.maker = maker; return A


def bird(p):
    """a swimmer or a wader: the two-legged builder, wings folded along the sides"""
    b = p["build"]; A, ln = Y.shell(p, 2, 4, 3, p.get("step", 0.7)); f = A.field; HD.head34(A); w = p["wing"]; y = lambda s: float(np.interp(s, [0, b.get("belly_at", 0.45) * ln.bl, ln.bl], [b["hip"][0], b["belly"][0], b["chest"][0]])); L = ln.bl
    R = [(0.92, 0.80, 0.30), (0.70, 0.92, 0.42), (0.35, 0.98, 0.40), (0.0, 0.92, 0.26), (-0.30, 0.55, 0.12)]; rise = w.get("up", 0.22); g = lambda t, k, d=0.0: V3(ln.X(t * L) , k * y(t * L), ln.Z(t * L) + rise * b["belly"][1] + d); A.bone("upperarm*", "spine_02", g(0.92, 0.8), g(0.55, 0.96)); A.bone("forearm*", "upperarm*", g(0.55, 0.96), g(0.1, 0.94)); A.bone("hand*", "forearm*", g(0.1, 0.94), g(-0.32, 0.5))
    f.loft("wing", [tuple(g(t, k)) + (0.13 * b["belly"][0], h * b["belly"][1] * 0.9, h * (b["belly"][2] * 0.9)) for t, k, h in R], ["upperarm*", "forearm*", "hand*"], 2.0, True, zone="wing", up=(0, -0.25, 1))
    rows = []                                                              # the wing's long feathers over the rump, the tail's
    for i in range(5): t = 0.12 - 0.09 * i; r = g(t, 0.96 - 0.05 * i, -0.25 * b["belly"][1] + 5 * i); rows.append(r); H32.feather_row(A, "hand*", [r], [(-1, -0.24, -0.06 + 0.05 * i)], [w["feather"] * (0.8 + 0.08 * i)], 0.13 * w["feather"], (0.1, 1, 0.35), "featherW", bend=0.05, few=True)
    tx = ln.X(-0.6 * ln.tl); tz = ln.Z(-0.6 * ln.tl)
    for i in range(4): H32.feather_row(A, "tail_03", [(tx, 0.5 + 0.8 * i, tz + 0.5)], [(-1, 0.10 + 0.16 * i, b.get("tail_up", 0.15))], [w.get("tail", 26)], 0.18 * w.get("tail", 26), (0, 0, 1), "featherT", bend=-0.05, few=True)
    P = Y.hindleg(A, b["legs"]); Y.regions(A, [("R", P)], None, p["head"]["len"]); A.density.update(featherW=0.8, featherT=0.8); return A


def lizard(p):
    """its thighs and upper arms held out level, the shins down"""
    b = p["build"]; A, ln = Y.shell(p, 3, 2, 7, p.get("step", 0.9)); HD.head34(A); DR.dress(A); hz = 78.0; w = b["hip"][0]; c = b["chest"][0]; sx = ln.X(ln.bl * 0.93); dg = (-50, -15, 20, 55)
    P = [(2, 0.55 * w, hz + 14), (26, w + 34, hz + 12), (-10, w + 44, 26), (6, w + 48, 7), (22, w + 54, 1.2)]; Q = [(sx, 0.55 * c, hz + 10), (sx - 24, c + 34, hz + 6), (sx + 4, c + 42, 24), (sx + 12, c + 44, 7), (sx + 26, c + 47, 1.2)]
    Y.pillar(A, "rear", P, (13, 13, 9.5, 8.5, 6, 5.6, 6), 5, dg, 19, "claw"); Y.pillar(A, "front", Q, (12, 11, 8.5, 7.4, 5.4, 5, 5.4), 5, dg, 15, "claw"); Y.regions(A, [("R", P), ("F", Q)], None, p["head"]["len"]); DR.dress(A, True); return A


def dragonfly(p):
    """a hundred long: the thorax over x = 0, six thin legs, two pairs of stiff wings each on a bone of its own"""
    A = Animal(p["name"], 0.42, {"head": 900, "foot": 60, "body": 1500}, 512); A.p = p; A.small = True; f = A.field; z = 13.0
    st = [(17, 0, z + 1.5, 2.2, 2.4, 2.2), (12, 0, z + 1, 5.2, 6.2, 5.0), (3, 0, z + 1, 6.0, 7.4, 6.2), (-7, 0, z + 0.5, 4.6, 5, 4.6), (-13, 0, z, 2.8, 2.8, 2.8), (-22, 0, z, 2.2, 2.2, 2.2), (-45, 0, z + 0.5, 1.7, 1.8, 1.8), (-66, 0, z + 0.8, 2.3, 2.0, 2.0), (-76, 0, z + 0.8, 1.4, 1.2, 1.2)]
    trunk(A, st, [-8, 2, 8, 13], [13, 16, 18], [-10, -28, -48, -76], k=1.2); hf = Frame((18, 0, z + 1.6), 14); A.bone("head", "neck_02", hf.p(0), hf.p(9)); jf = sub(hf, (2, 0, -2), 0); A.bone("jaw", "head", jf.p(2, 0, -2), jf.p(8, 0, -3.5)); f.loft("skull", hf.rows([(-1, 0, 0.4, 2.6, 2.8, 2.6), (3, 0, 0.4, 4.8, 4.4, 3.8), (6, 0, 0, 3.8, 3.6, 3.2), (8.6, 0, -0.6, 1.8, 1.8, 1.8)], ), "head", 1.0, up=hf.v(0, 0, 1)); f.loft("jaw", hf.rows([(2.6, 0, -3.2, 2.2, 0.9, 1.2), (5.6, 0, -3.6, 2.4, 0.9, 1.3), (8.4, 0, -2.8, 1.2, 0.7, 0.9)]), "jaw", 0.7, up=hf.v(0, 0, 1)); A.ball("horn", hf.p(4.0, 3.7, 1.8), 3.7, (0.5, 1, 0.3), "head", True, n=10, m=8); A.eyes.append((hf.p(4.0, 3.7, 1.8), unit((0.5, 1, 0.3)), 3.7, False)); A.hf, A.jf = hf, jf; A.k_head = 0.1
    for i, x in enumerate((10, 4, -2)): a = V3(x, 3, z - 4); kn = V3(x + 6 - 6 * i, 12, z - 1); e = V3(x + 9 - 9 * i, 15, 0.4); A.tube("claw", [a, kn, e], [0.55, 0.45, 0.2], [0.55, 0.45, 0.2], "spine_01", n=5, side=True)
    for nm, x, sw, L, c in (("wingf", 6, 0.05, 52, 11.0), ("wingb", -2, -0.13, 49, 14.5)):
        r = V3(x, 3.4, z + 7.2); A.bone(nm + "*", "spine_01", r, r + V3(sw * L, L, 2)); vs, uv, par, tr = [], [], [], []; n, m = 11, 4
        for i in range(n):
            t = i / (n - 1); ch = c * (0.30 + 0.70 * math.sin(math.pi * min(1, 0.16 + 0.74 * t) ** 0.9)) * (1 if t < 0.93 else 0.62)
            for j in range(m): q = j / (m - 1); vs.append(r + V3(sw * L * t + 0.22 * ch - q * ch, L * t, 2.5 * t - 0.4 * math.sin(math.pi * q))); uv.append((L * t, q * ch)); par.append((t, q))
        for i in range(n - 1):
            for j in range(m - 1): a = i * m + j; tr += [(a, a + m, a + m + 1), (a, a + m + 1, a + 1)]
        vs = np.array(vs); tr = np.array(tr); g = np.cross(vs[tr[:, 1]] - vs[tr[:, 0]], vs[tr[:, 2]] - vs[tr[:, 0]]); tr = tr if g[:, 2].sum() > 0 else tr[:, ::-1]
        for dz, tt, tg in ((0.08, tr, "membraneU"), (-0.08, tr[:, ::-1], "membraneD")): A.add_part(tg, vs + V3(0, 0, dz), tt, [{nm + "*": 1.0}] * len(vs), uv, par, True, 1.0, keep=True)
    A.sheet_tags = ("membrane",); common(A, [], [-40, -12, 6], lambda q: q[:, 0] > 17.5, 1.0, 0.1); A.leg_len = z; A.span = 103.0; A.HL = 9.0

    def maker(A, G):
        A.anim = dict(gape=0); mk = M.Maker(M.Rig(A, G)); mk.soft = 1.0

        def beat(F, turns, up, t, air=True):
            u = np.arange(F) / (F - 1); P = mk.body(F, dict(t, loop=True, tl=1.0))
            for nm, ph in (("wingf", 0.0), ("wingb", 0.25)):
                r = up * np.sin(2 * np.pi * (turns * u + ph)); tw = 22 * np.cos(2 * np.pi * (turns * u + ph)) if turns > 2 else 0 * u
                for sd, y in (("_l", 1), ("_r", -1)): P.add(nm + sd, M.turn(tw, 0, y * r))
            P.loop = True; P.air = air; return P
        W = lambda F, *s: mk.waves(F, s)

        def make(_, n):
            if n == "Idle": F = 121; return beat(F, 2, 4, dict(hw=16 * W(F, (1, 1, 0), (3, 0.4, 0.2)), hr=14 * W(F, (2, 1, 0.1)), tp=4 * W(F, (1, 1, 0.3))), False)
            if n == "Hover": F = 31; return beat(F, 10, 38, dict(pz=1.0 * W(F, (1, 0.10, 0)), pp=-6 + 2 * W(F, (1, 1, 0.2)), tp=3 * W(F, (1, 1, 0.4))))
            if n == "Fly": F = 21; return beat(F, 7, 44, dict(pz=0.08 * W(F, (1, 1, 0)), pp=8, tp=2 * W(F, (1, 1, 0.4))))
            F = 25; x = np.arange(F) / 24; P = mk.body(F, dict(pr=170 * M.sm(x), pz=0.1 * np.sin(np.pi * x), tp=-14 * M.sm(x)))
            for nm in ("wingf", "wingb"):
                for sd, y in (("_l", 1), ("_r", -1)): P.add(nm + sd, M.turn(0, 0, y * 24 * np.sin(18 * x) * (1 - x)))
            P.loop = False; P.air = True; return P
        return mk, ["Idle", "Hover", "Fly", "Fall"], make
    A.maker = maker; A.balls = lambda A, G, s: [dict(bone="pelvis", offset=[0, 0, 0], center=[0, 0, round(z * s, 1)], radius=round(9 * s, 1))]; return A


def shape(p): return {"flyers": flyer, "birds": bird, "lizard": lizard, "dragonfly": dragonfly}[p["family"]](p)

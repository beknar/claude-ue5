"""dino32_hunters.py: the hunters and others (docs/improvements32_plan.md, PR 5): Tyrannosaurus, Allosaurus, Velociraptor, Dilophosaurus,
Spinosaurus, Pteranodon, Compsognathus. As dino32_kinds.py: centimetres, facing +X, the hips over x = 0, standing on z = 0."""
import math
import numpy as np
import dino32_sdf as D
from dino32_body import Animal, V3, unit
from dino32_parts import Frame, sub, claw, toes, teeth, horn, trunk, surface, scute, bone_at, nape
from dino32_kinds import HIND, common, axis_of, ribs
import dino32_coats as C


def edge_at(rows, x, share=0.8, n=2.4, low=True):
    """the lip's place beside a jaw's loft at x: (y, z) where the section is `share` of its half width across"""
    r = np.array(rows, float); w, u, d, z = [float(np.interp(x, r[:, 0], r[:, i])) for i in (2, 3, 4, 1)]; q = (1 - share ** n) ** (1 / n); return w * share, z - d * q if low else z + u * q


def head(A, st, o, pitch, up, jaw, pivot, gape, eye, nostril, tooth, k=5, n=2.4, brow=None, muscle=True, share=0.80, gum=True, jk=None, neck="neck_03", slit=True, lid=1.16):
    """a hunter's skull and jaw. up, jaw: rows x, z, half width, rise, fall in the head's own frame; eye: x, z, r, how deep; nostril: x, z, r;
    tooth: how many above, below, the longest"""
    f = A.field; hf = Frame(o, pitch); jf = sub(hf, (pivot[0], 0, pivot[1]), gape); u = hf.v(0, 0, 1); xe = up[-1][0]; xj = jaw[-1][0]
    A.bone("head", neck, hf.p(0), hf.p(xe, 0, pivot[1])); A.bone("jaw", "head", jf.p(pivot[0], 0, pivot[1]), jf.p(xj, 0, jaw[-1][1])); f.set_jaw(jf.p(pivot[0], 0, pivot[1]), jf.p(xj, 0, jaw[-1][1]), jk or k * 2)
    f.loft("skull", hf.rows([(x, 0, z, w, a, b) for x, z, w, a, b in up]), "head", k, n=n, up=u); f.loft("jaw", jf.rows([(x, 0, z, w, a, b) for x, z, w, a, b in jaw]), "jaw", k, n=n, up=jf.v(0, 0, 1))
    nape(A, st, hf, up, xe, k * 1.6)
    if muscle: x0 = pivot[0]; w = float(np.interp(x0, [r[0] for r in up], [r[2] for r in up])); f.ell("jawm", hf.p(x0 + 0.02 * xe, w * 0.70, pivot[1] + 0.02 * xe), (0.10 * xe, w * 0.36, 0.15 * xe), "head", k * 1.6, True, frame=hf.M)
    ex, ez, er, ed = eye; A.eye(hf.p(ex, ed, ez), er, hf.v(0.42, 1, 0.10), slit=slit, lid=lid)
    for bx0, bz0, bx1, bz1, dp, wd in (brow or []): f.crease("brow", hf.pts([(bx0, edge_w(up, bx0) * 0.96, bz0), ((bx0 + bx1) / 2, edge_w(up, (bx0 + bx1) / 2) * 0.98, (bz0 + bz1) / 2 + wd * 0.5), (bx1, edge_w(up, bx1) * 0.94, bz1)]), -dp, wd, True)
    nx, nz, nr = nostril; f.ell("nostril", hf.p(nx, edge_w(up, nx) * 0.93, nz), (nr * 1.5, nr * 0.75, nr * 0.85), "head", nr * 0.35, True, "nostril", rot=(-25, 0, 0), op="-", frame=hf.M)
    if tooth:
        nu, nl, tl = tooth[:3]; a0 = tooth[3] if len(tooth) > 3 else 0.36; xs = np.linspace(a0 * xe, xe * 0.945, 9); pu = [(x,) + edge_at(up, x, share * (1 if x < xe * 0.93 else 0.55), n) for x in xs]; xs = np.linspace(a0 * xj, xj * 0.94, 9); pj = [(x,) + edge_at(jaw, x, share * (0.96 if x < xj * 0.93 else 0.55), n, False) for x in xs]
        teeth(A, "head", hf.pts(pu), nu, [(0, 0.45 * tl), (0.45, tl), (0.75, 0.85 * tl), (0.92, 0.6 * tl), (1, 0.5 * tl)], hf.v(0.06, 0, -1), r=0.20); teeth(A, "jaw", jf.pts(pj), nl, [(0, 0.35 * tl), (0.5, 0.75 * tl), (0.9, 0.7 * tl), (1, 0.45 * tl)], jf.v(0.06, 0, 1), r=0.20, seed=8)
    w = np.interp(xj * 0.5, [r[0] for r in jaw], [r[2] for r in jaw]); top = lambda x: float(np.interp(x, [r[0] for r in jaw], [r[1] + r[3] for r in jaw])); q = np.linspace(0.22, 0.80, 6) * xj; tw = np.array([0.55, 0.62, 0.6, 0.54, 0.42, 0.0]) * w
    A.tube("tongue", jf.pts([(x, 0, top(x) + 0.05 * w * (1 + math.sin(i))) for i, x in enumerate(q)]), tw, tw * 0.28, "jaw", up=jf.v(0, 0, 1), n=8, dens=0.8); A.hf, A.jf = hf, jf; return hf, jf


def edge_w(rows, x): r = np.array(rows, float); return float(np.interp(x, r[:, 0], r[:, 2]))


def leg(A, P, r, k, thigh=1.0, follow=0.8, foot=None):
    """a hind leg: P hip, knee, ankle, ball, toe tip; r: at the hip, mid thigh, knee, calf, low shin, ankle, instep, ball; its thigh and calf muscles
    lie along the bones"""
    f = A.field; P = [np.array(p, float) for p in P]; A.leg("leg", "pelvis", HIND, P, -1, follow); lp = lambda a, b, t: a + (b - a) * t; bk = V3(-1, 0, 0)
    q = [P[0], lp(P[0], P[1], 0.5) + bk * r[1] * 0.06, P[1], lp(P[1], P[2], 0.26) + bk * r[3] * 0.22, lp(P[1], P[2], 0.72), P[2], lp(P[2], P[3], 0.5), P[3]]; f.limb("leg", [tuple(a) + (b,) for a, b in zip(q, r)], HIND, k)
    d = P[0] - P[1]; L = np.linalg.norm(d); f.ell("thighm", lp(P[0], P[1], 0.46) + V3(-0.10 * r[1], 0.10 * r[1], 0), (r[1] * 1.12 * thigh, r[1] * 0.62, L * 0.62), "thigh*", k * 1.2, True, rot=(math.degrees(math.atan2(d[0], d[2])), 0, 0))
    d = P[1] - P[2]; L2 = np.linalg.norm(d); f.ell("calf", lp(P[1], P[2], 0.30) + bk * r[3] * 0.45 + V3(0, 0.1 * r[3], 0), (r[3] * 0.85, r[3] * 0.78, L2 * 0.34), "shin*", k * 0.8, True, rot=(math.degrees(math.atan2(d[0], d[2])), 0, 0))


def foot(A, P, L, r, cl, spread=0.5, hallux=True, sickle=False):
    """three long toes from the ball, padded, clawed; the small first toe behind"""
    b = np.array(P[3], float); y = b[1]; c0 = (cl, cl * 0.26, 0.42); tips = [(b[0] + L * 0.80, y - L * spread, r * 0.7), (b[0] + L, y, r * 0.75), (b[0] + L * 0.78, y + L * spread, r * 0.7)]; cs = [c0, c0, c0]
    if sickle: tips[0] = (b[0] + L * 0.42, y - L * 0.30, r * 2.3); cs[0] = None
    toes(A, "foot*", (b[0], y, r * 0.95), tips, r, cs, k=r * 0.55, pads=3)
    if sickle: claw(A, "foot*", V3(b[0] + L * 0.46, y - L * 0.33, r * 3.0), (0.75, -0.1, 0.65), cl * 2.1, cl * 0.34, 1.05, n=8)
    if hallux: p = V3(b[0] - L * 0.10, y - r * 1.0, r * 1.5); f = A.field; e = p + V3(-L * 0.12, -L * 0.12, -r * 0.45); f.limb("hallux", [tuple(p) + (r * 0.6,), tuple(e) + (r * 0.45,)], "foot*", r * 0.5); claw(A, "foot*", e, (-0.4, -0.6, -0.5), cl * 0.6, cl * 0.15, 0.2, n=6)


def arm(A, H, r, k, fingers, cl, fr, parent="spine_03", spread=0.35, m=1.0):
    """a hunter's arm: H shoulder, elbow, wrist, knuckles; the palms face each other (no pronated hands)"""
    f = A.field; H = [np.array(p, float) for p in H]; lp = lambda a, b, t: a + (b - a) * t
    A.bone("upperarm*", parent, H[0], H[1]); A.bone("forearm*", "upperarm*", H[1], H[2]); w = unit(H[3] - H[2]); FL = np.linalg.norm(H[3] - H[2]); A.bone("hand*", "forearm*", H[2], H[3] + w * FL)
    f.limb("arm", [tuple(H[0]) + (r[0],), tuple(lp(H[0], H[1], 0.45)) + (r[1],), tuple(H[1]) + (r[2],), tuple(lp(H[1], H[2], 0.35)) + (r[2] * 1.02,), tuple(H[2]) + (r[3],)], ["upperarm*", "forearm*"], k)
    d = H[0] - H[1]; f.ell("bicep", lp(H[0], H[1], 0.45) + V3(r[1] * 0.25, 0, 0), (r[1] * 0.95 * m, r[1] * 0.85, np.linalg.norm(d) * 0.42), "upperarm*", k * 0.8, True, rot=(math.degrees(math.atan2(d[0], d[2])), 0, 0))
    f.loft("palm", [tuple(H[2]) + (r[3] * 0.8, r[3] * 1.05, r[3] * 1.05), tuple(H[3]) + (r[3] * 0.62, r[3] * 1.25, r[3] * 1.25)], "hand*", r[3] * 0.7, True); v = unit(np.cross(w, V3(0, 1, 0))); v = v if v[2] > 0 else -v
    for i in range(fingers):
        t = (i / (fingers - 1) - 0.5) if fingers > 1 else 0; ln = FL * (1.35 if (fingers == 3 and i == 1) or fingers == 2 and i == 0 else 1.05) * (1 - 0.1 * i); b = H[3] - w * r[3] * 0.4 + v * r[3] * 1.7 * -t; dr = unit(w - v * spread * 2 * t); a = b + dr * ln * 0.55 + V3(0, 0.0, 0); e = a + unit(dr + V3(0, 0, -0.45)) * ln * 0.45
        f.limb(f"finger{i}", [tuple(b) + (fr,), tuple(a) + (fr * 0.88,), tuple(e) + (fr * 0.72,)], "hand*", fr * 0.6); claw(A, "hand*", e, unit(dr + V3(0, 0, -0.55)), cl, cl * 0.17, 0.55, n=7)


def tyrannosaurus():
    A = Animal("Tyrannosaurus", 1.35, {"head": 12500, "foot": 3400, "body": 10500}, 4096); f = A.field
    st = [(336, 0, 404, 36, 42, 46), (300, 0, 388, 42, 50, 58), (252, 0, 356, 50, 58, 72), (195, 0, 334, 64, 62, 90), (120, 0, 328, 77, 63, 106), (45, 0, 331, 78, 61, 100), (-20, 0, 333, 66, 57, 84), (-90, 0, 331, 47, 52, 66), (-180, 0, 322, 32, 42, 48), (-300, 0, 308, 20, 29, 32), (-440, 0, 298, 12, 18, 19), (-580, 0, 294, 6.5, 9.5, 10), (-700, 0, 294, 2.5, 3, 3)]
    trunk(A, st, [0, 66, 128, 190], [190, 238, 286, 330], [-44, -130, -225, -325, -430, -540, -696]); ribs(A, [66 + 21 * i for i in range(6)], -14, (52, 76, 100, 122), 2.2, 7.5)
    up = [(-18, 6, 38, 32, 34), (14, 7, 49, 37, 40), (40, 6, 45, 36, 36), (66, 2, 35, 33, 30), (96, -3, 30, 31, 25), (122, -7, 27.5, 28.5, 22), (142, -11, 21.5, 23, 17.5), (153, -14, 12.5, 14, 11.5)]; jw = [(4, -29, 41, 14, 21), (36, -35, 37, 11, 24), (70, -37, 29, 10, 24), (100, -36, 24.5, 10, 23), (126, -33, 21, 10, 20.5), (144, -31, 12, 7, 13)]
    hf, jf = head(A, st, (328, 0, 412), 6, up, jw, (12, -20), 13, (46, 19, 6.6, 33), (138, 1, 4.6), (13, 13, 15), k=8, brow=[(34, 31, 66, 25, 5.5, 6.5)], jk=26)
    f.ell("boss", hf.p(47, 28, 29), (17, 7, 6.5), "head", 9, True, frame=hf.M); f.ell("cheekb", hf.p(20, 44, 4), (17, 9, 22), "head", 10, True, frame=hf.M); f.crease("fen", hf.pts([(66, 32, 4), (84, 28, 0), (104, 25, -4)]), 4.6, 9, True); f.crease("lip", hf.pts([(34, 45, -20), (80, 29, -19), (120, 21.5, -19)]), -1.8, 4, True)
    for i, x in enumerate(range(66, 138, 10)): z = float(np.interp(x, [r[0] for r in up], [r[1] + r[3] for r in up])); f.ell(f"nb{i}", hf.p(x, 0, z - 2), (6.5, 8 - 0.05 * x + (i % 2), 4.2), "head", 5, frame=hf.M)
    f.ell("throat", (322, 0, 366), (44, 26, 24), ["neck_02", "neck_03", "head"], 18)
    P = [(0, 40, 320), (84, 58, 214), (-24, 57, 100), (12, 57, 20), (70, 57, 3)]; leg(A, P, (58, 58, 36, 34, 19, 17.5, 15.5, 17), 18); foot(A, P, 58, 11.5, 19); f.loft("hip", [(21.0, 25.8, 318.0, 22.4, 39.6, 39.6), (-60.0, 28.0, 318.0, 27.4, 44.0, 44.0), (-132.0, 18.5, 318.0, 17.4, 31.7, 31.7), (-216.0, 6.2, 318.0, 6.7, 14.1, 14.1)], ["tail_03", "tail_02", "tail_01", "pelvis"], 22, True)
    arm(A, [(206, 44, 278), (190, 56, 246), (216, 57, 228), (229, 56, 222)], (15, 11.5, 8.2, 5.4), 8, 2, 9, 3.6, "spine_02")
    f.crease("backline", [(300, 0, 436), (195, 0, 396), (45, 0, 392), (-90, 0, 383), (-300, 0, 337)], -4, 8); common(A, [("R", ("thigh", "shin", "meta", "foot"), axis_of(P)), ("F", ("upperarm", "forearm", "hand"), [(206, 278, 44), (190, 246, 56), (216, 228, 57), (240, 214, 56)])], [-340, -110, 60, 205], lambda c: c[:, 0] > 318, 60, 7); A.coats = {"A": C.rex_a, "B": C.rex_b}; return A


def allosaurus():
    A = Animal("Allosaurus", 1.0, {"head": 10000, "foot": 3000, "body": 9500}); f = A.field
    st = [(258, 0, 300, 19, 24, 27), (232, 0, 286, 23, 29, 33), (196, 0, 258, 28, 34, 42), (150, 0, 240, 38, 39, 56), (92, 0, 234, 46, 40, 66), (36, 0, 236, 47, 39, 62), (-14, 0, 238, 41, 37, 53), (-66, 0, 236, 29, 33, 42), (-130, 0, 231, 20, 27, 31), (-215, 0, 222, 12.5, 18.5, 20), (-315, 0, 215, 7.5, 11.5, 12), (-420, 0, 212, 4, 6, 6), (-500, 0, 212, 1.6, 2, 2)]
    trunk(A, st, [0, 48, 94, 142], [142, 184, 222, 254], [-30, -92, -160, -232, -310, -390, -497]); ribs(A, [46 + 15 * i for i in range(6)], -10, (52, 76, 100, 122), 1.6, 5.4)
    up = [(-10, 4, 18, 21, 21), (12, 5, 22, 23, 25), (30, 4, 19, 23, 22), (48, 1, 14, 20, 17), (66, -3, 11.5, 17, 14), (82, -6, 9.6, 14.5, 11), (93, -8, 6, 10, 7.5)]; jw = [(2, -19, 19, 9, 11), (24, -23, 16.5, 7, 11), (48, -23, 11, 6.5, 10), (72, -21, 8.6, 6, 9), (88, -20, 5, 4.5, 6)]
    hf, jf = head(A, st, (252, 0, 306), 8, up, jw, (8, -13), 13, (30, 12, 4.6, 14.5), (85, 0, 2.8), (13, 12, 8.6), k=5, brow=[(24, 22, 42, 17, 2.8, 4)], jk=16)
    f.loft("horn", hf.rows([(14, 13.2, 18, 2.6, 2, 5), (24, 13.6, 20, 2.6, 5, 6), (34, 13.2, 21, 2.4, 9.5, 8), (42, 12.2, 19, 2.2, 5.5, 7), (52, 10.8, 16.5, 2, 2, 4)]), "head", 4, True, "crest", up=hf.v(0, 0.12, 1)); f.crease("ridge", hf.pts([(40, 11, 20), (60, 9, 15), (82, 6.5, 8)]), -2.4, 2.6, True); f.crease("fen", hf.pts([(42, 15, 3), (56, 13, 0), (68, 11.6, -4)]), 2.8, 5.5, True)
    f.ell("throat", (248, 0, 274), (28, 14, 15), ["neck_02", "neck_03", "head"], 12)
    P = [(0, 26, 230), (62, 37, 158), (-20, 36, 76), (10, 36, 14), (52, 36, 2)]; leg(A, P, (38, 37, 23, 21, 12.5, 11, 9.8, 10.5), 12); foot(A, P, 41, 7.4, 13); f.loft("hip", [(14.7, 16.6, 228.0, 14.4, 26.1, 26.1), (-42.0, 18.0, 228.0, 17.6, 29.0, 29.0), (-92.4, 11.9, 228.0, 11.2, 20.9, 20.9), (-151.2, 4.0, 228.0, 4.3, 9.3, 9.3)], ["tail_03", "tail_02", "tail_01", "pelvis"], 15, True)
    arm(A, [(154, 27, 202), (138, 37, 170), (166, 38, 150), (182, 37, 143)], (13, 10.5, 7.4, 4.8), 6, 3, 10, 2.9, "spine_02")
    f.crease("backline", [(232, 0, 314), (150, 0, 279), (36, 0, 275), (-66, 0, 269), (-215, 0, 240)], -2.8, 5.5); common(A, [("R", ("thigh", "shin", "meta", "foot"), axis_of(P)), ("F", ("upperarm", "forearm", "hand"), [(154, 202, 27), (138, 170, 37), (166, 150, 38), (196, 134, 37)])], [-240, -78, 46, 156], lambda c: c[:, 0] > 246, 42, 5); A.coats = {"A": C.allo_a, "B": C.allo_b}; return A


def dilophosaurus():
    A = Animal("Dilophosaurus", 0.72, {"head": 9500, "foot": 2800, "body": 8000}); f = A.field
    st = [(196, 0, 216, 10, 12.5, 14), (178, 0, 203, 12, 15, 17), (150, 0, 182, 15, 18, 22), (112, 0, 168, 22, 22, 33), (64, 0, 164, 27, 23, 39), (22, 0, 165, 27, 23, 36), (-12, 0, 166, 23, 21.5, 30), (-48, 0, 165, 16, 19, 23), (-98, 0, 161, 10.5, 14.5, 16.5), (-165, 0, 155, 6.6, 9.8, 10.6), (-245, 0, 150, 4, 6, 6.4), (-330, 0, 148, 2.1, 3, 3), (-385, 0, 148, 0.9, 1.1, 1.1)]
    trunk(A, st, [0, 34, 68, 104], [104, 138, 168, 193], [-22, -68, -118, -172, -232, -296, -383], k=4); ribs(A, [34 + 10.5 * i for i in range(6)], -7, (52, 76, 100, 122), 1.0, 3.6)
    up = [(-6, 2, 10, 11, 11), (8, 3, 12, 12, 13), (20, 2, 10.5, 12, 11), (34, 0, 7.6, 10, 8.6), (47, -3, 6.4, 7.6, 6.6), (55, -4.5, 5.4, 6.4, 4.6), (62, -5.5, 5.8, 6.2, 5.4), (68, -7, 3.6, 4, 3.6)]; jw = [(2, -10.5, 10.4, 5, 6.4), (18, -13, 9, 3.8, 6), (36, -13, 6.4, 3.4, 5.4), (54, -12, 5, 3.2, 4.8), (65, -11.6, 3, 2.4, 3.2)]
    hf, jf = head(A, st, (192, 0, 220), 8, up, jw, (5, -7), 13, (21, 5.5, 3.1, 8.6), (63, -2, 1.7), (14, 13, 5.6), k=3, brow=[(16, 11, 30, 9, 1.5, 2.2)], jk=9)
    for t, (x, h) in enumerate([(0, 0)]):                                  # the two crests: thin half discs side by side, a point behind
        f.loft("crest", hf.rows([(50, 4.0, 3, 1.3, 2, 5), (42, 4.8, 7, 1.6, 7, 6), (30, 5.6, 10, 1.8, 14.5, 7), (18, 6.2, 12, 1.8, 17.5, 8), (8, 6.4, 14, 1.6, 15, 8), (-1, 6.4, 17, 1.3, 9, 6), (-9, 6.3, 20, 1.0, 3, 2.5)]), "head", 2.4, True, "crest", up=hf.v(0, 0.16, 1))
    f.crease("fen", hf.pts([(29, 9, 0.5), (38, 7.4, -1.5), (46, 6.8, -3)]), 1.6, 3.2, True)
    P = [(0, 17, 160), (44, 24, 112), (-20, 24, 56), (5, 24, 9.5), (34, 24, 1.6)]; leg(A, P, (25, 24, 15, 13.5, 8, 7, 6.2, 6.8), 8); foot(A, P, 29, 4.8, 8.5); f.loft("hip", [(9.8, 10.1, 159.0, 9.2, 17.1, 17.1), (-28.0, 11.0, 159.0, 11.3, 19.0, 19.0), (-61.6, 7.3, 159.0, 7.1, 13.7, 13.7), (-100.8, 2.4, 159.0, 2.8, 6.1, 6.1)], ["tail_03", "tail_02", "tail_01", "pelvis"], 10, True)
    arm(A, [(112, 17, 144), (100, 24, 121), (122, 25, 107), (134, 24.5, 102)], (8.4, 6.6, 4.6, 3.1), 4, 3, 6.6, 1.8, "spine_02")
    f.crease("backline", [(178, 0, 217), (112, 0, 190), (22, 0, 188), (-48, 0, 184), (-165, 0, 164)], -1.8, 3.5); common(A, [("R", ("thigh", "shin", "meta", "foot"), axis_of(P)), ("F", ("upperarm", "forearm", "hand"), [(112, 144, 17), (100, 121, 24), (122, 107, 25), (144, 95, 24)])], [-180, -58, 34, 116], lambda c: c[:, 0] > 187, 30, 3.4); A.coats = {"A": C.dilo_a, "B": C.dilo_b}; return A


def spinosaurus():
    A = Animal("Spinosaurus", 1.5, {"head": 10500, "foot": 3200, "body": 13500}, 4096); f = A.field
    st = [(436, 0, 372, 26, 30, 36), (396, 0, 352, 31, 36, 44), (340, 0, 316, 38, 44, 56), (272, 0, 292, 54, 52, 76), (180, 0, 284, 66, 54, 90), (80, 0, 286, 68, 54, 90), (0, 0, 288, 60, 52, 78), (-80, 0, 286, 44, 50, 62), (-180, 0, 278, 30, 50, 50), (-300, 0, 266, 20, 50, 42), (-430, 0, 256, 13, 46, 34), (-560, 0, 250, 8.5, 38, 26), (-680, 0, 247, 5.5, 26, 17), (-755, 0, 246, 3.3, 14.5, 9.5), (-797, 0, 246, 1.0, 2.6, 2.2)]
    trunk(A, st, [0, 90, 178, 262], [262, 330, 388, 430], [-50, -150, -260, -370, -485, -610, -786], k=7); ribs(A, [70 + 24 * i for i in range(7)], -14, (60, 80, 102, 122), 2.2, 7.5)
    # the sail over the back: thin, tall, dipped a little behind the middle; its rays
    sl = [(300, 0, 320, 3, 22, 16), (262, 0, 326, 5, 74, 26), (205, 0, 328, 6, 130, 30), (140, 0, 330, 6.5, 163, 34), (70, 0, 332, 6.5, 170, 34), (0, 0, 332, 6.5, 152, 34), (-60, 0, 330, 6, 116, 32), (-115, 0, 326, 5, 72, 28), (-160, 0, 320, 4, 34, 20), (-190, 0, 316, 3, 12, 14)]
    f.loft("sail", sl, ["tail_02", "tail_01", "pelvis", "spine_01", "spine_02"], 13, zone="sail", samples=150, cap=(10, 10)); H = lambda x: float(D.pchip([r[0] for r in sl][::-1], [r[2] + r[4] for r in sl][::-1], np.array([x]))[0]); A.sail_top = H
    for i, x in enumerate(np.arange(-150, 285, 24.0)):
        lean = 0.12 * (x - 70); top = H(x + lean * 0.6); f.crease(f"ray{i}", [(x, 5, 334), (x + lean * 0.4, 5.5, 334 + (top - 334) * 0.5), (x + lean * 0.6, 4, 334 + (top - 334) * 0.94)], -2.4, 4.2, True)
    up = [(-14, 4, 25, 25, 27), (14, 5, 30, 26, 30), (40, 2, 26, 24, 24), (66, -4, 17, 18, 16), (92, -9, 12.5, 14, 11), (118, -13, 10.5, 11.5, 9), (138, -15, 12, 11, 10), (152, -17, 11.5, 9, 9.5), (162, -20, 7, 5.5, 6)]; jw = [(2, -21, 25, 10, 14), (34, -26, 21, 8, 14), (70, -27, 13.5, 7, 11), (108, -27, 9.5, 6.5, 9.5), (136, -27.5, 12.5, 6.5, 9.5), (155, -28, 8, 4.5, 6.5)]
    hf, jf = head(A, st, (430, 0, 380), 8, up, jw, (10, -14), 13, (43, 12.5, 4.8, 20.5), (84, 1, 3.0), (17, 16, 11.5, 0.3), k=6, brow=[(34, 22, 58, 13, 2.8, 4.2)], jk=20)
    f.loft("crest", hf.rows([(78, 0, 8, 2.4, 3, 6), (64, 0, 16, 3.2, 8, 8), (50, 0, 21, 3.2, 8.5, 8), (38, 0, 23, 2.6, 4, 6)]), "head", 5, zone="crest", up=hf.v(0, 0, 1)); f.ell("throat", (420, 0, 338), (42, 18, 17), ["neck_02", "neck_03", "head"], 15)
    P = [(0, 40, 268), (66, 56, 190), (-14, 56, 88), (14, 56, 17), (68, 56, 3)]; leg(A, P, (50, 48, 30, 27, 16.5, 15, 13.5, 15), 16); foot(A, P, 54, 10.5, 16, 0.55); f.loft("hip", [(21.7, 23.9, 272.0, 20.0, 34.2, 34.2), (-62.0, 26.0, 272.0, 24.5, 38.0, 38.0), (-136.4, 17.2, 272.0, 15.5, 27.4, 27.4), (-223.2, 5.7, 272.0, 6.0, 12.2, 12.2)], ["tail_03", "tail_02", "tail_01", "pelvis"], 20, True)
    arm(A, [(290, 40, 246), (268, 58, 196), (310, 60, 158), (334, 58, 146)], (24, 20, 14, 9.5), 11, 3, 21, 5.4, "spine_02")
    common(A, [("R", ("thigh", "shin", "meta", "foot"), axis_of(P)), ("F", ("upperarm", "forearm", "hand"), [(290, 246, 40), (268, 196, 58), (310, 158, 60), (360, 130, 58)])], [-420, -210, -90, 80, 270], lambda c: c[:, 0] > 420, 56, 7); ch = A.chart
    A.chart = lambda d, c, n, s: ("sail" + s + str(int(c[0] > 60)) if c[2] > 352 and -200 < c[0] < 310 and abs(c[1]) < 9 + 0.05 * max(0, 370 - c[2]) and not d.startswith(("neck", "head")) else ch(d, c, n, s)); A.coats = {"A": C.spino_a, "B": C.spino_b}; return A


def feather_row(A, bone, roots, ways, lens, w, up, tag="feather", side=True, bend=0.12, n=4, few=False):
    """flat vanes set in a row: each a thin leaf"""
    for i, (p, d, L) in enumerate(zip(roots, ways, lens)):
        p = np.asarray(p, float); d = unit(d); b = bone[i] if isinstance(bone, list) else bone; u = up[i] if isinstance(up, list) else up; u = unit(np.asarray(u, float)); sg = np.array([-0.08, 0.40, 0.80, 1.0] if few else [-0.08, 0.12, 0.45, 0.8, 1.0]); pts = [p + d * L * t - u * L * bend * max(t, 0) ** 2 for t in sg]; ww = np.array([0.45, 1.0, 0.8, 0.0] if few else [0.35, 0.75, 1.0, 0.8, 0.0]) * w * (L / max(lens)) ** 0.5; A.tube(tag, pts, ww, ww * 0.05 + 0.03, b, up=u, n=n, side=side)


def velociraptor():
    A = Animal("Velociraptor", 0.26, {"head": 2250, "foot": 950, "body": 1650}); f = A.field; A.small = True
    st = [(52, 0, 69, 4.6, 5.4, 5.8), (47, 0, 65, 5.4, 6.4, 7), (39, 0, 57.5, 6.8, 7.4, 9), (28, 0, 53, 8.6, 8.2, 12), (14, 0, 52, 9.6, 8.6, 13.2), (3, 0, 52.4, 9.4, 8.6, 12.4), (-8, 0, 52.4, 7.8, 8, 10), (-20, 0, 52, 5.2, 6, 7), (-36, 0, 51.4, 3.4, 4, 4.4), (-60, 0, 51, 2.3, 2.7, 2.9), (-90, 0, 51, 1.6, 1.9, 1.9), (-114, 0, 51.4, 0.9, 1, 1)]
    trunk(A, st, [0, 10, 20, 30], [30, 38, 45, 51], [-7, -20, -36, -54, -74, -94, -113.6], k=1.6)
    up = [(-2.5, 0.6, 4.2, 4.6, 4.6), (3, 1, 4.9, 4.9, 5), (8, 0.6, 4.1, 4.5, 4), (13.5, -0.3, 2.7, 3.3, 2.8), (19, -0.9, 2.2, 2.8, 2.2), (23, -1.2, 1.9, 2.5, 1.9), (25.4, -1.6, 1.1, 1.5, 1.2)]; jw = [(1, -4, 4.2, 2, 2.4), (7, -5, 3.5, 1.5, 2.2), (14, -4.9, 2.3, 1.3, 1.9), (20.5, -4.5, 1.8, 1.2, 1.6), (24.4, -4.4, 1.0, 0.8, 1.0)]
    hf, jf = head(A, st, (50.6, 0, 70.6), 10, up, jw, (2, -2.6), 13, (8.2, 2.0, 1.55, 3.3), (22, 0.3, 0.55), (13, 12, 1.7), k=1.2, brow=[(5, 4.6, 12, 3.4, 0.6, 0.9)], jk=3.4)
    P = [(0, 6, 50), (16, 8.4, 34), (-7, 8.4, 17.5), (0.5, 8.4, 3), (11, 8.6, 0.6)]; leg(A, P, (8.6, 8.2, 4.8, 4.2, 2.2, 1.75, 1.5, 1.75), 2.6, 1.05, 0.7); foot(A, P, 11, 1.35, 2.6, 0.34, True, True); f.loft("hip", [(3.1, 4.0, 50.0, 3.5, 5.9, 5.9), (-9.0, 4.4, 50.0, 4.3, 6.6, 6.6), (-19.8, 2.9, 50.0, 2.7, 4.8, 4.8), (-32.4, 1.0, 50.0, 1.1, 2.1, 2.1)], ["tail_03", "tail_02", "tail_01", "pelvis"], 3.2, True)
    H = [(29, 6.6, 46), (21, 9.6, 39.5), (33, 11, 36.5), (39.5, 11, 37.2)]; arm(A, H, (3.6, 2.6, 1.9, 1.25), 1.5, 3, 2.7, 0.6, "spine_02")
    # ---- plumage: the arms' vanes, the tail's fan, a crest, the shaggy back and breeches
    H = [np.array(h, float) for h in H]; ro, wy, bn, ln = [], [], [], []
    for i in range(8): t = i / 7; ro.append(H[1] + (H[2] - H[1]) * t + V3(0, 0.6, -0.4)); wy.append((-0.75 + 0.35 * t, 0.30, -0.62)); bn.append({"forearm*": 1.0}); ln.append(10 + 6 * t)
    for i in range(5): t = i / 4; ro.append(H[2] + (H[3] - H[2]) * t + V3(0, 0.5, -0.2)); wy.append((-0.42 + 0.3 * t, 0.34, -0.66)); bn.append({"hand*": 1.0}); ln.append(17 - 2.5 * t)
    feather_row(A, bn, ro, wy, ln, 1.9, (0.2, 1, 0.3), "featherW", few=True); feather_row(A, bn[:8], [r + V3(0, 0.6, 0.5) for r in ro[:8]], wy[:8], [l * 0.55 for l in ln[:8]], 1.6, (0.2, 1, 0.3), "featherC", few=True)
    for i in range(11):
        t = i / 10; x = -58 - 52 * t; z = 51.2; b = bone_at(A, x); feather_row(A, [b], [(x, 0.6, z + 0.6)], [(-0.82 - 0.2 * t, 0.62 - 0.28 * t, 0.02)], [13 + 7 * t], 1.8, (0, 0, 1), "featherT", bend=0.03, few=True)
    feather_row(A, [bone_at(A, -113)], [(-111, 0.0, 51.6)], [(-1, 0.06, 0.02)], [20], 1.8, (0, 0, 1), "featherT", bend=0.03, few=True)
    for i in range(6): feather_row(A, "head", [hf.p(5 - 2.0 * i, 0.8 + 0.28 * i, 5.3 - 0.12 * i ** 1.6)], [hf.v(-0.9, 0.16, 0.55 - 0.05 * i)], [5.2 + 0.4 * i], 0.75, hf.v(0.3, 0.2, 1), "featherH", bend=0.10, few=True)
    rng = np.random.default_rng(4)
    # (the ruff of the nape and the ridge of the back, the breeches behind the thighs: the rest of the plumage is painted)
    for x in np.arange(47, -34, -3.4):
        for a in (9, 34, 60):
            if a > 20 and x < 33: continue
            p, nn = surface(A, x + rng.uniform(-0.8, 0.8), a + rng.uniform(-5, 5)); d = unit(V3(-1, 0, 0) + nn * nn[0] + V3(0, 0, -0.06) + nn * (0.30 if x > 33 else 0.20)); L = 5.4 * rng.uniform(0.85, 1.2) * (1.1 if x > 33 else 1); feather_row(A, [bone_at(A, x)], [p + nn * 0.02], [d], [L], 0.80 if x > 33 else 1.0, nn, "featherB", bend=0.12, n=3, few=True)
    common(A, [("R", ("thigh", "shin", "meta", "foot"), axis_of(P)), ("F", ("upperarm", "forearm", "hand"), [(29, 46, 6.6), (21, 39.5, 9.6), (33, 36.5, 11), (46, 38, 11)])], [-50, -15, 12, 32], lambda c: c[:, 0] > 49, 9.5, 1.2); A.density = {"featherB": 0.7, "featherW": 0.75, "featherC": 0.7, "featherT": 0.7, "featherH": 0.8}; A.coats = {"A": C.raptor_a, "B": C.raptor_b}; return A


def compsognathus():
    A = Animal("Compsognathus", 0.13, {"head": 2500, "foot": 1300, "body": 2700}); f = A.field; A.small = True
    st = [(24.6, 0, 33.6, 1.7, 2.0, 2.1), (22, 0, 31, 2.0, 2.3, 2.5), (18, 0, 27.4, 2.5, 2.7, 3.3), (12.5, 0, 25, 3.5, 3.2, 4.8), (6, 0, 24.4, 4.1, 3.4, 5.5), (0.6, 0, 24.7, 4.0, 3.4, 5.2), (-4.4, 0, 24.7, 3.2, 3.1, 4.1), (-10, 0, 24.3, 2.1, 2.4, 2.8), (-19, 0, 23.7, 1.35, 1.6, 1.75), (-32, 0, 23.2, 0.85, 1.0, 1.05), (-47, 0, 23, 0.5, 0.58, 0.58), (-61, 0, 23.2, 0.2, 0.22, 0.22)]
    trunk(A, st, [0, 4.6, 9.2, 13.6], [13.6, 18, 21.4, 24.2], [-3.4, -10, -18, -27, -37, -48, -60.6], k=0.8)
    up = [(-1.6, -0.35, 1.45, 1.35, 1.5), (1.0, 0.25, 1.95, 1.85, 2.0), (3.6, 0.3, 1.8, 1.9, 1.7), (6, -0.1, 1.2, 1.4, 1.2), (8.4, -0.4, 0.9, 1.1, 0.9), (10.2, -0.6, 0.5, 0.65, 0.55)]; jw = [(0.4, -1.7, 1.8, 0.85, 1.0), (3, -2.1, 1.5, 0.65, 0.95), (6, -2.05, 1.0, 0.55, 0.8), (9.6, -1.9, 0.5, 0.35, 0.45)]
    hf, jf = head(A, st, (24.0, 0, 34.4), 10, up, jw, (0.9, -1.1), 13, (3.7, 0.85, 0.82, 1.35), (8.9, 0.0, 0.24), (10, 9, 0.62), k=0.55, brow=[(2.2, 2.0, 5.4, 1.5, 0.22, 0.4)], jk=1.5, slit=False)
    P = [(0, 2.6, 23.6), (7.4, 3.7, 16.6), (-3.6, 3.7, 8.6), (0.2, 3.7, 1.4), (5.4, 3.8, 0.3)]; leg(A, P, (3.6, 3.4, 2.05, 1.85, 1.0, 0.78, 0.66, 0.78), 1.2, 1.0, 0.7); foot(A, P, 5.4, 0.58, 1.1, 0.42); f.loft("hip", [(1.4, 1.6, 23.7, 1.4, 2.6, 2.6), (-4.0, 1.7, 23.7, 1.8, 2.9, 2.9), (-8.8, 1.1, 23.7, 1.1, 2.1, 2.1), (-14.4, 0.4, 23.7, 0.4, 0.9, 0.9)], ["tail_03", "tail_02", "tail_01", "pelvis"], 1.5, True)
    arm(A, [(12.6, 2.7, 21.6), (10.2, 3.8, 18.4), (14.2, 4.0, 16.6), (16.4, 3.9, 16.1)], (1.35, 1.0, 0.72, 0.5), 0.6, 2, 1.1, 0.27, "spine_02")
    common(A, [("R", ("thigh", "shin", "meta", "foot"), axis_of(P)), ("F", ("upperarm", "forearm", "hand"), [(12.6, 21.6, 2.7), (10.2, 18.4, 3.8), (14.2, 16.6, 4.0), (18.4, 15.6, 3.9)])], [-28, -8, 5, 14], lambda c: c[:, 0] > 23.2, 4.6, 0.6); A.coats = {"A": C.compy_a, "B": C.compy_b}; return A


def pteranodon():
    """wings out in the rest pose (6 m), on its own feet; the wing's hide a thin sheet from the arm and the long finger back to the flank and the shin"""
    A = Animal("Pteranodon", 0.5, {"head": 6000, "foot": 2200, "body": 7000}); f = A.field
    st = [(50, 0, 118, 5.4, 6.2, 6.6), (42, 0, 110, 6.2, 7, 7.8), (32, 0, 100, 7.6, 8.4, 10), (20, 0, 92, 11, 11, 14.5), (6, 0, 87, 12.4, 11.6, 15.6), (-10, 0, 82, 10, 9.8, 12), (-24, 0, 78, 6, 6.6, 7.4), (-36, 0, 75, 2.6, 3, 3.2), (-46, 0, 73, 0.9, 1, 1)]
    trunk(A, st, [-14, -2, 10, 22], [22, 33, 42, 49], [-22, -34, -45.6], k=3)
    hf = Frame((49, 0, 121), 24); jf = sub(hf, (4, 0, -4), 7); u = hf.v(0, 0, 1)
    A.bone("head", "neck_03", hf.p(0), hf.p(106, 0, -4)); A.bone("jaw", "head", jf.p(4, 0, -4), jf.p(98, 0, -7)); f.set_jaw(jf.p(4, 0, -4), jf.p(98, 0, -7), 5)
    f.loft("skull", hf.rows([(-5, 0, 1, 6, 6.6, 6.6), (6, 0, 1.5, 6.8, 7.4, 7.2), (17, 0, 1, 5.4, 7, 5.4), (32, 0, -0.4, 4, 5.6, 3.8), (55, 0, -1.6, 3, 4, 2.6), (80, 0, -2.6, 2, 2.6, 1.8), (106, 0, -3.8, 0.8, 1, 0.8)]), "head", 2.4, up=u, zone="skin"); f.loft("beaku", hf.rows([(28, 0, -0.2, 4.1, 5.8, 4), (55, 0, -1.6, 3.1, 4.1, 2.7), (80, 0, -2.6, 2.1, 2.7, 1.9), (107, 0, -3.8, 0.85, 1.05, 0.85)]), "head", 0.8, zone="beak", up=u)
    nape(A, st, hf, [(-5, 1, 6, 6.6, 6.6), (6, 1.5, 6.8, 7.4, 7.2), (17, 1, 5.4, 7, 5.4)], 106, 5, 0.03)
    f.loft("jaw", jf.rows([(1, 0, -6, 5.4, 2.6, 3), (22, 0, -7.4, 4.2, 1.9, 3), (50, 0, -7, 2.8, 1.5, 2.6), (78, 0, -7, 1.8, 1.1, 1.8), (99, 0, -7, 0.7, 0.6, 0.8)]), "jaw", 1.6, zone="beak", up=jf.v(0, 0, 1))
    f.loft("crest", hf.rows([(26, 0, 4, 1.8, 3.5, 4), (8, 0, 9, 2.3, 6.5, 6), (-14, 0, 17, 2.1, 7, 7), (-38, 0, 26, 1.7, 5.6, 6), (-60, 0, 33, 1.2, 3.4, 3.6), (-74, 0, 37, 0.8, 1.2, 1.2)]), "head", 3, zone="crest", up=u); A.eye(hf.p(11.5, 4.6, 3), 2.2, hf.v(0.3, 1, 0.05)); f.ell("nostril", hf.p(33, 3.6, 1.4), (6, 1.4, 1.0), "head", 0.6, True, "nostril", rot=(4, 0, 0), op="-", frame=hf.M)
    # ---- the legs: small, walked on flat
    P = [(-14, 7, 74), (2, 12, 50), (-14, 13, 22), (-10, 13, 4), (6, 13, 1)]; A.leg("rear", "pelvis", HIND, P, -1, 0.5); f.limb("leg", [(-14, 6, 74, 5.6), (-5, 10, 61, 4.8), (2, 12, 50, 3.1), (-5, 12.4, 38, 2.7), (-14, 13, 22, 1.7), (-12, 13, 11, 1.6), (-10, 13, 4, 1.9)], HIND, 2.4)
    toes(A, "foot*", (-10, 13, 3), [(2, 8.5, 1.3), (5, 11.5, 1.3), (5, 14.5, 1.3), (2, 17.5, 1.3)], 1.7, (3, 0.7, 0.35), k=1.0, pads=2)
    # ---- the arms: shoulder, elbow, wrist, then the long finger's joints out to the tip
    W = [(18, 11, 92), (-2, 40, 97), (30, 76, 101), (38, 96, 101), (24, 160, 100), (-8, 224, 98), (-44, 282, 96), (-66, 303, 95)]; A.wing = W
    A.bone("upperarm*", "spine_02", W[0], W[1]); A.bone("forearm*", "upperarm*", W[1], W[2]); A.bone("hand*", "forearm*", W[2], W[3]); A.bone("sheet_01*", "upperarm*", W[1], (-34, 50, 88)); A.bone("sheet_02*", "forearm*", W[2], (-42, 104, 93)); A.bone("wing_01*", "hand*", W[3], W[4]); A.bone("wing_02*", "wing_01*", W[4], W[5]); A.bone("wing_03*", "wing_02*", W[5], W[7]); A.bone("sheet_03*", "wing_01*", W[4], (-52, 184, 95.5)); A.bone("sheet_04*", "wing_02*", W[5], (-62, 244, 96))
    f.limb("arm", [W[0] + (6.4,), (8, 26, 95, 5.4), W[1] + (3.8,), (10, 55, 99, 4), W[2] + (2.7,)], ["upperarm*", "forearm*"], 2.4); f.limb("finger", [W[2] + (2.7,), W[3] + (2.6,), W[4] + (1.7,), W[5] + (1.2,), W[6] + (0.8,), W[7] + (0.45,)], ["hand*", "wing_01*", "wing_02*", "wing_03*"], 1.2); f.ell("chest", (16, 5, 85), (17, 8.5, 13), "spine_02", 7, True); f.ell("shoulderm", (13, 13, 93), (10, 7, 7), "spine_02", 4, True)
    for i in range(3): b = V3(38.5, 93 + 2.2 * i, 100.5); e = b + V3(7.5, -1.0 + i, -2.5); f.limb(f"fing{i}", [tuple(b) + (1.0,), tuple(e) + (0.7,)], "hand*", 0.6); claw(A, "hand*", e, (0.8, 0, -0.6), 4.2, 0.75, 0.5, n=6)
    A.hf, A.jf = hf, jf; membrane(A); common(A, [("R", ("thigh", "shin", "meta", "foot"), axis_of(P))], [-20, 10, 34], lambda c: (c[:, 0] > 47) | (c[:, 2] > 126), 12, 1.2); ch = A.chart
    def chart(d, c, n, s):
        if d.startswith(("upperarm", "forearm", "hand", "wing")): return "W" + s + ("t" if n[2] > 0 else "b") + str(int(np.searchsorted([60, 130], abs(c[1]))))
        return ch(d, c, n, s)
    A.chart = chart; A.coats = {"A": C.ptera_a, "B": C.ptera_b}; A.sheet_tags = ("membrane",); return A


def membrane(A):
    """the wing's hide: rows from the leading edge back to the trailing edge, from the shoulder out to the tip, two faces a few millimetres apart"""
    W = np.array(A.wing, float); lead = [W[0] + V3(0, 0, -2), (W[0] + W[1]) / 2 + V3(4, 0, 0), W[1] + V3(6, 4, 0), (W[1] + W[2]) / 2 + V3(4, 0, 0), W[2], W[3], (W[3] + W[4]) / 2, W[4], (W[4] + W[5]) / 2, W[5], W[6], W[7]]; bones = [{"spine_02": 0.6, "upperarm*": 0.4}, {"upperarm*": 1.0}, {"upperarm*": 0.5, "forearm*": 0.5}, {"forearm*": 1.0}, {"forearm*": 0.5, "hand*": 0.5}, {"hand*": 0.5, "wing_01*": 0.5}, {"wing_01*": 1.0}, {"wing_01*": 0.5, "wing_02*": 0.5}, {"wing_02*": 1.0}, {"wing_02*": 0.5, "wing_03*": 0.5}, {"wing_03*": 1.0}, {"wing_03*": 1.0}]
    # the trailing edge: from the ankle's side, scalloped in, to the finger's tip; the inner edge runs down the flank and the thigh to the shin
    tr = [V3(-13, 12.6, 40), V3(-24, 27, 68), V3(-34, 50, 88), V3(-40, 78, 91), V3(-42, 104, 93), V3(-43, 128, 94), V3(-46, 154, 95), V3(-52, 184, 95.5), V3(-58, 214, 96), V3(-62, 244, 96), V3(-66, 286, 95.6), V3(-67.5, 303, 95)]
    trb = [{"shin*": 1.0}, {"thigh*": 0.35, "shin*": 0.25, "sheet_01*": 0.4}, {"sheet_01*": 1.0}, {"sheet_01*": 0.5, "sheet_02*": 0.5}, {"sheet_02*": 1.0}, {"sheet_02*": 0.45, "sheet_03*": 0.55}, {"sheet_03*": 1.0}, {"sheet_03*": 1.0}, {"sheet_03*": 0.5, "sheet_04*": 0.5}, {"sheet_04*": 1.0}, {"wing_03*": 1.0}, {"wing_03*": 1.0}]
    inn = [V3(18, 9, 88), V3(-4, 10.5, 82), V3(-15, 9.5, 73), V3(-6, 11.5, 60), V3(-3, 12.2, 50), V3(-13, 12.6, 40)]; innb = [{"spine_02": 1.0}, {"spine_01": 0.6, "pelvis": 0.4}, {"pelvis": 0.6, "thigh*": 0.4}, {"thigh*": 0.9, "shin*": 0.1}, {"thigh*": 0.3, "shin*": 0.7}, {"shin*": 1.0}]
    n, m = len(lead), 9; P = np.zeros((n, m, 3)); Wt = [[None] * m for _ in range(n)]; mixw = lambda a, b, t: {k: (1 - t) * a.get(k, 0) + t * b.get(k, 0) for k in set(a) | set(b)}
    for i in range(n):
        for j in range(m):
            t = j / (m - 1); P[i, j] = lead[i] * (1 - t) + tr[i] * t + V3(0, 0, 2.6 * math.sin(math.pi * t) * (1 if i < 9 else 0.4)); tw = t * t * (3 - 2 * t); Wt[i][j] = mixw(bones[i], trb[i], tw)
    for j in range(m):
        t = j / (m - 1) * (len(inn) - 1); a = min(int(t), len(inn) - 2); q = t - a; P[0, j] = inn[a] * (1 - q) + inn[a + 1] * q; Wt[0][j] = mixw(innb[a], innb[a + 1], q)
    sub_ = 3; from dino32_sdf import pchip; Pi = lambda x, j: np.array([pchip(np.arange(n), P[:, j, k], np.array([x]))[0] for k in range(3)]); ii = np.linspace(0, n - 1, (n - 1) * sub_ + 1); Q, QW, par = [], [], []
    for x in ii:
        a = min(int(x), n - 2); q = x - a
        for j in range(m): Q.append(Pi(x, j)); QW.append(mixw(Wt[a][j], Wt[a + 1][j], q)); par.append((x / (n - 1), j / (m - 1)))
    Q = np.array(Q); nr = len(ii); L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(Q.reshape(nr, m, 3)[:, 0], axis=0), axis=1))]); uv = []
    for i in range(nr):
        for j in range(m): uv.append((L[i], np.linalg.norm(Q[i * m + j] - Q[i * m])))
    uv = np.array(uv); T = [];
    for i in range(nr - 1):
        for j in range(m - 1): a, b, c, d = i * m + j, (i + 1) * m + j, (i + 1) * m + j + 1, i * m + j + 1; T += [(a, b, c), (a, c, d)]
    T = np.array(T); g = np.cross(Q[T[:, 1]] - Q[T[:, 0]], Q[T[:, 2]] - Q[T[:, 0]]); up = g[:, 2].sum() > 0; T = T if up else T[:, ::-1]
    for z, tt, tg in ((0.12, T, "membraneU"), (-0.12, T[:, ::-1], "membraneD")): A.add_part(tg, Q + V3(0, 0, z), tt, QW, uv, par, True, 0.8, keep=True)


KINDS = {"tyrannosaurus": tyrannosaurus, "allosaurus": allosaurus, "velociraptor": velociraptor, "dilophosaurus": dilophosaurus, "spinosaurus": spinosaurus, "pteranodon": pteranodon, "compsognathus": compsognathus}

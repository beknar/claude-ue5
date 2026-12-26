"""The list of 2026-12-25, PR 8: the steppes' static pieces (docs/improvements32_plan.md): a nest and its eggs, giant bones, a tar pit, petrified
logs. placeskit32.py makes, measures and pictures them; placestex32.py makes their atlases (S32_Bone, S32_Nest, S32_Tar, S32_Petrified) and
the maps that need no mesh: the tar's surface and the two footprints' decals.

    blender -b -t 4 -P steppesart32.py -- <kits dir> <tex dir> [--only SM_S32_Nest,...] [--render <dir>]

Writes SM_S32_<Name>.fbx (cm, the pivot at the middle of the foot, z 0 the ground; what lies half sunk goes under 0) and
SourceArt/list32/steppesart32.json. A run gives the same meshes again."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from placeskit32 import *
import placeskit32 as P

KIT = "steppesart32"
BONE, CRACK, HORN, TOOTH, DIRTY, MARROW, HOLLOW = "bone", "bone_cracked", "horn", "tooth", "bone_dirty", "marrow", "hollow"


# ================================================================================================ sculpted bones
def loft(F, X, top, bot, half, p=3.0, x0=0.0, x1=1.0, shrink=0.0, drop=0.0):
    """a body between two lines in x (its top, its bottom) and as wide as `half`, its corners rounded by p"""
    t, b, w = [curve(q, X).astype(np.float32) for q in (top, bot, half)]; t, b, w = t - shrink, b + shrink - drop, np.maximum(w - shrink, 0.004); hh, c = np.maximum((t - b) / 2, 0.004), (t + b) / 2
    d = (((np.abs(F.Y) / w) ** p + (np.abs(F.Z - c) / hh) ** p) ** (1 / p) - 1) * np.minimum(w, hh); return np.maximum(d, np.maximum(X - x1, x0 - X))


def tooth(at, way, L, r, back, seg=5):
    """a curved fang: at: its root, way: down (or up), back: the way its tip leans"""
    a, w, b = V(at), V(way).normalized(), V(back); return sweep([a - w * L * 0.18, a + w * L * 0.45 + b * L * 0.06, a + w * L + b * L * 0.32], [r, r * 0.82, 0.0], TOOTH, seg, n=2, flat_=0.7, up=(1, 0, 0))


def tyrant(tris=2700, jaw=900, teeth=True):
    """a great meat eater's skull 1.5 m long, its snout to +X, its jaw's hinge near x = -0.7; the parts, its mouth open"""
    F = Field((-0.12, -0.56, 0.02), (1.62, 0.56, 1.06), 0.0125); X = F.X
    top = [(0, .80), (.18, .87), (.42, .86), (.62, .83), (.8, .74), (1.05, .69), (1.3, .60), (1.44, .51), (1.5, .43)]; bot = [(0, .34), (.25, .33), (.45, .39), (.7, .34), (1.0, .31), (1.25, .345), (1.5, .37)]; half = [(0, .31), (.15, .37), (.34, .37), (.52, .27), (.7, .185), (1.0, .165), (1.3, .135), (1.45, .09), (1.5, .05)]
    F.add(loft(F, X, top, bot, half, 2.8, 0, 1.5), 0); F.cut(loft(F, X, top, bot, half, 2.6, 0.06, 1.40, 0.048, 0.3), 0.012); side_ = lambda x, z, a, b, tilt=0: F.ball((x, 0, z), (a, 2.0, b), Matrix.Rotation(rad(tilt), 3, "Y"))
    F.cut(side_(1.37, .485, .062, .030, 18), 0.015); F.cut(side_(.97, .505, .125, .082, 10), 0.03); F.cut(side_(.84, .53, .07, .10, -10), 0.03); F.cut(side_(1.15, .47, .035, .025), 0.01); F.cut(side_(.55, .625, .062, .115, -8), 0.02); F.cut(side_(.535, .71, .075, .06), 0.02); F.cut(side_(.245, .60, .085, .150, -14), 0.03)
    for m in (1, -1):
        F.cut(F.ball((.17, .17 * m, .90), (.10, .085, .16)), 0.02); F.add(F.ball((.645, .175 * m, .835), (.085, .045, .042), Matrix.Rotation(rad(12), 3, "Y")), 0.05); F.add(F.ball((.43, .285 * m, .80), (.07, .045, .05)), 0.05); F.add(F.chain([(.10, .335 * m, .74), (.045, .35 * m, .50), (.03, .33 * m, .30)], [.045, .035, .055], .02), 0.03); F.add(F.chain([(.03, .33 * m, .33), (.25, .35 * m, .36), (.5, .27 * m, .40), (.7, .18 * m, .37)], [.045, .038, .035, .03], .02), 0.03)
        F.add(F.chain([(1.42, .085 * m, .39), (1.1, .15 * m, .335), (.75, .175 * m, .355)], [.032, .036, .026], .02), 0.03)
    F.add(F.chain([(.02, 0, .70), (-.05, 0, .60)], [.13, .055], .03), 0.05); F.add(F.chain([(.12, 0, .55), (.75, 0, .50)], [.05, .03], .03), 0.03)
    for k, x in enumerate((.95, 1.05, 1.16, 1.27)): F.add(F.ball((x, 0.02 * (-1) ** k, curve(top, x) - 0.012), (.045, .05, .028)), 0.03)
    F.rough(0.007, 0.05, 3); sk = [F.mesh(BONE, tris, 2)]
    if teeth:
        for m in (1, -1):
            for k in range(11):
                x = 1.44 - 0.078 * k; L = (.075, .10, .13, .15, .165, .15, .13, .11, .095, .08, .06)[k] * (0.86 if (k + (m > 0)) % 3 == 0 else 1.05); sk.append(tooth((x, m * (float(curve(half, x)) - .034), float(curve(bot, x)) + .01), (0, .06 * m, -1), L, .021 if k < 9 else .016, (-1, 0, 0))) if (k, m) not in ((5, 1), (2, -1)) else None
        sk = [o for o in sk if o]
    J_ = Field((-0.22, -0.46, -0.24), (1.50, 0.46, 0.26), 0.0125); yj = [(-.1, .325), (.1, .32), (.5, .25), (.9, .155), (1.2, .085), (1.40, .02)]; tz = [(-.1, .02), (.0, .05), (.16, .13), (.34, .13), (.55, .055), (1.0, .03), (1.25, .045), (1.42, .03)]; bz = [(-.14, -.03), (.05, -.13), (.35, -.165), (.7, -.11), (1.1, -.085), (1.3, -.09), (1.42, -.02)]
    y, t, b = [curve(q, J_.X).astype(np.float32) for q in (yj, tz, bz)]; hh, c = (t - b) / 2, (t + b) / 2; d = (((np.abs(np.abs(J_.Y) - y) / .034) ** 2.4 + (np.abs(J_.Z - c) / hh) ** 2.4) ** (1 / 2.4) - 1) * .034; J_.add(np.maximum(d, np.maximum(J_.X - 1.42, -.12 - J_.X)), 0); J_.cut(J_.ball((.30, 0, -.01), (.085, 2, .036), Matrix.Rotation(rad(-8), 3, "Y")), 0.015); J_.add(J_.ball((1.33, 0, -.02), (.09, .06, .055)), 0.04)
    for m in (1, -1): J_.add(J_.rod((-.06, .33 * m, .0), (-.17, .32 * m, -.02), .045, .03), 0.03)
    J_.rough(0.006, 0.05, 5); jw = [J_.mesh(BONE, jaw, 2)]
    if teeth:
        for m in (1, -1):
            for k in range(10):
                x = 1.36 - 0.078 * k; L = (.07, .09, .11, .12, .125, .115, .10, .09, .07, .055)[k] * (1.05 if (k + (m > 0)) % 3 else 0.85); jw += [tooth((x, m * float(curve(yj, x)), float(curve(tz, x)) - .012), (0, .02 * m, 1), L, .018, (-1, 0, 0))] if (k, m) not in ((3, -1), (7, 1)) else []
    put(jw, T4((0.03, 0, 0.27)) @ Ry(rad(23))); return put(sk + jw, T4((-0.72, 0, 0)))


def horned(tris=3000):
    """a three-horned plant eater's skull, 2 m from its beak (+X) to its frill's edge"""
    F = Field((-1.12, -1.02, -0.28), (1.32, 1.02, 1.72), 0.022); X = F.X
    top = [(-.2, .80), (0, .84), (.22, .84), (.42, .70), (.62, .60), (.8, .56), (.98, .42), (1.1, .24), (1.17, .06)]; bot = [(-.2, .20), (.2, .12), (.6, .14), (.9, .10), (1.05, .02), (1.17, -.08)]; half = [(-.2, .24), (0, .30), (.2, .29), (.4, .21), (.7, .145), (.95, .11), (1.1, .06), (1.17, .025)]
    F.add(loft(F, X, top, bot, half, 2.6, -.2, 1.17), 0)
    ca, sa = math.cos(rad(47)), math.sin(rad(47)); a = -(X + .02) * ca + (F.Z - .66) * sa; n = (X + .02) * sa + (F.Z - .66) * ca; b = np.abs(F.Y); lim = np.sqrt(((a - .36) / .74) ** 2 + (b / .86) ** 2); bow = -.34 * (b / .86) ** 2 + .13 * (a / 1.0) ** 2 + .02 * np.cos(b * 14); F.add(np.maximum((np.abs(n - bow) - (.030 + .022 * np.clip(lim, 0, 1) ** 4)) * 0.8, (lim - 1) * .62), 0.09)
    for k in range(-7, 8):
        q = rad(90 - 17.5 * k); aa, bb = .36 + .74 * math.sin(q), .86 * math.cos(q)
        if aa < 0.05: continue
        nn = -.34 * (bb / .86) ** 2 + .13 * aa ** 2 + .02 * math.cos(bb * 14); p = (-.02 - aa * ca + nn * sa, bb, .66 + aa * sa + nn * ca); F.add(F.ball(p, (.055, .085, .06)), 0.035)
    F.cut(F.ball((.83, 0, .36), (.115, 1, .085), Matrix.Rotation(rad(25), 3, "Y")), 0.03)
    for m in (1, -1):
        F.cut(F.ball((.20, .33 * m, .60), (.082, .17, .092)), 0.02); F.add(F.ball((.16, .27 * m, .74), (.13, .07, .06)), 0.05); F.add(F.chain([(.35, .19 * m, .28), (.10, .33 * m, .24), (.02, .42 * m, .10)], [.06, .07, .035], .03), 0.05); F.cut(F.ball((-.04, .36 * m, .46), (.065, .12, .10)), 0.02); F.cut(F.ball((.47, .235 * m, .36), (.16, .055, .05), Matrix.Rotation(rad(12), 3, "Y")), 0.03)
        F.add(F.rod((.20, .185 * m, .74), (.30, .205 * m, .90), .11, .085), 0.05)
    F.add(F.rod((.80, 0, .52), (.86, 0, .64), .085, .06), 0.05); jx = [(-.05, -.02), (.1, .06), (.5, .07), (.9, .02), (1.02, .02)]; jb = [(-.05, -.12), (.3, -.13), (.7, -.10), (.95, -.17), (1.02, -.14)]; F.add(np.maximum(loft(F, X, jx, jb, [(-.05, .27), (.4, .20), (.8, .10), (1.02, .035)], 2.4, -.05, 1.02), -loft(F, X, jx, jb, [(-.05, .22), (.4, .15), (.7, .03)], 2.4, -.2, .72)), 0.02); F.add(F.chain([(0, .26, .02), (-.02, .27, .26)], [.05, .05], .02), .03); F.add(F.chain([(0, -.26, .02), (-.02, -.27, .26)], [.05, .05], .02), .03)
    F.rough(0.012, 0.09, 8); o = [F.mesh(BONE, tris, 2)]
    for m in (1, -1):
        L = 1.0 if m > 0 else 0.78; pts = [(.26, .20 * m, .84), (.36, .235 * m, 1.02), (.55, .30 * m, 1.22), (.80, .345 * m, 1.38), (1.03, .35 * m, 1.45)]; pts = pts if m > 0 else pts[:4] + [(.88, .347 * m, 1.41)]
        o.append(sweep(pts, [.105, .092, .070, .043, .0] if m > 0 else [.105, .092, .070, .045, .036], HORN, 11, 3, rough=.06, seed=m + 2, jag=0 if m > 0 else .025, cap=None if m > 0 else MARROW))
    o.append(sweep([(.835, 0, .60), (.875, 0, .72), (.95, 0, .84), (1.05, 0, .92)], [.072, .058, .035, 0], HORN, 10, 3, rough=.05, seed=9)); return o


def vertebra(s=1.0, tris=260, spine=1.0, wings=1.0, seed=1):
    """one of a giant's back: its body along X, 0.32 m long at s = 1; about the middle of its body"""
    F = Field((-.30, -.46, -.24), (.30, .46, .74), .0145); r = .150 - .030 * np.clip(1 - (F.X / .15) ** 2, 0, 1); F.add(np.maximum(np.hypot(F.Y, F.Z * 1.08) - r, np.abs(F.X) - .155), 0); F.cut(F.ball((.20, 0, 0), (.07, .10, .10)), .02); F.cut(F.ball((-.20, 0, 0), (.07, .10, .10)), .02)
    F.add(F.ball((0, 0, .20), (.11, .085, .11)), .04); F.cut(np.hypot(F.Y, F.Z - .175) - .035, .015); a = F.Z - .22; F.add(np.maximum(np.maximum(np.abs(F.Y) - (.026 + .02 * np.clip((a - .30 * spine) / .1, 0, 1)), np.abs(F.X + .05 + a * .28) - (.085 - .05 * np.clip(a, 0, 1))), np.maximum(a - .42 * spine, -a - .05)), .04)
    for m in (1, -1): F.add(F.chain([(0, .06 * m, .20), (-.03, .22 * m * wings, .27), (-.05, .36 * m * wings, .27)], [.055, .040, .042], .02), .04); F.add(F.rod((.06, .055 * m, .24), (.19, .06 * m, .27), .035, .028), .03); F.add(F.rod((-.06, .05 * m, .27), (-.18, .055 * m, .30), .035, .026), .03)
    F.rough(.007, .06, seed); o = F.mesh(BONE, tris, 1); return place(o, Matrix.Scale(s, 4))


def limb(kind="thigh", tris=1300, L=2.1, broken=False, seed=4, mat=BONE):
    """a giant's long bone along X about its middle; broken: its far end snapped off, hollow"""
    h = L / 2; r = L * .062; F = Field((-h - .26, -.36, -.36), (h + .28, .40, .36), .019 if tris > 700 else .024); F.add(F.chain([(-h, 0, .0), (-h * .55, .0, .03), (h * .1, 0, .045), (h * .6, 0, .02), (h, 0, 0)], [r * 1.5, r * 1.02, r * .92, r * 1.0, r * 1.45], .05), 0)
    if kind == "thigh": F.add(F.ball((-h - .02, .19, .02), (.12, .12, .115)), .08); F.add(F.rod((-h + .03, 0, .0), (-h - .02, -.14, -.01), .11, .08), .08); F.add(F.ball((-h * .1, .10, -.02), (.12, .06, .05)), .06)
    else: F.add(F.ball((-h, .0, .02), (.13, .21, .11)), .08); F.add(F.ball((-h + .15, .04, .13), (.18, .04, .06)), .07)
    if not broken:
        for m in (1, -1): F.add(F.ball((h + .03, .115 * m, -.02), (.145, .088, .125)), .06); F.cut(F.ball((h + .19, 0, 0), (.13, .040, .30)), .03)
    F.rough(.012, .10, seed)
    if broken:
        rng = np.random.default_rng(seed); e = .10 * np.sin(F.Y * 34 + 1) * np.cos(F.Z * 27) + .06 * np.sin(F.Z * 61 + F.Y * 40); F.keep(F.X - (h * .72 + e + F.Z * .55), .008); F.cut(F.rod((h * .30, 0, .02), (h * 1.3, 0, .02), r * .52), .01)
    o = F.mesh(mat, tris, 1)
    if broken: retile(o, MARROW, lambda c, n: c.x > h * .42 and (n.x > .45 or math.hypot(c.y, c.z - .02) < r * .72)); retile(o, HOLLOW, lambda c, n: h * .1 < c.x < h * .60 and math.hypot(c.y, c.z - .02) < r * .62 and n.x > -.2 and V((0, c.y, c.z - .02)).dot(n) < 0)
    return o


def rib(pts, r, seed, jag=0.0, seg=8, n=3, mat=BONE, up=(1, 0, 0), end=.8):
    return sweep(pts, [r * .95, r, r * .95, r * .85, r * end][: len(pts)] if len(pts) <= 5 else None, mat, seg, n, flat_=.52, up=up, rough=.10, seed=seed, jag=jag, cap=MARROW if jag else None, scale=.3)


# ================================================================================================ the pieces
def nest():
    P.start(["S32_Nest"]); rng = random.Random(3); wob = lambda t: 1.5 * (1 + .05 * math.sin(3 * t + 1) + .035 * math.sin(7 * t))
    def z(x, y):
        q = math.hypot(x, y) / wob(math.atan2(y, x)); n = noise.noise(V((x * 2.1, y * 2.1, 3))); rim = math.exp(-((q - .70) / .15) ** 2) * (.40 + .10 * n); bowl = .07 * smooth01((.72 - q) / .4); return (rim + bowl * (1 + .4 * n) + .04 * max(0, 1 - q) * (1 + n)) * (1 if q < .93 else smooth01((1 - q) / .07)) - .012 * (q > .99)
    g = ground(wob, z, "nest_earth", (0, .16, .32, .46, .56, .64, .70, .77, .84, .92, 1.0), 44, under=.05); retile(g, "twigs", lambda c, n: math.hypot(c.x, c.y) / wob(math.atan2(c.y, c.x)) < .80)
    on = lambda x, y, u=0.0: V((x, y, z(x, y) + u))
    for k in range(64):                                                        # (twigs woven along the rim, some across it)
        t = rng.uniform(0, 2 * PI); q = rng.gauss(.70, .085); L = rng.uniform(.35, .95); r_ = wob(t) * q; turn = rng.gauss(0, .30) if k % 5 else rng.uniform(.8, 1.4); d = L / 2 / r_; pts = []
        for s in (-1, -.35, .35, 1): a = t + d * s * math.cos(turn); rr = r_ + L / 2 * s * math.sin(turn); pts.append(on(rr * math.cos(a), rr * math.sin(a), rng.uniform(.0, .035) + (.05 * abs(s) if turn > .7 else .008)))
        sweep(pts, [rng.uniform(.009, .017)] * 2 + [.008, .003], "straw" if k % 3 else "leaf_rot", 4, 1, seed=k)
    for k in range(9):                                                         # (fern fronds pressed into it)
        t = 2 * PI * k / 9 + rng.uniform(-.25, .25); a = t + rng.uniform(-.7, .7); L = rng.uniform(.6, .85); n = 12; q0 = wob(t) * (.62 if k % 2 else .52); b = V((q0 * math.cos(t), q0 * math.sin(t), 0)); dr = V((math.cos(a), math.sin(a), 0)); pts = []
        for i in range(n): p = b + dr * L * i / (n - 1); pts.append(on(p.x, p.y, .025 + .10 * math.sin(PI * i / (n - 1) * .9)))
        sweep(pts[::2], [.009, .008, .005, .0], "fern", 3, 1, seed=k); side_ = V((-dr.y, dr.x, 0))
        for i in range(2, n - 1):                                              # (its leaflets, in pairs, drooping)
            l = .17 * math.sin(PI * min(1, (i + 1.5) / (n + .5))) + .015
            for m in (1, -1): d = (side_ * m * .9 + dr * .45).normalized(); leaf_strip([pts[i], pts[i] + d * l * .5 + V((0, 0, .012)), pts[i] + d * l - V((0, 0, l * .22))], [.010, .024, .003], "fern", t=.003, bow=0.0)
    P.finish("SM_S32_Nest", "a nest 3 m across: an earth rim woven with twigs, fern fronds, a hollow for the eggs", KIT, hollow_cm=ue_(0, 0, z(0, 0)), hollow_radius_cm=62, rim_height_cm=round(100 * max(z(1.05 * math.cos(t), 1.05 * math.sin(t)) for t in [k * .2 for k in range(32)])))


def ue_(x, y, z): return P.ue((x, y, z))


def egg_profile(L, r, n=16, blunt=.12): return [(r * math.sin(PI * i / n) * (1 + blunt * math.cos(PI * i / n)), L * (1 - math.cos(PI * i / n)) / 2) for i in range(n + 1)]


def once_v(ob):
    """the turned shape's picture stretched over its whole line"""
    uv = ob.data.uv_layers.active.data; m = max(l.uv[1] for l in uv)
    for l in uv: l.uv = (l.uv[0], l.uv[1] / m)
    return ob


def egg(name, mat, L, r, tilt, what):
    P.start(["S32_Nest"]); pr = [(0 if i in (0, 16) else a, b) for i, (a, b) in enumerate(egg_profile(L, r))]; o = once_v(J._lathe(pr, (0, 0, 0), mat, 26)); place(o, Rz(.4) @ Ry(rad(tilt))); co = P.world(o); place(o, T4((-(co[:, 0].min() + co[:, 0].max()) / 2, -(co[:, 1].min() + co[:, 1].max()) / 2, -co[:, 2].min() - .012))); P.finish(name, what, KIT, fig=(0, .7, 0), views=((35, 22), (215, 30)))


def eggshell():
    P.start(["S32_Nest"]); L, r = .38, .135; pr = egg_profile(L, r, 14); rng = random.Random(4)
    def half(i0, i1, seed, M):
        rg = random.Random(seed); cutz = [rg.uniform(-.045, .045) + .03 * (-1) ** k for k in range(26)]; G = []
        for k in range(26):
            a = 2 * PI * k / 26; row = []
            for i in range(i0, i1 + 1):
                R_, z = pr[i]; R_ = max(R_, .004)
                if i == (i1 if i0 == 0 else i0): z += cutz[k]; R_ = float(np.interp(z, [q[1] for q in pr], [q[0] for q in pr]))
                row.append((R_ * math.cos(a), R_ * math.sin(a), z))
            G.append(row)
        o = shell(G, .006, "egg_a", closed=True); uv = o.data.uv_layers.active.data; c = V((0, 0, L / 2))
        for lp in o.data.loops: v = o.data.vertices[lp.vertex_index].co; uv[lp.index].uv = (uv[lp.index].uv[0] / (2 * PI * r), min(1, max(0, v.z / L)))
        us = [l.uv[0] for l in uv]; m = max(us)
        for l in uv: l.uv = (l.uv[0] / m, l.uv[1])
        me = o.data; me.materials.append(P.part_material("shell_in"))
        for p in me.polygons:
            if p.normal.dot(V((p.center.x, p.center.y, (p.center.z - L / 2) * .5))) < .02:
                p.material_index = 1
                for li in p.loop_indices: v = me.vertices[me.loops[li].vertex_index].co; uv[li].uv = (math.atan2(v.y, v.x) * r / .4, v.z / .4)
                q = [uv[li].uv[0] for li in p.loop_indices]
                if max(q) - min(q) > .9 * 2 * PI * r / .4 * .5:
                    for li in p.loop_indices:
                        if uv[li].uv[0] < 0: uv[li].uv[0] += 2 * PI * r / .4
        return place(o, M)
    a = half(0, 7, 1, T4((-.13, .02, 0)) @ Rx(rad(24)) @ Ry(rad(-20))); b = half(7, 14, 2, T4((.16, -.05, .05)) @ Ry(rad(104)) @ Rx(rad(12)) @ T4((0, 0, -.27)))
    for o in (a, b): P.move(o, 0, 0, -P.world(o)[:, 2].min() - .004)
    for k in range(7):
        t = k * .9 + .3; q = rng.uniform(.18, .30); c = V((q * math.cos(t) - .02, q * math.sin(t), .010)); s = rng.uniform(.022, .045); pane([c + V((s * math.cos(e) * rng.uniform(.6, 1.2), s * math.sin(e) * rng.uniform(.6, 1.2), .006 * math.sin(e * 2 + k))) for e in (0, 1.3, 2.6, 3.9, 5.1)], .005, "shell_in", dent=0)
    P.finish("SM_S32_EggShell", "a hatched egg's two broken halves and chips", KIT, reach=.12, fig=(0, .8, 0), views=((35, 30), (215, 38)))


def skull_tyrant():
    P.start(["S32_Bone"]); put(tyrant(), T4((0, 0, -.05)) @ Rx(rad(7)) @ Ry(rad(-17)) @ T4((0, 0, .10))); P.finish("SM_S32_Skull_Tyrant", "a great meat eater's skull, 1.5 m, its jaw open and half sunk", KIT, reach=.5, extra_views=((90, 4, (0, 0, .5), 3.0, 50),))


def skull_horned():
    P.start(["S32_Bone"]); put(horned(), T4((.0, 0, .05)) @ Rx(rad(-9)) @ Ry(rad(9)) @ T4((-.12, 0, -.02))); P.finish("SM_S32_Skull_Horned", "a three-horned plant eater's skull, 2 m, its frill whole, one horn's tip broken off", KIT, reach=.6, extra_views=((90, 6, (0, 0, .7), 4.0, 50),))


def ribcage():
    P.start(["S32_Bone"]); rng = random.Random(6); zs = lambda x: 2.86 - .030 * x * x + .02 * x; proto = vertebra(1.45, 250, .85, .75); XS = [-2.86 + .52 * k for k in range(12)]
    for k, x in enumerate(XS): o = proto if k == 0 else K.copy(proto); o.matrix_world = T4((x, rng.uniform(-.02, .02), zs(x))) @ Ry(rad(3.5 * x)) @ Rx(rad(rng.uniform(-4, 4))) @ Matrix.Scale((1.0 if abs(x) < 2.5 else .92) * 1.45, 4)
    for k, x in enumerate(XS[1:-1]):
        for m in (1, -1):
            w = 1.52 - .035 * abs(k - 4.5) ** 1.2; z0 = zs(x) + .28; lean = -.10 - .035 * (k - 4); r = .080 - .004 * abs(k - 4.5); pts = [V((x, .20 * m, z0)), V((x + lean * .3, .78 * w * m / 1.02, z0 - .13)), V((x + lean, w * 1.04 * m, 1.75)), V((x + lean * 1.9, w * 1.03 * m, .85)), V((x + lean * 2.4, w * .95 * m, -.12))]; sd = k * 2 + (m > 0)
            if (k, m) in ((2, -1), (6, 1), (8, -1)): rib(pts[:3], r, sd, .035); (rib([pts[4], pts[3].lerp(pts[4], .55), pts[3].lerp(pts[4], .30) + V((.05, 0, 0))], r, sd + 40, .035) if k != 8 else None)
            else: rib(pts, r, sd, seg=8, n=3)
    a = [V((1.0, .55, .06)), V((1.5, .80, .13)), V((2.1, .78, .12)), V((2.6, .48, .04))]; rib(a, .062, 77, .03, up=(0, 0, 1))
    ob, rec = P.finish("SM_S32_RibCage", "a giant's ribs standing over its back's line, 6 m long; she walks through it along X", KIT, reach=1.2, extra_views=((0, 5, (0, 0, 1.3), 7.5, 35), (90, 6, (0, 0, 1.4), 9.5, 45)), fig=(3.35, 0, 0), foot=3.2)
    c = P.world(ob); clear(rec, c[(np.abs(c[:, 1]) < 1.1) & (np.abs(c[:, 0]) < 3.1)], c, KIT)


def clear(rec, mid, co, kit):
    """the way along X measured on the mesh: the lowest point over a lane 2.2 m wide, the narrowest gap up to 2.2 m high"""
    over = mid[mid[:, 2] > .5]; rec["clear_cm"] = {"height_over_a_lane_220_wide": round(float(over[:, 2].min()) * 100, 1), "width_up_to_220_high": round(200 * float(np.abs(co[(co[:, 2] > .35) & (co[:, 2] < 2.2) & (np.abs(co[:, 0]) < 3.1)][:, 1]).min()), 1)}; print("   clear", rec["clear_cm"]); again(rec, kit)


def again(rec, kit):
    f = os.path.join(P.ART, kit + ".json"); D = json.load(open(f, encoding="utf-8")); D["pieces"][rec["fbx"][:-4]] = rec; json.dump(D, open(f, "w", encoding="utf-8", newline="\n"), indent=1)


def spine():
    P.start(["S32_Bone"]); rng = random.Random(8); A, B = vertebra(1.0, 270, 1.0, 1.0, 1), vertebra(1.0, 230, .7, .8, 2); n = 18; R_ = 5.6; s = 0.0; done = 0; total = 8.0; sizes = [1.55 - 1.0 * (k / (n - 1)) ** 1.25 for k in range(n)]; f = total / sum(.345 * q for q in sizes)
    for k, q in enumerate(sizes):
        L = .345 * q * f; t = (s + L / 2 - total / 2) / R_; s += L; x, y = R_ * math.sin(t), R_ * (1 - math.cos(t)) - .75; lean = rad(16 + 22 * math.sin(k * .55)); off = (0, 0)
        if k == 11: off = (.02, .20); lean = rad(75)
        o = K.copy(A if q > .95 else B); o.matrix_world = T4((x + off[0], y + off[1], .150 * q - .055)) @ Rz(t + (rad(28) if k == 11 else rng.uniform(-.06, .06))) @ Rx(lean) @ Matrix.Scale(q, 4)
    for o in (A, B): bpy.data.objects.remove(o, do_unlink=True)
    P.finish("SM_S32_Spine", "a giant's backbone lying in a curve, 8 m, from its hips to its tail, one bone rolled out of line", KIT, foot=4.0, extra_views=((90, 30, (0, 0, .2), 9.5, 45),))


def limb_a(): P.start(["S32_Bone"]); o = limb("thigh", 1700, 2.1); place(o, T4((0, 0, .115)) @ Rz(.0) @ Rx(rad(-20)) @ Ry(rad(2.5))); P.finish("SM_S32_LimbBone_A", "a giant's thigh bone, 2.3 m, lying half sunk", KIT, reach=.5)


def limb_b(): P.start(["S32_Bone"]); o = limb("shin", 1700, 1.9, True, 7); place(o, T4((.0, 0, .56)) @ Ry(rad(-33)) @ Rx(rad(15))); rib([(.55, -.45, .02), (.25, -.62, .10), (-.15, -.60, .10), (-.5, -.42, .0)], .045, 3, .02, up=(0, 0, 1)); P.finish("SM_S32_LimbBone_B", "a shin bone standing out of the earth, snapped and hollow, a rib beside it", KIT, reach=.5, extra_views=((25, 35, (.55, 0, .95), 2.2, 45),))


def boneheap():
    P.start(["S32_Bone"]); rng = random.Random(10); wob = lambda t: 1.35 * (1 + .08 * math.sin(2 * t + 1) + .06 * math.sin(5 * t)); z = lambda x, y: max(-.012, .22 * smooth01(1 - math.hypot(x, y) / wob(math.atan2(y, x))) + .03 * noise.noise(V((x * 3, y * 3, 1))) * (math.hypot(x, y) < 1.15)); pile = [ground(wob, z, DIRTY, (0, .25, .5, .72, .88, 1.0), 24, under=.05)]
    def add(make, at, lean, sink=.05, tries=8): pile.extend(P.settle(make, pile, at, rng, tries, sink, lean))
    L = [limb("thigh", 420, 1.5, seed=3), limb("shin", 380, 1.25, seed=5), limb("shin", 420, 1.2, True, seed=6)]; v = vertebra(1.0, 200, .8, .8, 3)
    for k, (i, at) in enumerate(((0, (.55, -.45)), (1, (-.65, -.55)), (2, (.45, .70)), (1, (-.85, .50)), (0, (.05, -.85)), (2, (.90, .15)))): add(lambda: K.copy(L[i]), at, .35, .05)
    for k in range(7): a = k * .95; add(lambda: K.copy(v), (.85 * math.cos(a) + .3 * math.cos(a) * (k % 2), .85 * math.sin(a) + .3 * math.sin(a) * (k % 2)), .9, .04)
    for k in range(9): a = k * .72 + .3; h = .45 + .1 * (k % 3); add(lambda: rib([(-h, 0, 0), (-h * .4, .14, .0), (h * .3, .15, .0), (h, -.05, 0)], .036, k, .015, 6, 2, BONE if k % 3 else CRACK, (0, 0, 1)), (.75 * math.cos(a), .75 * math.sin(a)), .35, .035)
    add(lambda: put(tyrant(1500, 700, False), T4((.0, 0, -.42)) @ Matrix.Scale(.72, 4)), (-.05, .05), .22, .10)
    for o in L + [v]: bpy.data.objects.remove(o, do_unlink=True)
    P.finish("SM_S32_BoneHeap", "a heap of giants' bones on a low mound of earth", KIT, reach=.7)


def tarpit():
    rng = random.Random(12); wob = lambda t: 4.45 * (1 + .055 * math.sin(2 * t + .6) + .035 * math.sin(5 * t + 2) + .02 * math.sin(11 * t)); inner = lambda t: .80 + .030 * math.sin(3 * t + 1) + .022 * math.sin(8 * t) + .012 * math.sin(17 * t)
    P.start(["S32_Tar"]); Q = [0, .10, .22, .36, .52, .70, .86, 1.0]
    def h(x, y):
        t = math.atan2(y, x); q = math.hypot(x, y) / wob(t); i = inner(t); u = (q - i) / (1 - i); n = noise.noise(V((x * 1.3, y * 1.3, 0))) + .5 * noise.noise(V((x * 3.7, y * 3.7, 4))); up = .135 * smooth01(u / .22) * (1 - smooth01((u - .22) / .78) ** .8) * (1 + .5 * n) + .012 * n; return (up - .10 * (1 - smooth01(u / .13))) * (1 if u < .97 else 0) - .015 * (u > .97)
    seg = 84; R1 = lambda t: wob(t); bm = []
    # (its rings run from the inner shore to the outer edge: each its own share between the two lines)
    g = ground(lambda t: 1.0, lambda x, y: 0.0, "tar_crust", [.5 + .5 * q for q in Q], seg, under=.12)
    for v in g.data.vertices:
        t = math.atan2(v.co.y, v.co.x); u = (math.hypot(v.co.x, v.co.y) - .5) / .5; i = inner(t); r = wob(t) * (i + (1 - i) * u); low = v.co.z < -.05; x, y = r * math.cos(t), r * math.sin(t); v.co = V((x, y, -.14 if low else h(x, y)))
    tl = K.tile_m("tar_crust"); uv = g.data.uv_layers.active.data
    for lp in g.data.loops: p = g.data.vertices[lp.vertex_index].co; uv[lp.index].uv = (p.x / tl, p.y / tl)
    share = lambda c: (math.hypot(c.x, c.y) / wob(math.atan2(c.y, c.x)) - inner(math.atan2(c.y, c.x))) / (1 - inner(math.atan2(c.y, c.x))); retile(g, "tar_earth", lambda c, n: share(c) > .74 + .16 * noise.noise(c * 1.1)); retile(g, "tar", lambda c, n: share(c) < .05)
    for k in range(64):                                                        # (plates of the crust broken off along the shore and tipped over it)
        t = 2 * PI * k / 64 + rng.uniform(-.04, .04); u = rng.choice((-.10, .03, .10, .22, .34)); i = inner(t); r = wob(t) * (i + (1 - i) * u); x, y = r * math.cos(t), r * math.sin(t); s = rng.uniform(.13, .34) * (1.0 if u < .2 else .8); m = rng.randint(5, 7); a0 = rng.uniform(0, 6); base = max(h(x, y), .035) if u >= 0 else .045; P_ = [V((s * rng.uniform(.75, 1.15) * math.cos(a0 + 2 * PI * j / m), s * rng.uniform(.75, 1.15) * math.sin(a0 + 2 * PI * j / m), 0)) for j in range(m)]; th = rng.uniform(.022, .045); o = pane(P_, th, "tar_crust", dent=.012, step=.45, bow=lambda a, b: .0); place(o, T4((x, y, base + s * .16)) @ Rz(t) @ Ry(rng.uniform(-.10, .38)) @ Rx(rng.uniform(-.22, .22)))
    for k in range(3): t = (.7, 2.9, 4.6)[k]; r = wob(t) * (inner(t) + .02); M = T4((r * math.cos(t), r * math.sin(t), .0)) @ Rz(t + 1.2 + k); o = rib([(-.55, 0, -.10), (-.35, .03, .22), (.05, .0, .42), (.45, -.04, .30)], .046, k + 60, .02, 7, 2, "tar_bone", (0, 1, 0)); place(o, M); [setattr(m_, "material_index", 0) for m_ in o.data.polygons]; o.data.materials.clear(); o.data.materials.append(P.part_material("tar_bone"))
    P.finish("SM_S32_TarPit", "a tar pit's shore, 9 m across: a low cracked crust that lies on the ground, open in its middle for SM_S32_TarSurface", KIT, reach=.35, foot=4.75, fig=(0, 5.3, 0), views=((35, 22), (215, 34)), tar_line_cm=4.5, tar_radius_cm=[round(100 * min(wob(t) * inner(t) for t in [k * .05 for k in range(126)])), round(100 * max(wob(t) * inner(t) for t in [k * .05 for k in range(126)]))])
    # ---- the tar: one sheet whose edge lies under the crust
    P.start(["S32_TarSurface"]); domes = [(rng.uniform(-2.2, 2.2), rng.uniform(-2.2, 2.2), rng.uniform(.25, .6)) for _ in range(9)]; z = lambda x, y: .045 + .013 * noise.noise(V((x * .8, y * .8, 9))) * smooth01((3.6 - math.hypot(x, y)) / 1.0) + sum(.030 * math.exp(-((x - a) ** 2 + (y - b) ** 2) / (c * c * .5)) for a, b, c in domes)
    o = ground(lambda t: wob(t) * (inner(t) + (1 - inner(t)) * .085), z, "tar_surface", [0] + [k / 16 for k in range(1, 17)], 72, under=.06); uv = o.data.uv_layers.active.data; me = o.data
    for lp in me.loops: p = me.vertices[lp.vertex_index].co; uv[lp.index].uv = (p.x / 9 + .5, p.y / 9 + .5)
    P.finish("SM_S32_TarSurface", "the pit's tar: a flat glossy sheet of small triangles with slow bulges (a material can lift it), laid at the same place as SM_S32_TarPit", KIT, colour=True, reach=.2, dust=0.0, foot=3.9, fig=(0, 5.0, 0), views=((35, 22), (215, 34)))
    P.start(["S32_Tar"]); o = J._lathe([(.0, -.02), (.140, -.02), (.140, .003), (.128, .012), (.121, .040), (.104, .072), (.076, .100), (.040, .118), (0, .124)], (0, 0, 0), "tar", 22); uv = o.data.uv_layers.active.data; me = o.data
    for lp in me.loops: p = me.vertices[lp.vertex_index].co; uv[lp.index].uv = (p.x / 1.6, p.y / 1.6)
    P.finish("SM_S32_TarBubble", "a bubble of tar half out of it, 25 cm across", KIT, dust=0.0, fig=(0, .5, 0), views=((35, 22), (215, 34)))


def log(L, r0, r1, seed, seg=22, step_=.42, at=(0, 0, 0), M=None, jag=(.012, .012), bent=.0, cap="pet_cut", rough=.13):
    """a length of stone trunk along X from x = 0: bark, a cut face at each end"""
    n = max(3, int(L / step_) + 1); rg = random.Random(seed); pts = [V((L * k / (n - 1), bent * math.sin(PI * k / (n - 1)), 0)) for k in range(n)]; R_ = [r0 + (r1 - r0) * k / (n - 1) for k in range(n)]; o = sweep(pts, R_, "pet_bark", seg, 1, rough=rough, cap=cap, jag=0, seed=seed, scale=.33, dish=.0)
    for v in o.data.vertices:                                                 # (ridges along it; its broken ends uneven)
        a = math.atan2(v.co.y, v.co.z); f = 1 + .030 * math.sin(a * 9 + seed + v.co.x * .6) + .020 * math.sin(a * 17 + v.co.x); v.co.y *= f; v.co.z *= f
        e = jag[0] if v.co.x < .01 else jag[1] if v.co.x > L - .01 else 0
        if e: v.co.x += e * 2.2 * noise.noise(V((v.co.y * 6, v.co.z * 6, seed))) + e * 1.2 * noise.noise(V((v.co.y * 19, v.co.z * 19, seed)))
    return place(o, (M if M is not None else T4(at)))


def petrified():
    P.start(["S32_Petrified"]); rng = random.Random(14); x = -3.0; r = .47                   # (a fallen trunk breaks across as stone does: drums with a gap between them)
    for k, L in enumerate((1.55, .85, 1.30, .62, 1.42)):
        r1 = r - L * .026; g = (.035, .10, .05, .08, 0)[k]; log(L, r, r1, 20 + k, M=T4((x, rng.uniform(-.05, .05) + .02 * k, r * .80 - .03 * k)) @ Rz(rad(rng.uniform(-3, 3))) @ Ry(rad(rng.uniform(-1, 1.6))) @ Rx(rad(12 * k))); x += L + g; r = r1
    for k in range(13): t = rng.uniform(-2.9, 2.9); m = rng.choice((1, -1)); q = rng.uniform(.05, .13); chunk(q, "pet_stone", (t, m * rng.uniform(.50, .85), q * .25), k, .7)
    P.finish("SM_S32_PetrifiedLog_A", "a petrified trunk, 6 m, broken into drums of agate", KIT, reach=.6, extra_views=((8, 12, (2.9, 0, .4), 2.6, 45),))
    P.start(["S32_Petrified"]); log(1.75, .56, .53, 31, M=T4((-1.50, 0, .44)) @ Rx(.6), jag=(.03, .02)); log(.80, .52, .49, 33, M=T4((.52, .16, .40)) @ Rz(rad(24)) @ Ry(rad(-5)) @ Rx(2.0), jag=(.02, .05))
    # (a drum split along its grain: a half lying open)
    o = log(.7, .46, .44, 35, M=Matrix.Identity(4), jag=(.02, .03), seg=24); bm = bmesh.new(); bm.from_mesh(o.data); r_ = bmesh.ops.bisect_plane(bm, geom=list(bm.verts) + list(bm.edges) + list(bm.faces), plane_co=(0, 0, .06), plane_no=(0, .12, 1), clear_outer=True); ed = [e for e in bm.edges if e.is_boundary]; f = bmesh.ops.edgeloop_fill(bm, edges=ed)["faces"]; bm.to_mesh(o.data); bm.free(); o.data.materials.append(P.part_material("pet_stone")); uv = o.data.uv_layers.active.data
    for p in o.data.polygons:
        if p.normal.z > .9 and abs(p.center.z - .06 + p.center.y * .12) < .03:
            p.material_index = 2
            for li in p.loop_indices: c = o.data.vertices[o.data.loops[li].vertex_index].co; uv[li].uv = (c.y, c.x)
    place(o, T4((.35, -.88, .30)) @ Rz(rad(-38)) @ Rx(rad(-14)))
    for k in range(18): t = rng.uniform(-1.5, 1.7); m = rng.choice((1, -1)); q = rng.uniform(.05, .17); chunk(q, "pet_stone" if k % 3 else "pet_bark", (t, m * rng.uniform(.45, .95), q * .25), 40 + k, .7)
    P.finish("SM_S32_PetrifiedLog_B", "a petrified trunk, 3 m, broken: agate-coloured rings in its cut ends, a drum split along its grain", KIT, reach=.6, extra_views=((20, 14, (1.0, 0, .4), 3.0, 45), (182, 12, (-1.2, 0, .4), 2.6, 45)))
    P.start(["S32_Petrified"])
    for k, (x, y, H, r, lean) in enumerate(((-.55, .15, 2.05, .46, 5), (.75, .45, 1.15, .36, -7), (.30, -.80, .62, .52, 3))):
        o = log(H, r * 1.0, r * .84, 50 + k, seg=20, step_=.22, M=Matrix.Identity(4), jag=(0, .10 if k < 2 else .03), rough=.16)
        for v in o.data.vertices:                                             # (its roots spread at the foot)
            u = max(0.0, 1 - v.co.x / .42); a = math.atan2(v.co.y, v.co.z); f = 1 + u * u * (.42 + .38 * max(0, math.sin(a * 5 + k)) ** 2); v.co.y *= f; v.co.z *= f
        place(o, T4((x, y, -.07)) @ Rz(k) @ Rx(rad(lean)) @ Ry(rad(-90)))
    for k in range(20): a = rng.uniform(0, 6.28); d = rng.uniform(.7, 1.6); q = rng.uniform(.05, .16); chunk(q, "pet_stone" if k % 3 else "pet_bark", (d * math.cos(a), d * math.sin(a), q * .25), 70 + k, .7)
    P.finish("SM_S32_PetrifiedStand", "three petrified stumps where they grew, broken off at 2 m, 1.1 m and 0.6 m", KIT, reach=.7, extra_views=((30, 48, (0, 0, .9), 3.4, 45),))


MADE = [(("SM_S32_Nest",), nest), (("SM_S32_Egg_A",), lambda: egg("SM_S32_Egg_A", "egg_a", .38, .135, 78, "a buff egg speckled with brown, 38 cm, lying")), (("SM_S32_Egg_B",), lambda: egg("SM_S32_Egg_B", "egg_b", .31, .125, 28, "a grey-green egg with dark blotches, 31 cm, standing aslant")), (("SM_S32_EggShell",), eggshell), (("SM_S32_Skull_Tyrant",), skull_tyrant), (("SM_S32_Skull_Horned",), skull_horned),
        (("SM_S32_RibCage",), ribcage), (("SM_S32_Spine",), spine), (("SM_S32_LimbBone_A",), limb_a), (("SM_S32_LimbBone_B",), limb_b), (("SM_S32_BoneHeap",), boneheap), (("SM_S32_TarPit", "SM_S32_TarSurface", "SM_S32_TarBubble"), tarpit), (("SM_S32_PetrifiedLog_A", "SM_S32_PetrifiedLog_B", "SM_S32_PetrifiedStand"), petrified)]
if __name__ == "__main__":
    for names, make in MADE:
        if any(K.want(n) or K.want(n[7:]) for n in names): make()
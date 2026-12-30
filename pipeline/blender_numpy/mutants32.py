"""The wasteland's mutants and its dog (the list of 2026-12-25, docs/improvements32_plan.md, PR 10), sculpted, painted, rigged and animated by
script on foekit32.py (the field, the mesh, the painting) and rig31.py (bones, poses, keys).

    Brute     3 m at its hump: a small head slung before a mountain of a back, its right arm grown huge and fused to a slab of concrete and its bars,
              scrap plates strapped on, torn trousers
    Crawler   2.2 m long, 1.1 m high: a starved trunk on six arms, elbows over its back, its head slung under
    Bloater   2.1 m: a swollen belly and throat with glowing sacs, short legs in rags; it spits
    Dog       90 cm at the withers: mangy, its ribs showing, a ridge of bone down its back

    blender -b -P mutants32.py -- <kits dir> <tex dir> [--only Brute,Crawler,Bloater,Dog] [--render <dir>] [--clay] [--size 2048] [--nobake] [--noviews] [--noclips] [--dry] [--clips Walk,Run] [--draft]
    ... --lineup --render <dir>          the written FBX files side by side

<kits dir>  claude_ue5/SourceArt/list32/kits/foes : SK_Mutant_<Name>.fbx (cm, the armature "Armature", first bone root; one slot M_Mutant_<Name>)
<tex dir>   claude_ue5/SourceArt/list32/tex/foes  : T_Mutant_<Name>_D / _N (OpenGL's green) / _ORM (/ _E where it glows) .png; the painted tiles it
            reads are <tex dir>/src/maps (tex31_paint.py paint and maps on SourceArt/list32/foes_textures32.json)
Measures into SourceArt/list32/mutants32.json; a clip past a limit (LIMITS) stops the run before anything is written.
Clips, 30 a second: Idle, Walk, Run (in place), Attack1, Attack2 (the Bloater's the spit), Roar, Hit, Death. The front +X, UE = Blender (x, -y, z)."""
import json, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np
from mathutils import Matrix, Vector
import foekit32 as F
import rig31 as R31
from foekit32 import V, F32, Field, Part, sstep, mix, noise, fbm, cells, unit, tone, lum, hexc

ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []


def opt(n, d=None): return ARGS[ARGS.index(n) + 1] if n in ARGS else d


ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list32"))
KITS = os.path.abspath(ARGS[0]) if ARGS and not ARGS[0].startswith("-") else os.path.join(ROOT, "kits", "foes")
TEX = os.path.abspath(ARGS[1]) if len(ARGS) > 1 and not ARGS[1].startswith("-") else os.path.join(ROOT, "tex", "foes")
ONLY = opt("--only", "Brute,Crawler,Bloater,Dog").split(","); RENDER = opt("--render"); SIZE = int(opt("--size", "2048")); CLAY = "--clay" in ARGS; DRAFT = "--draft" in ARGS; NOBAKE = "--nobake" in ARGS; NOCLIPS = "--noclips" in ARGS; NOVIEWS = "--noviews" in ARGS
PRE = "Mutant_"          # (what its files, its material and its rig are named by; bunkerfoes34.py builds on this file with another)
PI = math.pi; SIDES = (("l", 1), ("r", -1)); rad = math.radians
TILES = F.Tiles(os.path.join(TEX, "src", "maps")); TILES.stand_in = DRAFT


class Foe:
    """one design: its field, its bones, its parts beside the body, its skin's painter, its clips"""
    def __init__(s, name): s.name = name; s.f = Field(); s.rig = R31.Rig(PRE + name); s.rig.moving = {"pelvis"}; s.parts = []; s.veins = F.Lines(); s.scars = F.Lines(); s.j = {}

    def bones(s, table):
        for n, p, at in table: s.rig.bone(n, p, at)
    def h(s, n): return s.rig.head[n]
    def add(s, ob, kind, hold, sharp=None, **info): p = Part(ob, kind, hold, sharp=sharp, info=info); s.parts.append(p); return p

    def scaled(s, k):
        """the whole design made larger, before any part is cut from it"""
        for q in s.f.p:
            for a in ("c", "r", "a", "b", "ra", "rb", "R", "h", "rd"):
                if a in q: q[a] = q[a] * k
        for n in s.rig.head: s.rig.head[n] = s.rig.head[n] * k
        s.f.n_ = -1


def bend(p, d, u): return V(p) + V(d) * u


# ================================================================================================ the brute
def brute():
    d = Foe("Brute"); f = d.f
    for y in (1, -1):
        s = "l" if y > 0 else "r"
        # ---- the legs: short and thick, the feet broad
        hip, knee, ank = V((-0.12, 0.25 * y, 1.14)), V((0.09, 0.37 * y, 0.62)), V((-0.08, 0.41 * y, 0.15)); d.j[s] = (hip, knee, ank)
        f.cap(hip, knee, 0.245, 0.170, f"thigh_{s}", 0.08); f.ell(hip.lerp(knee, 0.5) + V((0.07, 0.03 * y, 0)), (0.13, 0.13, 0.27), f"thigh_{s}", 0.06, axis=knee - hip); f.ell((-0.27, 0.18 * y, 1.17), (0.19, 0.185, 0.21), "pelvis", 0.08)
        f.ell(knee + V((0.045, 0, 0.01)), (0.085, 0.09, 0.095), f"shin_{s}", 0.05); f.cap(knee, ank, 0.138, 0.098, f"shin_{s}", 0.06); f.ell(knee.lerp(ank, 0.38) + V((-0.075, 0.01 * y, 0)), (0.115, 0.135, 0.20), f"shin_{s}", 0.05, axis=knee - ank)
        f.cap(ank, ank + V((0, 0, -0.03)), 0.102, 0.105, f"foot_{s}", 0.04); f.cap((-0.14, ank.y, 0.075), (0.16, ank.y + 0.02 * y, 0.075), 0.075, 0.075, f"foot_{s}", 0.05); f.ell((0.11, ank.y + 0.02 * y, 0.085), (0.15, 0.125, 0.075), f"foot_{s}", 0.05)
        for i, (dx, dy, r) in enumerate(((0.265, -0.085, 0.052), (0.275, -0.015, 0.043), (0.255, 0.050, 0.040), (0.215, 0.105, 0.036))):
            p = V((dx, ank.y + (0.02 + dy) * y, r + 0.004)); f.cap(p - V((0.10, 0, -0.012)), p, r * 0.95, r, f"foot_{s}", 0.018, fine=0.3); f.ell(p + V((0.015, 0, 0.012)), r * 1.02, f"foot_{s}", 0.015)
        # ---- the trunk's sides
        f.cap((-0.10, 0.47 * y, 2.22), (-0.06, 0.32 * y, 1.58), 0.150, 0.085, "spine_02", 0.10); f.ell((0.265, 0.27 * y, 2.17), (0.125, 0.30, 0.20), "spine_03", 0.10, rot=(14 * y, 26, 0)); f.cap((0.14, 0.12 * y, 2.70), (0.10, 0.52 * y, 2.55), 0.165, 0.140, "spine_03", 0.09)
        f.ell((-0.31, 0.29 * y, 2.38), (0.14, 0.22, 0.23), "spine_03", 0.05, rot=(0, -20, 25 * y)); f.cap((-0.33, 0.16 * y, 2.10), (-0.27, 0.11 * y, 1.45), 0.085, 0.075, "spine_02", 0.05); f.ell((-0.24, 0.36 * y, 2.02), (0.13, 0.17, 0.30), "spine_02", 0.05, rot=(-12 * y, 0, 0)); f.cap((0.18, 0.40 * y, 1.98), (0.22, 0.34 * y, 1.62), 0.10, 0.09, "spine_02", 0.07)
        for i in range(4): f.cap((0.22, 0.46 * y - 0.02 * i * y, 2.02 - 0.10 * i), (0.36, (0.30 - 0.015 * i) * y, 1.94 - 0.10 * i), 0.045, 0.035, "spine_02", 0.035)
    f.ell((-0.10, 0, 1.24), (0.28, 0.35, 0.23), "pelvis", 0.10); f.ell((0.10, 0, 1.48), (0.335, 0.385, 0.32), "spine_01", 0.12); f.ell((0.18, 0, 1.40), (0.32, 0.33, 0.25), "spine_01", 0.08); f.ell((0.05, 0, 1.98), (0.385, 0.50, 0.42), "spine_02", 0.12); f.ell((-0.10, 0, 2.38), (0.40, 0.56, 0.35), "spine_03", 0.12, rot=(0, 18, 0))
    for i in range(11):
        t = i / 10; p = f.snap((-1.2 - 0.25 * t, 0, 1.40 + 1.55 * t), (1, 0, -0.42 * t)); f.ell(p + np.array([0.012, 0.010 * (-1) ** i, 0]), (0.048, 0.036, 0.046), "spine_01" if t < 0.25 else "spine_02" if t < 0.55 else "spine_03", 0.035)
    # ---- growths on the great arm's side of its back
    for c, r in (((-0.62, -0.42, 2.85), 0.18), ((-0.80, -0.20, 2.50), 0.12), ((-0.30, -0.62, 3.10), 0.14), ((-0.80, -0.52, 2.36), 0.12), ((-0.12, -0.36, 3.15), 0.12), ((-0.55, -0.66, 2.62), 0.10)): p = f.snap(c, V((-0.05, -0.25, 2.35)) - V(c)); f.ell(V(p) + (V((-0.05, -0.25, 2.35)) - V(c)).normalized() * r * 0.42, r, "spine_03", 0.045, mat="growth")
    # ---- the neck, the head low before the hump
    f.cap((0.16, 0, 2.42), (0.52, 0, 2.43), 0.205, 0.150, "neck", 0.10)
    for y in (1, -1): f.cap((0.18, 0.18 * y, 2.58), (0.56, 0.075 * y, 2.53), 0.095, 0.060, "neck", 0.06); f.cap((0.32, 0.17 * y, 2.30), (0.60, 0.085 * y, 2.40), 0.075, 0.045, "neck", 0.05)
    H = V((0.655, 0, 2.44)); hd = lambda x, y, z: H + V((x, y, z)); f.ell(H + V((-0.01, 0, 0.02)), (0.160, 0.128, 0.140), "head", 0.05); f.ell(hd(0.07, 0, 0.0), (0.105, 0.110, 0.105), "head", 0.04, fine=0.7)
    for y in (1, -1):
        f.cap(hd(0.155, 0.020 * y, 0.052), hd(0.105, 0.105 * y, 0.066), 0.032, 0.026, "head", 0.022, fine=0.9); f.ell(hd(0.120, 0.082 * y, -0.022), (0.045, 0.036, 0.030), "head", 0.025, fine=0.8); f.ell(hd(-0.02, 0.128 * y, 0.0), (0.030, 0.018, 0.040), "head", 0.015, rot=(0, 20, 0))
        f.cap(hd(-0.02, 0.098 * y, -0.075), hd(0.115, 0.062 * y, -0.150), 0.050, 0.044, "jaw", 0.04, fine=0.6); f.cap(hd(-0.02, 0.115 * y, 0.03), hd(0.02, 0.100 * y, -0.08), 0.035, 0.045, "jaw", 0.04)
    f.ell(hd(0.120, 0, -0.048), (0.066, 0.075, 0.038), "head", 0.03, fine=0.9); f.cap(hd(0.150, 0, 0.035), hd(0.182, 0, -0.012), 0.020, 0.028, "head", 0.02, fine=0.9)
    f.ell(hd(0.140, 0, -0.152), (0.058, 0.075, 0.044), "jaw", 0.03, fine=0.8); f.ell(hd(0.165, 0, -0.168), (0.040, 0.046, 0.036), "jaw", 0.025, fine=0.7)
    for y in (1, -1): f.ell(hd(0.160, 0.056 * y, 0.022), (0.036, 0.034, 0.024), "head", 0.014, mat="socket", op="cut", fine=1.0); f.ell(hd(0.205, 0.013 * y, -0.026), (0.016, 0.008, 0.010), "head", 0.006, mat="mouth", op="cut")
    f.ell(hd(0.150, 0, -0.092), (0.085, 0.074, 0.0165), "head", 0.010, mat="mouth", op="cut", fine=1.0)
    for y in (1, -1): f.ell(hd(0.150, 0.057 * y, 0.044), (0.030, 0.040, 0.0135), "head", 0.008, rot=(16 * y, 12, 0), fine=1.0); f.ell(hd(0.147, 0.058 * y, 0.000), (0.026, 0.036, 0.0095), "head", 0.008, rot=(-4 * y, -8, 0), fine=1.0)          # (the lids: heavy, down toward the nose)
    # ---- the left arm: heavy, a hand of four
    S, E, W = V((0.06, 0.66, 2.36)), V((0.00, 1.00, 1.74)), V((0.27, 1.12, 1.23)); d.j["arm_l"] = (S, E, W)
    f.ell(S + V((0.02, 0.05, 0.0)), (0.215, 0.20, 0.245), "upperarm_l", 0.08, rot=(-25, 0, 0)); f.cap(S, E, 0.155, 0.115, "upperarm_l", 0.08); f.ell(S.lerp(E, 0.55) + V((0.085, 0, 0)), (0.095, 0.10, 0.20), "upperarm_l", 0.045, axis=E - S); f.ell(S.lerp(E, 0.5) + V((-0.085, 0.03, 0)), (0.10, 0.11, 0.22), "upperarm_l", 0.045, axis=E - S); f.ell(E + V((-0.05, 0.01, 0)), (0.075, 0.085, 0.09), "forearm_l", 0.05)
    f.cap(E, W, 0.125, 0.078, "forearm_l", 0.06); f.ell(E.lerp(W, 0.30) + V((0.03, 0.055, 0.02)), (0.085, 0.085, 0.20), "forearm_l", 0.04, axis=W - E); f.ell(E.lerp(W, 0.30) + V((0.0, -0.05, -0.03)), (0.08, 0.075, 0.18), "forearm_l", 0.04, axis=W - E)
    hand(d, "l", W, V((0.10, 0.02, -0.20)), V((-0.55, 0.85, -0.2)), 1.45, 4, "hand_l", thumb=V((0.5, -0.8, -0.2)))
    # ---- the right arm: swollen, knotted, its fist grown over a slab
    S, E, W = V((0.04, -0.74, 2.38)), V((-0.04, -1.16, 1.68)), V((0.26, -1.30, 1.06)); d.j["arm_r"] = (S, E, W); d.slab = V((0.33, -1.32, 0.66))
    f.ell(S + V((0.02, -0.07, 0.02)), (0.31, 0.29, 0.34), "upperarm_r", 0.10, rot=(25, 0, 0)); f.cap(S, E, 0.235, 0.205, "upperarm_r", 0.10); f.ell(S.lerp(E, 0.55) + V((0.13, 0, 0)), (0.14, 0.15, 0.27), "upperarm_r", 0.05, axis=E - S); f.ell(S.lerp(E, 0.55) + V((-0.12, -0.05, 0)), (0.15, 0.16, 0.28), "upperarm_r", 0.05, axis=E - S)
    f.cap(E, W, 0.215, 0.200, "forearm_r", 0.10); f.ell(E.lerp(W, 0.35) + V((0.06, -0.09, 0.03)), (0.15, 0.15, 0.27), "forearm_r", 0.05, axis=W - E); f.ell(E.lerp(W, 0.45) + V((-0.03, 0.08, -0.04)), (0.14, 0.13, 0.26), "forearm_r", 0.05, axis=W - E); f.ell(E + V((-0.10, 0, 0.02)), (0.13, 0.15, 0.14), "forearm_r", 0.06)
    f.ell(W + V((0.05, -0.02, -0.10)), (0.235, 0.215, 0.20), "hand_r", 0.09, mat="raw")
    for c, r, b in (((0.10, -1.02, 2.30), 0.13, "upperarm_r"), ((-0.17, -1.12, 1.98), 0.11, "upperarm_r"), ((0.16, -1.42, 1.62), 0.10, "forearm_r"), ((-0.10, -1.34, 1.46), 0.12, "forearm_r"), ((0.33, -1.16, 1.36), 0.09, "forearm_r"), ((0.05, -1.05, 1.42), 0.08, "forearm_r")): p = V(c); a = V(d.j["arm_r"][0 if b[0] == "u" else 1]); e_ = V(d.j["arm_r"][1 if b[0] == "u" else 2]); t = max(0, min(1, (p - a).dot(e_ - a) / (e_ - a).length_squared)); o = a.lerp(e_, t); w = (p - o).normalized(); q = V(f.snap(np.array(o + w * 0.9, F32), -w)); f.ell(q - w * r * 0.45, r, b, 0.045, mat="growth")
    # (flesh run down over the slab like roots)
    C = d.slab
    for pts, r in ((((0.42, -1.20, 0.98), (0.62, -1.20, 0.93), (0.685, -1.22, 0.78), (0.67, -1.26, 0.60)), 0.055), (((0.40, -1.34, 1.00), (0.63, -1.38, 0.96), (0.695, -1.40, 0.82), (0.69, -1.42, 0.72)), 0.045), (((0.30, -1.48, 1.02), (0.36, -1.60, 0.93), (0.38, -1.635, 0.76), (0.42, -1.625, 0.55)), 0.055), (((0.18, -1.44, 1.00), (0.10, -1.60, 0.90), (0.12, -1.625, 0.72)), 0.045),
                   (((0.28, -1.12, 0.98), (0.30, -1.02, 0.90), (0.34, -1.005, 0.74), (0.30, -1.01, 0.60)), 0.05), (((0.12, -1.24, 1.00), (-0.01, -1.24, 0.90), (-0.02, -1.28, 0.70)), 0.05)):
        pts = F.curve(pts, 3); f.chain(pts, [r * (1 - 0.55 * i / (len(pts) - 1)) for i in range(len(pts))], "hand_r", k=0.03, mat="raw")
    d.bones([("root", None, (0, 0, 0)), ("pelvis", "root", (-0.10, 0, 1.22)), ("spine_01", "pelvis", (-0.06, 0, 1.42)), ("spine_02", "spine_01", (-0.04, 0, 1.74)), ("spine_03", "spine_02", (-0.02, 0, 2.10)), ("neck", "spine_03", (0.22, 0, 2.44)), ("head", "neck", (0.54, 0, 2.44)), ("jaw", "head", (0.64, 0, 2.40))]
            + [(f"{n}_{s}", p if p == "spine_03" else f"{p}_{s}", d.j["arm_" + s][i]) for s, _ in SIDES for i, (n, p) in enumerate((("upperarm", "spine_03"), ("forearm", "upperarm"), ("hand", "forearm")))]
            + [(f"{n}_{s}", p if p == "pelvis" else f"{p}_{s}", d.j[s][i]) for s, _ in SIDES for i, (n, p) in enumerate((("thigh", "pelvis"), ("shin", "thigh"), ("foot", "shin")))])
    finger_bones(d, "l", "hand_l"); d.scaled(1.045); d.head_at = H * 1.045; return d


def hand(d, s, W, down, back, size, n, bone, thumb, spread=0.052, curl=(18, 38, 42), r=0.0245, claws=False, lens=(0.075, 0.055, 0.045)):
    """a hand at the wrist W: `down` its way to the knuckles, `back` the way its back faces; fingers side by side across both, curled to the palm"""
    f = d.f; dn = down.normalized(); bk = (back - dn * back.dot(dn)).normalized(); ac = dn.cross(bk).normalized(); k = size; L = down.length; pc = W + down * 0.55
    M = Matrix((ac, bk, dn)).transposed(); q = np.array(M, F32); e = f.ell(pc, (0.058 * k, 0.030 * k, L * 0.60), bone, 0.03 * k); e["M"] = q; f.cap(W, W + down * 0.4, 0.042 * k, 0.040 * k, bone, 0.03 * k); tips = []
    for i in range(n):
        o = (i - (n - 1) / 2) * spread * k * 0.62; p = W + down * (1.0 - 0.05 * abs(i - (n - 1) / 2)) + ac * o; way = (dn + ac * (i - (n - 1) / 2) * 0.10).normalized(); c = 0.0; ch = [p - way * 0.05 * k]; f.ell(p + bk * 0.006 * k, r * k * 1.12, bone, 0.012 * k); ch = [p]
        for j, a in enumerate(curl): c += rad(a); w = way * math.cos(c) - bk * math.sin(c); ch.append(ch[-1] + w * lens[j] * k * (1.0 if 0 < i < n - 1 or n < 4 else 0.86))
        rr = [r * k * x for x in (1.0, 0.92, 0.84, 0.70)]; f.chain(ch, rr, f"fingers_{s}", k=0.008 * k, fine=0.35); [f.ell(x, y * 1.10, f"fingers_{s}", 0.008 * k) for x, y in zip(ch[1:3], rr[1:3])]; tips.append((ch[-1], (ch[-1] - ch[-2]).normalized(), rr[-1]))
    t = thumb.normalized(); a = W + down * 0.35 + t * 0.035 * k; b = a + (t * 0.6 + dn * 0.8).normalized() * 0.075 * k; c = b + (t * 0.05 + dn * 1.0 - bk * 0.35).normalized() * 0.060 * k; f.chain([a, b, c], [0.030 * k, 0.026 * k, 0.020 * k], bone, k=0.014 * k, fine=0.3); tips.append((c, (c - b).normalized(), 0.020 * k)); d.j["tips_" + s] = tips; d.j["knuckle_" + s] = W + down


def finger_bones(d, s, parent): d.rig.bone(f"fingers_{s}", parent, d.j["knuckle_" + s])


# ================================================================================================ the crawler
ARMS6 = (("f", 0.50, 0.24, 0.86, (0.55, 0.60, 1.03), (0.80, 0.66, 0.115)), ("m", 0.02, 0.20, 0.82, (0.00, 0.63, 1.03), (0.06, 0.86, 0.115)), ("b", -0.60, 0.17, 0.78, (-0.72, 0.56, 1.00), (-0.88, 0.66, 0.115)))


def crawler():
    d = Foe("Crawler"); f = d.f
    # ---- the trunk: a long cage of ribs over nothing
    f.ell((0.28, 0, 0.82), (0.40, 0.190, 0.190), "spine_03", 0.08); f.ell((-0.02, 0, 0.80), (0.34, 0.165, 0.165), "spine_02", 0.10); f.ell((-0.34, 0, 0.785), (0.26, 0.110, 0.115), "spine_01", 0.10); f.ell((-0.66, 0, 0.78), (0.20, 0.155, 0.120), "pelvis", 0.08); f.cap((-0.80, 0, 0.77), (-0.90, 0, 0.72), 0.06, 0.035, "pelvis", 0.06)
    spine = F.curve([(0.62, 0, 0.955), (0.38, 0, 1.020), (0.05, 0, 0.985), (-0.32, 0, 0.900), (-0.66, 0, 0.905), (-0.90, 0, 0.775)], 6); d.spine = spine
    bone_at = lambda x: "spine_03" if x > 0.18 else "spine_02" if x > -0.18 else "spine_01" if x > -0.52 else "pelvis"
    f.chain(spine, [0.036] * len(spine), [bone_at(p[0]) for p in spine], k=0.05)
    for i, p in enumerate(spine[::2]): f.ell(V(p) + V((0, 0, 0.018)), (0.026, 0.019, 0.042), bone_at(p[0]), 0.018, rot=(0, -25, 0))
    for y in (1, -1):
        for i in range(10):
            x = 0.50 - 0.092 * i; w = 0.205 * math.sin(PI * (0.30 + 0.055 * i)) * (1 - 0.018 * i); z0 = 0.985 - 0.007 * i; b = bone_at(x); low = 0.655 + 0.012 * i if i < 7 else 0.70 + 0.02 * (i - 7); f.chain(F.curve([(x, 0.03 * y, z0), (x - 0.02, w * 0.72 * y, z0 - 0.045), (x - 0.015, w * 1.03 * y, 0.83), (x + 0.03, w * 0.85 * y, 0.72), (x + 0.075, w * (0.35 if i < 7 else 0.62) * y, low)], 3), [0.0145] * 13, b, k=0.016)
        f.ell((-0.60, 0.115 * y, 0.83), (0.12, 0.05, 0.075), "pelvis", 0.04, rot=(20 * y, -15, 0)); f.ell((-0.66, 0.10 * y, 0.72), (0.12, 0.075, 0.07), "pelvis", 0.05)
        for nme, x, sy, sz, el, wr in ARMS6:
            s = nme + ("_l" if y > 0 else "_r"); S, E, W = V((x, sy * y, sz)), V((el[0], el[1] * y, el[2])), V((wr[0], wr[1] * y, wr[2])); d.j[s] = (S, E, W); big = {"f": 1.12, "m": 1.0, "b": 1.05}[nme]; body = {"f": "spine_03", "m": "spine_02", "b": "pelvis"}[nme]
            f.ell(S + V((-0.03, -0.07 * y, 0.07)), (0.115, 0.075, 0.055), body, 0.04, rot=(-30 * y, 0, 0)); f.ell(S + V((0, 0.02 * y, 0.0)), (0.075, 0.072, 0.070), "upperarm_" + s, 0.05); f.cap(S, E, 0.050 * big, 0.034 * big, "upperarm_" + s, 0.04); f.ell(S.lerp(E, 0.45) + V((0.022, 0, 0.012)), (0.040 * big, 0.040 * big, 0.125), "upperarm_" + s, 0.022, axis=E - S); f.ell(S.lerp(E, 0.42) + V((-0.024, 0, -0.02)), (0.040 * big, 0.038 * big, 0.115), "upperarm_" + s, 0.022, axis=E - S)
            f.ell(E, (0.043, 0.041, 0.045), "forearm_" + s, 0.02); f.ell(E + V((-0.02, 0.024 * y, 0.020)), 0.024, "forearm_" + s, 0.018); f.cap(E, W, 0.034 * big, 0.024, "forearm_" + s, 0.03); a = (W - E).normalized(); q = a.cross(V((0, 0, 1))).normalized()
            for k, o in ((0.024, 0.0), (-0.024, 0.03)): f.ell(E.lerp(W, 0.24 + o) + q * k, (0.030 * big, 0.030 * big, 0.155), "forearm_" + s, 0.018, axis=W - E)
            for k in (0.012, -0.012): f.cap(E.lerp(W, 0.45) + q * k, W + q * k * 0.8, 0.014, 0.012, "forearm_" + s, 0.012)
            # ---- the hand flat on the ground, five long fingers spread
            fw = V({"f": (1, 0.10 * y, 0), "m": (0.72, 0.66 * y, 0), "b": (-0.55, 0.80 * y, 0)}[nme]).normalized(); sd = V((-fw.y, fw.x, 0)); hb = "hand_" + s; f.cap(W, W + fw * 0.03 + V((0, 0, -0.055)), 0.026, 0.030, hb, 0.025); pm = W + fw * 0.085 + V((0, 0, -0.072)); e = f.ell(pm, (0.068, 0.048, 0.022), hb, 0.025); e["M"] = np.array(Matrix((fw, sd, V((0, 0, 1)))).transposed(), F32); tips = []
            for i, a in enumerate((-58, -19, -2, 15, 33)):
                w = fw * math.cos(rad(a)) + sd * math.sin(rad(a)) * (1 if y > 0 else 1); L = (0.12, 0.175, 0.195, 0.18, 0.145)[i]; p = pm + w * 0.050 + V((0, 0, 0.004)); m1 = p + w * L * 0.42 + V((0, 0, 0.032)); m2 = p + w * L * 0.78 + V((0, 0, 0.006)); m3 = p + w * L + V((0, 0, -0.026)); f.chain([p, m1, m2, m3], [0.0155, 0.0135, 0.0125, 0.009], hb, k=0.010, fine=0.35); f.ell(m1, 0.0165, hb, 0.008); f.ell(m2, 0.0145, hb, 0.007); f.ell(p, 0.019, hb, 0.010); tips.append((m3, (m3 - m2).normalized(), 0.009))
            d.j["tips_" + s] = tips; d.j["palm_" + s] = pm
    # ---- the neck folds down, the head hangs under it
    f.cap((0.58, 0, 0.92), (0.80, 0, 0.80), 0.105, 0.070, "neck", 0.07); f.cap((0.80, 0, 0.80), (0.875, 0, 0.665), 0.068, 0.062, "neck", 0.05); f.chain([(0.40, 0, 0.68), (0.62, 0, 0.74), (0.80, 0, 0.66)], [0.05, 0.045, 0.035], "neck", k=0.05)
    for y in (1, -1): f.chain([(0.56, 0.10 * y, 0.90), (0.78, 0.068 * y, 0.78), (0.86, 0.055 * y, 0.64)], [0.030, 0.022, 0.018], "neck", k=0.02)
    H = V((0.915, 0, 0.590)); hd = lambda x, y, z: H + V((x, y, z)); d.H = H
    f.ell(hd(-0.005, 0, 0.012), (0.122, 0.092, 0.095), "head", 0.03); f.ell(hd(0.075, 0, -0.022), (0.062, 0.070, 0.082), "head", 0.03, fine=0.8); f.ell(hd(0.105, 0, -0.070), (0.050, 0.052, 0.036), "head", 0.025, fine=0.9)
    for y in (1, -1):
        f.cap(hd(0.112, 0.012 * y, 0.028), hd(0.070, 0.075 * y, 0.036), 0.017, 0.014, "head", 0.014, fine=0.9); f.cap(hd(0.108, 0.050 * y, -0.030), hd(0.010, 0.086 * y, -0.022), 0.016, 0.013, "head", 0.014, fine=0.8); f.ell(hd(-0.02, 0.090 * y, -0.010), (0.022, 0.010, 0.030), "head", 0.010)
        f.cap(hd(-0.005, 0.078 * y, -0.055), hd(0.030, 0.070 * y, -0.150), 0.020, 0.022, "jaw", 0.02, fine=0.5); f.cap(hd(0.030, 0.070 * y, -0.150), hd(0.120, 0.030 * y, -0.178), 0.022, 0.022, "jaw", 0.02, fine=0.7); f.cap(hd(0.03, 0.074 * y, -0.045), hd(0.045, 0.066 * y, -0.14), 0.010, 0.010, "jaw", 0.012, mat="mouth")
        f.ell(hd(0.115, 0.036 * y, 0.000), (0.026, 0.024, 0.021), "head", 0.010, mat="socket", op="cut", fine=1.0); f.cap(hd(0.142, 0.008 * y, -0.030), hd(0.128, 0.013 * y, -0.052), 0.007, 0.009, "head", 0.006, mat="mouth", op="cut", fine=1.0)
    f.ell(hd(0.118, 0, -0.180), (0.036, 0.040, 0.024), "jaw", 0.02, fine=0.8); f.ell(hd(0.070, 0, -0.170), (0.056, 0.056, 0.014), "jaw", 0.02); f.ell(hd(0.085, 0, -0.122), (0.092, 0.060, 0.036), "head", 0.012, mat="mouth", op="cut", fine=1.0)
    d.bones([("root", None, (0, 0, 0)), ("pelvis", "root", (-0.62, 0, 0.80)), ("spine_01", "pelvis", (-0.50, 0, 0.82)), ("spine_02", "spine_01", (-0.18, 0, 0.83)), ("spine_03", "spine_02", (0.18, 0, 0.86)), ("neck", "spine_03", (0.56, 0, 0.90)), ("head", "neck", (0.865, 0, 0.690)), ("jaw", "head", (0.900, 0, 0.535))]
            + [(f"{n}_{a[0]}_{s}", body if n == "upperarm" else f"{p}_{a[0]}_{s}", d.j[f"{a[0]}_{s}"][i]) for s, _ in SIDES for a, body in zip(ARMS6, ("spine_03", "spine_02", "pelvis")) for i, (n, p) in enumerate((("upperarm", ""), ("forearm", "upperarm"), ("hand", "forearm")))])
    return d


# ================================================================================================ the bloater
def bloater():
    d = Foe("Bloater"); f = d.f
    f.ell((0.20, 0, 1.08), (0.47, 0.485, 0.43), "spine_01", 0.10); f.ell((0.30, 0, 0.93), (0.38, 0.42, 0.30), "spine_01", 0.10); f.ell((-0.05, 0, 0.88), (0.26, 0.31, 0.22), "pelvis", 0.10); f.ell((0.02, 0, 1.46), (0.300, 0.350, 0.270), "spine_02", 0.12); f.ell((-0.13, 0, 1.60), (0.23, 0.30, 0.20), "spine_03", 0.10); f.ell((0.0, 0, 1.66), (0.22, 0.27, 0.13), "spine_03", 0.08)
    for y in (1, -1):
        s = "l" if y > 0 else "r"; f.ell((0.245, 0.165 * y, 1.47), (0.12, 0.145, 0.12), "spine_02", 0.05, rot=(0, 20, 0)); f.ell((-0.20, 0.14 * y, 0.84), (0.15, 0.145, 0.16), "pelvis", 0.06)
        hip, knee, ank = V((-0.04, 0.20 * y, 0.80)), V((0.075, 0.30 * y, 0.455)), V((-0.04, 0.315 * y, 0.115)); d.j[s] = (hip, knee, ank)
        f.cap(hip, knee, 0.185, 0.125, f"thigh_{s}", 0.08); f.ell(knee + V((0.03, 0, 0)), (0.085, 0.09, 0.09), f"shin_{s}", 0.05); f.cap(knee, ank, 0.105, 0.082, f"shin_{s}", 0.05); f.ell(knee.lerp(ank, 0.45) + V((-0.04, 0, 0)), (0.10, 0.105, 0.14), f"shin_{s}", 0.05); f.ell(ank + V((0.0, 0, -0.01)), (0.10, 0.10, 0.075), f"foot_{s}", 0.04)
        f.cap((-0.09, ank.y, 0.062), (0.12, ank.y + 0.02 * y, 0.060), 0.062, 0.062, f"foot_{s}", 0.04)
        for dx, dy, r in ((0.205, -0.055, 0.040), (0.215, -0.005, 0.032), (0.205, 0.040, 0.029), (0.18, 0.078, 0.026)): p = V((dx, ank.y + (0.02 + dy) * y, r + 0.003)); f.cap(p - V((0.08, 0, -0.01)), p, r, r, f"foot_{s}", 0.014, fine=0.3)
        L = 1.0 if y > 0 else 1.12; S = V((-0.03, 0.375 * y, 1.60)); E = V((-0.10, 0.68 * y, 1.60 - 0.33 * L)); W = V((0.14, 0.80 * y, 1.60 - 0.62 * L)); d.j["arm_" + s] = (S, E, W); q = 1.0 if y > 0 else 1.18
        f.ell(S + V((0, 0.02 * y, 0)), (0.135, 0.125, 0.135), f"upperarm_{s}", 0.07); f.cap(S, E, 0.105 * q, 0.078 * q, f"upperarm_{s}", 0.06); f.ell(S.lerp(E, 0.55) + V((-0.03, 0.02 * y, -0.045)), (0.080 * q, 0.075 * q, 0.14), f"upperarm_{s}", 0.06, axis=E - S); f.cap(E, W, 0.082 * q, 0.052 * q, f"forearm_{s}", 0.05); f.ell(E.lerp(W, 0.32), (0.085 * q, 0.082 * q, 0.13), f"forearm_{s}", 0.05, axis=W - E)
        hand(d, s, W, V((0.055, 0.015 * y, -0.105)) * q, V((-0.35, 0.9 * y, 0.0)), 0.98 * q, 4, f"hand_{s}", thumb=V((0.6, -0.7 * y, -0.2)))
    # ---- the throat, a sack; the head sunk in it, tipped back, its mouth wide
    f.ell((0.215, 0, 1.655), (0.175, 0.185, 0.150), "neck", 0.06, mat="throat"); f.ell((0.02, 0, 1.76), (0.17, 0.165, 0.13), "neck", 0.08); H = V((0.155, 0, 1.900)); hd = lambda x, y, z: H + V((x, y, z)); d.H = H
    f.ell(hd(-0.035, 0, 0.035), (0.130, 0.118, 0.100), "head", 0.04); f.ell(hd(0.045, 0, 0.0), (0.090, 0.112, 0.075), "head", 0.035, fine=0.8); f.ell(hd(0.100, 0, -0.026), (0.056, 0.092, 0.034), "head", 0.025, fine=0.9)
    for y in (1, -1):
        f.cap(hd(0.118, 0.014 * y, 0.050), hd(0.085, 0.080 * y, 0.052), 0.022, 0.019, "head", 0.018, fine=0.9); f.ell(hd(0.092, 0.072 * y, -0.010), (0.042, 0.034, 0.034), "head", 0.025, fine=0.8); f.ell(hd(-0.02, 0.108 * y, 0.0), (0.026, 0.014, 0.034), "head", 0.012)
        f.cap(hd(-0.01, 0.108 * y, -0.045), hd(0.095, 0.068 * y, -0.118), 0.046, 0.036, "jaw", 0.03, fine=0.7); f.ell(hd(0.005, 0.120 * y, -0.075), (0.065, 0.045, 0.055), "jaw", 0.04, mat="throat"); f.ell(hd(0.118, 0.040 * y, 0.024), (0.026, 0.024, 0.018), "head", 0.010, mat="socket", op="cut", fine=1.0); f.ell(hd(0.162, 0.010 * y, 0.006), (0.010, 0.006, 0.009), "head", 0.005, mat="mouth", op="cut", fine=1.0)
    for y in (1, -1): f.ell(hd(0.120, 0.041 * y, 0.039), (0.026, 0.030, 0.0125), "head", 0.007, rot=(9 * y, 10, 0), fine=1.0); f.ell(hd(0.116, 0.042 * y, 0.006), (0.024, 0.028, 0.0095), "head", 0.007, rot=(-6 * y, -8, 0), fine=1.0)          # (heavy lids)
    f.ell(hd(0.138, 0, 0.012), (0.024, 0.026, 0.020), "head", 0.016, fine=0.9); f.ell(hd(0.100, 0, -0.124), (0.052, 0.080, 0.030), "jaw", 0.03, fine=0.8); f.ell(hd(0.092, 0, -0.072), (0.100, 0.100, 0.024), "head", 0.010, mat="mouth", op="cut", fine=1.0)
    # ---- the sacs: full, thin-skinned, in clusters
    g = np.random.default_rng(5); d.sacs = []
    for way, n, rs, b, cen in (((0.75, 0.62, 0.05), 5, (0.075, 0.125), "spine_01", (0.20, 0, 1.08)), ((0.55, -0.75, 0.30), 4, (0.06, 0.115), "spine_01", (0.20, 0, 1.08)), ((0.93, -0.12, -0.30), 3, (0.05, 0.085), "spine_01", (0.22, 0, 1.04)), ((-0.75, 0.35, 0.55), 5, (0.06, 0.13), "spine_03", (-0.08, 0, 1.55)), ((-0.55, -0.55, 0.62), 3, (0.05, 0.10), "spine_03", (-0.08, 0, 1.55)), ((0.2, 0.9, 0.55), 3, (0.045, 0.075), "spine_02", (0.02, 0, 1.50))):
        w = V(way).normalized(); t = w.orthogonal().normalized(); u = w.cross(t); base = f.snap(np.array(V(cen) + w * 1.2, F32), -w)
        for i in range(n):
            a = 2.399 * i + g.random(); r = float(rs[1] * (1 - 0.22 * i) if i < 4 else rs[0]); r = max(r, rs[0]); o = V(base) + (t * math.cos(a) + u * math.sin(a)) * (0.0 if i == 0 else rs[1] * (0.95 + 0.25 * i)); p = f.snap(np.array(o + w * 0.25, F32), -w)
            if p is None: continue
            d.sacs.append((V(p), r, b, w))
    for p, r, b, w in d.sacs: w = V(f.grad(np.array([p], F32))[0]); f.ell(p - w * r * 0.62, r * 1.22, b, 0.05); f.ell(p + w * r * 0.10, (r * 0.90, r * 0.90, r), b, 0.010, mat="sac", axis=w, fine=0.3)
    f.ell((0.285, 0.150, 1.61), 0.056, "neck", 0.02, mat="sac"); f.ell((0.335, 0.085, 1.565), 0.034, "neck", 0.02, mat="sac"); f.ell((0.225, 0.190, 1.67), 0.030, "neck", 0.02, mat="sac"); f.ell((0.300, -0.135, 1.70), 0.026, "neck", 0.02, mat="sac")
    d.bones([("root", None, (0, 0, 0)), ("pelvis", "root", (-0.05, 0, 0.90)), ("spine_01", "pelvis", (-0.05, 0, 1.02)), ("spine_02", "spine_01", (-0.04, 0, 1.34)), ("spine_03", "spine_02", (-0.04, 0, 1.56)), ("neck", "spine_03", (0.0, 0, 1.72)), ("head", "neck", (0.08, 0, 1.86)), ("jaw", "head", (0.125, 0, 1.885)), ("belly", "spine_01", (0.18, 0, 1.06)), ("throat", "neck", (0.14, 0, 1.68))]
            + [(f"{n}_{s}", p if p == "spine_03" else f"{p}_{s}", d.j["arm_" + s][i]) for s, _ in SIDES for i, (n, p) in enumerate((("upperarm", "spine_03"), ("forearm", "upperarm"), ("hand", "forearm")))]
            + [(f"{n}_{s}", p if p == "pelvis" else f"{p}_{s}", d.j[s][i]) for s, _ in SIDES for i, (n, p) in enumerate((("thigh", "pelvis"), ("shin", "thigh"), ("foot", "shin")))])
    for s, _ in SIDES: finger_bones(d, s, "hand_" + s)
    return d


# ================================================================================================ the dog
def dog():
    d = Foe("Dog"); f = d.f; f.ell((0.26, 0, 0.665), (0.255, 0.128, 0.205), "spine_02", 0.08, rot=(0, 8, 0)); f.ell((0.02, 0, 0.695), (0.23, 0.105, 0.150), "spine_01", 0.10); f.ell((-0.22, 0, 0.735), (0.20, 0.070, 0.085), "spine_01", 0.09); f.ell((-0.44, 0, 0.755), (0.155, 0.092, 0.095), "pelvis", 0.07); f.ell((0.375, 0, 0.64), (0.105, 0.085, 0.15), "spine_02", 0.08)
    spine = F.curve([(0.50, 0, 0.900), (0.32, 0, 0.900), (0.05, 0, 0.845), (-0.22, 0, 0.830), (-0.42, 0, 0.850), (-0.60, 0, 0.785)], 6); d.spine = spine; ba = lambda x: "spine_02" if x > 0.12 else "spine_01" if x > -0.30 else "pelvis"
    f.chain(spine, [0.028] * len(spine), [ba(p[0]) for p in spine], k=0.05)
    for y in (1, -1):
        s = "l" if y > 0 else "r"
        for i in range(9):
            x = 0.37 - 0.062 * i; w = 0.140 * math.sin(PI * (0.34 + 0.058 * i)); z0 = 0.86 - 0.006 * i; low = 0.50 + 0.016 * i; f.chain(F.curve([(x + 0.02, 0.022 * y, z0), (x - 0.005, w * 0.76 * y, z0 - 0.05), (x - 0.015, w * 1.0 * y, 0.70), (x + 0.015, w * 0.82 * y, 0.60), (x + 0.05, w * 0.40 * y, low)], 3), [0.0095] * 13, ba(x), k=0.012)
        f.cap((0.33, 0.075 * y, 0.87), (0.38, 0.112 * y, 0.70), 0.045, 0.050, "spine_02", 0.04); f.ell((-0.36, 0.075 * y, 0.83), (0.075, 0.030, 0.045), "pelvis", 0.03)
        S, E, W, P = V((0.385, 0.110 * y, 0.700)), V((0.265, 0.125 * y, 0.475)), V((0.325, 0.120 * y, 0.175)), V((0.355, 0.120 * y, 0.048)); d.j["f" + s] = (S, E, W, P)
        f.cap(S, E, 0.072, 0.045, f"upperarm_{s}", 0.05); f.ell(S.lerp(E, 0.45) + V((-0.045, 0, 0.01)), (0.050, 0.038, 0.115), f"upperarm_{s}", 0.03, axis=E - S); f.ell(E + V((-0.026, 0, 0.02)), (0.024, 0.024, 0.030), f"forearm_{s}", 0.02); f.cap(E, W, 0.038, 0.0215, f"forearm_{s}", 0.03); f.ell(E.lerp(W, 0.25) + V((0.012, 0.008 * y, 0)), (0.034, 0.033, 0.085), f"forearm_{s}", 0.025, axis=W - E); f.ell(W, (0.026, 0.026, 0.030), f"paw_front_{s}", 0.02); f.cap(W, P, 0.021, 0.024, f"paw_front_{s}", 0.02)
        H_, K, Hk, Q = V((-0.455, 0.080 * y, 0.755)), V((-0.315, 0.120 * y, 0.500)), V((-0.585, 0.115 * y, 0.265)), V((-0.545, 0.115 * y, 0.048)); d.j["r" + s] = (H_, K, Hk, Q)
        f.cap(H_, K, 0.085, 0.048, f"thigh_{s}", 0.05); f.ell(H_.lerp(K, 0.45) + V((-0.045, 0.01 * y, -0.01)), (0.070, 0.045, 0.135), f"thigh_{s}", 0.04, axis=K - H_); f.cap(K, Hk, 0.046, 0.020, f"shin_{s}", 0.03); f.ell(K.lerp(Hk, 0.3) + V((-0.005, 0, 0.022)), (0.034, 0.034, 0.085), f"shin_{s}", 0.025, axis=Hk - K); f.ell(Hk + V((-0.014, 0, 0.010)), (0.022, 0.019, 0.026), f"foot_{s}", 0.014); f.cap(Hk, Q, 0.022, 0.024, f"foot_{s}", 0.02)
        for base, b in ((P, f"paw_front_{s}"), (Q, f"foot_{s}")):
            f.ell(base + V((0.012, 0, -0.014)), (0.044, 0.040, 0.030), b, 0.02); tips = []
            for o, x in ((-0.030, 0.040), (-0.011, 0.056), (0.011, 0.056), (0.030, 0.040)): p = base + V((x, o, -0.030)); f.cap(base + V((0.008, o * 0.8, -0.012)), p, 0.0150, 0.0155, b, 0.007, fine=0.4); tips.append((p + V((0.010, 0, 0.002)), V((1, o * 4, -0.55)), 0.0075))
            d.j["tips_" + b] = tips
    f.cap((0.40, 0, 0.77), (0.56, 0, 0.87), 0.118, 0.095, "neck_01", 0.06); f.cap((0.55, 0, 0.865), (0.70, 0, 0.935), 0.095, 0.078, "neck_02", 0.05); f.chain([(0.46, 0, 0.64), (0.58, 0, 0.77), (0.70, 0, 0.86)], [0.05, 0.034, 0.03], "neck_01", k=0.04)
    for y in (1, -1): f.chain([(0.40, 0.092 * y, 0.74), (0.55, 0.080 * y, 0.85), (0.70, 0.062 * y, 0.93)], [0.034, 0.028, 0.022], "neck_01", k=0.025)
    H = V((0.785, 0, 0.955)); hd = lambda x, y, z: H + V((x, y, z)); d.H = H
    f.ell(hd(-0.01, 0, 0.012), (0.106, 0.088, 0.080), "head", 0.03); f.ell(hd(0.030, 0, 0.040), (0.055, 0.050, 0.042), "head", 0.025); f.cap(hd(0.075, 0, -0.012), hd(0.215, 0, -0.045), 0.046, 0.037, "head", 0.024, fine=0.8); f.cap(hd(0.10, 0, 0.012), hd(0.232, 0, -0.018), 0.022, 0.018, "head", 0.015, fine=0.6); f.ell(hd(0.245, 0, -0.028), (0.022, 0.022, 0.017), "head", 0.010, mat="nose", fine=0.8)
    for y in (1, -1):
        f.ell(hd(-0.005, 0.060 * y, -0.018), (0.052, 0.028, 0.045), "head", 0.025); f.cap(hd(0.085, 0.020 * y, 0.040), hd(0.040, 0.052 * y, 0.040), 0.016, 0.014, "head", 0.012, fine=0.8); f.ell(hd(0.078, 0.042 * y, 0.016), (0.021, 0.018, 0.0145), "head", 0.008, mat="socket", op="cut", fine=1.0); f.ell(hd(0.070, 0.0385 * y, 0.0275), (0.022, 0.0165, 0.0085), "head", 0.006, rot=(-14 * y, 14, 0), fine=1.0); f.ell(hd(0.069, 0.0395 * y, 0.0030), (0.020, 0.0155, 0.0070), "head", 0.006, rot=(6 * y, -6, 0), fine=1.0); f.cap(hd(0.09, 0.030 * y, -0.035), hd(0.215, 0.020 * y, -0.068), 0.020, 0.015, "head", 0.014, fine=0.8)
        f.cap(hd(-0.005, 0.045 * y, -0.055), hd(0.10, 0.030 * y, -0.088), 0.022, 0.017, "jaw", 0.018, fine=0.6); f.cap(hd(0.10, 0.030 * y, -0.088), hd(0.200, 0.012 * y, -0.108), 0.016, 0.013, "jaw", 0.014, fine=0.8); f.cap(hd(0.264, 0.008 * y, -0.030), hd(0.255, 0.018 * y, -0.034), 0.005, 0.004, "head", 0.004, mat="mouth", op="cut")
        # (ears: one whole and laid back, the other torn to a stump)
        L = 1.0 if y > 0 else 0.55; e = f.ell(hd(-0.055 - 0.028 * L, (0.060 + 0.012 * L) * y, 0.066 + 0.034 * L), (0.040, 0.016, 0.070 * L), f"ear_{s}", 0.014, axis=V((-0.62, 0.30 * y, 0.80)), mat="ear"); f.ell(hd(-0.036 - 0.030 * L, (0.074 + 0.014 * L) * y, 0.070 + 0.034 * L), (0.022, 0.0135, 0.050 * L), f"ear_{s}", 0.010, axis=V((-0.62, 0.30 * y, 0.80)), mat="earin", op="cut")
    f.ell(hd(0.120, 0, -0.090), (0.080, 0.022, 0.010), "jaw", 0.012, mat="mouth"); f.cap(hd(0.035, 0, -0.068), hd(0.250, 0, -0.082), 0.017, 0.011, "head", 0.006, mat="mouth", op="cut", fine=1.0); f.cap(hd(0.035, 0.030, -0.066), hd(0.20, 0.028, -0.080), 0.010, 0.008, "head", 0.006, mat="mouth", op="cut", fine=1.0); f.cap(hd(0.035, -0.030, -0.066), hd(0.20, -0.028, -0.080), 0.010, 0.008, "head", 0.006, mat="mouth", op="cut", fine=1.0)
    T = [V(p) for p in ((-0.585, 0, 0.790), (-0.700, 0, 0.735), (-0.790, 0, 0.620), (-0.850, 0, 0.490), (-0.920, 0, 0.380))]; d.tail = T; f.chain(T, [0.030, 0.021, 0.0165, 0.013, 0.008], ["tail_01", "tail_02", "tail_03", "tail_04"], k=0.02)
    d.bones([("root", None, (0, 0, 0)), ("pelvis", "root", (-0.42, 0, 0.78)), ("spine_01", "pelvis", (-0.26, 0, 0.79)), ("spine_02", "spine_01", (0.08, 0, 0.79)), ("neck_01", "spine_02", (0.42, 0, 0.79)), ("neck_02", "neck_01", (0.56, 0, 0.87)), ("head", "neck_02", (0.705, 0, 0.935)), ("jaw", "head", (0.775, 0, 0.900)), ("ear_l", "head", (0.745, 0.058, 1.01)), ("ear_r", "head", (0.745, -0.058, 1.01))]
            + [(f"tail_{i + 1:02d}", "pelvis" if i == 0 else f"tail_{i:02d}", T[i]) for i in range(4)] + [(f"{n}_{s}", p if p == "spine_02" else f"{p}_{s}", d.j["f" + s][i]) for s, _ in SIDES for i, (n, p) in enumerate((("upperarm", "spine_02"), ("forearm", "upperarm"), ("paw_front", "forearm")))]
            + [(f"{n}_{s}", p if p == "pelvis" else f"{p}_{s}", d.j["r" + s][i]) for s, _ in SIDES for i, (n, p) in enumerate((("thigh", "pelvis"), ("shin", "thigh"), ("foot", "shin")))])
    return d


MAKE = {"Brute": brute, "Crawler": crawler, "Bloater": bloater, "Dog": dog}
VIEW = {"Brute": (1.45, 8.2, 0.78), "Crawler": (0.55, 6.0, 0.55), "Bloater": (1.05, 6.0, 1.95), "Dog": (0.55, 4.6, 0.95)}          # (the middle's height, the distance, the face's height)


def clay(d, out):
    """the bare field, large, to judge the forms by"""
    lo, hi = d.f.box_of(); P, Q = F.polygonise(d.f.raw, lo, hi, 0.008 if d.name != "Brute" else 0.011); ob = F.mesh_of(P, Q, "clay"); m = bpy.data.materials.new("clay"); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (0.45, 0.38, 0.33, 1); b.inputs["Roughness"].default_value = 0.6; ob.data.materials.append(m); F.studio(); z, dist, _ = VIEW[d.name]
    fs = [F.shoot(os.path.join(out, f"_c{d.name}{i}.png"), (0.05, 0, z), a, dist, h, (640, 720)) for i, (a, h) in enumerate(((0, .1), (90, .1), (40, .2), (180, .2), (-40, .2)))]; H = getattr(d, "head_at", getattr(d, "H", None)); r = {"Brute": 1.7, "Bloater": 1.3}.get(d.name, 1.1); fs.append(F.shoot(os.path.join(out, f"_c{d.name}5.png"), H, 35, r, 0.05, (640, 720))); fs.append(F.shoot(os.path.join(out, f"_c{d.name}6.png"), H, 5, r, 0.05, (640, 720))); fs.append(F.shoot(os.path.join(out, f"_c{d.name}7.png"), H, 90, r, 0.05, (640, 720)))
    F.sheet(os.path.join(out, f"clay_{d.name}.png"), fs, 4); print("CLAY", d.name, "box", P.min(0).round(2), P.max(0).round(2), len(d.f.p), "shapes")


# ================================================================================================ what is laid on the bodies
def teeth(d, table, dye=(0.60, 0.50, 0.33), root=0.022):
    """[(place at the gum, way, length, radius, bone)]: crooked, dark at the gum"""
    obs = {}
    for i, (p, w, L, r_, b) in enumerate(table):
        w = V(w).normalized(); obs.setdefault(b, []).append((F.spike(V(p) - w * 0.004, V(p) + w * L, r_, 5, bend=w.orthogonal() * L * 0.10 * (-1) ** i, rings=2), p))
    for b, o in obs.items(): d.add(F.merge([x[0] for x in o]), "bone", b, sharp=60, dye=dye, root=([tuple(x[1]) for x in o], root, (0.17, 0.06, 0.05)))


def claws(d, tips, bone, L, r_=1.0, dye=(0.13, 0.11, 0.095), drop=0.35):
    o = [F.spike(p - w * 0.25 * L, p + w * L + V((0, 0, -drop * L)) , rr * r_, 6, bend=V((0, 0, 0.12 * L)), rings=3) for p, w, rr in tips]; d.add(F.merge(o), "bone", bone, sharp=50, dye=dye, onpicture=1)


def eyes(d, places, bone, r_, look, **k):
    for i, p in enumerate(places): d.add(F.ico(p, r_, 2), "eye", bone, at=tuple(p), look=tuple(look[i]), r=r_, **{a: (b[i] if isinstance(b, list) else b) for a, b in k.items()})


def strap(d, c, n, w, t, m=30, lift=0.010, only=None, paint="leather", x=(1, 0, 0), **k):
    pts, side = F.loop(d.f, c, n, m, lift, only, x); o = F.tube(pts, 1.0, 4, squash=(w / 2, t / 2), closed=True, side=side); return d.add(o, paint, "follow", sharp=40, **k), pts


def rope(d, c, n, r_, m=36, only=None, x=(1, 0, 0), **k):
    pts, _ = F.loop(d.f, c, n, m, r_ * 0.8, only, x); o = F.tube(pts, r_, 7, closed=True); a = F.along(pts + [pts[0]]); return d.add(o, "rope", "follow", lay=r_ * 1.1, deep=r_ * 0.28, **a, **k), pts


def scrap(d, at, look, up, w, h, only=None, bolts=True, hold="follow", paint=None, seed=0, t=0.010, bend=0.85, lift=0.016, grid=(5, 5), **k):
    """a plate with its bolts, rust or old paint on it"""
    o, b = F.plate(d.f, at, look, up, w, h, t, bend, only, lift=lift, grid=grid, seed=seed); obs = [o] + ([F.bolt(p, n, 0.013, 0.010) for p, n in b] if bolts else []); return d.add(F.merge(obs), "rust", hold, sharp=35, paint=paint, rigid=True, **k)


def trunk(q): return q["bone"].split("_")[0] in ("spine", "pelvis", "neck", "belly") if q["bone"] else True
def of(*names): return lambda q: any(q["bone"].startswith(n) for n in names)


def ragged(P, z, a=0.05, scale=0.10, seed=3):
    """how far a point is over a torn hem at height z (z a number or one a point)"""
    return P[:, 2] - z + a * (fbm(P * np.array([1, 1, 0.12], F32), scale, seed, 3) * 1.6 + 0.8 * np.maximum(noise(P * np.array([1, 1, 0.05], F32), scale * 0.45, seed + 5) - 0.1, 0))


def brute_parts(d):
    f, h, K = d.f, d.h, 1.045; H = d.head_at; hd = lambda x, y, z: H + V((x, y, z)) * K; k = lambda *a: V(a) * K
    legs = of("thigh", "shin", "pelvis"); lo, hi = np.array([-0.75, -0.95, 0.30]), np.array([0.6, 0.95, 1.42])
    hem = lambda P: np.minimum(ragged(P, np.where(P[:, 1] > 0, 0.44, 0.60), 0.10, 0.12), 9); cut = lambda P: np.maximum(-hem(P), P[:, 2] - 1.30 + 0.10 * np.maximum(P[:, 0], 0) + 0.02 * noise(P, 0.15, 9))
    off = lambda P: 0.026 + 0.010 * noise(P, (0.10, 0.10, 0.22), 6) + 0.010 * np.abs(noise(P, (0.30, 0.30, 0.07), 12)) + 0.018 * sstep(0.75, 0.42, P[:, 2]); s = F.shell(f, 2600 if not DRAFT else 1200, 0.014, "cloth", off, cut, legs, "trousers", lo, hi); s.info.update(dye=(0.27, 0.235, 0.175), hem=hem, dust=0.95, cut=cut); d.parts.append(s)
    # ---- the slab: broken, its corners gone, bars out of it
    c = d.slab * K; S = Field(); S.box(c, (0.34, 0.285, 0.30), "hand_r", rot=(8, 6, 14), round_=0.012); S.box(c + V((0.10, -0.05, -0.16)), (0.25, 0.27, 0.18), "hand_r", rot=(-10, 14, 30), round_=0.012, k=0.01); g = np.random.default_rng(8)
    for v in ((0.42, 0.26, 0.24), (0.40, -0.34, -0.36), (-0.38, -0.26, 0.30), (-0.36, 0.30, -0.34), (0.44, 0.02, -0.40)): w = V(v).normalized(); S.box(c + V(v) + w * 0.12, (0.20, 0.20, 0.18), "hand_r", rot=tuple(g.uniform(-40, 40, 3)), op="cut", k=0.008, round_=0.006)
    b = F.body(S, 1500, 0.014, "concrete", disp=lambda P: 0.016 * noise(P, 0.14, 4) + 0.010 * fbm(P, 0.06, 7, 3), name="slab"); b.hold = "hand_r"; b.info["stain"] = tuple(h("hand_r") + V((0, 0, -0.12))); d.parts.append(b)
    for p, w, L, bd in (((0.30, -0.10, -0.12), (0.9, -0.25, -0.35), 0.40, (0.02, 0, 0.09)), ((0.28, 0.10, 0.02), (0.95, 0.3, 0.05), 0.30, (0, 0.05, 0.03)), ((0.0, -0.24, -0.08), (0.1, -0.95, -0.3), 0.34, (0.07, 0, 0.0)), ((-0.24, 0.0, -0.10), (-0.9, 0.1, -0.35), 0.26, (0, 0.05, 0)), ((0.12, 0.05, -0.28), (0.45, 0.2, -0.75), 0.18, (0, 0, 0)), ((0.10, -0.22, 0.12), (0.4, -0.9, 0.25), 0.24, (0.03, 0, 0.05))):
        a = c + V(p); w = V(w).normalized(); L *= 1.0; pts = F.curve([a - w * 0.10, a + w * L * 0.45 + V(bd) * 0.4, a + w * L + V(bd)], 4); d.add(F.tube(pts, 0.0125, 6), "bar", "hand_r", sharp=50, **F.along(pts))
    for a, b_, bn in ((k(-0.34, -0.60, 2.30), k(-0.62, -0.86, 2.98), "spine_03"), (k(-0.14, -0.96, 2.30), k(-0.34, -1.40, 2.72), "upperarm_r"), (k(-0.20, -1.10, 1.86), k(-0.46, -1.42, 2.02), "upperarm_r")):
        pts = F.curve([a, a.lerp(b_, 0.5) + V((0.03, 0.02, 0.0)), b_], 4); d.add(F.tube(pts, 0.0125, 6), "bar", bn, sharp=50, **F.along(pts))
    # ---- the plates: a road sheet's and a car's scraps over the left shoulder, one on the breast, one on the right thigh, one on the left shin
    A = lambda *n: of(*n); La = A("upperarm_l"); T = trunk
    scrap(d, k(0.04, 0.90, 2.50), (-0.05, -0.78, -0.62), (0, -0.5, 1), 0.44, 0.34, A("upperarm_l"), paint=(0.62, 0.42, 0.12), paint_share=0.05, seed=1, t=0.012, hold="upperarm_l"); scrap(d, k(0.04, 1.04, 2.26), (-0.05, -0.97, -0.24), (0, -0.2, 1), 0.40, 0.30, A("upperarm_l"), paint=(0.30, 0.38, 0.36), paint_share=0.10, seed=2, t=0.012, lift=0.026, hold="upperarm_l"); scrap(d, k(0.03, 1.10, 2.02), (-0.05, -1, -0.05), (0.05, -0.1, 1), 0.33, 0.27, A("upperarm_l"), paint=None, seed=3, t=0.012, lift=0.018, hold="upperarm_l")
    scrap(d, k(0.62, 0.14, 1.98), (-1, -0.05, 0.02), (0.05, 0.12, 1), 0.44, 0.40, T, paint=(0.52, 0.20, 0.13), paint_share=0.12, seed=4, t=0.012, bend=0.7, grid=(5, 5)); scrap(d, k(0.42, -0.42, 0.86), (-1, 0.12, 0), (0.18, 0, 1), 0.26, 0.40, legs, paint=(0.35, 0.40, 0.42), paint_share=-0.05, seed=5, hold="thigh_r", lift=0.045); scrap(d, k(0.36, 0.42, 0.42), (-1, 0, 0), (0.1, 0, 1), 0.22, 0.36, A("shin_l"), seed=6, hold="shin_l", lift=0.022)
    # ---- what holds them
    strap(d, k(0.04, 0.0, 2.06), (0.10, 0.62, 0.78), 0.075, 0.012, 40, 0.014, T, dye=(0.20, 0.12, 0.075)); strap(d, k(0.02, 0.0, 1.86), (0.04, -0.06, 1), 0.062, 0.012, 40, 0.014, T, dye=(0.17, 0.115, 0.08)); S0, E0 = d.j["arm_l"][0] * K, d.j["arm_l"][1] * K
    strap(d, S0.lerp(E0, 0.52), E0 - S0, 0.05, 0.010, 20, 0.012, La, dye=(0.18, 0.11, 0.07)); kn, an = d.j["l"][1] * K, d.j["l"][2] * K
    for t in (0.20, 0.62): strap(d, kn.lerp(an, t), an - kn, 0.035, 0.009, 18, 0.024, A("shin_l"), dye=(0.18, 0.11, 0.07))
    hp, kn = d.j["r"][0] * K, d.j["r"][1] * K
    for t in (0.42, 0.72): strap(d, hp.lerp(kn, t), kn - hp, 0.04, 0.010, 20, 0.042, A("thigh_r"), dye=(0.19, 0.12, 0.08))
    rope(d, k(-0.04, 0, 1.235), (-0.10, 0, 1), 0.024, 44, lambda q: q["bone"] in ("pelvis", "spine_01")); _, p = rope(d, k(-0.04, 0, 1.19), (-0.14, 0.05, 1), 0.022, 44, legs); a = V(p[2]); pts = F.curve([a, a + V((0.05, -0.02, -0.09)), a + V((0.04, 0.0, -0.24)), a + V((0.02, 0.02, -0.40))], 4); d.add(F.tube(pts, 0.021, 7), "rope", "pelvis", lay=0.023, deep=0.006, **F.along(pts))
    # ---- the face
    eyes(d, [hd(0.141, 0.057 * y, 0.021) for y in (1, -1)], "head", 0.0235 * K, [(1, 0.06, -0.06), (1, -0.06, -0.06)], iris=[(0.80, 0.62, 0.18), (0.72, 0.70, 0.60)], glow=[0.5, 0.0], pupil=[9, 5]); T_ = []
    for i, a in enumerate(np.linspace(-72, 72, 9)): T_.append((hd(0.100 + 0.082 * math.cos(rad(a)), 0.062 * math.sin(rad(a)), -0.074), (0.06, 0, -1), (0.030, 0.022, 0.036, 0.024, 0.027, 0.020, 0.034, 0.025, 0.030)[i] * K, 0.0105 * K, "head"))
    for i, a in enumerate(np.linspace(-68, 68, 8)): b_ = i in (1, 6); T_.append((hd(0.104 + 0.080 * math.cos(rad(a)), 0.064 * math.sin(rad(a)), -0.116), (0.22 if b_ else 0.05, 0.25 * math.sin(rad(a)) if b_ else 0, 1), (0.024, 0.068, 0.028, 0.022, 0.026, 0.030, 0.056, 0.022)[i] * K, (0.0165 if b_ else 0.0105) * K, "jaw"))
    teeth(d, T_); claws(d, [(p * K, w, r_ * 1.0) for p, w, r_ in d.j["tips_l"][:-1]], "fingers_l", 0.045, drop=0.1); claws(d, [(p * K, w, r_) for p, w, r_ in d.j["tips_l"][-1:]], "hand_l", 0.04, drop=0.1)
    for s, y in SIDES: claws(d, [(k(dx + 0.040, 0.41 * y + (0.02 + dy) * y, 0.052), V((1, 0, 0)), r_ * 0.62) for dx, dy, r_ in ((0.265, -0.085, 0.052), (0.275, -0.015, 0.043), (0.255, 0.050, 0.040), (0.215, 0.105, 0.036))], f"foot_{s}", 0.034, drop=0.25)
    # ---- veins over the great arm and the back, scars on the breast and the belly
    for i, (a, w, L) in enumerate(((k(0.30, -0.80, 2.30), (0.0, -0.45, -1), 1.0), (k(0.22, -1.00, 2.20), (0.0, -0.4, -1), 0.9), (k(0.02, -1.10, 2.35), (0.1, -0.5, -1), 0.9), (k(-0.2, -1.0, 2.1), (0.1, -0.4, -1), 0.8), (k(0.30, -1.30, 1.55), (0.3, -0.1, -1), 0.6), (k(0.15, -1.50, 1.50), (0.35, 0, -1), 0.6), (k(0.18, -1.10, 1.45), (0.4, 0, -1), 0.5), (k(-0.55, -0.3, 2.3), (0, -0.8, 0.5), 0.6), (k(-0.55, -0.25, 2.2), (0, -0.4, -1), 0.7), (k(0.24, 0.66, 2.4), (0.1, 0.5, -1), 0.8), (k(0.15, 0.95, 1.7), (0.5, 0.2, -1), 0.6), (k(0.35, -0.20, 2.35), (0.3, 0.2, -1), 0.5), (k(0.40, 0.10, 1.7), (0, 0.5, -1), 0.45), (k(0.42, -0.10, 1.65), (0, -0.4, -1), 0.45), (k(0.40, -0.10, 2.56), (1, 0.1, 0.1), 0.35), (k(0.40, 0.12, 2.52), (1, -0.1, 0.0), 0.35))): F.crawl(f, a, w, L, 0.0125, 0.005, 100 + i, 0.045, 0.45, 0.16, out=d.veins)
    for i, (a, w, L, r_) in enumerate(((k(0.5, -0.30, 2.05), (0, 0.6, -0.8), 0.40, 0.012), (k(0.5, 0.05, 1.62), (0, 1, 0.25), 0.34, 0.013), (k(0.5, -0.22, 1.52), (0, 0.9, -0.4), 0.26, 0.010), (k(-0.5, 0.25, 2.25), (0, 0.5, -1), 0.45, 0.013), (k(-0.5, 0.42, 2.30), (0, 0.4, -1), 0.40, 0.012), (hd(0.18, -0.05, 0.12), (0.2, 0.3, -1), 0.16, 0.007), (k(0.2, 1.2, 1.55), (0.2, 0.1, -1), 0.22, 0.009))): F.crawl(f, a, w, L, r_, r_ * 0.4, 300 + i, 0.03, 0.12, 0, out=d.scars)


def crawler_parts(d):
    f, h = d.f, d.h; H = d.H; hd = lambda x, y, z: H + V((x, y, z)); lo, hi = np.array([-1.10, -0.34, 0.42]), np.array([-0.30, 0.34, 0.98])
    hem = lambda P: ragged(P, 0.60 + 0.10 * sstep(0.05, 0.16, np.abs(P[:, 1])), 0.09, 0.09, 4); cut = lambda P: np.maximum(-hem(P), P[:, 0] + 0.47 + 0.03 * noise(P, 0.08, 5))
    s = F.shell(f, 1500, 0.009, "cloth", lambda P: 0.013 + 0.007 * noise(P, 0.07, 6) + 0.012 * sstep(0.74, 0.62, P[:, 2]), cut, of("pelvis", "spine_01"), "loin", lo, hi); s.info.update(dye=(0.25, 0.21, 0.17), hem=hem, dust=0.3, cut=cut); d.parts.append(s)
    # (two strips hanging before and behind: thin sheets)
    for x, z, w, L, sd in ((-0.505, 0.67, 0.11, 0.24, 1), (-0.785, 0.70, 0.10, 0.30, 2)):
        g = np.random.default_rng(sd); pts = [V((x + 0.02 * math.sin(3 * t), 0.012 * math.sin(5 * t), z - L * t)) for t in np.linspace(0, 1, 7)]; d.add(F.tube(pts, [1 - 0.55 * t ** 2 + 0.08 * g.random() for t in np.linspace(0, 1, 7)], 4, squash=(w / 2, 0.006), side=V((0.1, 1, 0))), "cloth", "pelvis", sharp=50, dye=(0.27, 0.22, 0.17), dust=0.4, folds=0.5)
    rope(d, V((-0.485, 0, 0.785)), (1, 0, 0.08), 0.0115, 30, of("pelvis", "spine_01"), x=(0, 0, 1)); rope(d, V((-0.79, 0, 0.77)), (1, 0, -0.1), 0.010, 30, of("pelvis", "spine_01"), x=(0, 0, 1))
    n = V((0.55, 0, -0.80)); strap(d, V((0.775, 0, 0.80)), n, 0.045, 0.012, 24, 0.012, of("neck"), paint="rust", x=(0, 1, 0), size=0.25); c = V((0.735, 0.0, 0.700)); lk = []
    for i in range(5):
        m = c + V((0.0, 0.012 * i, -0.036 * i)); a = V((0, 1, 0)) if i % 2 else V((1, 0, 0)); lk.append(F.tube([m + a * 0.0115 * math.cos(t) + V((0, 0, 0.0255 * math.sin(t))) for t in np.linspace(0, 2 * PI, 11)[:-1]], 0.0045, 5, closed=True))
    d.add(F.merge(lk), "rust", "neck", size=0.2)
    # ---- rags wound on two forearms
    for a, t0, t1 in (("f_l", 0.42, 0.86), ("b_r", 0.30, 0.70), ("m_r", 0.55, 0.92)):
        S, E, W = d.j[a]; ax = (W - E).normalized(); L = (W - E).length; A = np.array(ax, F32); e = np.array(E, F32); cu = lambda P, A=A, e=e, L=L, t0=t0, t1=t1: np.maximum((P - e) @ A - L * t1 - 0.008 * noise(P, 0.03, 3), L * t0 - (P - e) @ A + 0.010 * noise(P, 0.03, 4)); b0, b1 = E.lerp(W, t0), E.lerp(W, t1); lo_, hi_ = np.minimum(b0, b1) - 0.08, np.maximum(b0, b1) + 0.08
        def wound(P, A=A, e=e): q = (P - e) @ A / 0.034 + 0.5 * noise(P, 0.05, 3); return 0.0055 + 0.0035 * (q - np.floor(q))
        s = F.shell(f, 420, 0.006, "tape", wound, cu, of("forearm_" + a), "wrap", lo_, hi_); s.info.update(grain=tuple(ax), turn=0.034, dye=(0.37, 0.33, 0.26), cut=cu); d.parts.append(s)
    for nm in ("f", "m", "b"):
        for s, _ in SIDES: claws(d, d.j[f"tips_{nm}_{s}"], f"hand_{nm}_{s}", 0.040, 1.02, drop=0.35)
    # ---- the face: one pale eye, one skinned over; needle teeth
    eyes(d, [hd(0.108, 0.036, 0.0), hd(0.104, -0.036, 0.0)], "head", 0.0180, [(1, 0.05, -0.1), (1, -0.1, -0.2)], iris=[(0.86, 0.80, 0.62), (0.55, 0.50, 0.45)], glow=[0.55, 0.0], pupil=[5, 0]); T_ = []
    for i, a in enumerate(np.linspace(-80, 80, 13)): T_.append((hd(0.074 + 0.072 * math.cos(rad(a)), 0.050 * math.sin(rad(a)), -0.092), (0.10 * math.cos(rad(a)), 0.05 * math.sin(rad(a)), -1), 0.020 + 0.014 * ((i * 5) % 4) / 3, 0.0052, "head"))
    for i, a in enumerate(np.linspace(-74, 74, 11)): T_.append((hd(0.076 + 0.070 * math.cos(rad(a)), 0.048 * math.sin(rad(a)), -0.168), (0.12 * math.cos(rad(a)), 0.08 * math.sin(rad(a)), 1), 0.022 + 0.016 * ((i * 3) % 4) / 3, 0.0055, "jaw"))
    teeth(d, T_, (0.66, 0.58, 0.42), 0.014)
    for i, (a, w, L) in enumerate(((V((0.55, 0.12, 0.95)), (-1, 0.3, 0), 0.5), (V((0.5, -0.14, 0.9)), (-1, -0.2, 0), 0.5), (V((0.6, 0.10, 0.85)), (0.8, -0.1, -0.7), 0.35), (V((0.6, -0.09, 0.85)), (0.8, 0.1, -0.7), 0.35), (hd(0.02, 0.09, 0.05), (0.6, -0.3, 0.6), 0.16), (hd(0.0, -0.09, 0.05), (0.7, 0.3, 0.5), 0.16), (V((-0.3, 0.1, 0.86)), (-1, 0.1, -0.1), 0.3), (V((-0.2, -0.1, 0.84)), (-1, -0.1, 0.1), 0.35))): F.crawl(f, a, w, L, 0.0055, 0.0022, 40 + i, 0.022, 0.5, 0.18, out=d.veins)
    for i, (nm, (S, E, W)) in enumerate((n_, d.j[n_]) for n_ in ("f_l", "f_r", "m_l", "m_r", "b_l", "b_r")): F.crawl(f, S.lerp(E, 0.2) + V((0.05, 0, 0.05)), E - S, 0.34, 0.0055, 0.0032, 60 + i, 0.022, 0.4, 0.10, out=d.veins); F.crawl(f, E.lerp(W, 0.1) + V((0.05, 0, 0.0)), W - E, 0.62, 0.0052, 0.0028, 80 + i, 0.022, 0.35, 0.12, out=d.veins)
    for i, (a, w, L) in enumerate(((V((0.2, 0.25, 0.95)), (-0.6, 0.2, -1), 0.22), (V((0.15, 0.25, 0.95)), (-0.6, 0.2, -1), 0.20), (V((-0.1, -0.2, 0.95)), (-0.3, -0.2, -1), 0.24), (hd(0.05, -0.07, 0.10), (0.8, 0.0, -0.8), 0.13))): F.crawl(f, a, w, L, 0.006, 0.0025, 200 + i, 0.018, 0.12, 0, out=d.scars)


def bloater_parts(d):
    f, h = d.f, d.h; H = d.H; hd = lambda x, y, z: H + V((x, y, z)); legs = of("thigh", "shin", "pelvis"); lo, hi = np.array([-0.5, -0.65, 0.2]), np.array([0.45, 0.65, 1.02])
    hem = lambda P: ragged(P, np.where(P[:, 1] > 0, 0.40, 0.26), 0.08, 0.10, 6); cut = lambda P: np.maximum(-hem(P), P[:, 2] - 0.90 + 0.30 * np.maximum(P[:, 0], 0) + 0.015 * noise(P, 0.12, 9))
    s = F.shell(f, 2300, 0.011, "cloth", lambda P: 0.020 + 0.010 * noise(P, (0.08, 0.08, 0.18), 6) + 0.010 * np.abs(noise(P, (0.25, 0.25, 0.06), 12)) + 0.014 * sstep(0.6, 0.3, P[:, 2]), cut, legs, "trousers", lo, hi); s.info.update(dye=(0.215, 0.225, 0.215), hem=hem, dust=0.6, cut=cut); d.parts.append(s)
    # ---- what is left of a shirt over its shoulders, burst open before
    top = of("spine", "upperarm", "neck"); arm = {y: (d.j["arm_l" if y > 0 else "arm_r"][0], d.j["arm_l" if y > 0 else "arm_r"][1]) for y in (1, -1)}

    def cut2(P):
        q = np.where(P[:, 1] > 0, 1.0, -1.0); t = np.zeros(len(P))
        for y in (1, -1): S, E = arm[y]; ax = np.array((E - S).normalized(), F32); m = P[:, 1] * y > 0.42; t[m] = ((P[m] - np.array(S, F32)) @ ax) - (0.17 if y > 0 else 0.08) + 0.05 * noise(P[m], 0.07, 3)
        zb = 1.20 + 0.10 * np.sin(P[:, 1] * 9); body = np.maximum(-ragged(P, zb, 0.12, 0.13, 8), P[:, 0] - 0.13 + 0.16 * (P[:, 2] - 1.5) + 0.05 * noise(P, 0.12, 14) - 0.10 * sstep(0.1, 0.35, np.abs(P[:, 1]))); body = np.maximum(body, 0.235 + 0.03 * noise(P, 0.07, 41) - np.linalg.norm((P - np.array([0.03, 0, 1.78], F32)) * np.array([1, 1, 0.8], F32), axis=1))
        for p, r_, _, _ in d.sacs: tear = r_ * 1.22 + 0.02 * noise(P, 0.05, 42) - np.linalg.norm(P - np.array(p, F32), axis=1); body = np.maximum(body, tear); t = np.maximum(t, tear)
        hole = 0.055 - 0.10 * sstep(0.35, 0.8, noise(P, 0.16, 31)); return np.where(np.abs(P[:, 1]) > 0.42, t, np.maximum(body, 0.05 - hole - 0.05)) 
    s = F.shell(f, 1900, 0.011, "cloth", lambda P: 0.012 + 0.007 * noise(P, 0.09, 16), cut2, top, "shirt", np.array([-0.50, -0.80, 1.02]), np.array([0.40, 0.80, 1.80])); s.info.update(dye=(0.36, 0.325, 0.26), dust=0.2, cut=None); d.parts.append(s)
    rope(d, V((-0.04, 0, 0.845)), (0.30, 0, 1), 0.017, 40, of("pelvis", "thigh", "spine_01")); strap(d, V((0.02, -0.05, 1.32)), (0.05, 0.75, -0.70), 0.046, 0.009, 44, 0.022, trunk, dye=(0.23, 0.15, 0.10))
    eyes(d, [hd(0.103, 0.041, 0.023), hd(0.100, -0.041, 0.021)], "head", 0.0205, [(1, 0.18, 0.0), (1, -0.12, -0.15)], iris=[(0.92, 0.78, 0.20), (0.80, 0.72, 0.50)], glow=[0.6, 0.1], pupil=[8, 4]); T_ = []
    for i, a in enumerate(np.linspace(-70, 70, 8)): T_.append((hd(0.060 + 0.082 * math.cos(rad(a)), 0.082 * math.sin(rad(a)), -0.050), (0, 0, -1), 0.012 + 0.010 * ((i * 5) % 3) / 2, 0.0085, "head"))
    for i, a in enumerate(np.linspace(-66, 66, 7)): T_.append((hd(0.058 + 0.082 * math.cos(rad(a)), 0.076 * math.sin(rad(a)), -0.100), (0.05, 0, 1), 0.013 + 0.012 * ((i * 4) % 3) / 2, 0.0085, "jaw"))
    teeth(d, T_, (0.55, 0.46, 0.24), 0.016); d.add(F.ico(hd(0.075, 0, -0.092), 1.0, 2, (0.062, 0.042, 0.013)), "flesh", "jaw")
    for s, y in SIDES: claws(d, d.j["tips_" + s][:-1], "fingers_" + s, 0.022, dye=(0.27, 0.23, 0.15), drop=0.1); claws(d, d.j["tips_" + s][-1:], "hand_" + s, 0.02, dye=(0.27, 0.23, 0.15), drop=0.1); claws(d, [(V((dx + r_ * 0.7, 0.315 * y + (0.02 + dy) * y, r_ * 1.15)), V((1, 0, 0)), r_ * 0.62) for dx, dy, r_ in ((0.205, -0.055, 0.040), (0.215, -0.005, 0.032), (0.205, 0.040, 0.029), (0.18, 0.078, 0.026))], "foot_" + s, 0.022, dye=(0.27, 0.23, 0.15), drop=0.25)
    g = np.random.default_rng(3)
    for i in range(20): a = g.uniform(-1.9, 1.9); z = g.uniform(0.85, 1.45); p = V((0.2 + 0.7 * math.cos(a), 0.7 * math.sin(a), z)); q = f.snap(np.array(p, F32), V((0.2, 0, 1.08)) - p); F.crawl(f, q, V((0, g.normal(), g.normal())), 0.42, 0.0062, 0.0022, 500 + i, 0.028, 0.6, 0.22, out=d.veins)
    for i, (a, w, L) in enumerate(((V((0.35, 0.1, 1.7)), (0, 0.4, 1), 0.2), (V((0.35, -0.1, 1.7)), (0, -0.4, 1), 0.2), (hd(0, 0.1, 0.08), (0.9, -0.2, 0.4), 0.16), (hd(0, -0.1, 0.08), (0.9, 0.3, 0.3), 0.16), (d.j["arm_l"][1], (0.6, 0.1, -1), 0.3), (d.j["arm_r"][1], (0.6, -0.1, -1), 0.3))): F.crawl(f, a, w, L, 0.0055, 0.002, 600 + i, 0.02, 0.5, 0.2, out=d.veins)
    F.crawl(f, V((0.75, -0.06, 1.33)), (0, 0.15, -1), 0.40, 0.010, 0.005, 700, 0.025, 0.08, 0, out=d.scars); F.crawl(f, V((0.6, 0.26, 1.35)), (0, 1, -0.6), 0.2, 0.008, 0.004, 701, 0.025, 0.1, 0, out=d.scars)


def dog_parts(d):
    f, h = d.f, d.h; H = d.H; hd = lambda x, y, z: H + V((x, y, z)); g = np.random.default_rng(12); ba = lambda x: "neck_02" if x > 0.60 else "neck_01" if x > 0.46 else "spine_02" if x > 0.12 else "spine_01" if x > -0.30 else "pelvis"; R = {}
    # ---- the ridge: plates of bone out through the skin, tallest over the shoulders
    for i, x in enumerate(np.linspace(0.62, -0.56, 15)):
        t = i / 14; p = V(f.snap((x, 0, 1.4), (0, 0, -1), only=lambda q: not q["bone"].startswith("ear"))); L = 0.030 + 0.062 * math.exp(-((x - 0.26) / 0.24) ** 2) + 0.012 * math.exp(-((x + 0.40) / 0.1) ** 2) + 0.008 * g.random(); w = V((-0.62, 0.10 * (-1) ** i, 1)).normalized(); o = F.tube([p - w * 0.018, p + w * L * 0.45, p + w * L * 0.8 + V((-0.004, 0, 0)), p + w * L + V((-0.012, 0, 0))], [1.0, 0.78, 0.42, 0.10], 7, squash=None if 0 else (0.019, 0.0095), side=V((1, 0, 0.62))); R.setdefault(ba(x), []).append((o, p))
    for b, o in R.items(): d.add(F.merge([x[0] for x in o]), "bone", b, sharp=55, dye=(0.60, 0.53, 0.42), root=([tuple(x[1]) for x in o], 0.030, (0.22, 0.09, 0.07)))
    # ---- tufts that the mange left: on the nape, the elbows, the haunch, the tail
    tf = []
    for i in range(84):
        k = i % 4; y = (-1) ** (i // 4)
        if k in (0, 1): x = g.uniform(0.28, 0.66); o = V((x, 0.035 * y + g.normal() * 0.02, 1.3)); p = f.snap(np.array(o, F32), (0, -0.25 * y, -1)); w = V((-1, 0.35 * y, 0.10 + 0.2 * g.random())); L = 0.055
        elif k == 2: x = g.uniform(-0.80, -0.62); p = f.snap(np.array((x, 0.05 * y, 0.80 - 0.9 * (-0.6 - x) - 0.05), F32), (0, -y, 0)); w = V((-0.8, 0.3 * y, -0.6)); L = 0.045
        else: p = f.snap(np.array((0.46 + 0.08 * g.random(), 0.05 * y * g.random(), 0.3), F32), (-0.2, 0, 1)); w = V((-0.75, 0.1 * y, -0.6)); L = 0.05
        if p is None: continue
        p = V(p); w = w.normalized(); tf.append(F.tube([p - w * 0.012, p + w * L * 0.4 + V((0, 0, 0.003)), p + w * L * 1.15], [0.75, 0.8, 0.04], 4, squash=(0.0080, 0.0018), side=w.cross(V((0.2, 0.3, 1))), caps=False))
    d.add(F.merge(tf), "tuft", "follow", dye=(0.33, 0.265, 0.185))
    n = V((0.72, 0, 0.40)); s_, pts = strap(d, V((0.575, 0, 0.865)), n, 0.032, 0.007, 26, 0.007, of("neck", "spine_02"), x=(0, 1, 0), dye=(0.24, 0.10, 0.07)); lowp = min(pts, key=lambda p: p.z); d.add(F.tube([lowp + V((0, 0.015 * math.cos(t), -0.016 + 0.016 * math.sin(t))) for t in np.linspace(0, 2 * PI, 11)[:-1]], 0.0026, 5, closed=True), "steel", "neck_01", rust=0.6)
    eyes(d, [hd(0.0705, 0.0390 * y, 0.0150) for y in (1, -1)], "head", 0.0138, [(0.75, 0.62, 0.02), (0.75, -0.62, 0.02)], iris=[(0.88, 0.66, 0.16), (0.78, 0.80, 0.74)], glow=[0.5, 0.15], pupil=[8, 3]); T_ = []
    for y in (1, -1):
        for i in range(6): t = i / 5; big = i == 5; T_.append((hd(0.105 + 0.100 * t, (0.0285 - 0.009 * t) * y, -0.066 - 0.012 * t), (0.05, 0.10 * y, -1), 0.036 if big else 0.013 + 0.004 * (i % 2), 0.0070 if big else 0.0055, "head")); T_.append((hd(0.095 + 0.096 * t, (0.0285 - 0.011 * t) * y, -0.080 - 0.018 * t), (0.05, 0.10 * y, 1), 0.030 if big else 0.012 + 0.004 * ((i + 1) % 2), 0.0062 if big else 0.0052, "jaw"))
    for y in (-0.010, 0, 0.010): T_.append((hd(0.226, y, -0.076), (0.2, 0, -1), 0.012, 0.0045, "head")); T_.append((hd(0.205, y * 0.9, -0.098), (0.2, 0, 1), 0.011, 0.0042, "jaw"))
    teeth(d, T_, (0.68, 0.60, 0.42), 0.010)
    for b in ("paw_front_l", "paw_front_r", "foot_l", "foot_r"): claws(d, d.j["tips_" + b], b, 0.022, 0.95, dye=(0.10, 0.09, 0.085), drop=0.5)
    for i, (a, w, L) in enumerate(((V((-0.1, 0.12, 0.8)), (-1, 0, -0.4), 0.3), (V((-0.05, -0.12, 0.75)), (-1, 0, -0.2), 0.3), (V((0.6, 0.09, 0.85)), (1, 0, 0.2), 0.2), (V((0.6, -0.09, 0.85)), (1, 0, 0.2), 0.2), (V((-0.35, 0.14, 0.6)), (-0.5, 0, -1), 0.3), (V((-0.35, -0.14, 0.6)), (-0.5, 0, -1), 0.3))): F.crawl(f, a, w, L, 0.0034, 0.0016, 20 + i, 0.016, 0.5, 0.2, out=d.veins)
    for i, (a, w, L) in enumerate(((V((0.42, 0.16, 0.80)), (-0.5, 0, -1), 0.20), (V((0.39, 0.16, 0.82)), (-0.5, 0, -1), 0.18), (V((-0.40, -0.16, 0.74)), (0.4, 0, -1), 0.18), (hd(0.10, 0.06, 0.05), (0.6, 0.1, -1), 0.09), (V((0.15, -0.16, 0.74)), (-0.9, 0, -0.5), 0.2))): F.crawl(f, a, w, L, 0.0055, 0.002, 220 + i, 0.015, 0.1, 0, out=d.scars)


PARTS = {"Brute": brute_parts, "Crawler": crawler_parts, "Bloater": bloater_parts, "Dog": dog_parts}


# ================================================================================================ their skins
def vein_h(L, c, amp, width=1.25):
    d, r_, _ = L.near(c.P, 0.05); return amp * r_ * np.exp(-(d / width) ** 2)


def scar_h(L, c): d, r_, _ = L.near(c.P, 0.06); return r_ * (0.42 * np.exp(-((d - 1.25) / 0.45) ** 2) - 0.40 * np.exp(-(d / 0.55) ** 2))
def near_of(L, c, w=1.4): return np.exp(-(L.near(c.P, 0.06)[0] / w) ** 2)


def wrinkle(P, size, seed, stretch=(1, 1, 1)):
    """folds and cracks between cells of skin: 0 in the crease, 1 on the pad"""
    a, b, w = cells(P * np.asarray(stretch, F32) + 0.35 * size * np.stack([noise(P, size * 1.3, seed + 1), noise(P, size * 1.3, seed + 2), noise(P, size * 1.3, seed + 3)], 1), size, seed); return sstep(0.02, 0.30, b - a), w


def curve_of(c, e):
    """how the body bends there: over 0 a ridge, under 0 a crease"""
    if c.part.field is None: return np.zeros(len(c.P), F32)
    N = c.N; a = unit(np.where(np.abs(N[:, 2:3]) < 0.9, np.cross(N, np.array([0, 0, 1], F32)), np.cross(N, np.array([1, 0, 0], F32)))); b = np.cross(N, a); f = c.part.field; o = c.part.only; return -sum(f.raw(c.P + x * e, o) for x in (a, -a, b, -b)) / 4 / e


def m_(c, n): return c.mats.get(n, np.zeros(len(c.P), F32))
def limb(c, *names, reach=0.06): """1 on these bones' shapes, 0 beyond `reach` of them"""; d = [x for b, x in c.bone.items() if b.startswith(names)]; return sstep(reach, 0, np.min(d, 0)) if d else np.zeros(len(c.P), F32)


def grime(c, col, top, tint, share):
    z = sstep(top, 0.0, c.P[:, 2] + 0.10 * fbm(c.P, 0.15, 77)); up = 0.25 * sstep(0.4, 0.95, c.N[:, 2]) * sstep(-0.1, 0.4, fbm(c.P, 0.25, 78)); return mix(col, tint, np.clip(share * z + up, 0, 1))


def brute_h(c):
    P = c.P; g = m_(c, "growth"); w = m_(c, "raw"); _, t = c.tiles.tri("skin_crack", P, c.N, 0.55); _, t2 = c.tiles.tri("skin_burn", P, c.N, 0.40); k1, _ = wrinkle(P, 0.085, 4); k2, _ = wrinkle(P, 0.026, 6); d = c.part.foe; big = 1 - 0.6 * limb(c, "head", "jaw")
    fibre = noise(P, (0.016, 0.016, 0.20), 15) * (0.4 + 0.6 * sstep(-0.2, 0.4, noise(P, 0.3, 16)))
    return (0.0030 * k1 * big + 0.0013 * k2 + 0.0011 * t + 0.0016 * fibre * big) * (1 - 0.6 * w) + w * (0.0028 * t2 + 0.004 * noise(P, (0.03, 0.03, 0.12), 8)) + g * (0.003 * noise(P, 0.045, 9) + 0.0015 * t2) + vein_h(d.veins, c, 0.85) + scar_h(d.scars, c) - m_(c, "mouth") * 0.0


def brute_look(c):
    P = c.P; d = c.part.foe; a, t = c.tiles.tri("skin_sick", P, c.N, 0.60); b, t2 = c.tiles.tri("skin_burn", P, c.N, 0.40); f = fbm(P, 0.35, 1, 4); f2 = fbm(P, 0.10, 2, 3); cv = np.clip(curve_of(c, 0.03) * 7, -1, 1); arm = np.clip(sstep(-0.62, -1.10, P[:, 1] + 0.10 * f) , 0, 1)
    col = tone(a, (0.47, 0.395, 0.32)); col = mix(col, tone(a, (0.395, 0.36, 0.32)), sstep(-0.1, 0.4, f)); col = mix(col, tone(b, (0.45, 0.255, 0.205)), np.clip(arm * 0.80 + 0.35 * sstep(0.15, 0.5, f2), 0, 0.9)); g = m_(c, "growth"); col = mix(col, tone(b, (0.52, 0.27, 0.22)), 0.75 * g); raw = m_(c, "raw"); col = mix(col, tone(b, (0.36, 0.13, 0.105)), 0.9 * raw)
    face = limb(c, "head", "jaw", reach=0.05); col = mix(col, col * np.array([1.05, 0.86, 0.82], F32), face); ve = near_of(d.veins, c); col = mix(col, (0.27, 0.17, 0.215), 0.50 * ve); sc = near_of(d.scars, c, 1.9); col = mix(col, (0.58, 0.38, 0.33), 0.60 * sc); col = mix(col, (0.30, 0.10, 0.085), 0.8 * near_of(d.scars, c, 0.5))
    pads = np.clip(c.h / 0.0045, 0, 1); col = col * (0.78 + 0.26 * pads)[:, None]; col = col * (1 + 0.30 * cv)[:, None]; mo = m_(c, "mouth"); so = m_(c, "socket"); col = mix(col, (0.17, 0.045, 0.04), mo); col = mix(col, (0.24, 0.10, 0.085), 0.85 * so)
    col = grime(c, col, 0.55, (0.36, 0.30, 0.225), 0.72); hands = limb(c, "fingers", "hand_l", reach=0.10); col = mix(col, (0.27, 0.215, 0.17), 0.55 * hands); col = col * (0.50 + 0.50 * c.ao)[:, None]; ro = 0.66 - 0.04 * t - 0.22 * raw - 0.10 * g - 0.10 * ve; ro = ro * (1 - mo) + 0.3 * mo
    return np.clip(col * 0.98, 0, 1), np.clip(ro, 0.25, 0.95), 0.0, None, 0.72 + 0.28 * pads


def crawler_h(c):
    P = c.P; d = c.part.foe; _, t = c.tiles.tri("skin_sick", P, c.N, 0.35); k1, _ = wrinkle(P, 0.030, 4, (0.6, 1, 1)); k2, _ = wrinkle(P, 0.011, 6); lim = limb(c, "upperarm", "forearm", reach=0.03); strand = noise(P, (0.10, 0.010, 0.022), 15) * limb(c, "neck", reach=0.05); hands = limb(c, "hand", reach=0.03); joint_ = 0.0
    for j in d.joint_pts: joint_ = np.maximum(joint_, sstep(0.060, 0.02, np.linalg.norm(P - j, axis=1)))
    kn = np.abs(noise(P, (0.05, 0.05, 0.011), 21)); return 0.0011 * k1 + 0.0005 * k2 + 0.0004 * t + 0.0012 * strand + joint_ * 0.0016 * kn + 0.0007 * hands * k2 + vein_h(d.veins, c, 0.80) + scar_h(d.scars, c)


def crawler_look(c):
    P = c.P; d = c.part.foe; a, t = c.tiles.tri("skin_sick", P, c.N, 0.45); b, t2 = c.tiles.tri("skin_burn", P, c.N, 0.3); f = fbm(P, 0.22, 1, 4); f2 = fbm(P, 0.06, 2, 3); cv = np.clip(curve_of(c, 0.014) * 6, -1, 1); fore = limb(c, "forearm", reach=0.16); hand_ = limb(c, "hand", reach=0.10)
    col = tone(a, (0.60, 0.535, 0.47)); col = mix(col, tone(a, (0.47, 0.45, 0.44)), sstep(-0.05, 0.4, f)); col = mix(col, tone(b, (0.50, 0.30, 0.265)), 0.45 * sstep(0.1, 0.5, f2)); col = mix(col, tone(a, (0.38, 0.315, 0.29)), 0.55 * fore); col = mix(col, tone(b, (0.205, 0.155, 0.145)), 0.85 * hand_); red = 0
    for j in d.joint_pts: red = np.maximum(red, sstep(0.085, 0.03, np.linalg.norm(P - j, axis=1)))
    col = mix(col, (0.50, 0.28, 0.25), 0.40 * red); col = col * (1 + np.where(cv > 0, 0.26, 0.55) * cv)[:, None]; ve = near_of(d.veins, c); col = mix(col, (0.33, 0.25, 0.36), 0.55 * ve); col = mix(col, (0.55, 0.33, 0.30), 0.65 * near_of(d.scars, c, 1.8)); col = mix(col, (0.28, 0.09, 0.08), 0.8 * near_of(d.scars, c, 0.5))
    pads = np.clip(c.h / 0.0016, 0, 1); col = col * (0.80 + 0.22 * pads)[:, None]; mo = m_(c, "mouth"); so = m_(c, "socket"); col = mix(col, (0.20, 0.055, 0.05), mo); col = mix(col, (0.26, 0.12, 0.115), 0.85 * so); q = P - np.array(d.H, F32); ins = sstep(0.056, 0.040, np.abs(q[:, 1])) * sstep(0.0, 0.03, q[:, 0]) * sstep(0.150, 0.130, q[:, 0]) * sstep(0.15, 0.45, c.N[:, 2]) * sstep(-0.10, -0.125, q[:, 2]) * sstep(-0.215, -0.20, q[:, 2]); col = mix(col, (0.235, 0.060, 0.055), 0.9 * ins); mo = np.maximum(mo, ins); lip = np.exp(-((P - np.array(d.H + V((0.10, 0, -0.12)), F32)) ** 2 @ np.array([1, 1, 1.6], F32)) / 0.0065); col = mix(col, (0.33, 0.14, 0.13), 0.50 * lip); shut = sstep(0.027, 0.014, np.linalg.norm(P - np.array(d.H + V((0.120, -0.036, 0.0)), F32), axis=1)); col = mix(col, (0.42, 0.24, 0.23), 0.6 * shut)
    col = grime(c, col, 0.22, (0.33, 0.27, 0.205), 0.5); col = col * (0.45 + 0.55 * c.ao)[:, None]; return np.clip(col, 0, 1), np.clip(0.55 - 0.04 * t - 0.15 * mo + 0.15 * hand_, 0.25, 0.9), 0.0, None, 0.8 + 0.2 * pads


def bloater_h(c):
    P = c.P; d = c.part.foe; sac = m_(c, "sac"); _, t = c.tiles.tri("skin_sick", P, c.N, 0.40); k1, _ = wrinkle(P, 0.055, 4); k2, _ = wrinkle(P, 0.016, 6); _, tb = c.tiles.tri("skin_burn", P, c.N, 0.3); th = m_(c, "throat"); wart = np.zeros(len(P), F32); a, _, w = cells(P, 0.045, 33); wart = (w > 0.62) * sstep(0.30, 0.05, a) * 0.0055 * (1 - sac)
    fold = np.sin(P[:, 2] * 95 + 5 * noise(P, 0.2, 3)) * limb(c, "neck", "spine_02", reach=0.05) * 0.0016; return (0.0016 * k1 + 0.0008 * k2 + 0.0008 * t) * (1 - sac) + wart + fold * (1 - sac) + sac * (0.0004 * tb + 0.0016 * noise(P, 0.03, 9)) + vein_h(d.veins, c, 0.75) + scar_h(d.scars, c) + th * 0.0012 * noise(P, 0.025, 7)


def bloater_look(c):
    P = c.P; d = c.part.foe; sac = m_(c, "sac"); a, t = c.tiles.tri("skin_sick", P, c.N, 0.45); b, t2 = c.tiles.tri("skin_burn", P, c.N, 0.35); f = fbm(P, 0.28, 1, 4); f2 = fbm(P, 0.08, 2, 3); cv = np.clip(curve_of(c, 0.022) * 7, -1, 1); by = c.bone; bel = limb(c, "spine_01", reach=0.10); low = sstep(1.15, 0.75, P[:, 2])
    col = tone(a, (0.475, 0.455, 0.335)); col = mix(col, tone(a, (0.385, 0.40, 0.33)), sstep(-0.1, 0.4, f)); col = mix(col, tone(b, (0.47, 0.265, 0.22)), 0.55 * sstep(0.0, 0.45, f2)); col = mix(col, tone(a, (0.60, 0.545, 0.42)), 0.42 * bel * (1 - low)); col = mix(col, tone(b, (0.42, 0.25, 0.265)), 0.35 * low * bel); ds = np.full(len(P), 9.0, F32)
    for p, r_, _, _ in d.sacs: ds = np.minimum(ds, np.linalg.norm(P - np.array(p, F32), axis=1) - r_)
    col = mix(col, tone(b, (0.47, 0.20, 0.17)), 0.60 * sstep(0.075, 0.0, ds) * (1 - sac)); th = m_(c, "throat"); col = mix(col, tone(b, (0.55, 0.36, 0.24)), 0.55 * th); ve = near_of(d.veins, c); col = mix(col, (0.30, 0.20, 0.29), 0.62 * ve * (1 - sac)); col = mix(col, (0.55, 0.36, 0.30), 0.6 * near_of(d.scars, c, 1.8)); col = mix(col, (0.27, 0.09, 0.08), 0.8 * near_of(d.scars, c, 0.5)); col = col * (1 + np.where(cv > 0, 0.20, 0.45) * cv)[:, None]
    # ---- a sac: skin stretched thin over what is in it; dark and red at its foot, lit from within at its crown, no two as ripe
    core = 0.6 * sac * limb(c, "neck", reach=0.01); ripe = np.full(len(P), 0.75, F32); g = np.random.default_rng(3); near = np.full(len(P), 9.0, F32)
    for p, r_, _, w in d.sacs: q = P - np.array(p, F32); l = np.linalg.norm(q, axis=1); core = np.maximum(core, sstep(0.05, 1.10, (q @ np.array(w, F32)) / (r_ * 1.1)) * (l < r_ * 1.6)); ripe = np.where(l / r_ < near, g.uniform(0.35, 1.0), ripe); near = np.minimum(near, l / r_)
    cap = np.exp(-(np.abs(noise(P, 0.040, 41) + 0.3 * noise(P, 0.013, 42)) / 0.045) ** 2) * sstep(-0.3, 0.3, noise(P, 0.07, 43)); clot = sstep(0.15, 0.55, fbm(P, 0.045, 44, 3)); s_ = np.clip((0.15 + 0.95 * core * ripe) * (1 - 0.45 * clot), 0, 1); sc = mix((0.245, 0.098, 0.058), (0.40, 0.235, 0.070), sstep(0.05, 0.45, s_)); sc = mix(sc, (0.62, 0.50, 0.17), sstep(0.45, 0.95, s_)); sc = mix(sc, (0.27, 0.085, 0.050), 0.70 * np.maximum(cap, 0.8 * ve)); col = mix(col, sc, sac)
    em = np.array([0.80, 0.52, 0.08], F32) * (s_ ** 2.6 * sac * 0.30 * (1 - 0.6 * cap))[:, None]; gl = sstep(0.05, 0.0, ds) * (1 - sac); em = em + np.array([0.30, 0.14, 0.03], F32) * (gl * 0.10)[:, None]
    pads = np.clip(c.h / 0.0026, 0, 1); col = col * (0.80 + 0.22 * pads)[:, None]; mo = m_(c, "mouth"); so = m_(c, "socket"); col = mix(col, (0.20, 0.075, 0.045), mo); col = mix(col, (0.27, 0.13, 0.10), 0.85 * so); drool = np.exp(-((P[:, 1]) / 0.05) ** 2) * sstep(1.55, 1.80, P[:, 2]) * sstep(0.12, 0.2, P[:, 0]) * sstep(0.0, 0.4, noise(P, (0.03, 0.018, 0.20), 5)); col = mix(col, (0.55, 0.50, 0.20), 0.5 * drool)
    col = grime(c, col, 0.32, (0.33, 0.275, 0.205), 0.6); col = col * (0.48 + 0.52 * c.ao)[:, None]; ro = 0.58 - 0.04 * t - 0.30 * sac - 0.25 * drool - 0.18 * mo - 0.10 * th; return np.clip(col, 0, 1), np.clip(ro, 0.2, 0.92), 0.0, em, 0.8 + 0.2 * pads


def bare(c):
    """where the mange has taken the coat: 0 fur, 1 skin"""
    P = c.P; rib = np.exp(-((P[:, 0] - 0.10) / 0.20) ** 2) * sstep(0.06, 0.10, np.abs(P[:, 1])); return sstep(0.02, 0.16, fbm(P, 0.17, 51, 4) - 0.10 + 0.24 * rib + 0.22 * limb(c, "tail", reach=0.03) + 0.12 * sstep(0.86, 0.95, P[:, 0]))


def lie(c):
    """fur's way: hairs along the body, down the legs"""
    P = c.P; leg = limb(c, "forearm", "paw", "shin", "foot", "upperarm", "thigh", reach=0.05); q = P + 0.012 * np.stack([noise(P, 0.05, 61), noise(P, 0.05, 62), noise(P, 0.05, 63)], 1); a = noise(q, (0.030, 0.0042, 0.0050), 64) * 0.7 + noise(q, (0.016, 0.0024, 0.003), 66) * 0.5; b = noise(q, (0.0045, 0.0045, 0.030), 65) * 0.7 + noise(q, (0.0026, 0.0026, 0.016), 67) * 0.5; clump = noise(q, (0.06, 0.016, 0.018), 68); return a * (1 - leg) + b * leg, clump


def dog_h(c):
    P = c.P; d = c.part.foe; b = bare(c); fu, cl = lie(c); k1, _ = wrinkle(P, 0.022, 4); k2, _ = wrinkle(P, 0.0075, 6); fur = (1 - b) * (1 - m_(c, "mouth")) * (1 - m_(c, "nose")) * (1 - m_(c, "earin")); return fur * (0.0026 + 0.0015 * fu + 0.0016 * cl) + b * (0.0010 * k1 + 0.0004 * k2) + 0.0006 * m_(c, "nose") * k2 + vein_h(d.veins, c, 0.8) * b + scar_h(d.scars, c)


def dog_look(c):
    P = c.P; d = c.part.foe; b = bare(c); fu, cl = lie(c); a, t = c.tiles.tri("fur_mangy", P, c.N, 0.40); s_, t2 = c.tiles.tri("skin_sick", P, c.N, 0.30); r_, _ = c.tiles.tri("skin_burn", P, c.N, 0.22); f = fbm(P, 0.2, 1, 4); cv = np.clip(curve_of(c, 0.010) * 6, -1, 1); up = sstep(-0.5, 0.75, c.N[:, 2] + 0.5 * f)
    legd = sstep(0.50, 0.15, P[:, 2]); fur = mix((0.43, 0.345, 0.235), (0.235, 0.185, 0.14), up); fur = mix(fur, (0.175, 0.14, 0.115), np.clip(0.60 * legd + 0.65 * sstep(0.84, 0.98, P[:, 0]), 0, 0.85)); fur = tone(a, (0.34, 0.27, 0.19)) * 0.30 + fur * 0.70; fur = fur * (1 + 0.34 * np.clip(fu, -1, 1) + 0.18 * cl)[:, None]
    skin = tone(s_, (0.50, 0.375, 0.325)); skin = mix(skin, tone(r_, (0.46, 0.245, 0.205)), 0.65 * sstep(0.0, 0.4, fbm(P, 0.06, 5, 3))); skin = mix(skin, (0.26, 0.215, 0.215), 0.45 * sstep(0.05, 0.4, fbm(P, 0.10, 8, 3))); skin = mix(skin, (0.33, 0.24, 0.32), 0.5 * near_of(d.veins, c)); col = mix(fur, skin, b); edge_ = b * (1 - b) * 4; col = mix(col, (0.37, 0.215, 0.165), 0.35 * edge_)
    col = col * (1 + np.where(cv > 0, 0.22, 0.50) * cv)[:, None]; col = mix(col, (0.52, 0.27, 0.23), 0.70 * near_of(d.scars, c, 1.7)); col = mix(col, (0.26, 0.075, 0.065), 0.8 * near_of(d.scars, c, 0.5)); mo = m_(c, "mouth"); col = mix(col, (0.27, 0.085, 0.08), mo); col = mix(col, (0.065, 0.055, 0.055), m_(c, "nose")); col = mix(col, (0.36, 0.215, 0.18), 0.85 * m_(c, "earin")); so = m_(c, "socket"); col = mix(col, (0.12, 0.075, 0.065), 0.9 * so); H = np.array(d.H, F32); lip = np.exp(-(((P[:, 2] - H[2] + 0.072 + 0.10 * (P[:, 0] - H[0] - 0.05)) / 0.012) ** 2)) * sstep(H[0] + 0.02, H[0] + 0.06, P[:, 0]); col = mix(col, (0.10, 0.065, 0.06), 0.75 * lip)
    foam = 0; col = grime(c, col, 0.16, (0.36, 0.295, 0.215), 0.45); col = col * (0.42 + 0.58 * c.ao)[:, None]; ro = 0.88 * (1 - b) + 0.60 * b; ro = ro * (1 - m_(c, "nose")) + 0.35 * m_(c, "nose"); ro = ro * (1 - mo) + 0.35 * mo; return np.clip(col, 0, 1), np.clip(ro, 0.25, 0.95), 0.0, None, np.clip(0.82 + 0.18 * np.clip(fu, -1, 1), 0, 1)


def tuft_look(c): f = noise(c.P, 0.004, 3); return np.clip(np.array(c.info["dye"], F32) * (0.85 + 0.35 * f)[:, None] * (0.55 + 0.45 * c.ao)[:, None], 0, 1), 0.92, 0.0, None, 1.0
def flesh_look(c): f = fbm(c.P, 0.03, 3); return np.clip(np.array([0.42, 0.17, 0.14], F32) * (1 + 0.3 * f)[:, None] * (0.5 + 0.5 * c.ao)[:, None], 0, 1), 0.32, 0.0, None, 1.0


SKIN = {"Brute": (brute_h, brute_look), "Crawler": (crawler_h, crawler_look), "Bloater": (bloater_h, bloater_look), "Dog": (dog_h, dog_look)}
BODY = {"Brute": (11500, 0.012), "Crawler": (14500, 0.0062), "Bloater": (11500, 0.009), "Dog": (11500, 0.0055)}          # (the body's triangles, the grid it is cut from)
HIDE = {"Brute": 0.07, "Crawler": 0.03, "Bloater": 0.055, "Dog": 1}
SPREAD = {"Brute": 0.17, "Crawler": 0.055, "Bloater": 0.12, "Dog": 0.055}


# ================================================================================================ put together
def assemble(d):
    """the parts as one mesh on the armature, unwrapped: sets rig.ob, rig.arm, d.W (points x bones), d.face_part"""
    tr, vx = BODY[d.name]; d.joint_pts = [np.array(d.h(n), F32) for n in d.rig.order if n.startswith("forearm")]; body = F.body(d.f, tr if not DRAFT else tr // 2, vx * (1.6 if DRAFT else 1), "skin"); body.foe = d; PARTS[d.name](d)
    # (what the cloth hides is taken from the body)
    covers = [(p.info["cut"], p.only) for p in d.parts if p.info.get("cut")]
    if covers:
        P = F.verts(body.ob); hid = np.zeros(len(P), bool); nb = d.f.nearest(P, "bone"); ks = list(nb); own = np.argmin([nb[k] for k in ks], 0)
        for c, o in covers: hid |= (c(P) < -HIDE[d.name]) & np.array([o({"bone": k}) for k in ks])[own]
        import bmesh
        bm = bmesh.new(); bm.from_mesh(body.ob.data); bm.verts.ensure_lookup_table(); fs = [f for f in bm.faces if all(hid[v.index] for v in f.verts)]; bmesh.ops.delete(bm, geom=fs, context="FACES"); bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS"); bm.to_mesh(body.ob.data); bm.free(); F.log("hidden", len(fs), "faces taken away")
    d.parts.insert(0, body); bones = d.rig.order; par = d.rig.parent; ix = {b: i for i, b in enumerate(bones)}; Wb = F.skin_weights(body, bones, par, SPREAD[d.name], 0.012 if d.name in ("Dog", "Crawler") else 0.03)
    if getattr(d, "hard", False): Wb = np.eye(len(bones), dtype=F32)[Wb.argmax(1)]          # (a machine: nothing of it bends)
    for i, p in enumerate(d.parts):
        n = len(p.ob.data.vertices); p.foe = d
        if i == 0: W = Wb
        elif callable(p.hold): W = p.hold(F.verts(p.ob), ix)          # (a hose: its hold by its own rule)
        elif p.hold in ("follow", "field"): W = F.follow(p, body.ob, Wb) if not covers or p.hold == "follow" else F.skin_weights(p, bones, par, SPREAD[d.name], 0.03)
        else: W = np.zeros((n, len(bones)), F32); W[:, ix[p.hold]] = 1
        if p.info.get("rigid"): W = np.repeat(W.mean(0, keepdims=True), n, 0); W = F.top_few(W)
        for j in np.nonzero(W.max(0) > 0)[0]:
            g = p.ob.vertex_groups.new(name=bones[j])
            for v in np.nonzero(W[:, j] > 0)[0]: g.add([int(v)], float(W[v, j]), "REPLACE")
        a = p.ob.data.attributes.new("part", "INT", "FACE"); a.data.foreach_set("value", np.full(len(p.ob.data.polygons), i, np.int32))
        if p.paint in ("rust", "steel", "leather"): p.info["edges"] = F.sharp_edges(p.ob)
    tris = {p.paint: 0 for p in d.parts}
    for p in d.parts: p.ob.data.calc_loop_triangles(); tris[p.paint] += len(p.ob.data.loop_triangles)
    ob = F.merge([p.ob for p in d.parts]); ob.modifiers.clear(); ob.modifiers.new("t", "TRIANGULATE"); F.applied(ob); ob.name = ob.data.name = "SK_" + PRE + d.name
    for m in list(ob.modifiers): ob.modifiers.remove(m)
    me = ob.data; me.materials.clear(); me.materials.append(bpy.data.materials.new("M_" + PRE + d.name)); me.polygons.foreach_set("material_index", np.zeros(len(me.polygons), np.int32)); fp = np.empty(len(me.polygons), np.int32); me.attributes["part"].data.foreach_get("value", fp); d.face_part = fp
    # ---- the face and the hands larger on the map, what is seldom seen smaller
    C = np.empty(len(me.polygons) * 3, F32); me.polygons.foreach_get("center", C); C = C.reshape(-1, 3); N = np.empty(len(me.polygons) * 3, F32); me.polygons.foreach_get("normal", N); N = N.reshape(-1, 3); H = np.array(getattr(d, "head_at", getattr(d, "H", (0, 0, 9))), F32); s = {"Brute": 0.26, "Crawler": 0.20, "Bloater": 0.22, "Dog": 0.24}.get(d.name, getattr(d, "face_r", 0.2)); big = np.ones(len(C), F32) + 0.9 * sstep(s * 1.25, s * 0.9, np.linalg.norm(C - H, axis=1)); big *= 1 - 0.35 * sstep(-0.6, -0.95, N[:, 2]) * (C[:, 2] < 0.05); F.unwrap(ob, 62, 0.0012, big)
    arm = bpy.data.objects.new("Armature", bpy.data.armatures.new("Armature")); bpy.context.scene.collection.objects.link(arm); bpy.context.view_layer.objects.active = arm; bpy.ops.object.mode_set(mode="EDIT")
    for n in bones:
        e = arm.data.edit_bones.new(n); e.head = d.rig.head[n]; e.tail = d.rig.head[n] + V((0, 0.08, 0)); e.roll = 0.0
        if par[n]: e.parent = arm.data.edit_bones[par[n]]
    bpy.ops.object.mode_set(mode="OBJECT"); ob.parent = arm; m = ob.modifiers.new("Armature", "ARMATURE"); m.object = arm
    for pb in arm.pose.bones: pb.rotation_mode = "QUATERNION"
    d.rig.ob, d.rig.arm = ob, arm; me.calc_loop_triangles(); d.rig.tris = len(me.loop_triangles); d.co = F.verts(ob); names = {g.index: ix[g.name] for g in ob.vertex_groups}; W = np.zeros((len(d.co), len(bones)), F32)
    for v in me.vertices:
        for g in v.groups: W[v.index, names[g.group]] = g.weight
    d.W = W / W.sum(1, keepdims=True); F.log(d.name, "triangles", d.rig.tris, tris, "bones", len(bones)); return ob


def paint(d):
    painters = dict(F.PAINT); painters.update(skin=SKIN[d.name], tuft=(F.bone_h, tuft_look), flesh=(F.bone_h, flesh_look)); os.makedirs(TEX, exist_ok=True); return F.bake(d.rig.ob, d.face_part, d.parts, painters, SIZE, os.path.join(TEX, "T_" + PRE + d.name), TILES, 1024 if SIZE > 1024 else 512)


# ================================================================================================ how they move
import foeclips32 as C
def limbs2(d, ball):
    h = d.h; k = lambda key, u, lo, e, piv, free, home=None: C.Limb(key, u, lo, e, piv, free, home); out = []
    for s, y in SIDES: out += [k("a" + s, "upperarm_" + s, "forearm_" + s, "hand_" + s, h("hand_" + s), True), k("l" + s, "thigh_" + s, "shin_" + s, "foot_" + s, (h("foot_" + s).x + ball, h("foot_" + s).y + 0.02 * y, 0.02), False)]
    return out


def brute_moves(d):
    C.setup(d, limbs2(d, 0.325), [("spine_01", 0.30), ("spine_02", 0.35), ("spine_03", 0.35)]); w = lambda f: C.swing(d, f); s_, c_ = math.sin, math.cos
    d.base = {"pel": (-0.02, 0, -0.07), "pelr": (0, 4, 0), "sp": (0, 7, 0), "nk": (0, -11, 0), "hd": (0, -4, 0), "al.b": (0.20, 0.33, -0.80), "ar.b": (0.17, -0.40, -0.86), "ll.w": (0.06, 0.04, 0), "lr.w": (-0.08, -0.04, 0), "ll.r": (0, 0, 8), "lr.r": (0, 0, -10), "fing": 6, "jaw": 3}; Q = {}
    Q["Idle"] = (4.0, w(lambda a: {"pel": (0.008 * s_(a), 0.030 * s_(a), -0.012 * (1 - c_(2 * a)) / 2), "pelr": (1.2 * s_(a), 0, 1.5 * s_(a)), "sp": (-1.5 * s_(a), 1.8 * s_(2 * a), 2.0 * s_(a)), "nk": (0, -1.4 * s_(2 * a - 0.5), 9 * s_(a) * abs(s_(a))), "hd": (3 * s_(a), -1.5 * s_(2 * a - 0.9), 4 * s_(a)), "jaw": 4 * (1 + s_(2 * a - 1.57)), "al.b": (0.012 * s_(2 * a), 0.02 * s_(2 * a - 0.6), 0.012 * s_(2 * a)), "ar.b": (0.010 * s_(a), -0.012 * s_(2 * a - 0.6), 0.010 * s_(2 * a)), "fing": 7 * s_(2 * a)}), True)
    fw, sw = C.biped(d, 1.10, 1.40, 0.62, 0.17, (30, 46), -12, 0.035, 0.075, 5, 6, 8, {"al": (0.24, 0.03, 0.10, 0.03), "ar": (0.14, 0.02, 0.05, 0.05, (0.05, -0.04, 0.09))}, x0=0.06, drop=0.075, nod=2.5); Q["Walk"] = (1.40, fw, True, sw)
    fr, sr = C.biped(d, 3.10, 0.84, 0.40, 0.30, (34, 78), -12, 0.060, 0.05, 20, 9, 13, {"al": (0.40, 0.03, 0.22, 0.02, (0.10, 0.04, 0.16)), "ar": (0.22, 0.02, 0.10, 0.04, (0.14, -0.10, 0.30))}, x0=0.0, drop=0.145, nod=4, run=True); Q["Run"] = (0.84, fr, True, sr)
    Q["Attack1"] = (1.80, [(0, {}), (0.26, {"ar.b": (0.42, -0.72, 0.10), "ar.p": (0, -0.3, 0.2)}), (0.50, {"pel": (-0.13, 0, -0.03), "pelr": (0, -8, -14), "sp": (0, -20, -26), "nk": (0, 12, 22), "hd": (0, 4, 8), "ar.b": (-0.20, -0.30, 0.90), "ar.p": (0, -0.8, 0.0), "al.b": (0.62, 0.20, -0.42), "jaw": 16, "ll.w": (0.10, 0.04, 0.10), "lr.h": 0}),
        (0.64, {"pel": (-0.13, 0, -0.01), "sp": (0, -24, -28), "ar.b": (-0.27, -0.24, 0.90), "ll.w": (0.36, 0.06, 0.16)}), (0.86, {"pel": (0.34, 0.06, -0.26), "pelr": (0, 24, 16), "sp": (0, 42, 14), "nk": (0, -26, -10), "hd": (0, -8, 0), "ar.b": (0.90, 0.16, 0.02), "al.b": (-0.20, 0.55, -0.62), "jaw": 30, "ll.w": (0.52, 0.08, 0), "lr.h": 34}), (1.06, {"pel": (0.35, 0.06, -0.28), "pelr": (0, 24, 15), "sp": (0, 43, 13), "ar.b": (0.90, 0.16, 0.02), "ll.w": (0.52, 0.08, 0), "lr.h": 34, "jaw": 26}), (1.46, {"ar.b": (0.55, -0.45, -0.60), "ll.w": (0.30, 0.06, 0.08), "ar.p": (0, 0, 0)}), (1.80, {})], False)
    Q["Attack2"] = (1.60, [(0, {}), (0.42, {"pel": (-0.10, -0.06, -0.10), "pelr": (0, 2, -24), "sp": (6, 0, -40), "nk": (0, 0, 40), "hd": (0, 0, 14), "ar.b": (-0.46, -0.80, 0.02), "ar.p": (0, 0, 0.5), "al.b": (0.60, 0.30, -0.35), "jaw": 10}), (0.52, {"pelr": (0, 2, -26), "sp": (6, 0, -43), "ar.b": (-0.50, -0.78, 0.05)}), (0.72, {"pel": (0.14, 0.02, -0.14), "pelr": (0, 12, 10), "sp": (-4, 18, 16), "nk": (0, -14, -14), "hd": (0, 0, -4), "ar.b": (0.93, -0.12, -0.06), "al.b": (-0.25, 0.70, -0.40), "jaw": 30, "lr.h": 22}),
        (0.90, {"pel": (0.12, 0.08, -0.12), "pelr": (0, 10, 26), "sp": (-6, 14, 40), "nk": (0, -8, -36), "ar.b": (0.60, 0.66, -0.04), "al.b": (-0.40, 0.66, -0.35), "jaw": 20, "lr.h": 34}), (1.05, {"pelr": (0, 10, 27), "sp": (-6, 14, 42), "ar.b": (0.50, 0.72, -0.12), "lr.h": 32}), (1.60, {})], False)
    r_ = [(0, {}), (0.35, {"pel": (0.02, 0, -0.16), "pelr": (0, 12, 0), "sp": (0, 26, 0), "nk": (0, 8, 0), "hd": (0, 10, 0), "al.b": (0.40, 0.30, -0.66), "jaw": 0}), (0.80, {"pel": (0.02, 0, -0.05), "pelr": (0, -6, 0), "sp": (0, -24, 0), "nk": (0, -20, 0), "hd": (0, -20, 0), "al.b": (0.05, 0.86, -0.36), "ar.b": (0.02, -0.80, -0.52), "jaw": 38, "fing": -22})]
    r_ += [(0.95 + 0.14 * i, {"nk": (0, -20, 7 * (-1) ** i), "hd": (6 * (-1) ** i, -20, 5 * (-1) ** i), "sp": (0, -24 + 2 * (-1) ** i, 2.5 * (-1) ** i)}) for i in range(6)] + [(1.80, {"pel": (0.02, 0, -0.05), "pelr": (0, -5, 0), "al.b": (0.08, 0.84, -0.38), "ar.b": (0.04, -0.78, -0.54), "jaw": 36, "fing": -20}), (2.50, {})]; Q["Roar"] = (2.50, r_, False)
    Q["Hit"] = (0.60, [(0, {}), (0.10, {"pel": (-0.12, -0.03, -0.09), "pelr": (4, -8, 8), "sp": (6, -14, 18), "nk": (0, 10, 14), "hd": (8, 10, 10), "al.b": (0.36, 0.52, -0.52), "ar.b": (0.26, -0.42, -0.80), "jaw": 22}), (0.24, {"pel": (-0.08, -0.02, -0.12), "sp": (2, 4, 8), "jaw": 12}), (0.60, {})], False)
    Q["Death"] = (3.00, [(0, {}), (0.22, {"pel": (-0.16, 0, -0.06), "pelr": (0, -10, 10), "sp": (4, -18, 18), "nk": (0, -6, 10), "hd": (0, -14, 8), "al.b": (0.40, 0.60, -0.40), "jaw": 30, "fall": 0}), (0.70, {"pel": (-0.05, 0.02, -0.42), "pelr": (4, 8, 4), "sp": (6, 18, 4), "nk": (0, 16, 0), "hd": (0, 16, 0), "al.b": (0.25, 0.30, -0.80), "ll.w": (-0.10, 0.06, 0), "lr.w": (-0.30, -0.06, 0), "ll.h": 30, "lr.h": 40, "jaw": 14, "fall": 0.0}),
        (1.05, {"pel": (0.10, 0.04, -0.72), "pelr": (4, 14, 2), "sp": (8, 24, 0), "nk": (0, 20, 0), "hd": (0, 14, 0), "al.b": (0.45, 0.35, -0.60), "ll.w": (-0.34, 0.06, 0.03), "lr.w": (-0.50, -0.06, 0.03), "ll.h": 62, "lr.h": 66, "fall": 0.7}), (1.50, {"pel": (0.42, 0.08, -0.82), "pelr": (-4, 48, -4), "sp": (2, 22, -4), "nk": (0, 0, 14), "hd": (0, 0, 14), "al.b": (0.72, 0.42, 0.10), "ar.b": (0.52, -0.62, -0.25), "ll.w": (-0.55, 0.08, 0.05), "lr.w": (-0.66, -0.10, 0.05), "ll.h": 84, "lr.h": 88, "fall": 1}),
        (1.74, {"pel": (0.66, 0.10, -0.92), "pelr": (-6, 86, -8), "sp": (0, 0, -4), "nk": (0, -10, 26), "hd": (0, -14, 28), "al.b": (0.35, 0.62, 0.42), "ar.b": (0.10, -0.62, 0.52), "ll.w": (-0.78, 0.18, 0.05), "lr.w": (-0.84, -0.20, 0.05), "ll.h": 112, "lr.h": 116, "jaw": 20, "fall": 1}), (1.90, {"pelr": (-6, 83, -8), "sp": (0, -4, -4), "fall": 1}), (2.10, {"pelr": (-6, 86, -8), "sp": (0, 0, -4), "nk": (0, -8, 28), "hd": (0, -10, 32), "al.b": (0.33, 0.62, 0.44), "ll.w": (-0.82, 0.20, 0.05), "lr.w": (-0.88, -0.22, 0.05), "fall": 1}), (3.00, {"pel": (0.68, 0.10, -0.92), "pelr": (-6, 87, -8), "jaw": 8, "ll.h": 116, "lr.h": 118, "fall": 1})], False, None, True)
    slab = np.nonzero(d.own == "hand_r")[0]; d.blows = {"Attack1": ("ground", slab, 0.6, 1.1), "Attack2": ("cross", slab, 0.55, 1.0)}; return Q


def bloater_moves(d):
    C.setup(d, limbs2(d, 0.21), [("spine_01", 0.30), ("spine_02", 0.35), ("spine_03", 0.35)], soft=[("belly", "spine_01"), ("throat", "neck")]); w = lambda f: C.swing(d, f); s_, c_ = math.sin, math.cos
    d.soft_rules = [("belly", "spine_01", 2.6, 0.22, (0.55, 0.8, 1.0), 0.06), ("throat", "neck", 4.0, 0.25, (0.5, 0.6, 0.8), 0.022)]
    d.base = {"pel": (-0.03, 0, -0.035), "pelr": (0, -3, 0), "sp": (0, 1, 0), "nk": (0, 3, 0), "hd": (0, 0, 0), "ll.w": (0.03, 0.04, 0), "lr.w": (-0.03, -0.04, 0), "ll.r": (0, 0, 14), "lr.r": (0, 0, -14), "al.b": (0.34, 0.62, -0.68), "ar.b": (0.30, -0.60, -0.72), "belly": (0, 0, 0), "throat": (0, 0, 0), "jaw": 3, "fing": 8}; Q = {}
    Q["Idle"] = (3.2, w(lambda a: {"pel": (0, 0.022 * s_(a), -0.008 * (1 - c_(2 * a)) / 2), "pelr": (1.5 * s_(a), 0, 0), "sp": (-2 * s_(a), -2.2 * s_(2 * a), 1.5 * s_(a)), "nk": (0, 2.0 * s_(2 * a - 0.4), 5 * s_(a)), "hd": (4 * s_(a - 0.6), 1.5 * s_(2 * a), 6 * s_(a - 0.3)), "belly": (0.020 * s_(2 * a), 0, 0.012 * s_(2 * a)), "throat": (0.014 * s_(2 * a - 1.2), 0, 0.004 * s_(2 * a - 1.2)), "jaw": 3 + 3 * s_(2 * a - 1.2), "al.b": (0.02 * s_(2 * a - 0.4), 0.03 * s_(2 * a), 0.01 * s_(2 * a)), "ar.b": (0.02 * s_(2 * a - 0.8), -0.03 * s_(2 * a), 0.01 * s_(2 * a)), "fing": 8 * s_(2 * a - 1)}), True)
    fw, sw = C.biped(d, 0.72, 1.16, 0.62, 0.10, (22, 36), -10, 0.022, 0.075, -2, 7, 6, {"al": (0.20, 0.03, 0.05, 0.03), "ar": (0.20, 0.03, 0.05, 0.03)}, x0=0.02, drop=0.065, nod=1.5); Q["Walk"] = (1.16, fw, True, sw)
    fr, sr = C.biped(d, 2.20, 0.70, 0.42, 0.17, (30, 66), -10, 0.038, 0.055, 9, 9, 10, {"al": (0.34, 0.03, 0.12, 0.03, (0.02, 0.06, 0.10)), "ar": (0.34, 0.03, 0.12, 0.03, (0.02, -0.06, 0.10))}, x0=0.0, drop=0.115, nod=3, run=True); Q["Run"] = (0.70, fr, True, sr)
    Q["Attack1"] = (1.40, [(0, {}), (0.36, {"pel": (-0.07, -0.04, -0.06), "pelr": (0, -4, -16), "sp": (6, -6, -34), "nk": (0, 4, 34), "ar.b": (-0.35, -0.72, 0.42), "ar.p": (0, 0, 0.4), "al.b": (0.60, 0.45, -0.40), "jaw": 12, "fing": -20}), (0.45, {"sp": (6, -8, -37), "ar.b": (-0.38, -0.70, 0.46)}), (0.62, {"pel": (0.13, 0.02, -0.09), "pelr": (0, 10, 10), "sp": (-4, 20, 16), "nk": (0, -12, -12), "ar.b": (0.95, -0.10, -0.12), "al.b": (-0.10, 0.80, -0.45), "jaw": 26, "fing": 0, "lr.h": 20, "belly": (0.03, 0, -0.01)}), (0.78, {"pelr": (0, 8, 20), "sp": (-6, 22, 34), "nk": (0, -10, -30), "ar.b": (0.60, 0.62, -0.42), "jaw": 16, "lr.h": 26}), (1.40, {})], False)
    Q["Attack2"] = (1.90, [(0, {}), (0.40, {"pel": (-0.03, 0, -0.07), "pelr": (0, 4, 0), "sp": (0, 14, 0), "nk": (0, 10, 0), "hd": (0, 14, 0), "belly": (-0.03, 0, 0.01), "throat": (0.0, 0, 0), "al.b": (0.30, 0.66, -0.62), "ar.b": (0.30, -0.66, -0.62), "jaw": 0}), (0.86, {"pel": (-0.11, 0, -0.03), "pelr": (0, -10, 0), "sp": (0, -20, 0), "nk": (0, -12, 0), "hd": (0, -18, 0), "belly": (0.05, 0, 0.03), "throat": (0.075, 0, 0.012), "al.b": (-0.16, 0.86, -0.40), "ar.b": (-0.16, -0.86, -0.40), "jaw": 0, "fing": -24}),
        (0.96, {"throat": (0.085, 0, 0.016), "sp": (0, -22, 0), "hd": (0, -20, 0), "jaw": 6}), (1.08, {"pel": (0.12, 0, -0.08), "pelr": (0, 10, 0), "sp": (0, 24, 0), "nk": (0, -14, 0), "hd": (0, -18, 0), "belly": (-0.03, 0, 0), "throat": (0.0, 0, 0), "al.b": (-0.35, 0.80, -0.30), "ar.b": (-0.35, -0.80, -0.30), "jaw": 40}), (1.28, {"pel": (0.12, 0, -0.08), "sp": (0, 26, 0), "nk": (0, -14, 0), "hd": (0, -16, 0), "throat": (-0.01, 0, 0), "jaw": 36}), (1.90, {})], False)
    r_ = [(0, {}), (0.34, {"pel": (-0.02, 0, -0.08), "sp": (0, 12, 0), "hd": (0, 12, 0), "jaw": 0, "belly": (-0.03, 0, 0)}), (0.70, {"pel": (-0.05, 0, -0.03), "pelr": (0, -8, 0), "sp": (0, -16, 0), "nk": (0, -10, 0), "hd": (0, -22, 0), "jaw": 40, "throat": (0.05, 0, 0.01), "belly": (0.04, 0, 0.02), "al.b": (0.05, 0.92, -0.25), "ar.b": (0.05, -0.92, -0.25), "fing": -26})] + [(0.84 + 0.11 * i, {"throat": (0.05 - 0.035 * (i % 2), 0, 0.01), "hd": (5 * (-1) ** i, -22, 3 * (-1) ** i), "belly": (0.04 - 0.05 * (i % 2), 0, 0.02 * (-1) ** i)}) for i in range(7)] + [(1.62, {"pelr": (0, -7, 0), "sp": (0, -15, 0), "nk": (0, -10, 0), "jaw": 38, "al.b": (0.08, 0.90, -0.28), "ar.b": (0.08, -0.90, -0.28), "fing": -24}), (2.20, {})]; Q["Roar"] = (2.20, r_, False)
    Q["Hit"] = (0.57, [(0, {}), (0.10, {"pel": (-0.08, 0.02, -0.05), "pelr": (-4, -7, -8), "sp": (-5, 8, -14), "nk": (0, 8, -8), "hd": (0, 12, -10), "al.b": (0.60, 0.40, -0.55), "ar.b": (0.55, -0.42, -0.60), "jaw": 24, "belly": (-0.05, 0, 0)}), (0.24, {"pel": (-0.06, 0.01, -0.06), "sp": (-2, 6, -6), "jaw": 12}), (0.57, {})], False)
    Q["Death"] = (2.80, [(0, {}), (0.24, {"pel": (0.02, 0, -0.08), "sp": (4, 20, 8), "hd": (0, 16, 0), "al.b": (0.62, 0.16, -0.56), "ar.b": (0.62, -0.16, -0.56), "jaw": 26, "belly": (-0.05, 0, 0)}), (0.62, {"pel": (-0.12, 0.03, -0.06), "pelr": (-3, -12, 6), "sp": (-4, -14, 6), "nk": (0, -8, 0), "hd": (0, -16, 6), "al.b": (0.30, 0.86, -0.10), "ar.b": (0.30, -0.86, -0.05), "jaw": 34, "lr.w": (-0.20, -0.06, 0), "ll.h": 0, "fall": 0}),
        (1.02, {"pel": (-0.42, 0.05, -0.48), "pelr": (-3, -34, 8), "sp": (-3, 4, 4), "nk": (0, 8, 0), "hd": (0, 6, 0), "al.b": (0.40, 0.80, 0.0), "ar.b": (0.40, -0.80, 0.05), "ll.w": (0.12, 0.10, 0.0), "lr.w": (-0.06, -0.12, 0.0), "ll.h": -10, "fall": 0.8}), (1.34, {"pel": (-0.52, 0.06, -0.70), "pelr": (-4, -84, 8), "sp": (0, 4, 0), "nk": (0, 2, 0), "hd": (0, -6, 0), "al.b": (-0.14, 0.92, 0.10), "ar.b": (-0.12, -0.90, 0.24), "ll.w": (0.22, 0.16, 0.16), "lr.w": (0.10, -0.20, 0.10), "ll.h": -46, "lr.h": -40, "fall": 1}), (1.50, {"pelr": (-4, -80, 8), "sp": (0, 6, 0), "ll.w": (0.26, 0.17, 0.10), "lr.w": (0.18, -0.21, 0.05), "fall": 1}), (1.74, {"pelr": (-4, -85, 8), "sp": (0, 2, 0), "hd": (0, -10, 24), "al.b": (-0.16, 0.93, 0.08), "ar.b": (-0.14, -0.91, 0.20), "ll.w": (0.28, 0.18, 0.04), "lr.w": (0.24, -0.23, 0.04), "ll.h": -58, "lr.h": -60, "jaw": 24, "belly": (0, 0, -0.03), "fall": 1}), (2.80, {"pelr": (-4, -86, 8), "hd": (0, -8, 34), "jaw": 16, "belly": (-0.02, 0, -0.02), "ll.r": (0, 0, 26), "lr.r": (0, 0, -28), "fall": 1})], False, None, True)
    hand = np.nonzero(np.isin(d.own, ["hand_r", "fingers_r"]))[0]; d.blows = {"Attack1": ("cross", hand, 0.48, 0.8)}; d.spit = ("Attack2", 1.08); return Q


def crawler_moves(d):
    d_ = {"f": "spine_03", "m": "spine_02", "b": "pelvis"}; C.setup(d, [C.Limb(f"{a}{s}", f"upperarm_{a}_{s}", f"forearm_{a}_{s}", f"hand_{a}_{s}", V((d.j[f"palm_{a}_{s}"].x, d.j[f"palm_{a}_{s}"].y, 0.012))) for a in "fmb" for s, _ in SIDES], [("spine_01", 0.35), ("spine_02", 0.35), ("spine_03", 0.30)]); w = lambda f: C.swing(d, f); s_, c_ = math.sin, math.cos; d.soft_rules = []; d.rigid_fall = True
    d.base = {"pel": (0, 0, -0.03), "pelr": (0, 2, 0), "sp": (0, -2, 0), "nk": (0, 0, 0), "hd": (0, -10, 0), "jaw": 4, "fl.w": (0.03, 0.02, 0), "fr.w": (-0.05, -0.02, 0), "ml.w": (-0.03, 0.02, 0), "mr.w": (0.04, -0.01, 0), "bl.w": (0.02, 0, 0), "br.w": (-0.03, 0, 0)}; Q = {}
    Q["Idle"] = (2.8, w(lambda a: {"pel": (0.012 * s_(a), 0.018 * s_(a), 0.010 * s_(2 * a)), "pelr": (1.5 * s_(a), 0.8 * s_(2 * a), 0), "sp": (0, 1.6 * s_(2 * a), 3 * s_(a)), "nk": (8 * s_(a), 4 * s_(2 * a), 14 * s_(a - 0.3)), "hd": (12 * s_(a - 0.8) , 5 * s_(2 * a - 0.8), 10 * s_(a - 0.6)), "jaw": 6 + 5 * s_(3 * a), "fl.w": (0, 0, 0.030 * max(0, s_(a)) ** 4), "fl.h": 5 * max(0, s_(a)) ** 4}), True)
    ph = {"fl": 0.0, "mr": 0.03, "bl": 0.06, "fr": 0.5, "ml": 0.53, "br": 0.56}; bd = lambda amp, dz, lean: (lambda u: {"pel": (0, 0.016 * amp * s_(2 * PI * u), dz + 0.010 * amp * c_(4 * PI * (u - 0.3))), "pelr": (2.5 * amp * s_(2 * PI * u), lean, 3 * amp * c_(2 * PI * u)), "sp": (0, 1.5 * amp * c_(4 * PI * (u - 0.1)), -7 * amp * c_(2 * PI * (u - 0.05))), "nk": (0, -2 * amp * c_(4 * PI * (u - 0.2)) - lean * 0.6, 4 * amp * c_(2 * PI * (u - 0.12))), "hd": (5 * amp * s_(2 * PI * u), 0, 3 * amp * c_(2 * PI * (u - 0.2))), "jaw": 4 * amp})
    f, sp = C.crawl(d, 1.10, 0.62, 0.60, ph, 0.11, (0, 26), -8, 0, bd(1.0, -0.02, 0)); Q["Walk"] = (0.6333, f, True, dict(sp, T=0.6333)); f, sp = C.crawl(d, 1.10, 0.6333, 0.60, ph, 0.11, (0, 26), -8, 0, bd(1.0, -0.02, 0)); Q["Walk"] = (0.6333, f, True, sp)
    f, sp = C.crawl(d, 3.90, 0.30, 0.44, ph, 0.09, (0, 24), -6, 0, bd(1.5, -0.075, 4)); Q["Run"] = (0.30, f, True, sp)
    Q["Attack1"] = (1.20, [(0, {}), (0.34, {"pel": (-0.12, 0, -0.10), "pelr": (0, -20, 0), "sp": (0, -34, 0), "nk": (0, 6, 0), "hd": (0, 14, 0), "fl.m": 1, "fr.m": 1, "fl.b": (0.62, 0.42, 0.62), "fr.b": (0.55, -0.45, 0.66), "fl.r": (0, -30, 0), "fr.r": (0, -30, 0), "jaw": 24, "ml.w": (0.03, 0.03, 0), "mr.w": (0.08, -0.03, 0)}), (0.44, {"pelr": (0, -22, 0), "sp": (0, -37, 0), "fl.b": (0.56, 0.44, 0.70), "fr.b": (0.50, -0.47, 0.72)}), (0.60, {"pel": (0.17, 0, -0.16), "pelr": (0, 4, 0), "sp": (0, -4, 0), "nk": (0, -22, 0), "hd": (0, -8, 0), "fl.m": 1, "fr.m": 1, "fl.b": (0.94, 0.06, -0.22), "fr.b": (0.94, -0.06, -0.24), "fl.r": (0, 20, 0), "fr.r": (0, 20, 0), "jaw": 34}),
        (0.72, {"pel": (0.15, 0, -0.18), "pelr": (0, 7, 0), "sp": (0, 4, 0), "fl.m": 1, "fr.m": 1, "fl.b": (0.70, 0.02, -0.52), "fr.b": (0.70, -0.02, -0.54), "jaw": 24}), (1.02, {"fl.m": 0, "fr.m": 0, "fl.w": (0.05, 0.02, 0.02), "fr.w": (-0.03, -0.02, 0.02)}), (1.20, {})], False)
    Q["Attack2"] = (1.10, [(0, {}), (0.36, {"pel": (-0.22, 0, -0.20), "pelr": (0, 4, 0), "sp": (0, 4, 0), "nk": (0, 10, 0), "hd": (0, -6, 0), "jaw": 2}), (0.44, {"pel": (-0.24, 0, -0.22), "nk": (0, 12, 0)}), (0.58, {"pel": (0.38, 0, 0.00), "pelr": (0, -6, 0), "sp": (0, -12, 0), "nk": (0, -46, 0), "hd": (0, -26, 0), "jaw": 44, "fl.w": (0.22, 0.05, 0.10), "fr.w": (0.14, -0.05, 0.10), "ml.w": (0.0, 0.02, 0.0), "bl.h": 30, "br.h": 30}), (0.66, {"pel": (0.42, 0, -0.06), "pelr": (0, 0, 0), "nk": (0, -48, 0), "hd": (0, -14, 0), "jaw": -6, "fl.w": (0.26, 0.05, 0.0), "fr.w": (0.18, -0.05, 0.0), "bl.h": 34, "br.h": 34}), (0.78, {"pel": (0.34, 0, -0.10), "nk": (14, -36, 14), "hd": (16, -8, 12), "jaw": -6, "fl.w": (0.26, 0.05, 0), "fr.w": (0.18, -0.05, 0)}), (0.88, {"nk": (-10, -26, -12), "hd": (-14, -8, -12), "jaw": 0, "fl.w": (0.16, 0.04, 0.05)}), (1.10, {})], False)
    r_ = [(0, {}), (0.26, {"pel": (0, 0, -0.14), "nk": (0, 12, 0), "jaw": 0}), (0.62, {"pel": (-0.12, 0, -0.06), "pelr": (0, -24, 0), "sp": (0, -36, 0), "nk": (0, -18, 0), "hd": (0, -6, 0), "jaw": 46, "fl.m": 1, "fr.m": 1, "fl.b": (0.28, 0.90, 0.28), "fr.b": (0.28, -0.90, 0.28), "fl.r": (0, -30, 0), "fr.r": (0, -30, 0)})] + [(0.74 + 0.09 * i, {"nk": (10 * (-1) ** i, -18, 8 * (-1) ** i), "hd": (12 * (-1) ** i, -6, 8 * (-1) ** i), "fl.b": (0.28, 0.90, 0.28 + 0.05 * (-1) ** i), "fr.b": (0.28, -0.90, 0.28 - 0.05 * (-1) ** i)}) for i in range(8)] + [(1.44, {"pel": (-0.12, 0, -0.06), "pelr": (0, -23, 0), "sp": (0, -35, 0), "jaw": 44, "fl.m": 1, "fr.m": 1}), (1.76, {"fl.m": 0, "fr.m": 0, "fl.w": (0.05, 0.02, 0.03), "fr.w": (-0.03, -0.02, 0.03)}), (2.00, {})]; Q["Roar"] = (2.00, r_, False)
    Q["Hit"] = (0.50, [(0, {}), (0.09, {"pel": (-0.10, 0.03, -0.12), "pelr": (-8, 4, -6), "sp": (-4, 8, -10), "nk": (0, 16, -14), "hd": (-14, 6, -10), "jaw": 28, "fl.w": (0.03, 0.02, 0.05)}), (0.22, {"pel": (-0.06, 0.02, -0.10), "jaw": 10}), (0.50, {})], False)
    legs = {"fl": (0.36, 0.40, -0.52), "fr": (0.34, -0.42, -0.54), "ml": (0.12, 0.44, -0.60), "mr": (0.05, -0.46, -0.58), "bl": (-0.16, 0.42, -0.58), "br": (-0.24, -0.44, -0.56)}; limp = {"fl": (0.28, 0.74, -0.05), "fr": (0.22, -0.62, -0.42), "ml": (0.05, 0.64, -0.44), "mr": (0.10, -0.77, -0.05), "bl": (-0.15, 0.66, -0.38), "br": (-0.30, -0.70, -0.08)}; g = np.random.default_rng(5); tw = lambda a: {k + ".b": tuple(np.array(v) + a * g.normal(size=3)) for k, v in legs.items()}          # (a forearm is far longer than its upper arm: a wrist nearer than two thirds of the limb puts the elbow in the ground)
    Q["Death"] = (2.40, [(0, {}), (0.16, {"pel": (-0.08, 0, 0.0), "sp": (0, -16, 8), "nk": (0, -20, 0), "jaw": 40}), (0.44, dict({"pel": (-0.04, -0.03, -0.44), "pelr": (10, 4, 6), "sp": (4, 2, 6), "nk": (0, -24, 10), "hd": (0, -16, 0), "jaw": 20, "fall": 0.6}, **{k + ".w": tuple(np.array(d.base[k + ".w"]) + np.array((0, 0.10 if k[1] == "l" else -0.10, 0))) for k in legs}, **{k + ".m": 0 for k in legs})), (0.86, dict({"pel": (-0.02, 0.16, -0.40), "pelr": (-96, 2, 10), "sp": (-10, 6, 4), "nk": (-10, 14, 8), "hd": (0, 6, 0), "jaw": 30, "fall": 1}, **{k + ".m": 0.85 for k in legs}, **{k + ".p": (1.6, -0.9, 0.3) if k[1] == "l" else (0, -1.2, -0.5) for k in legs}, **{k + ".b": (v[0], 0.10, -0.80) if k[1] == "l" else (v[0], -0.42, -0.62) for k, v in legs.items()})),
        (1.16, dict({"pel": (0.0, 0.30, -0.46), "pelr": (-168, 2, 14), "sp": (-6, 4, 6), "nk": (-6, 20, 10), "hd": (0, 0, 14), "jaw": 24, "fall": 1}, **{k + ".m": 1 for k in legs}, **{k + ".p": (0, 2.5 if k[1] == "l" else -2.5, -1.0) for k in legs}, **tw(0.05))), (1.34, dict({"pelr": (-162, 2, 14), "fall": 1}, **tw(0.07))), (1.52, dict({"pelr": (-170, 2, 14), "fall": 1}, **tw(0.05))), (1.70, dict({"fall": 1}, **tw(0.05))), (2.18, dict({"pel": (0.0, 0.32, -0.46), "pelr": (-171, 2, 15), "nk": (-4, 16, 14), "hd": (0, -8, 24), "jaw": 16, "fall": 1}, **{k + ".m": 1 for k in legs}, **{k + ".p": (0, 2.5 if k[1] == "l" else -2.5, -1.0) for k in legs}, **{k + ".b": v for k, v in limp.items()})), (2.40, {})], False, None, True)
    hands = np.nonzero(np.isin(d.own, ["hand_f_l", "hand_f_r"]))[0]; mouth = np.nonzero(np.isin(d.own, ["head", "jaw"]))[0]; d.blows = {"Attack1": ("reach", hands, 0.45, 0.8), "Attack2": ("reach", mouth, 0.45, 0.8)}; return Q


def dog_moves(d):
    P_ = {"fl": ("upperarm_l", "forearm_l", "paw_front_l", d.j["fl"][3]), "fr": ("upperarm_r", "forearm_r", "paw_front_r", d.j["fr"][3]), "rl": ("thigh_l", "shin_l", "foot_l", d.j["rl"][3]), "rr": ("thigh_r", "shin_r", "foot_r", d.j["rr"][3])}; C.setup(d, [C.Limb(k, a, b, c, (p.x + 0.02, p.y, 0.015)) for k, (a, b, c, p) in P_.items()], [("spine_01", 0.5), ("spine_02", 0.5)]); w = lambda f: C.swing(d, f); s_, c_ = math.sin, math.cos
    d.soft_rules = [("tailw", "pelvis", 2.2, 0.25, (0, 120, 160), 14)]
    d.base = {"pel": (0, 0, -0.03), "pelr": (0, 0, 0), "sp": (0, 0, 0), "nk": (0, 8, 0), "hd": (0, -6, 0), "jaw": 0, "tail": (0, 4, 0), "tailw": (0, 0, 0), "ear": 10, "fl.w": (0.02, 0.01, 0), "fr.w": (-0.04, -0.01, 0), "rl.w": (-0.03, 0.015, 0), "rr.w": (0.05, -0.015, 0)}; Q = {}
    Q["Idle"] = (3.0, w(lambda a: {"pel": (0.006 * s_(a), 0.010 * s_(a), 0.005 * s_(3 * a)), "sp": (0, 1.2 * s_(3 * a), 1.5 * s_(a)), "nk": (0, 5 * s_(a) , 12 * s_(a) * abs(s_(a))), "hd": (6 * s_(a - 0.5), 4 * s_(a - 0.8), 12 * s_(a - 0.4) * abs(s_(a - 0.4))), "jaw": 5 + 4 * s_(6 * a), "ear": 10 * s_(2 * a), "tail": (0, 2 * s_(2 * a), 5 * s_(2 * a))}), True)
    Q["Idle"] = (3.0, w(lambda a: {"pel": (0.006 * s_(a), 0.010 * s_(a), 0.005 * s_(3 * a)), "sp": (0, 1.2 * s_(3 * a), 1.5 * s_(a)), "nk": (0, 5 * s_(a), 12 * s_(a) * abs(s_(a))), "hd": (6 * s_(a), 4 * s_(2 * a), 9 * s_(a) * abs(s_(a))), "jaw": 5 + 4 * s_(6 * a), "ear": 10 * s_(2 * a), "tail": (0, 2 * s_(2 * a), 5 * s_(2 * a))}), True)
    ph = {"rl": 0.0, "fl": 0.24, "rr": 0.5, "fr": 0.74}
    f, sp = C.crawl(d, 0.95, 0.80, 0.62, ph, 0.075, (24, 52), -14, 0, lambda u: {"pel": (0, 0.012 * c_(2 * PI * (u - 0.31)), -0.035 + 0.008 * c_(4 * PI * (u - 0.15))), "pelr": (-3 * c_(2 * PI * (u - 0.31)), 0.8 * s_(4 * PI * u), -4 * c_(2 * PI * u)), "sp": (2 * c_(2 * PI * (u - 0.31)), -1.0 * s_(4 * PI * u), 7 * c_(2 * PI * (u - 0.05))), "nk": (0, 9 + 4 * c_(4 * PI * (u - 0.22)), -3 * c_(2 * PI * u)), "hd": (0, -7 - 3 * c_(4 * PI * (u - 0.27)), 0), "tail": (0, 0, 8 * c_(2 * PI * (u - 0.1))), "jaw": 5}, x0={"fl": 0.0, "fr": 0.04, "rl": 0.03, "rr": -0.05}); Q["Walk"] = (0.80, f, True, sp)
    pr = {"rr": 0.0, "rl": 0.10, "fr": 0.44, "fl": 0.55}
    f, sp = C.crawl(d, 5.60, 0.4333, 0.235, pr, {"fl": 0.15, "fr": 0.15, "rl": 0.17, "rr": 0.17}, (22, 74), -16, 0, lambda u: {"pel": (0.03 * s_(2 * PI * (u - 0.05)), 0, -0.055 + 0.035 * c_(2 * PI * (u - 0.88)) + 0.012 * c_(4 * PI * (u - 0.4))), "pelr": (0, 11 * c_(2 * PI * (u - 0.36)), 0), "sp": (0, 19 * c_(2 * PI * (u - 0.93)), 2 * s_(2 * PI * u)), "nk": (0, 6 - 15 * c_(2 * PI * (u - 0.02)), 0), "hd": (0, -8 + 4 * c_(2 * PI * (u - 0.10)), 0), "tail": (0, -26 + 10 * c_(2 * PI * (u - 0.3)), 0), "ear": 24 + 10 * c_(2 * PI * u), "jaw": 12 + 6 * c_(2 * PI * u)}, x0={"fl": 0.02, "fr": 0.06, "rl": 0.07, "rr": 0.0}); Q["Run"] = (0.4333, f, True, sp)
    Q["Attack1"] = (1.00, [(0, {}), (0.28, {"pel": (-0.12, 0, -0.11), "pelr": (0, 6, 0), "sp": (0, 4, 0), "nk": (0, 16, 0), "hd": (0, -12, 0), "jaw": 8, "ear": 46, "tail": (0, -10, 0)}), (0.36, {"pel": (-0.14, 0, -0.12), "nk": (0, 18, 0), "jaw": 14}), (0.48, {"pel": (0.25, 0, 0.0), "pelr": (0, -6, 0), "sp": (0, -6, 0), "nk": (0, 8, 0), "hd": (0, -14, 0), "jaw": 38, "fl.w": (0.20, 0.01, 0.09), "fr.w": (0.14, -0.01, 0.07), "rl.h": 40, "rr.h": 36}), (0.55, {"pel": (0.29, 0, -0.04), "pelr": (0, -2, 0), "nk": (0, 6, 0), "hd": (0, -4, 0), "jaw": -5, "fl.w": (0.24, 0.01, 0), "fr.w": (0.18, -0.01, 0), "rl.h": 46, "rr.h": 42}), (0.66, {"pel": (0.22, 0, -0.08), "nk": (10, 2, 18), "hd": (18, 0, 12), "jaw": -5, "fl.w": (0.24, 0.01, 0), "fr.w": (0.18, -0.01, 0)}), (0.76, {"nk": (-10, 4, -16), "hd": (-18, 0, -12), "jaw": -3, "fl.w": (0.18, 0.01, 0.04), "fr.w": (0.12, -0.01, 0)}), (1.00, {"rl.h": 0, "rr.h": 0})], False)
    Q["Attack2"] = (1.20, [(0, {}), (0.30, {"pel": (-0.10, 0, -0.14), "pelr": (0, 2, 0), "sp": (0, 8, 0), "nk": (0, 14, 0), "ear": 46, "jaw": 10}), (0.52, {"pel": (0.02, 0, -0.04), "pelr": (0, -27, 0), "sp": (0, -14, 0), "nk": (0, 18, 0), "hd": (0, 14, 0), "jaw": 34, "fl.m": 1, "fr.m": 1, "fl.b": (0.50, 0.16, -0.36), "fr.b": (0.36, -0.16, -0.44), "fl.r": (0, 40, 0), "fr.r": (0, 40, 0), "rl.w": (0.03, 0.03, 0), "rr.w": (0.09, -0.03, 0), "tail": (0, 30, 0)}), (0.70, {"pel": (0.28, 0, -0.04), "pelr": (0, -15, 0), "sp": (0, -4, 0), "nk": (0, 14, 0), "hd": (0, 0, 0), "jaw": 40, "fl.m": 1, "fr.m": 1, "fl.b": (0.86, 0.10, -0.22), "fr.b": (0.82, -0.10, -0.30), "fl.r": (0, -16, 0), "fr.r": (0, -16, 0), "rl.h": 34, "rr.h": 40}), (0.86, {"pel": (0.20, 0, -0.09), "pelr": (0, 4, 0), "sp": (0, 6, 0), "nk": (0, 10, 0), "hd": (0, -4, 0), "jaw": 0, "fl.m": 0, "fr.m": 0, "fl.w": (0.22, 0.02, 0), "fr.w": (0.14, -0.02, 0), "rl.h": 24, "rr.h": 26}), (1.04, {"fl.w": (0.10, 0.02, 0.05), "fr.w": (0.02, -0.01, 0.0)}), (1.20, {"rl.h": 0, "rr.h": 0})], False)
    r_ = [(0, {}), (0.35, {"pel": (-0.05, 0, -0.10), "pelr": (0, 4, 0), "nk": (0, 22, 0), "hd": (0, 6, 0), "jaw": 0, "ear": 44}), (0.75, {"pel": (-0.05, 0, -0.07), "pelr": (0, -5, 0), "sp": (0, -7, 0), "nk": (0, -44, 0), "hd": (0, -26, 0), "jaw": 24, "tail": (0, 14, 0)})] + [(0.95 + 0.16 * i, {"hd": (0, -26 + 4 * (-1) ** i, 0), "jaw": 24 + 4 * (-1) ** i}) for i in range(6)] + [(1.95, {"pelr": (0, -5, 0), "sp": (0, -6, 0), "nk": (0, -42, 0), "hd": (0, -24, 0), "jaw": 22, "ear": 44}), (2.40, {})]; Q["Roar"] = (2.40, r_, False)
    Q["Hit"] = (0.47, [(0, {}), (0.09, {"pel": (-0.07, -0.03, -0.09), "pelr": (6, 2, 8), "sp": (4, 8, 12), "nk": (0, 16, 18), "hd": (12, 10, 14), "jaw": 28, "ear": 56, "tail": (0, 24, 0)}), (0.20, {"pel": (-0.05, -0.02, -0.09), "jaw": 10, "ear": 40}), (0.47, {})], False)
    lay = {"fl": (0.34, 0.10, -0.80), "fr": (0.14, 0.04, -0.86), "rl": (-0.10, 0.12, -0.84), "rr": (0.12, 0.02, -0.80)}
    Q["Death"] = (2.20, [(0, {}), (0.16, {"pel": (-0.05, 0, 0.01), "sp": (0, -8, 8), "nk": (0, -30, 10), "hd": (0, -20, 0), "jaw": 34, "ear": 50}), (0.46, {"pel": (0.02, 0.02, -0.34), "pelr": (-14, 10, 4), "sp": (-4, 0, 4), "nk": (0, 6, 10), "hd": (0, 4, 0), "jaw": 16, "fl.h": 10, "fr.h": 0, "fall": 0.4, "fl.m": 0, "fr.m": 0, "rl.m": 0, "rr.m": 0, "rl.w": (0.10, 0.06, 0), "rr.w": (0.14, 0.02, 0)}), (0.80, dict({"pel": (0.02, 0.12, -0.55), "pelr": (-82, 0, 6), "sp": (-4, 0, 2), "nk": (0, 6, 12), "hd": (0, 0, 8), "jaw": 24, "fall": 1}, **{k + ".m": 1 for k in lay}, **{k + ".b": (v[0], v[1], v[2] * 0.92) for k, v in lay.items()})), (0.94, {"pelr": (-78, 0, 6), "nk": (0, 6, -8), "hd": (0, 0, -6), "fall": 1}), (1.10, dict({"pelr": (-86, 0, 6), "nk": (0, 8, 14), "hd": (0, 0, 10), "fall": 1, "jaw": 14}, **{k + ".b": v for k, v in lay.items()})), (1.30, {"rl.b": (-0.16, 0.10, -0.88), "fl.b": (0.42, 0.10, -0.80), "fall": 1}), (1.46, {"rl.b": (-0.06, 0.12, -0.82), "fl.b": (0.33, 0.10, -0.82), "fall": 1}), (2.20, dict({"pel": (0.02, 0.13, -0.56), "pelr": (-88, 0, 6), "sp": (-2, 0, 2), "nk": (0, 10, 15), "hd": (0, 2, 11), "jaw": 9, "ear": 30, "fall": 1, "tail": (0, 10, 10)}, **{k + ".m": 1 for k in lay}, **{k + ".b": v for k, v in lay.items()}))], False, None, True)
    mouth = np.nonzero(np.isin(d.own, ["head", "jaw"]))[0]; paws = np.nonzero(np.isin(d.own, ["paw_front_l", "paw_front_r"]))[0]; d.blows = {"Attack1": ("reach", mouth, 0.4, 0.7), "Attack2": ("reach", paws, 0.55, 0.85)}; return Q


MOVES = {"Brute": brute_moves, "Crawler": crawler_moves, "Bloater": bloater_moves, "Dog": dog_moves}
# (what a clip must keep: slide of a planted sole, loop seam, joints and the drawn mesh cm; the lowest point; the hit's least reach; the dead body's most height)
LIMITS = {"slide_cm": 1.5, "seam_cm": 0.05, "drawn_cm": 0.05, "joint_cm": 0.05, "limb_short_cm": 0.6, "speed_spread_cm_s": 3.0, "lowest_loop_cm": -3.0, "lowest_oneoff_cm": -3.0, "lowest_blow_cm": -8.0, "reach_least_cm": {"Brute": 170, "Crawler": 125, "Bloater": 95, "Dog": 100}, "death_height_most_cm": {"Brute": 180, "Crawler": 110, "Bloater": 125, "Dog": 50}}


def grow(d, k):
    """the finished creature made larger, mesh and bones"""
    d.rig.ob.data.transform(Matrix.Scale(k, 4)); d.rig.arm.data.transform(Matrix.Scale(k, 4)); d.co = d.co * k
    for n in d.rig.head: d.rig.head[n] = d.rig.head[n] * k
    d.H = d.H * k


def animate(d):
    """every clip posed and measured: ({name: poses}, {name: measures}, [what is past a limit])"""
    if not hasattr(d, "soft_rules"): d.soft_rules = []
    Q = MOVES[d.name](d); out, rec, bad = {}, {}, []; L = LIMITS
    for n, (secs, fn, loop, *more) in Q.items():
        gait = more[0] if more else None; stay = len(more) > 1 and more[1]; ps = C.make(d, n, secs, fn, loop, ends=0.02 if n.startswith("Attack") and d.name == "Brute" else 0.0, stay=stay); out[n] = ps; P = [C.skin(d, p) for p in ps]; low = min(float(x[:, 2].min()) for x in P); v = np.array([np.linalg.norm(b - a, axis=1).max() for a, b in zip(P, P[1:])]) * 30
        m = {"frames": len(ps) - 1, "seconds": round((len(ps) - 1) / 30, 4), "loop": bool(loop), "lowest_cm": round(low * 100, 2), "fastest_point_cm_s": round(float(v.max()) * 100)}
        if loop: m["seam_cm"] = round(float(np.abs(P[0] - P[-1]).max()) * 100, 4)
        else: m["starts_off_idle_cm"] = round(float(np.linalg.norm(P[0] - d.idle0, axis=1).max()) * 100, 2); m["ends_off_idle_cm"] = round(float(np.linalg.norm(P[-1] - d.idle0, axis=1).max()) * 100, 2)
        if n == "Idle": d.idle0 = P[0]
        if gait: m.update(C.gait_measure(d, ps, gait)); m["limb_short_cm"] = C.reaches(ps)
        if n in d.blows: m.update(C.strike(d, ps, *d.blows[n]))
        if getattr(d, "spit", ("", 0))[0] == n:
            i = round(d.spit[1] * 30); p = ps[i]; a = (p.at("head", d.mouth) + p.at("jaw", d.mouth)) / 2; w_ = (p.R["head"] @ V((1, 0, 0)) + p.R["jaw"] @ V((1, 0, 0))).normalized(); m.update(release_s=round(i / 30, 3), mouth_cm=[round(x * 100, 1) for x in a], mouth_way=[round(x, 3) for x in w_])
        if n == "Death": m["lies_in_cm"] = C.box(P[-1]); m["last_move_cm_s"] = round(float(v[-3:].max()) * 100, 1)
        rec[n] = m; F.log(d.name, n, json.dumps(m)); say = lambda k, x, lim: bad.append(f"{n}: {k} {x} past {lim}")
        for k in ("slide_cm", "seam_cm", "speed_spread_cm_s", "limb_short_cm"):
            if m.get(k, 0) > L[k]: say(k, m[k], L[k])
        lk = "lowest_loop_cm" if loop else "lowest_blow_cm" if n in d.blows else "lowest_oneoff_cm"
        if m["lowest_cm"] < L[lk]: say("lowest_cm", m["lowest_cm"], L[lk])
        if n in d.blows and (m["hit_s"] is None or m["reach_cm"] < L["reach_least_cm"][d.name]): say("reach_cm", m.get("reach_cm"), L["reach_least_cm"][d.name])
        if n == "Death" and m["lies_in_cm"][1][2] > L["death_height_most_cm"][d.name]: say("death's height", m["lies_in_cm"][1][2], L["death_height_most_cm"][d.name])
    return out, rec, bad


def views(d, out, files):
    m = F.look_material("M_" + PRE + d.name, files); F.studio(); z, dist, _ = VIEW[d.name]; r = (720, 800); n = d.name
    fs = [F.shoot(os.path.join(out, f"_v{n}{i}.png"), (0.05, 0, z), a, dist, h_, r) for i, (a, h_) in enumerate(((0, .08), (90, .08), (38, .18), (180, .15)))]; F.sheet(os.path.join(out, f"{n}_views.png"), fs, 4); H = getattr(d, "head_at", getattr(d, "H", None)); q = {"Brute": 1.9, "Bloater": 1.5}.get(n, 1.2)
    fs = [F.shoot(os.path.join(out, f"_f{n}0.png"), H, 30, q, 0.05, r), F.shoot(os.path.join(out, f"_f{n}1.png"), H, 88, q, 0.05, r), F.shoot(os.path.join(out, f"_f{n}2.png"), (0, 0, z * 1.15), -38, dist * 0.62, 0.15, r), F.shoot(os.path.join(out, f"_f{n}3.png"), (0, 0, z * 1.15), 145, dist * 0.62, 0.35, r)]; F.sheet(os.path.join(out, f"{n}_close.png"), fs, 4)


def clip_sheets(d, out, ps):
    """six frames of every clip, from the front quarter (the gaits from the side)"""
    F.studio(); z, dist, _ = VIEW[d.name]; rows = []; r = (520, 420) if d.name in ("Dog", "Crawler") or getattr(d, "wide", False) else (440, 460)
    for a in list(bpy.data.actions): bpy.data.actions.remove(a)
    sel = opt("--clips")
    for n, p in ps.items():
        if sel and n not in sel.split(","): continue
        act = R31.key(d.rig.arm, n, C.bases(p)); R31.use(d.rig.arm, act); k = len(p) - 1; gait = n in ("Walk", "Run"); hit = {"Attack1": 1, "Attack2": 1}.get(n); fr = [round(k * i / 6) for i in range(6)] if k and n in ("Idle", "Walk", "Run") else [round(k * x) for x in ((0.12, 0.25, 0.34, 0.45, 0.58, 0.8) if hit else (0.08, 0.2, 0.33, 0.48, 0.62, 1.0))]
        for i in fr: bpy.context.scene.frame_set(i); rows.append(F.shoot(os.path.join(out, f"_c_{d.name}_{n}_{i}.png"), (0.12, 0, z * 1.05), 88 if gait else 50, dist * 1.32, 0.10, r))
    R31.use(d.rig.arm, None); F.sheet(os.path.join(out, f"{d.name}_clips.png"), rows, 6)


def write_foe(d, ps, rec, files):
    b = {n: C.bases(p) for n, p in ps.items()}; act = R31.key(d.rig.arm, "check", b["Attack1"]); dr = C.drawn_check(d, act, ps["Attack1"], (0, 9, 18, 24)); mats = R31.matrices(d.rig, act, 1); jo = R31.joints(d.rig, mats)
    if dr > LIMITS["drawn_cm"] or jo[0] > LIMITS["joint_cm"]: F.log("PAST A LIMIT", d.name, "drawn", dr, "joints", jo); return
    fbx = os.path.join(KITS, "SK_" + d.rig.name + ".fbx"); C.write(d.rig, fbx, b); lo, hi = d.co.min(0) * 100, d.co.max(0) * 100; back = R31.read_back(fbx)
    J = os.path.join(ROOT, "mutants32.json"); D = json.load(open(J, encoding="utf-8")) if os.path.exists(J) else {}
    D["_"] = {"units": "cm, degrees, seconds at 30 frames a second", "frame": "the front +X, the left +Y, up +Z, standing on z 0; in Unreal (x, -y, z)", "normal": "T_*_N.png is OpenGL's (green up): flip the green channel in Unreal", "orm": "red occlusion, green roughness, blue metal; T_*_E.png the glow, black where none", "limits": LIMITS}
    D[d.name] = {"fbx": "kits/foes/" + os.path.basename(fbx), "slot": "M_Mutant_" + d.name, "maps": sorted("tex/foes/" + os.path.basename(p) for p in files.values()), "size_cm": [round(float(x), 1) for x in hi - lo], "box_cm": [[round(float(x), 1) for x in lo], [round(float(x), 1) for x in hi]], "triangles": d.rig.tris, "bones": len(d.rig.order), "drawn_cm": dr, "joint_cm": jo[0], "read_back": back, "clips": rec}
    json.dump(D, open(J, "w", encoding="utf-8", newline="\n"), indent=1); F.log("MUTANT written", d.name, fbx, back["triangles"], "triangles", back["root"], len(back["takes"]), "takes", back["box"])


def lineup(out):
    """the four as their FBX files hold them, standing in their Idle beside a figure of 180 cm"""
    bpy.ops.wm.read_factory_settings(use_empty=True); F.studio(); F.figure((0.0, 0.0)); y = {"Brute": 2.55, "Bloater": -1.45, "Dog": -2.85, "Crawler": -4.55}
    for n in y:
        was = set(bpy.data.objects); acts = set(bpy.data.actions); bpy.ops.import_scene.fbx(filepath=os.path.join(KITS, f"SK_Mutant_{n}.fbx")); new = [o for o in bpy.data.objects if o not in was]; arm = next(o for o in new if o.type == "ARMATURE"); act = next(a for a in bpy.data.actions if a not in acts and "Idle" in a.name); R31.use(arm, act); e = bpy.data.objects.new("at_" + n, None); bpy.context.collection.objects.link(e); e.location.y = y[n]; arm.parent = e          # (the take keys the armature's own place: it is moved by a parent)
        files = {k: os.path.join(TEX, f"T_{PRE}{n}_{k}.png") for k in ("D", "N", "ORM", "E")}; m = F.look_material("look_" + n, {k: p for k, p in files.items() if os.path.exists(p)})
        for o in new:
            if o.type == "MESH": o.data.materials.clear(); o.data.materials.append(m)
    bpy.context.scene.frame_set(0); F.shoot(os.path.join(out, "lineup.png"), (0, -0.85, 1.45), 4, 23.0, 0.05, (2400, 800)); F.log("lineup")


def main():
    if "--lineup" in ARGS: lineup(RENDER); return
    for n in ONLY:
        bpy.ops.wm.read_factory_settings(use_empty=True); d = MAKE[n]()
        if CLAY: clay(d, RENDER); continue
        assemble(d)
        if NOBAKE: files = {k: os.path.join(TEX, f"T_{PRE}{n}_{k}.png") for k in ("D", "N", "ORM", "E")}; files = {k: p for k, p in files.items() if os.path.exists(p)}
        else: files, share = paint(d)
        if RENDER and not NOVIEWS: views(d, RENDER, files)
        if NOCLIPS: continue
        if n == "Bloater": grow(d, 1.035); d.mouth = d.H + V((0.15, 0, -0.076)) * 1.035
        if not (RENDER and not NOVIEWS): F.look_material("M_" + PRE + n, files)
        ps, rec, bad = animate(d)
        if RENDER: clip_sheets(d, RENDER, ps)
        for b in bad: F.log("PAST A LIMIT", n, b)
        if bad or "--dry" in ARGS: F.log(n, "NOT WRITTEN"); continue
        write_foe(d, ps, rec, files)


if __name__ == "__main__": main()

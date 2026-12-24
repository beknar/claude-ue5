"""The list of 2026-12-24, PR 15 ("some of the ethereal creatures ... walk around the city", after the blue light of E:\\tmp\\kethrys1.png
to kethrys3.png): four creatures of light for Kethrys Spire's streets, simple forms for one glowing masked material (rig31.py, kit31.py).

    Jelly    a drifting jellyfish of light, its bell 1.2 m across, its arms trailing to a metre over the street (clip Drift)
    Stag     a stag of light, 1.4 m at the shoulder, 2.6 m to its antlers' tips (clips Idle, Walk in place; `stride_cm`)
    Dragon   a small dragon like a ribbon, 4 m long, swimming through the air 2.4 m up (clip Drift)
    Raven    a raven of light, 2.4 m across its wings, 3.2 m up (clip Drift: three beats and a glide)

    blender -b -P creature31.py -- <out dir> [--only Jelly,Stag,Dragon,Raven]

<out dir>: claude_ue5/SourceArt/list31/kits/walkers (ignored) for the stage, pipeline/unreal/walkers31.py. Each to <out>/SK_Creature_<Kind>.fbx (cm) and .glb (metres), its measures into claude_ue5/SourceArt/list31/creature31.json. The front +X;
the origin on the street under it (a creature's height is in its mesh; the game adds its own drift). One slot, "T31_light".

The vertex colours ("Col") are the material's, not a picture: R how solid it is there (1 its heart, 0 gone: the mask fades by it), G its
tint (0 cyan, 1 violet), B how far along the creature it is (0 to 1: light runs along it). The GLB alone wears them as a look (unlit,
blended), since the viewer cannot draw the game's material."""
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector
import kit31 as K
import rig31 as R31
from rig31 import V, rx, ry, rz, smooth01

PI = math.pi


def material():
    m = bpy.data.materials.get("T31_light")
    if not m: m = bpy.data.materials.new("T31_light"); m.use_nodes = True; m.use_backface_culling = False
    return m


def mesh(grid, cols, weights, closed):
    """a skin over rows of points: grid[i][j] places, cols[i][j] (solid, tint, along), weights[i] or weights[i][j] {bone: w}"""
    bm = bmesh.new(); lay = bm.verts.layers.float_color.new("Col"); rows = []; W = []
    for i, r in enumerate(grid):
        row = []
        for j, p in enumerate(r):
            v = bm.verts.new(p); c = cols[i][j]; v[lay] = (min(1, max(0, c[0])), min(1, max(0, c[1])), min(1, max(0, c[2])), 1.0); row.append(v)
            w = weights[i]; W.append(w[j] if isinstance(w, list) else w)
        rows.append(row)
    n = len(rows[0])
    for a, b in zip(rows, rows[1:]):
        for j in range(n if closed else n - 1):
            q = [a[j], a[(j + 1) % n], b[(j + 1) % n], b[j]]
            if len({tuple(round(x, 6) for x in v.co) for v in q}) >= 3: bm.faces.new(q)
    if closed: bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new("s"); bm.to_mesh(me); bm.free(); ob = bpy.data.objects.new("s", me); bpy.context.scene.collection.objects.link(ob)
    me.materials.append(material()); me.uv_layers.new(name="UVMap")
    for p in me.polygons: p.use_smooth = True
    return ob, W


def smooth_line(points, radii, k=4):
    """a line made round, its radii with it (Catmull-Rom)"""
    P = [np.array([*p, *(r if isinstance(r, tuple) else (r, r))], float) for p, r in zip(points, radii)]; Q = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]; out = []
    for a, b, c, d in zip(Q, Q[1:], Q[2:], Q[3:]):
        for i in range(k): t = i / k; out.append(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    out.append(Q[-2]); return [V(o[:3]) for o in out], [(max(o[3], 0.001), max(o[4], 0.001)) for o in out]


def loft(points, radii, weight, col, seg=10, k=4, side=(0, 1, 0)):
    """a round body along a line; radii (across, up); weight(s) {bone: w} and col(s, a) (solid, tint, along) by the share s of its way"""
    P, R = smooth_line(points, radii, k); L = [0.0]
    for a, b in zip(P, P[1:]): L.append(L[-1] + (b - a).length)
    grid, cols, W = [], [], []
    for i, p in enumerate(P):
        t = (P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)]).normalized(); y = V(side); y = (y - t * y.dot(t)).normalized(); u = t.cross(y); s = L[i] / L[-1]
        grid.append([p + y * R[i][0] * math.cos(q) + u * R[i][1] * math.sin(q) for q in [2 * PI * j / seg for j in range(seg)]]); cols.append([col(s, 2 * PI * j / seg) for j in range(seg)]); W.append(weight(s))
    return mesh(grid, cols, W, True)


def strip(points, widths, weight, col, across=(0, 1, 0), n=4, k=4, curl=0.0):
    """a ribbon along a line, fading to its edges; col(s, e): e -1..1 across it; curl: its edges bent up"""
    P, R = smooth_line(points, widths, k); L = [0.0]
    for a, b in zip(P, P[1:]): L.append(L[-1] + (b - a).length)
    grid, cols, W = [], [], []
    for i, p in enumerate(P):
        t = (P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)]).normalized(); y = V(across); y = (y - t * y.dot(t)); y = y.normalized() if y.length > 1e-4 else V((0, 0, 1)); u = t.cross(y); s = L[i] / L[-1]; E = [-1 + 2 * j / n for j in range(n + 1)]
        grid.append([p + y * R[i][0] * e + u * curl * R[i][0] * e * e for e in E]); cols.append([col(s, e) for e in E]); W.append(weight(s))
    return mesh(grid, cols, W, False)


def chain(names, stops=None):
    """a weight along a chain of bones whose pivots stand at shares `stops` of the way: each point shared by the two it lies between"""
    n = len(names); stops = stops or [i / n for i in range(n)]
    def w(s):
        mids = [(stops[i] + (stops[i + 1] if i + 1 < n else 1.0)) / 2 for i in range(n)]
        if s <= mids[0]: return {names[0]: 1.0}
        for i in range(n - 1):
            if s <= mids[i + 1]: f = smooth01((s - mids[i]) / (mids[i + 1] - mids[i])); return {names[i]: 1 - f, names[i + 1]: f}
        return {names[-1]: 1.0}
    return w


def joint(a, b, at, w=0.12):
    """a weight that goes from bone a to bone b round a share `at` of the way"""
    return lambda s: (lambda f: {a: 1 - f, b: f})(smooth01((s - at + w) / (2 * w)))


def one(b): return lambda s: {b: 1.0}


# ================================================================================================ the jellyfish
def jelly():
    rig = R31.Rig("Creature_Jelly"); T = 4.0; C = V((0, 0, 2.55)); rb = 0.60; N = 8; seg = 40
    rig.bone("root", None, (0, 0, 0)); rig.bone("hips", "root", C)
    for k in range(N): a = 2 * PI * k / N; rig.bone(f"rim_{k}", "hips", C + V((0.26 * math.cos(a), 0.26 * math.sin(a), 0.26)))
    def rimw(a, f):
        q = (a / (2 * PI) * N) % N; i = int(q); g = smooth01(q - i); w = {f"rim_{i}": f * (1 - g)}; w[f"rim_{(i + 1) % N}"] = w.get(f"rim_{(i + 1) % N}", 0) + f * g; w["hips"] = 1 - f; return w
    # ---- the bell: a dome with a scalloped edge, turned in under it; a brighter heart inside
    prof = [(0.02, 0.440), (0.16, 0.425), (0.31, 0.375), (0.44, 0.285), (0.53, 0.165), (0.585, 0.03), (0.60, -0.10), (0.575, -0.19), (0.50, -0.17), (0.40, -0.05), (0.24, 0.05), (0.03, 0.09)]
    sol = [0.75, 0.62, 0.52, 0.46, 0.46, 0.55, 0.85, 1.0, 0.45, 0.25, 0.2, 0.3]; grid, cols, W = [], [], []
    for i, (r, z) in enumerate(prof):
        f = smooth01((0.38 - z) / 0.45); A = [2 * PI * j / seg for j in range(seg)]; sc = 0.05 * max(0.0, 1 - abs(i - 7) / 1.6)
        grid.append([C + V((r * math.cos(a), r * math.sin(a), z - sc * (0.5 + 0.5 * math.cos(a * 16)) + sc * 0.5)) for a in A]); W.append([rimw(a, f) for a in A])
        cols.append([(sol[i] + 0.35 * max(0.0, math.cos(a * 8)) ** 8 * (i < 7), 0.15 + 0.55 * (i / 11), 0.05 + 0.15 * i / 11) for a in A])
    rig.on("hips", mesh(grid, cols, W, True))
    for k in range(4):
        a = PI / 4 + PI / 2 * k; d = V((math.cos(a), math.sin(a), 0))
        rig.on("hips", loft([C + d * 0.05 + V((0, 0, 0.30)), C + d * 0.17 + V((0, 0, 0.30)), C + d * 0.24 + V((0, 0, 0.18)), C + d * 0.12 + V((0, 0, 0.08))], [0.02, 0.055, 0.06, 0.02], one("hips"), lambda s, q: (1.0, 0.85, 0.1), 8, 3, side=(0, 0, 1)))
    # ---- eight long arms from the rim, four frilled ones from the middle, each a chain
    chains = []
    for k in range(N):
        a = 2 * PI * (k + 0.5) / N; d = V((math.cos(a), math.sin(a), 0)); t = V((-d.y, d.x, 0)); L = 1.15 + 0.25 * ((k * 5) % 3) / 2; n = 4; P = C + d * 0.54 + V((0, 0, -0.12)); names = []
        for i in range(n): names.append(rig.bone(f"arm_{k}_{i}", names[-1] if names else f"rim_{k}", P - V((0, 0, L * i / n))))
        chains.append((names, d, k * 0.9, 0.20)); rig.on("hips", strip([P - V((0, 0, L * s)) for s in (0, 0.25, 0.5, 0.75, 1.0)], [0.022, 0.030, 0.026, 0.02, 0.006], chain(names), lambda s, e: ((1 - s) ** 0.7 * (1 - 0.6 * abs(e)), 0.35 + 0.65 * s, 0.2 + 0.8 * s), t, 2, 5))
    for k in range(4):
        a = 2 * PI * k / 4 + 0.3; d = V((math.cos(a), math.sin(a), 0)); L = 1.30; n = 5; P = C + d * 0.09 + V((0, 0, 0.06)); names = []
        for i in range(n): names.append(rig.bone(f"frill_{k}_{i}", names[-1] if names else "hips", P - V((0, 0, L * i / n))))
        chains.append((names, d, 2.0 + k * 1.6, 0.13)); pts = [P + d * 0.05 * math.sin(9 * s) - V((0, 0, L * s)) for s in [i / 9 for i in range(10)]]
        for q in (0.0, 1.2): rig.on("hips", strip(pts, [0.06 + 0.055 * math.sin(PI * min(1, s * 1.5)) * (1 + 0.35 * math.sin(s * 40)) * (1 - s * 0.7) for s in [i / 9 for i in range(10)]], chain(names), lambda s, e: ((1 - s) ** 0.8 * (1 - abs(e) ** 2) * 0.85, 0.7 + 0.3 * s, 0.15 + 0.85 * s), V((math.cos(a + q), math.sin(a + q), 0)), 4, 3))
    S = dict(clips={}, speed=38.0, note="one beat of its bell a loop")

    def drift(P, u):
        """a slow squeeze and a long let-go; the arms trail the beat, bent back by its way"""
        q = u * 1.0; sq = smooth01(q / 0.28) * (1 - smooth01((q - 0.28) / 0.62)); rise = 0.5 - 0.5 * math.cos(2 * PI * (q - 0.12))
        P.world("hips", ry(0.10 + 0.04 * math.sin(2 * PI * q)) @ rx(0.03 * math.sin(2 * PI * q + 1)), C + V((0.05 * math.sin(2 * PI * (q - 0.1)), 0, 0.13 * rise)))
        for k in range(N): a = 2 * PI * k / N; ax = V((-math.sin(a), math.cos(a), 0)); P.rot(f"rim_{k}", Matrix.Rotation(0.44 * sq - 0.10, 3, ax))
        for names, d, ph, amp in chains:
            ax = V((-d.y, d.x, 0))
            for i, b in enumerate(names): P.rot(b, Matrix.Rotation(amp * (0.5 + 0.28 * i) * math.sin(2 * PI * q - 0.85 * i - 0.5) - (0.30 * sq * (i == 0) if amp > 0.15 else 0), 3, ax) @ ry(0.07) @ rx(0.05 * math.sin(2 * PI * q + ph - 0.7 * i)))
    S["clips"]["Drift"] = (drift, T); return rig, S


# ================================================================================================ the stag
def stag():
    rig = R31.Rig("Creature_Stag"); b = rig.bone; b("root", None, (0, 0, 0)); b("hips", "root", (-0.30, 0, 1.20)); b("chest", "hips", (0.10, 0, 1.24)); b("neck", "chest", (0.46, 0, 1.32)); b("neck2", "neck", (0.66, 0, 1.58)); b("head", "neck2", (0.80, 0, 1.83)); b("tail", "hips", (-0.84, 0, 1.24))
    legs = {}
    J = {"H": [(-0.62, 0.15, 1.12), (-0.52, 0.17, 0.80), (-0.80, 0.16, 0.50), (-0.70, 0.16, 0.0)], "F": [(0.44, 0.14, 1.06), (0.32, 0.15, 0.80), (0.45, 0.15, 0.44), (0.42, 0.15, 0.0)]}
    for e, base in (("H", "hips"), ("F", "chest")):
        for sd, m in (("L", 1), ("R", -1)):
            p = [V((x, y * m, z)) for x, y, z in J[e]]; n = e + sd; b("thigh_" + n, base, p[0]); b("shin_" + n, "thigh_" + n, p[1]); b("foot_" + n, "shin_" + n, p[2]); legs[n] = p
            L = [(p[i + 1] - p[i]).length for i in range(3)]; t = sum(L); j1, j2 = L[0] / t, (L[0] + L[1]) / t; ro = [(0.07, 0.17), (0.055, 0.095), (0.033, 0.045), (0.024, 0.026), (0.022, 0.024), (0.035, 0.045)] if e == "H" else [(0.06, 0.13), (0.048, 0.07), (0.032, 0.038), (0.022, 0.024), (0.022, 0.024), (0.034, 0.042)]
            def w(s, n=n, j1=j1, j2=j2):
                if s < (j1 + j2) / 2: return joint("thigh_" + n, "shin_" + n, j1, 0.07)(s)
                return joint("shin_" + n, "foot_" + n, j2, 0.05)(s)
            rig.on("hips", loft([p[0] + V((0, 0, 0.05)), p[0].lerp(p[1], 0.65), p[1].lerp(p[2], 0.45), p[2], p[2].lerp(p[3], 0.55), p[3] + V((0.0, 0, 0.0))], ro, w, lambda s, q: ((0.62 - 0.34 * s) * (0.15 + 0.85 * smooth01(s / 0.24)) + 0.35 * math.exp(-((s - j2) / 0.06) ** 2) + 0.45 * smooth01((s - 0.9) / 0.1), 0.10 + 0.5 * s, 0.3 + 0.7 * s), 8, 4))
    # ---- the body from rump to breast, the neck, the head, its ears
    rig.on("hips", loft([(-0.90, 0, 1.20), (-0.80, 0, 1.18), (-0.58, 0, 1.14), (-0.25, 0, 1.13), (0.12, 0, 1.10), (0.40, 0, 1.12), (0.58, 0, 1.17), (0.66, 0, 1.22)], [(0.03, 0.04), (0.13, 0.15), (0.19, 0.215), (0.175, 0.185), (0.195, 0.225), (0.18, 0.225), (0.11, 0.15), (0.03, 0.05)], joint("hips", "chest", 0.52, 0.2),
           lambda s, q: ((0.50 + 0.22 * max(0, math.sin(q)) + 0.12 * math.sin(2 * PI * s * 3) ** 2) * (1 - 0.85 * smooth01((s - 0.80) / 0.18)), 0.18 + 0.25 * s, 0.25 * s), 14, 4))
    rig.on("chest", loft([(0.40, 0, 1.16), (0.52, 0, 1.32), (0.63, 0, 1.52), (0.73, 0, 1.70), (0.82, 0, 1.84)], [(0.12, 0.19), (0.10, 0.155), (0.075, 0.115), (0.065, 0.09), (0.05, 0.06)], chain(["chest", "neck", "neck2", "head"], [0.0, 0.18, 0.52, 0.94]), lambda s, q: (0.62 + 0.2 * s, 0.25 + 0.15 * s, 0.25 + 0.25 * s), 12, 4))
    rig.on("head", loft([(0.74, 0, 1.86), (0.84, 0, 1.875), (0.96, 0, 1.83), (1.08, 0, 1.77), (1.145, 0, 1.735)], [(0.03, 0.04), (0.066, 0.08), (0.055, 0.066), (0.036, 0.044), (0.016, 0.022)], one("head"), lambda s, q: (0.95, 0.10, 0.5 + 0.1 * s), 10, 4))
    for m in (1, -1):
        rig.on("head", strip([(0.76, 0.05 * m, 1.92), (0.71, 0.13 * m, 1.96), (0.64, 0.21 * m, 1.98)], [0.02, 0.045, 0.004], one("head"), lambda s, e: (0.9 * (1 - 0.6 * abs(e)), 0.3, 0.5), (0, 0, 1), 2, 4), loft([(0.955, 0.052 * m, 1.852), (0.972, 0.060 * m, 1.848)], [0.016, 0.004], one("head"), lambda s, q: (1, 1, 0), 6, 1))
        # ---- an antler: its beam back, out and up, five tines, brighter toward their tips' start and gone at the tips
        beam = [V(p) for p in ((0.78, 0.045 * m, 1.93), (0.66, 0.16 * m, 2.07), (0.55, 0.32 * m, 2.22), (0.56, 0.44 * m, 2.40), (0.68, 0.47 * m, 2.57), (0.80, 0.42 * m, 2.68))]
        ac = lambda s, q: (1.0 - 0.75 * smooth01((s - 0.55) / 0.45), 0.25 + 0.75 * s, 0.5 + 0.5 * s); rig.on("head", loft(beam, [0.026, 0.024, 0.021, 0.017, 0.012, 0.002], one("head"), ac, 7, 5))
        for i, f, d, l in ((0, 0.6, (0.9, 0.25, 0.35), 0.26), (1, 0.6, (0.75, 0.2, 0.65), 0.28), (2, 0.5, (0.9, 0.05, 0.55), 0.30), (3, 0.1, (-0.6, 0.45, 0.70), 0.24), (3, 0.9, (-0.35, 0.35, 0.95), 0.22)):
            p = beam[i].lerp(beam[i + 1], f); d = V((d[0], d[1] * m, d[2])).normalized(); rig.on("head", loft([p, p + d * l * 0.5 + V((0, 0, 0.012)), p + d * l + V((0, 0, 0.05))], [0.017, 0.012, 0.002], one("head"), ac, 6, 4))
    # ---- light streaming off its throat, back and tail
    wisps = []
    for i, (at, base, L, wd, dr) in enumerate((
            ((0.60, 0.05, 1.42), "neck", 0.62, 0.075, (-0.70, 0.16, -0.40)), ((0.60, -0.05, 1.40), "neck", 0.58, 0.07, (-0.70, -0.18, -0.42)), ((0.68, 0, 1.76), "neck2", 0.70, 0.075, (-0.90, 0.05, -0.18)),
            ((0.60, 0, 1.62), "neck2", 0.74, 0.085, (-0.93, -0.05, -0.12)), ((0.50, 0, 1.47), "neck", 0.72, 0.09, (-0.97, 0.03, -0.06)), ((0.62, 0, 1.20), "chest", 0.42, 0.07, (-0.45, 0, -0.85)), ((-0.05, 0, 1.33), "chest", 0.60, 0.06, (-0.99, 0, 0.05)),
            ((-0.86, 0, 1.24), "tail", 0.90, 0.10, (-0.92, 0, -0.16)), ((-0.84, 0.03, 1.20), "tail", 0.72, 0.075, (-0.80, 0.12, -0.42)), ((-0.84, -0.03, 1.20), "tail", 0.72, 0.075, (-0.80, -0.12, -0.42)))):
        d = V(dr).normalized(); names = [b(f"wisp_{i}_{k}", base if k == 0 else f"wisp_{i}_{k - 1}", V(at) + d * L * k / 3) for k in range(3)]; wisps.append((names, i))
        rig.on(base, strip([V(at) + d * L * s for s in (0, 0.33, 0.66, 1.0)], [wd * 0.7, wd, wd * 0.7, 0.004], chain(names), lambda s, e: (0.8 * smooth01(s / 0.16 + 0.05) * (1 - s) ** 0.8 * (1 - e * e), 0.35 + 0.65 * s, 0.3 + 0.7 * s), (0, 0.35 + 0.3 * (i % 2), 0.8), 4, 4))
    W = dict(T=1.30, stride=1.18, duty=0.64, crouch=0.045); hoof = {n: legs[n][3] for n in legs}; err = [0.0]; order = {"HL": 0.0, "FL": 0.25, "HR": 0.5, "FR": 0.75}

    def leg(P, n, x, lift, tilt):
        """the hoof's tip put down; the cannon leans about it, so the hoof does not slide as it does"""
        p = legs[n]; at = p[3] + V((x, 0, lift)); M = ry(tilt); hock = at + M @ (p[2] - p[3]); err[0] = max(err[0], P.leg("thigh_" + n, "shin_" + n, "foot_" + n, hock, M, (1, 0, 0) if n[0] == "H" else (-1, 0, 0)))

    def rest_of(P, u, nod, look, sway):
        P.rot("neck", rz(look * 0.5) @ ry(nod)); P.rot("neck2", rz(look * 0.4) @ ry(-nod * 0.5)); P.rot("head", rz(look * 0.4) @ ry(-nod * 0.45)); P.rot("tail", rz(0.10 * math.sin(2 * PI * u)) @ ry(0.05 * math.sin(4 * PI * u)))
        for names, i in wisps:
            for k, nme in enumerate(names): P.rot(nme, rz(sway * 0.16 * math.sin(2 * PI * u - 0.9 * k + i * 1.1)) @ ry(sway * 0.13 * math.sin(2 * PI * u - 0.9 * k + i * 0.7 + 1.0)))

    def walk(P, u):
        c = 2 * PI * u; P.world("hips", rz(0.03 * math.cos(c)) @ rx(0.02 * math.sin(c)) @ ry(0.012 * math.sin(2 * c)), rig.head["hips"] + V((0, 0.012 * math.sin(c), -W["crouch"] + 0.012 * math.cos(2 * c)))); P.rot("chest", rz(-0.05 * math.cos(c)) @ ry(-0.014 * math.sin(2 * c)))
        for n, o in order.items():
            p = (u + o) % 1.0; d, L = W["duty"], W["stride"]
            if p <= d: x, lf = L * d / 2 - L * p, 0.0; s = p / d; tilt = -0.18 + 0.52 * s ** 1.4 if n[0] == "F" else -0.12 + 0.42 * s
            else:
                q = (p - d) / (1 - d); a, e, v = -L * d / 2, L * d / 2, -L * (1 - d); x = (2 * q ** 3 - 3 * q * q + 1) * a + (q ** 3 - 2 * q * q + q) * v + (-2 * q ** 3 + 3 * q * q) * e + (q ** 3 - q * q) * v; lf = 0.15 * 16 * (q * (1 - q)) ** 2
                t0, t1 = (0.34, -0.18) if n[0] == "F" else (0.30, -0.12); tilt = t0 + (t1 - t0) * smooth01(q) + (0.75 if n[0] == "F" else 0.45) * math.sin(PI * q) ** 2 * (1 - q * 0.6)
            leg(P, n, x, lf, tilt)
        rest_of(P, u, 0.07 * math.sin(2 * c + 0.6), 0.0, 1.0)

    def idle(P, u):
        c = 2 * PI * u; br = 0.5 - 0.5 * math.cos(3 * c); P.world("hips", ry(0.0), rig.head["hips"] + V((0, 0.012 * math.sin(c), -0.012 - 0.006 * br))); P.rot("chest", ry(0.008 * br))
        for n in order: leg(P, n, 0, 0, 0)
        up = smooth01((u - 0.10) / 0.12) - smooth01((u - 0.80) / 0.14); rest_of(P, u, 0.10 - 0.22 * up, 0.5 * (smooth01((u - 0.2) / 0.1) - smooth01((u - 0.42) / 0.12)) - 0.42 * (smooth01((u - 0.52) / 0.12) - smooth01((u - 0.74) / 0.1)), 1.0)
    return rig, dict(clips={"Idle": (idle, 6.0), "Walk": (walk, W["T"])}, stride=W["stride"], hoof=hoof, order=order, duty=W["duty"], err=err)


# ================================================================================================ the dragon
def dragon():
    rig = R31.Rig("Creature_Dragon"); Z = 2.4; L = 3.0; n = 14; x0 = 1.15; T = 3.2; b = rig.bone; b("root", None, (0, 0, 0)); b("hips", "root", (0.2, 0, Z)); sp = []
    for i in range(n): sp.append(b(f"spine_{i}", "hips", (x0 - L * i / n, 0, Z))); rig.moving.add(sp[-1])
    b("head", "spine_0", (x0 + 0.02, 0, Z)); w = chain(sp); K_ = 9
    # (from the neck to the tail's end; s along it)
    pts = [(x0 + 0.03 - L * s, 0, Z) for s in [i / K_ for i in range(K_ + 1)]]; rad = [(0.075, 0.085), (0.105, 0.115), (0.12, 0.13), (0.115, 0.125), (0.10, 0.11), (0.085, 0.09), (0.065, 0.07), (0.045, 0.05), (0.026, 0.03), (0.006, 0.006)]
    rig.on("hips", loft(pts, rad, w, lambda s, q: (0.55 + 0.30 * math.sin(PI * s * 13) ** 6 - 0.45 * s + 0.12 * max(0, -math.sin(q)), 0.05 + 0.75 * s, 0.1 + 0.9 * s), 12, 6))
    fin = lambda s: 0.13 * math.sin(PI * min(1, s * 1.05)) ** 0.6 * (1 + 0.35 * math.cos(2 * PI * s * 16))
    for sgn, k in ((1, 1.0), (-1, 0.55)):          # (a tall fin along its back, a low one under it: ribbons on edge)
        N = 64; G, C_, W_ = [], [], []
        for i in range(N + 1):
            s = 0.02 + 0.97 * i / N; p = V((x0 + 0.03 - L * s, 0, Z)); r = np.interp(s, [j / K_ for j in range(K_ + 1)], [q[1] for q in rad]); h = k * fin(s); G.append([p + V((-0.35 * h * e, 0, sgn * (r * 0.8 + h * e))) for e in (0, 0.5, 1.0)]); C_.append([(0.75 * (1 - 0.95 * e) * (1 - 0.4 * s), 0.35 + 0.5 * e + 0.15 * s, s) for e in (0, 0.5, 1.0)]); W_.append(w(s))
        rig.on("hips", mesh(G, C_, W_, False))
    # ---- the tail's three ribbons, four little legs folded back as wisps, a mane
    ribs = []
    def wisp(name, base, at, d, ln, wd, across, k=3, tint=0.6):
        d = V(d).normalized(); at = V(at); names = [b(f"{name}_{i}", base if i == 0 else f"{name}_{i - 1}", at + d * ln * i / k) for i in range(k)]; ribs.append((names, len(ribs)))
        rig.on(base, strip([at + d * ln * s for s in (0, 0.3, 0.65, 1.0)], [wd * 0.5, wd, wd * 0.8, 0.004], chain(names), lambda s, e: (0.85 * (1 - s) ** 0.8 * (1 - e * e), tint + (1 - tint) * s, 0.6 + 0.4 * s), across, 4, 4))
    end = x0 - L + 0.08
    for i, (y, z) in enumerate(((0.0, 0.10), (0.16, -0.05), (-0.16, -0.05))): wisp(f"tail_{i}", sp[-1], (end, 0, Z), (-1, y, z), 0.62, 0.075, (0, 0.3, 1), tint=0.7)
    for i, (s, m) in enumerate(((0.20, 1), (0.20, -1), (0.55, 1), (0.55, -1))): j = int(s * n); wisp(f"limb_{i}", sp[j], (x0 - L * s, 0.09 * m, Z - 0.05), (-0.75, 0.45 * m, -0.55), 0.36, 0.045, (0, 1, 0.4), 2, 0.4)
    H = V((x0 + 0.02, 0, Z))
    for i, (y, z, dz) in enumerate(((0, 0.10, 0.35), (0.07, 0.05, 0.12), (-0.07, 0.05, 0.12), (0.06, -0.05, -0.2), (-0.06, -0.05, -0.2))): wisp(f"mane_{i}", "head", H + V((0.02, y, z)), (-1, y * 2.5, dz), 0.42, 0.07, (0, 0.6, 1), 3, 0.3)
    # ---- the head: a long muzzle, a jaw, two horns, whiskers, eyes
    hc = lambda s, q: (0.95, 0.02, 0.05)
    rig.on("head", loft([H + V(p) for p in ((-0.06, 0, 0), (0.06, 0, 0.03), (0.18, 0, 0.03), (0.32, 0, -0.005), (0.44, 0, -0.02), (0.49, 0, -0.025))], [(0.07, 0.08), (0.105, 0.10), (0.09, 0.085), (0.055, 0.05), (0.05, 0.042), (0.012, 0.014)], one("head"), hc, 12, 4), loft([H + V(p) for p in ((0.06, 0, -0.06), (0.22, 0, -0.085), (0.40, 0, -0.105))], [(0.06, 0.03), (0.045, 0.024), (0.012, 0.01)], one("head"), hc, 8, 4))
    for m in (1, -1):
        rig.on("head", loft([H + V(p) for p in ((0.07, 0.055 * m, 0.10), (-0.07, 0.10 * m, 0.20), (-0.24, 0.12 * m, 0.25), (-0.38, 0.10 * m, 0.33))], [0.022, 0.018, 0.012, 0.002], one("head"), lambda s, q: (1.0 - 0.6 * s, 0.3 + 0.6 * s, 0.1), 6, 4), loft([H + V((0.17, 0.078 * m, 0.065)), H + V((0.19, 0.098 * m, 0.068))], [0.022, 0.004], one("head"), lambda s, q: (1, 1, 0), 6, 1))
        wisp("whisker_" + "LR"[m < 0], "head", H + V((0.40, 0.04 * m, -0.02)), (-0.55, 0.65 * m, -0.20), 0.62, 0.016, (0, 0.2, 1), 3, 0.2)
    A = 0.17; KW = 2 * PI / 2.1

    def curve(x, u): g = 0.35 + 0.65 * smooth01((x0 - x) / 1.4); return V((x, A * g * math.sin(KW * (x - x0) + 2 * PI * u), Z + 0.11 * g * math.sin(KW * 0.72 * (x - x0) + 2 * PI * u + 1.1)))

    def drift(P, u):
        """a wave runs down it from its neck; every bone is put on the wave and turned along it"""
        P.world("hips", Matrix.Identity(3), rig.head["hips"])
        for i, nme in enumerate(sp):
            x = rig.head[nme].x; p = curve(x, u); t = (curve(x + 0.06, u) - curve(x - 0.06, u)).normalized(); P.world(nme, V((1, 0, 0)).rotation_difference(t).to_matrix() @ rx(0.10 * math.sin(2 * PI * u - 0.4 * i)), p)
        P.rot("head", P.R["spine_0"].transposed() @ rz(0.08 * math.sin(2 * PI * u + 0.5)) @ ry(0.06 * math.sin(2 * PI * u)))
        for names, i in ribs:
            for k, nme in enumerate(names): P.rot(nme, rz(0.16 * math.sin(2 * PI * u - 1.0 * k + i)) @ ry(0.14 * math.sin(2 * PI * u - 1.0 * k + i * 0.7 + 0.8)))
    return rig, dict(clips={"Drift": (drift, T)}, speed=115.0)


# ================================================================================================ the raven
def raven():
    rig = R31.Rig("Creature_Raven"); Z = 3.2; T = 3.6; b = rig.bone; b("root", None, (0, 0, 0)); b("hips", "root", (0, 0, Z)); b("head", "hips", (0.24, 0, Z + 0.03)); b("tail", "hips", (-0.26, 0, Z)); c0 = lambda s, q: (0.42 + 0.30 * max(0, math.sin(q)) + 0.18 * s + 0.15 * math.sin(2 * PI * s * 5) ** 4, 0.45 - 0.35 * s, 0.4 - 0.3 * s)
    rig.on("hips", loft([(-0.32, 0, Z), (-0.22, 0, Z), (-0.05, 0, Z - 0.01), (0.12, 0, Z), (0.24, 0, Z + 0.03), (0.30, 0, Z + 0.045)], [(0.02, 0.02), (0.065, 0.055), (0.10, 0.095), (0.095, 0.095), (0.06, 0.065), (0.045, 0.05)], joint("hips", "head", 0.93, 0.07), c0, 12, 4))
    rig.on("head", loft([(0.25, 0, Z + 0.03), (0.32, 0, Z + 0.05), (0.38, 0, Z + 0.05), (0.42, 0, Z + 0.04), (0.50, 0, Z + 0.025), (0.55, 0, Z + 0.005)], [(0.045, 0.05), (0.058, 0.060), (0.046, 0.05), (0.024, 0.030), (0.015, 0.02), (0.003, 0.004)], one("head"), lambda s, q: (0.62 + 0.38 * s, 0.05 + 0.2 * (1 - s), 0.05), 10, 4))
    for m in (1, -1): rig.on("head", loft([(0.355, 0.045 * m, Z + 0.062), (0.360, 0.056 * m, Z + 0.064)], [0.011, 0.003], one("head"), lambda s, q: (1, 1, 0), 6, 1))
    for i in range(7):
        a = (i - 3) * 0.13; d = V((-math.cos(a), math.sin(a), 0)); p = V((-0.24, 0.012 * (i - 3), Z + 0.004 * abs(i - 3))); rig.on("tail", strip([p, p + d * 0.18, p + d * (0.40 - 0.025 * abs(i - 3))], [0.02, 0.036, 0.012], one("tail"), lambda s, e: ((0.85 - 0.75 * s) * (1 - 0.7 * abs(e)), 0.4 + 0.6 * s, 0.6 + 0.4 * s), (0, 1, 0), 2, 4))
    wings = {}
    for sd, m in (("L", 1), ("R", -1)):
        J = [V((0.10, 0.07 * m, Z + 0.03)), V((0.13, 0.30 * m, Z + 0.03)), V((0.10, 0.56 * m, Z + 0.03))]; n = [b("wing_" + sd, "hips", J[0]), b("fore_" + sd, "wing_" + sd, J[1]), b("hand_" + sd, "fore_" + sd, J[2])]; wings[sd] = n
        tip = V((0.02, 0.78 * m, Z + 0.03)); w = chain(n, [0.0, 0.32, 0.68]); rig.on("hips", loft([J[0], J[1], J[2], tip], [(0.03, 0.03), (0.022, 0.02), (0.016, 0.014), (0.004, 0.004)], w, lambda s, q: (0.95 - 0.3 * s, 0.1 + 0.4 * s, 0.3 + 0.5 * s), 8, 5, side=(1, 0, 0)))
        line = lambda s: (J[0].lerp(J[1], s / 0.32) if s < 0.32 else J[1].lerp(J[2], (s - 0.32) / 0.36) if s < 0.68 else J[2].lerp(tip, (s - 0.68) / 0.32))
        for i in range(17):          # (the flight feathers: the inner ones straight back, the outer ones fanned out past the tip)
            s = 0.06 + 0.94 * i / 16; f = smooth01((s - 0.55) / 0.45); a = 0.05 + 1.12 * f; d = V((-math.cos(a), math.sin(a) * m, 0)); ln = 0.30 + 0.17 * f - 0.06 * smooth01((s - 0.9) / 0.1); p = line(s) + V((0, 0, -0.002 * i))
            rig.on("hips", strip([p, p + d * ln * 0.5, p + d * ln * 0.85, p + d * ln], [0.022, 0.038, 0.030, 0.004], (lambda q: lambda _: q)(w(s)), lambda t, e: ((0.80 - 0.72 * t) * (1 - 0.65 * abs(e)), 0.30 + 0.7 * t, 0.4 + 0.6 * t), (1, 0, 0) if f > 0.6 else (0, 1, 0), 2, 3))
        for i in range(9):           # (the short ones over them)
            s = 0.05 + 0.75 * i / 8; p = line(s) + V((0.012, 0, 0.012)); rig.on("hips", strip([p, p + V((-0.08, 0, 0.004)), p + V((-0.16, 0.01 * m, 0))], [0.03, 0.036, 0.008], (lambda q: lambda _: q)(w(s)), lambda t, e: ((0.75 - 0.6 * t) * (1 - 0.5 * abs(e)), 0.15 + 0.3 * t, 0.3 + 0.3 * t), (0, 1, 0), 2, 3))
    BEATS = 4

    def drift(P, u):
        """three beats of its wings and a glide; the body lifts with each stroke down"""
        q = u * BEATS; beat = min(q, 3.0); on = smooth01(q / 0.25) * (1 - smooth01((q - 2.75) / 0.5)); w = math.cos(2 * PI * beat); lag = math.cos(2 * PI * beat - 1.0)
        P.world("hips", ry(-0.05 * on * math.sin(2 * PI * beat)) @ rx(0.09 * math.sin(2 * PI * u)), rig.head["hips"] + V((0, 0, -0.045 * on * math.cos(2 * PI * beat - 0.5) + 0.03 * math.sin(2 * PI * u)))); P.rot("head", ry(0.05 * on * math.sin(2 * PI * beat)) @ rz(0.10 * math.sin(2 * PI * u))); P.rot("tail", ry(0.10 * on * math.sin(2 * PI * beat - 0.8)))
        for sd, m in (("L", 1), ("R", -1)):
            n = wings[sd]; P.rot(n[0], rx(m * (0.14 + on * 0.62 * w)) @ ry(-0.10 * on * math.sin(2 * PI * beat))); P.rot(n[1], rx(m * (-0.06 + on * 0.30 * lag)) @ rz(-m * 0.16 * on * max(0.0, math.sin(2 * PI * beat)))); P.rot(n[2], rx(m * (-0.10 + on * 0.36 * lag)) @ rz(-m * 0.22 * on * max(0.0, math.sin(2 * PI * beat))))
    return rig, dict(clips={"Drift": (drift, T)}, speed=230.0)


# ================================================================================================ the run
CYAN, VIOLET = np.array([0.10, 0.62, 1.0]), np.array([0.52, 0.18, 1.0])


def look(c):
    """the vertex colours as the viewer's light: tint by G, paler where it is most solid, seen through by R"""
    t = c[:, 1:2]; rgb = CYAN * (1 - t) + VIOLET * t; s = c[:, 0:1]; rgb = rgb * (0.75 + 0.5 * s) + 0.55 * np.clip(s - 0.6, 0, 1); return np.hstack([np.clip(rgb, 0, 1), np.clip(s ** 1.1 * 0.95, 0, 1)])


def main():
    for name, make in (("Jelly", jelly), ("Stag", stag), ("Dragon", dragon), ("Raven", raven)):
        if not K.want(name): continue
        K.reset(); rig, S = make(); ob = rig.build(angle=None); me = ob.data
        if "Col" not in me.color_attributes: raise SystemExit("no Col")
        me.color_attributes.active_color = me.color_attributes["Col"]
        try: me.color_attributes.render_color_index = me.color_attributes.active_color_index
        except Exception: pass
        clips = {n: R31.frames(rig, f, T) for n, (f, T) in S["clips"].items()}; acts = {n: R31.key(rig.arm, n, f) for n, f in clips.items()}; got = {}; lo, hi = np.full(3, 1e9), np.full(3, -1e9); sc = bpy.context.scene
        for n, act in acts.items():
            M = R31.matrices(rig, act); T = M[-1][0]; jw, jn = R31.joints(rig, M); rec = {"joint_open_cm": jw, "ends_meet_cm": round(max((M[0][1][b].translation - M[-1][1][b].translation).length for b in rig.order) * 100, 4)}
            for k in range(0, len(M), 4):          # (soft weights: the box from Blender's own skinning)
                sc.frame_set(k // 2); e = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); m = e.to_mesh(); co = np.empty(len(m.vertices) * 3); m.vertices.foreach_get("co", co); e.to_mesh_clear(); co = co.reshape(-1, 3); lo, hi = np.minimum(lo, co.min(0)), np.maximum(hi, co.max(0))
            if "hoof" in S:
                low, planted, slide = 1e9, -1e9, {}
                for t, m in M:
                    for h, at in S["hoof"].items():
                        p = m["foot_" + h] @ at; low = min(low, p.z); u = t / T + S["order"][h]; hold = u % 1.0
                        if n == "Idle": slide.setdefault((h, 0), []).append(p[:2]); planted = max(planted, p.z)
                        elif hold <= S["duty"]: slide.setdefault((h, int(u)), []).append((p.x + S["stride"] * hold, p.y)); planted = max(planted, p.z)
                rec.update(hoof_lowest_cm=round(low * 100, 3), planted_hoof_highest_cm=round(planted * 100, 3), planted_slide_cm=round(max(float((np.array(v).max(0) - np.array(v).min(0)).max()) for v in slide.values()) * 100, 3))
            got[n] = rec
        if "err" in S: got["leg_short_cm"] = round(S["err"][0] * 100, 4)
        T = {n: round((len(f) - 1) / R31.FPS, 4) for n, f in clips.items()}; c = lambda x: round(float(x) * 100, 1)
        rec = {"fbx": f"SK_Creature_{name}.fbx", "height_cm": c(hi[2]), "lowest_cm": c(lo[2]), "length_cm": c(hi[0] - lo[0]), "half_width_cm": c(max(-lo[1], hi[1])), "radius_cm": round(float(max(-lo[1], hi[1])) * 100), "box_cm": [[c(x) for x in lo], [c(x) for x in hi]], "triangles": rig.tris,
               "slots": [m.name for m in me.materials], "bones": len(rig.order), "clips": {n: {"length_s": T[n], "frames": len(f)} for n, f in clips.items()}, "measured": got}
        if "stride" in S: rec["stride_cm"] = c(S["stride"]); rec["walk_speed_cm_s"] = round(S["stride"] * 100 / T["Walk"], 2); rec["feet"] = {f"foot_{h}": {"bone": f"foot_{h}", "hoof_cm": [c(p.x), c(-p.y), c(p.z)]} for h, p in S["hoof"].items()}
        else: rec["drift_speed_cm_s"] = S["speed"]
        base = R31.write(rig, clips, look); rec["read_back"] = R31.read_back(base + ".fbx"); R31.save_json("creature31", name, rec); print("CREATURE31", name, {k: v for k, v in rec.items() if k not in ("slots",)})


main()

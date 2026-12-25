"""The list of 2026-12-24, PR 11: Graymourne after the user's pictures (gray1.png to gray4.png): a port of rough stone ground storeys under
timber-framed plaster storeys jettied on brackets, clay and slate roofs, iron lanterns, hanging signs, awnings, flowers, and a working harbour's
clutter; a watchtower with a cupola, a light tower, a street arch with a timbered gallery, a slip, a crane.

    blender -b -P pipeline/blender_numpy/port31.py -- <out dir> [--only a,b] [--maps <dir of T31_*_D.png>] [--check]

- The wall modules are the town's (README.md of SourceArt/list31): 3 m wide, 3 m a storey, the line at x 0, the outside +X, the foot at z 0,
  the inner face 20 cm in. The ground storey's outer face stands 20 cm out; the `...Up` modules' plaster 45 cm out (timbers to 53), their
  brackets under their own foot, against the storey below (inside its body when that one is jettied too: they are never seen twice).
- The roof is raised EV = 50 cm over the present one: its underside passes the jettied wall's top edge. `Roof` (a 3 m tile falling to +X),
  `RoofTrim` (the eave, 80 cm out), `RoofEndL` / `RoofEndR` (the verge, 75 cm past the gable's line; L at Unreal's +Y), `GableNeg` / `GablePos`
  (low at Unreal's -Y / +Y). For the town's code to lay beside them: `RoofRidge` (3 m of ridge tiles along Y, z 0 at walls' top + half the
  span), `RoofRidgeEnd` (its end over the verge, out +X), and for an odd span `RoofMid` (in place of the two `Roof`s crossed over the middle
  row) and `RoofMidEnd` (its verge and the gable's top, out +X, at the wall's line).
- What hangs on a wall starts at x -20 cm (the wall's mouldings stand that far out of its body).
- Everything is laid into per-material buffers (`poly`, `bar`, `revolve`), faces outward, UVs into the parts of the painted pictures that show
  one thing (a plaster panel, a beam, a plank, a tile's row). `--check` reports each piece's loose parts that touch nothing, and coplanar faces."""
import math, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
import kit31 as k
from kit31 import arch, box, cut, prism
from face_out import face_out
import bmesh

KIT = "port31"; CHECK = "--check" in sys.argv
STONE, TP, WP, CLAY, SLATE, IRON, BRICK, CLOTH, RED = "harbour_stone", "timber_plaster", "wharf_plank", "clay_tile", "slate_tile", "iron_rivet", "brick_soot", "sailcloth", "awning_red"
GREEN, IVY, GOLD, BLUE = "geranium", "ivy_leaf", "gold_leaf", "awning_blue"
IN, OUT, PF, TF, EV, TH = 0.20, 0.20, 0.45, 0.50, 0.50, 0.14          # (inner face, ground face, the jettied plaster and timber faces, the roof's rise, its thickness)
R = random.Random(31); XF = [Matrix.Identity(4)]; BUF = {}
S2 = math.sqrt(2.0); HALF = math.pi / 2; TAU = 2 * math.pi


# ================================================================================================ the buffers
class at_:
    """with at_((x, y, z), yaw, pitch, roll, scale): what is laid inside is laid in that frame"""
    def __init__(s, p=(0, 0, 0), yaw=0.0, pitch=0.0, roll=0.0, sc=1.0):
        s.m = Matrix.Translation(p) @ Matrix.Rotation(yaw, 4, "Z") @ Matrix.Rotation(pitch, 4, "Y") @ Matrix.Rotation(roll, 4, "X") @ Matrix.Diagonal((sc, sc, sc, 1) if not isinstance(sc, tuple) else (*sc, 1))
    def __enter__(s): XF.append(XF[-1] @ s.m)
    def __exit__(s, *a): XF.pop()


def poly(mat, V, F, UV, closed=True, smooth=False):
    """faces F over V with UV a list per face; closed: turned outward by the volume they hold; else as they are wound"""
    M = XF[-1]; V = [M @ Vector(v) for v in V]
    if closed:
        c = sum(V, Vector()) / len(V); vol = 0.0
        for f in F:
            for i in range(1, len(f) - 1): vol += (V[f[0]] - c).dot((V[f[i]] - c).cross(V[f[i + 1]] - c))
        if vol < 0: F = [f[::-1] for f in F]; UV = [u[::-1] for u in UV]
    b = BUF.setdefault(mat, ([], [], [], [])); n = len(b[0]); b[0].extend(V); b[1].extend([[i + n for i in f] for f in F]); b[2].extend(UV); b[3].extend([smooth] * len(F))


def flush():
    for mat, (V, F, UV, S) in BUF.items():
        me = bpy.data.meshes.new(mat); me.from_pydata([tuple(v) for v in V], [], F); uv = me.uv_layers.new(name="UVMap")
        for p, u in zip(me.polygons, UV):
            for li, q in zip(p.loop_indices, u): uv.data[li].uv = q
        k.link(me, mat, mat, False)
        for p, s in zip(me.polygons, S): p.use_smooth = s
    BUF.clear()


# ---- the painted pictures' parts (u0, v0, u1, v1; v up)
PLASTER = [(0.015, 0.34, 0.375, 0.67), (0.56, 0.34, 0.90, 0.62), (0.015, 0.01, 0.37, 0.20), (0.545, 0.01, 0.90, 0.19), (0.58, 0.85, 0.94, 0.985)]
OAK = [((0.02, 0.748, 0.90, 0.808), "u", 1.76), ((0.405, 0.02, 0.505, 0.55), "v", 1.06), ((0.55, 0.227, 0.90, 0.298), "u", 0.8)]
WOOD = [((0.108, 0.01, 0.293, 0.99), "v", 1.5), ((0.312, 0.01, 0.495, 0.99), "v", 1.5), ((0.515, 0.01, 0.697, 0.99), "v", 1.5), ((0.715, 0.01, 0.90, 0.99), "v", 1.5)]
SLATES = [(0.0, 0.65, 0.335, 0.825), (0.35, 0.645, 0.90, 0.825), (0.135, 0.45, 0.615, 0.63), (0.64, 0.45, 1.0, 0.63), (0.0, 0.245, 0.405, 0.435), (0.42, 0.24, 0.935, 0.43), (0.0, 0.03, 0.27, 0.222), (0.285, 0.03, 0.805, 0.222)]


def grain(kind, pick=None):
    """(material, a function of (across 0..1, along 0..1 of one length) -> uv, that length in metres)"""
    src = OAK if kind == "oak" else WOOD; (u0, v0, u1, v1), ax, L = src[pick % len(src)] if pick is not None else R.choice(src)
    fl = R.random() < 0.5
    def f(a, s):
        if fl: s = 1 - s
        return (u0 + (u1 - u0) * s, v0 + (v1 - v0) * a) if ax == "u" else (u0 + (u1 - u0) * a, v0 + (v1 - v0) * s)
    return (TP if kind == "oak" else WP), f, L


def bar(p0, p1, w, d, kind="oak", n=(1, 0, 0), segs=1, bend=0.0, ch=0.0, rough=0.0, taper=1.0, back=False, pick=None, sag=0.0):
    """a timber from p0 to p1: w across, d deep along n (its depth's way), chamfered by ch, bowed by bend across and sag along n, its width rough;
    its ends stay where they are. back: the edge at -n square (against a wall)"""
    P0, P1 = Vector(p0), Vector(p1); L = (P1 - P0).length; t = (P1 - P0) / L; N = Vector(n)
    if abs(t.dot(N.normalized())) > 0.98: N = Vector((1, 0, 0)) if abs(t.x) < 0.9 else Vector((0, 0, 1))
    N = (N - t * N.dot(t)).normalized(); S = t.cross(N)
    mat, uvf, Lg = grain(kind, pick); reps = max(1, math.ceil(L / (Lg * 1.35))); segs = max(1, math.ceil(segs / reps)) * reps; off = 0.0 if reps > 1 else R.uniform(0, max(0.0, 1 - L / Lg)); k1 = 1.0 if reps > 1 else min(1.0, L / Lg)
    hw, hd = w / 2, d / 2; c = min(ch, hw * 0.6, hd * 0.8)
    sec = [(-hw, -hd), (-hw, hd - c), (-hw + c, hd), (hw - c, hd), (hw, hd - c), (hw, -hd)] if c and back else \
          [(-hw, -hd + c), (-hw, hd - c), (-hw + c, hd), (hw - c, hd), (hw, hd - c), (hw, -hd + c), (hw - c, -hd), (-hw + c, -hd)] if c else [(-hw, -hd), (-hw, hd), (hw, hd), (hw, -hd)]
    m = len(sec); per = [0.0]
    for i in range(m): a, b = sec[i], sec[(i + 1) % m]; per.append(per[-1] + math.hypot(a[0] - b[0], a[1] - b[1]))
    pp = [1 - abs(1 - 2 * q / per[-1]) for q in per]; V, F, UV = [], [], []
    for j in range(segs + 1):
        f = j / segs; q = math.sin(math.pi * f); e = bend * q + (R.uniform(-1, 1) * rough if 0 < j < segs else 0.0); g = sag * q; z = (1 + (R.uniform(-1, 1) * rough * 4 if 0 < j < segs else 0)) * (1 + (taper - 1) * f)
        o = P0 + t * L * f + S * e + N * g; V += [o + S * a * z + N * b * (1 + (taper - 1) * f) for a, b in sec]
    al = [off + k1 * j / segs if reps == 1 else 1 - abs(1 - ((j / segs * reps) % 2)) for j in range(segs + 1)]
    for j in range(segs):
        for i in range(m):
            i1 = (i + 1) % m; F.append([j * m + i, j * m + i1, (j + 1) * m + i1, (j + 1) * m + i]); UV.append([uvf(pp[i], al[j]), uvf(pp[i + 1], al[j]), uvf(pp[i + 1], al[j + 1]), uvf(pp[i], al[j + 1])])
    for j in (0, segs):
        o = list(range(m)) if j else list(range(m - 1, -1, -1)); F.append([j * m + i for i in o]); UV.append([uvf(0.5 + sec[i][0] / w * 0.9, 0.5 + sec[i][1] / Lg) for i in o])
    poly(mat, V, F, UV)


def plank(size, at, kind="wood", yaw=0.0, pitch=0.0, roll=0.0):
    """a board size (x, y, z) m, its grain along its longest side, its middle at `at`"""
    with at_(at, yaw, pitch, roll):
        a = max(range(3), key=lambda i: size[i]); o = [i for i in range(3) if i != a]; th = min(o, key=lambda i: size[i]); wd = [i for i in o if i != th][0]
        p = [0.0] * 3; p[a] = size[a] / 2; n = [0.0] * 3; n[th] = 1.0; bar([-q for q in p], p, size[wd], size[th], kind, n)


def tiled(mat, V, F, closed=True, t=None):
    """faces whose UVs are their own place in metres / tile (stone, brick, cloth)"""
    t = t or k.tile_m(mat); UV = []; P = [Vector(v) for v in V]
    for f in F:
        n = (P[f[1]] - P[f[0]]).cross(P[f[2]] - P[f[0]]); ax = max(range(3), key=lambda i: abs(n[i]))
        UV.append([(a / t, b / t) for a, b in (((P[i].y, P[i].z) if ax == 0 else (P[i].x, P[i].z) if ax == 1 else (P[i].x, P[i].y)) for i in f)])
    poly(mat, V, F, UV, closed)


BOXF = [[0, 1, 3, 2], [4, 6, 7, 5], [0, 4, 5, 1], [2, 3, 7, 6], [0, 2, 6, 4], [1, 5, 7, 3]]


def block(mat, size, at, bevel=0.0, rough=0.0, t=None, taper=1.0):
    """a stone, brick or iron box, its foot's middle at `at`; bevelled and uneven: laid by its place, so courses run on"""
    x, y, z = size[0] / 2, size[1] / 2, size[2]; A = Vector(at); j = lambda: R.uniform(-rough, rough)
    if not bevel:
        V = [A + Vector((sx * x * (taper if sz else 1) + j(), sy * y * (taper if sz else 1) + j(), sz * z)) for sx in (-1, 1) for sy in (-1, 1) for sz in (0, 1)]; tiled(mat, V, BOXF, t=t); return
    b = min(bevel, x * 0.8, y * 0.8, z * 0.4); V = []; F = []
    for zz, e in ((0, b), (b, 0), (z - b, 0), (z, b)):          # (a ring of eight at each height: its corners cut)
        X, Y = x - e, y - e
        for q in ((X, -Y + b), (X, Y - b), (X - b, Y), (-X + b, Y), (-X, Y - b), (-X, -Y + b), (-X + b, -Y), (X - b, -Y)): V.append(A + Vector((q[0] + j(), q[1] + j(), zz)))
    for r in range(3): F += [[r * 8 + i, r * 8 + (i + 1) % 8, (r + 1) * 8 + (i + 1) % 8, (r + 1) * 8 + i] for i in range(8)]
    F += [list(range(7, -1, -1)), list(range(24, 32))]; tiled(mat, V, F, t=t)


def revolve(prof, seg=16, mat=WP, at=(0, 0, 0), kind=None, smooth=True, t=None, axis=None, arc0=0.0):
    """a turned shape [(r, z)...] (its profile starts and ends at r 0, or closes on itself). kind: "wood" / "oak": each segment a stave of the
    picture; else by metres"""
    V, F, UV = [], [], []; n = len(prof); al = [0.0]
    for (a, b), (c, d) in zip(prof, prof[1:]): al.append(al[-1] + math.hypot(c - a, d - b))
    for r, z in prof: V += [(r * math.cos(TAU * i / seg + arc0), r * math.sin(TAU * i / seg + arc0), z) for i in range(seg)]
    fs = [grain(kind)[1] for _ in range(seg)] if kind else None; tm = t or (k.tile_m(mat) if not kind else 1); girth = TAU * max(r for r, _ in prof)
    if not kind and t is None: girth = max(1, round(girth / tm)) * tm          # (the pattern whole round it)
    for j in range(n - 1):
        for i in range(seg):
            i1 = (i + 1) % seg; q = [j * seg + i, j * seg + i1, (j + 1) * seg + i1, (j + 1) * seg + i]
            if kind: g = fs[i]; s0, s1 = al[j] / al[-1], al[j + 1] / al[-1]; u = [g(0.1, s0), g(0.9, s0), g(0.9, s1), g(0.1, s1)]
            else: u = [(a * girth / seg / tm, b / tm) for a, b in ((i, al[j]), (i + 1, al[j]), (i + 1, al[j + 1]), (i, al[j + 1]))]
            keep = [w for w in range(4) if not ((prof[j][0] < 1e-6 and w == 1) or (prof[j + 1][0] < 1e-6 and w == 3))]
            if len(keep) > 2: F.append([q[w] for w in keep]); UV.append([u[w] for w in keep])
    with at_(at, 0, HALF if axis == "X" else 0, HALF if axis == "Y" else 0): poly(mat, V, F, UV, True, smooth)


def pipe(pts, r, mat=IRON, seg=5, t=0.5, closed=False, smooth=True, taper=1.0):
    """a rod, a rope along pts"""
    P = [Vector(p) for p in pts]; V, F, UV = [], [], []; ref = None; L = 0.0; n = len(P); Ls = []
    for i, p in enumerate(P):
        a = (P[i] - P[i - 1]) if i or closed else (P[1] - P[0]); b = (P[(i + 1) % n] - P[i]) if i + 1 < n or closed else a; d = (a.normalized() + b.normalized()); d = d.normalized() if d.length > 1e-4 else a.normalized()
        if ref is None: ref = Vector((0, 0, 1)) if abs(d.z) < 0.9 else Vector((1, 0, 0))
        s = d.cross(ref).normalized(); ref = s.cross(d); L += (P[i] - P[i - 1]).length if i else 0; Ls.append(L); q = r * (1 + (taper - 1) * i / max(1, n - 1))
        V += [p + (s * math.cos(TAU * j / seg) + ref * math.sin(TAU * j / seg)) * q for j in range(seg)]
    for i in range(n if closed else n - 1):
        i1 = (i + 1) % n; l1 = Ls[i1] if i1 else L + (P[0] - P[-1]).length
        for j in range(seg): j1 = (j + 1) % seg; F.append([i * seg + j, i * seg + j1, i1 * seg + j1, i1 * seg + j]); UV.append([(j / seg * 0.2, Ls[i] / t), ((j + 1) / seg * 0.2, Ls[i] / t), ((j + 1) / seg * 0.2, l1 / t), (j / seg * 0.2, l1 / t)])
    if not closed: F += [list(range(seg - 1, -1, -1)), [(n - 1) * seg + j for j in range(seg)]]; UV += [[(0.1, 0.1)] * seg] * 2
    poly(mat, V, F, UV, True, smooth)


def quad(mat, a, b, c, d, uv, two=0.0):
    """one face a, b, c, d (its front where they turn left); two: its back too, that far behind"""
    poly(mat, [a, b, c, d], [[0, 1, 2, 3]], [uv], False)
    if two:
        A, B, C = Vector(a), Vector(b), Vector(c); n = (B - A).cross(C - A).normalized() * two; poly(mat, [Vector(q) - n for q in (d, c, b, a)], [[0, 1, 2, 3]], [uv[::-1]], False)


# ================================================================================================ the check
def check(name, wall):
    """the piece's loose parts that hang on nothing (a chain of parts that touch, from the ground (z 0 and lower) or the wall), and the faces that lie
    on another's plane facing the same way over each other"""
    obs = k.parts(); dg = bpy.context.evaluated_depsgraph_get(); V, F, pid = [], [], []
    for o in obs:
        me = o.evaluated_get(dg).to_mesh(); n = len(V); V += [o.matrix_world @ v.co for v in me.vertices]; me.calc_loop_triangles(); pid += [(o.name, q.polygon_index) for q in me.loop_triangles]; F += [[i + n for i in q.vertices] for q in me.loop_triangles]
    key = {}; ix = [key.setdefault((round(v.x, 4), round(v.y, 4), round(v.z, 4)), i) for i, v in enumerate(V)]; par = list(range(len(V)))
    def find(a):
        while par[a] != a: par[a] = par[par[a]]; a = par[a]
        return a
    for f in F:
        for i in f[1:]: par[find(ix[i])] = find(ix[f[0]])
    isl = {}
    for f in F: isl.setdefault(find(ix[f[0]]), []).append(f)
    L = list(isl.values()); T = []
    for fs in L:
        ids = sorted({i for f in fs for i in f}); m = {i: j for j, i in enumerate(ids)}; vs = [V[i] for i in ids]; c = sum(vs, Vector()) / len(vs)
        T.append((BVHTree.FromPolygons([v + Vector([math.copysign(0.006, v[a] - c[a]) if abs(v[a] - c[a]) > 1e-5 else 0.0 for a in range(3)]) for v in vs], [[m[i] for i in f] for f in fs]), [min(v[a] for v in vs) - 0.008 for a in range(3)], [max(v[a] for v in vs) + 0.008 for a in range(3)]))
    held = [i for i, t in enumerate(T) if (t[1][2] <= 0.0 if wall is None else t[1][0] <= wall)]; seen = set(held); Q = list(held)
    while Q:
        a = Q.pop()
        for b in range(len(T)):
            if b in seen or any(T[a][1][x] > T[b][2][x] or T[b][1][x] > T[a][2][x] for x in range(3)): continue
            inside = len(L[a]) <= 90 and all(T[a][1][x] <= T[b][1][x] and T[a][2][x] >= T[b][2][x] for x in range(3))
            if inside or T[a][0].overlap(T[b][0]): seen.add(b); Q.append(b)
    loose = [i for i in range(len(T)) if i not in seen]
    tree = BVHTree.FromPolygons(V, F); nf = [(V[f[1]] - V[f[0]]).cross(V[f[2]] - V[f[0]]) for f in F]; bad = []
    for i, f in enumerate(F):
        if nf[i].length < 1e-5: continue
        c = sum((V[j] for j in f), Vector()) / len(f); n = nf[i].normalized()
        for _, _, j, _ in tree.find_nearest_range(c, 0.0008):
            if pid[j] != pid[i] and nf[j].length > 1e-5 and n.dot(nf[j].normalized()) > 0.999 and not set(ix[q] for q in f) & set(ix[q] for q in F[j]): bad.append((round(c.x, 2), round(c.y, 2), round(c.z, 2))); break
    print(f"CHECK31 {name}: {len(L)} parts, loose {len(loose)} {[tuple(round((T[i][1][a] + T[i][2][a]) / 2, 2) for a in range(3)) for i in loose[:6]]}, coplanar {len(bad)} {bad[:5]}")


def done(name, wall=None, **n):
    flush()
    if CHECK: check(name, wall)
    if name.startswith(("Sign", "Dormer")):          # (their figures and cheeks were wound inside out: seen through from one side)
        ob = k.join(k.parts(), name); bm = bmesh.new(); bm.from_mesh(ob.data); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.00002)
        print("FACEOUT", name, face_out(bm)); bm.to_mesh(ob.data); bm.free()
    k.export(name, KIT, **n)


def piece(name):
    """begin a piece if it is wanted: its own random stream, so --only gives the same piece"""
    if not k.want(name): return False
    R.seed(name); BUF.clear(); return True


# ================================================================================================ the walls
def clip(P, a, b, c):
    """a convex polygon [(y, z)] kept where a*y + b*z <= c"""
    out = []
    for i, p in enumerate(P):
        q = P[(i + 1) % len(P)]; dp, dq = a * p[0] + b * p[1] - c, a * q[0] + b * q[1] - c
        if dp <= 1e-9: out.append(p)
        if (dp < -1e-9 and dq > 1e-9) or (dp > 1e-9 and dq < -1e-9): t = dp / (dp - dq); out.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t))
    return out


def panel(P, x=0.0, front=True, cell=None):
    """a plaster face over the convex outline P [(y, z)] at x: one panel of the picture"""
    a, b = min(p[0] for p in cell or P), max(p[0] for p in cell or P); c, d = min(p[1] for p in cell or P), max(p[1] for p in cell or P)
    r = R.choice(PLASTER[:2] if (b - a) < 1.6 * (d - c) else PLASTER); fu, fv = R.random() < 0.5, R.random() < 0.5; m = max(b - a, 0.6), max(d - c, 0.6)
    uv = [(r[0] + (r[2] - r[0]) * ((1 - (y - a) / m[0]) if fu else (y - a) / m[0]), r[1] + (r[3] - r[1]) * ((1 - (z - c) / m[1]) if fv else (z - c) / m[1])) for y, z in P]
    V = [(x, y, z) for y, z in P]; F = list(range(len(P))); poly(TP, V, [F if front else F[::-1]], [uv if front else uv[::-1]], False)


def plaster(ys, zs, hole=None, xo=PF, xi=-IN, clips=(), sides=True):
    """a plastered wall body: its faces in cells (ys, zs), each a plaster panel of the picture; hole (y0, y1, z0, z1): cells left out, its reveals"""
    lo, hi = min(ys), max(ys)
    for a, b in zip(ys, ys[1:]):
        for c, d in zip(zs, zs[1:]):
            if hole and a >= hole[0] - 1e-6 and b <= hole[1] + 1e-6 and c >= hole[2] - 1e-6 and d <= hole[3] + 1e-6: continue
            Q = [(a, c), (b, c), (b, d), (a, d)]; P = Q
            for q in clips: P = clip(P, *q) if len(P) > 2 else P
            if len(P) > 2: panel(P, xo, True, Q); panel(P, xi, False, Q)
    r = PLASTER[0]; u = [(r[0], r[1]), (r[2], r[1]), (r[2], r[3]), (r[0], r[3])]
    def strip(p, q, inward):          # (a face through the wall's depth along p-q)
        a, b = (xi, *p), (xo, *p); c, d = (xo, *q), (xi, *q)
        quad(TP, a, b, c, d, u) if inward else quad(TP, d, c, b, a, u[::-1])
    if hole:
        y0, y1, z0, z1 = hole; strip((y0, z0), (y0, z1), False); strip((y1, z0), (y1, z1), True); strip((y0, z0), (y1, z0), True); strip((y0, z1), (y1, z1), False)
    if sides:
        O = [(lo, zs[0]), (hi, zs[0]), (hi, zs[-1]), (lo, zs[-1])]
        for q in clips: O = clip(O, *q)
        for i, p in enumerate(O): strip(p, O[(i + 1) % len(O)], False)


def stud(y0, z0, y1, z1, w=0.16, bend=0.0, segs=3, d=0.10, proud=TF):
    """a timber on a framed face from (y0, z0) to (y1, z1), standing out to `proud`"""
    x = proud - d / 2; bar((x, y0, z0), (x, y1, z1), w, d, "oak", (1, 0, 0), segs, bend, 0.02, 0.006, back=True)


def frame_up(brackets=True, z1=3.0, y0=-1.5, y1=1.5, plate=True, posts=True):
    """a jettied storey's own timbers: the bressummer, the plate, a half post at each side (its other half is the next module's), the joists' ends
    and knee brackets under it, the boards of its underside"""
    L = y1 - y0
    bar((TF - 0.05, y0, 0.13), (TF - 0.05, y1, 0.13), 0.26, 0.16, "oak", (1, 0, 0), 4, 0.0, 0.03, 0.004, back=True, pick=0)
    if plate: bar((TF - 0.05, y0, z1 - 0.1), (TF - 0.05, y1, z1 - 0.1), 0.2, 0.11, "oak", (1, 0, 0), 4, 0.0, 0.02, 0.004, back=True, pick=0)
    if posts:
        for y, s in ((y0, 1), (y1, -1)): bar((TF - 0.05, y + s * 0.055, 0.2), (TF - 0.05, y + s * 0.055, z1 - 0.15), 0.11, 0.10, "oak", (1, 0, 0), 1, back=True)
    plank((0.30, L, 0.03), (0.30, (y0 + y1) / 2, -0.012), "wood")
    if brackets:
        n = max(1, round(L / 1.5))
        for i in range(n): knee(y0 + (i + 0.5) * L / n)
        for i in range(n * 2): y = y0 + (i + 0.5 + (0.17 if i % 2 else -0.17)) * L / (n * 2); bar((0.12, y, -0.09), (0.435, y, -0.09), 0.13, 0.15, "oak", (0, 0, 1), ch=0.015)


def knee(y, x0=0.17, x1=0.435, h=0.55, w=0.13, z=0.0):
    """a curved bracket under a jetty: against the wall below at x0, carrying at x1, its top at z"""
    n = 5; P = [(x0, 0.0), (x0, -h)] + [(x0 + 0.07 + (x1 - x0 - 0.07) * (1 - math.cos(HALF * i / n)), -h + (h - 0.12) * math.sin(HALF * i / n)) for i in range(n + 1)] + [(x1, 0.0)]
    m = len(P); V = [(a, y + s * w / 2, z + b) for s in (-1, 1) for a, b in P]; g = OAK[1][0]; uv = lambda a, b: (g[0] + (g[2] - g[0]) * min(1, max(0, (a - x0) / max(0.27, x1 - x0))), g[1] + (g[3] - g[1]) * min(1, (b + h) / (h * 1.8)))
    F = []; UV = []
    for i in range(1, m - 1):          # (its two cheeks as fans from the top corner by the wall)
        F += [[0, i + 1, i], [m, m + i, m + i + 1]]; UV += [[uv(*P[0]), uv(*P[i + 1]), uv(*P[i])], [uv(*P[0]), uv(*P[i]), uv(*P[i + 1])]]
    for i in range(m): j = (i + 1) % m; F.append([i, j, m + j, m + i]); UV.append([uv(x0, P[i][1]), uv(x0, P[j][1]), uv(x0 + 0.13, P[j][1]), uv(x0 + 0.13, P[i][1])])
    poly(TP, V, F, UV)


def stones(spots):
    """rough blocks standing a little out of the ground storey's face at (y, z, w, h)"""
    for y, z, w, h in spots: block(STONE, (0.12, w, h), (OUT - 0.01 + R.uniform(-0.015, 0.02), y, z), 0.03, 0.012)


def stone_wall(hole=None, arched=0.0):
    """the ground storey's body: rubble, its hole a rectangle or (arched: the rise) with a segmental head"""
    o = box((IN + OUT, 3.0, 3.0), mat=STONE)
    if hole:
        y0, y1, z0, z1 = hole; w = y1 - y0
        if arched: cut(o, prism(arch(w, z1 - z0, z1 - z0 - arched, 6, False, (y0 + y1) / 2, z0), 1.2, mat=STONE))
        else: cut(o, box((1.2, w, z1 - z0), at=(0, (y0 + y1) / 2, z0), mat=STONE))


def plinth(gap=0.0, h=0.42):
    for s in ((-1, 1) if gap else (0,)):
        L = 1.5 - gap if gap else 3.0; y = s * (gap + L / 2)
        tiled(STONE, [(OUT - 0.03, y + a * L / 2, z) for a in (-1, 1) for z in (0, h)] + [(OUT + 0.09, y + a * L / 2, z) for a in (-1, 1) for z in (0, h - 0.07)], BOXF)


def voussoirs(pts, n, w, d=0.14, x=OUT, h=0.24):
    """n stones set along the curve pts [(y, z)], each w wide, standing up from it"""
    if pts[0][0] > pts[-1][0]: pts = pts[::-1]
    for i in range(n):
        f = (i + 0.5) / n * (len(pts) - 1); a, b = pts[int(f)], pts[min(len(pts) - 1, int(f) + 1)]; q = f - int(f); y, z = a[0] + (b[0] - a[0]) * q, a[1] + (b[1] - a[1]) * q; th = math.atan2(b[1] - a[1], b[0] - a[0])
        with at_((0, y, z), 0, 0, th): block(STONE, (d, w, h), (x, 0, 0.0), 0.02, 0.006)


def surround(y0, y1, z0, z1, kind):
    """a ground window's frame: oak with shutters ("A"), dressed stones with a segmental arch ("B"), a stone sill and lintel ("C")"""
    w = y1 - y0; c = (y0 + y1) / 2
    if kind == "A":
        bar((OUT + 0.02, y0 - 0.22, z1 + 0.1), (OUT + 0.02, y1 + 0.22, z1 + 0.1), 0.2, 0.14, "oak", (1, 0, 0), 3, 0.0, 0.02, 0.006, back=True)
        for y in (y0 - 0.044, y1 + 0.044): bar((OUT + 0.0, y, z0 - 0.02), (OUT + 0.0, y, z1 + 0.02), 0.1, 0.10, "oak", (1, 0, 0), 1, back=True)
        bar((OUT + 0.05, y0 - 0.16, z0 - 0.06), (OUT + 0.05, y1 + 0.16, z0 - 0.06), 0.1, 0.2, "oak", (1, 0, 0), 1, 0, 0.015)
        for s, y in ((-1, y0 - 0.1), (1, y1 + 0.1)): shutter(y + s * w * 0.27, z0, w * 0.5, z1 - z0)
    elif kind == "B":
        A = arch(w, z1 - z0, z1 - z0 - 0.26, 6, False, c, z0)[1:-1]; voussoirs([(y, z - 0.007) for y, z in A], 7, w / 7 * 1.12)
        for s, y in ((-1, y0 - 0.112), (1, y1 + 0.112)):
            for i in range(3): block(STONE, (0.14, 0.24 if i % 2 else 0.30, 0.27), (OUT, y + s * (0.03 if i % 2 == 0 else 0), z0 + i * 0.275), 0.02, 0.006)
        block(STONE, (0.24, w + 0.5, 0.13), (OUT + 0.02, c, z0 - 0.13), 0.02)
    else:
        block(STONE, (0.16, w + 0.5, 0.24), (OUT, c, z1 - 0.006), 0.02, 0.004); block(STONE, (0.24, w + 0.4, 0.12), (OUT + 0.02, c, z0 - 0.12), 0.02)
        for y in (y0 - 0.094, y1 + 0.094): block(STONE, (0.12, 0.2, z1 - z0), (OUT, y, z0), 0.02, 0.004)


def shutter(y, z, w, h, x=OUT + 0.03):
    """a boarded shutter laid open against the wall"""
    for i in range(3): plank((0.035, w / 3 - 0.008, h), (x, y + (i - 1) * w / 3, z + h / 2), "wood")
    for q in (0.2, 0.8): plank((0.03, w - 0.03, 0.09), (x + 0.03, y, z + h * q), "wood")


def ground(F, kind):
    """the ground storey's modules of facing F: kind "A", "B" or "C" """
    if piece(F + "_Wall"):
        stone_wall(); plinth(); stones([(-0.9, 0.9, 0.5, 0.24), (0.55, 1.6, 0.42, 0.26), (-0.35, 2.2, 0.55, 0.2), (1.1, 0.62, 0.36, 0.22)] if kind != "C" else [(-0.6, 1.3, 0.46, 0.22), (0.8, 2.1, 0.5, 0.24)])
        done(F + "_Wall", -0.19)
    W1 = {"A": (-0.42, 0.42, 1.05, 2.05), "B": (-0.45, 0.45, 0.95, 2.1), "C": (-0.4, 0.4, 1.1, 2.1)}[kind]; W2 = {"A": (-0.62, 0.62, 1.0, 2.1), "B": (-0.7, 0.7, 0.9, 2.2), "C": (-0.65, 0.65, 1.0, 2.15)}[kind]
    for nm, h in (("_WallWindow", W1), ("_WallWindow2", W2)):
        if piece(F + nm):
            stone_wall(h, 0.26 if kind == "B" else 0.0); plinth(); surround(*h, kind)
            if h is W2:          # (a post in its middle: two lights)
                if kind != "C": bar((0.08, 0, h[2] - 0.01), (0.08, 0, h[3] + 0.01), 0.1, 0.12, "oak", (1, 0, 0), 1, 0, 0.015)
                else: block(STONE, (0.14, 0.12, h[3] - h[2] + 0.02), (0.08, 0, h[2] - 0.01), 0.02)
            stones([(-1.15, 2.3, 0.4, 0.2), (1.12, 0.6, 0.42, 0.22)]); done(F + nm, -0.19, hole=list(h))
    if piece(F + "_Doorway"):
        stone_wall((-0.58, 0.58, -0.1, 2.18)); plinth(0.80 if kind == "A" else 0.95)
        if kind == "A":
            bar((OUT + 0.03, -1.0, 2.30), (OUT + 0.03, 1.0, 2.30), 0.24, 0.18, "oak", (1, 0, 0), 4, 0, 0.025, 0.006, back=True)
            for s in (-1, 1): bar((OUT + 0.02, s * 0.67, 0), (OUT + 0.02, s * 0.67, 2.2), 0.18, 0.16, "oak", (1, 0, 0), 3, s * 0.02, 0.02, 0.004, back=True)
        else:
            for s in (-1, 1):
                for i in range(7): block(STONE, (0.16, 0.24 if i % 2 else 0.34, 0.305), (OUT, s * (0.71 if i % 2 else 0.76), i * 0.31), 0.02, 0.006)
            if kind == "B":          # (a relieving arch over a square head)
                voussoirs([(-0.95 * math.cos(math.pi * (0.10 + 0.80 * i / 12)), 1.98 + 0.60 * math.sin(math.pi * (0.10 + 0.80 * i / 12))) for i in range(13)], 9, 0.25, 0.15); block(STONE, (0.12, 1.2, 0.2), (OUT, 0, 2.174), 0.02)
            else: block(STONE, (0.18, 1.75, 0.28), (OUT, 0, 2.174), 0.025, 0.004); block(STONE, (0.34, 1.95, 0.1), (OUT + 0.08, 0, 2.46), 0.02)
        done(F + "_Doorway", -0.19, door=[1.16, 2.18])
    if piece(F + "_Pillar"): quoins(0.56, 0.0, 3.0); done(F + "_Pillar")


def quoins(w, z0, z1, at=(0, 0)):
    """a corner of dressed blocks laid long and short, w across"""
    n = round((z1 - z0) / 0.3); h = (z1 - z0) / n; block(STONE, (w * 0.8, w * 0.8, z1 - z0), (*at, z0))
    for i in range(n): a = w * (1.14 if i % 2 else 0.88); block(STONE, (a, w * 2.02 - a, h - 0.008), (*at, z0 + i * h + 0.004), 0.022, 0.008)


def upper(F, kind):
    """the jettied storey's modules, and the gable's"""
    ys, zs = [-1.5, -0.5, 0.5, 1.5], [0.0, 1.45, 3.0]; X2 = dict(d=0.08, proud=TF - 0.012)          # (a cross's under timber)
    def wall():
        if kind == "A":
            stud(-1.4, 1.42, 1.4, 1.42, 0.16, 0.012); stud(-0.5, 0.24, -0.5, 1.36, bend=0.02); stud(0.5, 0.24, 0.5, 1.36, bend=-0.02); stud(0.0, 1.5, 0.0, 2.82, bend=0.015)
            stud(-1.42, 0.26, -0.55, 1.36, 0.15, 0.045, 5); stud(1.42, 0.26, 0.55, 1.36, 0.15, -0.045, 5); stud(-1.42, 1.9, -0.72, 2.84, 0.14, -0.04, 4); stud(1.42, 1.9, 0.72, 2.84, 0.14, 0.04, 4)
        elif kind == "B":
            stud(-1.4, 1.55, 1.4, 1.55, 0.16, -0.012); stud(-0.75, 1.62, -0.75, 2.82, bend=0.015); stud(0.75, 1.62, 0.75, 2.82, bend=-0.015); stud(0.0, 1.62, 0.0, 2.82, 0.14)
            for c in (-0.75, 0.75): stud(c - 0.62, 0.28, c + 0.62, 1.47, 0.14, 0.05, 4); stud(c + 0.62, 0.28, c - 0.62, 1.47, 0.14, 0.05, 4, **X2)
            stud(0, 0.24, 0, 1.48, 0.17)
        else:
            stud(-1.4, 1.5, 1.4, 1.5, 0.15)
            for i in range(-3, 4): stud(i * 0.375, 0.24, i * 0.375, 1.43, 0.13, R.uniform(-0.012, 0.012)); stud(i * 0.375, 1.57, i * 0.375, 2.82, 0.13, R.uniform(-0.012, 0.012))
    if piece(F + "_WallUp"): plaster(ys, zs); frame_up(); wall(); done(F + "_WallUp", -0.19)
    for nm, h in (("_WallWindowUp", (-0.5, 0.5, 0.98, 2.2)), ("_WallWindow2Up", (-0.95, 0.95, 0.92, 2.25))):
        if not piece(F + nm): continue
        y0, y1, z0, z1 = h; plaster([-1.5, y0, y1, 1.5], [0.0, z0, z1, 3.0], h); frame_up()
        for y in (y0 - 0.07, y1 + 0.07): stud(y, 0.24, y, 2.82, 0.15, 0.0, 2)
        bar((TF + 0.02, y0 - 0.2, z0 - 0.05), (TF + 0.02, y1 + 0.2, z0 - 0.05), 0.13, 0.18, "oak", (1, 0, 0), 2, 0, 0.02); stud(y0 - 0.02, z1 + 0.07, y1 + 0.02, z1 + 0.07, 0.15, 0.0, 2, 0.12, TF + 0.02)
        nl = 2 if nm == "_WallWindowUp" else 3
        for i in range(1, nl): y = y0 + (y1 - y0) * i / nl; bar((TF - 0.09, y, z0 - 0.01), (TF - 0.09, y, z1 + 0.01), 0.08, 0.10, "oak", (1, 0, 0), 1, 0, 0.012)
        if nl == 3: bar((TF - 0.09, y0 - 0.01, z0 + 0.88), (TF - 0.09, y1 + 0.01, z0 + 0.88), 0.07, 0.08, "oak", (1, 0, 0), 1)
        if kind == "C":
            for y in ([-1.0, 1.0] if nl == 2 else []): stud(y, 0.24, y, 2.82, 0.13)
            for i in range(-2, 3): y = i * (0.33 if nl == 3 else 0.2); stud(y, 0.24, y, z0 - 0.1, 0.11)
        elif kind == "B":
            stud(y0 + 0.05, 0.28, y1 - 0.05, z0 - 0.13, 0.13, 0.02); stud(y1 - 0.05, 0.28, y0 + 0.05, z0 - 0.13, 0.13, 0.02, **X2)
            if nl == 2:
                for s in (-1, 1): stud(s * 1.38, 1.6, s * 0.66, 1.6, 0.13); stud(s * 1.42, 0.26, s * 0.62, 1.55, 0.14, s * -0.03)
        else:
            stud(0, 0.24, 0, z0 - 0.1, 0.14)
            if nl == 2:
                for s in (-1, 1): stud(s * 1.42, 0.26, s * 0.62, 1.66, 0.15, s * -0.045, 4); stud(s * 1.38, 2.1, s * 0.66, 2.1, 0.12)
            else:
                for s in (-1, 1): stud(s * 0.5, 0.24, s * 0.5, z0 - 0.1, 0.13)
        if (kind, nl) in (("A", 3), ("B", 2)): flowerbox(TF + 0.11, 0, z0 - 0.34, (y1 - y0) + 0.05)
        done(F + nm, -0.19, hole=list(h))
    if piece(F + "_PillarUp"):
        a = PF
        for q in range(4):
            with at_((0, 0, 0), q * HALF):
                panel([(-a, 0), (a, 0), (a, 3), (-a, 3)], a)
                bar((0.42, 0.42, 0.02), (0.42, 0.42, 3.0), 0.21, 0.21, "oak", (1, 0, 0), 4, 0.0, 0.03, 0.004)
                bar((TF - 0.05, -0.33, 0.13), (TF - 0.05, 0.33, 0.13), 0.26, 0.16, "oak", (1, 0, 0), 1, back=True); bar((TF - 0.05, -0.33, 2.9), (TF - 0.05, 0.33, 2.9), 0.2, 0.11, "oak", (1, 0, 0), 1, back=True)
        plank((1.02, 1.02, 0.04), (0, 0, 0.0), "wood"); plank((1.0, 1.0, 0.03), (0, 0, 2.98), "wood"); done(F + "_PillarUp")
    for nm, s in (("_GableNeg", 1), ("_GablePos", -1)):          # (Neg: low at Unreal's -Y, Blender's +Y)
        if not piece(F + nm): continue
        R.seed(F + "_Gable"); g = lambda h: s * (1.5 - h); E = 0.5 - 0.03          # (h: from the low side; the roof's underside at z = h + 0.5)
        plaster(sorted(g(h) for h in (-0.47, 0.25, 1.0, 1.75, 2.4, 3.0)), zs, clips=[(s, 1.0, 1.5 + 0.5)])
        frame_up(y0=min(g(-0.47), g(3.0)), y1=max(g(-0.47), g(3.0)), plate=False, posts=False)
        bar((TF - 0.05, g(2.945), 0.2), (TF - 0.05, g(2.945), 3.0), 0.11, 0.10, "oak", (1, 0, 0), 1, back=True)
        for h in ((1.0, 1.95) if kind != "C" else (0.45, 0.9, 1.35, 1.8, 2.25, 2.6)): stud(g(h), 0.24, g(h), min(3.0, h + E), 0.15 if kind != "C" else 0.13, R.uniform(-0.015, 0.015))
        stud(g(1.0), 1.45, g(2.9), 1.45, 0.15)
        if kind == "A": stud(g(1.04), 0.26, g(1.91), 1.39, 0.14, s * -0.04, 4); stud(g(2.90), 1.50, g(2.0), 2.36, 0.13, s * -0.03)
        if kind == "B":
            for a, b in ((1.08, 1.87), (2.03, 2.85)): stud(g(a), 0.3, g(b), 1.36, 0.13); stud(g(b), 0.3, g(a), 1.36, 0.13, **X2)
        done(F + nm, -0.19)


# ================================================================================================ the roof
def rp(x, y, up): return (x, y, 1.5 + EV - x + up)          # (a place on the tile's slope: up over the underside, straight up)


def clay_v(j, val=0.0): return 1 - ((0.12, 0.42, 0.75)[j % 3] + j // 3 + val * 0.055)          # (the picture's three rows of tiles: the foot of each row's lip, lower in the valleys)


def tiles(mat, y0, y1, x0, x1, drop=0.0, turn=0):
    """the roof's covering between the horizontal places x1 (up) and x0 (down, the eave side): courses laid from the wall's line (x 1.5) both ways"""
    up0 = TH + drop; c = 0.2; I = range(round((1.5 - x0) / c), math.ceil((1.5 - x1) / c - 1e-6)); top = lambda i: 1.5 - (i + 1) * c - 0.03          # (each course's head under the next one's lip, the next tile's too)
    if mat == CLAY:
        W = 0.25; n = round((y1 - y0) / W) * 4
        for i in I:
            xa, xb = 1.5 - i * c + 0.012, top(i); V, UV = [], []
            for j in range(n + 1):
                y = y0 + (y1 - y0) * j / n; h = 0.5 + 0.5 * math.cos(TAU * y / W); w = 0.075 * h; u = (y / W + turn) / 3
                V += [rp(xa, y, up0 + w + 0.055), rp(xb, y, up0 + w)]; UV.append(((u, clay_v(-i, 1 - h)), (u, clay_v(-i - 1, 1 - h) - 0.02)))
            poly(mat, V, [[2 * j, 2 * j + 2, 2 * j + 3, 2 * j + 1] for j in range(n)], [[UV[j][0], UV[j + 1][0], UV[j + 1][1], UV[j][1]] for j in range(n)], False, True)
    else:
        rr = random.Random(1)
        for i in I:
            xa, xb = 1.5 - i * c + 0.01, top(i); y = y0; rr.seed((i % 15) * 31 + turn)
            while y < y1 - 1e-6:
                w = rr.uniform(0.24, 0.46); yb = y1 if y1 - (y + w) < 0.2 else y + w; l0, l1 = rr.uniform(0.032, 0.05), rr.uniform(0.032, 0.05); d = rr.uniform(-0.012, 0.012); r = rr.choice(SLATES); f = rr.random() < 0.5
                u0, u1 = (r[2], r[0]) if f else (r[0], r[2]); a, b = rp(xa + d, y, up0 + l0), rp(xa + d, yb, up0 + l1); e = lambda p: (p[0] - 0.012, p[1], p[2] - 0.034)
                poly(mat, [a, b, rp(xb, yb, up0), rp(xb, y, up0)], [[0, 1, 2, 3]], [[(u0, r[1]), (u1, r[1]), (u1, r[3]), (u0, r[3])]], False)
                poly(mat, [e(a), e(b), b, a], [[0, 1, 2, 3]], [[(u0, r[1]), (u1, r[1]), (u1, r[1] + 0.02), (u0, r[1] + 0.02)]], False); y = yb


def slab(kind, y0, y1, x0, x1, u0, u1, pick=None):
    """a timber lying down the slope between x0 (down) and x1 (up), u0 to u1 over the underside, its ends upright: it meets the next tile's"""
    V = [rp(x, y, u) for x in (x0, x1) for y in (y0, y1) for u in (u0, u1)]; mat, g, L = grain(kind, pick); ln = min(1.0, (x0 - x1) * S2 / (L * 1.7))
    c = lambda i: 1.0 if i > 3 else 0.0; a = lambda i: 0.02 + 0.96 * ((i >> 1) & 1); b = lambda i: 0.02 + 0.96 * (i & 1)          # (along, across, up)
    poly(mat, V, BOXF, [[g(b(i) if fi > 1 and fi < 4 or fi < 2 else a(i), c(i) * ln if fi > 1 else a(i) * 0.1) for i in f] for fi, f in enumerate(BOXF)])


def boards(y0, y1, x0, x1, u=0.0):
    """the boarding under the covering, seen from below, and its dark upper face under the tiles' lips"""
    _, g, _ = grain("oak", 0); quad(TP, rp(x0, y0, u + 0.06), rp(x0, y1, u + 0.06), rp(x1, y1, u + 0.06), rp(x1, y0, u + 0.06), [g(0.1, 0.1), g(0.1, 0.9), g(0.9, 0.9), g(0.9, 0.1)])
    n = max(1, round((x0 - x1) / 0.27))
    for i in range(n):
        a, b = x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n; _, g, L = grain("wood"); s = min(1, (y1 - y0) / (L * 1.5))
        poly(WP, [rp(a, y0, u), rp(b, y0, u), rp(b, y1, u), rp(a, y1, u)], [[0, 1, 2, 3]], [[g(0.02, 0), g(0.98, 0), g(0.98, s), g(0.02, s)]], False)


def rafters(y0, y1, x0, x1):
    n = round((y1 - y0) / 0.75)
    for i in range(n): y = y0 + (i + 0.5) * (y1 - y0) / n; slab("oak", y - 0.055, y + 0.055, x0, x1, -0.15, 0.004, 1)


def fascia(y0, y1, dr=0.0):
    """the board along the eave's edge"""
    z = 1.5 + EV - EAVE + 0.035 + dr; bar((EAVE - 0.02, y0, z), (EAVE - 0.02, y1, z), 0.25, 0.05, "oak", (1, 0, 0), pick=0)


def verge(mat, s, x0, x1, dr=0.0, y=1.5, turn=0):
    """the roof carried past the gable's line (s: Blender's side): its covering, boards, the barge board, the rafter on the gable's face"""
    a, b = sorted((s * y, s * (y + 0.75))); tiles(mat, a, b, x0, x1, dr, turn); boards(a, b, x0, x1, dr)
    q = s * (y + 0.72 - (0.006 if dr else 0)); slab("oak", min(q, q + s * 0.06), max(q, q + s * 0.06), x0, x1, -0.24 + dr, TH + 0.05 + dr, 0)
    if not dr: q = s * (y + TF - 0.06); slab("oak", min(q, q + s * 0.14), max(q, q + s * 0.14), x0, x1, -0.52, 0.004, 0)


EAVE = 1.5 + 0.8


def ridge_tiles(mat, a, b, z):
    n = round((b - a) / 0.3)
    for i in range(n): saddle(mat, a + (b - a) * i / n, a + (b - a) * (i + 1) / n, z)


def roof(F, mat, turn):
    if piece(F + "_Roof"): tiles(mat, -1.5, 1.5, 1.5, -1.5, 0, turn); boards(-1.5, 1.5, 1.5, -1.5); rafters(-1.5, 1.5, 1.5, -1.5); done(F + "_Roof", 9)
    if piece(F + "_RoofTrim"):
        tiles(mat, -1.5, 1.5, EAVE, 1.5, 0, turn); boards(-1.5, 1.5, EAVE, 1.5); rafters(-1.5, 1.5, EAVE - 0.06, 1.5)
        fascia(-1.5, 1.5)
        # (the wall's head under the slope: seen from below where the ground storey carries the roof)
        g = grain("oak", 0)[1]; poly(TP, [(x, y, z) for y in (-1.5, 1.5) for x, z in ((1.28, -0.01), (1.5 + 0.44, -0.01), (1.5 + 0.44, 0.075), (1.28, 0.73))],
             [[0, 1, 2, 3], [7, 6, 5, 4], [0, 4, 5, 1], [1, 5, 6, 2], [2, 6, 7, 3], [3, 7, 4, 0]], [[g(0, 0), g(1, 0), g(1, 0.2), g(0, 0.2)]] * 2 + [[g(0.05, 0), g(0.05, 1), g(0.95, 1), g(0.95, 0)]] * 4)
        done(F + "_RoofTrim", 9)
    for nm, s in (("_RoofEndL", -1), ("_RoofEndR", 1)):          # (L: Unreal's +Y)
        if not piece(F + nm): continue
        verge(mat, s, 1.5, -1.5, turn=turn); verge(mat, s, EAVE, 1.5, -0.012, turn=turn); fascia(*sorted((s * 1.5, s * 2.22)), -0.012)
        for x in (0.45, -1.05): bar(rp(x, s * 1.45, -0.09), rp(x, s * 2.24, -0.09), 0.15, 0.17, "oak", (0, 0, 1), ch=0.02)
        done(F + nm, 9)
    if piece(F + "_RoofRidge"): ridge_tiles(mat, -1.5, 1.5, EV + TH); done(F + "_RoofRidge", 9)
    if piece(F + "_RoofRidgeEnd"):
        with at_((0, 0, 0), -HALF): ridge_tiles(mat, 0.0, 0.75, EV + TH)
        bar((0.68, 0, EV - 0.35), (0.68, 0, EV + TH + 0.62), 0.12, 0.12, "oak", (1, 0, 0), 1, 0, 0.02, taper=0.75); done(F + "_RoofRidgeEnd", 9)
    if piece(F + "_RoofMid"):
        for t in (0, math.pi):
            with at_((0, 0, 0), t): tiles(mat, -1.5, 1.5, 1.5, 0.0, 0, turn); boards(-1.5, 1.5, 1.5, 0.0); rafters(-1.5, 1.5, 1.5, 0.0)
        ridge_tiles(mat, -1.5, 1.5, 1.5 + EV + TH); done(F + "_RoofMid", 9)
    if piece(F + "_RoofMidEnd"):
        with at_((0, 0, 0), HALF):          # (built across: its slopes fall along the wall)
            for t in (0, 1):
                with at_((0, 0, 0), t * math.pi): verge(mat, -1 if t == 0 else 1, 1.5, 0.0, 0, 0.0, turn)
            ridge_tiles(mat, -0.75, 0.0, 1.5 + EV + TH)
        plaster([-1.5, -0.75, 0, 0.75, 1.5], [0.0, 1.0, 2.0], clips=[(1, 1, 2.0), (-1, 1, 2.0)]); plank((0.30, 3.0, 0.03), (0.30, 0, -0.012), "wood")
        bar((TF - 0.05, -1.5, 0.12), (TF - 0.05, 1.5, 0.12), 0.24, 0.14, "oak", (1, 0, 0), 4, 0, 0.03, back=True); stud(0, 0.22, 0, 1.6, 0.16); stud(-0.75, 0.22, -0.06, 1.05, 0.13, 0.04); stud(0.75, 0.22, 0.06, 1.05, 0.13, -0.04)
        bar((0.66, 0, 1.0), (0.66, 0, 1.5 + EV + TH + 0.62), 0.12, 0.12, "oak", (1, 0, 0), 1, 0, 0.02, taper=0.75); done(F + "_RoofMidEnd", -0.19)


def saddle(mat, y0, y1, z, r=0.13):
    """a half-round ridge tile along Y"""
    n = 6; V, F, UV = [], [], []; src = (0.55, 0.36, 0.80, 0.56) if mat == CLAY else R.choice(SLATES)
    for y, q in ((y0 - 0.02, 1.12), (y1, 1.0)):
        for i in range(n + 1): a = math.pi * (-0.12 + 1.24 * i / n); V.append((r * q * math.cos(a) * 1.15, y, z + 0.015 + r * q * math.sin(a)))
    for i in range(n): F.append([i, i + 1, n + 2 + i, n + 1 + i][::-1]); f0, f1 = i / n, (i + 1) / n; UV.append([(src[0] + (src[2] - src[0]) * f, src[1] + (src[3] - src[1]) * g) for f, g in ((f0, 0), (f1, 0), (f1, 1), (f0, 1))][::-1])
    poly(mat, V, F, UV, False, True); poly(mat, V[:n + 1], [list(range(n + 1))], [[(src[0], src[1])] * (n + 1)], False)


WAVE = [4]


def slope(a, b, c, d, mat=CLAY, lift=0.05):
    """a tiled face of any four corners: its foot a-b (left to right seen from outside), its head d-c (they may meet): courses as the roof's"""
    A, B, C, D = (Vector(p) for p in (a, b, c, d)); S = (B - A).normalized(); U = (D - A) - S * (D - A).dot(S); L = U.length; U.normalize(); N = S.cross(U)
    if L < 1e-4: return
    m = max(1, round(L / 0.283)); W = 0.25 if mat == CLAY else 0.36; w = (B - A).length; q0, q1 = (D - A).dot(S), (C - A).dot(S); turn = R.randrange(3)
    for i in range(m):
        f0, f1 = i / m, (i + 1) / m; l0, l1, h0, h1 = q0 * f0, q1 * f0 + w * (1 - f0), q0 * f1, q1 * f1 + w * (1 - f1); st = W / WAVE[0] if mat == CLAY else W
        Y = [l0] + [j * st for j in range(math.ceil(l0 / st + 0.02), math.ceil(l1 / st - 0.02))] + [l1]
        for y, y2 in zip(Y, Y[1:]):
            t, t2 = min(max(y, h0), h1), min(max(y2, h0), h1)
            P = lambda yy, f, up: A + S * yy + U * L * f + N * up
            wv = (lambda yy: 0.055 * (0.5 + 0.5 * math.cos(TAU * yy / W))) if mat == CLAY else (lambda yy: 0.0); e = 0.035 / L
            V = [P(y, f0 - e, lift + wv(y)), P(y2, f0 - e, lift + wv(y2)), P(t2, f1, 0.008 + wv(t2)), P(t, f1, 0.008 + wv(t))]
            if mat == CLAY: uv = [((q / W + turn) / 3 + 0.03, clay_v(-i - s, 1 - wv(q) / 0.055) - 0.02 * s) for q, s in ((y, 0), (y2, 0), (t2, 1), (t, 1))]
            else: r = R.choice(SLATES); uv = [(r[0], r[1]), (r[2], r[1]), (r[2], r[3]), (r[0], r[3])]
            if t2 - t < 1e-4: V, uv = V[:3], uv[:3]
            poly(mat, V, [list(range(len(V)))], [uv], False, mat == CLAY)


def hip(w0, w1, z0, z1, mat=CLAY, d0=None, d1=None, soffit=0.10):
    """a four-sided roof: w0 (x) by d0 (y) at z0, w1 by d1 at z1; its hips' tiles, its boarded underside"""
    d0 = d0 or w0; d1 = d1 if d1 is not None else w1; P = lambda w, d, z: [(w / 2, -d / 2, z), (w / 2, d / 2, z), (-w / 2, d / 2, z), (-w / 2, -d / 2, z)]; a, b = P(w0, d0, z0), P(w1, d1, z1)
    for i in range(4): j = (i + 1) % 4; slope(a[i], a[j], b[j], b[i], mat); pipe([a[i], b[i]], 0.075, mat, 6, 1.5)
    plank((w0 - 0.04, d0 - 0.04, soffit), (0, 0, z0 - soffit / 2 + 0.01), "wood")
    for i in range(4): j = (i + 1) % 4; bar((a[i][0], a[i][1], z0 - 0.02), (a[j][0], a[j][1], z0 - 0.02), 0.15, 0.06, "oak", (a[i][0] + a[j][0], a[i][1] + a[j][1], 0), 2)


def gable_roof(L, W, z, mat=CLAY, over=0.35, pitch=1.0):
    """a roof along Y over a box L (y) by W (x) whose walls end at z: overhangs, barge boards, a ridge, rafters' tails; returns the ridge's height"""
    h = (W / 2 + over) * pitch; ze = z - over * pitch + 0.10; y = L / 2 + over; x = W / 2 + over; zr = ze + h
    for s in (0, 1):
        with at_((0, 0, 0), s * math.pi):
            slope((x, -y, ze), (x, y, ze), (0, y, zr), (0, -y, zr), mat); quad(WP, (x, -y, ze - 0.03), (0, -y, zr - 0.03), (0, y, zr - 0.03), (x, y, ze - 0.03), [(0.02, 0.02), (0.02, 0.9), (0.4, 0.9), (0.4, 0.02)])
            for q in (-1, 1): bar((x + 0.02, q * y, ze - 0.03), (0, q * y, zr - 0.05), 0.24, 0.07, "oak", (0, 1, 0), 2)
            n = max(2, round(L / 0.8))
            for i in range(n): yy = -L / 2 + (i + 0.5) * L / n; bar((x - 0.05, yy, ze - 0.06), (0.05, yy, zr - 0.16), 0.1, 0.12, "oak", (0, 0, 1))
    n = round(2 * y / 0.33)
    for i in range(n): saddle(mat, -y + 2 * y * i / n, -y + 2 * y * (i + 1) / n, zr + 0.02)
    return zr


# ================================================================================================ small things shared
def flowerbox(x, y, z, w, d=0.24, h=0.2):
    """a planted box, its back at x - d/2"""
    for s in (-1, 1): plank((0.025, w, h), (x + s * d / 2, y, z + h / 2), "wood"); plank((d, 0.03, h), (x, y + s * w / 2, z + h / 2), "wood")
    plank((d, w, 0.03), (x, y, z + 0.03), "wood"); plank((d - 0.02, w - 0.02, 0.02), (x, y, z + h - 0.03), "oak"); leaves(x + 0.02, y, z + h - 0.03, w * 0.96, d * 1.5, 0.32, int(34 * w), hang=0.26)


def leaf(p, n, s, turn, mat=GREEN):
    """a tuft: a small bent card of the painted leaves, both faces"""
    N = Vector(n).normalized(); a = Vector((0, 0, 1)) if abs(N.z) < 0.9 else Vector((1, 0, 0)); S = N.cross(a).normalized(); U = S.cross(N); c, q = math.cos(turn), math.sin(turn); S, U = S * c + U * q, U * c - S * q
    p = Vector(p); w = 0.12; u, v = R.uniform(0, 1 - w), R.uniform(0, 1 - w)
    V = [p - S * s - U * s * 0.2 - N * s * 0.4, p - U * s, p + S * s - U * s * 0.2 - N * s * 0.4, p + U * s, p + N * s * 0.12, p - N * s * 0.42]; uv = [(u, v + w * 0.4), (u + w / 2, v), (u + w, v + w * 0.4), (u + w / 2, v + w), (u + w / 2, v + w / 2), (u + w / 2, v + w / 2)]
    F = [[0, 1, 4], [1, 2, 4], [2, 3, 4], [3, 0, 4], [1, 0, 5], [2, 1, 5], [3, 2, 5], [0, 3, 5]]; poly(mat, V, F, [[uv[i] for i in f] for f in F], True, False)


def mound(x, y, z, w, d, h, nu=10, nv=5, mat=GREEN):
    """a lumpy heap of leaves: the upper half of a flattened ball, w along Y, painted by its own surface"""
    V, F, UV = [], [], []; a0, b0 = R.random(), R.random()
    for j in range(nv + 1):
        t = -0.35 + (HALF + 0.35) * j / nv
        for i in range(nu): a = TAU * i / nu; q = 1 if j == nv else R.uniform(0.74, 1.16); V.append((x + d / 2 * math.cos(a) * math.cos(t) * q, y + w / 2 * math.sin(a) * math.cos(t) * q, z + h * math.sin(t) * q)); UV.append((a0 + i / nu * max(1, round((w + d) * 1.2)), b0 + 0.8 * max(h, 0.25) * 2 * j / nv))
    for j in range(nv):
        for i in range(nu): i1 = (i + 1) % nu; f = [j * nu + i, j * nu + i1, (j + 1) * nu + i1, (j + 1) * nu + i]; F.append(f[:2] + f[2:] if j < nv - 1 else [f[0], f[1], f[2]])
    F.append(list(range(nu - 1, -1, -1))); uv = []
    for f in F:
        u = [list(UV[i]) for i in f]; m = max(q[0] for q in u); s = max(1, round((w + d) * 1.2))
        if len(f) < 5: u = [[q[0] + (s if m - q[0] > s * 0.5 else 0), q[1]] for q in u]
        uv.append([tuple(q) for q in u])
    poly(mat, V, F, uv, True, True)


def leaves(x, y, z, w, d, h, n, hang=0.0):
    """a planting w wide (Y), d deep, h high: lumps with tufts standing off them, some hanging over its front"""
    m = max(1, round(w / 0.42))
    for i in range(m): c = y - w / 2 + (i + 0.5) * w / m; mound(x + 0.02, c, z, w / m * 1.25, d * 0.85, h * R.uniform(0.62, 0.9))
    if hang:
        for i in range(m): c = y - w / 2 + (i + 0.5 + R.uniform(-0.2, 0.2)) * w / m; mound(x + d * 0.36, c, z - hang * 0.55, w / m * 0.8, d * 0.34, hang * 0.75, 8, 3)
    for i in range(n):
        a = R.uniform(-1, 1); over = hang and R.random() < 0.3; g = R.uniform(-1.2, 1.4)
        p = (x + d * 0.36 + d * 0.12, y + a * w * 0.44, z + 0.05 - R.random() * hang * 0.8) if over else (x + 0.02 + d * 0.37 * math.sin(g), y + a * w * 0.44, z + h * 0.68 * math.cos(g))
        leaf(p, (0.9 if over else math.sin(g), a * 0.4 + R.uniform(-0.5, 0.5), 0.3 if over else math.cos(g)), R.uniform(0.04, 0.075), R.uniform(0, TAU))


def lantern(x, y, z, s=1.0, glow="glow_amber"):
    """an iron lantern hanging with its ring at (x, y, z): 54 cm tall at s 1"""
    with at_((x, y, z), 0, 0, 0, s):
        pipe([(0.05 * math.cos(a), 0, -0.045 + 0.05 * math.sin(a)) for a in [TAU * i / 8 for i in range(8)]], 0.009, IRON, 4, closed=True)
        revolve([(0.0, -0.09), (0.022, -0.09), (0.03, -0.125), (0.075, -0.145), (0.155, -0.205), (0.16, -0.22), (0.0, -0.22)], 6, IRON, smooth=False, t=1.5)
        revolve([(0.0, -0.535), (0.03, -0.53), (0.045, -0.50), (0.105, -0.485), (0.105, -0.46), (0.0, -0.46)], 6, IRON, smooth=False, t=1.5)
        for i in range(6): c, q = math.cos(TAU * i / 6), math.sin(TAU * i / 6); pipe([(0.098 * c, 0.098 * q, -0.47), (0.135 * c, 0.135 * q, -0.215)], 0.0085, IRON, 4)
        revolve([(0.0, -0.464), (0.078, -0.464), (0.112, -0.216), (0.0, -0.216)], 6, glow, smooth=False)


def scroll_bracket(reach, drop=0.42, x0=-0.2):
    """a wrought bracket out of the wall at x0, its arm at z 0 to x = reach; a scroll and a stay under it"""
    L = reach - x0; block(IRON, (0.03, 0.09, drop + 0.16), (x0 + 0.012, 0, -drop - 0.08)); pipe([(x0, 0, 0), (reach, 0, 0)], 0.017, IRON, 6); pipe([(reach, 0, 0), (reach + 0.05, 0, 0.03), (reach + 0.05, 0, 0.09), (reach, 0, 0.11), (reach - 0.03, 0, 0.08)], 0.012, IRON, 5, taper=0.6)
    pipe([(x0 + L * 0.80 * math.sin(HALF * i / 8), 0, -drop + drop * (1 - math.cos(HALF * i / 8))) for i in range(9)], 0.013, IRON, 5)
    c, r = (x0 + L * 0.30, -0.115), 0.105; pipe([(c[0] + r * (1 - i / 14) * math.cos(1.4 - i * 0.62), 0, c[1] + r * (1 - i / 14) * math.sin(1.4 - i * 0.62)) for i in range(12)], 0.010, IRON, 4)


def barrel(x, y, z=0.0, h=0.92, r=0.33, lie=None):
    """an oak barrel of 14 staves with four iron hoops; lie: its yaw when it lies on its side"""
    with (at_((x, y, z)) if lie is None else at_((x, y, z + r), lie, HALF)):
        z0 = 0 if lie is None else -h / 2; P = [(r * (0.80 + 0.20 * math.sin(math.pi * f)), z0 + h * f) for f in (0, 0.12, 0.3, 0.5, 0.7, 0.88, 1.0)]
        revolve([(0, P[0][1] + 0.03), (P[0][0] - 0.03, P[0][1] + 0.03), (P[0][0] - 0.02, P[0][1])] + P + [(P[-1][0] - 0.03, P[-1][1]), (P[-1][0] - 0.035, P[-1][1] - 0.035), (0, P[-1][1] - 0.035)], 14, WP, kind="wood", smooth=False)
        for f in (0.09, 0.27, 0.73, 0.91): q = r * (0.80 + 0.20 * math.sin(math.pi * f)) + 0.006; s = 0.005 if f < 0.5 else -0.005; a = z0 + h * f; revolve([(q - 0.014, a - 0.022), (q + 0.004 - s, a - 0.022), (q + 0.004 + s, a + 0.022), (q - 0.014, a + 0.022), (q - 0.014, a - 0.022)], 14, IRON, smooth=False, t=1.0)


def crate(x, y, z=0.0, s=(0.7, 0.7, 0.6), yaw=0.0, lid=True):
    with at_((x, y, z), yaw):
        X, Y, Z = s; n = max(2, round(Z / 0.19))
        for i in range(n):
            zz = (i + 0.5) * Z / n
            for q in (-1, 1): plank((0.024, Y - 0.03, Z / n - 0.012), (q * (X / 2 - 0.03), 0, zz)); plank((X - 0.03, 0.024, Z / n - 0.012), (0, q * (Y / 2 - 0.03), zz))
        for a in (-1, 1):
            for b in (-1, 1): bar((a * (X / 2 - 0.035), b * (Y / 2 - 0.035), 0), (a * (X / 2 - 0.035), b * (Y / 2 - 0.035), Z), 0.085, 0.085, "wood")
        for i in range(3):
            w = Y / 3; plank((X - 0.06, w - 0.012, 0.024), (0, -Y / 2 + (i + 0.5) * w, 0.03))
            if lid: plank((X - 0.01, w - 0.012, 0.024), (0, -Y / 2 + (i + 0.5) * w, Z))


def sack(x, y, z=0.0, h=0.62, r=0.26, yaw=0.0, lie=False):
    """a tied sack, slumped; lie: on its side"""
    P = [(0, 0), (r * 0.8, 0.0), (r * 1.05, h * 0.12), (r * 1.08, h * 0.35), (r * 0.92, h * 0.6), (r * 0.55, h * 0.78), (r * 0.18, h * 0.86), (r * 0.3, h * 0.98), (0, h * 0.95)]
    with (at_((x, y, z + r * 0.78), yaw, HALF, 0, (0.78, 1.05, 1)) if lie else at_((x, y, z), yaw, 0.0, 0, (1.12, 0.92, 1))): revolve(P, 12, CLOTH, t=0.9)


def coil(x, y, z=0.0, r=0.28, n=3, t=0.035):
    """a rope coiled on the ground"""
    pipe([(x + (r - 0.012 * (i // 12)) * math.cos(i * math.pi / 6), y + (r - 0.012 * (i // 12)) * math.sin(i * math.pi / 6), z + t + i / 12 * t * 1.75) for i in range(12 * n + 1)], t, CLOTH, 5, 0.25)
    pipe([(x + r * math.cos(0.3 * i) * (1 + 0.16 * i), y + r * math.sin(0.3 * i) * (1 + 0.16 * i), z + t) for i in range(6)], t * 0.95, CLOTH, 5, 0.25)


def basket(x, y, z=0.0, r=0.27, h=0.3, fill="fish"):
    """a round basket of fish or of greens"""
    revolve([(0, 0.0), (r * 0.78, 0.0), (r, h), (r + 0.02, h + 0.02), (r - 0.02, h + 0.02), (r * 0.9, h * 0.7), (0, h * 0.72)], 14, WP, (x, y, z), "wood", smooth=False)
    if fill == "leaf": leaves(x, y, z + h * 0.7, r * 1.6, r * 1.7, 0.14, 22)
    else:
        for i in range(9): a = R.uniform(0, TAU); q = r * 0.55 * math.sqrt(R.random()); fish(x + q * math.cos(a), y + q * math.sin(a), z + h * 0.78 + 0.010 * i, 0.27, R.uniform(0, TAU))


def fish(x, y, z, L=0.3, yaw=0.0, mat=IRON, roll=0.0):
    with at_((x, y, z), yaw, 0, roll, (1, 0.45, 0.7)): revolve([(0, -L / 2), (L * 0.1, -L * 0.36), (L * 0.16, -L * 0.12), (L * 0.13, L * 0.14), (L * 0.035, L * 0.34), (L * 0.15, L * 0.5), (0, L * 0.44)], 6, mat, axis="X", t=0.8)


def net(P, nu, nv, sag=0.0, cord=0.008, floats=0):
    """a net between the corners P (the top's left and right, the foot's right and left), sagging between its cords"""
    A, B, C, D = (Vector(p) for p in P); N = (B - A).cross(D - A).normalized()
    pt = lambda u, v: A.lerp(B, u).lerp(D.lerp(C, u), v) + N * (sag * math.sin(math.pi * v) * (0.6 + 0.4 * math.sin(u * 7.0))) + Vector((0, 0, -0.10 * math.sin(math.pi * ((u * 3) % 1.0)) * (1 - v)))
    for i in range(nu + 1): pipe([pt(min(1, max(0, i / nu + 0.5 / nu * (j % 2))), j / nv) for j in range(nv + 1)], cord, CLOTH, 3, 0.3)
    for j in range(nv + 1): pipe([pt(i / 12, j / nv) for i in range(13)], cord * (2.4 if j in (0, nv) else 1.0), CLOTH, 3, 0.3)
    for i in range(floats): revolve([(0, -0.06), (0.05, -0.045), (0.06, 0), (0.05, 0.045), (0, 0.06)], 7, WP, pt((i + 0.5) / floats, 0.0), "wood", axis="Y")


def main():
    k.reset()
    for F, kind, mat, turn in (("A", "A", CLAY, 0), ("B", "B", CLAY, 1), ("C", "C", SLATE, 0)): ground(F, kind); upper(F, kind); roof(F, mat, turn)
    dress(); sets()


# ================================================================================================ the dress (+X out of the wall, its middle at y 0; what hangs on a wall starts at x -0.2)
def plate(pts, th, mat, y=0.0, kind=None):
    """a flat shape [(x, z)] th thick across Y, its middle at y; kind: its grain along x"""
    n = len(pts); V = [(a, y + s * th / 2, b) for s in (-1, 1) for a, b in pts]; F = [list(range(n)), list(range(2 * n - 1, n - 1, -1))] + [[i, (i + 1) % n, n + (i + 1) % n, n + i] for i in range(n)]
    if not kind: tiled(mat, V, F); return
    m, g, _ = grain(kind); x0, x1, z0, z1 = min(p[0] for p in pts), max(p[0] for p in pts), min(p[1] for p in pts), max(p[1] for p in pts); u = lambda v: g(0.03 + 0.94 * (v[2] - z0) / (z1 - z0), 0.1 + 0.5 * (v[0] - x0) / (x1 - x0))
    poly(m, V, F, [[u(V[i]) for i in f] for f in F])


def disc(r, n, c=(0, 0), a0=0.0, a1=TAU, sx=1.0): return [(c[0] + r * sx * math.cos(a0 + (a1 - a0) * i / n), c[1] + r * math.sin(a0 + (a1 - a0) * i / n)) for i in range(n if a1 - a0 > 6.2 else n + 1)]


def emblem(which, x, z):
    """a sign's figure on both its faces, gilded"""
    with at_((x, 0, z)):
        if which == "Fish": plate([(-0.24, 0), (-0.15, 0.075), (-0.02, 0.10), (0.10, 0.06), (0.16, 0.015), (0.25, 0.10), (0.22, 0), (0.25, -0.10), (0.16, -0.015), (0.10, -0.06), (-0.02, -0.10), (-0.15, -0.075)], 0.09, GOLD); plate([(-0.03, 0.09), (0.02, 0.15), (0.07, 0.07)], 0.085, GOLD); plate(disc(0.014, 8, (-0.16, 0.022)), 0.10, IRON)
        if which == "Anchor":
            plate([(-0.022, -0.19), (0.022, -0.2), (0.022, 0.15), (-0.022, 0.15)], 0.09, GOLD); plate([(-0.11, 0.09), (0.11, 0.09), (0.11, 0.125), (-0.11, 0.125)], 0.095, GOLD)
            for s in (-1, 1): plate([(0, -0.215), (s * 0.10, -0.175), (s * 0.155, -0.09), (s * 0.20, -0.10), (s * 0.165, 0.0), (s * 0.095, -0.075), (s * 0.125, -0.083), (s * 0.08, -0.135), (0, -0.16)][::s], 0.088, GOLD)
            for q in (-1, 1): pipe([(0.045 * math.cos(a), q * 0.035, 0.185 + 0.045 * math.sin(a)) for a in [TAU * i / 10 for i in range(10)]], 0.013, GOLD, 5, closed=True)
        if which == "Mug":
            plate([(-0.12, -0.17), (0.09, -0.17), (0.105, 0.08), (-0.135, 0.08)], 0.09, GOLD); plate(disc(0.062, 8, (-0.08, 0.10)), 0.10, CLOTH); plate(disc(0.07, 8, (0.0, 0.12)), 0.105, CLOTH); plate(disc(0.055, 8, (0.075, 0.10)), 0.10, CLOTH)
            for q in (-1, 1): pipe([(0.10 + 0.085 * math.sin(math.pi * i / 8), q * 0.033, -0.10 + 0.13 * i / 8) for i in range(9)], 0.015, GOLD, 5)
        if which == "Pearl":
            plate([(0.05, -0.17), (0.09, -0.12)] + [((0.20 + 0.018 * (i % 2)) * math.sin(a), -0.10 + (0.27 + 0.02 * (i % 2)) * math.cos(a)) for i, a in enumerate([1.25 - 2.5 * j / 12 for j in range(13)])] + [(-0.09, -0.12), (-0.05, -0.17)], 0.08, GOLD)
            revolve([(0, -0.075), (0.045, -0.055), (0.068, 0), (0.045, 0.055), (0, 0.075)], 10, CLOTH, (0, 0, -0.06), axis="Y", t=0.6)
        if which == "Rope":
            for q in (-1, 1): pipe([((0.17 - 0.011 * i / 3.2) * math.cos(i * TAU / 12), q * (0.035 + 0.0006 * i), (0.17 - 0.011 * i / 3.2) * math.sin(i * TAU / 12)) for i in range(30)], 0.019, CLOTH, 5, 0.25); pipe([(0.0, q * 0.055, 0.19), (0.02, q * 0.06, 0.0), (-0.03, q * 0.06, -0.22)], 0.017, CLOTH, 5, 0.25)


def cloth(P, mat, uvw=1.0):
    """a cloth's sheet over a grid of points [[...]...], both its faces 4 mm apart"""
    m, n = len(P), len(P[0]); T = 1.5 * uvw; V = [Vector(p) for r in P for p in r]; F = [f for i in range(m - 1) for j in range(n - 1) for f in ([i * n + j, (i + 1) * n + j, (i + 1) * n + j + 1], [i * n + j, (i + 1) * n + j + 1, i * n + j + 1])]          # (triangles: both faces bend along the same line)
    al = [0.0]
    for i in range(1, m): al.append(al[-1] + (Vector(P[i][0]) - Vector(P[i - 1][0])).length)
    wd = [0.0]
    for j in range(1, n): wd.append(wd[-1] + (Vector(P[0][j]) - Vector(P[0][j - 1])).length)
    UV = [[(wd[q % n] / T, al[q // n] / T) for q in f] for f in F]; N = (V[F[0][1]] - V[F[0][0]]).cross(V[F[0][2]] - V[F[0][0]]).normalized() * 0.004
    poly(mat, V, F, UV, False, True); poly(mat, [v - N for v in V], [f[::-1] for f in F], [u[::-1] for u in UV], False, True)


def awning(name, mat, w=2.7, d=1.15, h=0.55):
    if not piece(name): return
    n = 9; X = [-0.2, 0.15, 0.5, 0.85, d]
    pt = lambda x, y: (x, y, -h * ((x + 0.2) / (d + 0.2)) - 0.05 * math.sin(math.pi * (x + 0.2) / (d + 0.2)) * (1 + 0.4 * math.sin(y * 5)))
    for i in range(n):
        a, b = -w / 2 + w * i / n, -w / 2 + w * (i + 1) / n; m = mat if i % 2 == 0 else CLOTH; cloth([[pt(x, a), pt(x, b)] for x in X], m)
        e = pt(d, a)[2]; c = (a + b) / 2; g = (b - a) / 2; low = [(a, 0.17), (a + g * 0.35, 0.225), (c, 0.245), (b - g * 0.35, 0.225), (b, 0.17)]
        cloth([[(d + 0.004, y, e) for y, _ in low], [(d + 0.012, y, e - q) for y, q in low]], m)
    ze = -h
    pipe([(d - 0.02, -w / 2, ze - 0.02), (d - 0.02, w / 2, ze - 0.02)], 0.018, IRON, 6); bar((-0.14, -w / 2 - 0.05, 0.0), (-0.14, w / 2 + 0.05, 0.0), 0.09, 0.12, "oak", (1, 0, 0))
    for s in (-1, 1): y = s * (w / 2 - 0.03); pipe([(-0.2, y, -0.02), (d - 0.02, y, ze - 0.02)], 0.014, IRON, 5); pipe([(-0.2, y, -0.62), (d * 0.75, y, -h * 0.76 - 0.03)], 0.014, IRON, 5)
    done(name, -0.15)


def dress():
    if piece("Lantern"): scroll_bracket(0.40); lantern(0.34, 0, 0.0, 1.0); done("Lantern", -0.15, light=[0.34, 0, -0.34])
    if piece("LanternBig"): scroll_bracket(0.70, 0.55); lantern(0.62, 0, 0.0, 1.45); done("LanternBig", -0.15, light=[0.62, 0, -0.5])
    for w in ("Fish", "Anchor", "Mug", "Pearl", "Rope"):
        if not piece("Sign" + w): continue
        scroll_bracket(1.02, 0.5); x, z = 0.56, -0.50; shape = R.choice([0, 1, 2]) if w not in ("Pearl",) else 1
        P = [(-0.34, -0.27), (0.34, -0.27), (0.34, 0.27), (-0.34, 0.27)] if shape == 0 else disc(0.34, 16, (0, 0), sx=1.05) if shape == 1 else [(-0.33, -0.18), (-0.16, -0.30), (0, -0.34), (0.16, -0.30), (0.33, -0.18), (0.33, 0.27), (0.12, 0.23), (0, 0.28), (-0.12, 0.23), (-0.33, 0.27)]
        plate([(x + a, z + b) for a, b in P], 0.05, WP, kind="wood"); pipe([(x + a * 1.01, 0, z + b * 1.01) for a, b in P], 0.03, IRON, 6, closed=True, smooth=False); emblem(w, x, z)
        top = 0.27 if shape != 1 else 0.24
        for s in (-1, 1): pipe([(x + s * 0.22, 0, 0.0), (x + s * 0.22, 0, z + top)], 0.009, IRON, 4); pipe([(x + s * 0.22 + 0.03 * math.cos(a), 0, -0.012 + 0.03 * math.sin(a)) for a in [TAU * i / 6 for i in range(6)]], 0.007, IRON, 4, closed=True)
        done("Sign" + w, -0.15)
    awning("AwningRed", RED); awning("AwningCream", BLUE, 2.4, 1.0, 0.5)
    if piece("FlowerBox"):
        flowerbox(0.16, 0, -0.24, 1.15)
        for s in (-1, 1): bar((-0.2, s * 0.4, -0.28), (0.26, s * 0.4, -0.28), 0.06, 0.07, "oak", (0, 0, 1)); bar((-0.18, s * 0.4, -0.52), (0.2, s * 0.4, -0.30), 0.05, 0.05, "oak", (0, 0, 1))
        done("FlowerBox", -0.15)
    if piece("BarrelsA"): barrel(0.42, -0.36); barrel(0.40, 0.42, 0, 0.72, 0.28); crate(0.40, 1.02, 0, (0.55, 0.6, 0.5), 0.1); sack(0.88, 0.16, 0, 0.55, 0.22, 0.4); coil(0.40, 0.42, 0.70, 0.19, 2, 0.022); done("BarrelsA")
    if piece("BarrelsB"): crate(0.42, -0.45, 0, (0.72, 0.8, 0.62), -0.06); crate(0.40, -0.42, 0.632, (0.5, 0.55, 0.42), 0.2); barrel(0.40, 0.38); basket(0.86, 0.28, 0, 0.25, 0.28); basket(0.40, 0.38, 0.88, 0.24, 0.24, "leaf"); done("BarrelsB")
    if piece("Tub"):
        revolve([(0, 0.0), (0.27, 0.0), (0.34, 0.42), (0.30, 0.42), (0.28, 0.34), (0, 0.34)], 14, WP, (0.40, 0, 0), "wood", smooth=False)
        for z, q in ((0.09, 0.288), (0.32, 0.328)): revolve([(q - 0.012, z - 0.02), (q + 0.006, z - 0.02), (q + 0.012, z + 0.02), (q - 0.012, z + 0.02), (q - 0.012, z - 0.02)], 14, IRON, (0.40, 0, 0), smooth=False, t=1)
        leaves(0.40, 0, 0.32, 0.6, 0.72, 0.5, 60, 0.12); done("Tub")
    for nm, mat in (("DormerClay", CLAY), ("DormerSlate", SLATE)):          # (on a roof's slope: its origin on the covering, the slope falling 45 degrees to +X)
        if not piece(nm): continue
        w, xf, ze, zr = 1.36, 0.55, 0.62, 1.42; y = w / 2
        P = [(-y, -xf - 0.12), (y, -xf - 0.12), (y, ze), (0, ze + y), (-y, ze)]; h = (-0.42, 0.42, -0.36, 0.50)
        for a, b, c, d in ((-y, -0.42, -xf - 0.12, ze), (0.42, y, -xf - 0.12, ze), (-0.42, 0.42, -xf - 0.12, h[2])): panel([(a, c), (b, c), (b, d), (a, d)], xf)
        panel([(-0.42, h[3]), (0.42, h[3]), (0.42, ze), (-0.42, ze)], xf); panel([(-y, ze), (y, ze), (0, ze + y)], xf)
        for s in (-1, 1): V = [(xf, s * y, -xf - 0.12), (xf, s * y, ze), (-ze - 0.1, s * y, ze)]; r = PLASTER[0]; poly(TP, V if s < 0 else V[::-1], [[0, 2, 1]], [[(r[0], r[1]), (r[2], r[3]), (r[0], r[3])]], False)
        for s in (-1, 1): stud(s * (y - 0.06), -xf - 0.08, s * (y - 0.06), ze, 0.14, proud=xf + 0.05); stud(s * 0.47, h[2] - 0.05, s * 0.47, h[3] + 0.05, 0.10, proud=xf + 0.05); bar((xf, s * y, ze - 0.02), (-ze, s * y, ze - 0.02), 0.12, 0.1, "oak", (0, 1, 0))
        stud(-y, h[3] + 0.06, y, h[3] + 0.06, 0.13, proud=xf + 0.06); bar((xf + 0.04, -0.6, h[2] - 0.05), (xf + 0.04, 0.6, h[2] - 0.05), 0.10, 0.16, "oak"); stud(0, ze - 0.05, 0, ze + y - 0.1, 0.12, proud=xf + 0.05)
        quad("glow_amber", (xf - 0.07, -0.43, h[2] - 0.01), (xf - 0.07, 0.43, h[2] - 0.01), (xf - 0.07, 0.43, h[3] + 0.01), (xf - 0.07, -0.43, h[3] + 0.01), [(0, 0), (1, 0), (1, 1), (0, 1)])
        bar((xf - 0.03, 0, h[2]), (xf - 0.03, 0, h[3]), 0.06, 0.07, "oak"); [bar((xf - 0.035, -0.43, h[2] + 0.86 * q), (xf - 0.035, 0.43, h[2] + 0.86 * q), 0.035, 0.04, "oak") for q in (0.35, 0.68)]
        o = 0.26; zb, zt = ze - o + 0.06, ze + y + 0.06; xo = xf + 0.32
        slope((-zb - 0.1, -y - o, zb), (xo, -y - o, zb), (xo, 0, zt), (-zt - 0.1, 0, zt), mat); slope((xo, y + o, zb), (-zb - 0.1, y + o, zb), (-zt - 0.1, 0, zt), (xo, 0, zt), mat)
        for s in (-1, 1): bar((xo, s * (y + o), zb - 0.03), (xo, 0, zt - 0.05), 0.18, 0.06, "oak", (1, 0, 0), 2); quad(WP, *[(a, s * b, c - 0.03) for a, b, c in ((-zb, y + o, zb), (xo, y + o, zb), (xo, 0, zt), (-zt, 0, zt))][::s], [(0.02, 0.02), (0.02, 0.9), (0.4, 0.9), (0.4, 0.02)][::s])
        with at_((0, 0, 0), HALF): ridge_tiles(mat, -xo, zt + 0.1, zt + 0.02)
        done(nm, None if False else 9)
    if piece("Chimney"):
        block(BRICK, (0.86, 0.72, 3.0), (0, 0, -1.7)); block(STONE, (1.0, 0.86, 0.12), (0, 0, 1.0), 0.02); block(BRICK, (0.74, 0.60, 0.40), (0, 0, 1.12)); block(BRICK, (0.86, 0.72, 0.14), (0, 0, 1.50)); block(STONE, (0.98, 0.84, 0.09), (0, 0, 1.64), 0.02)
        for s in (-1, 1): revolve([(0, 1.70), (0.13, 1.70), (0.115, 1.78), (0.105, 2.10), (0.135, 2.13), (0.135, 2.18), (0.095, 2.18), (0.085, 1.95), (0, 1.95)], 10, BRICK, (s * 0.2, 0, 0), t=1.0)
        done("Chimney", 9)
    if piece("Nets"):
        for y in (-1.25, 1.25): bar((-0.2, y, -0.02), (0.16, y, 0.03), 0.07, 0.08, "oak", (0, 0, 1))
        bar((0.12, -1.42, 0.05), (0.12, 1.42, 0.05), 0.07, 0.07, "wood", (1, 0, 0), 4, ch=0.02, sag=0.0); net([(0.14, -1.3, 0.08), (0.14, 1.3, 0.08), (0.30, 1.05, -1.75), (0.26, -1.15, -1.6)], 20, 12, 0.10, 0.007, 8); done("Nets", -0.15)
    if piece("HoistBeam"):          # (at a gable's top: z 0 the present roof's ridge; ours is higher)
        for i in range(5): plank((0.05, 0.255, 1.96), (0.0, -0.52 + i * 0.26, -2.30))
        for z in (-3.0, -1.65): plank((0.05, 1.24, 0.13), (0.045, 0, z), "oak"); pipe([(0.075, -0.6, z), (0.075, 0.35, z)], 0.018, IRON, 5)
        for s in (-1, 1): bar((0.0, s * 0.72, -3.4), (0.0, s * 0.72, -1.15), 0.15, 0.16, "oak", (1, 0, 0), 2, ch=0.02)
        bar((0.0, -0.95, -1.18), (0.0, 0.95, -1.18), 0.18, 0.20, "oak", (1, 0, 0), 2, ch=0.02); bar((0.10, -0.85, -3.42), (0.10, 0.85, -3.42), 0.12, 0.42, "oak", (1, 0, 0), 1)
        bar((-0.4, 0, -0.72), (1.55, 0, -0.72), 0.22, 0.26, "oak", (0, 0, 1), 2, ch=0.03); bar((0.05, 0, -1.55), (0.95, 0, -0.82), 0.14, 0.15, "oak", (0, 0, 1), 2, ch=0.02)
        x = 1.36; pipe([(x + 0.05 * math.cos(a), 0, -0.90 + 0.05 * math.sin(a)) for a in [TAU * i / 8 for i in range(8)]], 0.014, IRON, 5, closed=True)
        for s in (-1, 1): plate(disc(0.15, 10, (x, -1.08)), 0.02, IRON, s * 0.055)
        plate(disc(0.12, 10, (x, -1.08)), 0.095, WP, kind="wood"); pipe([(x - 0.12, 0, -1.08), (x - 0.13, 0, -2.0), (x - 0.12, 0, -2.75)], 0.018, CLOTH, 5, 0.25); pipe([(x + 0.12, 0, -1.08), (x + 0.08, 0, -2.2), (0.12, 0, -3.18)], 0.018, CLOTH, 5, 0.25)
        with at_((x - 0.12, 0, -3.36)): sack(0, 0, 0, 0.68, 0.27)
        done("HoistBeam", 0.1)


# ================================================================================================ the set pieces (+X their front, the ground z 0, their stones 60 cm into it)
def side_window(x, y, z, w, h, lit=True, arch_=False):
    """a leaded window on a face at x, framed in oak: a pane, its bars, a sill"""
    quad("glow_amber" if lit else IRON, (x + 0.015, y - w / 2, z), (x + 0.015, y + w / 2, z), (x + 0.015, y + w / 2, z + h), (x + 0.015, y - w / 2, z + h), [(0, 0), (1, 0), (1, 1), (0, 1)])
    for s in (-1, 1): bar((x + 0.03, y + s * (w / 2 + 0.05), z - 0.05), (x + 0.03, y + s * (w / 2 + 0.05), z + h + 0.05), 0.12, 0.12, "oak")
    bar((x + 0.035, y - w / 2 - 0.16, z + h + 0.06), (x + 0.035, y + w / 2 + 0.16, z + h + 0.06), 0.14, 0.14, "oak"); bar((x + 0.05, y - w / 2 - 0.16, z - 0.05), (x + 0.05, y + w / 2 + 0.16, z - 0.05), 0.10, 0.2, "oak")
    n = max(1, round(w / 0.45)); m = max(1, round(h / 0.45))
    for i in range(1, n): yy = y - w / 2 + w * i / n; bar((x + 0.025, yy, z), (x + 0.025, yy, z + h), 0.05, 0.05, "oak")
    for i in range(1, m): bar((x + 0.02, y - w / 2, z + h * i / m), (x + 0.02, y + w / 2, z + h * i / m), 0.035, 0.04, "oak")


def framed(w, d, z0, z1, wins=(1, 1, 1, 1), kind="A", foot=True, lit=(1, 0, 1, 0)):
    """a timber-framed storey standing by itself: w (x) by d (y), z0 to z1; wins: windows on +X, +Y, -X, -Y"""
    H = z1 - z0; T = 0.05
    for q in range(4):
        x, L = (w / 2, d) if q % 2 == 0 else (d / 2, w)
        with at_((0, 0, 0), q * HALF):
            n = max(2, round(L / 1.4)); e = [-L / 2 + L * i / n for i in range(n + 1)]; zm = z0 + H * 0.40; P = x + T
            for a, b in zip(e, e[1:]): panel([(a, z0), (b, z0), (b, zm), (a, zm)], x); panel([(a, zm), (b, zm), (b, z1), (a, z1)], x)
            for z, h in ((z0 + 0.12, 0.24), (z1 - 0.1, 0.2)): bar((x, -L / 2, z), (x, L / 2, z), h, 0.14 if z > z0 + 1 else 0.2, "oak", (1, 0, 0), 4, 0, 0.02, 0.005)
            bar((x, L / 2, z0 + 0.002), (x, L / 2, z1 - 0.002), 0.24, 0.24, "oak", (1, 0, 0), 3, 0, 0.03, 0.005); stud(-L / 2, zm, L / 2, zm, 0.15, 0, 4, proud=P)
            for i, y in enumerate(e[1:-1]): stud(y, z0 + 0.2, y, z1 - 0.15, 0.16, R.uniform(-0.02, 0.02), 2, proud=P - 0.006)
            m = wins[q]; free = list(range(n)); sel = [n // 2] if m == 1 and n % 2 else [n // 2 - 1, n // 2] if m == 1 else sorted(R.sample(free, min(m, n)))
            for i in free:
                a, b = e[i], e[i + 1]
                if i in sel and m: side_window(x + 0.02, (a + b) / 2, zm + 0.16, (b - a) * 0.56, (z1 - zm) * 0.62, lit[q])
                elif i in (0, n - 1): s = 1 if i == 0 else -1; o, r = (a, b) if i == 0 else (b, a); stud(o + s * 0.1, zm + 0.1, r - s * 0.1, z1 - 0.25, 0.13, 0.03 * s, 4, proud=P - 0.01)
                stud(a + 0.1, z0 + 0.25, b - 0.1, zm - 0.06, 0.13, 0.02, proud=P - 0.012)
                if kind == "B": stud(b - 0.1, z0 + 0.25, a + 0.1, zm - 0.06, 0.13, 0.02, d=0.08, proud=P - 0.024)
    if foot: plank((w - 0.02, d - 0.02, 0.06), (0, 0, z0 - 0.01)); plank((w - 0.02, d - 0.02, 0.06), (0, 0, z1 - 0.02))


def stone_foot(w, d, z1, batter=0.94):
    """a rubble tower's foot, battered, with its dressed corners"""
    block(STONE, (w, d, z1 + 0.6), (0, 0, -0.6), taper=batter); n = round((z1 + 0.3) / 0.53)
    for sx in (-1, 1):
        for sy in (-1, 1):
            for i in range(n):
                z = -0.3 + i * 0.53; f = 1 + (batter - 1) * (z + 0.8) / (z1 + 0.6); a = 0.95 if i % 2 else 0.6; b = 1.55 - a; block(STONE, (a, b, 0.51), (sx * (w / 2 * f - a / 2 + 0.05), sy * (d / 2 * f - b / 2 + 0.05), z), 0.03, 0.012)
    for i in range(int(w * d * 0.6)):
        q = R.randrange(4); L = d if q % 2 == 0 else w; X = w if q % 2 == 0 else d; z = R.uniform(0.3, z1 - 0.7); f = 1 + (batter - 1) * (z + 0.75) / (z1 + 0.6)
        with at_((0, 0, 0), q * HALF): block(STONE, (0.3, R.uniform(0.35, 0.6), R.uniform(0.2, 0.3)), (X / 2 * f - 0.10, R.uniform(-L / 2 + 1, L / 2 - 1), z), 0.03, 0.012)


def big_door(x, y=0.0, w=1.2, h=2.2, z=0.0):
    """a boarded door in dressed stone, a step before it"""
    for i in range(5): plank((0.06, w / 5 - 0.006, h), (x + 0.02, y - w / 2 + (i + 0.5) * w / 5, z + h / 2))
    for q in (0.22, 0.75): pipe([(x + 0.06, y - w / 2 + 0.05, z + h * q), (x + 0.06, y + w / 2 - 0.2, z + h * q)], 0.022, IRON, 5)
    pipe([(x + 0.07 , y + w * 0.32 + 0.05 * math.cos(a), z + h * 0.47 + 0.05 * math.sin(a)) for a in [TAU * i / 8 for i in range(8)]], 0.012, IRON, 4, closed=True); block(IRON, (0.03, 0.05, 0.05), (x + 0.055, y + w * 0.32, z + h * 0.47 + 0.03))
    for s in (-1, 1):
        for i in range(6): block(STONE, (0.26, 0.3 if i % 2 else 0.4, h / 6 - 0.008), (x, y + s * (w / 2 + (0.15 if i % 2 else 0.2)), z + i * h / 6), 0.02, 0.006)
    voussoirs([(y - w / 2 - 0.02 + (w + 0.04) * i / 8, z + h + 0.14 * math.sin(math.pi * i / 8) - 0.004) for i in range(9)], 7, w / 7 * 1.06, 0.28, x, 0.34); block(STONE, (0.2, w, 0.2), (x - 0.03, y, z + h - 0.01)); block(STONE, (0.62, w + 0.8, 0.78), (x + 0.25, y, z - 0.6), 0.03, 0.01)


def rail(a, b, h=0.95, n=None, post=0.1):
    """a timber railing from a to b (their feet)"""
    A, B = Vector(a), Vector(b); L = (B - A).length; n = n or max(1, round(L / 0.32)); up = Vector((0, 0, 1)); t = (B - A).normalized(); N = t.cross(up)
    bar(A + up * h, B + up * h, post, post * 0.9, "oak", N, 2, ch=0.015); bar(A + up * 0.16, B + up * 0.16, post * 0.8, post * 0.7, "oak", N)
    for i in range(1, n): p = A + (B - A) * i / n; bar(p + up * 0.14, p + up * (h - 0.02), post * 0.55, post * 0.55, "wood", N)


def sets():
    if piece("Watchtower"):
        WAVE[0] = 2
        W = 5.0; stone_foot(W, W, 5.0); big_door(W / 2 - 0.03, 0.0); X = W / 2 * 0.95
        for q in (0, 1, 3):
            with at_((0, 0, 0), q * HALF): block(STONE, (0.3, 0.9, 0.16), (X, 0.0, 3.0), 0.02); block(STONE, (0.3, 0.9, 0.22), (X, 0.0, 4.05), 0.02); [block(STONE, (0.28, 0.18, 0.9), (X, s * 0.33, 3.15), 0.02) for s in (-1, 1)]; quad(IRON, (X + 0.03, -0.26, 3.14), (X + 0.03, 0.26, 3.14), (X + 0.03, 0.26, 4.07), (X + 0.03, -0.26, 4.07), [(0, 0), (0.3, 0), (0.3, 0.5), (0, 0.5)]); pipe([(X + 0.10, 0, 3.12), (X + 0.10, 0, 4.08)], 0.018, IRON, 5)
        U = 5.6
        for q in range(4):
            with at_((0, 0, 0), q * HALF): [knee(y, W / 2 * 0.94 - 0.05, U / 2 - 0.02, 0.8, 0.18, 4.98) for y in (-1.95, -0.65, 0.65, 1.95)]
        framed(U, U, 5.0, 8.1, (1, 1, 1, 1), "A")
        for q in range(4):          # (the skirt of tiles round the watch room's foot, and the gallery's floor)
            with at_((0, 0, 0), q * HALF): a, b = U / 2 + 0.45, 1.75; slope((a, -a, 7.95), (a, a, 7.95), (b, b, 9.0), (b, -b, 9.0)); pipe([(a, a, 7.98), (b, b, 9.05)], 0.085, CLAY, 6, 1.5); bar((a + 0.01, -a, 7.93), (a + 0.01, a, 7.93), 0.16, 0.07, "oak", (1, 0, 0), 2); [bar((U / 2 - 0.1, y, 7.98), (a - 0.06, y, 7.9), 0.12, 0.14, "oak", (0, 0, 1)) for y in (-2.4, -1.2, 0.0, 1.2, 2.4)]
        plank((U + 0.86, U + 0.86, 0.05), (0, 0, 7.93)); g = 1.72; plank((2 * g + 0.2, 2 * g + 0.2, 0.14), (0, 0, 9.0))
        for q in range(4):
            with at_((0, 0, 0), q * HALF):
                bar((g, g, 8.7), (g, g, 11.1), 0.24, 0.24, "oak", (1, 0, 0), 2, ch=0.03); rail((g, -g, 9.05), (g, g, 9.05), 0.95); bar((g, -g, 11.0), (g, g, 11.0), 0.22, 0.2, "oak", (1, 0, 0), 2, ch=0.02)
                for s in (-1, 1): bar((g, s * g, 10.25), (g, s * (g - 0.72), 10.95), 0.13, 0.13, "oak", (1, 0, 0), 3, s * -0.06)
        hip(2 * g + 1.3, 1.25, 11.08, 12.45); c = 0.6
        for q in range(4):
            with at_((0, 0, 0), q * HALF): bar((c, c, 12.2), (c, c, 13.45), 0.16, 0.16, "oak", (1, 0, 0), 1, ch=0.02); bar((c, -c, 12.62), (c, c, 12.62), 0.3, 0.1, "wood"); bar((c, -c, 13.4), (c, c, 13.4), 0.14, 0.14, "oak")
        lantern(0, 0, 13.42, 1.5); hip(1.95, 0.08, 13.44, 14.75, soffit=0.08); pipe([(0, 0, 14.6), (0, 0, 15.75)], 0.028, IRON, 6); pipe([(-0.42, 0, 15.35), (0.42, 0, 15.35)], 0.016, IRON, 5); plate([(0.42, 15.25), (0.62, 15.35), (0.42, 15.45)], 0.02, IRON); fish(-0.05, 0, 15.62, 0.62, 0, GOLD, 0); revolve([(0, 14.98), (0.07, 15.04), (0.07, 15.1), (0, 15.16)], 8, GOLD)
        lantern(W / 2 + 0.36, 1.05, 2.75); pipe([(W / 2 - 0.2, 1.05, 2.75), (W / 2 + 0.42, 1.05, 2.75)], 0.018, IRON, 6); barrel(2.9, -1.5); barrel(3.05, -2.2, 0, 0.72, 0.28); crate(2.95, 1.9, 0, (0.7, 0.8, 0.6), 0.12)
        done("Watchtower", None, lights=[[2.86, 1.05, 2.4], [0, 0, 12.9]]); WAVE[0] = 4
    if piece("HarbourLight"):
        with at_((-0.6, -1.9, 0)):
            r = lambda z: 1.95 - 0.055 * z; revolve([(0, -0.6), (2.15, -0.6), (2.15, 0.35), (2.0, 0.5)] + [(r(z), z) for z in (0.5, 2.5, 4.5, 6.5, 8.6)] + [(1.75, 9.0), (1.95, 9.15), (1.95, 9.35), (0, 9.35)], 20, STONE, smooth=False)
            for i in range(20): a = TAU * i / 20; [bar((2.05 * math.cos(a), 2.05 * math.sin(a), 9.3), (2.05 * math.cos(a), 2.05 * math.sin(a), 10.25), 0.06, 0.06, "wood")] if i % 2 == 0 else None
            for z, q in ((10.22, 0.032), (9.8, 0.018)): pipe([(2.05 * math.cos(TAU * i / 20), 2.05 * math.sin(TAU * i / 20), z) for i in range(20)], q, IRON, 5, closed=True)
            revolve([(0, 9.3), (2.18, 9.3), (2.18, 9.42), (0, 9.42)], 20, WP, kind="wood", smooth=False); revolve([(0, 9.4), (1.15, 9.4), (1.15, 9.95), (0, 9.95)], 12, STONE, smooth=False); revolve([(0, 9.9), (0.95, 9.9), (0.95, 11.35), (0, 11.35)], 12, "glow_amber", smooth=False)
            for i in range(12): a = TAU * i / 12; pipe([(1.02 * math.cos(a), 1.02 * math.sin(a), 9.9), (1.02 * math.cos(a), 1.02 * math.sin(a), 11.4)], 0.035, IRON, 5)
            for z in (10.4, 10.9): pipe([(1.0 * math.cos(TAU * i / 12), 1.0 * math.sin(TAU * i / 12), z) for i in range(12)], 0.02, IRON, 4, closed=True)
            revolve([(0, 11.33), (1.42, 11.33), (1.40, 11.42), (0.85, 12.0), (0.36, 12.62), (0.10, 12.95), (0, 12.95)], 12, SLATE, smooth=False); revolve([(0, 12.9), (0.16, 13.0), (0.16, 13.12), (0, 13.25)], 8, GOLD); pipe([(0, 0, 13.1), (0, 0, 14.1)], 0.025, IRON, 5); fish(0, 0, 13.85, 0.6, 0.5, GOLD)
            for z, a in ((3.0, 0.1), (5.2, 1.4), (7.0, -0.5)):
                with at_((0, 0, 0), a): side_window(r(z + 0.5) + 0.0, 0, z, 0.5, 0.95, z < 6)
        with at_((-0.1, 1.75, 0)):
            w, d = 4.4, 4.2; block(STONE, (w, d, 3.6), (0, 0, -0.6)); X = w / 2; framed(w + 0.5, d + 0.5, 3.0, 5.4, (1, 1, 1, 0), "B", lit=(1, 1, 0, 0))
            for q in range(4):
                with at_((0, 0, 0), q * HALF): [knee(y, (w if q % 2 == 0 else d) / 2 - 0.03, (w if q % 2 == 0 else d) / 2 + 0.24, 0.5, 0.15, 2.98) for y in (-1.5, 0.0, 1.5)]
            for sy in (-1, 1): quoins(0.5, -0.3, 3.0, (X - 0.18, sy * (d / 2 - 0.18)))
            big_door(X - 0.03, -0.9, 1.1, 2.1); side_window(X, 1.0, 1.05, 1.0, 1.05, True)
            zr = gable_roof(w + 0.5, d + 0.5, 5.4, CLAY, 0.4) if False else None
            with at_((0, 0, 0), HALF): zr = gable_roof(w + 0.5, d + 0.5, 5.4, CLAY, 0.45)
            for s in (-1, 1):          # (the two gables' plaster)
                with at_((0, 0, 0), 0 if s > 0 else math.pi): y = (d + 0.5) / 2; x = (w + 0.5) / 2; panel([(-y, 5.38), (y, 5.38), (0, 5.38 + y)], x); stud(0, 5.35, 0, 5.3 + y, 0.16, proud=x + 0.05); stud(-0.1, 5.5, -y * 0.55, 5.4 + y * 0.42, 0.13, proud=x + 0.05); stud(0.1, 5.5, y * 0.55, 5.4 + y * 0.42, 0.13, proud=x + 0.05)
            with at_((X + 0.2, 0.1, 2.55)): pipe([(-0.3, 0, 0), (0.42, 0, 0)], 0.018, IRON, 6); lantern(0.34, 0, 0)
        crate(2.75, 2.6, 0, (0.7, 0.7, 0.6), 0.2); barrel(2.75, 3.45); coil(2.7, 0.2 - 2.0, 0, 0.32, 4)
        done("HarbourLight", None, lights=[[2.65, 1.85, 2.2], [-0.6, -1.9, 10.6]])
    if piece("StreetBridge"):          # (over a street: its two feet at y -7.5 and +7.5)
        WAVE[0] = 2; A = [(6.3 * math.cos(math.pi * i / 16), 3.1 + 2.7 * math.sin(math.pi * i / 16)) for i in range(17)]; T = 6.45
        prism([(6.3, -0.6), (8.7, -0.6), (8.7, T), (-8.7, T), (-8.7, -0.6), (-6.3, -0.6)] + A[::-1], 2.6, mat=STONE)
        for q in (0, 1):
            with at_((0, 0, 0), q * math.pi):
                voussoirs([(y, z - 0.01) for y, z in A], 23, 0.65, 0.22, 1.30, 0.48)
                for s in (-1, 1): block(STONE, (0.34, 2.6, 0.24), (1.26, s * 7.5, 2.95), 0.03); block(STONE, (0.36, 2.66, 0.9), (1.24, s * 7.5, -0.6), 0.04); [block(STONE, (0.24, 0.9 if i % 2 else 0.6, 0.36), (1.26, s * (8.7 - (0.4 if i % 2 else 0.25)), 0.35 + i * 0.4 + (0.24 if i > 5 else 0)), 0.0, 0.008) for i in range(14)]
                block(STONE, (0.40, 17.5, 0.22), (1.24, 0, T - 0.16), 0.03)
                for i in range(11): bar((0.6, -7.5 + 1.5 * i, T + 0.15), (1.72, -7.5 + 1.5 * i, T + 0.15), 0.16, 0.22, "oak", (0, 0, 1))
                x = 1.58
                bar((x, -8.6, T + 0.36), (x, 8.6, T + 0.36), 0.2, 0.18, "oak", (1, 0, 0), 6); bar((x, -8.6, T + 2.75), (x, 8.6, T + 2.75), 0.2, 0.18, "oak", (1, 0, 0), 6)
                for i in range(12): y = -8.5 + 17 * i / 11; bar((x, y, T + 0.3), (x, y, T + 2.75), 0.18, 0.18, "oak", (1, 0, 0), 2)
                for i in range(11):
                    a, b = -8.5 + 17 * i / 11 + 0.09, -8.5 + 17 * (i + 1) / 11 - 0.09
                    if i in (0, 1, 9, 10): panel([(a - 0.05, T + 0.4), (b + 0.05, T + 0.4), (b + 0.05, T + 2.7), (a - 0.05, T + 2.7)], x + 0.02); panel([(a - 0.05, T + 0.4), (b + 0.05, T + 0.4), (b + 0.05, T + 2.7), (a - 0.05, T + 2.7)], x - 0.03, False); stud(a + 0.05, T + 0.5, b - 0.05, T + 2.6, 0.14, 0.05, 4, proud=x + 0.08)
                    else:
                        rail((x, a - 0.05, T + 0.4), (x, b + 0.05, T + 0.4), 0.95, 4); [bar((x, s, T + 2.05), (x, s + d_ * 0.55, T + 2.68), 0.12, 0.12, "oak", (1, 0, 0), 3) for s, d_ in ((a, 1), (b, -1))]
                        if i in (3, 7): flowerbox(x + 0.16, (a + b) / 2, T + 1.08, 1.15)
        plank((3.3, 17.2, 0.08), (0, 0, T + 0.3)); zr = gable_roof(17.2, 3.34, T + 2.85, CLAY, 0.42)
        for s in (-1, 1):
            with at_((0, 0, 0), s * HALF): panel([(-1.62, T + 0.36), (1.62, T + 0.36), (1.62, T + 2.8), (0, T + 4.45), (-1.62, T + 2.8)], 8.62); stud(-1.6, T + 2.8, 1.6, T + 2.8, 0.18, proud=8.68); stud(0, T + 0.4, 0, T + 4.3, 0.16, proud=8.67); [stud(q * 0.1, T + 0.5, q * 1.5, T + 2.6, 0.13, proud=8.665) for q in (-1, 1)]
        pipe([(0, 0, T + 0.3), (0, 0, 5.05)], 0.02, IRON, 5); lantern(0, 0, 5.08, 1.7)
        done("StreetBridge", None, lights=[[0, 0, 4.5]]); WAVE[0] = 4
    slip(); harbour()


def hull(L=8.0, B=2.7, D=1.75):
    """a boat's shape: s 0 (stern) to 1 (stem), t 0 (keel) to 1 (gunwale) -> (x, half breadth, z)"""
    def f(s, t):
        w = (math.sin(math.pi * min(1.0, 0.16 + 0.84 * s) ** 0.85) ** 0.62 if s < 1 else 0.0) * B / 2; full = 0.42 + 0.5 * math.sin(math.pi * s) ; x = -L / 2 + L * s + (0.55 * (s - 0.75) / 0.25 * t ** 1.4 if s > 0.75 else 0.0) - (0.22 * t * (0.2 - s) / 0.2 if s < 0.2 else 0)
        return x, max(0.02, w * (t ** (1.15 - 0.8 * full) if t > 0 else 0.0)), D * t + 0.42 * (2 * s - 1) ** 2 * t + 0.22 * max(0, s - 0.8) / 0.2 * (1 - t)
    return f


def slip():
    if not piece("BoatSlip"): return
    f = hull(); K = 0.95
    for y in (-0.85, 0.85): bar((-5.7, y, 0.30), (5.8, y, 0.04), 0.3, 0.3, "wood", (0, 0, 1), 4, ch=0.03)          # (the ways, falling to the water at +X)
    for i in range(9): x = -5.2 + i * 1.3; z = 0.30 - 0.26 * (x + 5.7) / 11.5; bar((x, -1.55, z - 0.21), (x, 1.55, z - 0.21), 0.26, 0.24, "oak", (0, 0, 1), 2)
    for x in (-3.0, -1.0, 1.0, 2.8):          # (the keel blocks)
        n = 3
        for i in range(n): z = 0.10 + i * 0.27; (bar((x, -0.55, z + 0.13), (x, 0.55, z + 0.13), 0.3, 0.27, "oak", (0, 0, 1)) if i % 2 == 0 else [bar((x - 0.35, q, z + 0.13), (x + 0.35, q, z + 0.13), 0.24, 0.27, "wood", (0, 0, 1)) for q in (-0.36, 0.36)])
        bar((x, -0.3, K - 0.06), (x, 0.3, K - 0.06), 0.26, 0.12, "oak", (0, 0, 1))
    with at_((0, 0, K)):
        bar((-4.05, 0, 0.09), (3.9, 0, 0.09), 0.2, 0.26, "oak", (0, 0, 1), 6, ch=0.02)
        S = [f(1.0, t / 8) for t in range(9)]; P = [(3.55, 0, 0.1)] + [(x + 0.06, 0, z + 0.05) for x, _, z in S] + [(S[-1][0] + 0.14, 0, S[-1][2] + 0.4)]
        for a, b in zip(P, P[1:]): bar(a, b, 0.17, 0.24, "oak", (1, 0, 0), ch=0.02)
        P = [(f(0, t / 5)[0] - 0.05, 0, f(0, t / 5)[2] + 0.03) for t in range(6)]; [bar(a, b, 0.16, 0.2, "oak", (1, 0, 0)) for a, b in zip(P, P[1:])]
        N = 17
        for i in range(N):          # (the ribs)
            s = 0.02 + 0.95 * i / (N - 1); Q = [f(s, t / 7) for t in range(8)]
            for q in (-1, 1): pts = [(x, q * max(0.0, w - 0.05), z + 0.07) for x, w, z in Q]; [bar(a, b, 0.085, 0.10, "wood", (0, q, 0.3)) for a, b in zip(pts, pts[1:])]
        M = 22; rows = 11
        for q in (-1, 1):          # (the planking: whole at the keel, fewer and shorter strakes above; the +Y side higher)
            for r in range(rows):
                if r in (8, 9) or (q < 0 and r in (6, 7)): continue
                t0, t1 = (r / rows) + 0.004, (r + 1) / rows - 0.004; s0, s1 = (0.0, 1.0) if r < 5 or r == 10 else (0.0, 0.62) if r % 2 else (0.30, 0.985); m0, m1 = round(s0 * M), round(s1 * M); _, g, _ = grain("wood")
                for m in range(m0, m1):
                    a, b = m / M, (m + 1) / M; C = [f(a, t0), f(b, t0), f(b, t1), f(a, t1)]; V = [(x, q * (w + 0.012), z + 0.03) for x, w, z in C] + [(x, q * (w - 0.028), z + 0.03) for x, w, z in C]; e = lambda c: 1 - abs(1 - (c * 5 % 2)); uv = [g(0, e(a)), g(0, e(b)), g(1, e(b)), g(1, e(a))]
                    F = [[0, 1, 2, 3], [7, 6, 5, 4], [0, 4, 5, 1], [2, 6, 7, 3]] + ([[0, 3, 7, 4]] if m == m0 else []) + ([[1, 5, 6, 2]] if m == m1 - 1 else []); poly(WP, V, F, [[uv[i % 4] for i in fc] for fc in F], True, False)
        for q in (-1, 1):          # (the stringers inside the ribs)
            G = [f(0.04 + 0.92 * i / 12, 0.86) for i in range(13)]; [bar((a[0], q * (a[1] - 0.10), a[2] + 0.02), (b[0], q * (b[1] - 0.10), b[2] + 0.02), 0.12, 0.05, 'wood', (0, 1, 0)) for a, b in zip(G, G[1:])]
        for s in (0.25, 0.45, 0.65): x, w, z = f(s, 0.86); bar((x, -w, z), (x, w, z), 0.2, 0.09, "wood", (0, 0, 1))
        for s in (0.2, 0.5, 0.78):          # (the shores)
            for q in (-1, 1): x, w, z = f(s, 0.62); bar((x, q * (w + 0.03), z), (x + 0.05, q * (w + 1.25), -K + 0.0), 0.13, 0.13, "oak", (1, 0, 0), 2, ch=0.02); bar((x - 0.35, q * (w + 0.06), z), (x + 0.35, q * (w + 0.06), z), 0.16, 0.08, "wood", (0, 1, 0))
    for s in (-1, 1): bar((-2.2 + s * 0.22, 2.35, 0.0), (-2.2 + s * 0.2, 1.33, 2.9), 0.08, 0.08, "wood", (1, 0, 0))          # (a ladder against her side)
    for i in range(8): f_ = (i + 0.7) / 8.6; bar((-2.42, 2.35 - 1.02 * f_, 2.9 * f_), (-1.98, 2.35 - 1.02 * f_, 2.9 * f_), 0.05, 0.05, "wood", (0, 0, 1))
    for i in range(5):          # (a pile of planks and two trestles with a board)
        for j in range(4 - i // 2): plank((3.6 - R.uniform(0, 0.4), 0.26, 0.07), (0.4 + R.uniform(-0.1, 0.1), -2.55 + 0.29 * j + 0.1 * (i // 2) - 0.25, 0.112 + i * 0.069))
    for x in (-0.9, 0.4, 1.7): bar((x, -3.0, 0.04), (x, -1.75, 0.04), 0.1, 0.08, "oak", (0, 0, 1))
    for x in (2.6, 4.4):
        bar((x, 2.1, 0.78), (x, 2.9, 0.78), 0.12, 0.12, "oak", (0, 0, 1)); [bar((x + a * 0.05, 2.5 + b * 0.3, 0.76), (x + a * 0.28, 2.5 + b * 0.36, 0.0), 0.07, 0.07, "wood", (1, 0, 0)) for a in (-1, 1) for b in (-1, 1)]
    for j in range(2): plank((2.9, 0.27, 0.06), (3.5, 2.35 + 0.3 * j, 0.865))
    barrel(-3.9, 2.3); barrel(-3.3, 2.6, 0, 0.72, 0.28); coil(3.5, 2.5, 0.89, 0.2, 3, 0.022); crate(-4.0, -2.4, 0, (0.8, 0.7, 0.55), 0.1)
    done("BoatSlip")


def harbour():
    if piece("NetRacks"):
        for x in (-0.9, 0.9):
            for y in (-2.7, 0.0, 2.7): bar((x, y, -0.4), (x * 0.96, y, 2.35), 0.14, 0.14, "oak", (1, 0, 0), 3, R.uniform(-0.03, 0.03), 0.025); [bar((x, y, 1.55), (x, y + s * 0.5, 2.18), 0.08, 0.08, "oak", (1, 0, 0)) for s in (-1, 1) if abs(y + s * 0.5) < 2.8]
            bar((x * 0.97, -2.95, 2.28), (x * 0.97, 2.95, 2.28), 0.11, 0.12, "wood", (0, 0, 1), 6, ch=0.02)
        for y in (-2.7, 0.0, 2.7): bar((-1.1, y + 0.09, 2.12), (1.1, y + 0.09, 2.12), 0.1, 0.1, "oak", (0, 0, 1))
        net([(0.95, -2.75, 2.36), (0.95, -0.1, 2.36), (1.30, -0.25, 0.42), (1.35, -2.6, 0.34)], 20, 14, 0.13, 0.0075, 7); net([(0.95, 0.15, 2.36), (0.95, 2.75, 2.36), (1.22, 2.65, 0.62), (1.32, 0.3, 0.30)], 20, 14, 0.12, 0.0075, 7); net([(-0.95, 2.6, 2.36), (-0.95, -1.2, 2.36), (-1.28, -1.0, 0.5), (-1.25, 2.5, 0.42)], 22, 12, 0.12, 0.0075, 8)
        for x in (-0.45, 0.0, 0.45):          # (fish drying between the rails)
            pipe([(x, -2.62, 2.12), (x, 0.0, 2.08), (x, 2.75, 2.12)], 0.012, CLOTH, 4)
            for i in range(9):
                with at_((x, -2.35 + i * 0.58, 1.90)):
                    with at_((0, 0, 0), 0, -HALF): fish(0, 0, 0, 0.42, 0, IRON, 0.3 * (i % 3))
        basket(0.1, -1.5); basket(-0.15, -0.85, 0, 0.25, 0.27); barrel(0.0, 1.9, 0, 0.8, 0.3); coil(0.1, 0.6); done("NetRacks")
    if piece("HarbourCrane"):          # (its jib over +X, the water)
        block(STONE, (3.4, 3.4, 1.1), (-0.4, 0, -0.6), 0.06, 0.01, taper=0.98); block(STONE, (3.55, 3.55, 0.14), (-0.4, 0, 0.44), 0.03); z0 = 0.56
        [block(STONE, (0.42, 1.4, 0.76 - i * 0.19), (-2.3 - i * 0.36, 0, -0.38 if False else -0.4), 0.02) for i in range(2)]
        for x in (-1.75, 0.95): bar((x, -1.4, z0 + 0.1), (x, 1.4, z0 + 0.1), 0.26, 0.24, "oak", (0, 0, 1), 2, ch=0.02)
        for y in (-1.15, 1.15): bar((-1.9, y, z0 + 0.3), (1.1, y, z0 + 0.3), 0.26, 0.24, "oak", (0, 0, 1), 2, ch=0.02); [bar((x, y, z0 + 0.3), (x, y, 4.35), 0.22, 0.22, "oak", (1, 0, 0), 3, 0, 0.025) for x in (-1.65, 0.85)]; bar((-1.85, y, 4.3), (1.05, y, 4.3), 0.24, 0.22, "oak", (0, 0, 1), 2, ch=0.02); [bar((x, y, 3.4), (x + s * 0.75, y, 4.2), 0.14, 0.14, "oak", (0, 1, 0), 3, 0.05) for x, s in ((-1.65, 1), (0.85, -1))]
        for x in (-1.65, 0.85): bar((x, -1.3, 4.5), (x, 1.3, 4.5), 0.22, 0.2, "oak", (0, 0, 1), ch=0.02)
        c = (-0.45, 2.35); r = 1.4
        for y in (-0.55, 0.55):          # (the tread wheel between the frames)
            [bar((c[0] + r * math.cos(a), y, c[1] + r * math.sin(a)), (c[0] + r * math.cos(a + TAU / 16), y, c[1] + r * math.sin(a + TAU / 16)), 0.10, 0.20, "wood", (math.cos(a + TAU / 32), 0, math.sin(a + TAU / 32))) for a in [TAU * i / 16 for i in range(16)]]
            [bar((c[0] - r * math.cos(a), y + 0.0, c[1] - r * math.sin(a)), (c[0] + r * math.cos(a), y, c[1] + r * math.sin(a)), 0.10 - 0.012 * i, 0.12, "oak", (-math.sin(a), 0, math.cos(a))) for i, a in enumerate((0.3, 0.3 + math.pi / 4, 0.3 + HALF, 0.3 + 3 * math.pi / 4))]
        for i in range(32): a = TAU * i / 32; q = r - 0.02; plank((0.04, 1.02, 0.25), (c[0] + q * math.cos(a), 0, c[1] + q * math.sin(a)), "wood", 0, -a)
        revolve([(0, -1.35), (0.14, -1.35), (0.14, 1.35), (0, 1.35)], 10, WP, (c[0], 0, c[1]), "wood", axis="Y", smooth=False)
        for y in (-0.92, 0.92): revolve([(0, -0.14), (0.20, -0.14), (0.20, 0.14), (0, 0.14)], 10, CLOTH, (c[0], y, c[1]), axis="Y", t=0.2)
        bar((0.6, 0, 4.35), (0.6, 0, 7.0), 0.34, 0.34, "oak", (1, 0, 0), 3, ch=0.04)
        for y in (-0.2, 0.2): bar((-1.7, y, 4.65), (5.0, y, 8.1), 0.18, 0.28, "oak", (0, 0, 1), 5, ch=0.02)
        bar((0.62, 0, 4.7), (3.2, 0, 7.05), 0.2, 0.24, "oak", (0, 0, 1), 3, ch=0.02); bar((-1.75, 0, 4.6), (0.6, 0, 6.85), 0.16, 0.16, "oak", (0, 0, 1), 2)
        for x, z in ((4.86, 7.95), (0.6, 5.92)): revolve([(0, -0.08), (0.26, -0.08), (0.22, 0), (0.26, 0.08), (0, 0.08)], 12, WP, (x, 0, z), "wood", axis="Y", smooth=False); pipe([(x, -0.32, z), (x, 0.32, z)], 0.035, IRON, 6)
        pipe([(c[0] + 0.1, 0.92, c[1] + 0.18), (0.4, 0.3, 4.6), (0.62, 0.02, 6.16), (4.8, 0.0, 8.2), (5.0, 0.0, 8.15), (5.09, 0, 7.95), (5.09, 0, 3.4)], 0.028, CLOTH, 6, 0.3)
        with at_((5.09, 0, 0)):          # (its load: a net of crates)
            pipe([(0.05 * math.cos(a), 0, 3.36 + 0.07 * math.sin(a)) for a in [TAU * i / 8 for i in range(8)]], 0.02, IRON, 5, closed=True); crate(0, 0, 1.95, (0.95, 0.95, 0.7), 0.2)
            for i in range(4): a = 0.2 + math.pi / 4 + i * HALF; h = 0.66; pipe([(0, 0, 3.30), (h * math.cos(a), h * math.sin(a), 2.67), (h * math.cos(a), h * math.sin(a), 1.93), (0, 0, 1.92)], 0.018, CLOTH, 5, 0.25)
        with at_((-0.4, 0, 0)): gable_roof(3.0, 2.9, 0, CLAY) if False else None
        barrel(-1.6, -2.15); coil(-0.6, -2.2, 0, 0.32, 4); crate(0.5, -2.2, 0, (0.7, 0.7, 0.6), 0.1)
        done("HarbourCrane")
    if piece("CargoStackA"):
        crate(-0.75, -0.7, 0, (1.0, 1.0, 0.85), 0.05); crate(0.45, -0.75, 0, (1.0, 1.1, 0.75), -0.08); crate(-0.7, 0.45, 0, (1.05, 0.95, 0.8), 0.1); crate(-0.7, -0.35, 0.862, (0.85, 0.8, 0.6), 0.25); crate(0.42, -0.72, 0.762, (0.7, 0.7, 0.5), 0.3)
        for i in range(3): barrel(0.55 + 0.02 * i, 0.35 + 0.72 * i - 0.12 * i, 0, 0.92, 0.33)
        sack(-0.5, 1.25, 0, 0.6, 0.27, 0.2); sack(-1.05, 1.2, 0, 0.55, 0.25, 1.0); sack(-0.8, 1.55, 0, 0.6, 0.24, 1.0, True); coil(0.42, -0.72, 1.274, 0.2, 3, 0.025); basket(1.15, -0.2); basket(1.2, -0.95, 0, 0.25, 0.27); done("CargoStackA")
    if piece("CargoStackB"):
        for y in (-0.72, 0.0, 0.72): barrel(0.1, y, 0.10, 1.0, 0.345, 0.0)
        for y in (-0.36, 0.36): barrel(0.1, y, 0.69, 1.0, 0.345, 0.0)
        for x in (-0.25, 0.45):
            bar((x, -1.25, 0.06), (x, 1.25, 0.06), 0.14, 0.12, "oak", (0, 0, 1)); [plate([(0, 0), (0.3 * s, 0), (0, 0.24)][::s], 0.12, WP, 0, "wood") for s in ()]
            for s in (-1, 1): bar((x, s * 1.13, 0.1), (x, s * 1.13, 0.42), 0.1, 0.1, "wood")
        crate(1.35, -0.7, 0, (0.8, 0.8, 0.65), 0.15); crate(1.4, 0.35, 0, (0.9, 0.75, 0.55), -0.1); basket(1.38, 0.35, 0.565, 0.27, 0.28); basket(1.3, -0.72, 0.665, 0.25, 0.25, "leaf")
        sack(-0.95, -0.7, 0, 0.62, 0.27); sack(-0.98, -0.1, 0, 0.6, 0.26, 0.6); sack(-1.0, 0.6, 0, 0.6, 0.25, 1.4, True); sack(-0.95, 0.55, 0.36, 0.55, 0.24, 1.7, True); done("CargoStackB")
    if piece("Pergola"):
        for x in (-1.5, 1.5):
            for y in (-2.7, 0.0, 2.7):
                block(STONE, (0.5, 0.5, 0.95), (x, y, -0.6), 0.04, 0.01); bar((x, y, 0.3), (x, y, 2.75), 0.2, 0.2, "oak", (1, 0, 0), 3, R.uniform(-0.02, 0.02), 0.03)
                for s in (-1, 1):
                    if abs(y + s) < 3.2: bar((x, y, 2.0), (x, y + s * 0.65, 2.68), 0.12, 0.12, "oak", (1, 0, 0), 3, s * -0.05)
            bar((x, -3.2, 2.8), (x, 3.2, 2.8), 0.2, 0.22, "oak", (0, 0, 1), 5, 0, 0.025)
        for i in range(10): y = -2.95 + i * 5.9 / 9; bar((-2.0, y, 2.96), (2.0, y, 2.96), 0.11, 0.17, "wood", (0, 0, 1), 3, ch=0.02)
        for x in (-1.0, 0.0, 1.0): bar((x, -3.1, 3.07), (x, 3.1, 3.07), 0.07, 0.07, "wood", (0, 0, 1), 3)
        for s, y in ((1.5, 2.7), (-1.5, -2.7), (-1.5, 2.7)):          # (vines up three posts and over the top)
            P = [(s + 0.15 * math.cos(i * 1.1), y + 0.15 * math.sin(i * 1.1), 0.28 + i * 0.24) for i in range(12)]; pipe(P, 0.035, WP, 5, 1.0, taper=0.6)
            for i in range(2, 11): mound(*P[i], R.uniform(0.28, 0.4), R.uniform(0.28, 0.4), R.uniform(0.16, 0.24), 7, 3, IVY) if R.random() < 0.8 else None
            for p in P[2:]:
                for _ in range(4): leaf((p[0] + R.uniform(-0.1, 0.1), p[1] + R.uniform(-0.1, 0.1), p[2] + R.uniform(-0.1, 0.1)), (math.cos(R.uniform(0, TAU)), math.sin(R.uniform(0, TAU)), 0.4), R.uniform(0.05, 0.09), R.uniform(0, TAU), IVY)
        for i in range(26):
            x, y = R.uniform(-1.7, 1.7), R.uniform(-2.9, 2.9)
            if math.sin(x * 1.7 + 1) + math.sin(y * 1.3 + x) + R.uniform(-0.7, 0.7) > -0.4: mound(x, y, 3.09, R.uniform(0.7, 1.5), R.uniform(0.6, 1.1), R.uniform(0.12, 0.22), 11, 3, IVY)
        for _ in range(170): leaf((R.choice((-1, 0, 1)) + R.uniform(-0.09, 0.09), R.uniform(-3.0, 3.0), 3.10 + R.uniform(-0.03, 0.05)), (R.uniform(-0.5, 0.5), R.uniform(-0.5, 0.5), 1), R.uniform(0.06, 0.12), R.uniform(0, TAU), IVY)
        for x, s in ((-1.05, 1), (1.05, -1)): plank((0.38, 3.6, 0.07), (x, 1.0 * s, 0.47)); [plank((0.32, 0.09, 0.45), (x, 1.0 * s + q, 0.225), "oak") for q in (-1.5, 0, 1.5)]
        plank((0.85, 2.4, 0.07), (0, 0, 0.78)); [plank((0.6, 0.12, 0.76), (0, q, 0.38), "oak") for q in (-0.9, 0.9)]; basket(0.05, 0.4, 0.81, 0.22, 0.2, "leaf")
        lantern(0, 0.92, 2.88); done("Pergola", None, light=[0, 0.92, 2.54])
    if piece("LanternPost"):
        block(STONE, (0.6, 0.6, 1.0), (0, 0, -0.6), 0.05, 0.01); bar((0, 0, 0.35), (0, 0, 3.55), 0.2, 0.2, "oak", (1, 0, 0), 4, 0.0, 0.035, taper=0.8); bar((-0.35, 0, 3.3), (0.85, 0, 3.3), 0.13, 0.13, "oak", (0, 0, 1), 2, ch=0.02); bar((0.02, 0, 2.7), (0.55, 0, 3.26), 0.09, 0.09, "oak", (0, 0, 1), 3, 0.04); revolve([(0, 3.52), (0.26, 3.52), (0.26, 3.56), (0.02, 3.86), (0, 3.86)], 4, IRON, smooth=False, arc0=math.pi / 4)
        lantern(0.7, 0, 3.27, 1.3); done("LanternPost", None, light=[0.7, 0, 2.83])

if __name__ == "__main__": main()

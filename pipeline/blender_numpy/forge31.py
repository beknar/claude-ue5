"""The list of 2026-12-24, PRs 8 and 9: Ashenreach after the user's pictures (ashen1.png, ashen2.png): sooty brick and riveted iron, rows of glowing
windows, saw-tooth roofs, boiler domes, stacks, pipes; three giant steam forges of 21 to 28 m (and a smaller one) whose gears, wheels, pistons,
hammer and ladle are pieces of their own; a crane, a rail siding with a locomotive, bridges of pipes over a street, lamps, chimneys, a water tower.

    blender -b -P pipeline/blender_numpy/forge31.py -- <out dir> [--only a,b] [--maps <dir of T31_*_D.png>]
    blender -b -P pipeline/blender_numpy/forge31.py -- <out dir> --city        writes SourceArt/list31/city_forge31.json alone (no mesh)

A moving piece's origin is its axle (a gear, a wheel, the ladle's trunnions, the crane's post) or its place at mid stroke (a piston, a hammer); it is
modelled the way it stands, so no part of the city's json needs a turn. FORGES below holds where they stand: the sets' builders put bearings and
troughs there and --city writes the same numbers in Unreal's frame (cm, Y turned)."""
import json, math, os, sys
import bpy, bmesh
from mathutils import Matrix, Vector
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit31 as k
from kit31 import arch, box, cut, prism, ring, uv_panel

KIT = "forge31"; OUT = 0.20
BACK = -0.20          # (a piece on a wall starts here: the wall's mouldings stand 20 cm out of its bricks, and the town measures the mouldings)
IRON, COPPER, BRASS, BRICK, ROOF, WIN, MOLTEN, GLOW, AMBER = "iron_rivet", "copper_rivet", "brass_worn", "brick_soot", "roof_iron", "window_forge", "molten", "glow_orange", "glow_amber"
TAU = 2 * math.pi


# ------------------------------------------------------------------------------------------------ the common shapes
def sharp(ob, deg=35.0):
    ob.data.set_sharp_from_angle(angle=math.radians(deg)); return ob


def lathe(profile, at=(0, 0, 0), mat=IRON, seg=24, **kw): return sharp(k.lathe(profile, at=at, mat=mat, seg=seg, **kw))


def hoop(r, z, h=0.12, out=0.08, at=(0, 0), mat=IRON, seg=24, back=0.1):
    """a band round a shell of radius r, its middle at z, h m either way"""
    return lathe([(r - back, z - h), (r + out, z - h), (r + out, z + h), (r - back, z + h), (r - back, z - h)], at=(at[0], at[1], 0), mat=mat, seg=seg)


def rod(p, q, r, mat=IRON, seg=10): return sharp(k.tube([p, q], r, mat, seg))


def put(ob, at=(0, 0, 0), rot_z=0.0):
    ob.matrix_world = Matrix.Translation(at) @ Matrix.Rotation(rot_z, 4, "Z") @ ob.matrix_world; return ob


def turned(profile, at, axis, mat=IRON, seg=20):
    """a turned shape lying along an axis: X, Y or a vector"""
    o = lathe(profile, mat=mat, seg=seg); d = Vector({"X": (1, 0, 0), "Y": (0, 1, 0), "Z": (0, 0, 1)}[axis] if isinstance(axis, str) else axis).normalized()
    o.matrix_world = Matrix.Translation(at) @ Vector((0, 0, 1)).rotation_difference(d).to_matrix().to_4x4(); return o


def bars(segs, mat=IRON, name="bars"):
    """square bars [(p, q, a, b), ...] m: a across and b up for one that lies; a along X and b along Y for one that stands"""
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); t = k.tile_m(mat)
    for p, q, a, b in segs:
        p, q = Vector(p), Vector(q); d = q - p; L = d.length; d.normalize(); up = Vector((0, 0, 1)) if abs(d.z) < 0.95 else Vector((0, 1, 0))
        s = d.cross(up).normalized() * a / 2; u = s.cross(d).normalized() * b / 2
        vs = [bm.verts.new(e + s * i + u * j) for e in (p, q) for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        for i in range(4):
            j = (i + 1) % 4; f = bm.faces.new([vs[i], vs[j], vs[4 + j], vs[4 + i]]); w = a if i % 2 == 0 else b
            for lp, uv in zip(f.loops, ((0, 0), (w, 0), (w, L), (0, L))): lp[uvl].uv = (uv[0] / t + i * 0.13, uv[1] / t)
        for f in (bm.faces.new(vs[:4]), bm.faces.new(vs[4:])):
            for lp, uv in zip(f.loops, ((0, 0), (a, 0), (a, b), (0, b))): lp[uvl].uv = (uv[0] / t, uv[1] / t)
    return k.link(bm, name, mat)


def rivets(pts, r=0.045, mat=IRON, h=0.6):
    """rivet heads [(place, way out), ...]: 16 triangles each, open behind"""
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap")
    for p, n in pts:
        n = Vector(n).normalized(); s = n.cross(Vector((0, 0, 1)) if abs(n.z) < 0.9 else Vector((1, 0, 0))).normalized(); u = n.cross(s); p = Vector(p); C = [(math.cos(TAU * i / 6), math.sin(TAU * i / 6)) for i in range(6)]
        A = [bm.verts.new(p - n * 0.004 + (s * c + u * e) * r) for c, e in C]; B = [bm.verts.new(p + n * r * h + (s * c + u * e) * r * 0.55) for c, e in C]
        for f in [bm.faces.new([A[i], A[(i + 1) % 6], B[(i + 1) % 6], B[i]]) for i in range(6)] + [bm.faces.new(B)]:
            for lp in f.loops: q = lp.vert.co - p; lp[uvl].uv = (0.12 + q.dot(s) * 0.5, 0.12 + q.dot(u) * 0.5)
    me = bpy.data.meshes.new("rivets"); bm.to_mesh(me); bm.free(); return k.link(me, "rivets", mat, True)


def rivet_ring(r, z, n, at=(0, 0), size=0.05, mat=IRON): return rivets([((at[0] + r * math.cos(a), at[1] + r * math.sin(a), z), (math.cos(a), math.sin(a), 0)) for a in [TAU * (i + 0.5) / n for i in range(n)]], size, mat)


def rivet_line(p, q, n, out): p, q = Vector(p), Vector(q); return [(p + (q - p) * ((i + 0.5) / n), out) for i in range(n)]


def pipe(points, r, mat=IRON, seg=8, bend=None, flanges=True):
    """a pipe along points, its corners rounded, a flange at each end and either side of each bend"""
    P = [Vector(p) for p in points]; b = bend or r * 2.6; L = [P[0]]; F = [(P[0], (P[1] - P[0]).normalized()), (P[-1], (P[-1] - P[-2]).normalized())]
    for i in range(1, len(P) - 1):
        a, c = (P[i - 1] - P[i]), (P[i + 1] - P[i]); e = min(b, a.length * 0.45, c.length * 0.45); a.normalize(); c.normalize(); s, t = P[i] + a * e, P[i] + c * e
        for j in range(5): u = j / 4; L.append(s * (1 - u) ** 2 + P[i] * 2 * u * (1 - u) + t * u * u)
        F += [(s, -a), (t, c)]
    L.append(P[-1]); sharp(k.tube(L, r, mat, seg))
    if flanges:
        for p, d in F: rod(p - d * r * 0.16, p + d * r * 0.16, r * 1.38, mat, seg)


def pane(w, h, at, rot_z=0.0, square=False, mat=WIN):
    """a glowing arched window's glass facing +X, its foot's middle at `at`: the painted picture once over it"""
    o = prism([(-w / 2, 0), (-w / 2, h), (w / 2, h), (w / 2, 0)] if square else arch(w, h, h - w * 0.46, n=4, pointed=False), 0.03, mat=mat)
    return put(uv_panel(o, -w / 2, w / 2, 0, h), at, rot_z)


def window(w, h, at, rot_z=0.0, frame=0.09, depth=0.14, mat=IRON, sill=True):
    """the glass with its iron arch and sill, on a wall's face"""
    pane(w, h, at, rot_z); put(ring(arch(w, h, h - w * 0.46, n=4, pointed=False), frame, depth, at=(depth * 0.3, 0, 0), mat=mat), at, rot_z)
    if sill: put(box((depth * 1.5, w + frame * 3, frame), at=(depth * 0.45, 0, -frame), mat=mat), at, rot_z)


def gear(R, n, w, mat=IRON, spokes=6, hub=0.22, rim=0.2, shaft=0.0, half=False):
    """a spoked gear about X, its middle at the origin: R to the teeth's middle; half: turned by half a tooth (to mesh with one that is not)"""
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); t = k.tile_m(mat); d = TAU * R / n * 0.42; O = []; I = []; r1 = R * (1 - rim)
    for i in range(n):
        for f, q in ((-0.30, R - d / 2), (-0.17, R + d / 2), (0.17, R + d / 2), (0.30, R - d / 2)): a = TAU * (i + f + (0.5 if half else 0)) / n; O.append((q * math.cos(a), q * math.sin(a))); I.append((r1 * math.cos(a), r1 * math.sin(a)))
    N = len(O); S = [[bm.verts.new((x, *p)) for p in L] for x in (-w / 2, w / 2) for L in (O, I)]          # (back O, back I, front O, front I)
    for i in range(N):
        j = (i + 1) % N
        for q in ([S[2][i], S[2][j], S[3][j], S[3][i]], [S[0][j], S[0][i], S[1][i], S[1][j]], [S[0][i], S[0][j], S[2][j], S[2][i]], [S[1][j], S[1][i], S[3][i], S[3][j]]):
            f = bm.faces.new(q)
            for lp in f.loops: c = lp.vert.co; lp[uvl].uv = (c.y / t, (c.z + c.x) / t)
    k.link(bm, "gear", mat); r2 = R * (1 - rim * 0.95)
    bars([((0, 0, 0), (0, r2 * math.cos(a), r2 * math.sin(a)), w * 0.42, R * 0.11) for a in [TAU * i / spokes for i in range(spokes)]], mat)
    turned([(0, -w * 0.75), (R * hub, -w * 0.75), (R * hub, w * 0.75), (R * hub * 0.55, w * 0.8), (R * hub * 0.55, w * 1.1), (0, w * 1.1)], (0, 0, 0), "X", BRASS, 12)
    rivets([((w / 2, R * (1 - rim / 2) * math.cos(a), R * (1 - rim / 2) * math.sin(a)), (1, 0, 0)) for a in [TAU * i / n for i in range(0, n, 2)]], R * 0.025, BRASS)
    if shaft: rod((-shaft, 0, 0), (0, 0, 0), R * hub * 0.5, IRON, 10)


def flywheel(R, w=0.3, crank=0.0, spokes=6, pin=0.74):
    """a smooth-rimmed wheel about Y, its crank's pin straight over the axle and standing out `pin` m toward Unreal's +Y (Blender's -Y)"""
    before = set(k.parts()); q = R * 0.86; turned([(q, -w / 2), (R, -w / 2), (R, w / 2), (q, w / 2), (q, -w / 2)], (0, 0, 0), "X", IRON, 36)
    turned([(R * 0.98, -w * 0.3), (R * 1.03, -w * 0.3), (R * 1.03, w * 0.3), (R * 0.98, w * 0.3), (R * 0.98, -w * 0.3)], (0, 0, 0), "X", COPPER, 36)
    bars([((0, 0, 0), (0, q * 1.02 * math.cos(a), q * 1.02 * math.sin(a)), w * 0.5, R * 0.12) for a in [TAU * (i + 0.5) / spokes for i in range(spokes)]])
    turned([(0, -w), (R * 0.17, -w), (R * 0.17, w), (R * 0.1, w * 1.1), (R * 0.1, w * 1.4), (0, w * 1.4)], (0, 0, 0), "X", BRASS, 14)
    if crank: rod((0, 0, crank), (pin, 0, crank), 0.12, BRASS); bars([((w * 0.8, 0, -0.1), (w * 0.8, 0, crank * 1.25), w * 0.4, R * 0.18)])
    for o in set(k.parts()) - before: o.matrix_world = Matrix.Rotation(-math.pi / 2, 4, "Z") @ o.matrix_world


def handwheel(R, at, axis="X", mat=BRASS):
    """a small valve wheel on its stem"""
    before = set(k.parts()); k.tube([(0, R * math.cos(a), R * math.sin(a)) for a in [TAU * i / 12 for i in range(13)]], R * 0.11, mat, 5, caps=False)
    bars([((0, -R, 0), (0, R, 0), R * 0.14, R * 0.14), ((0, 0, -R), (0, 0, R), R * 0.14, R * 0.14)], mat); rod((-R * 0.8, 0, 0), (R * 0.12, 0, 0), R * 0.14, mat, 6)
    M = Matrix.Translation(at) @ Vector((1, 0, 0)).rotation_difference(Vector({"X": (1, 0, 0), "Y": (0, 1, 0), "Z": (0, 0, 1)}[axis])).to_matrix().to_4x4()
    for o in set(k.parts()) - before: o.matrix_world = M @ o.matrix_world


def gauge(at, r=0.16, rot_z=0.0):
    """a pressure gauge: a brass rim and face, a hand"""
    before = set(k.parts()); turned([(0, -0.05), (r, -0.05), (r, 0.05), (r * 0.82, 0.05), (r * 0.82, 0.02), (0, 0.02)], (0, 0, 0), "X", BRASS, 14)
    bars([((0.04, -r * 0.1, -r * 0.15), (0.04, r * 0.35, r * 0.5), 0.012, 0.02)])
    for o in set(k.parts()) - before: put(o, at, rot_z)


def truss(p, q, w, h, n, t=0.09, mat=IRON, deck=False):
    """a lattice girder from p to q (its foot's middle line), w wide, h high, n bays"""
    p, q = Vector(p), Vector(q); d = q - p; s = d.cross(Vector((0, 0, 1))).normalized() * w / 2; u = s.cross(d).normalized() * h; S = []; at = lambda i, a, b: p + d * (i / n) + s * a + u * b
    for a in (-1, 1):
        for b in (0, 1): S.append((at(0, a, b), at(n, a, b), t * 1.5, t * 1.5))
        for i in range(n): S += [(at(i, a, i % 2), at(i + 1, a, 1 - i % 2), t, t), (at(i, a, 0), at(i, a, 1), t, t)]
        S.append((at(n, a, 0), at(n, a, 1), t, t))
    for i in range(n + 1): S += [(at(i, -1, 0), at(i, 1, 0), t, t), (at(i, -1, 1), at(i, 1, 1), t, t)]
    for i in range(n): S.append((at(i, -1 if i % 2 else 1, 1), at(i + 1, 1 if i % 2 else -1, 1), t * 0.8, t * 0.8))
    bars(S, mat)
    if deck: bars([(p, q, w * 0.98, 0.08)], ROOF)


def mast(w0, w1, z0, z1, n, leg, t, at=(0, 0), dy=None):
    """a standing lattice of four legs from w0 to w1 m half width"""
    S = []; x, y = at; C = lambda f: [(x + sx * (w0 + (w1 - w0) * f), y + sy * (w0 + (w1 - w0) * f) * (dy or 1.0), z0 + (z1 - z0) * f) for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1))]
    S += [(a, b, leg, leg) for a, b in zip(C(0), C(1))]
    for i in range(n):
        A, B = C(i / n), C((i + 1) / n)
        for j in range(4): m = (j + 1) % 4; S += [(A[j], B[m], t, t), (A[m], B[j], t, t), (B[j], B[m], t * 1.3, t * 1.4)]
    bars(S)


def railing(P, h=1.05, mat=IRON):
    P = [Vector(p) for p in P]; Z = Vector((0, 0, 1)); S = [(a, a + Z * h, 0.05, 0.05) for a in P]
    for a, b in zip(P, P[1:]): S += [(a + Z * h, b + Z * h, 0.06, 0.06), (a + Z * h * 0.5, b + Z * h * 0.5, 0.035, 0.035)]
    bars(S, mat)


def gallery(r0, r1, z, at=(0, 0), n=32, a0=0.0, a1=TAU, brackets=12, mat=IRON):
    """a round walkway on brackets with a railing"""
    o = k.lathe([(r0, z - 0.12), (r1, z - 0.12), (r1, z), (r0, z), (r0, z - 0.12)], mat=mat, seg=n, smooth=False, arc=a1 - a0); put(o, (at[0], at[1], 0), a0)
    railing([(at[0] + (r1 - 0.06) * math.cos(a), at[1] + (r1 - 0.06) * math.sin(a), z) for a in [a0 + (a1 - a0) * i / n for i in range(n + 1)]])
    bars([((at[0] + r0 * math.cos(a), at[1] + r0 * math.sin(a), z - (r1 - r0) * 0.95), (at[0] + r1 * 0.98 * math.cos(a), at[1] + r1 * 0.98 * math.sin(a), z - 0.1), 0.1, 0.14) for a in [a0 + (a1 - a0) * (i + 0.5) / brackets for i in range(brackets)]], mat)


def stack(at, z0, z1, r, mat=IRON, bands=3, seg=20, taper=0.85, glow=True):
    """a round chimney: bands, a flared crown, a dull glow in its mouth"""
    q = r * taper; c = (at[0], at[1], 0)
    lathe([(0, z0), (r, z0), (q, z1 - r * 1.1), (q * 1.32, z1 - r * 0.75), (q * 1.36, z1 - r * 0.15), (q * 1.2, z1), (q * 0.86, z1), (q * 0.86, z1 - r * 0.7), (0, z1 - r * 0.7)], at=c, mat=mat, seg=seg)
    for i in range(bands): f = (i + 1) / (bands + 1); hoop(r + (q - r) * f, z0 + (z1 - r * 1.3 - z0) * f, 0.1, 0.07, at, COPPER if i % 2 else IRON, seg)
    if glow: lathe([(0, z1 - r * 0.69), (q * 0.84, z1 - r * 0.69), (q * 0.84, z1 - r * 0.66), (0, z1 - r * 0.66)], at=c, mat=GLOW, seg=12)


def cap(r, z, h, at=(0, 0), mat=IRON, seg=24, ribs=0, finial=0.0, rib_mat=None):
    """a dome with ribs and a finial; its top's height"""
    L = [(r * math.cos(a), z + h * math.sin(a)) for a in [math.pi / 2 * i / 8 for i in range(8)]] + [(0, z + h)]; lathe([(0, z)] + L, at=(at[0], at[1], 0), mat=mat, seg=seg)
    for j in range(ribs): a = TAU * j / ribs; k.tube([(at[0] + (q + 0.012 * r) * math.cos(a), at[1] + (q + 0.012 * r) * math.sin(a), zz) for q, zz in L[:-1]], max(0.03, r * 0.016), rib_mat or mat, 5, caps=False)
    if finial: f = finial; b = z + h; lathe([(0, b - 0.05), (f * 0.2, b - 0.05), (f * 0.2, b + f * 0.08), (f * 0.08, b + f * 0.14), (f * 0.08, b + f * 0.3), (f * 0.16, b + f * 0.42), (f * 0.05, b + f * 0.55), (0, b + f)], at=(at[0], at[1], 0), mat=BRASS, seg=8)
    return z + h + finial


def drum(p, q, r, mat=COPPER, seg=20, bands=2):
    """a pressure vessel from p to q: domed ends, riveted bands"""
    p, q = Vector(p), Vector(q); d = q - p; L = d.length; E = [(r * math.sin(a), r * 0.45 * (1 - math.cos(a))) for a in (0, 0.45, 0.9, 1.25, math.pi / 2)]
    turned(E + [(a, L - b) for a, b in reversed(E)], p, d, mat, seg)
    for i in range(bands): z = r * 0.45 + (L - r * 0.9) * (i / (bands - 1) if bands > 1 else 0.5); turned([(r * 0.97, z - 0.09), (r * 1.035, z - 0.09), (r * 1.035, z + 0.09), (r * 0.97, z + 0.09), (r * 0.97, z - 0.09)], p, d, IRON, seg)


def tower(at, z0, z1, r, mat=IRON, bands=4, seg=22, dome=True):
    """a standing cylinder on a stout foot with bands, a domed or flat head"""
    lathe([(0, z0), (r * 1.25, z0), (r * 1.25, z0 + r * 0.5), (r, z0 + r * 0.8), (r, z1), (r * 1.12, z1), (r * 1.12, z1 + 0.22), (0, z1 + 0.22)], at=(at[0], at[1], 0), mat=mat, seg=seg)
    for i in range(bands): z = z0 + r + (z1 - z0 - r) * (i + 0.5) / bands; hoop(r, z, 0.14, 0.07, at, COPPER if i % 2 else IRON, seg); rivet_ring(r + 0.07, z, seg, at, 0.045)
    if dome: cap(r * 0.98, z1 + 0.2, r * 0.75, at, COPPER, seg, 0, r * 0.8)


def trough(p, L, w, axis="X", top=1.0, mat=BRICK):
    """an open channel of molten metal on the ground, its middle at p, L long; its metal 14 cm under `top`"""
    before = set(k.parts()); h = top; n = max(2, int(L / 1.4))
    for s in (-1, 1): box((L, 0.28, h + 0.6), at=(0, s * (w / 2 + 0.14), -0.6), mat=mat); box((L + 0.06, 0.36, 0.1), at=(0, s * (w / 2 + 0.14), h), mat=IRON); box((0.28, w + 0.56, h + 0.6), at=(s * (L / 2 - 0.14), 0, -0.6), mat=mat)
    for i in range(1, n): box((0.14, w + 0.70, h - 0.30), at=(-L / 2 + 0.1 + (L - 0.2) * i / n, 0, 0), mat=IRON)
    box((L - 0.4, w + 0.05, 0.1), at=(0, 0, h - 0.24), mat=MOLTEN)
    for o in set(k.parts()) - before: put(o, p, math.pi / 2 if axis == "Y" else 0.0)


def ladle_stand(at, z0, half, r=0.16):
    """two A frames holding a ladle's trunnions at `at`, `half` m either side of its middle"""
    x, y, z = at; S = []
    for s in (-1, 1):
        yy = y + s * (half + 0.12); w = (z - z0) * 0.17
        S += [((x + d * w, yy, z0), (x, yy, z), 0.24, 0.3) for d in (-1, 1)] + [((x - w * 0.58, yy, z0 + (z - z0) * 0.42), (x + w * 0.58, yy, z0 + (z - z0) * 0.42), 0.18, 0.2)]
        rod((x, y + s * (half - 0.08), z), (x, y + s * (half + 0.36), z), r * 2.0, IRON, 14); rod((x, y + s * (half + 0.3), z), (x, y + s * (half + 0.44), z), r * 1.2, BRASS, 10)
    bars(S)


def balcony(at, dx, dy, face, lamp=True):
    """a square platform with its middle at `at` (its floor's top), railed, on two braces down to the shell at x = face; lit by a lantern"""
    x, y, z = at; box((dx, dy, 0.12), at=(x, y, z - 0.12), mat=ROOF); X, Y = dx / 2 - 0.05, dy / 2 - 0.05; railing([(x - X, y - Y, z), (x - X, y + Y, z)]); railing([(x - X, y - Y, z), (x + X, y - Y, z), (x + X, y + Y, z), (x - X, y + Y, z)])
    bars([((face, y + s * Y * 0.8, z - dx * 0.75), (x + X, y + s * Y * 0.8, z - 0.16), 0.12, 0.16) for s in (-1, 1)] + [((x, y - Y, z - 0.18), (x, y + Y, z - 0.18), 0.12, 0.12)])
    if lamp: rod((x + X, y + Y, z), (x + X, y + Y, z + 2.0), 0.035, IRON, 6); lantern((x + X, y + Y, z + 1.95), 0.6)


def cabin(at, dx, dy, h=2.3):
    """an iron hut with lit windows on its front and its sides, its foot's middle at `at`"""
    x, y, z = at; box((dx, dy, h), at=at, mat=IRON, bevel=0.04); box((dx + 0.35, dy + 0.35, 0.12), at=(x, y, z + h), mat=ROOF); box((dx * 0.55, dy * 0.55, 0.3), at=(x, y, z + h + 0.1), mat=COPPER, bevel=0.03); n = max(1, int(dy / 1.1))
    for i in range(n): window(0.6, 1.1, (x + dx / 2 + 0.005, y + (i - (n - 1) / 2) * 1.05, z + 0.75), 0, 0.07, 0.12, COPPER)
    for s in (-1, 1): window(0.6, 1.1, (x, y + s * (dy / 2 + 0.005), z + 0.75), s * math.pi / 2, 0.07, 0.12, COPPER)


def cupola(at, z0, z1, r, seg=18):
    """a watch turret on a shell of radius r from z0 to z1: a lit gallery, a copper dome, a spike"""
    x, y = at; c = (x, y, 0); lathe([(0, z0), (r, z0), (r * 0.94, z1 - 3.4), (r * 1.5, z1 - 2.7), (r * 1.5, z1 - 2.5), (0, z1 - 2.5)], at=c, seg=seg); lathe([(0, z1 - 2.5), (r * 0.85, z1 - 2.5), (r * 0.85, z1 - 0.3), (r * 1.35, z1 - 0.1), (r * 1.35, z1 + 0.1), (0, z1 + 0.1)], at=c, seg=seg)
    for i in range(3): z = z0 + (z1 - 3.4 - z0) * (i + 0.5) / 3; hoop(r * 0.98, z, 0.12, 0.09, at, COPPER if i % 2 else IRON, seg); rivet_ring(r + 0.07, z, seg, at, 0.045)
    for i in range(7): a = TAU * i / 7; window(0.52, 1.35, (x + r * 0.86 * math.cos(a), y + r * 0.86 * math.sin(a), z1 - 2.1), a, 0.06, 0.1, COPPER)
    railing([(x + r * 1.44 * math.cos(a), y + r * 1.44 * math.sin(a), z1 - 2.5) for a in [TAU * i / 16 for i in range(17)]], 0.9); cap(r * 1.2, z1 + 0.05, r * 1.0, at, COPPER, seg, 9, r * 1.7, IRON)


def ladder(p, q, out=(1, 0, 0), w=0.44):
    """an iron ladder from p up to q on a shell, its stays reaching back 0.35 m"""
    p, q = Vector(p), Vector(q); o = Vector(out); s = o.cross(Vector((0, 0, 1))).normalized() * w / 2; n = int((q - p).length / 0.42)
    bars([(p + s * e, q + s * e, 0.05, 0.05) for e in (-1, 1)] + [(p + (q - p) * ((i + 0.5) / n) - s, p + (q - p) * ((i + 0.5) / n) + s, 0.035, 0.035) for i in range(n)] + [(p + (q - p) * f + s * e, p + (q - p) * f + s * e - o * 0.35, 0.05, 0.05) for f in (0.05, 0.35, 0.65, 0.95) for e in (-1, 1)])


def lantern(at, h, glow=AMBER):
    """a six-sided iron lantern, its foot at `at`, h m high, lit"""
    x, y, z = at; r = h * 0.26; c = (x, y, 0); lathe([(0, z), (r * 0.5, z), (r * 0.85, z + h * 0.08), (r * 0.8, z + h * 0.12), (0, z + h * 0.12)], at=c, seg=6); lathe([(0, z + h * 0.12), (r * 0.66, z + h * 0.12), (r * 0.86, z + h * 0.62), (0, z + h * 0.62)], at=c, mat=glow, seg=6)
    bars([((x + r * 0.76 * math.cos(a), y + r * 0.76 * math.sin(a), z + h * 0.1), (x + r * 0.98 * math.cos(a), y + r * 0.98 * math.sin(a), z + h * 0.64), 0.044 * h, 0.044 * h) for a in [TAU * i / 6 for i in range(6)]])
    lathe([(0, z + h * 0.62), (r * 1.2, z + h * 0.62), (r * 1.1, z + h * 0.68), (r * 0.4, z + h * 0.86), (r * 0.22, z + h * 0.9), (r * 0.22, z + h * 0.96), (0, z + h)], at=c, seg=6)


def chain(p, q, r=0.05, mat=IRON):
    """a chain: links turned by turns"""
    p, q = Vector(p), Vector(q); d = q - p; n = max(2, int(d.length / (r * 5))); s = Vector((1, 0, 0)) if abs(d.normalized().x) < 0.9 else Vector((0, 1, 0)); u = d.normalized().cross(s).normalized(); S = []
    for i in range(n): a, b = p + d * (i / n), p + d * min(1.0, (i + 1.15) / n); w = (s if i % 2 else u) * r * 1.1; S += [(a - w, b - w, r * 0.8, r * 0.8), (a + w, b + w, r * 0.8, r * 0.8)]
    bars(S, mat)


def hook(at, h, mat=IRON):
    x, y, z = at; P = [(x, y, z), (x, y, z - h * 0.45)] + [(x + h * 0.36 * math.sin(a), y, z - h * 0.81 + h * 0.36 * math.cos(a)) for a in [0.5, 1.1, 1.8, 2.5, 3.2, 3.9, 4.5]]; k.tube(P, h * 0.09, mat, 6); rod((x, y, z - h * 0.1), (x, y, z + h * 0.12), h * 0.16, BRASS, 8)


# ------------------------------------------------------------------------------------------------ the wall modules
def slab(mat=BRICK): return box((0.40, 3.0, 3.0), mat=mat)


def girts(door=False):
    """the works' iron: a beam at the storey's top, a riveted plate at its foot, two posts"""
    box((0.05, 3.0, 0.26), at=(OUT + 0.025, 0, 2.70), mat=IRON); box((0.16, 3.0, 0.05), at=(OUT + 0.08, 0, 2.66), mat=IRON); box((0.18, 3.0, 0.06), at=(OUT + 0.09, 0, 2.94), mat=IRON)
    R = rivet_line((OUT + 0.05, -1.5, 2.82), (OUT + 0.05, 1.5, 2.82), 12, (1, 0, 0))
    for s in ((-1, 1) if door else (0,)):
        w = 0.80 if door else 3.0; y = s * 1.1; box((0.06, w, 0.42), at=(OUT + 0.03, y, 0), mat=IRON); box((0.10, w, 0.05), at=(OUT + 0.05, y, 0.42), mat=IRON); R += rivet_line((OUT + 0.06, y - w / 2, 0.33), (OUT + 0.06, y + w / 2, 0.33), 3 if door else 12, (1, 0, 0))
    for y in (-1.38, 1.38): box((0.12, 0.05, 2.2), at=(OUT + 0.06, y, 0.46), mat=IRON); box((0.04, 0.20, 2.2), at=(OUT + 0.13, y, 0.46), mat=IRON); R += rivet_line((OUT + 0.15, y, 0.5), (OUT + 0.15, y, 2.62), 7, (1, 0, 0))
    rivets(R, 0.032)


def works_walls():
    A2 = arch(1.36, 1.98, 1.36, n=5, pointed=False, z=0.56)
    if k.want("F_Wall"):
        # (a blind arch in the brick with the furnaces' glow behind its panes: the row of lit windows)
        o = slab(); cut(o, prism(A2, 0.24, at=(OUT, 0, 0), mat=BRICK)); pane(1.36, 1.98, (OUT - 0.10, 0, 0.56)); ring(A2, 0.12, 0.1, at=(OUT + 0.02, 0, 0), mat=IRON); box((0.26, 1.72, 0.09), at=(OUT + 0.04, 0, 0.47), mat=IRON); girts(); k.export("F_Wall", KIT)
    if k.want("F_WallWindow"):
        o = slab(); A = [(-0.55, 0.92), (-0.55, 2.36), (0.55, 2.36), (0.55, 0.92)]; cut(o, prism(A, 1.2, mat=BRICK)); ring(A, 0.10, 0.14, at=(OUT + 0.02, 0, 0), mat=IRON)
        box((0.30, 1.5, 0.10), at=(OUT + 0.06, 0, 0.82), mat=IRON); box((0.10, 1.56, 0.2), at=(OUT + 0.05, 0, 2.42), mat=IRON); rivets(rivet_line((OUT + 0.1, -0.78, 2.52), (OUT + 0.1, 0.78, 2.52), 6, (1, 0, 0)), 0.03); girts(); k.export("F_WallWindow", KIT, hole=[1.1, 0.92, 2.36])
    if k.want("F_WallWindow2"):
        o = slab(); cut(o, prism(A2, 1.2, mat=BRICK)); ring(A2, 0.12, 0.14, at=(OUT + 0.02, 0, 0), mat=IRON); box((0.30, 1.76, 0.10), at=(OUT + 0.06, 0, 0.46), mat=IRON); girts(); k.export("F_WallWindow2", KIT, hole=[1.36, 0.56, 2.54])
    if k.want("F_Doorway"):
        o = slab(); cut(o, box((1.2, 1.16, 2.40), at=(0, 0, -0.22), mat=BRICK)); ring([(-0.58, 0), (-0.58, 2.18), (0.58, 2.18), (0.58, 0)], 0.14, 0.12, at=(OUT + 0.04, 0, 0), mat=IRON); box((0.10, 1.56, 0.14), at=(OUT + 0.05, 0, 2.36), mat=COPPER)
        rivets(rivet_line((OUT + 0.1, -0.65, 0.1), (OUT + 0.1, -0.65, 2.2), 7, (1, 0, 0)) + rivet_line((OUT + 0.1, 0.65, 0.1), (OUT + 0.1, 0.65, 2.2), 7, (1, 0, 0)), 0.03); girts(True); k.export("F_Doorway", KIT, door=[1.16, 2.18])
    if k.want("F_Pillar"):
        box((0.62, 0.62, 3.0), mat=IRON, bevel=0.03); box((0.74, 0.74, 0.45), mat=IRON, bevel=0.03); box((0.74, 0.74, 0.32), at=(0, 0, 2.67), mat=IRON, bevel=0.03); box((0.68, 0.68, 0.10), at=(0, 0, 1.5), mat=COPPER, bevel=0.01)
        rivets([((x * 0.37, d * 0.24, z), (x, 0, 0)) if x else ((d * 0.24, y * 0.37, z), (0, y, 0)) for x, y in ((1, 0), (-1, 0), (0, 1), (0, -1)) for d in (-1, 1) for z in (0.12, 0.34, 2.76, 2.92)], 0.035); k.export("F_Pillar", KIT)
    if k.want("F_FlatRoof"):
        # (one tooth of a saw-tooth roof a tile: its glazing looks the building's front way)
        prism([(1.5, 0), (1.5, 0.30), (-1.28, 1.86), (-1.44, 1.86), (-1.44, 0.0)], 3.0, mat=ROOF, axis="Y")
        for y in (-1.0, 0.0, 1.0): pane(0.94, 1.36, (1.45, y, 0.32), square=True, mat=IRON if y else WIN)          # (one pane in three lit: a whole row burned out the roof's edge)
        S = [((1.48, -1.5, 0.25), (1.48, 1.5, 0.25), 0.12, 0.14), ((1.48, -1.5, 1.77), (1.48, 1.5, 1.77), 0.16, 0.18)] + [((1.48, y, 0.2), (1.48, y, 1.8), 0.08, 0.09) for y in (-1.44, -0.5, 0.5, 1.44)]
        bars(S + [((1.40, y, 1.88), (-1.49, y, 0.27), 0.07, 0.10) for y in (-1.25, -0.75, -0.25, 0.25, 0.75, 1.25)]); k.export("F_FlatRoof", KIT)
    if k.want("G_FlatRoof"): box((3.0, 3.0, 0.22), mat=ROOF); bars([((-1.5, y, 0.25), (1.5, y, 0.25), 0.07, 0.08) for y in (-1.25, -0.75, -0.25, 0.25, 0.75, 1.25)]); k.export("G_FlatRoof", KIT)
    if k.want("F_Parapet"):
        box((0.44, 3.0, 0.40), at=(0.02, 0, 0), mat=BRICK); box((0.60, 3.0, 0.10), at=(0.10, 0, 0.40), mat=IRON); box((0.12, 3.0, 0.22), at=(0.38, 0, 0.30), mat=COPPER); box((0.34, 3.0, 0.08), at=(0.02, 0, 0.50), mat=IRON)
        for i in range(6): box((0.22, 0.20, 0.26), at=(0.30, -1.25 + i * 0.5, 0.06), mat=IRON)
        k.export("F_Parapet", KIT)
    if k.want("F_ParapetCorner"):
        box((0.80, 0.80, 0.70), mat=IRON, bevel=0.03); box((0.92, 0.92, 0.10), at=(0, 0, 0.66), mat=COPPER, bevel=0.02); lathe([(0, 0.74), (0.30, 0.74), (0.26, 0.86), (0.20, 0.9), (0.20, 1.5), (0.36, 1.56), (0.34, 1.68), (0.10, 1.9), (0, 1.92)], mat=IRON, seg=12); k.export("F_ParapetCorner", KIT)


def home_walls():
    def tie(y, z): rod((OUT, y, z), (OUT + 0.05, y, z), 0.13, IRON, 8); rod((OUT, y, z), (OUT + 0.10, y, z), 0.05, IRON, 6)
    def band(foot=True): box((0.05, 3.0, 0.14), at=(OUT + 0.025, 0, 2.84), mat=IRON); rivets(rivet_line((OUT + 0.05, -1.5, 2.91), (OUT + 0.05, 1.5, 2.91), 10, (1, 0, 0)), 0.026); box((0.05, 3.0, 0.22), at=(OUT + 0.025, 0, 0), mat=IRON) if foot else None
    if k.want("H_Wall"):
        # (a lit porthole in a brass ring under the storey's beam, two iron ties)
        slab(); band(); tie(-0.95, 2.45); tie(0.95, 2.45); turned([(0.30, -0.02), (0.42, -0.02), (0.42, 0.05), (0.38, 0.08), (0.32, 0.08), (0.30, 0.05), (0.30, -0.02)], (OUT, 0, 1.72), "X", BRASS, 16); rivets([((OUT + 0.08, 0.36 * math.cos(a), 1.72 + 0.36 * math.sin(a)), (1, 0, 0)) for a in [TAU * i / 8 for i in range(8)]], 0.022, BRASS)
        o = prism([(0.31 * math.cos(a), 1.72 + 0.31 * math.sin(a)) for a in [-TAU * i / 16 for i in range(16)]], 0.03, at=(OUT + 0.01, 0, 0), mat=WIN); uv_panel(o, -0.31, 0.31, 1.0, 2.24); bars([((OUT + 0.035, -0.31, 1.72), (OUT + 0.035, 0.31, 1.72), 0.03, 0.035), ((OUT + 0.035, 0, 1.41), (OUT + 0.035, 0, 2.03), 0.03, 0.035)]); k.export("H_Wall", KIT)
    for nm, w, z, h, sq in (("H_WallWindow", 0.86, 0.95, 1.40, True), ("H_WallWindow2", 0.98, 0.85, 1.66, False)):
        if k.want(nm):
            o = slab(); A = [(-w / 2, z), (-w / 2, z + h), (w / 2, z + h), (w / 2, z)] if sq else arch(w, h, h - w * 0.42, n=5, pointed=False, z=z); cut(o, prism(A, 1.2, mat=BRICK)); ring(A, 0.08, 0.12, at=(OUT + 0.02, 0, 0), mat=IRON)
            box((0.24, w + 0.4, 0.08), at=(OUT + 0.06, 0, z - 0.08), mat=IRON); box((0.08, w + 0.5, 0.16), at=(OUT + 0.04, 0, z + h + 0.08), mat=IRON) if sq else None; band()
            # (iron shutters thrown open)
            for s in (-1, 1):
                yy = s * (w / 2 + 0.12 + w * 0.23); box((0.04, w * 0.46, h - 0.1), at=(OUT + 0.05, yy, z + 0.05), mat=IRON)
                for f in (0.25, 0.7): box((0.02, w * 0.42, 0.05), at=(OUT + 0.08, yy, z + h * f), mat=COPPER)
            k.export(nm, KIT, hole=[w, z, z + h])
    if k.want("H_Doorway"):
        o = slab(); cut(o, box((1.2, 1.16, 2.40), at=(0, 0, -0.22), mat=BRICK)); ring([(-0.58, 0), (-0.58, 2.18), (0.58, 2.18), (0.58, 0)], 0.12, 0.10, at=(OUT + 0.03, 0, 0), mat=IRON); box((0.14, 1.7, 0.16), at=(OUT + 0.05, 0, 2.32), mat=IRON); band(False); k.export("H_Doorway", KIT, door=[1.16, 2.18])
    if k.want("H_Pillar"): box((0.5, 0.5, 3.0), mat=BRICK, bevel=0.02); box((0.56, 0.56, 0.16), at=(0, 0, 2.83), mat=IRON, bevel=0.02); box((0.56, 0.56, 0.24), mat=IRON, bevel=0.02); k.export("H_Pillar", KIT)
    # (the gable's two triangles: the one on Unreal's -Y side rises toward its middle, Blender's -Y way; the other the other way)
    for nm, s in (("H_GableNeg", 1), ("H_GablePos", -1)):
        if k.want(nm): prism([(s * 1.5, 0), (-s * 1.5, 0), (-s * 1.5, 3.0)], 0.38, mat=BRICK); k.export(nm, KIT)


def home_roof():
    """the homes' gable roof in corrugated iron, in the town's roof frame (<scratch>/pieces.json: Forge.Roof): a tile rises 45 degrees from its +X edge
    at z 0 to its -X edge at 3 m; the trim hangs from the lowest row's edge, the ends lie past the gable (RoofEndL on Unreal's +Y side)"""
    P = lambda x, y, up=0.0: (x + up * 0.7071, y, 1.5 - x + up * 0.7071)
    if k.want("H_Roof"):
        bars([(P(1.5, 0, 0.06), P(-1.5, 0, 0.06), 3.0, 0.10)], ROOF); bars([(P(x, -1.5, -0.05), P(x, 1.5, -0.05), 0.12, 0.12) for x in (0.9, -0.9)]); bars([(P(x, -1.5, 0.12), P(x, 1.5, 0.12), 0.05, 0.03) for x in (0.0,)])
        bars([(P(1.5, y, 0.12), P(-1.5, y, 0.12), 0.05, 0.06) for y in (-1.5, -0.5, 0.5, 1.5)]); k.export("H_Roof", KIT)
    if k.want("H_RoofTrim"):
        # (the eave's overhang, its gutter on iron hooks)
        bars([(P(2.0, 0, 0.045), P(1.45, 0, 0.045), 3.0, 0.10)], ROOF); k.tube([(2.10, -1.5, -0.56), (2.10, 1.5, -0.56)], 0.09, IRON, 6); bars([((0.15 + 1.6, y, -0.10), (2.05, y, -0.52), 0.05, 0.06) for y in (-1.0, 0.0, 1.0)]); k.export("H_RoofTrim", KIT)
    if k.want("H_RoofRidge"):
        # (for the middle row of an odd span, in place of the two crossing roof tiles: both slopes meet at 1.5 m; the ridge along Y)
        for s in (-1, 1):
            Q = lambda x, up: (s * (x + up * 0.7071), 0, 1.5 - x + up * 0.7071); bars([(Q(1.5, 0.06), Q(-0.02, 0.06), 3.0, 0.10)], ROOF); bars([((Q(1.5, 0.12)[0], y, Q(1.5, 0.12)[2]), (Q(0.0, 0.12)[0], y, Q(0.0, 0.12)[2]), 0.05, 0.06) for y in (-1.5, -0.5, 0.5, 1.5)])
        rod((0, -1.5, 1.60), (0, 1.5, 1.60), 0.10, IRON, 8); k.export("H_RoofRidge", KIT)
    if k.want("H_GableTop"): prism([(-1.5, 0), (0, 1.5), (1.5, 0)], 0.38, mat=BRICK); k.export("H_GableTop", KIT)          # (the triangle under it, at the wall's line)
    for nm, s in (("H_RoofEndL", -1), ("H_RoofEndR", 1)):
        if k.want(nm):
            y0, y1 = s * 1.49, s * 1.95; ym = (y0 + y1) / 2; bars([(P(2.0, ym, 0.035), P(-1.5, ym, 0.035), 0.46, 0.10)], ROOF); bars([(P(2.03, y1, -0.05), P(-1.5, y1, -0.05), 0.07, 0.32)]); rivets([(P(1.8 - 0.4 * i, y1 + s * 0.035, -0.05), (0, s, 0)) for i in range(9)], 0.035); k.export(nm, KIT)


# ------------------------------------------------------------------------------------------------ what is put on them
def dressing():
    if k.want("Stack"):
        # (a workshop's stack through its roof: brick foot, riveted iron, 6.9 m)
        box((1.5, 1.5, 2.3), mat=BRICK); box((1.7, 1.7, 0.18), at=(0, 0, 2.2), mat=IRON, bevel=0.03); stack((0, 0), 2.35, 6.9, 0.60, seg=16, bands=3); rivet_ring(0.62, 2.7, 14, size=0.04); pipe([(0.0, 0.95, 0.0), (0.0, 0.95, 3.4), (0.0, 0.5, 3.4)], 0.13, COPPER); k.export("Stack", KIT)
    if k.want("StackTwin"): box((1.3, 2.7, 2.3), mat=BRICK); box((1.5, 2.9, 0.18), at=(0, 0, 2.2), mat=IRON, bevel=0.03); stack((0, -0.72), 2.35, 7.6, 0.50, seg=14); stack((0, 0.72), 2.35, 6.2, 0.50, seg=14); bars([((0, -0.4, 4.6), (0, 0.4, 4.6), 0.1, 0.14)]); k.export("StackTwin", KIT)
    if k.want("StovePipe"):
        box((0.62, 0.62, 1.0), at=(0, 0, -0.35), mat=BRICK); box((0.72, 0.72, 0.1), at=(0, 0, 0.62), mat=IRON); pipe([(0, 0.12, 0.6), (0, 0.12, 2.0)], 0.13, IRON); lathe([(0, 2.12), (0.26, 2.12), (0.05, 2.34), (0, 2.34)], at=(0, 0.12, 0), seg=10); bars([((0, 0.12 + s * 0.11, 1.95), (0, 0.12 + s * 0.11, 2.15), 0.03, 0.03) for s in (-1, 1)])
        pipe([(0, -0.15, 0.6), (0, -0.15, 1.35)], 0.09, COPPER, 6); k.export("StovePipe", KIT)
    if k.want("BoilerDome"):
        # (made 10 m wide: a riveted drum with a ring of lit windows, a ribbed dome, a lantern)
        R, H = 4.55, 3.3; lathe([(0, 0), (R + 0.45, 0), (R + 0.45, 1.5), (R + 0.2, 1.62), (R, 1.7), (R, H), (R + 0.3, H + 0.08), (R + 0.34, H + 0.36), (R, H + 0.44), (0, H + 0.44)], mat=IRON, seg=28)
        for i in range(10): a = TAU * i / 10; window(1.25, 1.3, ((R + 0.02) * math.cos(a), (R + 0.02) * math.sin(a), 1.86), a, 0.07, 0.12, COPPER); b = a + TAU / 20; box((0.18, 0.34, 1.6), at=((R + 0.06) * math.cos(b), (R + 0.06) * math.sin(b), 1.7), mat=IRON, rot=(0, 0, b))
        rivet_ring(R + 0.45, 1.25, 20, size=0.05); cap(R + 0.02, H + 0.42, 3.4, seg=28, ribs=10, rib_mat=COPPER)
        z = H + 3.6; lathe([(0, z), (1.15, z), (1.15, z + 0.3), (0.95, z + 0.36), (0.95, z + 1.3), (1.2, z + 1.36), (1.2, z + 1.5), (0, z + 1.5)], mat=IRON, seg=16)
        for i in range(8): a = TAU * i / 8; pane(0.42, 0.8, (0.96 * math.cos(a), 0.96 * math.sin(a), z + 0.42), a)
        cap(1.05, z + 1.48, 0.8, mat=COPPER, seg=16, finial=1.2)
        for a in (0.94, 4.08): c, s = math.cos(a), math.sin(a); pipe([((R + 0.1) * c, (R + 0.1) * s, 1.2), ((R + 0.85) * c, (R + 0.85) * s, 1.2), ((R + 0.85) * c, (R + 0.85) * s, 5.6), ((R - 0.9) * c, (R - 0.9) * s, 5.6)], 0.17, COPPER)
        k.export("BoilerDome", KIT, wide=10.0)
    if k.want("PipeRun"):
        # (a steam main up a front of two storeys, 6 m, with a valve and a branch)
        x = 0.16; pipe([(x, 0, 0.05), (x, 0, 5.6), (BACK, 0, 5.6)], 0.13, COPPER); pipe([(x - 0.04, -0.34, 0.05), (x - 0.04, -0.34, 3.4), (x - 0.04, -0.02, 3.4)], 0.08, IRON, 6)
        rod((x, 0, 1.05), (x, 0, 1.45), 0.2, IRON, 10); handwheel(0.2, (x + 0.34, 0, 1.25)); bars([((BACK, 0, z), (x, 0, z), 0.06, 0.1) for z in (0.55, 2.3, 4.6)] + [((x, -0.44, 2.3), (x, 0.2, 2.3), 0.32, 0.08), ((x, -0.2, 4.6), (x, 0.2, 4.6), 0.32, 0.08)]); gauge((x + 0.14, 0, 1.78), 0.12); k.export("PipeRun", KIT)
    if k.want("WallTank"):
        # (a copper pressure tank on two brackets, its gauge and pipes)
        x = 0.36; drum((x, 0, 0.0), (x, 0, 1.75), 0.42, COPPER, 16, 3); bars([((BACK, s * 0.3, 0.02), (0.80, s * 0.3, 0.02), 0.08, 0.12) for s in (-1, 1)] + [((BACK, s * 0.3, -0.85), (0.64, s * 0.3, -0.1), 0.07, 0.09) for s in (-1, 1)] + [((0.78, -0.4, 0.02), (0.78, 0.4, 0.02), 0.08, 0.1)])
        gauge((x + 0.43, 0, 1.0), 0.13); pipe([(x, 0, 1.7), (x, 0, 2.15), (BACK, 0, 2.15)], 0.08, IRON, 6); pipe([(x, 0, 0.05), (x, 0, -0.45), (BACK, 0, -0.45)], 0.08, IRON, 6); handwheel(0.13, (x + 0.2, 0, -0.45), "X"); k.export("WallTank", KIT)
    if k.want("BracketLamp"):
        bars([((0.0, 0, -0.45), (0.0, 0, 0.35), 0.06, 0.12)] + [((BACK, 0, z), (0.0, 0, z), 0.09, 0.09) for z in (-0.35, 0.25)]); k.tube([(0.0, 0, -0.3), (0.3, 0, -0.22), (0.6, 0, 0.0), (0.78, 0, 0.2), (0.86, 0, 0.32), (0.92, 0, 0.26), (0.92, 0, 0.08)], 0.028, IRON, 6); k.tube([(0.0, 0, 0.25), (0.4, 0, 0.3), (0.86, 0, 0.32)], 0.024, IRON, 6)
        lantern((0.92, 0, -0.44), 0.55); k.export("BracketLamp", KIT, light=[0.92, 0, -0.2])
    if k.want("Vents"):
        # (three ventilators and a pressure tank on a roof; their feet reach 1.2 m down, through a saw tooth)
        for y, h, r in ((-0.75, 1.7, 0.26), (0.0, 2.2, 0.3), (0.8, 1.5, 0.24)):
            lathe([(0, -1.2), (r * 1.35, -1.2), (r * 1.35, 0.12), (r, 0.18), (r, h), (0, h)], at=(0, y, 0), seg=12); lathe([(0, h + 0.12), (r * 1.7, h + 0.12), (r * 1.5, h + 0.24), (r * 0.4, h + 0.42), (0, h + 0.44)], at=(0, y, 0), mat=COPPER, seg=12); bars([((r * 0.8 * c, y + r * 0.8 * s, h - 0.1), (r * 0.8 * c, y + r * 0.8 * s, h + 0.18), 0.04, 0.04) for c, s in ((1, 0), (-1, 0), (0, 1), (0, -1))])
        drum((-0.95, -1.1, 0.72), (-0.95, 1.1, 0.72), 0.45, IRON, 14); bars([((-0.95, s * 0.6, -1.2), (-0.95, s * 0.6, 0.4), 0.7, 0.14) for s in (-1, 1)]); pipe([(-0.95, 0.3, 1.1), (-0.95, 0.3, 1.5), (0.0, 0.0, 1.5)], 0.08, COPPER, 6); k.export("Vents", KIT)
    if k.want("DoorHood"):
        # (an iron canopy on two brackets with a lit lamp under it)
        box((1.45, 1.76, 0.07), at=(0.50, 0, 0), mat=ROOF, rot=(0, math.radians(10), 0)); bars([((BACK, s * 0.82, 0.08), (1.18, s * 0.82, -0.14), 0.07, 0.09) for s in (-1, 1)] + [((BACK, s * 0.82, -0.62), (0.90, s * 0.82, -0.10), 0.06, 0.07) for s in (-1, 1)] + [((1.2, -0.88, -0.1), (1.2, 0.88, -0.1), 0.05, 0.16)])
        rod((0.6, 0, -0.32), (0.6, 0, 0.0), 0.02, IRON, 6); lathe([(0, -0.44), (0.08, -0.42), (0.1, -0.36), (0.05, -0.3), (0, -0.3)], at=(0.6, 0, 0), mat=AMBER, seg=10); lathe([(0, -0.31), (0.17, -0.31), (0.05, -0.2), (0, -0.2)], at=(0.6, 0, 0), mat=IRON, seg=12); k.export("DoorHood", KIT)
    if k.want("Hoist"):
        # (a jib over an upper bay: pulley, chain, hook)
        bars([((BACK, 0, 0.5), (2.1, 0, 0.5), 0.14, 0.2), ((BACK, 0, -0.7), (1.5, 0, 0.42), 0.09, 0.1), ((-0.02, 0, -0.75), (-0.02, 0, 0.75), 0.08, 0.2)]); rod((1.85, -0.09, 0.28), (1.85, 0.09, 0.28), 0.17, BRASS, 14); chain((1.85, 0, 0.12), (1.85, 0, -1.3), 0.045); hook((1.85, 0, -1.3), 0.32); k.export("Hoist", KIT)


# ------------------------------------------------------------------------------------------------ the moving pieces
def tip(at, scale=1.0, amp=62.0):
    """where the ladle's spout is once it is tipped by amp degrees (its lip at x 1.75, z 0.80 from the trunnions)"""
    a = math.radians(amp); x, z = 1.75 * scale, 0.80 * scale; return (at[0] + x * math.cos(a) + z * math.sin(a), at[1], at[2] - x * math.sin(a) + z * math.cos(a))


def movers():
    if k.want("Ladle"):
        lathe([(0, -1.55), (0.95, -1.55), (1.06, -1.42), (1.30, 0.70), (1.44, 0.70), (1.44, 0.95), (1.16, 0.95), (1.12, 0.45), (0, 0.45)], mat=IRON, seg=28); lathe([(0, 0.5), (1.14, 0.5), (1.14, 0.62), (0, 0.62)], mat=MOLTEN, seg=24)
        for z, r in ((-1.0, 1.12), (0.0, 1.235)): hoop(r, z, 0.1, 0.07, mat=COPPER, seg=28); rivet_ring(r + 0.07, z, 24, size=0.035)
        for s in (-1, 1): rod((0, s * 1.15, 0), (0, s * 1.95, 0), 0.17, BRASS, 12); rod((0, s * 1.15, 0), (0, s * 1.36, 0), 0.36, IRON, 14); box((0.72, 0.10, 0.42), at=(1.40, s * 0.30, 0.60), mat=IRON)
        box((0.72, 0.62, 0.12), at=(1.40, 0, 0.56), mat=IRON); box((0.70, 0.5, 0.06), at=(1.40, 0, 0.70), mat=MOLTEN)
        before = set(k.parts()); gear(0.78, 18, 0.16, IRON, 5)          # (the tipping gear on a trunnion)
        for o in set(k.parts()) - before: o.matrix_world = Matrix.Translation((0, 1.62, 0)) @ Matrix.Rotation(math.pi / 2, 4, "Z") @ o.matrix_world
        k.export("Ladle", KIT, spout=[1.75, 0, 0.80])
    for nm, L in STREAMS.items():
        if k.want(nm):
            # (from the spout's lip down to its trough: thick where it leaves, drawn thin, spread where it lands)
            n = 14; P = [(0, 0.12)] + [((0.24 - 0.11 * min(1, i / n * 2.2) + 0.025 * math.sin(i * 2.1)) * (1.0 + 9.0 * max(0, i / n - 0.9)), 0.10 - (L + 0.10) * i / n) for i in range(n + 1)] + [(0, -L)]
            lathe(list(reversed(P)), mat=MOLTEN, seg=10); k.export(nm, KIT, length=L)
    if k.want("GearL"): gear(2.1, 32, 0.34, IRON, 8, shaft=0.9); k.export("GearL", KIT, teeth=32, radius=2.1)
    if k.want("GearS"): gear(1.05, 16, 0.34, COPPER, 5, shaft=0.9, half=True); k.export("GearS", KIT, teeth=16, radius=1.05)
    if k.want("Flywheel"): flywheel(1.75, 0.34, crank=0.60, spokes=8); k.export("Flywheel", KIT, crank=0.60)
    if k.want("Yoke"):
        # (a slotted crosshead the flywheel's pin slides in: its rod runs to the cylinder at -X; mid stroke at the axle's x)
        bars([((s * 0.22, 0, -0.85), (s * 0.22, 0, 0.85), 0.16, 0.16) for s in (-1, 1)] + [((-0.30, 0, s * 0.82), (0.30, 0, s * 0.82), 0.16, 0.16) for s in (-1, 1)], BRASS); rod((-3.3, 0, 0), (-0.2, 0, 0), 0.09, BRASS, 10); rod((-0.48, 0, 0), (-0.24, 0, 0), 0.17, IRON, 10); k.export("Yoke", KIT, stroke=0.60)
    if k.want("PistonV"):
        # (a pump rod going up into a cylinder: crosshead, rod; mid stroke at the origin)
        rod((0, 0, -0.1), (0, 0, 2.6), 0.14, BRASS, 12); box((0.55, 0.95, 0.42), at=(0, 0, -0.42), mat=IRON, bevel=0.04); rod((0.0, 0, -1.5), (0, 0, -0.35), 0.11, BRASS, 10); rod((0, 0, -1.8), (0, 0, -1.4), 0.24, IRON, 12); rivets([((0.28, y, -0.21), (1, 0, 0)) for y in (-0.3, 0, 0.3)], 0.05, BRASS); k.export("PistonV", KIT, stroke=0.55)
    if k.want("Hammer"):
        # (a steam hammer's rod and head: the face at mid stroke 1.45 m under the origin)
        rod((0, 0, 0.2), (0, 0, 5.6), 0.24, BRASS, 14); box((1.7, 1.7, 1.3), at=(0, 0, -1.05), mat=IRON, bevel=0.10); box((1.35, 1.35, 0.45), at=(0, 0, -1.45), mat=IRON, bevel=0.06); lathe([(0, 0.2), (0.62, 0.2), (0.5, 0.5), (0.3, 0.62), (0, 0.62)], mat=COPPER, seg=14)
        box((0.5, 2.15, 0.7), at=(0, 0, -0.75), mat=IRON, bevel=0.03); rivets([((0.86, y, z), (1, 0, 0)) for y in (-0.6, 0, 0.6) for z in (-0.85, 0.0)], 0.07); k.export("Hammer", KIT, stroke=1.1)
    if k.want("CraneJib"):
        # (turns about its post: jib to +X, counterweight, chain and the glowing crucible on its hook)
        J = 6.4; lathe([(0, -0.3), (0.95, -0.3), (0.95, 0.0), (0.7, 0.1), (0.7, 0.5), (0, 0.5)], mat=IRON, seg=18); truss((-3.4, 0, 0.5), (J + 0.7, 0, 0.5), 1.0, 1.1, 9, 0.08); box((1.7, 1.5, 1.5), at=(-3.0, 0, -0.1), mat=IRON, bevel=0.05); rivets([((-3.0 + x, s * 0.75, z), (0, s, 0)) for s in (-1, 1) for x in (-0.6, 0, 0.6) for z in (0.1, 1.2)], 0.05)
        bars([((0, s * 0.45, 1.6), (0, 0, 3.5), 0.12, 0.12) for s in (-1, 1)] + [((0, 0, 3.4), (J, 0, 1.65), 0.05, 0.05), ((0, 0, 3.4), (-3.2, 0, 1.5), 0.05, 0.05)]); box((1.3, 1.2, 1.5), at=(0.95, -1.05, 0.1), mat=IRON); pane(0.8, 0.9, (1.615, -1.05, 0.45), square=True); box((1.5, 1.4, 0.1), at=(0.95, -1.05, 1.6), mat=ROOF)
        rod((-1.6, -0.45, 1.95), (-1.6, 0.45, 1.95), 0.42, BRASS, 16); rod((J, -0.5, 0.42), (J, 0.5, 0.42), 0.12, IRON, 8); rod((J, -0.2, 0.42), (J, 0.2, 0.42), 0.3, BRASS, 14); chain((J, 0, 0.2), (J, 0, -4.2), 0.07)
        hook((J, 0, -4.2), 0.7); bars([((J, 0, -4.98), (J, s * 0.52, -5.35), 0.07, 0.07) for s in (-1, 1)]); lathe([(0, -6.5), (0.30, -6.5), (0.52, -6.1), (0.56, -5.5), (0.64, -5.45), (0.64, -5.3), (0.48, -5.3), (0.46, -5.5), (0, -5.5)], at=(J, 0, 0), mat=IRON, seg=16)
        lathe([(0, -5.46), (0.47, -5.46), (0.47, -5.38), (0, -5.38)], at=(J, 0, 0), mat=MOLTEN, seg=14)
        for z, r in ((-6.0, 0.525), (-5.75, 0.545)): hoop(r, z, 0.07, 0.02, (J, 0), GLOW, 16, 0.05)
        k.export("CraneJib", KIT)


# ------------------------------------------------------------------------------------------------ the giant forges
# (metres, Blender's axes: the front +X. (piece, place, motion, axis in Unreal's frame, speed, amp, scale); a ladle's stream hangs from its tipped spout
# and lands in its trough)
POUR = 2.4          # (turns a minute: a pour every 25 s; the ladle's and its stream's must be the same)
A_L, B_L, C_L, S_L = (5.0, 0.0, 5.0), (7.6, 0.0, 4.6), (4.6, -5.6, 4.9), (4.0, 0.0, 4.1)
STREAMS = {"StreamA": round(tip(A_L)[2] - 1.0, 2), "StreamB": round(tip(B_L)[2] - 1.0, 2), "StreamC": round(tip(C_L)[2] - 1.0, 2), "StreamS": round(tip(S_L, 0.8)[2] - 0.8, 2)}
FORGES = {
    "GiantA": [("Ladle", A_L, "pour", (0, 1, 0), POUR, 62, 1), ("StreamA", tip(A_L), "stream", (0, 0, 1), POUR, 0, 1), ("GearL", (3.35, -6.5, 12.6), "spin", (1, 0, 0), 24, 0, 1), ("GearS", (3.35, -6.5, 9.42), "spin", (1, 0, 0), -48, 0, 1),
               ("PistonV", (3.3, 5.95, 10.6), "slide", (0, 0, 1), 14, 55, 1), ("PistonV", (3.3, 7.25, 10.6), "slide", (0, 0, 1), -14, 55, 1)],
    "GiantB": [("Ladle", B_L, "pour", (0, 1, 0), POUR, 62, 1), ("StreamB", tip(B_L), "stream", (0, 0, 1), POUR, 0, 1), ("Flywheel", (8.0, 7.35, 2.6), "spin", (0, 1, 0), 72, 0, 1), ("Yoke", (8.0, 6.72, 2.6), "slide", (1, 0, 0), 12, 60, 1),
               ("GearL", (6.35, -6.2, 6.4), "spin", (1, 0, 0), 24, 0, 1), ("GearS", (6.35, -6.2, 3.22), "spin", (1, 0, 0), -48, 0, 1)],
    "GiantC": [("Ladle", C_L, "pour", (0, 1, 0), POUR, 62, 1), ("StreamC", tip(C_L), "stream", (0, 0, 1), POUR, 0, 1), ("Hammer", (4.6, 0.6, 4.75), "slide", (0, 0, 1), 16, 110, 1), ("Flywheel", (5.0, 7.5, 2.6), "spin", (0, 1, 0), 72, 0, 1),
               ("Yoke", (5.0, 6.87, 2.6), "slide", (1, 0, 0), 12, 60, 1), ("GearL", (-1.3, 5.6, 9.2), "spin", (1, 0, 0), 24, 0, 1), ("GearS", (-1.3, 5.6, 12.38), "spin", (1, 0, 0), -48, 0, 1)],
    "GiantS": [("Ladle", S_L, "pour", (0, 1, 0), POUR, 62, 0.8), ("StreamS", tip(S_L, 0.8), "stream", (0, 0, 1), POUR, 0, 1), ("GearL", (3.0, -3.9, 9.0), "spin", (1, 0, 0), 24, 0, 0.8), ("PistonV", (2.7, 4.15, 8.6), "slide", (0, 0, 1), 14, 55, 1)],
}


def floor(dx, dy):
    """the forge's floor: a brick plinth 60 cm into the ground, an iron kerb"""
    box((dx - 0.2, dy - 0.2, 0.85), at=(0, 0, -0.6), mat=BRICK)
    for s in (-1, 1): box((dx, 0.22, 0.16), at=(0, s * (dy / 2 - 0.11), 0.16), mat=IRON); box((0.22, dy - 0.44, 0.16), at=(s * (dx / 2 - 0.11), 0, 0.16), mat=IRON)


def drips(r0, r1, z0, z1, n, at=(0, 0), seed=1):
    """runs of molten metal down a cupola's side"""
    import random; R = random.Random(seed)
    for i in range(n):
        a = TAU * (i + R.uniform(-0.25, 0.25)) / n; f = R.uniform(0.3, 1.0); c, s = math.cos(a), math.sin(a); P = lambda r, z: (at[0] + r * c, at[1] + r * s, z); w = R.uniform(0.1, 0.24)
        k.tube([P(r1 - 0.5, z1 + 0.03), P(r1 + 0.04, z1 + 0.02), P(r1 + 0.06, z1 - 0.35)] + [P(r1 + (r0 - r1) * q * f - 0.02, z1 + (z0 - z1) * q * f) for q in (0.35, 0.7, 1.0)], w, MOLTEN, 6)


def pump(at, rest):
    """a cylinder over a vertical piston rod (its rod's place `at`, its rest height), with guide rails"""
    x, y = at; z0, z1 = rest - 2.75, rest + 1.7; lathe([(0, z1), (0.38, z1), (0.38, z1 + 0.15), (0.32, z1 + 0.2), (0.32, z1 + 2.2), (0.40, z1 + 2.25), (0.40, z1 + 2.42), (0.14, z1 + 2.55), (0, z1 + 2.55)], at=(x, y, 0), mat=COPPER, seg=16); rod((x, y, z1 - 0.18), (x, y, z1 + 0.02), 0.24, BRASS, 12)
    bars([((x - 0.02, y + s * 0.5, z0), (x - 0.02, y + s * 0.5, z1 + 0.1), 0.16, 0.1) for s in (-1, 1)] + [((x, y - 0.5, z1 + 0.08), (x, y + 0.5, z1 + 0.08), 0.5, 0.12), ((x, y - 0.5, z0), (x, y + 0.5, z0), 0.5, 0.14)])


def engine(at):
    """a lying steam engine for a flywheel at `at` = (axle x, wheel y, axle z), its cylinder toward -X; bearings, bed"""
    x, y, z = at; yy = y - 0.63          # (the yoke's plane, inside the wheel)
    box((6.6, 1.5, 1.15), at=(x - 1.6, yy - 0.12, -0.6), mat=BRICK); box((6.7, 1.6, 0.14), at=(x - 1.6, yy - 0.12, 0.52), mat=IRON); drum((x - 5.0, yy, z), (x - 2.55, yy, z), 0.55, COPPER, 18, 3); rod((x - 2.6, yy, z), (x - 2.38, yy, z), 0.24, BRASS, 12)
    bars([((x + d, yy, 0.6), (x + d, yy, z - 0.35), 0.3, 0.7) for d in (-4.6, -3.0)] + [((x - 2.4, yy, z + s * 0.98), (x + 1.45, yy, z + s * 0.98), 0.12, 0.1) for s in (-1, 1)] + [((x + 1.45, yy, 0.6), (x + 1.45, yy, z + 1.05), 0.2, 0.2), ((x - 2.42, yy, 0.6), (x - 2.42, yy, z + 1.05), 0.12, 0.2)])
    pipe([(x - 3.8, yy, z + 0.45), (x - 3.8, yy, z + 1.5), (x - 4.6, yy, z + 1.5), (x - 4.6, yy, z + 0.45)], 0.14, IRON); gauge((x - 2.34, yy, z + 1.2), 0.2)
    # (the wheel's axle on a pedestal beyond it)
    bars([((x + d, y + 0.72, 0.2), (x, y + 0.72, z), 0.2, 0.22) for d in (-0.75, 0.75)]); rod((x, y - 0.1, z), (x, y + 0.9, z), 0.12, IRON, 10); rod((x, y + 0.56, z), (x, y + 0.88, z), 0.28, BRASS, 12)


def gearbox(at, h2, back, z1):
    """an iron frame behind a large gear (at) and its pinion h2 lower: bearings on a plate, `back` m deep to what holds it"""
    x, y, z = at; Q = (z, z - h2); bars([((x - 0.75, y + s * 0.55, z1), (x - 0.75, y + s * 0.55, z + 0.6), 0.2, 0.26) for s in (-1, 1)] + [((x - 0.75, y - 0.66, q), (x - 0.75, y + 0.66, q), 0.22, 0.3) for q in (*Q, z1 + 0.1)] + [((x - 0.75 - back, y, q), (x - 0.7, y, q), 0.4, 0.34) for q in Q])
    for q in Q: rod((x - 0.9, y, q), (x - 0.42, y, q), 0.32, BRASS, 14)


def giants():
    if k.want("GiantA"):
        # ---- the colossus (ashen2): a pot-bellied boiler on four legs over a hearth, 21 x 18 m, 27 m high
        floor(20.8, 17.8); top = 10.2; c = (-1.2, 0); at = (-1.2, 0, 0)
        for sx in (-1, 1):
            for sy in (-1, 1):
                fx, fy, tx, ty = sx * 5.7 - 1.2, sy * 5.9, sx * 3.1 - 1.2, sy * 3.2; mx, my, mz = fx - sx * 0.3, fy - sy * 0.3, 6.3; box((2.5, 2.5, 2.3), at=(fx, fy, 0.2), mat=BRICK, bevel=0.06); box((2.7, 2.7, 0.3), at=(fx, fy, 2.4), mat=IRON, bevel=0.05)
                bars([((fx, fy, 2.5), (mx, my, mz), 1.35, 1.35), ((mx, my, mz), (tx, ty, top + 0.6), 1.6, 1.6)]); turned([(0, -1.05), (0.95, -1.05), (0.95, 1.05), (0.6, 1.1), (0.6, 1.25), (0, 1.25)], (mx, my, mz), (0, 1, 0), IRON, 18); turned([(0, -1.12), (0.5, -1.12), (0.5, 1.33), (0, 1.33)], (mx, my, mz), (0, 1, 0), BRASS, 12)
                rod((fx + sx * 0.95, fy, 2.6), (mx + sx * 0.8, my, mz + 0.4), 0.26, COPPER, 10); rod((mx + sx * 0.8, my, mz + 0.4), (tx + sx * 0.9, ty, top), 0.14, BRASS, 8)
        lathe([(0, 7.0), (1.0, 7.0), (1.25, 7.5), (1.7, 7.6), (1.8, 8.1), (2.5, 8.2), (2.6, 8.7), (3.5, 8.9), (3.6, 9.4), (4.4, 9.7), (5.2, 10.5), (5.35, 11.6), (5.35, 12.4), (5.6, 12.4), (5.6, 13.0), (5.35, 13.0), (5.15, 18.7), (5.45, 18.7), (5.45, 19.2), (4.9, 19.3), (4.2, 20.2), (3.0, 20.9), (2.2, 21.1), (0, 21.1)], at=at, seg=48)
        # (the glow between the belly's plates, as in the picture)
        for r, z in ((1.75, 7.86), (2.55, 8.46), (3.55, 9.16)): hoop(r, z, 0.08, 0.05, c, GLOW, 40)
        lathe([(0, 6.93), (0.85, 6.93), (0.85, 7.05), (0, 7.05)], at=at, mat=MOLTEN, seg=20)
        for z, r in ((10.9, 5.26), (15.6, 5.26), (17.4, 5.2)): hoop(r, z, 0.18, 0.09, c, COPPER, 48); rivet_ring(r + 0.09, z, 44, c, 0.07)
        for i in range(1, 12): a = TAU * i / 12; window(0.85, 1.35, (c[0] + 5.36 * math.cos(a), 5.36 * math.sin(a), 13.35), a, 0.1, 0.2, COPPER)
        window(1.7, 2.4, (c[0] + 5.37, 0, 13.05), 0, 0.2, 0.34, IRON); bars([((c[0] + 5.5, y, 13.05), (c[0] + 5.5, y, 15.3), 0.05, 0.05) for y in (-0.5, 0, 0.5)])          # (the great furnace door)
        gallery(5.3, 6.7, 12.95, c, 36, brackets=16); gallery(5.0, 6.0, 19.2, c, 32, math.radians(-120), math.radians(120), 10)
        # (the head: stack, side drums, pipes over the shoulder)
        lathe([(0, 21.0), (2.0, 21.0), (2.0, 21.7), (1.6, 21.9), (0, 21.9)], at=at, mat=COPPER, seg=28); stack(c, 21.6, 27.0, 1.45, seg=28, bands=3, taper=0.9); rivet_ring(2.0, 21.35, 24, c, 0.06)
        drum((1.6, 2.0, 21.0), (1.6, 6.6, 21.0), 1.05, IRON, 20, 3); bars([((1.6, y, 18.9), (1.6, y, 20.2), 0.9, 0.3) for y in (2.9, 5.0)]); gauge((2.62, 4.3, 21.0), 0.42)
        for y, z in ((-2.6, 23.5), (-3.7, 22.8)): stack((0.2, y), 19.4, z, 0.36, seg=12, bands=1, glow=False)
        for a, r, m in ((0.35, 0.26, COPPER), (0.55, 0.2, IRON), (-0.35, 0.26, COPPER), (-0.55, 0.18, IRON), (2.6, 0.3, IRON), (3.5, 0.3, COPPER), (1.75, 0.2, IRON), (4.5, 0.24, IRON)):
            P = lambda r_, z_: (c[0] + r_ * math.cos(a), r_ * math.sin(a), z_); pipe([P(4.4, 19.6), P(7.0, 19.6), P(7.0, 11.4), P(3.2, 9.0)], r, m, 8)
        # (two standing towers at its sides: they carry the gears and the pumps)
        for s in (-1, 1): tower((0.9, s * 6.6), 0.2, 16.8, 1.35, bands=5); pipe([(0.9, s * 6.6, 17.6), (0.9, s * 6.6, 18.9), (0.0, s * 4.4, 18.9)], 0.34, COPPER, 10); pipe([(0.0, s * 7.7, 1.2), (-1.8, s * 7.7, 1.2), (-1.8, s * 7.7, 9.6), (-1.8, s * 3.9, 9.6)], 0.28, IRON, 8)
        gearbox((3.35, -6.5, 12.6), 3.18, 1.2, 8.3); pump((3.3, 5.95), 10.6); pump((3.3, 7.25), 10.6); bars([((1.9, 6.6, z), (3.2, 6.6, z), 2.2, 0.24) for z in (7.9, 12.35, 14.7)])
        # (the hearth under it: a brick cupola, the metal falling into it, runs down its side; the ladle, its frames, its channel)
        lathe([(0, -0.5), (3.1, -0.5), (3.1, 0.5), (2.9, 0.7), (2.15, 4.3), (2.35, 4.3), (2.35, 4.75), (1.85, 4.75), (1.8, 4.4), (0, 4.4)], at=at, mat=BRICK, seg=28); hoop(2.83, 1.1, 0.12, 0.06, c, IRON, 28); hoop(2.53, 2.6, 0.12, 0.08, c, IRON, 28); hoop(2.35, 4.52, 0.27, 0.05, c, IRON, 28, 0.02); lathe([(0, 4.45), (1.84, 4.45), (1.84, 4.62), (0, 4.62)], at=at, mat=MOLTEN, seg=20)
        lathe([(0, 4.5), (0.6, 4.55), (0.3, 4.9), (0.26, 5.8), (0.34, 6.6), (0.55, 7.0), (0, 7.0)], at=at, mat=MOLTEN, seg=12); drips(2.95, 2.4, 0.6, 4.78, 7, c, 3)
        for a in (0.9, -0.9, 2.2, -2.2): window(0.9, 1.1, (c[0] + 2.84 * math.cos(a), 2.84 * math.sin(a), 1.2), a, 0.1, 0.5, IRON)
        ladle_stand(A_L, 0.25, 1.95); t = tip(A_L); trough((t[0] + 0.3, 0, 0.0), 3.4, 1.1, "X", 1.18); trough((9.2, 0, 0.0), 9.0, 0.9, "Y", 1.0); box((0.9, 0.7, 0.12), at=(8.6, 0, 0.98), mat=MOLTEN)
        for y in (-3.6, 3.6): box((1.5, 1.6, 0.55), at=(7.2, y, 0.2), mat=IRON, bevel=0.05); box((1.15, 1.2, 0.08), at=(7.2, y, 0.72), mat=MOLTEN)          # (ingot moulds)
        # (a service crane's arm on the gallery)
        truss((3.6, 3.6, 13.0), (8.6, 5.6, 14.6), 0.5, 0.6, 6, 0.06); chain((8.5, 5.55, 14.6), (8.5, 5.55, 9.2), 0.05); hook((8.5, 5.55, 9.2), 0.5); bars([((3.6, 3.6, 12.9), (3.4, 3.4, 16.4), 0.12, 0.12), ((3.4, 3.4, 16.3), (8.3, 5.5, 15.0), 0.05, 0.05)])
        # (what stands about it: a boiler on its left shoulder, more stacks, a row of small windows, a gantry over the gears, boilers behind, cabins)
        for i in range(10): a = TAU * (i + 0.5) / 10; window(0.5, 0.95, (c[0] + 5.24 * math.cos(a), 5.24 * math.sin(a), 16.15), a, 0.07, 0.16, IRON)
        drum((-5.4, -5.9, 20.3), (0.6, -5.9, 20.3), 1.25, IRON, 22, 4); bars([((x, -6.0, 19.2), (x, -4.3, 17.6), 0.5, 0.5) for x in (-3.6, -0.6)] + [((x, -6.6, 19.15), (x, -4.4, 19.15), 0.5, 0.3) for x in (-3.6, -0.6)]); handwheel(0.85, (1.5, -5.9, 20.3)); pipe([(-1.6, -5.9, 21.4), (-1.6, -5.9, 22.6), (-1.6, -2.6, 22.6), (-1.6, -2.6, 20.6)], 0.3, COPPER, 10); stack((-4.4, -5.9), 21.3, 24.2, 0.34, seg=12, bands=1, glow=False)
        for x, y, h, q in ((-4.6, 3.0, 25.2, 0.55), (-5.2, 1.4, 23.6, 0.42), (-4.7, -2.4, 24.4, 0.5), (-2.4, 3.9, 23.0, 0.34)): stack((x, y), 18.9, h, q, seg=14, bands=2, glow=False)
        for s in (-1, 1): tower((-8.6, s * 7.0), 0.2, 9.5, 1.15, bands=3, seg=18); pipe([(-8.6, s * 7.0, 10.3), (-8.6, s * 7.0, 12.0), (-8.6, s * 2.6, 12.0), (-5.6, s * 2.0, 12.0)], 0.26, COPPER)
        stack((-9.0, 0.0), 0.2, 21.0, 0.95, seg=20, bands=5, taper=0.75); box((2.4, 2.6, 3.0), at=(-9.0, 0, 0.1), mat=BRICK, bevel=0.05); pipe([(-8.6, 0, 15.6), (-5.6, 0, 15.6)], 0.5, IRON, 12)
        mast(0.75, 0.5, 0.2, 15.6, 8, 0.16, 0.07, (9.0, -7.7)); truss((9.7, -7.7, 15.6), (0.4, -7.7, 15.6), 1.0, 1.0, 9, 0.08, deck=True); chain((6.6, -7.7, 15.6), (6.6, -7.7, 9.6), 0.055); hook((6.6, -7.7, 9.6), 0.55); lantern((9.0, -7.7, 16.7), 0.9); bars([((9.0, -8.2, 16.64), (9.0, -7.2, 16.64), 0.12, 0.12), ((6.6, -8.2, 15.62), (6.6, -7.2, 15.62), 0.12, 0.12)])
        balcony((5.3, 6.4, 17.2), 2.6, 3.2, 2.2); bars([((1.4, y, 17.0), (4.2, y, 17.0), 0.3, 0.24) for y in (5.4, 7.4)]); cabin((3.4, 6.5, 17.2), 1.7, 2.3); balcony((5.6, -1.6, 17.0), 2.4, 2.6, 3.9); cabin((4.9, 2.2, 12.95), 1.3, 1.6, 2.1)
        ladder((4.45, -2.9, 13.0), (4.1, -2.9, 19.2)); ladder((2.6, -5.9, 0.3), (2.6, -5.9, 8.0)); lantern((4.8, 4.2, 14.0), 0.7); lantern((4.9, -4.0, 14.0), 0.7)
        k.export("GiantA", KIT)
    if k.want("GiantB"):
        # ---- the boiler house (ashen1): a great riveted dome over a ring of lit windows, a furnace mouth, two stacks: 21 x 18 m, 26 m high
        floor(20.8, 17.8); c = (-2.0, 0); at = (-2.0, 0, 0); R = 7.0
        lathe([(0, 0), (R + 0.3, 0), (R + 0.3, 0.9), (R, 1.0), (R, 6.0), (R + 1.25, 8.0), (R + 1.4, 8.1), (R + 1.4, 8.5), (R + 0.2, 8.5), (R + 0.2, 10.9), (R + 0.55, 11.0), (R + 0.55, 11.4), (0, 11.4)], at=at, mat=IRON, seg=56); lathe([(R - 0.1, 1.2), (R + 0.03, 1.2), (R + 0.03, 5.7), (R - 0.1, 5.7), (R - 0.1, 1.2)], at=at, mat=BRICK, seg=56)
        for i in range(24):
            a = TAU * (i + 0.5) / 24; ca, sa = math.cos(a), math.sin(a); P = lambda r, z: (c[0] + r * ca, r * sa, z)
            if ca < 0.88: bars([(P(R + 0.1, 0.3), P(R + 0.1, 6.0), 0.34, 0.34)])
            bars([(P(R + 0.05, 5.4), P(R + 1.3, 7.9), 0.3, 0.34)]); b = TAU * i / 24; window(1.2, 1.75, (c[0] + (R + 0.21) * math.cos(b), (R + 0.21) * math.sin(b), 8.85), b, 0.1, 0.18, COPPER)
        railing([(c[0] + (R + 1.33) * math.cos(a), (R + 1.33) * math.sin(a), 8.5) for a in [TAU * i / 40 for i in range(41)]]); rivet_ring(R + 1.4, 8.3, 60, c, 0.07); rivet_ring(R + 0.55, 11.2, 56, c, 0.07); hoop(R + 0.72, 7.1, 0.07, 0.04, c, GLOW, 48, 0.2); cap(R + 0.2, 11.35, 5.9, c, IRON, 56, 24)
        for f in (0.3, 0.62): q = (R + 0.2) * math.cos(math.pi / 2 * f); z = 11.35 + 5.9 * math.sin(math.pi / 2 * f); lathe([(q - 0.1, z - 0.12), (q + 0.12, z - 0.12), (q + 0.07, z + 0.16), (q - 0.15, z + 0.16), (q - 0.1, z - 0.12)], at=at, mat=COPPER, seg=56)
        z = 16.7; lathe([(0, z), (2.3, z), (2.3, z + 0.5), (1.9, z + 0.6), (1.9, z + 2.3), (2.3, z + 2.4), (2.35, z + 2.7), (0, z + 2.7)], at=at, seg=24)
        for i in range(10): a = TAU * i / 10; window(0.7, 1.3, (c[0] + 1.9 * math.cos(a), 1.9 * math.sin(a), z + 0.75), a, 0.07, 0.12, COPPER)
        gallery(2.2, 3.1, z + 0.5, c, 24, brackets=10); cap(2.1, z + 2.65, 1.5, c, COPPER, 24, 10); lathe([(0, z + 4.0), (0.7, z + 4.0), (0.6, z + 4.9), (0.85, z + 5.0), (0.8, z + 5.2), (0.2, z + 6.2), (0, z + 6.2)], at=at, seg=14)
        for i in range(5): a = TAU * i / 5 + 0.3; pane(0.3, 0.55, (c[0] + 0.66 * math.cos(a), 0.66 * math.sin(a), z + 4.25), a)
        # (the stacks at its back corners, their pipes into the dome)
        for s, h in ((-1, 26.0), (1, 22.5)): tower((-8.2, s * 6.6), 0.0, 12.0, 1.5, bands=4, dome=False); stack((-8.2, s * 6.6), 12.1, h, 1.15, seg=22, bands=4); gallery(1.4, 2.2, 12.25, (-8.2, s * 6.6), 16, brackets=8); pipe([(-7.3, s * 6.1, 14.4), (-4.6, s * 4.6, 14.4), (-4.6, s * 4.6, 12.6)], 0.36, COPPER, 10)
        for a, r, m in ((0.62, 0.24, COPPER), (1.15, 0.18, IRON), (-0.52, 0.24, COPPER), (-1.15, 0.18, IRON), (1.6, 0.14, IRON), (-1.6, 0.14, COPPER)):
            P = lambda r_, z_: (c[0] + r_ * math.cos(a), r_ * math.sin(a), z_); pipe([P(R - 0.1, 1.6), P(R + 1.75, 1.6), P(R + 1.75, 12.6), P(R - 0.7, 12.6)], r, m, 8)
        # (the furnace mouth: an iron arch before a glowing hearth, grates)
        x0 = c[0] + R + 0.45; A = arch(5.0, 5.6, 3.1, n=8, pointed=False, z=0.2); o = box((1.9, 6.6, 6.7), at=(x0 + 0.65, 0, 0), mat=BRICK); cut(o, prism(A, 1.7, at=(x0 + 0.95, 0, 0), mat=BRICK)); ring(A, 0.4, 0.5, at=(x0 + 1.6, 0, 0), mat=IRON)
        rivets([((x0 + 1.85, y * 1.08, 0.2 + (z_ - 0.2) * 1.035), (1, 0, 0)) for y, z_ in A[1:-1]], 0.09); box((2.1, 6.9, 0.35), at=(x0 + 0.65, 0, 6.6), mat=IRON, bevel=0.04)
        prism(arch(4.95, 5.5, 3.1, n=8, pointed=False, z=0.22), 0.05, at=(x0 + 0.14, 0, 0), mat=MOLTEN); bars([((x0 + 0.6, y, 0.2), (x0 + 0.6, y, 5.6 - abs(y) * 0.45), 0.13, 0.13) for y in (-2.0, -1.3, -0.6, 0.6, 1.3, 2.0)] + [((x0 + 0.6, -2.52, zz), (x0 + 0.6, 2.52, zz), 0.13, 0.13) for zz in (1.4, 2.8)])
        ladle_stand(B_L, 0.25, 1.95); t = tip(B_L); trough((t[0] + 0.15, 0, 0.0), 8.6, 0.95, "Y", 1.18); engine((8.0, 7.35, 2.6))
        gearbox((6.35, -6.2, 6.4), 3.18, 1.4, 0.2); box((1.6, 2.6, 7.4), at=(4.2, -6.2, 0), mat=BRICK, bevel=0.05); box((1.8, 2.8, 0.25), at=(4.2, -6.2, 7.35), mat=IRON, bevel=0.03); cupola((4.2, -6.6), 7.5, 17.0, 0.95)
        # (what stands about it: vents on the dome, boilers at its flanks, small domes, lanterns on the gallery, a lift's mast, ladders)
        for a, h in ((0.5, 18.9), (-0.62, 18.2), (1.35, 18.0), (-1.45, 18.6), (2.4, 18.8), (-2.3, 17.9)): stack((c[0] + 4.7 * math.cos(a), 4.7 * math.sin(a)), 15.2, h, 0.34, seg=12, bands=1, glow=False)
        for s in (-1, 1): tower((1.7, s * 7.95), 0.2, 12.6, 0.85, bands=4, seg=18); pipe([(1.7, s * 7.95, 13.2), (1.7, s * 7.95, 14.6), (0.6, s * 4.2, 14.6), (0.4, s * 3.8, 13.6)], 0.24, COPPER)
        for a in (0.42, -0.42, 0.95, -0.95, 1.5, -1.5): lantern((c[0] + (R + 1.33) * math.cos(a), (R + 1.33) * math.sin(a), 9.55), 0.6)
        for y in (-2.4, 2.4): cap(0.75, 6.94, 0.6, (x0 + 0.6, y), COPPER, 16, 0, 0.7)
        stack((-9.4, 0.0), 0.2, 19.0, 0.85, seg=18, bands=5, taper=0.75); drum((-9.3, -4.6, 1.6), (-9.3, -1.2, 1.6), 1.05, COPPER, 18, 3); box((1.4, 3.0, 0.8), at=(-9.3, -2.9, 0.0), mat=BRICK); mast(0.7, 0.55, 0.2, 13.4, 7, 0.15, 0.07, (4.6, 4.9)); balcony((5.2, 4.9, 13.4), 2.2, 2.0, 4.2); cabin((4.6, 4.9, 13.4), 0.9, 1.2, 2.0)
        k.export("GiantB", KIT)
    if k.want("GiantC"):
        # ---- the hammer works: three blast furnaces in a row, a gantry and an ore lift, a steam hammer before them: 21 x 18 m, 28 m high
        floor(20.8, 17.8); x = -5.2
        for y, h, r in ((-5.9, 17.0, 2.35), (0.0, 20.5, 2.55), (5.9, 15.0, 2.35)):
            f = (x, y); lathe([(0, 0), (r + 0.55, 0), (r + 0.55, 1.1), (r + 0.25, 1.4), (r + 0.25, 4.6), (r + 0.6, 6.4), (r + 0.6, 7.2), (r * 0.72, h - 2.0), (r * 0.72, h - 0.8), (r * 0.95, h - 0.6), (r * 0.95, h), (0, h)], at=(x, y, 0), mat=IRON, seg=32)
            for z in (4.4, 7.0, 10.0, h - 3.6): q = r + 0.25 if z < 5 else r + 0.6 - max(0, z - 7.2) / (h - 9.2) * (r * 0.28 + 0.6); hoop(q, z, 0.16, 0.1, f, COPPER if z in (7.0, 10.0) else IRON, 32, 0.2); rivet_ring(q + 0.1, z, 30, f, 0.065)
            hoop(r + 0.48, 5.6, 0.12, 0.08, f, GLOW, 28, 0.2)
            for a in ((-0.7, 0.0, 0.7) if y else (-0.75, 0.75)): window(0.95, 1.7, (x + (r + 0.26) * math.cos(a), y + (r + 0.26) * math.sin(a), 1.9), a, 0.12, 0.24, IRON)
            # (the bustle pipe round its waist and its down-pipes)
            k.tube([(x + (r + 0.95) * math.cos(a), y + (r + 0.95) * math.sin(a), 8.0) for a in [math.radians(-55 + 110 * i / 12) for i in range(13)]], 0.28, COPPER, 8)
            for a in (-0.88, -0.36, 0.36, 0.88): P = lambda r_, z_: (x + r_ * math.cos(a), y + r_ * math.sin(a), z_); pipe([P(r + 0.95, 7.9), P(r + 0.95, 5.0), P(r + 0.1, 4.2)], 0.13, IRON, 6)
            gallery(r * 0.72, r * 0.72 + 1.0, h - 1.6, f, 20, brackets=8); lathe([(0, h), (r * 0.6, h), (r * 0.9, h + 0.9), (r * 0.9, h + 1.1), (r * 0.7, h + 1.1), (r * 0.5, h + 0.4), (0, h + 0.4)], at=(x, y, 0), mat=COPPER, seg=24); lathe([(0, h + 0.5), (r * 0.56, h + 0.5), (r * 0.56, h + 0.62), (0, h + 0.62)], at=(x, y, 0), mat=GLOW, seg=16)
        stack((-8.6, 3.0), 0.0, 28.0, 1.25, seg=24, bands=6, taper=0.7); stack((-8.8, -3.0), 0.0, 24.0, 1.05, seg=20, bands=5, taper=0.7); box((2.9, 2.9, 3.0), at=(-8.6, 3.0, -0.5), mat=BRICK, bevel=0.05); box((2.6, 2.6, 3.0), at=(-8.8, -3.0, -0.5), mat=BRICK, bevel=0.05)
        for s, z in ((-1, 14.2), (1, 12.4)): pipe([(x - 0.4, s * 4.6, z), (x - 1.6, s * 3.0, z), (-8.4, s * 3.0, z)], 0.42, IRON, 10)
        truss((x + 2.0, -8.0, 12.2), (x + 2.0, 8.0, 12.2), 1.5, 1.5, 12, 0.1, deck=True); bars([((x + 2.0, y, 7.0), (x + 2.0, y, 12.3), 0.24, 0.24) for y in (-2.9, 2.9)] + [((x + 0.9, y, 7.0), (x + 2.0, y, 7.0), 0.24, 0.24) for y in (-2.9, 2.9)])
        # (the ore lift: a sloping lattice from the ground up to the furnace's throat, its skip)
        truss((8.6, -8.0, 0.3), (-3.0, -8.0, 17.6), 1.1, 0.9, 20, 0.07); bars([((8.6 - 11.6 * f, -8.0 + s * 0.4, 0.3 + 17.3 * f), (8.6 - 11.6 * f, -8.0 + s * 0.4, 0.0), 0.16, 0.16) for f in (0.3, 0.55) for s in (-1, 1)] + [((-3.0, -8.0 + s * 0.4, 17.6), (-3.0, -8.0 + s * 0.4, 0.2), 0.2, 0.2) for s in (-1, 1)]); box((1.3, 0.9, 0.9), at=(3.4, -8.0, 9.3), mat=COPPER, rot=(0, math.radians(56), 0), bevel=0.05)
        box((2.4, 1.7, 0.16), at=(-3.6, -7.4, 17.5), mat=ROOF); railing([(-2.5, -8.2, 17.66), (-2.5, -6.6, 17.66), (-4.7, -6.6, 17.66)])
        # (the steam hammer: a riveted arch over an anvil with a glowing billet)
        hx, hy = 4.6, 0.6
        for s in (-1, 1): bars([((hx, hy + s * 2.9, 0.2), (hx, hy + s * 1.75, 5.6), 1.3, 0.9), ((hx, hy + s * 1.75, 5.4), (hx, hy + s * 1.30, 9.2), 1.2, 0.7), ((hx, hy + s * 1.12, 1.9), (hx, hy + s * 1.12, 8.8), 0.5, 0.16)]); box((2.2, 1.7, 0.7), at=(hx, hy + s * 2.9, 0.0), mat=BRICK, bevel=0.04); rivets([((hx + 0.65, hy + s * (2.9 - 1.15 * f), 0.4 + 5.2 * f), (1, 0, 0)) for f in [i / 9 for i in range(1, 9)]], 0.08)
        box((1.5, 3.6, 0.8), at=(hx, hy, 8.7), mat=IRON, bevel=0.06); lathe([(0, 9.4), (0.95, 9.4), (0.95, 9.7), (0.75, 9.8), (0.75, 13.0), (0.95, 13.1), (0.95, 13.4), (0.5, 13.7), (0.2, 14.2), (0, 14.2)], at=(hx, hy, 0), mat=COPPER, seg=22); rivet_ring(0.95, 9.55, 18, (hx, hy), 0.05); rivet_ring(0.95, 13.25, 18, (hx, hy), 0.05); rod((hx, hy, 8.5), (hx, hy, 8.75), 0.42, BRASS, 14)
        pipe([(hx - 0.6, hy, 12.4), (hx - 2.0, hy, 12.4), (hx - 2.0, hy, 9.0), (x + 2.2, hy, 9.0)], 0.26, IRON, 8); box((2.0, 2.0, 1.5), at=(hx, hy, 0.0), mat=IRON, bevel=0.10); box((1.3, 1.3, 0.35), at=(hx, hy, 1.5), mat=IRON, bevel=0.05); box((0.6, 1.9, 0.34), at=(hx, hy, 1.80), mat=MOLTEN, bevel=0.05)
        ladle_stand(C_L, 0.25, 1.95); t = tip(C_L); trough((t[0] + 1.2, C_L[1], 0.0), 5.2, 1.1, "X", 1.18); engine((5.0, 7.5, 2.6))
        bars([((x + 2.0, 5.6, 9.2), (-1.8, 5.6, 9.2), 0.7, 0.6), ((x + 1.5, 5.6, 12.38), (-1.8, 5.6, 12.38), 0.5, 0.5)]); rod((-2.0, 5.6, 9.2), (-1.7, 5.6, 9.2), 0.42, BRASS, 14); rod((-2.0, 5.6, 12.38), (-1.7, 5.6, 12.38), 0.36, BRASS, 14)          # (the gears' brackets)
        # (what stands about it: hot stoves behind, cabins and lanterns on the gantry, a main along the furnaces, ladders, a signal mast)
        for y, h in ((-7.4, 12.5), (7.3, 11.5)): tower((-9.0, y), 0.2, h, 1.2, bands=4, seg=20); pipe([(-9.0, y, h + 1.0), (-9.0, y, h + 2.4), (x - 0.6, y * 0.86, h + 2.4), (x - 0.6, y * 0.86, h - 0.4)], 0.3, COPPER)
        cabin((x + 2.0, -3.0, 13.75), 1.4, 2.4); cabin((x + 2.0, 3.1, 13.75), 1.4, 1.5, 2.0); cupola((x + 2.0, 0.0), 13.7, 23.4, 0.72, 16)
        for y in (-7.6, -5.2, 5.2, 7.6): lantern((x + 2.7, y, 13.75), 0.7)
        pipe([(-1.6, -8.4, 0.3), (-1.6, -8.4, 9.9), (-1.6, 3.0, 9.9), (x + 2.2, 3.0, 9.9)], 0.3, IRON, 10); handwheel(0.55, (-1.0, -2.2, 9.9)); rod((-1.4, -2.2, 9.9), (-1.0, -2.2, 9.9), 0.08, BRASS, 8); pipe([(-1.6, -4.6, 9.9), (-1.6, -4.6, 5.6), (-2.6, -4.6, 5.6)], 0.2, COPPER)
        for y, h in ((-5.9, 15.2), (5.9, 13.2)): ladder((x + 3.2, y + 1.0, 7.4), (x + 2.15, y + 1.0, h))
        for y, q in ((2.4, 0.3), (-1.6, 0.36)): stack((-7.9, y), 12.0, 22.5 + y * 0.6, q, seg=12, bands=2, glow=False); bars([((-7.9, y, 13.5), (-6.4, y * 0.6, 13.5), 0.3, 0.3)])
        mast(0.6, 0.4, 0.2, 9.0, 5, 0.14, 0.06, (9.2, 3.6)); truss((9.2, 3.6, 9.0), (5.2, 1.2, 9.0), 0.7, 0.7, 4, 0.07); lantern((9.2, 3.6, 9.75), 0.8); bars([((9.03, 3.88, 9.72), (9.37, 3.32, 9.72), 0.1, 0.1), ((7.42, 2.94, 9.0), (7.78, 2.34, 9.0), 0.1, 0.1)]); chain((7.6, 2.64, 9.0), (7.6, 2.64, 4.6), 0.05); hook((7.6, 2.64, 4.6), 0.5)
        k.export("GiantC", KIT)
    if k.want("GiantS"):
        # ---- the smaller forge: 15 x 12 m, 18 m high
        floor(14.8, 11.8); c = (-1.0, 0); at = (-1.0, 0, 0)
        for sx in (-1, 1):
            for sy in (-1, 1): bars([((c[0] + sx * 3.2, sy * 3.4, 0.2), (c[0] + sx * 2.1, sy * 2.1, 7.4), 0.8, 0.8)]); box((1.5, 1.5, 1.3), at=(c[0] + sx * 3.2, sy * 3.4, 0.1), mat=BRICK, bevel=0.05)
        lathe([(0, 5.2), (0.8, 5.2), (1.0, 5.6), (1.5, 5.7), (1.6, 6.1), (2.4, 6.4), (3.1, 7.2), (3.2, 8.2), (3.4, 8.2), (3.4, 8.7), (3.2, 8.7), (3.1, 12.2), (3.35, 12.2), (3.35, 12.6), (2.9, 12.7), (2.2, 13.6), (1.3, 14.0), (0, 14.0)], at=at, seg=36); hoop(1.55, 5.9, 0.12, 0.05, c, GLOW, 32); lathe([(0, 5.14), (0.66, 5.14), (0.66, 5.25), (0, 5.25)], at=at, mat=MOLTEN, seg=16)
        for z in (7.7, 11.2): hoop(3.13, z, 0.14, 0.09, c, COPPER, 36); rivet_ring(3.22, z, 32, c, 0.055)
        for i in range(8): a = TAU * i / 8; window(1.0 if i == 0 else 0.7, 1.5 if i == 0 else 1.1, (c[0] + 3.2 * math.cos(a), 3.2 * math.sin(a), 9.1), a, 0.09, 0.2, COPPER)
        gallery(3.2, 4.2, 8.7, c, 28, brackets=12); stack(c, 13.8, 18.0, 0.85, seg=20, bands=2); drum((1.0, -2.2, 13.6), (1.0, 2.2, 13.6), 0.6, COPPER, 16, 3); bars([((1.0, y, 12.4), (1.0, y, 13.2), 0.6, 0.2) for y in (-1.2, 1.2)])
        for s in (-1, 1): tower((0.7, s * 4.3), 0.2, 11.4, 0.85, bands=4, seg=18); pipe([(0.7, s * 4.3, 12.0), (0.7, s * 4.3, 12.9), (0.0, s * 2.4, 12.9)], 0.2, COPPER)
        gearbox((3.0, -3.9, 9.0), 1.0, 1.1, 6.9); pump((2.7, 4.15), 8.6); bars([((1.4, 4.2, z), (2.65, 4.2, z), 1.0, 0.2) for z in (5.85, 10.35, 12.4)] + [((1.4, -4.1, 7.0), (2.3, -4.0, 7.0), 1.0, 0.2)])
        for a, r in ((0.6, 0.18), (-0.6, 0.18), (2.5, 0.2), (3.8, 0.2)): P = lambda r_, z_: (c[0] + r_ * math.cos(a), r_ * math.sin(a), z_); pipe([P(2.7, 12.9), P(4.5, 12.9), P(4.5, 7.6), P(2.3, 6.4)], r, COPPER if r < 0.2 else IRON, 8)
        lathe([(0, -0.5), (2.1, -0.5), (2.0, 0.6), (1.45, 3.2), (1.6, 3.2), (1.6, 3.6), (1.2, 3.6), (1.2, 3.3), (0, 3.3)], at=at, mat=BRICK, seg=24); lathe([(0, 3.35), (1.22, 3.35), (1.22, 3.48), (0, 3.48)], at=at, mat=MOLTEN, seg=18); lathe([(0, 3.4), (0.42, 3.45), (0.2, 3.7), (0.17, 4.6), (0.4, 5.25), (0, 5.25)], at=at, mat=MOLTEN, seg=10); drips(2.0, 1.62, 0.6, 3.62, 5, c, 5)
        ladle_stand(S_L, 0.25, 1.56); t = tip(S_L, 0.8); trough((t[0] + 0.25, 0, 0.0), 7.0, 0.95, "Y", 0.98)
        for x, y, h, q in ((-3.0, 1.9, 17.0, 0.36), (-3.2, -1.4, 16.2, 0.3), (-1.0, 2.5, 15.6, 0.24)): stack((x, y), 12.4, h, q, seg=12, bands=1, glow=False)
        for i in range(8): a = TAU * (i + 0.5) / 8; window(0.4, 0.7, (c[0] + 3.18 * math.cos(a), 3.18 * math.sin(a), 11.45 - 0.9), a, 0.05, 0.14, IRON) if i in (0, 7, 3, 4) else None
        drum((-6.0, -3.4, 1.6), (-6.0, 3.4, 1.6), 1.0, COPPER, 18, 4); bars([((-6.0, y, 0.2), (-6.0, y, 1.0), 1.2, 0.4) for y in (-2.2, 2.2)]); stack((-6.0, 4.6), 0.2, 14.0, 0.55, seg=16, bands=4, taper=0.8); pipe([(-6.0, 0, 2.5), (-6.0, 0, 9.4), (-4.0, 0, 9.4)], 0.28, IRON)
        balcony((3.4, 1.9, 8.7), 1.7, 1.8, 1.9); cabin((2.9, 1.9, 8.7), 0.8, 1.1, 1.9); lantern((2.7, -1.9, 9.75), 0.6); mast(0.55, 0.4, 0.2, 11.0, 6, 0.13, 0.06, (6.4, -4.9)); truss((6.9, -4.9, 11.0), (0.7, -4.9, 11.0), 0.7, 0.7, 7, 0.07); chain((5.0, -4.9, 11.0), (5.0, -4.9, 6.6), 0.045); hook((5.0, -4.9, 6.6), 0.45); lantern((6.4, -4.9, 11.75), 0.7); bars([((6.4, -5.25, 11.72), (6.4, -4.55, 11.72), 0.1, 0.1), ((5.0, -5.25, 11.0), (5.0, -4.55, 11.0), 0.1, 0.1)])
        k.export("GiantS", KIT)


# ------------------------------------------------------------------------------------------------ the streets
def wheel_pair(y, r, spokes=10):
    """a pair of spoked wheels on an axle across X, standing on the rails' top at z 0.32"""
    z = 0.32 + r
    for xx in (-0.75, 0.75):
        turned([(r * 0.86, -0.07), (r, -0.07), (r, 0.07), (r * 0.86, 0.07), (r * 0.86, -0.07)], (xx, y, z), "X", IRON, 22); turned([(0, -0.1), (r * 0.2, -0.1), (r * 0.2, 0.1), (0, 0.1)], (xx, y, z), "X", BRASS, 10)
        bars([((xx, y, z), (xx, y + r * 0.9 * math.cos(a), z + r * 0.9 * math.sin(a)), 0.05, 0.07) for a in [TAU * i / spokes for i in range(spokes)]])
    rod((-0.75, y, z), (0.75, y, z), 0.07, IRON, 8)


def post_tower(y, h):
    """a bridge's post beside the street: a brick foot of 2.2 m, a lattice mast, a riser in it"""
    box((2.2, 2.0, 1.9), at=(0, y, -0.6), mat=BRICK, bevel=0.04); box((2.4, 2.2, 0.16), at=(0, y, 1.25), mat=IRON, bevel=0.03); mast(0.85, 0.85, 1.35, h, 4, 0.2, 0.07, (0, y), 0.82); pipe([(0, y, 1.3), (0, y, h - 0.2)], 0.2, COPPER, 8)


def streets():
    if k.want("Siding"):
        # (24 m of track along Y, 6 m deep: ballast, sleepers, rails, a buffer stop at each end)
        prism([(-1.9, -0.6), (-1.7, 0.10), (1.7, 0.10), (1.9, -0.6)], 23.6, mat=BRICK, axis="Y"); bars([((-1.25, y, 0.13), (1.25, y, 0.13), 0.24, 0.14) for y in [-11.4 + 0.76 * i for i in range(31)]], ROOF); bars([((s * 0.75, -11.7, 0.26), (s * 0.75, 11.7, 0.26), 0.08, 0.13) for s in (-1, 1)] + [((s * 0.75, -11.7, 0.205), (s * 0.75, 11.7, 0.205), 0.16, 0.03) for s in (-1, 1)])
        for s in (-1, 1):
            bars([((t * 0.75, s * 11.3, 0.2), (t * 0.75, s * 11.3, 1.35), 0.2, 0.2) for t in (-1, 1)] + [((t * 0.75, s * 11.7, 0.15), (t * 0.75, s * 11.2, 1.1), 0.14, 0.14) for t in (-1, 1)] + [((-1.2, s * 11.2, 1.15), (1.2, s * 11.2, 1.15), 0.16, 0.42)]); box((0.3, 0.05, 0.3), at=(0, s * 11.1, 1.0), mat=GLOW)
        box((0.9, 5.0, 1.5), at=(2.45, -5.0, -0.6), mat=BRICK, bevel=0.03); box((1.0, 5.1, 0.1), at=(2.45, -5.0, 0.88), mat=ROOF); k.export("Siding", KIT)          # (with a loading stage)
    if k.want("Loco"):
        # (a small tank engine of 8 m, its front toward +Y: boiler, brass bands, funnel, dome, cab with a glowing firebox)
        bars([((s * 0.62, -3.7, 1.0), (s * 0.62, 3.4, 1.0), 0.14, 0.34) for s in (-1, 1)] + [((-1.15, y, 1.0), (1.15, y, 1.0), 0.2, 0.5) for y in (3.45, -3.75)])
        for s in (-1, 1):
            for y, d in ((3.55, 1), (-3.85, -1)): rod((s * 0.72, y, 1.0), (s * 0.72, y + d * 0.35, 1.0), 0.09, BRASS, 8); rod((s * 0.72, y + d * 0.35, 1.0), (s * 0.72, y + d * 0.42, 1.0), 0.22, IRON, 12)
        for y, r, n in ((-1.5, 0.62, 10), (0.1, 0.62, 10), (1.7, 0.62, 10), (-3.0, 0.42, 8)): wheel_pair(y, r, n)
        turned([(0, 0), (0.78, 0), (0.86, 0.05), (0.86, 1.1), (0.80, 1.15), (0.80, 5.15), (0, 5.15)], (0, 3.35, 2.05), (0, -1, 0), IRON, 26); turned([(0, -0.12), (0.5, -0.10), (0.62, 0.01), (0, 0.01)], (0, 3.36, 2.05), (0, -1, 0), COPPER, 20); rivets([((0.7 * math.cos(a), 3.35, 2.05 + 0.7 * math.sin(a)), (0, 1, 0)) for a in [TAU * i / 14 for i in range(14)]], 0.04, BRASS)
        for y in (2.1, 1.7, 0.4, -0.9): turned([(0.76, -0.06), (0.84, -0.06), (0.84, 0.06), (0.76, 0.06), (0.76, -0.06)], (0, y, 2.05), (0, -1, 0), BRASS, 26)
        lathe([(0, 2.7), (0.30, 2.7), (0.24, 2.95), (0.22, 3.7), (0.38, 4.0), (0.40, 4.25), (0.30, 4.3), (0.26, 4.0), (0, 4.0)], at=(0, 2.75, 0), mat=IRON, seg=16); hoop(0.22, 3.55, 0.05, 0.05, (0, 2.75), BRASS, 16, 0.03)
        lathe([(0, 2.7), (0.42, 2.72), (0.36, 2.95), (0.36, 3.2), (0.22, 3.42), (0, 3.5)], at=(0, 1.0, 0), mat=COPPER, seg=16); lathe([(0, 2.7), (0.26, 2.72), (0.22, 3.05), (0.1, 3.2), (0, 3.2)], at=(0, -0.3, 0), mat=BRASS, seg=12)
        # (side tanks, the cab open at its sides, the coal bunker)
        for s in (-1, 1): box((0.42, 3.0, 1.15), at=(s * 0.98, -0.1, 1.2), mat=IRON, bevel=0.05); rivets([((s * 1.19, -1.45 + i * 0.27, z), (s, 0, 0)) for i in range(11) for z in (1.3, 2.25)], 0.026, BRASS); box((0.07, 1.4, 0.95), at=(s * 1.16, -2.42, 1.2), mat=IRON); put(pane(0.4, 0.5, (0, 0, 0)), (s * 0.95, -1.70, 2.45), math.pi / 2)
        box((2.4, 0.08, 2.1), at=(0, -1.75, 1.2), mat=IRON); box((2.4, 0.08, 1.2), at=(0, -3.1, 1.2), mat=IRON); box((2.3, 1.4, 0.1), at=(0, -2.42, 1.15), mat=ROOF); bars([((s * 1.15, y, 1.2), (s * 1.15, y, 3.25), 0.1, 0.1) for s in (-1, 1) for y in (-1.75, -3.1)])
        lathe([(1.40, 0), (1.46, 0), (1.46, 1.75), (1.40, 1.75), (1.40, 0)], mat=ROOF, seg=12, arc=math.radians(118)).matrix_world = Matrix.Translation((0, -1.55, 2.32)) @ Matrix.Rotation(math.pi / 2, 4, "X") @ Matrix.Rotation(math.radians(31), 4, "Z")
        box((0.9, 0.06, 0.7), at=(0, -1.82, 1.55), mat=GLOW); box((2.3, 0.85, 1.0), at=(0, -3.35, 1.2), mat=IRON, bevel=0.04); box((2.0, 0.6, 0.12), at=(0, -3.35, 2.18), mat=ROOF)
        # (cylinders, rods, steam pipes, a lamp on the smokebox)
        for s in (-1, 1): drum((s * 1.0, 3.2, 0.95), (s * 1.0, 2.2, 0.95), 0.27, COPPER, 14); rod((s * 1.0, 2.2, 0.95), (s * 0.95, 1.0, 0.95), 0.05, BRASS, 8); bars([((s * 0.9, 1.75, 0.72), (s * 0.9, -1.55, 0.72), 0.06, 0.12), ((s * 1.0, 1.1, 0.95), (s * 0.95, 0.1, 0.72), 0.06, 0.10)] + [((s * 0.75, y, 0.72), (s * 0.95, y, 0.72), 0.1, 0.1) for y in (1.7, 0.1, -1.5)], BRASS); pipe([(s * 0.5, 2.9, 2.65), (s * 0.95, 2.9, 2.4), (s * 1.0, 2.7, 1.2)], 0.07, COPPER, 6)
        rod((0, 3.3, 3.0), (0, 3.55, 3.0), 0.19, BRASS, 14); rod((0, 3.54, 3.0), (0, 3.58, 3.0), 0.15, AMBER, 12); bars([((0, 3.32, 2.7), (0, 3.32, 3.0), 0.12, 0.08)]); k.export("Loco", KIT)
    if k.want("OreWagon"):
        for y in (-1.0, 1.0): wheel_pair(y, 0.40, 8)
        bars([((s * 0.62, -1.9, 0.85), (s * 0.62, 1.9, 0.85), 0.14, 0.24) for s in (-1, 1)] + [((-0.95, s * 1.9, 0.85), (0.95, s * 1.9, 0.85), 0.16, 0.3) for s in (-1, 1)]); o = box((2.1, 3.5, 1.25), at=(0, 0, 0.95), mat=IRON)
        for v in o.data.vertices:          # (a hopper, wider at its top)
            if v.co.z < 0.1: v.co.x *= 0.62; v.co.y *= 0.86
        bars([((s * 1.05, -1.77, 2.2), (s * 1.05, 1.77, 2.2), 0.1, 0.12) for s in (-1, 1)] + [((-1.05, s * 1.75, 2.2), (1.05, s * 1.75, 2.2), 0.1, 0.12) for s in (-1, 1)] + [((s * 0.68, y, 0.95), (s * 1.07, y * 1.12, 2.15), 0.08, 0.09) for s in (-1, 1) for y in (-1.3, -0.45, 0.45, 1.3)])
        import random; R = random.Random(4)
        for i in range(26): r = R.uniform(0.18, 0.36); x, y = R.uniform(-0.75, 0.75), R.uniform(-1.4, 1.4); box((r * 1.5, r * 1.3, r), at=(x, y, 2.10 + 0.34 * (1 - abs(x)) * (1 - abs(y) / 1.6) + R.uniform(-0.05, 0.05)), mat=COPPER if i % 5 == 0 else BRICK, rot=(R.uniform(-0.6, 0.6), R.uniform(-0.6, 0.6), R.uniform(0, 3)), bevel=r * 0.2)
        k.export("OreWagon", KIT)
    S = 15.0; Y7 = [-S / 2 + S * i / 6 for i in range(7)]
    if k.want("PipeBridge"):
        # (over a street, made 15 m from post to post: a lattice with five steam mains on it, lamps under it; 5 m clear under the lamps)
        for s in (-1, 1): post_tower(s * S / 2, 6.6)
        truss((0, -S / 2 - 0.9, 6.6), (0, S / 2 + 0.9, 6.6), 1.8, 1.3, 14, 0.1)
        for x, r, z, m in ((-0.62, 0.34, 8.35, COPPER), (0.05, 0.24, 8.25, IRON), (0.62, 0.30, 8.32, COPPER), (-0.25, 0.17, 8.95, IRON), (0.35, 0.15, 8.9, BRASS)):
            k.tube([(x, -S / 2 - 1.1, z), (x, S / 2 + 1.1, z)], r, m, 10)
            for y in Y7: rod((x, y - 0.06, z), (x, y + 0.06, z), r * 1.3, m, 10)
        bars([((-1.0, y, 7.95), (1.0, y, 7.95), 0.14, 0.12) for y in Y7] + [((s * 0.98, y, 7.9), (s * 0.98, y, 9.25), 0.09, 0.09) for s in (-1, 1) for y in Y7] + [((-0.98, y, 9.2), (0.98, y, 9.2), 0.09, 0.09) for y in Y7] + [((-0.6, y, 8.72), (0.98, y, 8.72), 0.07, 0.07) for y in Y7])
        handwheel(0.45, (0.62, 2.4, 9.3), "Z"); rod((0.62, 2.4, 8.5), (0.62, 2.4, 9.2), 0.09, BRASS, 8); handwheel(0.35, (1.35, -3.0, 8.32), "X"); rod((0.7, -3.0, 8.32), (1.3, -3.0, 8.32), 0.07, BRASS, 8); gauge((0.98, 0.0, 7.3), 0.42); gauge((-0.98, 0.0, 7.3), 0.42, math.pi)
        for y in (-3.6, 3.6): chain((0, y, 6.6), (0, y, 5.9), 0.035); lantern((0, y, 5.05), 0.9); bars([((-0.9, y, 6.62), (0.9, y, 6.62), 0.09, 0.09)])
        k.export("PipeBridge", KIT, span=S)
    if k.want("FootBridge"):
        # (a riveted footbridge between two iron posts, its girder arched)
        for s in (-1, 1): post_tower(s * S / 2, 6.6)
        n = 14; Y = [-S / 2 - 0.6 + (S + 1.2) * i / n for i in range(n + 1)]; low = lambda y: 6.65 - 1.7 * (abs(y) / (S / 2 + 0.6)) ** 2
        for x in (-1.05, 1.05):
            B = [((x, Y[0], 7.2), (x, Y[-1], 7.2), 0.22, 0.24)] + [((x, y, low(y)), (x, y, 7.2), 0.09, 0.09) for y in Y]
            for i in range(n): B += [((x, Y[i], low(Y[i])), (x, Y[i + 1], low(Y[i + 1])), 0.2, 0.2), ((x, Y[i], low(Y[i]) if i % 2 else 7.2), (x, Y[i + 1], 7.2 if i % 2 else low(Y[i + 1])), 0.08, 0.08)]
            bars(B); railing([(x, y, 7.3) for y in Y], 1.1); rivets([((x + math.copysign(0.11, x), -S / 2 + S * i / 24, 7.2), (math.copysign(1, x), 0, 0)) for i in range(25)], 0.05)
        box((2.2, S + 1.2, 0.1), at=(0, 0, 7.22), mat=ROOF); bars([((-1.05, y, low(y)), (1.05, y, low(y)), 0.09, 0.09) for y in Y])
        for y in (Y[3], Y[7], Y[11]):
            for x in (-1.05, 1.05): lantern((x, y, 8.38), 0.62)
        k.export("FootBridge", KIT, span=S)
    if k.want("TallLamp"):
        lathe([(0, -0.6), (0.42, -0.6), (0.42, 0.25), (0.30, 0.35), (0.26, 0.9), (0.14, 1.05), (0.11, 1.2), (0.075, 5.4), (0.13, 5.45), (0.13, 5.6), (0.05, 5.7), (0.04, 6.2), (0.10, 6.3), (0, 6.5)], mat=IRON, seg=14); hoop(0.12, 0.95 + 0.2, 0.06, 0.05, mat=BRASS, seg=14, back=0.03); hoop(0.095, 3.2, 0.06, 0.05, mat=BRASS, seg=14, back=0.03)
        for s in (-1, 1):
            k.tube([(0, s * 0.05, 4.7), (0, s * 0.4, 5.0), (0, s * 0.8, 5.5), (0, s * 1.1, 5.72), (0, s * 1.3, 5.62), (0, s * 1.32, 5.36)], 0.04, IRON, 6); k.tube([(0, s * 0.06, 5.52), (0, s * 0.7, 5.62), (0, s * 1.1, 5.72)], 0.03, IRON, 6); k.tube([(0, s * (0.42 + 0.17 * math.cos(a)), 5.36 + 0.24 * math.sin(a)) for a in [TAU * i / 10 for i in range(11)]], 0.022, IRON, 5, caps=False); lantern((0, s * 1.32, 4.55), 0.88)
        k.export("TallLamp", KIT)
    if k.want("Chimney"):
        # (a factory chimney, 24 m, on a brick foot of 4.6 m with a stoke door)
        box((4.6, 4.6, 5.2), at=(0, 0, -0.6), mat=BRICK, bevel=0.05); box((4.9, 4.9, 0.3), at=(0, 0, 4.5), mat=IRON, bevel=0.04); box((4.8, 4.8, 0.5), at=(0, 0, -0.2), mat=IRON, bevel=0.03)
        lathe([(0, 4.6), (1.95, 4.6), (1.75, 6.0), (1.15, 22.0), (1.45, 22.6), (1.6, 23.2), (1.55, 23.6), (1.3, 23.7), (1.0, 23.7), (1.0, 22.6), (0, 22.6)], mat=BRICK, seg=24); lathe([(0, 22.7), (1.0, 22.7), (1.0, 22.75), (0, 22.75)], mat=GLOW, seg=16)
        for i in range(7): z = 6.4 + i * 2.35; hoop(1.75 - (z - 6.0) / 16 * 0.6, z, 0.12, 0.06, seg=24)
        hoop(1.6, 23.2, 0.12, 0.06, mat=COPPER, seg=24)
        for a in range(4): window(1.5, 2.3, (2.31 * math.cos(a * math.pi / 2), 2.31 * math.sin(a * math.pi / 2), 1.0), a * math.pi / 2, 0.16, 0.3, IRON)
        bars([((x * 2.2, y * 2.2, 0), (x * 2.2, y * 2.2, 4.6), 0.4, 0.4) for x in (-1, 1) for y in (-1, 1)])
        # (a flue from the side, a ladder up it)
        pipe([(0, 2.2, 3.8), (0, 2.65, 3.8), (0, 2.65, 7.6), (0, 1.5, 7.6)], 0.24, COPPER, 10); L = lambda i, y: (-1.95 + 0.65 * i / 40, y, 4.8 + 17.3 * i / 40)
        bars([(L(0, s * 0.24), L(40, s * 0.24), 0.05, 0.05) for s in (-1, 1)] + [(L(i, -0.24), L(i, 0.24), 0.035, 0.035) for i in range(41)] + [(L(i, 0), (L(i, 0)[0] + 0.35, 0, L(i, 0)[2]), 0.05, 0.05) for i in range(2, 41, 6)]); k.export("Chimney", KIT)
    if k.want("WaterTower"):
        # (a riveted tank on a lattice of four legs, 15.5 m)
        H = 9.0; mast(2.3, 1.6, 0.2, H, 3, 0.26, 0.09)
        for sx in (-1, 1):
            for sy in (-1, 1): box((0.9, 0.9, 0.95), at=(sx * 2.25, sy * 2.25, -0.6), mat=BRICK)
        lathe([(0, H - 0.2), (0.6, H - 0.2), (2.35, H + 0.6), (2.55, H + 0.7), (2.55, H + 4.0), (2.75, H + 4.05), (2.75, H + 4.25), (0, H + 4.25)], mat=COPPER, seg=28); lathe([(0, H + 4.2), (2.7, H + 4.2), (0.4, H + 5.7), (0.3, H + 6.1), (0, H + 6.6)], mat=ROOF, seg=28); bars([((-1.7, s * 1.6, H - 0.02), (1.7, s * 1.6, H - 0.02), 0.2, 0.24) for s in (-1, 1)] + [((s * 1.6, s * 1.6 * t, H - 0.05), (s * 1.45, s * 1.45 * t, H + 0.6), 0.24, 0.24) for s in (-1, 1) for t in (-1, 1)])
        for z in (H + 0.95, H + 2.35, H + 3.7): hoop(2.55, z, 0.1, 0.07, seg=28); rivet_ring(2.62, z, 28, size=0.05)
        pipe([(0, 0, H), (0, 0, 0.0)], 0.26, IRON, 10); pipe([(0.0, 1.5, H + 0.35), (0.0, 2.85, H + 0.35), (0.0, 2.85, 5.2)], 0.14, COPPER, 8); gauge((2.6, 0, H + 1.65), 0.5); k.export("WaterTower", KIT)
    if k.want("CraneTower"):
        # (the crane's post: 5 x 5 m at its foot, its slewing ring at 10.85 m; its boiler inside)
        H = 10.7; mast(1.9, 0.8, 0.2, H, 5, 0.24, 0.09)
        for sx in (-1, 1):
            for sy in (-1, 1): box((1.1, 1.1, 1.0), at=(sx * 1.9, sy * 1.9, -0.6), mat=BRICK, bevel=0.03)
        lathe([(0, H - 0.1), (1.3, H - 0.1), (1.3, H + 0.15), (0, H + 0.15)], mat=IRON, seg=20); drum((-0.9, 0, 0.9), (0.9, 0, 0.9), 0.6, COPPER, 16, 3); box((1.6, 1.0, 0.95), at=(0, 0, -0.6), mat=BRICK); stack((0.0, 0.0), 1.4, 3.6, 0.2, seg=10, bands=0, glow=False); k.export("CraneTower", KIT)


# ------------------------------------------------------------------------------------------------ the smoke
def plume(name="Plume", H=26.0, r0=0.75, r1=4.2, lean=11.0, seg=18, n=26):
    """a standing plume of smoke, leaning with the wind: one skin, its picture moving up it (984's M_T31_Smoke). UV: u round it, v 0 at the
    stack's mouth to 1 at its end. (The packs' chimney effect at twice its size was not to be seen from 40 m: 884 forge31, f31a.)"""
    if not k.want(name): return
    P = [(r0 + (r1 - r0) * (i / n) ** 0.75 * (1.0 + 0.10 * math.sin(i * 1.9) + 0.06 * math.sin(i * 3.7 + 1.0)), H * i / n) for i in range(n + 1)]
    o = k.lathe(P, mat="smoke", seg=seg); me = o.data; uv = me.uv_layers["UVMap"].data; g = max(u.uv[0] for u in uv)
    for li, u in enumerate(uv): u.uv = (u.uv[0] / g, me.vertices[me.loops[li].vertex_index].co.z / H)
    for v in me.vertices: t = max(0.0, v.co.z / H); v.co.x -= lean * t ** 1.7; v.co.y += 1.1 * math.sin(t * 7.0) * t
    k.export(name, KIT)


# ------------------------------------------------------------------------------------------------ the city's data
FURNACE = [1.0, 0.36, 0.10]; LAMP = [1.0, 0.62, 0.30]


def city():
    ue = lambda p: [round(p[0] * 100, 1), round(-p[1] * 100, 1) + 0.0, round(p[2] * 100, 1)]; W = ("Wall", "WallWindow", "WallWindow2", "Doorway", "Pillar")
    P = {f"Forge31F.{n}": {"mesh": f"F_{n}", "collision": True} for n in (*W, "FlatRoof", "Parapet", "ParapetCorner")}
    P.update({f"Forge31G.{n}": {"mesh": ("G_" if n == "FlatRoof" else "F_") + n, "collision": True} for n in (*W, "FlatRoof", "Parapet", "ParapetCorner")})
    P.update({f"Forge31H.{n}": {"mesh": f"H_{n}", "collision": n in W} for n in (*W, "Roof", "RoofTrim", "RoofEndL", "RoofEndR", "RoofRidge", "GableTop", "GableNeg", "GablePos")})
    for n in ["Stack", "StackTwin", "StovePipe", "BoilerDome", "PipeRun", "WallTank", "BracketLamp", "Vents", "DoorHood", "Hoist", "Ladle", *STREAMS, "GearL", "GearS", "Flywheel", "Yoke", "PistonV", "Hammer", "CraneJib"]: P[f"Forge31.{n}"] = {"mesh": n, "collision": n in ("Stack", "StackTwin", "BoilerDome")}
    P["Forge31.Plume"] = {"mesh": "Plume", "collision": False, "cull": 60000}
    for n in ["GiantA", "GiantB", "GiantC", "GiantS", "Siding", "Loco", "OreWagon", "PipeBridge", "FootBridge", "TallLamp", "Chimney", "WaterTower", "CraneTower"]: P[f"Forge31.{n}"] = {"mesh": n, "collision": True}
    works = ["workshop", "smithy", "storehouse", "barracks"]; homes = ["home", "store", "healer", "tavern"]

    def dress(kinds, pieces, at, share, **kw):
        d = {"kinds": kinds, "pieces": ["Forge31." + p for p in pieces], "at": at, "share": share, "fill": 1, "z": 0, "from_top": False, "out": 0, "scale": 1, "fit_width": 0, "fit_share": 0.62, "collision": False, "min_storeys": 0, "boarded": False,
             "candelas": 0, "color": LAMP, "light_at": [0, 0, 0], "radius": 700}; d.update(kw); return d

    def part(piece="None", at=(0, 0, 0), motion="None", axis=(1, 0, 0), speed=0, amp=0, scale=1, cd=0, color=FURNACE, radius=900, fx=""):
        return {"piece": "Forge31." + piece if piece != "None" else piece, "at": ue(at), "rot": [0, 0, 0], "scale": scale, "motion": motion, "axis": list(axis), "speed": speed, "amp": amp, "candelas": cd, "color": color, "radius": radius, "fx": fx, "fx_reach": 6000}
    def moving(f): return [part(n, at, m, ax, sp, amp, sc) for n, at, m, ax, sp, amp, sc in FORGES[f]]
    def light(at, cd, radius, color=FURNACE): return part(at=at, cd=cd, radius=radius, color=color)
    def smoke(at, scale=1.0): return part("Plume", at, scale=scale)
    def one(id_, pieces, where, count, size, apart, parts): return {"id": id_, "pieces": ["Forge31." + p for p in pieces], "where": where, "count": count, "size": size, "apart": apart, "collision": True, "parts": parts}
    D = {"plan": 2, "prefix": "Forge31", "kit": "forge31", "dir": "kits/forge", "ground": {"texture": "cobble_soot", "tile": 200, "wide": True, "grass": 0.12, "soil": {"grey": 0.85, "tint": [0.62, 0.50, 0.42]}}, "pieces": P,
         "facings": [{"kinds": works, "names": ["Forge31F", "Forge31G"]}, {"kinds": homes, "names": ["Forge31H"]}],
         "dress": [
             dress(works, ["BoilerDome"], "eave", 0.5, z=20, fit_width=1000, fit_share=0.58, collision=True, boarded=True),
             dress(works, ["Stack", "StackTwin"], "gable", 0.9, out=-300, collision=True, boarded=True),
             dress(works, ["Vents"], "corner", 0.5, z=100, from_top=True, out=-260, boarded=True),
             dress(works, ["PipeRun"], "walls", 1.0, fill=0.35, min_storeys=2),
             dress(works, ["WallTank"], "front", 0.6, fill=0.35, z=385, min_storeys=2),
             dress(works, ["Hoist"], "front", 0.4, fill=0.2, z=500, min_storeys=2),
             dress(works, ["DoorHood"], "door", 0.8, z=252),
             dress(homes, ["StovePipe"], "ridge", 0.75, z=-20, boarded=True),
             dress(homes, ["PipeRun"], "walls", 0.35, fill=0.2, min_storeys=2),
             dress(homes, ["BracketLamp"], "front", 0.4, fill=0.25, z=300)],
         "sets": [
             one("giant_forge_a", ["GiantA"], "flank", 1, [2100, 1800], 3000, moving("GiantA") + [light((6.6, 0, 3.4), 400, 1800), light((0.6, 0, 7.6), 300, 1500), smoke((-1.2, 0, 26.6), 1.3)]),
             one("giant_forge_b", ["GiantB"], "flank", 1, [2100, 1800], 3000, moving("GiantB") + [light((7.4, 0, 6.6), 400, 1800), light((8.6, 0, 2.4), 250, 1200), smoke((-8.2, 6.6, 22.2), 1.2)]),
             one("giant_forge_c", ["GiantC"], "behind", 1, [2100, 1800], 3000, moving("GiantC") + [light((6.8, 0.6, 3.2), 300, 1500), light((7.0, -5.6, 2.6), 350, 1600), smoke((-8.6, 3.0, 27.7), 1.2)]),
             one("giant_forge_small", ["GiantS"], "open", 0, [1500, 1200], 3000, moving("GiantS") + [light((5.4, 0, 2.6), 350, 1500)]),
             one("crane", ["CraneTower"], "square", 1, [600, 600], 3000, [part("CraneJib", (0, 0, 11.15), "rock", (0, 0, 1), 0.8, 28)]),
             one("rail_siding", ["Siding"], "main", 1, [600, 2400], 3000, [part("Loco", (0, 4.0, 0)), part("OreWagon", (0, -2.2, 0)), light((1.5, 1.6, 2.2), 160, 700)]),
             one("pipe_bridge", ["PipeBridge", "FootBridge"], "over", 3, [300, 1500], 2400, []),
             one("chimney", ["Chimney"], "wall", 3, [600, 600], 3600, [smoke((0, 0, 23.4), 1.0)]),
             one("water_tower", ["WaterTower"], "open", 2, [600, 600], 4000, []),
             one("tall_lamp", ["TallLamp"], "main", 4, [300, 300], 1800, [light((0, 0, 4.9), 220, 1400, LAMP)])]}
    path = os.path.join(k.ART, "city_forge31.json"); J = json.dumps

    def rows(L, ind):          # (one entry a line: read and changed by hand)
        pad = "\n" + " " * ind; return "[" + ",".join(pad + ("{" + ", ".join(J(a) + ": " + (rows(b, ind + 2) if a == "parts" else J(b)) for a, b in x.items()) + "}") for x in L) + "]"
    text = "{\n " + ",\n ".join([J(a) + ": " + J(D[a]) for a in ("plan", "prefix", "kit", "dir", "ground")]) + ",\n \"pieces\": {\n  " + ",\n  ".join(J(a) + ": " + J(b) for a, b in P.items()) + "},\n " + ",\n ".join(J(a) + ": " + rows(D[a], 2) for a in ("facings", "dress", "sets")) + "\n}\n"; json.loads(text)
    with open(path, "w", encoding="utf-8", newline="\n") as f: f.write(text)
    print("KIT31 city", path, len(P), "pieces,", sum(s["count"] * sum(1 for p in s["parts"] if p["candelas"] > 0) for s in D["sets"]), "lights")


k.reset()
if "--city" in sys.argv: city()
else: works_walls(); home_walls(); home_roof(); dressing(); movers(); giants(); streets(); plume()

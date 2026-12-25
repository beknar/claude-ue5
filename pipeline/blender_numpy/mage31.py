"""The list of 2026-12-24, PR 14: Kethrys Spire after the user's pictures (kethrys1 to 3.png): blue-grey gothic stone with leaded windows,
crocketed spires and slim needles, green copper domes with long finials, cyan and violet runes, long sigil banners, wrought lamps, arched
bridges; the laboratories with a glass dome, an alembic, an orrery and pipes; a ring and a beam of light for the sky over the black tower.
The homes are timber-framed over a stone ground storey (`H_...Up` the storeys above, jettied 16 cm). The wall modules are the town's: 3 m wide, 3 m a storey, their line at x 0, the outside +X, their foot at z 0. A piece that turns or hangs in
the air is a mesh of its own with its origin on its axis (city_mage31.json's "parts"). What hangs on a wall starts at x -0.20 (the wall's
mouldings stand that far out of its plain face).

    blender -b -P pipeline/blender_numpy/mage31.py -- <out dir> [--only a,b] [--maps <dir of T31_*_D.png>]"""
import math, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, bmesh
from mathutils import Matrix, Vector
import kit31 as k
from kit31 import arch, box, cut, lathe, prism, ring, tube

KIT = "mage31"; OUT = 0.20; TAU = 2 * math.pi
ST, CU, PN, RN = "arcane_stone", "verdigris", "gothic_panel", "rune_band"
GA, GC, BR, CP, IR, SL = "glass_amber", "glass_arcane", "brass_worn", "copper_rivet", "iron_rivet", "slate_tile"
CY, VI, AM = "glow_cyan", "glow_violet", "glow_amber"
TP, BA, BC, CL = "timber_plaster", "banner_arcane", "banner_copper", "cloth_white"
T_, RY, RZ = Matrix.Translation, lambda a: Matrix.Rotation(a, 4, "Y"), lambda a: Matrix.Rotation(a, 4, "Z")


# ------------------------------------------------------------------------------------------------ the common parts
def polar(r, a): return r * math.cos(a), r * math.sin(a)


def put(fn, at=(0, 0, 0), rot=0.0, tilt=0.0, scale=1.0):
    """what fn makes, moved: tilted about Y, then turned rot about Z"""
    old = set(bpy.context.scene.objects); fn(); M = T_(at) @ RZ(rot) @ RY(tilt) @ Matrix.Scale(scale, 4)
    for o in bpy.context.scene.objects:
        if o not in old: o.matrix_world = M @ o.matrix_world


def around(n, r, fn, a0=0.0, z=0.0):
    """fn() made n times round the axis at radius r, its front outward"""
    for i in range(n): a = a0 + TAU * i / n; put(fn, (*polar(r, a), z), a)


def moved(o, M): o.matrix_world = M @ o.matrix_world; return o


def fitv(ob, z0, z1, ku=1.0):
    """the picture's height over z0..z1 of the piece's own frame; its length ku times as often"""
    uv = ob.data.uv_layers[0]
    for p in ob.data.polygons:
        for li in p.loop_indices:
            u = uv.data[li].uv; uv.data[li].uv = (u[0] * ku, (ob.data.vertices[ob.data.loops[li].vertex_index].co.z - z0) / (z1 - z0))
    return ob


def strip(w, z, h, mat, x=0.0, d=0.05, ku=1.0):
    """a flat band w m long on a face at x, its picture's height the band's"""
    return fitv(box((d, w, h), at=(x + d / 2, 0, z), mat=mat), 0, h, ku)


def pane(w, h, spring, z, x=0.0, y=0.0, mat=GA, uv=(0.0, 0.0, 1.0, 1.0)):
    """a leaded window's picture shown once in a pointed opening's outline"""
    o = prism(arch(w, h, spring, n=5, z=z), 0.05, at=(x, y, 0), mat=mat); L = o.data.uv_layers[0].data
    for p in o.data.polygons:
        for li in p.loop_indices:
            v = o.data.vertices[o.data.loops[li].vertex_index].co; L[li].uv = (uv[0] + (v.y / w + 0.5) * (uv[2] - uv[0]), uv[1] + (v.z - z) / h * (uv[3] - uv[1]))
    return o


def mesh(name, bm, mat, smooth=False, recalc=True):
    me = bpy.data.meshes.new(name)
    if recalc: bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.normal_update(); bm.to_mesh(me); bm.free(); return k.link(me, name, mat, smooth)


def crockets(at, mat=ST):
    """curled leaves standing off an edge: at [(place, way out, size), ...], in one mesh"""
    bm = bmesh.new()
    for p, d, s in at:
        p, d = Vector(p), Vector(d).normalized(); u = Vector((0, 0, 1)); u = (u - d * u.dot(d)).normalized(); c = d.cross(u); m = p + d * s * 0.45
        V = [bm.verts.new(q) for q in (p - u * s * 0.35, p + u * s * 0.2, m + c * s * 0.3, m - c * s * 0.3, p + d * s * 1.05 + u * s * 0.5)]
        for f in ((0, 2, 3), (2, 1, 3), (0, 4, 2), (0, 3, 4), (1, 2, 4), (1, 4, 3)): bm.faces.new([V[i] for i in f])
    return k.uv_box(mesh("crockets", bm, mat), mat)


def finial(z, h=1.2, r=0.14, at=(0, 0), mat=BR, seg=8):
    """a knopped finial drawn out to a long point"""
    P = [(0.0, 0), (r, 0.0), (r * 0.9, 0.04), (r * 0.4, 0.09), (r * 0.4, 0.13), (r * 1.2, 0.2), (r * 1.2, 0.25), (r * 0.35, 0.32), (r * 0.7, 0.38), (r * 0.7, 0.41), (r * 0.26, 0.48), (r * 0.16, 0.92), (0.0, 1.0)]
    return lathe([(a, b * h) for a, b in P], at=(at[0], at[1], z), mat=mat, seg=seg)


def tip(z, h, r, at=(0, 0), mat=BR): return lathe([(r, 0), (r * 0.4, h * 0.12), (r * 1.2, h * 0.25), (r * 0.3, h * 0.42), (0.0, h)], at=(at[0], at[1], z), mat=mat, seg=5)


def star_finial(z, h, r):
    """a four-rayed star on a rod: the great spires' tops"""
    finial(z, h * 0.6, r * 0.3); q = z + h * 0.62; lathe([(r * 0.09, z + h * 0.2), (r * 0.09, q)], mat=BR, seg=5); P = []
    for i in range(16): a = math.pi * i / 8 + math.pi / 2; s = r * (1.5 if i == 0 else 1.0 if i % 4 == 0 else 0.42 if i % 2 == 0 else 0.17); P.append((s * math.cos(a), q + s * math.sin(a)))
    prism(P, 0.09, mat=BR); prism(P, 0.09, mat=BR, axis="Y")


def ngon(n, R, z0, z1, mat=ST, R1=None):
    """a prism of n sides, a flat side to +X; R is the flat's distance"""
    c = 1.0 / math.cos(math.pi / n); return moved(lathe([(0.0, z0), (R * c, z0), ((R1 or R) * c, z1), (0.0, z1)], mat=mat, seg=n, smooth=False), RZ(math.pi / n))


def nring(n, R, prof, mat=ST):
    """a moulding round an n-sided shaft: prof [(out, z), ...] from R"""
    c = 1.0 / math.cos(math.pi / n); return moved(lathe([((R + a) * c, z) for a, z in prof], mat=mat, seg=n, smooth=False), RZ(math.pi / n))


def mould(n, R, z, h=0.3, out=0.22, mat=ST): return nring(n, R, [(-0.05, z), (out * 0.45, z + h * 0.15), (out, z + h * 0.5), (out, z + h * 0.8), (-0.05, z + h)], mat)


def strip_ring(n, R, z, h, mat, ku=1.0, d=0.03):
    """a picture band round an n-sided shaft"""
    return fitv(nring(n, R, [(-0.02, z), (d, z), (d, z + h), (-0.02, z + h)], mat), z, z + h, ku)


def cone(n, R, z, h, mat=ST, rows=8, crock=0.3, at=(0, 0), sag=0.06, rib=0.05, top=None):
    """a crocketed spire of n sides: hollowed a little, a rib up each edge with leaves on it"""
    r = R / math.cos(math.pi / n); f = lambda t: max(0.02, r * (1 - t) - r * sag * math.sin(math.pi * t)); m = 6 if sag else 1
    L = [(f(i / m), z + h * i / m) for i in range(m + 1)]; o = lathe([(0.0, z)] + L, mat=mat, seg=n, smooth=False); o.matrix_world = T_((at[0], at[1], 0)) @ RZ(math.pi / n); C = []
    for j in range(n):
        a = math.pi / n + TAU * j / n; ca, sa = math.cos(a), math.sin(a)
        if rib: tube([(at[0] + q * ca, at[1] + q * sa, zz) for q, zz in L], rib, mat, seg=4, caps=False)
        for i in range(rows): t = (i + 0.6) / (rows + 0.3); q = f(t) + rib * 0.6; C.append(((at[0] + q * ca, at[1] + q * sa, z + h * t), (ca, sa, 0.25), crock * (1 - 0.55 * t)))
    if C: crockets(C, mat)
    if top is not None: finial(z + h - top * 0.06, top, max(0.05, top * 0.085), at)
    return z + h


def pinnacle(x, y, z, w, h, rows=4, mat=ST, point=True, cap=None):
    """a square shaft with four gablets and a crocketed point"""
    s = h * 0.36; box((w, w, s), at=(x, y, z), mat=mat)
    for a in range(4):
        c, q = math.cos(a * math.pi / 2), math.sin(a * math.pi / 2)
        prism([(-w * 0.58, s - w * 0.2), (w * 0.58, s - w * 0.2), (0, s + w * 0.95)], w * 0.16, at=(x + w * 0.5 * c, y + w * 0.5 * q, z), mat=mat, rot_z=a * math.pi / 2)
    cone(4, w * 0.42, z + s, h - s, cap or mat, rows, w * 0.36, (x, y), 0.0, 0.0)
    if point: tip(z + h - w * 0.15, w * 1.1, w * 0.16, (x, y))


def gablet(w, z, h, x, d=0.28, leaves=3, point=True, mat=ST):
    """a steep little gable over an opening, leaves up its slopes"""
    ring([(-w / 2, z), (0, z + h), (w / 2, z)], w * 0.09, d, at=(x, 0, 0), mat=mat); C = []
    for sd in (-1, 1):
        for i in range(leaves): t = (i + 0.7) / (leaves + 0.4); C.append(((x, sd * (w / 2 * (1 - t) + w * 0.055), z + h * t + w * 0.03), (0, sd, 0.4), w * 0.13))
    if C: crockets(C, mat)
    if point: tip(z + h + w * 0.02, w * 0.5, w * 0.06, (x, 0))


def lancet(w, h, z, x, mat=GA, gable=0.0, frame=0.14, sill=True):
    """a lit pointed window on a face at x: its pane, a moulding, a sill, a steep gable over it"""
    sp = h - w * 1.05; pane(w, h, sp, z, x, mat=mat); ring(arch(w, h, sp, n=5, z=z), frame, 0.2, at=(x + 0.05, 0, 0), mat=ST)
    if sill: box((0.26, w + frame * 2.6, frame), at=(x + 0.08, 0, z - frame), mat=ST)
    if gable: gablet(w + frame * 3.0, z + sp + w * 0.35, gable, x + 0.04, 0.24)


def dome(r, z, h, at=(0, 0), ribs=8, seg=32, mat=CU, onion=0.05):
    """a green copper dome, raised seams, a moulded foot; its top's height"""
    L = []
    for i in range(10): a = i / 9 * math.pi / 2; L.append((max(0.03, r * max(0.0, math.cos(a)) ** 0.85 * (1 + onion * math.sin(a * 2.4))), z + h * math.sin(a)))
    lathe(L, at=(at[0], at[1], 0), mat=mat, seg=seg)
    for j in range(ribs):
        a = TAU * (j + 0.5) / ribs; tube([(at[0] + (q + r * 0.012) * math.cos(a), at[1] + (q + r * 0.012) * math.sin(a), zz) for q, zz in L[:-1]], max(0.022, r * 0.022), CP, seg=5, caps=False)
    lathe([(r * 0.95, z - r * 0.02), (r * 1.08, z - r * 0.02), (r * 1.1, z + r * 0.05), (r * 1.0, z + r * 0.1), (r * 0.95, z + r * 0.1)], at=(at[0], at[1], 0), mat=CP, seg=seg)
    return z + h


def lantern(r, z, h, at=(0, 0), n=8, glow=AM, needle=2.4, mat=CU):
    """an open cupola on a dome: posts round a light, a small copper cap, a long finial; its top"""
    x, y = at; lathe([(r * 1.25, z - 0.1), (r * 1.25, z + 0.06), (r * 1.05, z + 0.12), (0, z + 0.12)], at=(x, y, 0), mat=CP, seg=16)
    lathe([(r * 0.6, z + 0.1), (r * 0.6, z + h)], at=(x, y, 0), mat=glow, seg=8)
    for i in range(n): a = TAU * i / n; lathe([(r * 0.13, z + 0.1), (r * 0.1, z + h)], at=(x + r * 0.92 * math.cos(a), y + r * 0.92 * math.sin(a), 0), mat=CP, seg=5)
    lathe([(0, z + h - 0.02), (r * 1.22, z + h), (r * 1.25, z + h + r * 0.14), (r * 1.0, z + h + r * 0.2)], at=(x, y, 0), mat=CP, seg=16)
    lathe([(r * 1.08, z + h + r * 0.18), (r * 1.12, z + h + r * 0.45), (r * 0.85, z + h + r * 0.95), (r * 0.4, z + h + r * 1.35), (r * 0.16, z + h + r * 1.8), (0.0, z + h + r * 2.2)], at=(x, y, 0), mat=mat, seg=16)
    finial(z + h + r * 1.75, needle, max(0.05, r * 0.2), at); return z + h + r * 1.75 + needle


def disc_ring(r0, r1, x=0.0, d=0.04, mat=CY, seg=48):
    """a flat ring that faces +X"""
    return moved(lathe([(r0, -d / 2), (r1, -d / 2), (r1, d / 2), (r0, d / 2), (r0, -d / 2)], mat=mat, seg=seg, smooth=False), T_((x, 0, 0)) @ RY(math.pi / 2))


def bars(lines, w, x=0.0, d=0.04, mat=CY):
    """straight strokes [(y0, z0, y1, z1), ...] w m wide that face +X, in one mesh"""
    bm = bmesh.new()
    for y0, z0, y1, z1 in lines:
        a, b = Vector((0, y0, z0)), Vector((0, y1, z1)); u = (b - a).normalized(); n = Vector((0, -u.z, u.y)) * w / 2; a, b = a - u * w * 0.3, b + u * w * 0.3
        V = [bm.verts.new(p + Vector((e, 0, 0))) for e in (x - d / 2, x + d / 2) for p in (a - n, b - n, b + n, a + n)]
        for f in ((4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)): bm.faces.new([V[i] for i in f])
    return k.uv_box(mesh("bars", bm, mat, recalc=False), mat)


GRID = [(-0.5, -0.8), (0.5, -0.8), (-0.5, 0.0), (0.5, 0.0), (-0.5, 0.8), (0.5, 0.8), (0.0, -1.0), (0.0, 1.0), (0.0, 0.2)]


def glyph(R, s, y=0.0, z=0.0, turn=0.0):
    """a rune of four strokes, 2 s high, about (y, z); its lines"""
    out = []; p = 6
    for q in (8, *R.sample([0, 1, 2, 3, 4, 5, 7], 3)):
        T = []
        for u, v in (GRID[p], GRID[q]): u, v = u * s, v * s; T += [y + u * math.cos(turn) - v * math.sin(turn), z + u * math.sin(turn) + v * math.cos(turn)]
        out.append(tuple(T)); p = q
    return out


def rune_circle(r, col=CY, seed=1, points=8, step=3, x=0.0, seg=48, w=0.03, n=12):
    """a circle of runes that faces +X about (0, 0): two rings, a star, the runes between the rings"""
    R = random.Random(seed); disc_ring(r - w, r, x, 0.04, col, seg); disc_ring(r * 0.72 - w, r * 0.72, x, 0.04, col, seg); L = []
    for i in range(points): a, b = TAU * i / points + math.pi / 2, TAU * (i + step) / points + math.pi / 2; q = r * 0.72 - w; L.append((*polar(q, a), *polar(q, b)))
    for i in range(n): a = TAU * i / n; L += glyph(R, r * 0.085, *polar(r * 0.855, a), a - math.pi / 2)
    bars(L, w * 0.8, x, 0.036, col); disc_ring(r * 0.2, r * 0.2 + w, x, 0.04, col, 24)


def runes_up(z0, z1, s, x, col=CY, seed=1, w=0.05):
    """runes one over another up a face at x"""
    R = random.Random(seed); L = []; n = max(1, int((z1 - z0) / (s * 3.0)))
    for i in range(n): L += glyph(R, s, 0, z0 + (i + 0.5) * (z1 - z0) / n)
    return bars(L, w, x, 0.04, col)


PANES = [(0.26, 0.625, 0.47, 0.715), (0.53, 0.625, 0.74, 0.715), (0.26, 0.40, 0.47, 0.505), (0.53, 0.40, 0.74, 0.505), (0.26, 0.145, 0.47, 0.20), (0.53, 0.145, 0.74, 0.20)]          # (plain panes of glass_arcane)


def gem(o):
    """each facet a plain pane of the blue glass's picture: a cut stone that glows as the windows do"""
    L = o.data.uv_layers[0].data; q = ((0, 0), (1, 0), (1, 1), (0, 1))
    for i, p in enumerate(o.data.polygons):
        a, b, c, d = PANES[(5, 2, 4, 3)[(i * 3 + i // 6) % 4]]
        for j, li in enumerate(p.loop_indices): L[li].uv = (a + q[j % 4][0] * (c - a), b + q[j % 4][1] * (d - b))
    return o


def glass(o, z0, z1, n=3):
    """a round vessel of plain blue glass: one pane's colour, there and back n times round"""
    L = o.data.uv_layers[0].data; a, b, c, d = PANES[4]
    for p in o.data.polygons:
        for li in p.loop_indices:
            v = o.data.vertices[o.data.loops[li].vertex_index].co; w = abs((math.atan2(v.y, v.x) / TAU * n) % 1.0 - 0.5) * 2; L[li].uv = (a + w * (c - a), b + (d - b) * min(1, max(0, (v.z - z0) / (z1 - z0))))
    return o


def crystal(z, h, r, at=(0, 0), mat=CY, lean=(0.0, 0.0), n=6, foot=0.16):
    """a standing shard: narrow foot, wide shoulder, cut point"""
    return moved((gem if mat == GC else lambda o: o)(lathe([(0, 0), (r * 0.55, h * 0.02), (r, h * foot), (r * 0.86, h * 0.62), (0, h)], mat=mat, seg=n, smooth=False)), T_((at[0], at[1], z)) @ RZ(lean[1]) @ RY(lean[0]))


def torus(R, r, mat, seg=48, sec=8, z=0.0): return lathe([(R + r * math.cos(TAU * i / sec), z + r * math.sin(TAU * i / sec)) for i in range(sec + 1)], mat=mat, seg=seg)


def ball(r, at, mat, seg=14): return lathe([(r * math.sin(math.pi * j / 7), -r * math.cos(math.pi * j / 7)) for j in range(8)], at=at, mat=mat, seg=seg)


def fin(P, d, y=0.0, mat=ST):
    """a flat outline [(out, up), ...] in the XZ plane, d m thick about y (a corbel, a flying arch)"""
    return prism([(-a, b) for a, b in P], d, at=(0, y, 0), mat=mat, axis="Y")          # (prism's Y axis turns its across to -X)


def pennant(w, h, x=0.0, z=0.0, mat="banner_arcane", bow=0.05, seg=8):
    """the long banner facing +X, its top at z, its foot cut to a point as its picture's"""
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); g = []; sh = 0.67 if mat == BC else 0.93          # (the shoulders where its own picture's are)
    for i in range(seg + 1):
        f = i / seg; q = bow * math.sin(math.pi * f * 1.5) * (0.4 + f); row = []
        for e in (-1, 0, 1): v = f * (sh if e else 1.0); row.append((bm.verts.new((x + q + 0.02 * (e == 0), e * w / 2, z - h * v)), (0.5 + e * 0.465, 1 - v * 0.99)))
        g.append(row)
    for i in range(seg):
        for j in range(2):
            c = [g[i + 1][j], g[i + 1][j + 1], g[i][j + 1], g[i][j]]; f = bm.faces.new([v for v, _ in c])
            for lp, (_, u) in zip(f.loops, c): lp[uvl].uv = u
    o = mesh("pennant", bm, mat, True, False); s = o.modifiers.new("t", "SOLIDIFY"); s.thickness = 0.02; return o


def colonnette(y, z, h, r=0.07, x=OUT, seg=8):
    lathe([(r * 1.7, 0), (r * 1.7, 0.08), (r * 1.1, 0.16), (r, 0.2), (r, h - 0.2), (r * 1.2, h - 0.17), (r * 1.1, h - 0.13), (r * 1.7, h - 0.04), (r * 1.7, h)], at=(x + r * 0.6, y, z), mat=ST, seg=seg)


# ------------------------------------------------------------------------------------------------ the wall modules
def slab(): return box((0.40, 3.0, 3.0), mat=ST)


def course(z=2.70, out=0.14):
    """a storey's string course, its top sloped back so that a 45 degree roof laid on the walls' top clears it"""
    return fin([(0.0, z), (OUT, z), (OUT + out, z + 0.06), (OUT + out, z + 0.12), (OUT, z + 0.12 + out), (0.0, z + 0.12 + out)], 3.0)


def head_course():
    """the public buildings' storey top: a small moulding, plain stone between (the topmost storey's takes the frieze of runes), the course"""
    box((0.10, 3.0, 0.07), at=(OUT + 0.05, 0, 2.42), mat=ST); course()


def shafts():
    for y in (-1.37, 1.37): colonnette(y, 0.0, 2.42, 0.075)


def plinth(): box((0.10, 3.0, 0.16), at=(OUT + 0.05, 0, 0), mat=ST)


def home_course(): course(); box((0.07, 3.0, 0.40), at=(OUT + 0.035, 0, 0), mat=ST)


def window(w, z, h, hood=True):
    """a pointed opening that goes through (951 windows fills it), its moulded frame, sill and hood with leaves"""
    sp = h - w * 0.95; A = arch(w, h, sp, z=z); cut(slab(), prism(A, 1.2, mat=ST)); ring(A, 0.10, 0.16, at=(OUT + 0.05, 0, 0), mat=ST)
    ring(arch(w + 0.20, h + 0.10, sp, z=z), 0.07, 0.10, at=(OUT + 0.03, 0, 0), mat=ST); box((0.26, w + 0.56, 0.11), at=(OUT + 0.07, 0, z - 0.11), mat=ST, bevel=0.02)
    if hood:
        B = arch(w + 0.34, h + 0.17, sp, n=6, z=z)[2:-2]; crockets([((OUT + 0.05, y, zz), (0.2, y * 1.2, zz - z - sp + 0.1), 0.12) for y, zz in B[::2]]); finial(z + h + 0.12, 0.3, 0.05, (OUT + 0.07, 0), seg=6)


UF, UT = 0.36, 0.44          # (the timber storeys' plaster and beams: how far out; the stone storey under them stands 0.20 out)


def panel(y0, y1, z0, z1):
    """a panel of plain plaster (a part of the timbered wall's picture without its beams)"""
    o = box((UF + 0.2, y1 - y0, z1 - z0), at=((UF - 0.2) / 2, (y0 + y1) / 2, z0), mat=TP); return plain(o)


def plain(o):
    V = [v.co for v in o.data.vertices]; ya, za = min(v.y for v in V), min(v.z for v in V); s = max(max(v.y for v in V) - ya, max(v.z for v in V) - za, 1.2); L = o.data.uv_layers[0].data
    for lp in o.data.loops: v = o.data.vertices[lp.vertex_index].co; L[lp.index].uv = (0.56 + 0.33 * (v.y - ya) / s, 0.37 + 0.30 * (v.z - za) / s)
    return o


def oak(o, L, w):
    """the picture's long beam over a timber L m long that lies along its own Y, w its height"""
    U = o.data.uv_layers[0].data; a = 0.02 + 0.6 * ((L * 7.3 + w * 31) % 1.0) * max(0, 1 - L / 3.2); X = [v.co.x for v in o.data.vertices]; x0, x1 = min(X), max(X); Z = [v.co.z for v in o.data.vertices]; z0, z1 = min(Z), max(Z)
    for p in o.data.polygons:
        n = p.normal
        for li in p.loop_indices: v = o.data.vertices[o.data.loops[li].vertex_index].co; c = (v.x - x0) / max(1e-4, x1 - x0) if abs(n.z) > 0.7 else (v.z - z0) / max(1e-4, z1 - z0); U[li].uv = (a + (v.y + L / 2) / 3.3, 0.747 + 0.062 * c)
    return o


def beam(y0, z0, y1, z1, w=0.15, x0=UF - 0.06, x1=UT):
    """an oak timber on the wall's face from (y0, z0) to (y1, z1), w wide"""
    L = math.hypot(y1 - y0, z1 - z0); return moved(oak(box((x1 - x0, L, w), at=((x0 + x1) / 2, 0, -w / 2), mat=TP), L, w), T_((0, (y0 + y1) / 2, (z0 + z1) / 2)) @ Matrix.Rotation(math.atan2(z1 - z0, y1 - y0), 4, "X"))


def casement(y, z, w, h):
    """a small lit window of leaded panes in an oak frame"""
    o = box((0.05, w, h), at=(UF + 0.01, y, z), mat=GA); L = o.data.uv_layers[0].data
    for lp in o.data.loops: v = o.data.vertices[lp.vertex_index].co; L[lp.index].uv = (0.10 + 0.80 * (v.y / w + 0.5), 0.06 + 0.40 * v.z / h)
    frame(y - w / 2, y + w / 2, z, z + h)


def frame(y0, y1, z0, z1, w=0.09):
    for a, b in ((y0 - w / 2, z0), (y1 + w / 2, z0)): beam(a, b - w, a, z1 + w, w, UF - 0.06, UT + 0.03)
    beam(y0, z1 + w / 2, y1, z1 + w / 2, w, UF - 0.06, UT + 0.03); beam(y0 - w * 1.8, z0 - w / 2, y1 + w * 1.8, z0 - w / 2, w, UF - 0.06, UT + 0.09)


def timbers():
    """every timber bay's own: the jetty's beam on its joists, the posts at its ends, the plate (sloped back under the roof)"""
    beam(-1.5, 0.14, 1.5, 0.14, 0.28, 0.0, UT + 0.07); oak(fin([(-0.2, 2.62), (UT, 2.62), (UT, 2.70), (0.16, 3.0), (-0.2, 3.0)], 3.0, mat=TP), 3.0, 0.38)
    for y in (-1.43, 1.43): beam(y, 0.28, y, 2.62, 0.14)
    for i in range(6): beam_end(-1.25 + 0.5 * i)


def beam_end(y): oak(box((0.36, 0.13, 0.17), at=(0.30, y, -0.17), mat=TP), 0.13, 0.17)


def timber_storeys():
    if k.want("H_WallUp"):
        # (a small lit casement between braced panels)
        panel(-1.5, 1.5, 0.0, 2.62); timbers(); casement(0, 1.36, 0.70, 0.98); beam(-1.36, 1.16, 1.36, 1.16)
        for s in (-1, 1): beam(s * 0.52, 0.28, s * 0.52, 2.62); beam(s * 1.36, 0.32, s * 0.60, 1.08, 0.13); beam(s * 0.60, 1.30, s * 1.36, 2.50, 0.13); beam(s * 0.44, 0.34, s * -0.44, 1.08, 0.12, UF - 0.06, UT - 0.02 * (s > 0))
        k.export("H_WallUp", KIT)
    if k.want("H_WallWindowUp"):
        w, z0, z1 = 0.45, 1.08, 2.28; panel(-1.5, -w, 0, 2.62); panel(w, 1.5, 0, 2.62); panel(-w, w, 0, z0); panel(-w, w, z1, 2.62); timbers(); frame(-w, w, z0, z1)
        for s in (-1, 1): beam(s * 0.62, 0.28, s * 0.62, 2.62); beam(s * 1.36, 0.36, s * 0.70, 1.55, 0.13); beam(s * 0.70, 1.75, s * 1.36, 1.75, 0.12); beam(s * 0.52, 0.34, s * -0.52, 0.92, 0.12, UF - 0.06, UT - 0.02 * (s > 0))
        k.export("H_WallWindowUp", KIT, hole=[2 * w, z0, z1])
    if k.want("H_WallWindow2Up"):
        w, z0, z1 = 0.90, 1.06, 2.24; panel(-1.5, -w, 0, 2.62); panel(w, 1.5, 0, 2.62); panel(-w, w, 0, z0); panel(-w, w, z1, 2.62); timbers(); frame(-w, w, z0, z1)
        for s in (-1, 1): beam(s * 1.08, 0.28, s * 1.08, 2.62, 0.13); beam(s * 0.33, 0.28, s * 0.33, 0.97, 0.12); beam(s * 1.0, 0.34, s * 0.42, 0.92, 0.11)
        k.export("H_WallWindow2Up", KIT, hole=[2 * w, z0, z1])
    if k.want("H_PillarUp"):
        # (the jettied corner: four posts round a core, so that it serves all four corners)
        plain(box((0.72, 0.72, 2.62), mat=TP))
        def side(): beam(-0.37, 0.28, -0.37, 2.62, 0.16, 0.28, 0.45); beam(-0.52, 0.14, 0.52, 0.14, 0.28, 0.0, 0.52); beam(-0.45, 2.60, 0.45, 2.60, 0.20, 0.0, 0.46)
        for i in range(4): put(side, rot=i * math.pi / 2)
        lathe([(0.44 * 1.414, 2.68), (0.2 * 1.414, 2.98), (0, 2.98)], mat=IR, seg=4, smooth=False).matrix_world = RZ(math.pi / 4); k.export("H_PillarUp", KIT)
    for nm, s in (("H_GableNeg", -1), ("H_GablePos", 1)):
        if k.want(nm):
            plain(prism([(-1.5, 0), (1.5, 0), (1.5 * s, 3.0)], UF + 0.2, at=((UF - 0.2) / 2, 0, 0), mat=TP)); q = 0.11 * 0.707
            beam(-s * 1.32 + s * q, 0.18 - q, s * 1.42 + s * q, 2.92 - q, 0.20); beam(-s * 1.22, 0.10, s * 1.5, 0.10, 0.20, 0.0, UT + 0.04); beam(s * 0.45, 0.2, s * 0.45, 1.80, 0.14); beam(s * 1.43, 0.2, s * 1.43, 2.72, 0.14); beam(s * 0.52, 1.10, s * 1.36, 1.10, 0.13); beam(s * 0.52, 0.28, s * 1.36, 1.02, 0.12); k.export(nm, KIT)


def walls():
    timber_storeys()
    for nm, gl in (("A_Wall", GA), ("L_Wall", GC)):
        if k.want(nm):
            # (blind tracery of three arches, a slim lit lancet in its middle one)
            slab(); head_course(); shafts(); strip(2.56, 0.16, 2.32, PN, OUT, 0.04, 3.0 / 2.56); plinth(); lancet(0.36, 1.60, 0.52, OUT + 0.03, gl, 0.0, 0.07); k.export(nm, KIT)
    if k.want("A_WallWindow"): window(0.92, 0.42, 1.95); head_course(); shafts(); plinth(); k.export("A_WallWindow", KIT, hole=[0.92, 0.42, 2.37])
    if k.want("A_WallWindow2"):
        window(1.24, 0.34, 2.08, False); head_course(); shafts(); plinth()
        for y in (-0.88, 0.88): colonnette(y, 0.23, 1.25, 0.055)
        k.export("A_WallWindow2", KIT, hole=[1.24, 0.34, 2.42])
    if k.want("A_Doorway"):
        # (the town's door leaf wants 116 by 218 cm, square; a moulded frame, shafts, a stone hood)
        cut(slab(), box((1.2, 1.16, 2.40), at=(0, 0, -0.22), mat=ST)); shafts(); head_course(); box((0.16, 1.72, 0.10), at=(OUT + 0.08, 0, 2.27), mat=ST)
        for sd in (-1, 1): colonnette(sd * 0.74, 0.0, 2.27, 0.065); box((0.10, 0.76, 0.16), at=(OUT + 0.05, sd * 1.12, 0), mat=ST)
        ring([(-0.58, 0), (-0.58, 2.18), (0.58, 2.18), (0.58, 0)], 0.08, 0.12, at=(OUT + 0.04, 0, 0), mat=ST); k.export("A_Doorway", KIT, door=[1.16, 2.18])
    if k.want("A_Pillar"):
        # (a corner shaft of eight sides)
        ngon(8, 0.33, 0, 2.78); ngon(8, 0.33, 2.78, 3.0, R1=0.20); nring(8, 0.33, [(-0.05, 0), (0.09, 0), (0.09, 0.3), (-0.05, 0.42)]); nring(8, 0.33, [(-0.05, 2.36), (0.12, 2.46), (0.12, 2.64), (-0.03, 2.80)]); k.export("A_Pillar", KIT)
    for p in ("A",):          # (the gable's triangles, their foot 3 m, rising to the side the roof's ridge is on: Unreal's +Y for GableNeg, Blender's -Y)
        for nm, s in (("GableNeg", -1), ("GablePos", 1)):
            if k.want(f"{p}_{nm}"): prism([(-1.5, 0), (1.5, 0), (1.5 * s, 3.0)], 0.40, mat=ST); k.export(f"{p}_{nm}", KIT)
    if k.want("H_Wall"):
        slab(); home_course()
        for y in (-0.31, 0.31): put(lambda: lancet(0.34, 1.05, 0.98, OUT + 0.02, GA, 0.0, 0.08), (0, y, 0))
        k.export("H_Wall", KIT)
    if k.want("H_WallWindow"): window(0.80, 0.80, 1.45, False); home_course(); k.export("H_WallWindow", KIT, hole=[0.80, 0.80, 2.25])
    if k.want("H_WallWindow2"): window(1.00, 0.62, 1.72, False); home_course(); k.export("H_WallWindow2", KIT, hole=[1.0, 0.62, 2.34])
    if k.want("H_Doorway"):
        cut(slab(), box((1.2, 1.16, 2.40), at=(0, 0, -0.22), mat=ST)); course(); ring([(-0.58, 0), (-0.58, 2.18), (0.58, 2.18), (0.58, 0)], 0.17, 0.12, at=(OUT + 0.05, 0, 0), mat=ST)
        box((0.20, 1.75, 0.12), at=(OUT + 0.10, 0, 2.35), mat=ST, bevel=0.02); k.export("H_Doorway", KIT, door=[1.16, 2.18])
    if k.want("H_Pillar"): box((0.52, 0.52, 2.84), mat=ST, bevel=0.05); box((0.64, 0.64, 0.14), at=(0, 0, 2.56), mat=ST, bevel=0.03); ngon(4, 0.26, 2.84, 3.0, R1=0.18); k.export("H_Pillar", KIT)
    if k.want("L_FlatRoof"): box((3.0, 3.0, 0.22), mat=ST); k.export("L_FlatRoof", KIT)
    if k.want("L_Parapet"):
        # (a traceried parapet over a copper gutter, a pinnacle in its middle: 1.27 m, the pinnacle 2.6 m)
        box((0.40, 3.0, 1.15), mat=ST); box((0.50, 3.0, 0.14), at=(0.10, 0, 0.0), mat=CP, bevel=0.03); strip(3.0, 0.17, 0.17, RN, 0.20, 0.06, 2.0); strip(3.0, 0.36, 0.78, PN, 0.20, 0.05, 2.0); put(lambda: strip(3.0, 0.24, 0.90, PN, 0.20, 0.05, 2.0), rot=math.pi)
        box((0.56, 3.0, 0.12), mat=ST, at=(0.0, 0, 1.15)); pinnacle(0.14, 0, 0.3, 0.36, 2.3, 3); k.export("L_Parapet", KIT)
    if k.want("L_ParapetCorner"):
        ngon(8, 0.52, 0, 1.9); mould(8, 0.52, 1.75, 0.24, 0.16); strip_ring(8, 0.52, 0.8, 0.5, RN, 0.5); around(8, 0.50, lambda: gablet(0.36, 1.95, 0.5, 0, 0.1, 0, False)); cone(8, 0.50, 1.95, 2.4, CU, 0, 0, rib=0.025, top=1.1); k.export("L_ParapetCorner", KIT)


# ------------------------------------------------------------------------------------------------ what is put on the buildings
def lamp_head(col):
    """a six-sided wrought lantern about its own foot, its flame lit"""
    lathe([(0.0, -0.10), (0.05, -0.08), (0.15, 0.0), (0.17, 0.03), (0.0, 0.03)], mat=IR, seg=6, smooth=False); lathe([(0.0, 0.03), (0.075, 0.08), (0.10, 0.2), (0.05, 0.34), (0.0, 0.46)], mat=col, seg=8)
    for i in range(6): a = TAU * i / 6; tube([(*polar(0.15, a), 0.02), (*polar(0.205, a), 0.52)], 0.012, IR, 4, caps=False)
    lathe([(0.0, 0.50), (0.24, 0.50), (0.25, 0.55), (0.14, 0.70), (0.06, 0.76), (0.05, 0.84), (0.0, 0.84)], mat=CU, seg=6, smooth=False); finial(0.82, 0.24, 0.035, seg=6)


def scroll(p0, p1, r=0.02, turns=1.1, size=0.12, side=1):
    """an iron arm from p0 to p1 (in the XZ plane) that ends in a curl"""
    a, b = Vector(p0), Vector(p1); P = [a.lerp(b, i / 5) + Vector((0, 0, math.sin(math.pi * i / 5) * 0.08 * side)) for i in range(6)]
    for i in range(1, 11): t = i / 10; q = size * (1 - 0.7 * t); g = TAU * turns * t; P.append(b + Vector((q * math.sin(g), 0, side * (size - q * math.cos(g)))))
    tube([tuple(p) for p in P], r, IR, 6)


def wall_lamp(col):
    """a lantern hung from an iron arm; its flame at (0.70, 0, -0.42) m from the arm's plate"""
    box((0.24, 0.14, 1.05), at=(-0.08, 0, -0.62), mat=IR, bevel=0.02); tube([(0.0, 0, 0.26), (0.30, 0, 0.40), (0.58, 0, 0.40), (0.70, 0, 0.28), (0.70, 0, 0.14)], 0.024, IR, 6)
    scroll((0.02, 0, -0.50), (0.36, 0, 0.02), 0.017); scroll((0.02, 0, 0.0), (0.22, 0, 0.12), 0.014, 1.0, 0.07); put(lambda: lamp_head(col), (0.70, 0, -0.66)); tube([(0.70, 0, 0.16), (0.70, 0, 0.36)], 0.02, IR, 6)


def lamp_post(col=AM, side=AM):
    """a street lamp of 4.9 m: a turned iron post, a lantern on its top and one at each side"""
    lathe([(0.0, -0.3), (0.34, -0.3), (0.34, 0.12), (0.24, 0.2), (0.22, 0.55), (0.28, 0.62), (0.12, 0.75), (0.075, 1.0), (0.065, 2.4), (0.11, 2.45), (0.11, 2.52), (0.06, 2.58), (0.05, 3.55), (0.12, 3.62), (0.05, 3.72), (0.0, 3.72)], mat=IR, seg=10)
    put(lambda: lamp_head(col), (0, 0, 3.80))
    for sd in (-1, 1):
        tube([(0, 0, 2.55), (0, sd * 0.30, 2.50), (0, sd * 0.55, 2.62), (0, sd * 0.62, 2.80), (0, sd * 0.62, 2.88)], 0.022, IR, 6); put(lambda: scroll((0, 0, 2.05), (0.30, 0, 2.36), 0.015, 1.0, 0.08), rot=sd * math.pi / 2); put(lambda: lamp_head(side), (0, sd * 0.62, 2.95), scale=0.82)


def alembic():
    """the great alembic, 4.3 m: a copper furnace foot, a round vessel of blue glass in a brass cage, a line of violet light at the liquor's top, its swan neck to a second flask"""
    lathe([(1.0, 0), (1.0, 0.14), (0.8, 0.22), (0.72, 0.6), (0.95, 0.74), (0.95, 0.84), (0.0, 0.84)], mat=CP, seg=20); around(5, 0.72, lambda: pane(0.26, 0.34, 0.12, 0.2, 0.03, mat=AM), 0.3)
    Z = 1.78; r = 0.98
    glass(lathe([(r * math.sin(a), Z - r * math.cos(a)) for a in [math.pi * (0.04 + 0.54 * i / 8) for i in range(9)]], mat=GC, seg=24), Z - r, Z + r); lathe([(r * 1.004 * math.sin(a), Z - r * 1.004 * math.cos(a)) for a in (math.pi * 0.575, math.pi * 0.6, math.pi * 0.625)], mat=VI, seg=24)
    o = lathe([(r * math.sin(a), Z - r * math.cos(a)) for a in [math.pi * (0.62 + 0.30 * i / 5) for i in range(6)]], mat=GC, seg=24); glass(o, Z - r, Z + r)
    for i in range(8): a = TAU * i / 8; tube([(*polar(r * 1.03 * math.sin(b), a), Z - r * 1.03 * math.cos(b)) for b in [math.pi * (0.08 + 0.86 * j / 10) for j in range(11)]], 0.028, BR, 5, caps=False)
    torus(r * 1.03, 0.05, BR, 32, 6, Z)
    lathe([(0.30, Z + 0.93), (0.34, Z + 1.0), (0.26, Z + 1.06), (0.24, Z + 1.35), (0.44, Z + 1.55), (0.46, Z + 1.75), (0.28, Z + 1.98), (0.0, Z + 2.06)], mat=CP, seg=16); finial(Z + 2.02, 0.5, 0.06)
    tube([(0.0, 0.36, Z + 1.66), (0.0, 0.8, Z + 1.78), (0.0, 1.25, Z + 1.55), (0.0, 1.50, Z + 1.05), (0.0, 1.55, Z + 0.35), (0.0, 1.55, 1.40)], 0.085, CP, 8)
    glass(lathe([(0.0, 0.62), (0.26, 0.66), (0.40, 0.86), (0.36, 1.08), (0.14, 1.28), (0.12, 1.44), (0.17, 1.46), (0.0, 1.46)], at=(0, 1.55, 0), mat=GC, seg=16), 0.6, 1.5); lathe([(0.385, 0.965), (0.378, 1.02)], at=(0, 1.55, 0), mat=CY, seg=16); lathe([(0.0, 0), (0.42, 0.0), (0.42, 0.08), (0.12, 0.14), (0.12, 0.5), (0.38, 0.62), (0.42, 0.78), (0.36, 0.80), (0.0, 0.66)], at=(0, 1.55, 0), mat=BR, seg=12)
    for y, z in ((1.44, Z + 1.2), (1.52, Z + 0.72)): moved(torus(0.11, 0.03, BR, 12, 5), T_((0, y, z)))


def orrery_base(s=1.0):
    ngon(8, 1.5 * s, -0.6 * s, 0.35 * s); ngon(8, 1.15 * s, 0.35 * s, 0.7 * s); strip_ring(8, 1.15 * s, 0.38 * s, 0.28 * s, RN, 0.6)
    lathe([(0.55 * s, 0.7 * s), (0.55 * s, 0.85 * s), (0.2 * s, 1.0 * s), (0.14 * s, 2.0 * s), (0.28 * s, 2.15 * s), (0.12 * s, 2.35 * s), (0.08 * s, 3.1 * s), (0.0, 3.1 * s)], mat=BR, seg=16)


def orrery_arms(i):
    """one turning part of an orrery about its own middle: 0 the lit sun and a near world, 1 a ring and three worlds, 2 the great ring of runes"""
    if i == 0:
        ball(0.52, (0, 0, 0), VI, 20); torus(0.60, 0.035, BR, 32, 6); tube([(0.5, 0, 0), (1.02, 0, 0), (1.12, 0, 0.10)], 0.03, BR, 6); ball(0.16, (1.16, 0, 0.20), CP)
    if i == 1:
        torus(1.62, 0.05, BR, 48, 6); torus(1.45, 0.02, BR, 48, 5); torus(0.72, 0.03, BR, 32, 6)
        for a, r, m in ((0.4, 0.26, CU), (2.5, 0.20, CY), (4.4, 0.14, BR)): ball(r, (*polar(1.62, a), 0.0), m)
        for a in (1.2, 1.2 + math.pi): tube([(*polar(0.45, a), 0), (*polar(1.6, a), 0)], 0.025, BR, 5)
    if i == 2:
        fitv(lathe([(2.36, -0.12), (2.36, 0.12)], mat=RN, seg=48), -0.12, 0.12); lathe([(2.30, -0.15), (2.38, -0.15), (2.38, -0.12), (2.34, -0.12), (2.34, 0.12), (2.38, 0.12), (2.38, 0.15), (2.30, 0.15), (2.30, -0.15)], mat=BR, seg=48, smooth=False)
        for a, r, m in ((0.0, 0.32, CU), (2.1, 0.22, AM), (4.0, 0.26, CP)): ball(r, (*polar(2.36, a), 0.0), m)
        moved(torus(0.40, 0.09, BR, 24, 4), T_((2.36, 0, 0)) @ Matrix.Rotation(0.5, 4, "X"))
        for a in (1.0, 1.0 + math.pi): tube([(*polar(0.45, a), 0), (*polar(2.32, a), 0)], 0.025, BR, 5)


def flask(at, r, h, col):
    """a stoppered flask of blue glass in a brass collar, a line of light at its liquor's top"""
    glass(lathe([(0, 0), (r * 0.7, 0.02), (r, h * 0.22), (r * 0.9, h * 0.42), (r * 0.32, h * 0.62), (r * 0.28, h * 0.78)], at=at, mat=GC, seg=12), 0, h); lathe([(r * 0.93, h * 0.385), (r * 0.915, h * 0.425)], at=at, mat=col, seg=12)
    lathe([(r * 0.30, h * 0.74), (r * 0.42, h * 0.78), (r * 0.42, h * 0.84), (r * 0.25, h * 0.86), (r * 0.30, h * 0.96), (0, h)], at=at, mat=BR, seg=10); lathe([(0, -0.05), (r * 0.8, -0.05), (r * 0.8, 0.02), (r * 0.98, h * 0.12), (r * 1.04, h * 0.14), (r * 0.9, h * 0.10)], at=at, mat=CP, seg=12)


def pipe_flask():
    """on a wall between two bays, from the ground 5.4 m up: copper pipes in brass collars, a gauge, two great flasks on an iron shelf"""
    for y, z1 in ((-0.52, 5.2), (-0.30, 5.4)): tube([(0.16, y, -0.3), (0.16, y, z1 - 0.3), (0.08, y, z1 - 0.08), (-0.20, y, z1)], 0.075, CP, 8)
    tube([(0.16, 0.52, -0.3), (0.16, 0.52, 1.0), (0.16, 0.40, 1.12), (0.16, -0.12, 1.12), (0.16, -0.30, 1.12)], 0.055, CU, 8); tube([(0.24, 0.0, 2.62), (0.20, 0.0, 3.3), (0.16, -0.1, 3.42), (0.16, -0.30, 3.42)], 0.045, BR, 8); tube([(0.26, 0.47, 2.5), (0.20, 0.47, 3.9), (0.16, 0.36, 4.05), (0.16, -0.30, 4.05)], 0.045, BR, 8)
    for y in (-0.52, -0.30):
        for z in (0.5, 2.0, 3.6, 4.7): lathe([(0.075, -0.06), (0.11, -0.05), (0.11, 0.05), (0.075, 0.06)], at=(0.16, y, z), mat=BR, seg=10)
    for z in (0.62, 2.12, 4.6): box((0.34, 0.42, 0.05), at=(-0.03, -0.41, z), mat=IR)
    box((0.72, 0.98, 0.07), at=(0.16, 0.24, 1.62), mat=IR)
    for y in (-0.12, 0.60): fin([(-0.2, 1.62), (0.42, 1.62), (-0.2, 1.05)], 0.04, y, IR)
    flask((0.24, 0.0, 1.74), 0.22, 0.95, CY); flask((0.26, 0.47, 1.74), 0.20, 0.82, VI)
    M = T_((0.22, -0.41, 2.75)) @ RY(math.pi / 2); moved(lathe([(0, -0.1), (0.26, -0.1), (0.26, 0.06), (0.21, 0.09), (0.21, 0.05), (0.0, 0.05)], mat=BR, seg=20), M); moved(lathe([(0, 0.0), (0.20, 0), (0.20, 0.06), (0, 0.06)], mat=AM, seg=16, smooth=False), M); bars([(-0.41, 2.75, -0.31, 2.86)], 0.025, 0.29, 0.02, IR)


def glass_dome():
    """made 8 m wide: a drum of eight pairs, blue leaded glass between copper ribs, a cupola with a cyan light"""
    R, H = 3.55, 1.5; ngon(16, R, 0, H); mould(16, R, 0.0, 0.4, 0.4); mould(16, R, H - 0.18, 0.34, 0.34); strip_ring(16, R, 0.62, 0.42, RN); L = []
    for i in range(9): a = i / 8 * math.pi / 2 * 0.94; L.append((R * 1.02 * math.cos(a) ** 0.9, H + 0.14 + 3.5 * math.sin(a)))
    o = lathe(L, mat=GC, seg=32); uv = o.data.uv_layers[0].data; hi = L[-1][1]
    for p in o.data.polygons:          # (one window's width between two ribs, its height from the drum to the crown)
        q = [o.data.vertices[o.data.loops[li].vertex_index].co for li in p.loop_indices]; am = math.atan2(sum(v.y for v in q), sum(v.x for v in q)) / TAU * 16; j = math.floor(am)
        for li, v in zip(p.loop_indices, q): a = math.atan2(v.y, v.x) / TAU * 16; a += 16 * round((am - a) / 16); uv[li].uv = (0.04 + 0.92 * min(1, max(0, a - j)), 0.05 + 0.68 * (v.z - H) / (hi - H))
    for j in range(16): a = TAU * j / 16; tube([(q * 1.01 * math.cos(a), q * 1.01 * math.sin(a), z) for q, z in L], 0.065, CU, seg=5, caps=False)
    for i in (3, 6): torus(L[i][0] * 1.012, 0.05, CU, 32, 5, L[i][1])
    r, z = L[-1]; lathe([(r * 1.25, z - 0.1), (r * 1.3, z + 0.08), (0, z + 0.14)], mat=CP, seg=24); lantern(0.52, z + 0.16, 0.9, glow=CY, needle=3.0, n=8); return 2 * (R + 0.45)


def oriel():
    """a bay of leaded windows standing out of an upper storey, its own copper cap; its floor at z 0, its corbel under it"""
    nring(8, 0.0, [(0.0, -1.15), (0.14, -1.0), (0.20, -0.8), (0.46, -0.42), (0.56, -0.16), (0.76, -0.1), (0.76, 0.0), (0, 0.0)]); ngon(8, 0.68, 0.0, 2.25); mould(8, 0.68, 0.42, 0.14, 0.1); mould(8, 0.68, 2.12, 0.26, 0.16); strip_ring(8, 0.68, 0.02, 0.42, PN, 3.0)
    for a in (-math.pi / 4, 0, math.pi / 4): put(lambda: lancet(0.42, 1.42, 0.62, 0, GA, 0, 0.05), (*polar(0.68, a), 0), a)
    for a in (-math.pi / 2, math.pi / 2): put(lambda: lancet(0.24, 1.42, 0.62, 0, GA, 0, 0.05), (0.12, math.copysign(0.68, a), 0), a)
    cone(8, 0.80, 2.36, 1.75, CU, 0, 0, rib=0.022, sag=0.1, top=0.8)


def awning(striped):
    """a shop's awning, 2.7 m wide, 1.4 m out, falling 55 cm to a cut valance; its top edge at z 0 on the wall"""
    n = 6; w = 2.7 / n; D = 1.4; Z = 0.55
    for i in range(n):
        y = (i + 0.5) * w - 1.35; m = CL if striped and i % 2 else BA; P = [(-0.2 + (D + 0.2) * j / 4, 0.0 - Z * (j / 4) - 0.07 * math.sin(math.pi * j / 4)) for j in range(5)]
        o = fin(P + [(a, b - 0.02) for a, b in reversed(P)], w, y, m); v = prism([(-w / 2, -Z + 0.0), (-w / 2, -Z - 0.16), (-w / 4, -Z - 0.24), (0, -Z - 0.27), (w / 4, -Z - 0.24), (w / 2, -Z - 0.16), (w / 2, -Z + 0.0)], 0.02, at=(D, y, 0), mat=m)
        if m == BA:
            for q in (o, v):          # (a plain part of the banner's picture)
                for lp in q.data.loops: c = q.data.vertices[lp.vertex_index].co; q.data.uv_layers[0].data[lp.index].uv = (0.2 + 0.18 * ((c.x + c.y * 0.9) % 3.0), 0.12 + 0.15 * (c.z + 1 + abs(c.x)))
    for y in (-1.30, 1.30): tube([(-0.2, y, -0.75), (D - 0.02, y, -Z - 0.03)], 0.018, IR, 5); tube([(-0.2, y, -0.03), (D - 0.02, y, -Z - 0.03)], 0.016, IR, 5)
    tube([(D - 0.02, -1.35, -Z - 0.02), (D - 0.02, 1.35, -Z - 0.02)], 0.02, IR, 5)


def dressing():
    if k.want("Turret"):
        # (over a gable's middle: an eight-sided drum of lit windows, a green dome, a cupola, a needle; its foot 1.5 m under the ridge)
        ngon(8, 1.12, -1.5, 2.1); mould(8, 1.12, 0.05, 0.22, 0.14); mould(8, 1.12, 1.95, 0.34, 0.26); around(8, 1.12, lambda: lancet(0.46, 1.25, 0.45, 0, GA, 0, 0.07))
        dome(1.22, 2.26, 1.15, ribs=8, seg=24); lantern(0.36, 3.36, 0.62, n=6, needle=2.4); k.export("Turret", KIT)
    if k.want("Fleche"):
        # (a slender spire on the ridge)
        ngon(8, 0.62, -1.0, 1.5); mould(8, 0.62, 0.0, 0.2, 0.12); around(4, 0.62, lambda: lancet(0.34, 1.0, 0.32, 0, GC, 0.55, 0.06)); mould(8, 0.62, 1.42, 0.24, 0.18)
        for i in range(4): pinnacle(*polar(0.74, TAU * (i + 0.5) / 4), 0.9, 0.18, 1.7, 2, point=False)
        cone(8, 0.62, 1.6, 6.2, CU, 7, 0.17, rib=0.025, top=1.5); k.export("Fleche", KIT)
    if k.want("RidgeFinial"):
        lathe([(0.0, -0.4), (0.30, -0.34), (0.32, 0.0), (0.20, 0.12), (0.0, 0.14)], mat=CP, seg=8, smooth=False); finial(0.1, 1.9, 0.17, mat=CU); moved(disc_ring(0.24, 0.30, 0, 0.05, BR, 16), T_((0, 0, 0.77))); bars([(-0.24, 0.77, 0.24, 0.77)], 0.04, 0, 0.04, BR); k.export("RidgeFinial", KIT)
    for nm, col, sd in (("RuneCircleC", CY, 3), ("RuneCircleV", VI, 8)):
        if k.want(nm):
            # (a stone roundel with its circle of light, 1.7 m across, about its middle)
            moved(lathe([(0.0, -0.20), (0.85, -0.20), (0.85, 0.06), (0.78, 0.10), (0.72, 0.05), (0.0, 0.05)], mat=ST, seg=32, smooth=False), RY(math.pi / 2)); rune_circle(0.70, col, sd, 8, 3, 0.065, 40, 0.032); k.export(nm, KIT)
    if k.want("RuneFrieze"):
        # (one bay of the runes under the topmost storey's course, 25 cm high; its middle's height is its origin)
        box((0.12, 3.0, 0.25), at=(-0.20, 0, -0.125), mat=ST); strip(3.0, -0.085, 0.17, RN, -0.15, 0.03, 2.0)
        for z in (-0.125, 0.09): box((0.17, 3.0, 0.035), at=(-0.175, 0, z), mat=ST)
        k.export("RuneFrieze", KIT)
    for nm, two in (("AwningStriped", True), ("AwningBlue", False)):
        if k.want(nm): awning(two); k.export(nm, KIT)
    if k.want("BannerCopper"):
        # (hung across the street's way from a pole that stands 1.4 m out of the wall: read from down the street, from both sides)
        tube([(-0.2, 0, 0.1), (1.42, 0, 0.1)], 0.032, IR, 6); lathe([(0, -0.09), (0.06, -0.03), (0.06, 0.03), (0, 0.15)], at=(0, 0, 0), mat=BR, seg=8).matrix_world = T_((1.44, 0, 0.1)) @ RY(math.pi / 2)
        tube([(-0.2, 0, 0.62), (0.5, 0, 0.40), (1.0, 0, 0.12)], 0.018, IR, 5); put(lambda: scroll((-0.18, 0, -0.42), (0.18, 0, 0.0), 0.016, 1.0, 0.08)); put(lambda: pennant(0.92, 3.3, 0.0, 0.10, BC), (0.84, 0, 0), math.pi / 2); k.export("BannerCopper", KIT)
    for nm, cloth in (("BannerLong", BA), ("BannerLongC", BC)):
        if not k.want(nm): continue
        tube([(-0.2, 0, 0.12), (0.40, 0, 0.12)], 0.03, IR, 6); tube([(-0.2, 0, -0.30), (0.30, 0, 0.1)], 0.02, IR, 6); tube([(0.34, -0.60, 0.1), (0.34, 0.60, 0.1)], 0.028, BR, 8)
        for y in (-0.62, 0.62): lathe([(0, -0.09), (0.06, -0.03), (0.06, 0.03), (0, 0.13)], at=(0.34, y, 0.1), mat=BR, seg=8)
        pennant(1.02, 4.9, 0.34, 0.09, cloth); k.export(nm, KIT)
    for nm, col in (("LampWallA", AM), ("LampWallC", CY), ("LampWallV", VI)):
        if k.want(nm): wall_lamp(col); k.export(nm, KIT, light_m=[0.70, 0, -0.42])
    if k.want("LampPost"): lamp_post(); k.export("LampPost", KIT, light_m=[0, 0, 4.0])
    if k.want("Oriel"): oriel(); k.export("Oriel", KIT)
    if k.want("GlassDome"): w = glass_dome(); k.export("GlassDome", KIT, wide=w)
    if k.want("Alembic"): alembic(); k.export("Alembic", KIT)
    if k.want("Orrery"):
        orrery_base(0.8)
        for i, t in ((0, 0.0), (1, 0.42), (2, -0.24)): put(lambda: orrery_arms(i), (0, 0, 2.75), 0.5 * i, t, 0.72)
        k.export("Orrery", KIT)
    if k.want("PipeFlask"): pipe_flask(); k.export("PipeFlask", KIT)


# ------------------------------------------------------------------------------------------------ the towers
def clad(w, z, h, row=3.0, ku=1.0, x=0.0):
    """a face w m wide dressed with rows of blind tracery"""
    n = max(1, round(h / row))
    for i in range(n): strip(w, z + i * h / n, h / n, PN, x, 0.05, ku)


def ribs(ys, z, h, w=0.14, d=0.30, top=0.0):
    """thin shafts up a face, the lines that make a tower soar; a small pinnacle on each (top m high)"""
    for y in ys:
        box((d, w, h), at=(d / 2 - 0.02, y, z), mat=ST)
        if top and abs(y) > 0.01: pinnacle(d / 2, y, z + h, w * 1.7, top, 3)


def pier(sx, sy, d, w, z0, z1, steps=2, top=3.6, rows=4):
    """a corner buttress: a square pier that steps in as it rises, a pinnacle on it"""
    h = (z1 - z0) / steps
    for i in range(steps):
        q = w * (1 - 0.14 * i); e = d - (w - q) * 0.5; box((q, q, h + 0.02), at=(sx * e, sy * e, z0 + i * h), mat=ST); put(lambda: around(4, q / 2, lambda: strip(q * 0.72, z0 + i * h + 0.5, h - 1.0, PN, 0, 0.05, 2.0 / (q * 0.72) * 0.5 * 1.0)), (sx * e, sy * e, 0)); box((q + 0.24, q + 0.24, 0.26), at=(sx * e, sy * e, z0 + (i + 1) * h - 0.2), mat=ST, bevel=0.06)
    pinnacle(sx * e, sy * e, z1, q * 0.86, top, rows)


def stage(w, z, h, n, ww, wh, mat, z_w=1.2, gable=0.0, panel=0.0, rune=False):
    """a square storey of a tower: n lit lancets a face between shafts, a band of blind tracery, a cornice"""
    box((w, w, h), at=(0, 0, z), mat=ST); g = w * 0.74 / n
    def face():
        for i in range(n): put(lambda: lancet(ww, wh, z + z_w, 0, mat, gable, 0.16), (0, (i - (n - 1) / 2) * g, 0))
        for i in range(n + 1): colonnette((i - n / 2) * g, z + 0.3, h - 1.0, 0.09, 0.0, 6)
        if panel: strip(w - 0.3, z + h - 0.7 - panel, panel, PN, 0.0, 0.07, 2.2 / panel)
        if rune: strip(w - 0.3, z + h - 0.62, 0.40, RN, 0.0, 0.10)
    around(4, w / 2, face)
    for e, zz, hh in ((0.5, z + h - 0.24, 0.24), (0.28, z + h - 0.72, 0.12), (0.36, z, 0.3)): box((w + e, w + e, hh), at=(0, 0, zz), mat=ST, bevel=0.06)


def battlement(w, z, h=1.0, n=5):
    """an open parapet of little gables round a square top"""
    def face():
        strip(w, z, h * 0.62, PN, -0.16, 0.16, 4.0); box((0.26, w, 0.1), at=(-0.08, 0, z + h * 0.62), mat=ST)
        for i in range(n): prism([(-w / n * 0.42, z + h * 0.7), (w / n * 0.42, z + h * 0.7), (0, z + h * 1.35)], 0.14, at=(-0.08, (i - (n - 1) / 2) * w / n, 0), mat=ST)
    around(4, w / 2, face)


def rose(r, z, x):
    """a rose window: a star of blue glass in stone tracery"""
    o = moved(lathe([(0, 0), (r, 0), (r, 0.05), (0, 0.05)], mat=GC, seg=32, smooth=False), T_((x, 0, z)) @ RY(math.pi / 2)); L = o.data.uv_layers[0].data
    for lp in o.data.loops: v = o.data.vertices[lp.vertex_index].co; L[lp.index].uv = (0.5 + v.y / r * 0.44, 0.845 + v.x / r * 0.115)
    for a, b, d in ((r, r * 1.16, 0.24), (r * 0.66, r * 0.72, 0.12), (r * 0.28, r * 0.35, 0.12)): moved(disc_ring(a, b, x + 0.10, d, ST, 32), T_((0, 0, z)))
    moved(bars([(*polar(r * 0.33, TAU * (i + 0.5) / 12), *polar(r * 1.0, TAU * (i + 0.5) / 12)) for i in range(12)], r * 0.05, x + 0.10, 0.1, ST), T_((0, 0, z)))


def oct_storey(R, z, h, ww, wh, mat, gable=0.0, z_w=0.7, pins=0.0, n=8):
    ngon(n, R, z, z + h); mould(n, R, z, 0.3, 0.2); mould(n, R, z + h - 0.3, 0.36, 0.3); around(n, R, lambda: lancet(ww, wh, z + z_w, 0, mat, gable, 0.11))
    if pins:
        for i in range(n): pinnacle(*polar(R / math.cos(math.pi / n) + 0.12, TAU * (i + 0.5) / n), z + 0.2, 0.3, pins, 3)


def portal():
    """a deep pointed doorway of nested mouldings, a lit fan over a dark leaf"""
    for i, (w, h) in enumerate(((1.7, 3.3), (2.2, 3.62), (2.7, 3.94))): ring(arch(w, h, h - w * 0.8, n=6, z=0.3), 0.26, 0.30, at=(0.12 + 0.16 * i, 0, 0), mat=ST)
    pane(1.7, 3.3, 3.3 - 1.36, 0.3, 0.02, mat=GA); gablet(3.5, 3.2, 2.1, 0.30, 0.45, 4)
    for sd in (-1, 1): pinnacle(0.3, sd * 1.95, -0.3, 0.42, 5.0, 3)


def spire_minster():
    """56 m on 12 x 12: the great stepped spire: three storeys that draw in between tall buttresses, an eight-sided lantern, a crocketed point"""
    box((10.6, 10.6, 0.9), at=(0, 0, -0.6), mat=ST); W = (7.6, 6.2, 4.9); Z = (0.0, 12.0, 24.0, 33.0)
    for i, w in enumerate(W):
        z, h = Z[i], Z[i + 1] - Z[i]; box((w, w, h), at=(0, 0, z), mat=ST)
        for e, zz, hh in ((0.6, z + h - 0.3, 0.3), (0.36, z + h - 1.0, 0.14)): box((w + e, w + e, hh), at=(0, 0, zz), mat=ST, bevel=0.06)
    def low():
        portal(); clad(7.0, 5.6, 5.2, 5.2, 1.6); rose(1.30, 8.3, 0.05); strip(7.4, 11.08, 0.44, RN, 0.0, 0.10)
        for sd in (-1, 1): put(lambda: lancet(0.62, 4.6, 5.8, 0.05, GA, 1.5, 0.12), (0, sd * 2.25, 0))
        ribs((-3.0, -1.55, 1.55, 3.0), 5.4, 7.6, 0.18, 0.42, 0.0)
    around(4, W[0] / 2, low)
    def mid():
        clad(5.8, 12.4, 10.4, 5.2, 2.0)
        for sd in (-1, 1): put(lambda: lancet(1.0, 8.0, 13.6, 0.05, GC, 2.0, 0.14), (0, sd * 1.05, 0))
        ribs((-2.2, 0.0, 2.2), 12.4, 13.0, 0.18, 0.40)
        for y in (-2.2, 2.2): put(lambda: pinnacle(0.2, 0, 25.4, 0.32, 3.4, 2), (0, y, 0))
    around(4, W[1] / 2, mid)
    def high():
        clad(4.6, 24.3, 7.6, 3.8, 2.0)
        for sd in (-1, 1): put(lambda: lancet(0.78, 5.6, 25.2, 0.05, GA, 1.7, 0.12), (0, sd * 0.85, 0))
        ribs((-1.7, 0.0, 1.7), 24.3, 9.6, 0.15, 0.34, 3.0)
    around(4, W[2] / 2, high)
    for sx in (-1, 1):
        for sy in (-1, 1): pier(sx, sy, 4.25, 1.45, -0.6, 14.5, 3, 6.2, 4); pier(sx, sy, 3.40, 1.05, 12.0, 26.5, 2, 6.0, 4); pier(sx, sy, 2.70, 0.80, 24.0, 35.0, 2, 6.6, 5)
    # (flying arches from the buttresses to the storey behind)
    for i in range(4):
        for r, z in ((3.7, 18.5), (3.0, 30.0)): put(lambda: fin([(r + 1.5, z - 3.2), (r + 1.5, z - 2.2), (r - 0.3, z + 0.6), (r - 0.3, z - 0.6), (r + 0.4, z - 1.5)], 0.34), rot=math.pi / 4 + i * math.pi / 2)
    oct_storey(1.95, 33.0, 6.0, 0.80, 4.2, GC, 1.5, 0.9); battlement(5.0, 33.0, 1.0, 4)
    for i in range(8): pinnacle(*polar(2.35, TAU * (i + 0.5) / 8), 33.0, 0.32, 8.6, 5)
    around(8, 1.98, lambda: gablet(1.5, 38.7, 2.0, 0, 0.2, 2)); cone(8, 1.95, 38.8, 15.0, ST, 15, 0.38, rib=0.08, sag=0.07); around(4, 1.72, lambda: (box((0.6, 0.64, 1.45), at=(-0.27, 0, 40.45), mat=ST), lancet(0.42, 1.2, 40.6, 0.02, GA, 0.8, 0.08, False)))
    for z, r in ((44.2, 1.12), (48.6, 0.56)): mould(8, r, z, 0.3, 0.14)
    star_finial(53.4, 3.0, 0.60)


def spire_cluster():
    """41 m on 9 x 9: a great eight-sided shaft with four copper-capped turrets that climb round it"""
    box((8.7, 8.7, 0.9), at=(0, 0, -0.6), mat=ST); box((6.2, 6.2, 8.5), mat=ST); box((6.7, 6.7, 0.3), at=(0, 0, 8.2), mat=ST, bevel=0.06)
    def face(): clad(3.9, 3.9, 3.9, 3.9, 1.6); put(portal, scale=0.86); lancet(1.0, 1.85, 5.72, 0.05, GA, 0, 0.14); strip(4.4, 7.72, 0.40, RN, 0, 0.1)
    around(4, 3.1, face); battlement(6.4, 8.5, 1.0, 5)
    ngon(8, 2.5, 8.5, 26.0); tier = lambda z, h, m, n: (strip_ring(8, 2.5, z + 0.3, h * 0.5 - 0.3, PN, 2.0, 0.05), strip_ring(8, 2.5, z + h * 0.5, h * 0.5 - 0.3, PN, 2.0, 0.05), around(8, 2.55, lambda: lancet(0.72, h - 3.4, z + 1.2, 0, m, 1.8, 0.11)), mould(8, 2.5, z + h - 0.3, 0.4, 0.28))
    tier(8.5, 8.6, GC, 0); tier(17.1, 8.6, GA, 1); strip_ring(8, 2.5, 25.1, 0.44, RN, 1.0, 0.09)
    for i in range(8): a = TAU * (i + 0.5) / 8; put(lambda: ribs((0,), 8.5, 18.0, 0.26, 0.42), (*polar(2.6, a), 0), a)
    around(8, 2.45, lambda: gablet(1.85, 25.9, 2.2, 0, 0.2, 3)); cone(8, 2.15, 26.0, 13.0, ST, 14, 0.38, rib=0.08, sag=0.10); star_finial(38.7, 2.8, 0.55)
    for i in range(8): pinnacle(*polar(2.86, TAU * (i + 0.5) / 8), 25.6, 0.36, 5.4, 4)
    for i, H in enumerate((15.0, 19.5, 23.5, 11.5)):
        a = math.pi / 4 + i * math.pi / 2; x, y = polar(3.95, a)
        def turret():
            ngon(8, 1.02, -0.6, H); nring(8, 1.02, [(-0.05, 1.3), (0.24, 0.9), (0.24, -0.6)]); mould(8, 1.02, 8.3 if H > 12 else 5.6, 0.3, 0.16)
            for j, zz in enumerate(range(3, int(H) - 5, 3)): put(lambda: lancet(0.42, 1.7, zz, 1.02, GA, 0, 0.09), rot=j * math.pi / 4 - math.pi / 4)
            mould(8, 1.02, H - 3.5, 0.5, 0.34); strip_ring(8, 1.02, H - 6.8, 3.1, PN, 1.0, 0.04); ngon(8, 1.26, H - 3.05, H); around(8, 1.26, lambda: lancet(0.46, 1.7, H - 2.6, 0, GA, 0, 0.08)); strip_ring(8, 1.26, H - 0.66, 0.36, RN, 0.5); mould(8, 1.26, H - 0.24, 0.34, 0.26)
            cone(8, 1.42, H + 0.05, 5.6, CU, 0, 0, rib=0.045, sag=0.16, top=2.3)
        put(turret, (x, y, 0), a)
        # (an arm of stone back to the shaft, at two heights where the turret stands clear of the base)
        for zz in (H - 4.6, H - 9.0):
            if zz > 10: put(lambda: fin([(2.3, zz + 1.5), (3.2, zz + 0.4), (3.2, zz - 0.8), (2.9, zz - 0.1), (2.3, zz + 0.5)], 0.4), rot=a)


def spire_copper():
    """42 m on 6 x 6: a square tower, a gallery held out on corbels with a band of runes, a columned lantern, copper bulb over bulb, a long needle"""
    box((5.7, 5.7, 0.9), at=(0, 0, -0.6), mat=ST); box((4.5, 4.5, 6.0), mat=ST); box((4.2, 4.2, 9.0), at=(0, 0, 6.0), mat=ST); around(4, 2.25, lambda: put(portal, scale=0.72)); around(4, 2.1, lambda: (clad(3.6, 6.3, 7.6, 3.8, 1.8), lancet(1.15, 6.0, 7.0, 0.05, GA, 1.6, 0.15), ribs((-1.15, 1.15), 6.2, 7.6, 0.16, 0.34)))
    for sx in (-1, 1):
        for sy in (-1, 1): box((0.8, 0.8, 15.2), at=(sx * 2.12, sy * 2.12, -0.6), mat=ST, bevel=0.1); box((1.05, 1.05, 0.3), at=(sx * 2.12, sy * 2.12, 5.8), mat=ST, bevel=0.08); box((1.05, 1.05, 1.4), at=(sx * 2.12, sy * 2.12, -0.6), mat=ST, bevel=0.1)
    for i, e in enumerate((0.3, 0.7, 1.1)): box((4.2 + e, 4.2 + e, 0.42), at=(0, 0, 14.4 + i * 0.4), mat=ST, bevel=0.08)
    W = 5.7
    def corbels():
        for y in (-1.8, -0.9, 0, 0.9, 1.8): fin([(-0.1, 13.8), (0.78, 15.6), (-0.1, 15.6)], 0.26, y)
    around(4, 2.1, corbels); box((W, W, 1.5), at=(0, 0, 15.6), mat=ST); around(4, W / 2, lambda: strip(W, 15.95, 0.72, RN, 0.0, 0.06, 0.55))
    for z in (15.6, 16.95): box((W + 0.3, W + 0.3, 0.2), at=(0, 0, z), mat=CP, bevel=0.05)
    battlement(W, 17.1, 0.9, 6)
    for sx in (-1, 1):
        for sy in (-1, 1): q = (sx * 2.6, sy * 2.6); lathe([(0.42, 17.1), (0.42, 18.0), (0.2, 18.2), (0.2, 18.5)], at=(*q, 0), mat=ST, seg=8); ball(0.38, (*q, 18.75), BR); finial(19.05, 1.5, 0.12, q)
    oct_storey(1.75, 17.1, 5.2, 0.8, 3.5, GA, 0.0, 0.9)
    for i in range(8): lathe([(0.2, 17.1), (0.2, 17.4), (0.13, 17.55), (0.12, 21.4), (0.22, 21.8), (0.22, 21.95)], at=(*polar(2.12, TAU * (i + 0.5) / 8), 0), mat=CP, seg=8)
    mould(8, 2.0, 21.8, 0.5, 0.35, CP); t = dome(2.1, 22.25, 2.5, ribs=8, seg=24, onion=0.12)
    ngon(8, 0.85, t - 0.25, t + 2.3, CP); around(8, 0.85, lambda: pane(0.38, 1.6, 1.15, t + 0.3, 0.02, mat=GA)); mould(8, 0.85, t + 2.1, 0.35, 0.3, CP); t2 = dome(1.02, t + 2.42, 1.25, ribs=8, seg=16, onion=0.16)
    lathe([(0.42, t2 - 0.12), (0.45, t2 + 0.1), (0.2, t2 + 0.4), (0.2, t2 + 0.9), (0.4, t2 + 1.1), (0.4, t2 + 1.35), (0.16, t2 + 1.7)], mat=BR, seg=12); lathe([(0.17, t2 + 1.65), (0.05, t2 + 7.2)], mat=CU, seg=8); finial(t2 + 7.0, 1.4, 0.10)


def dome_tower():
    """36 m on 9 x 9: a round tower, its top storey held out on corbels, a green copper dome, a cupola, a needle; two long banners"""
    R = 3.1; lathe([(R + 1.0, -0.6), (R + 1.0, 0.7), (R + 0.6, 1.3), (R + 0.5, 1.5), (R + 0.42, 6.3), (R, 7.0), (R - 0.12, 17.2)], mat=ST, seg=32); fitv(lathe([(R + 0.02, 8.0), (R + 0.0, 10.9)], mat=PN, seg=32), 8.0, 10.9, 1.6); fitv(lathe([(R - 0.02, 10.9), (R - 0.05, 14.2)], mat=PN, seg=32), 10.9, 14.2, 1.6)
    for i in range(8): a = TAU * (i + 0.5) / 8; pinnacle(*polar(R + 0.62, a), -0.6, 0.8, 9.6, 5); put(lambda: ribs((0,), 6.0, 9.4, 0.30, 0.34), (*polar(R - 0.12, a), 0), a)
    for z, w, h, a0 in ((5.6 - 2.2, 0.0, 0, 0), (8.4, 0.95, 5.2, 0.0),):
        if w: around(4, R + 0.05, lambda: lancet(w, h, z, 0, GA, 0, 0.14), a0)
    around(3, R + 0.48, lambda: lancet(0.8, 2.6, 2.4, 0, GA, 0, 0.14), math.pi / 2)
    lathe([(R, 6.1), (R + 0.65, 6.2), (R + 0.65, 6.44), (R + 0.1, 6.95)], mat=ST, seg=32)
    fitv(lathe([(R + 0.45, 5.6), (R + 0.45, 6.05)], mat=RN, seg=32), 5.6, 6.05)
    Q = 3.75; lathe([(R - 0.15, 14.6), (R + 0.1, 15.0), (Q - 0.1, 15.9), (Q, 16.0), (Q, 23.4), (Q + 0.35, 23.55), (Q + 0.4, 23.9), (Q - 0.4, 24.0)], mat=ST, seg=32)
    around(16, R - 0.1, lambda: fin([(-0.1, 14.2), (0.62, 15.95), (-0.1, 15.95)], 0.26))
    around(8, Q + 0.05, lambda: lancet(1.0, 4.4, 17.3, 0, GA, 0, 0.16)); fitv(lathe([(Q + 0.03, 22.6), (Q + 0.03, 23.2)], mat=RN, seg=32), 22.6, 23.2); fitv(lathe([(Q + 0.03, 16.1), (Q + 0.03, 17.0)], mat=PN, seg=32), 16.1, 17.0, 3.0)
    for i in range(8): a = TAU * (i + 0.5) / 8; put(lambda: ribs((0,), 16.0, 7.7, 0.30, 0.34), (*polar(Q - 0.05, a), 0), a); pinnacle(*polar(Q + 0.14, a), 23.7, 0.42, 3.6, 3, cap=CU)
    t = dome(3.55, 23.95, 4.3, ribs=16, seg=48, onion=0.10); lantern(0.95, t - 0.12, 2.0, needle=4.6, n=8)
    for a in (math.pi / 2, -math.pi / 2): put(lambda: (tube([(-0.2, 0, 0.1), (0.45, 0, 0.1)], 0.04, IR, 6), tube([(0.4, -0.85, 0.1), (0.4, 0.85, 0.1)], 0.04, BR, 6), pennant(1.5, 7.0, 0.4, 0.08)), (*polar(R + 0.1, a), 14.0), a)
    prism([(-1.35, -0.6), (1.35, -0.6), (1.35, 2.5), (0, 4.0), (-1.35, 2.5)], 1.4, at=(R + 0.4, 0, 0), mat=ST); put(portal, (R + 1.08, 0, 0), scale=0.78)


def needle():
    """46 m on 6 x 6: a thin eight-sided needle, lines of runes up its faces, a violet stone held at its point; its rings are pieces of their own"""
    ngon(8, 2.5, -0.6, 0.5); ngon(8, 2.1, 0.5, 1.1); ngon(8, 1.55, 1.1, 9.0, R1=1.22); mould(8, 1.22, 8.8, 0.5, 0.3, CP); ngon(8, 1.2, 9.2, 24.0, R1=0.82); mould(8, 0.82, 23.8, 0.5, 0.24, CP); ngon(8, 0.80, 24.2, 40.0, R1=0.34); mould(8, 0.34, 39.7, 0.6, 0.34, BR)
    around(4, 0.0, lambda: (fin([(1.1, 0.6), (2.25, 0.6), (2.25, 2.4), (1.9, 3.2), (1.25, 9.6), (1.1, 9.6)], 0.34), pinnacle(2.08, 0, 2.3, 0.34, 2.6, 3)), math.pi / 4)
    for i, col in enumerate((CY, VI, CY, VI)):
        def up():
            if i % 2 == 0: moved(runes_up(2.0, 7.2, 0.30, 0.02, col, i + 1, 0.05), T_((1.55, 0, 1.1)) @ RY(-0.33 / 7.9))
            moved(bars([(0, 1.0, 0, 14.0)], 0.05, 0.02, 0.05, col), T_((1.2, 0, 9.2)) @ RY(-0.38 / 14.8)); moved(bars([(0, 0.8, 0, 14.6)], 0.035, 0.02, 0.05, col), T_((0.80, 0, 24.2)) @ RY(-0.46 / 15.8))
        put(up, rot=i * math.pi / 2)
    for i in range(8): a = TAU * (i + 0.5) / 8; tube([(*polar(1.55 / 0.924, a), 1.1), (*polar(1.22 / 0.924, a), 9.0)], 0.07, ST, 4); tube([(*polar(1.2 / 0.924, a), 9.2), (*polar(0.82 / 0.924, a), 24.0)], 0.06, ST, 4); tube([(*polar(0.8 / 0.924, a), 24.2), (*polar(0.34 / 0.924, a), 40.0)], 0.045, ST, 4)
    around(8, 1.18, lambda: gablet(0.9, 9.2, 1.4, 0, 0.16, 1)); around(8, 0.82, lambda: gablet(0.62, 24.2, 1.1, 0, 0.12, 1))
    for i in range(4): pinnacle(*polar(1.46, TAU * (i + 0.5) / 4), 8.0, 0.32, 4.4, 4); a = TAU * i / 4; tube([(*polar(0.45, a), 40.1), (*polar(0.95, a), 41.4), (*polar(0.72, a), 43.0), (*polar(0.12, a), 44.35)], 0.07, BR, 6)
    crystal(40.3, 4.4, 0.34, mat=VI, foot=0.35); finial(44.0, 2.6, 0.16)


def needle_ring(R, col, seed):
    """a ring of brass and runes that hangs round the needle, about its own middle, flat"""
    lathe([(R, -0.16), (R + 0.16, -0.10), (R + 0.16, 0.10), (R, 0.16), (R - 0.05, 0.0), (R, -0.16)], mat=BR, seg=48, smooth=False); G = random.Random(seed)
    around(int(R * 4), R + 0.19, lambda: bars(glyph(G, 0.17), 0.035, 0.0, 0.05, col))
    for i in range(4): p = polar(R + 0.06, TAU * i / 4); tip(0.1, 0.9, 0.09, p); lathe([(0, -0.6), (0.1, -0.25), (0.0, -0.05)], at=(*p, 0), mat=BR, seg=6)


def bridge(covered):
    """over a street, made 15 m from pier to pier: posts in one tile a side; a pointed way through 12.5 m wide and 7.7 m high. covered: a lit
    gallery under a slate roof; open: a traceried parapet, pinnacles and banners"""
    S = 15.0; pw = 2.5; W = S - pw; T = 10.2; sp = 2.2
    for sd in (-1, 1):
        y = sd * S / 2; box((2.6, pw, T + 0.6), at=(0, y, -0.6), mat=ST); box((2.86, pw + 0.26, 1.3), at=(0, y, -0.6), mat=ST, bevel=0.08); box((2.82, pw + 0.22, 0.26), at=(0, y, 4.2), mat=ST, bevel=0.06)
        for r in (0, math.pi): put(lambda: lancet(0.7, 2.3, 5.4, 1.3, GA, 0.8, 0.12), (0, y, 0), r); put(lambda: strip(pw - 0.2, 1.1, 2.7, PN, 1.3, 0.05, 1.0), (0, y, 0), r)
    A = arch(W, 7.7, sp, n=12); B = arch(W + 0.68, 8.04, sp, n=12); o = box((2.3, S - 0.2, T - 2.2), at=(0, 0, 2.2), mat=ST); cut(o, prism(A, 4.0, mat=ST)); ring(A[1:-1], 0.34, 2.46, mat=ST); ring(B[1:-1], 0.12, 2.6, mat=CP)
    for r in (0, math.pi): put(lambda: strip(S + pw - 0.1, T - 0.62, 0.42, RN, 1.30, 0.05), rot=r); box((0.30, W, 0.50), at=(1.15 * (1 if r else -1), 0, T - 0.66), mat=ST)
    box((2.85, S + pw + 0.2, 0.22), at=(0, 0, T - 0.12), mat=ST, bevel=0.04)
    if covered:
        H = 3.1; z = T + 0.1; box((2.1, S - 0.4, H), at=(0, 0, z), mat=ST); zr = z + H
        for r in (0, math.pi):
            for i in range(6): put(lambda: lancet(0.72, 2.1, z + 0.72, 1.05, GA, 0, 0.12), (0, (i - 2.5) * 2.0, 0), r)
            for i in range(7): put(lambda: pinnacle(1.16, 0, z, 0.3, 4.2, 3), (0, (i - 3) * 2.0, 0), r)
        prism([(-1.45, zr - 0.05), (1.45, zr - 0.05), (0, zr + 1.9)], S - 0.3, mat=SL, axis="Y"); tube([(0, -S / 2, zr + 1.9), (0, S / 2, zr + 1.9)], 0.08, CP, 6)
        put(lambda: (ngon(8, 0.55, 0, 1.7), mould(8, 0.55, 1.5, 0.3, 0.16), around(8, 0.55, lambda: pane(0.26, 0.85, 0.55, 0.72, 0.02, mat=GA)), cone(8, 0.62, 1.7, 4.4, CU, 5, 0.14, rib=0.025, top=1.4)), (0, 0, zr + 1.2))
    else:
        for r in (0, math.pi):
            put(lambda: strip(W, T + 0.1, 0.8, PN, 1.02, 0.14, 3.0), rot=r); box((0.3, W, 0.1), at=(1.09 * (1 if r else -1), 0, T + 0.9), mat=ST)
            for i in range(7): put(lambda: pinnacle(1.08, 0, T + 0.1, 0.32, 2.0, 2), (0, (i - 3) * 2.0, 0), r)
            for i in (-1, 1): put(lambda: (tube([(1.1, 0, 0.12), (1.60, 0, 0.12)], 0.035, IR, 6), tube([(1.55, -0.6, 0.1), (1.55, 0.6, 0.1)], 0.03, BR, 6), pennant(1.05, 4.4, 1.55, 0.08)), (0, i * 5.4, T - 0.7), r)
    for sd in (-1, 1):
        def turret():
            ngon(8, 1.22, T, T + 4.4); mould(8, 1.22, T, 0.4, 0.2); mould(8, 1.22, T + 4.1, 0.45, 0.32); around(8, 1.22, lambda: lancet(0.44, 2.2, T + 1.1, 0, GA, 0, 0.08)); strip_ring(8, 1.22, T + 3.6, 0.38, RN, 0.5)
            if covered: cone(8, 1.4, T + 4.4, 6.2, ST, 9, 0.24, rib=0.05, sag=0.05, top=1.9)
            else: t = dome(1.36, T + 4.5, 1.5, ribs=8, seg=24, onion=0.1); lantern(0.4, t - 0.06, 0.8, n=6, needle=2.4)
        put(turret, (0, sd * S / 2, 0))


# ------------------------------------------------------------------------------------------------ the smaller set pieces
def obelisk():
    ngon(4, 1.45, -0.6, 0.35); ngon(4, 1.15, 0.35, 0.7); ngon(4, 0.80, 0.7, 5.6, R1=0.50); mould(4, 0.8, 0.7, 0.3, 0.12, CP); mould(4, 0.50, 5.5, 0.22, 0.10, CP)
    for i, col in enumerate((CY, VI, CY, VI)): put(lambda: moved(runes_up(0.5, 4.7, 0.30, 0.02, col, 20 + i, 0.06), T_((0.80, 0, 0.7)) @ RY(-0.30 / 4.9)), rot=i * math.pi / 2)
    for i in range(4): a = TAU * (i + 0.5) / 4; c = VI if i % 2 else CY; crystal(0.3, 0.9, 0.14, polar(1.42, a), c, (0.25, a)); crystal(0.3, 0.55, 0.10, polar(1.28, a + 0.18), c, (0.4, a + 0.6))


def capstone():
    """the obelisk's point, that hangs over it: about its own middle"""
    ngon(4, 0.44, -0.45, -0.28, CP); moved(lathe([(0.0, -0.85), (0.36, -0.45)], mat=CY, seg=4, smooth=False), RZ(math.pi / 4)); cone(4, 0.44, -0.28, 1.15, ST, 0, 0, rib=0.0, sag=0.0); torus(0.70, 0.03, CY, 32, 5, -0.36)


def fountain():
    """8 m across: an eight-sided basin with a floor of blue glass, a cluster of standing crystals, runes round its lip"""
    nring(8, 0.0, [(3.95, -0.6), (3.95, 0.16), (3.65, 0.16), (3.65, 0.30), (3.45, 0.36), (3.45, 0.80), (3.60, 0.86), (3.60, 1.0), (3.10, 1.0), (3.10, 0.45), (0, 0.45)]); strip_ring(8, 3.45, 0.38, 0.42, RN)
    around(8, 0.0, lambda: moved(pane(1.1, 2.3, 1.5, 0, 0, mat=GC), T_((2.95, 0, 0.46)) @ RY(-math.pi / 2)))
    for i in range(8): pinnacle(*polar(3.72, TAU * (i + 0.5) / 8), 0.16, 0.36, 2.0, 2, cap=CU)
    lathe([(1.0, 0.4), (0.9, 0.8), (0.5, 1.1), (0.0, 1.2)], mat=ST, seg=8, smooth=False); crystal(0.7, 4.4, 0.48, mat=GC); R = random.Random(4)
    for i in range(9): a = TAU * i / 9 + R.uniform(-0.2, 0.2); crystal(0.6, R.uniform(1.3, 2.9), R.uniform(0.18, 0.28), polar(R.uniform(0.45, 0.8), a), GC, (R.uniform(0.25, 0.6), a))
    for i in range(5): a = TAU * (i + 0.5) / 5; crystal(0.75, 0.62, 0.09, polar(0.86, a), VI if i % 2 else CY, (0.55, a))


def float_shard(i):
    """a floating stone about its own middle: a rough dark block with crystals grown through it"""
    R = random.Random(30 + i); bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=1, radius=0.55); col = CY if i % 2 == 0 else VI
    for v in bm.verts: v.co *= R.uniform(0.75, 1.15); v.co.z *= 0.75
    k.uv_box(k.link(bm, "rock", ST, False), ST); crystal(0.15, 1.25, 0.24, (0.05, 0.02), GC, (0.12, i)); crystal(0.1, 0.8, 0.15, (0.22, -0.1), GC, (0.5, i + 1)); crystal(0.2, 0.42, 0.08, (-0.2, 0.12), col, (0.5, i + 4)); moved(gem(lathe([(0, 0), (0.18, 0.2), (0, 0.8)], mat=GC, seg=6, smooth=False)), T_((0, 0, -0.15)) @ Matrix.Rotation(math.pi, 4, "X"))


def reliquary_base():
    """a stone pylon with four copper arms under the floating reliquary; 6 x 6 m, 9 m high"""
    ngon(8, 2.7, -0.6, 0.45); ngon(8, 2.2, 0.45, 0.9); ngon(8, 1.25, 0.9, 5.4, R1=0.95); mould(8, 1.25, 0.9, 0.4, 0.2); mould(8, 0.95, 5.2, 0.45, 0.4, CP); strip_ring(8, 1.24, 1.5, 0.44, RN, 0.6); around(4, 1.08, lambda: lancet(0.55, 2.2, 2.4, 0.0, GC, 0.8, 0.10))
    for i in range(4): a = TAU * (i + 0.5) / 4; tube([(*polar(0.8, a), 5.3), (*polar(1.9, a), 6.2), (*polar(2.2, a), 7.4), (*polar(1.85, a), 8.4)], 0.09, CP, 7); crystal(8.3, 0.8, 0.14, polar(1.85, a), VI); pinnacle(*polar(2.35, a), 0.45, 0.42, 3.2, 3, cap=CU)
    lathe([(0.0, 5.4), (0.6, 5.6), (0.75, 5.95), (0.4, 6.0), (0.0, 5.95)], mat=BR, seg=16); crystal(5.9, 1.5, 0.24, mat=VI)


def reliquary():
    """the floating reliquary, 11 m, its origin at its middle: copper bulbs over a lit drum, a long point under it"""
    lathe([(0.0, -4.4), (0.12, -3.6), (0.30, -3.45), (0.12, -3.25), (0.22, -2.7), (0.55, -2.1), (0.55, -1.95), (0.9, -1.55), (1.55, -0.95), (1.62, -0.75), (1.45, -0.62), (0, -0.62)], mat=CU, seg=20); ngon(8, 1.18, -0.75, 0.95, CP); around(8, 1.18, lambda: lancet(0.52, 1.25, -0.5, 0, GA, 0, 0.07)); mould(8, 1.25, 0.75, 0.4, 0.35, CP)
    for i in range(8): a = TAU * (i + 0.5) / 8; tube([(*polar(1.5, a), -0.75), (*polar(1.56, a), 0.95)], 0.07, BR, 6); finial(0.95, 0.9, 0.08, polar(1.52, a), seg=6)
    t = dome(1.42, 1.05, 1.35, ribs=8, seg=24, onion=0.16); lantern(0.42, t - 0.08, 0.7, n=6, glow=VI, needle=2.3)


def sky_ring():
    """100 m across, flat, about its middle: thin lines of light for the sky over the black tower"""
    for r, w in ((50, 0.45), (47.5, 0.2), (37, 0.3), (24, 0.25), (22.8, 0.12)): disc_ring(r - w, r, 0, 0.05, VI if r in (47.5, 24) else CY, 96)
    L = [(*polar(37, TAU * i / 12), *polar(37, TAU * (i + 5) / 12)) for i in range(12)] + [(*polar(47.5, TAU * i / 72), *polar(48.6 if i % 6 else 49.7, TAU * i / 72)) for i in range(72)]; bars(L, 0.22, 0, 0.05, CY); G = random.Random(77); L = []
    for i in range(24): a = TAU * i / 24; L += glyph(G, 2.6, *polar(42.2, a), a - math.pi / 2)
    for i in range(8): a = TAU * i / 8; L += glyph(G, 1.6, *polar(28.5, a), a - math.pi / 2)
    bars(L, 0.38, 0, 0.05, VI)


def sky_inner():
    for r, w in ((20, 0.3), (14.5, 0.22), (6, 0.2)): disc_ring(r - w, r, 0, 0.05, CY if r == 14.5 else VI, 72)
    bars([(*polar(14.4, TAU * i / 7), *polar(14.4, TAU * (i + 3) / 7)) for i in range(7)] + [(*polar(6, TAU * i / 7), *polar(14.4, TAU * i / 7)) for i in range(7)], 0.2, 0, 0.05, VI); G = random.Random(78); L = []
    for i in range(14): a = TAU * i / 14; L += glyph(G, 1.5, *polar(17.2, a), a - math.pi / 2)
    bars(L, 0.25, 0, 0.05, CY)


def light(core, col, col2, seed, H=90.0):
    """90 m up from its foot, about its axis: strands of light that wind round one another, thin at both ends"""
    G = random.Random(seed); N = 48
    if core: lathe([(0.0, 0.0), (0.42, 2.5), (0.30, 30), (0.16, 62), (0.0, H)], mat=col, seg=10)
    for i in range(4 if core else 6):
        a0 = G.uniform(0, TAU); tw = G.uniform(1.5, 3.0) * (1 if i % 2 else -1); r0 = G.uniform(0.9, 1.6) if core else G.uniform(1.6, 4.2); hh = H * G.uniform(0.55, 0.95); z0 = G.uniform(0, 8); w = 0.10 if core else 0.17; bm = bmesh.new(); P = []
        for j in range(N + 1):
            t = j / N; a = a0 + tw * TAU * t; r = r0 * (0.35 + 0.9 * math.sin(math.pi * min(1, t * 1.3)) ** 2 + 0.25 * math.sin(t * 17 + i)); c = Vector((*polar(r, a), z0 + hh * t)); q = w * max(0.02, math.sin(math.pi * t)) ** 0.6; e = Vector((*polar(1.0, a), 0.0)); s = Vector((-e.y, e.x, 0)); P.append([bm.verts.new(c + d * q) for d in (e, s - e * 0.5, -s - e * 0.5)])
        for j in range(N):
            for m in range(3): bm.faces.new([P[j][m], P[j][(m + 1) % 3], P[j + 1][(m + 1) % 3], P[j + 1][m]])
        bm.faces.new(P[0]); bm.faces.new(P[-1]); c = col2 if i % 2 else col; k.uv_box(mesh("strand", bm, c, True), c)
    for i in range(26): s = G.uniform(0.08, 0.22); crystal(G.uniform(1, H * 0.6), s * 3, s, polar(G.uniform(1.0, 4.5), G.uniform(0, TAU)), col if i % 2 else col2, n=4, foot=0.4)


FLAT = -math.pi / 2          # (what faces +X laid flat, its face up)
SETS = {"Obelisk": obelisk, "Capstone": capstone, "Fountain": fountain, "FloatStone0": lambda: float_shard(0), "FloatStone1": lambda: float_shard(1), "FloatStone2": lambda: float_shard(2),
        "RuneHalo": lambda: put(lambda: rune_circle(1.9, CY, 12, 10, 3, 0, 64, 0.05, 16), tilt=FLAT), "OrreryBase": lambda: orrery_base(1.0), "OrreryArm0": lambda: orrery_arms(0), "OrreryArm1": lambda: orrery_arms(1), "OrreryArm2": lambda: orrery_arms(2),
        "ReliquaryBase": reliquary_base, "Reliquary": reliquary, "NeedleRingA": lambda: needle_ring(3.1, CY, 5), "NeedleRingB": lambda: needle_ring(2.3, VI, 6), "NeedleRingC": lambda: needle_ring(1.6, CY, 7),
        "SkyRing": lambda: put(sky_ring, tilt=FLAT), "SkyRingInner": lambda: put(sky_inner, tilt=FLAT), "LightBeam": lambda: light(True, CY, VI, 1), "LightWisps": lambda: light(False, VI, CY, 2),
        "SpireMinster": spire_minster, "SpireCluster": spire_cluster, "SpireCopper": spire_copper, "DomeTower": dome_tower, "Needle": needle, "BridgeOpen": lambda: bridge(False), "BridgeHall": lambda: bridge(True)}

k.reset(); walls(); dressing()
for nm, fn in SETS.items():
    if k.want(nm): fn(); k.export(nm, KIT, **({"span": 15.0} if nm.startswith("Bridge") else {}))

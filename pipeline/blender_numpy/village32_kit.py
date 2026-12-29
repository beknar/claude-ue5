"""The list of 2026-12-25's village kits' common Blender code (village32.py is the script to run; village32_forge.py, _holy.py, _arcane.py the three
kinds). It stands on kit31.py (units, axes, materials, UVs, the FBX) and borrows the shapes of forge31, holy31 and mage31 by import.

- Units and axes are kit31's: metres in here, FBX in UE's cm, the FRONT (a house's door side) is +X, the pivot is the middle at the ground,
  UE = Blender (x, -y, z).
- An open house is laid from PLATES: flat pieces with a thickness, their own outer, inner and edge materials and real holes (a constrained
  triangulation, no booleans), so that a wall seen from any side is a front face. Its foot is at z -1.0 m.
- A building's numbers (its rooms, its doorway, its windows, its boxes) are given by its builder and then MEASURED on the joined mesh: rays for the
  rooms, the doorway, the window openings and the chimneys, a capsule walked from the ground to the room's middle, rays from outside and from
  inside for a hole or a face seen from behind. What is written to villages32.json is the measured value.
- The vertex colour "Col" is one grey: 1 clean, down to 0.55 where the dirt lies (the foot of a wall, under a sill or an eave): to be multiplied."""
import json, math, os, random, sys
import bpy, bmesh
from mathutils import Matrix, Vector, geometry
from mathutils.bvhtree import BVHTree
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import kit31 as k
k.ONLY = ["(nothing: the cities' kits are only borrowed from)"]
import forge31 as F, holy31 as H, mage31 as M
from kit31 import arch, box, cut, prism, ring, tube, uv_panel, uv_strip

ART = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list32"))
OUT = os.path.join(ART, "kits", "villages"); JSON = os.path.join(ART, "villages32.json"); TAU = 2 * math.pi
DEEP = -1.0          # (how far a foundation goes under the ground)
put = M.put
Z = Vector((0, 0, 1))


# ------------------------------------------------------------------------------------------------ plates
def newell(P):
    n = Vector((0, 0, 0))
    for a, b in zip(P, P[1:] + P[:1]): n += Vector(((a.y - b.y) * (a.z + b.z), (a.z - b.z) * (a.x + b.x), (a.x - b.x) * (a.y + b.y)))
    return n.normalized()


def area2(L): return sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(L, L[1:] + L[:1])) / 2


def inside(p, L):
    x, y = p; c = False
    for (x0, y0), (x1, y1) in zip(L, L[1:] + L[:1]):
        if (y0 > y) != (y1 > y) and x < (x1 - x0) * (y - y0) / (y1 - y0) + x0: c = not c
    return c


def raw(name, V, faces, uvs, mats, slots, smooth=False):
    """a mesh from its own faces, not turned: V, faces (indices), uvs (a list a face), mats (an index a face), slots (T31 ids)"""
    me = bpy.data.meshes.new(name); me.from_pydata([tuple(v) for v in V], [], faces); uv = me.uv_layers.new(name="UVMap")
    for p, U, m in zip(me.polygons, uvs, mats):
        p.material_index = m; p.use_smooth = smooth
        for li, u in zip(p.loop_indices, U): uv.data[li].uv = u
    for s in slots: me.materials.append(mat(s))
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob); return ob


def plate(P, t, top, bottom=None, side=None, holes=(), skip=None, bands=(), up=None, rim=None, name="plate"):
    """a flat outline P (points in space, seen from its outer face) t m thick behind it, with holes (outlines in space on the same plane).
    top / bottom / side / rim: the T31 materials of its outer face, its inner face, its edges and its holes' edges (None: not laid);
    skip(a, b): an edge left out; bands: heights at which the faces are cut (the dirt's colour needs corners there); up: which way the outer face looks"""
    P = [Vector(p) for p in P]; N = newell(P)
    if up is not None and N.dot(Vector(up)) < 0: P.reverse(); N = -N
    U = Z.cross(N); U = U.normalized() if U.length > 1e-4 else Vector((1, 0, 0)); W = N.cross(U); O = P[0]; d = O.dot(N)
    flat = lambda p: (Vector(p).dot(U), Vector(p).dot(W)); lift = lambda q: U * q[0] + W * q[1] + N * d
    A = [flat(p) for p in P]; Hs = []
    for h in holes: q = [flat(p) for p in h]; Hs.append(q if area2(q) < 0 else q[::-1])          # (a hole runs the other way round)
    pts = list(A); E = [(i, (i + 1) % len(A)) for i in range(len(A))]
    for q in Hs: n = len(pts); pts += q; E += [(n + i, n + (i + 1) % len(q)) for i in range(len(q))]
    if bands and abs(N.z) < 0.7:
        lo, hi = min(a for a, _ in A), max(a for a, _ in A); zl, zh = min(b for _, b in A), max(b for _, b in A)
        for z in bands:
            b = (z - N.z * d) / W.z
            if zl + 0.05 < b < zh - 0.05: n = len(pts); pts += [(lo - 0.01, b), (hi + 0.01, b)]; E.append((n, n + 1))
    vs, _, fs, *_ = geometry.delaunay_2d_cdt([Vector(p) for p in pts], E, [], 0, 1e-5, False)
    V, faces, uvs, mats, slots, at = [], [], [], [], [], {}
    slot = lambda m: slots.index(m) if m in slots else (slots.append(m) or len(slots) - 1)
    def face(ps, m, q):
        n = len(V); V.extend(ps); faces.append(tuple(range(n, n + len(ps)))); uvs.append(q); mats.append(slot(m))
    T = lambda m: k.tile_m(m)
    keep = []
    for f in fs:
        q = [tuple(vs[i]) for i in f]; c = (sum(a for a, _ in q) / 3, sum(b for _, b in q) / 3)
        if abs(area2(q)) < 1e-7 or not inside(c, A) or any(inside(c, h) for h in Hs): continue
        keep.append(q if area2(q) > 0 else q[::-1])
    # (the faces' corners shared, so that the colour runs on)
    def sheet(m, off, turn):
        ix = {}; s = slot(m); t_ = T(m)
        for q in keep:
            F_ = []
            for p in (q[::-1] if turn else q):
                key = (round(p[0], 5), round(p[1], 5))
                if key not in ix: ix[key] = len(V); V.append(lift(p) - N * off)
                F_.append(ix[key])
            faces.append(tuple(F_)); uvs.append([((-p[0] if turn else p[0]) / t_, p[1] / t_) for p in (q[::-1] if turn else q)]); mats.append(s)
    if top: sheet(top, 0.0, False)
    if bottom: sheet(bottom, t, True)
    def edges(L, m, ok):
        s = 0.0
        for a, b in zip(L, L[1:] + L[:1]):
            pa, pb = lift(a), lift(b); e = (pb - pa).length; s1 = s + e
            if e > 1e-6 and not (ok and ok(pa, pb)): tt = T(m); face([pa - N * t, pb - N * t, pb, pa], m, [(s / tt, 0), (s1 / tt, 0), (s1 / tt, t / tt), (s / tt, t / tt)])
            s = s1
    if side: edges(A, side, skip)
    for h in Hs:
        if rim or side: edges(h, rim or side, None)
    return raw(name, V, faces, uvs, mats, slots)


def wall(axis, sgn, c, a0, a1, top, holes=(), t=0.35, out="brick_soot", inn=None, rim=None, foot=DEEP, caps=False, bands=(0.0, 0.7, 1.6)):
    """a wall in the plane x = c (axis X) or y = c (axis Y), its outer face looking sgn along it, from a0 to a1 (y, or x);
    top: its top's line [(a, z), ...] from a0 to a1 (or one height); holes: outlines [(a, z), ...]; caps: its two ends laid too"""
    if not isinstance(top, (list, tuple)): top = [(a0, top), (a1, top)]
    p = (lambda a, z: (c, a, z)) if axis == "X" else (lambda a, z: (a, c, z)); i = 1 if axis == "X" else 0
    L = [(a0, foot), (a1, foot)] + [q for q in reversed(top)]
    end = lambda u, v: (abs(u.z - foot) < 1e-4 and abs(v.z - foot) < 1e-4) or (not caps and abs(u[i] - v[i]) < 1e-4 and (abs(u[i] - a0) < 1e-4 or abs(u[i] - a1) < 1e-4))
    return plate([p(*q) for q in L], t, out, inn or out, inn or out, [[p(*q) for q in h] for h in holes], end, bands, (sgn, 0, 0) if axis == "X" else (0, sgn, 0), rim or out, "wall")


def rect(a, z, w, h): return [(a - w / 2, z), (a - w / 2, z + h), (a + w / 2, z + h), (a + w / 2, z)]


def opening(a, z, w, h, kind="square", n=6):
    """a window's or a doorway's outline about a, its foot at z: square, round (a flattened round head), point (a gothic head)"""
    if kind == "square": return rect(a, z, w, h)
    if kind == "circle": return [(a + w / 2 * math.sin(TAU * i / 20), z + w / 2 - w / 2 * math.cos(TAU * i / 20)) for i in range(20)]
    return arch(w, h, h - (w * 0.5 if kind == "round" else w * 0.95), n=n, pointed=kind == "point", y=a, z=z)


def turn(axis, sgn): return {("X", 1): 0.0, ("Y", 1): math.pi / 2, ("X", -1): math.pi, ("Y", -1): -math.pi / 2}[(axis, sgn)]


def on(axis, sgn, c, a, fn):
    """fn() made in a wall's own frame (x out of its outer face, y along it, z up) and put on the wall at a"""
    put(fn, (c, a, 0) if axis == "X" else (a, c, 0), turn(axis, sgn))


def slab(x0, x1, y0, y1, z, t, top, bottom=None, side=None, holes=()):
    """a level plate, its top at z"""
    return plate([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], t, top, bottom or top, side or top, [[(a, b, z) for a, b in h] for h in holes], up=(0, 0, 1), name="slab")


def gable(axis, a0, a1, b0, b1, ze, zr, eave=0.45, verge=0.35, t=0.14, top="roof_iron", bottom="wharf_plank", side="iron_rivet", mid=None):
    """two roof plates over a span a0..a1 (across the ridge), b0..b1 along it; their UNDERSIDE passes the walls' outer line at ze and meets at zr.
    axis: the ridge's. Returns the underside's height at a place across."""
    m = (a0 + a1) / 2 if mid is None else mid; p = (lambda a, b, z: (b, a, z)) if axis == "X" else (lambda a, b, z: (a, b, z))
    for a, s in ((a0, -1), (a1, 1)):
        g = (zr - ze) / abs(m - a); L = math.hypot(1, g); up = t * L; e = a + s * eave; z = ze - g * eave
        plate([p(m, b0 - verge, zr + up), p(m, b1 + verge, zr + up), p(e, b1 + verge, z + up), p(e, b0 - verge, z + up)], t, top, bottom, side, up=(0, 0, 1), name="roof")
    return lambda a: ze + (zr - ze) * (1 - abs(a - m) / abs((a0 if a < m else a1) - m))


def tent(n, prof, at=(0, 0), t=0.10, top="slate_tile", bottom="wharf_plank", side=None, rot=None):
    """a pointed roof of n plates: prof [(its flat sides' distance, z), ...] from the eave up to the point (distance 0)"""
    c = 1 / math.cos(math.pi / n); r = math.pi / n if rot is None else rot; q = lambda d, z, a: (at[0] + d * c * math.cos(a), at[1] + d * c * math.sin(a), z)
    for (d0, z0), (d1, z1) in zip(prof, prof[1:]):
        for i in range(n):
            a, b = r + TAU * (i - 1) / n, r + TAU * i / n; P = [q(d0, z0, a), q(d0, z0, b)] + ([q(d1, z1, b), q(d1, z1, a)] if d1 > 1e-3 else [q(0, z1, 0)])
            first = (d0, z0) == prof[0]; plate(P, t, top, bottom, (side or top) if first else None, up=(math.cos((a + b) / 2), math.sin((a + b) / 2), 0.2), skip=lambda u, v: abs(u.z - z0) > 1e-4 or abs(v.z - z0) > 1e-4, name="tent")


def vault(axis, a0, a1, b0, b1, prof, t=0.14, top="roof_iron", bottom="iron_rivet", side="iron_rivet"):
    """a bent roof: prof [(across, z), ...] its UNDERSIDE's line from a0 to a1, run from b0 to b1 along `axis`; smooth over its bends"""
    p = (lambda a, b, z: Vector((b, a, z))) if axis == "X" else (lambda a, b, z: Vector((a, b, z))); n = len(prof); Q = []
    for i in range(n):
        u, v = prof[max(0, i - 1)], prof[min(n - 1, i + 1)]; d = Vector((v[0] - u[0], v[1] - u[1])).normalized(); Q.append((prof[i][0] - d.y * t, prof[i][1] + d.x * t))
    def sheet(L, m, turn_):
        s = [0.0]
        for u, v in zip(L, L[1:]): s.append(s[-1] + math.hypot(v[0] - u[0], v[1] - u[1]))
        T = k.tile_m(m); V = [p(a, b, z) for a, z in L for b in (b0, b1)]; Fs, uv = [], []
        for i in range(n - 1):
            f = [2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2]; q = [(b0 / T, s[i] / T), (b1 / T, s[i] / T), (b1 / T, s[i + 1] / T), (b0 / T, s[i + 1] / T)]
            Fs.append(tuple(f)); uv.append(q)
        nz = (V[Fs[n // 2 - 1][1]] - V[Fs[n // 2 - 1][0]]).cross(V[Fs[n // 2 - 1][2]] - V[Fs[n // 2 - 1][1]]).z
        if (nz < 0) != turn_: Fs = [f[::-1] for f in Fs]; uv = [q[::-1] for q in uv]
        return raw("vault", V, Fs, uv, [0] * len(Fs), [m], True)
    sheet(Q, top, False); sheet(prof, bottom, True); T = k.tile_m(side); V, Fs, uv = [], [], []
    for b, s in ((b0, -1), (b1, 1)):
        for i in range(n - 1):
            q = [(prof[i], 0), (prof[i + 1], 0), (Q[i + 1], 0), (Q[i], 0)]; f = [p(x[0][0], b, x[0][1]) for x in q]; N = (f[1] - f[0]).cross(f[2] - f[1]); o = Vector((s, 0, 0)) if axis == "X" else Vector((0, s, 0))
            u = [(x[0][0] / T, x[0][1] / T) for x in q]
            if N.dot(o) < 0: f.reverse(); u.reverse()
            j = len(V); V += f; Fs.append((j, j + 1, j + 2, j + 3)); uv.append(u)
    for i, s in ((0, -1), (n - 1, 1)):
        f = [p(*[(prof[i][0]), b0, prof[i][1]]), p(prof[i][0], b1, prof[i][1]), p(Q[i][0], b1, Q[i][1]), p(Q[i][0], b0, Q[i][1])]; N = (f[1] - f[0]).cross(f[2] - f[1]); u = [(b0 / T, 0), (b1 / T, 0), (b1 / T, t / T), (b0 / T, t / T)]
        out = p(prof[i][0], b0, prof[i][1]) - p(prof[1 if i == 0 else n - 2][0], b0, prof[1 if i == 0 else n - 2][1])
        if N.dot(out) < 0: f.reverse(); u.reverse()
        j = len(V); V += f; Fs.append((j, j + 1, j + 2, j + 3)); uv.append(u)
    raw("vaultside", V, Fs, uv, [0] * len(Fs), [side])


def beam(p, q, w, h, m="wharf_plank"): return F.bars([(p, q, w, h)], m)


# ------------------------------------------------------------------------------------------------ what a building says of itself
class House:
    """what a builder notes while it lays a building; `finish` measures it on the joined mesh"""
    def __init__(s, floor): s.floor = floor; s.rooms = []; s.windows = []; s.smoke = []; s.lights = []; s.boxes = []; s.moving = []; s.door = None; s.steps_x = None; s.leaves = []

    def window(s, axis, sgn, c, a, z, w, h): s.windows.append(dict(axis=axis, sgn=sgn, c=c, a=a, z=z, w=w, h=h))

    def light(s, what, at, candelas, color, radius): s.lights.append(dict(what=what, at=ue(at), candelas=candelas, color=list(color), radius=radius))

    def cbox(s, what, at, size, pitch=0.0, roll=0.0, yaw=0.0): s.boxes.append(dict(what=what, at=ue(at), size=[round(x * 100, 1) for x in size], rot=[round(roll, 2), round(pitch, 2), round(yaw, 2)]))

    def wall_boxes(s, axis, c, sgn, a0, a1, z1, t=0.35, gap=None):
        """a wall's boxes: whole, or left, right of and over a gap (a, w, z top)"""
        m = c - sgn * t / 2
        def one(b0, b1, z0, z2):
            if b1 - b0 < 0.02 or z2 - z0 < 0.02: return
            A = (b0 + b1) / 2; s.cbox("wall", (m, A, (z0 + z2) / 2) if axis == "X" else (A, m, (z0 + z2) / 2), (t, b1 - b0, z2 - z0) if axis == "X" else (b1 - b0, t, z2 - z0))
        if not gap: one(a0, a1, DEEP, z1); return
        a, w, zt = gap; one(a0, a - w / 2, DEEP, z1); one(a + w / 2, a1, DEEP, z1); one(a - w / 2, a + w / 2, zt, z1)

    def roof_box(s, axis, a0, a1, b0, b1, z0, z1, t=0.14):
        """a sloping roof plate's box: across from (a0, z0) to (a1, z1) of its underside, b0..b1 along `axis`"""
        L = math.hypot(a1 - a0, z1 - z0); g = math.atan2(z1 - z0, a1 - a0); nx, nz = -math.sin(g), math.cos(g)
        if nz < 0: nx, nz = -nx, -nz
        ca, cz = (a0 + a1) / 2 + nx * t / 2, (z0 + z1) / 2 + nz * t / 2; g = math.atan((z1 - z0) / (a1 - a0)); d = math.degrees(g)
        # (a box's local Y rises by -roll in Unreal's frame, whose Y is Blender's -Y; its local X by +pitch)
        if axis == "X": s.cbox("roof", ((b0 + b1) / 2, ca, cz), (b1 - b0, L, t), roll=d)
        else: s.cbox("roof", (ca, (b0 + b1) / 2, cz), (L, b1 - b0, t), pitch=d)

    def doorway(s, x, y, w, h, leaf, t=0.35, two=False, clear=None): s.door = dict(x=x, y=y, w=w, h=h, leaf=leaf, t=t, two=two)

    def steps(s, x, y, w, landing, n, m, tread=0.36, edge=None):
        """a landing before a doorway at the floor's height and n - 1 steps down from it, solid to 1 m under the ground"""
        r = s.floor / n; X = x + landing
        for i in range(n):
            d = landing + tread * i; q = w + 2 * tread * i * 0.6; top = s.floor - r * i; box((d, q, top - DEEP), at=(x + d / 2, y, DEEP), mat=m)
            if edge: box((0.05, q + 0.06, 0.05), at=(x + d + 0.0, y, top - 0.06), mat=edge)
        end = X + tread * (n - 1); s.steps_x = end; s.cbox("floor", (x + landing / 2, y, (s.floor + DEEP) / 2), (landing, w, s.floor - DEEP))
        L = tread * n; g = math.atan2(s.floor, L); ln = math.hypot(L, s.floor); th = 0.3
        s.cbox("ramp", (X + L / 2 - math.sin(g) * th / 2, y, s.floor / 2 - math.cos(g) * th / 2), (ln, w, th), pitch=-math.degrees(g))


def ue(p): return [round(p[0] * 100, 1), round(-p[1] * 100, 1), round(p[2] * 100, 1)]


# ------------------------------------------------------------------------------------------------ the materials seen here
_material = k.material


def mat(mid):
    """kit31's slot T31_<mid>; its picture multiplied by the dirt's colour (these pictures only: the FBX holds the slot's name). T32_water is ours: still water"""
    if mid == "water":
        m = bpy.data.materials.get("T32_water") or bpy.data.materials.new("T32_water"); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (0.02, 0.07, 0.08, 1); b.inputs["Roughness"].default_value = 0.06; return m
    m = _material(mid); nt = m.node_tree
    if "Dirt32" in nt.nodes or mid.startswith("glow_"): return m
    b = nt.nodes["Principled BSDF"]; src = next((l.from_socket for l in nt.links if l.to_socket == b.inputs["Base Color"]), None)
    if src:
        x = nt.nodes.new("ShaderNodeMix"); x.name = "Dirt32"; x.data_type = "RGBA"; x.blend_type = "MULTIPLY"; x.inputs[0].default_value = 1.0; a = nt.nodes.new("ShaderNodeVertexColor"); a.layer_name = "Col"
        nt.links.new(src, x.inputs[6]); nt.links.new(a.outputs["Color"], x.inputs[7]); nt.links.new(x.outputs[2], b.inputs["Base Color"])
    return m


k.material = mat          # (every piece made by kit31's functions takes it)


def dirt(ob, amount=0.45):
    """the vertex colour: grey, darker toward the ground and on faces that look down"""
    me = ob.data; c = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER"); R = random.Random(7); no = {}
    glow = {i for i, m in enumerate(me.materials) if "glow_" in m.name or "molten" in m.name or "window" in m.name or "glass" in m.name}
    for v in me.vertices: no[v.index] = R.uniform(0.0, 0.12)
    for p in me.polygons:
        for li in p.loop_indices:
            i = me.loops[li].vertex_index; z = me.vertices[i].co.z; f = max(0.0, 1.0 - max(z, 0.0) / 0.9) ** 1.5; g = min(1.0, f + (0.35 if p.normal.z < -0.6 else 0.0) + no[i])
            q = 1.0 if p.material_index in glow else 1.0 - amount * g; c.data[li].color = (q, q, q, 1.0)


# ------------------------------------------------------------------------------------------------ an open house
def hip(x0, x1, y0, y1, ze, zr, inx, iny, eave=0.45, t=0.14, top="roof_iron", bottom="wharf_plank", side="iron_rivet"):
    """a hipped roof over a rectangle: its underside passes the walls' outer lines at ze and ends in a top (a ridge, a point or a flat) inset inx, iny at zr"""
    gx, gy = (zr - ze) / inx, (zr - ze) / iny; E = lambda sx, sy: ((x1 if sx > 0 else x0) + sx * eave, (y1 if sy > 0 else y0) + sy * eave * gx / gy); I = lambda sx, sy: ((x1 - inx) if sx > 0 else (x0 + inx), (y1 - iny) if sy > 0 else (y0 + iny)); zl = ze - gx * eave
    for ax, s in (("X", 1), ("X", -1), ("Y", 1), ("Y", -1)):
        up = t * math.hypot(1, max(gx, gy)); a, b = ((s, -1), (s, 1)) if ax == "X" else ((-1, s), (1, s)); P = [(*E(*a), zl + up), (*E(*b), zl + up), (*I(*b), zr + up), (*I(*a), zr + up)]
        if math.dist(P[2][:2], P[3][:2]) < 1e-3: P.pop()
        plate(P, t, top, bottom, side, up=(s, 0, 0.5) if ax == "X" else (0, s, 0.5), name="hip", skip=lambda u, v: abs(u.z - (zl + up)) > 1e-3 or abs(v.z - (zl + up)) > 1e-3)
    if x1 - x0 - 2 * inx > 0.02 and y1 - y0 - 2 * iny > 0.02: u = t * math.hypot(1, max(gx, gy)); slab(x0 + inx - 0.05, x1 - inx + 0.05, y0 + iny - 0.05, y1 - iny + 0.05, zr + u + 0.02, 0.12, top, bottom, side)


def shell(hs, S, x0, x1, y0, y1, tops, door, wins, t=0.35, out="brick_soot", inn=None, rim=None, floor="wharf_plank", bands=(0.0, 0.7, 1.6), room=None):
    """four thick walls (each its whole length: their ends lie in one another), a floor, a doorway in the front, windows. tops: {side: a height or a line}; door: (y, w, h, kind);
    wins: {side: [(a, z, w, h, kind), ...]}; S: the kind's way with a window and a doorway (S.win(z, w, h, kind, t), S.door(z, w, h, kind, t), in the wall's own frame)"""
    sides = {"front": ("X", 1, x1, y0, y1), "back": ("X", -1, x0, y0, y1), "left": ("Y", -1, y0, x0, x1), "right": ("Y", 1, y1, x0, x1)}
    for nm, (ax, sg, c, a0, a1) in sides.items():
        top = tops[nm] if nm in tops else tops["all"]; H_ = [opening(*w) for w in wins.get(nm, [])]; low = top if not isinstance(top, (list, tuple)) else min(z for _, z in top)
        if nm == "front": H_.append(opening(door[0], hs.floor, door[1], door[2], door[3])); hs.wall_boxes(ax, c, sg, a0, a1, low, t, (door[0], door[1], hs.floor + door[2])); on(ax, sg, c, door[0], lambda: S.door(hs.floor, door[1], door[2], door[3], t))
        else: hs.wall_boxes(ax, c, sg, a0, a1, low, t)
        wall(ax, sg, c, a0, a1, top, H_, t, out, inn, rim, bands=bands)
        for a, z, w, h, kd in wins.get(nm, []): hs.window(ax, sg, c, a, z, w, h if kd != "circle" else w); on(ax, sg, c, a, lambda: S.win(z, w, h, kd, t))
    slab(x0 + t - 0.03, x1 - t + 0.03, y0 + t - 0.03, y1 - t + 0.03, hs.floor, 0.12, floor); hs.cbox("floor", ((x0 + x1) / 2, (y0 + y1) / 2, (hs.floor + DEEP) / 2), (x1 - x0 - 0.02, y1 - y0 - 0.02, hs.floor - DEEP))
    hs.rooms.append(room or (x0 + t, x1 - t, y0 + t, y1 - t)); hs.doorway(x1, door[0], door[1], door[2], [S.leaf] if isinstance(S.leaf, str) else S.leaf, t)


def glass(z, w, h, kind, x, m, d=0.03, grow=0.025):
    """a window's pane in a wall's own frame, its picture once over it, its rim a little inside the wall"""
    o = opening(0, z, w, h, kind); cy, cz = 0.0, z + (w if kind == "circle" else h) / 2; H_ = w if kind == "circle" else h; P = [(cy + (a - cy) * (1 + 2 * grow / w), cz + (b - cz) * (1 + 2 * grow / H_)) for a, b in o]
    if area2(P) > 0: P.reverse()
    return uv_panel(prism(P, d, at=(x, 0, 0), mat=m), -w / 2, w / 2, z, z + H_)


def borrow(module, fn, name):
    """a piece of a city's kit laid here as parts, not exported: what its builder makes when it is asked for that name alone"""
    was = k.ONLY, k.export; k.ONLY = [name]; k.export = lambda *a, **b: None
    try: fn()
    finally: k.ONLY, k.export = was


# ------------------------------------------------------------------------------------------------ the measures
class Solid:
    """rays and nearest places on a mesh"""
    def __init__(s, ob):
        me = ob.data; me.calc_loop_triangles(); M_ = ob.matrix_world; s.V = [M_ @ v.co for v in me.vertices]; s.F = [tuple(t.vertices) for t in me.loop_triangles]; s.m = [t.material_index for t in me.loop_triangles]
        s.slots = [m.name for m in me.materials]; s.N = [(s.V[b] - s.V[a]).cross(s.V[c] - s.V[a]).normalized() for a, b, c in s.F]; s.tree = BVHTree.FromPolygons(s.V, s.F, epsilon=0.0)

    def ray(s, o, d, far=200.0):
        """(distance, place, triangle) or None"""
        p, _, i, q = s.tree.ray_cast(Vector(o), Vector(d).normalized(), far); return None if p is None else (q, p, i)

    def dist(s, o, d, far=200.0): h = s.ray(o, d, far); return h[0] if h else far

    def near(s, o, r):
        p, _, i, q = s.tree.find_nearest(Vector(o), r); return q if p is not None else None


def walk(solids, path, floor, r=0.225, h=1.8):
    """a capsule along a path [(x, y), ...]: at each 4 cm stood on what is highest under it (a step of 45 cm at most), and no part of it nearer a face than its radius"""
    P = []; bad = []; step = 0.0; last = None
    for a, b in zip(path, path[1:]):
        n = max(1, int(math.dist(a, b) / 0.04)); P += [(a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n) for i in range(n + 1)]
    ringp = [(0, 0)] + [(r * f * math.cos(TAU * i / 12), r * f * math.sin(TAU * i / 12)) for i in range(12) for f in (0.55, 1.0)]
    for x, y in P:
        z = 0.0; ref = (last if last is not None else 0.0) + 0.6
        for dx, dy in ringp:
            for s in solids:
                hit = s.ray((x + dx, y + dy, ref), (0, 0, -1), 3.0)
                if hit and s.N[hit[2]].z > 0.5: z = max(z, hit[1].z)
        if last is not None: step = max(step, abs(z - last))
        last = z; b = z + 0.02; q = b + r
        while q <= b + h - r + 1e-6:
            for s in solids:
                e = s.near((x, y, q), r - 0.004)
                if e is not None: bad.append((round(x, 2), round(y, 2), round(q, 2), round(e, 3)))
            q += 0.07
    return {"passes": not bad and step <= 0.45, "touches": len(bad), "first": bad[:3], "highest_step_cm": round(step * 100, 1), "end_floor_cm": round(last * 100, 1), "points": len(P)}


def see_through(s, ob, hs=None, n=6000, seed=3, solid=None):
    """rays from outside at the piece, and from inside its rooms: how many meet a face from behind or (inside) leave the house other than by the doorway"""
    R = random.Random(seed); V = s.V; lo = Vector([min(v[i] for v in V) for i in range(3)]); hi = Vector([max(v[i] for v in V) for i in range(3)]); c = (lo + hi) / 2; rad = (hi - lo).length / 2 + 2.0; back = 0; seen = 0; who = {}; where = []
    for _ in range(n):
        a = R.uniform(0, TAU); e = R.uniform(-0.05, 1.3); o = c + Vector((math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e))) * rad; o.z = max(o.z, 0.3)
        q = Vector([R.uniform(lo[i], hi[i]) for i in range(3)]); q.z = max(q.z, 0.05); d = (q - o).normalized(); h = s.ray(o, d)
        if not h or h[1].z < 0.0: continue
        seen += 1
        if s.N[h[2]].dot(d) > 0.02: back += 1; m = s.slots[s.m[h[2]]]; who[m] = who.get(m, 0) + 1; where.append([round(x, 2) for x in h[1]])
    out = {"outside_rays": seen, "outside_back_faces": back}
    if who: out["back_slots"] = who; out["back_at"] = where[:4]
    if hs and hs.rooms:
        leak = behind = m_ = 0; D = hs.door; lk = []; bw = []
        for _ in range(n):
            x0, x1, y0, y1 = R.choice(hs.rooms); o = Vector((R.uniform(x0 + 0.3, x1 - 0.3), R.uniform(y0 + 0.3, y1 - 0.3), hs.floor + R.uniform(0.4, 2.2))); d = Vector((R.gauss(0, 1), R.gauss(0, 1), R.gauss(0, 1))).normalized()
            if d.x > 1e-3:
                t = (D["x"] - o.x) / d.x; q = o + d * t
                if abs(q.y - D["y"]) < D["w"] / 2 + 0.02 and hs.floor - 0.05 < q.z < hs.floor + D["h"] + 0.05: continue
            m_ += 1; h = s.ray(o, d)
            if not h: leak += 1; lk.append([round(x, 2) for x in (*o, *d)])
            elif s.N[h[2]].dot(d) > 0.02: behind += 1; bw.append(([round(x, 2) for x in h[1]], s.slots[s.m[h[2]]]))
        out.update(inside_rays=m_, inside_leaks=leak, inside_back_faces=behind)
        if lk: out["leaks_at"] = lk[:3]
        if bw: out["behind_at"] = bw[:3]
    return out


def ue_axes(rot):
    """an Unreal rotator's axes [roll, pitch, yaw], in Unreal's frame"""
    r, p, y = (math.radians(a) for a in rot); sr, cr, sp, cp, sy, cy = math.sin(r), math.cos(r), math.sin(p), math.cos(p), math.sin(y), math.cos(y)
    return [Vector((cp * cy, cp * sy, sp)), Vector((sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp)), Vector((-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp))]


def box_mesh(boxes):
    """the collision boxes as an object of their own (Blender's frame), to be walked and shot at as the mesh is"""
    V, Fs = [], []
    for b in boxes:
        A = ue_axes(b["rot"]); c = Vector(b["at"]); j = len(V)
        for sx in (-1, 1):
            for sy in (-1, 1):
                for sz in (-1, 1): p = c + A[0] * sx * b["size"][0] / 2 + A[1] * sy * b["size"][1] / 2 + A[2] * sz * b["size"][2] / 2; V.append((p.x / 100, -p.y / 100, p.z / 100))
        cc = sum((Vector(v) for v in V[j:]), Vector()) / 8
        for f in ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)):
            q = [j + i for i in f]; P = [Vector(V[i]) for i in q]; N = (P[1] - P[0]).cross(P[2] - P[1]); Fs.append(tuple(q if N.dot(sum(P, Vector()) / 4 - cc) > 0 else q[::-1]))
    me = bpy.data.meshes.new("boxes"); me.from_pydata(V, [], Fs); return bpy.data.objects.new("boxes", me)


LEAF = {}          # (each kind's door leaves, for the walk past the open one: name -> object)


def measure_house(ob, s, hs):
    """the open building's numbers, read off its mesh, in cm in Unreal's frame"""
    r = {}; fl = hs.floor; rooms = []; clear = []; fz = []
    for x0, x1, y0, y1 in hs.rooms:
        cx, cy = (x0 + x1) / 2, (y0 + y1) / 2; e = [99.0] * 4
        for z in (0.5, 1.2, 1.9):
            for f in (-0.35, 0.0, 0.35):
                for i, d, o in ((0, (-1, 0, 0), (cx, cy + f * (y1 - y0), fl + z)), (1, (1, 0, 0), (cx, cy + f * (y1 - y0), fl + z)), (2, (0, -1, 0), (cx + f * (x1 - x0), cy, fl + z)), (3, (0, 1, 0), (cx + f * (x1 - x0), cy, fl + z))):
                    q = s.dist(o, d, 30.0); lim = (cx - x0, x1 - cx, cy - y0, y1 - cy)[i]; e[i] = min(e[i], min(q, lim + 0.0))          # (a wing's or a doorway's opening lets the ray out: the room's own line then)
        X0, X1, Y0, Y1 = cx - e[0], cx + e[1], cy - e[2], cy + e[3]
        for i in range(9):
            for j in range(9):
                p = (X0 + 0.24 + (X1 - X0 - 0.48) * i / 8, Y0 + 0.24 + (Y1 - Y0 - 0.48) * j / 8, fl + 1.2); u = s.ray(p, (0, 0, 1), 60); d = s.ray(p, (0, 0, -1), 5)
                if u: clear.append(1.2 + u[0])
                if d: fz.append(d[1].z)
        rooms.append({"min": ue((X0, Y1, 0))[:2], "max": ue((X1, Y0, 0))[:2], "size": [round((X1 - X0) * 100), round((Y1 - Y0) * 100)]})
    r["rooms"] = rooms; r["floor_z"] = round(max(fz) * 100, 1); r["floor_z_lowest"] = round(min(fz) * 100, 1); r["clear_height"] = round(min(clear) * 100 - (max(fz) - fl) * 100, 1); r["highest_ceiling"] = round(max(clear) * 100, 1)
    D = hs.door; x = D["x"] - D["t"] / 2; wide = min(s.dist((x, D["y"], fl + z), (0, 1, 0), 9) + s.dist((x, D["y"], fl + z), (0, -1, 0), 9) for z in [0.1 + 0.2 * i for i in range(11)])
    hgt = lambda y: s.dist((x, D["y"] + y, fl + 1.0), (0, 0, 1), 9) + s.dist((x, D["y"] + y, fl + 1.0), (0, 0, -1), 9)
    q = min(0.6, D["w"] / 2 - 0.02); r["doorway"] = {"at": ue((D["x"], D["y"], fl)), "facing": [1, 0, 0], "width": round(wide * 100, 1), "height": round(min(hgt(0.0), hgt(0.02)) * 100, 1), "height_over_120cm": round(min(hgt(-q), hgt(q)) * 100, 1), "wall": round(D["t"] * 100, 1)}
    leaves = []
    for j, nm in enumerate(D["leaf"]):
        w = D["w"] / len(D["leaf"]); sd = 1 if j == 0 else -1; hinge = (D["x"], D["y"] - sd * D["w"] / 2, fl)
        # (the leaf runs from its hinge along Blender's +Y (Unreal's -Y: a width below zero, as 916 signs it), the second the other way; opened, it turns a quarter out of the house)
        leaves.append({"piece": nm, "hinge": ue(hinge), "width": round(-sd * w * 100, 1), "open_yaw": 90.0 * sd})
    r["doors"] = leaves
    # ---- walked: from the ground before the steps, straight in, to the room's middle; then with the leaves open
    x0, x1, y0, y1 = hs.rooms[0]; path = [((hs.steps_x or D["x"]) + 1.6, D["y"]), (min(x1 - 0.5, D["x"] - D["t"] - 0.6), D["y"]), ((x0 + x1) / 2, (y0 + y1) / 2)]
    r["walk"] = walk([s], path, fl); open_ = [s]
    for L, nm in zip(leaves, D["leaf"]):
        if nm in LEAF: o = LEAF[nm].copy(); o.matrix_world = Matrix.Translation((L["hinge"][0] / 100, -L["hinge"][1] / 100, fl)) @ Matrix.Rotation(math.radians(-L["open_yaw"]), 4, "Z"); open_.append(Solid(o)); bpy.data.objects.remove(o)
    r["walk_past_open_door"] = walk(open_, path, fl) if len(open_) > 1 else None
    # ---- the windows: from their middle, before the glass, to the opening's four sides
    r["windows"] = []
    for w in hs.windows:
        n = Vector((w["sgn"], 0, 0)) if w["axis"] == "X" else Vector((0, w["sgn"], 0)); u = Z.cross(n); m = Vector((w["c"], w["a"], w["z"] + w["h"] / 2)) if w["axis"] == "X" else Vector((w["a"], w["c"], w["z"] + w["h"] / 2))
        h = s.ray(m + n * 0.6 + u * 0.06 + Z * 0.05, -n, 3); g = h and s.slots[s.m[h[2]]]; p = m + n * 0.6 - n * (h[0] if h else 0.6) + n * 0.02 + u * 0.06 + Z * 0.05
        a, b, c, d = s.dist(p, u, 5), s.dist(p, -u, 5), s.dist(p, Z, 5), s.dist(p, -Z, 5); mid = p + u * (a - b) / 2 + Z * (c - d) / 2
        f = n; r["windows"].append({"at": ue(mid), "size": [round((a + b) * 100, 1), round((c + d) * 100, 1)], "normal": [round(f.x), round(-f.y), 0], "glass": g})
    # ---- the boxes: walked as the mesh is, and their faces against the mesh's from outside at 1.1 m
    if hs.boxes:
        bo = box_mesh(hs.boxes); q = Solid(bo); r["walk_on_boxes"] = walk([q], path, fl); D_ = []; cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
        for i in range(180):
            a = TAU * i / 180; o = Vector((cx + 14 * math.cos(a), cy + 14 * math.sin(a), 2.0 + fl)); d = Vector((-math.cos(a), -math.sin(a), 0)); A, B = s.ray(o, d, 30), q.ray(o, d, 30)
            if A and B: D_.append(abs(A[0] - B[0]))
        D_.sort(); r["boxes_off_mesh_cm"] = {"middle": round(D_[len(D_) // 2] * 100, 1), "nine_in_ten": round(D_[int(len(D_) * 0.9)] * 100, 1)}; r["collision"] = hs.boxes
    return r


REC = json.load(open(JSON, encoding="utf-8")) if os.path.exists(JSON) else {}


def save(name, d):
    global REC
    REC = json.load(open(JSON, encoding="utf-8")) if os.path.exists(JSON) else {}
    REC[name] = d; os.makedirs(ART, exist_ok=True)
    with open(JSON, "w", encoding="utf-8", newline="\n") as f:          # (one line a field: a diff that can be read)
        f.write("{\n" + ",\n".join(json.dumps(n) + ": {\n" + ",\n".join(" " + json.dumps(a) + ": " + json.dumps(b) for a, b in v.items()) + "}" for n, v in sorted(REC.items())) + "\n}\n")


def finish(kind, name, hs=None, budget=6000, **numbers):
    """the parts laid since the last piece joined, coloured, measured, exported as SM_V32_<kind>_<name>.fbx; the object is left in the scene, hidden"""
    full = f"SM_V32_{kind}_{name}"; ob = k.join([o for o in k.parts() if not o.name.startswith("SM_V32_")], full); me = ob.data
    lifted = k.lift(ob); lifted = [lifted, k.lift(ob, dry=True)]          # (list 34: no two parts' faces in one plane; how many stood out, how many are left)
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.dissolve_degenerate(bm, dist=1e-5, edges=bm.edges); bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4]); bm.to_mesh(me); bm.free(); dirt(ob, numbers.pop("dirt", 0.45)); me.calc_loop_triangles(); s = Solid(ob)
    lo = [min(v.co[i] for v in me.vertices) for i in range(3)]; hi = [max(v.co[i] for v in me.vertices) for i in range(3)]
    d = {"kind": kind, "tris": len(me.loop_triangles), "budget": budget, "size": [round((hi[i] - lo[i]) * 100, 1) for i in range(3)], "min": [round(lo[0] * 100, 1), round(-hi[1] * 100, 1), round(lo[2] * 100, 1)], "max": [round(hi[0] * 100, 1), round(-lo[1] * 100, 1), round(hi[2] * 100, 1)], "slots": [m.name for m in me.materials]}
    if hs and hs.rooms: d["open_house"] = True; d.update(measure_house(ob, s, hs))
    if hs:
        tops = []
        for x, y, z in hs.smoke: q = s.dist((x, y, z + 3), (0, 0, -1), 60); tops.append(ue((x, y, z + 3 - q)))
        d["smoke"] = tops; d["lights"] = hs.lights
        if hs.boxes and "collision" not in d: d["collision"] = hs.boxes
        if hs.moving: d["moving"] = [dict(m, piece=f"SM_V32_{kind}_{m['piece']}", at=ue(m["at"])) for m in hs.moving]
    d["seen_through"] = see_through(s, ob, hs); d["lifted"] = lifted; d.update(numbers); save(full, d)
    os.makedirs(OUT, exist_ok=True); bpy.ops.object.select_all(action="DESELECT"); ob.hide_set(False); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, full + ".fbx"), use_selection=True, object_types={"MESH"}, axis_forward="-Y", axis_up="Z", global_scale=1.0, apply_unit_scale=True, mesh_smooth_type="FACE", use_tspace=True, add_leaf_bones=False, bake_anim=False, colors_type="LINEAR")
    ob.hide_render = True; ob.hide_set(True); note = {a: d.get(a) for a in ("tris", "size", "floor_z", "clear_height", "seen_through")}; w = d.get("walk"); print("V32", full, "OVER" if d["tris"] > budget else "ok", note, "" if not w else ("walk", w, d["walk_past_open_door"], d.get("walk_on_boxes"), d["doorway"], [r_["size"] for r_ in d["rooms"]], [(x["size"], x["glass"]) for x in d["windows"]], d.get("boxes_off_mesh_cm")), flush=True)
    return ob

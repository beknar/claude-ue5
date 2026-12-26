"""The list of 2026-12-25's common Blender code for the wasteland's foes and arms (mutants32.py and rustarms32.py import it): a body sculpted as
a distance field, made into a light mesh, and painted texel by texel with what the light mesh cannot hold.

- `Field`: round cones, ellipsoids and boxes melted together (each with its bone, its surface and its melt `k`), cuts, evaluated on any
  points; a grid of it is made a mesh by OpenVDB and thinned to a number of triangles (more kept where a shape is marked `fine`).
- `Part`: a mesh with a painter's name and its bone(s): the thinned bodies, shells laid over them (`Field.shell`: trousers, rags), and hard
  things (plates bent to the body, straps, ropes, bars, teeth).
- `skin_weights`: the bone whose shapes lie nearest, spread over the mesh's own edges (an arm beside a belly takes nothing of it).
- `bake`: the parts' one UV map rasterised; each texel's place put back on the field; its normal the field's own less the slope of the
  painter's height (veins, folds, cracks, pores), into the light mesh's tangent frame (OpenGL's green, as list 31's: the stage flips it);
  the painter gives colour, roughness, metal and glow there; the light shut out is baked by Cycles into ORM's red.
- `render_*`: the studio, views of a pose, sheets.
Metres; the front +X, the left +Y, up +Z. Everything is seeded: a run makes the same files again."""
import math, os, time
from concurrent.futures import ThreadPoolExecutor
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector

V = Vector
F32 = np.float32
POOL = ThreadPoolExecutor(10)
T0 = time.time()


def log(*a): print(f"FOE32 [{time.time() - T0:6.1f}]", *a, flush=True)
def sstep(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def mix(a, b, t): t = np.asarray(t)[..., None] if np.ndim(t) else t; return np.asarray(a, F32) * (1 - t) + np.asarray(b, F32) * t
def unit(v): return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
def hexc(s): return np.array([int(s[i:i + 2], 16) / 255 for i in (1, 3, 5)], F32)


# ================================================================================================ noise
_r = np.random.default_rng(32)
GRAD = unit(_r.normal(size=(1024, 3))).astype(F32)
RAND = _r.random((1024, 3)).astype(F32)


def _hash(x, y, z, s=0):
    h = (x.astype(np.uint32) * np.uint32(73856093)) ^ (y.astype(np.uint32) * np.uint32(19349663)) ^ (z.astype(np.uint32) * np.uint32(83492791)) ^ np.uint32((s * 2654435761) & 0xffffffff)
    h ^= h >> np.uint32(13); h = h * np.uint32(1274126177); return ((h ^ (h >> np.uint32(16))) & np.uint32(1023)).astype(np.int32)


def noise(P, scale=1.0, seed=0):
    """smooth noise, about -1 to 1; `scale` metres a feature (or three of them)"""
    p = P / np.asarray(scale, F32) + F32(seed * 17.31); i = np.floor(p).astype(np.int32); f = p - i; w = f * f * f * (f * (f * 6 - 15) + 10); out = 0
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                g = GRAD[_hash(i[:, 0] + dx, i[:, 1] + dy, i[:, 2] + dz, seed)]; d = (f[:, 0] - dx) * g[:, 0] + (f[:, 1] - dy) * g[:, 1] + (f[:, 2] - dz) * g[:, 2]
                out = out + d * (w[:, 0] if dx else 1 - w[:, 0]) * (w[:, 1] if dy else 1 - w[:, 1]) * (w[:, 2] if dz else 1 - w[:, 2])
    return out * 1.7


def fbm(P, scale=1.0, seed=0, octaves=4, gain=0.5):
    a, t, s = 0, 0, 1.0; scale = np.asarray(scale, F32)
    for o in range(octaves): a = a + s * noise(P, scale / 2 ** o, seed + o); t += s; s *= gain
    return a / t


def cells(P, scale=1.0, seed=0, jitter=0.9):
    """(the distance to the nearest point, to the second nearest, the nearest's number 0..1) of points strewn one a cell, in cells"""
    p = P / np.asarray(scale, F32) + F32(seed * 7.77); i = np.floor(p).astype(np.int32); f = p - i; n = len(P); a = np.full(n, 9, F32); b = np.full(n, 9, F32); who = np.zeros(n, F32)
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            for dz in (-1, 0, 1):
                r = RAND[_hash(i[:, 0] + dx, i[:, 1] + dy, i[:, 2] + dz, seed)]; q = 0.5 + (r - 0.5) * jitter
                d = np.sqrt((q[:, 0] + dx - f[:, 0]) ** 2 + (q[:, 1] + dy - f[:, 1]) ** 2 + (q[:, 2] + dz - f[:, 2]) ** 2); m = d < a
                b = np.where(m, a, np.minimum(b, d)); who = np.where(m, r[:, 0], who); a = np.where(m, d, a)
    return a, b, who


# ================================================================================================ the field
def euler(r): return np.array(Matrix.Rotation(math.radians(r[2]), 3, "Z") @ Matrix.Rotation(math.radians(r[1]), 3, "Y") @ Matrix.Rotation(math.radians(r[0]), 3, "X"), F32)


class Field:
    BIG = 0.35

    def __init__(s): s.p = []

    def _add(s, kind, c, R, **k): s.p.append(dict(kind=kind, c=np.array(c, F32), R=R, **k)); return s.p[-1]

    def ell(s, c, r, bone, k=0.04, rot=(0, 0, 0), mat="skin", op="add", fine=0.0, axis=None):
        """an ellipsoid; axis: its own z turned to that way in place of `rot`"""
        r = np.array((r, r, r) if np.isscalar(r) else r, F32); M = np.array(V((0, 0, 1)).rotation_difference(V(axis)).to_matrix(), F32) if axis is not None else euler(rot)
        return s._add("ell", c, float(r.max()), r=r, M=M, bone=bone, k=k, mat=mat, op=op, fine=fine)

    def cap(s, a, b, ra, rb, bone, k=0.04, mat="skin", op="add", fine=0.0):
        a, b = np.array(a, F32), np.array(b, F32); return s._add("cap", (a + b) / 2, float(np.linalg.norm(b - a) / 2 + max(ra, rb)), a=a, b=b, ra=ra, rb=rb, bone=bone, k=k, mat=mat, op=op, fine=fine)

    def box(s, c, h, bone, k=0.02, rot=(0, 0, 0), round_=0.01, mat="skin", op="add", fine=0.0):
        h = np.array(h, F32); return s._add("box", c, float(np.linalg.norm(h)), h=h, M=euler(rot), rd=round_, bone=bone, k=k, mat=mat, op=op, fine=fine)

    def chain(s, pts, radii, bone, **k):
        """round cones end to end, melted to the rest as one (no bead at each joint)"""
        s.g = getattr(s, "g", 0) + 1
        for i in range(len(pts) - 1): s.cap(pts[i], pts[i + 1], radii[i], radii[i + 1], bone if isinstance(bone, str) else bone[i], **k)["grp"] = s.g

    @staticmethod
    def dist(q, P):
        if q["kind"] == "ell":
            p = (P - q["c"]) @ q["M"]; a = np.linalg.norm(p / q["r"], axis=1); b = np.linalg.norm(p / (q["r"] ** 2), axis=1); return np.where(a < 1e-4, -q["r"].min(), a * (a - 1) / np.maximum(b, 1e-6))
        if q["kind"] == "cap":
            ab = q["b"] - q["a"]; ap = P - q["a"]; t = np.clip(ap @ ab / max(float(ab @ ab), 1e-9), 0, 1); return np.linalg.norm(ap - t[:, None] * ab, axis=1) - (q["ra"] + (q["rb"] - q["ra"]) * t)
        p = np.abs((P - q["c"]) @ q["M"]) - q["h"] + q["rd"]; return np.linalg.norm(np.maximum(p, 0), axis=1) + np.minimum(p.max(axis=1), 0) - q["rd"]

    def near(s, P, only=None):
        """the shapes that can matter to these points (they lie together)"""
        if getattr(s, "n_", -1) != len(s.p): s.C_ = np.array([q["c"] for q in s.p], F32); s.R_ = np.array([q["R"] + s.BIG for q in s.p], F32) ** 2; s.n_ = len(s.p)
        d = np.maximum(np.maximum(P.min(0) - s.C_, s.C_ - P.max(0)), 0); return [s.p[i] for i in np.nonzero((d * d).sum(1) < s.R_)[0] if not only or only(s.p[i])]

    def raw(s, P, only=None):
        d = np.full(len(P), s.BIG, F32); N = s.near(P, only); i = 0
        while i < len(N):
            q = N[i]; e = s.dist(q, P); k = q["k"]; i += 1; g = q.get("grp")
            while g and i < len(N) and N[i].get("grp") == g: e = np.minimum(e, s.dist(N[i], P)); i += 1
            if q["op"] == "add": h = np.maximum(k - np.abs(d - e), 0) / k; d = np.minimum(d, e) - h * h * k * 0.25
            else: h = np.maximum(k - np.abs(d + e), 0) / k; d = np.maximum(d, -e) + h * h * k * 0.25
        return d

    def __call__(s, P, only=None): return parts_of(lambda q: s.raw(q, only), np.asarray(P, F32))

    def nearest(s, P, key, only=None):
        """{the shapes' `key` (bone, mat): distance to its nearest shape}"""
        out = {}
        for q in s.near(P, only):
            if q["op"] == "add": e = s.dist(q, P); n = q[key]; out[n] = np.minimum(out[n], e) if n in out else e
        return out

    def grad(s, P, e=0.002, only=None):
        T = np.array([[1, 1, 1], [1, -1, -1], [-1, 1, -1], [-1, -1, 1]], F32); return unit(sum(t * s.raw(P + t * e, only)[:, None] for t in T))

    def snap(s, p, d=None, only=None, out=True):
        """a point brought onto the surface: along d from outside when given (a ray), else down the slope"""
        p = np.array(p, F32)
        if d is not None:
            d = np.array(V(d).normalized(), F32); t = 0.0
            for _ in range(200):
                e = float(s.raw((p + d * t)[None], only)[0])
                if e < 0.0004: return p + d * t
                t += min(max(e * 0.8, 0.0005), 0.2)
                if t > 6: return None
            return p + d * t
        for _ in range(12):
            e = float(s.raw(p[None], only)[0])
            if abs(e) < 0.0004: break
            p = p - s.grad(p[None], only=only)[0] * e
        return p

    def box_of(s, only=None):
        q = [x for x in s.p if x["op"] == "add" and (not only or only(x))]; return np.min([x["c"] - x["R"] for x in q], 0) - 0.05, np.max([x["c"] + x["R"] for x in q], 0) + 0.05


def parts_of(fn, P, n=20000):
    if len(P) <= n: return fn(P)
    r = list(POOL.map(lambda i: fn(P[i:i + n]), range(0, len(P), n))); return np.concatenate(r)


def polygonise(fn, lo, hi, voxel):
    """fn's zero as a mesh: (points, quads and triangles)"""
    import openvdb
    n = np.ceil((np.array(hi) - lo) / voxel).astype(int) + 1; A = np.zeros(n, F32); B = 28; jobs = [(i, j, k) for i in range(0, n[0], B) for j in range(0, n[1], B) for k in range(0, n[2], B)]

    def one(q):
        r = [np.arange(q[a], min(q[a] + B, n[a])) for a in range(3)]; G = np.stack(np.meshgrid(*r, indexing="ij"), -1).reshape(-1, 3)
        A[q[0]:q[0] + B, q[1]:q[1] + B, q[2]:q[2] + B] = fn((G * voxel + lo).astype(F32)).reshape([len(x) for x in r])
    list(POOL.map(one, jobs)); g = openvdb.FloatGrid(Field.BIG); g.copyFromArray(A); p, q = g.convertToQuads(isovalue=0.0)
    p = np.asarray(p) * voxel + lo; q = np.asarray(q)[:, ::-1]; k = q[:: max(1, len(q) // 400)]; c = p[k].mean(1); w = unit(np.cross(p[k[:, 2]] - p[k[:, 0]], p[k[:, 3]] - p[k[:, 1]])) * voxel; o = np.sign(fn((c + w).astype(F32)) - fn((c - w).astype(F32))).sum()
    return p, q if o > 0 else q[:, ::-1]          # (outward)


def mesh_of(P, faces, name="m"):
    me = bpy.data.meshes.new(name); me.from_pydata([tuple(map(float, p)) for p in P], [], [tuple(int(i) for i in f) for f in faces]); me.update()
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
    for p in me.polygons: p.use_smooth = True
    return ob


def applied(ob):
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get())); ob.modifiers.clear(); old = ob.data; ob.data = me; bpy.data.meshes.remove(old); return ob


def thin(ob, tris, keep=None):
    """thinned to `tris` triangles; keep: how much finer a point's neighbourhood is held (0..1 for each vertex)"""
    m = ob.modifiers.new("t", "TRIANGULATE"); applied(ob)
    # (small loose crumbs go first)
    bm = bmesh.new(); bm.from_mesh(ob.data); bm.verts.ensure_lookup_table(); seen = set(); isl = []
    for v in bm.verts:
        if v.index in seen: continue
        st = [v]; seen.add(v.index); c = []
        while st:
            x = st.pop(); c.append(x)
            for e in x.link_edges:
                o = e.other_vert(x)
                if o.index not in seen: seen.add(o.index); st.append(o)
        isl.append(c)
    big = max(map(len, isl)); bmesh.ops.delete(bm, geom=[v for c in isl if len(c) < max(60, big * 0.01) for v in c], context="VERTS"); bm.to_mesh(ob.data); bm.free()
    if keep is not None:
        P = verts(ob); w = np.clip(keep(P), 0, 1); g = ob.vertex_groups.new(name="keep")
        for i, x in enumerate(w): g.add([i], float(1 - x), "REPLACE")
    m = ob.modifiers.new("d", "DECIMATE"); m.ratio = min(1.0, tris / max(1, len(ob.data.polygons))); m.use_collapse_triangulate = True
    if keep is not None: m.vertex_group = "keep"; m.vertex_group_factor = 1.0
    applied(ob); ob.vertex_groups.clear(); return ob


def verts(ob):
    a = np.empty(len(ob.data.vertices) * 3, F32); ob.data.vertices.foreach_get("co", a); return a.reshape(-1, 3)


# ================================================================================================ parts
class Part:
    """a mesh, its painter's name, and what holds it: a bone's name, a list of {bone: weight} (one a vertex), or "field" (skin_weights)"""
    def __init__(s, ob, paint, hold, field=None, only=None, sharp=None, info=None):
        s.ob, s.paint, s.hold, s.field, s.only, s.info = ob, paint, hold, field, only, info or {}
        for p in ob.data.polygons: p.use_smooth = True
        if sharp is not None: ob.data.set_sharp_from_angle(angle=math.radians(sharp))


def body(field, tris, voxel, paint, only=None, disp=None, keep=None, name="body"):
    """the field (and a coarse displacement `disp`, metres outward) as a thinned mesh"""
    lo, hi = field.box_of(only); fn = (lambda P: field.raw(P, only) - disp(P)) if disp else (lambda P: field.raw(P, only)); P, Q = polygonise(fn, lo, hi, voxel); ob = mesh_of(P, Q, name)
    if keep is None:
        F_ = [q for q in field.p if q["fine"] > 0]

        def keep(P):
            w = np.zeros(len(P))
            for q in F_: w = np.maximum(w, q["fine"] * (1 - sstep(0.0, q["R"] * 0.5 + 0.02, Field.dist(q, P))))
            return w
    n = len(Q) * 2; thin(ob, tris, keep); log(name, f"{n} -> {len(ob.data.polygons)} triangles"); return Part(ob, paint, "field", field, only)


def shell(field, tris, voxel, paint, off, cut, only=None, name="shell", lo=None, hi=None):
    """a cloth or a hide over the field: `off(P)` metres out from it, kept where cut(P) < 0 (a distance, ragged as it likes)"""
    a, b = field.box_of(only); lo, hi = np.array(a if lo is None else lo), np.array(b if hi is None else hi)

    def fn(P): d = field.raw(P, only); return np.maximum(np.maximum(d - off(P), cut(P)), -(d + 0.035))
    P, Q = polygonise(fn, lo, hi, voxel); m = P[Q].mean(1); Q = Q[parts_of(lambda q: field.raw(q, only), m.astype(F32)) > -0.016]          # (no wall inside the body)
    ob = mesh_of(P, Q, name); thin(ob, tris); log(name, f"{len(Q) * 2} -> {len(ob.data.polygons)} triangles"); return Part(ob, paint, "field", field, only)


def joined(bm, name): me = bpy.data.meshes.new(name); bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:]); bm.to_mesh(me); bm.free(); ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob); return ob


def tube(pts, r, seg=8, caps=True, squash=None, twist=0.0, closed=False, side=None):
    """a round bar along points; r a number or one each; squash (a, b): a flat strap's half width and half thickness, `side` its width's way at
    each point"""
    bm = bmesh.new(); pts = [V(p) for p in pts]; n = len(pts); rs = [r] * n if np.isscalar(r) else list(r); rings = []; t0 = None; u = None
    for i, p in enumerate(pts):
        a, b = (pts[i - 1], pts[(i + 1) % n]) if closed else (pts[max(0, i - 1)], pts[min(n - 1, i + 1)]); t = (b - a).normalized()
        if side is not None: u = V(side[i]) if not isinstance(side, Vector) else side; u = (u - t * u.dot(t)).normalized()
        elif u is None: u = t.orthogonal().normalized()
        else: u = (t0.rotation_difference(t).to_matrix() @ u); u = (u - t * u.dot(t)).normalized()
        t0 = t; w = t.cross(u); ring = []
        for j in range(seg):
            q = 2 * math.pi * (j + 0.5) / seg + twist * i; c, s_ = math.cos(q), math.sin(q)
            if squash:
                k = max(abs(c), abs(s_)); c, s_ = max(-1, min(1, c / k)), max(-1, min(1, s_ / k)); ring.append(bm.verts.new(p + u * c * squash[0] * rs[i] + w * s_ * squash[1] * rs[i]))
            else: ring.append(bm.verts.new(p + (u * c + w * s_) * max(rs[i], 1e-4)))
        rings.append(ring)
    for i in range(n if closed else n - 1):
        A, B = rings[i], rings[(i + 1) % n]
        for j in range(seg): bm.faces.new((A[j], A[(j + 1) % seg], B[(j + 1) % seg], B[j]))
    if caps and not closed: bm.faces.new(rings[0][::-1]); bm.faces.new(rings[-1])
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-4)
    return joined(bm, "tube")


def curve(pts, k=6):
    """points on a smooth line through these"""
    P = [np.array(p, float) for p in pts]; Q = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]; out = []
    for a, b, c, d in zip(Q, Q[1:], Q[2:], Q[3:]):
        for i in range(k): t = i / k; out.append(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return out + [P[-1]]


def loop(field, c, n, m=28, lift=0.006, only=None, x=(1, 0, 0)):
    """a loop round the body: where the plane through c with normal n meets the field, seen from c; (points, the plane's normal at each)"""
    n = V(n).normalized(); a = V(x); a = (a - n * a.dot(n)).normalized(); b = n.cross(a); out = []
    D = np.array([a * math.cos(2 * math.pi * i / m) + b * math.sin(2 * math.pi * i / m) for i in range(m)], F32); t = np.arange(0, 1.6, 0.005, dtype=F32); c0 = np.array(V(c), F32); E = field((c0 + D[:, None] * t[None, :, None]).reshape(-1, 3), only).reshape(m, -1)
    # (from the inside out: the first way out)
    k = np.argmax(E >= 0, 1); out = [V(c0 + D[i] * (t[k[i]] + lift)) for i in range(m)]
    for _ in range(2): out = [(out[i - 1] + out[i] * 2 + out[(i + 1) % m]) / 4 for i in range(m)]          # (drawn tight)
    out = [p + V(field.grad(np.array([p], F32), only=only)[0]) * max(0.0, lift - float(field.raw(np.array([p], F32), only)[0])) for p in out]
    return out, [n] * m


def plate(field, at, look, up, w, h, t=0.012, bend=0.8, only=None, cut=None, lift=0.012, grid=(5, 5), seed=0, bevel=0.004):
    """a sheet of scrap bent to the body: from `at`, looking along `look` at it; its corners cut at random; (object, its outer points for bolts)"""
    look, up = V(look).normalized(), V(up); up = (up - look * up.dot(look)).normalized(); side = look.cross(up); r = np.random.default_rng(seed); gx, gy = grid; H = np.zeros((gx, gy))
    for i in range(gx):
        for j in range(gy):
            o = V(at) + side * w * (i / (gx - 1) - 0.5) + up * h * (j / (gy - 1) - 0.5); q = field.snap(np.array(o - look * 0.6, F32), look, only); H[i, j] = np.nan if q is None else (V(q) - o).dot(look)
    H = np.where(np.isnan(H), np.nanmax(H), H); H = np.minimum(H, np.nanmin(H) + 0.35 * min(w, h)); flat = H.min() + (H - H.min()) * bend
    for _ in range(1):
        g = np.pad(flat, 1, mode="edge"); flat = np.minimum(flat, (g[1:-1, 1:-1] * 2 + g[:-2, 1:-1] + g[2:, 1:-1] + g[1:-1, :-2] + g[1:-1, 2:]) / 6)
    bm = bmesh.new(); vs = [[None] * gy for _ in range(gx)]; out = []
    jit = lambda: (r.random() - 0.5) * 0.06
    for i in range(gx):
        for j in range(gy):
            e = i in (0, gx - 1) or j in (0, gy - 1); a, b = (i / (gx - 1) - 0.5) + (jit() if e else 0), (j / (gy - 1) - 0.5) + (jit() if e else 0)
            if i in (0, gx - 1) and j in (0, gy - 1): c_ = r.uniform(0.02, 0.14); a -= math.copysign(c_, a) * (r.random() < 0.7); b -= math.copysign(c_ * 0.8, b) * (r.random() < 0.7)
            vs[i][j] = bm.verts.new(V(at) + side * w * a + up * h * b + look * (flat[i, j] - lift))
    for i in range(gx - 1):
        for j in range(gy - 1): bm.faces.new((vs[i][j], vs[i + 1][j], vs[i + 1][j + 1], vs[i][j + 1]))
    ob = joined(bm, "plate")
    if sum((p.normal.dot(look) for p in ob.data.polygons)) > 0: ob.data.flip_normals()
    out = [ob.data.vertices[i * gy + j].co.copy() for i, j in ((0, 0), (0, gy - 1), (gx - 1, 0), (gx - 1, gy - 1), (0, gy // 2), (gx - 1, gy // 2))]; cen = sum(out, V((0, 0, 0))) / len(out); nrm = -look
    m = ob.modifiers.new("s", "SOLIDIFY"); m.thickness = t; m.offset = 1.0
    if bevel: m = ob.modifiers.new("b", "BEVEL"); m.width = bevel; m.segments = 1; m.limit_method = "ANGLE"; m.angle_limit = math.radians(50)
    applied(ob); return ob, [(p.lerp(cen, 0.16) + nrm * t, nrm) for p in out]


def ico(at, r, sub=1, scale=(1, 1, 1), axis=None):
    bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=r); M = Matrix.Translation(V(at)) @ (V((0, 0, 1)).rotation_difference(V(axis)).to_matrix().to_4x4() if axis is not None else Matrix()) @ Matrix.Diagonal((*scale, 1)); bm.transform(M); return joined(bm, "ico")


def bolt(at, n, r=0.012, h=0.008, seg=6):
    n = V(n).normalized(); a = V(at) - n * 0.004; return tube([a, a + n * (h * 0.75), a + n * h], [r, r, r * 0.72], seg)


def spike(a, b, r, seg=6, bend=(0, 0, 0), rings=3, tip=0.05):
    a, b = V(a), V(b); P = [a.lerp(b, i / rings) + V(bend) * math.sin(math.pi * i / rings) for i in range(rings + 1)]; return tube(P, [r * (1 - (i / rings) ** 1.5) + r * tip for i in range(rings + 1)], seg)


def lathe(prof, a, axis, seg=12, u=None):
    """a turned thing: prof [(radius, along the axis)] from a"""
    a, d = V(a), V(axis).normalized(); return tube([a + d * z for _, z in prof], [r for r, _ in prof], seg, side=u if u is not None else d.orthogonal().normalized())


def merge(obs):
    bpy.ops.object.select_all(action="DESELECT")
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active = obs[0]
    if len(obs) > 1: bpy.ops.object.join()
    return bpy.context.view_layer.objects.active


# ================================================================================================ the skin's hold
def skin_weights(part, bones, parent, spread=0.10, soft=0.02, limit=4):
    """(vertices x bones): the bone of the nearest shapes and its kin, smoothed over the mesh by about `spread` metres"""
    ob = part.ob; P = verts(ob); ix = {b: i for i, b in enumerate(bones)}; D = np.full((len(P), len(bones)), 9.0, F32); only = part.only

    def one(i0):
        q = P[i0:i0 + 2000]
        for s in part.field.near(q, only):
            if s["op"] == "add" and s["bone"]: j = ix[s["bone"]]; D[i0:i0 + 2000, j] = np.minimum(D[i0:i0 + 2000, j], Field.dist(s, q))
    list(POOL.map(one, range(0, len(P), 2000))); top = D.argmin(1); W = np.exp(-(D - D.min(1, keepdims=True)) / soft); kin = np.eye(len(bones), dtype=bool)
    for b in bones:
        if parent[b]: kin[ix[b], ix[parent[b]]] = kin[ix[parent[b]], ix[b]] = True
    W *= kin[top]; W /= W.sum(1, keepdims=True)
    e = np.array([x.vertices[:] for x in ob.data.edges]); L = np.linalg.norm(P[e[:, 0]] - P[e[:, 1]], axis=1); w = np.exp(-(L / (np.median(L) * 2)) ** 2) + 0.05; n = int(max(2, (spread / max(1e-4, float(np.median(L)))) ** 2 * 1.2))
    for _ in range(min(n, 60)):
        S = np.zeros_like(W); t = np.zeros(len(P), F32); np.add.at(S, e[:, 0], W[e[:, 1]] * w[:, None]); np.add.at(S, e[:, 1], W[e[:, 0]] * w[:, None]); np.add.at(t, e[:, 0], w); np.add.at(t, e[:, 1], w); W = 0.5 * W + 0.5 * S / np.maximum(t, 1e-6)[:, None]
    return top_few(W, limit)


def top_few(W, limit=4):
    if W.shape[1] > limit: th = np.partition(W, -limit, axis=1)[:, -limit][:, None]; W = np.where(W >= th, W, 0)
    W = np.where(W < 0.01, 0, W); return W / W.sum(1, keepdims=True)


def follow(part, src, Ws):
    """a hard part's hold taken from the nearest points of the body beneath it: one for the whole part (rigid) or each vertex its own"""
    from mathutils.kdtree import KDTree
    P = verts(src); t = KDTree(len(P))
    for i, p in enumerate(P): t.insert(p, i)
    t.balance(); Q = verts(part.ob); W = np.array([sum(Ws[i] / (d + 0.004) for _, i, d in t.find_n(p, 4)) for p in Q]); W /= W.sum(1, keepdims=True)
    if part.info.get("rigid", False): W = np.repeat(W.mean(0, keepdims=True), len(Q), 0)
    return top_few(W)


# ================================================================================================ painting
class Tiles:
    """the painted tiles (tex31_paint.py's maps), read by three ways at once"""
    CUT = {"wood_worn": ("wood_worn_1.png", (0.02, 0.98, 0.64, 0.98)), "rust_plate": ("rust_plate_1.png", (0.56, 0.98, 0.28, 0.75)), "steel_worn": ("steel_worn_0.png", (0.15, 0.85, 0.12, 0.85)), "paint_chip": ("paint_chip_0.png", (0.12, 0.88, 0.10, 0.88)), "tape_cloth": ("tape_cloth_0.png", (0.05, 0.95, 0.115, 0.235)), "leather_worn": ("leather_worn_0.png", (0.02, 0.98, 0.02, 0.98)), "skin_burn": ("skin_burn_1.png", (0.05, 0.75, 0.05, 0.95))}
    EVEN = {"skin_burn": 1.0, "leather_worn": 0.9, "skin_sick": 0.7, "skin_crack": 0.8, "fur_mangy": 0.8, "steel_worn": 0.5, "wood_worn": 0.6, "rust_plate": 0.8, "rag_cloth": 0.6, "concrete": 0.6, "tape_cloth": 0.6}

    def __init__(s, folder): s.dir = folder; s.c = {}; s.m = {}; s.stand_in = False; s.texel = 0.0

    def get(s, n):
        if n not in s.c and not os.path.exists(s.dir) and s.stand_in:
            g = np.random.default_rng(len(n)).random((64, 64)); g = np.kron(g, np.ones((8, 8))) * 0.3 + 0.3; s.c[n] = (np.dstack([g] * 4).astype(F32), float(g.mean()), float(g.std())); log("NO TILE", n)
        if n not in s.c:
            cut = s.CUT.get(n); im = bpy.data.images.load(os.path.join(s.dir, "..", "raw", cut[0]) if cut else os.path.join(s.dir, f"T31_{n}_D.png")); im.colorspace_settings.name = "Non-Color"; w, h = im.size; a = np.empty(w * h * 4, F32); im.pixels.foreach_get(a); a = a.reshape(h, w, 4)[..., :3].copy(); bpy.data.images.remove(im)
            if cut: x0, x1, y0, y1 = cut[1]; a = a[int((1 - y1) * h):int((1 - y0) * h), int(x0 * w):int(x1 * w)]; a = np.concatenate([a, a[:, ::-1]], 1); a = np.concatenate([a, a[::-1]], 0); h, w = a.shape[:2]          # (its middle alone, mirrored so that it meets itself)
            # (the picture's own broad lights and darks taken out: they would show as a pattern)
            k = s.EVEN.get(n, 0.0)
            if k:
                q = 12; L = np.array([[a[i * h // q:(i + 1) * h // q, j * w // q:(j + 1) * w // q].mean((0, 1)) for j in range(q)] for i in range(q)], F32); L = (np.roll(L, 1, 0) + np.roll(L, -1, 0) + np.roll(L, 1, 1) + np.roll(L, -1, 1) + 2 * L) / 6; yy = (np.arange(h) + 0.5) * q / h - 0.5; xx = (np.arange(w) + 0.5) * q / w - 0.5; i, j = np.floor(yy).astype(int), np.floor(xx).astype(int); f, e = (yy - i)[:, None, None].astype(F32), (xx - j)[None, :, None].astype(F32); at = lambda u, v: L[np.ix_(u % q, v % q)]; B = (at(i, j) * (1 - e) + at(i, j + 1) * e) * (1 - f) + (at(i + 1, j) * (1 - e) + at(i + 1, j + 1) * e) * f; a = np.clip(a * (1 - k + k * L.mean((0, 1)) / np.maximum(B, 0.01)), 0, 1).astype(F32)
            g = a @ np.array([0.299, 0.587, 0.114], F32); s.c[n] = (np.dstack([a, g]), float(g.mean()), float(g.std()))
        return s.c[n]

    def level(s, n, size):
        """the tile halved until its own grain is no finer than the map's texels (finer, it would be speckles)"""
        a = s.get(n)[0]; k = max(0, int(round(math.log2(max(1e-6, s.texel * a.shape[1] / size))))) if s.texel else 0; k = min(k, int(math.log2(min(a.shape[:2]))) - 3)
        if (n, k) not in s.m:
            for _ in range(k): h, w = a.shape[0] // 2 * 2, a.shape[1] // 2 * 2; a = (a[:h:2, :w:2] + a[1:h:2, :w:2] + a[:h:2, 1:w:2] + a[1:h:2, 1:w:2]) / 4
            s.m[(n, k)] = a
        return s.m[(n, k)]

    def flat(s, n, uv, size=1.0):
        a = s.level(n, size); h, w = a.shape[:2]; x = (uv[:, 0] % 1.0) * w - 0.5; y = (uv[:, 1] % 1.0) * h - 0.5; i, j = np.floor(x).astype(int), np.floor(y).astype(int); f, g = (x - i)[:, None].astype(F32), (y - j)[:, None].astype(F32); i0, i1, j0, j1 = i % w, (i + 1) % w, j % h, (j + 1) % h
        return (a[j0, i0] * (1 - f) + a[j0, i1] * f) * (1 - g) + (a[j1, i0] * (1 - f) + a[j1, i1] * f) * g

    def tri(s, n, P, N, size=0.5, sharp=4.0):
        """(colour, light about 0: its grey less its mean over its spread) at `size` metres a tile; the picture's up is up"""
        w = np.abs(N) ** sharp; w /= w.sum(1, keepdims=True) + 1e-9; p = P / size; a = s.flat(n, p[:, [1, 2]], size) * w[:, :1] + s.flat(n, p[:, [0, 2]] + 0.37, size) * w[:, 1:2] + s.flat(n, p[:, [0, 1]] + 0.71, size) * w[:, 2:]; _, m, sd = s.get(n); return a[:, :3], (a[:, 3] - m) / sd


class Lines:
    """lines on the body (veins, scars, cracks, edges): segments with a radius and a number, asked for the nearest"""
    def __init__(s, segs=()): s.s = list(segs)
    def add(s, pts, r, tag=0.0): s.s += [(np.array(a, F32), np.array(b, F32), float(ra), float(rb), tag) for a, b, ra, rb in zip(pts, pts[1:], *( ([r] * len(pts), [r] * len(pts)) if np.isscalar(r) else (r, r[1:])))]

    def near(s, P, reach):
        """(distance over the line's radius, the line's radius, its tag) of the nearest; 99 where none"""
        lo, hi = P.min(0) - reach, P.max(0) + reach; d = np.full(len(P), 99, F32); R = np.full(len(P), 1, F32); T = np.zeros(len(P), F32)
        for a, b, ra, rb, tag in s.s:
            if (np.maximum(a, b) < lo).any() or (np.minimum(a, b) > hi).any(): continue
            ab = b - a; ap = P - a; t = np.clip(ap @ ab / max(float(ab @ ab), 1e-12), 0, 1); r = ra + (rb - ra) * t; e = np.linalg.norm(ap - t[:, None] * ab, axis=1) / r; m = e < d; d = np.where(m, e, d); R = np.where(m, r, R); T = np.where(m, tag, T)
        return d, R, T


def crawl(field, start, way, length, r0, r1, seed, step=0.03, wander=0.5, branch=0.0, only=None, out=None, tag=0.0, pull=0.55):
    """a line that crawls over the body from `start` toward `way`; branches with that chance a step"""
    g = np.random.default_rng(seed); out = out if out is not None else Lines(); p = field.snap(start, only=only); d = np.array(V(way).normalized()); w0 = d.copy(); n = max(2, int(length / step)); pts, rs = [p], [r0]
    for i in range(n):
        N = field.grad(p[None], only=only)[0]; d = d * (1 - pull * 0.4) + w0 * pull * 0.4 + g.normal(size=3) * wander * 0.6; d -= N * (d @ N); d /= np.linalg.norm(d) + 1e-9; p = field.snap(p + d * step, only=only); pts.append(p); rs.append(r0 + (r1 - r0) * (i + 1) / n)
        if g.random() < branch and i < n - 2: crawl(field, p, d + np.cross(N, d) * g.choice([-1, 1]) * 0.9, length * (1 - i / n) * 0.6, rs[-1] * 0.75, r1 * 0.7, int(g.integers(1 << 30)), step, wander, branch * 0.5, only, out, tag, pull * 0.6)
    out.add(pts, rs, tag); return out


class Ctx:
    """a handful of texels that lie together: P their places, N their normals, mats {surface: 0..1}"""
    pass


def unwrap(ob, angle=66, margin=0.002, big=None):
    """one map for the whole mesh, `big` {face: how much larger its island is laid}; packed by Blender"""
    bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob; me = ob.data
    while me.uv_layers: me.uv_layers.remove(me.uv_layers[0])
    me.uv_layers.new(name="UVMap"); bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.uv.smart_project(angle_limit=math.radians(angle), island_margin=margin, area_weight=0.0, correct_aspect=True, scale_to_bounds=False); bpy.ops.object.mode_set(mode="OBJECT")
    if big is not None:
        bm = bmesh.new(); bm.from_mesh(me); bm.faces.ensure_lookup_table(); u = bm.loops.layers.uv.active; seen = np.zeros(len(bm.faces), bool)
        for f in bm.faces:
            if seen[f.index]: continue
            st = [f]; seen[f.index] = True; I = []
            while st:
                x = st.pop(); I.append(x)
                for l in x.loops:
                    for m in l.edge.link_loops:
                        g = m.face
                        if g is x or seen[g.index]: continue
                        a = {l.vert: l[u].uv, l.link_loop_next.vert: l.link_loop_next[u].uv}; b = {m.vert: m[u].uv, m.link_loop_next.vert: m.link_loop_next[u].uv}
                        if all((a[v] - b[v]).length < 1e-5 for v in a): seen[g.index] = True; st.append(g)
            k = float(np.mean([big[x.index] for x in I]))
            if abs(k - 1) > 0.01:
                c = sum((l[u].uv for x in I for l in x.loops), Vector((0, 0))) / sum(len(x.loops) for x in I)
                for x in I:
                    for l in x.loops: l[u].uv = c + (l[u].uv - c) * k
        bm.to_mesh(me); bm.free()
    bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.uv.select_all(action="SELECT"); bpy.ops.uv.pack_islands(rotate=True, rotate_method="ANY", scale=True, margin_method="FRACTION", margin=margin, shape_method="CONCAVE"); bpy.ops.object.mode_set(mode="OBJECT")


def raster(ob, S):
    """each texel's triangle and its place, normal and tangent frame: dict of arrays over the covered texels, and the map's covered share"""
    me = ob.data; me.calc_loop_triangles(); me.calc_tangents(uvmap="UVMap"); nl = len(me.loops); T = np.empty(nl * 3, F32); N = np.empty(nl * 3, F32); B = np.empty(nl, F32); me.loops.foreach_get("tangent", T); me.loops.foreach_get("bitangent_sign", B); me.corner_normals.foreach_get("vector", N)
    T, N = T.reshape(-1, 3), N.reshape(-1, 3); uv = np.empty(nl * 2, F32); me.uv_layers["UVMap"].data.foreach_get("uv", uv); uv = uv.reshape(-1, 2) * S; tl = np.empty(len(me.loop_triangles) * 3, np.int32); me.loop_triangles.foreach_get("loops", tl); tl = tl.reshape(-1, 3)
    tv = np.empty(len(tl) * 3, np.int32); me.loop_triangles.foreach_get("vertices", tv); tv = tv.reshape(-1, 3); tp = np.empty(len(tl), np.int32); me.loop_triangles.foreach_get("polygon_index", tp); co = verts(ob)
    own = np.full((S, S), -1, np.int32); ba = np.zeros((S, S, 3), F32)
    for t in range(len(tl)):
        a, b, c = uv[tl[t]]; x0, y0 = np.floor(np.minimum(np.minimum(a, b), c) - 0.5).astype(int); x1, y1 = np.ceil(np.maximum(np.maximum(a, b), c) + 0.5).astype(int); x0, y0 = max(x0, 0), max(y0, 0); x1, y1 = min(x1, S), min(y1, S)
        d = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
        if abs(d) < 1e-9 or x1 <= x0 or y1 <= y0: continue
        X, Y = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5); w1 = ((X - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (Y - a[1])) / d; w2 = ((b[0] - a[0]) * (Y - a[1]) - (X - a[0]) * (b[1] - a[1])) / d; w0 = 1 - w1 - w2; m = (w0 > -1e-4) & (w1 > -1e-4) & (w2 > -1e-4)
        if m.any(): j, i = np.nonzero(m); own[j + y0, i + x0] = t; ba[j + y0, i + x0] = np.stack([w0[m], w1[m], w2[m]], 1)
    y, x = np.nonzero(own >= 0); t = own[y, x]; b = ba[y, x][:, :, None]; f = lambda A, ix: (A[ix[t]] * b).sum(1); P = f(co, tv)
    # (near ones together, so that a handful meets few shapes)
    q = np.floor((P - P.min(0)) / 0.12).astype(np.int64); o = np.lexsort((x, y, q[:, 2], q[:, 1], q[:, 0])); r = dict(x=x[o], y=y[o], tri=t[o], face=tp[t][o], P=P[o].astype(F32), N=unit(f(N, tl))[o].astype(F32), T=unit(f(T, tl))[o].astype(F32), s=B[tl[t, 0]][o]); me.free_tangents(); return r, len(x) / S / S


def fill(A, have, n=12):
    """the islands' edges carried outward n texels"""
    A = A.copy(); have = have.copy()
    for _ in range(n):
        S = np.zeros_like(A); c = np.zeros(have.shape, F32)
        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (1, -1), (-1, 1), (-1, -1)): h = np.roll(have, (dy, dx), (0, 1)); S += np.roll(A, (dy, dx), (0, 1)) * h[..., None]; c += h
        m = (~have) & (c > 0); A[m] = S[m] / c[m][:, None]; have |= m
    return A


def bake_ao(ob, S, samples=48, dist=0.6):
    """the light shut out, by Cycles"""
    sc = bpy.context.scene; sc.render.engine = "CYCLES"; p = bpy.context.preferences.addons["cycles"].preferences
    try: p.compute_device_type = "OPTIX"; p.get_devices(); [setattr(d, "use", d.type == "OPTIX") for d in p.devices]; sc.cycles.device = "GPU"
    except Exception as e: log("no GPU", e)
    sc.cycles.samples = samples; w = sc.world or bpy.data.worlds.new("w"); sc.world = w; w.light_settings.distance = dist
    im = bpy.data.images.new("ao", S, S, float_buffer=True); im.colorspace_settings.name = "Non-Color"; m = bpy.data.materials.new("ao"); m.use_nodes = True; n = m.node_tree.nodes.new("ShaderNodeTexImage"); n.image = im; m.node_tree.nodes.active = n; keep = [s.material for s in ob.material_slots]; ob.data.materials.clear(); ob.data.materials.append(m)
    bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob; bpy.ops.object.bake(type="AO", margin=8, use_clear=True)
    a = np.empty(S * S * 4, F32); im.pixels.foreach_get(a); a = a.reshape(S, S, 4)[..., 0].copy(); ob.data.materials.clear(); [ob.data.materials.append(k) for k in keep if k]; bpy.data.images.remove(im); bpy.data.materials.remove(m); return a


def save_png(path, A):
    h, w = A.shape[:2]; im = bpy.data.images.new("o", w, h, alpha=False); im.colorspace_settings.name = "Non-Color"; px = np.ones((h, w, 4), F32); px[..., :3] = np.clip(A, 0, 1); im.pixels.foreach_set(px.ravel()); im.filepath_raw = path; im.file_format = "PNG"; im.save(); bpy.data.images.remove(im)


def bake(ob, face_part, parts, painters, S, base, tiles, ao_size=1024, seed=0):
    """T_<base>_D / _N / _ORM / _E .png: returns {what: path} and the map's covered share"""
    R, share = raster(ob, S); tiles.texel = math.sqrt(sum(p.area for p in ob.data.polygons) / max(1, len(R["x"]))); log(f"a texel {tiles.texel * 1000:.2f} mm;",f"map {S}: covered {share:.2f}, {len(R['x'])} texels"); fp = np.array(face_part)[R["face"]]; ao = bake_ao(ob, ao_size); log("light baked"); n = len(R["x"]); out = {k: np.zeros((n, c), F32) for k, c in (("D", 3), ("N", 3), ("ORM", 3), ("E", 3))}
    yy = np.clip((R["y"] + 0.5) * ao_size / S - 0.5, 0, ao_size - 1); xx = np.clip((R["x"] + 0.5) * ao_size / S - 0.5, 0, ao_size - 1); j, i = yy.astype(int), xx.astype(int); j1, i1 = np.minimum(j + 1, ao_size - 1), np.minimum(i + 1, ao_size - 1); fy, fx = yy - j, xx - i; AO = (ao[j, i] * (1 - fx) + ao[j, i1] * fx) * (1 - fy) + (ao[j1, i] * (1 - fx) + ao[j1, i1] * fx) * fy
    jobs = []
    for k, pt in enumerate(parts):
        ix = np.nonzero(fp == k)[0]; jobs += [(pt, ix[a:a + 24000]) for a in range(0, len(ix), 24000)]

    def one(job):
        pt, ix = job; c = Ctx(); c.part = pt; c.info = pt.info; c.tiles = tiles; c.ao = AO[ix].astype(F32); P, N = R["P"][ix], R["N"][ix]; c.Pl, c.Nl = P, N
        fld = pt.field if pt.info.get("onfield", pt.paint in ("skin", "hide")) else None
        if fld is not None:
            for _ in range(3): P = P - N * np.clip(fld.raw(P, pt.only), -0.02, 0.02)[:, None]
            N = fld.grad(P, only=pt.only); bad = (N * c.Nl).sum(1) < 0.15; N[bad] = c.Nl[bad]
            near = fld.nearest(P, "mat", pt.only); bd = {m: d for m, d in near.items()}
            c.mats = {m: sstep(-1, 1, (np.min([x for q, x in bd.items() if q != m] + [np.full(len(P), 0.3, F32)], 0) - d) / 0.012) for m, d in bd.items()}; c.bone = fld.nearest(P, "bone", pt.only)
        else: c.mats = {}; c.bone = {}
        c.P, c.N = P, N; pn = painters[pt.paint]; e = max(0.0005, tiles.texel * 0.6); h0 = pn[0](c); a = unit(np.where(np.abs(N[:, 2:3]) < 0.9, np.cross(N, np.array([0, 0, 1], F32)), np.cross(N, np.array([1, 0, 0], F32)))); b = np.cross(N, a); g = []
        for d in (a, b): c.P = P + d * e; g.append((pn[0](c) - h0) / e)
        c.P = P; c.h = h0; s = np.hypot(*g); k = np.minimum(1, 1.6 / np.maximum(s, 1e-6)); Nd = unit(N - a * (g[0] * k)[:, None] - b * (g[1] * k)[:, None]); c.Nd = Nd
        col, ro, me_, em, cav = pn[1](c)
        T, NL = R["T"][ix], c.Nl; T = unit(T - NL * (T * NL).sum(1, keepdims=True)); BT = np.cross(NL, T) * R["s"][ix][:, None]; t = np.stack([(Nd * T).sum(1), (Nd * BT).sum(1), np.maximum((Nd * NL).sum(1), 0.05)], 1); out["N"][ix] = unit(t) * 0.5 + 0.5
        out["D"][ix] = col; out["ORM"][ix] = np.stack([np.clip(c.ao * cav, 0, 1), np.broadcast_to(ro, len(ix)), np.broadcast_to(me_, len(ix))], 1); out["E"][ix] = 0 if em is None else em
    list(POOL.map(one, jobs)); have = np.zeros((S, S), bool); have[R["y"], R["x"]] = True; files = {}
    for k, blank in (("D", (0.2, 0.18, 0.16)), ("N", (0.5, 0.5, 1)), ("ORM", (1, 0.8, 0)), ("E", (0, 0, 0))):
        if k == "E" and out["E"].max() < 0.02: continue
        A = np.zeros((S, S, 3), F32) + np.array(blank, F32); A[R["y"], R["x"]] = out[k]; A = fill(A, have, max(6, S // 170)); files[k] = f"{base}_{k}.png"; save_png(files[k], A)
    log("painted"); return files, share


# ---- the plain things' painters: (height in metres, look)
def lum(c): return c @ np.array([0.299, 0.587, 0.114], F32)
def tone(col, c): """a tile's shades in another colour"""; g = lum(col); return np.clip(np.asarray(c, F32) * (g / max(1e-3, float(np.mean(g))))[:, None], 0, 1)


def _edges(c, reach=0.05):
    L = c.info.get("edges"); return np.full(len(c.P), 1.0, F32) if L is None else np.minimum(L.near(c.P, reach)[0] * 0.01, 1.0)          # (metres: the lines' radius is 1 cm)


def rusty(c, size):
    """rust as it lies: the picture's grain, its orange and its black by noise (a picture's own patches show as a pattern)"""
    col, t = c.tiles.tri("rust_plate", c.P, c.N, size); g = tone(col, (0.225, 0.130, 0.092)); f = fbm(c.P, 0.075, 71, 4); g = mix(g, tone(col, (0.375, 0.165, 0.062)), 0.85 * sstep(0.02, 0.30, f + 0.08 * t)); g = mix(g, tone(col, (0.50, 0.265, 0.115)), 0.6 * sstep(0.25, 0.45, f + 0.06 * t)); return mix(g, tone(col, (0.105, 0.070, 0.058)), 0.75 * sstep(0.10, 0.38, fbm(c.P, 0.05, 72, 4) - 0.05 * t)), t


def rust_h(c):
    _, t = c.tiles.tri("rust_plate", c.P, c.N, c.info.get("size", 0.45)); return 0.0009 * t * c.info.get("bump", 1) + 0.0035 * noise(c.P, 0.09, 5) * c.info.get("dent", 1)


def rust_look(c):
    col, t = rusty(c, c.info.get("size", 0.45)); e = _edges(c); w = sstep(0.0, 0.012, e + 0.006 * noise(c.P, 0.02, 9)); f = fbm(c.P, 0.12, 3); paint = c.info.get("paint"); ro = 0.82 - 0.05 * t; me = np.full(len(t), 0.35, F32); col = col * c.info.get("tint", (1, 1, 1))
    if paint is not None:
        pc, pt = c.tiles.tri("paint_chip", c.P, c.N, c.info.get("size", 0.45) * 1.2); keep = sstep(-0.12, 0.12, f + c.info.get("paint_share", 0.1) + 0.10 * pt) * sstep(0.003, 0.02, e + 0.008 * noise(c.P, 0.03, 4)); keep = keep * sstep(-1.8, -0.8, pt); col = mix(col, tone(pc, paint), keep); ro = ro * (1 - keep) + 0.62 * keep; me = me * (1 - keep)
    bare = (1 - w) * sstep(-0.2, 0.3, noise(c.P, 0.05, 11)); col = mix(col, np.array([0.40, 0.38, 0.36]) * (1 + 0.1 * t[:, None]), bare * 0.75); ro = ro - 0.33 * bare; me = np.maximum(me, bare * 0.9)
    dirt = sstep(0.75, 0.35, c.ao); col = col * (1 - 0.55 * dirt)[:, None]; return np.clip(col, 0, 1), np.clip(ro, 0.2, 1), me, None, 1 - 0.3 * sstep(0.5, 2, -t)


def concrete_h(c): _, t = c.tiles.tri("concrete", c.P, c.N, 0.5); a, b, _ = cells(c.P, 0.035, 3); return 0.0016 * t + 0.003 * fbm(c.P, 0.08, 2) + 0.002 * (1 - sstep(0.15, 0.4, a))


def concrete_look(c):
    col, t = c.tiles.tri("concrete", c.P, c.N, 0.5); f = fbm(c.P, 0.25, 7); col = col * (0.95 + 0.25 * f)[:, None]; col = mix(col, (0.36, 0.20, 0.12), 0.5 * sstep(0.1, 0.5, fbm(c.P * np.array([1, 1, 0.35], F32), 0.12, 8)))
    blood = c.info.get("stain"); d = 0 if blood is None else sstep(0.30, 0.05, np.linalg.norm(c.P - np.array(blood, F32), axis=1) + 0.06 * f); col = mix(col, (0.17, 0.07, 0.05), 0.7 * d) if blood is not None else col
    return np.clip(col * (0.45 + 0.55 * c.ao)[:, None], 0, 1), 0.93 - 0.02 * t, 0.0, None, 1 - 0.25 * sstep(0.5, 2, -t)


def cloth_h(c):
    _, t = c.tiles.tri("rag_cloth", c.P, c.N, c.info.get("size", 0.35)); w = noise(c.P, 0.1, 3) * 0.05; folds = np.sin((c.P[:, 2] * 34 + 9 * noise(c.P, 0.22, 6) + 6 * w)) * sstep(-0.2, 0.5, noise(c.P, 0.3, 8)); return 0.0007 * t + 0.0045 * folds * c.info.get("folds", 1) + 0.005 * noise(c.P, (0.07, 0.07, 0.2), 12)


def cloth_look(c):
    col, t = c.tiles.tri("rag_cloth", c.P, c.N, c.info.get("size", 0.35)); f = fbm(c.P, 0.3, 4); col = tone(col, c.info.get("dye", (0.30, 0.26, 0.21))) * (1 + 0.22 * f)[:, None]; stain = sstep(0.05, 0.4, fbm(c.P, 0.22, 21)); col = mix(col, col * np.array([0.55, 0.45, 0.38], F32), stain)
    dust = sstep(c.info.get("dust", 0.6), 0.0, c.P[:, 2]); col = mix(col, (0.42, 0.34, 0.25), 0.45 * dust); hem = c.info.get("hem");
    if hem is not None: d = sstep(0.05, 0.0, np.abs(hem(c.P))); col = col * (1 - 0.45 * d)[:, None]
    return np.clip(col * (0.4 + 0.6 * c.ao)[:, None], 0, 1), 0.93, 0.0, None, 1 - 0.3 * sstep(0.3, 1.5, -c.h / 0.004)


def leather_h(c): _, t = c.tiles.tri("leather_worn", c.P, c.N, 0.3); return 0.0009 * t + 0.0006 * noise(c.P, 0.01, 3)


def leather_look(c):
    col, t = c.tiles.tri("leather_worn", c.P, c.N, 0.3); e = _edges(c); col = tone(col, c.info.get("dye", (0.21, 0.13, 0.085))); w = sstep(0.008, 0.0, e + 0.004 * noise(c.P, 0.015, 2)); col = mix(col, (0.40, 0.29, 0.20), 0.55 * w); return np.clip(col * (0.45 + 0.55 * c.ao)[:, None], 0, 1), 0.72 - 0.05 * t, 0.0, None, 1.0


def rope_h(c):
    a = c.info.get("lay", 0.018); L = c.info["line"]; P = c.P; k = np.argmin(((P[:, None] - L[None]) ** 2).sum(2), 1); d = L[(k + 1) % len(L)] - L[k]; d = unit(d); s = c.info["at"][k] + ((P - L[k]) * d).sum(1); r = P - L[k]; r = r - d * (r * d).sum(1)[:, None]; u = unit(np.cross(d, np.array([0.1, 0.2, 1], F32))); v = np.cross(d, u); th = np.arctan2((r * v).sum(1), (r * u).sum(1))
    return c.info.get("deep", 0.003) * np.abs(np.sin(s / a * math.pi + th * 1.5)) ** 0.6


def rope_look(c): f = fbm(c.P, 0.05, 3); k = np.clip(c.h / c.info.get("deep", 0.003), 0, 1); base = np.array(c.info.get("dye", (0.44, 0.35, 0.24)), F32); return np.clip(base * (0.35 + 0.65 * k)[:, None] * (1 + 0.25 * f)[:, None] * (0.5 + 0.5 * c.ao)[:, None], 0, 1), 0.92, 0.0, None, 0.5 + 0.5 * k


def bar_h(c):
    """a reinforcing bar: slanted ribs"""
    L = c.info["line"]; P = c.P; k = np.argmin(((P[:, None] - L[None]) ** 2).sum(2), 1); d = unit(L[np.minimum(k + 1, len(L) - 1)] - L[np.maximum(k - 1, 0)]); s = c.info["at"][k] + ((P - L[k]) * d).sum(1); _, t = c.tiles.tri("rust_plate", P, c.N, 0.3); p = c.info.get("rib", 0.016); return 0.0022 * sstep(0.2, 0.7, np.cos(s / p * 2 * math.pi)) + 0.0006 * t


def bone_h(c): return 0.0006 * fbm(c.P, (0.012, 0.012, 0.05), 3) + 0.0005 * noise(c.P, 0.006, 5)


def bone_look(c):
    """teeth, claws, bare bone: `root` (a place and how far: dark there), `dye`"""
    f = fbm(c.P, 0.03, 4); base = np.array(c.info.get("dye", (0.62, 0.52, 0.36)), F32); col = base * (1 + 0.22 * f)[:, None]; r = c.info.get("root")
    if r is not None: d = np.linalg.norm(c.P[:, None] - np.array(r[0], F32)[None], axis=2).min(1); col = mix(col, r[2] if len(r) > 2 else (0.20, 0.11, 0.07), 0.85 * sstep(r[1], r[1] * 0.15, d + 0.15 * r[1] * f))
    return np.clip(col * (0.45 + 0.55 * c.ao)[:, None], 0, 1), 0.48 + 0.1 * f, 0.0, None, 1.0


def eye_h(c): return np.zeros(len(c.P), F32)


def eye_look(c):
    """info: at, look (its way), r, iris, glow (0..), milky"""
    i = c.info; d = unit(c.P - np.array(i["at"], F32)); a = np.degrees(np.arccos(np.clip(d @ np.array(V(i["look"]).normalized(), F32), -1, 1))); f = noise(d, 0.12, 3); col = mix((0.50, 0.40, 0.29), (0.42, 0.10, 0.07), 0.6 * sstep(0.1, 0.6, noise(d, (0.5, 0.12, 0.12), 6))); ir = np.array(i.get("iris", (0.75, 0.55, 0.15)), F32)
    k = sstep(38, 32, a); col = mix(col, ir * (0.75 + 0.35 * f)[:, None], k); col = mix(col, ir * 0.25, k * sstep(27, 33, a)); pu = sstep(i.get("pupil", 11) + 3, i.get("pupil", 11), a); col = mix(col, (0.015, 0.01, 0.01), pu); g = i.get("glow", 0.0); return np.clip(col, 0, 1), 0.16, 0.0, (ir * (k * (1 - pu) * g)[:, None] if g else None), 1.0


def steel_h(c): _, t = c.tiles.tri("steel_worn", c.P, c.N, 0.3); return 0.0003 * t * c.info.get("bump", 1) + 0.0008 * noise(c.P, 0.05, 5) * c.info.get("dent", 1)


def steel_look(c):
    """dark steel, bare at its edges, rust in patches (`rust` 0..1)"""
    col, t = c.tiles.tri("steel_worn", c.P, c.N, 0.3); rc, rt = rusty(c, 0.35); e = _edges(c, 0.03); f = fbm(c.P, 0.07, 6); col = tone(col, c.info.get("dye", (0.20, 0.20, 0.205))); R = sstep(0.12, -0.12, f + 0.1 * t + 0.22 - 0.6 * c.info.get("rust", 0.5)); R = np.maximum(R, 0.8 * sstep(0.7, 0.4, c.ao) * sstep(-0.3, 0.2, f)); col = mix(col, rc * 1.05, R); ro = 0.42 - 0.04 * t; ro = ro * (1 - R) + 0.85 * R; me = 0.92 * (1 - R) + 0.25 * R
    w = sstep(0.0045, 0.0005, e + 0.003 * noise(c.P, 0.012, 9)) * sstep(-0.5, 0.1, noise(c.P, 0.04, 2)); col = mix(col, (0.52, 0.50, 0.47), w * 0.85); ro = ro * (1 - w) + 0.32 * w; me = np.maximum(me, w); return np.clip(col * (0.5 + 0.5 * c.ao)[:, None], 0, 1), np.clip(ro, 0.15, 1), me, None, 1.0


def wood_h(c): _, t = _wood(c); return 0.0006 * t


def _wood(c):
    """the grain along info['grain'] (a way)"""
    g = V(c.info.get("grain", (1, 0, 0))).normalized(); M = np.array(V(g).rotation_difference(V((1, 0, 0))).to_matrix(), F32); return c.tiles.tri("wood_worn", c.P @ M.T, c.N @ M.T, c.info.get("size", 0.3))


def wood_look(c):
    col, t = _wood(c); e = _edges(c, 0.03); f = fbm(c.P, 0.1, 5); col = tone(col, c.info.get("dye", (0.25, 0.155, 0.09))) * (1 + 0.2 * f)[:, None]; w = sstep(0.006, 0.0, e + 0.004 * noise(c.P, 0.02, 9)); col = mix(col, (0.45, 0.33, 0.21), 0.55 * w); return np.clip(col * (0.45 + 0.55 * c.ao)[:, None], 0, 1), 0.68 - 0.05 * t + 0.1 * w, 0.0, None, 1 - 0.2 * sstep(0.5, 2, -t)


def tape_h(c): _, t = c.tiles.tri("tape_cloth", c.P, c.N, 0.12); g = np.array(V(c.info.get("grain", (1, 0, 0))).normalized(), F32); s = c.P @ g / c.info.get("turn", 0.022) + 0.4 * noise(c.P, 0.05, 2); return 0.0004 * t + 0.0013 * (s - np.floor(s))


def tape_look(c): col, t = c.tiles.tri("tape_cloth", c.P, c.N, 0.12); f = fbm(c.P, 0.06, 5); k = np.clip((c.h + 0.0002) / 0.0014, 0, 1); col = tone(col, c.info.get("dye", (0.36, 0.33, 0.28))) * (0.6 + 0.4 * k)[:, None]; col = mix(col, col * np.array([0.5, 0.4, 0.33], F32), sstep(0.0, 0.4, f)); return np.clip(col * (0.5 + 0.5 * c.ao)[:, None], 0, 1), 0.9, 0.0, None, 1.0


PAINT = {"rust": (rust_h, rust_look), "concrete": (concrete_h, concrete_look), "cloth": (cloth_h, cloth_look), "leather": (leather_h, leather_look), "rope": (rope_h, rope_look), "bar": (bar_h, rust_look), "bone": (bone_h, bone_look), "eye": (eye_h, eye_look),
         "steel": (steel_h, steel_look), "wood": (wood_h, wood_look), "tape": (tape_h, tape_look)}


def along(pts):
    """a line's points and how far along each stands, for the rope's and the bar's painters"""
    P = np.array([list(p) for p in pts], F32); return dict(line=P, at=np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]).astype(F32))


def sharp_edges(ob, angle=35):
    """a hard mesh's edges as Lines, for its wear"""
    bm = bmesh.new(); bm.from_mesh(ob.data); L = Lines(); c = math.radians(angle); A = [(tuple(e.verts[0].co), tuple(e.verts[1].co)) for e in bm.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > c]; bm.free()
    for a, b in A: L.add([a, b], 0.01)
    return L


# ================================================================================================ the studio
def look_material(name, files):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); o = nt.nodes.new("ShaderNodeOutputMaterial"); b = nt.nodes.new("ShaderNodeBsdfPrincipled"); nt.links.new(b.outputs[0], o.inputs[0])

    def img(k, colour): n = nt.nodes.new("ShaderNodeTexImage"); n.image = bpy.data.images.load(files[k], check_existing=False); n.image.colorspace_settings.name = "sRGB" if colour else "Non-Color"; return n
    d = img("D", True); n = img("N", False); r = img("ORM", False); s = nt.nodes.new("ShaderNodeSeparateColor"); nm = nt.nodes.new("ShaderNodeNormalMap"); mx = nt.nodes.new("ShaderNodeMix"); mx.data_type = "RGBA"; mx.blend_type = "MULTIPLY"; mx.inputs[0].default_value = 0.6
    nt.links.new(r.outputs[0], s.inputs[0]); nt.links.new(d.outputs[0], mx.inputs[6]); nt.links.new(s.outputs[0], mx.inputs[7]); nt.links.new(mx.outputs[2], b.inputs["Base Color"]); nt.links.new(s.outputs[1], b.inputs["Roughness"]); nt.links.new(s.outputs[2], b.inputs["Metallic"]); nt.links.new(n.outputs[0], nm.inputs["Color"]); nt.links.new(nm.outputs[0], b.inputs["Normal"])
    if "E" in files: e = img("E", True); nt.links.new(e.outputs[0], b.inputs["Emission Color"]); b.inputs["Emission Strength"].default_value = 2.5
    return m


def studio(size=1.0):
    """a dusty floor, a warm key, a cool rim, a grey sky; EEVEE"""
    sc = bpy.context.scene; sc.render.engine = "BLENDER_EEVEE"; sc.eevee.taa_render_samples = 24
    try: sc.eevee.use_raytracing = False; sc.eevee.use_shadows = True
    except Exception: pass
    w = sc.world or bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True; bg = next(n for n in w.node_tree.nodes if n.type == "BACKGROUND"); bg.inputs[0].default_value = (0.50, 0.55, 0.62, 1); bg.inputs[1].default_value = 0.55
    for n in list(bpy.data.objects):
        if n.name.startswith("st_"): bpy.data.objects.remove(n, do_unlink=True)
    for n, e, c, r in (("st_key", 3.6, (1, 0.93, 0.82), (52, 0, 35)), ("st_rim", 2.2, (0.7, 0.82, 1), (60, 0, 200)), ("st_fill", 0.7, (0.9, 0.9, 1), (70, 0, 120))):
        l = bpy.data.lights.new(n, "SUN"); l.energy = e; l.color = c; l.angle = 0.05; o = bpy.data.objects.new(n, l); sc.collection.objects.link(o); o.rotation_euler = [math.radians(x) for x in r]
    me = bpy.data.meshes.new("st_floor"); s = 60 * size; me.from_pydata([(-s, -s, 0), (s, -s, 0), (s, s, 0), (-s, s, 0)], [], [(0, 1, 2, 3)]); f = bpy.data.objects.new("st_floor", me); sc.collection.objects.link(f); m = bpy.data.materials.new("st_floor"); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (0.20, 0.175, 0.145, 1); b.inputs["Roughness"].default_value = 0.95; me.materials.append(m)
    sc.view_settings.view_transform = "AgX"; sc.view_settings.exposure = 0.15; sc.render.film_transparent = False


def shoot(path, target, angle, dist, height=0.12, res=(640, 640), lens=70, hide=None):
    """a picture from `angle` degrees round (0: from the front), looking at `target`"""
    sc = bpy.context.scene; cam = bpy.data.objects.get("st_cam")
    if not cam: cam = bpy.data.objects.new("st_cam", bpy.data.cameras.new("st_cam")); sc.collection.objects.link(cam)
    a = math.radians(angle); t = V(target); p = t + V((math.cos(a), math.sin(a), height)).normalized() * dist; cam.location = p; cam.rotation_euler = (t - p).to_track_quat("-Z", "Y").to_euler(); cam.data.lens = lens; cam.data.clip_end = 500; cam.data.clip_start = 0.01; sc.camera = cam; sc.render.resolution_x, sc.render.resolution_y = res; sc.render.resolution_percentage = 100; sc.render.image_settings.file_format = "PNG"; sc.render.filepath = path; bpy.ops.render.render(write_still=True); return path


def sheet(path, files, cols):
    ims = []
    for f in files: im = bpy.data.images.load(f); im.colorspace_settings.name = "Non-Color"; w, h = im.size; a = np.empty(w * h * 4, F32); im.pixels.foreach_get(a); ims.append(a.reshape(h, w, 4)[..., :3].copy()); bpy.data.images.remove(im)
    h, w = ims[0].shape[:2]; rows = math.ceil(len(ims) / cols); S = np.zeros((rows * h, cols * w, 3), F32) + 0.1
    for i, a in enumerate(ims): r, c = divmod(i, cols); y = (rows - 1 - r) * h; S[y:y + a.shape[0], c * w:c * w + a.shape[1]] = a
    save_png(path, S)
    for f in files:
        if os.path.abspath(f) != os.path.abspath(path): os.remove(f)


def figure(at, height=1.8, colour=(0.25, 0.42, 0.62)):
    """a plain figure to measure by"""
    x, y = at; k = height / 1.8; F = Field()
    F.cap((x, y - 0.0, 1.62 * k), (x, y, 1.70 * k), 0.095 * k, 0.09 * k, "a", 0.03); F.cap((x, y, 1.0 * k), (x, y, 1.38 * k), 0.13 * k, 0.17 * k, "a", 0.06); F.cap((x, y, 1.4 * k), (x, y, 1.55 * k), 0.06 * k, 0.05 * k, "a", 0.04)
    for m in (1, -1): F.chain([(x, y + 0.1 * m * k, 0.95 * k), (x, y + 0.11 * m * k, 0.5 * k), (x, y + 0.11 * m * k, 0.07 * k)], [0.09 * k, 0.065 * k, 0.05 * k], "a"); F.cap((x, y + 0.11 * m * k, 0.05 * k), (x + 0.14 * k, y + 0.12 * m * k, 0.045 * k), 0.045 * k, 0.04 * k, "a"); F.chain([(x, y + 0.2 * m * k, 1.42 * k), (x, y + 0.27 * m * k, 1.13 * k), (x + 0.05 * k, y + 0.30 * m * k, 0.86 * k)], [0.055 * k, 0.045 * k, 0.035 * k], "a")
    lo, hi = F.box_of(); P, Q = polygonise(F.raw, lo, hi, 0.02); o = mesh_of(P, Q, "fig"); m = bpy.data.materials.new("fig"); m.use_nodes = True; m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (*colour, 1); o.data.materials.append(m); return o

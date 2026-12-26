"""The list of 2026-12-25, PR 8 and PR 9: what steppesart32.py and wasteart32.py share: static pieces built from junkkit32's sheets, tubes and
turned shapes, sculpted ones from distance fields, all on a few 2048 atlases.

- Metres in here, the front +X, the left +Y, up +Z (UE = Blender (x, -y, z)); written in centimetres. A piece's origin is the middle of its foot.
- A part's material is a tile's id (SourceArt/list32/places32_tex.json, "atlases"), its UVs are metres over that tile's "tile_m" as in junkkit32.
  `finish` lays them into the atlas: each UV island goes into one cell of its tile where it fits; one that is larger is cut along the tile's own
  borders (its edges split, so the neighbours keep the points and no crack opens), and each face is moved into the tile's rectangle, whose
  gutter repeats the tile. A piece's slots are its atlases ("W32_Cars" with T_W32_Cars_D / _N / _ORM.png), not its tiles. A tile marked "once"
  is a picture: its UVs are 0..1 and are not cut.
- Vertex colours "Col" (junkkit32.colour): R dust or earth lying on it, G rust or stain, B the light that reaches the place. The maps hold no
  light of their own: a material that leaves "Col" out draws the piece right, only cleaner and flatter.
- `finish` measures the piece (its box, triangles, open edges, faces lying in one plane over each other, pieces turned inside out), writes the
  FBX, reads it back, and writes the record."""
import json, math, os, random, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector, noise
from mathutils.bvhtree import BVHTree
import junkkit32 as J
from junkkit32 import K, V, PI, DET, RNG, tube, pipe, bar, drum, box, lathe, shell, quad, pane, side, flat, front, patch, bolts, bead, spike, coil, links, sag, net, tarp, roll, stick, place, move, toward, smooth01, split, bend, fbm, arc, outward

T4 = Matrix.Translation
def Rz(a): return Matrix.Rotation(a, 4, "Z")
def Ry(a): return Matrix.Rotation(a, 4, "Y")
def Rx(a): return Matrix.Rotation(a, 4, "X")
def rad(d): return math.radians(d)


ART = J.ART
DATA = json.load(open(os.path.join(ART, "places32_tex.json"), encoding="utf-8"))
ATLAS = DATA["atlases"]; ARGS = [a for a in K.ARGS]
OUT = ARGS[0] if ARGS and not ARGS[0].startswith("--") else os.path.join(ART, "kits", "places")
TEXDIR = ARGS[1] if len(ARGS) > 1 and not ARGS[1].startswith("--") else os.path.join(ART, "tex", "places")
RENDER = ARGS[ARGS.index("--render") + 1] if "--render" in ARGS else None
FAMILY = ["W32_Cars"]                      # (the atlases a piece takes its tiles from, the first that has the tile)
SIZE = 2048

for a_ in ATLAS.values():
    for i_, r_ in a_["regions"].items(): K.TEX[i_] = {"tile_m": r_.get("tile_m", 1.0)}
FLATC = {}


ALIAS = {"engine_alloy": "steel_raw", "burnt_rubber": "rubber"}      # (tiles of the vehicles' kit that no atlas here holds)


def part_material(mid):
    mid = ALIAS.get(mid, mid)
    m = bpy.data.materials.get("P32_" + mid) or bpy.data.materials.new("P32_" + mid); return m


K.material = part_material; J.material = part_material


def region(mid):
    for f in FAMILY + sorted(ATLAS):
        if mid in ATLAS[f]["regions"]: return f, ATLAS[f]["regions"][mid]
    raise KeyError(f"no tile {mid!r} in any atlas")


# ================================================================================================ the slots as the pictures show them
def slot(name):
    """the atlas's material, mixed with the vertex colours as the stage's is to"""
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; b = nt.nodes["Principled BSDF"]; L = nt.links.new; spec = ATLAS[name]

    def img(suffix, colour):
        p = os.path.join(TEXDIR, f"T_{name}_{suffix}.png")
        if not os.path.exists(p): return None
        n = nt.nodes.new("ShaderNodeTexImage"); n.image = bpy.data.images.load(p, check_existing=True); n.image.colorspace_settings.name = "sRGB" if colour else "Non-Color"; return n

    def mix(kind, f, a, c):
        n = nt.nodes.new("ShaderNodeMix"); n.data_type = "RGBA"; n.blend_type = kind
        for sock, val in ((n.inputs[0], f), (n.inputs[6], a), (n.inputs[7], c)):
            if isinstance(val, bpy.types.NodeSocket): L(val, sock)
            else: sock.default_value = val
        return n.outputs[2]

    def mul(a, k): n = nt.nodes.new("ShaderNodeMath"); n.operation = "MULTIPLY"; L(a, n.inputs[0]); n.inputs[1].default_value = k; return n.outputs[0]
    d = img("D", True); base = d.outputs["Color"] if d else (.4, .38, .34, 1); at = nt.nodes.new("ShaderNodeVertexColor"); at.layer_name = "Col"; sp = nt.nodes.new("ShaderNodeSeparateColor"); L(at.outputs["Color"], sp.inputs["Color"])
    if spec.get("stain"): base = mix("MIX", mul(sp.outputs["Green"], spec.get("stain_share", 0.5)), base, (*spec["stain"], 1))
    base = mix("MIX", mul(sp.outputs["Red"], spec.get("dust_share", 0.38)), base, (*spec.get("dust", J.DUST_RGB), 1)); base = mix("MULTIPLY", 1.0, base, mix("MIX", sp.outputs["Blue"], (0.22, 0.22, 0.24, 1), (1, 1, 1, 1))); L(base, b.inputs["Base Color"])
    n = img("N", False)
    if n: nm = nt.nodes.new("ShaderNodeNormalMap"); L(n.outputs["Color"], nm.inputs["Color"]); L(nm.outputs["Normal"], b.inputs["Normal"])
    o = img("ORM", False)
    if o: s2 = nt.nodes.new("ShaderNodeSeparateColor"); L(o.outputs["Color"], s2.inputs["Color"]); L(s2.outputs["Green"], b.inputs["Roughness"]); L(s2.outputs["Blue"], b.inputs["Metallic"])
    return m


# ================================================================================================ sculpted shapes
class Field:
    """a distance field on a grid of h m between lo and hi: shapes added and taken away with soft joints, then made a mesh"""
    def __init__(s, lo, hi, h=0.02):
        s.lo, s.h = np.array(lo, np.float32), h; n = np.ceil((np.array(hi) - np.array(lo)) / h).astype(int) + 1; s.X, s.Y, s.Z = np.meshgrid(*[np.arange(k, dtype=np.float32) * h + s.lo[i] for i, k in enumerate(n)], indexing="ij"); s.F = np.full(s.X.shape, 10.0, np.float32)

    def add(s, d, k=0.03): s.F = s.soft(s.F, d, k); return s
    def cut(s, d, k=0.02): s.F = -s.soft(-s.F, d, k); return s
    def keep(s, d, k=0.02): s.F = -s.soft(-s.F, -d, k); return s

    @staticmethod
    def soft(a, b, k):
        if k <= 0: return np.minimum(a, b)
        q = np.clip(0.5 + 0.5 * (b - a) / k, 0, 1); return b * (1 - q) + a * q - k * q * (1 - q)

    def ball(s, c, r, rot=None):
        """an ellipsoid (r one number or three), rot a 3x3 turn"""
        r = np.broadcast_to(np.array(r, np.float32), (3,)); P = [s.X - c[0], s.Y - c[1], s.Z - c[2]]
        if rot is not None: R = np.array(rot, np.float32).T; P = [R[i, 0] * P[0] + R[i, 1] * P[1] + R[i, 2] * P[2] for i in range(3)]
        q = np.sqrt(sum((p / a) ** 2 for p, a in zip(P, r))); g = np.sqrt(sum((p / (a * a)) ** 2 for p, a in zip(P, r))); return q * (q - 1) / np.maximum(g, 1e-6)

    def rod(s, a, b, ra, rb=None):
        """a round cone from a to b"""
        rb = ra if rb is None else rb; a, b = np.array(a, np.float32), np.array(b, np.float32); d = b - a; t = np.clip(((s.X - a[0]) * d[0] + (s.Y - a[1]) * d[1] + (s.Z - a[2]) * d[2]) / float(d @ d), 0, 1)
        return np.sqrt((s.X - a[0] - d[0] * t) ** 2 + (s.Y - a[1] - d[1] * t) ** 2 + (s.Z - a[2] - d[2] * t) ** 2) - (ra + (rb - ra) * t)

    def chain(s, pts, radii, k=0.02):
        out = None
        for (a, b), (ra, rb) in zip(zip(pts, pts[1:]), zip(radii, radii[1:])): d = s.rod(a, b, ra, rb); out = d if out is None else s.soft(out, d, k)
        return out

    def rough(s, amp, scale, seed=0):
        """the whole shape's skin moved by noise"""
        rng = np.random.default_rng(seed); n = 24; g = rng.random((n, n, n)).astype(np.float32) * 2 - 1
        def at(sc):
            P = [((a / sc) % n) for a in (s.X, s.Y, s.Z)]; I = [p.astype(np.int16) for p in P]; f = [p - i for p, i in zip(P, I)]; f = [q * q * (3 - 2 * q) for q in f]; o = 0
            for c in range(8):
                e = [(c >> j) & 1 for j in range(3)]; w = 1
                for j in range(3): w = w * (f[j] if e[j] else 1 - f[j])
                o = o + w * g[(I[0] + e[0]) % n, (I[1] + e[1]) % n, (I[2] + e[2]) % n]
            return o
        s.F = s.F + amp * (at(scale) + 0.5 * at(scale * 0.47)); return s

    def mesh(s, mat, tris=3000, smooth=1, name="sculpt", turn=PI / 2):
        """turn: a quarter, so a tile's upright grain runs along x"""
        F = s.F; S = F < 0; assert not (S[0].any() or S[-1].any() or S[:, 0].any() or S[:, -1].any() or S[:, :, 0].any() or S[:, :, -1].any()), "the shape reaches its grid's edge"
        c = [(i, j, k) for i in (0, 1) for j in (0, 1) for k in (0, 1)]; sh = tuple(n - 1 for n in F.shape); at = lambda A, o: A[o[0]:o[0] + sh[0], o[1]:o[1] + sh[1], o[2]:o[2] + sh[2]]
        cnt = sum(at(S, o).astype(np.int8) for o in c); mask = (cnt > 0) & (cnt < 8); idx = np.full(sh, -1, np.int64); m = int(mask.sum()); idx[mask] = np.arange(m); acc, num = np.zeros((m, 3), np.float32), np.zeros(m, np.float32)
        for a in c:
            for ax in range(3):
                if a[ax]: continue
                b = list(a); b[ax] = 1; fa, fb = at(F, a)[mask], at(F, b)[mask]; x = (fa < 0) != (fb < 0); t = np.where(x, fa / np.where(x, fa - fb, 1), 0); p = np.tile(np.array(a, np.float32), (m, 1)); p[:, ax] = t; acc += p * x[:, None]; num += x
        co = (np.argwhere(mask) + acc / num[:, None]) * s.h + s.lo; Q = []
        for ax in range(3):
            u, v = (ax + 1) % 3, (ax + 2) % 3; a = np.moveaxis(S, ax, 0); x = a[:-1] != a[1:]; x = np.moveaxis(x, 0, ax); p = np.argwhere(x); p = p[(p[:, u] > 0) & (p[:, v] > 0)]; ins = S[p[:, 0], p[:, 1], p[:, 2]]
            def cell(du, dv): q = p.copy(); q[:, u] += du; q[:, v] += dv; return idx[q[:, 0], q[:, 1], q[:, 2]]
            f = np.stack([cell(-1, -1), cell(0, -1), cell(0, 0), cell(-1, 0)], 1); f[~ins] = f[~ins][:, ::-1]; Q.append(f)
        Q = np.concatenate(Q); me = bpy.data.meshes.new(name); me.from_pydata(co.tolist(), [], Q.tolist()); me.update(); ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob); me.materials.append(part_material(mat))
        if smooth: q = ob.modifiers.new("s", "SMOOTH"); q.factor = 0.5; q.iterations = smooth
        n = 2 * len(Q)
        if n > tris: q = ob.modifiers.new("d", "DECIMATE"); q.ratio = tris / n
        bake(ob)
        for p_ in ob.data.polygons: p_.use_smooth = True
        return K.uv_box(ob, mat, turn)


def bake(ob):
    """the object's modifiers made its mesh"""
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get())); ob.modifiers.clear(); old = ob.data; ob.data = me; bpy.data.meshes.remove(old); return ob


def curve(pts, x):
    """a smooth line through [(x, y), ...] read at x (numpy; monotone cubic where it can be, flat past its ends)"""
    P = np.array(pts, float); X, Y = P[:, 0], P[:, 1]; h = np.diff(X); d = np.diff(Y) / h; m = np.concatenate([[d[0]], (d[:-1] + d[1:]) / 2, [d[-1]]])
    m[1:-1][d[:-1] * d[1:] <= 0] = 0; x = np.clip(np.asarray(x, float), X[0], X[-1]); i = np.clip(np.searchsorted(X, x) - 1, 0, len(h) - 1); t = (x - X[i]) / h[i]
    return ((2 * t ** 3 - 3 * t ** 2 + 1) * Y[i] + (t ** 3 - 2 * t ** 2 + t) * h[i] * m[i] + (-2 * t ** 3 + 3 * t ** 2) * Y[i + 1] + (t ** 3 - t ** 2) * h[i] * m[i + 1])


def sweep(points, radii, mat, seg=10, n=3, flat_=1.0, up=(0, 0, 1), rough=0.0, cap=None, jag=0.0, seed=0.0, scale=0.25, twist=0.0, dish=0.25):
    """a limb along a smooth line through points, its radius read from `radii` (one a point), oval by flat_ (its half across over its half along
    `up`), its skin moved by noise; an end of radius 0 is a point; a cut end is closed by `cap` (a tile; the same as its side if none), jagged by jag"""
    P = bend(points, n) if len(points) > 2 else [V(p) for p in points]; m = len(P); R = curve([(i, r) for i, r in enumerate(radii)], [i * (len(radii) - 1) / (m - 1) for i in range(m)]); bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); tl = K.tile_m(mat); ref = V(up); L = 0.0; rings = []; Ls = []; rng = random.Random(int(seed * 97) + seg); caps = []
    g = max(R) * 2 * PI / tl
    for i, p in enumerate(P):
        a = (P[i] - P[i - 1]) if i else (P[1] - P[0]); b = (P[i + 1] - P[i]) if i + 1 < m else a; d = (a.normalized() + b.normalized()).normalized(); s = d.cross(ref)
        if s.length < 1e-4: s = d.cross(V((1, 0.3, 0)))
        s.normalize(); u = s.cross(d).normalized(); ref = u; L += (P[i] - P[i - 1]).length if i else 0.0; Ls.append(L); r = float(R[i])
        if r < 1e-4: rings.append([bm.verts.new(p)] * seg); continue
        ring = []
        for k in range(seg):
            q = 2 * PI * k / seg + twist * L; o = s * math.cos(q) * flat_ + u * math.sin(q); w = p + o * r; w += o * r * rough * fbm(w, scale, seed) if rough else V((0, 0, 0)); w += d * rng.uniform(-jag, jag) if jag and i in (0, m - 1) else V((0, 0, 0)); ring.append(bm.verts.new(w))
        rings.append(ring); (caps.append((ring, d * (1 if i else -1), r)) if i in (0, m - 1) else None)
    for i in range(m - 1):
        for k in range(seg):
            k1 = (k + 1) % seg; vs = [rings[i][k], rings[i][k1], rings[i + 1][k1], rings[i + 1][k]]; uv = [(k, i), (k + 1, i), (k + 1, i + 1), (k, i + 1)]; q = [(v, w) for j, (v, w) in enumerate(zip(vs, uv)) if v not in vs[:j]]
            if len(q) < 3: continue
            f = bm.faces.new([v for v, _ in q])
            for lp, (_, w) in zip(f.loops, q): lp[uvl].uv = (w[0] / seg * g, Ls[w[1]] / tl)
    tc = K.tile_m(cap or mat); once = region(cap or mat)[1].get("once")
    for ring, d, r in caps:
        c = bm.verts.new(sum((v.co for v in ring), V((0, 0, 0))) / seg - d * r * dish); R1 = max((v.co - c.co).length for v in ring); a0 = d.orthogonal().normalized(); b0 = d.cross(a0)
        for k in range(seg):
            f = bm.faces.new([ring[k], ring[(k + 1) % seg], c]); f.material_index = 1 if cap else 0
            for lp in f.loops: w = lp.vert.co - c.co; lp[uvl].uv = (0.5 + w.dot(a0) * 0.46 / R1, 0.5 + w.dot(b0) * 0.46 / R1) if once else (w.dot(a0) / tc, w.dot(b0) / tc)
    ob = K.link(bm, "sweep", mat, True)
    if cap:                                                                    # (link clears the slots, and the faces' numbers with them)
        ob.data.materials.append(part_material(cap)); k = len(ob.data.polygons) - seg * len(caps)
        for p in ob.data.polygons: p.material_index = int(p.index >= k)
    return ob


def ground(R, z, mat, rings=(0.0, 1.0), seg=48, out=None, mats=None, name="ground", under=0.06):
    """a low round thing that lies on the ground: z(x, y) over rings of R(angle) times each of `rings` (the first above 0: open in its middle),
    closed underneath `under` m down; mats: a tile by each ring's place"""
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); tl = K.tile_m(mat); top, low = [], []
    for q in rings:
        if q <= 1e-6: v = bm.verts.new((0, 0, z(0, 0))); w = bm.verts.new((0, 0, -under)); top.append([v] * seg); low.append([w] * seg); continue
        a, b = [], []
        for k in range(seg): t = 2 * PI * k / seg; r = R(t) * q; x, y = r * math.cos(t), r * math.sin(t); a.append(bm.verts.new((x, y, z(x, y)))); b.append(bm.verts.new((x, y, min(-under, z(x, y) - 0.01))))
        top.append(a); low.append(b)

    def face(vs, mi=0):
        vs = [v for j, v in enumerate(vs) if v not in vs[:j]]
        if len(vs) < 3: return
        f = bm.faces.new(vs); f.material_index = mi
        for lp in f.loops: lp[uvl].uv = (lp.vert.co.x / tl, lp.vert.co.y / tl)
    n = len(rings); full = rings[0] <= 1e-6
    for k in range(seg):
        k1 = (k + 1) % seg
        for i in range(n - 1): face([top[i][k], top[i + 1][k], top[i + 1][k1], top[i][k1]]); face([low[i][k1], low[i + 1][k1], low[i + 1][k], low[i][k]])
        face([top[-1][k], low[-1][k], low[-1][k1], top[-1][k1]])
        if not full: face([top[0][k1], low[0][k1], low[0][k], top[0][k]])
    return K.link(bm, name, mat, True)


def retile(ob, mat, test):
    """the faces for which test(middle, normal) holds given another tile (their UVs, in metres, kept in its size)"""
    me = ob.data; M = ob.matrix_world; R = M.to_3x3(); names = [m.name[4:] for m in me.materials]
    if mat not in names: me.materials.append(part_material(mat)); names.append(mat)
    k = names.index(mat); uv = me.uv_layers.active.data; new = K.tile_m(mat)
    for p in me.polygons:
        if p.material_index != k and test(M @ p.center, (R @ p.normal).normalized()):
            f = K.tile_m(names[p.material_index]) / new; p.material_index = k
            for li in p.loop_indices: uv[li].uv = uv[li].uv * f
    return ob


def picture(ob, ax, ay, lo, hi):
    """a picture laid once on the part: u along ax and v along ay (two directions of the piece), from lo to hi in metres"""
    me = ob.data; uv = me.uv_layers.active or me.uv_layers.new(name="UVMap"); M = ob.matrix_world; ax, ay = V(ax), V(ay)
    for lp in me.loops: p = M @ me.vertices[lp.vertex_index].co; uv.data[lp.index].uv = (min(1, max(0, (p.dot(ax) - lo[0]) / (hi[0] - lo[0]))), min(1, max(0, (p.dot(ay) - lo[1]) / (hi[1] - lo[1]))))
    return ob


def leaf_strip(points, widths, mat, up=(0, 0, 1), t=0.004, bow=0.0):
    """a blade or frond along points: a thin closed strip, folded down its middle"""
    P = [V(p) for p in points]; ref = V(up); G = []
    for i, p in enumerate(P):
        d = (P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)]).normalized(); s = d.cross(ref); s = s.normalized() if s.length > 1e-4 else V((0, 1, 0)); u = s.cross(d); G.append([p - s * widths[i], p + u * bow * widths[i], p + s * widths[i]])
    return shell(G, t, mat)


def chunk(r, mat, at=(0, 0, 0), seed=0, squash=0.75, cuts=5, sub=1):
    """a broken lump: a ball with flats struck off it"""
    rng = random.Random(seed); bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=1.0); W = [(V((rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0, 1))).normalized(), rng.uniform(0.45, 0.8)) for _ in range(cuts)]
    for v in bm.verts:
        for n, d in W:
            q = v.co.dot(n)
            if q > d: v.co -= n * (q - d)
        v.co = V((v.co.x * r, v.co.y * r * rng.uniform(0.85, 1.0), v.co.z * r * squash)) * rng.uniform(0.94, 1.06)
    return K.uv_box(K.link(bm, "chunk", mat, False, T4(at) @ Rz(rng.uniform(0, 6.28))), mat)


# ================================================================================================ pieces laid on each other
def world(ob):
    """the part's points where they stand"""
    M = np.array(ob.matrix_world); co = np.array([v.co[:] for v in ob.data.vertices]); return co @ M[:3, :3].T + M[:3, 3]


def tree(obs):
    co, tri, b = [], [], 0
    for o in obs: me = o.data; me.calc_loop_triangles(); c = world(o); co.append(c); tri += [[i + b for i in t.vertices] for t in me.loop_triangles]; b += len(c)
    return BVHTree.FromPolygons(np.concatenate(co).tolist(), tri), np.concatenate(co)


def drop(obs, pile, sink=0.03, floor=0.0):
    """the parts let straight down until they meet the pile or the floor, then `sink` m into it: how far they fell"""
    T, _ = tree(pile) if pile else (None, None); mine, co = tree(obs); gap = float(co[:, 2].min()) - floor
    if T:
        for p in co[:: max(1, len(co) // 500)]:
            h = T.ray_cast(V(p) + V((0, 0, 0.0)), V((0, 0, -1)))
            if h[0] is not None: gap = min(gap, h[3])
        for o in pile:
            for p in world(o)[:: 1 + len(o.data.vertices) // 300]:
                h = mine.ray_cast(V(p), V((0, 0, 1)))
                if h[0] is not None: gap = min(gap, h[3])
    d = gap + sink
    for o in obs: move(o, 0, 0, -d)
    return d


def settle(make, pile, at, rng, tries=6, sink=0.03, lean=0.5, high=6.0, floor=0.0):
    """a thing dropped at `at` (x, y) turned as it lies lowest of `tries` ways; make() gives its parts about the origin"""
    obs = flatten(make()); keep = [o.matrix_world.copy() for o in obs]; best = None
    for _ in range(tries):
        M = T4((at[0], at[1], high)) @ Rz(rng.uniform(0, 2 * PI)) @ Rx(rng.uniform(-lean, lean)) @ Ry(rng.uniform(-lean, lean))
        for o, k in zip(obs, keep): o.matrix_world = M @ k
        bpy.context.view_layer.update(); drop(obs, pile, sink, floor); z = float(np.mean([world(o)[:, 2].mean() for o in obs]))
        if best is None or z < best[0]: best = (z, [o.matrix_world.copy() for o in obs])
    for o, m in zip(obs, best[1]): o.matrix_world = m
    return obs


def flatten(x):
    out = []
    for o in (x if isinstance(x, (list, tuple)) else [x]): out += flatten(o) if isinstance(o, (list, tuple)) else [o]
    return out


def put(x, M): return [place(o, M) for o in flatten(x)]


# ================================================================================================ the piece finished
def cut_line(bm, uvl, faces, ax):
    """the faces cut along the whole numbers of their UVs' axis ax"""
    todo = list(faces); done = []
    while todo:
        f = todo.pop(); q = [lp[uvl].uv[ax] for lp in f.loops]; lo, hi = min(q), max(q); k = math.floor(lo + 1e-5) + 1
        if k >= hi - 1e-5: done.append(f); continue
        n = len(f.loops); on = []
        for lp in list(f.loops):
            a, b = lp[uvl].uv[ax] - k, lp.link_loop_next[uvl].uv[ax] - k
            if (a < -1e-5 and b > 1e-5) or (a > 1e-5 and b < -1e-5): e, v = lp.edge, lp.vert; on.append((e, v, a / (a - b)))
        for e, v, t in on: bmesh.utils.edge_split(e, v, t)
        vs = []
        for lp in f.loops:
            if abs(lp[uvl].uv[ax] - k) < 2e-5 and lp.vert not in vs: lp[uvl].uv[ax] = k; vs.append(lp.vert)
        if len(vs) < 2: done.append(f); continue
        a, b = vs[0], vs[-1]
        try: g = bmesh.utils.face_split(f, a, b)
        except ValueError: done.append(f); continue
        g = g[0] if isinstance(g, tuple) else g
        if g is None: done.append(f); continue
        todo += [f, g]
    return done


def lay(ob, rng):
    """the part's UVs laid into its tiles' rectangles; its materials become its atlases"""
    me = ob.data; names = [m.name[4:] for m in me.materials]; reg = [region(n) for n in names]; bm = bmesh.new(); bm.from_mesh(me); uvl = bm.loops.layers.uv.active; bm.faces.ensure_lookup_table()
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.loops) > 4 and not reg[f.material_index][1].get("once")]); seen = set(); isl = []
    for f0 in bm.faces:
        if f0 in seen: continue
        seen.add(f0); st = [f0]; g = []
        while st:
            f = st.pop(); g.append(f)
            for lp in f.loops:
                o = lp.link_loop_radial_next
                if o is lp or o.face in seen or o.face.material_index != f.material_index: continue
                a, b = lp[uvl].uv, lp.link_loop_next[uvl].uv; c, d = (o.link_loop_next[uvl].uv, o[uvl].uv) if o.vert is not lp.vert else (o[uvl].uv, o.link_loop_next[uvl].uv)
                if (a - c).length < 1e-4 and (b - d).length < 1e-4: seen.add(o.face); st.append(o.face)
        isl.append(g)
    isl.sort(key=lambda g: (g[0].material_index, *(round(min(v.co[k] for f in g for v in f.verts), 4) for k in (0, 1, 2)), len(g)))      # (a boolean gives its faces in any order: the draws below go by place)
    for g in isl:
        r = reg[g[0].material_index][1]
        if r.get("once"): continue
        for ax in (0, 1):
            q = [lp[uvl].uv[ax] for f in g for lp in f.loops]; lo, hi = min(q), max(q); w = hi - lo; d = (rng.random() * (0.998 - w) + 0.001 if w < 0.998 else (rng.random() if not r.get("grid") else 0.0)) - lo
            if r.get("grid") and w >= 0.998: d = -math.floor(lo)
            for f in g:
                for lp in f.loops: lp[uvl].uv[ax] += d
    for m, (_, r) in enumerate(reg):
        if r.get("once"): continue
        for ax in (0, 1): cut_line(bm, uvl, [f for f in bm.faces if f.material_index == m], ax)
    for f in bm.faces:
        r = reg[f.material_index][1]; x, y, w, h = r["rect"]; g = r.get("gutter", 16); n = len(f.loops)
        cu, cv = [0 if r.get("once") else math.floor(sum(lp[uvl].uv[k] for lp in f.loops) / n) for k in (0, 1)]
        for lp in f.loops:
            u, v = lp[uvl].uv; u, v = min(1.0, max(0.0, u - cu)), min(1.0, max(0.0, v - cv)); lp[uvl].uv = ((x + g + u * (w - 2 * g)) / SIZE, 1 - (y + g + (1 - v) * (h - 2 * g)) / SIZE)
    slots = []
    for f, _ in reg: slots += [f] if f not in slots else []
    to = [slots.index(f) for f, _ in reg]
    for f in bm.faces: f.material_index = to[f.material_index]
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.loops) > 3]); idx = [f.material_index for f in bm.faces]; bm.to_mesh(me); bm.free(); me.materials.clear()
    for s in slots: me.materials.append(slot(s))
    me.polygons.foreach_set("material_index", idx)                             # (clearing the slots clears them too)
    return ob


def joined(name, angle=38.0):
    """the scene's parts applied, laid into the atlases, joined; smooth but for the edges sharper than angle"""
    dg = bpy.context.evaluated_depsgraph_get(); rng = random.Random(name); made = []
    for o in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
        me = bpy.data.meshes.new_from_object(o.evaluated_get(dg)); me.transform(o.matrix_world)
        if o.matrix_world.determinant() < 0: me.flip_normals()
        mats = [m for m in me.materials]
        if me.uv_layers.active is None: raise RuntimeError("no UVs: " + o.name)
        for u in [u for u in me.uv_layers if not u.active]: me.uv_layers.remove(u)
        me.uv_layers.active.name = "UVMap"; n = bpy.data.objects.new("p", me); bpy.context.scene.collection.objects.link(n); made.append(lay(n, rng)); bpy.data.objects.remove(o, do_unlink=True)
    bpy.ops.object.select_all(action="DESELECT")
    for m in made: m.select_set(True)
    bpy.context.view_layer.objects.active = made[0]
    if len(made) > 1: bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active; ob.name = ob.data.name = name; bpy.ops.object.shade_smooth_by_angle(angle=rad(angle)); bpy.ops.object.material_slot_remove_unused()
    # (slots of one name made one, in their atlases' order)
    me = ob.data; names = [m.name for m in me.materials]; first = sorted(set(names)); idx = np.empty(len(me.polygons), int); me.polygons.foreach_get("material_index", idx); me.materials.clear()
    for s in first: me.materials.append(slot(s))
    me.polygons.foreach_set("material_index", np.array([first.index(n) for n in names])[idx]); me.calc_loop_triangles(); return ob


def check(ob):
    """what would show as a fault: open edges, islands turned inside out, thin triangles, faces in one plane over each other (cm2)"""
    me = ob.data; bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6); bm.verts.ensure_lookup_table(); comp = {}; n = 0; vol = []
    for v0 in bm.verts:
        if v0 in comp: continue
        st = [v0]; comp[v0] = n
        while st:
            v = st.pop()
            for e in v.link_edges:
                o = e.other_vert(v)
                if o not in comp: comp[o] = n; st.append(o)
        n += 1
    vol = np.zeros(n); opened = np.zeros(n, int); bnd = 0
    for f in bm.faces: a, b, c = [v.co for v in f.verts][:3]; vol[comp[f.verts[0]]] += a.dot(b.cross(c)) / 6
    for e in bm.edges:
        if len(e.link_faces) == 1: bnd += 1; opened[comp[e.verts[0]]] += 1
    F = list(bm.faces); co = [v.co[:] for v in bm.verts]; bm.verts.index_update(); T = BVHTree.FromPolygons(co, [[v.index for v in f.verts] for f in F]); over = 0.0; where = []; thin = 0
    for i, f in enumerate(F):
        a = f.calc_area(); thin += a < 1e-9
        if a < 4e-5 or (f.normal.z < -0.98 and max(v.co.z for v in f.verts) < 0.08): continue      # (nobody sees what lies on the ground)
        c = comp[f.verts[0]]; P = [v.co for v in f.verts]; S = [(P[0] + P[1] + P[2]) / 3, P[0] * .7 + P[1] * .15 + P[2] * .15, P[0] * .15 + P[1] * .7 + P[2] * .15, P[0] * .15 + P[1] * .15 + P[2] * .7]; hit = 0
        for s in S: hit += any(j != i and comp[F[j].verts[0]] != c and n_.dot(f.normal) > 0.9995 for _, n_, j, _ in T.find_nearest_range(s, 0.0012))
        if hit: over += a * hit / 4 * 1e4; where.append((round(a * hit / 4 * 1e4, 1), tuple(round(x, 2) for x in S[0])))
    bm.free(); return {"islands": n, "open_edges": bnd, "inside_out": int(((vol < -1e-7) & (opened == 0)).sum()), "thin_triangles": int(thin), "one_plane_cm2": round(over / 2, 1)}, sorted(where, reverse=True)[:6]


def ue(p): return [round(p[0] * 100, 1), round(-p[1] * 100, 1), round(p[2] * 100, 1)]


def write(ob, name):
    os.makedirs(OUT, exist_ok=True); p = os.path.join(OUT, name + ".fbx"); bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=p, use_selection=True, object_types={"MESH"}, axis_forward="-Y", axis_up="Z", global_scale=1.0, apply_unit_scale=True, mesh_smooth_type="FACE", use_tspace=True, add_leaf_bones=False, bake_anim=False, colors_type="LINEAR", prioritize_active_color=True, path_mode="STRIP"); return p


def read_back(p):
    have = set(bpy.data.objects); mats = set(bpy.data.materials); bpy.ops.import_scene.fbx(filepath=p); new = [o for o in bpy.data.objects if o not in have]; m = [o for o in new if o.type == "MESH"]; assert len(m) == 1, m
    o = m[0]; o.data.calc_loop_triangles(); co = world(o) * 100; out = {"triangles": len(o.data.loop_triangles), "min_cm": [round(float(x), 1) for x in co.min(0)], "max_cm": [round(float(x), 1) for x in co.max(0)], "slots": [s.name.split(".")[0] for s in o.data.materials], "colours": len(o.data.color_attributes), "uvs": len(o.data.uv_layers)}
    for q in new: bpy.data.objects.remove(q, do_unlink=True)
    for q in set(bpy.data.materials) - mats: bpy.data.materials.remove(q)
    return out


LOG = {}


def finish(name, what, kit, angle=38.0, colour=True, burnt=False, reach=0.9, dust=1.0, views=None, extra_views=(), fig=None, foot=None, **points):
    """the scene's parts as the piece `name`: measured, written, read back, pictured; its record into <kit>.json"""
    t0 = time.time(); ob = joined(name, angle); me = ob.data; co = world(ob)
    if colour:
        J.colour(ob, rays=16, reach=reach, burnt=burnt)
        if dust != 1.0: a = me.color_attributes["Col"]; c = np.empty(len(a.data) * 4, np.float32); a.data.foreach_get("color", c); c[0::4] *= dust; a.data.foreach_set("color", c)
    lo, hi = co.min(0), co.max(0); faults, where = check(ob); low = co[co[:, 2] < lo[2] + max(0.35, (hi[2] - lo[2]) * 0.12)]; r = float(np.hypot(low[:, 0], low[:, 1]).max()); uv = np.empty(len(me.loops) * 2, np.float32); me.uv_layers.active.data.foreach_get("uv", uv)
    rec = {"fbx": name + ".fbx", "what": what, "triangles": len(me.loop_triangles), "slots": [m.name for m in me.materials], "maps": {m.name: [f"T_{m.name}_{s}.png" for s in ("D", "N", "ORM")] for m in me.materials},
           "box_cm": {"min": [round(float(lo[0]) * 100, 1), round(float(-hi[1]) * 100, 1), round(float(lo[2]) * 100, 1)], "max": [round(float(hi[0]) * 100, 1), round(float(-lo[1]) * 100, 1), round(float(hi[2]) * 100, 1)]}, "size_cm": [round(float(x) * 100, 1) for x in hi - lo], "foot_radius_cm": round((foot if foot else r) * 100, 1), "faults": faults, **points}
    assert uv.min() >= 0 and uv.max() <= 1, (uv.min(), uv.max())
    p = write(ob, name); b = read_back(p); rec["read_back"] = {"triangles": b["triangles"], "same_box": bool(np.abs(np.array(b["min_cm"]) - lo * 100).max() < 0.2 and np.abs(np.array(b["max_cm"]) - hi * 100).max() < 0.2), "slots": b["slots"], "colours": b["colours"]}
    LOG[name] = rec; f = os.path.join(ART, kit + ".json"); D = json.load(open(f, encoding="utf-8")) if os.path.exists(f) else {}; D.setdefault("pieces", {})[name] = rec; D["pieces"] = dict(sorted(D["pieces"].items())); json.dump(D, open(f, "w", encoding="utf-8", newline="\n"), indent=1)
    print(f"PIECE32 {name} tris {rec['triangles']} size {rec['size_cm']} low {rec['box_cm']['min'][2]} slots {rec['slots']} {faults} {where if faults['one_plane_cm2'] > 5 else ''} back {rec['read_back']['triangles']} {rec['read_back']['same_box']} {time.time() - t0:.1f}s", flush=True)
    if RENDER: pictures(ob, name, views, extra_views, fig)
    return ob, rec


# ================================================================================================ the pictures
def pictures(ob, name, views=None, extra=(), fig=None):
    import junkcars32 as C
    os.makedirs(RENDER, exist_ok=True); cam = C.studio((820, 580)); co = world(ob); lo, hi = co.min(0), co.max(0); c = V((lo + hi) / 2); s = float(np.linalg.norm(hi - lo)); d = max(1.0, s * 1.55 + 0.4); at = V(fig) if fig is not None else V((c.x - (hi[0] - lo[0]) * 0.36 - 0.25, hi[1] + 0.45, 0)); man = C.people(J.standing((at.x, at.y, at.z)), "fig")
    for k, (az, el) in enumerate(views or ((35, 16), (215, 24))): C.look(cam, az, el, c, d, 50); C.shot(os.path.join(RENDER, f"{name}_{k}.png"))
    for k, e in enumerate(extra): az, el, p, dist = e[:4]; [setattr(o, "hide_render", len(e) > 5 and not e[5]) for o in man]; C.look(cam, az, el, p, dist, e[4] if len(e) > 4 else 35); C.shot(os.path.join(RENDER, f"{name}_x{k}.png"))


def start(family, det=1.0, seed=None):
    """an empty scene for one piece, its atlases in the order asked"""
    K.reset(); FAMILY[:] = family; DET[0] = det; RNG.seed(seed if seed is not None else 32); random.seed(32)


# ================================================================================================ the way through
def reach(ob, door, rect, wide=1.2, z=(0.30, 2.0), cell=0.05, skip=None):
    """how much of the floor inside rect (x0, y0, x1, y1) a body `wide` across gets to from `door`: what stands between z0 and z1 is in its way"""
    me = ob.data; me.calc_loop_triangles(); co = world(ob); x0, y0, x1, y1 = rect; pad = 1.5; ox, oy = min(x0, door[0]) - pad, min(y0, door[1]) - pad; nx, ny = int((max(x1, door[0]) + pad - ox) / cell), int((max(y1, door[1]) + pad - oy) / cell); G = np.zeros((nx, ny), bool)
    for t in me.loop_triangles:
        P = co[list(t.vertices)]
        if P[:, 2].max() < z[0] or P[:, 2].min() > z[1]: continue
        L = max(np.linalg.norm(P[1] - P[0]), np.linalg.norm(P[2] - P[0]), np.linalg.norm(P[2] - P[1])); n = min(200, max(2, int(L / (cell * 0.7)) + 1)); a, b = np.meshgrid(np.arange(n + 1) / n, np.arange(n + 1) / n); k = a + b <= 1.0001; a, b = a[k][:, None], b[k][:, None]; Q = P[0] * (1 - a - b) + P[1] * a + P[2] * b; Q = Q[(Q[:, 2] > z[0]) & (Q[:, 2] < z[1])]; i, j = ((Q[:, 0] - ox) / cell).astype(int), ((Q[:, 1] - oy) / cell).astype(int); m = (i >= 0) & (j >= 0) & (i < nx) & (j < ny); G[i[m], j[m]] = True
    r = wide / 2 - cell * 0.5; q = int(math.ceil(r / cell)); W = np.zeros_like(G)
    for di in range(-q, q + 1):
        for dj in range(-q, q + 1):
            if math.hypot(di, dj) * cell <= r: W |= np.roll(np.roll(G, di, 0), dj, 1)
    free = ~W; free[:q + 1] = free[-q - 1:] = False; free[:, :q + 1] = free[:, -q - 1:] = False; s = (int((door[0] - ox) / cell), int((door[1] - oy) / cell)); S = np.zeros_like(G); S[s] = free[s]; st = [s] if free[s] else []
    while st:
        i, j = st.pop()
        for a, b in ((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)):
            if free[a, b] and not S[a, b]: S[a, b] = True; st.append((a, b))
    X, Y = (np.arange(nx) + 0.5) * cell + ox, (np.arange(ny) + 0.5) * cell + oy; m = np.zeros_like(G); m[np.ix_((X > x0) & (X < x1), (Y > y0) & (Y < y1))] = True
    # (the floor touched: where the body's own round reaches)
    T = np.zeros_like(G)
    for di in range(-q, q + 1):
        for dj in range(-q, q + 1):
            if math.hypot(di, dj) * cell <= r: T |= np.roll(np.roll(S, di, 0), dj, 1)
    return {"door_free": bool(free[s]), "body_cm": round(wide * 100), "stand_share": round(float((S & m).sum() / max(1, (free & m).sum())), 3), "floor_touched_share": round(float((T & m).sum() / m.sum()), 3), "standing_m2": round(float((S & m).sum()) * cell * cell, 1)}

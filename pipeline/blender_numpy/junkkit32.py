"""The list of 2026-12-25, PR 9: the parts the wasteland's junk vehicles are welded from (junkcars32.py imports it): kit31's shapes and
rig31's rig under this list's own materials, and on them bent sheet metal, scrap plates with weld beads and bolts, tyres with real lugs,
springs, an engine, a machine gun, seats, cans, chains, nets, tarps, ragged flags, a seated man of capsules.

- Metres in here, the front +X, the left +Y, up +Z (UE = Blender (x, -y, z)).
- Materials are named "J32_<id>" after SourceArt/list32/junkcars32_tex.json; the maps J32_<id>_D/_N/_ORM.png come from junkcars32_tex.py.
  UVs are metres over the texture's own "tile_m", each part's shifted by chance, so the grain is as fine on a bonnet as on a bolt.
- Every sheet has two faces and its edges: `shell` (a grid of points made thick), `pane` (a flat polygon, its holes cut, gridded so that it
  can be dented and shaded). Nothing is a single face.
- Vertex colours "Col", painted by `colour`: R dust (what lies on top and what the wheels throw up), G rust, B the light that reaches the
  place (0 none, 1 open). `material` mixes them as the stage's material is to: rust over the paint, dust over both, all times the light."""
import json, math, os, random, sys
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector, noise
from mathutils.bvhtree import BVHTree
from mathutils.geometry import delaunay_2d_cdt
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit31 as K
import rig31 as R31
from rig31 import V, rx, ry, rz, stick, place, move, toward, smooth01

PI = math.pi
ART = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list32"))
RED, YEL, BLU, OLI, RUST, STEEL, IRON, ALLOY, CHEQ, CORR = "paint_red", "paint_yellow", "paint_blue", "paint_olive", "rust_plate", "steel_raw", "iron_dark", "engine_alloy", "chequer", "corrugated"
RUBBER, CANVAS, VINYL, CLOTH, SKULL, HAZ, LENS = "rubber", "canvas", "vinyl", "cloth_red", "flag_skull", "hazard", "lens"
B_PANEL, B_IRON, B_RUBBER = "burnt_panel", "burnt_iron", "burnt_rubber"
SOFT = {CANVAS, CLOTH, SKULL, VINYL}
DUST_RGB, RUST_RGB = (0.42, 0.29, 0.17), (0.20, 0.075, 0.028)          # (linear)
RNG = random.Random(32)

K.ART = ART
K.TEX = {t["id"]: t for t in json.load(open(os.path.join(ART, "junkcars32_tex.json"), encoding="utf-8"))["textures"]}
K.TEX[HAZ] = {"tile_m": 1.2}; K.TEX[LENS] = {"tile_m": 0.3}
if not K.ARGS or K.ARGS[0].startswith("--"): K.OUT = os.path.join(ART, "kits", "cars")
if "--maps" not in K.ARGS: K.MAPS = os.path.join(ART, "tex", "cars", "maps")
FLAT = {"paint_red": (.35, .06, .04), "paint_yellow": (.5, .32, .06), "paint_blue": (.1, .32, .36), "paint_olive": (.14, .15, .07), "rust_plate": (.18, .07, .03), "steel_raw": (.3, .3, .3), "iron_dark": (.03, .03, .03),
        "engine_alloy": (.25, .24, .22), "chequer": (.1, .08, .07), "corrugated": (.2, .17, .15), "rubber": (.02, .02, .02), "canvas": (.25, .19, .11), "vinyl": (.09, .04, .025), "cloth_red": (.25, .03, .02), "flag_skull": (.02, .02, .02),
        "hazard": (.4, .3, .05), "lens": (.6, .58, .5), "burnt_panel": (.08, .06, .05), "burnt_iron": (.02, .02, .02), "burnt_rubber": (.015, .015, .015)}


def material(mid):
    """the slot J32_<mid>: its maps, and the vertex colours mixed over them"""
    name = "J32_" + mid; m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; b = nt.nodes["Principled BSDF"]; L = nt.links.new

    def img(suffix, colour):
        p = os.path.join(K.MAPS, f"J32_{mid}_{suffix}.png")
        if not os.path.exists(p): return None
        n = nt.nodes.new("ShaderNodeTexImage"); n.image = bpy.data.images.load(p, check_existing=True); n.image.colorspace_settings.name = "sRGB" if colour else "Non-Color"; return n

    def mix(kind, f, a, c):
        n = nt.nodes.new("ShaderNodeMix"); n.data_type = "RGBA"; n.blend_type = kind
        for sock, val in ((n.inputs[0], f), (n.inputs[6], a), (n.inputs[7], c)):
            if isinstance(val, bpy.types.NodeSocket): L(val, sock)
            else: sock.default_value = val
        return n.outputs[2]

    def mul(a, k):
        n = nt.nodes.new("ShaderNodeMath"); n.operation = "MULTIPLY"; L(a, n.inputs[0]); n.inputs[1].default_value = k; return n.outputs[0]
    d = img("D", True); base = d.outputs["Color"] if d else (*FLAT.get(mid, (.3, .3, .3)), 1)
    at = nt.nodes.new("ShaderNodeVertexColor"); at.layer_name = "Col"; sp = nt.nodes.new("ShaderNodeSeparateColor"); L(at.outputs["Color"], sp.inputs["Color"])
    if mid not in SOFT and mid not in (RUBBER, LENS) and not mid.startswith("burnt"): base = mix("MIX", mul(sp.outputs["Green"], 0.75), base, (*RUST_RGB, 1))
    base = mix("MIX", mul(sp.outputs["Red"], 0.38), base, (*DUST_RGB, 1)); base = mix("MULTIPLY", 1.0, base, mix("MIX", sp.outputs["Blue"], (0.22, 0.22, 0.24, 1), (1, 1, 1, 1))); L(base, b.inputs["Base Color"])
    n = img("N", False)
    if n: nm = nt.nodes.new("ShaderNodeNormalMap"); L(n.outputs["Color"], nm.inputs["Color"]); L(nm.outputs["Normal"], b.inputs["Normal"])
    o = img("ORM", False)
    if o:
        s2 = nt.nodes.new("ShaderNodeSeparateColor"); L(o.outputs["Color"], s2.inputs["Color"]); L(s2.outputs["Green"], b.inputs["Roughness"]); L(s2.outputs["Blue"], b.inputs["Metallic"])
    else: b.inputs["Roughness"].default_value = 0.15 if mid == LENS else 0.8
    return m


K.material = material
DET = [1.0]          # how finely a vehicle's parts are cut: 1 a small one's, 0.5 the lorry's (more parts, seen from farther off)
_lathe, _box = K.lathe, K.box


def box(size, at=(0, 0, 0), mat=IRON, bevel=0, **k):
    """kit31's box, its broken edges left off where the part is too small for them to be seen"""
    s = sorted(size); return _box(size, at, mat, bevel=0 if s[1] < 0.10 * (1.6 - DET[0]) + 0.02 * (DET[0] < 1) or (DET[0] < 0.7 and s[1] < 0.3) else bevel, **k)


K.box = box


def lathe(profile, at=(0, 0, 0), mat=IRON, seg=24, smooth=True, **k):
    """kit31's turned shape with no more sides than its size needs"""
    R = max(r for r, _ in profile); return _lathe(profile, at, mat, max(5, min(seg, int((7.5 + 55 * R) * (0.25 + 0.75 * DET[0])))) if R > 0.012 else min(seg, 6 if DET[0] > 0.8 else 4), smooth, **k)


K.lathe = lathe


# ================================================================================================ sheets
def fbm(p, s, seed=0.0): return noise.noise(V(p) / s + V((seed, seed * 1.7, -seed))) + 0.5 * noise.noise(V(p) / s * 2.1 + V((-seed, 3.1, seed)))


def outward(ob):
    """a thin sheet whose faces came out looking in turned round (the recalculation guesses by the farthest face, which a dent can fool)"""
    me = ob.data; me.calc_loop_triangles(); co = np.array([v.co[:] for v in me.vertices]); co -= co.mean(0); t = np.array([q.vertices[:] for q in me.loop_triangles])
    if np.einsum("ij,ij->i", co[t[:, 0]], np.cross(co[t[:, 1]], co[t[:, 2]])).sum() < 0: me.flip_normals()
    return ob


def shell(grid, t, mat, dent=0.0, closed=False, out=0.0, name="shell"):
    """a grid of points [i][j] made t m thick (half to each side, moved `out` along its normals); closed: i goes round"""
    P = np.array([[tuple(p) for p in row] for row in grid], float); nu, nv = P.shape[:2]; d = lambda ax, wrap: (np.roll(P, -1, ax) - np.roll(P, 1, ax)) if wrap else np.gradient(P, axis=ax)
    N = np.cross(d(0, closed), d(1, False)); N /= np.maximum(np.linalg.norm(N, axis=2, keepdims=True), 1e-9); sd = RNG.random() * 50
    if dent: P = P + N * np.array([[dent * fbm(p, 0.45, sd) for p in row] for row in P])[..., None]
    A, B = P + N * (t / 2 + out), P - N * (t / 2 - out); bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); tl = K.tile_m(mat)
    va = [[bm.verts.new(p) for p in r] for r in A]; vb = [[bm.verts.new(p) for p in r] for r in B]
    su = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(np.concatenate([P, P[:1]]) if closed else P, axis=0), axis=2).mean(1))]) / tl; sv = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=1), axis=2).mean(0))]) / tl

    def face(vs, uv):
        if len(set(vs)) < 3: return
        try: f = bm.faces.new(vs)
        except ValueError: return
        for lp, q in zip(f.loops, uv): lp[uvl].uv = q
    n = nu if closed else nu - 1
    for i in range(n):
        k = (i + 1) % nu
        for j in range(nv - 1):
            uv = [(su[i], sv[j]), (su[i + 1], sv[j]), (su[i + 1], sv[j + 1]), (su[i], sv[j + 1])]
            face([va[i][j], va[k][j], va[k][j + 1], va[i][j + 1]], uv); face([vb[i][j + 1], vb[k][j + 1], vb[k][j], vb[i][j]], uv[::-1])
        for j in (0, nv - 1): face([va[i][j], vb[i][j], vb[k][j], va[k][j]], [(su[i], 0), (su[i], t / tl), (su[i + 1], t / tl), (su[i + 1], 0)])
    if not closed:
        for i in (0, nu - 1):
            for j in range(nv - 1): face([va[i][j], va[i][j + 1], vb[i][j + 1], vb[i][j]], [(sv[j], 0), (sv[j + 1], 0), (sv[j + 1], t / tl), (sv[j], t / tl)])
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6); return outward(K.link(bm, name, mat, True))


def quad(a, b, c, d, t, mat, crown=0.0, dent=0.004, step=0.2):
    """a sheet over four corners (a to b, d to c), bulged by `crown` in its middle"""
    step = step * (2.0 - DET[0]); a, b, c, d = map(V, (a, b, c, d)); nu = max(2, int(max((b - a).length, (c - d).length) / step) + 2); nv = max(2, int(max((d - a).length, (c - b).length) / step) + 2)
    n = (b - a).cross(d - a).normalized(); G = []
    for i in range(nu):
        u = i / (nu - 1); G.append([(a.lerp(b, u)).lerp(d.lerp(c, u), j / (nv - 1)) + n * crown * (1 - (2 * u - 1) ** 2) * (1 - (2 * j / (nv - 1) - 1) ** 2) for j in range(nv)])
    return shell(G, t, mat, dent)


def split(P, step, closed=True):
    """a line's points with others between them, none farther than `step` apart"""
    out = []
    for i, p in enumerate(P):
        if i + 1 == len(P) and not closed: out.append(p); break
        q = P[(i + 1) % len(P)]; n = max(1, math.ceil((q - p).length / step)); out += [p.lerp(q, k / n) for k in range(n)]
    return out


def inside(p, poly):
    c = False; x, y = p; j = len(poly) - 1
    for i in range(len(poly)):
        (xi, yi), (xj, yj) = poly[i], poly[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi: c = not c
        j = i
    return c


def pane(pts, t, mat, holes=(), dent=0.004, step=0.2, bow=None, turn=None):
    """a flat polygon of 3D corners as a sheet t thick, its holes (polygons in the same plane) cut; bow(a, b): moved along its normal"""
    step = step * (2.0 - DET[0]); P = [V(p) for p in pts]; n = V((0, 0, 0)); o = P[0].copy()
    for i, p in enumerate(P): n += (p - o).cross(P[(i + 1) % len(P)] - o)
    n.normalize(); ax = max(((P[(i + 1) % len(P)] - p) for i, p in enumerate(P)), key=lambda e: e.length).normalized(); ay = n.cross(ax); to2 = lambda p: Vector(((V(p) - o).dot(ax), (V(p) - o).dot(ay)))
    O = split([to2(p) for p in P], step); H = [split([to2(p) for p in h], step) for h in holes]; vs, es = [], []
    for ring in [O] + H:
        b0 = len(vs); vs += ring; es += [(b0 + k, b0 + (k + 1) % len(ring)) for k in range(len(ring))]
    lo = [min(v[k] for v in O) for k in (0, 1)]; hi = [max(v[k] for v in O) for k in (0, 1)]; edge = np.array([tuple(v) for v in vs]); sd = RNG.random() * 50
    for i in range(int((hi[0] - lo[0]) / step) + 1):
        for j in range(int((hi[1] - lo[1]) / (step * 0.87)) + 1):
            q = Vector((lo[0] + step * (i + 0.5 * (j % 2) + 0.25), lo[1] + step * 0.87 * (j + 0.4)))
            if inside(q, O) and not any(inside(q, h) for h in H) and np.min(np.hypot(edge[:, 0] - q.x, edge[:, 1] - q.y)) > step * 0.45: vs.append(q)
    co, _, fa, *_ = delaunay_2d_cdt(vs, es, [], 0, 1e-6); fa = [f for f in fa if inside(sum((co[k] for k in f), Vector((0, 0))) / len(f), O) and not any(inside(sum((co[k] for k in f), Vector((0, 0))) / len(f), h) for h in H)]
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); tl = K.tile_m(mat); used = sorted({k for f in fa for k in f}); a, b = {}, {}; cs, sn = (math.cos(turn), math.sin(turn)) if turn else (1, 0); uvo = {}
    for k in used:
        q = co[k]; w = o + ax * q.x + ay * q.y; z = (dent * fbm(w, 0.45, sd) if dent else 0) + (bow(q.x, q.y) if bow else 0); a[k] = bm.verts.new(w + n * (z + t / 2)); b[k] = bm.verts.new(w + n * (z - t / 2)); uvo[k] = ((q.x * cs - q.y * sn) / tl, (q.x * sn + q.y * cs) / tl)
    cnt = {}
    for f in fa:
        for vmap, order in ((a, f), (b, f[::-1])):
            fc = bm.faces.new([vmap[k] for k in order])
            for lp, k in zip(fc.loops, order): lp[uvl].uv = uvo[k]
        for i in range(len(f)): e = (f[i], f[(i + 1) % len(f)]); cnt[e] = cnt.get(e, 0) + 1
    for (i, j) in cnt:
        if (j, i) not in cnt:
            fc = bm.faces.new([a[j], a[i], b[i], b[j]])
            for lp, q in zip(fc.loops, (uvo[j], uvo[i], (uvo[i][0], uvo[i][1] + t / tl), (uvo[j][0], uvo[j][1] + t / tl))): lp[uvl].uv = q
    return outward(K.link(bm, "pane", mat, True))


def arc(cx, cz, r, a0, a1, n=12): return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * k / n)), cz + r * math.sin(math.radians(a0 + (a1 - a0) * k / n))) for k in range(n + 1)]
def side(P, y, t, mat, **k): return pane([(a, y, b) for a, b in P], t, mat, holes=[[(a, y, b) for a, b in h] for h in k.pop("holes", ())], **k)
def flat(P, z, t, mat, **k): return pane([(a, b, z) for a, b in P], t, mat, holes=[[(a, b, z) for a, b in h] for h in k.pop("holes", ())], **k)
def front(P, x, t, mat, **k): return pane([(x, a, b) for a, b in P], t, mat, holes=[[(x, a, b) for a, b in h] for h in k.pop("holes", ())], **k)


def bead(points, r=0.006, closed=False, mat=STEEL, step=0.075):
    """a weld: a lumpy four-sided bead along a line"""
    P = split([V(p) for p in points], step if DET[0] > 0.8 else 0.3, closed); P = P + [P[0]] if closed else P
    if len(P) < 2: return []
    o = K.tube([p + V((RNG.uniform(-1, 1), RNG.uniform(-1, 1), RNG.uniform(-1, 1))) * r * 0.25 for p in P], r, mat, 4 if DET[0] > 0.8 else 3); return o


def bolts(points, r, mat=IRON):
    """bolt heads: [(place, way out), ...], one mesh of six-sided heads"""
    bm = bmesh.new(); s = 6 if DET[0] > 0.8 else 5 if DET[0] > 0.6 else 4; q = 2 * PI / s
    for p, n in points:
        M = Matrix.Translation(p) @ toward(n); lo = [bm.verts.new(M @ V((r * math.cos(k * q), r * math.sin(k * q), -r * 0.3))) for k in range(s)]; hi = [bm.verts.new(M @ V((r * 0.86 * math.cos(k * q), r * 0.86 * math.sin(k * q), r * 0.62))) for k in range(s)]
        for k in range(s): bm.faces.new([lo[k], lo[(k + 1) % s], hi[(k + 1) % s], hi[k]])
        bm.faces.new(hi)
    return K.uv_box(K.link(bm, "bolts", mat, False), mat)


def patch(pts, t, mat, n=None, bolt=0.0, weld=True, inset=0.045, **k):
    """a scrap plate: its sheet, a weld round it, or bolts along its edge"""
    P = [V(p) for p in pts]; o = [pane(P, t, mat, **k)]; c = sum(P, V((0, 0, 0))) / len(P); q = V((0, 0, 0))
    for i, p in enumerate(P): q += (p - P[0]).cross(P[(i + 1) % len(P)] - P[0])
    q = V(n).normalized() if n is not None else q.normalized()
    if weld: o.append(bead([p - q * t * 0.3 for p in P], max(0.005, t * 0.7), True))
    if bolt:
        R = split(P, bolt * (2.3 - 1.3 * DET[0]) * (1.6 if DET[0] < 0.5 else 1.0)); o.append(bolts([(p + (c - p).normalized() * inset + q * t * 0.5, q) for p in R], 0.011 + 0.006 * (1 - DET[0])))
    return o


def bend(points, n=4):
    P = [V(p) for p in points]; P = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]; out = []
    for a, b, c, d in zip(P, P[1:], P[2:], P[3:]):
        for k in range(n): t = k / n; out.append(0.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return out + [P[-2]]


def sides(r, seg): k = -1 if DET[0] > 1.2 else 0 if DET[0] > 0.8 else 1; return min(seg, 4 - k if r < 0.006 else 5 - k if r < 0.012 else 6 - k if r < 0.019 else 7 - k if r < 0.026 else 9 - 2 * k)
def tube(points, r=0.022, mat=IRON, seg=8): return K.tube(points, r, mat, sides(r, seg))
def pipe(points, r, mat=IRON, seg=8, n=3): return K.tube(bend(points, n if DET[0] > 0.8 else 2), r, mat, sides(r, seg))
def bar(a, b, w, h, mat=IRON, bevel=0.004):
    """a square bar from a to b, w across and h high"""
    a, b = V(a), V(b); d = b - a; x = d.normalized(); up = V((0, 0, 1)) if abs(x.z) < 0.95 else V((1, 0, 0)); y = up.cross(x).normalized(); z = x.cross(y); M = Matrix((x, y, z)).transposed().to_4x4(); M.translation = (a + b) / 2
    return place(K.box((d.length, w, h), (0, 0, 0), mat, bevel=bevel, foot=False), M)


def drum(a, b, r, mat=IRON, seg=16, lip=0.0):
    """a plain turned bar from a to b, its ends a little broken"""
    L = (V(b) - V(a)).length; e = min(r * 0.18, L * 0.2)
    if r < 0.03: return stick(a, b, [(0, 0), (r, 0), (r, L), (0, L)], mat, seg)
    return stick(a, b, [(0, 0), (r - e, 0), (r, e), (r, L - e), (r - e, L), (0, L)], mat, seg)


def spike(at, way, r, L, mat=STEEL, seg=7):
    w = V(way).normalized(); a = V(at); return [stick(a - w * 0.015, a + w * L, [(r, 0), (r * 0.96, 0.03), (r * 0.5, "0.62"), (0, "1.0")], mat, seg if DET[0] > 0.8 else 5)] + ([] if DET[0] < 0.5 else [stick(a - w * 0.01, a + w * 0.03, [(r * 1.35, 0), (r * 1.25, 0.016), (r * 0.9, 0.024)][0 if DET[0] > 0.8 else 1:], RUST, seg if DET[0] > 0.8 else 5)])


def coil(a, b, r, wire, turns, mat=IRON, seg=5, per=9):
    (seg, per) = (seg, per) if DET[0] > 0.6 else (4, 7); a, b = V(a), V(b); M = Matrix.Translation(a) @ toward(b - a); L = (b - a).length; n = int(turns * per)
    pts = [M @ V((r * math.cos(2 * PI * k / per), r * math.sin(2 * PI * k / per), wire + (L - 2 * wire) * k / n)) for k in range(n + 1)]; return K.tube(pts, wire, mat, seg)


# ================================================================================================ wheels
def tyre(R, w, rim, lugs=20, lug=0.022, cover=0.55, skew=0.5, seg=36):
    """a tyre about +Y at the origin: its carcass and its lugs, whose corners stand at R"""
    c = R - lug; h = w / 2; prof = [(rim, -h * 0.80), (rim + 0.012, -h * 0.94), (rim + (c - rim) * 0.35, -h * 1.0), (rim + (c - rim) * 0.72, -h * 0.98), (c - lug * 0.7, -h * 0.86), (c, -h * 0.60)]
    if DET[0] < 0.9: prof = prof[:1] + prof[2:]; seg = min(seg, 30 if DET[0] > 0.6 else 20); lugs = lugs if DET[0] > 0.6 else int(lugs * 0.66)
    prof = prof + [(r, -z) for r, z in reversed(prof)] + ([(rim - 0.004, h * 0.5), (rim - 0.004, -h * 0.5)] if DET[0] > 0.6 else []) + [(rim, -h * 0.80)]; T = toward((0, 1, 0)); o = [place(_lathe(prof, (0, 0, 0), RUBBER, seg), T)]
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); tl = K.tile_m(RUBBER); da = 2 * PI / lugs; half = da * cover / 2
    for s in (1, -1):
        for k in range(lugs):
            a0 = da * (k + (0.5 if s < 0 else 0)); st = [(h * 0.03, R, 0.0), (h * 0.55, R, 0.55), (h * 0.80, R - lug * 0.45, 0.85), (h * 0.97, c - lug * 1.5, 1.0)]; st = st if DET[0] > 0.9 else [st[0], (h * 0.62, R - lug * 0.05, 0.62), st[3]]; top, low = [], []; e_ = len(st) - 1
            for z, r, f in st:
                a = a0 + skew * da * f; top.append([bm.verts.new((r * math.cos(a + e * half), r * math.sin(a + e * half), s * z)) for e in (-1, 1)]); q = min(r, c) - 0.012; low.append([bm.verts.new((q * math.cos(a + e * half * 1.12), q * math.sin(a + e * half * 1.12), s * z * 0.97)) for e in (-1, 1)])
            fs = []
            for i in range(e_): fs += [[top[i][0], top[i][1], top[i + 1][1], top[i + 1][0]], [low[i][0], top[i][0], top[i + 1][0], low[i + 1][0]], [top[i][1], low[i][1], low[i + 1][1], top[i + 1][1]]]          # (its foot lies in the carcass: no face there)
            fs += [[low[0][0], low[0][1], top[0][1], top[0][0]], [top[e_][0], top[e_][1], low[e_][1], low[e_][0]]][:2 if DET[0] > 0.6 else 1]
            for f in fs:
                fc = bm.faces.new(f)
                for lp in fc.loops: v = lp.vert.co; lp[uvl].uv = ((a0 + (math.atan2(v.y, v.x) - a0 + PI) % (2 * PI) - PI) * R / tl, (abs(v.z) - math.hypot(v.x, v.y)) / tl)
    o.append(place(K.link(bm, "lugs", RUBBER, False), T)); return o


def rimmed(*a, **k):
    """rounder than the rest of a coarse vehicle: its circles are what the eye follows"""
    keep = DET[0]; DET[0] = max(keep, 0.45); o = _rimmed(*a, **k); DET[0] = keep; return o


def _rimmed(R, w, rim, out, mat=STEEL, style="holes", nuts=5, hub=0.05, disc=0.3, seg=26):
    """a wheel's metal about +Y: its barrel, its dish (out: +1 or -1, the side it shows), hub and nuts, the brake's drum behind"""
    h = w / 2 * 0.86; T = toward((0, out, 0)); f = h * disc; o = []; r = rim
    o.append(K.lathe([(r * 0.90, -h), (r * 1.06, -h), (r * 1.06, -h * 0.9), (r * 0.985, -h * 0.82), (r * 0.985, h * 0.82), (r * 1.06, h * 0.9), (r * 1.06, h), (r * 0.90, h), (r * 0.88, h * 0.8), (r * 0.88, -h * 0.8), (r * 0.90, -h)], (0, 0, 0), mat, seg))
    o.append(K.lathe([(0, -h * 0.9), (r * 0.80, -h * 0.9), (r * 0.80, f - 0.045), (r * 0.72, f - 0.03), (0, f - 0.03)], (0, 0, 0), IRON, 20))
    dish = lambda q: f + 0.02 * math.sin(min(1, q / (r * 0.8)) * PI) * (1 if disc < 0.6 else 0.6)
    if style in ("holes", "beadlock", "slots"):
        fine = DET[0] > 0.6; n = {"holes": 8 if fine else 6, "beadlock": 6, "slots": 5}[style]; circ = lambda cx, cy, q, m: [(cx + q * math.cos(2 * PI * k / m), cy + q * math.sin(2 * PI * k / m), 0) for k in range(m)]; H = []
        for k in range(n):
            a = 2 * PI * (k + 0.5) / n
            if style == "holes": H.append(circ(r * 0.66 * math.cos(a), r * 0.66 * math.sin(a), r * 0.105, 8 if fine else 6))
            else:
                g = 0.62 * PI / n; H.append([(q * math.cos(a + e), q * math.sin(a + e), 0) for q, e in ((r * 0.50, -g * 0.8), (r * 0.74, -g), (r * 0.76, 0), (r * 0.74, g), (r * 0.50, g * 0.8), (r * 0.47, 0))])
        d = pane(circ(0, 0, r * 0.895, 26 if fine else 16), 0.007, mat, holes=H, dent=0, step=r * (0.36 if fine else 0.45))
        for v in d.data.vertices: v.co.z += dish(math.hypot(v.co.x, v.co.y))
        o.append(d)
    if style == "wire":
        for k in range(28):
            a = 2 * PI * k / 28; s = 1 if k % 2 else -1; b = a + (0.32 if k % 4 < 2 else -0.32); o.append(tube([(hub * 1.0 * math.cos(a), hub * 1.0 * math.sin(a), s * h * 0.75), (r * 0.93 * math.cos(b), r * 0.93 * math.sin(b), s * 0.012)], 0.0028, STEEL, 4))
        bpy.data.objects.remove(o.pop(1), do_unlink=True); o.append(K.lathe([(0, -h * 1.05), (hub, -h * 1.05), (hub, -h * 0.72), (hub * 0.6, -h * 0.6), (hub * 0.6, h * 0.6), (hub, h * 0.72), (hub, h * 1.05), (0, h * 1.05)], (0, 0, 0), IRON, 14))
    else:
        o.append(K.lathe([(hub * 1.5, f - 0.01), (hub * 1.5, f + 0.022), (hub * 1.05, f + 0.03), (hub, f + 0.075), (hub * 0.7, f + 0.088), (0, f + 0.09)], (0, 0, 0), IRON, 14))
        o.append(bolts([(V((hub * 2.05 * math.cos(2 * PI * k / nuts), hub * 2.05 * math.sin(2 * PI * k / nuts), dish(hub * 2) + 0.004)), (0, 0, 1)) for k in range(nuts)], 0.013))
    if style == "beadlock": o.append(bolts([(V((r * 0.985 * math.cos(2 * PI * k / 16), r * 0.985 * math.sin(2 * PI * k / 16), h + 0.001)), (0, 0, 1)) for k in range(16)], 0.010, STEEL))
    return [place(p, T) for p in o]


# ================================================================================================ machines
def belt(circles, x, w, mat=RUBBER, t=0.006):
    """a belt round pulleys [(y, z, r), ...] at x"""
    P = [(y + r * math.cos(a), z + r * math.sin(a)) for y, z, r in circles for a in [2 * PI * k / 14 for k in range(14)]]; P = sorted(set(P)); cr = lambda o, a, b: (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0]); lo, up = [], []
    for p in P:
        while len(lo) > 1 and cr(lo[-2], lo[-1], p) <= 0: lo.pop()
        lo.append(p)
    for p in reversed(P):
        while len(up) > 1 and cr(up[-2], up[-1], p) <= 0: up.pop()
        up.append(p)
    H = lo[:-1] + up[:-1]; return shell([[(x - w / 2, y, z), (x + w / 2, y, z)] for y, z in H], t, mat, closed=True)


def engine(M, top="stacks", collect=None, s=1.0, sides=(1, -1), fan=True, low=False):
    """a V-eight, its crank along +X through the origin of M, the pulleys to +X; top: stacks | blower | filters; returns the parts"""
    o = [K.box((0.52, 0.26, 0.24), (0, 0, -0.10), ALLOY, bevel=0.02), K.box((0.46, 0.20, 0.13), (-0.02, 0, -0.22), IRON, bevel=0.03), K.box((0.07, 0.30, 0.24), (0.27, 0, -0.10), ALLOY, bevel=0.02)]
    for k in range(4): o.append(bolts([(V((-0.18 + 0.12 * k, m * 0.131, -0.05)), (0, m, 0)) for m in (1, -1)], 0.011))
    for m in (1, -1):
        B = Matrix.Rotation(-m * math.radians(44), 4, "X"); hd = [K.box((0.50, 0.17, 0.17), (0, 0, 0.10), ALLOY, bevel=0.012), K.box((0.48, 0.19, 0.05), (0, 0, 0.27), ALLOY, bevel=0.01), K.box((0.47, 0.135, 0.075), (0, 0, 0.32), RED if m > 0 else STEEL, bevel=0.03)]
        for k in range(5): hd.append(K.box((0.40, 0.010, 0.012), (0, -0.044 + 0.022 * k, 0.392), STEEL))
        for k in range(4): hd.append(K.box((0.012, 0.19, 0.14), (-0.18 + 0.12 * k + 0.06, 0, 0.12), ALLOY))
        hd.append(bolts([(V((x, y, 0.32)), (0, 0, 1)) for x in (-0.2, 0, 0.2) for y in (-0.082, 0.082)], 0.009)); o += [place(p, B) for p in hd]
        port = lambda x: B @ V((x, m * 0.09, 0.235))
        if m in sides:
            for k in range(4):
                a = port(-0.18 + 0.12 * k); o.append(place(K.box((0.07, 0.07, 0.014), (0, 0, 0), IRON, foot=False), Matrix.Translation(a) @ toward((0, m, 0.1))))
                if collect: c = V(collect[0 if m > 0 else 1]); e = c + V((0.045 * (k % 2) - 0.02, 0.0, 0.045 * (k // 2) - 0.02)); o.append(pipe([a, a + V((0, m * 0.09, -0.015)), a.lerp(c, 0.5) + V((0.0, m * 0.075, -0.05)), c + (a - c).normalized() * 0.05 + V((0, m * 0.03, 0)), e], 0.021, RUST, 7, 4))
        o.append(pipe([B @ V((0.2, 0, 0.39)), V((0.27, m * 0.22, 0.28 if low else 0.42)), V((0.30, m * 0.10, 0.30)), V((0.29, 0.05 * m, 0.12))], 0.013, RUBBER, 6))
        for k in range(4): o.append(pipe([B @ V((-0.18 + 0.12 * k, -m * 0.07, 0.31)), V((-0.2 + 0.09 * k, m * 0.10, 0.31 if low else 0.44)), V((-0.24, m * 0.03, 0.30 if low else 0.40))], 0.005, RUBBER, 4, 3))
    o += [K.box((0.44, 0.20, 0.10), (0, 0, 0.20), ALLOY, bevel=0.025), drum((-0.25, 0, 0.25), (-0.25, 0, 0.42), 0.045, IRON, 10)]
    if top == "stacks":
        for x in (-0.165, -0.055, 0.055, 0.165):
            for m in (1, -1): a = V((x, m * 0.055, 0.29)); o.append(stick(a, a + V((0, m * 0.055, 0.20)), [(0.034, 0), (0.030, 0.03), (0.028, "0.7"), (0.034, "0.86"), (0.049, "1.0"), (0.044, "1.0"), (0.026, "0.75"), (0, "0.72")], STEEL, 12))
        pul = (0.0, 0.29, 0.05)
    elif top == "blower":
        o += [K.box((0.40, 0.21, 0.17), (0, 0, 0.30), ALLOY, bevel=0.035), K.box((0.30, 0.17, 0.05), (0, 0, 0.47), STEEL, bevel=0.01)]
        for k in range(8): o.append(K.box((0.012, 0.225, 0.175), (-0.165 + 0.047 * k, 0, 0.297), ALLOY, bevel=0.003))
        G = [[(x, y * wd, z0 + zz) for y, zz in ((-1, 0), (-1, h), (-0.6, h + 0.02), (0.6, h + 0.02), (1, h), (1, 0))] for x, wd, z0, h in ((-0.17, 0.06, 0.52, 0.03), (-0.06, 0.10, 0.52, 0.08), (0.08, 0.13, 0.525, 0.115), (0.19, 0.145, 0.53, 0.125))]; o.append(shell(G, 0.008, RED))
        o.append(K.box((0.30, 0.20, 0.012), (0.02, 0, 0.515), STEEL)); o += [bar((0.185, y, 0.535), (0.185, y, 0.655), 0.006, 0.006, IRON, 0) for y in (-0.08, 0, 0.08)]
        pul = (0.0, 0.385, 0.075); o.append(drum((0.19, 0, 0.385), (0.36, 0, 0.385), 0.04, ALLOY, 12))
    else:
        for x in (-0.12, 0.12): o += [drum((x, 0, 0.29), (x, 0, 0.36), 0.045, IRON, 12), K.lathe([(0, 0.355), (0.115, 0.355), (0.125, 0.365), (0.112, 0.37), (0.112, 0.425), (0.125, 0.43), (0.12, 0.445), (0.05, 0.455), (0, 0.455)], (x, 0, 0), STEEL, 18), bolts([(V((x, 0, 0.455)), (0, 0, 1))], 0.014)]
        pul = (0.0, 0.29, 0.05)
    P = [(0.0, -0.04, 0.085), pul, (0.19, 0.09, 0.045)]
    for y, z, r in P: o.append(stick((0.30, y, z), (0.36, y, z), [(0, 0), (r * 1.08, 0), (r * 1.08, 0.008), (r * 0.94, 0.014), (r * 0.94, 0.040), (r * 1.08, 0.046), (r * 1.08, 0.054), (r * 0.5, 0.054), (r * 0.45, 0.044), (0, 0.044)], STEEL, 16))
    o += [belt(P, 0.327, 0.026), drum((0.12, 0.19, 0.09), (0.31, 0.19, 0.09), 0.06, ALLOY, 12)]
    if fan:
        o.append(drum((0.35, 0, 0.12), (0.42, 0, 0.12), 0.04, IRON, 10))
        for k in range(6): o.append(place(K.box((0.006, 0.075, 0.17), (0, 0, 0.03), STEEL, rot=(0, 0, 0.5)), Matrix.Translation((0.40, 0, 0.12)) @ Matrix.Rotation(k * PI / 3, 4, "X")))
    S = M @ Matrix.Scale(s, 4); return [place(p, S) for p in o]


def radiator(M, w, h, t=0.07):
    o = [K.box((t, w, 0.05), (0, 0, h - 0.05), IRON, bevel=0.012), K.box((t, w, 0.05), (0, 0, 0), IRON, bevel=0.012), K.box((t * 0.6, w - 0.02, h - 0.08), (0, 0, 0.04), IRON)] + [K.box((t, 0.02, h), (0, m * (w / 2 - 0.01), 0), STEEL) for m in (1, -1)]
    n = max(6, int(h / 0.035)); o += [K.box((t * 0.8, w - 0.05, 0.005), (0, 0, 0.06 + (h - 0.12) * k / (n - 1)), ALLOY) for k in range(n)]; o.append(drum((0, 0, h), (0, 0, h + 0.03), 0.028, STEEL, 10)); return [place(p, M) for p in o]


def gun(L=1.35, s=1.0, twin=False):
    """a scrap-built machine gun about its trunnion at the origin, firing +X: (parts, muzzle)"""
    o = []; z = 0.05
    for y in ((0.075, -0.075) if twin else (0.0,)):
        A = lambda x: (x, y, z)
        o += [K.box((0.44, 0.085, 0.13), (-0.12, y, z - 0.07), IRON, bevel=0.008), K.box((0.30, 0.070, 0.022), (-0.10, y, z + 0.06), STEEL, bevel=0.005), K.box((0.05, 0.10, 0.10), (-0.33, y, z - 0.055), IRON, bevel=0.01),
              stick(A(0.09), A(0.58), [(0.0, 0), (0.040, 0), (0.040, 0.03), (0.032, 0.04)] + [q for k in range(5) for q in ((0.032, 0.05 + 0.084 * k), (0.038, 0.058 + 0.084 * k), (0.038, 0.100 + 0.084 * k), (0.032, 0.108 + 0.084 * k))] + [(0.040, 0.47), (0.030, 0.49), (0, 0.49)], IRON, 12),
              stick(A(0.55), A(L), [(0.019, 0), (0.017, "0.78"), (0.030, "0.79"), (0.032, "0.86"), (0.024, "0.87"), (0.024, "0.90"), (0.032, "0.91"), (0.032, "1.0"), (0.012, "1.0"), (0.011, "0.93"), (0, "0.93")], IRON, 12)]
        o.append(K.box((0.012, 0.012, 0.05), (L * 0.80, y, z + 0.015), IRON))
        for k in range(3): o.append(K.box((0.030, 0.092, 0.006), (-0.20 + 0.06 * k, y, z + 0.02), IRON))
    b = 0.16 if twin else 0.09
    o += [K.box((0.20, 0.13, 0.20), (-0.08, b + 0.06, z - 0.20), OLI, bevel=0.012), K.box((0.21, 0.14, 0.015), (-0.08, b + 0.06, z - 0.01), OLI, bevel=0.004)]
    for k in range(7): q = k / 6; a = V((-0.08, b + 0.06 - (b + 0.02) * q, z + 0.005 + 0.055 * math.sin(PI * min(1, q * 1.2)))); o.append(stick(a - V((0.045, 0, 0)), a + V((0.06, 0, 0)), [(0.0, 0), (0.010, 0), (0.010, 0.062), (0.0065, 0.078), (0.004, 0.10), (0, 0.105)], STEEL, 6))
    for m in (1, -1): o += [drum((-0.42, m * 0.09, z - 0.075), (-0.42, m * 0.09, z + 0.075), 0.017, RUBBER, 8), bar((-0.42, m * 0.09, z), (-0.34, m * 0.03, z), 0.018, 0.03)]
    o += [tube([(-0.42, 0.09, z + 0.08), (-0.42, -0.09, z + 0.08)], 0.008), tube([(-0.42, 0.09, z - 0.08), (-0.42, -0.09, z - 0.08)], 0.008), drum((0, -0.13, 0), (0, 0.13, 0), 0.022, STEEL, 10)]
    ring = [V((0.02, 0.055 * math.cos(2 * PI * k / 16), z + 0.18 + 0.055 * math.sin(2 * PI * k / 16))) for k in range(17)]; o += [tube(ring, 0.004, IRON, 5), tube([(0.02, -0.055, z + 0.18), (0.02, 0.055, z + 0.18)], 0.0025, IRON, 4), tube([(0.02, 0, z + 0.05), (0.02, 0, z + 0.235)], 0.0035, IRON, 4)]
    S = Matrix.Scale(s, 4); return [place(p, S) for p in o], V((L, 0, z)) * s


def seat(at, w=0.46, back=0.62, lean=0.26, mat=VINYL, yaw=0.0, legs=0.0, head=True):
    """a bucket seat; at: the middle of its cushion's top at the hips; the back leans back; legs: how far its frame goes down"""
    o = []
    def cushion(size, M, n=5):
        bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1.0); n = n if DET[0] > 0.8 else 3 if DET[0] > 0.6 else 2; lay = 0 if size[0] > size[2] else 2; bmesh.ops.subdivide_edges(bm, edges=bm.edges, cuts=n, use_grid_fill=True)
        for v in bm.verts:
            c = v.co * 2; k = [max(abs(c[(i + 1) % 3]), abs(c[(i + 2) % 3])) for i in range(3)]; q = V([c[i] * (1 - 0.20 * k[i] ** 3) for i in range(3)]); g = 0.86 if n > 3 and round((c[lay] + 1) * 3) % 2 and abs(c[lay]) < 0.9 else 1.0; q[2 - lay] *= g; v.co = V((q.x * size[0] / 2, q.y * size[1] / 2, q.z * size[2] / 2 * (1 - 0.10 * (abs(c.y) < 0.2) - 0.06 * abs(noise.noise(c * 1.7)))))
        return K.uv_box(K.link(bm, "cushion", mat, True, M), mat)
    B = Matrix.Translation((-0.13, 0, 0.02)) @ Matrix.Rotation(-lean, 4, "Y")
    o += [cushion((0.50, w, 0.13), Matrix.Translation((0.10, 0, -0.065)) @ Matrix.Rotation(-0.10, 4, "Y")), cushion((0.12, w, back), B @ Matrix.Translation((-0.06, 0, back / 2)))]
    if head: o += [cushion((0.09, w * 0.55, 0.17), B @ Matrix.Translation((-0.05, 0, back + 0.12)), 2)] + [place(tube([(0, m * 0.06, back - 0.02), (0, m * 0.06, back + 0.08)], 0.007, STEEL, 6), B @ Matrix.Translation((-0.05, 0, 0))) for m in (1, -1)]
    for m in (1, -1):
        o.append(tube([V((0.34, m * w * 0.46, -0.13)), V((-0.10, m * w * 0.46, -0.13)), B @ V((-0.12, m * w * 0.46, 0.05)), B @ V((-0.13, m * w * 0.44, back * 0.95))], 0.013, IRON, 6))
        if legs: o += [tube([(x, m * w * 0.46, -0.13), (x + 0.02, m * w * 0.46, -legs)], 0.013, IRON, 6) for x in (0.30, -0.08)]
        o.append(shell([[B @ V((0.012, m * (0.07 + 0.05 * q) + e, back * (0.97 - 0.60 * q))) for e in (-0.022, 0.022)] for q in (0, 0.33, 0.66, 1)], 0.004, CANVAS))
    o += [tube([(0.34, -w * 0.46, -0.13), (0.34, w * 0.46, -0.13)], 0.013, IRON, 6), place(tube([(-0.13, -w * 0.44, back * 0.95), (-0.13, w * 0.44, back * 0.95)], 0.013, IRON, 6), B)]
    M = Matrix.Translation(at) @ Matrix.Rotation(yaw, 4, "Z"); return [place(p, M) for p in o]


def can(M, mat=RED):
    """a twenty litre fuel can, its foot's middle at M: 0.17 x 0.34 x 0.47"""
    o = [K.box((0.165, 0.34, 0.41), (0, 0, 0), mat, bevel=0.028), K.box((0.10, 0.27, 0.035), (0, 0, 0.40), mat, bevel=0.012), drum((0, 0.12, 0.42), (0, 0.145, 0.475), 0.027, IRON, 10)]
    for m in (1, -1):
        o += [K.box((0.012, 0.025, 0.40), (m * 0.082, 0, 0.21), mat, rot=(a, 0, 0), foot=False, bevel=0.004) for a in (0.62, -0.62)]
    for x in (-0.05, 0, 0.05): o.append(tube([(x, -0.12, 0.42), (x, -0.10, 0.465), (x, 0.06, 0.465), (x, 0.08, 0.42)], 0.008, mat, 6))
    return [place(p, M) for p in o]


def barrel(at, axis=(0, 0, 1), mat=BLU, r=0.29, h=0.88):
    a = V(at); return stick(a, a + V(axis).normalized() * h, [(0, 0.015), (r - 0.02, 0.015), (r - 0.015, 0), (r, 0.0), (r, 0.02), (r - 0.008, 0.03), (r - 0.008, "0.32"), (r + 0.004, "0.335"), (r - 0.008, "0.35"), (r - 0.008, "0.65"), (r + 0.004, "0.665"), (r - 0.008, "0.68"), (r - 0.008, h - 0.03), (r, h - 0.02), (r, h), (r - 0.015, h), (r - 0.02, h - 0.015), (0, h - 0.015)], mat, 20)


def links(points, size=0.05, r=0.0075, mat=IRON):
    """a chain along a line, each link turned a quarter from the one before"""
    P = [V(p) for p in points]; S = [0.0]
    for a, b in zip(P, P[1:]): S.append(S[-1] + (b - a).length)
    size = size if DET[0] > 0.6 else size * 1.6; r = r if DET[0] > 0.6 else r * 1.4; n = max(1, int(S[-1] / (size * 0.72))); at = lambda s: next((a.lerp(b, (s - s0) / max(1e-6, s1 - s0)) for a, b, s0, s1 in zip(P, P[1:], S, S[1:]) if s <= s1 + 1e-6), P[-1]); bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap")
    for k in range(n):
        a, b = at(S[-1] * k / n), at(S[-1] * (k + 1) / n); M = Matrix.Translation((a + b) / 2) @ toward((b - a) if (b - a).length > 1e-5 else (1, 0, 0)) @ Matrix.Rotation(PI / 2 * (k % 2) + 0.3, 4, "Z"); w, h = size * 0.32, size * 0.5 - r; ring = []
        J = 8 if DET[0] > 0.8 else 6; I = 4 if DET[0] > 0.8 else 3
        for j in range(J):
            q = 2 * PI * (j + 0.5) / J; c = V((w * math.copysign(min(1, abs(math.cos(q)) * 1.25), math.cos(q)), 0, h * math.sin(q))); d = V((math.cos(q), 0, math.sin(q))); ring.append([bm.verts.new(M @ (c + d * r * math.cos(e) + V((0, r * math.sin(e), 0)))) for e in [2 * PI * i / I for i in range(I)]])
        for j in range(J):
            for e in range(I):
                f = bm.faces.new([ring[j][e], ring[(j + 1) % J][e], ring[(j + 1) % J][(e + 1) % I], ring[j][(e + 1) % I]])
                for lp, q in zip(f.loops, ((j, e), (j + 1, e), (j + 1, e + 1), (j, e + 1))): lp[uvl].uv = (q[0] * 0.02, q[1] * 0.01 + k * 0.03)
    return K.link(bm, "chain", mat, True)


def sag(a, b, d, n=9): a, b = V(a), V(b); return [a.lerp(b, k / n) - V((0, 0, d * 4 * (k / n) * (1 - k / n))) for k in range(n + 1)]


def net(f, nu, nv, r=0.0045, mat=CANVAS, sub=1):
    """a cargo net over a surface f(u, v): its cords both ways, a rope round it"""
    o = []
    for i in range(nu + 1): o.append(tube([f(i / nu, k / (nv * sub)) for k in range(nv * sub + 1)], r * (1.7 if i in (0, nu) else 1), mat, 4))
    for j in range(nv + 1): o.append(tube([f(k / (nu * sub), j / nv) for k in range(nu * sub + 1)], r * (1.7 if j in (0, nv) else 1), mat, 4))
    return o


def tarp(f, nu, nv, mat=CANVAS, t=0.008, rag=0.0, wrinkle=0.012):
    """a cloth over a surface f(u, v), its far edge (v = 1) torn by `rag`, wrinkled"""
    sd = RNG.random() * 40; G = []
    for i in range(nu + 1):
        cut_ = 1 - rag * (0.5 + 0.5 * math.sin(i * 2.4 + sd) + 0.45 * RNG.random()) / 1.45; G.append([V(f(i / nu, j / nv * cut_)) for j in range(nv + 1)])
    o = shell(G, t, mat)
    for v in o.data.vertices: v.co += V((0.3, 0.3, 1)) * wrinkle * (fbm(v.co, 0.16, sd))
    return o


def roll(a, b, r, mat=CANVAS, straps=2):
    """a rolled tarp lashed with cords"""
    a, b = V(a), V(b); L = (b - a).length; T = Matrix.Translation(a) @ toward(b - a); n = 6; sd = RNG.random() * 40; G = []
    for k in range(14):
        q = 2 * PI * k / 14; G.append([V(((r * (1 + 0.10 * noise.noise(V((math.cos(q) * 2, math.sin(q) * 2, j * 0.6 + sd))))) * math.cos(q), r * (1 + 0.10 * noise.noise(V((math.cos(q) * 2 + 9, math.sin(q) * 2, j * 0.6 + sd)))) * math.sin(q), L * j / n)) for j in range(n + 1)])
    sp = [V(((0.12 + 0.80 * k / 30) * r * math.cos(k * 0.62), (0.12 + 0.80 * k / 30) * r * math.sin(k * 0.62), 0)) for k in range(31)]
    o = [shell(G, 0.012, mat, closed=True)] + [shell([[p + V((0, 0, z)) for z in (0.004, L - 0.004)] for p in sp], 0.010, mat)]
    for k in range(straps):
        z = L * (k + 0.8) / (straps + 0.6); o.append(tube([V((r * 1.05 * math.cos(q), r * 1.05 * math.sin(q), z + 0.01 * math.sin(q * 3))) for q in [2 * PI * j / 14 for j in range(15)]], 0.008, VINYL, 5))
    return [place(p, T) for p in o]


def lamp(at, way, r, cage=True, mat=STEEL):
    """a round headlamp facing `way`: its bowl, its rim, its glass, a cage of bars"""
    w = V(way).normalized(); a = V(at); M = Matrix.Translation(a) @ toward(w); keep = DET[0]; DET[0] = max(keep, 0.7)
    o = [stick(a - w * r * 0.9, a + w * r * 0.25, [(0, 0), (r * 0.45, 0.02 * r), (r * 0.85, r * 0.45), (r, r * 0.8), (r * 1.08, r * 0.82), (r * 1.08, r * 1.0), (r * 0.95, r * 1.06), (r * 0.92, r * 0.9)], mat, 18), stick(a - w * r * 0.06, a + w, [(r * 0.94, 0), (r * 0.7, r * 0.12), (r * 0.35, r * 0.19), (0, r * 0.21), (0, -0.01), (r * 0.94, 0)], LENS, 18)]; DET[0] = keep
    if cage:
        for k in (-0.5, 0, 0.5): h = math.sqrt(1 - k * k) * r * 1.05; o += [place(tube([(k * r, -h, r * 0.18), (k * r, 0, r * 0.38), (k * r, h, r * 0.18)], 0.005, IRON, 5), M)]
        o.append(place(tube([(-r * 1.05, 0, r * 0.18), (0, 0, r * 0.40), (r * 1.05, 0, r * 0.18)], 0.005, IRON, 5), M))
    return o


def steering(at, way, r=0.18):
    """a steering wheel at `at`, its column going down along -way"""
    w = V(way).normalized(); M = Matrix.Translation(at) @ toward(w); ring = [V((r * math.cos(2 * PI * k / 20), r * math.sin(2 * PI * k / 20), 0)) for k in range(21)]
    return [place(p, M) for p in [tube(ring, 0.014, RUBBER, 7), drum((0, 0, -0.05), (0, 0, 0.015), 0.035, IRON, 10)] + [bar((0, 0, -0.01), (r * math.cos(a), r * math.sin(a), 0), 0.022, 0.006, STEEL, 0) for a in (0.2, PI - 0.2, -PI / 2)]]


def stackpipe(points, r, tip, mat=RUST, cut_=0.5):
    """an exhaust along points, its last end flared or cut aslant, open"""
    P = bend(points, 4); d = (P[-1] - P[-2]).normalized(); return [K.tube(P, r, mat, 10), stick(P[-1] - d * 0.10, P[-1] + d * tip, [(r * 1.0, 0), (r * 1.18, 0.015), (r * 1.18, 0.05), (r * 1.06, 0.06), (r * 1.10, tip * 0.6 + 0.1), (r * 1.4, tip + 0.1), (r * 1.3, tip + 0.1), (r * 0.98, tip * 0.6 + 0.08), (r * 0.8, 0.09), (0, 0.09)], mat, 14)]


def blend(b0, p0, b1, p1, soft=False):
    """a part held at p0 by b0 and at p1 by b1, stretched between them"""
    p0, p1 = V(p0), V(p1); d = p1 - p0
    def w(co): t = min(1.0, max(0.0, (co - p0).dot(d) / d.length_squared)); t = smooth01(t) if soft else t; return {b0: 1 - t, b1: t}
    return w


class Rig(R31.Rig):
    """rig31's rig; each part's texture shifted by chance, soft parts given a function of the point"""
    def __init__(s, name): super().__init__(name); s.moving = set(); s.flags = []; s.rng = random.Random(name)

    def on(s, bone, *obs):
        for o in obs:
            if isinstance(o, (list, tuple)): s.on(bone, *o); continue
            if o.data.materials[0].name not in ("J32_flag_skull",):
                uv = o.data.uv_layers.active.data; du, dv = s.rng.random(), s.rng.random(); a = np.empty(len(uv) * 2, np.float32); uv.foreach_get("uv", a); a[0::2] += du; a[1::2] += dv; uv.foreach_set("uv", a)
            s.items.append((o, bone))

    def flag(s, name, parent, at, L, H, mat=CLOTH, pole=None, segs=3, rag=0.35, nu=12):
        """a ragged flag flying to -X from the staff's point `at` (its upper corner), L long and H high, its cloth on `segs` bones"""
        a = V(at); B = [name + str(k + 1) for k in range(segs)]
        for k, b in enumerate(B): s.bone(b, parent if k == 0 else B[k - 1], a + V((-L * k / segs - 0.012, 0, -H / 2)))
        s.flags.append((B, L)); rng = random.Random(name); nv = 7; cut_ = [1 - rag * rng.random() * (0.35 if j in (0, nv) else 1) for j in range(nv + 1)]
        G = [[a + V((-L * i / nu * cut_[j] - 0.004, 0.030 * math.sin(i / nu * 5.0 + 0.4 * j) * (i / nu) ** 0.7, -H * j / nv - 0.06 * H * (i / nu) ** 2)) for j in range(nv + 1)] for i in range(nu + 1)]; o = shell(G, 0.005, mat)
        if mat == SKULL:
            uv = o.data.uv_layers.active.data
            for lp in o.data.loops: c = o.data.vertices[lp.vertex_index].co; uv[lp.index].uv = ((a.x - c.x) / L, 1 + (c.z - a.z) / H)

        def w(co):
            x = max(0.0, (a.x - co.x) / L * segs); k = min(int(x), segs - 1); f = x - k; out = {}
            if x < 0.25: return {parent: 1 - x / 0.25, B[0]: x / 0.25} if x > 0 else {parent: 1.0}
            g = smooth01((f - 0.75) / 0.5) if k + 1 < segs else 0.0; h = smooth01((0.25 - f) / 0.5) if k else 0.0
            out[B[k]] = 1 - g - h
            if g: out[B[k + 1]] = g
            if h: out[B[k - 1]] = h
            return out
        s.on(w, o); s.on(parent, [tube([a + V((0.0, 0, -H * q)), a + V((-0.03, 0, -H * q))], 0.006, CANVAS, 5) for q in (0.02, 0.5, 0.98)])
        if pole: s.on(parent, tube([pole, a + V((0.006, 0, 0.05))], 0.010, IRON, 7), stick(a + V((0.006, 0, 0.03)), a + V((0.006, 0, 0.13)), [(0.018, 0), (0.014, 0.03), (0, 0.10)], STEEL, 7))


# ================================================================================================ colours
def colour(ob, turning=(), rays=20, reach=0.9, burnt=False, seed=3.0):
    """the mesh's "Col": dust, rust, light. turning: vertex group names whose parts only shade themselves (wheels turn)"""
    me = ob.data; n = len(me.vertices); co = np.empty(n * 3); me.vertices.foreach_get("co", co); co = co.reshape(-1, 3); me.calc_loop_triangles(); tri = np.empty(len(me.loop_triangles) * 3, int); me.loop_triangles.foreach_get("vertices", tri); tri = tri.reshape(-1, 3)
    names = [g.name for g in ob.vertex_groups]; held = np.array([names.index(names[max(v.groups, key=lambda g: g.weight).group]) if v.groups else -1 for v in me.vertices]) if names else np.full(n, -1); turn = {names.index(t) for t in turning if t in names}
    trees = {-2: BVHTree.FromPolygons(co.tolist(), tri[~np.isin(held[tri[:, 0]], list(turn))].tolist() if turn else tri.tolist())}
    for t in turn: trees[t] = BVHTree.FromPolygons(co.tolist(), tri[held[tri[:, 0]] == t].tolist())
    nl = len(me.loops); vi = np.empty(nl, int); me.loops.foreach_get("vertex_index", vi); nr = np.empty(nl * 3); me.corner_normals.foreach_get("vector", nr); nr = nr.reshape(-1, 3)
    key = np.concatenate([vi[:, None], np.round(nr * 6).astype(int)], 1); _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); rng = np.random.default_rng(5); d = rng.normal(size=(rays, 3)); d /= np.linalg.norm(d, axis=1)[:, None]; inv = inv.ravel(); out = np.zeros((len(first), 4), np.float32); out[:, 3] = 1
    for i, l in enumerate(first):
        p, q = co[vi[l]], nr[l]; h = held[vi[l]]; T = trees[h] if h in turn else trees[-2]; w = d + q * 1.02; w /= np.linalg.norm(w, axis=1)[:, None]; o = V(p + q * 0.006); occ = 0.0
        for r in w:
            hit = T.ray_cast(o, V(r), reach)[3]
            if hit is not None: occ += 1 - 0.6 * hit / reach
        ao = (1 - occ / rays); z = p[2]; up = max(0.0, q[2]); f1 = noise.noise(V(p) * 2.3 + V((seed, 0, 0))); f2 = noise.noise(V(p) * 5.5 + V((0, seed, 0))); f3 = noise.noise(V(p) * 14.0)
        dust = up ** 1.5 * (0.50 + 0.35 * f1 + 0.2 * f2) * min(1.0, 0.25 + ao) + 0.62 * max(0.0, 1 - z / 0.85) ** 1.3 * (0.8 + 0.5 * f2) + 0.10 * (1 - ao)
        if h in turn: dust = 0.30 + 0.35 * (0.5 + 0.5 * f3) * (1 - 0.4 * ao)
        rust = 0.75 * smooth01((f1 + 0.55 * f2 + 0.35 * f3 - 0.18) / 0.42) + 0.30 * (1 - ao) * (0.6 + f2)
        if burnt: dust *= 0.45; rust *= 0.8
        out[i, :3] = np.clip((dust, rust, ao ** 0.85), 0, 1)
    a = me.color_attributes.get("Col") or me.color_attributes.new("Col", "BYTE_COLOR", "CORNER"); me.color_attributes.active_color = a; a.data.foreach_set("color", out[inv].ravel()); return out[inv]


# ================================================================================================ the seated man (pictures and the fit)
def limb(a, b, r0, r1=None, mat="man"):
    a, b = V(a), V(b); r1 = r1 or r0; L = (b - a).length; pr = [(r0 * math.sin(q), -r0 * math.cos(q)) for q in [PI / 2 * k / 4 for k in range(5)]] + [(r1 * math.cos(q), L + r1 * math.sin(q)) for q in [PI / 2 * k / 4 for k in range(5)]]; pr[-1] = (0, L + r1); pr[0] = (0, -r0)
    o = place(K.lathe(pr, (0, 0, 0), IRON, 12), Matrix.Translation(a) @ toward(b - a)); m = bpy.data.materials.get(mat) or bpy.data.materials.new(mat); m.use_nodes = True; m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.75, 0.42, 0.25, 1); o.data.materials.clear(); o.data.materials.append(m); return o


def two(a, b, l1, l2, pole):
    a, b = V(a), V(b); d = b - a; D = min(max(d.length, 0.05), (l1 + l2) * 0.999); u = d.normalized(); x = (l1 * l1 - l2 * l2 + D * D) / (2 * D); y = math.sqrt(max(0, l1 * l1 - x * x)); q = V(pole); q = (q - u * q.dot(u)).normalized(); return a + u * x + q * y, a + u * D


def man(hip, lean, hands, feet, yaw=0.0, knees=0.12):
    """a seated man of 180 cm as capsules [(name, a, b, radius)]: hip: the seat's top under him; hands and feet: where they are, L and R"""
    R = rz(yaw); h = V(hip) + V((0, 0, 0.10)); up = R @ ry(-lean) @ V((0, 0, 1)); s = R @ V((0, 1, 0)); f = R @ V((1, 0, 0)); neck = h + up * 0.50; C = [("hips", h + s * 0.07, h - s * 0.07, 0.115), ("trunk", h + up * 0.08, h + up * 0.36, 0.135), ("chest", h + up * 0.36 + s * 0.09, h + up * 0.36 - s * 0.09, 0.12), ("neck", neck - up * 0.02, neck + V((0, 0, 0.08)), 0.055), ("head", neck + V((0, 0, 0.13)) + f * 0.02, neck + V((0, 0, 0.20)) + f * 0.02, 0.095)]
    for k, m in ((0, 1), (1, -1)):
        sh = h + up * 0.45 + s * 0.185 * m; el, wr = two(sh, hands[k], 0.29, 0.27, s * m * 0.6 - V((0, 0, 1))); C += [("arm", sh, el, 0.048), ("fore", el, wr, 0.040), ("hand", wr, wr + (wr - el).normalized() * 0.06, 0.042)]
        th = h + s * 0.09 * m; an = V(feet[k]) + V((0, 0, 0.085)); kn, an2 = two(th, an, 0.44, 0.42, f * 0.6 + V((0, 0, 1)) + s * m * knees); C += [("thigh", th, kn, 0.075), ("shin", kn, an2, 0.052), ("foot", an2 - V((0, 0, 0.045)) - f * 0.03, an2 - V((0, 0, 0.045)) + f * 0.15, 0.040)]
    return C


def standing(at):
    a = V(at); C = [("head", a + V((0, 0, 1.62)), a + V((0, 0, 1.705)), 0.095), ("neck", a + V((0, 0, 1.45)), a + V((0, 0, 1.56)), 0.055), ("trunk", a + V((0, 0, 1.0)), a + V((0, 0, 1.32)), 0.135), ("chest", a + V((0, 0.09, 1.35)), a + V((0, -0.09, 1.35)), 0.115)]
    for m in (1, -1): C += [("arm", a + V((0, 0.20 * m, 1.42)), a + V((0, 0.25 * m, 1.12)), 0.048), ("fore", a + V((0, 0.25 * m, 1.12)), a + V((0.05, 0.26 * m, 0.82)), 0.042), ("thigh", a + V((0, 0.09 * m, 0.93)), a + V((0, 0.10 * m, 0.50)), 0.075), ("shin", a + V((0, 0.10 * m, 0.50)), a + V((0, 0.10 * m, 0.10)), 0.052), ("foot", a + V((-0.04, 0.10 * m, 0.04)), a + V((0.16, 0.12 * m, 0.04)), 0.040)]
    return C

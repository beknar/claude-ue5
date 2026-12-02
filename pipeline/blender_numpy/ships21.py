"""Five boardable medieval ships for Graymourne's harbour, built entirely by script (no downloaded models): a knarr (Norse, clinker,
one square sail, half-decks at the ends and the open cargo well amidships), a cog (flat bottom, straight raked stem and sternpost,
clinker sides, one square sail, a castle aft), a hulk (a banana-shaped hull whose strakes run up to the ends, no true keel line,
castles fore and aft, a square main and a lateen mizzen), a caravel (carvel, a transom stern, three lateen masts, a raised aft
deck) and a carrack (carvel, a high forecastle and a two-storey sterncastle, square fore and main, lateen mizzen and bonaventure).
Sails are furled on their yards (they are moored).

Each hull is lofted from station sections: a superellipse half-section (its exponent the bilge's hardness, flat-bottomed for the
cog) between the keel's rocker and the sheer, its half-breadth easing to the stem, sternpost or transom, with tumblehome or flare
over the waterline; clinker strakes are real laps (each strake stepping out over the one below), carvel strakes are UV rows. The
hull is a closed solid; the walkable spaces are cut out of it (the space over the main deck inside the bulwarks, the hold under
it, the hatch, the gangway gaps), so the deck, the bulwarks and the hold's walls are one closed body. Castles, half-decks, stairs,
balustrades, rails, wales, the rudder and the masts' lower posts are closed solids added to it.

Game scale (the hero: a capsule 180 cm tall, radius 35 cm, steps of 45 cm, slopes to 44 degrees): flat decks, bulwarks and
parapets 1 m or more, stairs with risers of 25 cm or less, 110 cm clear between balustrades, the hold 235 cm high, the cabins'
doorways 110 x 220 cm. The holds are deeper than history's; the outside keeps its lines. The script measures what it built by
casting rays at the hull mesh: every stair's risers, width and headroom, the hold's headroom, every deck's rails and open edges.

Run:  blender -b -P ships21.py -- <out_dir> [Kind ...] [--norender]
Writes into out_dir:
  <Kind>_Hull.fbx   what she stands on or is stopped by (Unreal: its triangles as collision)
  <Kind>_Rig.fbx    masts, yards, furled sails, rigging, flags (visual only)
  Gangplank.fbx     a 6 m x 1 m plank with cleats, its origin at its pier end (on its underside, mid width), along +X
  ships21.json      per ship its length, beam, draught, deck heights, gangway landing points, hold floor, stairs and bounds
  preview/<Kind>_side.png, _three_quarter.png, _hold.png, _section.png, _top.png, _hold_inside.png  (Workbench, a colour a slot)
Unreal axes: Unreal = Blender (x, -y, z); the bow along +X; the origin on the waterline amidships on the centreline; centimetres
(the scene's scale_length 0.01). Material slots: Hull_Wood, Deck_Wood, Dark_Wood, Sail_Cloth, Rope, Iron; UVs 1 unit = 2 m."""
import bpy, bmesh, math, sys, os, json
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = os.path.abspath(argv[0] if argv else "ships21")
ONLY = [a for a in argv[1:] if not a.startswith("--")]
RENDER = "--norender" not in argv
os.makedirs(os.path.join(OUT, "preview"), exist_ok=True)

SLOTS = ["Hull_Wood", "Deck_Wood", "Dark_Wood", "Sail_Cloth", "Rope", "Iron"]
HW, DW, KW, SC, RP, IR = range(6)
PREVIEW_COL = {"Hull_Wood": (0.46, 0.30, 0.17), "Deck_Wood": (0.70, 0.56, 0.36), "Dark_Wood": (0.20, 0.12, 0.07),
               "Sail_Cloth": (0.86, 0.81, 0.68), "Rope": (0.52, 0.43, 0.28), "Iron": (0.22, 0.22, 0.24)}
UVS = 0.5                     # (UV units a metre: 1 unit = 2 m)
DECK_T = 0.15                 # (a deck's thickness, m)
RAIL = 1.0                    # (parapets over a castle deck, m)
STAIR_W = 1.10                # (a stair's clear width between its balustrades)
TREAD = 0.28
MAX_RISE = 0.25
BAL_T = 0.06
DOOR_W, DOOR_H = 1.10, 2.20
WALL_T = 0.12
PLANK, PLANK_ROWS = 0.333, 6   # (the hull's planks: 33 cm, 6 rows a UV unit)

bpy.ops.wm.read_factory_settings(use_empty=True)
SCN = bpy.context.scene
SCN.unit_settings.system = "METRIC"
SCN.unit_settings.scale_length = 0.01
SCN.unit_settings.length_unit = "CENTIMETERS"
MATS = {}
for s in SLOTS:
    m = bpy.data.materials.new(s); m.diffuse_color = PREVIEW_COL[s] + (1.0,); MATS[s] = m


def clamp(v, a, b): return a if v < a else b if v > b else v
def lin(a, b, n): return [a + (b - a) * i / (n - 1) for i in range(n)]


# ------------------------------------------------------------------------------------------------ geometry
class Geo:
    """faces gathered in metres; mat an index, or (side, top[, bottom]) chosen by the face's normal once the solid is closed"""
    def __init__(self): self.V = []; self.F = []
    def vert(self, p): self.V.append((float(p[0]), float(p[1]), float(p[2]))); return len(self.V) - 1
    def face(self, idx, mat, uv=None, smooth=False): self.F.append((list(idx), mat, uv, smooth))
    def add(self, o):
        b = len(self.V); self.V += o.V; self.F += [([i + b for i in f[0]],) + tuple(f[1:]) for f in o.F]


def loft(g, rings, mat=HW, mats=None, caps=(True, True), capmat=None, uvs=None, smooth=False, closed=True, capmats=None):
    """faces between consecutive rings (each a closed loop of the same count); mats(k): the material of the strip after point k"""
    idx = [[g.vert(p) for p in r] for r in rings]
    n = len(rings[0])
    for i in range(len(rings) - 1):
        for k in range(n if closed else n - 1):
            k2 = (k + 1) % n
            q = (idx[i][k], idx[i][k2], idx[i + 1][k2], idx[i + 1][k])
            g.face(q, mats(k) if mats else mat, uvs(i, k, k2) if uvs else None, smooth)
    cm = capmat if capmat is not None else mat
    c0, c1 = capmats if capmats else (cm, cm)
    if caps[0]: g.face(list(reversed(idx[0])), c0)
    if caps[1]: g.face(idx[-1], c1)


def box(g, lo, hi, mat=(KW, DW)):
    (x0, y0, z0), (x1, y1, z1) = lo, hi
    loft(g, [[(x, y0, z0), (x, y1, z0), (x, y1, z1), (x, y0, z1)] for x in (x0, x1)], mat=mat)


def yprism(g, poly, y0, y1, mat=(KW, KW)):
    """a polygon in (x, z) extruded from y0 to y1"""
    loft(g, [[(x, y, z) for x, z in poly] for y in (y0, y1)], mat=mat)


def frame(d):
    d = Vector(d).normalized()
    a = Vector((0, 0, 1)) if abs(d.z) < 0.9 else Vector((1, 0, 0))
    e1 = d.cross(a).normalized(); e2 = d.cross(e1).normalized()
    return d, e1, e2


def cylpath(g, pts, radii, n=8, mat=KW, caps=True, smooth=True):
    """a tube through points (each its radius), its rings square to the path"""
    pts = [Vector(p) for p in pts]
    rings = []
    for i, p in enumerate(pts):
        d = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)])
        _, e1, e2 = frame(d)
        r = radii[i]
        rings.append([tuple(p + (e1 * math.cos(2 * math.pi * k / n) + e2 * math.sin(2 * math.pi * k / n)) * r) for k in range(n)])
    loft(g, rings, mat=mat, caps=(caps, caps), smooth=smooth)


def cyl(g, p0, p1, r0, r1=None, n=8, mat=KW, smooth=True):
    cylpath(g, [p0, p1], [r0, r0 if r1 is None else r1], n=n, mat=mat, smooth=smooth)


def build_object(g, name):
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap")
    vs = [bm.verts.new(p) for p in g.V]
    auto = []
    for idx, mat, uv, smooth in g.F:
        if len(set(idx)) < 3: continue
        try: f = bm.faces.new([vs[i] for i in idx])
        except ValueError: continue
        f.smooth = smooth
        if isinstance(mat, tuple): auto.append((f, mat)); f.material_index = mat[0]
        else: f.material_index = mat
        if uv:
            for lp, t in zip(f.loops, uv): lp[uvl].uv = t
        else:
            f.normal_update(); n = f.normal
            ax = max(range(3), key=lambda i: abs(n[i]))
            for lp in f.loops:
                c = lp.vert.co
                u, v = (c.x, c.y) if ax == 2 else (c.y, c.z) if ax == 0 else (c.x, c.z)
                lp[uvl].uv = (u * UVS, v * UVS)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    for f, mat in auto:
        nz = f.normal.z
        f.material_index = mat[1] if nz > 0.7 else (mat[2] if len(mat) > 2 and nz < -0.7 else mat[0])
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for s in SLOTS: me.materials.append(MATS[s])
    ob = bpy.data.objects.new(name, me); SCN.collection.objects.link(ob)
    return ob


# ------------------------------------------------------------------------------------------------ the hull's lines
class Hull:
    """the outer hull as a function of station u (-1 the stern's end, +1 the bow's) and height z; half-breadths at a true x"""
    def __init__(self, P):
        self.P = P; self.L, self.B, self.T = P["L"], P["B"], P["T"]; self.t = P.get("thick", 0.10)
        pts, cum = self.section(0.0); self.G0 = cum[-1]
        # (the clinker strakes: as many as 33 cm planks round the midship girth; their UV rows then fall on the plank texture's
        # rows (6 a UV unit), 1 UV unit within a few per cent of 2 m)
        self.NS = max(6, round(self.G0 / PLANK))
        self.inner_table()

    def zk(self, u):
        P = self.P; a = abs(u); zend = P["zk_b"] if u >= 0 else P["zk_s"]
        g = max(0.0, (a - P["rock_a0"]) / (1 - P["rock_a0"])) ** P["rock_p"]
        return -self.T + (zend + self.T) * g

    def zs(self, u):
        P = self.P; return P["zs_mid"] + (P["rise_b"] if u >= 0 else P["rise_s"]) * abs(u) ** P["sheer_p"]

    def b(self, u):
        P = self.P; a = min(1.0, abs(u))
        be = P["b_end_b"] if u >= 0 else P["b_end_s"]; p, q = P["full_b"] if u >= 0 else P["full_s"]
        return be + (self.B / 2 - be) * (1 - a ** p) ** q

    def n(self, u):
        P = self.P; ne = P["n_end_b"] if u >= 0 else P["n_end_s"]
        return P["n_mid"] + (ne - P["n_mid"]) * abs(u) ** 1.5

    def xend(self, z, bow):
        P = self.P; u = 1.0 if bow else -1.0
        zt, zb = self.zs(u), self.zk(u)
        R = P["rake_b"] if bow else P["rake_s"]; kind = P["stem"] if bow else P["stern"]
        h = clamp((zt - z) / (zt - zb), 0.0, 1.0)
        # (a round stem: an ellipse's quarter not quite to its end, so it meets the keel's rise at a slant, not square)
        f = h if kind == "line" else (1 - math.sqrt(max(0.0, 1 - (0.97 * h) ** 2))) / (1 - math.sqrt(1 - 0.97 ** 2))
        return (self.L / 2 - R * f) if bow else (-self.L / 2 + R * f)

    # (a station's x: u times the half-length, the end's rake (the stem's or the sternpost's x at that height) blended in over the
    # last stations only (smoothstep from |u| 0.35), so the midship sections stand upright and the hull keeps no crease at the
    # forefoot's height; beyond the ends, straight on)
    U0 = 0.35

    def _w(self, a):
        if a <= self.U0: return 0.0, 0.0
        t = min(1.0, (a - self.U0) / (1 - self.U0))
        return 3 * t * t - 2 * t ** 3, (6 * t - 6 * t * t) / (1 - self.U0) if a < 1 else 0.0

    def x(self, u, z):
        h = self.L / 2
        if u >= 1: return self.xend(z, True) + (u - 1) * h
        if u <= -1: return self.xend(z, False) + (u + 1) * h
        w, _ = self._w(abs(u))
        return h * u + w * ((self.xend(z, True) - h) if u >= 0 else (self.xend(z, False) + h))

    def u_of(self, x, z):
        h = self.L / 2; xb, xs = self.xend(z, True), self.xend(z, False)
        if x >= xb: return 1 + (x - xb) / h
        if x <= xs: return -1 + (x - xs) / h
        u = clamp(x / h, -1.0, 1.0)
        for _ in range(12):
            w, dw = self._w(abs(u))
            sh = (xb - h) if u >= 0 else (xs + h)
            f = h * u + w * sh - x; d = h + (dw if u >= 0 else -dw) * sh
            u2 = clamp(u - f / d, -1.0, 1.0)
            if abs(u2 - u) < 1e-7: u = u2; break
            u = u2
        return u

    def topside(self, u, z):
        P = self.P; zt = self.zs(u); z0 = P["tb_z"]
        if zt <= z0: return 1.0
        t = clamp((z - z0) / (zt - z0), 0.0, 1.0); return 1 - P["tb"] * t * t

    def hb(self, u, z, inset=0.0):
        if abs(u) > 1: return 0.0
        zk = self.zk(u) + inset; zt = self.zs(u); bb = self.b(u) - inset
        if bb <= 0 or z <= zk or zt <= zk: return 0.0
        zeta = min(1.0, (z - zk) / (zt - zk)); n = self.n(u)
        return bb * (1 - (1 - zeta) ** n) ** (1 / n) * self.topside(u, min(z, zt))

    def inner_table(self):
        """the inner surface: each station's section offset inward along its normal by the wall's thickness (an inset of breadth
        and keel alone left V-shaped sections 3 cm thick), tabulated by station as half-breadth against height"""
        import numpy as np
        self.np = np; self.ut = lin(-1.0, 1.0, 401); self.itab = []
        t = self.t
        for u in self.ut:
            pts, cum = self.section(u, N=120)
            zs_, ys_ = [], []
            for i in range(len(pts)):
                a = pts[max(i - 1, 0)]; b = pts[min(i + 1, len(pts) - 1)]
                ty, tz = b[0] - a[0], b[1] - a[1]; l = math.hypot(ty, tz) or 1.0
                y, z = pts[i][0] - (tz / l) * t, pts[i][1] + (ty / l) * t
                if zs_ and z <= zs_[-1]: continue
                zs_.append(z); ys_.append(max(0.0, y))
            self.itab.append((np.array(zs_), np.array(ys_)))

    def hb_in(self, u, z):
        if abs(u) > 1: return 0.0
        np = self.np; f = (u + 1) / 2 * (len(self.ut) - 1); i = min(int(f), len(self.ut) - 2); w = f - i
        y0 = float(np.interp(z, self.itab[i][0], self.itab[i][1], left=0.0))
        y1 = float(np.interp(z, self.itab[i + 1][0], self.itab[i + 1][1], left=0.0))
        return y0 * (1 - w) + y1 * w

    def hbx(self, x, z, inset=0.0):
        if inset <= 0: return self.hb(self.u_of(x, z), z)
        # (inside, the ends stand a wall's thickness and a half in from the stem, the sternpost or the transom as well)
        if not (self.xend(z, False) + 1.5 * inset < x < self.xend(z, True) - 1.5 * inset): return 0.0
        return self.hb_in(self.u_of(x, z), z)
    def inner(self, x, z): return self.hbx(x, z, self.t)

    def sheer_x(self, x):
        z = self.P["zs_mid"]
        for _ in range(10): z = self.zs(clamp(self.u_of(x, z), -1, 1))
        return z

    def hs(self, x):
        z = self.sheer_x(x); return self.hbx(x, z - 1e-4)

    def keel_in(self, x, z):
        return self.zk(clamp(self.u_of(x, z), -1, 1)) + self.t

    def aft_x(self, z):
        """the hull's aftmost point at y 0 at height z (the stern's profile, down its keel's rise)"""
        if z >= self.zk(-1.0): return self.xend(z, False)
        lo, hi = -1.0, 0.0
        if self.zk(0.0) > z: return None
        for _ in range(40):
            m = (lo + hi) / 2
            if self.zk(m) > z: lo = m
            else: hi = m
        return self.x(hi, z)

    def section(self, u, N=160):
        n = self.n(u); b = self.b(u); zk = self.zk(u); zt = self.zs(u)
        pts = []
        for i in range(N + 1):
            th = (math.pi / 2) * i / N
            c, s = math.cos(th), math.sin(th)
            zeta = 1 - c ** (2 / n); z = zk + zeta * (zt - zk)
            pts.append((b * s ** (2 / n) * self.topside(u, z), z))
        cum = [0.0]
        for i in range(1, len(pts)): cum.append(cum[-1] + math.hypot(pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1]))
        return pts, cum

    def at_v(self, pts, cum, v):
        """the section's point and outward normal at girth fraction v"""
        tgt = v * cum[-1]; i = 0
        while i < len(cum) - 2 and cum[i + 1] < tgt: i += 1
        seg = cum[i + 1] - cum[i]; f = (tgt - cum[i]) / seg if seg > 1e-9 else 0.0
        y = pts[i][0] + (pts[i + 1][0] - pts[i][0]) * f; z = pts[i][1] + (pts[i + 1][1] - pts[i][1]) * f
        ty, tz = pts[i + 1][0] - pts[i][0], pts[i + 1][1] - pts[i][1]; l = math.hypot(ty, tz) or 1.0
        return y, z, tz / l, -ty / l

    def rows(self):
        P = self.P; rows = []
        if P.get("lap", 0) > 0:
            NS = self.NS; lf = int(round(P.get("lap_from", 0) * NS))
            for k in range(NS):
                for j in range(3):
                    v = (k + j / 2) / NS; off = P["lap"] * (1 - j / 2) if k >= lf else 0.0
                    if rows and abs(rows[-1][0] - v) < 1e-9 and abs(rows[-1][1] - off) < 1e-9: continue
                    rows.append((v, off))
        else:
            NV = P.get("nv", 30); rows = [(i / NV, 0.0) for i in range(NV + 1)]
        return rows


def hull_solid(g, H):
    """the outer skin lofted station by station, its top closed across at the sheer (the lid), its ends capped"""
    rows = H.rows(); M = len(rows)
    NU = H.P.get("nu", 121)
    us = [0.6 * w + 0.4 * math.sin(math.pi / 2 * w) for w in lin(-1, 1, NU)]
    rings, uvr = [], []
    for u in us:
        pts, cum = H.section(u)
        right, uv = [], []
        for v, off in rows:
            y, z, ny, nz = H.at_v(pts, cum, v)
            vv = v * H.NS / PLANK_ROWS if H.P.get("lap", 0) > 0 else v * H.G0 * UVS
            right.append((H.x(u, z), -(y + ny * off), z + nz * off)); uv.append((H.x(u, z) * UVS, vv))
        left = [(p[0], -p[1], p[2]) for p in reversed(right[1:])]
        rings.append(right + left); uvr.append(uv + list(reversed(uv[1:])))
    lid = M - 1
    def uvs(i, k, k2): return [uvr[i][k], uvr[i][k2], uvr[i + 1][k2], uvr[i + 1][k]]
    stern_mat = HW if H.P["b_end_s"] > 0.5 else KW
    # (the caps: the sternpost's or transom's face and the stem's)
    loft(g, rings, mats=lambda k: KW if k == lid else HW, uvs=uvs, capmats=(stern_mat, KW), smooth=True)
    return us


class Fit:
    """the lofted hull mesh as built (its chords and its stem's curve are not the analytic surface's): a point is moved in
    toward the centreline until it lies inside the solid and a margin from its skin, measured along rays out and down"""
    DIRS = [Vector((0, math.cos(a), -math.sin(a))) for a in (0.0, math.radians(30), math.radians(60), math.radians(85))]

    def __init__(self, me, H):
        bm = bmesh.new(); bm.from_mesh(me); self.bvh = BVHTree.FromBMesh(bm); bm.free(); self.H = H
        self.moved = 0

    def __call__(self, x, ya, z, margin):
        """the half-breadth at (x, z) no more than ya, inside the hull by margin (only under the sheer: above it is open)"""
        if z > self.H.sheer_x(x) - 0.03: return ya
        y = ya; y0 = ya
        while y > 0.02:
            p = Vector((x, y, z))
            r = self.bvh.ray_cast(p, Vector((0, 1, 0)), 50.0)
            if r[0] is not None and r[1].y > 0:
                d = min((self.bvh.ray_cast(p, dv, 50.0)[3] or 0.0) for dv in self.DIRS)
                if d >= margin: break
            y -= 0.01
        if y < y0 - 0.005: self.moved += 1
        return max(y, 0.02)


def cavity(g, H, xs, zfn, ztop, inset, mats, minw=0.03, nz=14, fit=None):
    """a closed solid inside the hull: at each true x a vertical ring through its inner half-breadth from zfn(x) up to ztop,
    each point fitted to the mesh (never wider than the point under it once above the sheer)"""
    rings = []
    for x in xs:
        z0 = zfn(x); zl = [z0 + (ztop - z0) * (j / (nz - 1)) ** 1.6 for j in range(nz)]
        ws = []; zsx = H.sheer_x(x); last = None
        for z in zl:
            w = max(minw, H.hbx(x, z, inset))
            if fit:
                if z <= zsx - 0.03: w = last = max(minw, fit(x, w, z, inset))
                elif last is not None: w = min(w, last)
            ws.append(w)
        right = [(x, -w, z) for w, z in zip(ws, zl)]
        rings.append(right + [(x, -p[1], p[2]) for p in reversed(right)])
    J = nz - 1
    loft(g, rings, mats=lambda k: mats[1] if k == J else (mats[0] if k == 2 * J + 1 else HW), capmat=HW)


def ranges_where(f, x0, x1, step=0.05):
    """the contiguous x range round x0 where f holds"""
    lo = hi = x0
    while f(lo - step) and lo - step > -60: lo -= step
    while f(hi + step) and hi + step < 60: hi += step
    return lo, hi


def wall_panels(g, xa, xb, zlo, zhi, hwfn, holes, mat=(HW, KW)):
    """a wall across the ship between x xa and xb from zlo to zhi, its outer edges at +-hwfn(z), with rectangular holes
    (y0, y1, z0, z1) cut out as strips of panels"""
    ys = sorted(set(v for h in holes for v in (h[0], h[1])))
    edges = [None] + ys + [None]
    for i in range(len(edges) - 1):
        ya, yb = edges[i], edges[i + 1]
        if ya is None: ym = (yb if yb is not None else 0) - 0.01
        elif yb is None: ym = ya + 0.01
        else: ym = (ya + yb) / 2
        free = [(zlo, zhi)]
        for (h0, h1, hz0, hz1) in holes:
            if h0 < ym < h1:
                nf = []
                for a, b in free:
                    if hz1 <= a or hz0 >= b: nf.append((a, b)); continue
                    if hz0 > a: nf.append((a, hz0))
                    if hz1 < b: nf.append((hz1, b))
                free = nf
        for a, b in free:
            if b - a < 0.02: continue
            nzs = max(2, int((b - a) / 0.25) + 1)
            rings = []
            for z in lin(a, b, nzs):
                w = hwfn(z)
                y0 = -w if ya is None else ya; y1 = w if yb is None else yb
                if y1 - y0 < 0.02: y1 = y0 + 0.02
                rings.append([(xa, y0, z), (xb, y0, z), (xb, y1, z), (xa, y1, z)])
            loft(g, rings, mat=mat)


def stair(g, xh, dx, yc, zb, zt, rec, name, rail=1.0):
    """block steps from zb up to zt, their head (top) at x xh, running down toward dx; balustrades both sides"""
    rise = zt - zb; N = max(2, math.ceil(rise / MAX_RISE - 1e-6)); r = rise / N
    for k in range(1, N):
        j = N - 1 - k
        xa, xb = xh + dx * j * TREAD, xh + dx * (j + 1) * TREAD
        box(g, (min(xa, xb), yc - STAIR_W / 2, zb - 0.02), (max(xa, xb), yc + STAIR_W / 2, zb + k * r), mat=(KW, DW))
    run = (N - 1) * TREAD; xf = xh + dx * run
    for sg in (-1, 1):
        yb0 = yc + sg * (STAIR_W / 2); yb1 = yb0 + sg * BAL_T
        poly = [(xh, zb - 0.02), (xf + dx * 0.04, zb - 0.02), (xf + dx * 0.04, zb + r + rail), (xh, zt + rail)]
        yprism(g, poly, min(yb0, yb1), max(yb0, yb1), mat=(KW, KW))
    rec.append(dict(name=name, x_head=xh, dir=dx, y=yc, z_bottom=zb, z_top=zt, risers=N, riser=r, tread=TREAD, run=run, width=STAIR_W))
    return run


# ------------------------------------------------------------------------------------------------ the ships
SHIPS = {
    "Knarr": dict(L=16.4, B=4.8, T=1.1, stem="round", stern="round", rake_b=2.7, rake_s=2.6,
                  zs_mid=1.35, rise_b=1.85, rise_s=1.85, sheer_p=1.8, zk_b=-0.45, zk_s=-0.45, rock_a0=0.45, rock_p=2.0,
                  b_end_b=0.07, b_end_s=0.07, full_b=(1.8, 1.0), full_s=(1.8, 1.0), n_mid=1.6, n_end_b=1.4, n_end_s=1.4,
                  tb=-0.12, tb_z=-0.3, lap=0.03, lap_from=0.0, nu=111,
                  deck=0.30, floor=None, halfdecks=[dict(name="halfdeck_fore", face=4.6, dir=1, z=1.0), dict(name="halfdeck_aft", face=-4.4, dir=-1, z=1.0)],
                  castles=[], hatch=None, gap=(-3.3, -2.1), wales=[], beam_ends=False, rudder="oar",
                  masts=[dict(x=0.8, top=13.0, r=0.17, rig="square", yards=[(10.6, 10.5)], shrouds=2, ratlines=False, plat=None, flag="pennant")],
                  bowsprit=None, stem_post=0.6),
    "Cog": dict(L=24.0, B=7.6, T=2.3, stem="line", stern="line", rake_b=4.8, rake_s=3.0,
                zs_mid=2.1, rise_b=1.1, rise_s=0.9, sheer_p=2.0, zk_b=-2.3, zk_s=-2.3, rock_a0=0.9, rock_p=2.0,
                b_end_b=0.08, b_end_s=0.08, full_b=(2.8, 1.0), full_s=(2.6, 1.0), n_mid=4.0, n_end_b=1.5, n_end_s=1.5,
                tb=0.0, tb_z=0.0, lap=0.035, lap_from=0.4, nu=131,
                deck=1.0, floor=-1.5, halfdecks=[],
                castles=[dict(name="aftcastle", face=-5.0, dir=-1, z=3.45, door=-0.75, stair=1.45, ov=0.18, crenel=True)],
                hatch=dict(x=2.4, dir=1, y=0.0), gap=(-3.6, -2.4), wales=[0.62, 0.80], beam_ends=True, rudder="stern",
                masts=[dict(x=0.6, top=24.0, r=0.30, rig="square", yards=[(19.5, 15.5)], shrouds=4, ratlines=True, plat=(21.2, 1.0), flag="flag")],
                bowsprit=(6.0, 24, 0.18), stem_post=0.4),
    "Hulk": dict(L=28.0, B=8.2, T=2.5, stem="round", stern="round", rake_b=1.6, rake_s=1.6,
                 zs_mid=2.0, rise_b=1.6, rise_s=1.8, sheer_p=2.2, zk_b=1.7, zk_s=1.9, rock_a0=0.15, rock_p=2.2,
                 b_end_b=0.25, b_end_s=0.25, full_b=(2.4, 0.8), full_s=(2.4, 0.8), n_mid=2.4, n_end_b=1.8, n_end_s=1.8,
                 tb=0.04, tb_z=0.5, lap=0.035, lap_from=0.0, nu=141,
                 deck=0.9, floor=-1.6, halfdecks=[],
                 castles=[dict(name="forecastle", face=8.0, dir=1, z=3.35, door=-0.75, stair=1.45, ov=0.2, crenel=True), dict(name="aftcastle", face=-7.5, dir=-1, z=3.35, door=-0.75, stair=1.45, ov=0.2, crenel=True)],
                 hatch=dict(x=2.2, dir=1, y=0.0), gap=(-3.4, -2.2), wales=[0.55, 0.72], beam_ends=False, rudder="stern",
                 masts=[dict(x=0.5, top=25.0, r=0.32, rig="square", yards=[(20.5, 16.0)], shrouds=4, ratlines=True, plat=(22.0, 1.1), flag="flag"),
                        dict(x=-10.0, top=15.5, r=0.18, rig="lateen", lateen=(11.0, 10.0, 0.38), shrouds=2, ratlines=False, plat=None, flag="pennant")],
                 bowsprit=(5.0, 28, 0.18), stem_post=0.0),
    "Caravel": dict(L=22.0, B=6.6, T=2.2, stem="round", stern="line", rake_b=3.0, rake_s=0.8,
                    zs_mid=2.0, rise_b=0.8, rise_s=1.7, sheer_p=2.0, zk_b=-0.8, zk_s=-2.2, rock_a0=0.45, rock_p=2.0,
                    b_end_b=0.07, b_end_s=1.35, full_b=(1.9, 1.0), full_s=(2.6, 0.8), n_mid=2.5, n_end_b=1.4, n_end_s=1.0,
                    tb=0.10, tb_z=0.4, lap=0.0, nv=34, nu=121,
                    deck=1.0, floor=-1.5, halfdecks=[],
                    castles=[dict(name="aftdeck", face=-4.0, dir=-1, z=3.45, door=-0.75, stair=1.45, ov=0.05)],
                    hatch=dict(x=4.0, dir=-1, y=0.0), gap=(-2.7, -1.5), wales=[0.66, 0.82], beam_ends=False, rudder="stern",
                    masts=[dict(x=7.0, top=15.0, r=0.20, rig="lateen", lateen=(10.5, 15.0, 0.40), shrouds=2, ratlines=False, plat=None, flag="pennant"),
                           dict(x=0.6, top=20.0, r=0.26, rig="lateen", lateen=(14.0, 21.0, 0.40), shrouds=3, ratlines=False, plat=None, flag="flag"),
                           dict(x=-6.5, top=14.5, r=0.17, rig="lateen", lateen=(10.8, 11.0, 0.40), shrouds=2, ratlines=False, plat=None, flag="pennant")],
                    bowsprit=(4.0, 20, 0.15), stem_post=0.3),
    "Carrack": dict(L=35.0, B=10.4, T=3.0, stem="round", stern="line", rake_b=4.6, rake_s=1.4,
                    zs_mid=2.65, rise_b=0.7, rise_s=2.0, sheer_p=2.0, zk_b=-1.2, zk_s=-3.0, rock_a0=0.5, rock_p=2.0,
                    b_end_b=0.08, b_end_s=2.4, full_b=(2.0, 1.0), full_s=(2.8, 0.8), n_mid=2.6, n_end_b=1.4, n_end_s=1.1,
                    tb=0.14, tb_z=0.3, lap=0.0, nv=36, nu=161,
                    deck=1.5, floor=-1.0, halfdecks=[],
                    castles=[dict(name="forecastle", face=9.5, dir=1, z=3.95, door=-0.8, stair=1.6, ov=0.3),
                             dict(name="forecastle_upper", face=12.7, dir=1, z=6.4, base=3.95, door=-0.8, stair=1.6, ov=0.3),
                             dict(name="quarterdeck", face=-6.5, dir=-1, z=3.95, door=-0.8, stair=1.6, ov=0.1),
                             dict(name="poop", face=-12.0, dir=-1, z=6.4, base=3.95, door=-0.8, stair=1.6, ov=0.1)],
                    hatch=dict(x=3.6, dir=1, y=0.0), gap=(-3.5, -2.3), wales=[0.58, 0.70, 0.82], beam_ends=False, rudder="stern",
                    masts=[dict(x=13.8, top=25.0, r=0.32, rig="square", yards=[(17.5, 12.0), (23.0, 6.5)], shrouds=4, ratlines=True, plat=(20.5, 1.2), flag="flag"),
                           dict(x=1.6, top=35.0, r=0.42, rig="square", yards=[(23.0, 20.0), (31.5, 10.0)], shrouds=5, ratlines=True, plat=(27.0, 1.6), flag="pennant"),
                           dict(x=-8.8, top=22.0, r=0.25, rig="lateen", lateen=(16.0, 15.0, 0.40), shrouds=3, ratlines=False, plat=(18.5, 0.8), flag="flag"),
                           dict(x=-14.6, top=18.0, r=0.18, rig="lateen", lateen=(13.5, 10.0, 0.40), shrouds=2, ratlines=False, plat=None, flag="pennant")],
                    bowsprit=(10.0, 26, 0.26), spritsail=7.0, stem_post=0.2),
}
ORDER = ["Knarr", "Cog", "Hulk", "Caravel", "Carrack"]


class Ship:
    def __init__(self, kind, P):
        self.kind, self.P = kind, P
        self.H = H = Hull(P)
        self.deck = P["deck"]; self.floor = P["floor"]
        self.stairs, self.decks, self.doors, self.castles = [], [], [], []
        self.maxsheer = max(H.zs(u) for u in lin(-1, 1, 41))

    # ---- the hull's cuts
    def hull(self):
        H, P = self.H, self.P
        g = Geo(); hull_solid(g, H)
        hull_ob = build_object(g, self.kind + "_solid")
        self.fit = fit = Fit(hull_ob.data, H)
        cut = Geo()
        deck = self.deck; ztop = self.maxsheer + 2.0
        def zfloor(x):
            # (the deck, or higher where the keel rises or a raked end leans over it: the lowest height with room inside)
            z = max(deck, H.keel_in(x, deck) + 0.05)
            while H.inner(x, z) < 0.06 and z < self.maxsheer: z += 0.02
            return z
        ok = lambda x: H.inner(x, min(zfloor(x) + 1.0, H.sheer_x(x) - 0.05)) >= 0.25 and zfloor(x) + 1.0 < H.sheer_x(x) + 0.5
        self.cav = xa, xb = ranges_where(ok, 0.0, 0.0)
        xs = lin(xa, xb, max(3, int((xb - xa) / 0.2) + 1))
        cavity(cut, H, xs, zfloor, ztop, H.t, mats=(DW, HW), fit=fit)
        self.decks.append(dict(name="main" if self.floor is not None else "well", z=deck, x0=xa, x1=xb))
        if self.floor is not None:
            fl = self.floor; dbot = deck - DECK_T
            self.hold = ha, hb = ranges_where(lambda x: fit(x, H.inner(x, fl), fl, H.t) >= 0.9, 0.0, 0.0)
            xs = lin(ha, hb, max(3, int((hb - ha) / 0.2) + 1))
            hold = Geo(); cavity(hold, H, xs, lambda x: fl, dbot, H.t, mats=(DW, DW), nz=7, fit=fit)
            cut.add(hold)
            # (the hatch: its head at x, the stair running down toward dir)
            hd = P["hatch"]; N = math.ceil((deck - fl) / MAX_RISE - 1e-6); run = (N - 1) * TREAD
            hw = STAIR_W / 2 + BAL_T + 0.01
            x0, x1 = sorted((hd["x"], hd["x"] + hd["dir"] * (run + 0.35)))
            self.hatch = (x0, x1, hd["y"] - hw, hd["y"] + hw)
            if not (ha + 0.3 <= x0 and x1 <= hb - 0.3): print("SHIPS21 WARNING", self.kind, "the hatch", (x0, x1), "runs past the hold", (ha, hb))
            box(cut, (x0, hd["y"] - hw, dbot - 0.25), (x1, hd["y"] + hw, deck + 0.25), mat=KW)
        else:
            self.hold = None; self.hatch = None
        # (the gangways' gaps in the bulwarks, both sides)
        # (one box across the whole ship over the deck: inside the bulwarks there is nothing left to cut there)
        g0, g1 = P["gap"]; xc = (g0 + g1) / 2
        hout = max(H.hbx(x, z) for x in (g0, xc, g1) for z in lin(deck, self.maxsheer, 12)) + 0.6
        box(cut, (g0, -hout, deck), (g1, hout, self.maxsheer + 0.8), mat=KW)
        cut_ob = build_object(cut, self.kind + "_cut")
        coll = bpy.data.collections.new(self.kind + "_cutters"); SCN.collection.children.link(coll)
        SCN.collection.objects.unlink(cut_ob); coll.objects.link(cut_ob)
        # (one cutter object of overlapping shells: the exact solver needs use_self to read it as their union)
        mod = hull_ob.modifiers.new("cut", "BOOLEAN"); mod.operation = "DIFFERENCE"; mod.solver = "EXACT"
        mod.operand_type = "COLLECTION"; mod.collection = coll; mod.material_mode = "TRANSFER"; mod.use_self = True
        dg = bpy.context.evaluated_depsgraph_get()
        me = bpy.data.meshes.new_from_object(hull_ob.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
        bpy.data.objects.remove(hull_ob, do_unlink=True); bpy.data.objects.remove(cut_ob, do_unlink=True)
        bpy.data.collections.remove(coll)
        bmc = bmesh.new(); bmc.from_mesh(me)
        bnd = [e for e in bmc.edges if e.is_boundary or not e.is_manifold]; nm = sum(1 for e in bmc.edges if not e.is_manifold)
        self.cut_open = len(bnd)
        print("SHIPS21", self.kind, "hull cut:", len(me.vertices), "verts", len(me.polygons), "faces; open edges", len(bnd), "non-manifold", nm,
              "at", sorted(set((round(e.verts[0].co.x, 1), round(e.verts[0].co.y, 1), round(e.verts[0].co.z, 1)) for e in bnd))[:12])
        bmc.free()
        assert len(me.polygons) > 100, "the boolean left nothing"
        print("SHIPS21", self.kind, "cavity points fitted in to the mesh:", fit.moved)
        return me

    # ---- castles, half-decks and the hull's parts
    def side_top(self, x):
        """the top of the ship's side at x (the bulwark's or a castle's parapet) and the side's outer half-breadth there"""
        H = self.H; z = H.sheer_x(x) + 0.07; y = H.hs(x)
        for c in self.castles:
            if c["x0"] <= x <= c["x1"]: z = max(z, c["z"] + RAIL); y = max(y, H.hs(x) + c["ov"])
        return z, y

    def castle(self, g, C):
        H = self.H; face, dr, cd = C["face"], C["dir"], C["z"]; base = C.get("base", self.deck); ov = C["ov"]
        # (its end: where the hull at the sheer narrows under 1 m a side, or the hull's end)
        # (or where the inside under its deck narrows under 50 cm a side: the back wall closes the cabin there)
        x = face; step = 0.1 * dr
        while abs(x) < H.L / 2 + 1:
            nx = x + step; u = H.u_of(nx, H.sheer_x(nx))
            if abs(u) > 0.999 or H.hs(nx) < 1.0: break
            if any(zq < H.sheer_x(nx) - 0.05 and H.inner(nx, zq) < 0.5 for zq in (base + 0.1, (base + cd) / 2, cd - 0.15)): break
            x = nx
        end = x
        x0, x1 = sorted((face, end))
        C.update(x0=x0, x1=x1, end=end)
        xs = lin(x0, x1, max(3, int((x1 - x0) / 0.2) + 1))
        # side walls on the sheer, up to the parapet (where the hull's own side is lower)
        for sg in (-1, 1):
            seg = []
            for xi in xs:
                zs = H.sheer_x(xi); hs = H.hs(xi); zlo, zhi = zs - 0.10, cd + RAIL
                if zhi - zlo >= 0.15:
                    seg.append([(xi, sg * (hs - WALL_T), zlo), (xi, sg * (hs + ov), zlo), (xi, sg * (hs + ov), zhi), (xi, sg * (hs - WALL_T), zhi)])
                elif len(seg) >= 2: loft(g, seg, mat=(HW, KW)); seg = []
                else: seg = []
            if len(seg) >= 2: loft(g, seg, mat=(HW, KW))
        # its deck
        rings = []
        for xi in xs:
            zs = H.sheer_x(xi); hs = H.hs(xi)
            w = lambda z: self.fit(xi, H.inner(xi, z) + 0.03, z, 0.06) if z < zs - 0.02 else hs - 0.08
            zl = (cd - DECK_T, cd)
            rings.append([(xi, -w(zl[0]), zl[0]), (xi, w(zl[0]), zl[0]), (xi, w(zl[1]), zl[1]), (xi, -w(zl[1]), zl[1])])
        loft(g, rings, mat=(KW, DW, DW))
        def hwfn_at(xw):
            zs = H.sheer_x(xw); hs = H.hs(xw)
            return lambda z: self.fit(xw, H.inner(xw, z) + 0.03, z, 0.06) if z < zs - 0.02 else hs - 0.06
        # the face wall, its door and the gap at the stair's head
        sy = C["stair"]; dy = C["door"]
        sw = STAIR_W / 2 + BAL_T + 0.01
        holes = [(dy - DOOR_W / 2, dy + DOOR_W / 2, base - 0.1, base + DOOR_H), (sy - sw, sy + sw, cd, cd + RAIL + 0.2)]
        xa, xb = sorted((face, face + dr * WALL_T))
        wall_panels(g, xa, xb, base - 0.02, cd + RAIL, hwfn_at(face), holes)
        # a door frame (dark posts and lintel inside the opening's edges)
        for yy in (dy - DOOR_W / 2 - 0.08, dy + DOOR_W / 2):
            box(g, (xa - 0.03, yy, base - 0.02), (xb + 0.03, yy + 0.08, base + DOOR_H + 0.08), mat=(KW, KW))
        box(g, (xa - 0.03, dy - DOOR_W / 2 - 0.08, base + DOOR_H), (xb + 0.03, dy + DOOR_W / 2 + 0.08, base + DOOR_H + 0.12), mat=(KW, KW))
        self.doors.append(dict(name=C["name"], x=face, dr=dr, y=dy, z=base, width=DOOR_W, height=DOOR_H))
        # the back wall, where the castle ends inside the hull's length (or over the transom)
        hwb = hwfn_at(end)
        zb0 = base - 0.02
        while zb0 < H.sheer_x(end) - 0.05 and H.inner(end, zb0) < 0.3: zb0 += 0.05
        xa2, xb2 = sorted((end, end - dr * WALL_T))
        wall_panels(g, xa2, xb2, zb0, cd + RAIL, hwb, [])
        # merlons along its parapets (the cog's and the hulk's fighting castles): on the side walls, the back wall and the face
        # wall either side of the stair's gap
        if C.get("crenel"):
            zt = cd + RAIL; MH, ML, MP = 0.38, 0.38, 0.8
            for sg in (-1, 1):
                xm = x0 + 0.15
                while xm + ML < x1 - 0.1:
                    zs = H.sheer_x(xm); hs = H.hs(xm)
                    if zt - (zs - 0.10) >= 0.15:
                        ya, yb = sorted((sg * (hs - WALL_T), sg * (hs + ov)))
                        box(g, (xm, ya, zt - 0.02), (xm + ML, yb, zt + MH), mat=(HW, KW))
                    xm += MP
            for xw, hwf in ((face, hwfn_at(face)), (end, hwb)):
                xa_, xb_ = sorted((xw, xw + (dr if xw == face else -dr) * WALL_T))
                w = hwf(zt - 0.01); ym = -w + 0.1
                while ym + ML < w - 0.1:
                    if not (xw == face and sy - sw - 0.05 < ym + ML and ym < sy + sw + 0.05):
                        box(g, (xa_, ym, zt - 0.02), (xb_, ym + ML, zt + MH), mat=(HW, KW))
                    ym += MP
        # the stair up to it from the deck below, its foot away from the castle
        stair(g, face, -dr, sy, base, cd, self.stairs, "%s_%s" % (self.kind, C["name"]))
        self.decks.append(dict(name=C["name"], z=cd, x0=x0, x1=x1))
        self.castles.append(C)

    def halfdeck(self, g, D):
        H = self.H; face, dr, z = D["face"], D["dir"], D["z"]
        x = face
        while H.inner(x + 0.1 * dr, z) >= 0.15: x += 0.1 * dr
        x0, x1 = sorted((face, x))
        rings = []
        for xi in lin(x0, x1, max(3, int((x1 - x0) / 0.2) + 1)):
            zl = [self.deck - 0.05, (self.deck + z) / 2, z - 0.06, z]
            right = [(xi, -self.fit(xi, H.inner(xi, zz) + 0.03, zz, 0.06), zz) for zz in zl]
            rings.append(right + [(xi, -p[1], p[2]) for p in reversed(right)])
        loft(g, rings, mats=lambda k: DW if k == 3 else HW, capmat=(KW, DW))
        stair(g, face, -dr, 0.0, self.deck, z, self.stairs, "%s_%s" % (self.kind, D["name"]))
        self.decks.append(dict(name=D["name"], z=z, x0=x0, x1=x1))

    def parts(self):
        H, P = self.H, self.P
        g = Geo()
        for C in P["castles"]: self.castle(g, dict(C))
        for D in P["halfdecks"]: self.halfdeck(g, D)
        if self.hatch:
            hd = P["hatch"]; x0, x1, y0, y1 = self.hatch
            stair(g, hd["x"], hd["dir"], hd["y"], self.floor, self.deck, self.stairs, self.kind + "_hatch")
            # (railings on deck along the hatch's sides and across its far end, posts with a top and a middle rail; its head
            # open; a low coaming under them)
            z = self.deck; xf = x1 if hd["dir"] > 0 else x0 - BAL_T
            for yy in (y0 - BAL_T, y1):
                box(g, (x0, yy, z - 0.02), (x1, yy + BAL_T, z + 0.15), mat=(KW, KW))
                for zz in (0.47, 0.93):
                    box(g, (x0, yy, z + zz), (x1, yy + BAL_T, z + zz + 0.07), mat=(KW, KW))
                nps = max(2, int((x1 - x0) / 0.9) + 1)
                for px in lin(x0, x1 - 0.08, nps):
                    box(g, (px, yy - 0.01, z - 0.02), (px + 0.08, yy + BAL_T + 0.01, z + 1.0), mat=(KW, KW))
            box(g, (xf, y0 - BAL_T, z - 0.02), (xf + BAL_T, y1 + BAL_T, z + 0.15), mat=(KW, KW))
            for zz in (0.47, 0.93):
                box(g, (xf, y0 - BAL_T, z + zz), (xf + BAL_T, y1 + BAL_T, z + zz + 0.07), mat=(KW, KW))
            box(g, (xf - 0.01, -0.04, z - 0.02), (xf + BAL_T + 0.01, 0.04, z + 1.0), mat=(KW, KW))
        # keel and stem posts (dark timber along the profile)
        prof = []
        for u in lin(-1, 1, 81):
            prof.append(Vector((H.x(u, H.zk(u)), 0.0, H.zk(u))))
        kw = 0.16 if self.kind != "Hulk" else 0.10
        cylpath(g, [p + Vector((0, 0, -0.06)) for p in prof], [kw] * len(prof), n=4, mat=KW, smooth=False)
        for bow in (True, False):
            u = 1.0 if bow else -1.0
            if not bow and P["b_end_s"] > 0.5: continue
            zb, zt = H.zk(u), H.zs(u) + P.get("stem_post", 0.3)
            pts = [Vector((H.xend(z, bow) + (0.05 if bow else -0.05), 0, z)) for z in lin(zb, zt, 16)]
            if self.kind == "Knarr":
                # (the knarr's stems curl in at their heads)
                top = pts[-1]; d = 1 if bow else -1
                pts += [top + Vector((-d * 0.15, 0, 0.25)), top + Vector((-d * 0.4, 0, 0.35))]
            cylpath(g, pts, [0.12] * len(pts), n=4, mat=KW, smooth=False)
        # the cap rail along the sheer (not over the castles or the gangway gaps)
        g0, g1 = P["gap"]
        def skip(x): return any(c["x0"] - 0.1 <= x <= c["x1"] + 0.1 for c in self.castles)
        for sg in (-1, 1):
            seg = []
            for x in lin(self.cav[0] - 0.6, self.cav[1] + 0.6, int((self.cav[1] - self.cav[0]) / 0.25) + 6):
                inside = not skip(x) and not (g0 - 0.02 <= x <= g1 + 0.02) and H.hs(x) > 0.25
                if inside:
                    zs = H.sheer_x(x); hs = H.hs(x)
                    seg.append([(x, sg * (hs - 0.15), zs - 0.02), (x, sg * (hs + 0.04), zs - 0.02), (x, sg * (hs + 0.04), zs + 0.07), (x, sg * (hs - 0.15), zs + 0.07)])
                else:
                    if len(seg) >= 2: loft(g, seg, mat=(KW, KW))
                    seg = []
            if len(seg) >= 2: loft(g, seg, mat=(KW, KW))
        # wales along strakes (outside the laps), broken at the gaps above the deck
        lapo = P.get("lap", 0.0)
        for v in P["wales"]:
            for sg in (-1, 1):
                seg = []
                for u in lin(-0.985, 0.985, 120):
                    pts, cum = H.section(u)
                    y, z, ny, nz = H.at_v(pts, cum, v)
                    x = H.x(u, z)
                    if g0 - 0.4 <= x <= g1 + 0.4 and z > self.deck - 1.3:
                        if len(seg) >= 2: loft(g, seg, mat=KW, smooth=True)
                        seg = []; continue
                    ty, tz = -nz, ny
                    ring = []
                    for a, b in ((lapo - 0.01, -0.09), (lapo + 0.09, -0.07), (lapo + 0.09, 0.07), (lapo - 0.01, 0.09)):
                        yy = y + ny * a + ty * b; zz = z + nz * a + tz * b
                        ring.append((x, sg * yy, zz))
                    seg.append(ring)
                if len(seg) >= 2: loft(g, seg, mat=KW, smooth=True)
        # the cog's deck beams' ends through her sides
        if P["beam_ends"]:
            x = -4.5
            while x < 8.5:
                if not (g0 - 0.4 <= x <= g1 + 0.4):
                    for sg in (-1, 1):
                        hb = H.hbx(x, self.deck - 0.1) + lapo
                        ya, yb = sorted((sg * (hb - 0.06), sg * (hb + 0.18)))
                        box(g, (x - 0.13, ya, self.deck - 0.25), (x + 0.13, yb, self.deck + 0.02), mat=(KW, KW))
                x += 1.6
        # masts' lower posts (collision through the decks and the hold; the rest is the rig's)
        self.posts = []
        for m in P["masts"]:
            x = m["x"]
            step = self.deck - 0.1
            if self.hold and self.hold[0] <= x <= self.hold[1]: step = self.floor - 0.05
            top = self.deck
            for c in self.castles:
                if c["x0"] <= x <= c["x1"]: top = max(top, c["z"])
            top += 2.4
            cyl(g, (x, 0, step), (x, 0, top), m["r"], n=12, mat=KW)
            for zz in (top - 0.3, self.deck + 0.4):
                cyl(g, (x, 0, zz), (x, 0, zz + 0.08), m["r"] + 0.02, n=12, mat=IR)
            self.posts.append(top)
        # the rudder (or the knarr's steering oar)
        if P["rudder"] == "stern":
            if self.kind == "Hulk": z0, z1, cb, ct = -1.3, H.zs(-1.0) + 0.2, 1.1, 0.45
            else: z0, z1, cb, ct = H.zk(-1.0) + 0.1, H.zs(-1.0) + 0.25, 1.25 if self.kind == "Carrack" else 1.0, 0.4
            rings = []
            for z in lin(z0, z1, 18):
                xa = H.aft_x(z)
                if xa is None: continue
                xa -= 0.04; c = cb + (ct - cb) * (z - z0) / (z1 - z0)
                rings.append([(xa, -0.10, z), (xa - c, -0.07, z), (xa - c, 0.07, z), (xa, 0.10, z)])
            loft(g, rings, mat=(KW, KW))
            self.rudder_rings = rings
        else:
            x = -5.7; hs = H.hbx(x, 1.0)
            top = Vector((x + 0.1, -(hs + 0.30), 2.4)); bot = Vector((x - 0.35, -(hs + 0.42), -1.45))
            cyl(g, top, bot, 0.09, n=8, mat=KW)
            d = (bot - top).normalized(); bl0 = top + d * ((top.z - 0.1) / -d.z)
            rings = []
            for p in (bl0, bot):
                rings.append([tuple(p + Vector(o)) for o in ((0.05, -0.04, 0), (-0.42, -0.04, 0), (-0.42, 0.04, 0), (0.05, 0.04, 0))])
            loft(g, rings, mat=(KW, KW))
            box(g, (x - 0.25, -(hs + 0.32), 0.85), (x + 0.25, -(hs - 0.05), 1.25), mat=(KW, KW))
        return g

    # ---- the rig (visual only)
    def rig(self):
        H, P = self.H, self.P
        g = Geo()
        masts = sorted(P["masts"], key=lambda m: -m["x"])
        bow_top = Vector((H.xend(H.zs(1.0), True), 0, H.zs(1.0) + P.get("stem_post", 0.3)))
        bs_tip = None
        if P.get("bowsprit"):
            Lb, ang, rb = P["bowsprit"]
            d = Vector((math.cos(math.radians(ang)), 0, math.sin(math.radians(ang))))
            p0 = Vector((H.xend(H.zs(1.0) - 0.4, True) - 1.6, 0, H.zs(1.0) - 0.4))
            bs_tip = p0 + d * Lb
            cyl(g, p0, bs_tip, rb, rb * 0.55, n=10)
            if P.get("spritsail"):
                c = bs_tip - d * 1.2 + Vector((0, 0, -0.4))
                self.square_yard(g, c, P["spritsail"], 0.12, 0.25)
        for i, m in enumerate(masts):
            x, top, r = m["x"], m["top"], m["r"]
            post = self.posts[P["masts"].index(m)]
            cyl(g, (x, 0, post), (x, 0, top), r, r * 0.5, n=12)
            for zz in lin(post + 1.0, top - 2.0, 4):
                rr = r - (r * 0.5) * (zz - post) / (top - post)
                cyl(g, (x, 0, zz), (x, 0, zz + 0.07), rr + 0.02, n=12, mat=IR)
            # the masthead's cap and a flag or pennant
            cyl(g, (x, 0, top), (x, 0, top + 0.15), r * 0.8, n=10)
            cyl(g, (x, 0, top + 0.15), (x, 0, top + 1.6), 0.04, 0.025, n=6)
            self.flag(g, Vector((x, 0, top + 1.5)), m["flag"])
            if m.get("plat"):
                zp, R = m["plat"]
                prof = [(r * 0.9, zp - 0.5), (R, zp - 0.05), (R + 0.06, zp + 0.9), (R - 0.06, zp + 0.9), (R - 0.06, zp + 0.08), (r * 0.9, zp + 0.08)]
                rings = [[(x + rr * math.cos(2 * math.pi * k / 16), rr * math.sin(2 * math.pi * k / 16), zz) for k in range(16)] for rr, zz in prof]
                loft(g, rings + [rings[0]], mat=KW, caps=(False, False), smooth=True)
            zat = (m["plat"][0] - 0.3) if m.get("plat") else top - 1.2
            if m["rig"] == "square":
                for (zy, Ly) in m["yards"]:
                    self.square_yard(g, Vector((x + r + 0.14, 0, zy)), Ly, 0.11 + Ly * 0.008, 0.16 + Ly * 0.008)
                    for sg in (-1, 1):
                        cyl(g, (x + r + 0.14, sg * Ly * 0.47, zy), (x, sg * r, min(top - 0.3, zy + 3.5)), 0.022, n=5, mat=RP)
                    cyl(g, (x + r + 0.14, 0, zy + 0.1), (x + r * 0.6, 0, min(top - 0.2, zy + 3.0)), 0.04, n=6, mat=RP)
            else:
                zy, Ly, ff = m["lateen"]
                a = math.radians(27)
                d = Vector((math.cos(a), 0, -math.sin(a))); up = Vector((math.sin(a), 0, math.cos(a)))
                pc = Vector((x + r + 0.12, 0, zy))
                pf, pa = pc + d * (Ly * ff), pc - d * (Ly * (1 - ff))
                ry = 0.09 + Ly * 0.006
                cylpath(g, [pf, pc, pa], [ry * 0.6, ry, ry * 0.5], n=10)
                self.sail_bundle(g, pf + d * -0.4, pa + d * 0.6, -up * (ry + 0.2), 0.20 + Ly * 0.005)
                cyl(g, pc, (x, 0, top - 0.4), 0.04, n=6, mat=RP)
                # (the tack's line to the deck forward)
                fz = self.deck + 1.0
                cyl(g, pf, (pf.x + 0.6, 0, max(fz, self.side_top(pf.x)[0] - 0.3)), 0.025, n=5, mat=RP)
            # shrouds to the sides, aft of the mast, with deadeyes, the chain wale, and ratlines
            n = m["shrouds"]
            for sg in (-1, 1):
                feet = []
                for k in range(n):
                    xc = x - 0.35 - 0.6 * k
                    zt, ys = self.side_top(xc)
                    foot = Vector((xc, sg * (ys + 0.30), zt - 0.45))
                    head = Vector((x, sg * r * 0.7, zat))
                    cyl(g, foot, head, 0.025, n=5, mat=RP)
                    cyl(g, foot + Vector((0, 0, -0.02)), foot + Vector((0, 0, 0.13)), 0.11, n=8, mat=KW)
                    cyl(g, foot + Vector((0, 0, -0.02)), foot + Vector((0, -sg * 0.05, -0.75)), 0.02, n=4, mat=IR)
                    feet.append((foot, head))
                xs_ = [f[0].x for f in feet]
                zt, ys = self.side_top(x - 0.35)
                ya, yb = sorted((sg * (ys - 0.02), sg * (ys + 0.40)))
                box(g, (min(xs_) - 0.35, ya, zt - 0.62), (max(xs_) + 0.35, yb, zt - 0.54), mat=(KW, KW))
                if m["ratlines"]:
                    for k in range(n - 1):
                        (f0, h0), (f1, h1) = feet[k], feet[k + 1]
                        zz = f0.z + 0.5
                        while zz < zat - 1.5:
                            t0 = (zz - f0.z) / (h0.z - f0.z); t1 = (zz - f1.z) / (h1.z - f1.z)
                            cyl(g, f0.lerp(h0, t0), f1.lerp(h1, t1), 0.013, n=4, mat=RP)
                            zz += 0.42
            # the stay forward: to the bowsprit, the stem's head, or the next mast forward
            if i == 0:
                tgt = bs_tip if bs_tip is not None else bow_top
            else:
                pm = masts[i - 1]
                tgt = Vector((pm["x"], 0, self.posts[P["masts"].index(pm)] + 0.4))
            cyl(g, (x + r * 0.6, 0, zat + 0.2), tgt, 0.035, n=6, mat=RP)
            if self.kind == "Knarr":
                cyl(g, (x - r * 0.6, 0, zat + 0.2), (H.xend(H.zs(-1.0), False) + 0.3, 0, H.zs(-1.0) - 0.1), 0.03, n=6, mat=RP)
        # the tiller (the stern rudder's), pintles, an anchor at the bow
        if P["rudder"] == "stern" and getattr(self, "rudder_rings", None):
            r0 = self.rudder_rings[-1][0]
            cyl(g, (r0[0] - 0.3, 0, r0[2] - 0.15), (r0[0] + 2.4, 0, r0[2] - 0.05), 0.07, 0.05, n=6)
            for rr in self.rudder_rings[2::5]:
                xa, _, z = rr[0]
                box(g, (xa - 0.18, -0.13, z), (xa + 0.22, 0.13, z + 0.08), mat=IR)
        elif P["rudder"] == "oar":
            hs = H.hbx(-5.7, 1.0)
            cyl(g, (-5.6, -(hs + 0.3), 2.25), (-5.6, -(hs - 1.1), 2.25), 0.045, n=6)
        if self.kind != "Knarr":
            zt, ys = self.side_top(H.L * 0.36)
            self.anchor(g, Vector((H.L * 0.36, -(ys + 0.35), zt - 0.9)), 1.2 + H.L * 0.04)
        return g

    def square_yard(self, g, c, Ly, ry, rs):
        pts = [c + Vector((0, Ly / 2 * t, 0)) for t in (-1, -0.5, 0, 0.5, 1)]
        cylpath(g, pts, [ry * 0.45, ry * 0.8, ry, ry * 0.8, ry * 0.45], n=10)
        self.sail_bundle(g, c + Vector((0, -Ly * 0.44, 0)), c + Vector((0, Ly * 0.44, 0)), Vector((0.06, 0, ry + rs * 0.75)), rs)

    def sail_bundle(self, g, a, b, off, rs):
        """a furled sail along a spar from a to b, lumpy, with rope gaskets between the bulges"""
        L = (b - a).length; n = max(8, int(L / 0.25))
        pts, rad = [], []
        for i in range(n + 1):
            t = i / n; e = abs(2 * t - 1)
            rr = rs * (0.82 + 0.18 * math.cos(t * L / 1.1 * 2 * math.pi)) * math.sqrt(max(0.05, 1 - e ** 4))
            pts.append(a.lerp(b, t) + off); rad.append(rr)
        cylpath(g, pts, rad, n=10, mat=SC)
        k = 1.1
        while k < L - 0.5:
            t = k / L; e = abs(2 * t - 1)
            rr = rs * 0.66 * math.sqrt(max(0.05, 1 - e ** 4)) + 0.02
            p = a.lerp(b, t) + off; d = (b - a).normalized()
            cyl(g, p - d * 0.04, p + d * 0.04, rr, n=8, mat=RP)
            k += 1.1

    def flag(self, g, p, kind):
        if not kind: return
        Lf, hf = (2.2, 1.3) if kind == "flag" else (5.5, 0.45)
        rings = []
        for i in range(13):
            t = i / 12; x = -Lf * t
            y = 0.18 * math.sin(t * math.pi * 2.2) * t
            h = hf if kind == "flag" else hf * (1 - 0.85 * t)
            rings.append([(p.x + x, y - 0.012, p.z), (p.x + x, y + 0.012, p.z), (p.x + x, y + 0.012, p.z - h), (p.x + x, y - 0.012, p.z - h)])
        loft(g, rings, mat=SC)

    def anchor(self, g, p, s):
        cyl(g, p, p + Vector((0, 0, -s)), 0.05 * s, n=6, mat=IR)
        for sg in (-1, 1):
            cylpath(g, [p + Vector((0, 0, -s)), p + Vector((sg * 0.3 * s, 0, -0.95 * s)), p + Vector((sg * 0.48 * s, 0, -0.62 * s))], [0.045 * s] * 3, n=6, mat=IR)
        cyl(g, p + Vector((0, -0.4 * s, -0.08 * s)), p + Vector((0, 0.4 * s, -0.08 * s)), 0.05 * s, n=6, mat=KW)
        cyl(g, p + Vector((0, 0, 0.05)), p + Vector((-0.6, 0.25, 0.9)), 0.03, n=5, mat=RP)


# ------------------------------------------------------------------------------------------------ measuring what was built
def ray(bvh, p, d, dist=200.0):
    r = bvh.ray_cast(Vector(p), Vector(d), dist)
    return r if r[0] is not None else None


def measure_stair(bvh, S):
    xh, dx, yc, zb, zt, run = S["x_head"], S["dir"], S["y"], S["z_bottom"], S["z_top"], S["run"]
    zs = []
    s = -0.3
    while s <= run + 0.5:
        x = xh + dx * s
        zf = zt + 0.3 if s <= run + 0.02 else zb + 0.3
        r = ray(bvh, (x, yc, zf), (0, 0, -1), 5.0)
        zs.append(r[0].z if r else None)
        s += 0.01
    risers = []
    prev = None
    for z in zs:
        if z is None: continue
        if prev is not None and abs(z - prev) > 0.01: risers.append(prev - z)
        prev = z
    up_ok = all(rr > 0 for rr in risers)
    N, r = S["risers"], S["riser"]
    # (the clear width at the middle tread, between its balustrades)
    k = N // 2; zt_k = zb + k * r; j = N - 1 - k; xm = xh + dx * (j + 0.5) * TREAD
    width = 0.0
    for sg in (-1, 1):
        d = 0.0
        while d < 1.5:
            rr = ray(bvh, (xm, yc + sg * d, zt_k + 0.3), (0, 0, -1), 3.0)
            if not rr or abs(rr[0].z - zt_k) > 0.03: break
            d += 0.005
        width += d
    # (headroom over every tread, and over the floor at its foot)
    head = []
    for k in range(1, N):
        j = N - 1 - k; zk_ = zb + k * r
        for f in (0.15, 0.5, 0.85):
            xx = xh + dx * (j + f) * TREAD
            rr = ray(bvh, (xx, yc, zk_ + 0.01), (0, 0, 1), 40.0)
            head.append(rr[3] + 0.01 if rr else float("inf"))
    for f in (0.2, 0.5):
        xx = xh + dx * (run + f)
        rr = ray(bvh, (xx, yc, zb + 0.01), (0, 0, 1), 40.0)
        head.append(rr[3] + 0.01 if rr else float("inf"))
    hmin = min(head)
    return dict(measured_risers=len(risers), max_riser_cm=round(max(risers) * 100, 1) if risers else None,
                min_riser_cm=round(min(risers) * 100, 1) if risers else None, all_up=up_ok,
                clear_width_cm=round(width * 100, 1), min_headroom_cm=("open" if hmin == float("inf") else round(hmin * 100, 1)))


def measure_hold(bvh, ship):
    H = ship.H; fl = ship.floor; ha, hb = ship.hold
    heads = []; n = 0
    x = ha + 0.4
    while x < hb - 0.4:
        y = -H.inner(x, fl)
        while y < H.inner(x, fl):
            r = ray(bvh, (x, y, fl + 1.0), (0, 0, -1), 1.5)
            if r and abs(r[0].z - fl) < 0.02:
                # (room for her capsule: 35 cm clear all round at her shins, waist and head)
                clear = min((ray(bvh, (x, y, fl + hz), d, 0.4) or (0, 0, 0, 0.4))[3] for d in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0)) for hz in (0.2, 1.0, 1.7))
                if clear >= 0.35:
                    u = ray(bvh, (x, y, fl + 0.01), (0, 0, 1), 40.0)
                    if u and not (ship.hatch[0] <= x <= ship.hatch[1] and ship.hatch[2] <= y <= ship.hatch[3]):
                        heads.append(u[3] + 0.01)
                    n += 1
            y += 0.25
        x += 0.25
    heads.sort()
    return dict(floor_points=n, floor_area_m2=round(n * 0.0625, 1), min_headroom_cm=round(heads[0] * 100, 1) if heads else None,
                median_headroom_cm=round(heads[len(heads) // 2] * 100, 1) if heads else None, length_m=round(hb - ha, 2))


def flood(bvh, ship, step=0.10):
    """where she can walk: a flood fill over a 10 cm grid from the main deck's middle, a cell standable where the ground under
    it (cast down from a step over the cell she comes from) is no more than a step up or down, its slope walkable (44 degrees)
    and 180 cm clear over it. Each neighbour she cannot enter is told: a drop (ground more than a step down: overboard when there
    is none, or none above the water), or a barrier (its top measured from above; a rail where a drop lies beyond it)."""
    from collections import deque
    H = ship.H; z0 = ship.deck
    def ground(x, y, zref):
        r = ray(bvh, (x, y, zref + 0.46), (0, 0, -1), 60.0)
        return (r[0].z, r[1].z) if r else (None, None)
    def clear(x, y, z): return ray(bvh, (x, y, z + 0.02), (0, 0, 1), 1.8) is None
    sx = (ship.cav[0] + ship.cav[1]) / 2 if not ship.hatch else ship.hatch[0] - 1.0
    for dx in (0.0, 0.5, -0.5, 1.0, -1.0, 1.5, -1.5):
        zz, nz = ground(sx + dx, 0.6, z0)
        if zz is not None and abs(zz - z0) < 0.03 and clear(sx + dx, 0.6, zz): sx += dx; break
    seen = {}; q = deque()
    OX, OY = 0.0137, 0.0291                  # (the grid off the geometry's round numbers: no cell on a face)
    k0 = (round((sx - OX) / step), round((0.6 - OY) / step), round(zz * 50)); seen[k0] = zz; q.append(k0)
    drops, rails, outside = [], [], []
    while q:
        i, j, kz = q.popleft(); x, y, z = i * step + OX, j * step + OY, seen[(i, j, kz)]
        if abs(y) > H.hbx(x, z + 0.3) + 0.05 and abs(y) > H.hbx(x, z - 0.3) + 0.05: outside.append((round(x, 1), round(-y, 1), round(z, 2)))
        for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            xn, yn = (i + di) * step + OX, (j + dj) * step + OY
            # (anything in the way over a step's height, between the cells: thin rails and balustrades too)
            xs_, ys_ = x - di * 0.03, y - dj * 0.03
            hit = None
            for hz in (0.5, 0.75, 0.97, 1.25, 1.6):
                hit = ray(bvh, (xs_, ys_, z + hz), (di, dj, 0), step + 0.1)
                if hit: break
            zn, nz = (None, None) if hit else ground(xn, yn, z)
            if not hit and (zn is None or zn < z - 0.45):
                drops.append((xn, yn, z, None if zn is None else zn))
                if os.environ.get("SHIPS21_DEBUG") and not (ship.P["gap"][0] - 0.5 <= xn <= ship.P["gap"][1] + 0.5):
                    print("SHIPS21 DEBUG drop", ship.kind, "cell", (round(x, 2), round(y, 2), round(z, 2)), "to", (round(xn, 2), round(yn, 2)), zn)
                continue
            if hit or nz < 0.72 or not clear(xn, yn, zn):
                # (a barrier: its top, and whether a drop lies beyond it within a metre; not measured under a deck, where the
                # walls are the hold's or a cabin's)
                if ray(bvh, (x, y, z + 0.02), (0, 0, 1), 2.6) or abs(y) > H.inner(x, z + 0.5) + 0.02: continue
                # (only walking into the barrier, not along it: its face turned against her way)
                fn = hit[1] if hit else (ray(bvh, (xn, yn, z + 0.46), (0, 0, -1), 60.0) or (None, Vector((0, 0, 1))))[1]
                if fn.x * di + fn.y * dj > -0.3: continue
                top = -99.0; beyond = False
                bx, by = (hit[0].x, hit[0].y) if hit else (xn, yn)
                for e in range(0, 34):
                    xb, yb = bx + di * (0.01 + e * 0.03), by + dj * (0.01 + e * 0.03)
                    t = ray(bvh, (xb, yb, z + 2.4), (0, 0, -1), 60.0)
                    if t is None or t[0].z < z - 0.45: beyond = True; break
                    top = max(top, t[0].z)
                if beyond and 0.1 < top - z < 2.0:
                    rails.append((top - z, bx, by, z))
                    if top - z < 0.9 and os.environ.get("SHIPS21_DEBUG"):
                        print("SHIPS21 DEBUG low rail", ship.kind, "cell", (round(x, 2), round(y, 2), round(z, 2)), "dir", (di, dj),
                              "hit", (round(bx, 2), round(by, 2)), "top", round(top, 2), "e", e, "knee" if hit else "ground", zn, nz)
                continue
            kn = (i + di, j + dj, round(zn * 50))
            if kn not in seen: seen[kn] = zn; q.append(kn)
    return seen, drops, rails, outside


def walk_report(ship, seen, drops, rails, outside, step=0.10):
    H = ship.H
    levels = {}
    for (i, j, kz), z in seen.items():
        levels.setdefault(round(z, 1), 0); levels[round(z, 1)] += 1
    want = [("main" if ship.floor is not None else "well", ship.deck)] + [(d["name"], d["z"]) for d in ship.decks[1:]]
    if ship.floor is not None: want.append(("hold", ship.floor))
    reached = {n: any(abs(z - zz) < 0.03 for zz in seen.values()) for n, zz in want}
    over, inner = {}, {}
    for x, y, z, zn in drops:
        if zn is None or abs(y) > H.hbx(x, z - 0.05) + 0.02: over.setdefault((round(x * 2) / 2, 1 if y < 0 else -1), round(z, 2))
        else: inner.setdefault((round(x * 2) / 2, round(y * 2) / 2, round(z, 2)), round(z - zn, 2))
    g0, g1 = ship.P["gap"]
    over_bad = sorted(k for k in over if not (g0 - 0.5 <= k[0] <= g1 + 0.5))
    rmin = min(rails) if rails else None
    low = sorted(set((round(x, 1), round(-y, 1), round(z, 2), round(h, 2)) for h, x, y, z in rails if h < 0.9))
    return dict(area_m2_by_level={str(k): round(v * step * step, 1) for k, v in sorted(levels.items())}, reached=reached,
                overboard_edges_ue_cm=[[x * 100, s * 100] for x, s in sorted(over)], overboard_outside_gangways=len(over_bad),
                inner_drops=len(inner), inner_drop_max_cm=round(max(inner.values()) * 100, 1) if inner else 0,
                inner_drops_at_ue_cm=sorted(set((round(x * 100), round(-y * 100), round(z * 100)) for (x, y, z) in inner))[:12],
                rails=len(rails), min_rail_cm=round(rmin[0] * 100, 1) if rmin else None,
                min_rail_at_ue_cm=[round(rmin[1] * 100), round(-rmin[2] * 100), round(rmin[3] * 100)] if rmin else None,
                rails_under_90cm=len(low), rails_under_90_at=low[:10], cells_outside_hull=len(outside), outside_at=outside[:8])


# ------------------------------------------------------------------------------------------------ preview pictures
def setup_render():
    SCN.render.engine = "BLENDER_WORKBENCH"
    sh = SCN.display.shading
    sh.light = "STUDIO"; sh.color_type = "TEXTURE"; sh.show_cavity = True; sh.cavity_type = "BOTH"
    sh.show_object_outline = True; sh.object_outline_color = (0.05, 0.04, 0.03)
    SCN.render.resolution_x, SCN.render.resolution_y = 1600, 900
    SCN.render.film_transparent = False
    w = bpy.data.worlds.new("W"); w.color = (0.62, 0.70, 0.78); SCN.world = w
    sh.show_shadows = False
    preview_materials()


PMATS = {}


def preview_materials():
    """the pictures' materials: plank lines on Hull_Wood (a strake every 1/6 UV: 33 cm) and Deck_Wood (every 0.125: 25 cm),
    butt joints staggered, each plank its own tint; the other slots their colours. Never exported."""
    import random
    rnd = random.Random(21)
    for s, rows in (("Hull_Wood", PLANK_ROWS), ("Deck_Wood", 8)):
        n = 512; img = bpy.data.images.new("P_" + s, n, n)
        base = PREVIEW_COL[s]; px = [0.0] * (n * n * 4)
        rh = n // rows
        for r in range(rows):
            tint = 0.86 + 0.22 * rnd.random(); butt = rnd.randrange(n)
            for yy in range(r * rh, (r + 1) * rh):
                edge = yy - r * rh < 3
                for xx in range(n):
                    k = 0.45 if edge or abs(xx - butt) < 2 else tint * (0.96 + 0.04 * math.sin(xx * 0.09 + r))
                    i = (yy * n + xx) * 4
                    px[i:i + 4] = [base[0] * k, base[1] * k, base[2] * k, 1.0]
        img.pixels = px
        m = bpy.data.materials.new("PV_" + s); m.use_nodes = True
        nt = m.node_tree; tex = nt.nodes.new("ShaderNodeTexImage"); tex.image = img
        bsdf = nt.nodes.get("Principled BSDF")
        if bsdf: nt.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
        nt.nodes.active = tex; m.diffuse_color = base + (1.0,)
        PMATS[s] = m
    for s in SLOTS:
        if s not in PMATS: PMATS[s] = MATS[s]


def swap_materials(obs, to_preview):
    for o in obs:
        for i, s in enumerate(SLOTS):
            o.data.materials[i] = PMATS[s] if to_preview else MATS[s]


def camera(name, loc, tgt, lens=35, ortho=None, clip=(0.1, 2000)):
    cd = bpy.data.cameras.new(name); cam = bpy.data.objects.new(name, cd); SCN.collection.objects.link(cam)
    cam.location = loc
    d = Vector(tgt) - Vector(loc)
    cam.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    cd.lens = lens; cd.clip_start, cd.clip_end = clip
    if ortho: cd.type = "ORTHO"; cd.ortho_scale = ortho
    return cam


def shoot(cam, path, hide=()):
    for o in hide: o.hide_render = True
    SCN.camera = cam; SCN.render.filepath = path
    bpy.ops.render.render(write_still=True)
    for o in hide: o.hide_render = False
    bpy.data.objects.remove(cam, do_unlink=True)


def previews(ship, hull_ob, rig_ob):
    kind = ship.kind
    pv = os.path.join(OUT, "preview")
    swap_materials((hull_ob, rig_ob), True)
    lo = Vector([min(v.co[i] for o in (hull_ob, rig_ob) for v in o.data.vertices) for i in range(3)])
    hi = Vector([max(v.co[i] for o in (hull_ob, rig_ob) for v in o.data.vertices) for i in range(3)])
    c = (lo + hi) / 2; w = hi.x - lo.x; h = hi.z - lo.z
    water = bpy.data.objects.get("Water")
    # side, from starboard, the whole ship out of the water
    water.hide_render = True
    sc_ = max(w * 1.08, h * 1.08 * 16 / 9)
    shoot(camera("cs", (c.x, -120, c.z), (c.x, 0, c.z), ortho=sc_), os.path.join(pv, kind + "_side.png"))
    # section along the centreline: a copy of the hull cut at y 0, its port half taken away, the cut faces filled dark (Iron's
    # colour); seen from port, the bow on the left
    hl = Vector([min(v.co[i] for v in hull_ob.data.vertices) for i in range(3)]); hh = Vector([max(v.co[i] for v in hull_ob.data.vertices) for i in range(3)])
    hc = (hl + hh) / 2; hw_ = hh.x - hl.x; hh_ = hh.z - hl.z
    bm = bmesh.new(); bm.from_mesh(hull_ob.data)
    bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(0, 0.0005, 0), plane_no=(0, 1, 0), clear_outer=True)
    nf = bmesh.ops.holes_fill(bm, edges=[e for e in bm.edges if e.is_boundary], sides=0)
    for f in nf["faces"]:
        f.material_index = IR; f.normal_update()
        if f.normal.y < 0: f.normal_flip()
    sme = bpy.data.meshes.new("sec"); bm.to_mesh(sme); bm.free()
    for s_ in SLOTS: sme.materials.append(PMATS[s_])
    sob = bpy.data.objects.new("sec", sme); SCN.collection.objects.link(sob)
    shoot(camera("cx", (hc.x, 120, hc.z), (hc.x, 0, hc.z), ortho=max(hw_ * 1.06, hh_ * 1.1 * 16 / 9)),
          os.path.join(pv, kind + "_section.png"), hide=(rig_ob, hull_ob))
    bpy.data.objects.remove(sob, do_unlink=True)
    # from straight above, the hull alone (the bow on the right)
    shoot(camera("ct", (hc.x, 0, 80), (hc.x, 0, 0), ortho=hw_ * 1.06), os.path.join(pv, kind + "_top.png"), hide=(rig_ob,))
    water.hide_render = False
    # three-quarter from above, bow and starboard, on the water
    R = math.hypot(w, h) * 1.0
    shoot(camera("c3", (c.x + 0.55 * R, -0.95 * R, c.z + 0.40 * R), (c.x, 0, c.z - 0.08 * h), lens=35),
          os.path.join(pv, kind + "_three_quarter.png"))
    # down into the hold through the hatch (or into the knarr's well)
    if ship.hatch:
        x0, x1, y0, y1 = ship.hatch; dr = ship.P["hatch"]["dir"]
        xh = x0 if dr > 0 else x1
        cam = camera("ch", (xh - dr * 0.9, 0.5, ship.deck + 4.2), (x1 if dr > 0 else x0, 0, ship.floor), lens=20)
    else:
        cam = camera("ch", (2.8, 1.6, 4.6), (-1.0, 0, ship.deck), lens=24)
    shoot(cam, os.path.join(pv, kind + "_hold.png"), hide=(rig_ob, water))
    # inside the hold, from its after end looking forward at eye height
    if ship.hold:
        ha, hb = ship.hold
        cam = camera("ci", (ha + 0.5, -0.6, ship.floor + 1.65), (hb, 0.3, ship.floor + 1.0), lens=18)
    else:
        cam = camera("ci", (-4.0, 0.0, ship.deck + 1.65), (4.0, 0, ship.deck + 1.0), lens=20)
    shoot(cam, os.path.join(pv, kind + "_hold_inside.png"), hide=(rig_ob, water))
    swap_materials((hull_ob, rig_ob), False)


# ------------------------------------------------------------------------------------------------ export
def export_cm(ob, path):
    """a copy scaled to centimetres (the scene's scale_length 0.01), written as an FBX with Unreal's axes (Blender -Y forward,
    Z up: Unreal reads (x, -y, z))"""
    me = ob.data.copy(); me.transform(Matrix.Scale(100.0, 4))
    cp = bpy.data.objects.new(ob.name + "_cm", me)
    SCN.collection.objects.link(cp)
    old = ob.name; ob.name = old + "_m"; cp.name = old
    for o in SCN.objects: o.select_set(False)
    cp.select_set(True); bpy.context.view_layer.objects.active = cp
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={"MESH"}, apply_unit_scale=True, global_scale=1.0,
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False)
    bpy.data.objects.remove(cp, do_unlink=True); ob.name = old


def ue_bounds(ob):
    vs = [v.co for v in ob.data.vertices]
    lo = [min(v[i] for v in vs) for i in range(3)]; hi = [max(v[i] for v in vs) for i in range(3)]
    return {"min": [round(lo[0] * 100, 1), round(-hi[1] * 100, 1), round(lo[2] * 100, 1)],
            "max": [round(hi[0] * 100, 1), round(-lo[1] * 100, 1), round(hi[2] * 100, 1)]}


def join_meshes(name, meshes):
    bm = bmesh.new()
    for me in meshes: bm.from_mesh(me)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for s in SLOTS: me.materials.append(MATS[s])
    ob = bpy.data.objects.new(name, me); SCN.collection.objects.link(ob)
    return ob


def build(kind):
    P = SHIPS[kind]; ship = Ship(kind, P)
    me_hull = ship.hull()
    pg = ship.parts()
    parts_ob = build_object(pg, kind + "_parts")
    hull_ob = join_meshes(kind + "_Hull", [me_hull, parts_ob.data])
    bpy.data.objects.remove(parts_ob, do_unlink=True)
    rig_ob = build_object(ship.rig(), kind + "_Rig")
    # ---- measure
    bm = bmesh.new(); bm.from_mesh(hull_ob.data); bvh = BVHTree.FromBMesh(bm); bm.free()
    rep = dict(stairs=[], decks=[])
    for S in ship.stairs:
        m = measure_stair(bvh, S)
        rep["stairs"].append(dict(name=S["name"], risers=S["risers"], riser_cm=round(S["riser"] * 100, 1), tread_cm=round(TREAD * 100, 1),
                                  run_cm=round(S["run"] * 100, 1), head_ue_cm=[round(S["x_head"] * 100), round(-S["y"] * 100), round(S["z_top"] * 100)],
                                  foot_ue_cm=[round((S["x_head"] + S["dir"] * S["run"]) * 100), round(-S["y"] * 100), round(S["z_bottom"] * 100)], **m))
        print("SHIPS21", kind, "stair", S["name"], rep["stairs"][-1])
    if ship.hold:
        rep["hold"] = measure_hold(bvh, ship); print("SHIPS21", kind, "hold", rep["hold"])
    seen, drops, rails, outside = flood(bvh, ship)
    rep["walk"] = walk_report(ship, seen, drops, rails, outside); print("SHIPS21", kind, "walk", rep["walk"])
    rep.pop("decks")
    doors = []
    for d in ship.doors:
        # (the doorway measured: the clear width between its posts at waist height, the clear height over its sill)
        x = d["x"] + d["dr"] * WALL_T / 2; zc = d["z"] + 1.0
        w = sum((ray(bvh, (x, d["y"], zc), (0, sg, 0), 5.0) or (0, 0, 0, 5.0))[3] for sg in (-1, 1))
        u = ray(bvh, (x, d["y"], d["z"] + 0.01), (0, 0, 1), 10.0)
        doors.append(dict(castle=d["name"], ue_cm=[round(d["x"] * 100), round(-d["y"] * 100), round(d["z"] * 100)],
                          width_cm=round(w * 100, 1), height_cm=round((u[3] + 0.01) * 100, 1) if u else None))
        print("SHIPS21", kind, "door", doors[-1])
    # ---- the record
    hb = ue_bounds(hull_ob)
    g0, g1 = P["gap"]; xc = (g0 + g1) / 2
    yl = ship.H.hbx(xc, ship.deck)
    land = {"starboard": [round(xc * 100, 1), round(yl * 100, 1), round(ship.deck * 100, 1)], "port": [round(xc * 100, 1), round(-yl * 100, 1), round(ship.deck * 100, 1)]}
    H = ship.H
    beam = 2 * max(H.hbx(x, z) for x in lin(-H.L / 2, H.L / 2, 141) for z in lin(-H.T, ship.maxsheer, 31))
    rec = dict(length_cm=round(hb["max"][0] - hb["min"][0], 1), beam_cm=round(beam * 100, 1),
               hull_length_at_sheer_cm=round(H.L * 100, 1), keel_depth_cm=round(H.T * 100, 1),
               draught_cm=round(-hb["min"][2], 1), deck_heights_cm={d["name"]: round(d["z"] * 100, 1) for d in ship.decks},
               hold_floor_cm=round(ship.floor * 100, 1) if ship.floor is not None else None,
               hold_x_cm=[round(ship.hold[0] * 100), round(ship.hold[1] * 100)] if ship.hold else None,
               hatch_ue_cm=[round(ship.hatch[0] * 100), round(-ship.hatch[3] * 100), round(ship.hatch[1] * 100), round(-ship.hatch[2] * 100)] if ship.hatch else None,
               gangway_landings_cm=land, gangway_gap_x_cm=[round(g0 * 100), round(g1 * 100)], gangway_gap_width_cm=round((g1 - g0) * 100),
               doors=doors, strakes_a_side=H.NS if P.get("lap", 0) > 0 else None,
               hull_uv="Hull_Wood planks 33 cm: 6 rows a UV unit along the girth (clinker: one strake a row), 1 UV unit = 2 m",
               masts_x_cm=[round(m["x"] * 100) for m in P["masts"]],
               hull_bounds_cm=hb, rig_bounds_cm=ue_bounds(rig_ob), hull_triangles=sum(len(p.vertices) - 2 for p in hull_ob.data.polygons),
               rig_triangles=sum(len(p.vertices) - 2 for p in rig_ob.data.polygons), deck_camber_cm=0, **rep)
    if RENDER: previews(ship, hull_ob, rig_ob)
    export_cm(hull_ob, os.path.join(OUT, kind + "_Hull.fbx"))
    export_cm(rig_ob, os.path.join(OUT, kind + "_Rig.fbx"))
    for o in (hull_ob, rig_ob): bpy.data.objects.remove(o, do_unlink=True)
    print("SHIPS21", kind, "done", {k: rec[k] for k in ("length_cm", "beam_cm", "draught_cm", "deck_heights_cm", "hold_floor_cm", "gangway_landings_cm", "hull_triangles", "rig_triangles")})
    return rec


def gangplank():
    g = Geo()
    box(g, (0, -0.5, 0), (6.0, 0.5, 0.08), mat=(DW, DW))
    x = 0.3
    while x < 5.75:
        box(g, (x - 0.025, -0.45, 0.08), (x + 0.025, 0.45, 0.11), mat=(KW, KW)); x += 0.4
    ob = build_object(g, "Gangplank")
    export_cm(ob, os.path.join(OUT, "Gangplank.fbx"))
    b = ue_bounds(ob); bpy.data.objects.remove(ob, do_unlink=True)
    return dict(length_cm=600, width_cm=100, thickness_cm=8, cleat_height_cm=3, cleat_spacing_cm=40,
                origin="its pier end, mid width, on the plank's underside (z 0); along +X", bounds_cm=b)


if RENDER:
    setup_render()
    wme = bpy.data.meshes.new("Water"); wb = bmesh.new()
    vs = [wb.verts.new(p) for p in ((-150, -150, 0), (150, -150, 0), (150, 150, 0), (-150, 150, 0))]; wb.faces.new(vs); wb.to_mesh(wme); wb.free()
    wm = bpy.data.materials.new("WaterPreview"); wm.diffuse_color = (0.18, 0.30, 0.36, 1.0); wme.materials.append(wm)
    SCN.collection.objects.link(bpy.data.objects.new("Water", wme))

jpath = os.path.join(OUT, "ships21.json")
data = json.load(open(jpath)) if os.path.exists(jpath) and ONLY else {}
data.setdefault("ships", {})
data["units"] = "cm; Unreal axes (x toward the bow, y to starboard, z up); origin on the waterline amidships on the centreline"
for kind in ORDER:
    if ONLY and kind not in ONLY: continue
    data["ships"][kind] = build(kind)
data["gangplank"] = gangplank()
json.dump(data, open(jpath, "w"), indent=1)
print("SHIPS21 written", jpath)

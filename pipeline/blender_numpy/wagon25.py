"""The covered wagon (the user's list of 2026-12-07, docs/improvements25.txt; its plan docs/improvements25_plan.md, PR 6): "create a
covered wagon model driven by an NPC and pulled by two horses. the covered wagon model should be created in blender, textured, rigged
and animated, then imported into the game". Nothing of the kind is in the project's packs (list 24's ox cart is the town's two-wheeled
Town.Cart). Made here from shapes, by script.

The wagon (cm, facing +X, standing on z 0, its bed's middle over the origin; UE = Blender (x, -y, z)):
  running gear  four spoked wheels with iron tyres (the rear 66 cm in radius with 14 spokes, the front 54 with 12), their hubs with
                iron bands, two axles, the bolsters; painted red, worn to the wood
  bed           a boat-shaped box (its sides' top rising toward the ends, the end boards leaning out), painted blue, worn; iron straps
  bonnet        six hoops (bows) over the bed and a canvas over them, sagging between the bows, gathered (puckered) at both ends:
                the back closed to a small opening, the front open over the driver
  seat          a bench across the front (its top 45 cm over the footboard: the driver's clips are seated at 45 cm), a back board,
                the footboard and a dash before it
  draught       the tongue (a pole from the front axle forward between the two horses), the doubletree across it and a singletree at
                each end (the traces' ends), the neck yoke at its tip; all turning with the front axle
Rig (one bone a part, rigid): root (the ground under the bed's middle), body (the bed, the rear axle, the bonnet, the seat), axle_f
  (the front axle at its king pin: the front wheels, the tongue, the trees; it steers about z), wheel_fl / wheel_fr (children of
  axle_f), wheel_rl / wheel_rr (children of body), each wheel's mark bone at its rim's top (wheel_<w>_mark: no skin; the game's test
  reads it to measure the roll). The game drives the bones (a poseable mesh): each wheel turned by the distance its hub went over its
  radius, the front axle toward the horses.
The collar (a static mesh of its own, SM_W25_Collar): a horse's draught collar, a padded leather ring round the neck (its opening 28 x
  60 cm, the stage scales it to the pack's horse's neck as measured) with two hames and their hooks for the traces; its axis +X (the
  way the horse pulls), its top +Z.
Textures (procedural, tileable, 512 px; one material a kind): T_W25_Wood (bare, weathered planks), T_W25_Blue (the bed's worn blue
  paint), T_W25_Red (the running gear's worn red paint), T_W25_Iron (tyres, straps, bands: dark, rusted), T_W25_Canvas (woven,
  stained), T_W25_Leather (the collar). Every face's UVs laid by its own part (planks along a board's length), in cm over the tile.
Writes into out_dir: SK_W25_Wagon.fbx (the armature named Armature, so Unreal takes root as the first bone; no takes: the bones are
  driven in code), SM_W25_Collar.fbx, the T_W25_*.png; its measures into wagon25.json beside out_dir (wheel radii and hubs, the
  axles' places, the seat point and footboard, the singletrees' ends and the neck yoke, the boxes for collision, the collar's opening
  and hooks, the triangles); then reads both FBX back and checks their bones and triangles. With --render <dir>: pictures from the
  side, front, back, three-quarters, above, the front axle steered 25 degrees with the wheels turned, the collar, a seated figure for
  scale, and a sheet of them.
Blender: -b -P pipeline/blender_numpy/wagon25.py -- claude_ue5/SourceArt/list25/wagon25 [--render <dir>]"""
import json, math, os, sys, time
import bpy
import numpy as np
from mathutils import Matrix, Vector, Quaternion

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = os.path.abspath(argv[0]) if argv and not argv[0].startswith("-") else os.path.abspath("wagon25")
RENDER = os.path.abspath(argv[argv.index("--render") + 1]) if "--render" in argv else None
JSON_OUT = os.path.join(os.path.dirname(OUT), "wagon25.json")
TEX = 512


def log(*a): print("W25", *a, flush=True)


# ================================================================================================ the wagon's numbers (cm)
R_REAR, R_FRONT = 66.0, 54.0                  # the wheels' radii (over the tyre)
X_REAR, X_FRONT = -118.0, 112.0               # the axles (the front one's king pin)
TRACK = 78.0                                  # each wheel's middle plane off the centre line
TYRE_W, FELLOE_D, TYRE_T = 7.5, 8.0, 2.0      # the tyre's width, the felloe's depth (radial) and the tyre's thickness
HUB_R, HUB_IN, HUB_OUT = 11.0, 16.0, 10.0     # the hub's radius, how far it reaches in and out of the wheel's plane
SPOKES_REAR, SPOKES_FRONT = 14, 12
BED_X0, BED_X1 = -175.0, 165.0                # the bed's floor, front to back
BED_HALF = 55.0                               # the bed's outer half width (its boards 3 cm)
BED_BOTTOM, BED_FLOOR = 87.0, 92.0            # the floor's underside and top
SIDE_TOP = 142.0                              # the sides' top at the middle (rising 12 cm toward the ends)
END_LEAN = 16.0                               # the end boards lean out this far at their top
BOWS_X = [-168.0, -102.0, -36.0, 30.0, 96.0, 140.0]   # the hoops (the end ones leaning out with the canvas)
APEX = 268.0                                  # the bonnet's top
FOOT_X0, FOOT_X1, FOOT_Z = 172.0, 226.0, 112.0     # the footboard (its top: the driver's feet, and her root)
SEAT_X0, SEAT_X1 = 146.0, 178.0               # the bench's depth (its top 45 cm over the footboard)
SEAT_Z = FOOT_Z + 45.0
SEAT_AT_X = 164.0                             # the seat point: where her buttocks rest (the clip's seat 2.7 cm before her root)
TONGUE_TIP_X, TONGUE_TIP_Z = 470.0, 98.0      # the tongue's tip (the neck yoke)
DOUBLETREE_X = 236.0                          # the doubletree across the tongue; a singletree at each end
SINGLE_Y, SINGLE_HALF = 52.0, 36.0            # the singletrees' middles off the centre line, their half length
TREE_Z = 64.0
COLLAR_HW, COLLAR_HH = 14.0, 30.0             # the collar's opening (half width, half height) before the stage fits it


# ================================================================================================ textures (tileable: integer frequencies)
def tnoise(u, v, seed, n=10, fmax=6, amp_fall=0.9):
    """smooth tileable noise over the unit square: cosines of integer frequencies in random ways, about unit spread"""
    rng = np.random.default_rng(seed); out = np.zeros_like(u)
    for k in range(n):
        a, b = rng.integers(-fmax, fmax + 1, 2)
        if a == 0 and b == 0: a = 1
        ph = rng.uniform(0, 2 * math.pi); w = amp_fall ** k
        out += w * np.cos(2 * math.pi * (a * u + b * v) + ph)
    return out / max(np.std(out), 1e-6)


def hexc(h): return np.array([int(h[i:i + 2], 16) / 255.0 for i in (1, 3, 5)])


def planks(u, v, seed, n_planks=4):
    """planks along u: each its own shade and grain, dark seams between; returns (shade, seam)"""
    rng = np.random.default_rng(seed)
    pv = v * n_planks; k = np.floor(pv).astype(int) % n_planks; f = pv - np.floor(pv)
    shade = np.array([rng.uniform(-0.12, 0.12) for _ in range(n_planks)])[k]
    off = np.array([rng.uniform(0, 1) for _ in range(n_planks)])[k]
    # (the grain: long streaks along the plank, wandering a little)
    wob = 0.04 * tnoise(u, v, seed + 1, 6, 3)
    g = 0.5 * np.sin(2 * math.pi * (11 * (v + wob) + off * 7)) + 0.3 * np.sin(2 * math.pi * (29 * (v + 0.5 * wob) + off * 3))
    g += 0.35 * tnoise(u * 1.0, v, seed + 2, 8, 4)
    seam = np.clip(1.0 - np.minimum(f, 1.0 - f) / 0.018, 0.0, 1.0)
    return shade + 0.06 * g, seam


def tex_wood(u, v):
    s, seam = planks(u, v, 11)
    c = hexc("#8C6C4C")[None, None, :] * (1.0 + s[..., None])
    c = c * (1.0 - 0.55 * seam[..., None])
    return np.clip(c * (1.0 + 0.05 * tnoise(u, v, 12, 8, 6)[..., None]), 0, 1)


def worn_paint(u, v, paint, seed):
    s, seam = planks(u, v, seed)
    wood = hexc("#7E6246")[None, None, :] * (1.0 + s[..., None])
    p = hexc(paint)[None, None, :] * (1.0 + 0.5 * s[..., None]) * (1.0 + 0.06 * tnoise(u, v, seed + 5, 10, 8)[..., None])
    wear = tnoise(u, v, seed + 3, 12, 7) + 0.6 * tnoise(u, v, seed + 4, 10, 16)
    m = np.clip((wear - 1.0) / 0.4, 0.0, 1.0)[..., None]                  # (the paint worn off to the wood here and there)
    c = p * (1.0 - m) + wood * m
    return np.clip(c * (1.0 - 0.5 * seam[..., None]), 0, 1)


def tex_iron(u, v):
    base = hexc("#3B3936")[None, None, :] * (1.0 + 0.08 * tnoise(u, v, 21, 10, 8)[..., None])
    rust = hexc("#6E4429")[None, None, :]
    m = np.clip((tnoise(u, v, 22, 12, 6) + 0.5 * tnoise(u, v, 23, 10, 14) - 0.8) / 0.7, 0, 1)[..., None]
    return np.clip(base * (1 - m) + rust * m * (1.0 + 0.1 * tnoise(u, v, 24, 8, 12)[..., None]), 0, 1)


def tex_canvas(u, v):
    base = hexc("#DDD4BD")[None, None, :]
    weave = 0.035 * np.sign(np.sin(2 * math.pi * 96 * u)) * np.sign(np.sin(2 * math.pi * 96 * v))
    stain = np.clip(tnoise(u, v, 31, 12, 4) - 0.6, 0, None) * 0.10 + np.clip(tnoise(u, v, 32, 10, 9) - 1.2, 0, None) * 0.12
    c = base * (1.0 + weave[..., None] - stain[..., None]) * (1.0 + 0.03 * tnoise(u, v, 33, 8, 20)[..., None])
    return np.clip(c * np.array([1.0, 0.985, 0.95])[None, None, :], 0, 1)


def tex_leather(u, v):
    base = hexc("#4E3020")[None, None, :]
    n = 0.10 * tnoise(u, v, 41, 12, 10) + 0.05 * tnoise(u, v, 42, 10, 30)
    stitch = (np.abs(((v * 8) % 1.0) - 0.5) < 0.02) & (((u * 40) % 1.0) < 0.55)
    c = base * (1.0 + n[..., None]) * (1.0 - 0.35 * stitch[..., None])
    return np.clip(c, 0, 1)


MATS = {"Wood": (tex_wood, 110.0), "Blue": (lambda u, v: worn_paint(u, v, "#45698C", 51), 110.0),
        "Red": (lambda u, v: worn_paint(u, v, "#8E3A26", 61), 80.0), "Iron": (tex_iron, 60.0),
        "Canvas": (tex_canvas, 160.0), "Leather": (tex_leather, 50.0)}
MAT_I = {k: i for i, k in enumerate(MATS)}


def make_textures():
    """each kind's texture (a PNG in out_dir) and its Blender material (an image texture on the base colour)"""
    out = {}
    g = (np.arange(TEX) + 0.5) / TEX; U, V = np.meshgrid(g, g)
    for name, (fn, tile) in MATS.items():
        img = fn(U, V).astype(np.float32)
        p = os.path.join(OUT, f"T_W25_{name}.png")
        im = bpy.data.images.new(f"T_W25_{name}", TEX, TEX, alpha=True)
        px = np.ones((TEX, TEX, 4), np.float32); px[:, :, :3] = img
        im.pixels.foreach_set(px.ravel()); im.filepath_raw = p; im.file_format = 'PNG'; im.save()
        m = bpy.data.materials.new(f"M_W25_{name}")
        try:
            if m.node_tree is None: m.use_nodes = True
        except Exception: pass
        nt = m.node_tree; bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
        tx = nt.nodes.new("ShaderNodeTexImage"); tx.image = im
        nt.links.new(tx.outputs["Color"], bsdf.inputs["Base Color"]); bsdf.inputs["Roughness"].default_value = 0.8
        nt.nodes.active = tx
        out[name] = {"mat": m, "file": os.path.basename(p), "tile_cm": tile, "mean_rgb": [round(float(x), 3) for x in img.reshape(-1, 3).mean(0)]}
        log("texture", name, p, out[name]["mean_rgb"])
    return out


# ================================================================================================ geometry: parts into one mesh
class Geo:
    """vertices, faces (each with its UVs per corner, its material and its bone), built part by part"""

    def __init__(self):
        self.V = []; self.F = []; self.UV = []; self.M = []; self.B = []; self.part = {}

    def vert(self, p, bone):
        self.V.append((float(p[0]), float(p[1]), float(p[2]))); self.B.append(bone); return len(self.V) - 1

    def face(self, idx, uvs, mat):
        self.F.append(tuple(idx)); self.UV.append([tuple(x) for x in uvs]); self.M.append(MAT_I[mat])

    def poly(self, pts, uvs, mat, bone):
        """a face of its own corners (flat shading: corners not shared)"""
        self.face([self.vert(p, bone) for p in pts], uvs, mat)


def frame(o, x, y):
    """a frame (origin, unit x, y, z) from x and a y near it"""
    x = Vector(x).normalized(); y = Vector(y); y = (y - x * y.dot(x)).normalized(); return Vector(o), x, y, x.cross(y)


def box(G, o, x, y, size, mat, bone, uvtile=None):
    """a box of size (sx, sy, sz) about o in the frame (x, y, x cross y); each face's UVs along its longer side, in cm over the tile"""
    O, X, Y, Z = frame(o, x, y); h = [s * 0.5 for s in size]; tile = uvtile or MATS[mat][1]
    P = lambda a, b, c: O + X * (a * h[0]) + Y * (b * h[1]) + Z * (c * h[2])
    faces = [((1, 0, 0), (0, 1, 0), (0, 0, 1)), ((-1, 0, 0), (0, 0, 1), (0, 1, 0)), ((0, 1, 0), (0, 0, 1), (1, 0, 0)),
             ((0, -1, 0), (1, 0, 0), (0, 0, 1)), ((0, 0, 1), (1, 0, 0), (0, 1, 0)), ((0, 0, -1), (0, 1, 0), (1, 0, 0))]
    for n, a, b in faces:
        n, a, b = Vector(n), Vector(a), Vector(b)
        la = sum(abs(a[i]) * size[i] for i in range(3)); lb = sum(abs(b[i]) * size[i] for i in range(3))
        if lb > la: a, b, la, lb = b, a, lb, la
        if a.cross(b).dot(n) < 0: b = -b
        cs = [n + a * sa + b * sb for sa, sb in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        pts = [P(c.x, c.y, c.z) for c in cs]
        uvs = [((sa + 1) * 0.5 * la / tile, (sb + 1) * 0.5 * lb / tile) for sa, sb in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        G.poly(pts, uvs, mat, bone)


def beam(G, p0, p1, w, d, up, mat, bone):
    """a box from p0 to p1, w across (in the plane with `up`), d along `up`"""
    p0, p1 = Vector(p0), Vector(p1); L = (p1 - p0).length
    ax = (p1 - p0).normalized(); upv = Vector(up); side = upv.cross(ax) if upv.cross(ax).length > 1e-4 else Vector((0, 1, 0))
    box(G, (p0 + p1) * 0.5, ax, side, (L, w, d), mat, bone)


def cyl(G, p0, p1, r0, r1, n, mat, bone, caps=True, tile=None):
    """a tapered cylinder from p0 to p1; U along it, V round it"""
    p0, p1 = Vector(p0), Vector(p1); ax = (p1 - p0); L = ax.length; ax.normalize()
    ref = Vector((0, 0, 1)) if abs(ax.z) < 0.9 else Vector((1, 0, 0))
    a = ref.cross(ax).normalized(); b = ax.cross(a); tile = tile or MATS[mat][1]
    ring = lambda c, r, k: c + (a * math.cos(2 * math.pi * k / n) + b * math.sin(2 * math.pi * k / n)) * r
    circ = 2 * math.pi * max(r0, r1)
    for k in range(n):
        q = [ring(p0, r0, k), ring(p0, r0, k + 1), ring(p1, r1, k + 1), ring(p1, r1, k)]
        G.poly(q, [(0, circ * k / n / tile), (0, circ * (k + 1) / n / tile), (L / tile, circ * (k + 1) / n / tile), (L / tile, circ * k / n / tile)], mat, bone)
    if caps:
        for c, r, s in ((p0, r0, -1), (p1, r1, 1)):
            pts = [ring(c, r, k) for k in range(n)]
            if s < 0: pts = pts[::-1]
            uvs = [(0.5 + (p - c).dot(a) / tile, 0.5 + (p - c).dot(b) / tile) for p in pts]
            G.poly(pts, uvs, mat, bone)


def ring(G, c, axis, r_in, r_out, w, n, mat, bone):
    """a ring of rectangular section about `axis` through c (a felloe, a tyre, a band): its outer, inner and two side faces"""
    c = Vector(c); ax = Vector(axis).normalized()
    ref = Vector((0, 0, 1)) if abs(ax.z) < 0.9 else Vector((1, 0, 0))
    a = ref.cross(ax).normalized(); b = ax.cross(a); tile = MATS[mat][1]
    P = lambda r, k, s: c + (a * math.cos(2 * math.pi * k / n) + b * math.sin(2 * math.pi * k / n)) * r + ax * (s * w * 0.5)
    arc = lambda r, k: 2 * math.pi * r * k / n / tile
    for k in range(n):
        G.poly([P(r_out, k, -1), P(r_out, k + 1, -1), P(r_out, k + 1, 1), P(r_out, k, 1)],
               [(arc(r_out, k), 0), (arc(r_out, k + 1), 0), (arc(r_out, k + 1), w / tile), (arc(r_out, k), w / tile)], mat, bone)
        G.poly([P(r_in, k, 1), P(r_in, k + 1, 1), P(r_in, k + 1, -1), P(r_in, k, -1)],
               [(arc(r_in, k), 0), (arc(r_in, k + 1), 0), (arc(r_in, k + 1), w / tile), (arc(r_in, k), w / tile)], mat, bone)
        dr = (r_out - r_in) / tile
        G.poly([P(r_in, k, 1), P(r_out, k, 1), P(r_out, k + 1, 1), P(r_in, k + 1, 1)], [(arc(r_in, k), 0), (arc(r_in, k), dr), (arc(r_in, k + 1), dr), (arc(r_in, k + 1), 0)], mat, bone)
        G.poly([P(r_in, k + 1, -1), P(r_out, k + 1, -1), P(r_out, k, -1), P(r_in, k, -1)], [(arc(r_in, k + 1), 0), (arc(r_in, k + 1), dr), (arc(r_in, k), dr), (arc(r_in, k), 0)], mat, bone)


def prism(G, poly_xz, y0, y1, mat, bone):
    """a board: a polygon in x, z (star-shaped about its middle) from y0 to y1; its faces' grain along x"""
    tile = MATS[mat][1]; n = len(poly_xz)
    cx = sum(p[0] for p in poly_xz) / n; cz = sum(p[1] for p in poly_xz) / n
    for y, s in ((y0, -1), (y1, 1)):
        for k in range(n):
            a, b = poly_xz[k], poly_xz[(k + 1) % n]
            tri = [(cx, y, cz), (a[0], y, a[1]), (b[0], y, b[1])]
            if s < 0: tri = [tri[0], tri[2], tri[1]]
            G.poly(tri, [(p[0] / tile, p[2] / tile) for p in tri], mat, bone)
    run = 0.0
    for k in range(n):
        a, b = poly_xz[k], poly_xz[(k + 1) % n]; L = math.dist(a, b)
        G.poly([(a[0], y0, a[1]), (b[0], y0, b[1]), (b[0], y1, b[1]), (a[0], y1, a[1])],
               [(run / tile, 0), ((run + L) / tile, 0), ((run + L) / tile, (y1 - y0) / tile), (run / tile, (y1 - y0) / tile)], mat, bone)
        run += L


# ---------------------------------------------------------------- the parts
def side_top(x):
    """the bed's sides' top at x: rising toward the ends (the boat shape)"""
    t = (x - (BED_X0 + BED_X1) * 0.5) / ((BED_X1 - BED_X0) * 0.5)
    return SIDE_TOP + 12.0 * t * t


def wheel(G, name, cx, r, spokes, side):
    """a wheel in the plane y = side * TRACK: the tyre, the felloe, the spokes, the hub and its bands (bone `name`)"""
    y = side * TRACK; c = Vector((cx, y, r)); ax = Vector((0, 1, 0))
    n = 28 if r > 60 else 24
    ring(G, c, ax, r - TYRE_T, r, TYRE_W, n, "Iron", name)
    ring(G, c, ax, r - TYRE_T - FELLOE_D, r - TYRE_T, TYRE_W - 1.0, n, "Red", name)
    hub_c = c
    cyl(G, hub_c + ax * (-side * HUB_IN), hub_c + ax * (side * HUB_OUT), HUB_R * 0.85, HUB_R * 0.75, 12, "Red", name)
    cyl(G, hub_c + ax * (side * (HUB_OUT - 1.5)), hub_c + ax * (side * (HUB_OUT + 1.0)), HUB_R * 0.8, HUB_R * 0.8, 12, "Iron", name)
    cyl(G, hub_c + ax * (-side * (HUB_IN - 1.0)), hub_c + ax * (-side * (HUB_IN - 3.5)), HUB_R * 0.9, HUB_R * 0.9, 12, "Iron", name)
    ring(G, hub_c, ax, HUB_R * 0.9, HUB_R + 0.6, 4.0, 12, "Iron", name)
    for k in range(spokes):
        a = 2 * math.pi * (k + 0.5) / spokes
        d = Vector((math.cos(a), 0, math.sin(a)))
        beam(G, hub_c + d * (HUB_R * 0.9), hub_c + d * (r - TYRE_T - FELLOE_D + 1.0), 4.0, 3.0, ax, "Red", name)


def running_gear(G):
    # (the rear axle and its bolster: the body's)
    beam(G, (X_REAR, -TRACK - 4, R_REAR), (X_REAR, TRACK + 4, R_REAR), 9.0, 9.0, (1, 0, 0), "Red", "body")
    box(G, (X_REAR, 0, (R_REAR + 5 + BED_BOTTOM) * 0.5), (0, 1, 0), (1, 0, 0), (2 * BED_HALF + 10, 12, BED_BOTTOM - R_REAR - 5), "Red", "body")
    # (the reach: a pole under the bed from the rear axle to the front bolster)
    beam(G, (X_REAR - 10, 0, R_REAR + 2), (X_FRONT, 0, R_FRONT + 14), 9.0, 7.0, (0, 0, 1), "Red", "body")
    # (the front bolster on the body; the axle, its sand board, the hounds and the draught on axle_f)
    box(G, (X_FRONT, 0, BED_BOTTOM - 7), (0, 1, 0), (1, 0, 0), (2 * BED_HALF + 6, 12, 14), "Red", "body")
    beam(G, (X_FRONT, -TRACK - 4, R_FRONT), (X_FRONT, TRACK + 4, R_FRONT), 8.0, 8.0, (1, 0, 0), "Red", "axle_f")
    box(G, (X_FRONT, 0, R_FRONT + 10), (0, 1, 0), (1, 0, 0), (2 * BED_HALF - 4, 11, 12), "Red", "axle_f")
    cyl(G, (X_FRONT, 0, R_FRONT - 6), (X_FRONT, 0, BED_BOTTOM - 12), 2.2, 2.2, 8, "Iron", "axle_f")        # (the king pin)
    for s in (-1, 1):
        beam(G, (X_FRONT - 45, 0, R_FRONT + 2), (X_FRONT + 10, s * 30, R_FRONT + 2), 5.0, 5.0, (0, 0, 1), "Red", "axle_f")     # (the hounds)
    for s in (-1, 1):
        wheel(G, "wheel_rl" if s > 0 else "wheel_rr", X_REAR, R_REAR, SPOKES_REAR, s)
        wheel(G, "wheel_fl" if s > 0 else "wheel_fr", X_FRONT, R_FRONT, SPOKES_FRONT, s)


def draught(G):
    """the tongue from the front axle to its tip, the doubletree and singletrees, the neck yoke: axle_f"""
    root = Vector((X_FRONT - 40, 0, R_FRONT + 2)); tip = Vector((TONGUE_TIP_X, 0, TONGUE_TIP_Z))
    cyl(G, root, tip, 5.0, 3.6, 10, "Red", "axle_f")
    cyl(G, tip - (tip - root).normalized() * 6, tip + (tip - root).normalized() * 2, 4.4, 4.4, 10, "Iron", "axle_f")
    dz = root.z + (tip.z - root.z) * (DOUBLETREE_X - root.x) / (tip.x - root.x)
    box(G, (DOUBLETREE_X, 0, dz + 7), (0, 1, 0), (1, 0, 0), (2 * SINGLE_Y + 16, 7, 6), "Red", "axle_f")
    cyl(G, (DOUBLETREE_X, 0, dz - 6), (DOUBLETREE_X, 0, dz + 12), 1.6, 1.6, 8, "Iron", "axle_f")
    for s in (-1, 1):
        y = s * SINGLE_Y
        cyl(G, (DOUBLETREE_X - 6, y - SINGLE_HALF, TREE_Z), (DOUBLETREE_X - 6, y + SINGLE_HALF, TREE_Z), 2.6, 2.6, 8, "Red", "axle_f")
        cyl(G, (DOUBLETREE_X - 6, y, TREE_Z), (DOUBLETREE_X, y, dz + 7), 1.2, 1.2, 6, "Iron", "axle_f")
        for e in (-1, 1):
            ring(G, (DOUBLETREE_X - 6, y + e * (SINGLE_HALF - 1.5), TREE_Z), (0, 1, 0), 2.6, 3.4, 1.6, 8, "Iron", "axle_f")
    # (the neck yoke across the tip, its rings at the ends)
    cyl(G, (TONGUE_TIP_X - 4, -SINGLE_Y - 10, TONGUE_TIP_Z + 2), (TONGUE_TIP_X - 4, SINGLE_Y + 10, TONGUE_TIP_Z + 2), 3.0, 3.0, 8, "Red", "axle_f")
    for s in (-1, 1):
        ring(G, (TONGUE_TIP_X - 4, s * (SINGLE_Y + 8), TONGUE_TIP_Z + 2), (0, 1, 0), 3.0, 4.2, 2.0, 8, "Iron", "axle_f")
    return {"tongue_root": root, "tongue_tip": tip, "doubletree_z": dz}


def bed(G):
    # (the floor, the sides (boat-shaped), the end boards leaning out, the iron straps)
    box(G, ((BED_X0 + BED_X1) * 0.5, 0, (BED_BOTTOM + BED_FLOOR) * 0.5), (1, 0, 0), (0, 1, 0), (BED_X1 - BED_X0, 2 * BED_HALF, BED_FLOOR - BED_BOTTOM), "Wood", "body")
    xs = np.linspace(BED_X0 - END_LEAN, BED_X1 + END_LEAN, 15)
    top = [(float(x), side_top(min(max(x, BED_X0), BED_X1)) + (6.0 if x < BED_X0 or x > BED_X1 else 0.0)) for x in xs]
    prof = [(BED_X0, BED_BOTTOM)] + [(BED_X1, BED_BOTTOM)] + [(BED_X1 + END_LEAN, top[-1][1])] + top[-2:0:-1] + [(BED_X0 - END_LEAN, top[0][1])]
    for s in (-1, 1):
        prism(G, prof, s * (BED_HALF - 3.0) if s > 0 else -BED_HALF, s * BED_HALF if s > 0 else -(BED_HALF - 3.0), "Blue", "body")
        # (a rub rail along the top, straps down the side)
        for x in np.linspace(BED_X0 + 20, BED_X1 - 20, 7):
            z1 = side_top(x) - 2
            beam(G, (x, s * (BED_HALF + 0.6), BED_BOTTOM + 2), (x, s * (BED_HALF + 0.6), z1), 4.0, 1.2, (0, s, 0), "Iron", "body")
        for k in range(len(top) - 1):
            (xa, za), (xb, zb) = top[k], top[k + 1]
            if xb <= BED_X0 - 2 or xa >= BED_X1 + 2: continue
            xa, xb = max(xa, BED_X0 - END_LEAN * 0.3), min(xb, BED_X1 + END_LEAN * 0.3)
            beam(G, (xa, s * (BED_HALF + 1.5), side_top(min(max(xa, BED_X0), BED_X1)) - 3), (xb, s * (BED_HALF + 1.5), side_top(min(max(xb, BED_X0), BED_X1)) - 3), 3.0, 6.0, (0, 0, 1), "Red", "body")
    # (the end boards: leaning out from the floor's ends to the sides' top)
    for x0, lean in ((BED_X0, -END_LEAN), (BED_X1, END_LEAN)):
        zt = side_top(x0) + 6.0
        b0 = Vector((x0, 0, BED_BOTTOM)); b1 = Vector((x0 + lean, 0, zt))
        mid = (b0 + b1) * 0.5; up = (b1 - b0).normalized()
        box(G, mid, (0, 1, 0), up, (2 * BED_HALF, (b1 - b0).length, 3.0), "Blue", "body")
        for y in (-BED_HALF + 4, BED_HALF - 4):
            beam(G, (x0 + (1.5 if lean > 0 else -1.5), y, BED_BOTTOM), (x0 + lean + (1.5 if lean > 0 else -1.5), y, zt), 4.0, 1.2, (1 if lean > 0 else -1, 0, 0), "Iron", "body")
    # (a bucket hung at the back, a toolbox on the left side)
    cyl(G, (BED_X0 - END_LEAN - 16, 20, 96), (BED_X0 - END_LEAN - 16, 20, 124), 11.0, 13.0, 12, "Wood", "body")
    ring(G, (BED_X0 - END_LEAN - 16, 20, 122), (0, 0, 1), 12.6, 13.6, 2.0, 12, "Iron", "body")
    box(G, (-40, BED_HALF + 13, BED_BOTTOM + 4), (1, 0, 0), (0, 1, 0), (90, 24, 26), "Wood", "body")
    beam(G, (-85, BED_HALF + 13, BED_BOTTOM + 17.5), (5, BED_HALF + 13, BED_BOTTOM + 17.5), 25.0, 1.0, (0, 0, 1), "Iron", "body")


def bow_arch(x, v, scale=1.0):
    """the bonnet's arch at station x, v from -1 (the right side's foot) over the top to 1 (the left's): (y, z)"""
    zb = side_top(min(max(x, BED_X0), BED_X1)) + 2.0
    a = (BED_HALF + 6.0) * scale; b = (APEX - zb) * scale
    t = v * math.pi * 0.5
    # (full shoulders: the bows rise nearly upright from the sides and round over the top (a superellipse), not a pointed arch)
    s, c = math.sin(t), math.cos(t)
    return a * math.copysign(abs(s) ** 0.55, s), zb + b * abs(c) ** 0.8


def bonnet(G):
    """the bows and the canvas over them: stations along x (the end ones leaning out as they rise), sagging between the bows,
    gathered at the ends; an outer and an inner shell; the back's gathered cover with its small opening"""
    # (the bows: wooden hoops just inside the canvas, the end ones seen in the openings)
    lean = {BOWS_X[0]: -14.0, BOWS_X[-1]: 12.0}
    for bx in BOWS_X:
        pts = []
        for k in range(17):
            v = -1 + 2 * k / 16; y, z = bow_arch(bx, v, 0.985)
            pts.append(Vector((bx + lean.get(bx, 0.0) * (z - side_top(bx)) / (APEX - side_top(bx)), y, z)))
        for a, b in zip(pts[:-1], pts[1:]):
            beam(G, a, b, 4.5, 2.5, (0, 0, 1) if abs(a.y) < 40 else (0, 1 if a.y > 0 else -1, 0), "Wood", "body")
    # (the canvas: stations from the back opening to the front, rows round the arch)
    x_back, x_front = BOWS_X[0] - 6.0, BOWS_X[-1] + 6.0
    xs = list(np.linspace(x_back, x_front, 26))
    nv = 28
    def S(x, v, off):
        # (the end leaning out with height; the sag between bows; the pucker at the ends)
        y, z = bow_arch(x, v)
        hgt = (z - side_top(min(max(x, BED_X0), BED_X1))) / (APEX - side_top(BED_X0))
        if x <= BOWS_X[0] + 1e-3: x = x - 20.0 * hgt
        if x >= BOWS_X[-1] - 1e-3: x = x + 17.0 * hgt
        bx = min(BOWS_X, key=lambda b: abs(b - x)); gap = 66.0
        sag = 1.0 - 0.022 * math.sin(math.pi * min(abs(x - bx) / (gap * 0.5), 1.0)) ** 2 * (1.0 - abs(v) ** 4)
        end = min(abs(x - x_back), abs(x - x_front))
        if end < 2.0: sag *= 0.96 + 0.025 * math.sin(16 * math.pi * v)
        zb = side_top(min(max(x, BED_X0), BED_X1)) + 2.0
        y *= sag; z = zb + (z - zb) * sag
        n = Vector((0, y / max(BED_HALF, 1e-3), (z - zb) / max(APEX - zb, 1e-3))).normalized()
        return Vector((x, y, z)) + n * off
    tile = MATS["Canvas"][1]
    for shell, off in (("out", 1.2), ("in", -0.3)):
        for i in range(len(xs) - 1):
            for k in range(nv):
                v0, v1 = -1 + 2 * k / nv, -1 + 2 * (k + 1) / nv
                q = [S(xs[i], v0, off), S(xs[i + 1], v0, off), S(xs[i + 1], v1, off), S(xs[i], v1, off)]
                arc = lambda v: (v + 1) * 0.5 * math.pi * 0.5 * (BED_HALF + APEX - SIDE_TOP)
                uv = [(xs[i] / tile, arc(v0) / tile), (xs[i + 1] / tile, arc(v0) / tile), (xs[i + 1] / tile, arc(v1) / tile), (xs[i] / tile, arc(v1) / tile)]
                if shell == "in": q, uv = q[::-1], uv[::-1]
                G.poly(q, uv, "Canvas", "body")
    # (the gathered ends: a rolled hem round each opening; the back drawn in to a small opening)
    for x, closed in ((x_back, 0.30), (x_front, None)):
        rim = [S(x, -1 + 2 * k / nv, 0.4) for k in range(nv + 1)]
        for a, b in zip(rim[:-1], rim[1:]): cyl(G, a, b, 2.2, 2.2, 6, "Canvas", "body", caps=False)
        if closed:
            zb = side_top(BED_X0) + 2.0; c = Vector((x - 12.0, 0, zb + 0.42 * (APEX - zb)))
            for k in range(nv):
                v0, v1 = -1 + 2 * k / nv, -1 + 2 * (k + 1) / nv
                a0, a1 = rim[k], rim[k + 1]
                h0 = c + (a0 - c) * closed + Vector((-6, 0, 0)); h1 = c + (a1 - c) * closed + Vector((-6, 0, 0))
                for q in ([a0, h0, h1, a1], [a1, h1, h0, a0]):
                    G.poly(q, [(0, 0), (0.6, 0), (0.6, 0.1), (0, 0.1)], "Canvas", "body")


def seat_and_foot(G):
    # (the footboard on two irons from the bed's front, the dash before it, the bench and its back)
    box(G, ((FOOT_X0 + FOOT_X1) * 0.5, 0, FOOT_Z - 1.5), (0, 1, 0), (1, 0, 0), (2 * BED_HALF + 4, FOOT_X1 - FOOT_X0, 3.0), "Wood", "body")
    for s in (-1, 1):
        beam(G, (BED_X1 - 4, s * (BED_HALF - 6), BED_BOTTOM + 6), (FOOT_X1 - 6, s * (BED_HALF - 6), FOOT_Z - 3), 4.0, 2.0, (0, 0, 1), "Iron", "body")
    dash0, dash1 = Vector((FOOT_X1, 0, FOOT_Z)), Vector((FOOT_X1 + 8, 0, FOOT_Z + 34))
    box(G, (dash0 + dash1) * 0.5, (0, 1, 0), (dash1 - dash0).normalized(), (2 * BED_HALF + 4, (dash1 - dash0).length, 2.5), "Blue", "body")
    box(G, ((SEAT_X0 + SEAT_X1) * 0.5, 0, SEAT_Z - 2.0), (0, 1, 0), (1, 0, 0), (2 * BED_HALF + 10, SEAT_X1 - SEAT_X0, 4.0), "Wood", "body")
    for s in (-1, 1):
        for x in (SEAT_X0 + 4, SEAT_X1 - 4):
            beam(G, (x, s * (BED_HALF - 2), side_top(BED_X1) - 2), (x, s * (BED_HALF - 2), SEAT_Z - 4), 4.0, 4.0, (1, 0, 0), "Wood", "body")
    box(G, (SEAT_X0 - 3, 0, SEAT_Z + 14), (0, 1, 0), (0, 0, 1), (2 * BED_HALF + 10, 22, 3.0), "Wood", "body")
    for s in (-1, 1):
        beam(G, (SEAT_X0 - 3, s * (BED_HALF + 2), SEAT_Z - 4), (SEAT_X0 - 3, s * (BED_HALF + 2), SEAT_Z + 26), 3.0, 3.0, (1, 0, 0), "Iron", "body")


def collar(G):
    """a draught collar about the origin: its axis +X (the way the horse pulls), its opening COLLAR_HW x COLLAR_HH (a teardrop: wider at
    its foot), a padded leather roll round it, two hames (wood) along its sides with their hooks for the traces"""
    nu, nv = 36, 10
    def opening(t):
        # (t 0 at the top, round; the foot wider than the top)
        y = COLLAR_HW * math.sin(t) * (1.0 + 0.35 * (1 - math.cos(t)) * 0.5); z = COLLAR_HH * math.cos(t)
        return y, z
    tile = MATS["Leather"][1]; pts = {}
    for i in range(nu + 1):
        t = 2 * math.pi * i / nu; y, z = opening(t)
        n2 = Vector((0, y / COLLAR_HW, z / COLLAR_HH)).normalized()
        for j in range(nv + 1):
            a = 2 * math.pi * j / nv
            r = 6.0 + 1.5 * (1 - math.cos(t)) * 0.5                     # (the roll thicker toward the foot)
            p = Vector((0, y, z)) + n2 * (r + r * math.cos(a)) + Vector((1, 0, 0)) * (r * 1.1 * math.sin(a))
            pts[(i, j)] = p
    for i in range(nu):
        for j in range(nv):
            q = [pts[(i, j)], pts[(i + 1, j)], pts[(i + 1, j + 1)], pts[(i, j + 1)]]
            G.poly(q, [(i * 5.0 / tile, j * 4.0 / tile), ((i + 1) * 5.0 / tile, j * 4.0 / tile), ((i + 1) * 5.0 / tile, (j + 1) * 4.0 / tile), (i * 5.0 / tile, (j + 1) * 4.0 / tile)], "Leather", "collar")
    hooks = {}
    for s in (-1, 1):
        prev = None; mid = None
        for k in range(13):
            t = math.pi * (0.10 + 0.80 * k / 12) * s
            y, z = opening(t); n2 = Vector((0, y / COLLAR_HW, z / COLLAR_HH)).normalized()
            p = Vector((-2.0, y, z)) + n2 * 13.5
            if prev is not None: beam(G, prev, p, 3.5, 3.0, (1, 0, 0), "Wood", "collar")
            if k == 7: mid = p
            prev = p
        hk = mid + Vector((-4.0, s * 3.0, 0)); hooks["l" if s > 0 else "r"] = hk
        ring(G, hk, (0, 0, 1), 1.6, 2.6, 1.4, 8, "Iron", "collar")
    # (the hames' strap over the top)
    yt, zt = opening(0.0)
    beam(G, (-2.0, -9.0, zt + 13.0), (-2.0, 9.0, zt + 13.0), 3.0, 2.0, (0, 0, 1), "Leather", "collar")
    return hooks


# ================================================================================================ the objects
def make_object(G, name, sc, tex):
    """the mesh with only the material slots it uses (in MATS' order): returns the object and its slots' kinds"""
    used = [k for k in MATS if MAT_I[k] in set(G.M)]
    remap = {MAT_I[k]: i for i, k in enumerate(used)}
    me = bpy.data.meshes.new(name)
    me.from_pydata(G.V, [], G.F); me.update()
    uvl = me.uv_layers.new(name="UVMap")
    uvs = [uv for f in G.UV for uv in f]
    uvl.data.foreach_set("uv", np.array(uvs, np.float32).ravel())
    me.polygons.foreach_set("material_index", [remap[m] for m in G.M])
    me.polygons.foreach_set("use_smooth", [False] * len(G.F))
    for k in used: me.materials.append(tex[k]["mat"])
    ob = bpy.data.objects.new(name, me); sc.collection.objects.link(ob)
    return ob, used


BONES = [("root", None, (0, 0, 0)), ("body", "root", (0, 0, 0)), ("axle_f", "body", (X_FRONT, 0, R_FRONT)),
         ("wheel_fl", "axle_f", (X_FRONT, TRACK, R_FRONT)), ("wheel_fr", "axle_f", (X_FRONT, -TRACK, R_FRONT)),
         ("wheel_rl", "body", (X_REAR, TRACK, R_REAR)), ("wheel_rr", "body", (X_REAR, -TRACK, R_REAR))]
for _w, _r in (("fl", R_FRONT), ("fr", R_FRONT), ("rl", R_REAR), ("rr", R_REAR)):
    _hx, _hy, _hz = next(b[2] for b in BONES if b[0] == "wheel_" + _w)
    BONES.append((f"wheel_{_w}_mark", "wheel_" + _w, (_hx, _hy, _hz + _r - TYRE_T)))


def make_armature(sc):
    ad = bpy.data.armatures.new("ARM_W25"); arm = bpy.data.objects.new("ARM_W25", ad); sc.collection.objects.link(arm)
    for o in sc.objects: o.select_set(False)
    arm.select_set(True); bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode='EDIT')
    for name, parent, h in BONES:
        eb = ad.edit_bones.new(name); eb.head = Vector(h); eb.tail = Vector(h) + Vector((0, 0, 20.0 if not name.endswith("_mark") else 6.0))
        eb.align_roll(Vector((1, 0, 0)))
        if parent: eb.parent = ad.edit_bones[parent]
        eb.use_connect = False
    bpy.ops.object.mode_set(mode='OBJECT')
    for pb in arm.pose.bones: pb.rotation_mode = 'QUATERNION'
    return arm


def skin(ob, arm, G):
    for name, _p, _h in BONES:
        vg = ob.vertex_groups.new(name=name)
        idx = [i for i, b in enumerate(G.B) if b == name]
        if idx: vg.add(idx, 1.0, 'REPLACE')
    ob.parent = arm
    m = ob.modifiers.new("Armature", 'ARMATURE'); m.object = arm


def pose(arm, steer_deg=0.0, roll_f=0.0, roll_r=0.0):
    """the front axle steered about z, each wheel turned about its axle (forward roll: its top toward +X)"""
    B = arm.data.bones
    def set_world_turn(name, q):
        Rb = B[name].matrix_local.to_quaternion()
        arm.pose.bones[name].rotation_quaternion = Rb.inverted() @ q @ Rb
    set_world_turn("axle_f", Quaternion((0, 0, 1), math.radians(steer_deg)))
    for w, r in (("fl", roll_f), ("fr", roll_f), ("rl", roll_r), ("rr", roll_r)):
        # (about the axle's line, Blender +Y (UE +Y alike): a positive turn takes its top toward +X)
        set_world_turn("wheel_" + w, Quaternion((0, 1, 0), r))
    bpy.context.view_layer.update()


# ================================================================================================ pictures
def render_setup(sc):
    sc.render.engine = 'BLENDER_WORKBENCH'
    sh = sc.display.shading; sh.light = 'STUDIO'; sh.color_type = 'TEXTURE'
    sh.show_shadows = True; sh.shadow_intensity = 0.4; sh.show_cavity = True; sh.cavity_type = 'WORLD'
    sc.display.light_direction = (0.45, -0.35, 0.82)
    sc.view_settings.view_transform = 'Standard'
    w = bpy.data.worlds.new("w25_sky"); w.color = (0.55, 0.62, 0.70); sc.world = w
    cam = bpy.data.objects.new("w25_cam", bpy.data.cameras.new("w25_cam")); sc.collection.objects.link(cam); sc.camera = cam
    cam.data.clip_start = 1.0; cam.data.clip_end = 50000.0
    me = bpy.data.meshes.new("w25_ground"); s = 4000.0
    me.from_pydata([(-s, -s, -0.05), (s, -s, -0.05), (s, s, -0.05), (-s, s, -0.05)], [], [(0, 1, 2, 3)])
    g = bpy.data.objects.new("w25_ground", me); sc.collection.objects.link(g)
    gm = bpy.data.materials.new("w25_ground"); gm.diffuse_color = (0.42, 0.40, 0.33, 1.0); me.materials.append(gm)
    return cam


def shoot(sc, cam, path, target, ang, elev, dist, lens=40, res=(1000, 650)):
    a, e = math.radians(ang), math.radians(elev)
    d = Vector((math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e)))
    cam.location = Vector(target) + d * dist; cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    cam.data.lens = lens; sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.filepath = path; bpy.ops.render.render(write_still=True)
    return path


def figure(sc):
    """a person of capsules seated on the bench (for scale), its buttocks on the seat point, its feet on the footboard"""
    parts = []
    def capsule(a, b, r, name):
        a, b = Vector(a), Vector(b); d = b - a
        bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=d.length, location=(a + b) * 0.5, vertices=12)
        o = bpy.context.active_object; o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = Vector((0, 0, 1)).rotation_difference(d.normalized())
        o.name = name; parts.append(o)
        for p in (a, b):
            bpy.ops.mesh.primitive_uv_sphere_add(radius=r, location=p, segments=12, ring_count=6); parts.append(bpy.context.active_object)
    sx, sz = SEAT_AT_X, SEAT_Z
    capsule((sx - 4, 0, sz + 14), (sx - 6, 0, sz + 52), 15, "torso"); capsule((sx - 6, 0, sz + 60), (sx - 6, 0, sz + 66), 6, "neck")
    bpy.ops.mesh.primitive_uv_sphere_add(radius=11, location=(sx - 5, 0, sz + 80)); parts.append(bpy.context.active_object)
    for s in (-1, 1):
        capsule((sx, s * 10, sz + 9), (sx + 40, s * 11, sz + 12), 7, "thigh"); capsule((sx + 40, s * 11, sz + 12), (sx + 44, s * 11, FOOT_Z + 6), 5.5, "shin")
        capsule((sx - 6, s * 20, sz + 56), (sx + 8, s * 22, sz + 30), 4.5, "upper"); capsule((sx + 8, s * 22, sz + 30), (sx + 36, s * 13, sz + 36), 4, "fore")
    m = bpy.data.materials.new("w25_person"); m.diffuse_color = (0.55, 0.57, 0.62, 1.0)
    for o in parts: o.data.materials.append(m)
    return parts


def pictures(sc, cam, wag, arm, col, report):
    os.makedirs(RENDER, exist_ok=True)
    c = Vector((60, 0, 130)); shots = []
    pose(arm)
    fig = figure(sc)
    col.hide_render = True
    for tag, ang, elev, dist in (("side_left", 90, 6, 1250), ("side_right", -90, 6, 1250), ("front_q", 30, 14, 1050), ("back_q", 215, 16, 1050),
                                 ("front", 0, 8, 1100), ("back", 180, 8, 950), ("above", 60, 62, 1250)):
        shots.append(shoot(sc, cam, os.path.join(RENDER, f"wagon_{tag}.png"), c, ang, elev, dist))
    for o in fig: o.hide_render = True
    pose(arm, 25.0, 0.6, 0.45)
    shots.append(shoot(sc, cam, os.path.join(RENDER, "wagon_steered.png"), Vector((200, 0, 80)), 55, 40, 900))
    shots.append(shoot(sc, cam, os.path.join(RENDER, "wagon_wheel.png"), Vector((X_FRONT, TRACK, R_FRONT)), 90, 4, 260, 50, (700, 650)))
    pose(arm)
    shots.append(shoot(sc, cam, os.path.join(RENDER, "wagon_seat.png"), Vector((SEAT_AT_X, 0, SEAT_Z + 20)), 20, 30, 420, 40, (800, 650)))
    shots.append(shoot(sc, cam, os.path.join(RENDER, "wagon_inside_back.png"), Vector((0, 0, 170)), 180, 12, 520, 30, (800, 650)))
    # (the collar alone, then hung where a horse's neck would be)
    wag.hide_render = True; col.hide_render = False; col.location = (0, 0, 120)
    shots.append(shoot(sc, cam, os.path.join(RENDER, "collar_q.png"), Vector((0, 0, 120)), 35, 15, 220, 50, (700, 650)))
    shots.append(shoot(sc, cam, os.path.join(RENDER, "collar_front.png"), Vector((0, 0, 120)), 0, 2, 220, 50, (700, 650)))
    col.location = (0, 0, 0); col.hide_render = True; wag.hide_render = False
    sheet(shots, 3, os.path.join(RENDER, "wagon_sheet.png"))
    report["pictures"] = [os.path.basename(p) for p in shots] + ["wagon_sheet.png"]


def sheet(paths, cols, out):
    ims = [bpy.data.images.load(p) for p in paths]
    w = max(im.size[0] for im in ims); h = max(im.size[1] for im in ims)
    rows = (len(ims) + cols - 1) // cols
    canvas = np.ones((rows * h, cols * w, 4), np.float32)
    for k, im in enumerate(ims):
        iw, ih = im.size; a = np.empty(iw * ih * 4, np.float32); im.pixels.foreach_get(a); a = a.reshape(ih, iw, 4)
        r, cc = k // cols, k % cols
        canvas[(rows - 1 - r) * h:(rows - 1 - r) * h + ih, cc * w:cc * w + iw] = a
    o = bpy.data.images.new("sheet", cols * w, rows * h, alpha=True)
    o.pixels.foreach_set(canvas.ravel()); o.filepath_raw = out; o.file_format = 'PNG'; o.save()
    for im in ims: bpy.data.images.remove(im)
    bpy.data.images.remove(o)


# ================================================================================================ export and the check
def export(sc, objs, fn, armature):
    for o in sc.objects: o.select_set(False)
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.fbx(filepath=fn, use_selection=True, object_types={'ARMATURE', 'MESH'} if armature else {'MESH'}, add_leaf_bones=False,
                             bake_anim=False, apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE', use_armature_deform_only=False,
                             mesh_smooth_type='FACE', use_tspace=False, path_mode='STRIP')
    log("exported", fn, os.path.getsize(fn), "bytes")


def verify(fn):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=fn)
    sc = bpy.context.scene
    arm = next((o for o in sc.objects if o.type == 'ARMATURE'), None)
    meshes = [o for o in sc.objects if o.type == 'MESH']
    tris = sum(sum(len(p.vertices) - 2 for p in o.data.polygons) for o in meshes)
    lo = np.min([np.array([(o.matrix_world @ Vector(c)) for c in o.bound_box]).min(0) for o in meshes], axis=0)
    hi = np.max([np.array([(o.matrix_world @ Vector(c)) for c in o.bound_box]).max(0) for o in meshes], axis=0)
    out = {"bones": len(arm.data.bones) if arm else 0, "root_bone": next((b.name for b in arm.data.bones if b.parent is None), None) if arm else None,
           "bone_names": [b.name for b in arm.data.bones] if arm else [], "triangles": tris,
           "materials": sorted({m.name for o in meshes for m in o.data.materials if m}),
           "size_read_back_cm": [round(float(x) * 100.0, 1) for x in (hi - lo)]}
    log("verify", os.path.basename(fn), json.dumps(out)[:500])
    return out


def ue(v): return [round(float(v[0]), 2), round(-float(v[1]), 2), round(float(v[2]), 2)]


def main():
    t0 = time.time()
    os.makedirs(OUT, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = 'METRIC'; sc.unit_settings.scale_length = 0.01
    tex = make_textures()
    # ---- the wagon
    G = Geo()
    running_gear(G); dr = draught(G); bed(G); bonnet(G); seat_and_foot(G)
    ob, slots = make_object(G, "SK_W25_Wagon", sc, tex)
    arm = make_armature(sc); skin(ob, arm, G)
    # ---- the collar
    C = Geo(); hooks = collar(C)
    col, cslots = make_object(C, "SM_W25_Collar", sc, tex)
    V = np.array(G.V); lo, hi = V.min(0), V.max(0)
    tris = int(sum(len(f) - 2 for f in G.F)); ctris = int(sum(len(f) - 2 for f in C.F))
    by_bone = {}
    for f in G.F:
        b = G.B[f[0]]; by_bone[b] = by_bone.get(b, 0) + len(f) - 2
    Vb = V[[i for i, b in enumerate(G.B) if b == "body"]]
    Vc = np.array(C.V)
    rep = {"units": "cm", "axes": "UE: +X the wagon's front, +Y its right, +Z up (Blender (x, -y, z)); the bed's middle over the origin, the ground at z 0",
           "triangles": tris, "triangles_by_bone": by_bone, "collar_triangles": ctris, "vertices": len(G.V),
           "size_cm": {"min": [round(float(lo[0]), 1), round(float(-hi[1]), 1), round(float(lo[2]), 1)],
                       "max": [round(float(hi[0]), 1), round(float(-lo[1]), 1), round(float(hi[2]), 1)],
                       "length_x": round(float(hi[0] - lo[0]), 1), "width_y": round(float(hi[1] - lo[1]), 1), "height_z": round(float(hi[2] - lo[2]), 1)},
           "bones": [b[0] for b in BONES],
           "wheels": {w: {"bone": "wheel_" + w, "mark": f"wheel_{w}_mark", "radius_cm": R_FRONT if w[0] == "f" else R_REAR,
                          "hub": ue(next(b[2] for b in BONES if b[0] == "wheel_" + w)), "spokes": SPOKES_FRONT if w[0] == "f" else SPOKES_REAR}
                      for w in ("fl", "fr", "rl", "rr")},
           "roll_note": "a wheel rolling forward turns about UE +Y (its top toward +X) by the distance its hub went over its radius",
           "axle_front": {"bone": "axle_f", "pivot": ue((X_FRONT, 0, R_FRONT)), "steer_axis": "UE +Z"},
           "axle_rear": {"x": X_REAR, "z": R_REAR}, "wheelbase_cm": X_FRONT - X_REAR,
           "seat": {"point": ue((SEAT_AT_X, 0, SEAT_Z)), "top_z": SEAT_Z, "x": [SEAT_X0, SEAT_X1], "half_width": BED_HALF + 5,
                    "note": "where the driver's buttocks rest; her clips' seat is 45 cm over her root"},
           "footboard": {"z": FOOT_Z, "x": [FOOT_X0, FOOT_X1]},
           "tongue": {"root": ue(dr["tongue_root"]), "tip": ue(dr["tongue_tip"]), "radius_cm": 5.0},
           "doubletree": {"x": DOUBLETREE_X, "z": round(dr["doubletree_z"] + 7, 1)},
           "singletrees": {s: {"middle": ue((DOUBLETREE_X - 6, sy * SINGLE_Y, TREE_Z)), "ends": [ue((DOUBLETREE_X - 6, sy * SINGLE_Y - SINGLE_HALF + 1.5, TREE_Z)), ue((DOUBLETREE_X - 6, sy * SINGLE_Y + SINGLE_HALF - 1.5, TREE_Z))]}
                           for s, sy in (("left", 1), ("right", -1))},
           "neck_yoke": {"ends": [ue((TONGUE_TIP_X - 4, sy * (SINGLE_Y + 8), TONGUE_TIP_Z + 2)) for sy in (1, -1)]},
           "pair_half_apart_cm": SINGLE_Y,
           "boxes": {"body": {"centre": [round(float((Vb[:, 0].min() + Vb[:, 0].max()) / 2), 1), 0.0, round(float(Vb[:, 2].max() / 2), 1)],
                              "half": [round(float((Vb[:, 0].max() - Vb[:, 0].min()) / 2), 1), round(float(TRACK + HUB_OUT + 1.0), 1), round(float(Vb[:, 2].max() / 2), 1)]},
                     "tongue": {"from_x": round(float(X_FRONT + R_FRONT + 6), 1), "to_x": TONGUE_TIP_X, "half_y": 8.0, "top_z": TONGUE_TIP_Z + 8},
                     "note": "the body's box covers the bed, the bonnet and the wheels' hubs (UE, the wagon's frame); the tongue's from before the front wheels to its tip"},
           "collar": {"opening_half_width": COLLAR_HW, "opening_half_height": COLLAR_HH, "axis": "UE +X the way the horse pulls, +Z its top",
                      "hooks": {k: ue(v) for k, v in hooks.items()}, "size_cm": [round(float(x), 1) for x in (Vc.max(0) - Vc.min(0))]},
           "materials": {k: {"file": v["file"], "tile_cm": v["tile_cm"], "mean_rgb": v["mean_rgb"]} for k, v in tex.items()},
           "material_slots": slots, "collar_material_slots": cslots}
    log("wagon", json.dumps({k: rep[k] for k in ("triangles", "triangles_by_bone", "collar_triangles", "size_cm")}))
    if RENDER:
        cam = render_setup(sc)
        pictures(sc, cam, ob, arm, col, rep)
    pose(arm)
    for pb in arm.pose.bones: pb.matrix_basis.identity()
    bpy.context.view_layer.update()
    old = arm.name; arm.name = "Armature"                     # (Unreal skips an armature named so: root is the first bone)
    fw = os.path.join(OUT, "SK_W25_Wagon.fbx"); export(sc, [arm, ob], fw, True)
    arm.name = old
    fc = os.path.join(OUT, "SM_W25_Collar.fbx"); col.location = (0, 0, 0); export(sc, [col], fc, False)
    rep["fbx"] = os.path.basename(fw); rep["collar_fbx"] = os.path.basename(fc)
    json.dump(rep, open(JSON_OUT, "w", encoding="utf-8"), indent=1)
    rep["fbx_check"] = verify(fw); rep["collar_fbx_check"] = verify(fc)
    json.dump(rep, open(JSON_OUT, "w", encoding="utf-8"), indent=1)
    log("DONE", JSON_OUT, f"{time.time() - t0:.0f} s")


if __name__ == "__main__":
    main()

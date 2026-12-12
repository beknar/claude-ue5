"""products27_meshes.py: Heaven's shop goods modelled by script (the list of 2026-12-11, PR 6: docs/improvements27_plan.md, "the shops'
products with labels and pictures"). Each product of SourceArt/list27/products27.json is one small mesh at its own size, its UVs on its
cell of its kind's atlas (products27_paint.py atlas: the label over the cell's top label_share, then a body-colour strip and a cap-colour
strip), so one material a kind draws every product of the kind:

    box     a carton (cereal, pasta, medicine, screws...): the front and the back the label, the sides the label's edge strips continued,
            the top the label's top edge, the bottom the body strip
    can     a tin, jar, paint tin, spray can, pill pot, tape roll: 16 sides, the label round its middle 88 % (the front half the label, the
            back half the label mirrored, so it meets itself at the sides), rims and lid in the cap colour
    bottle  a drinks, syrup, lotion or glue bottle: a body, a shoulder, a neck and a cap turned round its axis; the label round the body
            from 10 % to 56 % of its height, the rest the body colour and the cap the cap colour

The label faces Unreal's +X (the gondola's aisle side; 976 turns the other side's goods round). Origin: the middle of its footprint, its
bottom at z 0; centimetres (scale_length 0.01), Unreal's axes on export (Blender -y is Unreal's +Y). Material slot "Prod27_<kind name>".

Run:  blender -b -P pipeline/blender_numpy/products27_meshes.py -- <products27.json> <out_dir>
  out_dir: claude_ue5/SourceArt/list27/products27_meshes (ignored: <id>.fbx); the measures go to products27_meshes.json beside the
  catalogue (committed)."""
import bpy, bmesh, math, os, sys, json

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
JS = os.path.abspath(argv[0] if argv else "products27.json")
OUT = os.path.abspath(argv[1] if len(argv) > 1 else "products27_meshes")
os.makedirs(OUT, exist_ok=True)
D = json.load(open(JS, encoding="utf-8"))
A = D["atlas"]; N = A["grid"]; CS = 1.0 / N; PADF = A["pad_px"] / A["px"]
SEG = 16          # (sides round a can or bottle: a gondola lays 160 to 280 goods)

bpy.ops.wm.read_factory_settings(use_empty=True)
SCN = bpy.context.scene
SCN.unit_settings.scale_length = 0.01


class Cell:
    """a product's cell of its atlas, in Unreal's UV space (v down): the label's rectangle and the body and cap strips"""
    def __init__(s, idx):
        c, r = idx % N, idx // N
        s.u0, s.u1 = c * CS + PADF, (c + 1) * CS - PADF
        s.v0 = r * CS + PADF; s.v1 = r * CS + A["label_share"] * CS - PADF
        b0, b1 = A["body_strip"]; c0, c1 = A["cap_strip"]
        s.vb = r * CS + (b0 + b1) / 2 * CS; s.vc = r * CS + (c0 + c1) / 2 * CS
        s.um0, s.um1 = c * CS + 0.15 * CS, (c + 1) * CS - 0.15 * CS

    def label(s, sx, ty):
        """the label at sx (0 left, 1 right as she faces it) and ty (0 top, 1 bottom): Blender's UV (v up)"""
        sx = min(max(sx, 0.0), 1.0); ty = min(max(ty, 0.0), 1.0)
        return (s.u0 + sx * (s.u1 - s.u0), 1.0 - (s.v0 + ty * (s.v1 - s.v0)))

    def strip(s, which, sx):
        v = s.vb if which == "body" else s.vc
        return (s.um0 + min(max(sx, 0.0), 1.0) * (s.um1 - s.um0), 1.0 - v)


def add_face(bm, uvl, pts, uvs, smooth=False, verts=None):
    vs = verts if verts is not None else [bm.verts.new(p) for p in pts]
    f = bm.faces.new(vs)
    for lp, t in zip(f.loops, uvs): lp[uvl].uv = t
    f.smooth = smooth
    return f


def box(bm, uvl, P, C):
    w, d, h = P["w"], P["d"], P["h"]
    x0, x1, y0, y1 = -d / 2, d / 2, -w / 2, w / 2
    fs = lambda y: (y - y0) / w
    tz = lambda z: 1.0 - z / h
    # (front +X: right as she faces it is Blender +Y (Unreal -Y))
    q = [(x1, y0, 0), (x1, y1, 0), (x1, y1, h), (x1, y0, h)]
    add_face(bm, uvl, q, [C.label(fs(p[1]), tz(p[2])) for p in q])
    q = [(x0, y1, 0), (x0, y0, 0), (x0, y0, h), (x0, y1, h)]
    add_face(bm, uvl, q, [C.label(1.0 - fs(p[1]), tz(p[2])) for p in q])
    # (the sides: the label's edge strip (its last 10 %) carried back from the front's edge)
    dd = lambda x: (x1 - x) / d
    q = [(x1, y1, 0), (x0, y1, 0), (x0, y1, h), (x1, y1, h)]
    add_face(bm, uvl, q, [C.label(1.0 - 0.1 * dd(p[0]), tz(p[2])) for p in q])
    q = [(x0, y0, 0), (x1, y0, 0), (x1, y0, h), (x0, y0, h)]
    add_face(bm, uvl, q, [C.label(0.1 * dd(p[0]), tz(p[2])) for p in q])
    # (the top: the label's top edge carried back; the bottom the body strip)
    q = [(x1, y0, h), (x1, y1, h), (x0, y1, h), (x0, y0, h)]
    add_face(bm, uvl, q, [C.label(fs(p[1]), 0.05 * dd(p[0])) for p in q])
    q = [(x1, y0, 0), (x0, y0, 0), (x0, y1, 0), (x1, y1, 0)]
    add_face(bm, uvl, q, [C.strip("body", fs(p[1])) for p in q])


def ang_u(th):
    """the label's across (0..1) at angle th (0 the front, +X; rising toward Blender +Y, her right): the front half the label, the back half it
    mirrored, meeting at the sides"""
    if th > math.pi / 2: return 1.5 - th / math.pi
    if th < -math.pi / 2: return -0.5 - th / math.pi
    return 0.5 + th / math.pi


def lathe(bm, uvl, rings, bands, C, top="cap"):
    """rings: (z, radius) from the bottom up; bands[i] the UV of the band between ring i and i+1: ("label", z_lo, z_hi) (the label's
    height over that span), "body" or "cap"; the bottom closed in the body colour, the top in `top`"""
    ths = [-math.pi + 2 * math.pi * i / SEG for i in range(SEG)]
    vr = [[bm.verts.new((r * math.cos(t), r * math.sin(t), z)) for t in ths] for z, r in rings]
    for k, band in enumerate(bands):
        za, zb = rings[k][0], rings[k + 1][0]
        for i in range(SEG):
            j = (i + 1) % SEG
            ui, uj = ang_u(ths[i]), ang_u(ths[i] + 2 * math.pi / SEG)
            vs = [vr[k][i], vr[k][j], vr[k + 1][j], vr[k + 1][i]]
            if isinstance(band, tuple):
                _, zl, zh = band
                tz = lambda z: 1.0 - (z - zl) / (zh - zl)
                uvs = [C.label(ui, tz(za)), C.label(uj, tz(za)), C.label(uj, tz(zb)), C.label(ui, tz(zb))]
            else:
                uvs = [C.strip(band, ui), C.strip(band, uj), C.strip(band, uj), C.strip(band, ui)]
            if rings[k][1] < 1e-3 and rings[k + 1][1] < 1e-3: continue
            add_face(bm, uvl, None, uvs, smooth=True, verts=vs)
    # (the caps: fans round their middles, on vertices of their own (a hard edge))
    zb_, rb_ = rings[0]; zt_, rt_ = rings[-1]
    cb = bm.verts.new((0, 0, zb_)); ring_b = [bm.verts.new((rb_ * math.cos(t), rb_ * math.sin(t), zb_)) for t in ths]
    ct = bm.verts.new((0, 0, zt_)); ring_t = [bm.verts.new((rt_ * math.cos(t), rt_ * math.sin(t), zt_)) for t in ths]
    for i in range(SEG):
        j = (i + 1) % SEG
        add_face(bm, uvl, None, [C.strip("body", 0.5)] * 3, verts=[cb, ring_b[j], ring_b[i]])
        add_face(bm, uvl, None, [C.strip(top, 0.5)] * 3, verts=[ct, ring_t[i], ring_t[j]])


def can(bm, uvl, P, C):
    R, h = P["w"] / 2, P["h"]
    rings = [(0, R), (0.06 * h, R), (0.94 * h, R), (h, R)]
    lathe(bm, uvl, rings, ["cap", ("label", 0.06 * h, 0.94 * h), "cap"], C)


def bottle(bm, uvl, P, C):
    R, h = P["w"] / 2, P["h"]
    rings = [(0, R * 0.96), (0.02 * h, R), (0.10 * h, R), (0.56 * h, R), (0.62 * h, R), (0.74 * h, 0.45 * R), (0.82 * h, 0.38 * R),
             (0.82 * h + 0.01, 0.46 * R), (h, 0.46 * R)]
    bands = ["body", "body", ("label", 0.10 * h, 0.56 * h), "body", "body", "body", "cap", "cap"]
    lathe(bm, uvl, rings, bands, C)


SHAPES = {"box": box, "can": can, "bottle": bottle}
MATS = {}
for kk, kd in D["kinds"].items():
    m = bpy.data.materials.new("Prod27_" + kd["name"]); MATS[kk] = m


def export_fbx(ob, path):
    for o in SCN.objects: o.select_set(False)
    ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={"MESH"}, apply_unit_scale=True, global_scale=1.0,
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False, path_mode="STRIP")


out = {"units": "cm; Unreal axes; the label toward +X; origin mid footprint, bottom z 0", "products": {}}
idx = {kk: 0 for kk in D["kinds"]}
for P in D["products"]:
    kk = str(P["kind"]); i = idx[kk]; idx[kk] += 1
    assert i < N * N, f"kind {kk} has more products than {N * N} cells"
    C = Cell(i)
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap")
    SHAPES[P["shape"]](bm, uvl, P, C)
    me = bpy.data.meshes.new(P["id"]); bm.to_mesh(me); bm.free()
    me.materials.append(MATS[kk])
    ob = bpy.data.objects.new(P["id"], me); SCN.collection.objects.link(ob)
    vs = [v.co for v in me.vertices]
    lo = [min(v[k] for v in vs) for k in range(3)]; hi = [max(v[k] for v in vs) for k in range(3)]
    tris = sum(len(p.vertices) - 2 for p in me.polygons)
    export_fbx(ob, os.path.join(OUT, P["id"] + ".fbx"))
    out["products"][P["id"]] = {"fbx": P["id"] + ".fbx", "mesh": "SM_Prod27_" + P["id"], "slot": "Prod27_" + D["kinds"][kk]["name"], "cell": i,
                                "triangles": tris, "bounds_cm": {"min": [round(lo[0], 2), round(-hi[1], 2), round(lo[2], 2)],
                                                                 "max": [round(hi[0], 2), round(-lo[1], 2), round(hi[2], 2)]}}
    print("PROD27", P["id"], P["shape"], "cell", i, "triangles", tris)
jp = os.path.join(os.path.dirname(JS), "products27_meshes.json")
json.dump(out, open(jp, "w", encoding="utf-8"), indent=1)
print("PROD27 written", jp, len(out["products"]))

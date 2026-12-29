"""The list of 2026-12-24's kits' common Blender code (holy31.py, forge31.py, clanker31.py, port31.py, mage31.py import it): one way to make a
piece, one set of materials, one export.

- Units: metres in here; exported in UE's cm. A piece's origin is its middle at its foot, its FRONT is +X in Unreal (Blender +X too: the
  export keeps X and turns Y, as the project's other kits: UE = Blender (x, -y, z)).
- Materials are named "T31_<id>" after SourceArt/list31/textures31.json; 984 gives a slot of that name the instance MI_T31_<id>. UVs are in
  metres divided by the texture's own size ("tile_m" there), so a brick is a brick on every piece: `uv_box` lays them by the face's way.
  "T31_glow_<colour>" is a plain glowing slot (no texture): orange, amber, cyan, violet, green.
- `export(name)` joins the parts of the current piece (or keeps `moving` ones apart as their own files), writes <out>/<name>.fbx and .glb
  and notes its size, triangles, slots and the numbers given it into <out>/../<kit>.json.

    blender -b -P <kit>.py -- <out dir> [--only name,name] [--maps <dir of T31_*_D.png ...>]

Keep a piece under ~15 000 triangles unless it is a landmark (60 000); Nanite takes the static ones, a skinned one stays under 25 000."""
import json, math, os, sys
import bpy, bmesh
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
ART = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list31"))
ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = ARGS[0] if ARGS and not ARGS[0].startswith("--") else os.path.join(ART, "kits")
ONLY = ARGS[ARGS.index("--only") + 1].split(",") if "--only" in ARGS else []
MAPS = ARGS[ARGS.index("--maps") + 1] if "--maps" in ARGS else os.path.join(ART, "art31", "maps")
TEX = {t["id"]: t for t in json.load(open(os.path.join(ART, "textures31.json"), encoding="utf-8"))["textures"]}
GLOW = {"orange": (1.0, 0.28, 0.04), "amber": (1.0, 0.55, 0.16), "cyan": (0.15, 0.8, 1.0), "violet": (0.5, 0.22, 1.0), "green": (0.25, 1.0, 0.45)}
RECORD = {}


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"


def want(name): return not ONLY or name in ONLY


def tile_m(mat): return float(TEX.get(mat, {}).get("tile_m", 2.0))


def material(mid):
    """the slot T31_<mid>, with its painted maps for the GLB's look when they are there"""
    name = "T31_" + mid
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; b = nt.nodes["Principled BSDF"]
    if mid.startswith("glow_"):
        c = GLOW[mid[5:]]; b.inputs["Base Color"].default_value = (*c, 1); b.inputs["Emission Color"].default_value = (*c, 1); b.inputs["Emission Strength"].default_value = 4.0
        return m
    def img(suffix, colour):
        p = os.path.join(MAPS, f"T31_{mid}_{suffix}.png")
        if not os.path.exists(p): return None
        n = nt.nodes.new("ShaderNodeTexImage"); n.image = bpy.data.images.load(p, check_existing=True)
        n.image.colorspace_settings.name = "sRGB" if colour else "Non-Color"; return n
    d = img("D", True)
    if d: nt.links.new(d.outputs["Color"], b.inputs["Base Color"])
    n = img("N", False)
    if n:
        nm = nt.nodes.new("ShaderNodeNormalMap"); nt.links.new(n.outputs["Color"], nm.inputs["Color"]); nt.links.new(nm.outputs["Normal"], b.inputs["Normal"])
    o = img("ORM", False)
    if o:
        sp = nt.nodes.new("ShaderNodeSeparateColor"); nt.links.new(o.outputs["Color"], sp.inputs["Color"])
        nt.links.new(sp.outputs["Green"], b.inputs["Roughness"]); nt.links.new(sp.outputs["Blue"], b.inputs["Metallic"])
    e = img("E", True)
    if e: nt.links.new(e.outputs["Color"], b.inputs["Emission Color"]); b.inputs["Emission Strength"].default_value = 3.0
    return m


def link(bm_or_mesh, name, mat, smooth=False, matrix=None):
    me = bm_or_mesh
    if isinstance(bm_or_mesh, bmesh.types.BMesh):
        me = bpy.data.meshes.new(name); bmesh.ops.recalc_face_normals(bm_or_mesh, faces=bm_or_mesh.faces); bm_or_mesh.to_mesh(me); bm_or_mesh.free()
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
    if matrix is not None: ob.matrix_world = matrix
    me.materials.clear(); me.materials.append(material(mat))
    for p in me.polygons: p.use_smooth = smooth
    return ob


def uv_box(ob, mat=None, turn=0.0, offset=(0.0, 0.0)):
    """UVs in metres / tile by each face's own way (its local place before the object's transform, scaled as it stands)"""
    me = ob.data; uv = me.uv_layers.get("UVMap") or me.uv_layers.new(name="UVMap"); t = tile_m(mat or me.materials[0].name[4:])
    sc = ob.matrix_world.to_scale(); c, s = math.cos(turn), math.sin(turn)
    for p in me.polygons:
        n = p.normal; ax = max(range(3), key=lambda k: abs(n[k]))
        for li in p.loop_indices:
            v = me.vertices[me.loops[li].vertex_index].co; v = Vector((v.x * sc.x, v.y * sc.y, v.z * sc.z))
            a, b = ((v.y, v.z) if ax == 0 else (v.x, v.z) if ax == 1 else (v.x, v.y))
            uv.data[li].uv = ((a * c - b * s) / t + offset[0], (a * s + b * c) / t + offset[1])
    return ob


def box(size, at=(0, 0, 0), mat="marble_block", rot=(0, 0, 0), bevel=0.0, foot=True, name="box"):
    """a box of size (x, y, z) m; at: the middle of its foot (foot=False: its middle)"""
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts: v.co = Vector((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2] + (size[2] / 2 if foot else 0)))
    if bevel > 0: bmesh.ops.bevel(bm, geom=list(bm.edges), offset=min(bevel, min(size) * 0.45), segments=1, affect="EDGES")
    M = Matrix.Translation(at) @ Matrix.Rotation(rot[2], 4, "Z") @ Matrix.Rotation(rot[1], 4, "Y") @ Matrix.Rotation(rot[0], 4, "X")
    return uv_box(link(bm, name, mat, False, M), mat)


def lathe(profile, at=(0, 0, 0), mat="marble_smooth", seg=24, smooth=True, arc=2 * math.pi, name="lathe", rib=None):
    """a turned shape: profile [(radius, z), ...] from the foot up; rib=(count, depth): ribs on a dome. UVs by its girth and its line's length"""
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); t = tile_m(mat); full = abs(arc - 2 * math.pi) < 1e-6
    n = seg if full else seg + 1; rings = []
    R = max(max(r for r, _ in profile), 0.01); along = [0.0]
    for (r0, z0), (r1, z1) in zip(profile, profile[1:]): along.append(along[-1] + math.hypot(r1 - r0, z1 - z0))
    for r, z in profile:
        ring = []
        for k in range(n):
            a = arc * k / seg; q = r
            if rib: q = r * (1.0 + rib[1] * (0.5 + 0.5 * math.cos(a * rib[0])) ** 6)
            ring.append(bm.verts.new((q * math.cos(a), q * math.sin(a), z)))
        rings.append(ring)
    girth = round(2 * math.pi * R / t) or 1
    for i in range(len(rings) - 1):
        for k in range(seg):
            k1 = (k + 1) % n
            vs = [rings[i][k], rings[i][k1], rings[i + 1][k1], rings[i + 1][k]]
            uvs = [(k, i), (k + 1, i), (k + 1, i + 1), (k, i + 1)]
            keep = [(v, u) for j, (v, u) in enumerate(zip(vs, uvs)) if all((v.co - w.co).length > 1e-6 for w in vs[:j])]
            if len(keep) < 3: continue
            f = bm.faces.new([v for v, _ in keep])
            for lp, (_, u) in zip(f.loops, keep): lp[uvl].uv = (u[0] / seg * girth * (arc / (2 * math.pi)), along[u[1]] / t)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    return link(bm, name, mat, smooth, Matrix.Translation(at))


def tube(points, r, mat="iron_rivet", seg=10, name="tube", caps=True):
    """a pipe along points (m), its joints mitred"""
    P = [Vector(p) for p in points]; bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); t = tile_m(mat); rings = []; up = Vector((0, 0, 1)); L = 0.0; Ls = []
    ref = None
    for i, p in enumerate(P):
        a = (P[i] - P[i - 1]).normalized() if i else (P[1] - P[0]).normalized(); b = (P[i + 1] - P[i]).normalized() if i + 1 < len(P) else a
        d = (a + b).normalized() if (a + b).length > 1e-4 else a
        if ref is None: ref = (up if abs(d.dot(up)) < 0.9 else Vector((1, 0, 0)))
        s = d.cross(ref).normalized(); u = s.cross(d).normalized(); ref = u; k = 1.0 / max(d.dot(b), 0.35)
        rings.append([bm.verts.new(p + (s * math.cos(q) + u * math.sin(q)) * r * (k if False else 1.0)) for q in [2 * math.pi * j / seg for j in range(seg)]])
        L += (P[i] - P[i - 1]).length if i else 0.0; Ls.append(L)
    g = max(1, round(2 * math.pi * r / t * 4)) / 4
    for i in range(len(rings) - 1):
        for k in range(seg):
            f = bm.faces.new([rings[i][k], rings[i][(k + 1) % seg], rings[i + 1][(k + 1) % seg], rings[i + 1][k]])
            for lp, (a, b) in zip(f.loops, ((k, i), (k + 1, i), (k + 1, i + 1), (k, i + 1))): lp[uvl].uv = (a / seg * g, Ls[b] / t)
    if caps: bm.faces.new(rings[0]); bm.faces.new(rings[-1])
    return link(bm, name, mat, True)


def prism(outline, depth, at=(0, 0, 0), mat="marble_block", axis="X", rot_z=0.0, name="prism"):
    """a flat outline [(across, up), ...] made depth m thick along axis (X: it faces +X), its middle at `at`"""
    bm = bmesh.new(); vs = [bm.verts.new((-depth / 2, a, b)) for a, b in outline]; f = bm.faces.new(vs)
    r = bmesh.ops.extrude_face_region(bm, geom=[f]); bmesh.ops.translate(bm, vec=(depth, 0, 0), verts=[e for e in r["geom"] if isinstance(e, bmesh.types.BMVert)])
    M = Matrix.Translation(at) @ Matrix.Rotation(rot_z + (math.pi / 2 if axis == "Y" else 0.0), 4, "Z")
    return uv_box(link(bm, name, mat, False, M), mat)


def card(w, h, at=(0, 0, 0), mat="banner_crimson", rot_z=0.0, bow=0.0, seg=6, uv=(0, 0, 1, 1), name="card"):
    """a hanging cloth w x h m facing +X, its top at `at`; drawn over the whole picture (uv); bowed out by bow m in its middle; both faces"""
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); g = []
    for i in range(seg + 1):
        f = i / seg; x = bow * math.sin(math.pi * f)
        g.append([bm.verts.new((x, s * w / 2, -h * f)) for s in (-1, 1)])
    for i in range(seg):
        q = bm.faces.new([g[i + 1][0], g[i + 1][1], g[i][1], g[i][0]])
        for lp, (a, b) in zip(q.loops, ((0, 1 - (i + 1) / seg), (1, 1 - (i + 1) / seg), (1, 1 - i / seg), (0, 1 - i / seg))):
            lp[uvl].uv = (uv[0] + a * (uv[2] - uv[0]), uv[1] + b * (uv[3] - uv[1]))
    ob = link(bm, name, mat, True, Matrix.Translation(at) @ Matrix.Rotation(rot_z, 4, "Z"))
    s = ob.modifiers.new("t", "SOLIDIFY"); s.thickness = 0.02
    return ob


def uv_strip(ob, mat, z0, z1, along="y"):
    """a band's faces that look out: the picture's height over z0..z1 m, its length by tile_m (a frieze, a rune band)"""
    me = ob.data; uv = me.uv_layers.get("UVMap") or me.uv_layers.new(name="UVMap"); t = tile_m(mat); M = ob.matrix_world
    for p in me.polygons:
        for li in p.loop_indices:
            v = M @ me.vertices[me.loops[li].vertex_index].co
            uv.data[li].uv = ((v.y if along == "y" else v.x) / t, (v.z - z0) / (z1 - z0))
    return ob


def uv_panel(ob, y0, y1, z0, z1):
    """a picture shown once on the faces that look along X, over y0..y1 and z0..z1 m (a window, a panel)"""
    me = ob.data; uv = me.uv_layers.get("UVMap") or me.uv_layers.new(name="UVMap"); M = ob.matrix_world
    for p in me.polygons:
        for li in p.loop_indices:
            v = M @ me.vertices[me.loops[li].vertex_index].co; uv.data[li].uv = ((v.y - y0) / (y1 - y0), (v.z - z0) / (z1 - z0))
    return ob


def arch(w, h, spring, n=7, pointed=True, y=0.0, z=0.0):
    """an arch's outline [(across, up)] from its foot left round to its foot right: w wide, h high in all, its curve from `spring` up"""
    r = h - spring; out = [(y - w / 2, z), (y - w / 2, z + spring)]
    if pointed and r > w / 2 + 1e-4:          # (a rise lower than half the width: a round or flattened arch)
        # (two arcs, each struck from a centre on the springing line, meeting at the crown)
        R_ = (r * r + (w / 2) ** 2) / w; a1 = math.acos(max(-1.0, min(1.0, (R_ - w / 2) / R_)))
        L = [(y - w / 2 + R_ - R_ * math.cos(a1 * i / n), z + spring + R_ * math.sin(a1 * i / n)) for i in range(1, n + 1)]
        out += L + [(2 * y - a, b) for a, b in reversed(L[:-1])]
    else:
        out += [(y - w / 2 * math.cos(math.pi * i / (2 * n)), z + spring + r * math.sin(math.pi * i / (2 * n))) for i in range(1, 2 * n)]
    return out + [(y + w / 2, z + spring), (y + w / 2, z)]


def cut(ob, *cutters):
    """the cutters taken out of ob (exact boolean); its UVs laid again by its faces"""
    mat = ob.data.materials[0].name[4:]
    for c in cutters:
        m = ob.modifiers.new("cut", "BOOLEAN"); m.operation = "DIFFERENCE"; m.solver = "EXACT"; m.object = c
        me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get())); ob.modifiers.clear(); ob.data = me
        bpy.data.objects.remove(c, do_unlink=True)
    ob.data.materials.clear(); ob.data.materials.append(material(mat))
    for p in ob.data.polygons: p.material_index = 0
    return uv_box(ob, mat)


def ring(outline, width, depth, at=(0, 0, 0), mat="gold_leaf", closed=False, rot_z=0.0, name="ring"):
    """a moulding width m wide round the outside of an open outline [(across, up)] (an arch's), depth m thick, its middle at `at`"""
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); t = tile_m(mat); P = [Vector((0, a, b)) for a, b in outline]; Q = []
    for i, p in enumerate(P):
        a = (P[i] - P[i - 1]).normalized() if i else (P[1] - P[0]).normalized(); b = (P[i + 1] - P[i]).normalized() if i + 1 < len(P) else a
        d = (a + b).normalized() if (a + b).length > 1e-4 else a; n = Vector((0, -d.z, d.y)); Q.append(p + n * width / max(0.4, d.dot(b)))
    c = [(P, -depth / 2), (P, depth / 2), (Q, depth / 2), (Q, -depth / 2)]
    R_ = [[bm.verts.new((x, v.y, v.z)) for v in L] for L, x in c]; s = 0.0
    for i in range(len(P) - 1):
        s1 = s + (P[i + 1] - P[i]).length
        for k in range(4):
            k1 = (k + 1) % 4; f = bm.faces.new([R_[k][i], R_[k][i + 1], R_[k1][i + 1], R_[k1][i]]); w = width if k in (1, 3) else depth
            for lp, u in zip(f.loops, ((s, 0), (s1, 0), (s1, w), (s, w))): lp[uvl].uv = (u[0] / t, u[1] / t)
        s = s1
    for e in (0, -1): bm.faces.new([R_[k][e] for k in range(4)])
    return link(bm, name, mat, False, Matrix.Translation(at) @ Matrix.Rotation(rot_z, 4, "Z"))


def copy(ob, at=(0, 0, 0), rot_z=0.0):
    c = ob.copy(); c.data = ob.data.copy(); bpy.context.scene.collection.objects.link(c)
    c.matrix_world = Matrix.Translation(at) @ Matrix.Rotation(rot_z, 4, "Z") @ ob.matrix_world; return c


def join(obs, name):
    """the parts applied (modifiers, transforms) and joined, their slots merged by name"""
    bpy.ops.object.select_all(action="DESELECT"); dg = bpy.context.evaluated_depsgraph_get(); made = []
    for o in obs:
        me = bpy.data.meshes.new_from_object(o.evaluated_get(dg)); me.transform(o.matrix_world)
        if o.matrix_world.determinant() < 0: me.flip_normals()
        n = bpy.data.objects.new(o.name + "_j", me); bpy.context.scene.collection.objects.link(n); made.append(n)
    for o in obs: bpy.data.objects.remove(o, do_unlink=True)
    for m in made: m.select_set(True)
    bpy.context.view_layer.objects.active = made[0]
    if len(made) > 1: bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active; ob.name = ob.data.name = name
    bpy.ops.object.material_slot_remove_unused(); return ob


def parts(): return [o for o in bpy.context.scene.objects if o.type == "MESH"]


LIFT = 0.006          # (m)


def lift(ob, dry=False):
    """where two parts of a joined piece have a face in one plane, overlapping, the smaller face stands LIFT out (a third over it twice that):
    at one depth the eye saw now the one, now the other, in patches from frame to frame (under Kethrys Spire's bridges, the user's video of
    2026-12-27). Returns how many faces were lifted (dry: how many would be, nothing moved)."""
    import numpy as np, coplanar34
    me = ob.data; me.calc_loop_triangles(); tr = me.loop_triangles; uv = me.uv_layers.active.data if me.uv_layers else None
    if len(tr) < 2: return 0
    co = np.array([v.co[:] for v in me.vertices]); vi = np.array([t.vertices[:] for t in tr]); po = np.array([t.polygon_index for t in tr]); mt = np.array([t.material_index for t in tr])
    U = np.array([[uv[l].uv[:] for l in t.loops] for t in tr]) if uv else np.zeros((len(tr), 3, 2))
    # the parts (what hangs together by its corners) and the flat faces (polygons side by side in one plane)
    def find(p, a):
        while p[a] != a: p[a] = p[p[a]]; a = p[a]
        return a
    part = list(range(len(me.vertices))); flat = list(range(len(me.polygons))); by = {}
    for e in me.edges: part[find(part, e.vertices[0])] = find(part, e.vertices[1])
    for p in me.polygons:
        for k in p.edge_keys: by.setdefault(k, []).append(p.index)
    for ps in by.values():
        for b in ps[1:]:
            if me.polygons[ps[0]].normal.dot(me.polygons[b].normal) > 0.99999: flat[find(flat, ps[0])] = find(flat, b)
    pr = {}
    for i, j, s in coplanar34.overlaps(co[vi], U, mt):
        if find(part, int(vi[i][0])) == find(part, int(vi[j][0])): continue
        a, b = sorted((find(flat, int(po[i])), find(flat, int(po[j])))); pr[a, b] = pr.get((a, b), 0.0) + s
    pr = [k for k, s in pr.items() if s > 5e-4 and k[0] != k[1]]
    if not pr: return 0
    area = {}; mem = {}
    for p in me.polygons: f = find(flat, p.index); area[f] = area.get(f, 0.0) + p.area; mem.setdefault(f, []).append(p)
    near = {}
    for a, b in pr: near.setdefault(a, set()).add(b); near.setdefault(b, set()).add(a)
    lev = {}
    for f in sorted(near, key=lambda f: (-round(area[f], 5), f)): s = {lev[g] for g in near[f] if g in lev}; lev[f] = next(k for k in range(len(s) + 1) if k not in s)
    if dry: return sum(1 for k in lev.values() if k)
    want = {}
    for f, k in lev.items():
        if k:
            for p in mem[f]:
                for v in p.vertices: want.setdefault(v, []).append((p.normal.copy(), k * LIFT))
    for v, w in want.items():
        # (a corner of several lifted faces goes where all of them are out by their own)
        d = np.linalg.lstsq(np.array([n[:] for n, _ in w]), np.array([q for _, q in w]), rcond=1e-3)[0]; m = 3 * max(q for _, q in w); d *= min(1.0, m / max(np.linalg.norm(d), 1e-9))
        me.vertices[v].co = co[v] + d
    me.update(); return sum(1 for k in lev.values() if k)


def export(name, kit, obs=None, **numbers):
    """the current scene's parts as one piece: <OUT>/<name>.fbx and .glb, its record; the scene cleared of them"""
    ob = join(obs or parts(), name); os.makedirs(OUT, exist_ok=True); me = ob.data; numbers["lifted"] = lift(ob); me.calc_loop_triangles()
    lo = [min(v.co[k] for v in me.vertices) for k in range(3)]; hi = [max(v.co[k] for v in me.vertices) for k in range(3)]
    bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, object_types={"MESH"}, axis_forward="-Y", axis_up="Z", global_scale=1.0,
                             apply_unit_scale=True, mesh_smooth_type="FACE", use_tspace=True, add_leaf_bones=False, bake_anim=False)
    bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, name + ".glb"), use_selection=True, export_format="GLB", export_yup=True)
    RECORD[name] = {"size_m": [round(hi[k] - lo[k], 3) for k in range(3)], "min_m": [round(x, 3) for x in lo], "max_m": [round(x, 3) for x in hi],
                    "tris": len(me.loop_triangles), "slots": [m.name for m in me.materials], **numbers}
    print("KIT31", name, RECORD[name]); bpy.data.objects.remove(ob, do_unlink=True)
    p = os.path.join(ART, kit + ".json"); d = json.load(open(p, encoding="utf-8")) if os.path.exists(p) else {}
    d[name] = RECORD[name]; json.dump(dict(sorted(d.items())), open(p, "w", encoding="utf-8", newline="\n"), indent=1)

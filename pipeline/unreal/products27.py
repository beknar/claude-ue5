"""products27.py: run by 976_improvements27.py for its parts products and products_lineup (not run on its own).
The user's list of 2026-12-11 (docs/improvements27.txt; its plan docs/improvements27_plan.md): its stage for the fixes' assets, by part
(each PR of the list adds its own).

    976_improvements27.py products [check]
        PR 6, "the shops' products with labels and pictures" (Heaven's shops' gondolas were merged boxes of flat colours, 946's gondola21()).
        From SourceArt/list27/products27.json:
          - its painted goods: pipeline/blender_numpy/products27_meshes.py's meshes (SourceArt/list27/products27_meshes/<id>.fbx) imported
            in place as /Game/RandomDungeon/Heaven/Products27/SM_Prod27_<id>, each in its kind's material MI_HV_Prod27_<kind> (M_HV_Prod27:
            the atlas T_HV_Prod27_<kind> from products27_paint.py atlas, SourceArt/list27/products27_art/T_HV_Prod27_<kind>.png);
          - the packs' own textured goods it names (the Gas Station's groceries, the soda cans, the school's pill bottles, the hospital's
            pills and bottles, the bicycle shop's cans, sprays and bottles, the spray cans and a toolbox): each measured (its box after its
            yaw, its vertices at LOD 0) and left out, said, where it does not fit a shelf or passes the vertex budget (pack_rules);
          - for each gondola kind (0 grocery, 1 pharmacy, 2 hardware) `variants` gondolas, SM_HV_Gondola27_<kind>_<variant>_r<revision>
            under Heaven's meshes: 946's gondola (the same frame: base, spine, end panels, four shelves a side at 10, 50, 90 and 130 cm,
            90 x 120 x 170 cm) with each shelf one of the kind's categories (the json's order, turned by the variant), the goods of that
            category in groups of two to six facings side by side, their labels at the shelf's front edge facing its aisle (the -X side's
            turned round), two rows deep where they fit, small boxes stacked two high, a price tag on the shelf's edge under each group;
            merged with Heaven's boxes (heaven_kit.merge), one simple box its collision;
          - brokenspire's pieces Heaven.Gondola27_<kind>_<variant> (Heaven.Gondola21_<kind>'s entry as text, its mesh the new one): the code
            takes them under rd.Products27 (C++ RD/RDList27f.cpp: a variant by the gondola's row and place; rd.Products27 0 lays 946's);
          - SourceArt/list27/products27_layout.json: each gondola's goods' faces (side, y, z, the face's x) and those of 946's three,
            for 884 products27, which reads the faces where they project.
        A gondola mesh already made at this revision is used again, never deleted (the level's pieces point at it): a changed catalogue or
        layout takes the json's next revision. check: import, measure and lay out; nothing written on the level. Then 869.
    976_improvements27.py products_lineup <dir>
        every pack candidate pictured alone from its four sides on the scratch level (base colour), to read which way its label faces
        (pack_yaw in the json); the pictures <dir>/products27_<kind>_<side>.png with the candidates in the json's order left to right.

Make the goods first:
    python pipeline/blender_numpy/products27_paint.py paint claude_ue5/SourceArt/list27/products27.json claude_ue5/SourceArt/list27/products27_art
    (look at products27_paint.py sheet's contact sheets; pick / reject in the json), then products27_paint.py atlas (the same arguments);
    blender -b -P pipeline/blender_numpy/products27_meshes.py -- claude_ue5/SourceArt/list27/products27.json claude_ue5/SourceArt/list27/products27_meshes
Run on the editor with any level open (it opens brokenspire and saves it), play stopped.
Args: parts, comma separated, then the part's own."""
import os, sys, json, math, random, importlib, gc
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import heaven_kit as hk; importlib.reload(hk)

V = unreal.Vector
EAL = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
MAP = "/Game/RandomDungeon/Maps/brokenspire"
SCRATCH = "/Game/RandomLevel/Test/rl_scratch"
HERE = os.path.dirname(os.path.abspath(__file__))
SA27 = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list27"))
REPORT = []
ARGS = [a for a in sys.argv[1:] if not a.startswith("-")]
PARTS_ASKED = (ARGS[0] if ARGS else "products").split(",")
CHECK = "check" in ARGS[1:]


def gen():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."):
        w = ues.get_editor_world()
        if SCRATCH in w.get_path_name(): les.save_current_level()
        les.load_level(MAP)
        unreal.SystemLibrary.execute_console_command(None, "obj gc")
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


# ================================================================================================ PR 6: the products
P27 = "/Game/RandomDungeon/Heaven/Products27"
# (946's gondola: its shelves' boards (z of the board's bottom), the goods' floor 2 cm over it, the room to the next board)
LEVELS21 = [10, 50, 90, 130]
FRONT27 = 44.0          # (the goods' front face, 1 cm in from the board's edge at 45)
BACK27 = 3.0            # (the spine's face)
SPAN27 = 57.0           # (the goods between -57 and +57 along the gondola, inside its end panels)
CLEAR27 = 37.0          # (the highest a good stands: 38 cm between boards, 1 cm spare)


def pload():
    return json.load(open(os.path.join(SA27, "products27.json"), encoding="utf-8"))


def folder(p):
    if not EAL.does_directory_exist(p): EAL.make_directory(p)


def gondola21_faces(kind):
    """946's gondola21(kind) laid out again with its own draws (random.Random(2100 + kind), the same calls in the same order): each good's
    front face (side, y0, y1, z0, z1, the face's x), for the test's measure of the flat colours"""
    rr = random.Random(2100 + kind)
    goods = {0: 7, 1: 6, 2: 6}[kind]
    faces = []
    for sgn in (-1, 1):
        for z in LEVELS21:
            y = -57.0
            while True:
                w = rr.uniform(7.0, 17.0)
                if y + w > 57.0: break
                d = rr.uniform(24.0, 38.0); h = rr.uniform(11.0, 34.0)
                rr.choice(range(goods))          # (946's colour draw: a choice among the kind's list, its length the same)
                faces.append([sgn, round(y, 2), round(y + w, 2), z + 2, round(z + 2 + h, 2), round(sgn * (3.0 + d), 2), "flat"])
                y += w + rr.uniform(0.6, 2.0)
    return faces


def import_texture(png, name):
    f = os.path.join(SA27, "products27_art", png)
    assert os.path.exists(f), f"976 products: no {f} (products27_paint.py atlas first)"
    tk = unreal.AssetImportTask(); tk.filename = f; tk.destination_path = P27; tk.destination_name = name
    tk.replace_existing = True; tk.automated = True; tk.save = False
    AT.import_asset_tasks([tk])
    t = unreal.load_asset(f"{P27}/{name}")
    assert t, f"976 products: {png} not imported"
    t.set_editor_property("srgb", True)
    EAL.save_loaded_asset(t, False)
    REPORT.append(f"products: texture {name} {t.blueprint_get_size_x()} x {t.blueprint_get_size_y()}")
    return t


def prod_master():
    """M_HV_Prod27: the atlas (Atlas) as the base colour, Roughness, Specular; made again in place (its instances keep it as their parent)"""
    path = P27 + "/M_HV_Prod27"
    if EAL.does_asset_exist(path):
        m = unreal.load_asset(path); MEL.delete_all_material_expressions(m)
    else:
        m = AT.create_asset("M_HV_Prod27", P27, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("used_with_instanced_static_meshes", True)
    try: m.set_editor_property("used_with_nanite", True)
    except Exception as e_: REPORT.append(f"products: used_with_nanite not set ({e_})")
    t = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -600, -100)
    t.set_editor_property("parameter_name", "Atlas"); t.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    t.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/DefaultTexture"))
    assert MEL.connect_material_property(t, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    r = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -600, 200)
    r.set_editor_property("parameter_name", "Roughness"); r.set_editor_property("default_value", 0.5)
    assert MEL.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    s = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -600, 320)
    s.set_editor_property("parameter_name", "Specular"); s.set_editor_property("default_value", 0.4)
    assert MEL.connect_material_property(s, "", unreal.MaterialProperty.MP_SPECULAR)
    print("976 compiling M_HV_Prod27")
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    return m


ROUGH27 = {"grocery": 0.55, "pharmacy": 0.45, "hardware": 0.5}


def prod_instance(master, kname, tex):
    name = f"MI_HV_Prod27_{kname}"; path = f"{P27}/{name}"
    mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else AT.create_asset(name, P27, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, master)
    MEL.set_material_instance_texture_parameter_value(mi, "Atlas", tex)
    MEL.set_material_instance_scalar_parameter_value(mi, "Roughness", ROUGH27.get(kname, 0.5))
    MEL.update_material_instance(mi); EAL.save_loaded_asset(mi, False)
    got = mi.get_editor_property("texture_parameter_values")
    assert any(str(x.parameter_info.name) == "Atlas" and x.parameter_value == tex for x in got), f"976 products: {name}'s atlas not set"
    return mi


def import_product(pid, slot, mi):
    f = os.path.join(SA27, "products27_meshes", pid + ".fbx")
    assert os.path.exists(f), f"976 products: no {f} (products27_meshes.py first)"
    o = unreal.FbxImportUI(); o.import_mesh = True; o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False
    o.static_mesh_import_data.combine_meshes = True; o.static_mesh_import_data.auto_generate_collision = False
    o.static_mesh_import_data.generate_lightmap_u_vs = False
    tk = unreal.AssetImportTask(); tk.filename = f; tk.destination_path = P27; tk.destination_name = "SM_Prod27_" + pid
    tk.replace_existing = True; tk.automated = True; tk.save = False; tk.options = o
    AT.import_asset_tasks([tk])
    m = unreal.load_asset(f"{P27}/SM_Prod27_{pid}")
    assert m, f"976 products: {pid}.fbx not imported"
    slots = [str(s.get_editor_property("material_slot_name")) for s in m.get_editor_property("static_materials")]
    assert len(slots) == 1 and slots[0].startswith(slot), f"976 products: SM_Prod27_{pid}'s slots {slots}, not {slot}"
    m.set_material(0, mi)
    unreal.EditorStaticMeshLibrary.remove_collisions(m)
    EAL.save_loaded_asset(m, False)
    return m


def yaw_box(b, yaw):
    """a mesh's box (min, max) turned by yaw (a multiple of 90): its size along X, Y, its middle's offset in the turned frame, its bottom"""
    cx, cy = (b.min.x + b.max.x) / 2, (b.min.y + b.max.y) / 2
    sx, sy = b.max.x - b.min.x, b.max.y - b.min.y
    a = math.radians(yaw); c, s = round(math.cos(a)), round(math.sin(a))
    rx, ry = c * cx - s * cy, s * cx + c * cy
    if abs(s) == 1: sx, sy = sy, sx
    return sx, sy, b.max.z - b.min.z, rx, ry, b.min.z


def measure_packs(D):
    """the kinds' pack goods that fit a shelf: {kind: [{mesh, path, d, w, h, ox, oy, zmin, yaw, verts}]}; the rest said"""
    R = D["pack_rules"]; out = {}
    for kk, paths in D["packs"].items():
        ok = []; skipped = []
        for path in paths:
            m = unreal.load_asset(path) if EAL.does_asset_exist(path) else None
            if not m: skipped.append((path.split("/")[-1], "missing")); continue
            yaw = float(D["pack_yaw"].get(path, 0.0))
            d, w, h, ox, oy, zmin = yaw_box(m.get_bounding_box(), yaw)
            try: nv = unreal.EditorStaticMeshLibrary.get_number_verts(m, 0)
            except Exception: nv = -1
            why = None
            if nv <= 0 or nv > R["max_verts"]: why = f"{nv} vertices"
            elif not (R["min_h"] <= h <= R["max_h"]): why = f"{h:.1f} cm high"
            elif w > R["max_w"] or d > R["max_d"] or w < 2.0 or d < 2.0: why = f"{w:.1f} x {d:.1f} cm"
            if why: skipped.append((path.split("/")[-1], why)); continue
            ok.append({"mesh": m, "path": path, "d": d, "w": w, "h": h, "ox": ox, "oy": oy, "zmin": zmin, "yaw": yaw, "verts": nv})
        out[kk] = ok
        REPORT.append(f"products: kind {kk} packs: {len(ok)} laid ({', '.join(x['path'].split('/')[-1] + ' %.0fx%.0fx%.0f %dv' % (x['w'], x['d'], x['h'], x['verts']) for x in ok)}); "
                      f"left out {len(skipped)}: {skipped}")
    return out


def layout27(kind, variant, D, painted, packs):
    """one gondola's goods: [{src, mesh, x, y, z, yaw, d, w, h, ox, oy, zmin}] in the gondola's frame, its tags [(y, z)] a side, its faces
    [[side, y0, y1, z0, z1, x_face, src]]"""
    rr = random.Random(27000 + kind * 10 + variant)
    cats = D["kinds"][str(kind)]["cats"]
    items, tags, faces = [], [], []
    for si, sgn in enumerate((1, -1)):
        for li, z in enumerate(LEVELS21):
            cat = cats[(variant * 3 + si * 4 + li) % len(cats)]
            pool = packs if cat == "pack" else [p for p in painted if p["cat"] == cat]
            pool = [p for p in pool if p["h"] <= CLEAR27 and p["w"] <= 2 * SPAN27]
            if not pool:
                others = sorted({p["cat"] for p in painted}); pool = [p for p in painted if p["cat"] == others[rr.randrange(len(others))]]
                pool = [p for p in pool if p["h"] <= CLEAR27]
            assert pool, f"976 products: kind {kind}'s shelf {cat} has no good under {CLEAR27} cm"
            z0 = z + 2.0
            y = -SPAN27; last = None
            while True:
                cand = [p for p in pool if p is not last] or pool
                p = cand[rr.randrange(len(cand))]; last = p
                w, d, h = p["w"], p["d"], p["h"]
                n =rr.randint(3, 6) if w < 8.0 else rr.randint(2, 4)
                while n > 0 and y + n * (w + 0.4) > SPAN27: n -= 1
                if n == 0:
                    # (the shelf's end: the narrowest of the pool that still fits, else done)
                    fit = [q for q in pool if y + q["w"] + 0.4 <= SPAN27 and q["h"] <= CLEAR27]
                    if not fit: break
                    p = min(fit, key=lambda q: q["w"]); w, d, h = p["w"], p["d"], p["h"]; n = 1
                src = "pack" if "path" in p else "paint"
                rows = 1 if src == "pack" else max(1, min(2, int((FRONT27 - BACK27) // (d + 0.5))))
                stack = 2 if (src == "paint" and p["shape"] == "box" and 2 * h + 0.3 <= CLEAR27 and h <= 16.0) else 1
                g0 = y
                for k in range(n):
                    yc = y + w / 2
                    for r in range(rows):
                        xc = FRONT27 - d / 2 - r * (d + 0.5)
                        for s_ in range(stack):
                            items.append({"src": src, "p": p, "x": sgn * xc, "y": yc, "z": z0 + s_ * (h + 0.3), "yaw": 0.0 if sgn > 0 else 180.0})
                    faces.append([sgn, round(y, 2), round(y + w, 2), round(z0, 2), round(z0 + stack * h + (stack - 1) * 0.3, 2), sgn * FRONT27,
                                  src if src == "paint" else "pack:" + p["path"].split("/")[-1]])
                    y += w + 0.4
                tags.append((sgn, (g0 + y) / 2, z))
                y += 1.0
    return items, tags, faces


def frame27():
    """946's gondola frame (gondola21's base, spine, end panels and boards), its boxes in Heaven's kit"""
    parts = [(-45, 45, -60, 60, 0, 10, "dark"), (-2, 2, -60, 60, 10, 170, "white"), (-45, 45, -61, -59, 0, 170, "steel"), (-45, 45, 59, 61, 0, 170, "steel")]
    for sgn in (-1, 1):
        for z in LEVELS21:
            parts.append((2 if sgn > 0 else -45, 45 if sgn > 0 else -2, -59, 59, z, z + 2, "white"))
    return parts


def build_gondola(name, items, tags, mats):
    """the frame's boxes, the goods and the tags spawned about the world's origin, merged into HVM/name; its collision one box"""
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    acts = []
    def box(x0, x1, y0, y1, z0, z1, mk):
        a = eas.spawn_actor_from_object(cube, V((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
        a.set_actor_scale3d(V(max(x1 - x0, 0.2) / 100.0, max(y1 - y0, 0.2) / 100.0, max(z1 - z0, 0.2) / 100.0))
        a.static_mesh_component.set_material(0, mats[mk]); acts.append(a)
    for b in frame27(): box(*b)
    for sgn, yc, z in tags:
        x0 = 45.0 if sgn > 0 else -45.6
        box(x0, x0 + 0.6, yc - 2.4, yc + 2.4, z - 1.6, z + 2.0, "white")
    for it in items:
        p = it["p"]
        if it["src"] == "paint":
            a = eas.spawn_actor_from_object(p["mesh"], V(it["x"], it["y"], it["z"]), unreal.Rotator(roll=0, pitch=0, yaw=it["yaw"]))
        else:
            yaw = p["yaw"] + it["yaw"]
            # (the pack mesh's own box middle turned by her side's half turn: the box's middle where the good's place is)
            ox, oy = (p["ox"], p["oy"]) if it["yaw"] == 0.0 else (-p["ox"], -p["oy"])
            a = eas.spawn_actor_from_object(p["mesh"], V(it["x"] - ox, it["y"] - oy, it["z"] - p["zmin"]), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
        acts.append(a)
    hk.merge(acts, name)
    m = unreal.load_asset(f"{hk.HVM}/{name}")
    assert m, f"976 products: the merge made no {name}"
    unreal.EditorStaticMeshLibrary.remove_collisions(m)
    unreal.EditorStaticMeshLibrary.add_simple_collisions(m, unreal.ScriptingCollisionShapeType.BOX)
    bs = m.get_editor_property("body_setup")
    if bs: bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    EAL.save_loaded_asset(m, False)
    return m


def products():
    D = pload()
    MJ = json.load(open(os.path.join(SA27, "products27_meshes.json"), encoding="utf-8"))["products"]
    folder(P27)
    master = prod_master()
    mis = {}
    for kk, kd in D["kinds"].items():
        tex = import_texture(f"T_HV_Prod27_{kd['name']}.png", f"T_HV_Prod27_{kd['name']}")
        mis[kk] = prod_instance(master, kd["name"], tex)
    painted = {kk: [] for kk in D["kinds"]}
    for p in D["products"]:
        kk = str(p["kind"]); mj = MJ.get(p["id"])
        assert mj, f"976 products: {p['id']} not in products27_meshes.json (products27_meshes.py again)"
        m = import_product(p["id"], mj["slot"], mis[kk])
        b = m.get_bounding_box()
        # (the mesh's size against the catalogue's: products27_meshes.py made it from the same numbers)
        sz = (b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z)
        want = (p["d"] if p["shape"] == "box" else p["w"], p["w"], p["h"])
        assert all(abs(a - w_) < 0.6 for a, w_ in zip(sz, want)), f"976 products: SM_Prod27_{p['id']} is {sz}, the catalogue says {want}"
        painted[kk].append(dict(p, mesh=m, d=sz[0]))
    REPORT.append(f"products: {sum(len(v) for v in painted.values())} painted goods imported under {P27}")
    packs = measure_packs(D)
    g = gen()
    mats = hk.materials()
    rev = int(D["revision"]); nv = int(D["variants"])
    lay = {"revision": rev, "about": "976 products: each gondola's goods' front faces in its own frame (side +1 the +X aisle, -1 the -X; y0, y1, z0, z1, the face's x; "
                                      "paint, pack:<mesh> or flat); 'old' 946's gondola21 faces, for 884 products27", "gondolas": {}, "old": {}}
    add = {}
    for kk in sorted(D["kinds"]):
        k = int(kk)
        lay["old"][kk] = gondola21_faces(k)
        for v in range(nv):
            items, tags, faces = layout27(k, v, D, painted[kk], packs.get(kk, []))
            name = f"SM_HV_Gondola27_{k}_{v}_r{rev}"
            path = f"{hk.HVM}/{name}"
            made = False
            if CHECK: m = unreal.load_asset(path) if EAL.does_asset_exist(path) else None
            elif EAL.does_asset_exist(path): m = unreal.load_asset(path)
            else: m = build_gondola(name, items, tags, mats); made = True
            verts = unreal.EditorStaticMeshLibrary.get_number_verts(m, 0) if m else None
            secs = m.get_num_sections(0) if m else None
            lay["gondolas"][f"{k}_{v}"] = {"mesh": name, "piece": f"Heaven.Gondola27_{k}_{v}", "items": len(items), "faces": faces,
                                           "pack_items": sum(1 for i in items if i["src"] == "pack"), "verts": verts, "sections": secs}
            REPORT.append(f"products: {name} {'made' if made else ('used again' if m else 'not made (check)')}: {len(items)} goods "
                          f"({sum(1 for i in items if i['src'] == 'pack')} the packs'), {len(faces)} faces, {verts} vertices, {secs} sections")
            if m: add[f"Heaven.Gondola27_{k}_{v}"] = (m, kk)
    json.dump(lay, open(os.path.join(SA27, "products27_layout.json"), "w", encoding="utf-8"), indent=1)
    REPORT.append(f"products: SourceArt/list27/products27_layout.json written ({len(lay['gondolas'])} gondolas)")
    if CHECK:
        REPORT.append("products: check: nothing written on the level"); return
    # ---- the pieces: Heaven.Gondola21_<k>'s entry as text, the new mesh
    tp = g.get_editor_property("pieces")
    for key, (m, kk) in add.items():
        base = tp.get(unreal.Name(f"Heaven.Gondola21_{kk}"))
        assert base and base.mesh, f"976 products: no Heaven.Gondola21_{kk} (946 shops first)"
        p = unreal.RDPiece(); p.import_text(base.export_text()); p.mesh = m
        tp[unreal.Name(key)] = p
    g.set_editor_property("pieces", tp)
    got = g.get_editor_property("pieces")
    for key, (m, kk) in add.items():
        q = got.get(unreal.Name(key)); assert q and q.mesh == m, f"976 products: {key} read back other than written"
    g.modify(); les.save_current_level()
    REPORT.append(f"products: {len(add)} pieces on brokenspire ({', '.join(sorted(add))}); then 869")


def products_lineup():
    out = ARGS[1] if len(ARGS) > 1 else None
    assert out, "976 products_lineup <dir>"
    os.makedirs(out, exist_ok=True)
    D = pload()
    unreal.EditorLoadingAndSavingUtils.load_map(SCRATCH)
    world = ues.get_editor_world()
    O = V(0.0, 0.0, 300000.0)
    try:
        for kk, paths in D["packs"].items():
            ms = [(p, unreal.load_asset(p)) for p in paths if EAL.does_asset_exist(p)]
            acts = []
            for i, (p, m) in enumerate(ms):
                b = m.get_bounding_box()
                at = O + V(0.0, (i - (len(ms) - 1) / 2) * 45.0, -b.min.z)
                acts.append(eas.spawn_actor_from_object(m, at, unreal.Rotator(roll=0, pitch=0, yaw=float(D["pack_yaw"].get(p, 0.0)))))
            for side, yaw in (("front", 0.0), ("left", 90.0), ("back", 180.0), ("right", 270.0)):
                for a, (p, m) in zip(acts, ms):
                    a.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=float(D["pack_yaw"].get(p, 0.0)) + yaw), False)
                # (the camera on +X looking back along -X: what faces the aisle on the gondola's +X side)
                cam = eas.spawn_actor_from_class(unreal.SceneCapture2D, O + V(400.0 + len(ms) * 22.0, 0.0, 15.0), unreal.Rotator(roll=0, pitch=0.0, yaw=180.0))
                try:
                    comp = cam.capture_component2d
                    rt = unreal.RenderingLibrary.create_render_target2d(world, 2400, 360, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
                    comp.texture_target = rt; comp.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR
                    comp.fov_angle = 2.0 * math.degrees(math.atan((len(ms) * 22.5 + 20.0) / (400.0 + len(ms) * 22.0)))
                    comp.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
                    for a in acts: comp.show_only_actor_components(a)
                    comp.capture_scene(); comp.capture_scene()
                    unreal.RenderingLibrary.export_render_target(world, rt, out, f"products27_{kk}_{side}.png")
                finally:
                    eas.destroy_actor(cam)
            for a in acts: eas.destroy_actor(a)
            REPORT.append(f"products_lineup: kind {kk}: {len(ms)} candidates, left to right {[p.split('/')[-1] for p, _ in ms]}")
    finally:
        les.save_current_level()
    REPORT.append(f"products_lineup: pictures in {out} (a grey picture: the shaders were compiling; run it again)")


PARTS = {"products": products, "products_lineup": products_lineup}
for part in PARTS_ASKED:
    assert part in PARTS, f"976: no part {part} (of {', '.join(PARTS)})"
try:
    for part in PARTS_ASKED: PARTS[part]()
finally:
    for line in REPORT: print("976 " + line)
    print(f"976 done: {', '.join(PARTS_ASKED)}")
    del PARTS
    gc.collect()

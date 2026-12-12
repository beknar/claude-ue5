"""The user's list of 2026-12-11 (docs/improvements27.txt; its plan docs/improvements27_plan.md): its stage, by part (other PRs add theirs).

    976_improvements27.py cars   PR 5 (Heaven's cars: colours and drivers to scale) on brokenspire:
        - the paint: on each paintable kind (cars27.json's "paint_kinds": the three civilian cars; the taxi, the police car and the bus keep
          their colours) the merged mesh's material slots are read, and a slot is paint where its material is the pack's car body
          (Vehicles_Vol1's MI_MM<n>-Body, a child of M_ScansMatter_Master_Car_Body, found by name up its parents); each such slot gets a
          child of its material under /Game/RandomDungeon/Heaven/Cars27 (MI_Car27_<k>_<slot>) with the body's colour mask on ("Use Color
          Mask" true, "Color From Array" off, "Color_Mask_Strength" 1, where the material has them) and the vector parameter the game
          paints (the first of cars27.json's "paint_params" the material has). Into the generator: CarPaintSlots27, CarPaintBase27,
          CarPaintParam27 and the palette (CarPalette27, CarPaletteWeights27, CarPaletteNames27, from cars27.json's "palette").
        - the drivers to scale: from list 21's measures (SourceArt/heaven/cars21.json: each kind's base, its roof over the driver's seat and
          its floor, on its own triangles) a grown piece "Heaven.Car_<k>.D27" for the five cars (not the bus): grown until the tallest
          seated body (cars21.json's crown, 164 cm, and its clearance, 12) fits at its own size, at most x1.4; then the seat lowered (up to
          8 cm), then the body leant back about its hip (up to 15 degrees), and only then the body made smaller, never under 0.92. Their
          seat (CarSeatZ21), body (CarBodyScale21), recline (CarRecline27, CarHip27) and the roof over the seat as grown (CarRoof27, for
          the list 21 kinds too) into the generator. The town lays them with rd.Drivers27 (1) in three-tile bays.
        The measures into SourceArt/list27/cars27_measured.json (cars27.json is laid out by hand and only read). Run after 908 (which deletes every Heaven piece) and 954 heaven
        (cars21.json's measures); then 869.
    976_improvements27.py junk   PR 5 (junked vehicles) on brokenspire: the wrecks the project has (the vehicle gallery's four "wreck"s:
        MERIDIAN's SM_Car_24a and SM_Wagon_01a, Volstok's hatchback and sedan; and Vehicles/VOL15_JunkCars' and MERIDIAN
        VOL16_GenieServiceStation's junk cars), each measured (its longest side along X, its box's middle on the origin, its floor on z 0),
        kept when car-sized (cars27.json's "junk" limits), at most two of a family (SM_Sedan_Car_JC_01, ...) and twelve in all, a box
        collision added where the mesh has none (the pack's asset, never committed); as "Heaven.Junk27_<n>" with JunkPieces27 and
        JunkPerQuarter27. The town lays them with rd.Junk27 (1). Then 869 (meshes new to the town's instanced components).
    976_improvements27.py products [check]   PR 6 (Heaven's products), and products_lineup <dir>: run from products27.py (its docstring).
Run on the editor with any level open, play stopped (it opens brokenspire and saves it). Args: parts, comma separated."""
import os, sys, json, math, re
import unreal

V = unreal.Vector
EAL = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
MAP = "/Game/RandomDungeon/Maps/brokenspire"
SA = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt"))
JSON27 = os.path.join(SA, "list27", "cars27.json")
JSON27M = os.path.join(SA, "list27", "cars27_measured.json")
JSON21 = os.path.join(SA, "heaven", "cars21.json")
PAINT_DIR = "/Game/RandomDungeon/Heaven/Cars27"
REPORT = []


def jload(p):
    with open(p, encoding="utf-8") as f: return json.load(f)


def jsave(d):
    # (the measures only, into cars27_measured.json: cars27.json is laid out by hand, one palette entry a line, and json.dump rewrote it)
    m = {}
    if os.path.exists(JSON27M): m = jload(JSON27M)
    m.update(d.get("measured", {}))
    with open(JSON27M, "w", encoding="utf-8", newline="\n") as f: json.dump(m, f, indent=1); f.write("\n")


def gen():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."):
        unreal.SystemLibrary.execute_console_command(None, "obj gc")
        les.load_level(MAP)
    world = ues.get_editor_world()
    return next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))


def save(g):
    g.modify(); les.save_current_level()


def parents(m):
    """a material and its parents' names, the material first"""
    out = []
    while m is not None and len(out) < 12:
        out.append(m.get_name())
        try: m = m.get_editor_property("parent") if isinstance(m, unreal.MaterialInstance) else None
        except Exception: m = None
    return out


def is_body(m):
    ps = parents(m)
    return bool(re.search(r"-Body$", ps[0])) or any("Car_Body" in n for n in ps)


# ---------------------------------------------------------------- the paint
def paint(g, d):
    kinds = d.get("paint_kinds", [])
    prefs = d.get("paint_params", ["Color_Mask"])
    pcs = g.get_editor_property("pieces")
    slots27 = {}; base27 = {}; param27 = {}; meas = {}
    if not EAL.does_directory_exist(PAINT_DIR): EAL.make_directory(PAINT_DIR)
    for nm in kinds:
        p = pcs.get(unreal.Name(nm))
        if not p or not p.mesh: REPORT.append(f"cars: {nm} not on brokenspire (908 first)"); continue
        sm = p.mesh.get_editor_property("static_materials")
        found = []
        for i, s in enumerate(sm):
            m = s.get_editor_property("material_interface")
            if m and is_body(m): found.append((i, m))
        info = {"slots": [i for i, _ in found], "all": [(s.get_editor_property("material_interface").get_name() if s.get_editor_property("material_interface") else None) for s in sm]}
        if not found: REPORT.append(f"cars: {nm}: no body slot among {info['all']}"); meas[nm] = info; continue
        k = nm.split("_")[-1]
        used_param = None
        for i, m in found:
            path = f"{PAINT_DIR}/MI_Car27_{k}_{i}"
            mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else AT.create_asset(f"MI_Car27_{k}_{i}", PAINT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
            assert mi, ("976 cars: no instance", path)
            MEL.set_material_instance_parent(mi, m)
            sw = [str(x) for x in MEL.get_static_switch_parameter_names(mi)]
            sc = [str(x) for x in MEL.get_scalar_parameter_names(mi)]
            vc = [str(x) for x in MEL.get_vector_parameter_names(mi)]
            def sw_vals(m_):
                out_ = {}
                for n_ in sw:
                    try: out_[n_] = bool(MEL.get_material_instance_static_switch_parameter_value(m_, n_))
                    except Exception as e_: out_[n_] = f"? {str(e_)[:40]}"
                return out_
            sw_before = sw_vals(m)
            if "Use Color Mask" in sw: MEL.set_material_instance_static_switch_parameter_value(mi, "Use Color Mask", True)
            if "Color From Array" in sw: MEL.set_material_instance_static_switch_parameter_value(mi, "Color From Array", False)
            if "Color From Array" in sc: MEL.set_material_instance_scalar_parameter_value(mi, "Color From Array", 0.0)
            if "Color_Mask_Strength" in sc: MEL.set_material_instance_scalar_parameter_value(mi, "Color_Mask_Strength", 1.0)
            prm = next((q for q in prefs if q in vc), None)
            # (round b27: the pack's body has no Color_Mask vector; its colour mask is tinted by CustomColor (cars27.json's paint_params))
            if "Color_Mask_Strength" in sc: MEL.set_material_instance_scalar_parameter_value(mi, "Color_Mask_Strength", 1.0)
            MEL.update_material_instance(mi)
            EAL.save_loaded_asset(mi, only_if_is_dirty=False)
            try: tx = [str(x) for x in MEL.get_texture_parameter_names(mi)]
            except Exception: tx = []
            def vec(m_, n_):
                try: c_ = MEL.get_material_instance_vector_parameter_value(m_, n_); return [round(c_.r, 3), round(c_.g, 3), round(c_.b, 3)]
                except Exception: return None
            info[f"slot{i}"] = {"material": m.get_path_name().split(".")[0], "parents": parents(m), "switches": sw, "scalars": sc, "vectors": vc, "textures": tx,
                                "switches_before": sw_before, "switches_after": sw_vals(mi),
                                "custom_color_before": vec(m, "CustomColor"), "base_color_constant": vec(m, "Base Color Constant"), "param": prm, "made": path}
            if not prm: REPORT.append(f"cars: {nm} slot {i}: none of {prefs} among its vectors {vc}: not painted"); continue
            used_param = used_param or prm
            base27[unreal.Name(f"{nm}#{i}")] = mi
            slots27.setdefault(nm, []).append(i)
        if nm in slots27: param27[unreal.Name(nm)] = unreal.Name(used_param)
        meas[nm] = info
        REPORT.append(f"cars: {nm} paint slots {slots27.get(nm)} by '{used_param}' (of {info['all']})")
    def put_map(prop, d_):
        m_ = g.get_editor_property(prop)
        for k_ in list(m_.keys()): m_.pop(k_)
        for k_, v_ in d_.items(): m_[k_] = v_
        g.set_editor_property(prop, m_)
    put_map("car_paint_slots27", {unreal.Name(k): ",".join(str(i) for i in v) for k, v in slots27.items()})
    put_map("car_paint_base27", base27)
    put_map("car_paint_param27", param27)
    pal = d.get("palette", [])
    g.set_editor_property("car_palette27", [unreal.LinearColor(c["rgb"][0], c["rgb"][1], c["rgb"][2], 1.0) for c in pal])
    g.set_editor_property("car_palette_weights27", [float(c["weight"]) for c in pal])
    g.set_editor_property("car_palette_names27", [c["name"] for c in pal])
    REPORT.append(f"cars: palette of {len(pal)} ({', '.join(c['name'] for c in pal)})")
    return meas


# ---------------------------------------------------------------- the drivers to scale
def drivers(g, d):
    lim = d.get("drivers", {})
    smax = float(lim.get("max_scale", 1.4)); dmax = float(lim.get("max_seat_drop_cm", 8.0)); tmax = float(lim.get("max_recline_deg", 15.0))
    hip = float(lim.get("hip_cm", 15.0)); bmin = float(lim.get("min_body", 0.92))
    bay = float(lim.get("bay_tiles", 3)) * g.get_editor_property("tile_size") - 20.0
    c21 = jload(JSON21)
    crown, clear = float(c21["crown_cm"]), float(c21["clear_cm"])
    pcs = g.get_editor_property("pieces")
    seats = g.get_editor_property("car_seat_z21"); bodies = g.get_editor_property("car_body_scale21")
    recl = g.get_editor_property("car_recline27"); roofs = g.get_editor_property("car_roof27"); meas = {}
    for m_ in (recl, roofs):
        for k_ in list(m_.keys()): m_.pop(k_)
    for nm, c in c21["cars"].items():
        p = pcs.get(unreal.Name(nm))
        if not p or not p.mesh: REPORT.append(f"cars: {nm} not on brokenspire"); continue
        s21 = float(c["scale"]); roof, floor = float(c["roof_at_seat_cm"]), float(c["floor_cm"])
        roofs[unreal.Name(nm)] = roof * s21
        if c.get("bus"): continue
        base, bt = c["base_scale"], c["base_translation"]
        # (the size as 908 made it: the list 21 piece's size less its scale)
        size0 = V(p.size.x / s21, p.size.y / s21, p.size.z / s21)
        # (grown until the body fits at its own size, at most smax and a bay's length)
        need = (crown + clear) / max(roof - floor, 1.0)
        s = max(1.0, min(need, smax, bay / max(size0.x, 1.0)))
        room = (roof - floor) * s - clear          # (from the seat at the floor to the roof less the clearance)
        drop = min(dmax, max(0.0, crown - room))
        room += drop
        # (leant back about the hip: the crown over the seat hip + (crown - hip) cos t)
        th = 0.0
        if room < crown:
            c_ = (room - hip) / max(crown - hip, 1.0)
            th = min(tmax, math.degrees(math.acos(max(-1.0, min(1.0, c_)))))
        reach = hip + (crown - hip) * math.cos(math.radians(th))
        body = min(1.0, room / reach)
        short = body < bmin
        body = max(bmin, body)
        g27 = unreal.RDPiece(); g27.import_text(p.export_text())
        rot = p.adjust.rotation.rotator()
        g27.adjust = unreal.Transform(V(bt[0] * s, bt[1] * s, bt[2] * s), rot, V(base[0] * s, base[1] * s, base[2] * s))
        g27.size = V(size0.x * s, size0.y * s, size0.z * s)
        n27 = unreal.Name(nm + ".D27")
        pcs[n27] = g27
        seats[n27] = floor * s - drop
        bodies[n27] = body
        recl[n27] = th
        roofs[n27] = roof * s
        head = floor * s - drop + body * reach
        meas[nm + ".D27"] = {"scale": round(s, 3), "need": round(need, 3), "length_cm": round(size0.x * s, 1), "width_cm": round(size0.y * s, 1),
                             "seat_z_cm": round(floor * s - drop, 1), "seat_drop_cm": round(drop, 1), "recline_deg": round(th, 1), "body_scale": round(body, 3),
                             "crown_z_cm": round(head, 1), "roof_cm": round(roof * s, 1), "clear_cm": round(roof * s - head, 1), "short": short,
                             "list21": {"scale": s21, "body_scale": c["body_scale"]}}
        REPORT.append(f"cars: {nm}.D27 x{s:.3f} ({size0.x * s:.0f} x {size0.y * s:.0f} cm), seat -{drop:.1f} cm, leant {th:.1f} deg, body x{body:.3f}"
                      f" (list 21 x{c['scale']} body x{c['body_scale']}), {roof * s - head:.1f} cm under the roof" + (" SHORT of the clearance" if short else ""))
    g.set_editor_property("pieces", pcs)
    g.set_editor_property("car_seat_z21", seats); g.set_editor_property("car_body_scale21", bodies)
    g.set_editor_property("car_recline27", recl); g.set_editor_property("car_roof27", roofs); g.set_editor_property("car_hip27", hip)
    got = g.get_editor_property("pieces")
    for k in meas: assert got.get(unreal.Name(k)) and got.get(unreal.Name(k)).mesh, f"976 cars: {k} not on brokenspire after writing"
    return meas


def cars():
    d = jload(JSON27)
    g = gen()
    m = {"paint": paint(g, d), "drivers": drivers(g, d)}
    save(g)
    d.setdefault("measured", {})["cars"] = m
    jsave(d)


# ---------------------------------------------------------------- the junked vehicles
WRECKS = ["/Game/MERIDIAN/VOL55_KingWashStrip/Meshes/NN/SM_Car_24a", "/Game/MERIDIAN/VOL55_KingWashStrip/Meshes/NN/SM_Wagon_01a",
          "/Game/Volstok_District/Meshes/LP/SM_Hatchback_Car_JC_01a", "/Game/Volstok_District/Meshes/LP/SM_Sedan_Car_JC_01a"]
JUNK_DIRS = ["/Game/Vehicles/VOL15_JunkCars", "/Game/MERIDIAN/VOL16_GenieServiceStation"]
JUNK_RE = re.compile(r"(_JC_|Junk|Wreck)", re.I)


def junk():
    d = jload(JSON27)
    lim = d.get("junk", {})
    lo_l, hi_l = lim.get("longest_cm", [300, 720]); lo_w, hi_w = lim.get("width_cm", [120, 270]); lo_h, hi_h = lim.get("height_cm", [80, 270])
    paths = list(WRECKS)
    for dr in JUNK_DIRS:
        if not EAL.does_directory_exist(dr): REPORT.append(f"junk: no {dr}"); continue
        for a in sorted(EAL.list_assets(dr, recursive=True, include_folder=False)):
            n = a.split(".")[0]
            if JUNK_RE.search(n.rsplit("/", 1)[-1]) and n.rsplit("/", 1)[-1].startswith("SM_") and n not in paths: paths.append(n)
    kept = []; refused = []; fams = {}
    for path in paths:
        if len(kept) >= int(lim.get("max_pieces", 12)): break
        if not EAL.does_asset_exist(path): refused.append((path, "missing")); continue
        mesh = unreal.load_asset(path)
        if not isinstance(mesh, unreal.StaticMesh): refused.append((path, "not a static mesh")); continue
        b = mesh.get_bounding_box()
        sx, sy, sz = b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z
        L, W = max(sx, sy), min(sx, sy)
        if not (lo_l <= L <= hi_l and lo_w <= W <= hi_w and lo_h <= sz <= hi_h): refused.append((path, f"size {L:.0f} x {W:.0f} x {sz:.0f}")); continue
        fam = re.sub(r"[a-z]?$", "", mesh.get_name())          # (SM_Sedan_Car_JC_01a .. 01n: one family)
        if fams.get(fam, 0) >= int(lim.get("per_group", 2)): continue
        fams[fam] = fams.get(fam, 0) + 1
        kept.append((path, mesh, b, sx, sy, sz))
    g = gen()
    pcs = g.get_editor_property("pieces")
    for k in [k for k in pcs.keys() if str(k).startswith("Heaven.Junk27_")]: pcs.pop(k)
    sms = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    names = []; meas = []
    for i, (path, mesh, b, sx, sy, sz) in enumerate(kept):
        # (its longest side along X; by name: Rotator's places are roll, pitch, yaw)
        yaw = 0.0 if sx >= sy else 90.0
        ca, sa = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        cx, cy = (b.min.x + b.max.x) * 0.5, (b.min.y + b.max.y) * 0.5
        mid = V(cx * ca - cy * sa, cx * sa + cy * ca, 0)
        p = unreal.RDPiece(); p.mesh = mesh
        p.adjust = unreal.Transform(location=V(-mid.x, -mid.y, -b.min.z), rotation=unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw), scale=V(1, 1, 1))
        p.size = V(max(sx, sy), min(sx, sy), sz)
        p.collision = True
        try:
            if sms.get_simple_collision_count(mesh) == 0:
                sms.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.BOX)
                EAL.save_loaded_asset(mesh)
                REPORT.append(f"junk: {mesh.get_name()} had no simple collision: a box added")
        except Exception as e:
            REPORT.append(f"junk: {mesh.get_name()}: collision not read ({e})")
        n = f"Heaven.Junk27_{i + 1}"
        pcs[unreal.Name(n)] = p; names.append(unreal.Name(n))
        meas.append({"piece": n, "mesh": path, "size_cm": [round(p.size.x), round(p.size.y), round(p.size.z)], "turned": yaw})
    g.set_editor_property("pieces", pcs)
    g.set_editor_property("junk_pieces27", names)
    g.set_editor_property("junk_per_quarter27", int(lim.get("per_quarter", 3)))
    got = g.get_editor_property("pieces")
    for n in names: assert got.get(n) and got.get(n).mesh, f"976 junk: {n} not on brokenspire after writing"
    save(g)
    d.setdefault("measured", {})["junk"] = {"kept": meas, "refused": [{"mesh": p_, "why": w} for p_, w in refused], "candidates": len(paths)}
    jsave(d)
    REPORT.append(f"junk: {len(names)} pieces of {len(paths)} candidates ({len(refused)} refused): " + ", ".join(f"{m['piece']} <- {m['mesh'].rsplit('/', 1)[-1]} {m['size_cm']}" for m in meas))


def products_parts(asked):
    """PR 6: products27.py (the same folder) runs the products parts with its own arguments."""
    import runpy
    keep = sys.argv
    try:
        sys.argv = [os.path.join(os.path.dirname(os.path.abspath(__file__)), "products27.py"), ",".join(asked)] + [a for a in keep[2:]]
        runpy.run_path(sys.argv[0], run_name="__main__")
    finally:
        sys.argv = keep


PARTS = {"cars": cars, "junk": junk}
PRODUCT_PARTS = ("products", "products_lineup")
args = [a for a in sys.argv[1:] if not a.startswith("-")]
parts = (args[0] if args else "cars").split(",")
for p in parts:
    assert p in PARTS or p in PRODUCT_PARTS, f"976: no part {p} (of {', '.join(list(PARTS) + list(PRODUCT_PARTS))})"
for p in parts:
    if p in PARTS: PARTS[p]()
asked = [p for p in parts if p in PRODUCT_PARTS]
if asked: products_parts(asked)
for line in REPORT: print("976 " + line)
print(f"976 done: {', '.join(parts)}")
import gc
del PARTS, REPORT
gc.collect()

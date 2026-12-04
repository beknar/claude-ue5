"""961: the list of 2026-12-03b, PR 10 (docs/improvements23_plan.md): Heaven's square vendors differ, on brokenspire.

The user: "in heaven, all of the vendors in the town square have the same name and model. change this so that the vendors differ in look,
name and goods sold. the names should match the gender of the model." Heaven had no "Heaven.Stalls" keepers (953 vendors21 makes the
medieval cities' only), so its twelve kiosk keepers and the market's trader all fell back to its one trader def.

Parts (argv[1], comma-separated):
  lineup <dir>   every candidate body of SourceArt/list23/vendors23.json ("candidates": the two modern NPC packs Heaven's people use,
                 NPC_Distopia and NPC_Old_gangster, on the NPC skeleton) pictured alone in its base colour, undyed, from the front and
                 the side, with its head and hair parts when the body has none, into <dir>/v23_<look>_<front|side>.png, on the scratch
                 level (saved empty after). For judging each look's gender by eye before the names are trusted.
  vendors        the twelve kiosk keepers (vendors23.json's "vendors", one per trade 0-11: defs Stall20_<trade>) and the market's
                 trader (its "market": the def Market23, RD/RDList23j.cpp) as townsfolk defs of role Trader with the town
                 "Heaven.Stalls", each a copy of a Heaven def of its body's pack (its idle and walk clips) with its body, parts, name,
                 calling, lines and its clothes and hair dyed (M_V23_* copies of the packs' materials with a dye on the base colour, as
                 953 peasants' M_P21_*, and an instance a slot, MI_V23_<look>_<n>, under /Game/RandomDungeon/Vendors23). Asserts each
                 vendor's name's gender equals its look's and that no two looks are alike. Run 869 after it.
  looks <dir>    the thirteen dyed looks pictured as lineup pictures them (v23d_<look>_<front|side>.png); after vendors.
  clean          the copies and instances under Vendors23 nothing refers to deleted (after a change of the dye's graph, before vendors).
Args: ue_exec.py 961_vendors23.py lineup <dir> | vendors | looks <dir> | clean
"""
import unreal, sys, os, json, math, gc, re, zlib

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else []
REPORT = []
eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
MEL = unreal.MaterialEditingLibrary
ar = unreal.AssetRegistryHelpers.get_asset_registry()
J = json.load(open(os.path.join(unreal.Paths.project_dir(), "SourceArt", "list23", "vendors23.json"), encoding="utf-8"))
STALLS_TOWN = "Heaven.Stalls"
HEAVEN = "Heaven"
V23 = "/Game/RandomDungeon/Vendors23"
MAP = "/Game/RandomDungeon/Maps/brokenspire"
SCRATCH = "/Game/RandomLevel/Test/rl_scratch"
O = unreal.Vector(0.0, 0.0, 300000.0)
MESH_OF = {c["look"]: c["mesh"] for c in J["candidates"]}


# ================================================================================================ heads (920 heads' rule)
def neck_top(m):
    """a body's top and its neck bone's height (its reference pose, on a mesh actor in the open level)"""
    a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, 100000))
    try:
        c = a.skeletal_mesh_component; c.set_skinned_asset_and_update(m)
        neck = c.get_socket_location("neck_01").z - 100000 if c.does_socket_exist("neck_01") else None
    finally:
        a.destroy_actor()
    b = m.get_bounds()
    return b.origin.z + b.box_extent.z, neck


def separate_parts(m):
    """the pack's separate head and hair for a headless body (Separate/ beside its Full/): its own stem's first, else the first of each"""
    folder = m.get_path_name().split(".")[0].rsplit("/", 1)[0]
    sep = (folder.rsplit("/", 1)[0] if folder.endswith("/Full") else folder) + "/Separate"
    names = sorted(str(x.package_name) for x in ar.get_assets_by_path(sep, recursive=True) if x.asset_class_path.asset_name == "SkeletalMesh")
    stem = m.get_name().split("_Full_")[0]
    head = next((n for n in names if n.rsplit("/", 1)[-1].startswith(stem + "_Head")), None) or next((n for n in names if "_Head" in n.rsplit("/", 1)[-1]), None)
    hair = next((n for n in names if "_Hair" in n.rsplit("/", 1)[-1]), None)
    return [unreal.load_asset(n) for n in (head, hair) if n]


def parts_for(m, defs):
    """a body's parts: those of any def already on it (920 heads gave the headless ones theirs), else its pack's head and hair when its
    top stops within 12 cm over its neck (920's measure), else none"""
    for d in defs or []:
        dm = d.get_editor_property("mesh")
        if dm and dm.get_path_name() == m.get_path_name() and list(d.get_editor_property("parts") or []): return list(d.get_editor_property("parts"))
    top, neck = neck_top(m)
    if neck is not None and top < neck + 12.0: return separate_parts(m)
    return []


# ================================================================================================ pictures
def picture(acts, out, name, h=180.0):
    world = ues.get_editor_world()
    for view, yaw in (("front", -90.0), ("side", 0.0)):
        # (the NPC packs' bodies face +Y (882's mesh_yaw -90): the front camera stands at +Y looking back)
        d = unreal.Vector(math.cos(math.radians(yaw + 180.0)), math.sin(math.radians(yaw + 180.0)), 0.0)
        cam = eas.spawn_actor_from_class(unreal.SceneCapture2D, O + unreal.Vector(0, 0, h * 0.5) + d * (h * 1.15), unreal.Rotator(roll=0, pitch=0.0, yaw=yaw))
        try:
            comp = cam.capture_component2d
            rt = unreal.RenderingLibrary.create_render_target2d(world, 384, 640, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
            comp.texture_target = rt; comp.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR
            comp.fov_angle = 50.0; comp.capture_every_frame = False; comp.capture_on_movement = False
            comp.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
            for x in acts: comp.show_only_actor_components(x)
            for _ in range(3): comp.capture_scene()
            unreal.RenderingLibrary.export_render_target(world, rt, out, f"{name}_{view}.png")
        finally:
            eas.destroy_actor(cam)


def pose(mesh, parts, swaps=()):
    acts = []
    a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(a)
    body = a.skeletal_mesh_component; body.set_skinned_asset_and_update(mesh)
    comps = []
    # (the parts as actors of their own on the same place: in the reference pose they fit the body as it stands)
    for p in parts:
        pa = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(pa)
        pa.skeletal_mesh_component.set_skinned_asset_and_update(p); comps.append(pa.skeletal_mesh_component)
    for sw in swaps:
        c = body if sw.get_editor_property("part") < 0 else comps[sw.get_editor_property("part")]
        c.set_material(sw.get_editor_property("slot"), sw.get_editor_property("material"))
    return acts


def on_scratch():
    # (pictured on the scratch level, saved empty after: on the editor's start map it was left changed and the next load of brokenspire
    # was refused, 953's lesson)
    unreal.EditorLoadingAndSavingUtils.load_map(SCRATCH)


def scratch_done():
    for a in eas.get_all_level_actors():
        if isinstance(a, (unreal.SkeletalMeshActor, unreal.SceneCapture2D)) and a.get_actor_location().z > 250000.0: eas.destroy_actor(a)
    les.save_current_level()


def lineup():
    out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    on_scratch()
    try:
        for c in J["candidates"]:
            m = unreal.load_asset(c["mesh"])
            if not isinstance(m, unreal.SkeletalMesh): REPORT.append(f"lineup: {c['mesh']} is no skeletal mesh"); continue
            prts = parts_for(m, None)
            b = m.get_bounds()
            REPORT.append(f"lineup: v23_{c['look']} {m.get_name()} top {b.origin.z + b.box_extent.z:.0f} cm parts {[p.get_name() for p in prts]} slots "
                          f"{[s.material_interface.get_name() if s.material_interface else '-' for s in m.get_editor_property('materials')]}")
            acts = pose(m, prts)
            try: picture(acts, out, f"v23_{c['look']}")
            finally:
                for x in acts: eas.destroy_actor(x)
    finally:
        scratch_done()
    REPORT.append(f"lineup: {len(J['candidates'])} bodies pictured into {out}: judge each look's gender and fix vendors23.json's 'looks' (and the names)")


# ================================================================================================ the dye (953 peasants' graph)
def mat_kind(m):
    """'cloth', 'hair' or None (skin, heads, eyes: left alone) by the material's name (the packs' M_NPC_Distopia_Clothes_*, _Hair_*,
    M_NPC_Old_gangster_Clothes_Set_*; their Body materials are skin)"""
    n = m.get_name().lower() if m else ""
    if any(k in n for k in ("hair", "beard", "mustache")): return "hair"
    if any(k in n for k in ("clothes", "cloth")): return "cloth"
    return None


def dyed_copy(src):
    """the pack's material copied with the dye on its base colour (made once; named by the source's name and a hash of its path)"""
    sp = src.get_path_name().split(".")[0]
    name = "M_V23_" + src.get_name().replace("M_", "", 1) + "_" + format(zlib.crc32(sp.encode("utf-8")) & 0xffffffff, "08x")
    path = f"{V23}/{name}"
    if eal.does_asset_exist(path): return unreal.load_asset(path)
    m = eal.duplicate_asset(sp, path)
    assert m, ("no copy", sp)
    node = MEL.get_material_property_input_node(m, unreal.MaterialProperty.MP_BASE_COLOR)
    assert node, ("nothing into the base colour", name)
    out = MEL.get_material_property_input_node_output_name(m, unreal.MaterialProperty.MP_BASE_COLOR)
    de = MEL.create_material_expression(m, unreal.MaterialExpressionDesaturation, -500, 300)
    tint = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, 450); tint.set_editor_property("parameter_name", "Tint21"); tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    gain = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 600); gain.set_editor_property("parameter_name", "Gain21"); gain.set_editor_property("default_value", 2.0)
    amt = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 700); amt.set_editor_property("parameter_name", "Amount21"); amt.set_editor_property("default_value", 0.0)
    m1 = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 350)
    m2 = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -200, 450)
    lp = MEL.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -100, 300)
    assert MEL.connect_material_expressions(node, out, de, "")
    assert MEL.connect_material_expressions(de, "", m1, "A") and MEL.connect_material_expressions(tint, "", m1, "B")
    assert MEL.connect_material_expressions(m1, "", m2, "A") and MEL.connect_material_expressions(gain, "", m2, "B")
    assert MEL.connect_material_expressions(node, out, lp, "A") and MEL.connect_material_expressions(m2, "", lp, "B") and MEL.connect_material_expressions(amt, "", lp, "Alpha")
    assert MEL.connect_material_property(lp, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    return m


def dyed_instance(look, n, parent, colour, amount, gain):
    name = f"MI_V23_{look}_{n}"; path = f"{V23}/{name}"
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, V23, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent)
    MEL.set_material_instance_vector_parameter_value(mi, "Tint21", unreal.LinearColor(colour[0], colour[1], colour[2], 1.0))
    MEL.set_material_instance_scalar_parameter_value(mi, "Amount21", float(amount))
    MEL.set_material_instance_scalar_parameter_value(mi, "Gain21", float(gain))
    eal.save_loaded_asset(mi, False)
    return mi


def look_swaps(lk, mesh, parts):
    """a look's slots dyed: the clothes alternately in its dye and dye2, the hair its colour; skin left alone"""
    slots = []
    for i, sm in enumerate(mesh.get_editor_property("materials")):
        k = mat_kind(sm.material_interface)
        if k: slots.append((-1, i, k, sm.material_interface))
    for pi, pm in enumerate(parts):
        for i, sm in enumerate(pm.get_editor_property("materials")):
            k = mat_kind(sm.material_interface)
            if k: slots.append((pi, i, k, sm.material_interface))
    assert any(k == "cloth" for _, _, k, _ in slots), ("no clothes to dye", lk["look"], mesh.get_name())
    swaps, colours = [], []; cloth_n = 0
    for n, (part, slot, kind, mat) in enumerate(slots):
        if kind == "cloth":
            dn = lk["dye"] if cloth_n % 2 == 0 else lk.get("dye2") or lk["dye"]; cloth_n += 1
            mi = dyed_instance(lk["look"], n, dyed_copy(mat), J["dyes"][dn], lk.get("amount", 0.8), lk.get("gain", 2.0))
        else:
            if not lk.get("hair"): continue
            dn = lk["hair"]
            mi = dyed_instance(lk["look"], n, dyed_copy(mat), J["hairs"][dn], 0.85, 2.0)
        ms = unreal.RDMatSwap21(); ms.set_editor_property("part", int(part)); ms.set_editor_property("slot", int(slot)); ms.set_editor_property("material", mi)
        swaps.append(ms); colours.append(f"{part}:{slot}={dn}")
    return swaps, colours


# ================================================================================================ the defs
def generator():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in unreal.GameplayStatics.get_all_actors_of_class(ues.get_editor_world(), unreal.RDDungeonGenerator))


def pack_of(path):
    return path.split("/")[2] if path.startswith("/Game/") else ""


def vendors():
    looks = {l["look"]: l for l in J["looks"]}
    entries = [(f"Stall20_{v['trade']}", v) for v in sorted(J["vendors"], key=lambda x: int(x["trade"]))] + [("Market23", J["market"])]
    assert sorted(int(v["trade"]) for v in J["vendors"]) == list(range(12)), "twelve trades, one each"
    used = [v["look"] for _, v in entries]
    assert len(set(used)) == len(used), ("a look used twice", used)
    for name, v in entries:
        assert v["look"] in looks and v["look"] in MESH_OF, ("no such look", name, v["look"])
        # (the user: "the names should match the gender of the model"; the look's gender is the one judged in the lineup)
        assert v["gender"] == looks[v["look"]]["gender"], ("the name's gender is not its look's", name, v["name"], v["gender"], looks[v["look"]]["gender"])
    sig = [(MESH_OF[l], l_["dye"], l_.get("dye2"), l_.get("hair")) for l, l_ in ((v["look"], looks[v["look"]]) for _, v in entries)]
    assert len(set(sig)) == len(sig), "two looks alike"
    assert len({v["name"] for _, v in entries}) == len(entries), "two vendors of one name"
    g = generator()
    defs = list(g.get_editor_property("townsfolk"))
    # (the template of each pack: Heaven's own def on a body of that pack (908's idle and walk of the pack), its trader first)
    tpl = {}
    for d in defs:
        m = d.get_editor_property("mesh")
        if not m or str(d.get_editor_property("town")) != HEAVEN: continue
        pk = pack_of(m.get_path_name())
        if pk not in tpl or d.get_editor_property("role") == unreal.RDTownRole.TRADER: tpl[pk] = d
    kept = [d for d in defs if str(d.get_editor_property("town")) != STALLS_TOWN]
    made = []
    for name, v in entries:
        lk = looks[v["look"]]
        m = unreal.load_asset(MESH_OF[v["look"]])
        assert isinstance(m, unreal.SkeletalMesh), MESH_OF[v["look"]]
        t = tpl.get(pack_of(m.get_path_name()))
        assert t, ("no Heaven def of the pack to copy (run 908 first)", pack_of(m.get_path_name()))
        prts = parts_for(m, kept)
        swaps, colours = look_swaps(lk, m, prts)
        d = unreal.RDTownsfolkDef(); d.import_text(t.export_text())
        for k, x in (("name", name), ("role", unreal.RDTownRole.TRADER), ("town", STALLS_TOWN), ("title", v["name"]), ("calling", v["calling"]),
                     ("mesh", m), ("parts", prts), ("lines", v["lines"]), ("topics", []), ("count", 1), ("scale", float(v.get("scale", 1.0))),
                     ("material_swaps", swaps)):
            d.set_editor_property(k, x)
        made.append(d)
        REPORT.append(f"vendors: {name} {v['name']} ({v['gender']}), {v['calling']}: {v['look']} {m.get_name()} parts {[p.get_name() for p in prts]} dyes {colours} (template {t.get_editor_property('name')})")
    g.set_editor_property("townsfolk", kept + made)
    g.modify(); les.save_current_level()
    REPORT.append(f"vendors: {len(made)} defs of {STALLS_TOWN} on brokenspire's generator ({len(kept)} other townsfolk kept); run 869 before a package")
    del g, defs, kept, made, tpl


def looks_pictures():
    out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    g = generator()
    mine = [(str(d.get_editor_property("name")), d.get_editor_property("mesh"), list(d.get_editor_property("parts") or []), list(d.get_editor_property("material_swaps") or []))
            for d in g.get_editor_property("townsfolk") if str(d.get_editor_property("town")) == STALLS_TOWN]
    del g
    by_name = {f"Stall20_{v['trade']}": v["look"] for v in J["vendors"]}; by_name["Market23"] = J["market"]["look"]
    on_scratch()
    try:
        for name, m, prts, sw in mine:
            acts = pose(m, prts, sw)
            try: picture(acts, out, f"v23d_{by_name.get(name, name)}")
            finally:
                for x in acts: eas.destroy_actor(x)
    finally:
        scratch_done()
    REPORT.append(f"looks: {len(mine)} dyed looks pictured into {out}")


def clean():
    gone = 0
    for a in eal.list_assets(V23, recursive=True, include_folder=False):
        p = a.split(".")[0]
        if not eal.find_package_referencers_for_asset(p, False):
            if eal.delete_asset(p): gone += 1
    REPORT.append(f"clean: {gone} unused copies and instances deleted")


if "clean" in ARGS: clean()
if "lineup" in ARGS: lineup()
if "vendors" in ARGS: vendors()
if "looks" in ARGS: looks_pictures()
for r in REPORT: print("V23", r)
gc.collect()

"""953: the user's list of 2026-11-30 (docs/improvements20.txt, its plan docs/improvements20_plan.md) on brokenspire.

Parts (argv[1], comma-separated):
  lineup <dir>   the candidate peasant bodies of SourceArt/brokenspire/vendors20.json ("candidates"), each pictured alone in its base
                 colour from the front and the side at rest (with its separate head and hair when the body has none), into
                 <dir>/v20_<n>_<front|side>.png; prints each body's height and parts. Pictures before choosing (the packs' names say nothing
                 of their clothes).
  vendors        the twelve stand keepers of Brokenspire's square (vendors20.json's "vendors", one per trade 0-11): townsfolk defs of
                 role Trader with the town "Brokenspire.Stalls" (so no other town's trader or keeper is dealt one; RDTownGame.cpp's
                 SpawnTownPeople gives a stand's keeper the def of its trade), each a copy of the town's own trader (its idle, walk and
                 work clips: the NPC packs' skeletons share them, 886) with its body, separate head and hair, name, occupation and lines.
                 Run 869 after it (the new bodies' materials' usages for the package).
  peasants       the list of 2026-12-01 (docs/improvements21.txt: "create 60 new peasants by re-texturing existing ones"): sixty looks
                 over the lineup's bodies (vendors20.json's candidates), none alike: the bodies' clothes and hair dyed. The packs'
                 materials are plain materials with no colour parameter (the survey of 2026-12-01: 62 materials, none with a vector
                 parameter), so each garment's or hair's material is copied (/Game/RandomDungeon/Peasants21/M_P21_<name>) with a dye on
                 its base colour (lerp(colour, its luminance x Tint21 x Gain21, Amount21): the texture's shading kept, its hue the dye's),
                 and each look's slots take instances of those copies (MI_P21_<look>_<n>); skin and the shared heads untouched. The looks
                 into SourceArt/list21/peasants21.json (body, parts, swaps) for vendors21 and the lineup.
  lineup21 <dir> the sixty looks pictured as lineup pictures them (p21_<n>_front|side.png)
  vendors21      each medieval city's twelve stand keepers (SourceArt/list21/vendors21.json, Brokenspire's from vendors20.json) as
                 "<City>.Stalls" defs on looks of the sixty (twelve a city, none shared), with their names, occupations and lines;
                 Brokenspire's keepers keep their names on new looks. Run peasants first, then 869.
"""
import unreal, sys, os, json, math, gc, re, zlib

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else []
REPORT = []
eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
VENDORS = os.path.join(unreal.Paths.project_dir(), "SourceArt", "brokenspire", "vendors20.json")
STALLS_TOWN = "Brokenspire.Stalls"


def parts_of(mesh):
    """a body without its head (the NPC packs' _Full_02 and a few beggars'): its Separate folder's head, hair, beard and moustache (882's rule,
    for every pack whose Separate folder has them)"""
    out = []
    p = mesh.get_path_name().split(".")[0]
    if "/Full/" not in p: return out
    base_dir = p.rsplit("/Full/", 1)[0] + "/Separate/"
    stem = mesh.get_name().split("_Full_")[0]
    for part in ("_Head", "_Hair", "_Beard", "_Mustache"):
        if eal.does_asset_exist(base_dir + stem + part): out.append(unreal.load_asset(base_dir + stem + part))
    return out


def has_head(mesh):
    """whether the body's own vertices reach its head: the head bone's height against the mesh's box top (a headless body's box stops at
    the neck)"""
    b = mesh.get_bounds(); top = b.origin.z + b.box_extent.z
    return top > 170.0


def lineup():
    out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    J = json.load(open(VENDORS, encoding="utf-8"))
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    O = unreal.Vector(0.0, 0.0, 300000.0)
    for i, path in enumerate(J["candidates"]):
        m = unreal.load_asset(path)
        if not isinstance(m, unreal.SkeletalMesh): REPORT.append(f"lineup: {path} is no skeletal mesh"); continue
        b = m.get_bounds(); top = b.origin.z + b.box_extent.z
        prts = [] if top > 170.0 else parts_of(m)
        REPORT.append(f"lineup: v20_{i} {m.get_name()} top {top:.0f} cm parts {[p.get_name() for p in prts]}")
        acts = []
        try:
            a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(a)
            body = a.skeletal_mesh_component; body.set_skinned_asset_and_update(m)
            # (the parts as actors of their own on the same place: in the reference pose they fit the body as it stands)
            for p in prts:
                pa = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(pa)
                pa.skeletal_mesh_component.set_skinned_asset_and_update(p)
            h = max(top, 180.0)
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
                    unreal.RenderingLibrary.export_render_target(world, rt, out, f"v20_{i}_{view}.png")
                finally:
                    eas.destroy_actor(cam)
        finally:
            for x in acts: eas.destroy_actor(x)


# ================================================================================================ the list of 2026-12-01: sixty peasants
P21 = "/Game/RandomDungeon/Peasants21"
LOOKS = os.path.join(unreal.Paths.project_dir(), "SourceArt", "list21", "peasants21.json")
CITIES21 = os.path.join(unreal.Paths.project_dir(), "SourceArt", "list21", "vendors21.json")
MEL = unreal.MaterialEditingLibrary
# (medieval dyes for clothes, natural colours for hair: linear colours a dye multiplies the garment's luminance by)
DYES = [("madder", (0.55, 0.12, 0.08)), ("woad", (0.14, 0.24, 0.52)), ("weld", (0.72, 0.6, 0.18)), ("moss", (0.22, 0.4, 0.14)),
        ("walnut", (0.42, 0.26, 0.13)), ("ash", (0.46, 0.46, 0.46)), ("bilberry", (0.34, 0.16, 0.42)), ("ochre", (0.62, 0.4, 0.14)),
        ("soot", (0.14, 0.13, 0.12)), ("teal", (0.12, 0.38, 0.38)), ("rust", (0.5, 0.22, 0.1)), ("sky", (0.35, 0.5, 0.68))]
HAIRS = [("black", (0.05, 0.04, 0.035)), ("brown", (0.2, 0.11, 0.05)), ("auburn", (0.42, 0.15, 0.06)), ("blond", (0.72, 0.56, 0.3)),
         ("grey", (0.52, 0.52, 0.52)), ("red", (0.58, 0.2, 0.06))]


def mat_kind(m):
    """'cloth', 'hair' or None (skin, heads, eyes: left alone) by the material's name: the NPC Characters pack's clothes are its
    M_NPC_Character_<n> (its heads are M_NPC_Characters_Heads); a material that holds the skin as well (the Beggar 06's and the Servant's
    body) is left alone, or the dye would tint the skin (the first sixty dyed only those bodies' hair: they looked as before)"""
    n = m.get_name().lower() if m else ""
    if any(k in n for k in ("hair", "beard", "mustache")): return "hair"
    if any(k in n for k in ("clothes", "cloth")): return "cloth"
    if re.fullmatch(r"m_npc_character_\d+", n): return "cloth"
    return None


def dyed_copy(src):
    """the pack's material copied with the dye on its base colour (made once; after a change of the dye's graph run 'peasants clean' first,
    which deletes the copies and instances nothing uses). Named by the source's name and a hash of its path: two packs' materials of one
    name had shared one copy, and a body would have been drawn with the other pack's texture (PR #177's review)"""
    sp = src.get_path_name().split(".")[0]
    name = "M_P21_" + src.get_name().replace("M_", "", 1) + "_" + format(zlib.crc32(sp.encode("utf-8")) & 0xffffffff, "08x")
    path = f"{P21}/{name}"
    if eal.does_asset_exist(path): return unreal.load_asset(path)
    m = eal.duplicate_asset(src.get_path_name().split(".")[0], path)
    assert m, ("no copy", src.get_path_name())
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


def dyed_instance(look, n, parent, colour, amount):
    name = f"MI_P21_{look:02d}_{n}"; path = f"{P21}/{name}"
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, P21, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent)
    MEL.set_material_instance_vector_parameter_value(mi, "Tint21", unreal.LinearColor(colour[0], colour[1], colour[2], 1.0))
    MEL.set_material_instance_scalar_parameter_value(mi, "Amount21", float(amount))
    MEL.set_material_instance_scalar_parameter_value(mi, "Gain21", 2.0)
    eal.save_loaded_asset(mi, False)
    return mi


def peasants():
    """sixty looks: each lineup body that has clothes of its own material, its clothes in two dyes and its hair another colour, up to three
    looks a body (a body with only its hair to dye is left out); in the lineup's order until sixty. No two looks of one figure (the packs'
    _Full_NN variants of a body look alike: the key is the mesh's name without it) share their clothes' dyes and hair"""
    J = json.load(open(VENDORS, encoding="utf-8"))
    looks = []
    plans = []
    for path in J["candidates"]:
        m = unreal.load_asset(path)
        if not isinstance(m, unreal.SkeletalMesh): continue
        b = m.get_bounds(); top = b.origin.z + b.box_extent.z
        if top < 150.0: continue          # (a child's body)
        prts = [] if top > 170.0 else parts_of(m)
        slots = []          # (part, slot, kind, material)
        for i, sm in enumerate(m.get_editor_property("materials")):
            k = mat_kind(sm.material_interface)
            if k: slots.append((-1, i, k, sm.material_interface))
        for pi, pm in enumerate(prts):
            for i, sm in enumerate(pm.get_editor_property("materials")):
                k = mat_kind(sm.material_interface)
                if k: slots.append((pi, i, k, sm.material_interface))
        # (a body with no clothes to dye is left out: its hair alone changed, it looked as before (the lineup's Beggar 06 and Servant))
        if not any(k == "cloth" for _, _, k, _ in slots): continue
        plans.append((path, prts, slots, 3))
    # (passes: every body's first look, then its second, then its third, until sixty)
    used_keys = set()
    for rnd in (0, 1, 2):
        for path, prts, slots, n in plans:
            if len(looks) >= 60: break
            if rnd >= n: continue
            li = len(looks)
            # (the colours stepped on until this body has not had them: two looks of one body by the index alone could match ("two looks
            # alike": the stage's own check))
            n_cloth = sum(1 for _, _, k, _ in slots if k == "cloth"); has_hair = any(k == "hair" for _, _, k, _ in slots)
            for o_ in range(len(DYES) * len(HAIRS)):
                dye = DYES[(li * 5 + rnd * 7 + o_) % len(DYES)]; dye2 = DYES[(li * 5 + rnd * 7 + 4 + o_) % len(DYES)]; hair = HAIRS[(li + rnd * 3 + o_ // len(DYES)) % len(HAIRS)]
                key = (re.sub(r"_Full_\d+$", "", path.split("/")[-1].split(".")[0]), dye[0] if n_cloth else None, dye2[0] if n_cloth > 1 else None, hair[0] if has_hair else None)
                if key not in used_keys: break
            used_keys.add(key)
            swaps = []; nn = 0; cloth_n = 0
            for part, slot, kind, mat in slots:
                if kind == "cloth":
                    col = dye if cloth_n % 2 == 0 else dye2; cloth_n += 1
                    mi = dyed_instance(li, nn, dyed_copy(mat), col[1], 0.78)
                else:
                    col = hair
                    mi = dyed_instance(li, nn, dyed_copy(mat), col[1], 0.85)
                swaps.append({"part": part, "slot": slot, "material": mi.get_path_name().split(".")[0], "colour": col[0]})
                nn += 1
            looks.append({"look": li, "mesh": path, "parts": [p.get_path_name().split(".")[0] for p in prts], "swaps": swaps,
                          "dye": dye[0] if cloth_n else None, "dye2": dye2[0] if cloth_n > 1 else None, "hair": hair[0] if any(k == "hair" for _, _, k, _ in slots) else None})
    sig = [(l["mesh"], tuple(sorted((x["part"], x["slot"], x["colour"]) for x in l["swaps"]))) for l in looks]
    assert len(set(sig)) == len(sig), "two looks alike"
    os.makedirs(os.path.dirname(LOOKS), exist_ok=True)
    with open(LOOKS, "w", encoding="utf-8", newline="\n") as f:
        json.dump({"_about": "953 peasants: the list of 2026-12-01's sixty peasant looks (body, parts, its slots' dyed materials)", "looks": looks}, f, indent=1)
    REPORT.append(f"peasants: {len(looks)} looks over {len(set(l['mesh'] for l in looks))} bodies, {sum(len(l['swaps']) for l in looks)} dyed slots -> {LOOKS}")


def lineup21():
    out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    # (on the scratch level, saved empty after: pictured on the editor's start map it was left changed, and the next part's load of
    # brokenspire was refused ("unsaved level changes"))
    unreal.EditorLoadingAndSavingUtils.load_map("/Game/RandomLevel/Test/rl_scratch")
    L = json.load(open(LOOKS, encoding="utf-8"))["looks"]
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    O = unreal.Vector(0.0, 0.0, 300000.0)
    for lk in L:
        acts = []
        try:
            a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(a)
            body = a.skeletal_mesh_component; body.set_skinned_asset_and_update(unreal.load_asset(lk["mesh"]))
            comps = []
            for pp in lk["parts"]:
                pa = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(pa)
                pa.skeletal_mesh_component.set_skinned_asset_and_update(unreal.load_asset(pp)); comps.append(pa.skeletal_mesh_component)
            for sw in lk["swaps"]:
                c = body if sw["part"] < 0 else comps[sw["part"]]
                c.set_material(sw["slot"], unreal.load_asset(sw["material"]))
            for view, yaw in (("front", -90.0), ("side", 0.0)):
                d = unreal.Vector(math.cos(math.radians(yaw + 180.0)), math.sin(math.radians(yaw + 180.0)), 0.0)
                cam = eas.spawn_actor_from_class(unreal.SceneCapture2D, O + unreal.Vector(0, 0, 90.0) + d * 207.0, unreal.Rotator(roll=0, pitch=0.0, yaw=yaw))
                try:
                    comp = cam.capture_component2d
                    rt = unreal.RenderingLibrary.create_render_target2d(world, 384, 640, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
                    comp.texture_target = rt; comp.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR
                    comp.fov_angle = 50.0; comp.capture_every_frame = False; comp.capture_on_movement = False
                    comp.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
                    for x in acts: comp.show_only_actor_components(x)
                    for _ in range(3): comp.capture_scene()
                    unreal.RenderingLibrary.export_render_target(world, rt, out, f"p21_{lk['look']:02d}_{view}.png")
                finally:
                    eas.destroy_actor(cam)
        finally:
            for x in acts: eas.destroy_actor(x)
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()          # (empty again)
    REPORT.append(f"lineup21: {len(L)} looks pictured into {out}")


def vendors21():
    """each medieval city's twelve keepers on looks of the sixty: Brokenspire's the first twelve (its names from vendors20.json), then
    Vel Morrath, Ashenreach, Graymourne, Kethrys Spire twelve each; none shared"""
    L = json.load(open(LOOKS, encoding="utf-8"))["looks"]
    C = json.load(open(CITIES21, encoding="utf-8"))["cities"]
    V20 = json.load(open(VENDORS, encoding="utf-8"))["vendors"]
    cities = [("Brokenspire", V20)] + [(c, C[c]) for c in ("Vel Morrath", "Ashenreach", "Graymourne", "Kethrys Spire")]
    assert len(L) >= 12 * len(cities), ("not enough looks", len(L))
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world.get_name() != "brokenspire":
        les.load_level("/Game/RandomDungeon/Maps/brokenspire"); world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    defs = list(g.get_editor_property("townsfolk"))
    tpl = next(d for d in defs if d.get_editor_property("role") == unreal.RDTownRole.TRADER and not str(d.get_editor_property("town")))
    towns = {f"{c}.Stalls" for c, _ in cities}
    kept = [d for d in defs if str(d.get_editor_property("town")) not in towns]
    made = []
    # (the looks dealt so that a city's twelve spread over the bodies: look i of city k is the sixty's k + 5 i)
    for k, (city, vs) in enumerate(cities):
        assert sorted(int(v["trade"]) for v in vs) == list(range(12)), (city, "twelve trades, one each")
        for i, v in enumerate(sorted(vs, key=lambda x: int(x["trade"]))):
            lk = L[k + len(cities) * i]
            d = unreal.RDTownsfolkDef(); d.import_text(tpl.export_text())
            sw = []
            for x in lk["swaps"]:
                ms = unreal.RDMatSwap21(); ms.set_editor_property("part", int(x["part"])); ms.set_editor_property("slot", int(x["slot"])); ms.set_editor_property("material", unreal.load_asset(x["material"])); sw.append(ms)
            for key, val in (("name", f"Stall20_{v['trade']}"), ("town", f"{city}.Stalls"), ("title", v["name"]), ("calling", v["calling"]),
                             ("mesh", unreal.load_asset(lk["mesh"])), ("parts", [unreal.load_asset(p) for p in lk["parts"]]), ("lines", v["lines"]),
                             ("topics", []), ("count", 1), ("scale", 1.0), ("material_swaps", sw)):
                d.set_editor_property(key, val)
            made.append(d)
            REPORT.append(f"vendors21: {city} {v['trade']} {v['name']}, {v['calling']}: look {lk['look']} ({lk['mesh'].split('/')[-1]}, {lk['dye']}/{lk['dye2']}, hair {lk['hair']})")
    g.set_editor_property("townsfolk", kept + made)
    g.modify(); les.save_current_level()
    REPORT.append(f"vendors21: {len(made)} keepers in {len(cities)} cities ({len(kept)} other townsfolk kept); run 869 before a package")
    del g


def vendors():
    J = json.load(open(VENDORS, encoding="utf-8"))
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world.get_name() != "brokenspire":
        les.load_level("/Game/RandomDungeon/Maps/brokenspire"); world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    defs = list(g.get_editor_property("townsfolk"))
    # (the town's own trader, the template: Brokenspire's (no town of its own))
    tpl = next(d for d in defs if d.get_editor_property("role") == unreal.RDTownRole.TRADER and not str(d.get_editor_property("town")))
    kept = [d for d in defs if str(d.get_editor_property("town")) != STALLS_TOWN]
    made, meshes = [], set()
    for v in J["vendors"]:
        m = unreal.load_asset(v["mesh"])
        assert isinstance(m, unreal.SkeletalMesh), v["mesh"]
        assert v["mesh"] not in meshes, "two vendors on one body: " + v["mesh"]
        meshes.add(v["mesh"])
        d = unreal.RDTownsfolkDef()
        d.import_text(tpl.export_text())
        b = m.get_bounds(); top = b.origin.z + b.box_extent.z
        prts = [] if top > 170.0 else parts_of(m)
        for k, x in (("name", f"Stall20_{v['trade']}"), ("town", STALLS_TOWN), ("title", v["name"]), ("calling", v["calling"]), ("mesh", m),
                     ("parts", prts), ("lines", v["lines"]), ("topics", []), ("count", 1), ("scale", float(v.get("scale", 1.0)))):
            d.set_editor_property(k, x)
        made.append(d)
        REPORT.append(f"vendors: trade {v['trade']} {v['name']}, {v['calling']}: {m.get_name()} parts {[p.get_name() for p in prts]}")
    assert len(made) == 12 and sorted(int(v["trade"]) for v in J["vendors"]) == list(range(12)), "twelve trades, one each"
    g.set_editor_property("townsfolk", kept + made)
    g.modify(); les.save_current_level()
    REPORT.append(f"vendors: {len(made)} stand keepers on brokenspire's generator ({len(kept)} other townsfolk kept); run 869 before a package")
    del g


if "lineup" in ARGS:
    lineup()
    # (nothing of the lineup left on the scratch level: a leftover was saved with it once)
    for a in eas.get_all_level_actors():
        if isinstance(a, (unreal.SkeletalMeshActor, unreal.SceneCapture2D)) and a.get_actor_location().z > 250000.0: eas.destroy_actor(a)
if "vendors" in ARGS: vendors()
def peasants_clean():
    """the copies and instances under Peasants21 that nothing refers to (a run's left-overs) deleted; the ones a def uses kept"""
    gone = 0
    for a in eal.list_assets(P21, recursive=True, include_folder=False):
        p = a.split(".")[0]
        if not eal.find_package_referencers_for_asset(p, False):
            if eal.delete_asset(p): gone += 1
    REPORT.append(f"peasants clean: {gone} unused copies and instances deleted")


if "peasants" in ARGS and "clean" in ARGS: peasants_clean()
if "peasants" in ARGS: peasants()
if "lineup21" in ARGS:
    lineup21()
    for a in eas.get_all_level_actors():
        if isinstance(a, (unreal.SkeletalMeshActor, unreal.SceneCapture2D)) and a.get_actor_location().z > 250000.0: eas.destroy_actor(a)
if "vendors21" in ARGS: vendors21()
for r in REPORT: print("V20", r)
gc.collect()

"""958: the user's list of 2026-12-03 (docs/improvements22.txt; the plan docs/improvements22_plan.md), its second stage, by part (957 is the first).

    958_improvements22b.py lineup <dir>   PR 8: the Vikings pack's full bodies (/Game/Vikings/Mesh_UE5/Full/SKM_Viking_Full_01 to _09, _010 to
        _016) each pictured alone in its base colour from the front and the side (<dir>/m22_<n>_<front|side>.png, 953 lineup's way), its height
        and parts printed: the militia's leather armour is chosen by eye from these (the packs' names say nothing of the clothes), into
        SourceArt/list22/militia22.json's "bodies". Run it on the scratch level (rl_scratch): nothing of it is left there.
    958_improvements22b.py militia        PR 8 on brokenspire: the villages' militia (C++ RD/RDList22f.cpp): townsfolk defs of the role Militia
        with the town "Wild.Militia22" (no town deals them: SpawnTownPeople's pools and the villages' households skip a def with a town of
        its own), each a copy of the town's own militiaman (militia22.json's "template", Militia1: its idle, walk, work clips (Die, Hit, Run),
        its sword and grip) on a body of militia22.json's "bodies", with its title and the village watch's lines ({village}: the village's
        name). Its old copies taken out first. Then 869 (the new bodies' materials' usages for the package).
Run on the editor with any level open (militia opens brokenspire and saves it)."""
import os, sys, json, math, gc
import unreal

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else []
REPORT = []
eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
MAP = "/Game/RandomDungeon/Maps/brokenspire"
MILITIA = os.path.join(unreal.Paths.project_dir(), "SourceArt", "list22", "militia22.json")
VIKINGS = [f"/Game/Vikings/Mesh_UE5/Full/SKM_Viking_Full_{n:02d}" if n < 10 else f"/Game/Vikings/Mesh_UE5/Full/SKM_Viking_Full_0{n}" for n in range(1, 17)]


def parts_of(mesh):
    """a body without its head: its pack's Separate folder's head, hair, beard and moustache (953's rule)"""
    out = []
    p = mesh.get_path_name().split(".")[0]
    if "/Full/" not in p: return out
    base_dir = p.rsplit("/Full/", 1)[0] + "/Separate/"
    stem = mesh.get_name().split("_Full_")[0]
    for part in ("_Head", "_Hair", "_Beard", "_Mustache"):
        if eal.does_asset_exist(base_dir + stem + part): out.append(unreal.load_asset(base_dir + stem + part))
    return out


def top_of(mesh):
    b = mesh.get_bounds(); return b.origin.z + b.box_extent.z


def lineup():
    out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    world = ues.get_editor_world()
    O = unreal.Vector(0.0, 0.0, 300000.0)
    for i, path in enumerate(VIKINGS):
        if not eal.does_asset_exist(path): REPORT.append(f"lineup: {path} does not exist"); continue
        m = unreal.load_asset(path)
        if not isinstance(m, unreal.SkeletalMesh): REPORT.append(f"lineup: {path} is no skeletal mesh"); continue
        top = top_of(m); prts = [] if top > 170.0 else parts_of(m)
        REPORT.append(f"lineup: m22_{i} {m.get_name()} top {top:.0f} cm parts {[p.get_name() for p in prts]}")
        acts = []
        try:
            a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(a)
            a.skeletal_mesh_component.set_skinned_asset_and_update(m)
            for p in prts:
                pa = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(pa)
                pa.skeletal_mesh_component.set_skinned_asset_and_update(p)
            h = max(top, 180.0)
            for view, yaw in (("front", -90.0), ("side", 0.0)):
                # (the packs' bodies face +Y (882's mesh_yaw -90): the front camera stands at +Y looking back)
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
                    unreal.RenderingLibrary.export_render_target(world, rt, out, f"m22_{i}_{view}.png")
                finally:
                    eas.destroy_actor(cam)
        finally:
            for x in acts: eas.destroy_actor(x)


def open_map():
    """brokenspire opened; the scratch level the lineup ran on is left marked changed (its actors made and destroyed): its changes are
    dropped, never saved (PR 8's run: the load refused while they stood)"""
    w = ues.get_editor_world()
    if w.get_path_name().startswith(MAP + "."): return
    if "/RandomLevel/Test/rl_scratch" in w.get_path_name():
        try:
            les.load_level(MAP, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
            return
        except Exception:
            unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    les.load_level(MAP)


MEL = unreal.MaterialEditingLibrary
L22M = "/Game/RandomDungeon/List22/Militia"
# (the item asks for leather armour: the Viking bodies' tunics and trousers are grey-blue cloth in play (888 militia22's close picture);
# their cloth and trouser slots are dyed a leather brown, as 953 dyes the peasants' clothes: a copy of the slot's material with a dye on its
# base colour, an instance of it per body and slot, the def's material swaps)
# (a lighter leather (the coordinator's of 2026-12-03: at (0.40, 0.25, 0.13) the close picture read dark grey))
LEATHER = (0.55, 0.36, 0.20)


def copy_params22(src, mi):
    """the slot's own material instance's values (its textures, colours, numbers and switches, inherited along its chain) set on the dyed
    instance: the dye instance's parent is a copy of the chain's base material, and without them it drew that material's defaults (the
    seventh run's militiaman dark grey: the Viking bodies' cloth slots are instances whose textures are their own). Returns how many"""
    if not isinstance(src, unreal.MaterialInstance): return 0
    own = ("Tint22", "Gain22", "Amount22")
    n = 0
    for nm in MEL.get_texture_parameter_names(src):
        if str(nm) in own: continue
        MEL.set_material_instance_texture_parameter_value(mi, nm, MEL.get_material_instance_texture_parameter_value(src, nm)); n += 1
    for nm in MEL.get_vector_parameter_names(src):
        if str(nm) in own: continue
        MEL.set_material_instance_vector_parameter_value(mi, nm, MEL.get_material_instance_vector_parameter_value(src, nm)); n += 1
    for nm in MEL.get_scalar_parameter_names(src):
        if str(nm) in own: continue
        MEL.set_material_instance_scalar_parameter_value(mi, nm, MEL.get_material_instance_scalar_parameter_value(src, nm)); n += 1
    try:
        for nm in MEL.get_static_switch_parameter_names(src):
            MEL.set_material_instance_static_switch_parameter_value(mi, nm, MEL.get_material_instance_static_switch_parameter_value(src, nm)); n += 1
    except Exception as e_:
        REPORT.append(f"militia: the static switches of {src.get_name()} not copied ({e_})")
    return n


def dyed_copy22(src):
    import zlib
    sp = src.get_path_name().split(".")[0]
    name = "M_M22_" + src.get_name().replace("M_", "", 1) + "_" + format(zlib.crc32(sp.encode("utf-8")) & 0xffffffff, "08x")
    path = f"{L22M}/{name}"
    if eal.does_asset_exist(path): return unreal.load_asset(path)
    m = eal.duplicate_asset(sp, path); assert m, ("no copy", sp)
    node = MEL.get_material_property_input_node(m, unreal.MaterialProperty.MP_BASE_COLOR); assert node, ("nothing into the base colour", name)
    out = MEL.get_material_property_input_node_output_name(m, unreal.MaterialProperty.MP_BASE_COLOR)
    de = MEL.create_material_expression(m, unreal.MaterialExpressionDesaturation, -500, 300)
    tint = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, 450); tint.set_editor_property("parameter_name", "Tint22"); tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    gain = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 600); gain.set_editor_property("parameter_name", "Gain22"); gain.set_editor_property("default_value", 2.0)
    amt = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 700); amt.set_editor_property("parameter_name", "Amount22"); amt.set_editor_property("default_value", 0.0)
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


def leather_swaps(i, mesh):
    """the def's swaps: each cloth or trouser slot of the body dyed leather brown"""
    sw, done = [], []
    for si, sm in enumerate(mesh.get_editor_property("materials")):
        nm = str(sm.material_slot_name); mi0 = sm.material_interface
        if not mi0 or not any(k in nm for k in ("Cloth", "Pans", "default")): continue
        base = mi0
        while isinstance(base, unreal.MaterialInstance): base = base.get_editor_property("parent")
        cm = dyed_copy22(base)
        name = f"MI_M22_{i}_{si}"; path = f"{L22M}/{name}"
        mi = unreal.load_asset(path) if eal.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, L22M, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, cm)
        np_ = copy_params22(mi0, mi)
        MEL.set_material_instance_vector_parameter_value(mi, "Tint22", unreal.LinearColor(LEATHER[0], LEATHER[1], LEATHER[2], 1.0))
        MEL.set_material_instance_scalar_parameter_value(mi, "Amount22", 0.85)
        MEL.set_material_instance_scalar_parameter_value(mi, "Gain22", 4.0)          # (the Viking cloth is dark (0.1 to 0.2): at 2 the leather read near black in play)
        MEL.update_material_instance(mi)
        eal.save_loaded_asset(mi, False)
        # (the slot's textures reached the dyed instance: its base colour's texture parameters read back the same as the slot's own)
        if isinstance(mi0, unreal.MaterialInstance):
            for tn in MEL.get_texture_parameter_names(mi0):
                assert MEL.get_material_instance_texture_parameter_value(mi, tn) == MEL.get_material_instance_texture_parameter_value(mi0, tn), f"958 militia: {name}'s {tn} not copied"
        REPORT.append(f"militia: {name} on {mesh.get_name()} slot {si} {nm}: {np_} values of {mi0.get_name()} kept under the dye")
        ms = unreal.RDMatSwap21(); ms.set_editor_property("part", -1); ms.set_editor_property("slot", si); ms.set_editor_property("material", mi)
        sw.append(ms); done.append(nm)
    return sw, done


def militia():
    J = json.load(open(MILITIA, encoding="utf-8"))
    open_map()
    world = ues.get_editor_world()
    g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    defs = list(g.get_editor_property("townsfolk"))
    tpl = next((d for d in defs if str(d.get_editor_property("name")) == J["template"]), None)
    assert tpl is not None, f"958 militia: no townsfolk def {J['template']} on brokenspire"
    assert tpl.get_editor_property("role") == unreal.RDTownRole.MILITIA, f"958 militia: {J['template']} is no militiaman"
    assert tpl.get_editor_property("guard_weapon"), f"958 militia: {J['template']} has no sword (918 guards)"
    town = J["town"]
    kept = [d for d in defs if str(d.get_editor_property("town")) != town]
    made, seen = [], set()
    used = {d.get_editor_property("mesh").get_path_name().split(".")[0] for d in kept if d.get_editor_property("mesh")}
    for i, b in enumerate(J["bodies"]):
        path = b["mesh"]
        assert eal.does_asset_exist(path), f"958 militia: {path} does not exist"
        assert path not in seen, f"958 militia: two militia on one body {path}"
        seen.add(path)
        m = unreal.load_asset(path)
        assert isinstance(m, unreal.SkeletalMesh), path
        # (the same skeleton as the template's: its clips (the strikes on the generator, its work clips) play on it)
        sk_t = tpl.get_editor_property("mesh").get_editor_property("skeleton"); sk_m = m.get_editor_property("skeleton")
        assert sk_m == sk_t, f"958 militia: {m.get_name()}'s skeleton {sk_m.get_name() if sk_m else None} is not {J['template']}'s {sk_t.get_name() if sk_t else None}"
        d = unreal.RDTownsfolkDef(); d.import_text(tpl.export_text())
        prts = [] if top_of(m) > 170.0 else parts_of(m)
        for k, x in (("name", f"Militia22_{i}"), ("town", town), ("title", b.get("title", "a militiaman")), ("calling", "of the village's watch"),
                     ("mesh", m), ("parts", prts), ("lines", list(J["lines"])), ("topics", []), ("count", 1), ("material_swaps", [])):
            d.set_editor_property(k, x)
        sw, dyed = leather_swaps(i, m)
        assert dyed, f"958 militia: no cloth slot to dye on {m.get_name()}"
        d.set_editor_property("material_swaps", sw)
        made.append(d)
        REPORT.append(f"militia: Militia22_{i} {b.get('title')} on {m.get_name()} (top {top_of(m):.0f} cm, parts {[p.get_name() for p in prts]}, leather on {dyed})"
                      + (" (a body the town also deals)" if path in used else ""))
    assert made, "958 militia: no bodies"
    g.set_editor_property("townsfolk", kept + made)
    g.modify(); les.save_current_level()
    REPORT.append(f"militia: {len(made)} militia defs of the town {town} on brokenspire ({len(kept)} other townsfolk kept); run 869 before a package")
    del g


if "lineup" in ARGS:
    lineup()
    # (nothing of the lineup left on the scratch level)
    for a in eas.get_all_level_actors():
        if isinstance(a, (unreal.SkeletalMeshActor, unreal.SceneCapture2D)) and a.get_actor_location().z > 250000.0: eas.destroy_actor(a)
if "militia" in ARGS: militia()
for r in REPORT: print("958", r)
unreal.log("958 done: " + " | ".join(REPORT)[:3000])
gc.collect()

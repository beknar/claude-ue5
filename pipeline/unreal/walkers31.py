"""The list of 2026-12-24 (docs/improvements31_plan.md), PR 10 and PR 15: Ashenreach's clankers and Kethrys Spire's creatures of light into the
game. A module of 984_cities31.py's (its parts `clankers` and `creatures`); needs the build with RD/RDWalkers31.h.

  part_clankers()   SourceArt/list31/kits/walkers/SK_Clanker_<Porter|Walker|Hauler>.fbx (blender_numpy/clanker31.py; ignored) as skeletal meshes
                    under /Game/RandomDungeon/List31/Walkers/<Kind> with their clips Idle, Walk, Turn, TurnR, Vent; their slots T31_<id> the
                    materials MI_T31_<id> of `984 textures` (run that first); their kinds onto brokenspire's generator (WalkerKinds31, plan 2)
  part_creatures()  SK_Creature_<Jelly|Stag|Dragon|Raven>.fbx (creature31.py) with Drift or Idle and Walk; M_T31_Light and MI_T31_light: unlit,
                    masked by a dither that changes each frame (the mesh's vertex colours: R how solid, G cyan to violet, B along it, for the
                    light that runs through it), no light in Lumen's scene; their kinds, plan 4
Each run imports again over what is there (the meshes in place, their clips checked first, then swapped with rl_scratch open) and replaces that
city's kinds alone. Then 869 (the materials' usage). `984 clankers,creatures`; the counts, the light and the loops are WHO's, below."""
import gc, json, os
import unreal

ART = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list31")); SRC = os.path.join(ART, "kits", "walkers")
ROOT = "/Game/RandomDungeon/List31"; DT = ROOT + "/Walkers"; MAP = "/Game/RandomDungeon/Maps/brokenspire"; SCRATCH = "/Game/RandomLevel/Test/rl_scratch"
STEAM = "/Game/UndergroundBunker/Particles/NS1_Smoke/NS_NS1_Steam"          # (the wilds' steam: 887)
KEYS = ("Idle", "Walk", "Turn", "TurnR", "Vent", "Drift")
eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()

# (what is chosen, not measured: how many of each a city has; between which seconds it stops to vent or to stand; its steam's size; how far each
# side of its line a creature's round goes, its rise and fall besides its clip, its light)
WHO = {
    "Porter":  dict(count=3, rest_every=(20, 50), steam_scale=0.35),
    "Walker":  dict(count=3, rest_every=(25, 60), steam_scale=0.5),
    "Hauler":  dict(count=2, rest_every=(25, 60), steam_scale=0.8),
    "Jelly":   dict(count=3, loop=90, hover=10, hover_secs=8, candelas=25, light_z=220, light_color=(0.35, 0.65, 1.0)),
    "Stag":    dict(count=2, loop=150, rest_every=(18, 40), candelas=20, light_z=170, light_color=(0.35, 0.75, 1.0)),
    "Dragon":  dict(count=1, loop=170, hover=14, hover_secs=9, candelas=20, light_z=235, light_color=(0.5, 0.45, 1.0)),
    "Raven":   dict(count=2, loop=130, hover=12, hover_secs=6, candelas=10, light_z=320, light_color=(0.35, 0.7, 1.0)),
}


def P(*a): print("984 walkers", *a)


def world(): return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def obj_gc(): gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")


def generator():
    w = world()
    if not w or not w.get_path_name().startswith(MAP + "."):
        w = None; unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(MAP); obj_gc(); w = world()
    assert w.get_path_name().startswith(MAP + "."), w.get_path_name()
    return next(a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDDungeonGenerator))


# ---------------------------------------------------------------------------------------------------------------- the meshes and their clips
def clip_key(name):
    k = str(name).split("_")[-1]; return k if k in KEYS else None


def path_of(p): return str(p).split(".")[0]


def fbx_options(mesh_too, skeleton=None):
    o = unreal.FbxImportUI(); o.set_editor_property("import_mesh", mesh_too); o.set_editor_property("import_as_skeletal", True)
    o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH if mesh_too else unreal.FBXImportType.FBXIT_ANIMATION)
    o.set_editor_property("import_animations", not mesh_too); o.set_editor_property("import_materials", False); o.set_editor_property("import_textures", False)
    if skeleton: o.set_editor_property("skeleton", skeleton)
    if mesh_too:
        d = o.skeletal_mesh_import_data; d.set_editor_property("update_skeleton_reference_pose", True)
        d.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)          # (the creatures' material reads them)
    return o


def run_task(f, dest, opts):
    t = unreal.AssetImportTask(); t.filename = f; t.destination_path = dest; t.automated = True; t.replace_existing = True; t.save = True; t.options = opts
    AT.import_asset_tasks([t])


def assets_of(d):
    a = [unreal.load_asset(path_of(p)) for p in eal.list_assets(d, recursive=False)] if eal.does_directory_exist(d) else []
    return next((x for x in a if isinstance(x, unreal.SkeletalMesh)), None), {clip_key(x.get_name()): x for x in a if isinstance(x, unreal.AnimSequence) and clip_key(x.get_name())}


def import_kind(kind, R):
    """the mesh over what is there (the level keeps pointing at it), then every take into a folder of its own, checked, and only then in the old
    clips' place (an import over a clip keeps its old keys: 915), the scratch level open meanwhile"""
    d = f"{DT}/{kind}"; f = os.path.join(SRC, R["fbx"]); assert os.path.exists(f), ("no FBX: run clanker31.py / creature31.py into kits/walkers first", f)
    if not eal.does_directory_exist(d): eal.make_directory(d)
    run_task(f, d, fbx_options(True)); mesh, _ = assets_of(d); assert mesh, ("no skeletal mesh came from", f)
    tmp = d + "/_takes"
    if eal.does_directory_exist(tmp): eal.delete_directory(tmp)
    run_task(f, tmp, fbx_options(False, mesh.get_editor_property("skeleton"))); mesh = None; new = {}; bad = []
    for p in eal.list_assets(tmp, recursive=True):
        x = unreal.load_asset(path_of(p)); k = clip_key(x.get_name()) if isinstance(x, unreal.AnimSequence) else None
        if k is None and isinstance(x, unreal.AnimSequence) and len(R["clips"]) == 1: k = next(iter(R["clips"]))          # (a lone take is named by its file)
        if k in R["clips"]:
            new[k] = path_of(p); L = R["clips"][k]["length_s"]
            if abs(x.get_play_length() - L) > 1.0 / 30.0 + 0.005: bad.append(f"{k} {x.get_play_length():.3f} s for {L:.3f}")
        x = None
    bad += [k + " missing" for k in R["clips"] if k not in new]
    if bad: eal.delete_directory(tmp); raise RuntimeError(f"984 walkers: {kind}'s takes did not import as Blender built them ({bad}): its old clips are left")
    old = [path_of(p) for p in eal.list_assets(d, recursive=False) if str(eal.find_asset_data(path_of(p)).asset_class_path.asset_name) == "AnimSequence"]
    if old:
        if not world().get_path_name().startswith(SCRATCH + "."): unreal.EditorLoadingAndSavingUtils.load_map(SCRATCH)
        obj_gc()
        for p in old: assert eal.delete_asset(p), ("still held", p)
    for k, p in new.items(): assert eal.rename_asset(p, f"{d}/AS_{kind}_{k}"), ("not renamed", p)
    eal.delete_directory(tmp); mesh, seqs = assets_of(d); assert set(seqs) == set(R["clips"]), (kind, sorted(seqs), sorted(R["clips"]))
    for k, s in seqs.items():
        # (sampled at 30 a second its length can be off by part of a frame: played at Blender's, its stride with it)
        L = R["clips"][k]["length_s"]; s.set_editor_property("rate_scale", s.get_play_length() / L if abs(s.get_play_length() - L) > 0.002 else 1.0)
        s.set_editor_property("enable_root_motion", False); eal.save_loaded_asset(s, False)
    return mesh, seqs


def dress(mesh, kind, only=None):
    ms = list(mesh.get_editor_property("materials")); got = []
    for s in ms:
        n = str(s.get_editor_property("material_slot_name")).split(".")[0]; mi = only if only else unreal.load_asset(f"{ROOT}/Mat/MI_{n}")
        assert mi, (kind, "no material for the slot (984 textures first)", n); s.set_editor_property("material_interface", mi); got.append(n)
    mesh.modify(); mesh.set_editor_property("materials", ms); eal.save_loaded_asset(mesh, False); return got


# ---------------------------------------------------------------------------------------------------------------- the creatures' light
def light_material():
    """M_T31_Light, its graph made anew in place each run; MI_T31_light"""
    U = unreal; MP = U.MaterialProperty; path = ROOT + "/Mat/M_T31_Light"
    m = unreal.load_asset(path) if eal.does_asset_exist(path) else AT.create_asset("M_T31_Light", ROOT + "/Mat", U.Material, U.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    m.set_editor_property("shading_model", U.MaterialShadingModel.MSM_UNLIT); m.set_editor_property("blend_mode", U.BlendMode.BLEND_MASKED)
    m.set_editor_property("two_sided", True); m.set_editor_property("used_with_skeletal_mesh", True)

    def node(cls, x, y, **kw):
        e = MEL.create_material_expression(m, cls, x, y)
        for k, v in kw.items(): e.set_editor_property(k, v)
        return e

    def custom(name, code, out, pins, x, y):
        c = node(U.MaterialExpressionCustom, x, y, code=code, output_type=out, description=name); L = []
        for n, _e, _o in pins: q = U.CustomInput(); q.set_editor_property("input_name", n); L.append(q)
        c.set_editor_property("inputs", L)
        for n, e, o in pins: assert MEL.connect_material_expressions(e, o, c, n), (name, "pin", n)
        return c
    vc = node(U.MaterialExpressionVertexColor, -1200, 0); tm = node(U.MaterialExpressionTime, -1200, 260); fr = node(U.MaterialExpressionFresnel, -1200, 380, exponent=2.0, base_reflect_fraction=0.0)
    ca = node(U.MaterialExpressionVectorParameter, -1200, -420, parameter_name="ColorA", default_value=U.LinearColor(0.10, 0.62, 1.0, 1)); cb = node(U.MaterialExpressionVectorParameter, -1200, -220, parameter_name="ColorB", default_value=U.LinearColor(0.52, 0.18, 1.0, 1))
    gl = node(U.MaterialExpressionScalarParameter, -1200, 520, parameter_name="Glow", default_value=3.0); so = node(U.MaterialExpressionScalarParameter, -1200, 640, parameter_name="Solid", default_value=0.85)
    # (paler at its heart, brighter at its outline, a slow wave of light running along it)
    e = custom("RDLight31", "float3 c = lerp(A.rgb, B.rgb, saturate(G));\nc = lerp(c, float3(0.8, 0.93, 1.0), 0.5 * R * R);\n"
               "float w = 0.72 + 0.28 * sin(6.2831853 * (B1 * 1.5 - T * 0.32)) ;\nreturn c * Glow * w * (0.30 + 0.45 * R + 0.65 * saturate(F));", U.CustomMaterialOutputType.CMOT_FLOAT3,
               [("A", ca, ""), ("B", cb, ""), ("R", vc, "R"), ("G", vc, "G"), ("B1", vc, "B"), ("T", tm, ""), ("F", fr, ""), ("Glow", gl, "")], -700, 0)
    # (962: the engine's DitherTemporalAA did nothing there: a dither of our own, another each frame, so that TSR and DLSS blend it to a haze)
    k = custom("RDLightMask31", "float2 p = floor(Parameters.SvPosition.xy) + 5.588238 * (float)(View.StateFrameIndex % 8);\nfloat n = frac(52.9829189 * frac(dot(p, float2(0.06711056, 0.00583715))));\n"
               "return saturate(R * S) > n + 0.004 ? 1.0 : -1.0;", U.CustomMaterialOutputType.CMOT_FLOAT1, [("R", vc, "R"), ("S", so, "")], -700, 420)
    assert MEL.connect_material_property(k, "", MP.MP_OPACITY_MASK)
    try:          # (seen, but no source of bounced light: 984's no_gi)
        gi = node(U.MaterialExpressionGIReplace, -300, 0); z = node(U.MaterialExpressionConstant3Vector, -520, 200, constant=U.LinearColor(0, 0, 0, 1))
        assert MEL.connect_material_expressions(e, "", gi, "Default") and MEL.connect_material_expressions(z, "", gi, "DynamicIndirect"); assert MEL.connect_material_property(gi, "", MP.MP_EMISSIVE_COLOR)
    except AttributeError as x: P("no GIReplace here:", x); assert MEL.connect_material_property(e, "", MP.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    q = ROOT + "/Mat/MI_T31_light"; mi = unreal.load_asset(q) if eal.does_asset_exist(q) else AT.create_asset("MI_T31_light", ROOT + "/Mat", U.MaterialInstanceConstant, U.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, m); MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False)
    st = MEL.get_statistics(m); P("M_T31_Light", st.num_pixel_shader_instructions, "pixel instructions (its compile: the editor's log)"); return mi


# ---------------------------------------------------------------------------------------------------------------- their kinds
def V(a): return unreal.Vector(float(a[0]), float(a[1]), float(a[2]))


def soles(R):
    """(bone, point) for the tests: a clanker's heel and toes, a stag's hoof (Unreal's axes, the mesh as built)"""
    out = []
    for f in R.get("feet", {}).values():
        if "hoof_cm" in f: out.append((f["bone"], V(f["hoof_cm"]))); continue
        s = f["sole_cm"]
        for a, b in ((s[0], s[1]), (s[2], s[3])): out.append((f["bone"], V([(x + y) * 0.5 for x, y in zip(a, b)])))
    return out


def kind_of(name, R, plan, mesh, C, solid):
    w = WHO[name]; k = unreal.RDWalkerKind31(); speed = float(R.get("walk_speed_cm_s") or R["drift_speed_cm_s"]); S = k.set_editor_property
    S("name", name); S("plan", plan); S("count", w["count"]); S("mesh", mesh); S("walk", C.get("Walk") or C["Drift"])
    for p, c in (("idle", "Idle"), ("turn_l", "Turn"), ("turn_r", "TurnR"), ("vent", "Vent")):
        if c in C: S(p, C[c])
    S("scale", 1.0); S("low", max(float(R.get("lowest_cm", 0.0)), 0.0)); S("height", float(R["height_cm"])); S("radius", float(R["radius_cm"]))
    S("speed", speed); S("clip_speed", speed); S("turn_deg_s", float(R.get("turn_deg_s", 40.0))); S("solid", solid); S("planted", float(R.get("planted_share", 0.0)) if solid else 0.0)
    for p in ("loop", "hover", "hover_secs", "candelas", "light_z", "steam_scale"):
        if p in w: S(p, float(w[p]))
    if "light_color" in w: S("light_color", unreal.LinearColor(*w["light_color"], 1.0))
    r = w.get("rest_every", (0, 0)); S("rest_every", unreal.Vector2D(float(r[0]), float(r[1])))
    if "Vent" in C:
        fx = unreal.load_asset(STEAM); S("vent_bones", [unreal.Name(v["bone"]) for v in R["vents"].values()]); S("vent_from", float(R["vent_from_s"])); S("vent_to", float(R["vent_to_s"]))
        if fx: S("steam_fx", fx)
        else: P("NO STEAM", STEAM)
    f = soles(R); S("foot_bones", [unreal.Name(b) for b, _v in f]); S("foot_soles", [v for _b, v in f]); return k


def write(plan, kinds):
    g = generator(); old = [o for o in g.get_editor_property("walker_kinds31") if o.get_editor_property("plan") != plan]
    g.set_editor_property("walker_kinds31", old + kinds); g.modify(); ok = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
    P("kinds", [f"{o.get_editor_property('name')} x{o.get_editor_property('count')}" for o in g.get_editor_property("walker_kinds31")], "saved", ok); g = None


def part(file, names, plan, solid, light):
    J = json.load(open(os.path.join(ART, file), encoding="utf-8")); made = {}
    # (all imported first: an import with clips there before opens the scratch level, and what was loaded goes with it)
    for n in names: import_kind(n, J[n])
    mi = light_material() if light else None
    for n in names:
        mesh, seqs = assets_of(f"{DT}/{n}"); got = dress(mesh, n, mi); made[n] = (mesh, seqs); P(n, J[n]["triangles"], "triangles, slots", got, "clips", sorted(seqs))
    write(plan, [kind_of(n, J[n], plan, made[n][0], made[n][1], solid) for n in names]); made = mi = None; gc.collect()


def part_clankers(): part("clanker31.json", ("Porter", "Walker", "Hauler"), 2, True, False)


def part_creatures(): part("creature31.json", ("Jelly", "Stag", "Dragon", "Raven"), 4, False, True)

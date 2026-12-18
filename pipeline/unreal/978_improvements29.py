"""The user's list of 2026-12-17 (docs/improvements29.txt; its plan docs/improvements29_plan.md, a PR a piece; C++ RD/RDList29*.cpp):
its stage on `brokenspire` (play stopped; the level is loaded if another is open). Parts (argv, comma separated):
  water      (PR 11) "import the water effects in the Nature Water FX pack into the game for all water/wet areas": the pack copied from
             the Fab vault cache (VAULT, read only) into Content/NatureWaterFX (its Maps folder, the demo level, left out; a file already
             there of the same size is not copied again), the folder scanned, the import log read for "Default Material will be used"
             and the pack's errors (said in the report), every Niagara system of the pack compiled by 5.9 and saved (952's rule:
             URDEditorPlay.CompileNiagaraSystems), each use's system (USES) checked to exist and written onto the generator (C++
             RD/RDList29j.cpp: WaterSplash29, WaterSplashBig29, WaterWake29, WaterWakeHorse29, WaterStream29, WaterFall29, WaterFallBig29,
             WaterSteam29, WaterRain29, WaterFountain29); the wilds' decal kinds written again through wild_decals28.py (layers28.json's
             "marsh_wet29": the marshes' wet ground, placement "marsh"); the level saved, loaded again and read back. Then 869 (the pack's
             materials in a packaged game). In play rd.WaterFx29 0 shows none of the pack's effects, rd.Marsh29 0 (read as the wilds'
             world is made) gives list 28's marshes; its tests are 888 marsh29,waterfx29 -Light; offline RDWildProbe -Marsh29
  peaks      (PR 12) "the mountain peaks are empty": the assets of the peaks' life found by name under /Game (nothing copied: a pack the
             project lacks is said in the report) or made here, and written onto the generator (C++ RD/RDList29k.cpp):
               - PeaksCrowsFx29 (NS_Crows_01, else a crow flock, else a birds' flock as a stand-in);
               - the snow blown off the ridges: our own plumes' material M_RD_Peaks29_SnowPuff under /Game/RandomDungeon/Peaks29 (a soft
                 disc of drifting noise, unlit, translucent, two-sided, its opacity times the instance's custom data 0, faded where it
                 meets the ground and near the camera, its "Light" the daylight; made again each run) on PeaksSnowPuffMaterial29, the
                 engine's plane on PeaksSnowPuffMesh29; PeaksSnowFx29 a Niagara system named for snow blown (Snow with Blow, Drift, Wind,
                 Gust, Blizzard or Spindrift; none: left empty, the plumes laid: PeaksSnowMode29 0);
               - the soaring bird: eagle29.py's eagle (SourceArt/list29/eagle29/SK_Peaks29_Eagle.fbx: Blender first) imported under
                 /Game/RandomDungeon/Peaks29/Eagle (the mesh, then its takes into a scratch folder, checked, and moved over the old ones
                 with the scratch level open), its vertex colours' material M_Peaks29_Eagle, PeaksEagleMesh29, PeaksEagleAnim29 its Glide
                 and PeaksEagleFlap29 its Flap, scale 1 and yaw 0 (it faces +X at its real size); its import failing (or no FBX): an
                 eagle's, hawk's, falcon's, vulture's or condor's mesh found by name, else Medieval_Lake_Village's SM_Bird as a stand-in,
                 scaled by its bounds to a 2 m span (PeaksEagleScale29), a skeletal one's glide clip found by name;
               - the gusts' set Env.Gust29 in Sounds: SourceArt/list29/peaks29_sounds.json's, converted first by `rdc_sound_prep.py
                 SourceArt/list29/peaks29_sounds.json SourceArt/list29/audio_peaks29` (ignored), imported into
                 /Game/RandomDungeon/Peaks29/Audio (932 sounds' way); not converted: a sound wave under /Game named for a gust, a howl or
                 a whoosh of wind, not looping, 15 s or shorter; none: the set left out and said;
               - the wild animals' kinds Goat and Wolf checked among WildFauna (926 fauna and 890 make them).
             key=value args after the parts name an asset outright (snow=, crows=, eagle=, eagle_anim=, gust=). The level saved, loaded
             again and read back. Then 869 (the assets in a packaged game); wind28.json's
             biomes take the mountains and the peaks: 977 wind, then 944 nanite_wild and 869, sway their pines. In play rd.Peaks29 0
             lays nothing; its test is 888 peaks29 -Light
Args: <parts> [key=value ...] (default water)."""
import os, re, sys, gc, shutil
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib, wild_decals28
importlib.reload(wild_decals28)          # (ue_exec keeps a module imported between runs)

MAP = "/Game/RandomDungeon/Maps/brokenspire"
VAULT = r"I:\game assets\3d fab library data cache\VaultCache\WaterNat36fd89902f26V1\data\Content\NatureWaterFX"
PACK = "/Game/NatureWaterFX"
# (the open project's own Content, not this script's tree: run from a worktree, a copy beside the script is not the editor's)
DEST = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), "NatureWaterFX")
LEAVE_OUT = {"Maps"}          # (the pack's demo level and its built data, 75 MB: no use in the game)
# (each use's system and the generator's property it goes on)
USES = [("water_splash29", "NS_Impact_Medium"), ("water_splash_big29", "NS_Impact_Large"), ("water_wake29", "NS_Wake_Small"),
        ("water_wake_horse29", "NS_Wake_Medium"), ("water_stream29", "NS_Stream_Medium"), ("water_fall29", "NS_Waterfall_Medium"),
        ("water_fall_big29", "NS_Waterfall_Large"), ("water_steam29", "NS_Geyser_Small"), ("water_rain29", "NS_Impact_Small"),
        ("water_fountain29", "NS_Fountain_1")]
PARTS = [p.strip() for p in (sys.argv[1] if len(sys.argv) > 1 else "water").split(",") if p.strip()]
OPTS = dict(a.split("=", 1) for a in sys.argv[2:] if "=" in a)          # (peaks: an asset named outright, snow=/Game/...)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); eal = unreal.EditorAssetLibrary
REPORT = []


def generator():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def copy_pack():
    """the pack's files from the vault cache into Content (never the other way): those missing or of another size; the count copied"""
    if not os.path.isdir(VAULT):
        if os.path.isdir(DEST): REPORT.append("water: the vault cache is not reachable; the pack already in Content is used"); return 0
        raise RuntimeError(f"978 water: the pack is neither in the vault cache ({VAULT}) nor in Content")
    n = same = 0
    for root, dirs, files in os.walk(VAULT):
        rel = os.path.relpath(root, VAULT)
        dirs[:] = [d for d in dirs if not (rel == "." and d in LEAVE_OUT)]
        out = os.path.join(DEST, rel) if rel != "." else DEST
        os.makedirs(out, exist_ok=True)
        for f in files:
            src, dst = os.path.join(root, f), os.path.join(out, f)
            if os.path.exists(dst) and os.path.getsize(dst) == os.path.getsize(src): same += 1; continue
            shutil.copy2(src, dst); n += 1
    REPORT.append(f"water: the pack copied into Content/NatureWaterFX: {n} files new, {same} already there (Maps left out)")
    return n


def log_lines_since(size):
    p = wild_decals28.log_path()
    try:
        with open(p, "rb") as f: f.seek(size); return f.read().decode("utf-8", "replace").splitlines()
    except OSError: return []


def water():
    size0 = wild_decals28.log_size()
    copy_pack()
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    ar.scan_paths_synchronous([PACK], True)
    flt = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/Niagara", "NiagaraSystem")], package_paths=[PACK], recursive_paths=True)
    paths = sorted(str(a.package_name) for a in ar.get_assets(flt))
    systems = [s for s in (eal.load_asset(p) for p in paths) if isinstance(s, unreal.NiagaraSystem)]
    if not systems: raise RuntimeError(f"978 water: no Niagara system under {PACK} after the scan")
    asked = unreal.RDEditorPlay.compile_niagara_systems(systems, False)
    saved = sum(1 for s in systems if eal.save_loaded_asset(s, only_if_is_dirty=False))
    REPORT.append(f"water: {len(systems)} systems, {asked} asked to compile, {saved} saved")
    # (the log since the copy: a material the pack could not find, a compile's errors in the pack)
    bad = [l.strip() for l in log_lines_since(size0)
           if "Default Material will be used" in l or ("NatureWaterFX" in l and ("Error" in l or "error:" in l or "Failed" in l))]
    REPORT.append(f"water: the log since the copy: {len(bad)} lines of a default material or an error in the pack" + ("; " + " / ".join(bad[:6]) if bad else ""))
    by_name = {s.get_name(): s for s in systems}
    g = generator()
    missing = []
    for prop, name in USES:
        s = by_name.get(name)
        if not s: missing.append(name); continue
        g.set_editor_property(prop, s)
    if missing: raise RuntimeError(f"978 water: the pack has no {missing} (its systems: {sorted(by_name)})")
    # (the marshes' decal row with the others: the whole array is written again, as 977 decals)
    n = wild_decals28.apply(g, REPORT)
    g.modify(); les.save_current_level()
    # (read back from the level as saved, loaded again)
    les.load_level(MAP)
    g = generator()
    back = {prop: g.get_editor_property(prop) for prop, _ in USES}
    nobody = [p for p, v in back.items() if not v]
    if nobody: raise RuntimeError(f"978 water: not saved on the generator: {nobody}")
    REPORT.append("water: the generator's systems: " + ", ".join(f"{p}={v.get_name()}" for p, v in back.items()))
    marsh = [d for d in g.get_editor_property("wild_decals28") if str(d.get_editor_property("at")) == "marsh"]
    REPORT.append(f"water: {n} decal kinds, {len(marsh)} of the marshes" + (f" ({marsh[0].get_editor_property('name')}: {'a material' if marsh[0].get_editor_property('material') else 'NO MATERIAL'})" if marsh else ""))
    del systems, by_name, back, marsh


PEAKS_CROWS = ["NS_Crows_01", "NS_Crow_Flock"]          # (in order; then any "crow", then a birds' flock as a stand-in)
PEAKS_BIRDS = ["NS_Flying_Birds_01a", "NS_BirdFlock"]
PEAKS_SNOW = re.compile(r"(?i)snow.*(blow|drift|wind|gust|blizzard|spindrift)|(blow|drift|wind|gust|blizzard|spindrift).*snow")
PEAKS_EAGLE = re.compile(r"(?i)(eagle|hawk|falcon|vulture|condor|buzzard)")
PEAKS_EAGLE_STANDIN = "/Game/Medieval_Lake_Village/Meshs/SM_Bird"
PEAKS_GUST = re.compile(r"(?i)gust|howl|whoosh|wind_?blow|blizzard")
PEAKS_SPAN_CM = 200.0          # (the soaring bird's wings, an eagle's)
P29 = "/Game/RandomDungeon/Peaks29"
PUFF_MAT = P29 + "/M_RD_Peaks29_SnowPuff"
PUFF_QUAD = "/Engine/BasicShapes/Plane"          # (100 cm a side, facing +Z: the Rogue's smoke puffs' too)
PUFF_COLOR = [0.84, 0.88, 0.95]
PUFF_OPACITY = 0.5
EAGLE_DIR = P29 + "/Eagle"
EAGLE_MAT = P29 + "/M_Peaks29_Eagle"
EAGLE_KEYS = ["Glide", "Flap"]
SCRATCH = "/Game/RandomLevel/Test/rl_scratch"          # (open while the old clips are deleted: brokenspire holds them)
SA29 = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "list29")
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def p29_folder(d):
    if not eal.does_directory_exist(d): eal.make_directory(d)


def p29_material(path, build):
    """a material made again in place (its expressions cleared: whatever points at it keeps pointing at it); build(m, n, c, custom)"""
    d, name = path.rsplit("/", 1)
    p29_folder(d)
    if eal.does_asset_exist(path): m = unreal.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = TOOLS.create_asset(name, d, unreal.Material, unreal.MaterialFactoryNew())
    y = [0]

    def n(cls, **props):
        y[0] += 110; e = MEL.create_material_expression(m, cls, -700, y[0])
        for k, v in props.items(): e.set_editor_property(k, v)
        return e

    def c(a, ap, b, bp):
        assert MEL.connect_material_expressions(a, ap, b, bp) is not False, f"{name}: pin {bp}"

    def custom(code, ins, out=unreal.CustomMaterialOutputType.CMOT_FLOAT1):
        e = n(unreal.MaterialExpressionCustom); e.set_editor_property("code", code); e.set_editor_property("output_type", out)
        cis = []
        for nm in ins:
            ci = unreal.CustomInput(); ci.set_editor_property("input_name", nm); cis.append(ci)
        e.set_editor_property("inputs", cis)
        return e
    build(m, n, c, custom)
    MEL.recompile_material(m); eal.save_loaded_asset(m, only_if_is_dirty=False)
    ins = MEL.get_statistics(m).num_pixel_shader_instructions
    assert ins > 0, f"978 peaks: {name} did not compile"
    return m, ins


def peaks_puff_material():
    """the plumes' puff (925's puff, stretched a little along its quad's u and paler): its shape's soft disc broken by drifting noise,
    times the Opacity, the instance's custom data 0 (its fade in and out: the game's), the ground's depth (no hard line where it meets
    the rock) and the camera's distance (none over her eyes); its colour times "Light" (the daylight: the game's)"""
    def build(m, n, c, custom):
        uv = n(unreal.MaterialExpressionTextureCoordinate, coordinate_index=0); wp = n(unreal.MaterialExpressionWorldPosition); tm = n(unreal.MaterialExpressionTime)
        sh = custom("float2 d = (U - 0.5) * float2(1.0, 1.25); float r = length(d) * 2.0;\n"
                    "float n = sin(P.x * 0.011 + T * 0.9 + d.x * 5.0) * sin(P.y * 0.013 - T * 0.7 + d.y * 6.0) * 0.5 + 0.5;\n"
                    "float m = sin((d.x * 9.0 + d.y * 4.0) + T * 1.3 + P.z * 0.012) * 0.5 + 0.5;\n"
                    "float a = saturate(1.0 - r * (0.8 + 0.4 * n)); a = a * a * (3.0 - 2.0 * a);\nreturn a * (0.55 + 0.3 * n + 0.15 * m);", ["U", "P", "T"])
        c(uv, "", sh, "U"); c(wp, "", sh, "P"); c(tm, "", sh, "T")
        cd = n(unreal.MaterialExpressionPerInstanceCustomData, data_index=0)
        try: cd.set_editor_property("const_default_value", 1.0)          # (seen without instance data: whole)
        except Exception: pass
        sd = n(unreal.MaterialExpressionSceneDepth); pd = n(unreal.MaterialExpressionPixelDepth)
        op = custom("float g = saturate((SD - PD) / 200.0);\nfloat e = saturate((PD - 300.0) / 600.0);\nreturn saturate(S * O * D * g * e);", ["S", "O", "D", "SD", "PD"])
        c(sh, "", op, "S"); c(n(unreal.MaterialExpressionScalarParameter, parameter_name="Opacity", default_value=PUFF_OPACITY), "", op, "O")
        c(cd, "", op, "D"); c(sd, "", op, "SD"); c(pd, "", op, "PD")
        col = n(unreal.MaterialExpressionVectorParameter, parameter_name="Color", default_value=unreal.LinearColor(*(PUFF_COLOR + [1])))
        em = custom("return C * L * (0.8 + 0.3 * S);", ["C", "L", "S"], unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        c(col, "", em, "C"); c(n(unreal.MaterialExpressionScalarParameter, parameter_name="Light", default_value=1.0), "", em, "L"); c(sh, "", em, "S")
        assert MEL.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR) is not False
        assert MEL.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY) is not False
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("two_sided", True)
        # (a packaged game draws a mesh only in a material with its usage: the plumes are an instanced component)
        m.set_editor_property("used_with_instanced_static_meshes", True); m.set_editor_property("used_with_static_lighting", False)
    return p29_material(PUFF_MAT, build)


def peaks_eagle_material():
    """the eagle's colours are its vertices' (eagle29.py writes sRGB bytes; the engine reads them as they are: made linear here)"""
    def build(m, n, c, custom):
        vc = n(unreal.MaterialExpressionVertexColor)
        bc = custom("return pow(saturate(V.rgb), 2.2);", ["V"], unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        c(vc, "", bc, "V")
        assert MEL.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR) is not False
        r = n(unreal.MaterialExpressionConstant, r=0.85)
        assert MEL.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS) is not False
        m.set_editor_property("two_sided", True)          # (the wings' thin plates seen from under)
        m.set_editor_property("used_with_skeletal_mesh", True)
    return p29_material(EAGLE_MAT, build)


def p29_run_task(path, dest, opts):
    t = unreal.AssetImportTask(); t.filename = path; t.destination_path = dest
    t.automated = True; t.replace_existing = True; t.save = True; t.options = opts
    TOOLS.import_asset_tasks([t])
    return list(t.imported_object_paths)


def p29_fbx_options(mesh_too, skeleton=None):
    o = unreal.FbxImportUI()
    o.set_editor_property("import_mesh", mesh_too); o.set_editor_property("import_as_skeletal", True)
    o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH if mesh_too else unreal.FBXImportType.FBXIT_ANIMATION)
    if skeleton: o.set_editor_property("skeleton", skeleton)
    if mesh_too:
        o.skeletal_mesh_import_data.set_editor_property("update_skeleton_reference_pose", True)
        o.skeletal_mesh_import_data.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
    o.set_editor_property("import_animations", not mesh_too); o.set_editor_property("import_materials", False); o.set_editor_property("import_textures", False)
    return o


def p29_eagle_key(name):
    k = name.split("_")[-1]
    return k if k in EAGLE_KEYS else None


def peaks_eagle_import():
    """eagle29.py's eagle (969's way): the mesh over what is there, its takes into a scratch folder, checked against eagle29.json's
    lengths, then moved over the old clips with the scratch level open; (mesh, {key: clip}) or raises"""
    fbx = os.path.join(SA29, "eagle29", "SK_Peaks29_Eagle.fbx"); rj = os.path.join(SA29, "eagle29.json")
    if not os.path.exists(fbx) or not os.path.exists(rj):
        raise RuntimeError(f"{fbx} is not there: run blender -b -P pipeline/blender_numpy/eagle29.py -- claude_ue5/SourceArt/list29/eagle29 first")
    import json
    R = json.load(open(rj, encoding="utf-8"))
    p29_folder(EAGLE_DIR)
    p29_run_task(fbx, EAGLE_DIR, p29_fbx_options(True))
    def here():
        a = [unreal.load_asset(x.split(".")[0]) for x in eal.list_assets(EAGLE_DIR, recursive=False)]
        return next((x for x in a if isinstance(x, unreal.SkeletalMesh)), None), {p29_eagle_key(x.get_name()): x for x in a if isinstance(x, unreal.AnimSequence) and p29_eagle_key(x.get_name())}
    mesh, _old = here(); _old = None
    if not mesh: raise RuntimeError(f"no skeletal mesh came from {fbx}")
    tmp = f"{EAGLE_DIR}/_takes"
    if eal.does_directory_exist(tmp): eal.delete_directory(tmp)
    p29_run_task(fbx, tmp, p29_fbx_options(False, mesh.get_editor_property("skeleton")))
    new, off = {}, []
    for x_ in eal.list_assets(tmp, recursive=True):
        s = unreal.load_asset(x_.split(".")[0])
        k = p29_eagle_key(s.get_name()) if isinstance(s, unreal.AnimSequence) else None
        if k:
            L = float(R["clips"][k]["length_s"])
            if abs(s.get_play_length() - L) > 1.0 / 30.0 + 0.005: off.append(f"{k} {s.get_play_length():.3f} s for {L:.3f}")
            new[k] = (x_.split(".")[0], s.get_name())
        s = None
    bad = [k for k in EAGLE_KEYS if k not in new] + off
    if bad:
        eal.delete_directory(tmp)
        raise RuntimeError(f"the eagle's takes did not import as Blender built them ({bad})")
    mesh = None
    old = [x.split(".")[0] for x in eal.list_assets(EAGLE_DIR, recursive=False) if eal.find_asset_data(x.split(".")[0]).asset_class_path.asset_name == "AnimSequence"]
    if old:
        if not ues.get_editor_world().get_path_name().startswith(SCRATCH + "."):
            unreal.EditorLoadingAndSavingUtils.load_map(SCRATCH)
        gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        for x in old: eal.delete_asset(x)
    for k in EAGLE_KEYS: eal.rename_asset(new[k][0], f"{EAGLE_DIR}/{new[k][1]}")
    eal.delete_directory(tmp)
    mesh, seqs = here()
    mat, ins = peaks_eagle_material()
    ms = list(mesh.get_editor_property("materials"))
    for k in range(len(ms)): ms[k].set_editor_property("material_interface", mat)
    mesh.modify(); mesh.set_editor_property("materials", ms); eal.save_loaded_asset(mesh, only_if_is_dirty=False)
    REPORT.append(f"peaks: eagle29 imported: {mesh.get_name()} ({R['triangles']} triangles, {len(R['bones'])} bones, span {R['size_cm']['span_y']} cm), "
                  f"clips " + ", ".join(f"{k} {s.get_play_length():.2f} s" for k, s in sorted(seqs.items())) + f", {EAGLE_MAT.rsplit('/', 1)[1]} {ins} instructions")
    return mesh, seqs


def peaks_gust_import():
    """the gusts converted by rdc_sound_prep.py from peaks29_sounds.json (932 sounds' way): ({set key: (waves, spec)}) or {} when not
    converted"""
    import json
    aud = os.path.join(SA29, "audio_peaks29"); idx = os.path.join(aud, "index.json")
    if not os.path.exists(idx):
        REPORT.append("peaks: the gusts not converted (run rdc_sound_prep.py SourceArt/list29/peaks29_sounds.json SourceArt/list29/audio_peaks29 first): looked for by name")
        return {}
    J29 = json.load(open(os.path.join(SA29, "peaks29_sounds.json"), encoding="utf-8")); I = json.load(open(idx, encoding="utf-8"))
    dest = P29 + "/Audio"; p29_folder(dest)
    made = {}
    for key, spec in J29["sets"].items():
        waves = []
        for f in I.get(key, {}).get("files", []):
            t_ = unreal.AssetImportTask(); t_.set_editor_property("filename", os.path.join(aud, f)); t_.set_editor_property("destination_path", dest)
            t_.set_editor_property("destination_name", "SW_" + f[:-4]); t_.set_editor_property("replace_existing", True); t_.set_editor_property("automated", True)
            TOOLS.import_asset_tasks([t_])
            w = unreal.load_asset(f"{dest}/SW_{f[:-4]}")
            if w: w.set_editor_property("looping", False); eal.save_loaded_asset(w, False); waves.append(w)
        if waves: made[key] = (waves, spec)
        else: REPORT.append(f"peaks: the gusts' set {key}: no file imported from {aud}")
    return made


def peaks_assets(cls_pkg, cls_name):
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    flt = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath(cls_pkg, cls_name)], package_paths=["/Game"], recursive_paths=True)
    return sorted((str(a.asset_name), str(a.package_name)) for a in ar.get_assets(flt))


def peaks_load(path, what):
    a = eal.load_asset(path) if path and eal.does_asset_exist(path) else None
    if path and not a: REPORT.append(f"peaks: {what} {path} named but not found")
    return a


def peaks():
    # ---- made here first (the eagle's clips moved over the old ones with the scratch level open)
    puff_mat, puff_ins = peaks_puff_material()
    puff_quad = unreal.load_asset(PUFF_QUAD)
    REPORT.append(f"peaks: the plumes' puff {PUFF_MAT} ({puff_ins} instructions) on {PUFF_QUAD if puff_quad else 'NO QUAD'}")
    our_eagle, our_seqs = None, {}
    if not OPTS.get("eagle"):
        try: our_eagle, our_seqs = peaks_eagle_import()
        except Exception as e: REPORT.append(f"peaks: eagle29 NOT IMPORTED ({e}): a bird found by name or the stand-in instead")
    our_gusts = {} if OPTS.get("gust") else peaks_gust_import()
    g = generator()
    # ---- the crows over the crags
    ns = peaks_assets("/Script/Niagara", "NiagaraSystem")
    by = {}
    for n, p in ns: by.setdefault(n, p)
    crows = OPTS.get("crows") or next((by[n] for n in PEAKS_CROWS if n in by), None) \
        or next((p for n, p in ns if "crow" in n.lower() and "/RandomDungeon/" not in p), None)
    stand_crows = False
    if not crows:
        crows = next((by[n] for n in PEAKS_BIRDS if n in by), None); stand_crows = bool(crows)
    crows_a = peaks_load(crows, "the crows")
    REPORT.append("peaks: crows " + (f"{crows}" + (" (A STAND-IN: no crow flock in the project; NS_Crows_01 is in the vault's Mansion, CastleTown, MedievalCastle, Viking_Village packs)" if stand_crows else "") if crows_a else "NOT FOUND"))
    # ---- the snow blown off the ridges
    snow = OPTS.get("snow") or next((p for n, p in ns if PEAKS_SNOW.search(n)), None)
    snow_a = peaks_load(snow, "the snow")
    REPORT.append("peaks: blowing snow " + (snow if snow_a else "NOT FOUND (no Niagara system under /Game is named for snow blown; the vault's packs have snowfall only: Castle_kit NS_Snow, Wildlands NS_snow, Legendary_Forge NS_snow; left empty, no snow laid)"))
    # ---- the soaring bird
    eagle = OPTS.get("eagle") or (our_eagle.get_path_name().split(".")[0] if our_eagle else None)
    if not eagle:
        for cls in (("/Script/Engine", "SkeletalMesh"), ("/Script/Engine", "StaticMesh")):
            eagle = next((p for n, p in peaks_assets(*cls) if PEAKS_EAGLE.search(n) and "fern" not in n.lower()), None)
            if eagle: break
    stand_eagle = False
    if not eagle and eal.does_asset_exist(PEAKS_EAGLE_STANDIN): eagle = PEAKS_EAGLE_STANDIN; stand_eagle = True
    eagle_a = peaks_load(eagle, "the soaring bird")
    anim_a = None
    scale = 1.0
    flap_a = None
    if our_eagle and eagle_a and eagle_a.get_path_name() == our_eagle.get_path_name():
        # (ours: at its real size, facing +X, its glide and its wingbeats)
        anim_a = peaks_load(OPTS["eagle_anim"], "the bird's clip") if OPTS.get("eagle_anim") else our_seqs.get("Glide")
        flap_a = our_seqs.get("Flap")
        span = 0.0
    elif isinstance(eagle_a, unreal.SkeletalMesh):
        sk = eagle_a.get_editor_property("skeleton")
        an = OPTS.get("eagle_anim")
        if not an:
            for n, p in peaks_assets("/Script/Engine", "AnimSequence"):
                if not re.search(r"(?i)glide|soar|fly", n): continue
                s = eal.load_asset(p)
                if s and sk and s.get_editor_property("skeleton") == sk: an = p; break
        anim_a = peaks_load(an, "the bird's clip")
        box = eagle_a.get_bounds().box_extent if hasattr(eagle_a, "get_bounds") else None
        span = 2.0 * max(box.x, box.y) if box else 0.0
    elif isinstance(eagle_a, unreal.StaticMesh):
        bb = eagle_a.get_bounding_box()
        span = max(bb.max.x - bb.min.x, bb.max.y - bb.min.y)
    else:
        span = 0.0
    if span > 1.0: scale = round(PEAKS_SPAN_CM / span, 3)
    REPORT.append("peaks: soaring bird " + (f"{eagle} ({type(eagle_a).__name__}, span {span:.0f} cm, scale {scale})" + (" (A STAND-IN: no eagle, hawk or vulture mesh in the project; its yaw PeaksEagleYaw29 0 until it is seen)" if stand_eagle else "")
                                            + (f", clip {anim_a.get_name()}" if anim_a else (", no glide clip (held in its pose)" if isinstance(eagle_a, unreal.SkeletalMesh) else "")) if eagle_a else "NOT FOUND (no bird laid)"))
    # ---- the gusts heard
    gust = OPTS.get("gust")
    waves = []
    gspec = {}
    if gust: waves = [w for w in [peaks_load(gust, "the gust")] if w]
    elif our_gusts:
        key0 = str(g.get_editor_property("peaks_gust_set29"))
        waves, gspec = our_gusts.get(key0) or next(iter(our_gusts.values()))
    else:
        for n, p in peaks_assets("/Script/Engine", "SoundWave"):
            if not PEAKS_GUST.search(n) or "wind" not in (n + p).lower() and not re.search(r"(?i)gust|blizzard", n): continue
            w = eal.load_asset(p)
            if not w or w.get_editor_property("looping"): continue
            d = float(w.get_editor_property("duration"))
            if 0.5 <= d <= 15.0: waves.append(w)
            if len(waves) >= 4: break
    snd = g.get_editor_property("sounds")
    key = unreal.Name(str(g.get_editor_property("peaks_gust_set29")))
    if waves:
        s = unreal.RDSoundSet(); s.set_editor_property("sounds", waves)
        s.set_editor_property("volume", float(gspec.get("volume", 0.8))); s.set_editor_property("pitch", float(gspec.get("pitch", 1.0)))
        s.set_editor_property("pitch_variation", float(gspec.get("pitch_var", 0.08))); s.set_editor_property("inner_radius", float(gspec.get("inner", 600.0)))
        s.set_editor_property("falloff_distance", float(gspec.get("falloff", 6000.0))); s.set_editor_property("b2d", bool(gspec.get("flat", False)))
        snd[key] = s; g.set_editor_property("sounds", snd)
        REPORT.append(f"peaks: gusts {key}: " + ", ".join(f"{w.get_name()} {float(w.get_editor_property('duration')):.1f} s" for w in waves))
    else:
        REPORT.append(f"peaks: gusts NOT FOUND (no sound wave under /Game named for a gust or a howl of wind, not looping, 15 s or shorter: the wind loops (Weather.Wind, UltimateHorsePack's ambiance) would never stop as a one-shot); the set {key} left out")
    # ---- the generator's assets
    g.set_editor_property("peaks_crows_fx29", crows_a if isinstance(crows_a, unreal.NiagaraSystem) else None)
    g.set_editor_property("peaks_snow_fx29", snow_a if isinstance(snow_a, unreal.NiagaraSystem) else None)
    g.set_editor_property("peaks_eagle_mesh29", eagle_a if isinstance(eagle_a, (unreal.StaticMesh, unreal.SkeletalMesh)) else None)
    g.set_editor_property("peaks_eagle_anim29", anim_a)
    g.set_editor_property("peaks_eagle_flap29", flap_a)
    g.set_editor_property("peaks_eagle_scale29", float(scale))
    if flap_a or (our_eagle and eagle_a and eagle_a.get_path_name() == our_eagle.get_path_name()): g.set_editor_property("peaks_eagle_yaw29", 0.0)
    g.set_editor_property("peaks_snow_puff_material29", puff_mat)
    g.set_editor_property("peaks_snow_puff_mesh29", puff_quad)
    # ---- the herds' kinds (made by 926 fauna and 890: checked, not made here)
    fauna = {str(f.get_editor_property("name")): f for f in g.get_editor_property("wild_fauna")}
    for prop in ("peaks_goat_kind29", "peaks_wolf_kind29"):
        k = str(g.get_editor_property(prop)); f = fauna.get(k)
        REPORT.append(f"peaks: {prop} {k}: " + ("a wild animal with a mesh" if f and f.get_editor_property("mesh") else ("THERE WITHOUT A MESH" if f else "NOT AMONG WildFauna (926 fauna / 890 first)")))
    g.modify(); les.save_current_level()
    # (read back from the level as saved, loaded again)
    les.load_level(MAP)
    g = generator()
    props = (("peaks_crows_fx29", crows_a), ("peaks_snow_fx29", snow_a), ("peaks_eagle_mesh29", eagle_a), ("peaks_eagle_anim29", anim_a),
             ("peaks_eagle_flap29", flap_a), ("peaks_snow_puff_material29", puff_mat), ("peaks_snow_puff_mesh29", puff_quad))
    back = {p: g.get_editor_property(p) for p, _a in props}
    gone = [p for p, a in props if a and not back[p]]
    if gone: raise RuntimeError(f"978 peaks: not saved on the generator: {gone}")
    has_gust = str(key) in [str(k_) for k_ in g.get_editor_property("sounds").keys()]
    REPORT.append("peaks: the generator's: " + ", ".join(f"{p}={v.get_name() if v else 'none'}" for p, v in back.items()) + f", scale {g.get_editor_property('peaks_eagle_scale29')}, gust set {'there' if has_gust else 'none'}")
    del back, ns, by, waves, snd, fauna, props, puff_mat, puff_quad, our_eagle, our_seqs, our_gusts


for part in PARTS:
    if part == "water": water()
    elif part == "peaks": peaks()
    else: raise RuntimeError(f"978: unknown part {part!r}")

print("978 " + " | ".join(REPORT))
del les, ues, eas, eal
gc.collect()

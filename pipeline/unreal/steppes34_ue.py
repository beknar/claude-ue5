"""steppes34_ue: 987 steppes (the user's list of 2026-12-28, docs/improvements34_plan.md, PR 15, item 13): the dinosaur steppes made lush.
  987 steppes <folder> [import|numbers|all|<Name>+<Name>]
      numbers    only the json's numbers (how many a hectare, sizes, woods, shores, rules) onto the entries already there, whose materials (977 wind, blend) stay as they are; the effects' numbers and the light shafts' material
      import     only the pictures, materials and meshes, from any level: run it first from the empty rl_scratch (with brokenspire open 1 GB of the machine's 64 is left)
      <folder>   what blender_numpy/plants34.py and plants32_tex.py wrote: <folder>/kits/SM_P34_<Name>.fbx and <folder>/tex/P34_<id>_D/_N/_ORM.png
      imports what is not there yet (all: everything again; names: those meshes) under /Game/RandomDungeon/List34/Steppes, each slot in an instance of
      list 32's two plant materials (M_P32_Bark, M_P32_Leaf: 985 plants made them; both sway by the vertex colours), a slot of list 32's pictures in its
      own MI_P32_<id>; then the entries of SourceArt/list34/steppes34.json appended to brokenspire's dinosaur steppes (those of a run before taken away
      first), each marked Steppes34 1 (rd.Steppes34; 0: none laid) with its rule, its keeping to the woods, its shore; the rock, the fall, the foam, the
      mist and their numbers; the new materials among the swaying ones (WildWindMats28); saved and read back.
  987 steppes_off    the entries and the effects taken away again (the assets kept)
Run it on brokenspire, play stopped, after 985 plants / 985 biomes / 887 data / 977 jungle, which write the biomes' rows, and 977 layers. After it: 977 blend_off,wind,blend,
981 sway, 983 plants, 944 nanite_wild, 927 collide fix, 869. The plants' record (heights, trunks): SourceArt/list34/plants34.json."""
import gc, glob, importlib, json, os, sys
import unreal

HERE = os.path.dirname(os.path.abspath(__file__)); ART = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list34"))
DT = "/Game/RandomDungeon/List34/Steppes"; D32 = "/Game/RandomDungeon/List32/Plants"
eal = unreal.EditorAssetLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); MEL = unreal.MaterialEditingLibrary
SOLID = ("MossLog", "Outcrop")          # (their own triangles are their collision)


def data():
    J = json.load(open(os.path.join(ART, "steppes34.json"), encoding="utf-8")); R = json.load(open(os.path.join(ART, "plants34.json"), encoding="utf-8")); A = json.load(open(os.path.join(ART, "plants34_atlas.json"), encoding="utf-8")); return J, R, set(A)


def textures(tex, again):
    n = 0; C = unreal.TextureCompressionSettings
    for f in sorted(glob.glob(os.path.join(tex, "P34_*_*.png"))):
        nm = os.path.splitext(os.path.basename(f))[0]; k = nm.rsplit("_", 1)[1]
        if nm.startswith("P34_Far_") or k not in ("D", "N", "ORM"): continue
        p = f"{DT}/Tex/{nm}"
        if eal.does_asset_exist(p) and not again: continue
        tk = unreal.AssetImportTask(); tk.filename = f; tk.destination_path = DT + "/Tex"; tk.destination_name = nm; tk.replace_existing = True; tk.automated = True; tk.save = False
        AT.import_asset_tasks([tk]); t = unreal.load_asset(p); assert t, ("not imported", f)
        t.set_editor_property("srgb", k == "D"); t.set_editor_property("compression_settings", {"N": C.TC_NORMALMAP, "ORM": C.TC_MASKS, "D": C.TC_DEFAULT}[k])
        if k == "N": t.set_editor_property("flip_green_channel", True)          # (OpenGL's green)
        if k == "D": t.set_editor_property("do_scale_mips_for_alpha_coverage", True); t.set_editor_property("alpha_coverage_thresholds", unreal.Vector4(0, 0, 0, 0.33))
        eal.save_loaded_asset(t, False); n += 1
    return n


def instance(slot, leaf, masters):
    if slot.startswith("P32_"): mi = unreal.load_asset(f"{D32}/MI_{slot}"); assert mi, ("list 32's material (985 plants)", slot); return mi
    p = f"{DT}/MI_{slot}"; mi = unreal.load_asset(p) if eal.does_asset_exist(p) else AT.create_asset("MI_" + slot, DT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, masters[slot[4:] in leaf])
    for k in ("D", "N", "ORM"):
        t = unreal.load_asset(f"{DT}/Tex/{slot}_{k}"); assert t, ("no picture", slot, k); MEL.set_material_instance_texture_parameter_value(mi, k, t)
        got = MEL.get_material_instance_texture_parameter_value(mi, k); assert got == t, (slot, k, got)
    MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False); return mi


def meshes(P, folder, only, R, leaf):
    masters = {True: unreal.load_asset(f"{D32}/M_P32_Leaf"), False: unreal.load_asset(f"{D32}/M_P32_Bark")}; assert all(masters.values()), "list 32's plant materials: 985 plants first"
    import plants32_ue; importlib.reload(plants32_ue); MI = {}; n = 0; names = set(only.split("+")) if only and only != "all" else set()
    if not eal.does_directory_exist(DT + "/Tex"): eal.make_directory(DT + "/Tex")
    P(f"steppes: {textures(os.path.join(folder, 'tex'), only == 'all')} pictures")
    for nm, r in R.items():
        an = "SM_P34_" + nm; p = f"{DT}/{an}"; m = unreal.load_asset(p) if eal.does_asset_exist(p) else None
        if m is None or only == "all" or nm in names:
            f = os.path.join(folder, "kits", an + ".fbx"); assert os.path.exists(f), ("its FBX (blender_numpy/plants34.py)", f)
            o = unreal.FbxImportUI(); o.import_mesh = True; o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False; d = o.static_mesh_import_data
            d.combine_meshes = True; d.auto_generate_collision = False; d.generate_lightmap_u_vs = False; d.build_nanite = False; d.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE
            tk = unreal.AssetImportTask(); tk.filename = f; tk.destination_path = DT; tk.destination_name = an; tk.replace_existing = True; tk.automated = True; tk.save = False; tk.options = o
            AT.import_asset_tasks([tk]); m = unreal.load_asset(p); assert m, ("not imported", nm); n += 1
        for i, sm in enumerate(list(m.get_editor_property("static_materials"))):
            s = str(sm.get_editor_property("material_slot_name")).split(".")[0]; MI[s] = MI.get(s) or instance(s, leaf, masters)
            if m.get_material(i) != MI[s]: m.set_material(i, MI[s])
        bb = m.get_bounding_box(); assert abs(bb.max.z - r["height_cm"]) < 4.0, (nm, "its height", bb.max.z, "measured in Blender", r["height_cm"])
        if nm in SOLID: m.get_editor_property("body_setup").set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        elif r.get("trunk_radius_cm", 0) >= 12 and r["height_cm"] > 250: plants32_ue.capsule(m, r["trunk_radius_cm"] * 1.05, min(r["height_cm"] * 0.7, 900.0))
        eal.save_loaded_asset(m, True)
    P(f"steppes: {len(R)} plants, {n} imported, {len(MI)} materials: {sorted(MI)}"); return MI


def entry(e, mossed):
    """a line of the json as an entry of the biome's foliage"""
    m = unreal.load_asset(e["path"]); assert isinstance(m, unreal.StaticMesh), ("no mesh", e["path"]); assert m.get_material(0), ("a mesh without its material (drawn flat grey)", e["path"]); kind = e["kind"]; flags = e.get("flags", "")
    bb = m.get_bounding_box(); tall = max(1.0, bb.max.z - bb.min.z); sc = float(e["height_m"]) * 100.0 / tall if "height_m" in e else 1.0; hm = tall * sc / 100.0; lo, hi = e["scale"]; F = unreal.RDWildFoliage()
    s_ = int("".join(c for c in flags.split("s", 1)[1] if c.isdigit()) or 30) if "s" in flags else {"tree": 30.0, "rock": 55.0, "log": 24.0}.get(kind, 38.0)
    put = dict(mesh=m, kind=kind, density=float(e["per_ha"]), scale_min=sc * lo, scale_max=sc * hi, slope_max=float(s_), sink={"tree": 20.0, "rock": hm * 20.0, "log": 8.0}.get(kind, 3.0) / sc, cull_distance=float(e["cull_m"]) * 100.0,
               collision="c" in flags, align="a" in flags, near_only="n" in flags, clump=0.0, near_water=-1.0 if "W" in flags else 0.0, steppes34=1, wood34=float(e.get("wood", 0.0)), shore34=unreal.Vector2D(*[float(v) for v in e.get("shore", (0, 0))]),
               wade34=bool(e.get("wade", False)), group34=e["group"])
    if "W" in flags: put["sink"] = 0.0
    if e.get("moss"):
        mt = mossed.get(m.get_path_name())
        if mt: put["materials"] = mt
    for k, v in put.items(): F.set_editor_property(k, v)
    return F, bool(e.get("moss")) and "materials" not in put


def first(paths, cls):
    for p in paths:
        a = unreal.load_asset(p) if eal.does_asset_exist(p) else None
        if isinstance(a, cls): return a
    return None


def names_of(g, biome):
    b = next(x for x in g.get_editor_property("wild_biomes") if str(x.get_editor_property("name")).lower() == biome); return [(f.get_editor_property("mesh").get_name(), int(f.get_editor_property("steppes34"))) for f in b.get_editor_property("foliage")]


def write(g, J, entries):
    """the biome's row with these entries at its end (those of a run before taken away); (kept, taken away)"""
    bs = list(g.get_editor_property("wild_biomes")); i = next(k for k, b in enumerate(bs) if str(b.get_editor_property("name")).lower() == J["biome"]); b = bs[i]; old = list(b.get_editor_property("foliage")); keep = [f for f in old if int(f.get_editor_property("steppes34")) != 1]
    b.set_editor_property("foliage", keep + entries); bs[i] = b; g.set_editor_property("wild_biomes", bs); return len(keep), len(old) - len(keep)


def save():
    assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level(), "brokenspire not saved"


def shaft(P, g, J):
    """the woods' light shafts' own material: unlit, additive (it can only add light: the pack's own is a translucent white sheet), faded at both ends of the mesh, where it meets a thing and near the eye"""
    path = f"{DT}/M_ST34_Shaft"; s = J["shaft"]; t = unreal.load_asset(s["texture"]); assert t, s["texture"]; m = unreal.load_asset(path) if eal.does_asset_exist(path) else AT.create_asset("M_ST34_Shaft", DT, unreal.Material, unreal.MaterialFactoryNew()); assert m, path; MEL.delete_all_material_expressions(m)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE); m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property("two_sided", True); E = unreal; mk = lambda c, x, y: MEL.create_material_expression(m, c, x, y); con = MEL.connect_material_expressions
    tex = mk(E.MaterialExpressionTextureSample, -1100, 0); tex.set_editor_property("texture", t); fn = mk(E.MaterialExpressionMaterialFunctionCall, -1500, 300); f_ = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions02/UVs/BoundingBoxBased_0-1_UVW"); assert f_ and fn.set_material_function(f_)
    end = mk(E.MaterialExpressionCustom, -1100, 300); end.set_editor_property("code", "float z = P.z; return smoothstep(0.0, Ends, z) * smoothstep(0.0, Ends, 1.0 - z);"); end.set_editor_property("output_type", E.CustomMaterialOutputType.CMOT_FLOAT1); ip = []
    for n in ("P", "Ends"): q = E.CustomInput(); q.set_editor_property("input_name", n); ip.append(q)
    end.set_editor_property("inputs", ip); par = lambda n, v, y: (lambda p: (p.set_editor_property("parameter_name", n), p.set_editor_property("default_value", v), p)[2])(mk(E.MaterialExpressionScalarParameter, -1500, y))
    ends = par("Ends", float(s["ends"]), 500); power = par("Strength", float(s["strength"]), 600); assert con(fn, "", end, "P") and con(ends, "", end, "Ends"); near = mk(E.MaterialExpressionCustom, -1100, 500); near.set_editor_property("code", "return saturate((D - 150.0) / 900.0);"); near.set_editor_property("output_type", E.CustomMaterialOutputType.CMOT_FLOAT1)
    q = E.CustomInput(); q.set_editor_property("input_name", "D"); near.set_editor_property("inputs", [q]); pd = mk(E.MaterialExpressionPixelDepth, -1500, 700); assert con(pd, "", near, "D"); df = mk(E.MaterialExpressionDepthFade, -1100, 700); df.set_editor_property("fade_distance_default", float(s["soft_cm"])); col = mk(E.MaterialExpressionConstant3Vector, -1100, 900); col.set_editor_property("constant", E.LinearColor(*s["colour"]))
    last = tex; pin = "R"
    for i, x in enumerate((end, near, df, power, col)): u = mk(E.MaterialExpressionMultiply, -800 + 150 * i, 100 + 40 * i); assert con(last, pin, u, "A") and con(x, "", u, "B"), i; last = u; pin = ""
    assert MEL.connect_material_property(last, "", E.MaterialProperty.MP_EMISSIVE_COLOR); MEL.layout_material_expressions(m); MEL.recompile_material(m); eal.save_loaded_asset(m, False); g.set_editor_property("steppes_shaft34", m); P(f"steppes: the shafts' material {path}, strength {s['strength']}")


def rekey(biome, k, old, new):
    """977's records of the materials before it name an entry by its place and its mesh: the new mesh in the old one's line"""
    for n in ("wind28_before.json", "blend28_before.json"):
        p = os.path.join(ART, "..", "wilderness", n); s = open(p, encoding="utf-8", newline="").read(); a = f'"{biome}|{k}|{old}"'
        if a in s: open(p, "w", encoding="utf-8", newline="").write(s.replace(a, f'"{biome}|{k}|{new}"'))


def numbers(P, g, J):
    """the json's numbers onto the entries already on the row, in their order; what else a stage wrote on them (materials, blend) is left"""
    import wild_layers28; importlib.reload(wild_layers28); bs = list(g.get_editor_property("wild_biomes")); i = next(k for k, b in enumerate(bs) if str(b.get_editor_property("name")).lower() == J["biome"]); b = bs[i]; fol = list(b.get_editor_property("foliage")); at = [k for k, f in enumerate(fol) if int(f.get_editor_property("steppes34")) == 1]
    assert len(at) == len(J["entries"]), (len(at), "entries on the row,", len(J["entries"]), "in the json: run 987 steppes <folder>"); n = 0
    for k, e in zip(at, J["entries"]):
        f = fol[k]; new = entry(e, {})[0]; was = f.export_text(); mesh = new.get_editor_property("mesh")
        if f.get_editor_property("mesh") != mesh:          # (another mesh in the json: the like entry of that mesh already on the row, with what the later stages wrote on it)
            like = next((fol[j] for j in at if fol[j].get_editor_property("mesh") == mesh), None) or (new if e["path"].startswith(DT) and e["kind"] == "tree" else None); assert like, (k, e["path"], "a mesh not on the row yet: run 987 steppes <folder>")          # (a tree of our own carries no material of a later stage)
            old = f.get_editor_property("mesh").get_path_name().split(".")[0]; f = like.copy(); rekey(J["biome"], k, old, e["path"]); P(f"steppes numbers: entry {k}: {old.rsplit('/', 1)[1]} gives way to {e['path'].rsplit('/', 1)[1]}")
        for q in ("kind","density", "scale_min", "scale_max", "slope_max", "sink", "cull_distance", "collision", "align", "near_only", "near_water", "wood34", "shore34", "wade34", "group34"): f.set_editor_property(q, new.get_editor_property(q))
        n += f.export_text() != was; fol[k] = f
    b.set_editor_property("foliage", fol); nr = wild_layers28.apply_steppes34(b, J); g.modify(); bs[i] = b; g.set_editor_property("wild_biomes", bs); g.set_editor_property("steppes_fx34", [f"{k}={v}" for k, v in J["effects"].items()]); shaft(P, g, J); save(); P(f"steppes numbers: {n} of {len(at)} entries changed, {nr} rules put again"); gc.collect()


def run(P, generator, args):
    assert args and os.path.isdir(args[0]), "987 steppes <the folder with kits and tex> [import|all|Name+Name]"
    if HERE not in sys.path: sys.path.insert(0, HERE)
    J, R, leaf = data()
    if args[1:2] == ["import"]: meshes(P, args[0], "", R, leaf); gc.collect(); return
    g = generator("brokenspire")
    if args[1:2] == ["numbers"]: numbers(P, g, J); return
    MI = meshes(P, args[0], args[1] if len(args) > 1 else "", R, leaf); jungle = next((b for b in g.get_editor_property("wild_biomes") if str(b.get_editor_property("name")).lower() == "jungles"), None); mossed = {}
    for f in (jungle.get_editor_property("foliage") if jungle else []):
        mt = list(f.get_editor_property("materials"))
        if mt and any(x and "/Jungle28/" in x.get_path_name() for x in mt): mossed[f.get_editor_property("mesh").get_path_name()] = mt
    made = [entry(e, mossed) for e in J["entries"]]; bare = [e["path"].rsplit("/", 1)[1] for e, (_, b) in zip(J["entries"], made) if b]
    if bare: P(f"steppes: no mossed material of the jungle's for {bare} (977 jungle): their own")
    g.modify(); kept, gone = write(g, J, [f for f, _ in made])
    import wild_layers28; importlib.reload(wild_layers28); bs = list(g.get_editor_property("wild_biomes")); i = next(k for k, b in enumerate(bs) if str(b.get_editor_property("name")).lower() == J["biome"]); b = bs[i]; nr = wild_layers28.apply_steppes34(b, J); bs[i] = b; g.set_editor_property("wild_biomes", bs)
    rock = unreal.load_asset(J["rock"]); assert rock, J["rock"]; lip = R["Outcrop"]["lip_cm"]; g.set_editor_property("steppes_rock34", rock); g.set_editor_property("steppes_lip34", unreal.Vector(*[float(v) for v in lip]))
    for prop, key in (("steppes_fall34", "fall"), ("steppes_foam34", "foam"), ("steppes_mist34", "mist")): a = first(J[key], unreal.NiagaraSystem); g.set_editor_property(prop, a); P(f"steppes: {key} {a.get_name() if a else 'NONE of ' + str(J[key])}")
    g.set_editor_property("steppes_fx34", [f"{k}={v}" for k, v in J["effects"].items()]); sw = list(g.get_editor_property("wild_wind_mats28")); k0 = len(sw)
    for slot, mi in MI.items():
        if mi not in sw: sw.append(mi)
    g.set_editor_property("wild_wind_mats28", sw); shaft(P, g, J); save()
    got = names_of(g, J["biome"]); n1 = sum(s == 1 for _, s in got); assert n1 == len(J["entries"]) and len(got) == kept + n1, ("read back", len(got), n1); lay = sum(1 for b in g.get_editor_property("wild_biomes") for f in b.get_editor_property("foliage") if int(f.get_editor_property("steppes34")) == 1 and wild_layers28.layer_any(f.get_editor_property("layer28")))
    assert lay == nr, ("rules read back", lay, nr)
    P(f"steppes: {kept} entries of the biome kept, {gone} of a run before taken away, {n1} appended ({len({m for m, _ in got})} meshes in all), {nr} rules, lip {lip}, {len(sw) - k0} more swaying materials"); gc.collect()


def off(P, generator, args):
    J = data()[0]; g = generator("brokenspire"); g.modify(); kept, gone = write(g, J, [])
    for p in ("steppes_shaft34", "steppes_rock34", "steppes_fall34", "steppes_foam34", "steppes_mist34"): g.set_editor_property(p, None)
    g.set_editor_property("steppes_fx34", []); save(); assert all(s == 0 for _, s in names_of(g, J["biome"])); P(f"steppes_off: {gone} entries taken away, {kept} left"); gc.collect()

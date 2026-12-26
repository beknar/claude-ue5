"""plants32_ue: 985 plants (the user's list of 2026-12-25, docs/improvements32_plan.md, PR 3): the dinosaur steppes' Mesozoic plants. The FBX and the
pictures of blender_numpy/plants32.py and plants32_tex.py (SourceArt/list32/kits/plants and tex/plants, ignored; their record plants32.json) imported
under /Game/RandomDungeon/List32/Plants in two materials of their own:
  M_P32_Bark   colour, normal, occlusion, roughness
  M_P32_Leaf   the same cut by its mask, both sides, lit through (two-sided foliage, the ORM's alpha its translucency)
Both sway by the mesh's own vertex colours (R how far a point moves, G its branch's phase) on MPC_RD_Wind's Strength x Sway28 along Dir28, as far as
4.5 % of the point's height over its plant's foot: a root never moves. Trunks have a capsule of their measured radius, the log and the stump their own
triangles. Then the two rows of biomes.json, the steppes' foliage among them, written to brokenspire (985 biomes=foliage: run 977 wind,blend after it, their marks go), layers28.json's rules (977 layers),
and their materials put among the swaying ones (WildWindMats28). After it: 944 nanite_wild, 927 collide fix, 869.
  985 plants            what is not there yet
  985 plants=all        every mesh and picture imported again; plants=<name>+<name> those meshes"""
import gc, glob, json, os
import unreal

HERE = os.path.dirname(os.path.abspath(__file__)); ART = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list32"))
KIT = os.path.join(ART, "kits", "plants"); TEX = os.path.join(ART, "tex", "plants"); DT = "/Game/RandomDungeon/List32/Plants"; MPC = "/Game/RandomDungeon/Wild/MPC_RD_Wind"
eal = unreal.EditorAssetLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); MEL = unreal.MaterialEditingLibrary; MP = unreal.MaterialProperty
LEAF = ("cycad", "fern", "araucaria", "ginkgo", "horsetail", "seedfern", "clubmoss", "conifer", "bennettite")          # (the masked atlases, by their slot's name)
SWAY = 0.045


def textures(again):
    n = 0
    for f in sorted(glob.glob(os.path.join(TEX, "P32_*_*.png"))):
        nm = os.path.splitext(os.path.basename(f))[0]; k = nm.rsplit("_", 1)[1]
        if nm.startswith("P32_Far_") or k not in ("D", "N", "ORM"): continue
        p = f"{DT}/Tex/{nm}"
        if eal.does_asset_exist(p) and not again: continue
        tk = unreal.AssetImportTask(); tk.filename = f; tk.destination_path = DT + "/Tex"; tk.destination_name = nm; tk.replace_existing = True; tk.automated = True; tk.save = False
        AT.import_asset_tasks([tk]); t = unreal.load_asset(p); assert t, ("not imported", f); C = unreal.TextureCompressionSettings
        t.set_editor_property("srgb", k == "D"); t.set_editor_property("compression_settings", {"N": C.TC_NORMALMAP, "ORM": C.TC_MASKS, "D": C.TC_DEFAULT}[k])
        if k == "N": t.set_editor_property("flip_green_channel", True)          # (OpenGL's green)
        if k == "D": t.set_editor_property("do_scale_mips_for_alpha_coverage", True); t.set_editor_property("alpha_coverage_thresholds", unreal.Vector4(0, 0, 0, 0.33))
        eal.save_loaded_asset(t, False); n += 1
    return n


def master(leaf):
    name = "M_P32_Leaf" if leaf else "M_P32_Bark"; p = f"{DT}/{name}"
    if eal.does_asset_exist(p): return unreal.load_asset(p)
    m = AT.create_asset(name, DT, unreal.Material, unreal.MaterialFactoryNew()); U = unreal; ST = U.MaterialSamplerType; mpc = unreal.load_asset(MPC); assert mpc, "no MPC_RD_Wind (890 wind)"
    def e(c, x, y, **k):
        n = MEL.create_material_expression(m, c, x, y)
        for a, b in k.items(): n.set_editor_property(a, b)
        return n
    def link(a, o, b, i): assert MEL.connect_material_expressions(a, o, b, i), (name, i)
    if leaf:
        m.set_editor_property("blend_mode", U.BlendMode.BLEND_MASKED); m.set_editor_property("two_sided", True); m.set_editor_property("opacity_mask_clip_value", 0.33)
        m.set_editor_property("shading_model", U.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    S = {}; a = "cycad" if leaf else "cycad_armour"
    for i, (k, st) in enumerate((("D", ST.SAMPLERTYPE_COLOR), ("N", ST.SAMPLERTYPE_NORMAL), ("ORM", ST.SAMPLERTYPE_MASKS))):
        S[k] = e(U.MaterialExpressionTextureSampleParameter2D, -900, i * 280, parameter_name=k, texture=unreal.load_asset(f"{DT}/Tex/P32_{a}_{k}"), sampler_type=st)
    vc = e(U.MaterialExpressionVertexColor, -900, 900); tint = e(U.MaterialExpressionVectorParameter, -900, -260, parameter_name="Tint", default_value=U.LinearColor(1, 1, 1, 1))
    c = e(U.MaterialExpressionMultiply, -560, -60); link(S["D"], "RGB", c, "A"); link(tint, "", c, "B"); MEL.connect_material_property(c, "", MP.MP_BASE_COLOR)
    MEL.connect_material_property(S["N"], "RGB", MP.MP_NORMAL)
    ao = e(U.MaterialExpressionMultiply, -560, 420); link(S["ORM"], "R", ao, "A"); link(vc, "B", ao, "B"); MEL.connect_material_property(ao, "", MP.MP_AMBIENT_OCCLUSION)
    rm = e(U.MaterialExpressionScalarParameter, -720, 620, parameter_name="RoughMin", default_value=0.55 if leaf else 0.5); mx = e(U.MaterialExpressionMax, -560, 560); link(S["ORM"], "G", mx, "A"); link(rm, "", mx, "B")
    MEL.connect_material_property(mx, "", MP.MP_ROUGHNESS)
    sp = e(U.MaterialExpressionScalarParameter, -560, 700, parameter_name="Specular", default_value=0.22 if leaf else 0.35); MEL.connect_material_property(sp, "", MP.MP_SPECULAR)
    if leaf:
        MEL.connect_material_property(S["D"], "A", MP.MP_OPACITY_MASK)
        th = e(U.MaterialExpressionScalarParameter, -560, 160, parameter_name="Through", default_value=0.55); t1 = e(U.MaterialExpressionMultiply, -400, 120); link(S["ORM"], "A", t1, "A"); link(th, "", t1, "B")
        t2 = e(U.MaterialExpressionMultiply, -260, 40); link(c, "", t2, "A"); link(t1, "", t2, "B"); MEL.connect_material_property(t2, "", MP.MP_SUBSURFACE_COLOR)
    # ---- the sway: the point's height over its plant's foot, the vertex colours, the wind
    lp = e(U.MaterialExpressionLocalPosition, -1300, 1200); wp = e(U.MaterialExpressionObjectPositionWS, -1300, 1340); tm = e(U.MaterialExpressionTime, -1300, 1460)
    Q = [("P", lp, ""), ("O", wp, ""), ("T", tm, ""), ("Sway", vc, "R"), ("Ph", vc, "G")]
    for nm in ("Strength", "Sway28"): Q.append((nm, e(U.MaterialExpressionCollectionParameter, -1300, 1580 + 110 * len(Q), collection=mpc, parameter_name=nm), ""))
    Q.append(("Dir", e(U.MaterialExpressionCollectionParameter, -1300, 2300, collection=mpc, parameter_name="Dir28"), "")); Q.append(("K", e(U.MaterialExpressionScalarParameter, -1300, 2420, parameter_name="SwayShare", default_value=SWAY), ""))
    cu = e(U.MaterialExpressionCustom, -700, 1300, output_type=U.CustomMaterialOutputType.CMOT_FLOAT3, description="Sway32", code=(
        "float h = max(P.z, 0.0), s = Sway * Sway; float pl = dot(O.xy, float2(0.0137, 0.0091)); float w = saturate(Strength) * Sway28;\n"
        "float slow = 0.55 + 0.45 * sin(T * 0.9 + pl); float osc = sin(T * (1.7 + Ph) + pl * 3.1 + Ph * 6.283);\n"
        "float fl = sin(T * 7.3 + Ph * 31.0 + P.x * 0.05) * 0.12; float2 d = Dir.xy; float2 across = float2(-d.y, d.x);\n"
        "float a = h * K * s * w; return float3(d * a * (slow + 0.4 * osc) + across * a * (0.35 * osc + fl), a * (fl - 0.2 * slow));"))
    ins = []
    for nm, _, _ in Q: ci = U.CustomInput(); ci.set_editor_property("input_name", nm); ins.append(ci)
    cu.set_editor_property("inputs", ins)
    for nm, n, o in Q: link(n, o, cu, nm)
    MEL.connect_material_property(cu, "", MP.MP_WORLD_POSITION_OFFSET)
    m.set_editor_property("max_world_position_offset_displacement", 130.0)
    for us in ("NANITE", "INSTANCED_STATIC_MESHES"): MEL.set_material_usage(m, getattr(U.MaterialUsage, "MATUSAGE_" + us))
    MEL.recompile_material(m); eal.save_loaded_asset(m, False); return m


def instance(slot, B, L):
    """MI_<slot>, its three pictures by its name"""
    p = f"{DT}/MI_{slot}"; mi = unreal.load_asset(p) if eal.does_asset_exist(p) else AT.create_asset("MI_" + slot, DT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, L if slot[4:] in LEAF else B)
    for k in ("D", "N", "ORM"):
        t = unreal.load_asset(f"{DT}/Tex/{slot}_{k}"); assert t, ("no picture", slot, k); MEL.set_material_instance_texture_parameter_value(mi, k, t)
    MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False); return mi


def capsule(m, r, h):
    bs = m.get_editor_property("body_setup"); ag = bs.get_editor_property("agg_geom"); s = unreal.KSphylElem()
    s.set_editor_property("center", unreal.Vector(0, 0, h / 2 - 10)); s.set_editor_property("radius", r); s.set_editor_property("length", max(h - 2 * r, 1.0))
    ag.set_editor_property("sphyl_elems", [s]); ag.set_editor_property("box_elems", []); ag.set_editor_property("convex_elems", []); bs.set_editor_property("agg_geom", ag)
    bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_DEFAULT)


def run(P, level, biomes, only=""):
    J = json.load(open(os.path.join(ART, "plants32.json"), encoding="utf-8")); assert unreal.load_asset(MPC)
    P(f"{textures(only == 'all')} pictures"); B, L = master(False), master(True); MI = {}; n = 0
    for nm, r in J.items():
        an = "SM_P32_" + nm; p = f"{DT}/{an}"; m = unreal.load_asset(p) if eal.does_asset_exist(p) else None
        if m is None or only == "all" or nm in only.split("+"):
            fs = [f for f in glob.glob(os.path.join(KIT, "*.fbx")) if os.path.splitext(os.path.basename(f))[0].replace("SM_", "").replace("P32_", "") == nm]; assert len(fs) == 1, ("its FBX (blender_numpy/plants32.py)", nm, fs)
            o = unreal.FbxImportUI(); o.import_mesh = True; o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False; d = o.static_mesh_import_data
            d.combine_meshes = True; d.auto_generate_collision = False; d.generate_lightmap_u_vs = False; d.build_nanite = False; d.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE
            tk = unreal.AssetImportTask(); tk.filename = fs[0]; tk.destination_path = DT; tk.destination_name = an; tk.replace_existing = True; tk.automated = True; tk.save = False; tk.options = o
            AT.import_asset_tasks([tk]); m = unreal.load_asset(p); assert m, ("not imported", nm); n += 1
        for i, sm in enumerate(list(m.get_editor_property("static_materials"))):
            s = str(sm.get_editor_property("material_slot_name")).split(".")[0]; mi = MI.setdefault(s, None) or instance(s, B, L); MI[s] = mi
            if m.get_material(i) != mi: m.set_material(i, mi)
        bb = m.get_bounding_box(); assert abs((bb.max.z) - r["height_cm"]) < 4.0, (nm, "its height", bb.max.z, "measured in Blender", r["height_cm"])
        if r.get("trunk_radius_cm", 0) >= 12 and r["height_cm"] > 250: capsule(m, r["trunk_radius_cm"] * 1.05, min(r["height_cm"] * 0.7, 900.0))
        elif nm in ("AraucariaLog", "PetrifiedStump"): m.get_editor_property("body_setup").set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        eal.save_loaded_asset(m, True)
    P(f"{len(J)} plants, {n} imported, {len(MI)} materials"); biomes("foliage")
    import importlib, sys as _s
    _s.path.insert(0, HERE); import wild_layers28; importlib.reload(wild_layers28)
    les, g = level("brokenspire"); d = wild_layers28.load(); rep = []; wild_layers28.apply(g, d["rules"], rep, strict=True, gated=d.get("gated28"), optional=d.get("_optional", [])); P(*rep[:3])
    sw = list(g.get_editor_property("wild_wind_mats28")); k0 = len(sw)
    for mi in MI.values():
        if mi not in sw: sw.append(mi)
    g.set_editor_property("wild_wind_mats28", sw); P(f"{len(sw) - k0} more swaying materials"); g.modify(); assert les.save_current_level()
    b = next(x for x in g.get_editor_property("wild_biomes") if str(x.get_editor_property("name")) == "dinosaur steppes"); ms = [f.get_editor_property("mesh").get_name() for f in b.get_editor_property("foliage")]
    assert sum(x.startswith("SM_P32_") for x in ms) == len(J), ("the steppes' row", ms); gc.collect()
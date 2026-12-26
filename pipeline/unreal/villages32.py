"""villages32: 985 villages (the user's list of 2026-12-25, docs/improvements32_plan.md, PRs 13 to 16): the forge, holy and arcane villages of the
wilds. The kits of blender_numpy/village32.py (their FBX in SourceArt/list32/kits/villages, ignored, their record villages32.json: Unreal's axes, cm,
the front +X) imported as /Game/RandomDungeon/List32/Villages/SM_V32_<Kind>_<Name> in list 31's materials (984 textures), and written onto
brokenspire's generator: VillagePieces32, the houses' rows of WildHouses (their rooms, doors, own floors), the gates VillageGates32 with their pieces,
the people's words. Run it again after 916, which writes WildHouses anew, then 951 windows and 869."""
import gc, json, os
import unreal

HERE = os.path.dirname(os.path.abspath(__file__)); ART = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list32"))
KIT = os.path.join(ART, "kits", "villages"); DT = "/Game/RandomDungeon/List32/Villages"; MAT31 = "/Game/RandomDungeon/List31/Mat"
eal = unreal.EditorAssetLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); MEL = unreal.MaterialEditingLibrary
# (never collided with: what moves, and the door leaves have their own as they are)
MOVERS = ("Orrery", "Capstone", "FloatStone", "SpireRing", "MinorRing", "Hammer", "Gear", "Flywheel", "SunRing")


def V(a): return unreal.Vector(*[float(x) for x in a])


def water():
    """the troughs', fountains' and wells' still water: opaque, dark, smooth, its ripple two panned samples of the engine's water normal"""
    p = DT + "/M_T32_Water"
    if eal.does_asset_exist(p): return unreal.load_asset(p)
    m = AT.create_asset("M_T32_Water", DT, unreal.Material, unreal.MaterialFactoryNew()); U = unreal; MP = U.MaterialProperty
    def e(c, x, y, **k):
        n = MEL.create_material_expression(m, c, x, y)
        for a, b in k.items(): n.set_editor_property(a, b)
        return n
    MEL.connect_material_property(e(U.MaterialExpressionConstant3Vector, -300, 0, constant=U.LinearColor(0.012, 0.04, 0.045, 1)), "", MP.MP_BASE_COLOR)
    MEL.connect_material_property(e(U.MaterialExpressionConstant, -300, 120, r=0.12), "", MP.MP_ROUGHNESS)
    t = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions02/ExampleContent/Textures/water_n")
    if t:
        wp = e(U.MaterialExpressionWorldPosition, -1300, 300); xy = e(U.MaterialExpressionComponentMask, -1150, 300, r=True, g=True, b=False); MEL.connect_material_expressions(wp, "", xy, "")
        d = e(U.MaterialExpressionDivide, -1000, 300, const_b=220.0); MEL.connect_material_expressions(xy, "", d, "A"); s = []
        for i, (vx, vy) in enumerate(((0.012, 0.007), (-0.009, 0.013))):
            pn = e(U.MaterialExpressionPanner, -850, 300 + i * 200, speed_x=vx, speed_y=vy); MEL.connect_material_expressions(d, "", pn, "Coordinate")
            x = e(U.MaterialExpressionTextureSample, -650, 300 + i * 200, texture=t, sampler_type=U.MaterialSamplerType.SAMPLERTYPE_NORMAL); MEL.connect_material_expressions(pn, "", x, "UVs"); s.append(x)
        a = e(U.MaterialExpressionLinearInterpolate, -400, 350, const_alpha=0.5); MEL.connect_material_expressions(s[0], "RGB", a, "A"); MEL.connect_material_expressions(s[1], "RGB", a, "B"); MEL.connect_material_property(a, "", MP.MP_NORMAL)
    MEL.set_material_usage(m, U.MaterialUsage.MATUSAGE_NANITE); MEL.set_material_usage(m, U.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    MEL.recompile_material(m); eal.save_loaded_asset(m, False); return m


def imported(names, only):
    """the kit's meshes: each its own collision by its triangles; imported again when named in only, or not there"""
    wa = water(); out = {}; n = 0; EMI = {}; LIT = {}
    for nm in names:
        p = f"{DT}/{nm}"; m = unreal.load_asset(p) if eal.does_asset_exist(p) else None
        if m is None or only and (only == "all" or any(k in nm for k in only.split("+"))):
            f = os.path.join(KIT, nm + ".fbx"); assert os.path.exists(f), ("no FBX: run blender_numpy/village32.py first", f)
            o = unreal.FbxImportUI(); o.import_mesh = True; o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False; d = o.static_mesh_import_data
            d.combine_meshes = True; d.auto_generate_collision = False; d.generate_lightmap_u_vs = False; d.build_nanite = True
            tk = unreal.AssetImportTask(); tk.filename = f; tk.destination_path = DT; tk.destination_name = nm; tk.replace_existing = True; tk.automated = True; tk.save = False; tk.options = o
            AT.import_asset_tasks([tk]); m = unreal.load_asset(p); assert m, ("not imported", nm); n += 1
        for i, sm in enumerate(list(m.get_editor_property("static_materials"))):
            s = str(sm.get_editor_property("material_slot_name")).split(".")[0]
            mi = wa if s == "T32_water" else EMI.setdefault((s, "_Forge_" in nm), unreal.load_asset(f"{MAT31}/MI_{s}")); assert mi, (nm, "no material for the slot", s)
            if "_Forge_" in nm: mi = LIT.setdefault(s, None) or LIT.update({s: lighter(s, mi)}) or LIT[s]
            if m.get_material(i) != mi: m.set_material(i, mi)
        b = m.get_editor_property("body_setup"); b.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        eal.save_loaded_asset(m, True); out[nm] = m
    return out, n


def move(kind, name, q, M):
    """a moving part's record from the kit's words: Hammer up and down by its stroke, what circles goes round, the rest turns about its axis"""
    o = unreal.RDVillageMove32(); nm = q["piece"] if q["piece"].startswith("SM_") else f"SM_V32_{kind}_{q['piece']}"; o.mesh = M[nm]; at = list(q["at"]); w = q["moves"]
    o.scale = float(q.get("scale", 1.0)); o.axis = V((0, 1, 0) if "about Y" in w else (0, 0, 1)); o.tilt = unreal.Rotator(roll=0.0, pitch=float(q.get("tilt", 0)), yaw=0.0)
    if "stroke" in q: at[2] -= q["stroke"]; o.bob = 2.0 * float(q["stroke"]); o.bob_secs = 2.6; o.hammer = True          # (at the foot of its stroke; RDList32e.cpp lifts it)
    elif "circles" in w: o.orbit = float(q["rpm"]); o.bob = 15.0; o.bob_secs = 6.0 + int(q["at"][2]) % 5
    else:
        o.spin = float(q["rpm"])
        if "floats" in w: o.bob = 12.0; o.bob_secs = 7.0
    o.at = V(at); return o


def doors(kind, ds, M):
    out = []
    for q in ds or []:
        h = unreal.RDWildHouseDoor(); h.set_editor_property("leaf", M[q["piece"] if q["piece"].startswith("SM_") else f"SM_V32_{kind}_{q['piece']}"]); h.set_editor_property("pivot", V(q["hinge"])); h.set_editor_property("width", float(q["width"])); out.append(h)
    return out


# what is lit from dusk to dawn (the rest: a house's room until its household's bed; a hearth, a crystal and a landmark's inside always)
LAMPS = ("lamp", "top", "outside", "door", "lantern", "belfry", "ring", "tower", "dome")
# Ashenreach's soot under a green land's sun read as black shapes (888 village32's pictures): the village's own instances, lighter
LIGHTER = {"T31_brick_soot": 2.6, "T31_roof_iron": 2.4, "T31_iron_rivet": 2.0, "T31_cobble_soot": 2.0, "T31_copper_rivet": 1.6}


def lighter(s, mi):
    k = LIGHTER.get(s)
    if not k: return mi
    p = f"{DT}/MI_V32_{s}"; c = unreal.load_asset(p) if eal.does_asset_exist(p) else AT.create_asset(f"MI_V32_{s}", DT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if c.get_editor_property("parent") != mi: MEL.set_material_instance_parent(c, mi)
    t = MEL.get_material_instance_vector_parameter_value(mi, "Tint"); MEL.set_material_instance_vector_parameter_value(c, "Tint", unreal.LinearColor(t.r * k, t.g * k, t.b * k, 1.0)); MEL.update_material_instance(c); eal.save_loaded_asset(c, False); return c


def run(P, level, only=""):
    J = {k: v for k, v in json.load(open(os.path.join(ART, "villages32.json"), encoding="utf-8")).items() if k.startswith("SM_V32_")}
    W = json.load(open(os.path.join(ART, "villages32_words.json"), encoding="utf-8")); M, n = imported(list(J), only); P(f"{len(M)} meshes, {n} imported")
    les, g = level("brokenspire"); pcs = []; hs = []; gates = []; tb = g.get_editor_property("pieces")
    for k in [k for k in tb.keys() if str(k).startswith("Village32.")]: tb.pop(k)
    leafs = {q for r in J.values() for q in (r.get("leaves") or {})}
    for nm, r in J.items():
        kind, name = nm.split("_")[2:4]
        if "leaf" in r or name in leafs or name.startswith(MOVERS): continue
        if name == "Gate":
            d = unreal.RDGateDesign18(); d.id = unreal.Name(kind); fr = [nm]; lv = sorted(r["leaves"]); d.lintel = False
            for q in fr + [f"SM_V32_{kind}_{x}" for x in lv]:
                p = unreal.RDPiece(); p.mesh = M[q]; p.size = V(J[q]["size"]); p.collision = q == nm; tb[unreal.Name("Village32." + q[7:])] = p
            d.frame = [unreal.Name("Village32." + nm[7:])]; d.frame_xf = [unreal.Transform()]
            d.leaf = [unreal.Name(f"Village32.{kind}_{x}") for x in lv]; d.leaf_xf = [unreal.Transform(location=V(r["leaves"][x])) for x in lv]; gates.append(d); continue
        o = unreal.RDVillagePiece32(); o.id = unreal.Name(f"{kind}.{name}"); o.mesh = M[nm]; o.floor_z = float(r.get("floor_z") or 0.0)
        o.moves = [move(kind, name, q, M) for q in r.get("moving", [])]; o.smoke = [V(a) for a in r.get("smoke", [])]; L = []
        for q in r.get("lights", []):
            l = unreal.RDVillageLight32(); l.at = V(q["at"]); l.candelas = float(q["candelas"]); l.color = unreal.LinearColor(*[float(x) for x in q["color"]], 1.0); l.radius = float(q["radius"])
            w = q.get("what"); l.lamp = w in LAMPS; l.night = "House" in name and not l.lamp; L.append(l)
        o.lights = L; rm = (r.get("rooms") or [None])[0]
        if rm: o.set_editor_property("min", unreal.Vector2D(*rm["min"])); o.set_editor_property("max", unreal.Vector2D(*rm["max"]))
        if name.startswith("House"):
            # (a house's doors are FitWildHouse's: its row in WildHouses; 18 cm in from the walls as 916's)
            h = unreal.RDWildHouse(); h.set_editor_property("mesh", M[nm]); h.set_editor_property("floor_z", o.floor_z); h.set_editor_property("doors", doors(kind, r.get("doors"), M))
            h.set_editor_property("min", unreal.Vector2D(rm["min"][0] + 18, rm["min"][1] + 18)); h.set_editor_property("max", unreal.Vector2D(rm["max"][0] - 18, rm["max"][1] - 18)); hs.append(h)
        else: o.doors = doors(kind, r.get("doors"), M)
        pcs.append(o)
    g.set_editor_property("pieces", tb); g.set_editor_property("village_pieces32", pcs); g.set_editor_property("village_gates32", gates)
    old = [h for h in g.get_editor_property("wild_houses") if not (h.get_editor_property("mesh") and h.get_editor_property("mesh").get_path_name().startswith(DT))]
    g.set_editor_property("wild_houses", old + hs)
    g.set_editor_property("village_lines32", [f"{k}:{w}|{l}" for k in ("Forge", "Holy", "Arcane") for w in ("keeper", "hand") for l in W[k][w]])
    g.modify(); assert les.save_current_level()
    P(f"{len(pcs)} pieces, {len(hs)} houses beside {len(old)}, {len(gates)} gates, {sum(len(p.moves) for p in pcs)} moving parts, {sum(len(p.lights) for p in pcs)} lights"); M = None; gc.collect()
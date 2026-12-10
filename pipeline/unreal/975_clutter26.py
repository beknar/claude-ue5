"""The list of 2026-12-09 (docs/improvements26.txt, its plan docs/improvements26_plan.md), PR 5: the clutter's foundations on brokenspire.

    python pipeline/blender_numpy/ue_exec.py pipeline/unreal/975_clutter26.py <parts>[,<parts>...] [rebuild]

The rule table is claude_ue5/SourceArt/list26/clutter26.json and every other SourceArt/list26/clutter26*.json merged after it in sorted
order (PR 6's clutter26_docks.json, PRs 7 and 8's: data(); a later file's piece, kind, decal, effect or recipe of the same name replaces
the earlier's, new ones are appended) (RD/RDClutter26.h's FRDClutterKind26, FRDClutterDecal26, FRDClutterFx26 and the
piles' recipes). Parts, in their order (`all` runs kit,pcg,decals,ground,fx,piles,level):
  kit     the pieces Town.Clutter26.<name> from the packs' meshes (front +X, floor z 0, the height asked, as list 24's clutter); the material
          function MF_Clutter26 (PerInstanceCustomData 0 the tint's blend warm to cool, 1 its brightness, 2 the wear, 3 the wetness: the base
          colour and roughness through it) and MF_Sway26 (MPC_RD_Wind's Strength through the engine's SimpleGrassWind, weighted by the height
          over the object's origin: the ropes', nets' and cloth's movement is a material, not Niagara); copies of each base material the pieces
          use, made once under /Game/RandomDungeon/Clutter26/Mats with MF_Clutter26 put between its base colour and roughness and their
          inputs (MF_Sway26 on the world position offset of the copies of 'sway' pieces), the instances copied onto them; the record
          SourceArt/list26/kit26.json (each piece's mesh and the materials' copies, read by `level`)
  pcg     a PCG graph a kind under /Game/RandomDungeon/Clutter26/PCG through PCG's editor Python: RD Clutter Zone Points 26 -> Attribute Noise
          ($Density x 0..1) -> Density Filter (the kind's threshold) -> Self Pruning (the points' bounds: the kind's pruning distance) ->
          Transform Points (the turn's jitter, the scale's range) -> RD Clutter Spawn 26 -> the output. Named by a hash of what they hold: a
          changed kind makes a new graph, the old kept (the level may use it); a node the API will not build is said so (REPORT)
  decals  a deferred decal material a decal kind, M_D26_<name> (Substrate's BLEND_TRANSLUCENT_GREY_TRANSMITTANCE, colour, normal and
          roughness), its textures from the packs or 'gen:<name>' imported from SourceArt/list26/tex26/<name>.png
          (pipeline/blender_numpy/clutter26_tex.py paints them on the LAN's InvokeAI; their absence is said and the decal left out)
  ground  M_IV_Ground26, a copy of the town ground's M_IV_Ground (made once; the original never touched): its vertex colour's B (the town
          ground's unused channel; M_IV_Ground's tilled soil) darkens its colour toward mud and lowers its roughness (wetness)
  fx      the generator's Effects ChimneySmoke26, Dust26, Flies26 and Gulls26 from the packs' systems
  piles   the 24 pile designs of 'pile_recipes' (3 to 12 pieces: crates, barrels, sacks, baskets, logs, nets) as drops for Chaos:
          SourceArt/list26/piles26_spec.json; 884 piles26 settles them in play (ARDPileSettle26) into SourceArt/list26/piles26.json
  level   the rule table into brokenspire's generator: ClutterKinds26 (with their graphs), ClutterPiles26 (from piles26.json when it is
          there), ClutterDecals26, ClutterFx26, ClutterMats26 (kit26.json), TownGroundMat26; run after the others, and again after 884 piles26
'rebuild' makes the pieces' entries and the decals' materials again (the material copies, MF_ functions and graphs are made once).
No 869 is needed before a test in the editor; a packaged game needs 869 for the new materials' usage (instanced static meshes).
"""
import unreal, sys, os, json, math, gc, re, zlib, random

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else []
REBUILD = len(sys.argv) > 2 and sys.argv[2] == "rebuild"
if "all" in ARGS: ARGS = ["kit", "pcg", "decals", "ground", "fx", "piles", "level"]
REPORT = []
eal = unreal.EditorAssetLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
MEL = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
AT = unreal.AssetToolsHelpers.get_asset_tools()
V = unreal.Vector
MAP = "/Game/RandomDungeon/Maps/brokenspire"
SCRATCH = "/Game/RandomLevel/Test/rl_scratch"
SA = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt")
J_PATH = os.path.join(SA, "list26", "clutter26.json")
KIT_JSON = os.path.join(SA, "list26", "kit26.json")
SPEC_JSON = os.path.join(SA, "list26", "piles26_spec.json")
PILES_JSON = os.path.join(SA, "list26", "piles26.json")
TEX_DIR = os.path.join(SA, "list26", "tex26")
C26 = "/Game/RandomDungeon/Clutter26"
MATS = C26 + "/Mats"
PCG_DIR = C26 + "/PCG"
DEC = C26 + "/Decals"
TEX = C26 + "/Tex"
WIND_MPC = "/Game/RandomDungeon/Wild/MPC_RD_Wind"
GROUND_SRC = "/Game/RandomIsoVillage/Materials/M_IV_Ground"
GROUND26 = C26 + "/M_IV_Ground26"
YAW = {"+x": 0.0, "-x": 180.0, "+y": -90.0, "-y": 90.0}
_REG = {}


def say(s):
    REPORT.append(s); print("RDCLUTTER26 975", s)


def apath(o): return o.get_path_name().split(".")[0] if o else None


def crc(s): return format(zlib.crc32(s.encode("utf-8")) & 0xffffffff, "08x")


def folder(p):
    if not eal.does_directory_exist(p): eal.make_directory(p)


def data_files():
    """clutter26.json first, then every other list26/clutter26*.json in sorted order (PRs 6 to 8 add their own)"""
    d_ = os.path.dirname(J_PATH)
    rest = sorted(f for f in os.listdir(d_) if f.startswith("clutter26") and f.endswith(".json") and f != "clutter26.json")
    return [J_PATH] + [os.path.join(d_, f) for f in rest]


def data():
    """the rule table: every data file merged in data_files()'s order; dicts ('pieces') by key, lists ('kinds', 'decals', 'fx',
    'pile_recipes') by their 'name' (or 'id'): a later entry of a name replaces the earlier in its place, a new one is appended"""
    out = {}
    for f in data_files():
        j = json.load(open(f, encoding="utf-8"))
        for k, v in j.items():
            if isinstance(v, dict) and isinstance(out.get(k), dict): out[k].update(v)
            elif isinstance(v, list) and isinstance(out.get(k), list):
                at = {(e.get("name") or e.get("id")): i for i, e in enumerate(out[k]) if isinstance(e, dict) and (e.get("name") or e.get("id"))}
                for e in v:
                    n_ = (e.get("name") or e.get("id")) if isinstance(e, dict) else None
                    if n_ is not None and n_ in at: out[k][at[n_]] = e
                    else: out[k].append(e)
            elif k.startswith("_") and k in out: continue
            else: out[k] = v
    return out


def generator():
    w = ues.get_editor_world()
    if not w.get_path_name().startswith(MAP + "."):
        if SCRATCH in w.get_path_name(): les.save_current_level()
        les.load_level(MAP)
        unreal.SystemLibrary.execute_console_command(None, "obj gc")
    w = ues.get_editor_world(); assert w.get_path_name().startswith(MAP + "."), w.get_path_name()
    return next(a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDDungeonGenerator))


def registry(cls="StaticMesh", pkg="/Script/Engine"):
    if cls not in _REG:
        ar = unreal.AssetRegistryHelpers.get_asset_registry()
        f = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath(pkg, cls)], package_paths=["/Game"], recursive_paths=True)
        _REG[cls] = sorted((str(a.asset_name), str(a.package_name)) for a in ar.get_assets(f))
    return _REG[cls]


def find_asset(entry, cls=unreal.StaticMesh, reg="StaticMesh", pkg="/Script/Engine"):
    for p in entry.get("paths", []):
        if eal.does_asset_exist(p):
            m = unreal.load_asset(p)
            if isinstance(m, cls): return m, "path"
    rx = re.compile(entry["find"]) if entry.get("find") else None
    if rx:
        for n, p in registry(reg, pkg):
            if rx.search(n) and not p.startswith("/Game/RandomDungeon"):
                m = unreal.load_asset(p)
                if isinstance(m, cls): return m, f"found by '{entry['find']}'"
    return None, "none"


def set_pieces(g, items):
    pcs = g.get_editor_property("pieces")
    for n, p in items: pcs[unreal.Name(n)] = p
    g.set_editor_property("pieces", pcs)


def make_piece(mesh, e):
    """list 24's piece: its front +X (its long side along the axis asked), the box's middle on the origin, its floor on z 0, its height.
    'lay': a mesh modelled standing (its z its longest, as the docks kit's logs) laid on its side first (pitch 90: its z along x);
    'longest': the size of its longest side in cm instead of 'height' (a flat mesh scaled by its height came out metres wide)"""
    b = mesh.get_bounding_box()
    sx, sy, sz = b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z
    pitch = 90.0 if e.get("lay") and sz > max(sx, sy) else 0.0
    if pitch: sx, sz = sz, sx          # (pitch 90 turns the mesh's x up and its z along x)
    yaw = YAW[e.get("front", "+x")]
    turned_long_y = (sx > sy * 1.15) == (yaw % 180 != 0)
    if e.get("long") == "y" and not turned_long_y and max(sx, sy) > min(sx, sy) * 1.15: yaw += 90.0
    if e.get("long") == "x" and turned_long_y and max(sx, sy) > min(sx, sy) * 1.15: yaw += 90.0
    if e.get("longest") and max(sx, sy, sz) > 1.0: s = float(e["longest"]) / max(sx, sy, sz)
    else: s = float(e["height"]) / sz if e.get("height") and sz > 1.0 else 1.0
    rot = unreal.Rotator(roll=0.0, pitch=pitch, yaw=float(yaw))
    # (the box's eight corners through the turn and scale: its middle on the origin, its floor on z 0, its size)
    xf = unreal.Transform(location=V(0.0, 0.0, 0.0), rotation=rot, scale=V(s, s, s))
    pts = [unreal.MathLibrary.transform_location(xf, V(x, y, z)) for x in (b.min.x, b.max.x) for y in (b.min.y, b.max.y) for z in (b.min.z, b.max.z)]
    lo = V(min(q.x for q in pts), min(q.y for q in pts), min(q.z for q in pts)); hi = V(max(q.x for q in pts), max(q.y for q in pts), max(q.z for q in pts))
    p = unreal.RDPiece(); p.mesh = mesh
    p.adjust = unreal.Transform(location=V(-(lo.x + hi.x) * 0.5, -(lo.y + hi.y) * 0.5, -lo.z), rotation=rot, scale=V(s, s, s))
    p.size = V(hi.x - lo.x, hi.y - lo.y, hi.z - lo.z)
    if max(p.size.x, p.size.y) > 3.0 * max(p.size.z, 30.0) and max(p.size.x, p.size.y) > 250.0:
        say(f"kit: {mesh.get_name()}: {p.size.x:.0f} x {p.size.y:.0f} x {p.size.z:.0f} cm, far wider than tall: check its 'height' / 'longest' / 'lay'")
    p.collision = bool(e.get("collision", True))
    return p


# ================================================================================================ material helpers
def mnode(m, cls, x, y, fn=False, **props):
    e = MEL.create_material_expression_in_function(m, cls, x, y) if fn else MEL.create_material_expression(m, cls, x, y)
    for k, v in props.items(): e.set_editor_property(k, v)
    return e


def link(a, out, b, inp):
    assert MEL.connect_material_expressions(a, out, b, inp), ("connect", a.get_name(), out, b.get_name(), inp)


def sampler_type(t):
    """780's: the sampler a texture needs"""
    comp = t.get_editor_property("compression_settings"); srgb = t.get_editor_property("srgb")
    if t.get_editor_property("virtual_texture_streaming"):
        if comp == unreal.TextureCompressionSettings.TC_NORMALMAP: return unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_NORMAL
        return unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_COLOR if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_LINEAR_COLOR
    if comp == unreal.TextureCompressionSettings.TC_NORMALMAP: return unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    if comp in (unreal.TextureCompressionSettings.TC_GRAYSCALE, unreal.TextureCompressionSettings.TC_ALPHA):
        return unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE if not srgb else unreal.MaterialSamplerType.SAMPLERTYPE_GRAYSCALE
    if comp == unreal.TextureCompressionSettings.TC_MASKS: return unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    return unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR


def function_asset(name):
    """a material function of ours, made once (its graph made again in place: never deleted, the copies call it)"""
    path = f"{C26}/{name}"
    folder(C26)
    if eal.does_asset_exist(path):
        f = unreal.load_asset(path)
        MEL.delete_all_material_expressions_in_function(f)
        return f
    return AT.create_asset(name, C26, unreal.MaterialFunction, unreal.MaterialFunctionFactoryNew())


def fn_input(f, name, kind, x, y, preview):
    i = mnode(f, unreal.MaterialExpressionFunctionInput, x, y, fn=True, input_name=name, input_type=kind)
    try:
        i.set_editor_property("use_preview_value_as_default", True)
        i.set_editor_property("preview_value", unreal.Vector4f(preview[0], preview[1], preview[2], 1.0))
    except Exception as e_: say(f"kit: {name}'s default not set ({str(e_)[:60]})")
    return i


def make_mf_clutter():
    """MF_Clutter26: BaseColor and Roughness in and out, through the instance's four custom data floats"""
    f = function_asset("MF_Clutter26")
    FI = unreal.FunctionInputType
    bc = fn_input(f, "BaseColor", FI.FUNCTION_INPUT_VECTOR3, -1400, -200, (0.5, 0.5, 0.5))
    ro = fn_input(f, "Roughness", FI.FUNCTION_INPUT_SCALAR, -1400, 400, (0.6, 0.6, 0.6))
    cd = []
    for i, dv in enumerate((0.5, 1.0, 0.0, 0.0)):
        cd.append(mnode(f, unreal.MaterialExpressionPerInstanceCustomData, -1400, 0 + i * 90, fn=True, data_index=i, const_default_value=dv))
    warm = mnode(f, unreal.MaterialExpressionConstant3Vector, -1150, -420, fn=True, constant=unreal.LinearColor(1.0, 0.93, 0.82, 1.0))
    cool = mnode(f, unreal.MaterialExpressionConstant3Vector, -1150, -320, fn=True, constant=unreal.LinearColor(0.86, 0.92, 1.0, 1.0))
    tint = mnode(f, unreal.MaterialExpressionLinearInterpolate, -950, -380, fn=True); link(warm, "", tint, "A"); link(cool, "", tint, "B"); link(cd[0], "", tint, "Alpha")
    t1 = mnode(f, unreal.MaterialExpressionMultiply, -800, -300, fn=True); link(tint, "", t1, "A"); link(cd[1], "", t1, "B")
    c1 = mnode(f, unreal.MaterialExpressionMultiply, -650, -250, fn=True); link(bc, "", c1, "A"); link(t1, "", c1, "B")
    worn = mnode(f, unreal.MaterialExpressionMultiply, -500, -150, fn=True, const_b=0.72); link(c1, "", worn, "A")
    wa = mnode(f, unreal.MaterialExpressionMultiply, -650, -50, fn=True, const_b=0.6); link(cd[2], "", wa, "A")
    c2 = mnode(f, unreal.MaterialExpressionLinearInterpolate, -350, -220, fn=True); link(c1, "", c2, "A"); link(worn, "", c2, "B"); link(wa, "", c2, "Alpha")
    wet = mnode(f, unreal.MaterialExpressionMultiply, -200, -120, fn=True, const_b=0.5); link(c2, "", wet, "A")
    c3 = mnode(f, unreal.MaterialExpressionLinearInterpolate, -50, -200, fn=True); link(c2, "", c3, "A"); link(wet, "", c3, "B"); link(cd[3], "", c3, "Alpha")
    o1 = mnode(f, unreal.MaterialExpressionFunctionOutput, 150, -200, fn=True, output_name="BaseColor"); link(c3, "", o1, "")
    rw = mnode(f, unreal.MaterialExpressionMultiply, -650, 300, fn=True, const_b=0.2); link(cd[2], "", rw, "A")
    r1 = mnode(f, unreal.MaterialExpressionAdd, -500, 380, fn=True); link(ro, "", r1, "A"); link(rw, "", r1, "B")
    r2 = mnode(f, unreal.MaterialExpressionLinearInterpolate, -350, 380, fn=True, const_b=0.12); link(r1, "", r2, "A"); link(cd[3], "", r2, "Alpha")
    r3 = mnode(f, unreal.MaterialExpressionSaturate, -200, 380, fn=True); link(r2, "", r3, "")
    o2 = mnode(f, unreal.MaterialExpressionFunctionOutput, 150, 380, fn=True, output_name="Roughness"); link(r3, "", o2, "")
    MEL.update_material_function(f, None)
    eal.save_loaded_asset(f, False)
    say("kit: MF_Clutter26 made (tint 0, brightness 1, wear 2, wet 3)")
    return f


def make_mf_sway():
    """MF_Sway26: the world position offset of a rope, net or cloth: the wind's strength (MPC_RD_Wind) through SimpleGrassWind, weighted by
    the height over the object's origin over Height"""
    f = function_asset("MF_Sway26")
    FI = unreal.FunctionInputType
    amt = fn_input(f, "Amount", FI.FUNCTION_INPUT_SCALAR, -1400, 0, (1.0, 1.0, 1.0))
    hgt = fn_input(f, "Height", FI.FUNCTION_INPUT_SCALAR, -1400, 200, (100.0, 100.0, 100.0))
    wp = mnode(f, unreal.MaterialExpressionWorldPosition, -1400, 400, fn=True)
    op = mnode(f, unreal.MaterialExpressionObjectPositionWS, -1400, 500, fn=True)
    sub = mnode(f, unreal.MaterialExpressionSubtract, -1200, 450, fn=True); link(wp, "", sub, "A"); link(op, "", sub, "B")
    z = mnode(f, unreal.MaterialExpressionComponentMask, -1050, 450, fn=True, r=False, g=False, b=True, a=False); link(sub, "", z, "")
    dv = mnode(f, unreal.MaterialExpressionDivide, -900, 400, fn=True); link(z, "", dv, "A"); link(hgt, "", dv, "B")
    wt = mnode(f, unreal.MaterialExpressionSaturate, -750, 400, fn=True); link(dv, "", wt, "")
    strength = None
    mpc = unreal.load_asset(WIND_MPC) if eal.does_asset_exist(WIND_MPC) else None
    if mpc:
        strength = mnode(f, unreal.MaterialExpressionCollectionParameter, -1200, -150, fn=True, collection=mpc, parameter_name="Strength")
    else: say(f"kit: no {WIND_MPC}: MF_Sway26 sways at a fixed strength")
    k = mnode(f, unreal.MaterialExpressionMultiply, -900, -50, fn=True, const_b=0.6); link(amt, "", k, "A")
    inten = mnode(f, unreal.MaterialExpressionMultiply, -750, -50, fn=True)
    link(k, "", inten, "A")
    if strength: link(strength, "", inten, "B")
    else: inten.set_editor_property("const_b", 0.5)
    call = mnode(f, unreal.MaterialExpressionMaterialFunctionCall, -500, 100, fn=True)
    call.set_material_function(unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions01/WorldPositionOffset/SimpleGrassWind"))
    spd = mnode(f, unreal.MaterialExpressionConstant, -750, 250, fn=True, r=1.5)
    zero = mnode(f, unreal.MaterialExpressionConstant3Vector, -750, 320, fn=True, constant=unreal.LinearColor(0, 0, 0, 1))
    link(inten, "", call, "WindIntensity"); link(wt, "", call, "WindWeight"); link(spd, "", call, "WindSpeed"); link(zero, "", call, "AdditionalWPO")
    o = mnode(f, unreal.MaterialExpressionFunctionOutput, -250, 100, fn=True, output_name="WPO"); link(call, "", o, "")
    MEL.update_material_function(f, None)
    eal.save_loaded_asset(f, False)
    say("kit: MF_Sway26 made (MPC_RD_Wind Strength, SimpleGrassWind)")
    return f


def copy_base(base, sway, mfc, mfs):
    """a copy of a base material with MF_Clutter26 between its base colour and roughness and their inputs (MF_Sway26 on its WPO when
    sway): made once, never deleted"""
    name = ("M_C26S_" if sway else "M_C26_") + base.get_name()[:48] + "_" + crc(apath(base))[:6]
    path = f"{MATS}/{name}"
    if eal.does_asset_exist(path): return unreal.load_asset(path), "kept"
    folder(MATS)
    m = eal.duplicate_asset(apath(base), path)
    if not m: return None, "the copy failed"
    how = []
    bcn = MEL.get_material_property_input_node(m, MP.MP_BASE_COLOR)
    if bcn:
        bco = MEL.get_material_property_input_node_output_name(m, MP.MP_BASE_COLOR)
        call = mnode(m, unreal.MaterialExpressionMaterialFunctionCall, -300, -200)
        call.set_material_function(mfc)
        link(bcn, bco, call, "BaseColor")
        rn = MEL.get_material_property_input_node(m, MP.MP_ROUGHNESS)
        if rn: link(rn, MEL.get_material_property_input_node_output_name(m, MP.MP_ROUGHNESS), call, "Roughness"); how.append("roughness")
        MEL.connect_material_property(call, "BaseColor", MP.MP_BASE_COLOR)
        if rn: MEL.connect_material_property(call, "Roughness", MP.MP_ROUGHNESS)
        how.append("base colour")
    else: how.append("no base colour input (a Substrate material?): left plain")
    if sway:
        if MEL.get_material_property_input_node(m, MP.MP_WORLD_POSITION_OFFSET): how.append("its own WPO kept")
        else:
            sc = mnode(m, unreal.MaterialExpressionMaterialFunctionCall, -300, 300); sc.set_material_function(mfs)
            MEL.connect_material_property(sc, "WPO", MP.MP_WORLD_POSITION_OFFSET); how.append("sway")
    try: m.set_editor_property("used_with_instanced_static_meshes", True)
    except Exception: pass
    MEL.recompile_material(m)
    eal.save_loaded_asset(m, False)
    return m, "+".join(how)


def copy_chain(mi, sway, mfc, mfs, memo):
    """a material and its parents copied onto the base's copy (an instance copied once, its parent the parent's copy)"""
    key = (apath(mi), sway)
    if key in memo: return memo[key]
    if isinstance(mi, unreal.Material):
        c, how = copy_base(mi, sway, mfc, mfs)
        say(f"kit: {apath(mi)} -> {apath(c)} ({how})")
        memo[key] = c; return c
    if isinstance(mi, unreal.MaterialInstanceConstant):
        par = mi.get_editor_property("parent")
        pc = copy_chain(par, sway, mfc, mfs, memo) if par else None
        if not pc: memo[key] = None; return None
        name = ("MI_C26S_" if sway else "MI_C26_") + mi.get_name()[:48] + "_" + crc(apath(mi))[:6]
        path = f"{MATS}/{name}"
        c = unreal.load_asset(path) if eal.does_asset_exist(path) else eal.duplicate_asset(apath(mi), path)
        if c:
            MEL.set_material_instance_parent(c, pc); MEL.update_material_instance(c)
            eal.save_loaded_asset(c, False)
        memo[key] = c; return c
    memo[key] = None
    return None


def kit():
    J = data(); g = generator()
    mfc = make_mf_clutter(); mfs = make_mf_sway()
    rec = {"pieces": {}, "materials": {}}
    memo = {}; items = []
    for name, e in J["pieces"].items():
        mesh, how = find_asset(e)
        if not mesh: say(f"kit: {name}: NO MESH ({e.get('paths')})"); continue
        p = make_piece(mesh, e)
        items.append((f"Town.Clutter26.{name}", p))
        mats = []
        for sm in mesh.get_editor_property("static_materials"):
            mi = sm.material_interface
            if not mi: continue
            c = copy_chain(mi, bool(e.get("sway")), mfc, mfs, memo)
            if c:
                rec["materials"][apath(mi) + ("|sway" if e.get("sway") else "")] = apath(c)
                mats.append(apath(c))
        rec["pieces"][name] = {"mesh": apath(mesh), "how": how, "size": [round(p.size.x, 1), round(p.size.y, 1), round(p.size.z, 1)], "materials": mats}
        say(f"kit: Town.Clutter26.{name} <- {apath(mesh)} ({how}), {p.size.x:.0f} x {p.size.y:.0f} x {p.size.z:.0f} cm")
    set_pieces(g, items)
    g.modify(); les.save_current_level()
    json.dump(rec, open(KIT_JSON, "w", encoding="utf-8"), indent=1)
    say(f"kit: {len(items)} pieces, {len(rec['materials'])} materials copied; {KIT_JSON}")


# ================================================================================================ pcg
def add_node(graph, cls):
    r = graph.add_node_of_type(cls)
    if isinstance(r, (tuple, list)):
        node = next((x for x in r if isinstance(x, unreal.PCGNode)), None)
        st = next((x for x in r if isinstance(x, unreal.PCGSettings)), None)
    else:
        node, st = r, None
    if node and not st:
        try: st = node.get_settings()
        except Exception: st = None
    return node, st


def setp(obj, k, v, what):
    try: obj.set_editor_property(k, v); return True
    except Exception as e_: say(f"pcg: {what}.{k} not set ({str(e_)[:80]})"); return False


def kind_graph_name(k):
    keys = ("threshold", "prune", "yaw_jitter", "scale")
    return f"PCG_C26_{k['name']}_{crc(json.dumps({x: k.get(x) for x in keys}, sort_keys=True))[:6]}"


def pcg():
    J = data()
    folder(PCG_DIR)
    if not hasattr(unreal, "PCGGraph"): say("pcg: NO PCG in Python (is the PCG plugin enabled?): no graphs"); return
    if not hasattr(unreal, "RDClutterPoints26Settings"): say("pcg: no RDClutterPoints26Settings (the C++ module not built with PR 5?): no graphs"); return
    made = 0
    for k in J["kinds"]:
        if not k.get("pcg", True): continue   # (a layer that lays its kinds itself: PR 8's streets)
        name = kind_graph_name(k); path = f"{PCG_DIR}/{name}"
        if eal.does_asset_exist(path) and not REBUILD: say(f"pcg: {name} kept"); continue
        if eal.does_asset_exist(path): name += "_r" + crc(str(random.random()))[:4]; path = f"{PCG_DIR}/{name}"
        try: gph = AT.create_asset(name, PCG_DIR, unreal.PCGGraph, unreal.PCGGraphFactory())
        except Exception as e_: say(f"pcg: {name} not created ({str(e_)[:100]})"); continue
        steps = []
        pts, pst = add_node(gph, unreal.RDClutterPoints26Settings)
        if pst: setp(pst, "kind", k["name"], "points")
        steps.append(("points", pts))
        try:
            nz, nst = add_node(gph, unreal.PCGAttributeNoiseSettings)
            setp(nst, "mode", unreal.PCGAttributeNoiseMode.MULTIPLY, "noise"); setp(nst, "noise_min", 0.0, "noise"); setp(nst, "noise_max", 1.0, "noise")
            steps.append(("noise", nz))
        except Exception as e_: say(f"pcg: {name}: no Attribute Noise node ({str(e_)[:80]}): the density filter reads the bare density")
        try:
            df, dst = add_node(gph, unreal.PCGDensityFilterSettings)
            setp(dst, "lower_bound", float(k.get("threshold", 0.3)), "filter"); setp(dst, "upper_bound", 1.0, "filter")
            steps.append(("filter", df))
        except Exception as e_: say(f"pcg: {name}: no Density Filter node ({str(e_)[:80]})")
        try:
            sp, sst = add_node(gph, unreal.PCGSelfPruningSettings)
            prm = sst.get_editor_property("parameters")
            setp(prm, "pruning_type", unreal.PCGSelfPruningType.LARGE_TO_SMALL, "prune"); setp(prm, "randomized_pruning", True, "prune")
            sst.set_editor_property("parameters", prm)
            steps.append(("prune", sp))
        except Exception as e_: say(f"pcg: {name}: no Self Pruning node ({str(e_)[:80]})")
        try:
            tp, tst = add_node(gph, unreal.PCGTransformPointsSettings)
            j = float(k.get("yaw_jitter", 25.0)); sc = k.get("scale", [0.9, 1.1])
            setp(tst, "rotation_min", unreal.Rotator(roll=0.0, pitch=0.0, yaw=-j), "transform"); setp(tst, "rotation_max", unreal.Rotator(roll=0.0, pitch=0.0, yaw=j), "transform")
            setp(tst, "uniform_scale", True, "transform"); setp(tst, "scale_min", V(sc[0], sc[0], sc[0]), "transform"); setp(tst, "scale_max", V(sc[1], sc[1], sc[1]), "transform")
            setp(tst, "absolute_rotation", False, "transform")
            steps.append(("transform", tp))
        except Exception as e_: say(f"pcg: {name}: no Transform Points node ({str(e_)[:80]}): C++ jitters nothing on the PCG side")
        spn, sps = add_node(gph, unreal.RDClutterSpawn26Settings)
        if sps: setp(sps, "kind", k["name"], "spawn")
        steps.append(("spawn", spn))
        links = 0
        for (an, a), (bn, b) in zip(steps, steps[1:]):
            try: gph.add_edge(a, "Out", b, "In"); links += 1
            except Exception as e_: say(f"pcg: {name}: {an} -> {bn} not linked ({str(e_)[:80]})")
        try: gph.add_edge(spn, "Out", gph.get_output_node(), "Out"); links += 1
        except Exception as e_: say(f"pcg: {name}: spawn -> output not linked ({str(e_)[:80]})")
        eal.save_loaded_asset(gph, False); made += 1
        say(f"pcg: {name}: {' -> '.join(s for s, _ in steps)} ({links} links)")
    say(f"pcg: {made} graphs made")


# ================================================================================================ decals
def import_png(name):
    src = os.path.join(TEX_DIR, name + ".png")
    if not os.path.exists(src): return None
    path = f"{TEX}/T_C26_{name}"
    if eal.does_asset_exist(path) and not REBUILD: return unreal.load_asset(path)
    folder(TEX)
    t = unreal.AssetImportTask(); t.filename = src; t.destination_path = TEX; t.destination_name = f"T_C26_{name}"
    t.replace_existing = True; t.automated = True; t.save = True
    AT.import_asset_tasks([t])
    tx = unreal.load_asset(path) if eal.does_asset_exist(path) else None
    if tx:
        tx.set_editor_property("srgb", False); tx.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_GRAYSCALE)
        eal.save_loaded_asset(tx, False)
    return tx


def tex_of(ref):
    if not ref: return None
    if ref.startswith("gen:"): return import_png(ref[4:])
    return unreal.load_asset(ref) if eal.does_asset_exist(ref) else None


def decal_material(d):
    name = f"M_D26_{d['name']}"; path = f"{DEC}/{name}"
    folder(DEC)
    mask = tex_of(d.get("mask"))
    if not mask: return None, f"no mask texture ({d.get('mask')}: for gen: run clutter26_tex.py)"
    if eal.does_asset_exist(path):
        m = unreal.load_asset(path)
        if not REBUILD: return m, "kept"
        MEL.delete_all_material_expressions(m)
    else: m = AT.create_asset(name, DEC, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    m.set_editor_property("blend_mode", getattr(unreal.BlendMode, "BLEND_TRANSLUCENT_GREY_TRANSMITTANCE", unreal.BlendMode.BLEND_TRANSLUCENT))   # (5.9's Python names only BLEND_TRANSLUCENT: the same value under Substrate)
    try: m.set_editor_property("material_decal_response", unreal.MaterialDecalResponse.MDR_COLOR_NORMAL_ROUGHNESS)
    except Exception as e_: say(f"decals: {name}: response not set ({str(e_)[:60]})")
    ms = mnode(m, unreal.MaterialExpressionTextureSample, -900, 200, texture=mask, sampler_type=sampler_type(mask))
    ch = {"r": "R", "g": "G", "b": "B", "a": "A"}[d.get("mask_channel", "r")]
    uv = mnode(m, unreal.MaterialExpressionTextureCoordinate, -900, 500)
    mid = mnode(m, unreal.MaterialExpressionConstant2Vector, -900, 600, r=0.5, g=0.5)
    sph = mnode(m, unreal.MaterialExpressionSphereMask, -650, 500, attenuation_radius=0.5, hardness_percent=60.0); link(uv, "", sph, "A"); link(mid, "", sph, "B")
    o1 = mnode(m, unreal.MaterialExpressionMultiply, -450, 300); link(ms, ch, o1, "A"); link(sph, "", o1, "B")
    o2 = mnode(m, unreal.MaterialExpressionMultiply, -300, 300, const_b=float(d.get("opacity", 0.85))); link(o1, "", o2, "A")
    MEL.connect_material_property(o2, "", MP.MP_OPACITY)
    col = tex_of(d.get("color")); tint = d.get("tint")
    if col:
        cs = mnode(m, unreal.MaterialExpressionTextureSample, -900, -300, texture=col, sampler_type=sampler_type(col))
        if tint:
            tc = mnode(m, unreal.MaterialExpressionConstant3Vector, -900, -100, constant=unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
            cm = mnode(m, unreal.MaterialExpressionMultiply, -500, -250); link(cs, "RGB", cm, "A"); link(tc, "", cm, "B")
            MEL.connect_material_property(cm, "", MP.MP_BASE_COLOR)
        else: MEL.connect_material_property(cs, "RGB", MP.MP_BASE_COLOR)
    else:
        t3 = tint or [0.2, 0.17, 0.13]
        tc = mnode(m, unreal.MaterialExpressionConstant3Vector, -500, -250, constant=unreal.LinearColor(t3[0], t3[1], t3[2], 1.0))
        MEL.connect_material_property(tc, "", MP.MP_BASE_COLOR)
    nrm = tex_of(d.get("normal"))
    if nrm:
        ns = mnode(m, unreal.MaterialExpressionTextureSample, -900, 900, texture=nrm, sampler_type=sampler_type(nrm))
        MEL.connect_material_property(ns, "RGB", MP.MP_NORMAL)
    rc = mnode(m, unreal.MaterialExpressionConstant, -300, 700, r=float(d.get("rough", 0.7)))
    MEL.connect_material_property(rc, "", MP.MP_ROUGHNESS)
    unreal.log(f"RDCLUTTER26 final compile of {name} (a 'Failed to compile' after this line is real; earlier ones are of the half-built graph)")
    MEL.recompile_material(m)
    eal.save_loaded_asset(m, False)
    n = MEL.get_statistics(m).num_pixel_shader_instructions
    return m, f"made ({n} pixel instructions{'' if n > 0 else ': DID NOT COMPILE'})"


def decals():
    J = data(); n = 0
    for d in J["decals"]:
        m, how = decal_material(d)
        say(f"decals: {d['name']}: {apath(m) if m else 'NONE'} ({how})")
        n += bool(m)
    say(f"decals: {n} of {len(J['decals'])} materials")


# ================================================================================================ ground
def ground():
    if not eal.does_asset_exist(GROUND_SRC): say(f"ground: no {GROUND_SRC}"); return
    folder(C26)
    if eal.does_asset_exist(GROUND26): say(f"ground: {GROUND26} kept (made once)"); return
    m = eal.duplicate_asset(GROUND_SRC, GROUND26)
    if not m: say("ground: the copy failed"); return
    bcn = MEL.get_material_property_input_node(m, MP.MP_BASE_COLOR); bco = MEL.get_material_property_input_node_output_name(m, MP.MP_BASE_COLOR)
    rn = MEL.get_material_property_input_node(m, MP.MP_ROUGHNESS); ro = MEL.get_material_property_input_node_output_name(m, MP.MP_ROUGHNESS)
    vc = mnode(m, unreal.MaterialExpressionVertexColor, -500, 1400)
    k = mnode(m, unreal.MaterialExpressionMultiply, -350, 1400, const_b=0.85); link(vc, "B", k, "A")
    if bcn:
        dark = mnode(m, unreal.MaterialExpressionMultiply, -350, -500, const_b=0.55); link(bcn, bco, dark, "A")
        mud = mnode(m, unreal.MaterialExpressionConstant3Vector, -350, -400, constant=unreal.LinearColor(0.16, 0.12, 0.08, 1.0))
        mix = mnode(m, unreal.MaterialExpressionLinearInterpolate, -200, -450, const_alpha=0.35); link(dark, "", mix, "A"); link(mud, "", mix, "B")
        out = mnode(m, unreal.MaterialExpressionLinearInterpolate, -50, -500); link(bcn, bco, out, "A"); link(mix, "", out, "B"); link(k, "", out, "Alpha")
        MEL.connect_material_property(out, "", MP.MP_BASE_COLOR)
    if rn:
        ro2 = mnode(m, unreal.MaterialExpressionLinearInterpolate, -50, 900, const_b=0.18); link(rn, ro, ro2, "A"); link(k, "", ro2, "Alpha")
        MEL.connect_material_property(ro2, "", MP.MP_ROUGHNESS)
    unreal.log("RDCLUTTER26 final compile of M_IV_Ground26 (a 'Failed to compile' after this line is real)")
    MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    n = MEL.get_statistics(m).num_pixel_shader_instructions
    say(f"ground: {GROUND26} made from {GROUND_SRC}: B darkens toward mud and wets ({'colour' if bcn else 'NO colour input'}, {'roughness' if rn else 'NO roughness input'}), {n} pixel instructions")


# ================================================================================================ fx
def fx():
    J = data(); g = generator()
    eff = g.get_editor_property("effects")
    for f in J["fx"]:
        s, how = find_asset(f, unreal.NiagaraSystem, "NiagaraSystem", "/Script/Niagara")
        if not s: say(f"fx: {f['name']}: NO SYSTEM ({f.get('paths')})"); continue
        eff[unreal.Name(f["effect"])] = s
        say(f"fx: {f['effect']} <- {apath(s)} ({how})")
    g.set_editor_property("effects", eff)
    g.modify(); les.save_current_level()


# ================================================================================================ piles
PILE_WIDEST = 400.0          # (cm: a piece wider than this is no pile's; the settling floor is 16 m)


def piles():
    J = data(); g = generator()
    pcs = g.get_editor_property("pieces")
    designs = []
    for r in J["pile_recipes"]:
        rng = random.Random(int(crc(r["id"]), 16))
        names = [f"Town.Clutter26.{p}" for p in r["pieces"]]
        sizes = {}
        for n in names:
            p = pcs[unreal.Name(n)] if unreal.Name(n) in pcs else None
            sizes[n] = (p.size.x, p.size.y, p.size.z) if p else (60.0, 60.0, 60.0)
            if not p: say(f"piles: {r['id']}: no piece {n} (run kit first)")
        # (a piece wider than PILE_WIDEST is no piece of a pile: the docks' RopeCoilC is a 16 m line on the ground, and its heap was dropped
        #  12 m out, off the settling floor (884 f26a: dk_ropes kept 2 of 4))
        wide = [n for n in names if max(sizes[n][0], sizes[n][1]) > PILE_WIDEST]
        for n in wide: say(f"piles: {r['id']}: {n} is {sizes[n][0]:.0f} x {sizes[n][1]:.0f} cm, wider than a pile's {PILE_WIDEST:.0f}: left out")
        names = [n for n in names if n not in wide]
        if not names: say(f"piles: {r['id']}: NO PIECE fits a pile: the design is left out"); continue
        cnt = int(r["count"]); shape = r["shape"]; out = []
        pick = [names[i % len(names)] if shape != "heap" else rng.choice(names) for i in range(cnt)]
        if shape in ("stack", "logs"):
            base = max(1, int(math.ceil((-1 + math.sqrt(1 + 8 * cnt)) / 2)))          # (a pyramid's base for cnt pieces)
            i = 0; row = 0; z = 2.0
            while i < cnt:
                k = max(1, base - row); tallest = 0.0
                for c in range(k):
                    if i >= cnt: break
                    sx, sy, sz = sizes[pick[i]]
                    w = (sx if shape == "logs" else max(sx, sy)) * 1.03
                    x = (c - (k - 1) / 2.0) * w
                    out.append({"piece": pick[i], "at": [round(x + rng.uniform(-3, 3), 1), round(rng.uniform(-4, 4), 1), round(z + 6.0, 1)],
                                "rot": [0.0, round(rng.uniform(-8, 8) if shape == "stack" else rng.uniform(-3, 3), 1), 0.0]})
                    tallest = max(tallest, sz); i += 1
                z += tallest + 8.0; row += 1
        elif shape == "heap":
            for i in range(cnt):
                # (spread by the footprint's mean side, not its longest: a 1.8 m log spread by its length scattered the heap metres wide; each
                #  dropped a whole height over the one before, so no two start inside each other)
                sx, sy, sz = sizes[pick[i]]; r_ = math.sqrt(sx * sy) * 0.55 * math.sqrt(i); a = i * 2.39996
                out.append({"piece": pick[i], "at": [round(r_ * math.cos(a), 1), round(r_ * math.sin(a), 1), round(10.0 + i * sz * 1.1, 1)],
                            "rot": [round(rng.uniform(-25, 25), 1), round(rng.uniform(0, 360), 1), round(rng.uniform(-25, 25), 1)]})
        else:          # cluster / tipped: upright round a middle, a tipped one beside
            up = cnt - 1 if shape == "tipped" else cnt
            for i in range(up):
                sx, sy, sz = sizes[pick[i]]; d = max(sx, sy) * 1.05
                a = (i - 1) * (2 * math.pi / max(up - 1, 1)) if i > 0 else 0.0; r_ = 0.0 if i == 0 else d
                out.append({"piece": pick[i], "at": [round(r_ * math.cos(a), 1), round(r_ * math.sin(a), 1), 4.0], "rot": [0.0, round(rng.uniform(0, 360), 1), 0.0]})
            if shape == "tipped":
                sx, sy, sz = sizes[pick[-1]]
                out.append({"piece": pick[-1], "at": [round(max(sx, sy) * 1.6, 1), 0.0, round(max(sx, sy) * 0.5 + 8.0, 1)], "rot": [0.0, round(rng.uniform(0, 360), 1), 90.0]})
        designs.append({"id": r["id"], "kind": r["kind"], "pieces": out})
        say(f"piles: {r['id']} ({shape}): {len(out)} pieces")
    json.dump({"_doc": "975 piles: the Chaos piles' drops (pieces in the pile's frame, rot pitch, yaw, roll); 884 piles26 settles them into piles26.json",
               "max_sec": 25, "designs": designs}, open(SPEC_JSON, "w", encoding="utf-8"), indent=1)
    say(f"piles: {len(designs)} designs -> {SPEC_JSON}")


# ================================================================================================ level
def v2(a, d): return unreal.Vector2D(float(a[0]), float(a[1])) if a else unreal.Vector2D(d[0], d[1])


def level():
    J = data(); g = generator()
    graphs = {}
    for k in J["kinds"]:
        path = f"{PCG_DIR}/{kind_graph_name(k)}"
        graphs[k["name"]] = unreal.load_asset(path) if eal.does_asset_exist(path) else None
    kinds = []
    for k in J["kinds"]:
        o = unreal.RDClutterKind26()
        o.set_editor_property("name", k["name"])
        o.set_editor_property("zones", [unreal.Name(z) for z in k.get("zones", [])])
        o.set_editor_property("pieces", [unreal.Name(f"Town.Clutter26.{p}") for p in k.get("pieces", [])])
        o.set_editor_property("era", int(k.get("era", 1)))
        o.set_editor_property("towns", list(k.get("towns", [])))
        o.set_editor_property("bld_kinds", list(k.get("bld_kinds", [])))
        for f, d in (("density", 0.5), ("threshold", 0.3), ("water_near", 0.0), ("water_boost", 1.0), ("path_clear", 60.0), ("path_soft", 150.0),
                     ("stall_near", 0.0), ("stall_boost", 1.0), ("door_near", 0.0), ("door_boost", 1.0), ("radius", 35.0), ("prune", 100.0),
                     ("gap", 10.0), ("yaw_jitter", 25.0), ("wall_offset", 12.0), ("wet_near", 500.0), ("wet_base", 0.0), ("pile_chance", 0.0),
                     ("fx_chance", 0.0), ("decal_chance", 0.0), ("paint", 0.0), ("paint_strength", 0.8)):
            o.set_editor_property(f, float(k.get(f, d)))
        for f, d in (("face_out", True), ("on_wall", False), ("small", False), ("solid", True), ("flat", False), ("sample", False)):
            o.set_editor_property(f, bool(k.get(f, d)))
        o.set_editor_property("max", int(k.get("max", 0)))
        o.set_editor_property("scale", v2(k.get("scale"), (0.9, 1.1)))
        o.set_editor_property("tint", v2(k.get("tint"), (0.0, 1.0)))
        o.set_editor_property("bright", v2(k.get("bright"), (0.85, 1.1)))
        o.set_editor_property("wear", v2(k.get("wear"), (0.1, 0.6)))
        o.set_editor_property("piles", [unreal.Name(p) for p in k.get("piles", [])])
        o.set_editor_property("fx", unreal.Name(k.get("fx", "None")))
        o.set_editor_property("decal", unreal.Name(k.get("decal", "None")))
        if graphs.get(k["name"]): o.set_editor_property("graph", graphs[k["name"]])
        kinds.append(o)
    g.set_editor_property("clutter_kinds26", kinds)
    say(f"level: {len(kinds)} kinds, {sum(1 for v in graphs.values() if v)} with a PCG graph")
    # (the settled piles, when 884 piles26 has written them)
    piles_ = []
    if os.path.exists(PILES_JSON):
        P = json.load(open(PILES_JSON, encoding="utf-8"))
        for d in P.get("designs", []):
            o = unreal.RDClutterPile26()
            o.set_editor_property("id", d["id"]); o.set_editor_property("kind", d.get("kind", ""))
            o.set_editor_property("radius", float(d.get("radius", 100.0))); o.set_editor_property("height", float(d.get("height", 100.0)))
            ps, xs = [], []
            for p in d["pieces"]:
                l, r, s = p["loc"], p["rot"], p.get("scale", [1, 1, 1])
                ps.append(unreal.Name(p["piece"]))
                xs.append(unreal.Transform(location=V(*l), rotation=unreal.Rotator(roll=r[2], pitch=r[0], yaw=r[1]), scale=V(*s)))
            o.set_editor_property("pieces", ps); o.set_editor_property("xf", xs)
            piles_.append(o)
        say(f"level: {len(piles_)} settled piles from {PILES_JSON} (timed out: {P.get('timed_out')}, fell off: {P.get('dropped')})")
    else: say(f"level: no {PILES_JSON} yet (884 piles26 settles them): no piles")
    g.set_editor_property("clutter_piles26", piles_)
    decs = []
    for d in J["decals"]:
        path = f"{DEC}/M_D26_{d['name']}"
        if not eal.does_asset_exist(path): say(f"level: decal {d['name']} has no material (975 decals): left out"); continue
        o = unreal.RDClutterDecal26()
        o.set_editor_property("name", d["name"]); o.set_editor_property("material", unreal.load_asset(path))
        o.set_editor_property("size", v2(d.get("size"), (150.0, 300.0))); o.set_editor_property("aspect", float(d.get("aspect", 1.0)))
        o.set_editor_property("depth", float(d.get("depth", 60.0))); o.set_editor_property("wall", bool(d.get("wall", False)))
        decs.append(o)
    g.set_editor_property("clutter_decals26", decs)
    eff = g.get_editor_property("effects"); fxs = []
    for f in J["fx"]:
        if unreal.Name(f["effect"]) not in eff: say(f"level: effect {f['effect']} not in the generator's Effects (975 fx): left out"); continue
        o = unreal.RDClutterFx26()
        o.set_editor_property("name", f["name"]); o.set_editor_property("effect", f["effect"])
        o.set_editor_property("scale", float(f.get("scale", 1.0))); o.set_editor_property("offset", V(*f.get("offset", [0, 0, 0])))
        o.set_editor_property("when", int(f.get("when", 0)))
        fxs.append(o)
    g.set_editor_property("clutter_fx26", fxs)
    mats = {}
    if os.path.exists(KIT_JSON):
        K = json.load(open(KIT_JSON, encoding="utf-8"))
        for src, dst in K.get("materials", {}).items():
            if src.endswith("|sway"): src = src[:-5]
            if eal.does_asset_exist(src) and eal.does_asset_exist(dst): mats[unreal.load_asset(src)] = unreal.load_asset(dst)
    else: say(f"level: no {KIT_JSON} (975 kit): the pack materials stay")
    g.set_editor_property("clutter_mats26", mats)
    if eal.does_asset_exist(GROUND26): g.set_editor_property("town_ground_mat26", unreal.load_asset(GROUND26))
    else: say("level: no M_IV_Ground26 (975 ground): the ground's paint draws in the old material")
    g.modify(); les.save_current_level()
    say(f"level: {len(decs)} decals, {len(fxs)} effects, {len(mats)} materials swapped, saved")


PARTS = {"kit": kit, "pcg": pcg, "decals": decals, "ground": ground, "fx": fx, "piles": piles, "level": level}
try:
    for a in ARGS:
        if a not in PARTS: say(f"no part '{a}' (parts: {', '.join(PARTS)})"); continue
        try: PARTS[a]()
        except Exception as e:
            import traceback
            say(f"{a}: FAILED {e}\n{traceback.format_exc()[-1500:]}")
    print("RDCLUTTER26 975 REPORT\n  " + "\n  ".join(REPORT))
finally:
    for _n in [n for n in list(globals()) if n.startswith("_g")]: del globals()[_n]
    gc.collect()

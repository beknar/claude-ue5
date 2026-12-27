"""986 improvements33: the user's list of 2026-12-26 (docs/improvements33.txt; the plan docs/improvements33_plan.md).
  places   on brokenspire (PR 3): the marks of the dinosaur steppes' and the wasteland's places on the wilds' maps and how far each reaches
           (SourceArt/list33/places33.json onto WildSceneryKinds' MapMark33 and Reach33); run it after 985 steppes,waste (which write those rows anew)
           and after 887 symbols (wild_symbols.py's pictures in SourceArt/wilderness/symbols: its fort, scrapcamp, petrol, nest...)
  windows  on brokenspire (PR 5): the forge windows' own furnaces: blender_numpy/tex33_windows.py's four maps imported under /Game/RandomDungeon/List33/Windows, M_T33_Window
           made of them (its graph anew each run) and given to the generator (ForgeWindowMat33; the kits' meshes keep list 31's picture: rd.ForgeWindows33 0 shows it); then 869
  folk     on brokenspire (PR 6): the people of the wasteland's camps and villages (waste33_ue.py; SourceArt/list33/waste33.json); after 985 survivors,waste and 961 vendors
  forts    on brokenspire (PR 6): the scrap kit and the raiders' fort and the scavengers' camp five times as large (kit33_ue.py; forts33.json, forts33_places.json); then 951 windows, 869
  villages on brokenspire (PR 7): the wasteland village's gate and pieces (kit33_ue.py); after 985 villages; then 951 windows, 869
Nothing is deleted: a row already there is changed in place."""
import gc, json, os, sys
import unreal

HERE = os.path.dirname(os.path.abspath(__file__)); SA = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt"))
sys.path.insert(0, HERE)
MAPS = "/Game/RandomDungeon/Maps/"
REPORT = []


def P(*a): REPORT.append(" ".join(str(x) for x in a))


def js(*p): return json.load(open(os.path.join(SA, *p), encoding="utf-8"))


def level(name):
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    assert not les.is_in_play_in_editor(), "play runs"
    if ues.get_editor_world().get_path_name().split(".")[0] != MAPS + name: assert les.load_level(MAPS + name), name
    g = unreal.GameplayStatics.get_actor_of_class(ues.get_editor_world(), unreal.RDDungeonGenerator); assert g, name
    return les, g


def places():
    les, g = level("brokenspire"); marks = js("list33", "places33.json")["marks"]; a = list(g.get_editor_property("wild_scenery_kinds")); seen = set()
    art = {str(k) for k in g.get_editor_property("ui_art").keys()}
    for i, r in enumerate(a):
        nm = str(r.get_editor_property("name"))
        if nm not in marks: continue
        mark, reach = marks[nm]; seen.add(nm)
        r.set_editor_property("map_mark33", mark); r.set_editor_property("reach33", float(reach)); a[i] = r
    lost = sorted(set(marks) - seen); assert not lost, ("no such kinds on the level", lost)
    g.set_editor_property("wild_scenery_kinds", a)
    back = {str(r.get_editor_property("name")): str(r.get_editor_property("map_mark33")) for r in g.get_editor_property("wild_scenery_kinds")}
    assert all(back[k] == v[0] for k, v in marks.items()), "not kept"
    no = sorted({"wmap_" + v[0] for v in marks.values()} - art)
    P(f"places: {len(seen)} kinds marked" + (f"; NO PICTURE yet for {no} (887 symbols)" if no else ""))
    assert les.save_current_level(), "save"


W33 = "/Game/RandomDungeon/List33/Windows"


def windows():
    """M_T33_Window: behind the bars' mask two of six sheets (the packed maps' channels), laid by the piece's own metres, by custom data 0 (the building) and 1 (the piece), a single mesh's by its
    custom primitive data 0 and 1; soft, slow and with their mips, seen but no light in Lumen's scene (as list 31's glow)"""
    U = unreal; MEL = U.MaterialEditingLibrary; EAL = U.EditorAssetLibrary; AT = U.AssetToolsHelpers.get_asset_tools(); MP = U.MaterialProperty; ST = U.MaterialSamplerType; src = os.path.join(SA, "list33", "art33", "maps"); T = {}
    for n, srgb, wrap in (("T33_window_glass", False, False), ("T33_window_iron_D", True, False), ("T33_furnace_A", False, True), ("T33_furnace_B", False, True)):
        f = os.path.join(src, n + ".png"); assert os.path.exists(f), ("run blender_numpy/tex33_windows.py first", f)
        tk = U.AssetImportTask(); tk.filename = f; tk.destination_path = W33; tk.destination_name = n; tk.replace_existing = True; tk.automated = True; tk.save = False; AT.import_asset_tasks([tk]); t = U.load_asset(f"{W33}/{n}"); assert t, n
        t.set_editor_property("srgb", srgb); t.set_editor_property("compression_settings", U.TextureCompressionSettings.TC_DEFAULT if srgb else U.TextureCompressionSettings.TC_MASKS); a = U.TextureAddress.TA_WRAP if wrap else U.TextureAddress.TA_CLAMP; t.set_editor_property("address_x", a); t.set_editor_property("address_y", a); EAL.save_loaded_asset(t, False); T[n] = t
    p = W33 + "/M_T33_Window"; m = U.load_asset(p) if EAL.does_asset_exist(p) else AT.create_asset("M_T33_Window", W33, U.Material, U.MaterialFactoryNew()); MEL.delete_all_material_expressions(m); y = [0]
    def e(cls, **kw):
        y[0] += 60; x = MEL.create_material_expression(m, cls, -2400 + (y[0] % 1800), y[0] // 3)
        for k, v in kw.items(): x.set_editor_property(k, v)
        return x
    def join(a, b, pin="", out=""): assert MEL.connect_material_expressions(a, out, b, pin), (type(a).__name__, out, type(b).__name__, pin); return b
    def two(cls, a, b):
        x = e(cls)
        for v, pin, kk in ((a, "A", "const_a"), (b, "B", "const_b")):
            if isinstance(v, (int, float)): x.set_editor_property(kk, float(v))
            else: join(v, x, pin)
        return x
    mul = lambda a, b: two(U.MaterialExpressionMultiply, a, b); add = lambda a, b: two(U.MaterialExpressionAdd, a, b); sub_ = lambda a, b: two(U.MaterialExpressionSubtract, a, b); frac = lambda a: join(a, e(U.MaterialExpressionFrac)); floor = lambda a: join(a, e(U.MaterialExpressionFloor))
    def lerp(a, b, t):
        x = e(U.MaterialExpressionLinearInterpolate)
        for v, pin, kk in ((a, "A", "const_a"), (b, "B", "const_b"), (t, "Alpha", "const_alpha")):
            if isinstance(v, (int, float)): x.set_editor_property(kk, float(v))
            else: join(v, x, pin)
        return x
    def share(v, k, o=0.0): return frac(add(mul(v, k), o))                       # (a share of 0 to 1 of its own from a number)
    def ch(v, c): x = e(U.MaterialExpressionComponentMask, r=c == "r", g=c == "g", b=c == "b", a=False); return join(v, x)
    def pair(a, b): x = e(U.MaterialExpressionAppendVector); join(a, x, "A"); return join(b, x, "B")
    def smooth(v, lo, hi): return join(v, e(U.MaterialExpressionSmoothStep, const_min=lo, const_max=hi), "Value")
    def number(i):
        q = e(U.MaterialExpressionScalarParameter, parameter_name=("Building", "Piece")[i], default_value=0.37 + 0.21 * i); q.set_editor_property("use_custom_primitive_data", True); q.set_editor_property("primitive_data_index", i)
        return join(q, e(U.MaterialExpressionPerInstanceCustomData, data_index=i), "DefaultValue")
    N, V = number(0), number(1); time = e(U.MaterialExpressionTime)
    # (the place on the piece, in metres: along the wall whichever way it looks, and up)
    wp = e(U.MaterialExpressionWorldPosition); lp = e(U.MaterialExpressionTransformPosition, transform_source_type=U.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=U.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE); join(wp, lp)
    along = mul(add(ch(lp, "r"), ch(lp, "g")), 0.01); up = mul(ch(lp, "b"), -0.01)
    A = e(U.MaterialExpressionTextureObject, texture=T["T33_furnace_A"], sampler_type=ST.SAMPLERTYPE_MASKS); B = e(U.MaterialExpressionTextureObject, texture=T["T33_furnace_B"], sampler_type=ST.SAMPLERTYPE_MASKS)
    def is_(idx, k): return sub_(1.0, join(mul(join(sub_(idx, float(k)), e(U.MaterialExpressionAbs)), 4.0), e(U.MaterialExpressionSaturate)))
    def sheet(idx, uv):
        s = []
        for t in (A, B): x = e(U.MaterialExpressionTextureSample, sampler_type=ST.SAMPLERTYPE_MASKS); join(t, x, "TextureObject"); s.append(join(uv, x, "UVs"))
        o = None
        for k in range(6): q = e(U.MaterialExpressionMultiply); MEL.connect_material_expressions(s[k // 3], "RGB"[k % 3], q, "A"); join(is_(idx, k), q, "B"); o = q if o is None else add(o, q)
        return o
    # (the building's: which two sheets, never the same; how large they lie, one the other way round; the drift, under 4 cm/s)
    i1 = floor(mul(N, 5.999)); six = e(U.MaterialExpressionFmod); join(add(i1, add(1.0, floor(mul(share(N, 7.31), 4.999)))), six, "A"); join(e(U.MaterialExpressionConstant, r=6.0), six, "B")
    s1 = lerp(0.30, 0.52, share(N, 3.17)); s2 = lerp(0.42, 0.70, share(N, 5.93)); turn = sub_(mul(floor(mul(share(N, 11.7), 1.999)), 2.0), 1.0); dr = lerp(-0.035, 0.035, share(N, 13.3)); ri = lerp(0.010, 0.038, share(N, 17.9))
    uv1 = pair(add(mul(mul(add(along, mul(time, dr)), s1), turn), mul(share(N, 23.1), 1.0)), add(mul(add(up, mul(time, ri)), s1), add(share(N, 29.3), share(V, 3.7))))
    uv2 = pair(add(mul(mul(sub_(along, mul(time, dr)), s2), mul(turn, -1.0)), add(share(N, 31.7), share(V, 5.3))), add(mul(add(up, mul(time, mul(ri, 0.6))), s2), share(N, 37.1)))
    L1, L2 = sheet(i1, uv1), sheet(six, uv2); mix = lerp(0.18, 0.5, share(N, 41.3)); raw = lerp(L1, L2, mix); raw = join(add(mul(sub_(raw, 0.36), 1.35), 0.36), e(U.MaterialExpressionSaturate))
    pw = e(U.MaterialExpressionPower); join(raw, pw, "Base"); join(lerp(0.70, 1.35, share(N, 43.9)), pw, "Exp")
    # (brighter toward the sill, as the picture was; its swell; a share of the windows banked low)
    tc = e(U.MaterialExpressionTextureCoordinate); hi = lerp(0.5, 1.12, smooth(ch(tc, "g"), 0.05, 0.75)); w = mul(time, lerp(0.083, 0.166, share(N, 47.7))); sn = join(add(w, N), e(U.MaterialExpressionSine)); swell = add(1.0, mul(sn, lerp(0.03, 0.11, share(N, 53.3))))
    low = lerp(1.0, 0.55, smooth(sub_(share(V, 61.7), sub_(1.0, mul(share(N, 59.1), 0.25))), 0.0, 0.004)); br = mul(lerp(0.98, 1.34, share(N, 67.3)), low); light = mul(mul(pw, hi), mul(swell, br))
    glass = e(U.MaterialExpressionTextureSample, texture=T["T33_window_glass"], sampler_type=ST.SAMPLERTYPE_MASKS); iron = e(U.MaterialExpressionTextureSample, texture=T["T33_window_iron_D"], sampler_type=ST.SAMPLERTYPE_COLOR); gl = e(U.MaterialExpressionMultiply); MEL.connect_material_expressions(glass, "R", gl, "A"); gl.set_editor_property("const_b", 1.0)
    ember = e(U.MaterialExpressionConstant3Vector, constant=U.LinearColor(1.0, 0.135, 0.012, 1)); amber = e(U.MaterialExpressionConstant3Vector, constant=U.LinearColor(1.0, 0.27, 0.045, 1)); hue = lerp(ember, amber, join(add(mul(share(N, 71.9), 0.75), mul(raw, 0.35)), e(U.MaterialExpressionSaturate)))
    fire = mul(mul(hue, light), gl); bc = e(U.MaterialExpressionAdd); MEL.connect_material_expressions(iron, "RGB", bc, "A"); join(mul(fire, 0.35), bc, "B"); MEL.connect_material_property(bc, "", MP.MP_BASE_COLOR)
    # (the floor under which it is smoke and no light: list 31's picture had a third of its glass dark)
    g = e(U.MaterialExpressionScalarParameter, parameter_name="Glow", default_value=2.6); em = mul(mul(fire, smooth(light, 0.10, 0.42)), g)
    gi = e(U.MaterialExpressionGIReplace); z = e(U.MaterialExpressionConstant3Vector, constant=U.LinearColor(0, 0, 0, 1)); MEL.connect_material_expressions(em, "", gi, "Default"); MEL.connect_material_expressions(z, "", gi, "DynamicIndirect"); assert MEL.connect_material_property(gi, "", MP.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(lerp(0.85, 0.38, gl), "", MP.MP_ROUGHNESS)
    for u in ("MATUSAGE_INSTANCED_STATIC_MESHES", "MATUSAGE_NANITE"): MEL.set_material_usage(m, getattr(U.MaterialUsage, u))
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False); st = MEL.get_statistics(m); P("windows: M_T33_Window", st.num_pixel_shader_instructions, "instructions,", st.num_pixel_texture_samples, "samples")
    les, gen = level("brokenspire"); gen.set_editor_property("forge_window_mat33", m); assert les.save_current_level(), "save"


def _of(module, part):
    import importlib
    def run(v=""):
        m = importlib.reload(importlib.import_module(module)); return getattr(m, part)(P, level, v) if part != "run" else m.run(P, level)
    return run


PARTS = {"places": places, "windows": windows, "folk": _of("waste33_ue", "run"), "forts": _of("kit33_ue", "forts"), "villages": _of("kit33_ue", "villages")}
if __name__ == "__main__":
    want = [x for a in sys.argv[1:] for x in a.split(",") if x]
    assert want, "986_improvements33.py <part>: " + ", ".join(PARTS)
    for w in want:
        k, _, v = w.partition("="); assert k in PARTS, w
        PARTS[k](v) if v else PARTS[k]()
        gc.collect()
    print("\n".join(REPORT))

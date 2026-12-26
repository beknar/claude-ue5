"""985 steppes and 985 waste: the list of 2026-12-25, PRs 8, 9 and 11: the places of the dinosaur steppes and the wasteland on brokenspire (SourceArt/list32/places32.json).
Its kits imported (steppesart32.json, wasteart32.json: blender_numpy/steppesart32.py, wasteart32.py) into /Game/RandomDungeon/List32/Places, their pieces into WildPieces as
p32_<Name>#<n> and plant32_<Name>#<n>, the decals' materials into WildSceneryMats, the kinds after 926's own in WildSceneryKinds, the wasteland's traders (copies of
Heaven's keepers) among the townsfolk, the tumbleweed and the heat haze on the generator.
Run it after 985 plants, wastefoes, survivors, dinofoes and things, and again after 926 scenery and 961 vendors; then 927 collide, 944 nanite_wild, 869. `=again` imports anew."""
import os, sys, unreal
import foes32_ue as F
eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
DIR = F.ROOT + "/Places"
NOT_SOLID = ("TarSurface", "TarPit", "TarBubble", "Pole_Down")


def plain(name, domain=None):
    p = f"{DIR}/{name}"
    if eal.does_asset_exist(p): return unreal.load_asset(p), False
    m = AT.create_asset(name, DIR, unreal.Material, unreal.MaterialFactoryNew())
    if domain is not None: m.set_editor_property("material_domain", domain)
    return m, True


def decal(name, tex, src, again):
    """a decal of a picture with alpha (its earth's colour, normal): the prints and cracks32_tex.py's dried mud"""
    m, new = plain("M_D32_" + name, unreal.MaterialDomain.MD_DEFERRED_DECAL)
    if not new and not again: return m
    MEL.delete_all_material_expressions(m); m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT); E = lambda c, x, y: MEL.create_material_expression(m, c, x, y); MP = unreal.MaterialProperty
    d = E(unreal.MaterialExpressionTextureSample, -700, 0); d.texture = F.texture(os.path.join(src, tex + "_D.png"), DIR + "/Tex", "D", again); n = E(unreal.MaterialExpressionTextureSample, -700, 300)
    n.texture = F.texture(os.path.join(src, tex + "_N.png"), DIR + "/Tex", "N", again); n.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL; r = E(unreal.MaterialExpressionConstant, -300, 600); r.r = 0.9
    k = E(unreal.MaterialExpressionMultiply, -300, 0); k.set_editor_property("const_b", 0.42 if name.startswith("print") else 1.0); MEL.connect_material_expressions(d, "RGB", k, "A")          # (a print is darker than the ground round it: at the picture's own colour it was not seen)
    MEL.connect_material_property(k, "", MP.MP_BASE_COLOR); MEL.connect_material_property(d, "A", MP.MP_OPACITY); MEL.connect_material_property(n, "RGB", MP.MP_NORMAL); MEL.connect_material_property(r, "", MP.MP_ROUGHNESS)
    MEL.recompile_material(m); eal.save_loaded_asset(m, False); return m


def haze(again):
    """the heat haze: the far view near the ground wavered: a post material (Strength 0 to 1): the scene's colour read a little aside by two noises rising, by the depth (60 to 400 m) and only below the horizon's 8 degrees"""
    m, new = plain("M_P32_HeatHaze", unreal.MaterialDomain.MD_POST_PROCESS)
    if not new and not again: return m
    MEL.delete_all_material_expressions(m); m.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_BLOOM if hasattr(unreal.BlendableLocation, "BL_SCENE_COLOR_BEFORE_BLOOM") else unreal.BlendableLocation.BL_BEFORE_TONEMAPPING)
    E = lambda c, x, y: MEL.create_material_expression(m, c, x, y); c = E(unreal.MaterialExpressionCustom, -400, 0)
    c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3); c.set_editor_property("description", "haze")
    ins = []
    for nm in ("Uv", "Depth", "Time", "Strength", "Ray", "Scene"): i = unreal.CustomInput(); i.set_editor_property("input_name", nm); ins.append(i)
    c.set_editor_property("inputs", ins)
    c.set_editor_property("code", "float f = saturate((Depth - 6000.0) / 34000.0) * saturate((0.14 - Ray.z) / 0.10) * saturate((Ray.z + 0.30) / 0.15) * Strength;\n"
        "float2 q = Uv * float2(90.0, 60.0);\nfloat a = sin(q.y * 6.0 + Time * 5.0 + sin(q.x * 2.1 + Time * 0.8) * 1.7) + 0.6 * sin(q.y * 11.0 + Time * 8.3 + q.x * 3.1);\n"
        "float2 o = float2(a * 0.0011, a * 0.0005) * f;\nreturn SceneTextureLookup(ViewportUVToSceneTextureUV(Uv + o, 14), 14, false).rgb;")
    uv = E(unreal.MaterialExpressionScreenPosition, -900, -200); dp = E(unreal.MaterialExpressionSceneDepth, -900, 0); tm = E(unreal.MaterialExpressionTime, -900, 120); st = E(unreal.MaterialExpressionScalarParameter, -900, 240); st.set_editor_property("parameter_name", "Strength"); st.set_editor_property("default_value", 0.0)
    cv = E(unreal.MaterialExpressionCameraVectorWS, -1100, 360); ng = E(unreal.MaterialExpressionMultiply, -900, 360); ng.set_editor_property("const_b", -1.0); MEL.connect_material_expressions(cv, "", ng, "A")
    # (a scene texture node, so the pass binds the picture the lookup reads)
    sc = E(unreal.MaterialExpressionSceneTexture, -900, 520); sc.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    assert MEL.connect_material_expressions(uv, "ViewportUV", c, "Uv") and MEL.connect_material_expressions(dp, "", c, "Depth") and MEL.connect_material_expressions(tm, "", c, "Time") and MEL.connect_material_expressions(st, "", c, "Strength") and MEL.connect_material_expressions(ng, "", c, "Ray") and MEL.connect_material_expressions(sc, "Color", c, "Scene"), "haze"
    assert MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR); MEL.recompile_material(m); eal.save_loaded_asset(m, False); return m


def kit(js, again):
    """{piece: mesh}: the kit's FBX, each slot its material from the maps its json names"""
    J = F.jread(js); out = {}; mis = {}; miss = []
    for n, v in J["pieces"].items():
        f = os.path.join(F.ART, "kits", "places", os.path.basename(v["fbx"]))
        if not os.path.exists(f): miss.append(n); continue
        short = n.split("_", 2)[-1]; m = F.static(f, DIR, n, again, solid=short not in NOT_SOLID)
        def mi(slot):
            s = str(slot).split(".")[0].replace("M_", "", 1) if str(slot).startswith("M_") else str(slot)
            if s not in mis:
                tar = "Tar" in s and "Surface" in s; nums = dict(RoughMin=0.05) if tar else {}
                mis[s] = F.material(s, DIR, os.path.join(F.ART, "tex", "places"), "T_" + s, cut=any(k in s for k in ("Cut", "Weed", "Tumble", "Leaf")), again=again, **nums)
            return mis[s]
        F.dress(m, mi); out[short] = m
    return out, miss, J


def run(P, level, which, again=""):
    J = F.jread("places32.json"); biome = {"steppes": "dinosaur steppes", "waste": "wasteland"}[which]; kinds = [k for k in J["kinds"] if biome in k["biomes"]]
    meshes, miss, _ = kit("steppesart32.json" if which == "steppes" else "wasteart32.json", bool(again)); src = os.path.join(F.ART, "tex", "places")
    dec = {n: decal(n, t, src, bool(again)) for n, t in J["decals"].items() if t.startswith("T_W32" if which == "waste" else "T_S32")}
    hz = haze(bool(again)) if which == "waste" else None
    les, g = level("brokenspire"); wp = g.get_editor_property("wild_pieces")
    # ---- the pieces: a name's letters (_A, _B) numbers of one group and the group by itself
    for n, m in meshes.items():
        for k in [k for k in wp.keys() if str(k) == f"p32_{n}#1"]: wp.pop(k)
        wp[unreal.Name(f"p32_{n}#1")] = m
    groups = {}
    for n in meshes:
        b = n.rsplit("_", 1)
        if len(b) == 2 and len(b[1]) == 1: groups.setdefault(b[0], []).append(n)
    for b, ns in groups.items():
        for i, n in enumerate(sorted(ns)): wp[unreal.Name(f"p32_{b}#{i + 1}")] = meshes[n]
    for n, ps in J["plants"].items():
        for i, p in enumerate(ps): wp[unreal.Name(f"plant32_{n}#{i + 1}")] = F.need(p)
    g.set_editor_property("wild_pieces", wp); table = [str(k) for k in wp.keys()]
    mats = g.get_editor_property("wild_scenery_mats")
    for n, m in dec.items(): mats[unreal.Name("m13_" + n)] = m
    g.set_editor_property("wild_scenery_mats", mats); fx = {str(k) for k in g.get_editor_property("wild_scenery_fx").keys()}; items = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}; mon = [str(m.get_editor_property("name")) for m in g.get_editor_property("monsters")]
    # ---- the people who trade
    if which == "waste":
        tf = list(g.get_editor_property("townsfolk")); by = {str(t.get_editor_property("name")): t for t in tf}; new = []
        for e in J["folk"]:
            like = by.get(e["like"]); assert like, ("no townsfolk", e["like"], "(961 vendors)"); d = unreal.RDTownsfolkDef(); d.import_text(like.export_text())
            d.set_editor_property("name", e["name"]); d.set_editor_property("town", "Wastes32"); d.set_editor_property("title", e["title"]); d.set_editor_property("calling", "of the wasteland"); d.set_editor_property("count", 0); new.append(d)
        names = {e["name"] for e in J["folk"]}; g.set_editor_property("townsfolk", [t for t in tf if str(t.get_editor_property("name")) not in names] + new)
        if "Tumbleweed" in meshes: g.set_editor_property("tumbleweed_mesh32", meshes["Tumbleweed"])
        g.set_editor_property("heat_haze_material32", hz)
    folk = [str(t.get_editor_property("name")) for t in g.get_editor_property("townsfolk")]
    # ---- the kinds; what a part names must be there
    out = []; dropped = []; kv = lambda l: dict(x.split("=", 1) for x in l.split(";") if "=" in x)
    for K in kinds:
        parts = []
        for l in K["parts"]:
            q = kv(l); ok = ("p" not in q or any(t.startswith(q["p"]) for t in table)) and ("fx" not in q or "f13_" + q["fx"] in fx) and ("decal" not in q or q["decal"] in dec)
            if ok: parts.append(l)
            else: dropped.append(f"{K['name']}: {q.get('p') or q.get('fx') or q.get('decal')}")
        for t in [t for u in K.get("uses", []) for t in kv(u).get("things", "").split(",") if t] + [t for t in K.get("loot", "").split(";") if t]:
            t = t.split("|")[0]; assert t.startswith("@") or t in items, (K["name"], "no item", t, "(985 things first)")
        for w in [w for w in K.get("keepers", "").split("+") if w] + [kv(u)["spawn"].split(":")[0] for u in K.get("uses", []) if "spawn" in kv(u)]: assert any(m.startswith(w) for m in mon), (K["name"], "no monster", w)
        for f in K.get("folk", []): assert any(n.startswith(f.split("|")[0]) for n in folk), (K["name"], "no townsfolk", f[:20])
        k = unreal.RDWildSceneryKind(); S = k.set_editor_property
        for a in ("name", "title", "text", "biomes"): S(a, K[a])
        S("weight", float(K.get("weight", 1))); S("parts", parts); S("loot", K.get("loot", "")); S("guards", int(K.get("guards", 0))); S("place", K.get("place", "")); S("need_water", K.get("need_water", "")); S("uses", K.get("uses", [])); S("hazards", K.get("hazards", []))
        S("ambush_r", float(K.get("ambush_r", 0))); S("folk", K.get("folk", [])); S("keepers", K.get("keepers", "")); S("herd", K.get("herd", "")); out.append(k)
    assert not miss and not dropped, ("a place without its parts: pieces with no FBX", miss, "parts with nothing of that name (924 sites, 926 scenery, 978 ash first)", sorted(set(dropped)))
    mine = {k["name"] for k in kinds}; have = [k for k in g.get_editor_property("wild_scenery_kinds") if str(k.get_editor_property("name")) not in mine]
    g.set_editor_property("wild_scenery_kinds", have + out); g.modify(); assert les.save_current_level()
    P(f"{which}: {len(meshes)} pieces, {len(out)} kinds of places after {len(have)}, {len(dec)} decals"); P("every part laid")
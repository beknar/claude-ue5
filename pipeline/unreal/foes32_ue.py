"""foes32_ue: what 985's monsters share (the list of 2026-12-25: 985 dinofoes, wastefoes, survivors, junkcars). Imported, not run.
  textures / material   a kit's painted maps <prefix>_D, _N (OpenGL's green), _ORM, _E and an instance a slot on two parents: M_F32, and M_F32_Cut for
                        what is cut by its picture's alpha and seen from both sides (feathers, rags, flags)
  skinned               a skeletal FBX over what is there, its takes checked against Blender's lengths before they take the old clips' place
  static                a static FBX
  monster               an FRDMonsterDef from a kind's row and its Blender record: the capsule, the clips' own ground speeds, each blow's moment, its body's
                        balls; wild only (tier 0, weight 0, out of every band: the herds and the wild foes' table lay it)
  upsert                rows by name into a generator's table, in place or at its end
  sounds                sound sets converted by blender_numpy/rdc_sound_prep.py"""
import gc, json, os
import unreal

HERE = os.path.dirname(os.path.abspath(__file__)); SA = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt")); ART = os.path.join(SA, "list32")
ROOT = "/Game/RandomDungeon/List32"; SCRATCH = "/Game/RandomLevel/Test/rl_scratch"
eal = unreal.EditorAssetLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); MEL = unreal.MaterialEditingLibrary; MP = unreal.MaterialProperty


def load(p): return unreal.load_asset(p) if eal.does_asset_exist(p) else None


def need(p):
    a = load(p); assert a, ("not in the project", p); return a


def jread(*p): return json.load(open(os.path.join(ART, *p), encoding="utf-8"))


# ------------------------------------------------------------------------------------------------ pictures and materials
def texture(f, dest, k, again=False):
    nm = os.path.splitext(os.path.basename(f))[0]; p = f"{dest}/{nm}"; t = load(p)
    if t and not again: return t
    tk = unreal.AssetImportTask(); tk.filename = f; tk.destination_path = dest; tk.destination_name = nm; tk.replace_existing = True; tk.automated = True; tk.save = False
    AT.import_asset_tasks([tk]); t = load(p); assert t, ("not imported", f); C = unreal.TextureCompressionSettings
    t.set_editor_property("srgb", k in ("D", "E")); t.set_editor_property("compression_settings", {"N": C.TC_NORMALMAP, "ORM": C.TC_MASKS}.get(k, C.TC_DEFAULT))
    if k == "N": t.set_editor_property("flip_green_channel", True)
    eal.save_loaded_asset(t, False); return t


def parent(cut):
    name = "M_F32_Cut" if cut else "M_F32"; p = f"{ROOT}/Foes/{name}"; m = load(p)
    if m: return m
    U = unreal; ST = U.MaterialSamplerType; m = AT.create_asset(name, ROOT + "/Foes", U.Material, U.MaterialFactoryNew())
    if cut: m.set_editor_property("blend_mode", U.BlendMode.BLEND_MASKED); m.set_editor_property("two_sided", True); m.set_editor_property("opacity_mask_clip_value", 0.33)
    def e(c, x, y, **k):
        n = MEL.create_material_expression(m, c, x, y)
        for a, b in k.items(): n.set_editor_property(a, b)
        return n
    def link(a, o, b, i): assert MEL.connect_material_expressions(a, o, b, i), (name, i)
    uv = e(U.MaterialExpressionTextureCoordinate, -1250, 0); til = e(U.MaterialExpressionScalarParameter, -1250, 120, parameter_name="Tile", default_value=1.0); mu = e(U.MaterialExpressionMultiply, -1080, 40); link(uv, "", mu, "A"); link(til, "", mu, "B"); S = {}
    for i, (k, t, st) in enumerate((("D", "/Engine/EngineResources/DefaultTexture", ST.SAMPLERTYPE_COLOR), ("N", "/Engine/EngineMaterials/DefaultNormal", ST.SAMPLERTYPE_NORMAL),
                                    ("ORM", "/Engine/EngineMaterials/DefaultWhiteGrid_Low" , ST.SAMPLERTYPE_COLOR), ("E", "/Engine/EngineResources/Black", ST.SAMPLERTYPE_COLOR))):
        if k == "ORM": t = FIRST_ORM[0]; st = ST.SAMPLERTYPE_MASKS
        S[k] = e(U.MaterialExpressionTextureSampleParameter2D, -860, i * 280, parameter_name=k, texture=t if not isinstance(t, str) else unreal.load_asset(t), sampler_type=st); link(mu, "", S[k], "UVs")
    tint = e(U.MaterialExpressionVectorParameter, -860, -240, parameter_name="Tint", default_value=U.LinearColor(1, 1, 1, 1)); c = e(U.MaterialExpressionMultiply, -520, -60); link(S["D"], "RGB", c, "A"); link(tint, "", c, "B")
    MEL.connect_material_property(c, "", MP.MP_BASE_COLOR); MEL.connect_material_property(S["N"], "RGB", MP.MP_NORMAL); MEL.connect_material_property(S["ORM"], "R", MP.MP_AMBIENT_OCCLUSION); MEL.connect_material_property(S["ORM"], "B", MP.MP_METALLIC)
    rm = e(U.MaterialExpressionScalarParameter, -680, 640, parameter_name="RoughMin", default_value=0.34); mx = e(U.MaterialExpressionMax, -520, 560); link(S["ORM"], "G", mx, "A"); link(rm, "", mx, "B"); MEL.connect_material_property(mx, "", MP.MP_ROUGHNESS)
    gl = e(U.MaterialExpressionScalarParameter, -680, 960, parameter_name="Glow", default_value=0.0); em = e(U.MaterialExpressionMultiply, -520, 860); link(S["E"], "RGB", em, "A"); link(gl, "", em, "B"); MEL.connect_material_property(em, "", MP.MP_EMISSIVE_COLOR)
    if cut: MEL.connect_material_property(S["D"], "A", MP.MP_OPACITY_MASK)
    for us in ("SKELETAL_MESH", "NANITE", "INSTANCED_STATIC_MESHES"): MEL.set_material_usage(m, getattr(U.MaterialUsage, "MATUSAGE_" + us))
    MEL.recompile_material(m); eal.save_loaded_asset(m, False); return m


FIRST_ORM = [None]


def material(name, folder, src, prefix, cut=False, again=False, **nums):
    """MI_<name> in the folder from src/<prefix>_D.png and its fellows; nums: Tile, Glow, RoughMin; Tint a tuple"""
    T = {k: texture(os.path.join(src, f"{prefix}_{k}.png"), folder + "/Tex", k, again) for k in ("D", "N", "ORM", "E") if os.path.exists(os.path.join(src, f"{prefix}_{k}.png"))}
    assert "D" in T and "N" in T and "ORM" in T, ("no pictures", src, prefix, sorted(T)); FIRST_ORM[0] = FIRST_ORM[0] or T["ORM"]
    p = f"{folder}/MI_{name}"; mi = load(p) or AT.create_asset("MI_" + name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent(cut))
    for k, t in T.items(): MEL.set_material_instance_texture_parameter_value(mi, k, t)
    if "E" in T and "Glow" not in nums: nums["Glow"] = 2.0
    for k, v in nums.items():
        if k == "Tint": MEL.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v, 1.0))
        else: MEL.set_material_instance_scalar_parameter_value(mi, k, float(v))
    MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False); return mi


# ------------------------------------------------------------------------------------------------ meshes and clips
def obj_gc(): gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")


def scratch():
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not w.get_path_name().startswith(SCRATCH + "."): w = None; gc.collect(); assert unreal.EditorLoadingAndSavingUtils.load_map(SCRATCH), ("not loaded", SCRATCH)
    obj_gc()


def path_of(p): return str(p).split(".")[0]


def _task(f, dest, name, opts):
    t = unreal.AssetImportTask(); t.filename = f; t.destination_path = dest; t.automated = True; t.replace_existing = True; t.save = True; t.options = opts
    if name: t.destination_name = name
    AT.import_asset_tasks([t])


def _options(mesh_too, skeleton=None):
    o = unreal.FbxImportUI(); o.set_editor_property("import_mesh", mesh_too); o.set_editor_property("import_as_skeletal", True)
    o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH if mesh_too else unreal.FBXImportType.FBXIT_ANIMATION)
    o.set_editor_property("import_animations", not mesh_too); o.set_editor_property("import_materials", False); o.set_editor_property("import_textures", False)
    if skeleton: o.set_editor_property("skeleton", skeleton)
    if mesh_too: d = o.skeletal_mesh_import_data; d.set_editor_property("update_skeleton_reference_pose", True); d.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
    return o


def skinned(f, folder, kind, clips, again=False):
    """(the mesh, {clip: sequence}); clips: {name: seconds} as Blender made them. Nothing is imported when all is there"""
    def there():
        a = [unreal.load_asset(path_of(p)) for p in eal.list_assets(folder, recursive=False)] if eal.does_directory_exist(folder) else []
        return next((x for x in a if isinstance(x, unreal.SkeletalMesh)), None), {x.get_name().split("_")[-1]: x for x in a if isinstance(x, unreal.AnimSequence)}
    mesh, seqs = there()
    if mesh and set(clips) <= set(seqs) and not again: return mesh, seqs
    seqs = None; assert os.path.exists(f), ("no FBX: run its Blender script first", f)
    if not eal.does_directory_exist(folder): eal.make_directory(folder)
    _task(f, folder, None, _options(True)); mesh, _ = there(); assert mesh, ("no skeletal mesh came from", f); tmp = folder + "/_takes"
    if eal.does_directory_exist(tmp): eal.delete_directory(tmp)
    _task(f, tmp, None, _options(False, mesh.get_editor_property("skeleton"))); mesh = None; new = {}; bad = []
    for p in eal.list_assets(tmp, recursive=True):
        x = unreal.load_asset(path_of(p)); k = x.get_name().split("_")[-1] if isinstance(x, unreal.AnimSequence) else None
        if k in clips:
            new[k] = path_of(p)
            if abs(x.get_play_length() - clips[k]) > 1.0 / 30.0 + 0.005: bad.append(f"{k} {x.get_play_length():.3f} s for {clips[k]:.3f}")
        x = None
    bad += [k + " missing" for k in clips if k not in new]
    if bad: eal.delete_directory(tmp); raise RuntimeError(f"{kind}'s takes did not import as Blender built them ({bad}): its old clips are left")
    old = [path_of(p) for p in eal.list_assets(folder, recursive=False) if str(eal.find_asset_data(path_of(p)).asset_class_path.asset_name) == "AnimSequence"]
    if old:
        scratch()
        for p in old: assert eal.delete_asset(p), ("still held", p)
    for k, p in new.items(): assert eal.rename_asset(p, f"{folder}/AS_{kind}_{k}"), ("not renamed", p)
    eal.delete_directory(tmp); mesh, seqs = there()
    for k, s in seqs.items():
        L = clips[k]; s.set_editor_property("rate_scale", s.get_play_length() / L if abs(s.get_play_length() - L) > 0.002 else 1.0)          # (sampled at 30 a second: played at Blender's length)
        s.set_editor_property("enable_root_motion", False); eal.save_loaded_asset(s, False)
    return mesh, seqs


def dress(mesh, mi_of):
    """each slot its material: mi_of(slot's name)"""
    sk = isinstance(mesh, unreal.SkeletalMesh); ms = list(mesh.get_editor_property("materials" if sk else "static_materials"))
    for i, s in enumerate(ms):
        n = str(s.get_editor_property("material_slot_name")).split(".")[0]; mi = mi_of(n); assert mi, (mesh.get_name(), "no material for the slot", n)
        if sk: s.set_editor_property("material_interface", mi); ms[i] = s
        elif mesh.get_material(i) != mi: mesh.set_material(i, mi)
    if sk: mesh.modify(); mesh.set_editor_property("materials", ms)
    eal.save_loaded_asset(mesh, False)


def static(f, folder, name, again=False, solid=True):
    p = f"{folder}/{name}"; m = load(p)
    if m and not again: return m
    assert os.path.exists(f), ("no FBX", f); o = unreal.FbxImportUI(); o.import_mesh = True; o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False; d = o.static_mesh_import_data
    d.combine_meshes = True; d.auto_generate_collision = False; d.generate_lightmap_u_vs = False; d.build_nanite = True; _task(f, folder, name, o); m = load(p); assert m, ("not imported", f)
    if solid: m.get_editor_property("body_setup").set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    eal.save_loaded_asset(m, False); return m


# ------------------------------------------------------------------------------------------------ a pack's body and clips, measured (as 980 measures them)
APE = unreal.AnimPoseExtensions; WORLD = unreal.AnimPoseSpaces.WORLD


def _track(a, n, bones=None):
    o = unreal.AnimPoseEvaluationOptions(); L = a.get_play_length(); ps = [APE.get_anim_pose_at_time(a, L * i / n, o) for i in range(n + 1)]; nm = [str(b) for b in APE.get_bone_names(ps[0])]
    bones = [b for b in nm if bones is None or bones(b)]; return L, bones, [[APE.get_bone_pose(p, b, WORLD).translation for b in bones] for p in ps]


def clip_speed(a):
    """a walk's ground speed (cm/s): its feet while they are planted, less the root's own way (the mannequin's walks carry it: their planted feet stand still)"""
    L, bs, t = _track(a, 60, lambda b: any(k in b.lower() for k in ("foot", "toe", "ball")) and "ik_" not in b.lower()); sp = []
    _, rb, rt = _track(a, 60, lambda b: b.lower() == "root")
    if rb: t = [[v - unreal.Vector(rt[i][0].x, rt[i][0].y, 0) for v in p] for i, p in enumerate(t)]
    for j in range(len(bs)):
        z = min(p[j].z for p in t)
        sp += [((t[i + 1][j].x - t[i][j].x) ** 2 + (t[i + 1][j].y - t[i][j].y) ** 2) ** 0.5 / (L / 60) for i in range(60) if t[i][j].z < z + 4 and t[i + 1][j].z < z + 4]
    sp = sorted(s for s in sp if s > 5); return sp[len(sp) // 2] if sp else None


def blow_time(a):
    """when its fastest bone is fastest"""
    n = 30; L, bs, t = _track(a, n); sp = [max((t[k + 1][j] - t[k][j]).length() for j in range(len(bs))) for k in range(n)]; sm = [sum(sp[max(0, k - 1):k + 2]) / len(sp[max(0, k - 1):k + 2]) for k in range(n)]
    return min(max(L * (max(range(n), key=lambda i: sm[i]) + 0.5) / n, 0.15), L - 0.1)


def pack_body(e):
    """(mesh, {clip name: sequence}, measures, share of the clips' bones found on the body) of a kind made from a pack: e["mesh"], e["pack_clips"] {name: path}"""
    m = need(e["mesh"]); s = m.get_editor_property("skeleton"); o = unreal.AnimPoseEvaluationOptions(); q = {k: need(p) for k, p in e["pack_clips"].items()}; share = 1.0
    mine = {str(b) for b in APE.get_bone_names(APE.get_reference_pose(s))}
    for a in q.values():
        k = a.get_editor_property("skeleton")
        if k == s: continue
        th = {str(b) for b in APE.get_bone_names(APE.get_anim_pose_at_time(a, 0.0, o))}; share = min(share, len(th & mine) / max(1, len(th)))
        assert share >= 0.8, (e["name"], "its skeleton has", round(share, 2), "of the bones of", a.get_name())
        if not any(x == k for x in s.get_editor_property("compatible_skeletons")): s.add_compatible_skeleton(k); eal.save_loaded_asset(s, False)
    c = e["clips"]; b = m.get_bounds(); sc = float(e.get("scale", 1.0)); R = {"walk": clip_speed(q[c["walk"]]) or 90.0, "hits": {a: blow_time(q[a]) for a in c["attacks"]}, "low": (b.origin.z - b.box_extent.z) * sc, "height": b.box_extent.z * 2 * sc}
    if c.get("run"): R["run"] = clip_speed(q[c["run"]]) or R["walk"] * 2.2
    return m, q, R, share


# ------------------------------------------------------------------------------------------------ the tables
def dmg(n): return getattr(unreal.RDDamageType, n.upper()) if n else unreal.RDDamageType.NONE


def V(a): return unreal.Vector(*[float(x) for x in a])


def monster(e, mesh, seqs, R):
    """e: a kind's row (name, title, clips by use, hp, dmg, radius, half_height, speeds, sound, blow...); R: {"walk": cm/s, "run": cm/s, "hits": {clip: seconds}}"""
    d = unreal.RDMonsterDef(); S = d.set_editor_property; c = e["clips"]; sc = float(e.get("scale", 1.0)); hh = float(e["half_height"]); g = lambda k: seqs[c[k]] if c.get(k) else None
    S("name", e["name"]); S("title", e["title"]); S("mesh", mesh); S("idle", g("idle")); S("walk", g("walk")); S("get_hit", g("hit")); S("death", g("death"))
    S("scale", sc); S("mesh_yaw", 0.0); S("mesh_z", -hh); S("capsule_radius", float(e["radius"])); S("capsule_half_height", hh)
    S("walk_clip_speed", float(R["walk"]) * sc); S("walk_speed", float(e.get("walk_speed", R["walk"] * sc)))
    if c.get("run"): S("run", g("run")); S("run_clip_speed", float(R["run"]) * sc); S("run_speed", float(e.get("run_speed", R["run"] * sc)))
    S("attacks", [seqs[a] for a in c.get("attacks", [])]); S("hit_times", [float(R["hits"][a]) for a in c.get("attacks", [])])
    if e.get("attack_yaws"): S("attack_yaws", [float(x) for x in e["attack_yaws"]]); S("attack_arcs", [float(x) for x in e["attack_arcs"]])
    S("health_factor", float(e["hp"])); S("damage_factor", float(e["dmg"])); S("reach", float(e.get("reach", 110.0))); S("attack_interval", float(e.get("interval", 1.9)))
    S("sound_set", e["sound"]); S("step_length", float(e.get("step", 90.0))); S("tier", 0); S("weight", 0.0); S("wild_tier_min", 99); S("wild_tier_max", 99); S("ability", getattr(unreal.RDMonsterAbility, e.get("ability", "none").upper()))
    S("turn_rate", float(e.get("turn", 0.0))); S("leash", float(e.get("leash_m", 0.0)) * 100.0); S("flees", bool(e.get("flees", False)))
    S("rests", [seqs[r] for r in c.get("rests", [])]); S("roar_clip", g("roar"))
    if e.get("body"): S("body_bones", [unreal.Name(b) for b, _ in e["body"]]); S("body_radii", [float(r) for _, r in e["body"]])
    if e.get("side"): S("side", e["side"]); S("foes", [unreal.Name(x) for x in e.get("foes", [])]); S("side_sight", float(e.get("side_sight_m", 35)) * 100.0); S("side_blow", float(e.get("side_blow", 1.0)))
    S("blow_type", dmg(e["blow"])); S("shot_type", dmg(e.get("shot", {}).get("type"))); rs = []
    for t, share, rule, *_ in e.get("resists", []):
        r = unreal.RDResist29(); r.set_editor_property("type", dmg(t)); r.set_editor_property("share", float(share)); r.set_editor_property("rule", getattr(unreal.RDResistRule29, {"Fixed": "FIXED", "Tier": "TIER", "HighTier": "HIGH_TIER"}[rule])); rs.append(r)
    S("resists29", rs); q = e.get("shot"); S("shoots", bool(q))
    if q:
        for k, v in (("ranged_range", q["range"]), ("ranged_min", q["min"]), ("ranged_damage", q["share"]), ("ranged_cooldown", q["cooldown"]), ("ranged_speed", q["speed"]), ("ranged_fx_scale", q.get("scale", 1.0)), ("ranged_release", q.get("release", 0.5))): S(k, float(v))
        S("ranged_theme", q["theme"]); S("ranged_fx", need(q["fx"])); S("ranged_hit_fx", need(q["hit"]))
        if q.get("muzzle"): S("ranged_muzzle_fx", need(q["muzzle"]))
        if q.get("clip"): S("ranged_clip", seqs[q["clip"]])
    return d


def upsert(g, prop, new, key):
    """new rows over those of the same key, else at the end; the rest untouched. (how many replaced, how many added)"""
    a = list(g.get_editor_property(prop)); at = {str(r.get_editor_property(key)): i for i, r in enumerate(a)}; n = 0
    for r in new:
        k = str(r.get_editor_property(key))
        if k in at: a[at[k]] = r; n += 1
        else: at[k] = len(a); a.append(r)
    g.set_editor_property(prop, a); return n, len(new) - n


def loot(lines, items, who, P):
    """a group's loot the level can give: its things by name, and the "@" words that the game draws itself ("@rusty"); what is not on the level yet is said"""
    ok = [l for l in lines if l.startswith("@") or l.split("|")[0] in items]
    if len(ok) < len(lines): P(f"{who}: loot not on the level yet, run 985 things after: {[l for l in lines if l not in ok]}")
    return ok


def put_loot(g, P):
    """every group's loot as its json has it, on the level that has all the things (985 things ends with it: the weapons' meshes come from 985 survivors, whose bands carry
    things made by 985 things)"""
    items = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}; want = {}
    for js in ("dinos_game.json", "waste_game.json", "raiders_game.json", "junkcars32_game.json"):
        J = jread(js)
        for h in J["herds"]: want[h["id"]] = list(h.get("loot", J.get("loot", [])))
    for k, l in want.items(): assert all(x.startswith("@") or x.split("|")[0] in items for x in l), (k, "loot that is no thing of the level", l)
    a = list(g.get_editor_property("herd_kinds32")); n = 0
    for i, h in enumerate(a):
        k = str(h.get_editor_property("id"))
        if k in want: h.set_editor_property("loot", want.pop(k)); a[i] = h; n += 1
    g.set_editor_property("herd_kinds32", a); P(f"the loot of {n} groups" + (f"; not on the level: {sorted(want)}" if want else ""))


def herd(e):
    h = unreal.RDHerdKind32(); S = h.set_editor_property
    S("id", e["id"]); S("defs", [unreal.Name(x) for x in e["defs"]]); S("shares", [float(x) for x in e.get("shares", [1.0] * len(e["defs"]))]); S("biomes", list(e["biomes"])); S("min_n", int(e["n"][0])); S("max_n", int(e["n"][1]))
    for k, d in (("weight", 1.0), ("night_weight", -1.0), ("young", 0.0), ("young_scale", 0.45), ("spread_m", 6.0), ("round_m", 90.0), ("strength", -1.0), ("drive_cms", 0.0), ("turn_m", 18.0), ("drink_share", 0.0)): S(k, float(e.get(k, d)))
    for k in ("passive", "hunter", "shakes"): S(k, bool(e.get(k, False)))
    S("loot", list(e.get("loot", []))); return h


def sounds(g, js, folder, only=None):
    """the sets of SourceArt/list32/<js> (converted into <folder>) put on the generator: {key: set}; only: the monsters' sound sets wanted"""
    J = jread(js); aud = os.path.join(ART, folder); idx = os.path.join(aud, "index.json"); assert os.path.exists(idx), ("convert them first: rdc_sound_prep.py", js, folder)
    I = json.load(open(idx, encoding="utf-8")); dest = f"{ROOT}/Audio"; made = {}
    if not eal.does_directory_exist(dest): eal.make_directory(dest)
    for key, q in J["sets"].items():
        if only is not None and key.split(".")[1] not in only: continue
        ws = []
        for f in I.get(key, {}).get("files", []):
            _task(os.path.join(aud, f), dest, "SW_" + f[:-4], None); w = load(f"{dest}/SW_{f[:-4]}"); assert w, ("not imported", f); w.set_editor_property("looping", bool(q.get("loop", False))); eal.save_loaded_asset(w, False); ws.append(w)
        assert ws, ("no file for", key); s = unreal.RDSoundSet(); s.set_editor_property("sounds", ws)
        for k, n, d in (("volume", "volume", 1.0), ("pitch", "pitch", 1.0), ("pitch_variation", "pitch_var", 0.05), ("inner_radius", "inner", 400.0), ("falloff_distance", "falloff", 4000.0)): s.set_editor_property(k, float(q.get(n, d)))
        made[key] = s
    if g:
        t = g.get_editor_property("sounds")
        for k, s in made.items(): t[unreal.Name(k)] = s
        g.set_editor_property("sounds", t)
    return made
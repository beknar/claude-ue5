"""963: the user's list of 2026-12-05 (docs/improvements24.txt; the plan docs/improvements24_plan.md), the squares' assets, by part.

    963_squares24.py crowd [rebake]   PR 6, the squares' crowd's looks on brokenspire's generator (CrowdLooks24) and in
        SourceArt/list24/crowd24.json:
        - the medieval cities' hundred: the sixty dyed peasants (SourceArt/list21/peasants21.json, 953 peasants) and forty more dyes of their
          bodies (MI_C24_M<nn>_<k> under /Game/RandomDungeon/Crowd24: instances of the same M_P21_* dyed copies with new tints, so 962 fade's
          faded copies cover them), none alike and none a stall keeper's exact look; every medieval town (Brokenspire's pool) at weight 1,
          Ashenreach's darker dyes x3, Graymourne's sailors x4 and its sea colours x2;
        - Vel Morrath's pilgrims and Kethrys Spire's robes: the city's own townsfolk defs' bodies (Town "Vel Morrath" / "Kethrys Spire") x3,
          the hundred in the city's tints (pilgrims' undyed wool, browns and greys; the mages' violets, blues, black) x1, the rest x0.2;
        - Heaven: its kiosk keepers' bodies (the "Heaven.Stalls" defs of 961) in two more modern dyes each (MI_C24_H<nn>_<k> on the M_V23_*
          copies) and Heaven's own townsfolk bodies;
        each look's clips (walk, idle, Talk) are its body's def's (the def on the same mesh, else on the same skeleton, else the town's trader),
        the clips' skeletons made compatible with the body's where they are not (as 886, saved; said); its pre-posed static copies for the
        far band baked on the scratch level (the body and its parts posed by ARDCrowd24::PoseForBake24 at the idle's 30 %, the walk's 25 %, the
        talk's 40 %; Geometry Script's CopyMeshFromComponent (5.9: a skinned component is copied in its current pose by its CPU skinning,
        UE::Conversion::SceneComponentToDynamicMesh) at the body's LOD 2 or its last; the parts appended with AppendMeshWithMaterials,
        uncompacted (the slots: the body's then each part's, in order: the crowd's instances take the look's dyes slot by slot); a part whose
        posed bounds stand over 30 cm off the body's head is left out and said; a pose whose right hand did not move from the reference pose
        is said (the clip did not play: the far band then shows the reference pose)) once per body (/Game/RandomDungeon/Crowd24/Poses/
        SM_C24_<crc>_<pose>; "rebake" makes them again); every look's masters' shading models and blend modes listed (subsurface, translucent
        hair cards: said). Then: 962 fade (the faded copies for the new bodies' masters: 962 reads crowd24.json), 962 fadecheck, 869.
    963_squares24.py lineup <dir>     every crowd look pictured in its base colour, eight a picture in a row (c24_<batch>.png) and a line each
        in the report naming the looks left to right, on the scratch level (saved empty after).
    963_squares24.py clutter    PR 10, the squares' clutter on brokenspire (SourceArt/list24/clutter24.json; C++ RD/RDList24j.cpp): the packs'
        pieces as "Town.Clutter24.<name>" / "Heaven.Clutter24.<name>" (the first of a piece's paths that exists, else the first static mesh the
        asset registry finds whose name matches its "find", said; turned so its "front" is +X, its box's middle on the origin, its floor on z 0,
        scaled to its "height"; a colliding piece with no simple collision given a box), the made pieces (a rope, the pennants, the laundry's
        cloths, a puddle, dung, the gutter's strip, a leaf, the goat's post: Geometry Script meshes under /Game/RandomDungeon/Clutter24/Meshes,
        built already turned, in instances of M_C24_Color; made once: a mesh or material that exists is kept, a changed shape takes a new name),
        and the animals' looks (SquareMats24: "Pigeon", the farm hen's texture grey-blue, M_C24_Pigeon). Each piece's mesh, size and how it
        was found printed. Then 869 (the new meshes' and materials' usage for a packaged game).
    963_squares24.py clutter_lineup <dir>   every clutter piece pictured alone in its base colour from its front (+X) and from a three-quarter
        view, six a picture (cl24_<batch>_front.png, cl24_<batch>_q.png), on the scratch level (saved empty after); the report names them.
    963_squares24.py sounds     PR 10, the squares' sounds onto brokenspire's Sounds: SourceArt/list24/audio_square (rdc_sound_prep.py
        SourceArt/list24/sounds24.json SourceArt/list24/audio_square: the crowd's bed, the hammer, the bell, the dog, laughter, an angry word) and
        SourceArt/list24/audio_voices (voices24.py: the hawkers by trade, the quarrels, the cart) imported under /Game/RandomDungeon/Audio/Square24,
        a key's files from both folders in one set, each set's volume, pitch, radius and falloff from sounds24.json (the loops 2D and looping).
Run on the editor with any level open (it opens brokenspire and the scratch level)."""
import unreal, sys, os, json, math, gc, re, zlib

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else []
PICS = sys.argv[2] if len(sys.argv) > 2 else ""
REPORT = []
eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
MEL = unreal.MaterialEditingLibrary
MAP = "/Game/RandomDungeon/Maps/brokenspire"
SCRATCH = "/Game/RandomLevel/Test/rl_scratch"
SA = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt")
OUT_JSON = os.path.join(SA, "list24", "crowd24.json")
C24 = "/Game/RandomDungeon/Crowd24"
POSES = C24 + "/Poses"
O = unreal.Vector(0.0, 0.0, 300000.0)
# (953's medieval dyes and hairs, and new ones for the forty: linear colours the garment's luminance is tinted by)
DYES = {"madder": (0.55, 0.12, 0.08), "woad": (0.14, 0.24, 0.52), "weld": (0.72, 0.6, 0.18), "moss": (0.22, 0.4, 0.14),
        "walnut": (0.42, 0.26, 0.13), "ash": (0.46, 0.46, 0.46), "bilberry": (0.34, 0.16, 0.42), "ochre": (0.62, 0.4, 0.14),
        "soot": (0.14, 0.13, 0.12), "teal": (0.12, 0.38, 0.38), "rust": (0.5, 0.22, 0.1), "sky": (0.35, 0.5, 0.68),
        "russet": (0.46, 0.2, 0.12), "slate": (0.28, 0.32, 0.38), "sage": (0.4, 0.46, 0.32), "plum": (0.36, 0.14, 0.3),
        "straw": (0.7, 0.62, 0.38), "oat": (0.62, 0.56, 0.46), "indigo": (0.1, 0.12, 0.34), "heather": (0.46, 0.36, 0.48)}
HAIRS = {"black": (0.05, 0.04, 0.035), "brown": (0.2, 0.11, 0.05), "auburn": (0.42, 0.15, 0.06), "blond": (0.72, 0.56, 0.3),
         "grey": (0.52, 0.52, 0.52), "red": (0.58, 0.2, 0.06)}
NEW_DYES = ["russet", "slate", "sage", "plum", "straw", "oat", "indigo", "heather", "madder", "woad", "weld", "moss", "walnut", "teal", "rust", "sky"]
DARK = {"soot", "ash", "walnut", "rust", "slate", "russet", "indigo"}
SEA = {"teal", "sky", "ash", "woad", "slate", "indigo"}
PILGRIM = {"ash", "walnut", "oat", "straw", "soot", "russet", "sage"}
ROBES = {"bilberry", "woad", "soot", "teal", "indigo", "plum", "heather", "slate"}
MEDIEVAL_CITIES = ("Brokenspire", "Ashenreach", "Graymourne", "Vel Morrath", "Kethrys Spire")


def apath(o): return o.get_path_name().split(".")[0] if o else None


def crc(s): return format(zlib.crc32(s.encode("utf-8")) & 0xffffffff, "08x")


def folder(p):
    if not eal.does_directory_exist(p): eal.make_directory(p)


def generator():
    w = ues.get_editor_world()
    if not w.get_path_name().startswith(MAP + "."):
        # (5.9's load_level takes no unsaved-changes policy: the scratch level, left empty, is saved first so the load is not refused)
        if SCRATCH in w.get_path_name(): les.save_current_level()
        les.load_level(MAP)
        unreal.SystemLibrary.execute_console_command(None, "obj gc")
    w = ues.get_editor_world(); assert w.get_path_name().startswith(MAP + "."), w.get_path_name()
    return next(a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDDungeonGenerator))


def on_scratch():
    # (pictured and baked on the scratch level, saved empty after: 953's lesson)
    unreal.EditorLoadingAndSavingUtils.load_map(SCRATCH)


def scratch_done():
    for a in eas.get_all_level_actors():
        if isinstance(a, (unreal.SkeletalMeshActor, unreal.SceneCapture2D)) and a.get_actor_location().z > 250000.0: eas.destroy_actor(a)
    les.save_current_level()


# ================================================================================================ the defs read (brokenspire, nothing saved)
def read_defs():
    """every townsfolk def of brokenspire as plain data: name, town, role, mesh, parts, swaps, clips, how it stands"""
    g = generator()
    out = []
    for d in g.get_editor_property("townsfolk"):
        m = d.get_editor_property("mesh")
        if not m: continue
        wc = d.get_editor_property("work_clips")
        talk = None
        try:
            for k in wc.keys():
                if str(k) == "Talk": talk = apath(wc[k])
        except Exception:
            talk = None
        out.append({"name": str(d.get_editor_property("name")), "town": str(d.get_editor_property("town")), "role": str(d.get_editor_property("role")).split(".")[-1],
                    "mesh": apath(m), "skel": apath(m.get_editor_property("skeleton")), "parts": [apath(p) for p in d.get_editor_property("parts") if p],
                    "swaps": [{"part": int(s.get_editor_property("part")), "slot": int(s.get_editor_property("slot")), "material": apath(s.get_editor_property("material"))}
                              for s in d.get_editor_property("material_swaps") if s.get_editor_property("material")],
                    "idle": apath(d.get_editor_property("idle")), "walk": apath(d.get_editor_property("walk")), "talk": talk,
                    "mesh_z": float(d.get_editor_property("mesh_z")), "mesh_yaw": float(d.get_editor_property("mesh_yaw")), "scale": float(d.get_editor_property("scale")),
                    "walk_clip_speed": float(d.get_editor_property("walk_clip_speed"))})
    del g
    return out


def clips_for(mesh_path, defs):
    """the body's def's clips: a def on the same mesh, else on the same skeleton, else the town's trader"""
    m = unreal.load_asset(mesh_path)
    sk = apath(m.get_editor_property("skeleton")) if m else None
    same = [d for d in defs if d["mesh"] == mesh_path and d["idle"] and d["walk"]]
    if not same: same = [d for d in defs if d["skel"] == sk and d["idle"] and d["walk"]]
    why = "its own def" if same and same[0]["mesh"] == mesh_path else "a def on its skeleton"
    if not same:
        same = [d for d in defs if d["role"] == "TRADER" and not d["town"] and d["idle"] and d["walk"]]; why = "the town's trader"
    if not same: return None, "no def"
    # (the one that talks first)
    same.sort(key=lambda d: 0 if d["talk"] else 1)
    d = same[0]
    return {k: d[k] for k in ("idle", "walk", "talk", "mesh_z", "mesh_yaw", "scale", "walk_clip_speed")}, f"{why} ({d['name']})"


COMPAT = []


def make_compatible(mesh_path, clip_path):
    """the clip's skeleton and the body's compatible both ways (886's way), saved; said"""
    if not clip_path: return
    m = unreal.load_asset(mesh_path); a = unreal.load_asset(clip_path)
    if not m or not a: return
    s1 = m.get_editor_property("skeleton"); s2 = a.get_editor_property("skeleton")
    if not s1 or not s2 or apath(s1) == apath(s2): return
    for x, y in ((s1, s2), (s2, s1)):
        have = [apath(z) for z in x.get_editor_property("compatible_skeletons")]
        if apath(y) not in have:
            x.add_compatible_skeleton(y); eal.save_loaded_asset(x, only_if_is_dirty=False)
            COMPAT.append(f"{apath(x).split('/')[-1]} <- {apath(y).split('/')[-1]}")


# ================================================================================================ the dyes
def instance_like(name, src_mi, colour):
    """a new instance of the same dyed copy as src_mi (its parent), its amount and gain, a new tint"""
    path = f"{C24}/{name}"
    parent = src_mi.get_editor_property("parent")
    assert parent, ("no parent", apath(src_mi))
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, C24, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent)
    MEL.set_material_instance_vector_parameter_value(mi, "Tint21", unreal.LinearColor(colour[0], colour[1], colour[2], 1.0))
    for p, dflt in (("Amount21", 0.8), ("Gain21", 2.0)):
        try: v = MEL.get_material_instance_scalar_parameter_value(src_mi, p)
        except Exception: v = dflt
        MEL.set_material_instance_scalar_parameter_value(mi, p, float(v if v else dflt))
    eal.save_loaded_asset(mi, False)
    return apath(mi)


def is_hair(mat_path):
    n = mat_path.lower()
    return any(k in n for k in ("hair", "beard", "mustache"))


def medieval_looks(defs):
    P = json.load(open(os.path.join(SA, "list21", "peasants21.json"), encoding="utf-8"))["looks"]
    looks = []
    sigs = set()
    for lk in P:
        cols = tuple(sorted((s["part"], s["slot"], s.get("colour")) for s in lk["swaps"]))
        sigs.add((lk["mesh"], cols))
        looks.append({"name": f"P21_{lk['look']:02d}", "source": "peasants21", "mesh": lk["mesh"], "parts": lk["parts"],
                      "swaps": [{"part": s["part"], "slot": s["slot"], "material": s["material"], "colour": s.get("colour")} for s in lk["swaps"]],
                      "colours": [s.get("colour") for s in lk["swaps"]]})
    # (forty more: the bodies in turn, each slot a new tint of its own dyed copy; none like another nor like a peasant)
    folder(C24)
    n = 0; k = 0
    while n < 40 and k < 400:
        lk = P[k % len(P)]; k += 1
        swaps = []; cols = []
        for j, s in enumerate(lk["swaps"]):
            hair = is_hair(s["material"]) or s.get("colour") in HAIRS
            names = list(HAIRS) if hair else NEW_DYES
            c = names[(n * 3 + j * 5 + k // len(P)) % len(names)]
            col = HAIRS[c] if hair else DYES[c]
            src = unreal.load_asset(s["material"])
            if not isinstance(src, unreal.MaterialInstanceConstant): swaps = None; break
            swaps.append({"part": s["part"], "slot": s["slot"], "material": instance_like(f"MI_C24_M{n:02d}_{j}", src, col), "colour": c}); cols.append(c)
        if not swaps: continue
        sig = (lk["mesh"], tuple(sorted((s["part"], s["slot"], s["colour"]) for s in swaps)))
        if sig in sigs: continue
        sigs.add(sig)
        looks.append({"name": f"C24_M{n:02d}", "source": f"dyes of P21_{lk['look']:02d}", "mesh": lk["mesh"], "parts": lk["parts"], "swaps": swaps, "colours": cols})
        n += 1
    REPORT.append(f"crowd: {len(P)} peasants and {n} new dyes ({len(looks)} medieval looks)")
    # (the cities' weights by their colours and bodies)
    for lk in looks:
        cs = set(c for c in lk["colours"] if c)
        w = {"Brokenspire": 1.0, "Ashenreach": 3.0 if cs & DARK else 1.0, "Graymourne": (4.0 if "Sailor" in lk["mesh"] else 1.0) * (2.0 if cs & SEA else 1.0),
             "Vel Morrath": 1.0 if cs and cs <= PILGRIM | set(HAIRS) else 0.2, "Kethrys Spire": 1.0 if cs & ROBES else 0.2}
        lk["cities"] = w
    return looks


def city_def_looks(defs, city, weight):
    """a city's own townsfolk bodies as looks (as their defs wear them)"""
    out = []; seen = set()
    for d in defs:
        if d["town"] != city: continue
        key = (d["mesh"], tuple(d["parts"]), tuple((s["part"], s["slot"], s["material"]) for s in d["swaps"]))
        if key in seen: continue
        seen.add(key)
        out.append({"name": f"{city.replace(' ', '')}_{len(out):02d}", "source": f"{city}'s def {d['name']}", "mesh": d["mesh"], "parts": d["parts"],
                    "swaps": [dict(s, colour=None) for s in d["swaps"]], "colours": [], "cities": {city: weight}, "def": d})
    return out


def heaven_looks(defs):
    V = json.load(open(os.path.join(SA, "list23", "vendors23.json"), encoding="utf-8"))
    mdyes = V["dyes"]; mhairs = V["hairs"]; names = sorted(mdyes)
    out = []
    stalls = [d for d in defs if d["town"] == "Heaven.Stalls"]
    for i, d in enumerate(stalls):
        out.append({"name": f"V23_{d['name']}", "source": f"Heaven's keeper {d['name']}", "mesh": d["mesh"], "parts": d["parts"],
                    "swaps": [dict(s, colour=None) for s in d["swaps"]], "colours": [], "cities": {"Heaven": 1.0}, "def": d})
        for v in range(2):
            swaps = []
            for j, s in enumerate(d["swaps"]):
                src = unreal.load_asset(s["material"])
                if not isinstance(src, unreal.MaterialInstanceConstant): swaps = None; break
                hair = is_hair(s["material"])
                pool = sorted(mhairs) if hair else names
                c = pool[(i * 7 + v * 5 + j * 3 + 1) % len(pool)]
                col = (mhairs if hair else mdyes)[c]
                swaps.append({"part": s["part"], "slot": s["slot"], "material": instance_like(f"MI_C24_H{i:02d}{v}_{j}", src, col), "colour": c})
            if swaps:
                out.append({"name": f"C24_H{i:02d}{v}", "source": f"dyes of {d['name']}", "mesh": d["mesh"], "parts": d["parts"], "swaps": swaps,
                            "colours": [s["colour"] for s in swaps], "cities": {"Heaven": 1.0}, "def": d})
    own = city_def_looks(defs, "Heaven", 1.0)
    REPORT.append(f"crowd: Heaven: {len(stalls)} keepers' bodies, {len(out) - len(stalls)} new dyes, {len(own)} of its own townsfolk")
    return out + own


# ================================================================================================ the bake
def lod_of(m, want=2):
    n = 1
    for f in (lambda: m.get_lod_num(), lambda: unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).get_lod_count(m),
              lambda: unreal.EditorSkeletalMeshLibrary.get_lod_count(m), lambda: len(m.get_editor_property("lod_info"))):
        try: n = int(f()); break
        except Exception: continue
    return max(0, min(want, n - 1))


def out_of(r, cls):
    """the value of a class in a call's result (a tuple of outs, or the value)"""
    if isinstance(r, cls): return r
    if isinstance(r, (tuple, list)):
        for x in r:
            if isinstance(x, cls): return x
    return None


def copy_posed(comp, lod):
    o = unreal.GeometryScriptCopyMeshFromComponentOptions()
    o.set_editor_property("want_normals", True); o.set_editor_property("want_tangents", False)
    rl = unreal.GeometryScriptMeshReadLOD()
    rl.set_editor_property("lod_type", unreal.GeometryScriptLODType.RENDER_DATA); rl.set_editor_property("lod_index", lod)
    o.set_editor_property("requested_lod", rl)
    r = unreal.GeometryScript_SceneUtils.copy_mesh_from_component(comp, unreal.DynamicMesh(), o, False)
    return out_of(r, unreal.DynamicMesh)


def mats_of(comp):
    return [comp.get_material(i) for i in range(comp.get_num_materials())]


def bake_body(mesh_path, parts, clips, rebake):
    """the body's three poses as static meshes (shared by the looks on this body); their paths, and what was said"""
    key = crc(mesh_path + "|" + "|".join(parts))
    said = []
    paths = []
    folder(POSES)
    m = unreal.load_asset(mesh_path)
    for pi_, (clip, frac) in enumerate(((clips["idle"], 0.3), (clips["walk"], 0.25), (clips["talk"] or clips["idle"], 0.4))):
        path = f"{POSES}/SM_C24_{key}_{pi_}"
        if eal.does_asset_exist(path):
            if not rebake: paths.append(path); continue
            eal.delete_asset(path)
        acts = []
        try:
            a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(a)
            body = a.skeletal_mesh_component; body.set_skinned_asset_and_update(m)
            pcs = []
            for p in parts:
                pa = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(pa)
                pc = pa.skeletal_mesh_component; pc.set_skinned_asset_and_update(unreal.load_asset(p)); pcs.append(pc)
            hand0 = body.get_socket_location("hand_r") if body.does_socket_exist("hand_r") else None
            anim = unreal.load_asset(clip)
            try: ln = float(anim.get_play_length())
            except Exception: ln = 1.0
            ok = unreal.RDCrowd24.pose_for_bake24(body, pcs, anim, float(ln) * frac)
            hand1 = body.get_socket_location("hand_r") if hand0 is not None else None
            moved = (hand1 - hand0).length() if hand0 is not None else -1.0
            if not ok or (0.0 <= moved < 2.0): said.append(f"pose {pi_} ({clip.split('/')[-1]}): {'not played' if not ok else 'the hand did not move'} ({moved:.1f} cm): the reference pose baked")
            dm = copy_posed(body, lod_of(m))
            assert dm, ("no copy of", mesh_path)
            mats = mats_of(body)
            head = body.get_socket_location("head") if body.does_socket_exist("head") else None
            for p, pc in zip(parts, pcs):
                if head is not None:
                    b = unreal.SystemLibrary.get_component_bounds(pc)
                    org = out_of(b, unreal.Vector)
                    if org is not None and (org - head).length() > 30.0 and ("Head" in p or "Hair" in p):
                        said.append(f"pose {pi_}: part {p.split('/')[-1]} {(org - head).length():.0f} cm off the head: left out")
                        continue
                dp = copy_posed(pc, lod_of(unreal.load_asset(p)))
                if not dp: said.append(f"pose {pi_}: part {p.split('/')[-1]} not copied"); continue
                r = unreal.GeometryScript_MeshEdits.append_mesh_with_materials(dm, mats, dp, mats_of(pc), unreal.Transform(), False, unreal.GeometryScriptAppendMeshOptions(), False)
                ml = None
                if isinstance(r, (tuple, list)):
                    for x in r:
                        if isinstance(x, (list, tuple, unreal.Array)) and len(x) >= len(mats): ml = list(x)
                mats = ml if ml else mats + mats_of(pc)
            no = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
            no.set_editor_property("enable_nanite", False); no.set_editor_property("enable_collision", False)
            r = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm, path, no)
            sm = out_of(r, unreal.StaticMesh)
            assert sm, ("no static mesh made", path, r)
            nslots = len(sm.static_materials)
            for i, mi in enumerate(mats):
                if i < nslots and mi: sm.set_material(i, mi)
            if nslots != len(mats): said.append(f"pose {pi_}: {nslots} slots made, {len(mats)} materials (the crowd keeps the copy's own)")
            eal.save_loaded_asset(sm, only_if_is_dirty=False)
            paths.append(path)
        finally:
            for x in acts: eas.destroy_actor(x)
    return paths, said


# ================================================================================================ crowd
def shading_of(paths):
    out = {}
    for p in paths:
        mi = unreal.load_asset(p) if p else None
        b = mi.get_base_material() if mi else None
        if not b: continue
        sm = str(b.get_editor_property("shading_model")).split(".")[-1]
        bm = str(b.get_editor_property("blend_mode")).split(".")[-1]
        out[apath(b).split("/")[-1]] = f"{sm}/{bm}"
    return out


def crowd():
    rebake = "rebake" in ARGS
    defs = read_defs()
    looks = medieval_looks(defs)
    for city in ("Vel Morrath", "Kethrys Spire"):
        own = city_def_looks(defs, city, 3.0)
        REPORT.append(f"crowd: {city}: {len(own)} of its own townsfolk bodies (x3) with the hundred in its tints")
        looks += own
    looks += heaven_looks(defs)
    # (each look's clips and stance)
    kept = []
    for lk in looks:
        c, why = (({k: lk["def"][k] for k in ("idle", "walk", "talk", "mesh_z", "mesh_yaw", "scale", "walk_clip_speed")}, "its def") if lk.get("def") and lk["def"]["idle"] and lk["def"]["walk"]
                  else clips_for(lk["mesh"], defs))
        if not c: REPORT.append(f"crowd: {lk['name']} has no clips ({why}): left out"); continue
        lk["clips"] = c; lk["clips_from"] = why
        for k in ("idle", "walk", "talk"): make_compatible(lk["mesh"], c[k])
        kept.append(lk)
    looks = kept
    # (the bake, once per body on the scratch level)
    on_scratch()
    bodies = {}
    try:
        for lk in looks:
            bk = (lk["mesh"], tuple(lk["parts"]))
            if bk not in bodies:
                bodies[bk] = bake_body(lk["mesh"], list(lk["parts"]), lk["clips"], rebake)
                for s in bodies[bk][1]: REPORT.append(f"crowd: bake {lk['mesh'].split('/')[-1]}: {s}")
                gc.collect()
            lk["poses"] = bodies[bk][0]
    finally:
        scratch_done()
    # (their materials' masters: subsurface skin and translucent hair cards said)
    shade = {}
    for lk in looks:
        ms = []
        for p in [lk["mesh"]] + list(lk["parts"]):
            sk = unreal.load_asset(p)
            if sk: ms += [apath(s.material_interface) for s in sk.get_editor_property("materials") if s.material_interface]
        ms += [s["material"] for s in lk["swaps"]]
        lk["shading"] = shading_of(ms); shade.update(lk["shading"])
    sss = sorted(k for k, v in shade.items() if "SUBSURFACE" in v.upper() or "SKIN" in v.upper())
    trans = sorted(k for k, v in shade.items() if "TRANSLUCENT" in v.upper())
    REPORT.append(f"crowd: {len(shade)} masters: subsurface or skin {len(sss)} {sss[:8]}, translucent {len(trans)} {trans[:8]}")
    # (onto the generator)
    g = generator()
    arr = []
    for lk in looks:
        x = unreal.RDCrowdLook24()
        cw = unreal.Map(str, float)
        for k, v in lk["cities"].items(): cw[k] = float(v)
        sw = []
        for s in lk["swaps"]:
            ms = unreal.RDMatSwap21(); ms.set_editor_property("part", int(s["part"])); ms.set_editor_property("slot", int(s["slot"])); ms.set_editor_property("material", unreal.load_asset(s["material"])); sw.append(ms)
        c = lk["clips"]
        for k, v in (("name", lk["name"]), ("city_weights", cw), ("mesh", unreal.load_asset(lk["mesh"])), ("parts", [unreal.load_asset(p) for p in lk["parts"]]),
                     ("swaps", sw), ("idle", unreal.load_asset(c["idle"])), ("walk", unreal.load_asset(c["walk"])), ("talk", unreal.load_asset(c["talk"]) if c["talk"] else None),
                     ("mesh_z", c["mesh_z"]), ("mesh_yaw", c["mesh_yaw"]), ("scale", c["scale"]), ("walk_clip_speed", c["walk_clip_speed"]),
                     ("poses", [unreal.load_asset(p) for p in lk["poses"]])):
            x.set_editor_property(k, v)
        arr.append(x)
    g.set_editor_property("crowd_looks24", arr)
    g.modify(); les.save_current_level()
    n_by = {}
    for lk in looks:
        for k, v in lk["cities"].items():
            if v > 0: n_by[k] = n_by.get(k, 0) + 1
    REPORT.append(f"crowd: {len(g.get_editor_property('crowd_looks24'))} looks on brokenspire's generator; by city {n_by}; {len(bodies)} bodies baked; "
                  f"{sum(1 for lk in looks if lk['clips']['talk'])} with a Talk clip")
    del g, arr
    os.makedirs(os.path.dirname(OUT_JSON), exist_ok=True)
    for lk in looks: lk.pop("def", None)
    with open(OUT_JSON, "w", encoding="utf-8", newline="\n") as f:
        json.dump({"_about": "963 squares24 crowd: the squares' crowd's looks (the list of 2026-12-05, PR 6): body, parts, dyes, the cities' weights, "
                             "clips, the pre-posed copies, their masters' shading", "compatible_made": COMPAT, "looks": looks}, f, indent=1)
    if COMPAT: REPORT.append(f"crowd: skeletons made compatible: {COMPAT}")
    REPORT.append(f"crowd: -> {OUT_JSON}; now 962 fade (the faded copies of the new bodies' masters), 962 fadecheck, then 869")


# ================================================================================================ lineup
def lineup():
    out = PICS; assert out, "963 lineup <dir>"
    os.makedirs(out, exist_ok=True)
    L = json.load(open(OUT_JSON, encoding="utf-8"))["looks"]
    on_scratch()
    world = ues.get_editor_world()
    try:
        for b0 in range(0, len(L), 8):
            batch = L[b0:b0 + 8]
            acts = []
            try:
                for i, lk in enumerate(batch):
                    at = O + unreal.Vector((i - (len(batch) - 1) * 0.5) * 95.0, 0.0, 0.0)
                    a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, at, unreal.Rotator(0, 0, 0)); acts.append(a)
                    body = a.skeletal_mesh_component; body.set_skinned_asset_and_update(unreal.load_asset(lk["mesh"]))
                    comps = []
                    for pp in lk["parts"]:
                        pa = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, at, unreal.Rotator(0, 0, 0)); acts.append(pa)
                        pa.skeletal_mesh_component.set_skinned_asset_and_update(unreal.load_asset(pp)); comps.append(pa.skeletal_mesh_component)
                    for sw in lk["swaps"]:
                        c = body if sw["part"] < 0 else comps[sw["part"]] if sw["part"] < len(comps) else None
                        if c: c.set_material(sw["slot"], unreal.load_asset(sw["material"]))
                # (the NPC packs' bodies face +Y: the camera at +Y looking back, far enough for eight)
                # (the row runs along X; the NPC packs' bodies face +Y: the camera at +Y looking back (953's front), +X to its right)
                cam = eas.spawn_actor_from_class(unreal.SceneCapture2D, O + unreal.Vector(0.0, 560.0, 95.0), unreal.Rotator(roll=0, pitch=0.0, yaw=-90.0))
                try:
                    comp = cam.capture_component2d
                    rt = unreal.RenderingLibrary.create_render_target2d(world, 1600, 560, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
                    comp.texture_target = rt; comp.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR
                    comp.fov_angle = 70.0; comp.capture_every_frame = False; comp.capture_on_movement = False
                    comp.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
                    for x in acts: comp.show_only_actor_components(x)
                    for _ in range(3): comp.capture_scene()
                    unreal.RenderingLibrary.export_render_target(world, rt, out, f"c24_{b0 // 8:02d}.png")
                finally:
                    eas.destroy_actor(cam)
                REPORT.append(f"lineup: c24_{b0 // 8:02d}.png (left to right as seen): " + ", ".join(f"{lk['name']} ({'/'.join(c for c in lk['colours'] if c) or 'as worn'})" for lk in batch))
            finally:
                for x in acts: eas.destroy_actor(x)
    finally:
        scratch_done()
    REPORT.append(f"lineup: {len(L)} looks pictured into {out}")


# ================================================================================================ PR 10: the clutter
CL = "/Game/RandomDungeon/Clutter24"
CLM = CL + "/Meshes"
CJ = os.path.join(SA, "list24", "clutter24.json")
MEL_YAW = {"+x": 0.0, "-x": 180.0, "+y": -90.0, "-y": 90.0}
_REG = None


def registry_meshes():
    """every static mesh under /Game as (name, path): read once (967's)"""
    global _REG
    if _REG is None:
        ar = unreal.AssetRegistryHelpers.get_asset_registry()
        f = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "StaticMesh")], package_paths=["/Game"], recursive_paths=True)
        _REG = sorted((str(a.asset_name), str(a.package_name)) for a in ar.get_assets(f))
    return _REG


def find_mesh(entry):
    """the first of the paths that exists, else the first registry mesh matching 'find' (967's); (mesh, how)"""
    for p in entry.get("paths", []):
        if eal.does_asset_exist(p):
            m = unreal.load_asset(p)
            if isinstance(m, unreal.StaticMesh): return m, "path"
    if entry.get("find"):
        rx = re.compile(entry["find"])
        for n, p in registry_meshes():
            if rx.search(n) and not p.startswith("/Game/RandomDungeon"):
                m = unreal.load_asset(p)
                if isinstance(m, unreal.StaticMesh): return m, f"found by '{entry['find']}'"
    return None, "none"


def pack_piece(mesh, e):
    """967's make_piece: its front turned to +X (its long side along the axis asked), the turned box's middle on the origin, its floor on z 0,
    scaled to its height (uniform); Rotator by name"""
    b = mesh.get_bounding_box()
    sx, sy, sz = b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z
    yaw = MEL_YAW[e.get("front", "+x")]
    turned_long_y = (sx > sy * 1.15) == (yaw % 180 != 0)
    if e.get("long") == "y" and not turned_long_y and max(sx, sy) > min(sx, sy) * 1.15: yaw += 90.0
    if e.get("long") == "x" and turned_long_y and max(sx, sy) > min(sx, sy) * 1.15: yaw += 90.0
    s = float(e["height"]) / sz if e.get("height") and sz > 1.0 else 1.0
    q = yaw % 180 != 0
    cx, cy = (b.min.x + b.max.x) * 0.5, (b.min.y + b.max.y) * 0.5
    ca, sa = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    mid = unreal.Vector((cx * ca - cy * sa) * s, (cx * sa + cy * ca) * s, 0.0)
    p = unreal.RDPiece(); p.mesh = mesh
    p.adjust = unreal.Transform(location=unreal.Vector(-mid.x, -mid.y, -b.min.z * s), rotation=unreal.Rotator(roll=0.0, pitch=0.0, yaw=float(yaw)), scale=unreal.Vector(s, s, s))
    p.size = unreal.Vector((sy if q else sx) * s, (sx if q else sy) * s, sz * s)
    p.collision = bool(e.get("collision", True))
    return p, yaw, s


def colour_master():
    """M_C24_Color: a two-sided lit colour (Color, Roughness, Specular), used with instanced meshes; made once"""
    path = f"{CL}/M_C24_Color"
    if eal.does_asset_exist(path): return unreal.load_asset(path)
    folder(CL)
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_C24_Color", CL, unreal.Material, unreal.MaterialFactoryNew())
    c = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, 0)
    c.set_editor_property("parameter_name", "Color"); c.set_editor_property("default_value", unreal.LinearColor(0.5, 0.5, 0.5, 1.0))
    r = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 220)
    r.set_editor_property("parameter_name", "Roughness"); r.set_editor_property("default_value", 0.8)
    s = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 320)
    s.set_editor_property("parameter_name", "Specular"); s.set_editor_property("default_value", 0.3)
    MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(s, "", unreal.MaterialProperty.MP_SPECULAR)
    m.set_editor_property("two_sided", True)
    for flag in ("used_with_instanced_static_meshes", "used_with_skeletal_mesh"):
        try: m.set_editor_property(flag, True)
        except Exception: pass
    unreal.log("RD963 M_C24_Color: the final compile follows (a 'Failed to compile' before this line is a half-built state)")
    MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    REPORT.append("clutter: M_C24_Color made")
    return m


def colour_mi(name, rgb, rough, master):
    path = f"{CL}/MI_C24_{name}"
    if eal.does_asset_exist(path): mi = unreal.load_asset(path)
    else: mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(f"MI_C24_{name}", CL, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, master)
    MEL.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    MEL.set_material_instance_scalar_parameter_value(mi, "Roughness", float(rough))
    MEL.set_material_instance_scalar_parameter_value(mi, "Specular", 0.5 if rough < 0.4 else 0.3)
    eal.save_loaded_asset(mi, False)
    return mi


def made_mesh(name, spec):
    """a Geometry Script mesh built already turned (its Adjust the identity); made once (a mesh the level uses is never deleted)"""
    path = f"{CLM}/SM_C24_{name.split('_')[0] if spec['shape'] in ('pennant', 'cloth') else name}"
    if eal.does_asset_exist(path): return unreal.load_asset(path), "kept"
    folder(CLM)
    P = unreal.GeometryScript_Primitives; O = unreal.GeometryScriptPrimitiveOriginMode
    dm = unreal.DynamicMesh(); po = unreal.GeometryScriptPrimitiveOptions()
    T = lambda loc=(0, 0, 0), roll=0.0, pitch=0.0: unreal.Transform(location=unreal.Vector(*loc), rotation=unreal.Rotator(roll=roll, pitch=pitch, yaw=0.0), scale=unreal.Vector(1, 1, 1))
    sh = spec["shape"]
    if sh == "rope": P.append_cylinder(dm, po, T(pitch=-90.0), 1.2, 100.0, 6, 0, True, O.BASE)                       # (along +X, 0 to 100)
    elif sh == "pennant": P.append_simple_extruded_polygon(dm, po, T(roll=90.0), [unreal.Vector2D(-12, 0), unreal.Vector2D(12, 0), unreal.Vector2D(0, -30)], 0.4, 0, True, O.CENTER)
    elif sh == "cloth": P.append_box(dm, po, T(loc=(0, 0, -100)), 100.0, 0.6, 100.0, 0, 0, 0, O.BASE)                 # (hangs from z 0)
    elif sh == "puddle": P.append_cylinder(dm, po, T(), 50.0, 0.4, 24, 0, True, O.BASE)
    elif sh == "dung": P.append_sphere_lat_long(dm, po, T(loc=(0, 0, 10)), 10.0, 6, 8, O.CENTER)
    elif sh == "gutter": P.append_box(dm, po, T(), 100.0, 32.0, 1.2, 0, 0, 0, O.BASE)
    elif sh == "leaf": P.append_cylinder(dm, po, T(), 9.0, 0.3, 10, 0, True, O.BASE)
    elif sh == "post": P.append_cylinder(dm, po, T(), 7.0, 110.0, 10, 0, True, O.BASE)
    else: raise AssertionError(f"963 clutter: no shape {sh}")
    no = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
    no.set_editor_property("enable_nanite", False); no.set_editor_property("enable_collision", bool(spec.get("collision", False)))
    r = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm, path, no)
    sm = out_of(r, unreal.StaticMesh)
    assert sm, ("963 clutter: no mesh made", path, r)
    if spec.get("collision"):
        sms = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        if sms.get_simple_collision_count(sm) == 0: sms.add_simple_collisions(sm, unreal.ScriptCollisionShapeType.BOX)
    eal.save_loaded_asset(sm, False)
    return sm, "made"


def pigeon_material(spec):
    """M_C24_Pigeon: the hen's texture desaturated and tinted grey-blue (no pigeon in the packs); made once"""
    path = f"{CL}/M_C24_Pigeon"
    if eal.does_asset_exist(path): return unreal.load_asset(path)
    folder(CL)
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_C24_Pigeon", CL, unreal.Material, unreal.MaterialFactoryNew())
    tint = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, 200)
    tint.set_editor_property("parameter_name", "Tint"); t = spec["tint"]; tint.set_editor_property("default_value", unreal.LinearColor(t[0], t[1], t[2], 1.0))
    tex = unreal.load_asset(spec["texture"]) if eal.does_asset_exist(spec["texture"]) else None
    mul = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -150, 0)
    if tex:
        ts = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSample, -800, 0); ts.set_editor_property("texture", tex)
        de = MEL.create_material_expression(m, unreal.MaterialExpressionDesaturation, -500, 0)
        MEL.connect_material_expressions(ts, "RGB", de, "")
        gain = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -320, 0)
        gain.set_editor_property("const_b", float(spec.get("gain", 1.0)))
        MEL.connect_material_expressions(de, "", gain, "A")
        MEL.connect_material_expressions(gain, "", mul, "A")
    else:
        mul.set_editor_property("const_a", 0.6)
        REPORT.append(f"clutter: the pigeon's look: no texture {spec['texture']}: a plain grey-blue")
    MEL.connect_material_expressions(tint, "", mul, "B")
    MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -150, 200); rough.set_editor_property("r", 0.75)
    MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    try: m.set_editor_property("used_with_skeletal_mesh", True)
    except Exception: pass
    unreal.log("RD963 M_C24_Pigeon: the final compile follows")
    MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    return m


def clutter():
    CJD = json.load(open(CJ, encoding="utf-8"))
    master = colour_master()
    mis = {k: colour_mi(k, v, CJD.get("rough", {}).get(k, 0.85), master) for k, v in CJD["colours"].items()}
    pig = pigeon_material(CJD["tints"]["Pigeon"])
    g = generator()
    pcs = g.get_editor_property("pieces")
    sms = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    made = []
    # ---- the packs' pieces
    for name, e in CJD["pieces"].items():
        mesh, how = find_mesh(e)
        if not mesh: REPORT.append(f"clutter: {name}: NO MESH (paths {e.get('paths')}, find '{e.get('find')}')"); continue
        p, yaw, s = pack_piece(mesh, e)
        if p.collision:
            try:
                if sms.get_simple_collision_count(mesh) == 0:
                    sms.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.BOX); eal.save_loaded_asset(mesh)
                    REPORT.append(f"clutter: {name}: {mesh.get_name()} had no simple collision: a box added")
            except Exception as ex:
                REPORT.append(f"clutter: {name}: collision not read ({ex})")
        pcs[unreal.Name(name)] = p; made.append(name)
        REPORT.append(f"clutter: {name} <- {apath(mesh)} ({how}) turned {yaw:.0f}, x{s:.2f}, size {round(p.size.x)} x {round(p.size.y)} x {round(p.size.z)}, collision {p.collision}")
    # ---- the made pieces (the identity Adjust: built turned)
    for name, spec in CJD["made"].items():
        sm, how = made_mesh(name, spec)
        p = unreal.RDPiece(); p.mesh = sm; p.adjust = unreal.Transform()
        sz = spec["size"]; p.size = unreal.Vector(float(sz[0]), float(sz[1]), float(sz[2]))
        p.collision = bool(spec.get("collision", False)); p.material = mis[spec["colour"]]
        for pre in (("Town.Clutter24.", "Heaven.Clutter24.") if spec.get("heaven") else ("Town.Clutter24.",)):
            pcs[unreal.Name(pre + name)] = p; made.append(pre + name)
        REPORT.append(f"clutter: {name} <- {apath(sm)} ({how}) in MI_C24_{spec['colour']}")
    g.set_editor_property("pieces", pcs)
    got = g.get_editor_property("pieces")
    for name in made:
        q = got.get(unreal.Name(name))
        assert q and q.mesh, f"963 clutter: {name} not on brokenspire after writing"
    # ---- the animals' looks
    sm_ = g.get_editor_property("square_life_mats24"); sm_[unreal.Name("Pigeon")] = pig; g.set_editor_property("square_life_mats24", sm_)
    # (what the animals are made of: said, so a missing kind is seen here)
    ta = [str(a.get_editor_property("name")) for a in g.get_editor_property("town_animals")]
    wf = [str(a.get_editor_property("name")) for a in g.get_editor_property("wild_fauna")]
    REPORT.append(f"clutter: the animals from TownAnimals {[n for n in ta if n.startswith(('Chicken', 'Goat'))]} and WildFauna {[n for n in wf if n in ('Wolf', 'Squirrel')]}"
                  " (hens; pigeons the hen small and grey-blue; the dog the wolf small; cats the squirrel: no pigeon, medieval dog or cat in the packs)")
    if "Town.Sign" not in [str(k) for k in got.keys()]: REPORT.append("clutter: no Town.Sign piece: the homes get no hanging sign")
    g.modify(); les.save_current_level()
    REPORT.append(f"clutter: {len(made)} pieces written on brokenspire; then 869")
    del g, pcs, got, sm_


def clutter_lineup():
    out = PICS; assert out, "963 clutter_lineup <dir>"
    os.makedirs(out, exist_ok=True)
    CJD = json.load(open(CJ, encoding="utf-8"))
    names = list(CJD["pieces"]) + [f"Town.Clutter24.{n}" for n in CJD["made"]]
    g = generator(); pcs = g.get_editor_property("pieces"); rows = []
    for name in names:
        q = pcs.get(unreal.Name(name))
        if q and q.mesh: rows.append((name, q.mesh, q.adjust, q.size, q.material))
    del g, pcs
    on_scratch(); world = ues.get_editor_world()
    try:
        for b0 in range(0, len(rows), 6):
            batch = rows[b0:b0 + 6]; acts = []
            try:
                for i, (name, mesh, adj, size, mat) in enumerate(batch):
                    at = O + unreal.Vector(0.0, (i - (len(batch) - 1) * 0.5) * 220.0, 0.0)
                    t = unreal.MathLibrary.compose_transforms(adj, unreal.Transform(location=at))
                    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, t.translation, t.rotation.rotator())
                    a.set_actor_scale3d(t.scale3d); a.static_mesh_component.set_static_mesh(mesh)
                    if mat: a.static_mesh_component.set_material(0, mat)
                    acts.append(a)
                for view, loc, rot in (("front", unreal.Vector(700.0, 0.0, 120.0), unreal.Rotator(roll=0, pitch=-8.0, yaw=180.0)),
                                       ("q", unreal.Vector(520.0, 520.0, 260.0), unreal.Rotator(roll=0, pitch=-22.0, yaw=-135.0))):
                    cam = eas.spawn_actor_from_class(unreal.SceneCapture2D, O + loc, rot)
                    try:
                        comp = cam.capture_component2d
                        rt = unreal.RenderingLibrary.create_render_target2d(world, 1600, 600, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
                        comp.texture_target = rt; comp.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR
                        comp.fov_angle = 90.0; comp.capture_every_frame = False; comp.capture_on_movement = False
                        comp.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
                        for x in acts: comp.show_only_actor_components(x)
                        for _ in range(3): comp.capture_scene()
                        unreal.RenderingLibrary.export_render_target(world, rt, out, f"cl24_{b0 // 6:02d}_{view}.png")
                    finally:
                        eas.destroy_actor(cam)
                REPORT.append(f"clutter_lineup: cl24_{b0 // 6:02d}_front/q.png (left to right as seen from the front): " + ", ".join(
                    f"{n} ({round(s.x)}x{round(s.y)}x{round(s.z)})" for n, _, _, s, _ in reversed(batch)))
            finally:
                for x in acts: eas.destroy_actor(x)
    finally:
        for a in eas.get_all_level_actors():
            if isinstance(a, (unreal.StaticMeshActor, unreal.SceneCapture2D)) and a.get_actor_location().z > 250000.0: eas.destroy_actor(a)
        les.save_current_level()
    REPORT.append(f"clutter_lineup: {len(rows)} pieces pictured into {out}")


# ================================================================================================ PR 10: the sounds
def sounds():
    SJ = json.load(open(os.path.join(SA, "list24", "sounds24.json"), encoding="utf-8"))
    dirs = [os.path.join(SA, "list24", "audio_square"), os.path.join(SA, "list24", "audio_voices")]
    for d in dirs: assert os.path.exists(os.path.join(d, "index.json")), f"963 sounds: no {d}/index.json (rdc_sound_prep.py SourceArt/list24/sounds24.json SourceArt/list24/audio_square; voices24.py)"
    dest = "/Game/RandomDungeon/Audio/Square24"
    folder(dest)
    AT = unreal.AssetToolsHelpers.get_asset_tools()
    # (each key's spec: the library's set, the voiced kind (hawk, argue), the made set)
    def spec_of(key):
        if key in SJ["sets"]: return SJ["sets"][key]
        if key in SJ.get("made", {}): return SJ["made"][key]
        return SJ["voiced"]["argue" if key.startswith("Town.Argue") else "hawk"]
    waves = {}
    for d in dirs:
        I = json.load(open(os.path.join(d, "index.json"), encoding="utf-8"))
        for key, e in I.items():
            loop = bool(spec_of(key).get("loop", False))
            for f in e["files"]:
                t = unreal.AssetImportTask(); t.set_editor_property("filename", os.path.join(d, f)); t.set_editor_property("destination_path", dest)
                t.set_editor_property("destination_name", "SW_" + f[:-4]); t.set_editor_property("replace_existing", True); t.set_editor_property("automated", True)
                AT.import_asset_tasks([t])
                w = unreal.load_asset(f"{dest}/SW_{f[:-4]}")
                if w: w.set_editor_property("looping", loop); eal.save_loaded_asset(w, False); waves.setdefault(key, []).append(w)
    g = generator()
    snd = g.get_editor_property("sounds"); n = 0
    for key, ws in sorted(waves.items()):
        sp = spec_of(key)
        s = unreal.RDSoundSet(); s.set_editor_property("sounds", ws)
        s.set_editor_property("volume", float(sp.get("volume", 1.0))); s.set_editor_property("pitch", float(sp.get("pitch", 1.0)))
        s.set_editor_property("pitch_variation", float(sp.get("pitch_var", 0.05))); s.set_editor_property("inner_radius", float(sp.get("inner", 200.0)))
        s.set_editor_property("falloff_distance", float(sp.get("falloff", 2500.0))); s.set_editor_property("b2d", bool(sp.get("loop", False)))
        snd[unreal.Name(key)] = s; n += len(ws)
        REPORT.append(f"sounds: {key}: {len(ws)} files{' (a 2D loop)' if sp.get('loop') else ''}")
    g.set_editor_property("sounds", snd)
    g.modify(); les.save_current_level()
    want = ["Town.Crowd24", "Town.Hammer24", "Town.Bell", "Town.Bark24", "Town.Laugh24", "Town.Argue24", "Town.Cart24", "Town.Hawk24.Food", "Heaven.Hawk24.Food", "Town.Hawk24.Fish"]
    missing = [k for k in want if k not in waves]
    REPORT.append(f"sounds: {len(waves)} sets, {n} files on brokenspire's Sounds{'; MISSING ' + str(missing) if missing else ''}; no baby (none in the library)")
    del g, snd


try:
    for part in ARGS:
        if part == "crowd": crowd()
        elif part == "lineup": lineup()
        elif part == "clutter": clutter()
        elif part == "clutter_lineup": clutter_lineup()
        elif part == "sounds": sounds()
        elif part == "rebake": pass
        else: REPORT.append(f"963: no part {part}")
finally:
    for line in REPORT: print("RD963", line); unreal.log("RD963 " + line)
    gc.collect()

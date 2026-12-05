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
        Left out (said in the report and kept in crowd24.json's "excluded"): any body whose mesh, part, def name or title names a prisoner,
        captive, slave, chains or shackles (o24's lineup sheet 13: a shackled body among a city's own), and a city's own def whose role is no
        ordinary townsperson (only Townsfolk, Child, Refugee, Mourner, Pilgrim, Monk, Beggar, Worker, Sailor, Dockhand, Fisher are taken: no
        guards, soldiers, keepers, priests, the town's named people).
    963_squares24.py lineup <dir>     stages every crowd look on the scratch level (rows of eight, in base colour) and captures the whole lot
        once, so their materials' shaders are asked for; nothing is written but a warm-up picture. o24's sheets were all the engine's grey
        checker: shot in the same call, the shaders had not compiled (900's lesson).
    963_squares24.py lineupshoot <dir> [stream]   a later call: each row pictured alone (c24_<row>.png, a line each in the report naming
        the looks left to right) with r.TextureStreaming 0 (full mips; "stream" keeps streaming on, if memory is short), then the staged
        bodies taken away and the scratch level saved empty. If a sheet is still grey checkers, run lineupshoot again after a while (the
        bodies stay staged until a lineupshoot ends).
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
                    "title": str(d.get_editor_property("title")),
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
        same = [d for d in defs if role_name(d["role"]) == "TRADER" and not d["town"] and d["idle"] and d["walk"]]; why = "the town's trader"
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


EXCLUDED = []
BAD_WORDS = ("prisoner", "captive", "slave", "chain", "shackle", "manacle", "fetter", "jail", "gaol")
ORDINARY = {"TOWNSFOLK", "CHILD", "REFUGEE", "MOURNER", "PILGRIM", "MONK", "BEGGAR", "WORKER", "SAILOR", "DOCKHAND", "FISHER"}


def role_name(r):
    return re.sub(r"[^A-Z_]", "", str(r).split(".")[-1].split(":")[0].upper())


def bad_body(lk, d=None):
    """a body that is no free townsperson: a prisoner's, a captive's, a chained one (by its mesh's, parts' and def's names)"""
    names = [lk.get("mesh") or ""] + list(lk.get("parts") or [])
    if d: names += [d.get("name", ""), d.get("title", "")]
    low = " ".join(names).lower()
    return next((w for w in BAD_WORDS if w in low), None)


def city_def_looks(defs, city, weight):
    """a city's own townsfolk bodies as looks (as their defs wear them): ordinary townspeople only, none in chains"""
    out = []; seen = set()
    for d in defs:
        if d["town"] != city: continue
        rn = role_name(d["role"])
        if rn not in ORDINARY:
            EXCLUDED.append({"city": city, "def": d["name"], "title": d.get("title", ""), "mesh": d["mesh"], "why": f"role {rn}"}); continue
        w_ = bad_body({"mesh": d["mesh"], "parts": d["parts"]}, d)
        if w_:
            EXCLUDED.append({"city": city, "def": d["name"], "title": d.get("title", ""), "mesh": d["mesh"], "why": f"names '{w_}'"}); continue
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
    # (no body in chains in any city's crowd, whatever its source)
    keep_ = []
    for lk in looks:
        w_ = bad_body(lk, lk.get("def"))
        if w_: EXCLUDED.append({"look": lk["name"], "source": lk.get("source"), "mesh": lk["mesh"], "why": f"names '{w_}'"}); continue
        keep_.append(lk)
    looks = keep_
    for e in EXCLUDED: REPORT.append(f"crowd: left out {e}")
    REPORT.append(f"crowd: {len(EXCLUDED)} bodies left out (no ordinary townsperson, or in chains)")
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
                             "clips, the pre-posed copies, their masters' shading", "compatible_made": COMPAT, "excluded": EXCLUDED, "looks": looks}, f, indent=1)
    if COMPAT: REPORT.append(f"crowd: skeletons made compatible: {COMPAT}")
    REPORT.append(f"crowd: -> {OUT_JSON}; now 962 fade (the faded copies of the new bodies' masters), 962 fadecheck, then 869")


# ================================================================================================ lineup (two calls)
LINEUP_TAG = "C24LU"


def lineup_actors():
    """the staged bodies by row: {row: [actor, ...]} (their labels C24LU_<row>_<i>[_p<k>])"""
    rows = {}
    for a in eas.get_all_level_actors():
        lb = a.get_actor_label()
        if lb.startswith(LINEUP_TAG + "_"): rows.setdefault(int(lb.split("_")[1]), []).append(a)
    return rows


def lineup():
    """stage every look (rows of eight, 400 cm apart) and capture them all once: the shaders asked for, to be compiled before lineupshoot"""
    out = PICS; assert out, "963 lineup <dir>"
    os.makedirs(out, exist_ok=True)
    L = json.load(open(OUT_JSON, encoding="utf-8"))["looks"]
    on_scratch()
    for rows in lineup_actors().values():
        for a in rows: eas.destroy_actor(a)
    world = ues.get_editor_world()
    for b0 in range(0, len(L), 8):
        row = b0 // 8
        for i, lk in enumerate(L[b0:b0 + 8]):
            at = O + unreal.Vector((i - 3.5) * 95.0, -row * 400.0, 0.0)
            a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, at, unreal.Rotator(0, 0, 0)); a.set_actor_label(f"{LINEUP_TAG}_{row}_{i}")
            body = a.skeletal_mesh_component; body.set_skinned_asset_and_update(unreal.load_asset(lk["mesh"]))
            comps = []
            for k, pp in enumerate(lk["parts"]):
                pa = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, at, unreal.Rotator(0, 0, 0)); pa.set_actor_label(f"{LINEUP_TAG}_{row}_{i}_p{k}")
                pa.skeletal_mesh_component.set_skinned_asset_and_update(unreal.load_asset(pp)); comps.append(pa.skeletal_mesh_component)
            for sw in lk["swaps"]:
                c = body if sw["part"] < 0 else comps[sw["part"]] if sw["part"] < len(comps) else None
                if c: c.set_material(sw["slot"], unreal.load_asset(sw["material"]))
    # (each row captured once, small, from where lineupshoot will stand: every material drawn, its shaders queued)
    rows = (len(L) + 7) // 8
    staged = lineup_actors()
    for row in sorted(staged):
        cam = eas.spawn_actor_from_class(unreal.SceneCapture2D, O + unreal.Vector(0.0, -row * 400.0 + 560.0, 95.0), unreal.Rotator(roll=0, pitch=0.0, yaw=-90.0))
        try:
            comp = cam.capture_component2d
            rt = unreal.RenderingLibrary.create_render_target2d(world, 400, 140, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
            comp.texture_target = rt; comp.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR
            comp.fov_angle = 70.0; comp.capture_every_frame = False; comp.capture_on_movement = False
            comp.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
            for x in staged[row]: comp.show_only_actor_components(x)
            comp.capture_scene()
            if row == 0: unreal.RenderingLibrary.export_render_target(world, rt, out, "c24_warmup.png")
        finally:
            eas.destroy_actor(cam)
    REPORT.append(f"lineup: {len(L)} looks staged in {rows} rows on the scratch level (not saved); now, after the shaders compile (a minute or more), "
                  f"963 lineupshoot {out}")


def lineupshoot():
    out = PICS; assert out, "963 lineupshoot <dir>"
    os.makedirs(out, exist_ok=True)
    L = json.load(open(OUT_JSON, encoding="utf-8"))["looks"]
    world = ues.get_editor_world()
    assert SCRATCH in world.get_path_name(), "963 lineupshoot: run 963 lineup first (the scratch level is not open)"
    rows = lineup_actors()
    assert rows, "963 lineupshoot: nothing staged (run 963 lineup first)"
    stream = "stream" in sys.argv[3:] or "stream" in ARGS
    if not stream: unreal.SystemLibrary.execute_console_command(world, "r.TextureStreaming 0")
    try:
        for row in sorted(rows):
            acts = rows[row]
            # (the row runs along X; the NPC packs' bodies face +Y: the camera at +Y looking back (953's front), +X to its right)
            cam = eas.spawn_actor_from_class(unreal.SceneCapture2D, O + unreal.Vector(0.0, -row * 400.0 + 560.0, 95.0), unreal.Rotator(roll=0, pitch=0.0, yaw=-90.0))
            try:
                comp = cam.capture_component2d
                rt = unreal.RenderingLibrary.create_render_target2d(world, 1600, 560, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
                comp.texture_target = rt; comp.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR
                comp.fov_angle = 70.0; comp.capture_every_frame = False; comp.capture_on_movement = False
                comp.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
                for x in acts: comp.show_only_actor_components(x)
                for _ in range(3): comp.capture_scene()
                unreal.RenderingLibrary.export_render_target(world, rt, out, f"c24_{row:02d}.png")
            finally:
                eas.destroy_actor(cam)
            batch = L[row * 8:row * 8 + 8]
            REPORT.append(f"lineup: c24_{row:02d}.png (left to right as seen): " + ", ".join(f"{lk['name']} ({'/'.join(c for c in lk['colours'] if c) or 'as worn'})" for lk in batch))
    finally:
        if not stream: unreal.SystemLibrary.execute_console_command(world, "r.TextureStreaming 1")
    for acts in lineup_actors().values():
        for a in acts: eas.destroy_actor(a)
    scratch_done()
    REPORT.append(f"lineupshoot: {len(rows)} sheets into {out} (texture streaming {'on' if stream else 'off'} while shooting); the staged bodies taken away")


try:
    for part in ARGS:
        if part == "crowd": crowd()
        elif part == "lineup": lineup()
        elif part == "lineupshoot": lineupshoot()
        elif part == "rebake": pass
        else: REPORT.append(f"963: no part {part}")
finally:
    for line in REPORT: print("RD963", line); unreal.log("RD963 " + line)
    gc.collect()

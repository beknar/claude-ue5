"""970: the user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), the speed work's assets, by part.

    970_perf25.py bounds [from=<n>] [count=<n>] [only=<part of a mesh's path>] [samples=<n>]   PR 2, fixed skeletal bounds (C++
        RD/RDList25b.cpp, rd.FixedBounds25): every NPC body of brokenspire's generator (the squares' crowd's looks, CrowdLooks24, and every
        townsfolk def, Townsfolk: the townsfolk, the workers and the square's performers are townsfolk defs) measured over the clips it plays
        (a look's idle, walk, talk, clap, sack carry and lead walk; a def's idle, walk and work clips) from its skeleton alone, on the CPU:
        URDNpcMesh25::NpcBoneBox25 evaluates each clip at samples+1 moments (8 by default) into the mesh's bones in its own space and boxes
        them; URDNpcMesh25::NpcSkinMargin25 is how far the skin reaches past the bones, measured once a body (its own and its parts' imported
        bounds past its reference-pose bone box, side by side), and every clip's box is grown by it: a side by its own margin
        while the clip's bones stay within 20 cm of the reference pose's on that side, by the largest beyond. A clip reaching more than 40 cm
        past the reference skin (a fall, lying down) keeps its own box but stays out of the body's fallback box (one over every other clip);
        a box over 450 cm or 350 cm past the reference skin is dropped as implausible and said. No level is opened but brokenspire, no
        actor, component, pose drawn or asset made (the first version posed bodies on the scratch level and copied each pose with Geometry
        Script: in p25 it stalled after 10 of 92 bodies and took the editor down in D3D12 seven hours later). The bodies are taken in their
        sorted order, from=<n> (0) for count=<n> (all) of them: each call merges its bodies into SourceArt/list25/bounds25.json and writes the
        generator's NpcBounds25 from the whole json (a box per (mesh, clip), and one per mesh over all its clips: the fallback for a clip not
        measured), obj gc every 20 bodies; a clip that does not evaluate on its body (no sequence, or a skeleton the body's does not take) is
        said and left out. Minutes for all 92 (most of it loading the clips). The game pads every box by rd.FixedPad25 (5 cm). Run again
        after 963 crowd, 882 or any stage that writes the defs' or looks' meshes or clips. No 869 (nothing made).
    970_perf25.py meshes   PR 2, fewer materials per NPC: a report, no merge. Every crowd look and townsfolk def: its components (the body
        and its parts), each one's material slots, the materials they draw with after the dyes (FRDMatSwap21), the slots of one component that
        draw with the same material (the only merge that loses nothing: their sections could be one), the masters' blend modes; written to
        SourceArt/list25/meshes25.json with the looks over two slots listed. Why no merge is made blind: every slot of the dyed looks is dyed
        on its own (953's and 963's MI_P21_* / MI_C24_* instances on the packs' masters, one per garment), so slots drawing alike are rare and
        an atlas of different garments would need their textures baked into one sheet and the meshes' UVs moved, on the third-party packs'
        meshes the whole crowd and every townsperson share: a mistake there shows on every body in every city, and no picture of it can be
        judged from here. The report says how many slots a merge could save, so a merge is chosen with the pictures in hand.
    970_perf25.py animbp   PR 2, multi-threaded animation: what animates the NPC bodies (the code: a single-node instance on every crowd
        member, townsperson, worker and performer, UAnimSingleNodeInstance: no event graph) and what their clips are (sequences, blend spaces,
        montages: a single node plays any); every Anim Blueprint under /Game/RandomDungeon with its "use multi-threaded animation update"
        (the heroes' and the horse's: not NPCs, listed so a game-thread graph is known); the project's a.ParallelAnimUpdate,
        a.ParallelAnimEvaluation and a.ForceParallelAnimUpdate. Written to SourceArt/list25/animbp25.json.
Run on the editor with any level open (it opens brokenspire)."""
import unreal, sys, os, json, math, gc, time

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else []
OPTS = {a.split("=", 1)[0]: a.split("=", 1)[1] for a in sys.argv[2:] if "=" in a}
for a in ARGS:
    if "=" in a: OPTS[a.split("=", 1)[0]] = a.split("=", 1)[1]
REPORT = []
eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
MAP = "/Game/RandomDungeon/Maps/brokenspire"
SCRATCH = "/Game/RandomLevel/Test/rl_scratch"
SA = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt")
OUT = os.path.join(SA, "list25")


def apath(o): return o.get_path_name().split(".")[0] if o else None


def out_of(r, cls):
    """the value of a class in a call's result (a tuple of outs, or the value)"""
    if isinstance(r, cls): return r
    if isinstance(r, (tuple, list)):
        for x in r:
            if isinstance(x, cls): return x
    return None


def generator():
    w = ues.get_editor_world()
    if not w.get_path_name().startswith(MAP + "."):
        if SCRATCH in w.get_path_name(): les.save_current_level()
        les.load_level(MAP)
        unreal.SystemLibrary.execute_console_command(None, "obj gc")
    w = ues.get_editor_world(); assert w.get_path_name().startswith(MAP + "."), w.get_path_name()
    return next(a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDDungeonGenerator))


def grow(a, b):
    if a is None: return list(b) if b else None
    if b is None: return a
    return [min(a[0], b[0]), min(a[1], b[1]), min(a[2], b[2]), max(a[3], b[3]), max(a[4], b[4]), max(a[5], b[5])]


def size(b): return [round(b[3] - b[0], 1), round(b[4] - b[1], 1), round(b[5] - b[2], 1)] if b else None


def mesh_bounds(m):
    """the mesh's own (imported) bounds as a box, or None"""
    for name in ("get_imported_bounds", "get_bounds"):
        try:
            b = getattr(m, name)()
            o, e = b.get_editor_property("origin"), b.get_editor_property("box_extent")
            return [o.x - e.x, o.y - e.y, o.z - e.z, o.x + e.x, o.y + e.y, o.z + e.z]
        except Exception:
            continue
    return None


# ================================================================================================ the NPC bodies read (brokenspire, nothing saved)
def npc_bodies():
    """mesh path -> {"parts": [paths], "clips": {path: [who]}, "who": [names]}"""
    g = generator()
    out = {}
    def add(mesh, parts, clips, who):
        if not mesh: return
        e = out.setdefault(apath(mesh), {"parts": [], "clips": {}, "who": []})
        for p in parts:
            if p and apath(p) not in e["parts"]: e["parts"].append(apath(p))
        for c in clips:
            if c: e["clips"].setdefault(apath(c), []).append(who)
        e["who"].append(who)
    for lk in g.get_editor_property("crowd_looks24"):
        add(lk.get_editor_property("mesh"), list(lk.get_editor_property("parts")),
            [lk.get_editor_property(k) for k in ("idle", "walk", "talk", "clap", "sack_carry", "lead_walk")], "look " + str(lk.get_editor_property("name")))
    for d in g.get_editor_property("townsfolk"):
        wc = d.get_editor_property("work_clips"); clips = [d.get_editor_property("idle"), d.get_editor_property("walk")]
        try:
            for k in wc.keys(): clips.append(wc[k])
        except Exception:
            pass
        add(d.get_editor_property("mesh"), list(d.get_editor_property("parts")), clips, "def " + str(d.get_editor_property("name")))
    del g
    return out


# (a side's own skin margin while the clip's bones stay within REACH_SIDE of the reference pose's bones on that side, the largest margin
# beyond; a clip box past the reference skin by more than FALLBACK_REACH stays out of the body's fallback box; dropped as implausible past
# MAX_REACH or MAX_SIZE (cm))
REACH_SIDE = 20.0
FALLBACK_REACH = 40.0
MAX_REACH = 350.0
MAX_SIZE = 450.0


def bounds():
    only = OPTS.get("only", "")
    first = int(OPTS.get("from", "0")); count = int(OPTS.get("count", "0")); samples = int(OPTS.get("samples", "8"))
    bodies = npc_bodies()
    if only: bodies = {k: v for k, v in bodies.items() if only.lower() in k.lower()}
    keys = sorted(bodies)
    todo = keys[first:first + count] if count > 0 else keys[first:]
    REPORT.append(f"bounds: {len(keys)} bodies; this call {len(todo)} (from {first}), {sum(len(bodies[k]['clips']) for k in todo)} (body, clip) pairs, "
                  f"{samples + 1} moments each, from the skeleton")
    jp = os.path.join(OUT, "bounds25.json")
    old = {}
    if os.path.exists(jp):
        try: old = json.load(open(jp, encoding="utf-8")).get("bodies", {})
        except Exception: old = {}
    t0 = time.time()
    for mi, mp in enumerate(todo):
        e = bodies[mp]
        m = unreal.load_asset(mp)
        if not m: REPORT.append(f"bounds: {mp} does not load"); continue
        parts = [unreal.load_asset(p) for p in e["parts"]]
        parts = [p for p in parts if p]
        # (r25: one margin, the largest side's (the knights' 45 cm), on every side of every clip, and the per-mesh box taken over every clip
        # with the death clip in it (its fall moves the root 1 m and lays the body 2 m along the ground): every fallback box stood up to 257 cm
        # past the mesh's own bounds. Now each side keeps its own margin, the largest only where the clip's bones go past the reference pose's
        # bones on that side; a clip reaching far (a fall, lying down) keeps its own box but stays out of the body's fallback box; an
        # implausible clip box is dropped and said)
        ref = list(unreal.RDNpcMesh25.npc_ref_bone_box25(m))
        mg = list(unreal.RDNpcMesh25.npc_skin_margin25(m, parts))
        if len(ref) != 6 or len(mg) != 6: REPORT.append(f"bounds: {mp} has no skeleton"); continue
        mmax = max(mg)
        skin = [ref[0] - mg[0], ref[1] - mg[1], ref[2] - mg[2], ref[3] + mg[3], ref[4] + mg[4], ref[5] + mg[5]]
        res = {"parts": e["parts"], "who": e["who"][:6], "who_n": len(e["who"]), "margin": [round(v, 1) for v in mg], "ref_skin": [round(v, 1) for v in skin],
               "clips": {}, "not_played": [], "reaching": [], "own": mesh_bounds(m)}
        union = list(skin)
        for cp in sorted(e["clips"]):
            anim = unreal.load_asset(cp)
            if not anim: res["not_played"].append({"clip": cp.split("/")[-1], "why": "does not load"}); continue
            bb = list(unreal.RDNpcMesh25.npc_bone_box25(m, anim, samples))
            if len(bb) != 6: res["not_played"].append({"clip": cp.split("/")[-1], "why": "not a sequence, or another skeleton"}); continue
            cb = []
            for i in range(6):
                beyond = (ref[i] - bb[i]) if i < 3 else (bb[i] - ref[i])
                g_ = mg[i] if beyond <= REACH_SIDE else mmax
                cb.append(bb[i] - g_ if i < 3 else bb[i] + g_)
            reach = max(max(skin[i] - cb[i] for i in range(3)), max(cb[i] - skin[i] for i in range(3, 6)))
            sz = size(cb)
            if any(v != v for v in cb) or max(sz) > MAX_SIZE or reach > MAX_REACH:
                res["not_played"].append({"clip": cp.split("/")[-1], "why": f"implausible box (size {sz}, {reach:.0f} cm past the reference skin)"})
                unreal.log_warning(f"RD970 bounds: {mp.split('/')[-1]} {cp.split('/')[-1]}: implausible box {sz}, {reach:.0f} cm past its reference skin: left out")
                continue
            res["clips"][cp] = {"box": [round(v, 1) for v in cb], "size": sz, "samples": samples + 1, "reach": round(reach, 1)}
            if reach > FALLBACK_REACH: res["reaching"].append({"clip": cp.split("/")[-1], "reach": round(reach, 1)})
            else: union = grow(union, cb)
        res["box"] = [round(v, 1) for v in union]; res["size"] = size(union); res["own_size"] = size(res["own"])
        old[mp] = res
        if mi % 20 == 19:
            gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
            unreal.log(f"RD970 bounds: {mi + 1}/{len(todo)} bodies, {time.time() - t0:.0f} s")
    results = old
    os.makedirs(OUT, exist_ok=True)
    with open(jp, "w", encoding="utf-8", newline="\n") as f:
        json.dump({"_about": "970 bounds: each NPC body's box (its own space, cm: min x y z, max x y z) over its clips: its bones evaluated on the CPU at "
                             f"{samples + 1} moments of each clip, grown by its skin's margin past the reference pose's bones; 'own' the mesh's imported bounds",
                   "bodies": results}, f, indent=1)
    # (onto the generator: every body the json holds, this call's and the earlier calls')
    g = generator()
    arr = []; n_clip = 0
    for mp, res in sorted(results.items()):
        if not res.get("box"): continue
        m = unreal.load_asset(mp)
        if not m: continue
        def entry(clip, b, n):
            x = unreal.RDNpcBounds25()
            x.set_editor_property("mesh", m); x.set_editor_property("clip", unreal.load_asset(clip) if clip else None)
            x.set_editor_property("min", unreal.Vector(b[0], b[1], b[2])); x.set_editor_property("max", unreal.Vector(b[3], b[4], b[5]))
            x.set_editor_property("samples", int(n)); return x
        arr.append(entry(None, res["box"], sum(c["samples"] for c in res["clips"].values())))
        for cp, c in sorted(res["clips"].items()):
            arr.append(entry(cp, c["box"], c["samples"])); n_clip += 1
    g.set_editor_property("npc_bounds25", arr)
    g.modify(); les.save_current_level()
    grew = []
    for mp, res in results.items():
        if res.get("box") and res.get("own"):
            b, o = res["box"], res["own"]
            grew.append((max(o[0] - b[0], o[1] - b[1], o[2] - b[2], b[3] - o[3], b[4] - o[4], b[5] - o[5]), mp))
    grew.sort(reverse=True)
    np_ = sum(len(r["not_played"]) for r in results.values())
    REPORT.append(f"bounds: this call {len(todo)} bodies in {time.time() - t0:.0f} s; on brokenspire's generator {len(arr)} boxes "
                  f"({sum(1 for r in results.values() if r.get('box'))} of {len(keys)} bodies, {n_clip} clips); {np_} clips left out (said in the json)")
    REPORT.append("bounds: margins (cm, -x -y -z +x +y +z) " + ", ".join(f"{p.split('/')[-1]} {r['margin']}" for p, r in sorted(results.items(), key=lambda x: -max(x[1].get("margin") or [0]))[:4]))
    rc = sorted(((c["reach"], p.split("/")[-1], c["clip"]) for p, r in results.items() for c in r.get("reaching", [])), reverse=True)
    REPORT.append(f"bounds: {len(rc)} clips reach past {FALLBACK_REACH:.0f} cm (their own boxes, kept out of the bodies' fallback boxes): "
                  + ", ".join(f"{b} {c} {d:.0f}" for d, b, c in rc[:6]))
    REPORT.append("bounds: the bodies' fallback boxes past the meshes' own bounds by most (cm): " + ", ".join(f"{p.split('/')[-1]} {d:.0f}" for d, p in grew[:8]))
    if first + len(todo) < len(keys): REPORT.append(f"bounds: next call from={first + len(todo)}")
    REPORT.append(f"bounds: -> {jp}")
    del g, arr


# ================================================================================================ the material slots (a report)
def meshes():
    g = generator()
    defs = []
    for lk in g.get_editor_property("crowd_looks24"):
        defs.append(("look", str(lk.get_editor_property("name")), lk.get_editor_property("mesh"), list(lk.get_editor_property("parts")), list(lk.get_editor_property("swaps"))))
    for d in g.get_editor_property("townsfolk"):
        defs.append(("def", str(d.get_editor_property("name")), d.get_editor_property("mesh"), list(d.get_editor_property("parts")), list(d.get_editor_property("material_swaps"))))
    del g
    blend = {}
    def blend_of(mat):
        p = apath(mat)
        if p in blend: return blend[p]
        b = mat.get_base_material() if mat else None
        v = str(b.get_editor_property("blend_mode")).split(".")[-1] if b else "?"
        blend[p] = v; return v
    rows = []; tot_slots = tot_comps = tot_save = 0
    for kind, name, mesh, parts, swaps in defs:
        if not mesh: continue
        comps = []
        for pi_, sk in [(-1, mesh)] + list(enumerate(parts)):
            if not sk: continue
            mats = [s.material_interface for s in sk.get_editor_property("materials")]
            for s in swaps:
                if int(s.get_editor_property("part")) == pi_ and 0 <= int(s.get_editor_property("slot")) < len(mats) and s.get_editor_property("material"):
                    mats[int(s.get_editor_property("slot"))] = s.get_editor_property("material")
            paths = [apath(m) for m in mats]
            same = len(paths) - len(set(paths))
            comps.append({"mesh": apath(sk).split("/")[-1], "slots": len(paths), "materials": [p.split("/")[-1] if p else None for p in paths],
                          "alike_slots": same, "blend": sorted({blend_of(m) for m in mats if m})})
        n = sum(c["slots"] for c in comps); save = sum(c["alike_slots"] for c in comps)
        rows.append({"kind": kind, "name": name, "components": len(comps), "slots": n, "lossless_saving": save, "comps": comps})
        tot_slots += n; tot_comps += len(comps); tot_save += save
    over2 = [r for r in rows if r["slots"] > 2]
    REPORT.append(f"meshes: {len(rows)} looks and defs, {tot_comps} skinned components, {tot_slots} slots (draws per body at its first level); "
                  f"{len(over2)} over two slots; slots drawing alike within one component (a merge that loses nothing): {tot_save}")
    hist = {}
    for r in rows: hist[r["slots"]] = hist.get(r["slots"], 0) + 1
    REPORT.append("meshes: looks by slots " + ", ".join(f"{k}: {v}" for k, v in sorted(hist.items())))
    REPORT.append("meshes: the most: " + ", ".join(f"{r['name']} {r['slots']} ({r['components']} comps)" for r in sorted(rows, key=lambda r: -r["slots"])[:8]))
    REPORT.append("meshes: no merge made: every dyed slot is its own garment's instance; an atlas needs their textures baked into one sheet and the "
                  "packs' shared meshes' UVs moved, judged in pictures (see the docstring)")
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "meshes25.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump({"_about": "970 meshes: each crowd look's and townsfolk def's skinned components, their slots and the materials drawn after the "
                             "dyes; alike_slots: slots of one component drawing the same material (a lossless merge's saving)",
                   "total": {"rows": len(rows), "components": tot_comps, "slots": tot_slots, "lossless_saving": tot_save, "over_two": len(over2)},
                   "rows": rows}, f, indent=1)
    REPORT.append(f"meshes: -> {os.path.join(OUT, 'meshes25.json')}")


# ================================================================================================ what animates them (a report)
def animbp():
    g = generator()
    kinds = {}
    def kind_of(a):
        return a.get_class().get_name() if a else None
    for lk in g.get_editor_property("crowd_looks24"):
        for k in ("idle", "walk", "talk", "clap", "sack_carry", "lead_walk"):
            c = kind_of(lk.get_editor_property(k))
            if c: kinds[c] = kinds.get(c, 0) + 1
    for d in g.get_editor_property("townsfolk"):
        cl = [d.get_editor_property("idle"), d.get_editor_property("walk")]
        try:
            wc = d.get_editor_property("work_clips"); cl += [wc[k] for k in wc.keys()]
        except Exception:
            pass
        for a in cl:
            c = kind_of(a)
            if c: kinds[c] = kinds.get(c, 0) + 1
    del g
    REPORT.append(f"animbp: the NPC bodies play on a single-node instance (UAnimSingleNodeInstance, set in code: RDCrowd24.cpp, RDTownGame.cpp, "
                  f"RDList24h.cpp); their clips by class: {kinds}")
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    bps = []
    try:
        found = ar.get_assets_by_class(unreal.TopLevelAssetPath("/Script/Engine", "AnimBlueprint"), True)
    except Exception:
        found = []
    for ad in found:
        p = str(ad.package_name)
        if not p.startswith("/Game/RandomDungeon"): continue
        a = unreal.load_asset(p)
        if not a: continue
        mt = None
        for k in ("use_multi_threaded_animation_update", "b_use_multi_threaded_animation_update"):
            try: mt = bool(a.get_editor_property(k)); break
            except Exception: continue
        bps.append({"path": p, "multi_threaded_update": mt})
    REPORT.append(f"animbp: {len(bps)} Anim Blueprints under /Game/RandomDungeon (heroes, horse: none an NPC's); multi-threaded off: "
                  f"{[b['path'].split('/')[-1] for b in bps if b['multi_threaded_update'] is False]}")
    cv = {k: unreal.SystemLibrary.get_console_variable_int_value(k) for k in ("a.ParallelAnimUpdate", "a.ParallelAnimEvaluation", "a.ForceParallelAnimUpdate")}
    REPORT.append(f"animbp: {cv}")
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "animbp25.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump({"_about": "970 animbp: what animates the NPC bodies and the project's Anim Blueprints", "npc_instance": "UAnimSingleNodeInstance",
                   "npc_clip_classes": kinds, "anim_blueprints": bps, "cvars": cv}, f, indent=1)


try:
    for part in ARGS:
        if part == "bounds": bounds()
        elif part == "meshes": meshes()
        elif part == "animbp": animbp()
        elif "=" in part: pass
        else: REPORT.append(f"970: no part {part}")
finally:
    for line in REPORT: print("RD970", line); unreal.log("RD970 " + line)
    gc.collect()

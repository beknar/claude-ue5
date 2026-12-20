"""The heroes' animations for the three.js viewer (the user's of 2026-11-12: "put all of the heroes into the three.js viewer so their
animations can be viewed ... there should be a choice as to which hero to view"): each hero of the hero menu exported from the
game as glTF, her mesh once (her skeleton, skin weights and base colour: the exporter's simple material bake; its default bake
of proxy materials crashed the editor, an assertion in a shared pointer) and every clip on her skeleton (the asset registry's
AnimSequences whose skeleton is hers: locomotion, attacks, spells, the rider's and the swim clips), each without its mesh.
pipeline/blender_numpy/hero_viewer.py then merges each hero's clips onto her mesh and writes the page.
Writes <out>/<Hero>/mesh.glb, <out>/<Hero>/clips/<clip>.glb and <out>/<Hero>/clips.json (the clips' names, assets, lengths).
The user's of 2026-12-19 ("the current player models used in the latest shipping game, plus a way to play all animations that
they use ... if the animation is used with a weapon, display the weapon"):
  --cooked <ReferencedSet.txt>  only the clips the shipping cook took (the cook's Metadata/ReferencedSet.txt: every package
                                cooked from the package's maps, lower case), the rest counted and left out;
  --weapons                     the open map's generator read (its Heroes' Weapons, LockedWeapons, LaterWeapons and every
                                item's WeaponFits for the hero): each weapon's mesh (and off-hand mesh, flail head and link)
                                exported once into <out>/weapons/<name>.glb, and <out>/<Hero>/weapons.json: its name, type,
                                hand bone and grip (the game's FTransform, in Unreal's axes and cm), the clips it attacks with;
                                <out>/<Hero>/check.json: for a few weapons the mesh's origin and its box's far corner where the
                                game puts them in her hand at its first blow's hit time (the clip evaluated on her mesh by
                                AnimPose, her bone's component transform times the grip), in glTF's axes and metres, for the
                                viewer's test (hero_viewer.py's page compares its own).
  --collect                     only the weapons read (into <out>/<Hero>/weapons_src.json: the meshes by asset path) and
                                check.json written, nothing exported. On 5.9 the exporter's material bake asserted (a shared
                                pointer, SharedPointer.h 1133) with mistward_castle open; so the weapons are read on the castle
                                with --collect, and the export runs on an empty level, taking each hero's weapons_src.json.
On 5.9 the bake also took the editor down on some packs' weapon materials (Medieval Weapons VOL2's every time, alone in a fresh
editor too): each weapon is exported unbaked first and baked only when that has no picture; a bake that crashed is marked
(<out>/weapons/_nobake.txt) and the run started again exports the rest; a weapon left without a picture is painted from its
material (_paint.json, its base-colour texture or colour parameter; hero_viewer.py puts it in the page's GLB). The whole
export, crash-safe (the read on the castle, then the export run again until it ends): pipeline/hero_viewer_export.ps1.
  --clips <part,part>           (the list of 2026-12-19) only the clips whose name holds one of the parts, exported over the
                                hero's earlier export: her clips.json keeps every other clip's line, so a PR that changes a few
                                clips audits them in minutes (anim30_measure.py, hero_viewer_audit30.py).
Args: <out dir> [hero,hero,...] [--cooked <file>] [--weapons] [--collect] [--clips <part,part>]"""
import json, os, sys, unreal
ARGS = sys.argv[1:]
COOKED, WEAPONS, COLLECT = None, False, False
if "--cooked" in ARGS:
    i = ARGS.index("--cooked"); COOKED = {l.strip() for l in open(ARGS[i + 1], encoding="utf-8") if l.startswith("/")}; del ARGS[i:i + 2]
if "--weapons" in ARGS: ARGS.remove("--weapons"); WEAPONS = True
CLIPS = []
if "--clips" in ARGS:
    i = ARGS.index("--clips"); CLIPS = [c.lower() for c in ARGS[i + 1].split(",") if c]; del ARGS[i:i + 2]
if "--collect" in ARGS: ARGS.remove("--collect"); COLLECT = WEAPONS = True
OUT = ARGS[0] if ARGS else os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "HeroViewer")
ONLY = [h for a in ARGS[1:] for h in a.split(",") if h]
# (the hero menu's six and their rigs: hero_rigs.py, shared with 913 and 921)
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hero_rigs, importlib
importlib.reload(hero_rigs)
HERO_RIG = hero_rigs.HERO_RIG
ar = unreal.AssetRegistryHelpers.get_asset_registry()
REPORT = []


def options(mesh, small=False):
    o = unreal.GLTFExportOptions()
    o.set_editor_property("bake_material_inputs", unreal.GLTFMaterialBakeMode.SIMPLE if mesh else unreal.GLTFMaterialBakeMode.DISABLED)
    o.set_editor_property("export_proxy_materials", False)
    # (5.9, 2026-12-19: a static mesh's export asserted (SharedPointer.h 1133) three times with the default material variants'
    # mode, USE_MESH_DATA; with none it exports. A weapon's bake at the size the exporter picks was 75 MB for a dagger: 512)
    o.set_editor_property("export_material_variants", unreal.GLTFMaterialVariantMode.NONE)
    if small: o.set_editor_property("default_material_bake_size", unreal.GLTFMaterialBakeSize(x=512, y=512, auto_detect=False))
    o.set_editor_property("export_preview_mesh", bool(mesh) and not small)
    o.set_editor_property("export_level_sequences", False); o.set_editor_property("export_cameras", False); o.set_editor_property("export_lights", False)
    return o


def export(asset, path, mesh, small=False):
    r = unreal.GLTFExporter.export_to_gltf(asset, path, options(mesh, small), set())
    errs = list(r.get_editor_property("errors")) if r else ["no result"]
    return os.path.exists(path) and not errs, errs


def gp(s, name, default=None):
    try: return s.get_editor_property(name)
    except Exception: return default


def pkg(obj):
    """an asset's package name ("/Game/A/B"), or None"""
    return obj.get_path_name().split(".")[0] if obj else None


def xf(t):
    """an FTransform as the game holds it: Unreal's axes, cm"""
    tr, q, s = t.translation, t.rotation, t.scale3d
    return {"t": [tr.x, tr.y, tr.z], "q": [q.x, q.y, q.z, q.w], "s": [s.x, s.y, s.z]}


def to_gltf(v):
    """a point in Unreal's component space (cm, left-handed, Z up) in glTF's (m, right-handed, Y up): the exporter's own
    conversion (x, z, y) and its 0.01"""
    return [round(v.x * 0.01, 5), round(v.z * 0.01, 5), round(v.y * 0.01, 5)]


WEAPON_FILES = {}                       # (a static mesh's path -> its file under <out>/weapons, exported once)


WDIR = os.path.join(OUT, "weapons")
TRYING, NOBAKE = os.path.join(WDIR, "_trying.txt"), os.path.join(WDIR, "_nobake.txt")
# (every export is marked while it runs ("<kind>|<what>": bake, plain, mesh, meshplain, clip): an export that took the editor
# down left its marker, and the next run does it another way or leaves it out: a weapon's bake is left out (untextured, but
# there), a weapon whose plain export crashed is left out, a hero's mesh is exported unbaked (and left out if that crashed
# too), a clip is left out. Every weapon file already written is kept, so a run after a crash goes on where it stopped;
# a line with no kind is an older run's bake (PR #308's review: only the bake was marked, and any other crash came again
# at every one of the driver's 30 runs))
os.makedirs(WDIR, exist_ok=True)
if not COLLECT and os.path.exists(TRYING):
    open(NOBAKE, "a", encoding="utf-8").write(open(TRYING, encoding="utf-8").read().strip() + "\n"); os.remove(TRYING)
CRASHED = {(l.strip() if "|" in l else "bake|" + l.strip()) for l in open(NOBAKE, encoding="utf-8") if l.strip()} \
    if os.path.exists(NOBAKE) else set()
NO_BAKE = {k for k in CRASHED if k.startswith("bake|")}


def guarded(key, fn):
    """fn() with the crash marker naming it (key "<kind>|<what>") while it runs"""
    open(TRYING, "w", encoding="utf-8").write(key)
    try: return fn()
    finally:
        if os.path.exists(TRYING): os.remove(TRYING)


# (which mesh each weapon file holds: a file is used again only if it is that mesh's, unchanged since (its package file's
# time). Stems are made unique in the order a run meets the meshes, so a stem alone could name another mesh's file from an
# earlier run, or an old export of a mesh changed since (PR #308's review))
SOURCES_FILE = os.path.join(WDIR, "_sources.json")
SOURCES = json.load(open(SOURCES_FILE, encoding="utf-8")) if os.path.exists(SOURCES_FILE) else {}
CONTENT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())


def stamp(p):
    """a /Game asset's package file's time (None for another mount: compared by path alone)"""
    pk = p.split(".")[0]
    if not pk.startswith("/Game/"): return None
    f = os.path.join(CONTENT, pk[len("/Game/"):] + ".uasset")
    return round(os.path.getmtime(f), 1) if os.path.exists(f) else None


def weapon_file(p):
    """a static mesh (by its object path) exported once into <out>/weapons: its file's stem, or None"""
    if not p: return None
    if p in WEAPON_FILES: return WEAPON_FILES[p]
    stem, src = p.split(".")[-1], {"path": p, "stamp": stamp(p)}
    while stem in WEAPON_FILES.values() or (stem in SOURCES and SOURCES[stem]["path"] != p): stem += "_"
    f = os.path.join(WDIR, stem + ".glb")
    if os.path.exists(f) and SOURCES.get(stem) == src: WEAPON_FILES[p] = stem; paint(p, stem, f); return stem
    if "plain|" + p in CRASHED: REPORT.append(f"weapon mesh {p} took the editor down before: left out"); WEAPON_FILES[p] = None; return None
    PAINT.pop(stem, None)                   # (its colours found again for the file made now)
    sm = unreal.load_asset(p)
    if not sm: REPORT.append(f"weapon mesh {p} not found"); WEAPON_FILES[p] = None; return None
    unreal.RDEditorPlay.finish_asset_compiles()
    os.makedirs(WDIR, exist_ok=True)
    # (5.9, 2026-12-19: the material bake asserted (SharedPointer.h 1133) on some packs' materials (the Vikings' knife, Hive
    # Sherwood's sword: a subsurface shading model) and took the editor down. Unbaked, a material whose base colour is a plain
    # texture keeps it: each mesh is exported unbaked first, and baked (into a file of its own, kept only if it came out) only
    # when the unbaked one has no picture)
    tmp = f + ".plain.glb"
    ok, errs = guarded("plain|" + p, lambda: export(sm, tmp, False))
    if not ok: REPORT.append(f"weapon mesh {p} did not export {errs[:1]}"); WEAPON_FILES[p] = None; return None
    if not glb_has_images(tmp) and "bake|" + p not in NO_BAKE:
        bake = f + ".bake.glb"
        ok, errs = guarded("bake|" + p, lambda: export(sm, bake, True, small=True))
        if ok: os.replace(bake, f); os.remove(tmp); BAKED.append(stem)
    if os.path.exists(tmp):
        os.replace(tmp, f)
    WEAPON_FILES[p] = stem
    SOURCES[stem] = src; json.dump(SOURCES, open(SOURCES_FILE, "w", encoding="utf-8"), indent=1)
    paint(p, stem, f)
    return stem


BAKED, PLAIN = [], []
PAINT_FILE, TEX_DIR = os.path.join(WDIR, "_paint.json"), os.path.join(WDIR, "_tex")
PAINT = json.load(open(PAINT_FILE, encoding="utf-8")) if os.path.exists(PAINT_FILE) else {}
BASE_SUFFIX = ("_c", "_basecolor", "_base_color", "_bc", "_d", "_diffuse", "_albedo", "_color", "_col")
COLOUR_PARAMS = ("Color", "BaseColor", "Base Color", "Base_Color", "Tint", "Albedo", "Colour")


def paint(p, stem, f):
    """a weapon file with no picture (its material's bake crashed the editor, or its colour is a parameter): each material's
    base colour found on the game's own material, for the page to paint on it by the material's name. Written to
    <out>/weapons/_paint.json ({stem: {material: {"tex": <name>} or {"color": [r, g, b] linear}}}), the textures as the
    engine's own export of their top mip (RenderingLibrary.export_texture2d: Radiance RGBE, linear) in <out>/weapons/_tex;
    hero_viewer.py makes them sRGB JPEGs. (The texture exporters were not used: TGA's asserted on a source format, list 23.)"""
    if stem in PAINT or glb_has_images(f): return
    sm = unreal.load_asset(p); out = {}
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    for s in sm.static_materials if sm else []:
        m = s.material_interface
        if not m: continue
        texs = [t for t in unreal.MaterialEditingLibrary.get_material_used_textures(m) if isinstance(t, unreal.Texture2D)]
        base = [t for t in texs if t.get_name().lower().endswith(BASE_SUFFIX) and "blood" not in t.get_name().lower()]
        if base:
            t = base[0]; os.makedirs(TEX_DIR, exist_ok=True)
            if not os.path.exists(os.path.join(TEX_DIR, t.get_name() + ".hdr")):
                unreal.RenderingLibrary.export_texture2d(world, t, TEX_DIR, t.get_name() + ".hdr")
            out[m.get_name()] = {"tex": t.get_name(), "slot": str(s.material_slot_name)}
            continue
        col = None
        if isinstance(m, unreal.MaterialInstance):
            for v in m.get_editor_property("vector_parameter_values") or []:
                if str(v.parameter_info.name) in COLOUR_PARAMS: col = v.parameter_value; break
        if col is None:
            for n in COLOUR_PARAMS:
                try:
                    c = unreal.MaterialEditingLibrary.get_material_default_vector_parameter_value(m.get_base_material(), n)
                    if c and (c.r or c.g or c.b): col = c; break
                except Exception: pass
        if col is not None: out[m.get_name()] = {"color": [round(col.r, 4), round(col.g, 4), round(col.b, 4)], "slot": str(s.material_slot_name)}
    PAINT[stem] = out
    json.dump(PAINT, open(PAINT_FILE, "w", encoding="utf-8"), indent=1)
    if not out: PLAIN.append(stem)


def glb_has_images(path):
    import struct
    raw = open(path, "rb").read(); n = struct.unpack("<I", raw[12:16])[0]
    return bool(json.loads(raw[20:20 + n]).get("images"))


def generator():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
        if a.get_class().get_name() == "RDDungeonGenerator" and gp(a, "heroes"): return a
    return None


GEN = generator() if WEAPONS else None
if COLLECT and not GEN: REPORT.append("--collect: no generator with heroes on the open map: no weapons read")


def weapons_of(hero):
    """every weapon def the game gives her on this map, with where it comes from: (def, source)"""
    out = []
    for h in gp(GEN, "heroes", []):
        if str(gp(h, "name")) != hero: continue
        for src in ("weapons", "locked_weapons", "later_weapons"):
            for w in gp(h, src, []) or []: out.append((w, {"weapons": "start", "locked_weapons": "unlocked", "later_weapons": "later"}[src]))
    for it in gp(GEN, "items", []) or []:
        for fit in gp(it, "weapon_fits", []) or []:
            if str(gp(fit, "hero")) == hero: out.append((gp(fit, "weapon"), "found:" + str(gp(it, "name", ""))))
    return out


def weapon_entry(w, source):
    e = {"name": str(gp(w, "name")), "label": gp(w, "label", "") or "", "type": gp(w, "weapon_type", "") or "", "source": source,
         "spell": bool(gp(w, "spell", False)), "scroll": bool(gp(w, "scroll", False)),
         "damage_type": str(gp(w, "damage_type", "")).split(".")[-1],
         "mesh": path(gp(w, "mesh")), "bone": str(gp(w, "hand_bone")), "grip": xf(gp(w, "grip")),
         "attacks": [pkg(a) for a in gp(w, "attacks", []) or [] if a], "hit_times": list(gp(w, "hit_times", []) or [])}
    om = gp(w, "off_hand_mesh")
    if om: e["off"] = {"mesh": path(om), "bone": str(gp(w, "off_hand_bone")), "grip": xf(gp(w, "off_hand_grip"))}
    head = gp(w, "flail_head29")
    if head and (gp(w, "flail_links29", 0) or 0) > 0:
        tip = gp(w, "flail_tip29")
        e["flail"] = {"head": path(head), "link": path(gp(w, "flail_link29")), "links": int(gp(w, "flail_links29")),
                      "pitch": float(gp(w, "flail_pitch29")), "tip": [tip.x, tip.y, tip.z]}
    return e, gp(w, "mesh")


def path(obj):
    return obj.get_path_name() if obj else None


def exported(e):
    """a weapons_src.json entry with its meshes' paths exported and replaced by their files' stems"""
    e = dict(e); e["mesh"] = weapon_file(e["mesh"])
    if e.get("off"): e["off"] = dict(e["off"], mesh=weapon_file(e["off"]["mesh"]))
    if e.get("flail"): e["flail"] = dict(e["flail"], head=weapon_file(e["flail"]["head"]), link=weapon_file(e["flail"]["link"]))
    return e


def check_points(mesh, entry, sm):
    """where the game puts the weapon's origin and its box's far corner at its first blow's hit time, in glTF's frame"""
    if not sm or not entry["attacks"]: return None
    seq = unreal.load_asset(entry["attacks"][0])
    if not isinstance(seq, unreal.AnimSequence): return None
    t = min(entry["hit_times"][0] if entry["hit_times"] else seq.get_play_length() * 0.5, seq.get_play_length())
    o = unreal.AnimPoseEvaluationOptions(); o.set_editor_property("optional_skeletal_mesh", mesh)
    # (root motion not folded in: with it (the default) the Warrior's shield attack had its root at 0 and the Warlock's slash
    # at her reference pose's, both clips Force Root Lock to the reference pose; without it both stand at the reference pose's
    # root, as the game holds them)
    o.set_editor_property("incorporate_root_motion_into_pose", False)
    pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(seq, t, o)
    bone = unreal.AnimPoseExtensions.get_bone_pose(pose, entry["bone"], unreal.AnimPoseSpaces.WORLD)
    g = unreal.Transform(unreal.Vector(*entry["grip"]["t"]), unreal.Quat(*entry["grip"]["q"]).rotator(), unreal.Vector(*entry["grip"]["s"]))
    w = unreal.MathLibrary.compose_transforms(g, bone)    # (the grip in the bone, then the bone in her component space)
    far = sm.get_bounding_box().max
    return {"weapon": entry["name"], "clip": entry["attacks"][0], "time": round(t, 4), "bone": entry["bone"],
            "origin": to_gltf(unreal.MathLibrary.transform_location(w, unreal.Vector(0, 0, 0))), "far_local": to_gltf(far),
            "far": to_gltf(unreal.MathLibrary.transform_location(w, far))}


all_seqs = ar.get_assets(unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "AnimSequence")]))
for hero, rig in HERO_RIG.items():
    if ONLY and hero not in ONLY: continue
    mesh = unreal.load_asset(f"/Game/JRPG/Character/SK_JRPG_{rig}")
    if not mesh: REPORT.append(f"{hero}: no mesh SK_JRPG_{rig}"); continue
    sk = mesh.get_editor_property("skeleton").get_path_name()
    d = os.path.join(OUT, hero); os.makedirs(os.path.join(d, "clips"), exist_ok=True)
    if GEN:
        ws, checks = [], []
        for w, src in weapons_of(hero):
            e, sm = weapon_entry(w, src); ws.append(e)
            # (a check for a few weapons held in her hand, one clip each, different meshes)
            if sm and len(checks) < 5 and e["attacks"] and not any(c["mesh"] == e["mesh"] for c in checks):
                try:
                    c = check_points(mesh, e, sm)
                    if c: c["mesh"] = e["mesh"]; checks.append(c)
                except Exception as ex: REPORT.append(f"{hero}: check of {e['name']} failed {ex}")
        json.dump({"hero": hero, "weapons": ws}, open(os.path.join(d, "weapons_src.json"), "w"), indent=1)
        json.dump(checks, open(os.path.join(d, "check.json"), "w"), indent=1)
        REPORT.append(f"{hero}: {len(ws)} weapons read ({sum(1 for e in ws if e['mesh'])} with a mesh), {len(checks)} checks")
    if COLLECT: continue
    src_path = os.path.join(d, "weapons_src.json")
    if WEAPONS and os.path.exists(src_path):
        ws = [exported(e) for e in json.load(open(src_path, encoding="utf-8"))["weapons"]]
        json.dump({"hero": hero, "weapons": ws}, open(os.path.join(d, "weapons.json"), "w"), indent=1)
        REPORT.append(f"{hero}: weapons.json, {len({e['mesh'] for e in ws if e['mesh']})} meshes")
    os.makedirs(os.path.join(d, "clips"), exist_ok=True)
    for f in os.listdir(os.path.join(d, "clips")):                      # (a run's clips only, no older ones; --clips: only theirs)
        if not CLIPS or any(c in f.lower() for c in CLIPS): os.remove(os.path.join(d, "clips", f))
    unreal.RDEditorPlay.finish_asset_compiles()
    mesh_glb = os.path.join(d, "mesh.glb")
    if "meshplain|" + hero in CRASHED: REPORT.append(f"{hero}: her mesh took the editor down baked and unbaked: left out"); continue
    if CLIPS and os.path.exists(mesh_glb):
        ok, errs = True, []                                          # (--clips: her mesh is the earlier export's, not baked again)
        REPORT.append(f"{hero}: her mesh kept from the earlier export")
    elif "mesh|" + hero in CRASHED:
        ok, errs = guarded("meshplain|" + hero, lambda: export(mesh, mesh_glb, False))
        REPORT.append(f"{hero}: her mesh's bake took the editor down before: exported unbaked")
    else:
        ok, errs = guarded("mesh|" + hero, lambda: export(mesh, mesh_glb, True))
    if not ok: REPORT.append(f"{hero}: the mesh did not export {errs}"); continue
    clips, failed, uncooked = [], [], 0
    for a in sorted(all_seqs, key=lambda x: str(x.package_name)):
        if sk not in str(a.get_tag_value("Skeleton")): continue
        if COOKED is not None and str(a.package_name).lower() not in COOKED: uncooked += 1; continue
        if CLIPS and not any(c in str(a.asset_name).lower() for c in CLIPS): continue
        seq = unreal.load_asset(str(a.package_name))
        if not seq: continue
        name = str(a.asset_name)
        # (two clips of one name in different folders (a pack's and our own): the file takes its folder too, or the second
        # overwrote the first (48 files for 50 clips))
        stem = name if name not in {c["file"] for c in clips} else f"{name}__{str(a.package_path).rsplit('/', 1)[-1]}"
        if "clip|" + str(a.package_name) in CRASHED: failed.append((name, ["took the editor down before: left out"])); continue
        ok, errs = guarded("clip|" + str(a.package_name), lambda: export(seq, os.path.join(d, "clips", stem + ".glb"), False))
        # (the root held where the game holds it: a clip with Force Root Lock keeps its root at the reference pose in play, and
        # one with root motion has it taken out and given to her capsule; the export keeps the root's own keys, and the
        # Warrior's shield attack stood 4.2 cm off the game's pose in the page (2026-12-19, __heroview.check()))
        lock = bool(gp(seq, "force_root_lock", False) or gp(seq, "enable_root_motion", False))
        if ok: clips.append({"name": name, "file": stem, "folder": str(a.package_path), "asset": str(a.package_name), "length": round(seq.get_play_length(), 3),
                             "root_lock": lock})
        else: failed.append((name, errs[:1]))
    cooked_only = COOKED is not None
    if CLIPS and os.path.exists(os.path.join(d, "clips.json")):
        # (--clips: the earlier export's other clips kept in her list, the new ones in their places)
        old = json.load(open(os.path.join(d, "clips.json"), encoding="utf-8"))
        new_files = {c["file"] for c in clips}
        # (every old line a part names is dropped, as its file was: a clip that failed now or is gone is not listed without a file)
        clips = [c for c in old.get("clips", []) if c["file"] not in new_files
                 and not any(p in c["file"].lower() or p in c["name"].lower() for p in CLIPS)] + clips
        cooked_only = old.get("cooked_only", cooked_only)
    json.dump({"hero": hero, "rig": rig, "mesh": mesh.get_path_name(), "cooked_only": cooked_only, "clips": clips},
              open(os.path.join(d, "clips.json"), "w"), indent=1)
    REPORT.append(f"{hero} ({rig}): {len(clips)} clips" + (f", {uncooked} not in the cook left out" if COOKED is not None else "")
                  + (f", failed {failed[:4]}" if failed else ""))
if WEAPON_FILES:
    REPORT.append(f"weapon meshes: {sum(1 for v in WEAPON_FILES.values() if v)}, baked this run {len(BAKED)}, "
                  f"painted from their materials {sum(1 for v in PAINT.values() if v)}, without any colour {len(PLAIN)} {PLAIN[:8]}, "
                  f"the bake crashed before on {len(NO_BAKE)}, other exports that crashed before {len(CRASHED - NO_BAKE)}")
print("922 " + OUT + " | " + " | ".join(REPORT))
import gc; gc.collect()

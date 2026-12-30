"""The user's list of 2026-12-19 (docs/improvements30.txt, its plan docs/improvements30_plan.md): its stages, by part.

  sway   (PR 4) list 28's sway (977 wind's Custom node "Wind28") in every material under /Game/RandomDungeon/Wild given each instance's own
         phase, frequency and gust: the code of wind_sway30.py and an input R fed by PerInstanceRandom times MPC_RD_Wind's Phase30 (added to
         the collection, default 1; the game sets it from rd.SwayPhase30). A material without the node is left; one already given R keeps its
         feed. Each changed material recompiled and saved. And the packs' wind functions that sway every tree by time alone (Wildlands'
         MF_Wind_01: the pines' trunks; its reroute "Wind Global Speed") given the same PerInstanceRandom times Phase30 added to their time
         (URDWind30::PhaseFn30, nodes "rdw30"), their users recompiled. The open map need not be brokenspire (the materials are shared).
  sway_off  the packs' wind functions given back their own time (the nodes taken out); list 28's sway keeps its R (rd.SwayPhase30 0 for that).
  blunt  (PR 9, PR 10) 979's blunt and bluntclips again: the blunt weapons' frames by their profile (979's blunt_frame and
         SourceArt/list30/blunt_profile30.json) and every hero's blunt clips as blunt29_clips.py solved them again on her skinned body
         (SourceArt/list29/blunt29_clips/<tag>/, its record SourceArt/list30/blunt30_solve.json); then 858, 910, 905, 945 items and
         979 types as after 979 blunt.
  w5     (PR 11) the Warrior's and the Warlock's W5_Bow and W5_Shoot (weapon5_clips.py through tripo_build.py into
         SourceArt/list30/w5_30/<tag>/, its record SourceArt/list30/bow30_solve.json) copied into their clips in place
         (/Game/RandomDungeon/Magic5/Anims/<tag>/AS_<tag>_W5_<clip>: their users, root lock and notifies kept).
  rogue  (PR 11, PR 12) the Rogue's (Stab1-3, Shoot, RollF, RollB, W5_Bow) and the Martial Artist's (Stab1-3, RollF, RollB) clips
         solved again on their bodies (anim30_fix.py's GLB pass, then tripo_build.py into SourceArt/list30/rogue30/<tag>/, its record
         SourceArt/list30/rogue30_solve.json) copied into their clips in place (/Game/JRPG/<tag>Anims/AS_<tag>_<clip>; the Rogue's W5_Bow
         also /Game/RandomDungeon/Magic5/Anims/Rogue/AS_Rogue_W5_Bow).
  warlock (PR 13) the Warrior's sword attacks (her own Warrior3 copies of the Weapon_Shield_Animations pack's Attack_01 / 03 / 08:
           the pack keeps only Attack_01 in Content) and her two-handed slash
         (AS_Warrior3_Slash) retargeted onto the Warlock (hero_rigs.retarget_onto_heroes, only her: /Game/RandomDungeon/List30/Anims/
         DarkCaster/<clip>_DarkCaster); on every map of the game, level 5 and the hero menu's, every Warlock weapon on her own
         AS_DarkCaster_Slash1-3 (her start, locked and later weapons, the level's, the items' fits) on them, with the Warrior's like's
         starts, ends and hits on that map (a two-handed sword's from her fit of the same item) and its grip moved with her sword's
         (862's grip from her reference pose); her old three kept, unused.
  seat   (PR 6) brokenspire's saved town built again with rd.Supports30 1 (the wall towers' cone roofs on their posts' measured top: play
         on a fixed seed takes the saved section, whose pieces are not laid again) and the level saved; the open map must be brokenspire.

Args: <part>[,<part>...]  (blunt, w5, rogue: after the Blender runs of blunt29_clips.py, weapon5_clips.py and anim30_fix.py's GLB pass
through tripo_build.py; see docs/improvements30_plan.md's PRs 9 to 12)"""
import os, sys, gc
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib, wind_sway30
importlib.reload(wind_sway30)          # (ue_exec keeps a module imported between runs)

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
WILD = "/Game/RandomDungeon/Wild"
REPORT = []


def part_sway():
    mpc = unreal.load_asset(f"{WILD}/MPC_RD_Wind")
    if not mpc: raise RuntimeError("981 sway: no MPC_RD_Wind (890 wind makes it)")
    added = wind_sway30.ensure_phase(unreal, mpc, EAL)
    REPORT.append("sway: MPC_RD_Wind " + ("given Phase30" if added else "had Phase30"))
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    flt = unreal.ARFilter(package_paths=[WILD], recursive_paths=True,
                          class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "Material")])
    n = given = changed = 0; errs = []
    for ad in ar.get_assets(flt):
        m = unreal.load_asset(str(ad.package_name))
        if not m: continue
        r = unreal.RDWind30.sway30(m, wind_sway30.DESC, wind_sway30.SWAY_HLSL, mpc, wind_sway30.PHASE)
        p = str(r).split("|")
        if p[0] == "error": errs.append(f"{m.get_name()}: {p[1]}"); continue
        cu, gv, ch = (int(x) for x in p[:3])
        if not cu: continue
        n += 1; given += gv; changed += ch
        if gv or ch:
            e = MEL.recompile_material(m) or []
            if e: errs.append(f"{m.get_name()}: {list(e)[:2]}")
            EAL.save_loaded_asset(m, only_if_is_dirty=False)
    REPORT.append(f"sway: {n} materials with the sway, {given} nodes given R, {changed} codes changed" + (f"; errors {errs[:6]}" if errs else ""))


# (a pack's wind function whose time is one reroute: its path, the reroute's name)
PACK_WIND_FNS = [("/Game/Wildlands/MATERIALS/Base_materials/Materials/MaterialFunctions/MF_Wind_01", "Wind Global Speed")]


def fn_users(path):
    """the materials that call a material function, through other functions too (the asset registry's referencers)"""
    ar = unreal.AssetRegistryHelpers.get_asset_registry(); opt = unreal.AssetRegistryDependencyOptions()
    seen, todo, out = set(), [path.split(".")[0]], []
    while todo:
        pk = todo.pop()
        for r in ar.get_referencers(pk, opt) or []:
            r = str(r)
            if r in seen: continue
            seen.add(r); a = unreal.load_asset(r)
            if isinstance(a, unreal.MaterialFunction): todo.append(r)
            elif isinstance(a, unreal.Material): out.append(a)
    return out


def pack_fns(remove):
    mpc = unreal.load_asset(f"{WILD}/MPC_RD_Wind")
    for path, reroute in PACK_WIND_FNS:
        fn = unreal.load_asset(path)
        if not fn: REPORT.append(f"{path.rsplit('/', 1)[-1]}: not found"); continue
        r = str(unreal.RDWind30.phase_fn30(fn, reroute, mpc, wind_sway30.PHASE, remove))
        if r.startswith("error"): raise RuntimeError(f"981: {path}: {r}")
        if r in ("added", "removed"):
            MEL.update_material_function(fn, None)          # (recompiles every material that calls it)
            EAL.save_loaded_asset(fn, only_if_is_dirty=False)
        # (PR #312's review: a material reads two parameter collections at most, and one that reads a third through this function draws
        # the default material; every material calling it (through other functions too) is checked, and an add that breaks one is undone)
        users = fn_users(path)
        over = []
        for m in users:
            cols = list(unreal.RDWind30.collections30(m))
            if len(cols) > 2: over.append(f"{m.get_name()}:{'+'.join(cols)}")
        if over and not remove:
            unreal.RDWind30.phase_fn30(fn, reroute, mpc, wind_sway30.PHASE, True)
            MEL.update_material_function(fn, None); EAL.save_loaded_asset(fn, only_if_is_dirty=False)
            raise RuntimeError(f"981: {path}: over two collections, undone: {over}")
        REPORT.append(f"{fn.get_name()} '{reroute}': {r}, {len(users)} materials call it, none over two collections")


# ---------------------------------------------------------------- the clips solved again (PRs 9 to 12)
SA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt")
AL = unreal.AnimationLibrary


def part_blunt():
    """979's blunt (the frames by the profile) and bluntclips (the clips solved again), on 979's own maps"""
    import runpy
    p = os.path.join(SA, "list30", "blunt30_solve.json")
    if not os.path.exists(p): raise RuntimeError("981 blunt: no blunt30_solve.json: run blunt29_clips.py through tripo_build.py for every hero first")
    J = __import__("json").load(open(p, encoding="utf-8"))
    left = {f"{t} {n}": sum(v["frames_past"] + v["in_betweens_past"] for v in c["after"].values())
            for t, h in J.get("heroes", {}).items() for n, c in h.items() if isinstance(c, dict) and "after" in c}
    REPORT.append("blunt: past a limit after the solve: " + (", ".join(f"{k} {v}" for k, v in left.items() if v) or "none"))
    keep = sys.argv
    try:
        sys.argv = [os.path.join(os.path.dirname(os.path.abspath(__file__)), "979_damage29.py"), "blunt,bluntclips"]
        runpy.run_path(sys.argv[0], run_name="__main__")
    finally:
        sys.argv = keep
    REPORT.append("blunt: 979 blunt,bluntclips run (its report above); then 858, 910, 905, 945 items, 979 types")


def clip_rate(a):
    return AL.get_num_frames(a) / max(a.get_play_length(), 1e-6)


def copy_clip(src, dst):
    """src's frames and bone tracks into dst in place (918's copy_clip: dst keeps its path, its users and its settings), checked"""
    import math
    names = [str(n) for n in AL.get_animation_track_names(src)]
    n = AL.get_num_frames(src)
    assert abs(clip_rate(src) - clip_rate(dst)) < 0.05, ("981: the import's rate is not the asset's", dst.get_name(), clip_rate(src), clip_rate(dst))
    ctrl = dst.controller
    ctrl.open_bracket(unreal.Text("list 30's clip"), True)
    ctrl.set_number_of_frames(unreal.FrameNumber(n), True)
    old = [str(x) for x in AL.get_animation_track_names(dst)]
    for b in old:
        if b not in names: ctrl.remove_bone_track(b, True)
    keys = {b: ([], [], []) for b in names}
    for f in range(n + 1):
        for b, t in zip(names, AL.get_bone_poses_for_frame(src, names, f, False)):
            keys[b][0].append(t.translation); keys[b][1].append(t.rotation); keys[b][2].append(t.scale3d)
    for b in names:
        if b not in old: ctrl.add_bone_track(b, True)
        ctrl.set_bone_track_keys(b, *keys[b], True)
    ctrl.close_bracket(True)
    EAL.save_loaded_asset(dst, only_if_is_dirty=False)
    worst_cm = worst_deg = 0.0
    for f in sorted({0, n // 4, n // 2, 3 * n // 4, n}):
        for ta, tb in zip(AL.get_bone_poses_for_frame(src, names, f, False), AL.get_bone_poses_for_frame(dst, names, f, False)):
            worst_cm = max(worst_cm, (ta.translation - tb.translation).length())
            q, r = ta.rotation, tb.rotation; d = abs(q.x * r.x + q.y * r.y + q.z * r.z + q.w * r.w)
            worst_deg = max(worst_deg, math.degrees(2.0 * math.acos(min(1.0, d))))
    assert worst_cm < 0.1 and worst_deg < 0.1, ("981: the copy is not the import", dst.get_name(), worst_cm, worst_deg)
    return n


def skeleton_of(ch):
    m = unreal.load_asset(f"/Game/JRPG/Character/SK_JRPG_{ch}")
    sk = m.get_editor_property("skeleton") if m else None
    return sk if sk else unreal.load_asset(f"/Game/JRPG/Character/SK_JRPG_{ch}_Skeleton")


def import_to(tmp, src, skel, fps=None):
    """a file's clips onto a skeleton into tmp: {name: AnimSequence}; a GLB through Interchange at fps, an FBX as 855 imports it"""
    if EAL.does_directory_exist(tmp): EAL.delete_directory(tmp)
    if src.lower().endswith(".glb"):
        at = unreal.AssetToolsHelpers.get_asset_tools(); PD = "/Game/JRPG/Pipelines"; pp = f"{PD}/PL_List30"
        if EAL.does_asset_exist(pp): EAL.delete_asset(pp)
        pipe = at.duplicate_asset("PL_List30", PD, unreal.load_asset("/Interchange/Pipelines/DefaultAssetsPipeline"))
        cs = pipe.get_editor_property("common_skeletal_meshes_and_animations_properties")
        cs.set_editor_property("skeleton", skel); cs.set_editor_property("import_only_animations", True)
        ap = pipe.get_editor_property("animation_pipeline")
        ap.set_editor_property("use30_hz_to_bake_bone_animation", False); ap.set_editor_property("custom_bone_animation_sample_rate", int(fps or 24))
        EAL.save_loaded_asset(pipe, only_if_is_dirty=False)
        params = unreal.ImportAssetParameters(); params.is_automated = True; params.override_pipelines = [unreal.SoftObjectPath(pipe.get_path_name())]
        mgr = unreal.InterchangeManager.get_interchange_manager_scripted()
        mgr.import_asset(tmp, unreal.InterchangeManager.create_source_data(src), params)
    else:
        o = unreal.FbxImportUI()
        o.set_editor_property("import_mesh", False); o.set_editor_property("import_as_skeletal", True)
        o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
        o.set_editor_property("skeleton", skel); o.set_editor_property("import_animations", True)
        o.set_editor_property("import_materials", False); o.set_editor_property("import_textures", False)
        t = unreal.AssetImportTask(); t.filename = src; t.destination_path = tmp; t.automated = True; t.replace_existing = True; t.save = True; t.options = o
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    out = {}
    for q in EAL.list_assets(tmp, recursive=True):
        x = unreal.load_asset(q.split(".")[0])
        if isinstance(x, unreal.AnimSequence): out[x.get_name()] = x
    return out


def copy_in(label, ch, src, dests, fps_from=None):
    """{clip: [asset paths]}: each clip of src copied into every asset of its list that exists"""
    assert os.path.exists(src), f"981 {label}: no {src}"
    skel = skeleton_of(ch); assert skel, f"981 {label}: no skeleton for {ch}"
    first = next((p for ps in dests.values() for p in ps if EAL.does_asset_exist(p)), None)
    fps = round(clip_rate(unreal.load_asset(first))) if first else 24
    tmp = f"/Game/RandomDungeon/_List30Import_{ch}"
    got = import_to(tmp, src, skel, fps); lines = []
    try:
        for n, paths in dests.items():
            # (the clip by its own name: "Shoot" also ends "..._W5_Shoot" (PR #317's review), so a name whose token before the clip's is
            # a clip family's (W5, B29) is another clip; two left is a refusal, not a guess)
            cands = [k for k in got if k == n or (k.endswith("_" + n) and k[:-(len(n) + 1)].rsplit("_", 1)[-1] not in ("W5", "B29"))]
            assert len(cands) <= 1, f"981 {label} {ch}: {n} matches {cands}"
            a = got[cands[0]] if cands else None
            if a is None: lines.append(f"{n} NOT IN THE FILE"); continue
            done = [p for p in paths if EAL.does_asset_exist(p)]
            if not done: lines.append(f"{n} NO ASSET ({paths[0]})"); continue
            for p in done: copy_clip(a, unreal.load_asset(p))
            lines.append(f"{n} -> {len(done)} asset(s), {AL.get_num_frames(a)} frames")
    finally:
        got = None
        for q in EAL.list_assets(tmp, recursive=True): EAL.delete_asset(q.split(".")[0])
        EAL.delete_directory(tmp)
    REPORT.append(f"{label} {ch}: " + "; ".join(lines))


def part_w5():
    for ch in ("Warrior3", "DarkCaster"):
        copy_in("w5", ch, os.path.join(SA, "list30", "w5_30", ch, f"SK_JRPG_{ch}_Clips.fbx"),
                {n: [f"/Game/RandomDungeon/Magic5/Anims/{ch}/AS_{ch}_{n}"] for n in ("W5_Bow", "W5_Shoot")})


def part_rogue():
    for ch, clips in (("Rogue", ("Stab1", "Stab2", "Stab3", "Shoot", "RollF", "RollB", "W5_Bow")),
                      ("MartialArtist", ("Stab1", "Stab2", "Stab3", "RollF", "RollB"))):
        dests = {n: [f"/Game/JRPG/{ch}Anims/AS_{ch}_{n}"] for n in clips}
        if "W5_Bow" in dests: dests["W5_Bow"].append(f"/Game/RandomDungeon/Magic5/Anims/{ch}/AS_{ch}_W5_Bow")
        copy_in("rogue", ch, os.path.join(SA, "list30", "rogue30", ch, f"SK_JRPG_{ch}.glb"), dests)


# ---------------------------------------------------------------- the Warlock's swords the Warrior's (PR 13)
# (heaven_tower, the skyscrapers' level, was missed at first: its Warlock and 216 fits stayed on her old slashes; the hero menu's heroes
# are its RDHeroSelect's, not a generator's (PR 14's export found both still cooking the old clips))
WL_MAPS = ["brokenspire", "mistward_castle", "vel_morrath", "war_engine", "sewers", "kethrys_spire", "heaven_fortress", "caves", "bunkers", "martial_arts",
           "random_dungeonmagic_level5", "heaven_tower", "mistward_castle_select"]
WL_ANIMS = "/Game/RandomDungeon/List30/Anims"; WL_RIGS = "/Game/RandomDungeon/List30/Rigs"
# (the clips the Warrior's Sword plays: her own copies, the exact swings; the pack's Attack_03 and _08 are not in Content)
WL_W3 = "/Game/RandomDungeon/Magic5/Anims/Warrior3"
WL_ATTACKS = [f"{WL_W3}/Anim_Weapon_Shield_Attack_{k}_Warrior3" for k in ("01", "03", "08")]
WL_SLASH2H = "/Game/JRPG/Warrior3Anims/AS_Warrior3_Slash"
WL_OLD = "/Game/JRPG/DarkCasterAnims/AS_DarkCaster_Slash"          # (her own three: kept, used by nothing)
WL_SWORD, WL_HAND_Z = "/Game/Medieval_Weapons/Meshes/VOL2/SM_Sword_1", 69.0


def wl_sword_grip(ch):
    """862's sword grip from a hero's own reference pose (the palm along the forearm, the thumb's way the blade's)"""
    ML = unreal.MathLibrary; V = unreal.Vector; APE = unreal.AnimPoseExtensions
    skel = unreal.load_asset(f"/Game/JRPG/Character/SK_JRPG_{ch}").get_editor_property("skeleton")
    ref = APE.get_reference_pose(skel)
    bone = lambda n: APE.get_bone_pose(ref, n, unreal.AnimPoseSpaces.WORLD)
    hand = bone("hand_r"); fore = (hand.translation - bone("lowerarm_r").translation).normal()
    thumb = V(0, 1, 0); thumb = (thumb - fore * thumb.dot(fore)).normal()
    palm = hand.translation + fore * 6.5 + V(0, 0, -2.5)
    b = unreal.load_asset(WL_SWORD).get_bounding_box(); end = 1.0 if b.max.z - WL_HAND_Z >= WL_HAND_Z - b.min.z else -1.0
    rot = ML.make_rot_from_xz(fore, thumb * end)
    return ML.make_relative_transform(unreal.Transform(palm - ML.get_up_vector(rot) * WL_HAND_Z, rot, V(1, 1, 1)), hand)


def wl_retarget():
    """the pack's three attacks and the Warrior's two-handed slash onto the Warlock (hero_rigs' retarget, her rig)"""
    import hero_rigs
    importlib.reload(hero_rigs)
    # (made once: the retarget deletes its clips before making them again, and after a first run every map's Warlock weapons
    # point at them, the last map open with them loaded (PR #318's review). `981 warlock,rebuild` retargets them again)
    made = [f"{WL_ANIMS}/DarkCaster/{p.rsplit('/', 1)[-1]}_DarkCaster" for p in WL_ATTACKS + [WL_SLASH2H]]
    if "rebuild" not in sys.argv[1].split(",") and all(EAL.does_asset_exist(p) for p in made):
        got = [unreal.load_asset(p) for p in made]
        assert all(got), ("981 warlock: the kept clips", made)
        print("981 warlock: the retargeted clips kept (rebuild to make them again)")
        return got[:3], got[3]
    w3 = unreal.load_asset("/Game/JRPG/Character/SK_JRPG_Warrior3")
    assert w3 and EAL.does_asset_exist(WL_SLASH2H) and all(EAL.does_asset_exist(p) for p in WL_ATTACKS), "981 warlock: Warrior3, her slash and her sword's three"
    a = hero_rigs.retarget_onto_heroes(w3, WL_ATTACKS, WL_RIGS, WL_ANIMS, "Sword30", "981 warlock", only=["Warlock"])
    b = hero_rigs.retarget_onto_heroes(w3, [WL_SLASH2H], WL_RIGS, WL_ANIMS, "W3Slash30", "981 warlock", only=["Warlock"])
    one, two = a["Warlock"][1], b["Warlock"][1]
    assert len(one) == 3 and len(two) == 1, ("981 warlock: the retarget", a["Warlock"][2], b["Warlock"][2], [x.get_name() for x in one + two])
    return one, two[0]


def wl_map(one, two, grip_new):
    """one map: every Warlock weapon on her old slashes (her start weapons, locked and later ones, the level's, the items' fits) on
    the Warrior's: the attacks and times of the Warrior's like on that map (a one-handed sword's from her Sword, a two-handed one's from
    her fit of the same item), the grip moved with the sword's (the weapon's place against her old sword grip kept on the new)"""
    ML = unreal.MathLibrary
    def has(g, n):
        # (the hero menu's RDHeroSelect has heroes but no level weapons or items: told by its class, never by a read that fails, which on a
        # generator would have skipped its fits without a word; PR #319's review)
        return not isinstance(g, unreal.RDHeroSelect)
    def go(g):
        heroes = list(g.get_editor_property("heroes"))
        wi = next((i for i, h in enumerate(heroes) if str(h.get_editor_property("name")) == "Warlock"), None)
        ri = next((i for i, h in enumerate(heroes) if str(h.get_editor_property("name")) == "Warrior"), None)
        if wi is None or ri is None: return "no Warlock or Warrior: left"
        def is_old(wd):
            # (any of her old slashes among its attacks, as the test reads it: a weapon mixing them with another clip would have been
            # left on them, passed the read back and failed 868's data_none_old; PR #318's review)
            at = wd.get_editor_property("attacks")
            return any(x and x.get_path_name().startswith(WL_OLD) for x in at)
        def times(wd): return ([float(x) for x in wd.get_editor_property("attack_starts")], [float(x) for x in wd.get_editor_property("attack_ends")],
                               [float(x) for x in wd.get_editor_property("hit_times")])
        wr = heroes[ri]
        sw = next((x for x in wr.get_editor_property("weapons") if any("Attack_01" in (a.get_name() if a else "") for a in x.get_editor_property("attacks"))), None)
        if sw is None: return "the Warrior has no sword on the pack's attacks: left"
        t1 = times(sw)
        if len(t1[1]) != 3: return f"the Warrior's sword has {len(t1[1])} attacks: left"
        wl = heroes[wi]
        old_sword = next((x for x in wl.get_editor_property("weapons") if str(x.get_editor_property("name")) == "Sword" and is_old(x)), None)
        if old_sword is None: return "the Warlock has no Sword on her old slashes: left"
        rel_base = ML.invert_transform(old_sword.get_editor_property("grip"))
        two_t = {}
        for it in (g.get_editor_property("items") if has(g, "items") else []):
            for f in it.get_editor_property("weapon_fits"):
                if str(f.get_editor_property("hero")) != "Warrior": continue
                wd = f.get_editor_property("weapon"); at = wd.get_editor_property("attacks")
                if len(at) == 1 and at[0] and at[0].get_name() == "AS_Warrior3_Slash": two_t[str(it.get_editor_property("name"))] = times(wd)
        n = {"start": 0, "locked": 0, "later": 0, "level": 0, "fits1": 0, "fits2": 0}
        def put(wd, two_handed, tt):
            wd.set_editor_property("attacks", [two] if two_handed else list(one))
            wd.set_editor_property("attack_starts", tt[0]); wd.set_editor_property("attack_ends", tt[1]); wd.set_editor_property("hit_times", tt[2])
            wd.set_editor_property("grip", ML.compose_transforms(ML.compose_transforms(wd.get_editor_property("grip"), rel_base), grip_new))
            return wd
        for prop, key in (("weapons", "start"), ("locked_weapons", "locked"), ("later_weapons", "later")):
            ws = list(wl.get_editor_property(prop))
            for k, wd in enumerate(ws):
                if is_old(wd): ws[k] = put(wd, False, t1); n[key] += 1
            wl.set_editor_property(prop, ws)
        heroes[wi] = wl; g.set_editor_property("heroes", heroes)
        if has(g, "weapons"):
            lw = list(g.get_editor_property("weapons"))
            for k, wd in enumerate(lw):
                if is_old(wd): lw[k] = put(wd, False, t1); n["level"] += 1
            g.set_editor_property("weapons", lw)
        items = list(g.get_editor_property("items")) if has(g, "items") else []; no2 = []
        for i, it in enumerate(items):
            fits = list(it.get_editor_property("weapon_fits")); ch_ = False
            for k, f in enumerate(fits):
                if str(f.get_editor_property("hero")) != "Warlock": continue
                wd = f.get_editor_property("weapon")
                if not is_old(wd): continue
                nm = str(it.get_editor_property("name")); tt = two_t.get(nm)
                if tt is not None and len(tt[1]) == 1: wd = put(wd, True, tt); n["fits2"] += 1
                else:
                    wd = put(wd, False, t1); n["fits1"] += 1
                    if "Plate Knight" in nm: no2.append(nm)
                f.set_editor_property("weapon", wd); fits[k] = f; ch_ = True
            if ch_: it.set_editor_property("weapon_fits", fits); items[i] = it
        if has(g, "items"): g.set_editor_property("items", items)
        # (read back: none left on the old slashes)
        left = sum(1 for h in g.get_editor_property("heroes") if str(h.get_editor_property("name")) == "Warlock"
                   for p in ("weapons", "locked_weapons", "later_weapons") for wd in h.get_editor_property(p) if is_old(wd))
        left += sum(1 for it in (g.get_editor_property("items") if has(g, "items") else []) for f in it.get_editor_property("weapon_fits")
                    if str(f.get_editor_property("hero")) == "Warlock" and is_old(f.get_editor_property("weapon")))
        assert left == 0, ("981 warlock: read back", left)
        return f"{n}" + (f", two-handed with no Warrior's fit (one-handed clips): {no2[:6]}" if no2 else "")
    return go


def part_warlock():
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    one, two = wl_retarget()
    APE = unreal.AnimPoseExtensions; o = unreal.AnimPoseEvaluationOptions()
    def hit_of(a):
        L = a.get_play_length(); n = max(30, int(L * 60)); pts = []
        for k in range(n + 1):
            p = APE.get_anim_pose_at_time(a, L * k / n, o)
            h = APE.get_bone_pose(p, "hand_r", unreal.AnimPoseSpaces.WORLD).translation; q = APE.get_bone_pose(p, "pelvis", unreal.AnimPoseSpaces.WORLD).translation
            pts.append(h - q)
        sp = [(pts[k + 1] - pts[k]).length() for k in range(n)]
        k = max(range(n), key=lambda i: sum(sp[max(0, i - 2):i + 3])); return round(L, 3), round(L * (k + 0.5) / n, 3)
    REPORT.append("warlock clips (length, fastest hand): " + ", ".join(f"{a.get_name()} {hit_of(a)}" for a in list(one) + [two]))
    grip_new = wl_sword_grip("DarkCaster")
    REPORT.append(f"warlock sword grip from her reference pose: {grip_new.translation} {grip_new.rotation.rotator()}")
    for m in WL_MAPS:
        p = "/Game/RandomDungeon/Maps/" + m
        if not EAL.does_asset_exist(p): REPORT.append(f"warlock {m}: no map"); continue
        les.load_level(p, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        g = next((a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator)), None)
        if g is None:
            # (the hero menu: its RDHeroSelect holds the heroes it shows and starts)
            w_ = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
            g = next(iter(unreal.GameplayStatics.get_all_actors_of_class(w_, unreal.RDHeroSelect)), None); w_ = None
        if g is None: REPORT.append(f"warlock {m}: no generator or hero menu"); continue
        what = wl_map(one, two, grip_new)(g)
        if not what.endswith(": left"): g.modify(); les.save_current_level()
        g = None; gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        REPORT.append(f"warlock {m}: {what}")


def part_seat():
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not w or w.get_name() != "brokenspire": raise RuntimeError(f"981 seat: open brokenspire first (open: {w.get_name() if w else None})")
    g = next((a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDDungeonGenerator)), None)
    if not g: raise RuntimeError("981 seat: no generator on brokenspire")
    was = unreal.SystemLibrary.get_console_variable_int_value("rd.Supports30")
    unreal.SystemLibrary.execute_console_command(w, "rd.Supports30 1")
    try:
        g.build_start_section()
        g.modify(); unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
    finally:
        unreal.SystemLibrary.execute_console_command(w, f"rd.Supports30 {was}")
    REPORT.append("seat: brokenspire's saved town built again with rd.Supports30 1 and saved (run 869 before a package)")


PARTS = {"sway": lambda: (part_sway(), pack_fns(False)), "sway_off": lambda: pack_fns(True), "seat": part_seat}
PARTS.update({"blunt": part_blunt, "w5": part_w5, "rogue": part_rogue, "warlock": part_warlock})
for part in (sys.argv[1] if len(sys.argv) > 1 else "").split(","):
    part = part.strip()
    if not part: continue
    if part not in PARTS: raise SystemExit(f"981: no part {part!r} ({', '.join(PARTS)})")
    PARTS[part]()
print("981 | " + " | ".join(REPORT))
gc.collect()

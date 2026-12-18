"""The list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 21a: the wilds-only enemies on brokenspire,
from SourceArt/list29/wildfoes29.json (C++ RD/RDList29r.cpp draws them; its test is 888 wildfoes29 -Light).

    980_wildfoes29.py packs      the library's packs a kind names ("vault": the Hellborn Warlord, the four Infernal skeletons, the
                                 Possessed Nun) copied from the launcher's vault cache into the open project's Content (git-ignored; never
                                 the other way, never into the repository's files): the files missing only, none overwritten (the shared
                                 SculptiqStudios/_Common gains the files it lacks; a file already there is kept as it is), the packs' Maps
                                 and Blueprints left out; the asset registry scans what was copied. A pack whose mark file is in Content is
                                 passed by. Run 952 after it (their Niagara systems, if any, compiled by 5.9 and saved)
    980_wildfoes29.py monsters   each kind of the json made on brokenspire's monster table, an earlier run's replaced in place (else
                                 appended at the end: no other kind's index moves):
                                 - its mesh, its clips (a clip set of the json: the Fantasy Pack's on the UE4 mannequin, made compatible
                                   with the mesh's skeleton after the bones are checked (compat_min of the clips' bones on the mesh's
                                   skeleton, else the kind is dropped and said), or the pack's own beside the mesh), its blows' times;
                                 - its height measured from the mesh's bounds and scaled to height_cm; its capsule, feet, reach, stride
                                   and walk speed measured as 947's;
                                 - Tier 0, Weight 0 and wild band 99 (no dungeon's, cave's or tier draw takes it; 910 keeps 99 for a
                                   tier 0 kind), its health and blow factors a like kind's times the json's;
                                 - its blow and shot types (PR 14) and resistances (PR 15's rule, as the json lists them: 979 resist
                                   writes the same by the name), its shot (MagicProjectiles fx, the ranges of mistward/monsters5.json);
                                 - a mesh slot left on the engine's default material said (a pack's _Common master missing);
                                 the generator's WildFoes29 table (each kind's biomes, places, band, night, giant, weight) and
                                 WildFoes29Share / WildFoes29GiantShare; the giants (the dragon, the demon lord) appended to GiantKinds18
                                 (an earlier run's taken out first: run it after 951 giants, which writes that table anew), their source
                                 height the scaled mesh's. Saved, loaded again and read back; SourceArt/list29/wildfoes29_measured.json
                                 written (each kind's raw and scaled height, capsule, walk, clips, bone share, default slots)
    980_wildfoes29.py behave     PR 21b: SourceArt/list29/behave29.json's rows (a kind, its behaviour: pack, rise, drop, caster, charge,
                                 swoop; a drop's or swoop's height; a swoop's flight clip found by name under its pack, kept only if it plays
                                 on the kind's mesh's skeleton or one made compatible with it) as brokenspire's WildBehave29 (C++
                                 RD/RDList29y.cpp, rd.WildBehave29); a kind not on brokenspire's monster table is left out and said (the
                                 table is read by name). Saved, loaded again and read back. Run it after 980 monsters (and after any stage
                                 that writes brokenspire's monsters: it reads their names only, so its rows hold either way)
  The order: 980 packs, 952, 980 monsters, 979 types,resist (the kinds are in monster_types29.json), 980 behave, 910, 935, 945 level, 869.
  The caves (935) copy brokenspire's kinds as text: these come with weight 0 and band 99 and no WildFoes29 table, so no cave draws them;
  nor does any cave behave (its generator has no WildBehave29, and the rules run only on a wild generator's open ground).
Args: <parts> (packs, monsters, behave; comma separated)"""
import os, sys, gc, json, math, shutil
import unreal

MAP = "/Game/RandomDungeon/Maps/brokenspire"
LEVEL = "brokenspire"
PARTS = [p.strip() for p in (sys.argv[1] if len(sys.argv) > 1 else "monsters").split(",") if p.strip()]
REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SA = os.path.join(REPO, "claude_ue5", "SourceArt")
FOES_JSON = os.path.join(SA, "list29", "wildfoes29.json")
BEHAVE_JSON = os.path.join(SA, "list29", "behave29.json")
MEASURED_JSON = os.path.join(SA, "list29", "wildfoes29_measured.json")
M5_JSON = os.path.join(SA, "mistward", "monsters5.json")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary
APE = unreal.AnimPoseExtensions; O_ = unreal.AnimPoseEvaluationOptions()
AR = unreal.AssetRegistryHelpers.get_asset_registry()
VOL = {"V4": "/Game/MagicProjectilesVol4/Particles/NiagaraSystems", "V5": "/Game/MagicProjectilesVol5/Particles/NiagaraSystems"}
REPORT = []
J = json.load(open(FOES_JSON, encoding="utf-8"))


def gen():
    """brokenspire's generator (the level loaded first when another is open)"""
    if les.is_in_play_in_editor(): raise RuntimeError("980: stop play first")
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if w is None or w.get_name() != LEVEL:
        les.load_level(MAP, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    return next((a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator)), None)


# ================================================================================================ packs
def packs():
    content = os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()))
    root = J["vault_root"]; scan = set()
    wanted = {k["vault"] for k in J["kinds"] if k.get("vault")}
    for key in sorted(wanted):
        v = J["vault"][key]
        src = os.path.join(root, v["folder"], "data", "Content")
        if os.path.exists(os.path.join(content, *v["mark"].split("/"))):
            REPORT.append(f"980 packs: {key}: already in Content ({v['mark']})"); continue
        if not os.path.isdir(src): raise RuntimeError(f"980 packs: {key} is neither in the vault cache ({src}) nor in Content")
        leave = {os.path.normpath(x.replace("/", os.sep)) for x in v.get("leave", [])}
        n = had = 0; mb = 0.0
        for r, dirs, files in os.walk(src):
            rel = os.path.normpath(os.path.relpath(r, src))
            dirs[:] = [d for d in dirs if os.path.normpath(os.path.join(rel, d)) not in leave]
            out = content if rel == "." else os.path.join(content, rel)
            os.makedirs(out, exist_ok=True)
            for f in files:
                s, d = os.path.join(r, f), os.path.join(out, f)
                if os.path.exists(d): had += 1; continue
                shutil.copy2(s, d); n += 1; mb += os.path.getsize(s) / 1048576.0
            if rel != ".": scan.add("/Game/" + "/".join(rel.split(os.sep)[:2]))
        REPORT.append(f"980 packs: {key}: {n} files copied ({mb:.0f} MB), {had} already there (left out: {', '.join(sorted(v.get('leave', []))) or 'none'})")
    if scan:
        AR.scan_paths_synchronous(sorted(scan), True)
        REPORT.append(f"980 packs: the registry scanned {sorted(scan)}; run 952 next")


# ================================================================================================ monsters
def length(a): return unreal.AnimationLibrary.get_sequence_length(a)


def clip_speed(anim):
    """947's (909's, 859's): a walk clip's ground speed from its lowest bones while they are planted"""
    try:
        L = length(anim); p0 = APE.get_anim_pose_at_time(anim, 0.0, O_)
        names = list(APE.get_bone_names(p0))
        lowest = sorted(names[1:], key=lambda b: APE.get_bone_pose(p0, b, unreal.AnimPoseSpaces.WORLD).translation.z)[:6]
        feet = [b for b in names if any(k in str(b).lower() for k in ("foot", "toe", "ball")) and "ik_" not in str(b).lower()]
        feet = list(dict.fromkeys(feet + lowest))
        n = 60; speeds = []
        for f in feet:
            pts = [APE.get_bone_pose(APE.get_anim_pose_at_time(anim, L * i / n, O_), f, unreal.AnimPoseSpaces.WORLD).translation for i in range(n + 1)]
            zmin = min(p.z for p in pts)
            for i in range(n):
                if pts[i].z < zmin + 4 and pts[i + 1].z < zmin + 4: speeds.append(math.hypot(pts[i + 1].x - pts[i].x, pts[i + 1].y - pts[i].y) / (L / n))
        speeds = sorted(s for s in speeds if s > 5)
        return speeds[len(speeds) // 2] if speeds else None
    except Exception as e:
        REPORT.append(f"980 clip speed failed on {anim.get_name()}: {e}"); return None


def blow_time(anim):
    """947's: when the fastest bone peaks"""
    L = length(anim); n = 30
    names = APE.get_bone_names(APE.get_anim_pose_at_time(anim, 0.0, O_))
    pts = [[APE.get_bone_pose(p, b, unreal.AnimPoseSpaces.WORLD).translation for b in names] for p in (APE.get_anim_pose_at_time(anim, L * k / n, O_) for k in range(n + 1))]
    sp = [max((pts[k + 1][i] - pts[k][i]).length() for i in range(len(names))) / (L / n) for k in range(n)]
    sm = [sum(sp[max(0, k - 1):k + 2]) / len(sp[max(0, k - 1):k + 2]) for k in range(n)]
    k = max(range(n), key=lambda i: sm[i])
    return min(max(L * (k + 0.5) / n, 0.15), L - 0.1)


_packs = {}
def clip(pack, n):
    """a clip by its asset name anywhere under the pack's folder"""
    pack = pack.rstrip("/")
    if pack not in _packs:
        flt = unreal.ARFilter(package_paths=[pack], class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "AnimSequence")], recursive_paths=True)
        _packs[pack] = {}
        for a in AR.get_assets(flt): _packs[pack].setdefault(str(a.asset_name), str(a.package_name))
    a = unreal.load_asset(_packs[pack][n]) if n in _packs[pack] else None
    if not a: raise LookupError(f"no clip {n} under {pack}")
    return a


def fx(key, role):
    """879's: 'V5:Fireball01' -> NS_<Role>_Fireball01 (Vol. 5 keeps them in Projectiles / Muzzles / Hits)"""
    vol, name = key.split(":")
    sub = {"Projectile": "Projectiles", "Muzzle": "Muzzles", "Hit": "Hits"}[role] if vol == "V5" else ""
    a = unreal.load_asset(f"{VOL[vol]}/{sub + '/' if sub else ''}NS_{role}_{name}")
    if not a and role != "Muzzle": raise LookupError(f"no {role} effect for {key}")
    return a


def bones_of_skeleton(s):
    """a skeleton's bone names (its reference pose), or None when the engine's Python has no way to read them"""
    try: return {str(b) for b in APE.get_bone_names(APE.get_reference_pose(s))}
    except Exception: return None


def T(name): return getattr(unreal.RDDamageType, name.upper()) if name else unreal.RDDamageType.NONE
RULE = {"Fixed": "FIXED", "Tier": "TIER", "HighTier": "HIGH_TIER"}


def make_kind(e, mons_by_name, snd_keys, M5):
    """(the def, its measured row) of one kind, or (None, why) when it cannot be made"""
    sk = unreal.load_asset(e["mesh"])
    if not isinstance(sk, unreal.SkeletalMesh): return None, f"no skeletal mesh {e['mesh']}" + (" (run 980 packs)" if e.get("vault") else "")
    cs_ = dict(J["clip_sets"][e["clips"]]) if isinstance(e["clips"], str) else dict(e["clips"])
    pack = cs_["pack"]
    if pack.startswith("<mesh>"):
        mdir = e["mesh"].rsplit("/", 1)[0]
        pack = mdir.rsplit("/", 1)[0] + pack[len("<mesh>/.."):]
    try:
        idle, walk, hit, death = (clip(pack, cs_[k]) for k in ("idle", "walk", "hit", "death"))
        att = [clip(pack, a) for a in cs_["attacks"]]
    except LookupError as x: return None, str(x)
    row = {"name": e["name"], "mesh": e["mesh"], "clip_pack": pack}
    s = sk.skeleton
    # (the clips' skeleton made compatible with the mesh's once their bones are found on it)
    others = {c.get_editor_property("skeleton").get_path_name(): c.get_editor_property("skeleton") for c in [idle, walk, hit, death] + att}
    others = {p: x for p, x in others.items() if x != s}
    for p, cs in others.items():
        one = next(c for c in [idle, walk, hit, death] + att if c.get_editor_property("skeleton").get_path_name() == p)
        cb = {str(b) for b in APE.get_bone_names(APE.get_anim_pose_at_time(one, 0.0, O_))}
        mb = bones_of_skeleton(s)
        if mb is None: row["bone_share"] = "NOT CHECKED"
        else:
            share = len(cb & mb) / max(len(cb), 1); row["bone_share"] = round(share, 3)
            if share < float(J["compat_min"]): return None, f"its skeleton has {share:.0%} of the clips' bones ({p}); compat_min {J['compat_min']}"
        if not any(x == cs for x in s.get_editor_property("compatible_skeletons")):
            s.add_compatible_skeleton(cs); eal.save_loaded_asset(s, only_if_is_dirty=False)
            row["compat_added"] = p
    # (its height measured on the mesh's box, scaled to height_cm)
    b = sk.get_bounds(); ext = b.box_extent; org = b.origin
    raw = ext.z * 2.0
    sc = max(0.3, min(4.0, float(e["height_cm"]) / max(raw, 1.0)))
    zmin = (org.z - ext.z) * sc
    hh = max(40.0, min(ext.z * sc, 160.0)); rad = min(90.0, max(28.0, min(ext.x, ext.y) * 0.8 * sc))
    spd = (clip_speed(walk) if walk != idle else None) or 150.0
    d = unreal.RDMonsterDef()
    d.set_editor_property("name", e["name"]); d.set_editor_property("title", e["title"]); d.set_editor_property("mesh", sk)
    d.set_editor_property("idle", idle); d.set_editor_property("walk", walk)
    d.set_editor_property("walk_clip_speed", max(spd * sc, 60.0)); d.set_editor_property("walk_speed", max(90.0, min(220.0, spd * sc)))
    d.set_editor_property("capsule_radius", rad); d.set_editor_property("capsule_half_height", hh)
    d.set_editor_property("mesh_z", -hh - zmin); d.set_editor_property("mesh_yaw", float(e.get("mesh_yaw", -90.0))); d.set_editor_property("scale", sc)
    d.set_editor_property("attacks", att); d.set_editor_property("hit_times", [blow_time(a) for a in att])
    d.set_editor_property("get_hit", hit); d.set_editor_property("death", death)
    like = mons_by_name.get(e["like"])
    hf = float(like.get_editor_property("health_factor")) if like else 1.0
    df = float(like.get_editor_property("damage_factor")) if like else 1.0
    if not like: REPORT.append(f"980 {e['name']}: its like kind {e['like']} is not on brokenspire: factors 1")
    d.set_editor_property("health_factor", round(hf * float(e.get("hp", 1.0)), 3)); d.set_editor_property("damage_factor", round(df * float(e.get("dmg", 1.0)), 3))
    d.set_editor_property("reach", round(70.0 + 0.9 * rad)); d.set_editor_property("attack_interval", 1.8)
    snd = next((x for x in e.get("sound", []) if any(k.startswith("Monster.%s." % x) for k in snd_keys)), "Horned")
    d.set_editor_property("sound_set", snd); d.set_editor_property("step_length", round(40.0 + 0.25 * raw * sc))
    # (wild only: no tier, no weight, out of every band; its real band is the WildFoes29 table's)
    d.set_editor_property("tier", 0); d.set_editor_property("weight", 0.0)
    d.set_editor_property("wild_tier_min", 99); d.set_editor_property("wild_tier_max", 99)
    d.set_editor_property("ability", unreal.RDMonsterAbility.NONE)
    # (its types and resistances)
    d.set_editor_property("blow_type", T(e["blow"])); d.set_editor_property("shot_type", T(e.get("shot")))
    res = []
    for t, share, rule in e.get("resists", []):
        r = unreal.RDResist29(); r.set_editor_property("type", T(t)); r.set_editor_property("share", float(share))
        r.set_editor_property("rule", getattr(unreal.RDResistRule29, RULE[rule])); res.append(r)
    d.set_editor_property("resists29", res)
    # (its shot)
    r = e.get("ranged")
    d.set_editor_property("shoots", bool(r))
    if r:
        k = r["range"]
        d.set_editor_property("ranged_range", float(M5["ranges"][k])); d.set_editor_property("ranged_min", float(M5["ranges"]["min"]))
        d.set_editor_property("ranged_damage", float(M5["damage"][k])); d.set_editor_property("ranged_cooldown", float(M5["cooldown"][k]) * 1.8)
        d.set_editor_property("ranged_speed", float(M5["speed"][k]))
        try:
            d.set_editor_property("ranged_fx", fx(r["fx"], "Projectile")); d.set_editor_property("ranged_muzzle_fx", fx(r["fx"], "Muzzle"))
            d.set_editor_property("ranged_hit_fx", fx(r["fx"], "Hit"))
        except LookupError as x: return None, str(x)
        d.set_editor_property("ranged_fx_scale", 1.0); d.set_editor_property("ranged_theme", r["theme"])
        c = r.get("clip", "attack:1")
        try: sh = att[int(c.split(":")[1]) - 1] if c.startswith("attack:") else clip(pack, c)
        except (LookupError, IndexError, ValueError) as x: return None, f"its shot's clip {c}: {x}"
        if sh.get_editor_property("skeleton") != s and sh.get_editor_property("skeleton") not in list(s.get_editor_property("compatible_skeletons")):
            s.add_compatible_skeleton(sh.get_editor_property("skeleton")); eal.save_loaded_asset(s, only_if_is_dirty=False)
        d.set_editor_property("ranged_clip", sh); d.set_editor_property("ranged_release", min(blow_time(sh), 0.5))
    # (a slot on the engine's default material: a pack's master missing)
    dflt = []
    for i, m in enumerate(sk.get_editor_property("materials")):
        mi = m.get_editor_property("material_interface")
        if mi is None or mi.get_name() in ("WorldGridMaterial", "DefaultMaterial", "DefaultDeferredDecalMaterial"): dflt.append(i)
    row.update({"raw_cm": round(raw, 1), "scale": round(sc, 3), "height_cm": round(raw * sc, 1), "half_height": round(hh, 1), "radius": round(rad, 1),
                "clip_speed": round(spd, 1), "walk_speed": round(d.get_editor_property("walk_speed"), 1), "sound": snd,
                "health_factor": d.get_editor_property("health_factor"), "damage_factor": d.get_editor_property("damage_factor"),
                "clips": {"idle": idle.get_name(), "walk": walk.get_name(), "attacks": [a.get_name() for a in att], "hit": hit.get_name(), "death": death.get_name(),
                          "shot": d.get_editor_property("ranged_clip").get_name() if r else None},
                "default_material_slots": dflt})
    if dflt: REPORT.append(f"980 {e['name']}: slots {dflt} on the engine's default material (a pack's _Common master missing?)")
    return d, row


def monsters():
    g = gen()
    M5 = json.load(open(M5_JSON, encoding="utf-8"))
    mons = list(g.get_editor_property("monsters"))
    by = {str(m.get_editor_property("name")): m for m in mons}
    snd_keys = {str(k) for k in g.get_editor_property("sounds").keys()}
    made, rows, dropped = {}, [], []
    for e in J["kinds"]:
        d, row = make_kind(e, by, snd_keys, M5)
        if d is None: dropped.append({"name": e["name"], "why": row}); REPORT.append(f"980 DROPPED {e['name']}: {row}"); continue
        made[e["name"]] = d; rows.append(row)
    # (each made kind in place of an earlier run's, else at the end; a kind dropped this run is taken out (no stale copy drawn))
    names = {e["name"] for e in J["kinds"]}
    out = []
    for m in mons:
        n = str(m.get_editor_property("name"))
        if n in made: out.append(made.pop(n))
        elif n not in names: out.append(m)
    out.extend(made.values())
    g.set_editor_property("monsters", out)
    have = {str(m.get_editor_property("name")) for m in out}
    # (the table the draw reads)
    tab = []
    for e in J["kinds"]:
        if e["name"] not in have: continue
        f = unreal.RDWildFoe29()
        f.set_editor_property("def", e["name"]); f.set_editor_property("title", e["title"])
        f.set_editor_property("biomes", list(e["biomes"])); f.set_editor_property("places", list(e.get("places", [])))
        f.set_editor_property("tier_min", int(e["band"][0])); f.set_editor_property("tier_max", int(e["band"][1]))
        f.set_editor_property("weight", float(e.get("weight", 1.0)))
        f.set_editor_property("night", bool(e.get("night"))); f.set_editor_property("giant", bool(e.get("giant")))
        tab.append(f)
    g.set_editor_property("wild_foes29", tab)
    g.set_editor_property("wild_foes29_share", float(J["share"])); g.set_editor_property("wild_foes29_giant_share", float(J["giant_share"]))
    # (the giants: an earlier run's taken out, ours appended with the scaled mesh's height as their source)
    defs = {str(m.get_editor_property("name")): m for m in out}
    gks = [k for k in g.get_editor_property("giant_kinds18") if str(k.get_editor_property("def")) not in names]
    n18 = len(gks)
    for e in J["kinds"]:
        if not e.get("giant") or e["name"] not in defs: continue
        d = defs[e["name"]]; bb = d.get_editor_property("mesh").get_bounds()
        src = round(bb.box_extent.z * 2.0 * d.get_editor_property("scale"), 1)
        ratio = float(e["giant"]["target_cm"]) / src
        assert 1.5 <= ratio <= 5.0, f"980: giant {e['name']} {e['giant']['target_cm']} cm from {src}: {ratio:.2f} times (951's rule: 1.5 to 5)"
        gk = unreal.RDGiantKind18()
        gk.set_editor_property("name", e["name"].replace("29", "") + "_Giant29"); gk.set_editor_property("def", e["name"]); gk.set_editor_property("title", e["title"])
        gk.set_editor_property("source_cm", float(src)); gk.set_editor_property("target_cm", float(e["giant"]["target_cm"])); gk.set_editor_property("passive", False)
        gks.append(gk)
    g.set_editor_property("giant_kinds18", gks)
    g.modify(); les.save_current_level()
    REPORT.append(f"980 monsters: made {len(rows)} of {len(J['kinds'])}, dropped {[x['name'] for x in dropped]}; WildFoes29 {len(tab)}; giants {n18} + {len(gks) - n18}")
    # ---- loaded again and read back
    del g, mons, by, out, defs, gks, tab; gc.collect()
    unreal.SystemLibrary.execute_console_command(None, "obj gc")
    les.load_level(MAP, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    back = {str(m.get_editor_property("name")): m for m in g.get_editor_property("monsters")}
    want = [r["name"] for r in rows]
    bad = [n for n in want if n not in back or not back[n].get_editor_property("mesh") or float(back[n].get_editor_property("weight")) != 0.0
           or int(back[n].get_editor_property("wild_tier_min")) != 99 or len(list(back[n].get_editor_property("attacks"))) == 0]
    tb = [str(f.get_editor_property("def")) for f in g.get_editor_property("wild_foes29")]
    gb = [str(k.get_editor_property("def")) for k in g.get_editor_property("giant_kinds18") if str(k.get_editor_property("def")) in names]
    REPORT.append(f"980 read back: {len(want) - len(bad)} of {len(want)} kinds whole, bad {bad}; WildFoes29 {len(tb)}; our giants {gb}; share {g.get_editor_property('wild_foes29_share')}")
    if bad or len(tb) != len(want): raise RuntimeError(f"980 monsters: the read back differs: bad {bad}, table {len(tb)} against {len(want)}")
    with open(MEASURED_JSON, "w", encoding="utf-8", newline="\r\n") as f:
        f.write(json.dumps({"_doc": "980 monsters' measures of the kinds of wildfoes29.json (written by the stage)", "kinds": rows, "dropped": dropped},
                           indent=1, ensure_ascii=False) + "\n")
    del g, back; gc.collect()


# ================================================================================================ behave (PR 21b)
KINDS21B = ("pack", "rise", "drop", "caster", "charge", "swoop")


def behave():
    B = json.load(open(BEHAVE_JSON, encoding="utf-8"))
    g = gen()
    mons = {str(m.get_editor_property("name")): m for m in g.get_editor_property("monsters")}
    tab, left = [], []
    for e in B["kinds"]:
        k = e["kind"]
        assert k in KINDS21B, f"980 behave: {e['def']}'s kind {k} is none of {KINDS21B}"
        m = mons.get(e["def"])
        if m is None: left.append(f"{e['def']} (not on brokenspire's monsters)"); continue
        if k == "caster" and not m.get_editor_property("shoots"):
            REPORT.append(f"980 behave: {e['def']} is a caster that does not shoot: the game leaves it as it is")
        r = unreal.RDWildBehave29()
        r.set_editor_property("def", e["def"]); r.set_editor_property("kind", k); r.set_editor_property("height", float(e.get("height", 0.0)))
        if e.get("fly"):
            fc = None
            try: fc = clip(e.get("fly_pack") or str(m.get_editor_property("walk").get_path_name()).rsplit("/", 1)[0], e["fly"])
            except LookupError as x: REPORT.append(f"980 behave: {e['def']}'s flight clip: {x}; it flies in its walk")
            if fc is not None:
                s = m.get_editor_property("mesh").skeleton; cs = fc.get_editor_property("skeleton")
                if cs != s and cs not in list(s.get_editor_property("compatible_skeletons")):
                    REPORT.append(f"980 behave: {e['def']}'s flight clip {fc.get_name()} is on {cs.get_path_name()}, not the mesh's {s.get_path_name()} nor one compatible with it: left out")
                    fc = None
            if fc is not None: r.set_editor_property("fly_clip", fc)
        tab.append(r)
    g.set_editor_property("wild_behave29", tab)
    g.modify(); les.save_current_level()
    REPORT.append(f"980 behave: {len(tab)} rows of {len(B['kinds'])} ({', '.join(sorted({e['kind'] for e in B['kinds']}))}); left out {left}")
    # ---- loaded again and read back
    want = [(str(r.get_editor_property("def")), str(r.get_editor_property("kind")), r.get_editor_property("fly_clip") is not None) for r in tab]
    del g, mons, tab; gc.collect()
    unreal.SystemLibrary.execute_console_command(None, "obj gc")
    les.load_level(MAP, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    back = [(str(r.get_editor_property("def")), str(r.get_editor_property("kind")), r.get_editor_property("fly_clip") is not None) for r in g.get_editor_property("wild_behave29")]
    REPORT.append(f"980 behave read back: {len(back)} rows; flight clips {[d for d, _, f in back if f]}")
    if back != want: raise RuntimeError(f"980 behave: the read back differs: {back} against {want}")
    del g; gc.collect()


try:
    for p in PARTS:
        if p == "packs": packs()
        elif p == "monsters": monsters()
        elif p == "behave": behave()
        else: raise RuntimeError(f"980: no part {p}")
finally:
    for l in REPORT: print(l); unreal.log(l)
    gc.collect()

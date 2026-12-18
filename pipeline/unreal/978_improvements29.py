"""The user's list of 2026-12-17 (docs/improvements29.txt; its plan docs/improvements29_plan.md, a PR a piece; C++ RD/RDList29*.cpp):
its stage on `brokenspire` (play stopped; the level is loaded if another is open). Parts (argv, comma separated):
  water      (PR 11) "import the water effects in the Nature Water FX pack into the game for all water/wet areas": the pack copied from
             the Fab vault cache (VAULT, read only) into Content/NatureWaterFX (its Maps folder, the demo level, left out; a file already
             there of the same size is not copied again), the folder scanned, the import log read for "Default Material will be used"
             and the pack's errors (said in the report), every Niagara system of the pack compiled by 5.9 and saved (952's rule:
             URDEditorPlay.CompileNiagaraSystems), each use's system (USES) checked to exist and written onto the generator (C++
             RD/RDList29j.cpp: WaterSplash29, WaterSplashBig29, WaterWake29, WaterWakeHorse29, WaterStream29, WaterFall29, WaterFallBig29,
             WaterSteam29, WaterRain29, WaterFountain29); the wilds' decal kinds written again through wild_decals28.py (layers28.json's
             "marsh_wet29": the marshes' wet ground, placement "marsh"); the level saved, loaded again and read back. Then 869 (the pack's
             materials in a packaged game). In play rd.WaterFx29 0 shows none of the pack's effects, rd.Marsh29 0 (read as the wilds'
             world is made) gives list 28's marshes; its tests are 888 marsh29,waterfx29 -Light; offline RDWildProbe -Marsh29
  peaks      (PR 12) "the mountain peaks are empty": the assets of the peaks' life found by name under /Game (nothing copied: a pack the
             project lacks is said in the report) and written onto the generator (C++ RD/RDList29k.cpp): PeaksCrowsFx29 (NS_Crows_01, else
             a crow flock, else a birds' flock as a stand-in), PeaksSnowFx29 (a Niagara system named for snow blown: Snow with Blow, Drift,
             Wind, Gust, Blizzard or Spindrift; none: left empty), PeaksEagleMesh29 (an eagle's, hawk's, falcon's, vulture's or condor's
             mesh, else Medieval_Lake_Village's SM_Bird as a stand-in, scaled by its bounds to a 2 m span: PeaksEagleScale29) and a skeletal
             one's glide clip (PeaksEagleAnim29), the gusts' set Env.Gust29 in Sounds (a sound wave named for a gust, a howl or a whoosh
             of wind, not looping, 15 s or shorter; none: the set left out and said); the wild animals' kinds Goat and Wolf checked among
             WildFauna (926 fauna and 890 make them). key=value args after the parts name an asset outright (snow=, crows=, eagle=,
             eagle_anim=, gust=). The level saved, loaded again and read back. Then 869 (the assets in a packaged game); wind28.json's
             biomes take the mountains and the peaks: 977 wind, then 944 nanite_wild and 869, sway their pines. In play rd.Peaks29 0
             lays nothing; its test is 888 peaks29 -Light
Args: <parts> [key=value ...] (default water)."""
import os, re, sys, gc, shutil
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib, wild_decals28
importlib.reload(wild_decals28)          # (ue_exec keeps a module imported between runs)

MAP = "/Game/RandomDungeon/Maps/brokenspire"
VAULT = r"I:\game assets\3d fab library data cache\VaultCache\WaterNat36fd89902f26V1\data\Content\NatureWaterFX"
PACK = "/Game/NatureWaterFX"
# (the open project's own Content, not this script's tree: run from a worktree, a copy beside the script is not the editor's)
DEST = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), "NatureWaterFX")
LEAVE_OUT = {"Maps"}          # (the pack's demo level and its built data, 75 MB: no use in the game)
# (each use's system and the generator's property it goes on)
USES = [("water_splash29", "NS_Impact_Medium"), ("water_splash_big29", "NS_Impact_Large"), ("water_wake29", "NS_Wake_Small"),
        ("water_wake_horse29", "NS_Wake_Medium"), ("water_stream29", "NS_Stream_Medium"), ("water_fall29", "NS_Waterfall_Medium"),
        ("water_fall_big29", "NS_Waterfall_Large"), ("water_steam29", "NS_Geyser_Small"), ("water_rain29", "NS_Impact_Small"),
        ("water_fountain29", "NS_Fountain_1")]
PARTS = [p.strip() for p in (sys.argv[1] if len(sys.argv) > 1 else "water").split(",") if p.strip()]
OPTS = dict(a.split("=", 1) for a in sys.argv[2:] if "=" in a)          # (peaks: an asset named outright, snow=/Game/...)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); eal = unreal.EditorAssetLibrary
REPORT = []


def generator():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def copy_pack():
    """the pack's files from the vault cache into Content (never the other way): those missing or of another size; the count copied"""
    if not os.path.isdir(VAULT):
        if os.path.isdir(DEST): REPORT.append("water: the vault cache is not reachable; the pack already in Content is used"); return 0
        raise RuntimeError(f"978 water: the pack is neither in the vault cache ({VAULT}) nor in Content")
    n = same = 0
    for root, dirs, files in os.walk(VAULT):
        rel = os.path.relpath(root, VAULT)
        dirs[:] = [d for d in dirs if not (rel == "." and d in LEAVE_OUT)]
        out = os.path.join(DEST, rel) if rel != "." else DEST
        os.makedirs(out, exist_ok=True)
        for f in files:
            src, dst = os.path.join(root, f), os.path.join(out, f)
            if os.path.exists(dst) and os.path.getsize(dst) == os.path.getsize(src): same += 1; continue
            shutil.copy2(src, dst); n += 1
    REPORT.append(f"water: the pack copied into Content/NatureWaterFX: {n} files new, {same} already there (Maps left out)")
    return n


def log_lines_since(size):
    p = wild_decals28.log_path()
    try:
        with open(p, "rb") as f: f.seek(size); return f.read().decode("utf-8", "replace").splitlines()
    except OSError: return []


def water():
    size0 = wild_decals28.log_size()
    copy_pack()
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    ar.scan_paths_synchronous([PACK], True)
    flt = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/Niagara", "NiagaraSystem")], package_paths=[PACK], recursive_paths=True)
    paths = sorted(str(a.package_name) for a in ar.get_assets(flt))
    systems = [s for s in (eal.load_asset(p) for p in paths) if isinstance(s, unreal.NiagaraSystem)]
    if not systems: raise RuntimeError(f"978 water: no Niagara system under {PACK} after the scan")
    asked = unreal.RDEditorPlay.compile_niagara_systems(systems, False)
    saved = sum(1 for s in systems if eal.save_loaded_asset(s, only_if_is_dirty=False))
    REPORT.append(f"water: {len(systems)} systems, {asked} asked to compile, {saved} saved")
    # (the log since the copy: a material the pack could not find, a compile's errors in the pack)
    bad = [l.strip() for l in log_lines_since(size0)
           if "Default Material will be used" in l or ("NatureWaterFX" in l and ("Error" in l or "error:" in l or "Failed" in l))]
    REPORT.append(f"water: the log since the copy: {len(bad)} lines of a default material or an error in the pack" + ("; " + " / ".join(bad[:6]) if bad else ""))
    by_name = {s.get_name(): s for s in systems}
    g = generator()
    missing = []
    for prop, name in USES:
        s = by_name.get(name)
        if not s: missing.append(name); continue
        g.set_editor_property(prop, s)
    if missing: raise RuntimeError(f"978 water: the pack has no {missing} (its systems: {sorted(by_name)})")
    # (the marshes' decal row with the others: the whole array is written again, as 977 decals)
    n = wild_decals28.apply(g, REPORT)
    g.modify(); les.save_current_level()
    # (read back from the level as saved, loaded again)
    les.load_level(MAP)
    g = generator()
    back = {prop: g.get_editor_property(prop) for prop, _ in USES}
    nobody = [p for p, v in back.items() if not v]
    if nobody: raise RuntimeError(f"978 water: not saved on the generator: {nobody}")
    REPORT.append("water: the generator's systems: " + ", ".join(f"{p}={v.get_name()}" for p, v in back.items()))
    marsh = [d for d in g.get_editor_property("wild_decals28") if str(d.get_editor_property("at")) == "marsh"]
    REPORT.append(f"water: {n} decal kinds, {len(marsh)} of the marshes" + (f" ({marsh[0].get_editor_property('name')}: {'a material' if marsh[0].get_editor_property('material') else 'NO MATERIAL'})" if marsh else ""))
    del systems, by_name, back, marsh


PEAKS_CROWS = ["NS_Crows_01", "NS_Crow_Flock"]          # (in order; then any "crow", then a birds' flock as a stand-in)
PEAKS_BIRDS = ["NS_Flying_Birds_01a", "NS_BirdFlock"]
PEAKS_SNOW = re.compile(r"(?i)snow.*(blow|drift|wind|gust|blizzard|spindrift)|(blow|drift|wind|gust|blizzard|spindrift).*snow")
PEAKS_EAGLE = re.compile(r"(?i)(eagle|hawk|falcon|vulture|condor|buzzard)")
PEAKS_EAGLE_STANDIN = "/Game/Medieval_Lake_Village/Meshs/SM_Bird"
PEAKS_GUST = re.compile(r"(?i)gust|howl|whoosh|wind_?blow|blizzard")
PEAKS_SPAN_CM = 200.0          # (the soaring bird's wings, an eagle's)


def peaks_assets(cls_pkg, cls_name):
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    flt = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath(cls_pkg, cls_name)], package_paths=["/Game"], recursive_paths=True)
    return sorted((str(a.asset_name), str(a.package_name)) for a in ar.get_assets(flt))


def peaks_load(path, what):
    a = eal.load_asset(path) if path and eal.does_asset_exist(path) else None
    if path and not a: REPORT.append(f"peaks: {what} {path} named but not found")
    return a


def peaks():
    g = generator()
    # ---- the crows over the crags
    ns = peaks_assets("/Script/Niagara", "NiagaraSystem")
    by = {}
    for n, p in ns: by.setdefault(n, p)
    crows = OPTS.get("crows") or next((by[n] for n in PEAKS_CROWS if n in by), None) \
        or next((p for n, p in ns if "crow" in n.lower() and "/RandomDungeon/" not in p), None)
    stand_crows = False
    if not crows:
        crows = next((by[n] for n in PEAKS_BIRDS if n in by), None); stand_crows = bool(crows)
    crows_a = peaks_load(crows, "the crows")
    REPORT.append("peaks: crows " + (f"{crows}" + (" (A STAND-IN: no crow flock in the project; NS_Crows_01 is in the vault's Mansion, CastleTown, MedievalCastle, Viking_Village packs)" if stand_crows else "") if crows_a else "NOT FOUND"))
    # ---- the snow blown off the ridges
    snow = OPTS.get("snow") or next((p for n, p in ns if PEAKS_SNOW.search(n)), None)
    snow_a = peaks_load(snow, "the snow")
    REPORT.append("peaks: blowing snow " + (snow if snow_a else "NOT FOUND (no Niagara system under /Game is named for snow blown; the vault's packs have snowfall only: Castle_kit NS_Snow, Wildlands NS_snow, Legendary_Forge NS_snow; left empty, no snow laid)"))
    # ---- the soaring bird
    eagle = OPTS.get("eagle")
    if not eagle:
        for cls in (("/Script/Engine", "SkeletalMesh"), ("/Script/Engine", "StaticMesh")):
            eagle = next((p for n, p in peaks_assets(*cls) if PEAKS_EAGLE.search(n) and "fern" not in n.lower()), None)
            if eagle: break
    stand_eagle = False
    if not eagle and eal.does_asset_exist(PEAKS_EAGLE_STANDIN): eagle = PEAKS_EAGLE_STANDIN; stand_eagle = True
    eagle_a = peaks_load(eagle, "the soaring bird")
    anim_a = None
    scale = 1.0
    if isinstance(eagle_a, unreal.SkeletalMesh):
        sk = eagle_a.get_editor_property("skeleton")
        an = OPTS.get("eagle_anim")
        if not an:
            for n, p in peaks_assets("/Script/Engine", "AnimSequence"):
                if not re.search(r"(?i)glide|soar|fly", n): continue
                s = eal.load_asset(p)
                if s and sk and s.get_editor_property("skeleton") == sk: an = p; break
        anim_a = peaks_load(an, "the bird's clip")
        box = eagle_a.get_bounds().box_extent if hasattr(eagle_a, "get_bounds") else None
        span = 2.0 * max(box.x, box.y) if box else 0.0
    elif isinstance(eagle_a, unreal.StaticMesh):
        bb = eagle_a.get_bounding_box()
        span = max(bb.max.x - bb.min.x, bb.max.y - bb.min.y)
    else:
        span = 0.0
    if span > 1.0: scale = round(PEAKS_SPAN_CM / span, 3)
    REPORT.append("peaks: soaring bird " + (f"{eagle} ({type(eagle_a).__name__}, span {span:.0f} cm, scale {scale})" + (" (A STAND-IN: no eagle, hawk or vulture mesh in the project; its yaw PeaksEagleYaw29 0 until it is seen)" if stand_eagle else "")
                                            + (f", clip {anim_a.get_name()}" if anim_a else (", no glide clip (held in its pose)" if isinstance(eagle_a, unreal.SkeletalMesh) else "")) if eagle_a else "NOT FOUND (no bird laid)"))
    # ---- the gusts heard
    gust = OPTS.get("gust")
    waves = []
    if gust: waves = [w for w in [peaks_load(gust, "the gust")] if w]
    else:
        for n, p in peaks_assets("/Script/Engine", "SoundWave"):
            if not PEAKS_GUST.search(n) or "wind" not in (n + p).lower() and not re.search(r"(?i)gust|blizzard", n): continue
            w = eal.load_asset(p)
            if not w or w.get_editor_property("looping"): continue
            d = float(w.get_editor_property("duration"))
            if 0.5 <= d <= 15.0: waves.append(w)
            if len(waves) >= 4: break
    snd = g.get_editor_property("sounds")
    key = unreal.Name(str(g.get_editor_property("peaks_gust_set29")))
    if waves:
        s = unreal.RDSoundSet(); s.set_editor_property("sounds", waves)
        s.set_editor_property("volume", 0.8); s.set_editor_property("pitch_variation", 0.08)
        s.set_editor_property("inner_radius", 600.0); s.set_editor_property("falloff_distance", 6000.0); s.set_editor_property("b2d", False)
        snd[key] = s; g.set_editor_property("sounds", snd)
        REPORT.append(f"peaks: gusts {key}: " + ", ".join(f"{w.get_name()} {float(w.get_editor_property('duration')):.1f} s" for w in waves))
    else:
        REPORT.append(f"peaks: gusts NOT FOUND (no sound wave under /Game named for a gust or a howl of wind, not looping, 15 s or shorter: the wind loops (Weather.Wind, UltimateHorsePack's ambiance) would never stop as a one-shot); the set {key} left out")
    # ---- the generator's assets
    g.set_editor_property("peaks_crows_fx29", crows_a if isinstance(crows_a, unreal.NiagaraSystem) else None)
    g.set_editor_property("peaks_snow_fx29", snow_a if isinstance(snow_a, unreal.NiagaraSystem) else None)
    g.set_editor_property("peaks_eagle_mesh29", eagle_a if isinstance(eagle_a, (unreal.StaticMesh, unreal.SkeletalMesh)) else None)
    g.set_editor_property("peaks_eagle_anim29", anim_a)
    g.set_editor_property("peaks_eagle_scale29", float(scale))
    # ---- the herds' kinds (made by 926 fauna and 890: checked, not made here)
    fauna = {str(f.get_editor_property("name")): f for f in g.get_editor_property("wild_fauna")}
    for prop in ("peaks_goat_kind29", "peaks_wolf_kind29"):
        k = str(g.get_editor_property(prop)); f = fauna.get(k)
        REPORT.append(f"peaks: {prop} {k}: " + ("a wild animal with a mesh" if f and f.get_editor_property("mesh") else ("THERE WITHOUT A MESH" if f else "NOT AMONG WildFauna (926 fauna / 890 first)")))
    g.modify(); les.save_current_level()
    # (read back from the level as saved, loaded again)
    les.load_level(MAP)
    g = generator()
    back = {p: g.get_editor_property(p) for p in ("peaks_crows_fx29", "peaks_snow_fx29", "peaks_eagle_mesh29", "peaks_eagle_anim29")}
    gone = [p for p, a in (("peaks_crows_fx29", crows_a), ("peaks_snow_fx29", snow_a), ("peaks_eagle_mesh29", eagle_a), ("peaks_eagle_anim29", anim_a)) if a and not back[p]]
    if gone: raise RuntimeError(f"978 peaks: not saved on the generator: {gone}")
    has_gust = str(key) in [str(k_) for k_ in g.get_editor_property("sounds").keys()]
    REPORT.append("peaks: the generator's: " + ", ".join(f"{p}={v.get_name() if v else 'none'}" for p, v in back.items()) + f", scale {g.get_editor_property('peaks_eagle_scale29')}, gust set {'there' if has_gust else 'none'}")
    del back, ns, by, waves, snd, fauna


for part in PARTS:
    if part == "water": water()
    elif part == "peaks": peaks()
    else: raise RuntimeError(f"978: unknown part {part!r}")

print("978 " + " | ".join(REPORT))
del les, ues, eas, eal
gc.collect()

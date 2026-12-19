"""The user's list of 2026-12-17 (docs/improvements29.txt; its plan docs/improvements29_plan.md, a PR a piece; C++ RD/RDList29*.cpp):
its stage on `brokenspire` (play stopped; the level is loaded if another is open). Parts (argv, comma separated):
  awning     (PR 2) the square's wall pieces measured on their own vertices: every piece of brokenspire's table named
             Town.Clutter24.Awning*, Town.Clutter24.Banner* (Heaven's too, if any) and Town.Sign, its mesh's LOD 0 read through
             ProceduralMeshLibrary.get_section_from_static_mesh (EditorStaticMeshLibrary's counts read 0 in play) and turned by the piece's
             Adjust into the frame list 24 lays it in. Its lowest quarter of height in 10 cm cells: posts are small clusters of them (none
             wider than 50 cm) covering a fifth of the footprint or less, each reaching up (a triangle from its foot to 30 % of the height
             or more, within 30 cm in plan); their feet the clusters' middles. Written to SourceArt/list29/awning29.json (the bounds, the
             share, the clusters, the feet, why) and to the generator's Awnings29 ("<piece>|<posted>|<foot z>|<share>|<x>,<y>;..."), the
             level saved and read back. The list is written whole each run (idempotent). In play a posted piece stands on its posts' feet,
             its top under the eaves (RDList29a.cpp); rd.Awning29 0 hangs it at its height as list 24 did. No 869 (no new mesh). Its test
             is 884 awning29 -Light (884 awning29h for Heaven's square)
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
  volcano    (PR 13a, RD/RDList29l.cpp) the lava rivers' and pools' materials from VolcanoLand (the Fab pack): its materials are found
             under /Game by name in the asset registry (M_LavaMaster, MI_SimpleLavaFlow, MI_StaticLava; where a name is found more than
             once, the one whose path names the volcano pack); MI_SimpleLavaFlow put on the generator's LavaFlowMaterial29 (the rivers'
             ribbons, its texture's V along the flow) and MI_StaticLava on LavaPoolMaterial29 (the chunks' lava sheet: the cones' gullies
             and the pools, only in a world made with the lava and rd.Lava29 1; WildLavaMaterial is left as it is). The level saved,
             loaded again and the two read back. When the pack is not in the project the stage stops with what to import (the user
             in the Epic launcher: the pack from the vault cache into Content; then 952, which compiles its Niagara systems, and 869
             before a package). The rivers and pools themselves are the world's (made at Init behind rd.Lava29); its test is
             888 lava29 -Light
  volcanopacks (PR 13b) the two volcano packs copied from the launcher's vault cache into the open project's Content (git-ignored;
             never the other way, never into the repository's files): PureNature_Volcano (its Scenes, two demo maps of 0.5 GB, left out)
             and VolcanoLand (its Levels and Sequences left out; the project's Content/VolcanoLand, pruned before, keeps its files: only the
             files missing are copied, none overwritten). The counts reported; the asset registry scans the new paths. Run first by
             volcano, ash and burned when a pack is missing. Run 952 after it (their Niagara systems compiled by 5.9 and saved)
  ash        (PR 13b, RD/RDList29x.cpp) the volcanic biomes' effects and the burned land's charred wood from
             SourceArt/list29/ash29.json: of each list the first that loads as its class: Ash29System (the ash round her: PureNature_Volcano's
             FXS_Hanging, else the project's soft snow or dust), Embers29System (DwarvenCitadel's NS_Embers), HouseFire29System (VolcanoLand's
             NS_FireLoop, else a fire loop of the project's), Burnt29Material (House Forge's MI_Wood_Burnt); its "words" on Burnt29Words and
             its "effects" on Ash29Fx. Saved, loaded again and read back. Screen the effects in 888 ash29's and burned29's pictures
  burned     (PR 13b) the burned land of SourceArt/list29/burned29.json on the volcanic biomes' foliage: each of its entries (the first of
             its paths found: PureNature_Volcano's burned trees, dead bushes and grass, else the project's dead plants, a fallback's slots in
             its char material) appended last to its biome as FRDWildFoliage::Lava29 1 (laid only with rd.Lava29 on), and every other
             entry of the kinds in its "keep" (its "dry" meshes and the rocks aside) marked Lava29 2 with that share kept (rd.Lava29 on).
             An earlier run's entries are taken out and its marks cleared first. Run it after 887 data (which takes them away), 920 meadows,
             926 scenery and the 977 parts that append foliage, then 944 nanite_wild and 869; saved, loaded again and read back
  placeloot  PR 19 (loot tied to each place) on every map of the game (place_loot29.json's "maps"):
        - the 26 new things of SourceArt/list29/place_loot29.json's "items" (ores, coal, sea salt, ship's rope, holy water, grave goods,
          smuggled goods, a rift's shard...), each a copy of its "like" made a COMPONENT: weight 0 (never drawn by a dungeon's or a cave's
          chest), its tiers its band, its words; its worth when sold a trade good's line (TradeGoods16 "Item|worth"); "joins" puts it beside
          an older thing in every recipe part that asks for that one (Ship's Rope by Straw Rope, Fur Pelt by Coarse Hide). Its picture is
          its own (place29_<name>) once `placeloot_icons` has brought it, else its like's. The ones of an earlier run are taken out first,
          by name, from the items, the trade goods and the recipes' parts.
        - on brokenspire the places' own lists into the generator's PlaceLoot29 ("site:<kind>|<loot>", "ruin:<kind>|<loot>"): every one of
          the 34 structures' and 20 ruins' kinds (WildSiteKinds, WildRuinKinds) must have one, every item a list names must be on the map
          (asserted), then the level saved and read back.
        Run it after 910, 905, 911, 918, 925, 928 (items and wild), 929, 937, 938, 943, 945 items and 954 sea (they write the maps' items,
        recipes and trade goods anew: 945 items sets TradeGoods16 whole, so run 978 placeloot again after it).
  placeloot_icons <dir>  PR 19's pictures: <dir> holds rdm4_ui_cut.py --export's place29_<name>.png (art29.json);
        each one there imported as /Game/RandomDungeon/UI/T_RDM4_place29_<name> into every map's UI art and set on its item. A picture not
        there is said in the report (NOT DONE): its item keeps its like's picture.
import os, sys, json, gc
        Each part opens the maps it changes and saves each; no 869 after it (no meshes).
  mechanics  (PR 20) one special mechanic per structure kind: SourceArt/list29/mechanics29.json's table onto the generator's
             Mechanics29 ("mech|<mechanic>|<k=v;...>" each mechanic's numbers, "kind|<site kind>|<mechanic>|<k=v;...>" a kind's own,
             "sound|<use>|<key>"), every one of the generator's WildSiteKinds given one (and none the generator lacks), its "assets"
             (the first of each list that exists) onto the Mech*29 properties, Town.LeverPost and Town.LeverArm checked on the table;
             the level saved, loaded again and read back. Then 869 (the trap outline, the studs' glow and the wild water's material
             on components of new kinds in a packaged game). C++ RD/RDList29p.cpp, RDList29q.cpp; rd.Mechanics29 0 lays none (the
             structures as before); its tests are
             888 lever29,gauntlet29,waves29,climb29,escape29 -Light
  peaks      (PR 12) "the mountain peaks are empty": the assets of the peaks' life found by name under /Game (nothing copied: a pack the
             project lacks is said in the report) or made here, and written onto the generator (C++ RD/RDList29k.cpp):
               - PeaksCrowsFx29 (NS_Crows_01, else a crow flock, else a birds' flock as a stand-in);
               - the snow blown off the ridges: our own plumes' material M_RD_Peaks29_SnowPuff under /Game/RandomDungeon/Peaks29 (a soft
                 disc of drifting noise, unlit, translucent, two-sided, its opacity times the instance's custom data 0, faded where it
                 meets the ground and near the camera, its "Light" the daylight; made again each run) on PeaksSnowPuffMaterial29, the
                 engine's plane on PeaksSnowPuffMesh29; PeaksSnowFx29 a Niagara system named for snow blown (Snow with Blow, Drift, Wind,
                 Gust, Blizzard or Spindrift; none: left empty, the plumes laid: PeaksSnowMode29 0);
               - the soaring bird: eagle29.py's eagle (SourceArt/list29/eagle29/SK_Peaks29_Eagle.fbx: Blender first) imported under
                 /Game/RandomDungeon/Peaks29/Eagle (the mesh, then its takes into a scratch folder, checked, and moved over the old ones
                 with the scratch level open), its vertex colours' material M_Peaks29_Eagle, PeaksEagleMesh29, PeaksEagleAnim29 its Glide
                 and PeaksEagleFlap29 its Flap, scale 1 and yaw 0 (it faces +X at its real size); its import failing (or no FBX): an
                 eagle's, hawk's, falcon's, vulture's or condor's mesh found by name, else Medieval_Lake_Village's SM_Bird as a stand-in,
                 scaled by its bounds to a 2 m span (PeaksEagleScale29), a skeletal one's glide clip found by name;
               - the gusts' set Env.Gust29 in Sounds: SourceArt/list29/peaks29_sounds.json's, converted first by `rdc_sound_prep.py
                 SourceArt/list29/peaks29_sounds.json SourceArt/list29/audio_peaks29` (ignored), imported into
                 /Game/RandomDungeon/Peaks29/Audio (932 sounds' way); not converted: a sound wave under /Game named for a gust, a howl or
                 a whoosh of wind, not looping, 15 s or shorter; none: the set left out and said;
               - the wild animals' kinds Goat and Wolf checked among WildFauna (926 fauna and 890 make them).
             key=value args after the parts name an asset outright (snow=, crows=, eagle=, eagle_anim=, gust=). The level saved, loaded
             again and read back. Then 869 (the assets in a packaged game); wind28.json's
             biomes take the mountains and the peaks: 977 wind, then 944 nanite_wild and 869, sway their pines. In play rd.Peaks29 0
             lays nothing; its test is 888 peaks29 -Light
Args: <parts> [key=value ...] (default water; mechanics for PR 20's; peaks for PR 12's; placeloot, placeloot_icons <dir> for PR 19's; awning for PR 2's posts; volcano for PR 13a's lava; volcanopacks, ash, burned for PR 13b's: the order
for PR 13: 978 volcanopacks, 952, 978 volcano,ash,burned (burned after 887 data and the stages that append foliage), 944 nanite_wild,
927 collide fix, 869)."""
import os, sys, gc, shutil, json, math, re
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
# ---- PR 2: the awning's posts
REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SA = os.path.join(REPO, "claude_ue5", "SourceArt")
AW_RX = re.compile(r"^(Town|Heaven)\.Clutter24\.(Awning|Banner)(_\d+)?$")
AW_CELL = 10.0          # (cm: the footprint's cells, as RDList29a.cpp's)
AW_BAND = 0.25          # (the lowest share of the height the posts are looked for in)
AW_REACH = 0.30         # (a post reaches at least this share of the height)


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


def mesh_points(mesh, adjust):
    """every vertex and triangle of the mesh's LOD 0, the vertices in the piece's frame (through its Adjust)"""
    pts, tris = [], []
    for s in range(mesh.get_num_sections(0)):
        r = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(mesh, 0, s)
        vs, ts = r[0], r[1]
        base = len(pts)
        for v in vs:
            p = adjust.transform_location(v)
            pts.append((p.x, p.y, p.z))
        tris.extend(base + int(t) for t in ts)
    return pts, tris


def posts_of(pts, tris):
    """the posts at a piece's bottom: its lowest quarter in 10 cm cells joined by their eight neighbours; posts when every cluster is 50 cm
    or less across, they cover a fifth of the footprint or less and each reaches up; their feet the middles of their own vertices"""
    out = {"vertices": len(pts), "posted": False, "share": 1.0, "clusters": [], "feet": [], "why": ""}
    if len(pts) < 8: out["why"] = "no vertices read"; return out
    xs = [p[0] for p in pts]; ys = [p[1] for p in pts]; zs = [p[2] for p in pts]
    x0, x1, y0, y1, z0, z1 = min(xs), max(xs), min(ys), max(ys), min(zs), max(zs)
    h = z1 - z0
    out["bounds"] = [round(x0, 1), round(x1, 1), round(y0, 1), round(y1, 1), round(z0, 1), round(z1, 1)]
    out["foot_z"] = round(z0, 1)
    if h < 60.0 or max(x1 - x0, y1 - y0) < 60.0: out["why"] = "under 60 cm high or wide"; return out
    nx = min(400, int(math.ceil((x1 - x0) / AW_CELL)) + 1); ny = min(400, int(math.ceil((y1 - y0) / AW_CELL)) + 1)
    band = z0 + AW_BAND * h; up = z0 + AW_REACH * h
    cell_of = lambda p: (min(nx - 1, max(0, int((p[0] - x0) // AW_CELL))), min(ny - 1, max(0, int((p[1] - y0) // AW_CELL))))
    cells = {}
    for p in pts:
        if p[2] <= band: cells.setdefault(cell_of(p), 0)
    # (the clusters)
    n = 0
    for c in list(cells):
        if cells[c]: continue
        n += 1; cells[c] = n; st = [c]
        while st:
            a = st.pop()
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    b = (a[0] + dx, a[1] + dy)
                    if b in cells and not cells[b]: cells[b] = n; st.append(b)
    cl = {k: {"lo": [10 ** 6, 10 ** 6], "hi": [-1, -1], "sum": [0.0, 0.0], "n": 0, "reach": False} for k in range(1, n + 1)}
    for c, k in cells.items():
        e = cl[k]; e["lo"] = [min(e["lo"][0], c[0]), min(e["lo"][1], c[1])]; e["hi"] = [max(e["hi"][0], c[0]), max(e["hi"][1], c[1])]
    for p in pts:
        if p[2] <= band:
            e = cl[cells[cell_of(p)]]; e["sum"][0] += p[0]; e["sum"][1] += p[1]; e["n"] += 1
    # (each reaching up: a triangle's edge from a vertex in the band to one at 30 % of the height or more, within 30 cm in plan)
    for i in range(0, len(tris) - 2, 3):
        t = (tris[i], tris[i + 1], tris[i + 2])
        for a in t:
            pa = pts[a]
            if pa[2] > band: continue
            for b in t:
                pb = pts[b]
                if pb[2] >= up and math.hypot(pb[0] - pa[0], pb[1] - pa[1]) <= 30.0: cl[cells[cell_of(pa)]]["reach"] = True
    out["share"] = round(len(cells) / float(nx * ny), 4)
    for k, e in cl.items():
        out["clusters"].append({"cells": [e["hi"][0] - e["lo"][0] + 1, e["hi"][1] - e["lo"][1] + 1], "cm": [(e["hi"][0] - e["lo"][0] + 1) * AW_CELL, (e["hi"][1] - e["lo"][1] + 1) * AW_CELL],
                                "middle": [round(e["sum"][0] / max(e["n"], 1), 1), round(e["sum"][1] / max(e["n"], 1), 1)], "reach": e["reach"]})
    small = all(max(c["cm"]) <= 50.0 for c in out["clusters"])
    reach = all(c["reach"] for c in out["clusters"])
    out["posted"] = bool(out["clusters"]) and small and reach and out["share"] <= 0.2
    out["feet"] = [c["middle"] for c in out["clusters"]] if out["posted"] else []
    out["why"] = "posts" if out["posted"] else ", ".join(w for w, bad in (("a cluster wider than 50 cm", not small), ("a cluster not reaching up", not reach),
                                                                       (f"share {out['share']} over 0.2", out["share"] > 0.2)) if bad) or "no cluster"
    return out


def awning():
    g = generator()
    pcs = {str(k): v for k, v in g.get_editor_property("pieces").items()}
    names = sorted(k for k in pcs if AW_RX.match(k) or k == "Town.Sign")
    assert names, "978 awning: no Town.Clutter24.Awning / Banner piece on brokenspire (963 squares24 clutter first)"
    data = {"_about": "The list of 2026-12-17, PR 2 (978 awning; RD/RDList29a.cpp): the square's wall pieces measured on their own vertices in the "
                      "frame list 24 lays them in (the piece's Adjust): the bounds, the share of the footprint's 10 cm cells holding a vertex of the "
                      "lowest quarter of the height, its clusters (cells and cm across, middle, whether a triangle reaches 30 % of the height from "
                      "it), posted (every cluster 50 cm or less across and reaching up, the share 0.2 or less), the feet (the clusters' middles). "
                      "Written by the stage; the generator's Awnings29 is made from it.", "pieces": {}}
    lines = []
    for nm in names:
        p = pcs[nm]
        mesh = p.mesh
        if not mesh: REPORT.append(f"awning: {nm}: no mesh"); continue
        pts, tris = mesh_points(mesh, p.adjust)
        m = posts_of(pts, tris)
        # (a banner's or a sign's cloth and board hang from the wall by design: only an awning or a canopy stands on posts (the first run
        # found the banners' three hems "posted" and the C++ took them off the wall))
        if m["posted"] and not ("Awning" in nm or "Canopy" in nm): m["posted"] = False; m["why"] = "hung by design (not an awning)"; m["feet"] = []
        m["mesh"] = mesh.get_path_name().split(".")[0]
        m["size"] = [round(p.size.x, 1), round(p.size.y, 1), round(p.size.z, 1)]
        data["pieces"][nm] = m
        feet = ";".join(f"{f[0]:.0f},{f[1]:.0f}" for f in m["feet"])
        lines.append(f"{nm}|{1 if m['posted'] else 0}|{m.get('foot_z', 0.0):.1f}|{m['share']:.3f}|{feet}")
        REPORT.append(f"awning: {nm} ({m['mesh'].split('/')[-1]}, {m['vertices']} vertices): {'POSTED' if m['posted'] else 'no posts'} ({m['why']}), "
                      f"share {m['share']}, {len(m['clusters'])} clusters, feet {m['feet']}")
    g.set_editor_property("awnings29", lines)
    g.modify(); les.save_current_level()
    back = [str(x) for x in generator().get_editor_property("awnings29")]
    assert back == lines, ("978 awning: Awnings29 not read back as written", back, lines)
    out = os.path.join(SA, "list29", "awning29.json")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8", newline="\n") as f: json.dump(data, f, indent=1, ensure_ascii=False); f.write("\n")
    REPORT.append(f"awning: {len(lines)} pieces on the generator's Awnings29 ({sum(1 for l in lines if l.split('|')[1] == '1')} posted), "
                  f"{os.path.relpath(out, REPO)} written, the level saved")


# ---- PR 13a: the volcano's lava materials
MAPS = "/Game/RandomDungeon/Maps/"
LEVEL = "brokenspire"
LIST29 = os.path.join(REPO, "claude_ue5", "SourceArt", "list29")
BIOMES_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "biomes.json")
# (the packs in the launcher's vault cache: the folder copied, the content path it becomes, the top folders left out)
VAULT29 = r"I:\game assets\3d fab library data cache\VaultCache"
PACKS29 = [(os.path.join(VAULT29, "PureNatub9bc831e7f17V1", "data", "Content", "PureNature_Volcano"), "PureNature_Volcano", {"Scenes"}),
           (os.path.join(VAULT29, "VolcanoL816d51ae88f7V2", "data", "Content", "VolcanoLand"), "VolcanoLand", {"Levels", "Sequences"})]
# (a file whose presence says the whole pack was copied: the pruned VolcanoLand has meshes but no Niagara)
PACK_MARKS29 = {"PureNature_Volcano": os.path.join("Fx", "FXS_Hanging.uasset"), "VolcanoLand": os.path.join("Niagara", "NS_FireLoop.uasset")}


def gen():
    """the open level's generator (brokenspire loaded first when another level is open)"""
    if les.is_in_play_in_editor(): raise RuntimeError("978: stop play first")
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if w is None or w.get_name() != LEVEL:
        les.load_level(MAPS + LEVEL, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    return next((a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator)), None)


def find_by_name(names, classes):
    """{name: [object paths]} of the assets under /Game whose asset name is one of names, of the given classes (/Script/Engine names)"""
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    try:
        flt = unreal.ARFilter(package_paths=["/Game"], recursive_paths=True,
                              class_paths=[unreal.TopLevelAssetPath("/Script/Engine", c) for c in classes])
    except Exception:
        flt = unreal.ARFilter(package_paths=["/Game"], recursive_paths=True, class_names=list(classes))
    out = {n: [] for n in names}
    for a in ar.get_assets(flt):
        n = str(a.asset_name)
        if n in out: out[n].append(str(a.package_name) + "." + n)
    return out


def pick(paths):
    """of several, the one in the volcano pack's folder (its path names it), else the first"""
    if not paths: return None
    for p in paths:
        if "volcano" in p.lower(): return p
    return sorted(paths)[0]


def volcanopacks(only_missing=False):
    """the packs copied into Content: the files missing only (none overwritten); the registry scans what was copied"""
    content = os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()))
    scan = []
    for src, name, leave in PACKS29:
        dest = os.path.join(content, name)
        if only_missing and os.path.exists(os.path.join(dest, PACK_MARKS29[name])): continue
        if not os.path.isdir(src):
            if os.path.isdir(dest): REPORT.append(f"978 volcanopacks: {name}: the vault cache is not reachable; Content's is used"); continue
            if only_missing:          # (PR #294's review: ash and burned have fallbacks for a pack missing: said, not stopped)
                REPORT.append(f"978 volcanopacks: {name} is neither in the vault cache ({src}) nor in Content: the parts' fallbacks are used"); continue
            raise RuntimeError(f"978 volcanopacks: {name} is neither in the vault cache ({src}) nor in Content")
        n = had = mb = 0
        for root, dirs, files in os.walk(src):
            rel = os.path.relpath(root, src)
            dirs[:] = [d for d in dirs if not (rel == "." and d in leave)]
            out = dest if rel == "." else os.path.join(dest, rel)
            os.makedirs(out, exist_ok=True)
            for f in files:
                s, d = os.path.join(root, f), os.path.join(out, f)
                if os.path.exists(d): had += 1; continue
                shutil.copy2(s, d); n += 1; mb += os.path.getsize(s) / 1048576.0
        REPORT.append(f"978 volcanopacks: {name}: {n} files copied ({mb:.0f} MB), {had} already there (left out: {', '.join(sorted(leave))})")
        scan.append("/Game/" + name)
    if scan:
        unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(scan, True)
        REPORT.append(f"978 volcanopacks: the registry scanned {scan}; run 952 (their Niagara systems compiled and saved)")


def volcano():
    want = {"M_LavaMaster": ["Material"], "MI_SimpleLavaFlow": ["MaterialInstanceConstant"], "MI_StaticLava": ["MaterialInstanceConstant"]}
    found = find_by_name(list(want), ["Material", "MaterialInstanceConstant"])
    missing = [n for n in want if not found[n]]
    REPORT.append(f"978 volcano found: { {n: found[n] for n in want} }")
    if missing:
        raise RuntimeError(f"978 volcano: VolcanoLand is not in the project (no {', '.join(missing)} under /Game). Import the VolcanoLand pack "
                           f"(Fab) from the launcher's vault cache into Content (the user in the Epic Games Launcher), then run 952 (its Niagara "
                           f"systems compiled by 5.9) and this part again; 869 before a package")
    flow = eal.load_asset(pick(found["MI_SimpleLavaFlow"])); pool = eal.load_asset(pick(found["MI_StaticLava"]))
    master = eal.load_asset(pick(found["M_LavaMaster"]))
    if flow is None or pool is None: raise RuntimeError("978 volcano: the lava materials were found but did not load")
    par = lambda m: (m.get_editor_property("parent").get_path_name() if isinstance(m, unreal.MaterialInstance) and m.get_editor_property("parent") else None)
    REPORT.append(f"978 volcano master {master.get_path_name() if master else None}; flow {flow.get_path_name()} (parent {par(flow)}); "
                  f"pool {pool.get_path_name()} (parent {par(pool)})")
    g = gen()
    if g is None: raise RuntimeError(f"978 volcano: no generator on {LEVEL}")
    g.modify()
    g.set_editor_property("lava_flow_material29", flow); g.set_editor_property("lava_pool_material29", pool)
    les.save_current_level()
    fp, pp = flow.get_path_name(), pool.get_path_name()
    g = None; gc.collect()
    # (loaded again and read back)
    les.load_level(MAPS + LEVEL, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    g = next((a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator)), None)
    f2 = g.get_editor_property("lava_flow_material29") if g else None; p2 = g.get_editor_property("lava_pool_material29") if g else None
    ok = f2 is not None and p2 is not None and f2.get_path_name() == fp and p2.get_path_name() == pp
    REPORT.append(f"978 volcano read back: flow {f2.get_path_name() if f2 else None}, pool {p2.get_path_name() if p2 else None}: {'ok' if ok else 'FAILED'}")
    g = None; gc.collect()
    if not ok: raise RuntimeError("978 volcano: the generator's lava materials did not read back as set")


# ================================================================================================ PR 13b: ash, embers, burned land
def pkg(o):
    return o.get_path_name().split(".")[0] if o else ""


def first_of(paths, cls):
    """the first of paths that loads as cls (None: none)"""
    for p in paths:
        a = eal.load_asset(p) if eal.does_asset_exist(p) else None
        if a is not None and isinstance(a, cls): return a
    return None


def reload_gen():
    les.load_level(MAPS + LEVEL); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    return next((a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator)), None)


def ash():
    J = json.load(open(os.path.join(LIST29, "ash29.json"), encoding="utf-8"))
    ns = unreal.NiagaraSystem
    want = {"ash29_system": (J["ash"], ns), "embers29_system": (J["embers"], ns), "house_fire29_system": (J["fire"], ns),
            "burnt29_material": (J["burnt"], unreal.MaterialInterface)}
    got = {k: first_of(ps, cls) for k, (ps, cls) in want.items()}
    for k, (ps, _) in want.items():
        a = got[k]
        REPORT.append(f"978 ash {k}: {a.get_path_name() if a else 'NONE'}" + (f" (not the first: {ps[0]} is not in the project)" if a and pkg(a) != ps[0] else ""))
    if got["ash29_system"] is None or got["embers29_system"] is None:
        raise RuntimeError(f"978 ash: no ash or no embers among {J['ash']} / {J['embers']}")
    g = gen()
    if g is None: raise RuntimeError(f"978 ash: no generator on {LEVEL}")
    g.modify()
    for k, a in got.items():
        if a is not None: g.set_editor_property(k, a)
    g.set_editor_property("burnt29_words", [str(w) for w in J.get("words", [])])
    fx = [f"{k}={v}" for k, v in J.get("effects", {}).items() if not k.startswith("_")]
    g.set_editor_property("ash29_fx", fx)
    les.save_current_level()
    wrote = {k: (a.get_path_name() if a else None) for k, a in got.items()}
    g = None; gc.collect()
    g = reload_gen()
    back = {k: (g.get_editor_property(k).get_path_name() if g and g.get_editor_property(k) else None) for k in wrote}
    n_fx = len(g.get_editor_property("ash29_fx")) if g else -1
    ok = all(back[k] == v for k, v in wrote.items() if v) and n_fx == len(fx)
    REPORT.append(f"978 ash read back: {back}, {n_fx} numbers, {len(g.get_editor_property('burnt29_words')) if g else -1} words: {'ok' if ok else 'FAILED'}")
    g = None; gc.collect()
    if not ok: raise RuntimeError("978 ash: the generator's effects did not read back as set")


def burned_entry(e, path, hm, dens, scale, char):
    """an entry as 887 data builds a biomes.json row, the burned land's (Lava29 1)"""
    m = eal.load_asset(path); kind = e["kind"]; flags = e.get("flags", "")
    bb = m.get_bounding_box(); sc = hm * 100.0 / max(1.0, bb.max.z - bb.min.z)
    F = unreal.RDWildFoliage()
    F.set_editor_property("mesh", m); F.set_editor_property("kind", kind)
    F.set_editor_property("density", float(e["per_ha"]) * float(dens.get(kind, 1.0)))
    lo, hi = scale.get(kind, [0.8, 1.2])
    F.set_editor_property("scale_min", sc * lo); F.set_editor_property("scale_max", sc * hi)
    s_ = 30.0
    if "s" in flags:
        i = flags.index("s"); s_ = float("".join(ch for ch in flags[i + 1:] if ch.isdigit()) or 30)
    elif kind in ("grass", "flower", "reed", "crop"): s_ = 38.0
    elif kind == "tree": s_ = 32.0
    elif kind in ("rock", "ice"): s_ = 55.0
    F.set_editor_property("slope_max", s_)
    F.set_editor_property("sink", {"tree": 20.0, "rock": hm * 100 * 0.2, "ice": hm * 100 * 0.25, "log": 8.0}.get(kind, 3.0) / sc)
    cull = {"tree": 110000, "ice": 110000, "rock": 60000, "bush": 25000, "log": 20000, "grass": 6000, "flower": 5000, "reed": 9000}.get(kind, 30000)   # (887's)
    F.set_editor_property("cull_distance", float(cull))
    F.set_editor_property("collision", "c" in flags); F.set_editor_property("align", "a" in flags)
    F.set_editor_property("near_only", "n" in flags); F.set_editor_property("clump", 0.8 if "k" in flags else 0.0)
    F.set_editor_property("near_water", -1.0 if "W" in flags else (1.0 if "w" in flags else 0.0))
    if char is not None:
        F.set_editor_property("materials", [char] * len(m.get_editor_property("static_materials")))
    F.set_editor_property("lava29", 1); F.set_editor_property("lava29_keep", 1.0)
    return F


def burned():
    J = json.load(open(os.path.join(LIST29, "burned29.json"), encoding="utf-8"))
    B7 = json.load(open(BIOMES_JSON, encoding="utf-8")).get("list7", {})
    dens, scale = B7.get("density", {}), B7.get("scale", {})
    char = eal.load_asset(J["char_material"]) if eal.does_asset_exist(J["char_material"]) else None
    if char is None: REPORT.append(f"978 burned: no {J['char_material']}: the fallbacks keep their own materials")
    dry = set(J.get("dry", []))
    # (each entry's mesh: the first of its paths found)
    chosen, missing = {}, []
    for bn, rows in J["entries"].items():
        for i, e in enumerate(rows):
            for k, (p, hm) in enumerate(e["paths"]):
                if eal.does_asset_exist(p) and isinstance(eal.load_asset(p), unreal.StaticMesh):
                    chosen[(bn, i)] = (p, float(hm), k > 0); break
            else: missing.append(f"{bn}: {[p for p, _ in e['paths']]}")
    if missing: REPORT.append(f"978 burned: entries with none of their meshes in the project (left out): {missing}")
    if not chosen: raise RuntimeError("978 burned: none of burned29.json's meshes is in the project")
    g = gen()
    if g is None: raise RuntimeError(f"978 burned: no generator on {LEVEL}")
    bios = list(g.get_editor_property("wild_biomes"))
    names = [str(B.get_editor_property("name")).lower() for B in bios]
    for bn in set(J["entries"]) | set(J["keep"]):
        if bn.lower() not in names: raise RuntimeError(f"978 burned: no biome {bn!r} in the generator's table (887 data first)")
    n_old = n_notlast = 0; marked = {}; appended = {}; burned_meshes, green_meshes = set(), set()
    for bi, B in enumerate(bios):
        bn = names[bi]
        fol = list(B.get_editor_property("foliage"))
        last_other = max([i for i, F in enumerate(fol) if F.get_editor_property("lava29") != 1], default=-1)
        n_notlast += sum(1 for i, F in enumerate(fol) if F.get_editor_property("lava29") == 1 and i < last_other)
        n_old += sum(1 for F in fol if F.get_editor_property("lava29") == 1)
        fol = [F for F in fol if F.get_editor_property("lava29") != 1]
        keep = next((v for k, v in J["keep"].items() if k.lower() == bn), None)
        for fi, F in enumerate(fol):
            F.set_editor_property("lava29", 0); F.set_editor_property("lava29_keep", 1.0)
            m = F.get_editor_property("mesh"); kind = str(F.get_editor_property("kind"))
            if keep and m and kind in keep and pkg(m) not in dry:
                F.set_editor_property("lava29", 2); F.set_editor_property("lava29_keep", float(keep[kind]))
                marked.setdefault(bn, []).append(f"{m.get_name()} {kind} {keep[kind]}"); green_meshes.add(pkg(m))
            fol[fi] = F
        rows = next((v for k, v in J["entries"].items() if k.lower() == bn), None)
        if rows:
            bkey = next(k for k in J["entries"] if k.lower() == bn)
            for i, e in enumerate(rows):
                if (bkey, i) not in chosen: continue
                p, hm, fb = chosen[(bkey, i)]
                fol.append(burned_entry(e, p, hm, dens, scale, char if (fb and e.get("char") and char) else None))
                appended.setdefault(bn, []).append(p.rsplit("/", 1)[-1] + (" (fallback, charred)" if fb and e.get("char") and char else " (fallback)" if fb else ""))
                burned_meshes.add(p)
        B.set_editor_property("foliage", fol); bios[bi] = B
    both = burned_meshes & green_meshes
    if both: raise RuntimeError(f"978 burned: meshes both burned and green (the test could not tell them apart): {sorted(both)}")
    g.modify(); g.set_editor_property("wild_biomes", bios)
    les.save_current_level()
    REPORT.append(f"978 burned: appended {appended}; marked green {marked}; {n_old} of an earlier run taken out ({n_notlast} of them were not last: "
                  f"the entries after them moved)")
    want_b = sum(len(v) for v in appended.values()); want_g = sum(len(v) for v in marked.values())
    g = None; gc.collect()
    g = reload_gen()
    nb = ng = 0; order_ok = True
    for B in (g.get_editor_property("wild_biomes") if g else []):
        seen = False
        for F in B.get_editor_property("foliage"):
            s = F.get_editor_property("lava29")
            nb += s == 1; ng += s == 2
            if s == 1: seen = True
            elif seen: order_ok = False
    ok = nb == want_b and ng == want_g and order_ok
    REPORT.append(f"978 burned read back: {nb} burned entries (want {want_b}), {ng} green marked (want {want_g}), burned last {order_ok}: "
                  f"{'ok' if ok else 'FAILED'}; run 944 nanite_wild and 869 after it")
    g = None; gc.collect()
    if not ok: raise RuntimeError("978 burned: the biomes read back other than written")


EAL = unreal.EditorAssetLibrary
L29 = os.path.join(SA, "list29")


def gen_of_open_map():
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def open_map(m):
    les.load_level(MAPS + m); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    return gen_of_open_map()


def save_map(g):
    g.modify(); les.save_current_level()


# ================================================================================================ PR 19: loot tied to each place
PL = json.load(open(os.path.join(L29, "place_loot29.json"), encoding="utf-8"))
PL_TEMPLATE = {}          # (each like's item as text, from the first map that has it: copied onto the maps that lack it)


def pl_names():
    return {x["name"] for x in PL["items"]}


def pl_line_items(loot):
    """the item names of a loot line ('@recipe' left out)"""
    return [e.split("|")[0] for e in loot.split(";") if e and not e.startswith("@")]


def placeloot_items(g):
    """the new things on one map, their trade goods' worth and their recipes' joins; what the map lacks for them"""
    mine = pl_names()
    its = [i for i in g.get_editor_property("items") if str(i.get_editor_property("name")) not in mine]
    for i in its:
        n = str(i.get_editor_property("name"))
        if n in {x["like"] for x in PL["items"]}: PL_TEMPLATE.setdefault(n, i.export_text())
    art = {str(k) for k in g.get_editor_property("ui_art").keys()}
    comp = next((i for i in its if i.get_editor_property("kind") == unreal.RDItemKind.COMPONENT), None)
    added, borrowed, fallback = [], 0, []
    for X in PL["items"]:
        d = unreal.RDItemDef()
        if X["like"] in PL_TEMPLATE: d.import_text(PL_TEMPLATE[X["like"]])
        elif comp is not None: d.import_text(comp.export_text()); fallback.append(X["name"])
        else: raise AssertionError(("978 placeloot: no item like", X["like"], "nor any component on this map or the ones before it"))
        d.set_editor_property("name", X["name"]); d.set_editor_property("kind", getattr(unreal.RDItemKind, X["kind"]))
        d.set_editor_property("amount", 0.0); d.set_editor_property("seconds", 0.0); d.set_editor_property("weight", 0.0)
        lo, hi = X["band"]; d.set_editor_property("tiers", list(range(int(lo), int(hi) + 1)))
        d.set_editor_property("looks", X["looks"])
        d.set_editor_property("buff_kind", unreal.Name("None")); d.set_editor_property("buff_amount", 0.0); d.set_editor_property("buff_seconds", 0.0)
        if X["icon"] in art: d.set_editor_property("icon", unreal.Name(X["icon"]))
        else: borrowed += 1          # (its like's picture until placeloot_icons brings its own)
        added.append(d)
    g.set_editor_property("items", its + added)
    have = {str(i.get_editor_property("name")) for i in its} | mine
    # (the trade goods: a line each, the ones of before taken out)
    tg = [str(l) for l in g.get_editor_property("trade_goods16") if str(l).split("|")[0] not in mine]
    tg += [f"{X['name']}|{int(X['value'])}" for X in PL["items"]]
    g.set_editor_property("trade_goods16", tg)
    # (the joins: beside the thing they stand in for, in every recipe part that asks for it)
    joins = {X["joins"]: X["name"] for X in PL["items"] if X.get("joins")}
    recs = list(g.get_editor_property("recipes")); n_join = 0
    for r in recs:
        parts = list(r.get_editor_property("parts"))
        for p in parts:
            any_of = [a for a in p.get_editor_property("any_of") if str(a) not in mine]
            for old, new in joins.items():
                if any(str(a) == old for a in any_of): any_of.append(unreal.Name(new)); n_join += 1
            p.set_editor_property("any_of", any_of)
        r.set_editor_property("parts", parts)
    g.set_editor_property("recipes", recs)
    missing = sorted({n for pl in PL["places"].values() for n in pl_line_items(pl["loot"]) if n not in have})
    txt = f"{len(added)} things ({borrowed} with their like's picture), {len(tg)} trade goods, {n_join} recipe parts joined"
    if fallback: txt += f", copied from a component (no like): {', '.join(fallback)}"
    if missing: txt += f", the lists' things not on this map: {', '.join(missing)}"
    return txt, missing


def placeloot_table(g):
    """brokenspire's PlaceLoot29: every structure's and ruin's kind a line, every line's group and kind the map's"""
    sites = {str(k.get_editor_property("name")) for k in g.get_editor_property("wild_site_kinds")}
    ruins = {str(k.get_editor_property("name")) for k in g.get_editor_property("wild_ruin_kinds")}
    known = {"site": sites, "ruin": ruins}
    lines, bad = [], []
    for head, pl in PL["places"].items():
        grp, _, kind = head.partition(":")
        if grp in known and kind not in known[grp]: bad.append(head); continue
        lines.append(f"{head}|{pl['loot']}")
    assert not bad, ("978 placeloot: places the map has no kind of", bad)
    uncovered = sorted([f"site:{k}" for k in sites if f"site:{k}" not in PL["places"]] + [f"ruin:{k}" for k in ruins if f"ruin:{k}" not in PL["places"]])
    assert not uncovered, ("978 placeloot: kinds with no list of their own", uncovered)
    g.set_editor_property("place_loot29", lines)
    return f"PlaceLoot29: {len(lines)} places ({len(sites)} structures, {len(ruins)} ruins)", len(lines)


def placeloot(args):
    want = None
    for m in PL["maps"]:
        if not EAL.does_asset_exist(MAPS + m): REPORT.append(f"placeloot: no map {m}"); continue
        g = open_map(m)
        txt, missing = placeloot_items(g)
        # (PR #295's review: the place things kept out of every store, stand, draw, shelf and armory by name: CaveItemAllowed16)
        g.set_editor_property("place_items29", sorted(pl_names())); txt += f", {len(pl_names())} kept out of the stores"
        if m == "brokenspire":
            assert not missing, ("978 placeloot: the places' lists name things brokenspire lacks", missing)
            t2, want = placeloot_table(g); txt += "; " + t2
        save_map(g)
        g = None; gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        REPORT.append(f"placeloot {m}: {txt}")
    # (read back from the saved level)
    if want is not None:
        g = open_map("brokenspire")
        got = [str(l) for l in g.get_editor_property("place_loot29")]
        its = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}
        ok = len(got) == want and all(n in its for n in pl_names()) and \
             sorted(str(n) for n in g.get_editor_property("place_items29")) == sorted(pl_names())
        REPORT.append(f"placeloot read back on brokenspire: {len(got)} lines of {want}, the new things {'all there' if ok else 'NOT all there'}")
        assert ok, ("978 placeloot: read back", len(got), want)
        g = None; gc.collect()


def import_icons(folder, names):
    """each picture as T_RDM4_<name> under /Game/RandomDungeon/UI (954's way), the textures by name; those not in the folder left out"""
    at = unreal.AssetToolsHelpers.get_asset_tools(); tex = {}
    for n in names:
        f = os.path.join(folder, f"{n}.png")
        if not os.path.exists(f): continue
        tk = unreal.AssetImportTask(); tk.set_editor_property("filename", f); tk.set_editor_property("destination_path", "/Game/RandomDungeon/UI")
        tk.set_editor_property("destination_name", f"T_RDM4_{n}"); tk.set_editor_property("replace_existing", True); tk.set_editor_property("automated", True); tk.set_editor_property("save", False)
        at.import_asset_tasks([tk])
        t = unreal.load_asset(f"/Game/RandomDungeon/UI/T_RDM4_{n}")
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON); t.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        t.set_editor_property("never_stream", True); t.set_editor_property("srgb", True)
        EAL.save_loaded_asset(t, False); tex[n] = t
    return tex


def put_art(g, tex):
    ua = g.get_editor_property("ui_art")
    for n, t in tex.items():
        a = unreal.RDUIArt(); a.set_editor_property("texture", t)
        a.set_editor_property("border", unreal.Vector4(0, 0, 0, 0)); a.set_editor_property("inner", unreal.Vector4(0, 0, 1, 1))
        ua[unreal.Name(n)] = a
    g.set_editor_property("ui_art", ua)


def placeloot_icons(args):
    assert args, "978 placeloot_icons <dir>: the folder of rdm4_ui_cut.py --export's pictures"
    folder = args[0]
    assert os.path.isdir(folder), ("978 placeloot_icons: no folder", folder)
    keys = {X["name"]: X["icon"] for X in PL["items"]}
    tex = import_icons(folder, sorted(set(keys.values())))
    not_done = sorted(n for n, k in keys.items() if k not in tex)
    for m in PL["maps"]:
        if not EAL.does_asset_exist(MAPS + m): continue
        g = open_map(m)
        put_art(g, tex)
        its = list(g.get_editor_property("items")); n = 0
        for i in its:
            k = keys.get(str(i.get_editor_property("name")))
            if k and k in tex: i.set_editor_property("icon", unreal.Name(k)); n += 1
        g.set_editor_property("items", its)
        save_map(g)
        g = None; gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        REPORT.append(f"placeloot_icons {m}: {len(tex)} pictures, {n} things given theirs")
    REPORT.append("placeloot_icons: " + (f"NOT DONE for {len(not_done)}: {', '.join(not_done)}" if not_done else f"all {len(keys)} pictures"))
PEAKS_CROWS = ["NS_Crows_01", "NS_Crow_Flock"]          # (in order; then any "crow", then a birds' flock as a stand-in)
PEAKS_BIRDS = ["NS_Flying_Birds_01a", "NS_BirdFlock"]
PEAKS_SNOW = re.compile(r"(?i)snow.*(blow|drift|wind|gust|blizzard|spindrift)|(blow|drift|wind|gust|blizzard|spindrift).*snow")
PEAKS_EAGLE = re.compile(r"(?i)(eagle|hawk|falcon|vulture|condor|buzzard)")
PEAKS_EAGLE_STANDIN = "/Game/Medieval_Lake_Village/Meshs/SM_Bird"
PEAKS_GUST = re.compile(r"(?i)gust|howl|whoosh|wind_?blow|blizzard")
PEAKS_SPAN_CM = 200.0          # (the soaring bird's wings, an eagle's)
P29 = "/Game/RandomDungeon/Peaks29"
PUFF_MAT = P29 + "/M_RD_Peaks29_SnowPuff"
PUFF_QUAD = "/Engine/BasicShapes/Plane"          # (100 cm a side, facing +Z: the Rogue's smoke puffs' too)
PUFF_COLOR = [0.84, 0.88, 0.95]
PUFF_OPACITY = 0.5
EAGLE_DIR = P29 + "/Eagle"
EAGLE_MAT = P29 + "/M_Peaks29_Eagle"
EAGLE_KEYS = ["Glide", "Flap"]
SCRATCH = "/Game/RandomLevel/Test/rl_scratch"          # (open while the old clips are deleted: brokenspire holds them)
SA29 = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "list29")
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def p29_folder(d):
    if not eal.does_directory_exist(d): eal.make_directory(d)


def p29_material(path, build):
    """a material made again in place (its expressions cleared: whatever points at it keeps pointing at it); build(m, n, c, custom)"""
    d, name = path.rsplit("/", 1)
    p29_folder(d)
    if eal.does_asset_exist(path): m = unreal.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = TOOLS.create_asset(name, d, unreal.Material, unreal.MaterialFactoryNew())
    y = [0]

    def n(cls, **props):
        y[0] += 110; e = MEL.create_material_expression(m, cls, -700, y[0])
        for k, v in props.items(): e.set_editor_property(k, v)
        return e

    def c(a, ap, b, bp):
        assert MEL.connect_material_expressions(a, ap, b, bp) is not False, f"{name}: pin {bp}"

    def custom(code, ins, out=unreal.CustomMaterialOutputType.CMOT_FLOAT1):
        e = n(unreal.MaterialExpressionCustom); e.set_editor_property("code", code); e.set_editor_property("output_type", out)
        cis = []
        for nm in ins:
            ci = unreal.CustomInput(); ci.set_editor_property("input_name", nm); cis.append(ci)
        e.set_editor_property("inputs", cis)
        return e
    build(m, n, c, custom)
    MEL.recompile_material(m); eal.save_loaded_asset(m, only_if_is_dirty=False)
    ins = MEL.get_statistics(m).num_pixel_shader_instructions
    assert ins > 0, f"978 peaks: {name} did not compile"
    return m, ins


def peaks_puff_material():
    """the plumes' puff (925's puff, stretched a little along its quad's u and paler): its shape's soft disc broken by drifting noise,
    times the Opacity, the instance's custom data 0 (its fade in and out: the game's), the ground's depth (no hard line where it meets
    the rock) and the camera's distance (none over her eyes); its colour times "Light" (the daylight: the game's)"""
    def build(m, n, c, custom):
        uv = n(unreal.MaterialExpressionTextureCoordinate, coordinate_index=0); wp = n(unreal.MaterialExpressionWorldPosition); tm = n(unreal.MaterialExpressionTime)
        sh = custom("float2 d = (U - 0.5) * float2(1.0, 1.25); float r = length(d) * 2.0;\n"
                    "float n = sin(P.x * 0.011 + T * 0.9 + d.x * 5.0) * sin(P.y * 0.013 - T * 0.7 + d.y * 6.0) * 0.5 + 0.5;\n"
                    "float m = sin((d.x * 9.0 + d.y * 4.0) + T * 1.3 + P.z * 0.012) * 0.5 + 0.5;\n"
                    "float a = saturate(1.0 - r * (0.8 + 0.4 * n)); a = a * a * (3.0 - 2.0 * a);\nreturn a * (0.55 + 0.3 * n + 0.15 * m);", ["U", "P", "T"])
        c(uv, "", sh, "U"); c(wp, "", sh, "P"); c(tm, "", sh, "T")
        cd = n(unreal.MaterialExpressionPerInstanceCustomData, data_index=0)
        try: cd.set_editor_property("const_default_value", 1.0)          # (seen without instance data: whole)
        except Exception: pass
        sd = n(unreal.MaterialExpressionSceneDepth); pd = n(unreal.MaterialExpressionPixelDepth)
        op = custom("float g = saturate((SD - PD) / 200.0);\nfloat e = saturate((PD - 300.0) / 600.0);\nreturn saturate(S * O * D * g * e);", ["S", "O", "D", "SD", "PD"])
        c(sh, "", op, "S"); c(n(unreal.MaterialExpressionScalarParameter, parameter_name="Opacity", default_value=PUFF_OPACITY), "", op, "O")
        c(cd, "", op, "D"); c(sd, "", op, "SD"); c(pd, "", op, "PD")
        col = n(unreal.MaterialExpressionVectorParameter, parameter_name="Color", default_value=unreal.LinearColor(*(PUFF_COLOR + [1])))
        em = custom("return C * L * (0.8 + 0.3 * S);", ["C", "L", "S"], unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        c(col, "", em, "C"); c(n(unreal.MaterialExpressionScalarParameter, parameter_name="Light", default_value=1.0), "", em, "L"); c(sh, "", em, "S")
        assert MEL.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR) is not False
        assert MEL.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY) is not False
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("two_sided", True)
        # (a packaged game draws a mesh only in a material with its usage: the plumes are an instanced component)
        m.set_editor_property("used_with_instanced_static_meshes", True); m.set_editor_property("used_with_static_lighting", False)
    return p29_material(PUFF_MAT, build)


def peaks_eagle_material():
    """the eagle's colours are its vertices' (eagle29.py writes sRGB bytes; the engine reads them as they are: made linear here)"""
    def build(m, n, c, custom):
        vc = n(unreal.MaterialExpressionVertexColor)
        bc = custom("return pow(saturate(V.rgb), 2.2);", ["V"], unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        c(vc, "", bc, "V")
        assert MEL.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR) is not False
        r = n(unreal.MaterialExpressionConstant, r=0.85)
        assert MEL.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS) is not False
        m.set_editor_property("two_sided", True)          # (the wings' thin plates seen from under)
        m.set_editor_property("used_with_skeletal_mesh", True)
    return p29_material(EAGLE_MAT, build)


def p29_run_task(path, dest, opts):
    t = unreal.AssetImportTask(); t.filename = path; t.destination_path = dest
    t.automated = True; t.replace_existing = True; t.save = True; t.options = opts
    TOOLS.import_asset_tasks([t])
    return list(t.imported_object_paths)


def p29_fbx_options(mesh_too, skeleton=None):
    o = unreal.FbxImportUI()
    o.set_editor_property("import_mesh", mesh_too); o.set_editor_property("import_as_skeletal", True)
    o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH if mesh_too else unreal.FBXImportType.FBXIT_ANIMATION)
    if skeleton: o.set_editor_property("skeleton", skeleton)
    if mesh_too:
        o.skeletal_mesh_import_data.set_editor_property("update_skeleton_reference_pose", True)
        o.skeletal_mesh_import_data.set_editor_property("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)
    o.set_editor_property("import_animations", not mesh_too); o.set_editor_property("import_materials", False); o.set_editor_property("import_textures", False)
    return o


def p29_eagle_key(name):
    k = name.split("_")[-1]
    return k if k in EAGLE_KEYS else None


def peaks_eagle_import():
    """eagle29.py's eagle (969's way): the mesh over what is there, its takes into a scratch folder, checked against eagle29.json's
    lengths, then moved over the old clips with the scratch level open; (mesh, {key: clip}) or raises"""
    fbx = os.path.join(SA29, "eagle29", "SK_Peaks29_Eagle.fbx"); rj = os.path.join(SA29, "eagle29.json")
    if not os.path.exists(fbx) or not os.path.exists(rj):
        raise RuntimeError(f"{fbx} is not there: run blender -b -P pipeline/blender_numpy/eagle29.py -- claude_ue5/SourceArt/list29/eagle29 first")
    import json
    R = json.load(open(rj, encoding="utf-8"))
    p29_folder(EAGLE_DIR)
    p29_run_task(fbx, EAGLE_DIR, p29_fbx_options(True))
    def here():
        a = [unreal.load_asset(x.split(".")[0]) for x in eal.list_assets(EAGLE_DIR, recursive=False)]
        return next((x for x in a if isinstance(x, unreal.SkeletalMesh)), None), {p29_eagle_key(x.get_name()): x for x in a if isinstance(x, unreal.AnimSequence) and p29_eagle_key(x.get_name())}
    mesh, _old = here(); _old = None
    if not mesh: raise RuntimeError(f"no skeletal mesh came from {fbx}")
    tmp = f"{EAGLE_DIR}/_takes"
    if eal.does_directory_exist(tmp): eal.delete_directory(tmp)
    p29_run_task(fbx, tmp, p29_fbx_options(False, mesh.get_editor_property("skeleton")))
    new, off = {}, []
    for x_ in eal.list_assets(tmp, recursive=True):
        s = unreal.load_asset(x_.split(".")[0])
        k = p29_eagle_key(s.get_name()) if isinstance(s, unreal.AnimSequence) else None
        if k:
            L = float(R["clips"][k]["length_s"])
            if abs(s.get_play_length() - L) > 1.0 / 30.0 + 0.005: off.append(f"{k} {s.get_play_length():.3f} s for {L:.3f}")
            new[k] = (x_.split(".")[0], s.get_name())
        s = None
    bad = [k for k in EAGLE_KEYS if k not in new] + off
    if bad:
        eal.delete_directory(tmp)
        raise RuntimeError(f"the eagle's takes did not import as Blender built them ({bad})")
    mesh = None
    old = [x.split(".")[0] for x in eal.list_assets(EAGLE_DIR, recursive=False) if eal.find_asset_data(x.split(".")[0]).asset_class_path.asset_name == "AnimSequence"]
    if old:
        if not ues.get_editor_world().get_path_name().startswith(SCRATCH + "."):
            unreal.EditorLoadingAndSavingUtils.load_map(SCRATCH)
        gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        for x in old: eal.delete_asset(x)
    for k in EAGLE_KEYS: eal.rename_asset(new[k][0], f"{EAGLE_DIR}/{new[k][1]}")
    eal.delete_directory(tmp)
    mesh, seqs = here()
    mat, ins = peaks_eagle_material()
    ms = list(mesh.get_editor_property("materials"))
    for k in range(len(ms)): ms[k].set_editor_property("material_interface", mat)
    mesh.modify(); mesh.set_editor_property("materials", ms); eal.save_loaded_asset(mesh, only_if_is_dirty=False)
    REPORT.append(f"peaks: eagle29 imported: {mesh.get_name()} ({R['triangles']} triangles, {len(R['bones'])} bones, span {R['size_cm']['span_y']} cm), "
                  f"clips " + ", ".join(f"{k} {s.get_play_length():.2f} s" for k, s in sorted(seqs.items())) + f", {EAGLE_MAT.rsplit('/', 1)[1]} {ins} instructions")
    return mesh, seqs


def peaks_gust_import():
    """the gusts converted by rdc_sound_prep.py from peaks29_sounds.json (932 sounds' way): ({set key: (waves, spec)}) or {} when not
    converted"""
    import json
    aud = os.path.join(SA29, "audio_peaks29"); idx = os.path.join(aud, "index.json")
    if not os.path.exists(idx):
        REPORT.append("peaks: the gusts not converted (run rdc_sound_prep.py SourceArt/list29/peaks29_sounds.json SourceArt/list29/audio_peaks29 first): looked for by name")
        return {}
    J29 = json.load(open(os.path.join(SA29, "peaks29_sounds.json"), encoding="utf-8")); I = json.load(open(idx, encoding="utf-8"))
    dest = P29 + "/Audio"; p29_folder(dest)
    made = {}
    for key, spec in J29["sets"].items():
        waves = []
        for f in I.get(key, {}).get("files", []):
            t_ = unreal.AssetImportTask(); t_.set_editor_property("filename", os.path.join(aud, f)); t_.set_editor_property("destination_path", dest)
            t_.set_editor_property("destination_name", "SW_" + f[:-4]); t_.set_editor_property("replace_existing", True); t_.set_editor_property("automated", True)
            TOOLS.import_asset_tasks([t_])
            w = unreal.load_asset(f"{dest}/SW_{f[:-4]}")
            if w: w.set_editor_property("looping", False); eal.save_loaded_asset(w, False); waves.append(w)
        if waves: made[key] = (waves, spec)
        else: REPORT.append(f"peaks: the gusts' set {key}: no file imported from {aud}")
    return made


def peaks_assets(cls_pkg, cls_name):
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    flt = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath(cls_pkg, cls_name)], package_paths=["/Game"], recursive_paths=True)
    return sorted((str(a.asset_name), str(a.package_name)) for a in ar.get_assets(flt))


def peaks_load(path, what):
    a = eal.load_asset(path) if path and eal.does_asset_exist(path) else None
    if path and not a: REPORT.append(f"peaks: {what} {path} named but not found")
    return a


def peaks():
    # ---- made here first (the eagle's clips moved over the old ones with the scratch level open)
    puff_mat, puff_ins = peaks_puff_material()
    puff_quad = unreal.load_asset(PUFF_QUAD)
    REPORT.append(f"peaks: the plumes' puff {PUFF_MAT} ({puff_ins} instructions) on {PUFF_QUAD if puff_quad else 'NO QUAD'}")
    our_eagle, our_seqs = None, {}
    if not OPTS.get("eagle"):
        try: our_eagle, our_seqs = peaks_eagle_import()
        except Exception as e: REPORT.append(f"peaks: eagle29 NOT IMPORTED ({e}): a bird found by name or the stand-in instead")
    our_gusts = {} if OPTS.get("gust") else peaks_gust_import()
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
    eagle = OPTS.get("eagle") or (our_eagle.get_path_name().split(".")[0] if our_eagle else None)
    if not eagle:
        for cls in (("/Script/Engine", "SkeletalMesh"), ("/Script/Engine", "StaticMesh")):
            eagle = next((p for n, p in peaks_assets(*cls) if PEAKS_EAGLE.search(n) and "fern" not in n.lower()), None)
            if eagle: break
    stand_eagle = False
    if not eagle and eal.does_asset_exist(PEAKS_EAGLE_STANDIN): eagle = PEAKS_EAGLE_STANDIN; stand_eagle = True
    eagle_a = peaks_load(eagle, "the soaring bird")
    anim_a = None
    scale = 1.0
    flap_a = None
    if our_eagle and eagle_a and eagle_a.get_path_name() == our_eagle.get_path_name():
        # (ours: at its real size, facing +X, its glide and its wingbeats)
        anim_a = peaks_load(OPTS["eagle_anim"], "the bird's clip") if OPTS.get("eagle_anim") else our_seqs.get("Glide")
        flap_a = our_seqs.get("Flap")
        span = 0.0
    elif isinstance(eagle_a, unreal.SkeletalMesh):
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
    gspec = {}
    if gust: waves = [w for w in [peaks_load(gust, "the gust")] if w]
    elif our_gusts:
        key0 = str(g.get_editor_property("peaks_gust_set29"))
        waves, gspec = our_gusts.get(key0) or next(iter(our_gusts.values()))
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
        s.set_editor_property("volume", float(gspec.get("volume", 0.8))); s.set_editor_property("pitch", float(gspec.get("pitch", 1.0)))
        s.set_editor_property("pitch_variation", float(gspec.get("pitch_var", 0.08))); s.set_editor_property("inner_radius", float(gspec.get("inner", 600.0)))
        s.set_editor_property("falloff_distance", float(gspec.get("falloff", 6000.0))); s.set_editor_property("b2d", bool(gspec.get("flat", False)))
        snd[key] = s; g.set_editor_property("sounds", snd)
        REPORT.append(f"peaks: gusts {key}: " + ", ".join(f"{w.get_name()} {float(w.get_editor_property('duration')):.1f} s" for w in waves))
    else:
        REPORT.append(f"peaks: gusts NOT FOUND (no sound wave under /Game named for a gust or a howl of wind, not looping, 15 s or shorter: the wind loops (Weather.Wind, UltimateHorsePack's ambiance) would never stop as a one-shot); the set {key} left out")
    # ---- the generator's assets
    g.set_editor_property("peaks_crows_fx29", crows_a if isinstance(crows_a, unreal.NiagaraSystem) else None)
    g.set_editor_property("peaks_snow_fx29", snow_a if isinstance(snow_a, unreal.NiagaraSystem) else None)
    g.set_editor_property("peaks_eagle_mesh29", eagle_a if isinstance(eagle_a, (unreal.StaticMesh, unreal.SkeletalMesh)) else None)
    g.set_editor_property("peaks_eagle_anim29", anim_a)
    g.set_editor_property("peaks_eagle_flap29", flap_a)
    g.set_editor_property("peaks_eagle_scale29", float(scale))
    if flap_a or (our_eagle and eagle_a and eagle_a.get_path_name() == our_eagle.get_path_name()): g.set_editor_property("peaks_eagle_yaw29", 0.0)
    g.set_editor_property("peaks_snow_puff_material29", puff_mat)
    g.set_editor_property("peaks_snow_puff_mesh29", puff_quad)
    # ---- the herds' kinds (made by 926 fauna and 890: checked, not made here)
    fauna = {str(f.get_editor_property("name")): f for f in g.get_editor_property("wild_fauna")}
    for prop in ("peaks_goat_kind29", "peaks_wolf_kind29"):
        k = str(g.get_editor_property(prop)); f = fauna.get(k)
        REPORT.append(f"peaks: {prop} {k}: " + ("a wild animal with a mesh" if f and f.get_editor_property("mesh") else ("THERE WITHOUT A MESH" if f else "NOT AMONG WildFauna (926 fauna / 890 first)")))
    g.modify(); les.save_current_level()
    # (read back from the level as saved, loaded again)
    les.load_level(MAP)
    g = generator()
    props = (("peaks_crows_fx29", crows_a), ("peaks_snow_fx29", snow_a), ("peaks_eagle_mesh29", eagle_a), ("peaks_eagle_anim29", anim_a),
             ("peaks_eagle_flap29", flap_a), ("peaks_snow_puff_material29", puff_mat), ("peaks_snow_puff_mesh29", puff_quad))
    back = {p: g.get_editor_property(p) for p, _a in props}
    gone = [p for p, a in props if a and not back[p]]
    if gone: raise RuntimeError(f"978 peaks: not saved on the generator: {gone}")
    has_gust = str(key) in [str(k_) for k_ in g.get_editor_property("sounds").keys()]
    REPORT.append("peaks: the generator's: " + ", ".join(f"{p}={v.get_name() if v else 'none'}" for p, v in back.items()) + f", scale {g.get_editor_property('peaks_eagle_scale29')}, gust set {'there' if has_gust else 'none'}")
    del back, ns, by, waves, snd, fauna, props, puff_mat, puff_quad, our_eagle, our_seqs, our_gusts


MECH_KINDS = ("levers", "gauntlet", "waves", "climb", "escape")


def mech_kv(d):
    """a dict's numbers and words as k=v;... (its "_" notes and the mechanic's name left out)"""
    out = []
    for k, v in d.items():
        if k.startswith("_") or k == "mechanic": continue
        out.append(f"{k}={v:g}" if isinstance(v, (int, float)) and not isinstance(v, bool) else f"{k}={v}")
    return ";".join(out)


def mechanics():
    J = json.load(open(os.path.join(SA, "list29", "mechanics29.json"), encoding="utf-8"))
    g = generator()
    sites = [str(k.get_editor_property("name")) for k in g.get_editor_property("wild_site_kinds")]
    kinds = J["kinds"]
    missing = [s for s in sites if s not in kinds]
    extra = [k for k in kinds if k not in sites]
    if missing or extra: raise RuntimeError(f"978 mechanics: the generator's structure kinds without a mechanic {missing}, the json's kinds the generator lacks {extra}")
    bad = [k for k, v in kinds.items() if v.get("mechanic") not in MECH_KINDS]
    if bad: raise RuntimeError(f"978 mechanics: kinds with no known mechanic: {bad}")
    lines = [f"mech|{m}|{mech_kv(J['mechanics'][m])}" for m in MECH_KINDS]
    lines += [f"kind|{k}|{v['mechanic']}|{mech_kv(v)}" for k, v in kinds.items()]
    lines += [f"sound|{u}|{s}" for u, s in J["sounds"].items()]
    names = [str(k) for k in g.get_editor_property("pieces").keys()]
    for need in ("Town.LeverPost", "Town.LeverArm"):
        if need not in names: raise RuntimeError(f"978 mechanics: the generator has no piece {need} (the levers' look)")
    g.set_editor_property("mechanics29", lines)
    set_ = {}
    for prop, paths in J["assets"].items():
        a = next((unreal.load_asset(x) for x in paths if eal.does_asset_exist(x)), None)
        if a is None: raise RuntimeError(f"978 mechanics: none of {paths} exists ({prop})")
        g.set_editor_property(prop, a)
        set_[prop] = a.get_path_name()
    g.modify(); les.save_current_level()
    # (read back from the level as saved, loaded again)
    les.load_level(MAP)
    g = generator()
    back = [str(x) for x in g.get_editor_property("mechanics29")]
    if back != lines: raise RuntimeError(f"978 mechanics: {len(back)} lines saved against {len(lines)} written")
    nobody = [p for p in set_ if not g.get_editor_property(p)]
    if nobody: raise RuntimeError(f"978 mechanics: not saved on the generator: {nobody}")
    count = {m: sum(1 for v in kinds.values() if v["mechanic"] == m) for m in MECH_KINDS}
    REPORT.append(f"mechanics: {len(lines)} lines ({len(kinds)} kinds: " + ", ".join(f"{m} {n}" for m, n in count.items()) + f"), {len(set_)} parts")
    del g


# (PR #294's review: volcano (PR 13a's lava) needs neither pack; ash and burned are the packs' users)
if "volcanopacks" not in PARTS and any(p in PARTS for p in ("ash", "burned")): volcanopacks(only_missing=True)
for part in PARTS:
    if part == "water": water()
    elif part == "awning": awning()
    elif part == "volcano": volcano()
    elif part == "volcanopacks": volcanopacks()
    elif part == "ash": ash()
    elif part == "burned": burned()
    elif part == "mechanics": mechanics()
    elif part == "placeloot": placeloot(sys.argv[2:])
    elif part == "placeloot_icons": placeloot_icons(sys.argv[2:])
    elif part == "peaks": peaks()
    else: raise RuntimeError(f"978: unknown part {part!r}")

print("978 " + " | ".join(REPORT))
del les, ues, eas, eal
gc.collect()

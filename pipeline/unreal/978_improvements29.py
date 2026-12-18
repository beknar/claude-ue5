"""improvements29: the user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md, a PR a piece; C++
RD/RDList29*.cpp): its stage for the fixes and the biomes, on `brokenspire` (play stopped; the level is loaded if another is open).
Parts (argv, comma separated):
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
Args: [volcanopacks][,volcano][,ash][,burned]   (no argument: volcano). The order for PR 13: 978 volcanopacks, 952, 978 volcano,ash,burned
(burned after 887 data and the stages that append foliage), 944 nanite_wild, 927 collide fix, 869"""
import gc, os, sys, json, shutil, unreal
MAPS = "/Game/RandomDungeon/Maps/"
LEVEL = "brokenspire"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary
PARTS = [p for a in sys.argv[1:] for p in a.split(",") if p] or ["volcano"]
REPORT = []
REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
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
        les.load_level(MAPS + LEVEL); unreal.SystemLibrary.execute_console_command(None, "obj gc")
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
    les.load_level(MAPS + LEVEL); unreal.SystemLibrary.execute_console_command(None, "obj gc")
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


try:
    if "volcanopacks" in PARTS: volcanopacks()
    elif any(p in PARTS for p in ("volcano", "ash", "burned")): volcanopacks(only_missing=True)
    if "volcano" in PARTS: volcano()
    if "ash" in PARTS: ash()
    if "burned" in PARTS: burned()
finally:
    for r in REPORT: print(r)
    unreal.SystemLibrary.execute_console_command(None, "obj gc")
del REPORT
gc.collect()

"""The user's list of 2026-12-19 (docs/improvements30.txt, its plan docs/improvements30_plan.md): its stages, by part.

  sway   (PR 4) list 28's sway (977 wind's Custom node "Wind28") in every material under /Game/RandomDungeon/Wild given each instance's own
         phase, frequency and gust: the code of wind_sway30.py and an input R fed by PerInstanceRandom times MPC_RD_Wind's Phase30 (added to
         the collection, default 1; the game sets it from rd.SwayPhase30). A material without the node is left; one already given R keeps its
         feed. Each changed material recompiled and saved. And the packs' wind functions that sway every tree by time alone (Wildlands'
         MF_Wind_01: the pines' trunks; its reroute "Wind Global Speed") given the same PerInstanceRandom times Phase30 added to their time
         (URDWind30::PhaseFn30, nodes "rdw30"), their users recompiled. The open map need not be brokenspire (the materials are shared).
  sway_off  the packs' wind functions given back their own time (the nodes taken out); list 28's sway keeps its R (rd.SwayPhase30 0 for that).
  seat   (PR 6) brokenspire's saved town built again with rd.Supports30 1 (the wall towers' cone roofs on their posts' measured top: play
         on a fixed seed takes the saved section, whose pieces are not laid again) and the level saved; the open map must be brokenspire.

Args: <part>[,<part>...]"""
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
for part in (sys.argv[1] if len(sys.argv) > 1 else "").split(","):
    part = part.strip()
    if not part: continue
    if part not in PARTS: raise SystemExit(f"981: no part {part!r} ({', '.join(PARTS)})")
    PARTS[part]()
print("981 | " + " | ".join(REPORT))
gc.collect()

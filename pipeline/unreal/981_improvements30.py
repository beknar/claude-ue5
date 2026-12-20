"""The user's list of 2026-12-19 (docs/improvements30.txt, its plan docs/improvements30_plan.md): its stages, by part.

  sway   (PR 4) list 28's sway (977 wind's Custom node "Wind28") in every material under /Game/RandomDungeon/Wild given each instance's own
         phase, frequency and gust: the code of wind_sway30.py and an input R fed by PerInstanceRandom times MPC_RD_Wind's Phase30 (added to
         the collection, default 1; the game sets it from rd.SwayPhase30). A material without the node is left; one already given R keeps its
         feed. Each changed material recompiled and saved. The open map need not be brokenspire (the materials are shared).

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


PARTS = {"sway": part_sway}
for part in (sys.argv[1] if len(sys.argv) > 1 else "").split(","):
    part = part.strip()
    if not part: continue
    if part not in PARTS: raise SystemExit(f"981: no part {part!r} ({', '.join(PARTS)})")
    PARTS[part]()
print("981 | " + " | ".join(REPORT))
gc.collect()

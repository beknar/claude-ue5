"""952: the project's Niagara systems compiled and saved by UE 5.9 (the conversion of 2026-11-29, docs/ue59_report.md).

Systems saved by 5.8 hold compiled scripts of the old version, so every 5.9 editor session compiled them all again when
play first asked for them (the generator's RequestCompile at play's start: 80 to 90 s queued, and the tests' first steps
ran before it was done). Compiled once and saved, they load ready. Run it after importing a pack with Niagara systems.

Args: [first] [count]: a slice of the systems under /Game in path order (default all), done in batches of 40, each asked
to compile (URDEditorPlay.CompileNiagaraSystems, waiting for it) and saved. A compile's own failure is not reported here
(the editor's log has it); a save that fails is named. Prints one line per batch and a total.
"""
import gc
import sys
import unreal

first = int(sys.argv[1]) if len(sys.argv) > 1 else 0
count = int(sys.argv[2]) if len(sys.argv) > 2 else 1000000
BATCH = 40

ar = unreal.AssetRegistryHelpers.get_asset_registry()
flt = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/Niagara", "NiagaraSystem")],
                      package_paths=["/Game"], recursive_paths=True)
paths = sorted(str(a.package_name) for a in ar.get_assets(flt))[first:first + count]
saved = failed = 0
for b in range(0, len(paths), BATCH):
    part = paths[b:b + BATCH]
    systems = [s for s in (unreal.EditorAssetLibrary.load_asset(p) for p in part) if isinstance(s, unreal.NiagaraSystem)]
    asked = unreal.RDEditorPlay.compile_niagara_systems(systems, False)
    for s in systems:
        if unreal.EditorAssetLibrary.save_loaded_asset(s, only_if_is_dirty=False):
            saved += 1
        else:
            failed += 1
            print("NS59 save failed", s.get_path_name())
    print("NS59 batch %d-%d: %d systems, %d asked to compile, saved %d so far" % (first + b, first + b + len(part) - 1, len(systems), asked, saved))
    del systems
    gc.collect()
print("NS59 done: %d of %d saved, %d failed" % (saved, len(paths), failed))
del paths, ar, flt
gc.collect()

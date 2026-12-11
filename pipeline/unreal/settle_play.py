"""Is play settled enough to arm a test? (the move to UE 5.9, 2026-11-29: a session's first play compiles its Niagara systems and
builds its first set for minutes, and a step begun in that time read a town still building.) Prints one line:
"SETTLED <True|False> pending <Niagara systems still compiling> building <sets of the generator still building> compiling <asset compiles left>".
(2026-12-10: UE 5.9's editor ticks no play world while any asset compiles: FAssetCompilingManager holds Slate's responsive mode, and
UEditorEngine::Tick ticks play worlds only while Slate allows expensive tasks. A session's first play stood still 60 to 115 s after this
said True, with the loading cover up; the asset compiles are waited for too, -1 before the C++ that reads them is built.)
The test drivers (868, 884, 888) call it every 5 s after play is up and arm the test once it says True (or after 6 minutes)."""
import unreal

w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
pending = unreal.RDEditorPlay.niagara_compiles_pending()
compiling = unreal.RDEditorPlay.asset_compiles_left() if hasattr(unreal.RDEditorPlay, "asset_compiles_left") else -1
building = 0
if w:
    for s in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDSection):
        try:
            if s.is_building(): building += 1
        except Exception:
            pass
print("SETTLED", bool(w) and pending == 0 and building == 0 and compiling <= 0, "pending", pending, "building", building, "compiling", compiling)
del w

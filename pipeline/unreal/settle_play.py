"""Is play settled enough to arm a test? (the move to UE 5.9, 2026-11-29: a session's first play compiles its Niagara systems and
builds its first set for minutes, and a step begun in that time read a town still building.) Prints one line:
"SETTLED <True|False> pending <Niagara systems still compiling> building <sets of the generator still building>".
The test drivers (868, 884, 888) call it every 5 s after play is up and arm the test once it says True (or after 6 minutes)."""
import unreal

w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
pending = unreal.RDEditorPlay.niagara_compiles_pending()
building = 0
if w:
    for s in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDSection):
        try:
            if s.is_building(): building += 1
        except Exception:
            pass
print("SETTLED", bool(w) and pending == 0 and building == 0, "pending", pending, "building", building)
del w

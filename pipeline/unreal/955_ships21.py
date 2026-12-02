"""955 ships: the user's list of 2026-12-01 (docs/improvements21.txt, "in graymourne, add large ships such as the knarr, cog, hulk,
caravel and carrack that the player can board"; the plan docs/improvements21_plan.md, PR 9). On brokenspire (Graymourne is one of its
wild towns):
  - each ship of pipeline/blender_numpy/ships21.py (its FBX in SourceArt/list21/ships21/, its measures in SourceArt/list21/ships21.json)
    imported under /Game/RandomDungeon/Ships21: <Kind>_Hull (what she stands on or is stopped by: its own triangles as its collision,
    complex as simple) and <Kind>_Rig (masts, yards, furled sails, rigging: no collision), and the gangplank (collision as its hull);
  - the six material slots Blender wrote (Hull_Wood, Deck_Wood, Dark_Wood, Sail_Cloth, Rope, Iron) given the packs' materials (SLOTS);
  - the pieces Ship21.<Kind>.Hull / .Rig and Ship21.Gangplank (raw: the ship's origin on its waterline amidships, the bow +X);
  - the generator's Ships21: "<kind>|<length>|<beam>|<raise>|<landing x>|<y>|<z>": the raise lifts the hold's floor 10 cm over the
    waterline (moored empty, riding light: the harbour's water is one sheet at the waterline and would show inside a hold under it);
    the landing is the gangway gap on the deck (RD/RDPort21.cpp lays the ship, its gangplank and keeps the ramps off it).
  Make the ships first:  blender -b -P pipeline/blender_numpy/ships21.py -- claude_ue5/SourceArt/list21/ships21 --norender
  then copy ships21.json up a folder (SourceArt/list21/ships21.json). Then 869 (the materials' instanced-mesh usage).
Args: ships [check]   (check: import and report, nothing set on the level)"""
import os, sys, json, gc
import unreal

SA = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list21"))
SRC = os.path.join(SA, "ships21")
J = json.load(open(os.path.join(SA, "ships21.json"), encoding="utf-8"))
DEST = "/Game/RandomDungeon/Ships21"
MAP = "/Game/RandomDungeon/Maps/brokenspire"
CHECK = "check" in sys.argv[1:]
SLOTS = {"Hull_Wood": "/Game/Medieval_Lake_Village/Materials/MI_Planks1", "Deck_Wood": "/Game/Medieval_Lake_Village/Materials/MI_Planks2",
         "Dark_Wood": "/Game/Medieval_Lake_Village/Materials/MI_TrimWood02", "Sail_Cloth": "/Game/Medieval_Lake_Village/Materials/MI_ClothSet01",
         "Rope": "/Game/Medieval_Lake_Village/Materials/MI_Rope01", "Iron": "/Game/Docks/VOL2_Powell/Materials/Instances/MI_Metal_Buoy_NN_01a"}
eal = unreal.EditorAssetLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
REPORT = []


def import_mesh(fbx, name, complex_collision):
    o = unreal.FbxImportUI(); o.import_mesh = True; o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False
    o.static_mesh_import_data.combine_meshes = True; o.static_mesh_import_data.auto_generate_collision = False
    o.static_mesh_import_data.generate_lightmap_u_vs = False
    tk = unreal.AssetImportTask(); tk.filename = os.path.join(SRC, fbx); tk.destination_path = DEST; tk.destination_name = name
    tk.replace_existing = True; tk.automated = True; tk.save = False; tk.options = o
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([tk])
    m = unreal.load_asset(f"{DEST}/{name}")
    assert m, ("not imported", fbx)
    # (its own triangles as its collision: the decks, rails, stairs and the hold walked as drawn; the rig none)
    bs = m.get_editor_property("body_setup")
    if bs:
        bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE if complex_collision else unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
        if not complex_collision: unreal.EditorStaticMeshLibrary.remove_collisions(m)
    mats = list(m.get_editor_property("static_materials")); missing = []
    for i, sm in enumerate(mats):
        slot = str(sm.get_editor_property("material_slot_name"))
        key = next((k for k in SLOTS if slot.startswith(k)), None)
        if not key: missing.append(slot); continue
        mi = unreal.load_asset(SLOTS[key]); assert mi, ("no material", SLOTS[key])
        m.set_material(i, mi)
    assert not missing, (name, "slots with no material", missing)
    eal.save_loaded_asset(m, only_if_is_dirty=False)
    return m


def piece(m, collision):
    p = unreal.RDPiece(); p.mesh = m; p.adjust = unreal.Transform()
    b = m.get_bounding_box()
    p.size = unreal.Vector(b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z)
    p.collision = collision
    return p


def ships():
    pcs = {}; lines = []
    for kind, S in J["ships"].items():
        hull = import_mesh(f"{kind}_Hull.fbx", f"SM_Ship21_{kind}_Hull", True)
        rig = import_mesh(f"{kind}_Rig.fbx", f"SM_Ship21_{kind}_Rig", False)
        pcs[f"Ship21.{kind}.Hull"] = piece(hull, True); pcs[f"Ship21.{kind}.Rig"] = piece(rig, False)
        hold = S.get("hold_floor_cm")
        raise_ = max(0.0, -float(hold) + 10.0) if hold is not None else 0.0
        side = S["gangway_landings_cm"]["starboard"]
        lines.append(f"{kind}|{S['length_cm']:.0f}|{S['beam_cm']:.0f}|{raise_:.0f}|{side[0]:.0f}|{abs(side[1]):.0f}|{side[2]:.0f}")
        b = hull.get_bounding_box()
        REPORT.append(f"{kind}: hull {b.max.x - b.min.x:.0f} x {b.max.y - b.min.y:.0f} x {b.max.z - b.min.z:.0f} cm (json {S['length_cm']:.0f} x {S['beam_cm']:.0f}), "
                      f"raised {raise_:.0f} cm (hold floor {hold}), its deck at the gangway {side[2] + raise_:.0f} cm over the waterline")
    gp = import_mesh("Gangplank.fbx", "SM_Ship21_Gangplank", True)
    pcs["Ship21.Gangplank"] = piece(gp, True)
    if CHECK: REPORT.append("check: nothing set on the level"); return
    if not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    allp = g.get_editor_property("pieces")
    for k in [k for k in allp.keys() if str(k).startswith("Ship21.")]: allp.pop(k)
    for k, v in pcs.items(): allp[unreal.Name(k)] = v
    g.set_editor_property("pieces", allp)
    g.set_editor_property("ships21", lines)
    g.modify(); les.save_current_level()
    REPORT.append(f"brokenspire: {len(pcs)} pieces, Ships21 {lines}")
    g = None


ships()
for l in REPORT: print("955", l)
del J, SLOTS, eal, les, eas, REPORT          # (the module's globals let go before the collector: CLAUDE.md's end of big scripts)
gc.collect()

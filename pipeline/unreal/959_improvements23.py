"""959: the user's list of 2026-12-03, the second (docs/improvements23.txt; the plan docs/improvements23_plan.md), by part.

    959_improvements23.py guards   PR 4 on brokenspire: the guards at every dungeon's way in (C++ RD/RDList23d.cpp). SourceArt/list23/guards23.json's
        cities written as the generator's TownGuards23 ("<town>|<least>|<most>|<tier>|<kind>,<kind>,...|<title>"), every kind asserted to be
        one of its monsters with a mesh (each dungeon's kinds come to every map by 910: run this after 910, and again after any stage that
        writes brokenspire's monsters anew), every town asserted to be a town with a dungeon of its own (TownDungeons, or Vel Morrath's
        CatacombsLevel); the cave mouths' number (CaveGuards23Count) and SourceArt/caves/cave15.json's "exclude" as brokenspire's CaveExclude15
        (the mouth's guards are the kinds the cave below it holds). Prints each city's kinds with their tiers and wild bands.
    959_improvements23.py pieces   PR 6 on brokenspire: the pieces of Heaven's floor plans (C++ RD/RDList23f.cpp). The tower level's office,
        meeting, bath, break room and server pieces (Tower.Desk, Tower.Reception, Tower.Toilet, Tower.ServerRack, ...: Office_Environment's,
        BefourStudios', Hospital_VOL1's and Data_Center's, their fronts turned to +X by 948) copied as text from heaven_tower's generator as
        "Heaven.<name>23"; the partition between two rooms "Heaven.Wall23": the engine's cube (100 cm about its middle) raised to stand on z 0, in
        Heaven's plaster (MI_HV_Plaster22, else MI_HV_White), colliding; the code stretches it along each wall. Then 869 (the pieces' meshes in
        the town: their materials' usage).
    959_improvements23.py homes    PR 8 on brokenspire: the homes' and hotel's pieces (C++ RD/RDList23g.cpp): the Motel prop pack's bathtub,
        washer and dryer as Heaven.Bathtub23, Heaven.Washer23, Heaven.Dryer23 (turned front to +X, centred, on z 0, colliding); prints the sizes
        of the other pieces the plans use. After 959 pieces; then 869.
    959_improvements23.py pieces9  PR 9 on brokenspire: the services' pieces from the packs as "Heaven.Svc23.<name>" (C++ RD/RDList23h.cpp: the
        clinic's exam and lab, the bank's ATM, the gear shop's car lift and car, the market's coolers, counter and produce, the barracks'
        showers and dryers...), each turned front to +X about its box's middle on z 0; a mesh with no simple collision given a box. Then 869.
Run on the editor with any level open (it opens brokenspire and saves it)."""
import os, sys, json, gc
import math
import unreal

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else []
REPORT = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
MAP = "/Game/RandomDungeon/Maps/brokenspire"
SA = os.path.join(unreal.Paths.project_dir(), "SourceArt")
GUARDS = os.path.join(SA, "list23", "guards23.json")
CAVES = os.path.join(SA, "caves", "cave15.json")


def open_map():
    """brokenspire opened; the scratch level's changes dropped, never saved (958's rule)"""
    w = ues.get_editor_world()
    if w.get_path_name().startswith(MAP + "."): return
    if "/RandomLevel/Test/rl_scratch" in w.get_path_name():
        try:
            les.load_level(MAP, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
            return
        except Exception:
            unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    les.load_level(MAP)


def guards():
    J = json.load(open(GUARDS, encoding="utf-8"))
    C = json.load(open(CAVES, encoding="utf-8"))
    open_map()
    world = ues.get_editor_world()
    g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    mons = {str(d.get_editor_property("name")): d for d in g.get_editor_property("monsters")}
    dungeons = {str(k): str(v) for k, v in dict(g.get_editor_property("town_dungeons")).items()}
    cata = str(g.get_editor_property("catacombs_level"))
    chain = [str(s).split("|") for s in g.get_editor_property("dungeon_chain")]
    lines = []
    for c in J["cities"]:
        town = c["town"]
        # (a town with a dungeon of its own: TownDungeons names it, or it is Vel Morrath, whose catacombs are CatacombsLevel)
        has = town in dungeons or (town == "Vel Morrath" and cata)
        assert has, f"959 guards: {town} has no dungeon on brokenspire (TownDungeons {sorted(dungeons)}, CatacombsLevel '{cata}')"
        assert 1 <= c["least"] <= c["most"] <= 12, f"959 guards: {town}'s count {c['least']}-{c['most']}"
        assert c["kinds"], f"959 guards: {town} has no kinds"
        for k in c["kinds"]:
            assert "|" not in k and "," not in k, k
            d = mons.get(k)
            assert d is not None, f"959 guards: {town}'s {k} is not one of brokenspire's monsters (run 910 first)"
            assert d.get_editor_property("mesh"), f"959 guards: {town}'s {k} has no mesh on brokenspire"
        assert "|" not in c.get("title", ""), c["title"]
        tier = int(c["tier"])
        ch = next((p for p in chain if len(p) > 2 and p[2] == town), None)
        if ch is not None and len(ch) >= 8 and int(ch[6]) > 0: tier_chain = int(ch[6]) + 1
        else: tier_chain = None
        if tier_chain is not None and tier_chain != tier:
            REPORT.append(f"guards: {town}'s tier {tier} in the json, the chain's first {tier_chain}: the game takes the chain's")
        lines.append(f"{town}|{c['least']}|{c['most']}|{tier}|{','.join(c['kinds'])}|{c.get('title', '')}")
        REPORT.append(f"guards: {town} {c['least']}-{c['most']} at tier {tier_chain or tier}: " + ", ".join(
            f"{k} (t{mons[k].get_editor_property('tier')}, wild {mons[k].get_editor_property('wild_tier_min')}-{mons[k].get_editor_property('wild_tier_max')}, "
            f"health x{mons[k].get_editor_property('health_factor'):.2f})" for k in c["kinds"]))
    g.set_editor_property("town_guards23", lines)
    cm = J.get("cave_mouth", [2, 3])
    g.set_editor_property("cave_guards23_count", unreal.IntPoint(int(cm[0]), int(cm[1])))
    g.set_editor_property("cave_exclude15", list(C.get("exclude", [])))
    # (read back)
    got = [str(s) for s in g.get_editor_property("town_guards23")]
    assert got == lines, f"959 guards: TownGuards23 read back {got}"
    g.modify(); les.save_current_level()
    REPORT.append(f"guards: {len(lines)} cities' lines on brokenspire; the cave mouths {cm[0]}-{cm[1]}, CaveExclude15 {list(C.get('exclude', []))}")
    del g


# ================================================================================================ PR 6: the floor plans' pieces
TOWER = "/Game/RandomDungeon/Maps/heaven_tower"
PLAN23 = ["Desk", "OfficeChair", "Monitor", "Keyboard", "PcTower", "Shelving", "StorageShelving", "Drawers", "Whiteboard", "CorkBoard", "Painting",
          "Planter", "Printer", "WaterDispenser", "BoardTable", "LunchTable", "Chair", "Partition", "Reception", "SofaBig", "SofaSmall", "SofaTable",
          "Toilet", "Sink", "TowelDispenser", "Bin", "Kitchen", "KitchenSink", "Fridge", "ServerRack", "Chiller", "CleaningCart", "Archive"]


def pieces():
    # (the tower level's table read as text, then brokenspire opened (958's rule: copy as text, a generator's pieces map holds its own structs))
    les.load_level(TOWER)
    world = ues.get_editor_world()
    tg = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    tp = tg.get_editor_property("tower_pieces24")
    texts = {}
    for n in PLAN23:
        p = tp.get(unreal.Name("Tower." + n))
        assert p and p.mesh, f"959 pieces: no Tower.{n} on heaven_tower (948 first)"
        texts["Heaven." + n + "23"] = (p.export_text(), "Tower." + n)
    del tg, tp
    gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    open_map()
    world = ues.get_editor_world()
    g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    pcs = g.get_editor_property("pieces")
    for k, (t, src) in texts.items():
        p = unreal.RDPiece(); p.import_text(t)
        assert p.mesh, f"959 pieces: {k} read back with no mesh"
        pcs[unreal.Name(k)] = p
        REPORT.append(f"pieces: {k} <- {src} ({p.mesh.get_name()}, size {round(p.size.x)} x {round(p.size.y)} x {round(p.size.z)}, collision {p.collision})")
    # (the partition: the engine's cube stood on z 0, in plaster)
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    assert cube, "959 pieces: no /Engine/BasicShapes/Cube"
    mat = None
    for path in ("/Game/RandomDungeon/Heaven/MI_HV_Plaster22", "/Game/RandomDungeon/Heaven/MI_HV_White"):
        if unreal.EditorAssetLibrary.does_asset_exist(path): mat = unreal.load_asset(path); break
    assert mat, "959 pieces: neither MI_HV_Plaster22 nor MI_HV_White (908 / 957 surfaces first)"
    w = unreal.RDPiece(); w.mesh = cube; w.material = mat
    w.adjust = unreal.Transform(location=unreal.Vector(0, 0, 50), rotation=unreal.Rotator(0, 0, 0), scale=unreal.Vector(1, 1, 1))
    w.size = unreal.Vector(100, 100, 100); w.collision = True
    pcs[unreal.Name("Heaven.Wall23")] = w
    g.set_editor_property("pieces", pcs)
    # (read back)
    got = g.get_editor_property("pieces")
    for k in list(texts) + ["Heaven.Wall23"]:
        q = got.get(unreal.Name(k))
        assert q and q.mesh, f"959 pieces: {k} not on brokenspire after writing"
    q = got.get(unreal.Name("Heaven.Wall23"))
    assert abs(q.adjust.translation.z - 50) < 0.01 and q.material == mat, "959 pieces: Heaven.Wall23 read back other than written"
    REPORT.append(f"pieces: Heaven.Wall23 = {cube.get_name()} raised 50 cm, in {mat.get_name()}, colliding; {len(texts)} office pieces copied")
    g.modify(); les.save_current_level()
    del g, pcs, got


# ================================================================================================ PR 8: the homes' and hotel's pieces
# (the Motel prop pack's bath and laundry: BefourStudios' fronts are +y (Tower.Toilet, tower24.json, pictured); the tub laid with its long side
# along the piece's Y (its back to the wall it stands against), the machines' fronts +y as the pack's others: look at the bath's and the
# laundry's pictures of 884 homes23)
MOTEL = "/Game/BefourStudios/MotellPropPack/Meshes/"
HOMES23 = {"Heaven.Bathtub23": (MOTEL + "SM_Bathtub_Base", "long"), "Heaven.Washer23": (MOTEL + "SM_LaundryMachine01", "+y"),
           "Heaven.Dryer23": (MOTEL + "SM_LaundryMachine02", "+y")}
YAW = {"+x": 0.0, "-x": 180.0, "+y": -90.0, "-y": 90.0}


def homes():
    open_map()
    world = ues.get_editor_world()
    g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    pcs = g.get_editor_property("pieces")
    V = unreal.Vector
    for k, (path, front) in HOMES23.items():
        mesh = unreal.load_asset(path)
        assert mesh, f"959 homes: no {path}"
        b = mesh.get_bounding_box()
        if front == "long": front = "+y" if (b.max.x - b.min.x) > (b.max.y - b.min.y) else "+x"
        # (948's piece(): turned so its front is +X, centred on its footprint, its bottom on z 0)
        rot = unreal.Rotator(roll=0.0, pitch=0.0, yaw=YAW[front])
        t0 = unreal.Transform(V(0, 0, 0), rot, V(1, 1, 1))
        pts = [unreal.MathLibrary.transform_location(t0, V(x, y, z)) for x in (b.min.x, b.max.x) for y in (b.min.y, b.max.y) for z in (b.min.z, b.max.z)]
        mn = V(min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)); mx = V(max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts))
        p = unreal.RDPiece(); p.mesh = mesh
        p.adjust = unreal.Transform(V(-(mn.x + mx.x) / 2, -(mn.y + mx.y) / 2, -mn.z), rot, V(1, 1, 1))
        p.size = V(mx.x - mn.x, mx.y - mn.y, mx.z - mn.z); p.collision = True
        pcs[unreal.Name(k)] = p
        REPORT.append(f"homes: {k} <- {mesh.get_name()} front {front}, size {round(p.size.x)} x {round(p.size.y)} x {round(p.size.z)}")
    g.set_editor_property("pieces", pcs)
    got = g.get_editor_property("pieces")
    for k in HOMES23:
        q = got.get(unreal.Name(k))
        assert q and q.mesh, f"959 homes: {k} not on brokenspire after writing"
    # (the pieces the plans use, already there: 908's bed, 959 pieces' office kit, the cars)
    for k in ("Heaven.Bed", "Heaven.TableLong", "Heaven.Reception23", "Heaven.Toilet23", "Heaven.Sink23", "Heaven.Kitchen23", "Heaven.KitchenSink23",
              "Heaven.Fridge23", "Heaven.SofaBig23", "Heaven.SofaSmall23", "Heaven.SofaTable23", "Heaven.StorageShelving23", "Heaven.Shelving23",
              "Heaven.Drawers23", "Heaven.LunchTable23", "Heaven.Chair23", "Heaven.Planter23", "Heaven.CleaningCart23", "Heaven.Car_1"):
        q = got.get(unreal.Name(k))
        REPORT.append(f"homes: {k} " + (f"size {round(q.size.x)} x {round(q.size.y)} x {round(q.size.z)}" if q and q.mesh else "MISSING (959 pieces / 908 first)"))
    g.modify(); les.save_current_level()
    del g, pcs, got


# ================================================================================================ PR 9: the services' pieces
# (each pack mesh as "Heaven.Svc23.<name>": (its path, the turn that brings its front to +X, the long axis wanted along Y (counters, benches,
# lab tables) or none, collision). The fronts are the packs' as read from their names and bounds, not yet pictured: 959 pieces9 prints each
# piece's size so a wrong turn shows as a long X where Y was wanted)
SVC23 = {
    # (its long side along a wall: across a one-tile exam room it found no place clear of the doorway (round d23: none laid))
    "ExamTable": ("/Game/Modern_Veterinary/Meshes/Assets/SM_VC_OperatingTable_01", 0, "y", True),
    "LabTable": ("/Game/Modern_Veterinary/Meshes/Assets/SM_VC_LabTable_01", 0, "y", True),
    "Microscope": ("/Game/Modern_Veterinary/Meshes/SM_Microscope", 0, None, False),
    "MedCabinet": ("/Game/Abandoned_Hospital/Meshs/Props/SM_MedicalCabinet_01a", 0, "y", True),
    "WaitBench": ("/Game/Modern_Veterinary/Meshes/Assets/SM_VC_Bench_01", 0, "y", True),
    "ATM": ("/Game/City_Assets_Kit/Assets/MM00319_Standing_ATM/SM_MM00319_Standing_ATM_fbx", 0, None, True),
    "Vending": ("/Game/City_Assets_Kit/Assets/MM00200-Drinks_Vending_Machine/SM_MM00200-Drinks_Vending_Machine_fbx", 0, "y", True),
    "CarLift": ("/Game/CarMechanicShop/Meshes/Assets/SM_Carlifter_higharm", 0, "x", True),
    "WorkCar": ("/Game/CarMechanicShop/Meshes/Assets/SM_WorkCar_01", 0, "x", False),
    "ToolChest": ("/Game/CarMechanicShop/Meshes/Assets/SM_Toolbox_01", 0, "y", True),
    "TireMachine": ("/Game/CarMechanicShop/Meshes/Assets/SM_TireMachine", 0, None, True),
    "Compressor": ("/Game/BicycleRepairShop/Content/BicycleRepairShop/Meshes/Props/SM_Compressor", 0, None, True),
    "Shower": ("/Game/BicycleRepairShop/Content/BicycleRepairShop/Meshes/Props/SM_Shower", 0, None, False),
    "Cooler": ("/Game/Movie_Theatre/Meshes/SM_Drink_Fridge_Full", 0, "y", True),
    "Freezer": ("/Game/Movie_Theatre/Meshes/SM_Drink_Fridge", 0, "y", True),
    "Counter": ("/Game/Movie_Theatre/Meshes/SM_Counter_Straight", 0, "y", True),
    "CashMonitor": ("/Game/Movie_Theatre/Meshes/SM_Cash_Monitor", 0, None, False),
    "Produce": ("/Game/Gas_Station/Meshes/SHelf/SM_shelf_01", 0, "y", True),
    "Dryer": ("/Game/Modern_Veterinary/Meshes/SM_Dryier", 0, None, True),
    # (the barracks' single bed: the town's Heaven.Bed is a double, and two did not fit a 3 m room side by side (the integrated build's test))
    "Bed": ("/Game/Seating_Bedding_Kit/Assets/MM00459-Small_Bed/SM_MM00459-Small_Bed_fbx", 0, "x", True),
}


def pieces9():
    """PR 9 on brokenspire: the services' pieces from the packs (Hospital_VOL1's and Modern_Veterinary's exam and lab, City_Assets_Kit's ATM
    and vending machine, CarMechanicShop's lift, car, tool chest and tyre machine, BicycleRepairShop's compressor and shower, Movie_Theatre's
    coolers and counter, Gas_Station's produce shelf, Modern_Veterinary's dryer) as "Heaven.Svc23.<name>": each turned so that its front is +X
    (and its long side along Y where a counter's is), its box's middle on the origin, its floor on z 0; the size its turned box. A mesh with no
    simple collision is given a box (the pack's own asset: never committed). Then 869"""
    open_map()
    world = ues.get_editor_world()
    g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    pcs = g.get_editor_property("pieces")
    sms = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    for n, (path, front, long_axis, coll) in SVC23.items():
        mesh = unreal.load_asset(path)
        assert mesh, f"959 pieces9: no {path}"
        b = mesh.get_bounding_box()
        sx, sy, sz = b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z
        yaw = front
        # (the long side where it is wanted: a quarter turn more when the mesh's lies the other way)
        if long_axis == "y" and sx > sy * 1.15: yaw += 90
        if long_axis == "x" and sy > sx * 1.15: yaw += 90
        q = yaw % 180 != 0
        cx, cy = (b.min.x + b.max.x) * 0.5, (b.min.y + b.max.y) * 0.5
        # (by name: Rotator's places are roll, pitch, yaw; Rotator(0, yaw, 0) pitched every turned piece onto its side (round d23: the medical
        # cabinets stood in the exam rooms' doorways))
        rot = unreal.Rotator(roll=0.0, pitch=0.0, yaw=float(yaw))
        # (the middle turned, then taken back so that the turned box stands about the origin on z 0)
        ca, sa = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        mid = unreal.Vector(cx * ca - cy * sa, cx * sa + cy * ca, 0)          # (Rotator has no rotate_vector in Python)
        p = unreal.RDPiece(); p.mesh = mesh
        p.adjust = unreal.Transform(location=unreal.Vector(-mid.x, -mid.y, -b.min.z), rotation=rot, scale=unreal.Vector(1, 1, 1))
        p.size = unreal.Vector(sy if q else sx, sx if q else sy, sz)
        p.collision = coll
        if coll:
            try:
                if sms.get_simple_collision_count(mesh) == 0:
                    sms.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.BOX)
                    unreal.EditorAssetLibrary.save_loaded_asset(mesh)
                    REPORT.append(f"pieces9: {n}: {mesh.get_name()} had no simple collision: a box added")
            except Exception as e:
                REPORT.append(f"pieces9: {n}: collision not read ({e})")
        pcs[unreal.Name(f"Heaven.Svc23.{n}")] = p
        REPORT.append(f"pieces9: Heaven.Svc23.{n} <- {mesh.get_name()} turned {yaw}, size {round(p.size.x)} x {round(p.size.y)} x {round(p.size.z)}, collision {coll}")
    g.set_editor_property("pieces", pcs)
    got = g.get_editor_property("pieces")
    for n in SVC23:
        q_ = got.get(unreal.Name(f"Heaven.Svc23.{n}"))
        assert q_ and q_.mesh, f"959 pieces9: Heaven.Svc23.{n} not on brokenspire after writing"
    # (the pieces the services take from the other stages: there before the town is built)
    for n in ("Heaven.Fountain", "Heaven.Town.StashChest", "Heaven.Forge", "Heaven.Anvil", "Heaven.QuenchTub", "Heaven.Reception22", "Heaven.Reception23",
              "Heaven.Checkout21", "Heaven.Bed", "Heaven.Wardrobe", "Heaven.Toilet23", "Heaven.Sink23", "Heaven.LunchTable23"):
        if not (got.get(unreal.Name(n)) and got.get(unreal.Name(n)).mesh): REPORT.append(f"pieces9: WARNING no {n} on brokenspire (946 / 957 / 959 pieces first)")
    g.modify(); les.save_current_level()
    del g, pcs, got


if "pieces" in ARGS: pieces()
if "homes" in ARGS: homes()
if "pieces9" in ARGS: pieces9()
if "guards" in ARGS: guards()
for r in REPORT: print("959", r)
unreal.log("959 done: " + " | ".join(REPORT)[:3000])
gc.collect()

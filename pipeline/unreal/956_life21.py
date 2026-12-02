"""956: the user's list of 2026-12-01 (docs/improvements21.txt; its plan docs/improvements21_plan.md, PR 6: the towns' life) on brokenspire
(every wild town is one of its sections).

Parts (argv[1], comma-separated):
  bedrolls   Town.Bedroll21 (BoneTemple's bed of furs on the ground) and Heaven.Town.Bedroll21 (Volstok's sleeping bag): where a sleeper
             with no bed lies (RD/RDList10d.cpp AssignTownBeds: 884 sleep21 found 27 to 53 a city standing asleep, nearly all with no bed).
             Each laid by its Adjust with its footprint's middle on the piece's origin and its underside on the floor.
  drunk      the drunks' Sleep clip: the Drunk Man pack's own lying-down idle (Anim_Drunk_Man_Down_Idle) for every townsfolk def on that
             pack's skeleton with no Sleep clip (the town's "Pell": 914 sleep gave the clip only to the NPC packs' skeletons).
  orbs       Mage.Orb21: a sphere in an emissive violet of our own (M_RD_MageOrb21, unlit), Kethrys Spire's black tower's glowing orbs
             in place of CharacterBodyFX's NS_LightOrbs (884 kethrys21: the square at night 23 frames a second with them, 30 without).
  mill       Town.MillStair21: Hearthvale's wide wooden stair (SM_Stairs_Wooden_A_150_Wide: 210 cm long, 312 wide, 155 high, climbing
             toward its -X from its foot at its origin), as it is (RD/RDTownPlan.cpp lays it at the mill house's doorway, 143 cm up: 884
             mill21b measured the house on posts with no way in).
Run on the editor with any level open; it opens brokenspire and saves it. Then 869 (the new pieces' materials' instanced-mesh usage)."""
import sys, gc
import unreal

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else ["bedrolls", "drunk", "orbs", "mill"]
MAP = "/Game/RandomDungeon/Maps/brokenspire"
V = unreal.Vector
eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
REPORT = []
OUT = "/Game/RandomDungeon/Life21"


def gen():
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not w.get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def grounded(path, scale=1.0, collision=False, long_x=False):
    """a piece of a mesh with its footprint's middle on the origin and its underside on z 0; long_x: its long side turned onto X (a
    bedroll lies along the sleeper, whose body lies along the bed's X)"""
    m = unreal.load_asset(path)
    assert m, ("no mesh", path)
    b = m.get_bounding_box()
    c = V((b.min.x + b.max.x) * 0.5, (b.min.y + b.max.y) * 0.5, b.min.z)
    sx, sy = b.max.x - b.min.x, b.max.y - b.min.y
    turn = long_x and sy > sx
    p = unreal.RDPiece(); p.mesh = m
    # (turned a quarter about Z: (x, y) -> (-y, x); the middle's offset turned with it)
    t = V(c.y * scale, -c.x * scale, -c.z * scale) if turn else V(-c.x * scale, -c.y * scale, -c.z * scale)
    p.adjust = unreal.Transform(t, unreal.Rotator(roll=0, pitch=0, yaw=90 if turn else 0), V(scale, scale, scale))
    p.size = V((sy if turn else sx) * scale, (sx if turn else sy) * scale, (b.max.z - b.min.z) * scale)
    p.collision = collision
    return p


def set_pieces(g, add):
    pcs = g.get_editor_property("pieces")
    for k, v in add.items(): pcs[unreal.Name(k)] = v
    g.set_editor_property("pieces", pcs)


def bedrolls(g):
    furs = grounded("/Game/BoneTemple/Meshes/SM_SleepingPlace01", long_x=True)
    bag = grounded("/Game/Volstok_District/Meshes/LP/SM_Sleeping_Bag_01a", long_x=True)
    set_pieces(g, {"Town.Bedroll21": furs, "Heaven.Town.Bedroll21": bag})
    REPORT.append(f"bedrolls: Town.Bedroll21 {furs.size.x:.0f} x {furs.size.y:.0f} x {furs.size.z:.0f} cm, Heaven.Town.Bedroll21 {bag.size.x:.0f} x {bag.size.y:.0f} x {bag.size.z:.0f} cm")


def drunk(g):
    clip = unreal.load_asset("/Game/Drunk_Man_Animations/Animations/Anim_Drunk_Man_Down_Idle")
    assert clip, "no Anim_Drunk_Man_Down_Idle"
    defs = list(g.get_editor_property("townsfolk")); n = 0; names = []
    for d in defs:
        wc = d.get_editor_property("work_clips"); idle = d.get_editor_property("idle")
        # (the drunks: their own pack's idle (882 makes their NPC body's skeleton take that pack's clips as compatible: not the same skeleton))
        if unreal.Name("Sleep") in wc or not idle: continue
        # (and any other def with no Sleep clip on a skeleton with every bone the clip moves (the Dwarf pack's smith, Brom, on its copy of the
        # UE4 mannequin's: 884 sleep21 found him asleep standing): the drunk pack's lying clip, his skeleton made compatible with it, saved)
        if "Drunk_Man_Animations" not in idle.get_path_name():
            m = d.get_editor_property("mesh"); ms = m.get_editor_property("skeleton") if m else None; cs = clip.get_editor_property("skeleton")
            if not ms or ms == cs: continue
            have = set(str(b) for b in unreal.AnimPoseExtensions.get_bone_names(unreal.AnimPoseExtensions.get_reference_pose(ms)))
            miss = [str(t) for t in unreal.AnimationLibrary.get_animation_track_names(clip) if str(t) not in have]
            if miss: REPORT.append(f"drunk: {d.get_editor_property('name')} left as he was: his skeleton lacks {miss[:6]}"); continue
            if not any(x == cs for x in ms.get_editor_property("compatible_skeletons")):
                ms.add_compatible_skeleton(cs); eal.save_loaded_asset(ms, only_if_is_dirty=False)
        wc[unreal.Name("Sleep")] = clip; d.set_editor_property("work_clips", wc); n += 1; names.append(str(d.get_editor_property("name")))
    g.set_editor_property("townsfolk", defs)
    REPORT.append(f"drunk: Sleep = {clip.get_name()} for {n} defs on its skeleton ({', '.join(sorted(set(names)))})")


def orbs(g):
    path = f"{OUT}/M_RD_MageOrb21"
    if not eal.does_directory_exist(OUT): eal.make_directory(OUT)
    m = unreal.load_asset(path) if eal.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_RD_MageOrb21", OUT, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 0)
    c.set_editor_property("constant", unreal.LinearColor(0.55, 0.32, 1.0, 1.0))
    k = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 150); k.set_editor_property("r", 25.0)
    mu = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -200, 50)
    assert MEL.connect_material_expressions(c, "", mu, "A") and MEL.connect_material_expressions(k, "", mu, "B")
    assert MEL.connect_material_property(mu, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    p = grounded("/Engine/BasicShapes/Sphere", 0.35)
    # (the orb hangs where the effect was: its middle on the origin, not its underside)
    b = p.mesh.get_bounding_box()
    p.adjust = unreal.Transform(V(0, 0, 0), unreal.Rotator(0, 0, 0), V(0.35, 0.35, 0.35)); p.material = m
    set_pieces(g, {"Mage.Orb21": p})
    REPORT.append(f"orbs: Mage.Orb21 a sphere {p.size.x:.0f} cm in {m.get_name()}")


def mill(g):
    m = unreal.load_asset("/Game/Hearthvale/Meshes/Stairs/SM_Stairs_Wooden_A_150_Wide")
    assert m, "no Hearthvale stair"
    p = unreal.RDPiece(); p.mesh = m; p.adjust = unreal.Transform(); p.collision = True
    b = m.get_bounding_box(); p.size = V(b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z)
    set_pieces(g, {"Town.MillStair21": p})
    REPORT.append(f"mill: Town.MillStair21 {p.size.x:.0f} x {p.size.y:.0f} x {p.size.z:.0f} cm")


g = gen()
for part in ARGS: {"bedrolls": bedrolls, "drunk": drunk, "orbs": orbs, "mill": mill}[part](g)
g.modify(); les.save_current_level()
for l in REPORT: print("956", l)
del g
gc.collect()

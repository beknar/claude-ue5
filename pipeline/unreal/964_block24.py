"""The list of 2026-12-05 (docs/improvements24.txt, its plan docs/improvements24_plan.md), PR 3: the two-handed guard ("the player
should be able to block with two handed swords like they can with the shield with a stance"). C++ first (RD/RDList24c.cpp). Steps
(both by default, or name some):
  clips  the guard's clip Block2H (blender_numpy/warrior3_block2h.py through tripo_build.py, into SourceArt/list24/block2h/<CH>)
         imported onto each hero's skeleton, root locked: /Game/JRPG/Warrior3Anims/AS_Warrior3_Block2H and
         /Game/JRPG/DarkCasterAnims/AS_DarkCaster_Block2H; made again over an old one by pointing its users at the new import,
         deleting the old and renaming the new into its name (914 block's way: consolidate_assets crashed the editor). The
         Warrior's AnimBP (ABP_Unarmed_Warrior3, 914 block's layer): a bool Block2H and two Blend Poses by bool, one before the
         upper-body layer's pose (the stance's evaluator or the guard's) and one before the stance's whole-body blend's B (the
         same choice), so the guard's arms ride her walk as the shield's do and its legs show while she stands
  maps   on every map whose generator has bShieldBlock: BlockHeroes2H [Warrior, Warlock], BlockShare2H 0.45, BlockWear2H 1,
         BlockClip2H (Warrior: Warrior3's clip, Warlock: the DarkCaster's), BlockHeroes unchanged; the heroes' controls lines
         for the guard (RMB / LB held)
Args: [clips] [maps] [src=<dir holding Warrior3/ and DarkCaster/>] (default: the repository's SourceArt/list24/block2h)"""
import os, sys, unreal
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); eal = unreal.EditorAssetLibrary
MAPS = "/Game/RandomDungeon/Maps/"
# (every map that may have the block: the castle and its copies, the town, the menu's copy, level 5; checked by bShieldBlock)
CANDIDATES = ("mistward_castle", "brokenspire", "vel_morrath", "war_engine", "sewers", "kethrys_spire", "heaven_fortress", "caves", "bunkers",
              "heaven_tower", "martial_arts", "mistward_castle_select", "random_dungeonmagic_level5")
ARGS = sys.argv[1:]
SRC = next((a[4:] for a in ARGS if a.startswith("src=")), r"E:\code\claude-ue5\claude_ue5\SourceArt\list24\block2h")
STEPS = [a for a in ARGS if a in ("clips", "maps")] or ["clips", "maps"]
HEROES = {"Warrior": "Warrior3", "Warlock": "DarkCaster"}
SHARE, WEAR = 0.45, 1.0
ABP_PATH = "/Game/JRPG/Warrior3Locomotion/ABP_Unarmed_Warrior3"
KEY_LINE, PAD_LINE = "RMB (hold)|guard with a two-handed sword", "LB (hold)|guard with a two-handed sword"
REPORT = []


def dst_of(ch): return f"/Game/JRPG/{ch}Anims/AS_{ch}_Block2H"


def open_map(m):
    path = MAPS + m
    if not ues.get_editor_world().get_path_name().startswith(path + "."):
        les.load_level(path); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    w = ues.get_editor_world(); assert w.get_path_name().startswith(path + "."), w.get_path_name()
    return next((a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator)), None)


def each_block_map(fn, label):
    for m in CANDIDATES:
        if not eal.does_asset_exist(MAPS + m): REPORT.append(f"{label}: no map {m}"); continue
        g = open_map(m)
        if g is None: REPORT.append(f"{label} {m}: no generator"); continue
        if not g.get_editor_property("shield_block"): REPORT.append(f"{label} {m}: no shield block here"); continue
        what = fn(g)
        g.modify(); les.save_current_level()
        unreal.SystemLibrary.execute_console_command(None, "obj gc")
        REPORT.append(f"{label} {m}: {what}")


def map_props(clips):
    """the guard's rules and clips on one generator"""
    def one(g):
        # (Python's names: BlockHeroes2H -> block_heroes2h (read in the editor), unlike Peds22Night -> peds22_night)
        g.set_editor_property("block_heroes2h", [unreal.Name(h) for h in HEROES])
        g.set_editor_property("block_share2h", SHARE); g.set_editor_property("block_wear2h", WEAR)
        cn = "block_clip2h"
        bc = dict(g.get_editor_property(cn))
        for h, ch in HEROES.items():
            if clips.get(ch): bc[unreal.Name(h)] = clips[ch]
        g.set_editor_property(cn, bc)
        # (the controls panel: the guard's line after the block's for the Warrior, after her spells' for the Warlock)
        heroes = g.get_editor_property("heroes"); said = []
        for hd in heroes:
            if str(hd.name) not in HEROES: continue
            keys = [k for k in hd.controls_keys if "two-handed sword" not in k]; pad = [k for k in hd.controls_pad if "two-handed sword" not in k]
            ki = next((i + 1 for i, k in enumerate(keys) if k.startswith("RMB (hold)|")), min(len(keys), 5))
            pi = next((i + 1 for i, k in enumerate(pad) if k.startswith("LB (hold)|")), min(len(pad), 5))
            keys.insert(ki, KEY_LINE); pad.insert(pi, PAD_LINE)
            hd.controls_keys = keys; hd.controls_pad = pad; said.append(str(hd.name))
        g.set_editor_property("heroes", heroes)
        return f"BlockHeroes2H {list(HEROES)} (BlockHeroes {[str(x) for x in g.get_editor_property('block_heroes')]}), share {SHARE}, wear {WEAR}, clips {[f'{k}: {v.get_name() if v else None}' for k, v in bc.items()]}, controls lines {said}"
    return one


T = unreal.BlueprintToolset          # (5.9's toolset: editor_toolset's BlueprintTools is gone)


# (5.9's toolset: pins come back as BlueprintPinInfo structs whose fields' names the docstrings do not give; each is read by
# its likely names, and a miss names every field the struct has)
def describe(o):
    try: return o.to_dict()
    except Exception: return [a for a in dir(o) if not a.startswith("_")]


def field(o, names):
    for n in names:
        try: return o.get_editor_property(n)
        except Exception: pass
        v = getattr(o, n, None)
        if v is not None and not callable(v): return v
    raise KeyError(f"964: {type(o).__name__} has none of {names}: {describe(o)}")


def pins_of(n, out):
    i = T.get_node_infos([n])[0]
    return list(field(i, ("output_pins",) if out else ("input_pins",)))


def pname(p): return str(field(p, ("name", "pin_name", "display_name")))


def pid(p):
    """a pin's FBlueprintPinID (connect_pins and disconnect_pins take these)"""
    return field(p, ("pin_id", "id", "pin"))


def plinks(p):
    """the pins joined to this one, as pin ids"""
    out = []
    for q in field(p, ("connected_pins", "linked_to", "linked_pins", "connections", "links")):
        try: out.append(pid(q))          # (an info struct)
        except KeyError: out.append(q)   # (already an id)
    return out


def pin(n, nm, out):
    names = nm if isinstance(nm, (tuple, list)) else (nm,)
    ps = pins_of(n, out)
    for p_ in ps:
        if pname(p_) in names: return p_
    raise KeyError((n.get_name(), nm, [pname(p_) for p_ in ps]))


def node_types(graph, q):
    """palette type ids matching q (find_node_types: no context pins)"""
    return [str(y) for y in T.find_node_types(graph, q, None)]


def var_names(bp):
    out = []
    for v in T.list_variables(bp, unreal.BlueprintVariableScope.MEMBER):
        try: out.append(str(field(v, ("name", "variable_name", "var_name"))))
        except KeyError: out.append(str(v))
    return out


def repoint_abp(clip):
    """the Warrior's AnimBP's guard evaluators (sequence named Block2H) onto this clip, compiled and saved"""
    ab = unreal.load_asset(ABP_PATH); gr = {x.get_name(): x for x in T.list_graphs(ab)}["AnimGraph"]; n_ = 0
    for n in T.find_nodes(gr, ""):
        if n.get_class().get_name() != "AnimGraphNode_SequenceEvaluator": continue
        nd = n.get_editor_property("node"); sq = nd.get_editor_property("sequence")
        if sq is not None and "Block2H" in sq.get_name(): nd.set_editor_property("sequence", clip); n.set_editor_property("node", nd); n_ += 1
    unreal.BlueprintEditorLibrary.compile_blueprint(ab); eal.save_loaded_asset(ab, only_if_is_dirty=False)
    return n_


def import_clip(ch):
    f = os.path.join(SRC, ch, f"SK_JRPG_{ch}_Clips.fbx")
    assert os.path.isfile(f), f"964: no {f} (blender: tripo_build.py with warrior3_block2h.py first)"
    skel = unreal.load_asset(f"/Game/JRPG/Character/SK_JRPG_{ch}").get_editor_property("skeleton")
    o = unreal.FbxImportUI(); o.set_editor_property("import_mesh", False); o.set_editor_property("import_as_skeletal", True)
    o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION); o.set_editor_property("skeleton", skel)
    o.set_editor_property("import_animations", True); o.set_editor_property("import_materials", False); o.set_editor_property("import_textures", False)
    tmp = f"/Game/JRPG/{ch}Anims/_import_block2h"
    t = unreal.AssetImportTask(); t.filename = f; t.destination_path = tmp; t.automated = True; t.replace_existing = True; t.save = True; t.options = o
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    got = None
    for pth in t.imported_object_paths:
        a = unreal.load_asset(pth)
        if isinstance(a, unreal.AnimSequence) and pth.split(".")[-1].endswith("A_Block2H"):
            # (moved out of the import folder under a name no other asset has, so the folder can go)
            nm = f"/Game/JRPG/{ch}Anims/AS_{ch}_Block2H_new"
            if eal.does_asset_exist(nm): eal.delete_asset(nm)
            eal.rename_asset(pth.split(".")[0], nm); got = unreal.load_asset(nm)
    for pth in eal.list_assets(tmp, recursive=True): eal.delete_asset(pth.split(".")[0])
    eal.delete_directory(tmp)
    assert got, f"964: no A_Block2H in {f}"
    got.set_editor_property("enable_root_motion", False); got.set_editor_property("force_root_lock", True); eal.save_loaded_asset(got, False)
    return got


if "clips" in STEPS:
    # (the clips there already: not imported again unless asked ("reimport"): a second import found nothing (k24) and a failed one left the
    # maps on deleted clips)
    have = all(eal.does_asset_exist(dst_of(ch)) for ch in HEROES.values()) and "reimport" not in ARGS
    new = {} if have else {ch: import_clip(ch) for ch in HEROES.values()}
    # (a name collision: an old clip of that name is in use: its users moved onto the new one and saved before it is deleted)
    old = [ch for ch in new if eal.does_asset_exist(dst_of(ch))]
    if old:
        REPORT.append(f"clips: old {old} replaced; their users moved first")
        if "Warrior3" in old: repoint_abp(new["Warrior3"])
        each_block_map(map_props(new), "repoint")
        for ch in old: assert eal.delete_asset(dst_of(ch)), f"964: the old {dst_of(ch)} could not be deleted"
    clips = {ch: unreal.load_asset(dst_of(ch)) for ch in HEROES.values()} if have else {}
    for ch in new:
        # (by its path: the maps opened above to move the users let the handle go (j24: "ObjectInstance is null"))
        src_ = f"/Game/JRPG/{ch}Anims/AS_{ch}_Block2H_new"
        assert eal.rename_asset(src_, dst_of(ch)), f"964: rename to {dst_of(ch)} failed"
        clips[ch] = unreal.load_asset(dst_of(ch))
        c = clips[ch]; c.set_editor_property("enable_root_motion", False); c.set_editor_property("force_root_lock", True); eal.save_loaded_asset(c, False)
        REPORT.append(f"clip {dst_of(ch)}: {unreal.AnimationLibrary.get_sequence_length(c):.3f} s on {c.get_editor_property('skeleton').get_name()}")
    # (the maps moved onto the renamed clips as well, not left on a redirector, when this run does not set them below)
    if old and "maps" not in STEPS: each_block_map(map_props(clips), "repoint again")
    # (her AnimBP: the bool and the two choices, made once; a run again only moves the evaluators onto the new clip)
    abp = unreal.load_asset(ABP_PATH)
    ag = {x.get_name(): x for x in T.list_graphs(abp)}["AnimGraph"]
    nodes = T.find_nodes(ag, "")
    vn = var_names(abp); REPORT.append(f"AnimBP variables {vn}")
    if "Block2H" not in vn:
        T.add_variable(abp, "Block2H", "bool")
        # (compiled, so the palette offers its getter)
        unreal.BlueprintEditorLibrary.compile_blueprint(abp)
        ag = {x.get_name(): x for x in T.list_graphs(abp)}["AnimGraph"]; nodes = T.find_nodes(ag, "")
    if not any(n.get_class().get_name() == "AnimGraphNode_BlendListByBool" for n in nodes):
        lb = next(n for n in nodes if n.get_class().get_name() == "AnimGraphNode_LayeredBoneBlend")
        tw = next((n for n in nodes if n.get_class().get_name() == "AnimGraphNode_TwoWayBlend"), None)
        assert tw, "964: no TwoWayBlend in the Warrior's AnimBP (914 block first)"
        found = node_types(ag, "Block2H")
        ev_type = next((x for x in found if "Evaluat" in x), None) or next((x for x in found if "AS_Warrior3_Block2H" in x and "Play" not in x and "Get" not in x), None)
        get_type = next((x for x in found if "Get" in x), None) or next((x for x in found if "Variables" in x), None)
        # (5.9's palette names it "Animation|Blends|BlendPosesbybool": no spaces, found under its category with a trailing pipe)
        bls = [x for x in node_types(ag, "Animation|Blends|") if x.endswith("BlendPosesbybool")]
        bls += [x for q in ("Blend Poses by bool", "by bool", "BlendListByBool") for x in node_types(ag, q) if x not in bls]
        bl_type = next((x for x in bls if "Blend" in x), None)
        REPORT.append(f"node types for Block2H {found}; blend by bool {bls}")
        print("964 node types", found, bls)
        assert ev_type and get_type and bl_type, f"964: node types: evaluate {ev_type}, get {get_type}, blend {bl_type} (of {found}, {bls})"
        for k, (target, y) in enumerate(((pin(lb, "BlendPoses_0", False), 800), (pin(tw, "B", False), 350))):
            src = plinks(target); tid = pid(target)
            assert src, f"964: nothing joined to {pname(target)} (914 block's graph cut?)"
            for q in src: T.disconnect_pins(q, tid)
            bl = T.create_node(ag, bl_type, unreal.IntPoint(-60, y))
            ev = T.create_node(ag, ev_type, unreal.IntPoint(-380, y + 60))
            gv = T.create_node(ag, get_type, unreal.IntPoint(-380, y + 160))
            REPORT.append(f"blend by bool pins in {[pname(p_) for p_ in pins_of(bl, False)]} out {[pname(p_) for p_ in pins_of(bl, True)]}; evaluator out {[pname(p_) for p_ in pins_of(ev, True)]}; getter out {[pname(p_) for p_ in pins_of(gv, True)]}")
            for q in src: T.connect_pins(q, pid(pin(bl, ("BlendPose_1", "False Pose", "FalsePose", "False"), False)))
            T.connect_pins(pid(pin(ev, ("Pose", "Output Pose", "OutputPose"), True)), pid(pin(bl, ("BlendPose_0", "True Pose", "TruePose", "True"), False)))
            T.connect_pins(pid(pin(gv, ("Block2H", "bBlock2H"), True)), pid(pin(bl, ("bActiveValue", "Active Value", "ActiveValue"), False)))
            T.connect_pins(pid(pin(bl, ("Pose", "Output Pose", "OutputPose"), True)), tid)
    n_ = repoint_abp(clips["Warrior3"])
    # (every choice's inputs joined: a graph edit stopped half way leaves links cut (914's lesson))
    abp = unreal.load_asset(ABP_PATH); ag = {x.get_name(): x for x in T.list_graphs(abp)}["AnimGraph"]; bad = []
    for n in T.find_nodes(ag, ""):
        if n.get_class().get_name() in ("AnimGraphNode_BlendListByBool", "AnimGraphNode_TwoWayBlend", "AnimGraphNode_LayeredBoneBlend"):
            for p_ in pins_of(n, False):
                nm = pname(p_)
                if ("Pose" in nm or nm in ("A", "B")) and len(plinks(p_)) == 0: bad.append(f"{n.get_name()}.{nm}")
    ok = unreal.BlueprintEditorLibrary.compile_blueprint(abp); eal.save_loaded_asset(abp, only_if_is_dirty=False)
    REPORT.append(f"AnimBP compiled {ok}: guard evaluators on the clip {n_}, unjoined pose inputs {bad or 'none'}")
    assert not bad, f"964: unjoined inputs {bad}"
else:
    clips = {ch: unreal.load_asset(dst_of(ch)) for ch in HEROES.values()}

if "maps" in STEPS:
    assert all(clips.values()), f"964 maps: clips missing {[ch for ch, c in clips.items() if not c]} (964 clips first)"
    each_block_map(map_props(clips), "guard")

for line in REPORT: print("964", line)
import gc
for _n in [n for n in list(globals()) if not n.startswith("__") and n not in ("unreal", "gc")]: del globals()[_n]
gc.collect()

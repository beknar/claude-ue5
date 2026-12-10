"""The user's list of 2026-12-09 (docs/improvements26.txt; its plan docs/improvements26_plan.md): its stage for the fixes' assets, by part.

    974_improvements26.py thatch   PR 3, round i26a: the light through the thatch was cut (the torch moved out of the wall and shadowed), but the
        slow pan's sparkle on a thatch wall is the thatch's own: 0.0029 to 0.0033 with the building's lights dark, 0.0036 to 0.0038 lit, 0.0093
        with TSR off. House Forge's thatch (walls, gables, roofs and their trims of the Primitive set, the town's "Thatch" style) wears
        /Game/HouseForge_01/Materials/Primitive/MI_Thatch (MM_SolidBase's instance: T_ThatchWall_BC, _N, _R). This part:
          - records MI_Thatch as it is (its parent, the parent's blend mode, its overrides (blend mode, two-sided, clip value), its static
            switches, scalars and textures, and each texture's mip generation, group, LOD bias, compression and size) in
            SourceArt/list26/thatch26.json's "before" (written each run: the pack's asset is never changed);
          - copies the roughness map as /Game/RandomDungeon/Thatch26/T_ThatchWall_R26 with the normal map as its composite
            (CTM_NORMAL_ROUGHNESS_TO_RED: the engine raises the roughness where the normal's mips average many directions, so a texel's
            highlight cannot flash as the view moves), and the normal map as T_ThatchWall_N26, both with plain mips (simple average);
          - makes /Game/RandomDungeon/Thatch26/MI_Thatch26: MI_Thatch's parameters with the two copies, its FlattenNormal (when a scalar of
            the parent) a third of the way nearer flat, and opaque if MI_Thatch draws masked (an alpha-tested strand's edge flashes as it
            moves across the pixels; opaque thatch also lets no light through its holes), any static switch named Opacity off;
          - writes the made instance's state as "after".
        The game swaps MI_Thatch for MI_Thatch26 on the town's meshes by rd.Thatch26 (1, the default; 0 House Forge's as before:
        RDList26c.cpp's ThatchMat26); 884 thatch26 reads the sparkle with both in one session. The instance is not on any level (laid in
        play), so no level is opened or saved and nothing is deleted; the folder is cooked by Config/DefaultGame.ini's
        DirectoriesToAlwaysCook. Run on the editor with any level open, play stopped; 869 is not needed.
Args: parts, comma separated."""
import os, sys, json
import unreal

eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
REPORT = []
HERE = os.path.dirname(os.path.abspath(__file__))
JSON26 = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list26", "thatch26.json"))
OLD = "/Game/HouseForge_01/Materials/Primitive/MI_Thatch"
DIR = "/Game/RandomDungeon/Thatch26"
NEW = DIR + "/MI_Thatch26"


def jload():
    try:
        with open(JSON26, "r", encoding="utf-8") as f: return json.load(f)
    except Exception: return {}


def jsave(d):
    os.makedirs(os.path.dirname(JSON26), exist_ok=True)
    with open(JSON26, "w", encoding="utf-8", newline="\n") as f: json.dump(d, f, indent=1, sort_keys=True); f.write("\n")


def tex_state(t):
    if not t: return None
    out = {"path": t.get_path_name().split(".")[0]}
    for k in ("mip_gen_settings", "lod_group", "lod_bias", "compression_settings", "srgb", "composite_texture_mode", "composite_power", "filter",
              "virtual_texture_streaming"):
        try: v = t.get_editor_property(k); out[k] = v if isinstance(v, (bool, int, float)) else str(v)
        except Exception as e: out[k] = f"? {str(e)[:60]}"
    try:
        c = t.get_editor_property("composite_texture"); out["composite_texture"] = c.get_path_name() if c else None
    except Exception: pass
    try: out["size"] = [t.blueprint_get_size_x(), t.blueprint_get_size_y()]
    except Exception: pass
    return out


def mi_state(mi):
    par = mi.get_editor_property("parent")
    base = par
    while base and isinstance(base, unreal.MaterialInstance): base = base.get_editor_property("parent")
    o = mi.get_editor_property("base_property_overrides")
    st = {"path": mi.get_path_name().split(".")[0], "parent": par.get_path_name() if par else None,
          "base": base.get_path_name() if base else None,
          "base_blend": str(base.get_editor_property("blend_mode")) if base else None,
          "base_two_sided": bool(base.get_editor_property("two_sided")) if base else None,
          "overrides": {k: (lambda v: v if isinstance(v, (bool, int, float)) else str(v))(o.get_editor_property(k))
                        for k in ("override_blend_mode", "blend_mode", "override_two_sided", "two_sided", "override_opacity_mask_clip_value",
                                  "opacity_mask_clip_value")},
          "scalar": {str(t.parameter_info.name): round(float(t.parameter_value), 4) for t in mi.get_editor_property("scalar_parameter_values")},
          "vector": {str(t.parameter_info.name): [round(t.parameter_value.r, 4), round(t.parameter_value.g, 4), round(t.parameter_value.b, 4), round(t.parameter_value.a, 4)]
                     for t in mi.get_editor_property("vector_parameter_values")},
          "tex": {str(t.parameter_info.name): (t.parameter_value.get_path_name().split(".")[0] if t.parameter_value else None)
                  for t in mi.get_editor_property("texture_parameter_values")}}
    sw = {}
    try:
        for n in (MEL.get_static_switch_parameter_names(base) if base else []):
            sw[str(n)] = bool(MEL.get_material_instance_static_switch_parameter_value(mi, n))
    except Exception as e: sw["?"] = str(e)[:80]
    st["switches"] = sw
    try: st["base_scalars"] = [str(n) for n in MEL.get_scalar_parameter_names(base)] if base else []
    except Exception: st["base_scalars"] = []
    st["textures"] = {n: tex_state(unreal.load_asset(p)) for n, p in st["tex"].items() if p}
    o_blend = st["overrides"]["blend_mode"] if st["overrides"]["override_blend_mode"] else st["base_blend"]
    st["blend"] = o_blend
    return st


def copy_tex(src, name):
    dst = f"{DIR}/{name}"
    if not eal.does_asset_exist(dst): AT.duplicate_asset(name, DIR, unreal.load_asset(src))
    t = unreal.load_asset(dst); assert t, ("no copy", dst)
    return t


def thatch():
    mi = unreal.load_asset(OLD); assert mi, ("no", OLD)
    d = jload(); d["before"] = before = mi_state(mi)
    REPORT.append(f"thatch: MI_Thatch blend {before['blend']} (base {before['base_blend']}), two-sided {before['overrides']}, switches {before['switches']}")
    REPORT.append(f"thatch: scalars {before['scalar']}")
    for n, t in before["textures"].items(): REPORT.append(f"thatch: {n}: {t}")
    # (which parameter holds which map: by the textures the pack named, not by the parameters' names)
    pn = {p.rsplit("/", 1)[-1]: n for n, p in before["tex"].items() if p}
    n_par, r_par = pn.get("T_ThatchWall_N"), pn.get("T_ThatchWall_R")
    assert n_par and r_par, f"974 thatch: MI_Thatch's normal and roughness maps not found among {before['tex']}"
    if not eal.does_directory_exist(DIR): eal.make_directory(DIR)
    nsrc, rsrc = before["tex"][n_par], before["tex"][r_par]
    n26 = copy_tex(nsrc, "T_ThatchWall_N26")
    n26.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    eal.save_loaded_asset(n26, only_if_is_dirty=False)
    r26 = copy_tex(rsrc, "T_ThatchWall_R26")
    r26.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    r26.set_editor_property("composite_texture", unreal.load_asset(nsrc))
    r26.set_editor_property("composite_texture_mode", unreal.CompositeTextureMode.CTM_NORMAL_ROUGHNESS_TO_RED)
    r26.set_editor_property("composite_power", 1.0)
    eal.save_loaded_asset(r26, only_if_is_dirty=False)
    # ---- the instance: MI_Thatch's own parameters, the two copies
    if not eal.does_asset_exist(NEW): eal.duplicate_asset(OLD, NEW)
    new = unreal.load_asset(NEW); assert new, ("no copy", NEW)
    MEL.set_material_instance_texture_parameter_value(new, n_par, n26)          # (False when the value is already there: read back below)
    MEL.set_material_instance_texture_parameter_value(new, r_par, r26)
    flat = None
    if "FlattenNormal" in before["base_scalars"]:
        cur = before["scalar"].get("FlattenNormal", MEL.get_material_default_scalar_parameter_value(unreal.load_asset(before["base"]), "FlattenNormal"))
        flat = round(cur + (1.0 - cur) / 3.0, 4)
        MEL.set_material_instance_scalar_parameter_value(new, "FlattenNormal", flat)
    o = new.get_editor_property("base_property_overrides")
    masked = "MASKED" in str(before["blend"]).upper()
    if masked:
        o.set_editor_property("override_blend_mode", True); o.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
        new.set_editor_property("base_property_overrides", o)
    for n, v in before["switches"].items():
        if "opacity" in n.lower() and v: MEL.set_material_instance_static_switch_parameter_value(new, n, False)
    MEL.update_material_instance(new)
    eal.save_loaded_asset(new, only_if_is_dirty=False)
    d["after"] = after = mi_state(new)
    d["made"] = {"normal_param": n_par, "roughness_param": r_par, "flatten": flat, "was_masked": masked}
    jsave(d)
    # (read back: the copies on the instance, its blend)
    assert after["tex"][n_par].endswith("T_ThatchWall_N26") and after["tex"][r_par].endswith("T_ThatchWall_R26"), ("974 thatch: copies not on", after["tex"])
    assert not masked or "OPAQUE" in str(after["blend"]).upper(), ("974 thatch: still masked", after["blend"])
    REPORT.append(f"thatch: MI_Thatch26 blend {after['blend']}, FlattenNormal {flat}, switches {after['switches']}, maps {after['tex']}")
    REPORT.append(f"thatch: R26 {after['textures'].get(r_par)}")


PARTS = {"thatch": thatch}
args = [a for a in sys.argv[1:] if not a.startswith("-")]
parts = (args[0] if args else "thatch").split(",")
for p in parts:
    assert p in PARTS, f"974: no part {p} (of {', '.join(PARTS)})"
    PARTS[p]()
for line in REPORT: print("974 " + line)
print(f"974 done: {', '.join(parts)}")
import gc
del PARTS, REPORT
gc.collect()

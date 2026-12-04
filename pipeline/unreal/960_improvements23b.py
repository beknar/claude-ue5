"""The user's list of 2026-12-03b (docs/improvements23_plan.md): its stage for PR 5 (the shimmer), by part.

    960_improvements23b.py shimmer   "in heaven, the asphalt shines and shimmers" and "many textures on the outside of buildings in heaven
        shimmer or move back and forth": heaven_kit.py's M_HV_Surface22 made again in place (its graph rebuilt in the same asset: every
        instance keeps it as its parent; nothing the level uses is deleted) with
          - the textures laid by the world's position less MPC_HV23's Origin (made here; the game sets it to the town's place rounded to
            156 m, RD/RDList23e.cpp, rd.HvOrigin23: Heaven stands about 110 km out),
          - RoughMin, a floor under the packed map's roughness; Specular; NormalStrength (the texture's normal toward the face's own);
        the asphalt's normal copied as T_HV_AsphaltN23 with plain mips (the pack's is mipped with Sharpen4), MI_HV_Asphalt on it with
        RoughMin 0.75, Specular 0.25 and NormalStrength 0.5 (heaven_kit's NORMAL23, ROUGHMIN22, SPEC23, NSTR23), every instance of heaven_kit set again (as 957 surfaces), and MI_HV_Asphalt23Old,
        the asphalt as it was (the pack's normal, RoughMin 0, Specular 0.5, NormalStrength 1), which the game puts on the asphalt's pieces under rd.HvAsphalt23 0 (a test's
        comparison). Saves the assets only: no level is opened or saved. Run on the editor with any level open (play stopped); then 869
        is not needed (no new mesh on a level).
Args: parts, comma separated."""
import os, sys, importlib
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import heaven_kit as hk; importlib.reload(hk)

eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
REPORT = []


# ================================================================================================ shimmer
def asphalt_normal():
    """T_HV_AsphaltN23: the pack's asphalt normal copied, its mips plain (simple average) instead of sharpened"""
    src = hk.SURF22["asphalt"][1]; dst = hk.NORMAL23["asphalt"]
    s = unreal.load_asset(src); assert s, ("no texture", src)
    REPORT.append(f"shimmer: the pack's asphalt normal {s.get_name()}: mips {s.get_editor_property('mip_gen_settings')}, group {s.get_editor_property('lod_group')}")
    if not eal.does_asset_exist(dst): eal.duplicate_asset(src, dst)
    t = unreal.load_asset(dst); assert t, ("no copy", dst)
    t.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    eal.save_loaded_asset(t, only_if_is_dirty=False)
    REPORT.append(f"shimmer: {t.get_name()} mips {t.get_editor_property('mip_gen_settings')}")


def shimmer():
    mpc = hk.origin_mpc()
    REPORT.append(f"shimmer: MPC_HV23 {[str(v.get_editor_property('parameter_name')) for v in mpc.get_editor_property('vector_parameters')]}")
    asphalt_normal()
    m22 = hk.master22(rebuild=True)
    st = MEL.get_statistics(m22)
    sc = [str(n) for n in MEL.get_scalar_parameter_names(m22)]
    REPORT.append(f"shimmer: M_HV_Surface22 rebuilt: {st.num_pixel_shader_instructions} pixel instructions, {st.num_samplers} samplers, scalars {sc}")
    # (a material that fails to compile reports no instructions: editor-pitfalls.md)
    assert st.num_pixel_shader_instructions > 0, "M_HV_Surface22 did not compile"
    assert all(k in sc for k in ("RoughMin", "TileCm", "Specular", "NormalStrength")), sc
    mats = hk.materials()
    a = mats["asphalt"]
    tv = {str(t.parameter_info.name): (t.parameter_value.get_name() if t.parameter_value else None) for t in a.get_editor_property("texture_parameter_values")}
    sv = {str(t.parameter_info.name): round(t.parameter_value, 3) for t in a.get_editor_property("scalar_parameter_values")}
    REPORT.append(f"shimmer: {a.get_name()} {tv} {sv}")
    assert tv.get("Normal") == "T_HV_AsphaltN23" and abs(sv.get("RoughMin", 0) - 0.75) < 1e-3, (tv, sv)
    assert abs(sv.get("Specular", 0.5) - hk.SPEC23["asphalt"]) < 1e-3 and abs(sv.get("NormalStrength", 1.0) - hk.NSTR23["asphalt"]) < 1e-3, sv
    # (the asphalt as it was, for rd.HvAsphalt23 0)
    old = hk.HV + "/MI_HV_Asphalt23Old"
    if not eal.does_asset_exist(old): AT.create_asset("MI_HV_Asphalt23Old", hk.HV, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    o = unreal.load_asset(old)
    hk.surface22(o, "asphalt", old23=True)
    MEL.set_material_instance_scalar_parameter_value(o, "Glow", 0.0)
    MEL.update_material_instance(o); eal.save_loaded_asset(o, only_if_is_dirty=False)
    tv = {str(t.parameter_info.name): (t.parameter_value.get_name() if t.parameter_value else None) for t in o.get_editor_property("texture_parameter_values")}
    REPORT.append(f"shimmer: {o.get_name()} {tv}")
    del mats, a, o, m22, mpc


def run(parts):
    if "shimmer" in parts: shimmer()
    for l in REPORT: print("960", l)
    unreal.log("960 done: " + " | ".join(REPORT)[:3000])


run([p for p in (sys.argv[1] if len(sys.argv) > 1 else "").split(",") if p])
import gc; gc.collect()

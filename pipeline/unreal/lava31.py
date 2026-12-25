"""983's part "lava" (the list of 2026-12-24, PR 4; C++ RD/RDList31c.cpp, rd.LavaLook31): the lava's materials, its banks' rocks and smoke.

part_lava(g, report, force=False) on brokenspire's generator g:
- the pictures of SourceArt/list31/art31/maps (T31_lava_crust, T31_lava_rope, T31_basalt_rock: _D, _N, _E, painted by
  blender_numpy/tex31_paint.py; ignored, never committed) into /Game/RandomDungeon/List31/Tex, those there already kept (force: again); one that
  is missing gives way to a pack's (VolcanoLand's crusts) and the report says so;
- M_L31_Lava (opaque) and M_L31_LavaBank (masked) made or made again in place, and their instances MI_L31_Lava and MI_L31_LavaBank, whose
  numbers are the look's levers (Glow, Speed, CrustAlbedo...) and are kept when the stage is run again;
- the packs' dry lava rocks copied under List31/Lava with Nanite on; the thin smoke's system;
- the generator's lava_material31, lava_bank_material31, lava_rocks31, lava_smoke31_system, lava_smoke_scale31; the level saved.
part_lava_off(g, report): those emptied (the lava as before, whatever rd.LavaLook31 says); the level saved.
Run it after 978 volcanopacks (the packs) and before 869. It changes no material of 887's."""
import os
import unreal

eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
L31 = "/Game/RandomDungeon/List31"
TEX = L31 + "/Tex"; OUT = L31 + "/Lava"
MAPS = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "list31", "art31", "maps")
VL = "/Game/VolcanoLand/Textures/Lava"
# (slot: our picture, a pack's in its place)
SLOTS = {
    "CrustD": ("T31_lava_crust_D", [VL + "/T_LavaCrust01_B"]),
    "CrustN": ("T31_lava_crust_N", [VL + "/T_LavaCrust01_N"]),
    "CrustE": ("T31_lava_crust_E", []),
    "RopeD": ("T31_lava_rope_D", [VL + "/T_LavaCrust02_B"]),
    "RopeN": ("T31_lava_rope_N", [VL + "/T_LavaCrust02_N"]),
    "BasaltD": ("T31_basalt_rock_D", [VL + "/T_LavaCrust02_B"]),
    "BasaltN": ("T31_basalt_rock_N", [VL + "/T_LavaCrust02_N"]),
}
ROCKS = ["/Game/PureNature_Volcano/Models/LavaDry/SM_LavaDry_0", "/Game/PureNature_Volcano/Models/LavaDry/SM_LavaDry_3",
         "/Game/VolcanoLand/Meshes/Rocks/SM_LavaRock03", "/Game/VolcanoLand/Meshes/Rocks/SM_LavaRock06"]
SMOKES = ["/Game/BeekeepersHut/VFX/NS_Smoke_01a"]          # (when the hot springs' steam is not on the generator; the volcano pack's FXS_Smoke hid the river from her at 0.35)
SMOKE_SCALE = 0.7          # (of the hot springs' own scale)

# ================================================================================================ the shader
# UVa / UVb: metres within an 8 m block and the block (a procedural mesh keeps half floats); EV: the edge's distance in metres (negative in
# the lava) and the flow's speed; Fd: the flow's way in that frame.
NOISE = """struct FL31
{
    float h(float2 p) { float3 p3 = frac(float3(p.xyx) * 0.1031); p3 += dot(p3, p3.yzx + 33.33); return frac((p3.x + p3.y) * p3.z); }
    float n(float2 p)
    {
        float2 i = floor(p), f = frac(p); f = f * f * (3.0 - 2.0 * f);
        return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + float2(1, 1)), f.x), f.y);
    }
    float lum(float3 c) { return dot(c, float3(0.3, 0.59, 0.11)); }
};
FL31 l;
float2 q = UVa + 8.0 * round(UVb);
float2 gx = ddx(UVa), gy = ddy(UVa);
"""

# Two layers (plates 5.3 m a tile, ropes 2.9 m), each in two phases that fade into one another while the flow carries them. The phase is
# offset from place to place by a slow noise and every cycle of every place takes its own random offset into the texture: where the cycle
# changes its weight is 0, so no seam is seen and no tile repeats beside itself.
LAVA_HLSL = NOISE + """
float inn = max(0.0, -EV.x);
float spd = saturate(EV.y);
float2 d = normalize(Fd + float2(1e-4, 0));
float m1 = l.n(q / 23.0), m3 = l.n(q / 61.0 + 5.1);
float2 along = d * T * spd * Speed;
float m2 = l.n((q - along * 0.55) / float2(8.7, 5.9) + 17.3);
float prof = lerp(0.35, 1.0, smoothstep(0.2, 2.4, inn));
float2 wq = q + (float2(l.n(q / 13.0), l.n(q / 13.0 + 41.0)) - 0.5) * 2.4;
float P1 = 9.0, P2 = 6.1;
float a = T / P1 + l.n(q / 31.0) * 2.0, b = T / P2 + l.n(q / 27.0 + 9.0) * 2.0;
float a0 = frac(a), a1 = frac(a + 0.5), b0 = frac(b), b1 = frac(b + 0.5);
float wa = 1.0 - abs(2.0 * a0 - 1.0), wb = 1.0 - abs(2.0 * b0 - 1.0);
float2 oa0 = float2(l.h(float2(floor(a), 1.7)), l.h(float2(floor(a), 9.2))), oa1 = float2(l.h(float2(floor(a + 0.5), 3.1)), l.h(float2(floor(a + 0.5), 6.6)));
float2 ob0 = float2(l.h(float2(floor(b), 2.3)), l.h(float2(floor(b), 8.9))), ob1 = float2(l.h(float2(floor(b + 0.5), 4.7)), l.h(float2(floor(b + 0.5), 7.4)));
float2 va = d * spd * prof * Speed * 0.6 * P1, vb = d * spd * prof * Speed * P2;
float2 ua0 = (wq - va * (a0 - 0.5)) / TileA + oa0, ua1 = (wq - va * (a1 - 0.5)) / TileA + oa1;
float2 ub0 = (wq - vb * (b0 - 0.5)) / TileB + ob0, ub1 = (wq - vb * (b1 - 0.5)) / TileB + ob1;
float2 gax = gx / TileA, gay = gy / TileA, gbx = gx / TileB, gby = gy / TileB;
float da = lerp(l.lum(CrustD.SampleGrad(CrustDSampler, ua1, gax, gay).rgb), l.lum(CrustD.SampleGrad(CrustDSampler, ua0, gax, gay).rgb), wa);
float db = lerp(l.lum(RopeD.SampleGrad(RopeDSampler, ub1, gbx, gby).rgb), l.lum(RopeD.SampleGrad(RopeDSampler, ub0, gbx, gby).rgb), wb);
float ea = lerp(l.lum(CrustE.SampleGrad(CrustESampler, ua1, gax, gay).rgb), l.lum(CrustE.SampleGrad(CrustESampler, ua0, gax, gay).rgb), wa);
float2 na = lerp(CrustN.SampleGrad(CrustNSampler, ua1, gax, gay).xy, CrustN.SampleGrad(CrustNSampler, ua0, gax, gay).xy, wa) * 2.0 - 1.0;
float2 nb = lerp(RopeN.SampleGrad(RopeNSampler, ub1, gbx, gby).xy, RopeN.SampleGrad(RopeNSampler, ub0, gbx, gby).xy, wb) * 2.0 - 1.0;
// (each texture against its own mean, its smallest mip: whatever its brightness)
float ma = max(l.lum(CrustD.SampleLevel(CrustDSampler, float2(0.5, 0.5), 14).rgb), 0.004), mb = max(l.lum(RopeD.SampleLevel(RopeDSampler, float2(0.5, 0.5), 14).rgb), 0.004);
float me = max(l.lum(CrustE.SampleLevel(CrustESampler, float2(0.5, 0.5), 14).rgb), 0.002);
da /= ma; db /= mb;
float crackA = lerp(1.0 - smoothstep(0.25, 0.85, da), smoothstep(me * 1.1, me * 3.5 + 0.03, ea), UseE);
float crackB = 1.0 - smoothstep(0.30, 0.80, db);
float rope = smoothstep(0.42, 0.60, m1 * 0.62 + m2 * 0.38);
float crack = lerp(crackA, crackB * 0.8 + crackA * 0.25, rope);
float lumn = lerp(da, db, rope);
// (the middle's crust is thicker: fewer of its cracks glow, unevenly along it)
float mid = smoothstep(0.7, 3.4, inn);
float hot = crack * lerp(1.0, lerp(0.30, 1.0, smoothstep(0.25, 0.75, m3 * 0.6 + m2 * 0.4)), mid);
// (the molten seam along the banks, its width uneven, broken by crust that has caught there)
float bank = exp(-inn / lerp(0.18, 0.62, m2)) * lerp(0.55, 1.0, crack) * smoothstep(0.12, 0.45, l.n((q - along * 0.8) / 1.7) + 0.25);
// (windows where the crust has torn open)
float open = smoothstep(0.60, 0.76, l.n((q - along) / float2(6.3, 3.4)) * 0.7 + m1 * 0.3) * lerp(1.0, 0.65, mid);
float heat = saturate(hot * CrackHeat + bank + open * lerp(0.35, 1.0, saturate(crack * 1.4)) + VR * 0.35 * crack);
return float4(heat, saturate(lumn * 0.5), lerp(na, nb, rope) * (1.0 - 0.6 * heat));"""

RAMP_HLSL = """float h = saturate(H);
float3 c = Deep.rgb * smoothstep(0.04, 0.30, h);
c = lerp(c, Mid.rgb, smoothstep(0.26, 0.62, h));
c = lerp(c, Hot.rgb, smoothstep(0.60, 0.97, h));
return c * Glow * (0.15 + 0.85 * h);"""

NORMAL_HLSL = "float2 n = XY * Strength; return normalize(float3(n, sqrt(saturate(1.0 - dot(n, n))) + 0.05));"

# The bank: broken basalt on the world's own metres, two turns and sizes of it mixed by a noise with patches of cold ropes; its cover torn
# into plates as its share falls; a glow only in the last metre, in the grooves.
BANK_HLSL = NOISE + """
float m1 = l.n(q / 9.0 + 3.0), m2 = l.n(q / 2.3);
float2 wq = q + (float2(l.n(q / 11.0), l.n(q / 11.0 + 41.0)) - 0.5) * 2.0;
float2 u0 = wq / TileA, u1 = float2(wq.x * 0.788 - wq.y * 0.616, wq.x * 0.616 + wq.y * 0.788) / (TileA * 0.61) + 0.37, u2 = wq / TileB;
float k = smoothstep(0.38, 0.62, m1), r = smoothstep(0.58, 0.72, l.n(q / 6.1 + 23.0)) * smoothstep(9.0, 3.0, EV.x);
float2 gx1 = float2(gx.x * 0.788 - gx.y * 0.616, gx.x * 0.616 + gx.y * 0.788) / (TileA * 0.61), gy1 = float2(gy.x * 0.788 - gy.y * 0.616, gy.x * 0.616 + gy.y * 0.788) / (TileA * 0.61);
float d0 = l.lum(BasaltD.SampleGrad(BasaltDSampler, u0, gx / TileA, gy / TileA).rgb), d1 = l.lum(BasaltD.SampleGrad(BasaltDSampler, u1, gx1, gy1).rgb);
float d2 = l.lum(RopeD.SampleGrad(RopeDSampler, u2, gx / TileB, gy / TileB).rgb);
float2 n0 = BasaltN.SampleGrad(BasaltNSampler, u0, gx / TileA, gy / TileA).xy * 2.0 - 1.0, n1 = BasaltN.SampleGrad(BasaltNSampler, u1, gx1, gy1).xy * 2.0 - 1.0;
n1 = float2(n1.x * 0.788 + n1.y * 0.616, -n1.x * 0.616 + n1.y * 0.788);
float2 n2 = RopeN.SampleGrad(RopeNSampler, u2, gx / TileB, gy / TileB).xy * 2.0 - 1.0;
float mb = max(l.lum(BasaltD.SampleLevel(BasaltDSampler, float2(0.5, 0.5), 14).rgb), 0.004), mr = max(l.lum(RopeD.SampleLevel(RopeDSampler, float2(0.5, 0.5), 14).rgb), 0.004);
float lumn = lerp(lerp(d0, d1, k) / mb, d2 / mr, r);
float cl = l.n(q / 1.3) * 0.55 + m2 * 0.25 + l.n(q / 0.31) * 0.20;
return float4(saturate(lumn * 0.5 * lerp(0.8, 1.2, m1)), saturate((Cover * 1.25 - cl) * 7.0 + 0.5), lerp(lerp(n0, n1, k), n2, r));"""

BANK_HEAT_HLSL = """float e = saturate(1.0 - EV.x);
float groove = 1.0 - smoothstep(0.18, 0.42, L);
return saturate(e * e * e * e * 0.75 + e * e * groove * 0.7);"""


def sampler_type(t):
    comp = t.get_editor_property("compression_settings"); srgb = t.get_editor_property("srgb"); C = unreal.TextureCompressionSettings; S = unreal.MaterialSamplerType
    if t.get_editor_property("virtual_texture_streaming"):
        return S.SAMPLERTYPE_VIRTUAL_NORMAL if comp == C.TC_NORMALMAP else S.SAMPLERTYPE_VIRTUAL_COLOR if srgb else S.SAMPLERTYPE_VIRTUAL_LINEAR_COLOR
    if comp == C.TC_NORMALMAP: return S.SAMPLERTYPE_NORMAL
    if comp in (C.TC_GRAYSCALE, C.TC_ALPHA): return S.SAMPLERTYPE_GRAYSCALE if srgb else S.SAMPLERTYPE_LINEAR_GRAYSCALE
    if comp == C.TC_MASKS: return S.SAMPLERTYPE_MASKS
    return S.SAMPLERTYPE_COLOR if srgb else S.SAMPLERTYPE_LINEAR_COLOR


def import_texture(name, force):
    """one of our pictures as an asset (the one there kept unless force), or None"""
    path = f"{TEX}/{name}"; png = os.path.join(MAPS, name + ".png")
    if eal.does_asset_exist(path) and (not force or not os.path.isfile(png)): return unreal.load_asset(path)
    if not os.path.isfile(png): return None
    t = unreal.AssetImportTask()
    for k, v in (("filename", png), ("destination_path", TEX), ("destination_name", name), ("automated", True), ("replace_existing", True), ("save", False)): t.set_editor_property(k, v)
    at.import_asset_tasks([t]); tex = unreal.load_asset(path)
    if not tex: return None
    nm = name.endswith("_N"); lin = nm or name.endswith("_ORM")
    tex.set_editor_property("virtual_texture_streaming", False)
    tex.set_editor_property("srgb", not lin)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP if nm else
                            unreal.TextureCompressionSettings.TC_MASKS if lin else unreal.TextureCompressionSettings.TC_DEFAULT)
    eal.save_loaded_asset(tex, False)
    return tex


def textures(report, force):
    """each slot's texture; a pack's virtual texture is refused (the shader samples plain ones)"""
    out = {}
    for slot, (name, packs) in SLOTS.items():
        t = import_texture(name, force)
        if not t:
            for p in packs:
                c = unreal.load_asset(p) if eal.does_asset_exist(p) else None
                if c and not c.get_editor_property("virtual_texture_streaming"): t = c; break
            report.append(f"lava: {name} is not there (no {name}.png in {MAPS}): {t.get_path_name().split('.')[0] if t else 'none in its place'}")
        out[slot] = t
    for need in ("CrustD", "CrustN", "RopeD", "RopeN", "BasaltD", "BasaltN"): assert out[need], ("no texture for", need)
    return out


class Mat:
    """a material built node by node, one that is there cleared and built again in place (as 887's MB)"""
    def __init__(self, name):
        p = f"{OUT}/{name}"
        if eal.does_asset_exist(p): self.m = unreal.load_asset(p); MEL.delete_all_material_expressions(self.m)
        else: self.m = at.create_asset(name, OUT, unreal.Material, unreal.MaterialFactoryNew())
        assert self.m, ("no material", name)
        self.y = -600
    def n(self, cls, x=-900, **props):
        self.y += 90; e = MEL.create_material_expression(self.m, cls, x, self.y); assert e, cls
        for k, v in props.items(): e.set_editor_property(k, v)
        return e
    def scalar(self, name, v): return self.n(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=float(v))
    def color(self, name, rgb): return self.n(unreal.MaterialExpressionVectorParameter, parameter_name=name, default_value=unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    def texture(self, name, t): return self.n(unreal.MaterialExpressionTextureObjectParameter, parameter_name=name, texture=t, sampler_type=sampler_type(t))
    def uv(self, i): return self.n(unreal.MaterialExpressionTextureCoordinate, coordinate_index=i)
    def custom(self, code, out, pins, x=-400):
        """a Custom node: pins is [(name, node, its output pin)]"""
        e = self.n(unreal.MaterialExpressionCustom, x); e.set_editor_property("code", code); e.set_editor_property("output_type", out)
        ins = []
        for nm, _, _ in pins:
            ci = unreal.CustomInput(); ci.set_editor_property("input_name", nm); ins.append(ci)
        e.set_editor_property("inputs", ins)
        for nm, src, pin in pins: assert MEL.connect_material_expressions(src, pin, e, nm), ("not connected", nm)
        return e
    def mask(self, src, **ch):
        e = self.n(unreal.MaterialExpressionComponentMask, -200, r=ch.get("r", False), g=ch.get("g", False), b=ch.get("b", False), a=ch.get("a", False))
        assert MEL.connect_material_expressions(src, "", e, ""); return e
    def out(self, e, prop): assert MEL.connect_material_property(e, "", prop), prop
    def finish(self, report):
        MEL.layout_material_expressions(self.m); MEL.recompile_material(self.m); eal.save_loaded_asset(self.m, False)
        st = MEL.get_statistics(self.m)
        report.append(f"lava: {self.m.get_name()}: {st.num_pixel_shader_instructions} pixel instructions, {st.num_samplers} samplers" +
                      ("" if st.num_pixel_shader_instructions else " (0: IT DID NOT COMPILE, or its shaders are not back yet: read the log)"))
        return self.m


F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3; F4 = unreal.CustomMaterialOutputType.CMOT_FLOAT4; F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
MP = unreal.MaterialProperty


def shared(b, lum, h, xy, albedo, tint, rough_cold, rough_hot):
    """what both share: the albedo from its brightness against its texture's mean, the normal, the roughness and the glow by its heat"""
    b.out(b.custom("return Tint.rgb * L * 2.0 * Albedo * (1.0 - 0.75 * saturate(H));", F3,
                   [("Tint", b.color("CrustTint", tint), ""), ("L", lum, ""), ("Albedo", b.scalar("CrustAlbedo", albedo), ""), ("H", h, "")]), MP.MP_BASE_COLOR)
    b.out(b.custom(NORMAL_HLSL, F3, [("XY", xy, ""), ("Strength", b.scalar("NormalStrength", 1.0), "")]), MP.MP_NORMAL)
    b.out(b.custom("return lerp(Cold, Warm, saturate(H));", F1, [("Cold", b.scalar("RoughCold", rough_cold), ""), ("Warm", b.scalar("RoughHot", rough_hot), ""), ("H", h, "")]), MP.MP_ROUGHNESS)
    b.out(b.custom(RAMP_HLSL, F3, [("H", h, ""), ("Deep", b.color("Deep", (0.32, 0.018, 0.002)), ""), ("Mid", b.color("Mid", (1.0, 0.17, 0.012)), ""),
                                   ("Hot", b.color("Hot", (1.0, 0.52, 0.10)), ""), ("Glow", b.scalar("Glow", 11.0), "")]), MP.MP_EMISSIVE_COLOR)


def lava_material(tx, report):
    b = Mat("M_L31_Lava")
    vc = b.n(unreal.MaterialExpressionVertexColor)
    look = b.custom(LAVA_HLSL, F4, [("UVa", b.uv(0), ""), ("UVb", b.uv(1), ""), ("EV", b.uv(2), ""), ("Fd", b.uv(3), ""), ("VR", vc, "R"), ("T", b.n(unreal.MaterialExpressionTime), ""),
                                    ("Speed", b.scalar("Speed", 0.55), ""), ("TileA", b.scalar("PlateTile", 5.3), ""), ("TileB", b.scalar("RopeTile", 2.9), ""),
                                    ("CrackHeat", b.scalar("CrackHeat", 0.85), ""), ("UseE", b.scalar("UseE", 1.0 if tx["CrustE"] else 0.0), ""),
                                    ("CrustD", b.texture("CrustD", tx["CrustD"]), ""), ("CrustN", b.texture("CrustN", tx["CrustN"]), ""), ("CrustE", b.texture("CrustE", tx["CrustE"] or tx["CrustD"]), ""),
                                    ("RopeD", b.texture("RopeD", tx["RopeD"]), ""), ("RopeN", b.texture("RopeN", tx["RopeN"]), "")], -700)
    # (its heat is the look's red, its brightness the green)
    shared(b, b.mask(look, g=True), b.mask(look, r=True), b.mask(look, b=True, a=True), 0.030, (1.0, 0.93, 0.90), 0.50, 0.75)
    return b.finish(report)


def bank_material(tx, report):
    b = Mat("M_L31_LavaBank")
    b.m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED); b.m.set_editor_property("opacity_mask_clip_value", 0.3333)
    vc = b.n(unreal.MaterialExpressionVertexColor); ev = b.uv(2)
    look = b.custom(BANK_HLSL, F4, [("UVa", b.uv(0), ""), ("UVb", b.uv(1), ""), ("EV", ev, ""), ("Cover", vc, "A"),
                                    ("TileA", b.scalar("RockTile", 3.7), ""), ("TileB", b.scalar("RopeTile", 2.9), ""),
                                    ("BasaltD", b.texture("BasaltD", tx["BasaltD"]), ""), ("BasaltN", b.texture("BasaltN", tx["BasaltN"]), ""),
                                    ("RopeD", b.texture("RopeD", tx["RopeD"]), ""), ("RopeN", b.texture("RopeN", tx["RopeN"]), "")], -700)
    lum = b.mask(look, r=True)
    h = b.custom(BANK_HEAT_HLSL, F1, [("EV", ev, ""), ("L", lum, "")])
    shared(b, lum, h, b.mask(look, b=True, a=True), 0.034, (1.0, 0.95, 0.93), 0.68, 0.75)
    b.out(b.mask(look, g=True), MP.MP_OPACITY_MASK)
    return b.finish(report)


def instance(mat, name):
    """the material's instance (kept with its numbers when it is there)"""
    p = f"{OUT}/{name}"
    mi = unreal.load_asset(p) if eal.does_asset_exist(p) else at.create_asset(name, OUT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    assert mi, ("no instance", name)
    MEL.set_material_instance_parent(mi, mat); MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False)
    return mi


def rocks(report):
    """the packs' dry lava rocks, copied (a pack's own mesh is not changed) with Nanite on"""
    out = []
    for p in ROCKS:
        if not eal.does_asset_exist(p): report.append(f"lava: no rock {p}"); continue
        c = f"{OUT}/{p.split('/')[-1]}_L31"
        m = unreal.load_asset(c) if eal.does_asset_exist(c) else eal.duplicate_asset(p, c)
        if not m: report.append(f"lava: {p} not copied"); continue
        ns = m.get_editor_property("nanite_settings")
        if not ns.get_editor_property("enabled"):
            ns.set_editor_property("enabled", True); m.set_editor_property("nanite_settings", ns)
        eal.save_loaded_asset(m, False)
        bx = m.get_bounding_box(); out.append(m)
        report.append(f"lava: rock {m.get_name()} {round(bx.max.x - bx.min.x)} x {round(bx.max.y - bx.min.y)} x {round(bx.max.z - bx.min.z)} cm")
    return out


def part_lava(g, report, force=False):
    tx = textures(report, force)
    lava = instance(lava_material(tx, report), "MI_L31_Lava"); bank = instance(bank_material(tx, report), "MI_L31_LavaBank")
    rk = rocks(report)
    smoke = g.get_editor_property("water_steam29") or next((unreal.load_asset(p) for p in SMOKES if eal.does_asset_exist(p)), None)
    scale = SMOKE_SCALE * (g.get_editor_property("water_steam_scale29") if g.get_editor_property("water_steam29") else 1.0)
    for k, v in (("lava_material31", lava), ("lava_bank_material31", bank), ("lava_rocks31", rk), ("lava_smoke31_system", smoke), ("lava_smoke_scale31", scale)): g.set_editor_property(k, v)
    assert les.save_current_level(), "the level was not saved"
    report.append(f"lava: {lava.get_name()}, {bank.get_name()}, {len(rk)} rocks, smoke {smoke.get_name() if smoke else 'none'}; textures " +
                  ", ".join(f"{s} {t.get_name() if t else 'none'}" for s, t in tx.items()))


def part_lava_off(g, report):
    for k, v in (("lava_material31", None), ("lava_bank_material31", None), ("lava_rocks31", []), ("lava_smoke31_system", None)): g.set_editor_property(k, v)
    assert les.save_current_level(), "the level was not saved"
    report.append("lava_off: the generator's lava as before")
